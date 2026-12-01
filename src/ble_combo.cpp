#include "ble_combo.h"

#include <NimBLEDevice.h>
#include <NimBLEServer.h>
#include <NimBLEUtils.h>
#include <Preferences.h>
#include <pgmspace.h>

#include "HIDTypes.h"
#include "esp_mac.h"

namespace {

constexpr uint8_t kReportIdKeyboard = 0x01;
constexpr uint8_t kReportIdMedia    = 0x02;
constexpr uint8_t kReportIdMouse    = 0x03;

constexpr uint16_t kVendorId  = 0xE502;
constexpr uint16_t kProductId = 0xBB01;
constexpr uint16_t kVersion   = 0x0100;

// Composite HID Report Descriptor:
// - Report ID 1: Standard 6-KRO Keyboard + 5-bit LED output
// - Report ID 2: Consumer Control (Media keys)
// - Report ID 3: Relative Mouse (5 buttons + X + Y + Wheel)
static const uint8_t kHidReportDescriptor[] = {
    // ------------------------------------------------- Keyboard (Report ID 1)
    USAGE_PAGE(1),      0x01,               // Generic Desktop Ctrls
    USAGE(1),           0x06,               // Keyboard
    COLLECTION(1),      0x01,               // Application
    REPORT_ID(1),       kReportIdKeyboard,  // REPORT_ID (1)
    USAGE_PAGE(1),      0x07,               // Kbrd/Keypad
    USAGE_MINIMUM(1),   0xE0,
    USAGE_MAXIMUM(1),   0xE7,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x01,
    REPORT_SIZE(1),     0x01,
    REPORT_COUNT(1),    0x08,
    HIDINPUT(1),        0x02,               // Modifiers (Data, Var, Abs)
    REPORT_COUNT(1),    0x01,
    REPORT_SIZE(1),     0x08,
    HIDINPUT(1),        0x01,               // Reserved byte (Const)
    REPORT_COUNT(1),    0x05,
    REPORT_SIZE(1),     0x01,
    USAGE_PAGE(1),      0x08,               // LEDs
    USAGE_MINIMUM(1),   0x01,
    USAGE_MAXIMUM(1),   0x05,
    HIDOUTPUT(1),       0x02,               // LED Output (Data, Var, Abs)
    REPORT_COUNT(1),    0x01,
    REPORT_SIZE(1),     0x03,
    HIDOUTPUT(1),       0x01,               // LED Padding (Const)
    REPORT_COUNT(1),    0x06,
    REPORT_SIZE(1),     0x08,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x65,
    USAGE_PAGE(1),      0x07,               // Kbrd/Keypad
    USAGE_MINIMUM(1),   0x00,
    USAGE_MAXIMUM(1),   0x65,
    HIDINPUT(1),        0x00,               // Key array (6 keys)
    END_COLLECTION(0),

    // ------------------------------------------------- Media Keys (Report ID 2)
    USAGE_PAGE(1),      0x0C,               // Consumer
    USAGE(1),           0x01,               // Consumer Control
    COLLECTION(1),      0x01,               // Application
    REPORT_ID(1),       kReportIdMedia,     // REPORT_ID (2)
    USAGE_PAGE(1),      0x0C,               // Consumer
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x01,
    REPORT_SIZE(1),     0x01,
    REPORT_COUNT(1),    0x10,
    USAGE(1),           0xB5,               // Scan Next Track
    USAGE(1),           0xB6,               // Scan Previous Track
    USAGE(1),           0xB7,               // Stop
    USAGE(1),           0xCD,               // Play/Pause
    USAGE(1),           0xE2,               // Mute
    USAGE(1),           0xE9,               // Volume Increment
    USAGE(1),           0xEA,               // Volume Decrement
    USAGE(2),           0x23, 0x02,         // WWW Home
    USAGE(2),           0x94, 0x01,         // My Computer
    USAGE(2),           0x92, 0x01,         // Calculator
    USAGE(2),           0x2A, 0x02,         // WWW Favorites
    USAGE(2),           0x21, 0x02,         // WWW Search
    USAGE(2),           0x26, 0x02,         // WWW Stop
    USAGE(2),           0x24, 0x02,         // WWW Back
    USAGE(2),           0x83, 0x01,         // Media Select
    USAGE(2),           0x8A, 0x01,         // Mail
    HIDINPUT(1),        0x02,               // Data, Var, Abs
    END_COLLECTION(0),

    // ------------------------------------------------- Mouse (Report ID 3)
    USAGE_PAGE(1),      0x01,               // Generic Desktop Ctrls
    USAGE(1),           0x02,               // Mouse
    COLLECTION(1),      0x01,               // Application
    REPORT_ID(1),       kReportIdMouse,     // REPORT_ID (3)
    USAGE(1),           0x01,               // Pointer
    COLLECTION(1),      0x00,               // Physical
    USAGE_PAGE(1),      0x09,               // Button
    USAGE_MINIMUM(1),   0x01,               // Button 1 (Left)
    USAGE_MAXIMUM(1),   0x05,               // Button 5
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x01,
    REPORT_COUNT(1),    0x05,
    REPORT_SIZE(1),     0x01,
    HIDINPUT(1),        0x02,               // 5 Button bits
    REPORT_COUNT(1),    0x01,
    REPORT_SIZE(1),     0x03,
    HIDINPUT(1),        0x03,               // 3 Padding bits (Const, Var, Abs)
    USAGE_PAGE(1),      0x01,               // Generic Desktop Ctrls
    USAGE(1),           0x30,               // X
    USAGE(1),           0x31,               // Y
    USAGE(1),           0x38,               // Wheel
    LOGICAL_MINIMUM(1), 0x81,               // -127
    LOGICAL_MAXIMUM(1), 0x7F,               // +127
    REPORT_SIZE(1),     0x08,
    REPORT_COUNT(1),    0x03,
    HIDINPUT(1),        0x06,               // Data, Var, Rel
    END_COLLECTION(0),
    END_COLLECTION(0),
};

constexpr uint8_t kShiftFlag = 0x80;
const uint8_t kAsciiMap[128] PROGMEM = {
    0x00,             // NUL
    0x00,             // SOH
    0x00,             // STX
    0x00,             // ETX
    0x00,             // EOT
    0x00,             // ENQ
    0x00,             // ACK
    0x00,             // BEL
    0x2A,             // BS
    0x2B,             // TAB
    0x28,             // LF (Enter)
    0x00,             // VT
    0x00,             // FF
    0x00,             // CR
    0x00,             // SO
    0x00,             // SI
    0x00,             // DEL
    0x00,             // DC1
    0x00,             // DC2
    0x00,             // DC3
    0x00,             // DC4
    0x00,             // NAK
    0x00,             // SYN
    0x00,             // ETB
    0x00,             // CAN
    0x00,             // EM
    0x00,             // SUB
    0x00,             // ESC
    0x00,             // FS
    0x00,             // GS
    0x00,             // RS
    0x00,             // US

    0x2C,              // ' '
    0x1E | kShiftFlag, // !
    0x34 | kShiftFlag, // "
    0x20 | kShiftFlag, // #
    0x21 | kShiftFlag, // $
    0x22 | kShiftFlag, // %
    0x24 | kShiftFlag, // &
    0x34,              // '
    0x26 | kShiftFlag, // (
    0x27 | kShiftFlag, // )
    0x25 | kShiftFlag, // *
    0x2E | kShiftFlag, // +
    0x36,              // ,
    0x2D,              // -
    0x37,              // .
    0x38,              // /
    0x27,              // 0
    0x1E,              // 1
    0x1F,              // 2
    0x20,              // 3
    0x21,              // 4
    0x22,              // 5
    0x23,              // 6
    0x24,              // 7
    0x25,              // 8
    0x26,              // 9
    0x33 | kShiftFlag, // :
    0x33,              // ;
    0x36 | kShiftFlag, // <
    0x2E,              // =
    0x37 | kShiftFlag, // >
    0x38 | kShiftFlag, // ?
    0x1F | kShiftFlag, // @
    0x04 | kShiftFlag, // A
    0x05 | kShiftFlag, // B
    0x06 | kShiftFlag, // C
    0x07 | kShiftFlag, // D
    0x08 | kShiftFlag, // E
    0x09 | kShiftFlag, // F
    0x0A | kShiftFlag, // G
    0x0B | kShiftFlag, // H
    0x0C | kShiftFlag, // I
    0x0D | kShiftFlag, // J
    0x0E | kShiftFlag, // K
    0x0F | kShiftFlag, // L
    0x10 | kShiftFlag, // M
    0x11 | kShiftFlag, // N
    0x12 | kShiftFlag, // O
    0x13 | kShiftFlag, // P
    0x14 | kShiftFlag, // Q
    0x15 | kShiftFlag, // R
    0x16 | kShiftFlag, // S
    0x17 | kShiftFlag, // T
    0x18 | kShiftFlag, // U
    0x19 | kShiftFlag, // V
    0x1A | kShiftFlag, // W
    0x1B | kShiftFlag, // X
    0x1C | kShiftFlag, // Y
    0x1D | kShiftFlag, // Z
    0x2F,              // [
    0x31,              // backslash
    0x30,              // ]
    0x23 | kShiftFlag, // ^
    0x2D | kShiftFlag, // _
    0x35,              // `
    0x04,              // a
    0x05,              // b
    0x06,              // c
    0x07,              // d
    0x08,              // e
    0x09,              // f
    0x0A,              // g
    0x0B,              // h
    0x0C,              // i
    0x0D,              // j
    0x0E,              // k
    0x0F,              // l
    0x10,              // m
    0x11,              // n
    0x12,              // o
    0x13,              // p
    0x14,              // q
    0x15,              // r
    0x16,              // s
    0x17,              // t
    0x18,              // u
    0x19,              // v
    0x1A,              // w
    0x1B,              // x
    0x1C,              // y
    0x1D,              // z
    0x2F | kShiftFlag, // {
    0x31 | kShiftFlag, // |
    0x30 | kShiftFlag, // }
    0x35 | kShiftFlag, // ~
    0x00               // DEL
};

int8_t clampStep(int& remaining) {
  if (remaining > 127) {
    remaining -= 127;
    return 127;
  }
  if (remaining < -127) {
    remaining += 127;
    return -127;
  }
  const int8_t step = static_cast<int8_t>(remaining);
  remaining = 0;
  return step;
}

}  // namespace

BleCombo::BleCombo(std::string deviceName,
                   std::string deviceManufacturer,
                   uint8_t batteryLevel)
    : _deviceName(std::move(deviceName)),
      _deviceManufacturer(std::move(deviceManufacturer)),
      _batteryLevel(batteryLevel) {}

void BleCombo::begin() {
  // Use a distinct locally-administered MAC derived from efuse MAC so hosts
  // previously paired with "ESP32 Keyboard" do not reuse the stale GATT cache.
  uint8_t baseMac[6]{};
  if (esp_efuse_mac_get_default(baseMac) == ESP_OK) {
    baseMac[0] |= 0x02;
    baseMac[5] ^= 0x10;
    esp_base_mac_addr_set(baseMac);
  }

  NimBLEDevice::init(_deviceName);
  NimBLEDevice::setSecurityAuth(true, false, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

  // Clear legacy NVS bond data once when migrating to ESP32-Combo.
  Preferences prefs;
  if (prefs.begin("ble_combo", false)) {
    if (!prefs.getBool("init_v1", false)) {
      NimBLEDevice::deleteAllBonds();
      prefs.putBool("init_v1", true);
      Serial.println("[BLE] Cleared legacy NVS bonds for ESP32-Combo.");
    }
    prefs.end();
  }

  NimBLEServer* server = NimBLEDevice::createServer();
  server->setCallbacks(this);

  _hid = new NimBLEHIDDevice(server);
  _inputKeyboard = _hid->inputReport(kReportIdKeyboard);
  _outputKeyboard = _hid->outputReport(kReportIdKeyboard);
  _inputMediaKeys = _hid->inputReport(kReportIdMedia);
  _inputMouse = _hid->inputReport(kReportIdMouse);

  _inputKeyboard->setCallbacks(this);
  _outputKeyboard->setCallbacks(this);
  _inputMediaKeys->setCallbacks(this);
  _inputMouse->setCallbacks(this);

  _hid->manufacturer(_deviceManufacturer);
  _hid->pnp(0x02, kVendorId, kProductId, kVersion);
  _hid->hidInfo(0x00, 0x01);

  _hid->reportMap(const_cast<uint8_t*>(kHidReportDescriptor),
                  sizeof(kHidReportDescriptor));
  _hid->startServices();
  _hid->setBatteryLevel(_batteryLevel);

  _advertising = server->getAdvertising();
  _advertising->setAppearance(GENERIC_HID);
  _advertising->addServiceUUID(_hid->hidService()->getUUID());
  _advertising->setScanResponse(true);
  _advertising->start();
  Serial.printf("[BLE] Advertising '%s' addr=%s\n",
                _deviceName.c_str(),
                NimBLEDevice::getAddress().toString().c_str());
}

bool BleCombo::isConnected() const {
  return _connected.load(std::memory_order_relaxed);
}

void BleCombo::setKeyDelayMs(uint32_t ms) {
  _keyDelayMs = ms;
}

void BleCombo::setBatteryLevel(uint8_t level) {
  _batteryLevel = level;
  if (_hid != nullptr) {
    _hid->setBatteryLevel(level);
  }
}

void BleCombo::sendKeyReport() {
  if (!isConnected()) {
    return;
  }
  _inputKeyboard->setValue(reinterpret_cast<uint8_t*>(&_keyReport), sizeof(_keyReport));
  _inputKeyboard->notify();
  if (_keyDelayMs > 0) {
    delay(_keyDelayMs);
  }
}

void BleCombo::sendMediaReport() {
  if (!isConnected()) {
    return;
  }
  _inputMediaKeys->setValue(_mediaKeyReport, sizeof(_mediaKeyReport));
  _inputMediaKeys->notify();
  if (_keyDelayMs > 0) {
    delay(_keyDelayMs);
  }
}

void BleCombo::sendMouseReport() {
  if (!isConnected()) {
    return;
  }
  _inputMouse->setValue(reinterpret_cast<uint8_t*>(&_mouseReport), sizeof(_mouseReport));
  _inputMouse->notify();
}

size_t BleCombo::press(uint8_t k) {
  if (k >= 136) {
    k -= 136;
  } else if (k >= 128) {
    _keyReport.modifiers |= (1 << (k - 128));
    k = 0;
  } else {
    k = pgm_read_byte(kAsciiMap + k);
    if (k == 0) {
      return 0;
    }
    if (k & kShiftFlag) {
      _keyReport.modifiers |= 0x02;
      k &= 0x7F;
    }
  }

  if (k != 0) {
    bool alreadyPresent = false;
    for (uint8_t slot : _keyReport.keys) {
      if (slot == k) {
        alreadyPresent = true;
        break;
      }
    }
    if (!alreadyPresent) {
      bool inserted = false;
      for (uint8_t& slot : _keyReport.keys) {
        if (slot == 0x00) {
          slot = k;
          inserted = true;
          break;
        }
      }
      if (!inserted) {
        return 0;
      }
    }
  }

  sendKeyReport();
  return 1;
}

size_t BleCombo::release(uint8_t k) {
  if (k >= 136) {
    k -= 136;
  } else if (k >= 128) {
    _keyReport.modifiers &= ~(1 << (k - 128));
    k = 0;
  } else {
    k = pgm_read_byte(kAsciiMap + k);
    if (k == 0) {
      return 0;
    }
    if (k & kShiftFlag) {
      _keyReport.modifiers &= ~0x02;
      k &= 0x7F;
    }
  }

  if (k != 0) {
    for (uint8_t& slot : _keyReport.keys) {
      if (slot == k) {
        slot = 0x00;
      }
    }
  }

  sendKeyReport();
  return 1;
}

size_t BleCombo::write(uint8_t c) {
  const size_t p = press(c);
  release(c);
  return p;
}

size_t BleCombo::press(const MediaKeyReport k) {
  _mediaKeyReport[0] |= k[0];
  _mediaKeyReport[1] |= k[1];
  sendMediaReport();
  return 1;
}

size_t BleCombo::release(const MediaKeyReport k) {
  _mediaKeyReport[0] &= ~k[0];
  _mediaKeyReport[1] &= ~k[1];
  sendMediaReport();
  return 1;
}

size_t BleCombo::write(const MediaKeyReport c) {
  const size_t p = press(c);
  release(c);
  return p;
}

void BleCombo::releaseAll() {
  _keyReport = KeyReport{};
  _mediaKeyReport[0] = 0;
  _mediaKeyReport[1] = 0;
  sendKeyReport();
  sendMediaReport();
}

void BleCombo::mouseMove(int dx, int dy, int wheel) {
  if (!isConnected()) {
    return;
  }
  do {
    _mouseReport.x = clampStep(dx);
    _mouseReport.y = clampStep(dy);
    _mouseReport.wheel = clampStep(wheel);
    sendMouseReport();
  } while (dx != 0 || dy != 0 || wheel != 0);

  _mouseReport.x = 0;
  _mouseReport.y = 0;
  _mouseReport.wheel = 0;
}

void BleCombo::mousePress(uint8_t button) {
  _mouseReport.buttons |= button;
  _mouseReport.x = 0;
  _mouseReport.y = 0;
  _mouseReport.wheel = 0;
  sendMouseReport();
}

void BleCombo::mouseRelease(uint8_t button) {
  _mouseReport.buttons &= ~button;
  _mouseReport.x = 0;
  _mouseReport.y = 0;
  _mouseReport.wheel = 0;
  sendMouseReport();
}

void BleCombo::mouseClick(uint8_t button) {
  mousePress(button);
  delay(12);
  mouseRelease(button);
}

void BleCombo::mouseReleaseAll() {
  _mouseReport = MouseReport{};
  sendMouseReport();
}

void BleCombo::onConnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) {
  _connected.store(true, std::memory_order_relaxed);
  // Request 7.5ms-15ms connection interval for smooth touchpad cursor tracking.
  pServer->updateConnParams(desc->conn_handle, 6, 12, 0, 200);
}

void BleCombo::onDisconnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) {
  (void)pServer;
  (void)desc;
  _connected.store(false, std::memory_order_relaxed);
  _keyReport = KeyReport{};
  _mediaKeyReport[0] = 0;
  _mediaKeyReport[1] = 0;
  _mouseReport = MouseReport{};
}

void BleCombo::onAuthenticationComplete(ble_gap_conn_desc* desc) {
  Serial.printf("[BLE] Auth complete: encrypted=%d bonded=%d\n",
                desc ? desc->sec_state.encrypted : 0,
                desc ? desc->sec_state.bonded : 0);
}

void BleCombo::onWrite(NimBLECharacteristic* characteristic) {
  (void)characteristic;
}

void BleCombo::onSubscribe(NimBLECharacteristic* characteristic,
                           ble_gap_conn_desc* desc,
                           uint16_t subValue) {
  (void)desc;
  const char* name = "unknown";
  if (characteristic == _inputKeyboard) {
    name = "keyboard";
  } else if (characteristic == _inputMediaKeys) {
    name = "media";
  } else if (characteristic == _inputMouse) {
    name = "mouse";
  }
  Serial.printf("[BLE] Subscribe %s: val=%u\n", name, static_cast<unsigned>(subValue));
}
