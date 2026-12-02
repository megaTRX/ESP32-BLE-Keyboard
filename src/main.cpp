#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <cstdlib>
#include <cstring>

#include "ble_bridge.h"
#include "usb_combo.h"
#include "web_ui.h"
#include "ws_server.h"

namespace {

constexpr char kApSsid[] = "ESP32-Keyboard";
constexpr char kApPassword[] = "12345678";
constexpr char kBleDeviceName[] = "ESP32-S3-Bridge";
const IPAddress kApIp(192, 168, 4, 1);
const IPAddress kApSubnet(255, 255, 255, 0);
constexpr uint8_t kBootPin = 0;

UsbCombo usbCombo;
BleBridge bleBridge;
WebServer server(80);
SimpleWsServer wsServer(81);

bool wasConnected = false;
bool wasBleConnected = false;
bool serialWarnedDisconnected = false;
uint32_t bootBtnDownAt = 0;

struct SingleKeyEntry {
  const char* name;
  uint8_t code;
};

constexpr SingleKeyEntry kSingleKeys[] = {
    {"enter", KEY_RETURN},
    {"backspace", KEY_BACKSPACE},
    {"space", ' '},
    {"tab", KEY_TAB},
    {"esc", KEY_ESC},
    {"delete", KEY_DELETE},
    {"insert", KEY_INSERT},
    {"home", KEY_HOME},
    {"end", KEY_END},
    {"page_up", KEY_PAGE_UP},
    {"page_down", KEY_PAGE_DOWN},
    {"up", KEY_UP_ARROW},
    {"down", KEY_DOWN_ARROW},
    {"left", KEY_LEFT_ARROW},
    {"right", KEY_RIGHT_ARROW},
    {"ralt", KEY_RIGHT_ALT},
    {"f1", KEY_F1},
    {"f2", KEY_F2},
    {"f3", KEY_F3},
    {"f4", KEY_F4},
    {"f5", KEY_F5},
    {"f6", KEY_F6},
    {"f7", KEY_F7},
    {"f8", KEY_F8},
    {"f9", KEY_F9},
    {"f10", KEY_F10},
    {"f11", KEY_F11},
    {"f12", KEY_F12},
};

void sendJson(int statusCode, bool ok, const char* message) {
  char buf[192];
  snprintf(buf, sizeof(buf),
           "{\"ok\":%s,\"connected\":%s,\"message\":\"%s\"}",
           ok ? "true" : "false",
           usbCombo.isConnected() ? "true" : "false",
           message);
  server.send(statusCode, "application/json; charset=utf-8", buf);
}

void sendComboKey(uint8_t modifier, uint8_t key) {
  usbCombo.press(modifier);
  usbCombo.press(key);
  delay(25);
  usbCombo.releaseAll();
}

bool dispatchSpecialKey(const String& keyName) {
  for (const auto& entry : kSingleKeys) {
    if (keyName == entry.name) {
      usbCombo.write(entry.code);
      return true;
    }
  }
  if (keyName == "ctrl_c") {
    sendComboKey(KEY_LEFT_CTRL, 'c');
    return true;
  }
  if (keyName == "ctrl_v") {
    sendComboKey(KEY_LEFT_CTRL, 'v');
    return true;
  }
  if (keyName == "ctrl_x") {
    sendComboKey(KEY_LEFT_CTRL, 'x');
    return true;
  }
  if (keyName == "ctrl_z") {
    sendComboKey(KEY_LEFT_CTRL, 'z');
    return true;
  }
  if (keyName == "ctrl_a") {
    sendComboKey(KEY_LEFT_CTRL, 'a');
    return true;
  }
  if (keyName == "alt_tab") {
    sendComboKey(KEY_LEFT_ALT, KEY_TAB);
    return true;
  }
  if (keyName == "ctrl_alt_del") {
    usbCombo.press(KEY_LEFT_CTRL);
    usbCombo.press(KEY_LEFT_ALT);
    usbCombo.press(KEY_DELETE);
    delay(40);
    usbCombo.releaseAll();
    return true;
  }
  return false;
}

uint8_t parseMouseButton(const String& name) {
  if (name == "left" || name == "l") {
    return MOUSE_LEFT;
  }
  if (name == "right" || name == "r") {
    return MOUSE_RIGHT;
  }
  if (name == "middle" || name == "m") {
    return MOUSE_MIDDLE;
  }
  return 0;
}

uint8_t parseMouseButtonChar(char ch) {
  switch (ch) {
    case 'l':
      return MOUSE_LEFT;
    case 'r':
      return MOUSE_RIGHT;
    case 'm':
      return MOUSE_MIDDLE;
    default:
      return 0;
  }
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() {
  char buf[240];
  snprintf(buf, sizeof(buf),
           "{\"connected\":%s,\"stations\":%d,\"ws\":%u,\"ble\":%s,\"ble_count\":%u,\"ble_adv\":%s,\"buttons\":%u,\"boot\":%s}",
           usbCombo.isConnected() ? "true" : "false",
           WiFi.softAPgetStationNum(),
           static_cast<unsigned>(wsServer.connectedCount()),
           bleBridge.isConnected() ? "true" : "false",
           static_cast<unsigned>(bleBridge.connectedCount()),
           bleBridge.isAdvertising() ? "true" : "false",
           static_cast<unsigned>(usbCombo.mouseButtons()),
           (usbCombo.isKeyboardBootProtocol() || usbCombo.isMouseBootProtocol()) ? "true" : "false");
  server.send(200, "application/json; charset=utf-8", buf);
}

constexpr const char* kChoseong[19] = {
    "r", "R", "s", "e", "E", "f", "a", "q", "Q", "t",
    "T", "d", "w", "W", "c", "z", "x", "v", "g"};

constexpr const char* kJungseong[21] = {
    "k",  "o",  "i",  "O", "j", "p",  "u",  "P",  "h", "hk", "ho",
    "hl", "y",  "n",  "nj", "np", "nl", "b", "m", "ml", "l"};

constexpr const char* kJongseong[28] = {
    "",   "r",  "R",  "rt", "s",  "sw", "sg", "e",  "f",  "fr",
    "fa", "fq", "ft", "fx", "fv", "fg", "a",  "q",  "qt", "t",
    "T",  "d",  "w",  "c",  "z",  "x",  "v",  "g"};

constexpr const char* kCompatConsonant[30] = {
    "r",  "R", "rt", "s",  "sw", "sg", "e",  "E",  "f",  "fr",
    "fa", "fq", "ft", "fx", "fv", "fg", "a",  "q",  "Q",  "qt",
    "t",  "T",  "d",  "w",  "W",  "c",  "z",  "x",  "v",  "g"};

void sendAsciiKeySequence(const char* seq) {
  while (*seq != '\0') {
    usbCombo.write(static_cast<uint8_t>(*seq));
    ++seq;
  }
}

void sendUtf8Text(const String& text, bool convertHangul) {
  const auto* data = reinterpret_cast<const uint8_t*>(text.c_str());
  const size_t len = text.length();
  size_t i = 0;

  while (i < len) {
    const uint8_t b0 = data[i];
    if (b0 < 0x80) {
      if (b0 != '\r') {
        usbCombo.write(b0);
      }
      ++i;
      continue;
    }

    uint32_t cp = 0;
    size_t seqLen = 1;
    if ((b0 & 0xE0) == 0xC0 && i + 1 < len) {
      cp = ((b0 & 0x1F) << 6) | (data[i + 1] & 0x3F);
      seqLen = 2;
    } else if ((b0 & 0xF0) == 0xE0 && i + 2 < len) {
      cp = ((b0 & 0x0F) << 12) | ((data[i + 1] & 0x3F) << 6) | (data[i + 2] & 0x3F);
      seqLen = 3;
    } else if ((b0 & 0xF8) == 0xF0 && i + 3 < len) {
      cp = ((b0 & 0x07) << 18) | ((data[i + 1] & 0x3F) << 12) |
           ((data[i + 2] & 0x3F) << 6) | (data[i + 3] & 0x3F);
      seqLen = 4;
    }
    i += seqLen;

    if (!convertHangul) {
      continue;
    }

    if (cp >= 0xAC00 && cp <= 0xD7A3) {
      const uint32_t offset = cp - 0xAC00;
      const uint32_t cho = offset / (21 * 28);
      const uint32_t jung = (offset % (21 * 28)) / 28;
      const uint32_t jong = offset % 28;
      sendAsciiKeySequence(kChoseong[cho]);
      sendAsciiKeySequence(kJungseong[jung]);
      sendAsciiKeySequence(kJongseong[jong]);
    } else if (cp >= 0x3131 && cp <= 0x314E) {
      sendAsciiKeySequence(kCompatConsonant[cp - 0x3131]);
    } else if (cp >= 0x314F && cp <= 0x3163) {
      sendAsciiKeySequence(kJungseong[cp - 0x314F]);
    }
  }
}

void handleText() {
  if (!usbCombo.isConnected()) {
    sendJson(200, false, "USB 미연결 (PC USB 포트를 확인하세요)");
    return;
  }

  const String text = server.arg("text");
  const bool withEnter = server.arg("enter") == "1";
  const bool convertHangul = !server.hasArg("hangul") || server.arg("hangul") == "1";

  if (text.length() == 0 && !withEnter) {
    sendJson(400, false, "전송할 텍스트가 없습니다");
    return;
  }

  if (text.length() > 0) {
    sendUtf8Text(text, convertHangul);
  }
  if (withEnter) {
    usbCombo.write(KEY_RETURN);
  }

  Serial.printf("[Web] Sent text (%u bytes, enter=%d, hangul=%d)\n",
                static_cast<unsigned>(text.length()),
                withEnter ? 1 : 0,
                convertHangul ? 1 : 0);
  sendJson(200, true, "텍스트 전송 완료");
}

void handleKey() {
  if (!usbCombo.isConnected()) {
    sendJson(200, false, "USB 미연결 (PC USB 포트를 확인하세요)");
    return;
  }

  const String keyName = server.arg("key");
  if (!dispatchSpecialKey(keyName)) {
    sendJson(400, false, "지원하지 않는 키입니다");
    return;
  }

  Serial.printf("[Web] Sent key: %s\n", keyName.c_str());
  sendJson(200, true, "키 전송 완료");
}

void handleMouseMove() {
  if (!usbCombo.isConnected()) {
    sendJson(200, false, "USB 미연결 (PC USB 포트를 확인하세요)");
    return;
  }

  const int dx = server.arg("dx").toInt();
  const int dy = server.arg("dy").toInt();
  const int wheel = server.arg("wheel").toInt();
  if (dx == 0 && dy == 0 && wheel == 0) {
    sendJson(200, true, "ok");
    return;
  }

  usbCombo.mouseMove(dx, dy, wheel);
  sendJson(200, true, "ok");
}

void handleMouseClick() {
  if (!usbCombo.isConnected()) {
    sendJson(200, false, "USB 미연결 (PC USB 포트를 확인하세요)");
    return;
  }

  const uint8_t btn = parseMouseButton(server.arg("btn"));
  if (btn == 0) {
    sendJson(400, false, "지원하지 않는 마우스 버튼입니다");
    return;
  }

  const String action = server.arg("action");
  if (action == "down") {
    usbCombo.mousePress(btn);
  } else if (action == "up") {
    usbCombo.mouseRelease(btn);
  } else {
    usbCombo.mouseClick(btn);
  }
  sendJson(200, true, "마우스 동작 완료");
}

void handleBootloader() {
  sendJson(200, true, "업로드 모드(ROM 부트로더)로 전환합니다");
  delay(250);
  usbCombo.enterBootloader();
}

using StatusReplyFn = void (*)(void* ctx, const char* text);

void replyViaWs(void* ctx, const char* text) {
  const uint8_t clientIdx = *static_cast<const uint8_t*>(ctx);
  wsServer.sendText(clientIdx, text);
}

void replyViaBle(void* /*ctx*/, const char* text) {
  bleBridge.notifyText(text);
}

// Shared dispatcher for WebSocket and BLE GATT NUS control packets.
void processControlCommand(const char* msg,
                           size_t len,
                           bool allowRawTextFallback,
                           StatusReplyFn replyFn,
                           void* replyCtx) {
  if (len == 0) {
    return;
  }

  if (msg[0] == 'p' && (len == 1 || msg[1] == '\r' || msg[1] == '\n')) {
    if (replyFn != nullptr) {
      replyFn(replyCtx, usbCombo.isConnected() ? "ok:1" : "ok:0");
    }
    return;
  }

  if (len >= 14 && strncmp(msg, "sys:bootloader", 14) == 0 &&
      (len == 14 || msg[14] == '\r' || msg[14] == '\n')) {
    if (replyFn != nullptr) {
      replyFn(replyCtx, "bootloader");
    }
    delay(200);
    usbCombo.enterBootloader();
    return;
  }

  if (!usbCombo.isConnected()) {
    return;
  }

  // Format: "m:<dx>,<dy>"
  if (len >= 4 && msg[0] == 'm' && msg[1] == ':') {
    char* endPtr = nullptr;
    const long dx = strtol(msg + 2, &endPtr, 10);
    if (endPtr != nullptr && *endPtr == ',') {
      const long dy = strtol(endPtr + 1, nullptr, 10);
      if (dx != 0 || dy != 0) {
        usbCombo.mouseMove(static_cast<int>(dx), static_cast<int>(dy), 0);
      }
    }
    return;
  }

  // Format: "w:<wheel>"
  if (len >= 3 && msg[0] == 'w' && msg[1] == ':') {
    const long wheel = strtol(msg + 2, nullptr, 10);
    if (wheel != 0) {
      usbCombo.mouseMove(0, 0, static_cast<int>(wheel));
    }
    return;
  }

  // Format: "b:<count>" (backspaces for realtime typing)
  if (len >= 3 && msg[0] == 'b' && msg[1] == ':') {
    long count = strtol(msg + 2, nullptr, 10);
    if (count > 0) {
      if (count > 64) {
        count = 64;
      }
      for (long i = 0; i < count; ++i) {
        usbCombo.write(KEY_BACKSPACE);
      }
    }
    return;
  }

  // Format: "t:<text>" (realtime text chunk; for BLE also supports Hangul conversion)
  if (len >= 3 && msg[0] == 't' && msg[1] == ':') {
    String chunk;
    chunk.concat(msg + 2, len - 2);
    sendUtf8Text(chunk, allowRawTextFallback);
    return;
  }

  // Format: "k:<key>" (special key; strip trailing CR/LF for serial terminal apps)
  if (len >= 3 && msg[0] == 'k' && msg[1] == ':') {
    size_t keyLen = len - 2;
    while (keyLen > 0 &&
           (msg[2 + keyLen - 1] == '\r' || msg[2 + keyLen - 1] == '\n')) {
      --keyLen;
    }
    String keyName;
    keyName.concat(msg + 2, keyLen);
    dispatchSpecialKey(keyName);
    return;
  }

  // Format: "c:<btn>" (click), "d:<btn>" (down), "u:<btn>" (up)
  if (len >= 3 && (msg[0] == 'c' || msg[0] == 'd' || msg[0] == 'u') &&
      msg[1] == ':') {
    const uint8_t btn = parseMouseButtonChar(msg[2]);
    if (btn != 0) {
      if (msg[0] == 'c') {
        usbCombo.mouseClick(btn);
      } else if (msg[0] == 'd') {
        usbCombo.mousePress(btn);
      } else if (msg[0] == 'u') {
        usbCombo.mouseRelease(btn);
      }
      return;
    }
  }

  if (allowRawTextFallback) {
    String rawText;
    rawText.concat(msg, len);
    sendUtf8Text(rawText, true);
  }
}

void handleWsMessage(uint8_t clientIdx, const char* msg, size_t len) {
  processControlCommand(msg, len, false, replyViaWs, &clientIdx);
}

void handleBleMessage(const char* msg, size_t len) {
  processControlCommand(msg, len, true, replyViaBle, nullptr);
}

void handleNotFound() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void setupSoftApAndServers() {
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(kApIp, kApIp, kApSubnet);
  const bool apOk = WiFi.softAP(kApSsid, kApPassword);
  Serial.printf("SoftAP %s: SSID=%s IP=%s\n",
                apOk ? "started" : "FAILED",
                kApSsid,
                WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/text", HTTP_POST, handleText);
  server.on("/api/key", HTTP_POST, handleKey);
  server.on("/api/mouse/move", HTTP_POST, handleMouseMove);
  server.on("/api/mouse/click", HTTP_POST, handleMouseClick);
  server.on("/api/bootloader", HTTP_POST, handleBootloader);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started on port 80.");

  wsServer.onMessage(handleWsMessage);
  wsServer.begin();
  Serial.println("WebSocket server started on port 81.");
}

void processSerialInput() {
  if (!Serial.available()) {
    serialWarnedDisconnected = false;
    return;
  }

  while (Serial.available()) {
    const int ch = Serial.read();
    if (ch < 0 || ch == '\r') {
      continue;
    }

    if (!usbCombo.isConnected()) {
      if (!serialWarnedDisconnected) {
        Serial.println("[Serial] USB not ready; input ignored.");
        serialWarnedDisconnected = true;
      }
      continue;
    }

    if (ch < 128) {
      usbCombo.write(static_cast<uint8_t>(ch));
    }
  }
}

void checkBootButtonHold() {
  if (digitalRead(kBootPin) == LOW) {
    if (bootBtnDownAt == 0) {
      bootBtnDownAt = millis();
    } else if ((millis() - bootBtnDownAt) >= 2000) {
      Serial.println("[SYS] BOOT button held 2s -> entering ROM bootloader.");
      delay(50);
      usbCombo.enterBootloader();
    }
  } else {
    bootBtnDownAt = 0;
  }
}

}  // namespace

void setup() {
  // Start USB Boot HID first so BIOS/UEFI enumerates keyboard & mouse immediately at POST.
  usbCombo.setKeyDelayMs(8);
  usbCombo.begin();

  pinMode(kBootPin, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.println("Starting ESP32-S3 USB Boot HID Combo (BLE NUS + SoftAP + WS)...");

  if (bleBridge.begin(kBleDeviceName)) {
    Serial.printf("BLE GATT NUS bridge started: name=%s\n", kBleDeviceName);
  } else {
    Serial.println("BLE GATT NUS bridge FAILED to start.");
  }

  setupSoftApAndServers();
  Serial.printf("Free heap after init: %u bytes\n", ESP.getFreeHeap());
}

void loop() {
  const bool isConnected = usbCombo.isConnected();
  if (isConnected != wasConnected) {
    wasConnected = isConnected;
    Serial.println(isConnected ? "USB host ready." : "USB host disconnected/suspended.");
  }

  const bool isBle = bleBridge.isConnected();
  if (isBle != wasBleConnected) {
    wasBleConnected = isBle;
    Serial.println(isBle ? "[BLE] Client connected." : "[BLE] Client disconnected.");
  }

  bleBridge.poll(handleBleMessage);
  wsServer.loop();
  server.handleClient();
  processSerialInput();
  checkBootButtonHold();
  delay(1);
}
