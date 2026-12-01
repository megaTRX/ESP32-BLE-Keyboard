#include <Arduino.h>
#include <BleKeyboard.h>
#include <WebServer.h>
#include <WiFi.h>

#include "web_ui.h"

namespace {

constexpr char kApSsid[] = "ESP32-Keyboard";
constexpr char kApPassword[] = "12345678";
const IPAddress kApIp(192, 168, 4, 1);
const IPAddress kApSubnet(255, 255, 255, 0);

BleKeyboard bleKeyboard("ESP32 Keyboard", "Espressif", 100);
WebServer server(80);

bool wasConnected = false;
bool serialWarnedDisconnected = false;

struct SingleKeyEntry {
  const char* name;
  uint8_t code;
};

struct MediaKeyEntry {
  const char* name;
  const MediaKeyReport* report;
};

constexpr SingleKeyEntry kSingleKeys[] = {
    {"enter", KEY_RETURN},
    {"backspace", KEY_BACKSPACE},
    {"space", ' '},
    {"tab", KEY_TAB},
    {"esc", KEY_ESC},
    {"up", KEY_UP_ARROW},
    {"down", KEY_DOWN_ARROW},
    {"left", KEY_LEFT_ARROW},
    {"right", KEY_RIGHT_ARROW},
    {"ralt", KEY_RIGHT_ALT},
};

constexpr MediaKeyEntry kMediaKeys[] = {
    {"vol_up", &KEY_MEDIA_VOLUME_UP},
    {"vol_down", &KEY_MEDIA_VOLUME_DOWN},
    {"vol_mute", &KEY_MEDIA_MUTE},
};

void sendJson(int statusCode, bool ok, const char* message) {
  char buf[192];
  snprintf(buf, sizeof(buf),
           "{\"ok\":%s,\"connected\":%s,\"message\":\"%s\"}",
           ok ? "true" : "false",
           bleKeyboard.isConnected() ? "true" : "false",
           message);
  server.send(statusCode, "application/json; charset=utf-8", buf);
}

void sendComboKey(uint8_t modifier, uint8_t key) {
  bleKeyboard.press(modifier);
  bleKeyboard.press(key);
  delay(30);
  bleKeyboard.releaseAll();
}

bool dispatchSpecialKey(const String& keyName) {
  for (const auto& entry : kSingleKeys) {
    if (keyName == entry.name) {
      bleKeyboard.write(entry.code);
      return true;
    }
  }
  for (const auto& entry : kMediaKeys) {
    if (keyName == entry.name) {
      bleKeyboard.write(*entry.report);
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
  return false;
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() {
  char buf[96];
  snprintf(buf, sizeof(buf),
           "{\"connected\":%s,\"stations\":%d}",
           bleKeyboard.isConnected() ? "true" : "false",
           WiFi.softAPgetStationNum());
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
    bleKeyboard.write(static_cast<uint8_t>(*seq));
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
        bleKeyboard.write(b0);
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
  if (!bleKeyboard.isConnected()) {
    sendJson(200, false, "BLE 미연결 (호스트와 먼저 페어링하세요)");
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
    bleKeyboard.write(KEY_RETURN);
  }

  Serial.printf("[Web] Sent text (%u bytes, enter=%d, hangul=%d)\n",
                static_cast<unsigned>(text.length()),
                withEnter ? 1 : 0,
                convertHangul ? 1 : 0);
  sendJson(200, true, "텍스트 전송 완료");
}

void handleKey() {
  if (!bleKeyboard.isConnected()) {
    sendJson(200, false, "BLE 미연결 (호스트와 먼저 페어링하세요)");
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

void handleNotFound() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void setupSoftApAndWebServer() {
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
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started on port 80.");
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

    if (!bleKeyboard.isConnected()) {
      if (!serialWarnedDisconnected) {
        Serial.println("[Serial] BLE not connected; input ignored.");
        serialWarnedDisconnected = true;
      }
      continue;
    }

    if (ch < 128) {
      bleKeyboard.write(static_cast<uint8_t>(ch));
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  Serial.println("Starting ESP32 BLE Keyboard (NimBLE + SoftAP)...");
  bleKeyboard.setDelay(12);
  bleKeyboard.begin();
  setupSoftApAndWebServer();
  Serial.printf("Free heap after init: %u bytes\n", ESP.getFreeHeap());
}

void loop() {
  const bool isConnected = bleKeyboard.isConnected();
  if (isConnected != wasConnected) {
    wasConnected = isConnected;
    Serial.println(isConnected ? "BLE host connected." : "BLE host disconnected.");
  }

  server.handleClient();
  processSerialInput();
  delay(2);
}
