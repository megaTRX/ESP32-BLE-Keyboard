#pragma once

#include <Arduino.h>
#include <cstddef>
#include <cstdint>

class BleBridge {
 public:
  using MessageHandler = void (*)(const char* data, size_t len);

  bool begin(const char* deviceName = "ESP32-S3-Bridge");
  void poll(MessageHandler handler);
  void notifyText(const char* text);
  bool isConnected() const;
  uint8_t connectedCount() const;
  bool isAdvertising() const;
  uint32_t droppedPackets() const;
};
