#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <functional>

class SimpleWsServer {
 public:
  using MessageHandler = std::function<void(uint8_t clientIdx, const char* msg, size_t len)>;

  explicit SimpleWsServer(uint16_t port = 81);

  void begin();
  void loop();
  void onMessage(MessageHandler handler);
  void sendText(uint8_t clientIdx, const char* text);
  uint8_t connectedCount() const;

 private:
  enum class SlotState : uint8_t {
    kEmpty = 0,
    kHandshake,
    kOpen,
  };

  struct ClientSlot {
    WiFiClient client;
    SlotState state = SlotState::kEmpty;
    uint32_t stateAtMs = 0;
    String reqBuf;
  };

  static constexpr uint8_t kMaxClients = 3;
  static constexpr size_t kMaxPayload = 256;

  void acceptPending();
  void handleHandshake(uint8_t idx);
  void handleFrames(uint8_t idx);
  void closeSlot(uint8_t idx, bool sendCloseFrame = false);
  void sendFrame(WiFiClient& client, uint8_t opcode, const uint8_t* data, size_t len);

  WiFiServer _server;
  ClientSlot _slots[kMaxClients];
  MessageHandler _onMessage;
};
