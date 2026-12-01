#pragma once

#include <Arduino.h>
#include <NimBLECharacteristic.h>
#include <NimBLEHIDDevice.h>
#include <NimBLEServer.h>
#include <atomic>
#include <string>

// Modifier and special key codes compatible with Arduino Keyboard conventions
constexpr uint8_t KEY_LEFT_CTRL   = 0x80;
constexpr uint8_t KEY_LEFT_SHIFT  = 0x81;
constexpr uint8_t KEY_LEFT_ALT    = 0x82;
constexpr uint8_t KEY_LEFT_GUI    = 0x83;
constexpr uint8_t KEY_RIGHT_CTRL  = 0x84;
constexpr uint8_t KEY_RIGHT_SHIFT = 0x85;
constexpr uint8_t KEY_RIGHT_ALT   = 0x86;
constexpr uint8_t KEY_RIGHT_GUI   = 0x87;

constexpr uint8_t KEY_UP_ARROW    = 0xDA;
constexpr uint8_t KEY_DOWN_ARROW  = 0xD9;
constexpr uint8_t KEY_LEFT_ARROW  = 0xD8;
constexpr uint8_t KEY_RIGHT_ARROW = 0xD7;
constexpr uint8_t KEY_BACKSPACE   = 0xB2;
constexpr uint8_t KEY_TAB         = 0xB3;
constexpr uint8_t KEY_RETURN      = 0xB0;
constexpr uint8_t KEY_ESC         = 0xB1;
constexpr uint8_t KEY_INSERT      = 0xD1;
constexpr uint8_t KEY_PRTSC       = 0xCE;
constexpr uint8_t KEY_DELETE      = 0xD4;
constexpr uint8_t KEY_PAGE_UP     = 0xD3;
constexpr uint8_t KEY_PAGE_DOWN   = 0xD6;
constexpr uint8_t KEY_HOME        = 0xD2;
constexpr uint8_t KEY_END         = 0xD5;
constexpr uint8_t KEY_CAPS_LOCK   = 0xC1;

constexpr uint8_t MOUSE_LEFT   = 0x01;
constexpr uint8_t MOUSE_RIGHT  = 0x02;
constexpr uint8_t MOUSE_MIDDLE = 0x04;

using MediaKeyReport = uint8_t[2];

constexpr MediaKeyReport KEY_MEDIA_NEXT_TRACK     = {1, 0};
constexpr MediaKeyReport KEY_MEDIA_PREVIOUS_TRACK = {2, 0};
constexpr MediaKeyReport KEY_MEDIA_STOP           = {4, 0};
constexpr MediaKeyReport KEY_MEDIA_PLAY_PAUSE     = {8, 0};
constexpr MediaKeyReport KEY_MEDIA_MUTE           = {16, 0};
constexpr MediaKeyReport KEY_MEDIA_VOLUME_UP      = {32, 0};
constexpr MediaKeyReport KEY_MEDIA_VOLUME_DOWN    = {64, 0};

struct __attribute__((packed)) KeyReport {
  uint8_t modifiers;
  uint8_t reserved;
  uint8_t keys[6];
};

struct __attribute__((packed)) MouseReport {
  uint8_t buttons;
  int8_t x;
  int8_t y;
  int8_t wheel;
};

class BleCombo : public NimBLEServerCallbacks, public NimBLECharacteristicCallbacks {
 public:
  BleCombo(std::string deviceName = "ESP32-Combo",
           std::string deviceManufacturer = "Espressif",
           uint8_t batteryLevel = 100);

  void begin();
  bool isConnected() const;
  void setKeyDelayMs(uint32_t ms);
  void setBatteryLevel(uint8_t level);

  // Keyboard
  size_t press(uint8_t k);
  size_t release(uint8_t k);
  size_t write(uint8_t c);
  size_t press(const MediaKeyReport k);
  size_t release(const MediaKeyReport k);
  size_t write(const MediaKeyReport c);
  void releaseAll();

  // Mouse
  void mouseMove(int dx, int dy, int wheel = 0);
  void mousePress(uint8_t button);
  void mouseRelease(uint8_t button);
  void mouseClick(uint8_t button);
  void mouseReleaseAll();
  uint8_t mouseButtons() const { return _mouseReport.buttons; }

 protected:
  void onConnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) override;
  void onDisconnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) override;
  void onAuthenticationComplete(ble_gap_conn_desc* desc) override;
  void onWrite(NimBLECharacteristic* characteristic) override;
  void onSubscribe(NimBLECharacteristic* characteristic,
                   ble_gap_conn_desc* desc,
                   uint16_t subValue) override;

 private:
  void sendKeyReport();
  void sendMediaReport();
  void sendMouseReport();

  NimBLEHIDDevice* _hid = nullptr;
  NimBLECharacteristic* _inputKeyboard = nullptr;
  NimBLECharacteristic* _outputKeyboard = nullptr;
  NimBLECharacteristic* _inputMediaKeys = nullptr;
  NimBLECharacteristic* _inputMouse = nullptr;
  NimBLEAdvertising* _advertising = nullptr;

  KeyReport _keyReport{};
  MediaKeyReport _mediaKeyReport{};
  MouseReport _mouseReport{};

  std::string _deviceName;
  std::string _deviceManufacturer;
  uint8_t _batteryLevel;
  uint32_t _keyDelayMs = 10;
  std::atomic<bool> _connected{false};
};
