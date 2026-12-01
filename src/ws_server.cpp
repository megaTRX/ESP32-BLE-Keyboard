#include "ws_server.h"

#include <mbedtls/base64.h>
#include <mbedtls/sha1.h>

namespace {

constexpr char kWsGuid[] = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
constexpr uint32_t kHandshakeTimeoutMs = 1500;
constexpr uint8_t kMaxFramesPerLoop = 10;

bool computeAcceptKey(const String& clientKey, char* outBuf, size_t outBufSize) {
  String combined = clientKey;
  combined.trim();
  combined += kWsGuid;

  uint8_t sha1[20];
  if (mbedtls_sha1_ret(reinterpret_cast<const unsigned char*>(combined.c_str()),
                       combined.length(),
                       sha1) != 0) {
    return false;
  }

  size_t olen = 0;
  if (mbedtls_base64_encode(reinterpret_cast<unsigned char*>(outBuf),
                            outBufSize,
                            &olen,
                            sha1,
                            sizeof(sha1)) != 0) {
    return false;
  }
  outBuf[olen] = '\0';
  return true;
}

String extractHeaderValue(const String& req, const char* headerName) {
  String lowerReq = req;
  lowerReq.toLowerCase();
  String target = headerName;
  target.toLowerCase();

  int pos = lowerReq.indexOf(target);
  if (pos < 0) {
    return "";
  }
  pos += target.length();
  int lineEnd = req.indexOf('\n', pos);
  if (lineEnd < 0) {
    lineEnd = req.length();
  }
  String val = req.substring(pos, lineEnd);
  val.trim();
  return val;
}

bool readBytesWithTimeout(WiFiClient& client, uint8_t* buf, size_t len, uint32_t timeoutMs = 25) {
  size_t got = 0;
  const uint32_t start = millis();
  while (got < len) {
    const int avail = client.available();
    if (avail > 0) {
      const int n = client.read(buf + got, len - got);
      if (n > 0) {
        got += static_cast<size_t>(n);
        continue;
      }
    }
    if (!client.connected() || (millis() - start) >= timeoutMs) {
      return false;
    }
    delayMicroseconds(100);
  }
  return true;
}

}  // namespace

SimpleWsServer::SimpleWsServer(uint16_t port) : _server(port) {}

void SimpleWsServer::begin() {
  _server.begin();
  _server.setNoDelay(true);
}

void SimpleWsServer::onMessage(MessageHandler handler) {
  _onMessage = std::move(handler);
}

uint8_t SimpleWsServer::connectedCount() const {
  uint8_t count = 0;
  for (const auto& slot : _slots) {
    if (slot.state == SlotState::kOpen && const_cast<WiFiClient&>(slot.client).connected()) {
      ++count;
    }
  }
  return count;
}

void SimpleWsServer::sendText(uint8_t clientIdx, const char* text) {
  if (clientIdx >= kMaxClients) {
    return;
  }
  auto& slot = _slots[clientIdx];
  if (slot.state != SlotState::kOpen || !slot.client.connected()) {
    return;
  }
  sendFrame(slot.client, 0x81, reinterpret_cast<const uint8_t*>(text), strlen(text));
}

void SimpleWsServer::loop() {
  acceptPending();
  for (uint8_t i = 0; i < kMaxClients; ++i) {
    if (_slots[i].state == SlotState::kEmpty) {
      continue;
    }
    if (!_slots[i].client.connected() && _slots[i].client.available() == 0) {
      closeSlot(i, false);
      continue;
    }
    if (_slots[i].state == SlotState::kHandshake) {
      handleHandshake(i);
    } else if (_slots[i].state == SlotState::kOpen) {
      handleFrames(i);
    }
  }
}

void SimpleWsServer::acceptPending() {
  while (_server.hasClient()) {
    WiFiClient incoming = _server.available();
    if (!incoming) {
      break;
    }
    incoming.setNoDelay(true);

    int targetIdx = -1;
    uint32_t oldestAt = UINT32_MAX;
    int oldestIdx = 0;
    for (int i = 0; i < kMaxClients; ++i) {
      if (_slots[i].state == SlotState::kEmpty) {
        targetIdx = i;
        break;
      }
      if (_slots[i].stateAtMs < oldestAt) {
        oldestAt = _slots[i].stateAtMs;
        oldestIdx = i;
      }
    }

    if (targetIdx < 0) {
      closeSlot(static_cast<uint8_t>(oldestIdx), true);
      targetIdx = oldestIdx;
    }

    auto& slot = _slots[targetIdx];
    slot.client = incoming;
    slot.state = SlotState::kHandshake;
    slot.stateAtMs = millis();
    slot.reqBuf = "";
    slot.reqBuf.reserve(512);
  }
}

void SimpleWsServer::handleHandshake(uint8_t idx) {
  auto& slot = _slots[idx];
  while (slot.client.available() > 0) {
    const int ch = slot.client.read();
    if (ch < 0) {
      break;
    }
    slot.reqBuf += static_cast<char>(ch);
    if (slot.reqBuf.length() > 1536) {
      closeSlot(idx, false);
      return;
    }
    if (slot.reqBuf.endsWith("\r\n\r\n")) {
      const String key = extractHeaderValue(slot.reqBuf, "Sec-WebSocket-Key:");
      char acceptKey[48];
      if (key.length() == 0 || !computeAcceptKey(key, acceptKey, sizeof(acceptKey))) {
        slot.client.print("HTTP/1.1 400 Bad Request\r\nConnection: close\r\n\r\n");
        closeSlot(idx, false);
        return;
      }

      slot.client.printf(
          "HTTP/1.1 101 Switching Protocols\r\n"
          "Upgrade: websocket\r\n"
          "Connection: Upgrade\r\n"
          "Sec-WebSocket-Accept: %s\r\n\r\n",
          acceptKey);
      slot.client.setNoDelay(true);
      slot.state = SlotState::kOpen;
      slot.stateAtMs = millis();
      slot.reqBuf = "";
      Serial.printf("[WS] Client %u connected\n", static_cast<unsigned>(idx));
      return;
    }
  }

  if ((millis() - slot.stateAtMs) > kHandshakeTimeoutMs) {
    closeSlot(idx, false);
  }
}

void SimpleWsServer::handleFrames(uint8_t idx) {
  auto& slot = _slots[idx];
  uint8_t processed = 0;

  while (slot.client.available() >= 2 && processed < kMaxFramesPerLoop) {
    uint8_t hdr[2];
    if (slot.client.read(hdr, 2) != 2) {
      break;
    }

    const uint8_t opcode = hdr[0] & 0x0F;
    const bool masked = (hdr[1] & 0x80) != 0;
    uint64_t payloadLen = hdr[1] & 0x7F;

    if (payloadLen == 126) {
      uint8_t ext[2];
      if (!readBytesWithTimeout(slot.client, ext, 2)) {
        closeSlot(idx, false);
        return;
      }
      payloadLen = (static_cast<uint64_t>(ext[0]) << 8) | ext[1];
    } else if (payloadLen == 127) {
      closeSlot(idx, true);
      return;
    }

    if (payloadLen > kMaxPayload) {
      closeSlot(idx, true);
      return;
    }

    uint8_t mask[4] = {0, 0, 0, 0};
    if (masked && !readBytesWithTimeout(slot.client, mask, 4)) {
      closeSlot(idx, false);
      return;
    }

    uint8_t payload[kMaxPayload + 1];
    const size_t len = static_cast<size_t>(payloadLen);
    if (len > 0 && !readBytesWithTimeout(slot.client, payload, len)) {
      closeSlot(idx, false);
      return;
    }
    if (masked) {
      for (size_t i = 0; i < len; ++i) {
        payload[i] ^= mask[i & 3];
      }
    }
    payload[len] = '\0';

    if (opcode == 0x8) {
      closeSlot(idx, true);
      return;
    }
    if (opcode == 0x9) {
      sendFrame(slot.client, 0x8A, payload, len);
    } else if (opcode == 0x1 || opcode == 0x2) {
      if (_onMessage && len > 0) {
        _onMessage(idx, reinterpret_cast<const char*>(payload), len);
      }
    }
    ++processed;
  }
}

void SimpleWsServer::closeSlot(uint8_t idx, bool sendCloseFrame) {
  auto& slot = _slots[idx];
  if (sendCloseFrame && slot.client.connected()) {
    sendFrame(slot.client, 0x88, nullptr, 0);
  }
  slot.client.stop();
  slot.state = SlotState::kEmpty;
  slot.reqBuf = "";
}

void SimpleWsServer::sendFrame(WiFiClient& client, uint8_t firstByte, const uint8_t* data, size_t len) {
  if (!client.connected() || len > 125) {
    return;
  }
  uint8_t hdr[2] = {firstByte, static_cast<uint8_t>(len & 0x7F)};
  client.write(hdr, 2);
  if (len > 0 && data != nullptr) {
    client.write(data, len);
  }
}
