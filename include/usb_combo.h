#pragma once

#include <Arduino.h>
#include <cstdint>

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
constexpr uint8_t KEY_F1          = 0xC2;
constexpr uint8_t KEY_F2          = 0xC3;
constexpr uint8_t KEY_F3          = 0xC4;
constexpr uint8_t KEY_F4          = 0xC5;
constexpr uint8_t KEY_F5          = 0xC6;
constexpr uint8_t KEY_F6          = 0xC7;
constexpr uint8_t KEY_F7          = 0xC8;
constexpr uint8_t KEY_F8          = 0xC9;
constexpr uint8_t KEY_F9          = 0xCA;
constexpr uint8_t KEY_F10         = 0xCB;
constexpr uint8_t KEY_F11         = 0xCC;
constexpr uint8_t KEY_F12         = 0xCD;

constexpr uint8_t MOUSE_LEFT   = 0x01;
constexpr uint8_t MOUSE_RIGHT  = 0x02;
constexpr uint8_t MOUSE_MIDDLE = 0x04;

struct __attribute__((packed)) UsbKeyReport {
  uint8_t modifiers;
  uint8_t reserved;
  uint8_t keys[6];
};

struct __attribute__((packed)) UsbMouseReport {
  uint8_t buttons;
  int8_t x;
  int8_t y;
  int8_t wheel;
};

class UsbCombo {
 public:
  UsbCombo() = default;

  void begin();
  bool isConnected() const;
  bool isMouseBootProtocol() const;
  bool isKeyboardBootProtocol() const;
  void setKeyDelayMs(uint32_t ms);
  void enterBootloader();

  // Keyboard
  size_t press(uint8_t k);
  size_t release(uint8_t k);
  size_t write(uint8_t c);
  void releaseAll();

  // Mouse
  void mouseMove(int dx, int dy, int wheel = 0);
  void mousePress(uint8_t button);
  void mouseRelease(uint8_t button);
  void mouseClick(uint8_t button);
  void mouseReleaseAll();
  uint8_t mouseButtons() const { return _mouseReport.buttons; }

 private:
  void sendKeyReport();
  void sendMouseReport();

  UsbKeyReport _keyReport{};
  UsbMouseReport _mouseReport{};
  uint32_t _keyDelayMs = 8;
};
