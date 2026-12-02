#include "usb_combo.h"

#include <pgmspace.h>
#include "USB.h"
#include "class/hid/hid.h"
#include "class/hid/hid_device.h"
#include "device/usbd.h"
#include "device/usbd_pvt.h"
#include "esp32-hal-tinyusb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {

// Pure Boot Keyboard report descriptor (NO Report ID -> identical 8-byte layout in Boot & Report mode)
static const uint8_t kKeyboardReportDesc[] = {
    TUD_HID_REPORT_DESC_KEYBOARD()
};

// Pure Boot Mouse report descriptor (NO Report ID -> 3 bytes in Boot mode, 4 bytes with wheel in Report mode)
static const uint8_t kMouseReportDesc[] = {
    0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
    0x09, 0x02,        // Usage (Mouse)
    0xA1, 0x01,        // Collection (Application)
    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x05, 0x09,        //     Usage Page (Button)
    0x19, 0x01,        //     Usage Minimum (0x01)
    0x29, 0x05,        //     Usage Maximum (0x05)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x95, 0x05,        //     Report Count (5)
    0x75, 0x01,        //     Report Size (1)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x95, 0x01,        //     Report Count (1)
    0x75, 0x03,        //     Report Size (3)
    0x81, 0x03,        //     Input (Const,Var,Abs)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x09, 0x38,        //     Usage (Wheel)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x03,        //     Report Count (3)
    0x81, 0x06,        //     Input (Data,Var,Rel)
    0xC0,              //   End Collection
    0xC0               // End Collection
};

constexpr uint8_t kShiftFlag = 0x80;
const uint8_t kAsciiMap[128] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x2A, 0x2B, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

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

// Keyboard state (Interface 0 via TinyUSB built-in HID driver)
SemaphoreHandle_t s_kbdSem = nullptr;
SemaphoreHandle_t s_kbdMutex = nullptr;
uint8_t s_kbdTxBuf[sizeof(UsbKeyReport)]{};
volatile uint8_t s_kbdProtocol = HID_PROTOCOL_REPORT;

// Mouse state (Interface 1 via custom TinyUSB Boot Mouse class driver)
SemaphoreHandle_t s_mouseSem = nullptr;
SemaphoreHandle_t s_mouseMutex = nullptr;
uint8_t s_mouseItf = 0xFF;
uint8_t s_mouseEpIn = 0;
volatile uint8_t s_mouseProtocol = HID_PROTOCOL_REPORT;
uint8_t s_mouseIdleRate = 0;
tusb_hid_descriptor_hid_t s_mouseHidDesc{};
uint8_t s_mouseTxBuf[sizeof(UsbMouseReport)]{};
uint8_t s_mouseCtrlBuf[sizeof(UsbMouseReport)]{};
uint8_t s_lastMouseReport[sizeof(UsbMouseReport)]{};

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

uint16_t loadKeyboardDescriptor(uint8_t* dst, uint8_t* itf) {
  const uint8_t strIdx = tinyusb_add_string_descriptor("ESP32-S3 Boot Keyboard");
  const uint8_t epIn = tinyusb_get_free_in_endpoint();
  const uint8_t epOut = tinyusb_get_free_out_endpoint();
  if (epIn == 0 || epOut == 0) {
    return 0;
  }

  const uint8_t desc[TUD_HID_INOUT_DESC_LEN] = {
      TUD_HID_INOUT_DESCRIPTOR(*itf,
                               strIdx,
                               HID_ITF_PROTOCOL_KEYBOARD,
                               sizeof(kKeyboardReportDesc),
                               epOut,
                               static_cast<uint8_t>(0x80 | epIn),
                               8,
                               1)
  };
  *itf += 1;
  memcpy(dst, desc, TUD_HID_INOUT_DESC_LEN);
  return TUD_HID_INOUT_DESC_LEN;
}

uint16_t loadMouseDescriptor(uint8_t* dst, uint8_t* itf) {
  const uint8_t strIdx = tinyusb_add_string_descriptor("ESP32-S3 Boot Mouse");
  const uint8_t epIn = tinyusb_get_free_in_endpoint();
  if (epIn == 0) {
    return 0;
  }

  const uint8_t desc[TUD_HID_DESC_LEN] = {
      TUD_HID_DESCRIPTOR(*itf,
                         strIdx,
                         HID_ITF_PROTOCOL_MOUSE,
                         sizeof(kMouseReportDesc),
                         static_cast<uint8_t>(0x80 | epIn),
                         8,
                         1)
  };
  *itf += 1;
  memcpy(dst, desc, TUD_HID_DESC_LEN);
  return TUD_HID_DESC_LEN;
}

// ---------------- Custom TinyUSB Boot Mouse Class Driver ----------------

void mouseDrvInit() {
  s_mouseItf = 0xFF;
  s_mouseEpIn = 0;
  s_mouseProtocol = HID_PROTOCOL_REPORT;
  s_mouseIdleRate = 0;
  memset(s_lastMouseReport, 0, sizeof(s_lastMouseReport));
}

void mouseDrvReset(uint8_t rhport) {
  (void)rhport;
  s_mouseItf = 0xFF;
  s_mouseEpIn = 0;
  s_mouseProtocol = HID_PROTOCOL_REPORT;
  s_mouseIdleRate = 0;
  memset(s_lastMouseReport, 0, sizeof(s_lastMouseReport));
}

uint16_t mouseDrvOpen(uint8_t rhport, tusb_desc_interface_t const* descIntf, uint16_t maxLen) {
  if (descIntf->bInterfaceClass != TUSB_CLASS_HID ||
      descIntf->bInterfaceSubClass != HID_SUBCLASS_BOOT ||
      descIntf->bInterfaceProtocol != HID_ITF_PROTOCOL_MOUSE) {
    return 0;
  }
  if (maxLen < TUD_HID_DESC_LEN) {
    return 0;
  }

  uint8_t const* pDesc = tu_desc_next(descIntf);
  if (tu_desc_type(pDesc) != HID_DESC_TYPE_HID ||
      tu_desc_len(pDesc) < sizeof(tusb_hid_descriptor_hid_t)) {
    return 0;
  }
  memcpy(&s_mouseHidDesc, pDesc, sizeof(tusb_hid_descriptor_hid_t));

  pDesc = tu_desc_next(pDesc);
  if (tu_desc_type(pDesc) != TUSB_DESC_ENDPOINT) {
    return 0;
  }
  auto const* pEp = reinterpret_cast<tusb_desc_endpoint_t const*>(pDesc);
  if (!usbd_edpt_open(rhport, pEp)) {
    return 0;
  }

  s_mouseItf = descIntf->bInterfaceNumber;
  s_mouseEpIn = pEp->bEndpointAddress;
  return TUD_HID_DESC_LEN;
}

bool mouseDrvControlXfer(uint8_t rhport, uint8_t stage, tusb_control_request_t const* request) {
  if (request->wIndex != s_mouseItf) {
    return false;
  }

  if (request->bmRequestType_bit.type == TUSB_REQ_TYPE_STANDARD) {
    if (request->bRequest == TUSB_REQ_GET_DESCRIPTOR) {
      if (stage == CONTROL_STAGE_SETUP) {
        const uint8_t descType = tu_u16_high(request->wValue);
        if (descType == HID_DESC_TYPE_REPORT) {
          return tud_control_xfer(rhport,
                                  request,
                                  const_cast<uint8_t*>(kMouseReportDesc),
                                  sizeof(kMouseReportDesc));
        }
        if (descType == HID_DESC_TYPE_HID) {
          return tud_control_xfer(rhport, request, &s_mouseHidDesc, sizeof(s_mouseHidDesc));
        }
        return false;
      }
      return true;
    }
    return false;
  }

  if (request->bmRequestType_bit.type == TUSB_REQ_TYPE_CLASS) {
    if (stage == CONTROL_STAGE_SETUP) {
      switch (request->bRequest) {
        case HID_REQ_CONTROL_GET_REPORT: {
          const uint16_t len = (s_mouseProtocol == HID_PROTOCOL_BOOT) ? 3 : 4;
          memcpy(s_mouseCtrlBuf, s_lastMouseReport, len);
          return tud_control_xfer(rhport, request, s_mouseCtrlBuf, len);
        }
        case HID_REQ_CONTROL_GET_IDLE:
          s_mouseCtrlBuf[0] = s_mouseIdleRate;
          return tud_control_xfer(rhport, request, s_mouseCtrlBuf, 1);
        case HID_REQ_CONTROL_SET_IDLE:
          s_mouseIdleRate = tu_u16_high(request->wValue);
          return tud_control_status(rhport, request);
        case HID_REQ_CONTROL_GET_PROTOCOL:
          s_mouseCtrlBuf[0] = s_mouseProtocol;
          return tud_control_xfer(rhport, request, s_mouseCtrlBuf, 1);
        case HID_REQ_CONTROL_SET_PROTOCOL:
          s_mouseProtocol = static_cast<uint8_t>(request->wValue);
          return tud_control_status(rhport, request);
        default:
          return false;
      }
    }
    return true;
  }

  return false;
}

bool mouseDrvXfer(uint8_t rhport, uint8_t epAddr, xfer_result_t result, uint32_t xferredBytes) {
  (void)rhport;
  (void)result;
  (void)xferredBytes;
  if (epAddr == s_mouseEpIn && s_mouseSem != nullptr) {
    xSemaphoreGive(s_mouseSem);
  }
  return true;
}

const usbd_class_driver_t s_mouseClassDriver = {
#if CFG_TUSB_DEBUG >= CFG_TUD_LOG_LEVEL
    .name = "HID_BOOT_MOUSE",
#endif
    .init = mouseDrvInit,
    .reset = mouseDrvReset,
    .open = mouseDrvOpen,
    .control_xfer_cb = mouseDrvControlXfer,
    .xfer_cb = mouseDrvXfer,
    .sof = nullptr,
};

}  // namespace

// ---------------- TinyUSB Global C Callbacks ----------------

extern "C" usbd_class_driver_t const* usbd_app_driver_get_cb(uint8_t* driver_count) {
  *driver_count = 1;
  return &s_mouseClassDriver;
}

extern "C" uint8_t const* tud_hid_descriptor_report_cb(uint8_t instance) {
  (void)instance;
  return kKeyboardReportDesc;
}

extern "C" void tud_hid_set_protocol_cb(uint8_t instance, uint8_t protocol) {
  (void)instance;
  s_kbdProtocol = protocol;
}

extern "C" bool tud_hid_set_idle_cb(uint8_t instance, uint8_t idle_rate) {
  (void)instance;
  (void)idle_rate;
  return true;
}

extern "C" uint16_t tud_hid_get_report_cb(uint8_t instance,
                                          uint8_t report_id,
                                          hid_report_type_t report_type,
                                          uint8_t* buffer,
                                          uint16_t reqlen) {
  (void)instance;
  (void)report_id;
  if (report_type == HID_REPORT_TYPE_INPUT && reqlen >= sizeof(s_kbdTxBuf)) {
    memcpy(buffer, s_kbdTxBuf, sizeof(s_kbdTxBuf));
    return sizeof(s_kbdTxBuf);
  }
  return 0;
}

extern "C" void tud_hid_set_report_cb(uint8_t instance,
                                      uint8_t report_id,
                                      hid_report_type_t report_type,
                                      uint8_t const* buffer,
                                      uint16_t bufsize) {
  (void)instance;
  (void)report_id;
  (void)report_type;
  (void)buffer;
  (void)bufsize;
}

extern "C" void tud_hid_report_complete_cb(uint8_t instance, uint8_t const* report, uint16_t len) {
  (void)instance;
  (void)report;
  (void)len;
  if (s_kbdSem != nullptr) {
    xSemaphoreGive(s_kbdSem);
  }
}

// ---------------- UsbCombo Class Implementation ----------------

void UsbCombo::begin() {
  if (s_kbdSem == nullptr) {
    s_kbdSem = xSemaphoreCreateBinary();
  }
  if (s_kbdMutex == nullptr) {
    s_kbdMutex = xSemaphoreCreateMutex();
  }
  if (s_mouseSem == nullptr) {
    s_mouseSem = xSemaphoreCreateBinary();
  }
  if (s_mouseMutex == nullptr) {
    s_mouseMutex = xSemaphoreCreateMutex();
  }

  tinyusb_enable_interface(USB_INTERFACE_HID, TUD_HID_INOUT_DESC_LEN, loadKeyboardDescriptor);
  tinyusb_enable_interface(USB_INTERFACE_CUSTOM, TUD_HID_DESC_LEN, loadMouseDescriptor);

  // Interface-level class definition (0x00/0x00/0x00) for pure Boot HID compatibility in BIOS/UEFI
  USB.VID(0x303A);
  USB.PID(0x4002);
  USB.productName("ESP32-S3 Combo HID");
  USB.manufacturerName("Espressif");
  USB.usbClass(0x00);
  USB.usbSubClass(0x00);
  USB.usbProtocol(0x00);
  USB.usbAttributes(0xA0);  // Bus-powered + Remote Wakeup
  USB.usbPower(100);
  USB.begin();
}

bool UsbCombo::isConnected() const {
  return tud_ready();
}

bool UsbCombo::isMouseBootProtocol() const {
  return s_mouseProtocol == HID_PROTOCOL_BOOT;
}

bool UsbCombo::isKeyboardBootProtocol() const {
  return s_kbdProtocol == HID_PROTOCOL_BOOT;
}

void UsbCombo::setKeyDelayMs(uint32_t ms) {
  _keyDelayMs = ms;
}

void UsbCombo::enterBootloader() {
  usb_persist_restart(RESTART_BOOTLOADER);
}

void UsbCombo::sendKeyReport() {
  if (!isConnected() || s_kbdMutex == nullptr || s_kbdSem == nullptr) {
    return;
  }
  if (xSemaphoreTake(s_kbdMutex, pdMS_TO_TICKS(60)) != pdTRUE) {
    return;
  }

  const uint32_t waitStart = millis();
  while (!tud_hid_n_ready(0) && (millis() - waitStart) < 40) {
    delay(1);
  }

  if (tud_hid_n_ready(0)) {
    xSemaphoreTake(s_kbdSem, 0);
    memcpy(s_kbdTxBuf, &_keyReport, sizeof(_keyReport));
    if (tud_hid_n_report(0, 0, s_kbdTxBuf, sizeof(s_kbdTxBuf))) {
      xSemaphoreTake(s_kbdSem, pdMS_TO_TICKS(50));
    }
  }

  xSemaphoreGive(s_kbdMutex);
  if (_keyDelayMs > 0) {
    delay(_keyDelayMs);
  }
}

void UsbCombo::sendMouseReport() {
  if (!isConnected() || s_mouseEpIn == 0 || s_mouseMutex == nullptr || s_mouseSem == nullptr) {
    return;
  }
  if (xSemaphoreTake(s_mouseMutex, pdMS_TO_TICKS(25)) != pdTRUE) {
    return;
  }

  const uint32_t waitStart = millis();
  while (!usbd_edpt_ready(0, s_mouseEpIn) && (millis() - waitStart) < 20) {
    delay(1);
  }

  if (usbd_edpt_ready(0, s_mouseEpIn) && usbd_edpt_claim(0, s_mouseEpIn)) {
    const uint16_t len = (s_mouseProtocol == HID_PROTOCOL_BOOT) ? 3 : 4;
    memcpy(s_mouseTxBuf, &_mouseReport, sizeof(_mouseReport));
    memcpy(s_lastMouseReport, &_mouseReport, sizeof(_mouseReport));
    xSemaphoreTake(s_mouseSem, 0);
    if (usbd_edpt_xfer(0, s_mouseEpIn, s_mouseTxBuf, len)) {
      xSemaphoreTake(s_mouseSem, pdMS_TO_TICKS(25));
    } else {
      usbd_edpt_release(0, s_mouseEpIn);
    }
  }

  xSemaphoreGive(s_mouseMutex);
}

size_t UsbCombo::press(uint8_t k) {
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

size_t UsbCombo::release(uint8_t k) {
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

size_t UsbCombo::write(uint8_t c) {
  const size_t p = press(c);
  release(c);
  return p;
}

void UsbCombo::releaseAll() {
  _keyReport = UsbKeyReport{};
  sendKeyReport();
}

void UsbCombo::mouseMove(int dx, int dy, int wheel) {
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

void UsbCombo::mousePress(uint8_t button) {
  _mouseReport.buttons |= button;
  _mouseReport.x = 0;
  _mouseReport.y = 0;
  _mouseReport.wheel = 0;
  sendMouseReport();
}

void UsbCombo::mouseRelease(uint8_t button) {
  _mouseReport.buttons &= ~button;
  _mouseReport.x = 0;
  _mouseReport.y = 0;
  _mouseReport.wheel = 0;
  sendMouseReport();
}

void UsbCombo::mouseClick(uint8_t button) {
  mousePress(button);
  delay(12);
  mouseRelease(button);
}

void UsbCombo::mouseReleaseAll() {
  _mouseReport = UsbMouseReport{};
  sendMouseReport();
}
