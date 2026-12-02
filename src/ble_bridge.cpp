#include "ble_bridge.h"

#include <NimBLEDevice.h>
#include <atomic>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {

constexpr char kNusServiceUuid[] = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr char kNusRxCharUuid[] = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr char kNusTxCharUuid[] = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

constexpr size_t kMaxBlePayload = 255;
constexpr UBaseType_t kRxQueueDepth = 32;

struct RxPacket {
  uint16_t len;
  char data[kMaxBlePayload + 1];
};

QueueHandle_t gRxQueue = nullptr;
NimBLEServer* gServer = nullptr;
NimBLECharacteristic* gTxChar = nullptr;
std::atomic<uint8_t> gConnectedCount{0};
std::atomic<uint32_t> gDropped{0};

class BridgeServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) override {
    const size_t count = pServer->getConnectedCount();
    gConnectedCount.store(static_cast<uint8_t>(count), std::memory_order_relaxed);
    // Request low-latency connection interval (7.5ms - 15ms) for responsive mouse/key events.
    if (desc != nullptr) {
      pServer->updateConnParams(desc->conn_handle, 6, 12, 0, 200);
    }
    // Keep advertising while connection slots remain (up to CONFIG_BT_NIMBLE_MAX_CONNECTIONS).
    if (count < CONFIG_BT_NIMBLE_MAX_CONNECTIONS) {
      NimBLEDevice::startAdvertising();
    }
  }

  void onDisconnect(NimBLEServer* pServer) override {
    gConnectedCount.store(static_cast<uint8_t>(pServer->getConnectedCount()),
                          std::memory_order_relaxed);
  }
};

class BridgeRxCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* pCharacteristic) override {
    if (gRxQueue == nullptr) {
      return;
    }

    const std::string& value = pCharacteristic->getValue();
    if (value.empty()) {
      return;
    }

    RxPacket pkt{};
    const size_t copyLen =
        value.size() > kMaxBlePayload ? kMaxBlePayload : value.size();
    pkt.len = static_cast<uint16_t>(copyLen);
    memcpy(pkt.data, value.data(), copyLen);
    pkt.data[copyLen] = '\0';

    if (xQueueSend(gRxQueue, &pkt, 0) != pdTRUE) {
      gDropped.fetch_add(1, std::memory_order_relaxed);
    }
  }
};

BridgeServerCallbacks gServerCallbacks;
BridgeRxCallbacks gRxCallbacks;

}  // namespace

bool BleBridge::begin(const char* deviceName) {
  if (gRxQueue == nullptr) {
    gRxQueue = xQueueCreate(kRxQueueDepth, sizeof(RxPacket));
    if (gRxQueue == nullptr) {
      return false;
    }
  }

  NimBLEDevice::init(deviceName);
  // Avoid bonding/pairing dialogs on phones; act as an open NUS bridge.
  NimBLEDevice::setSecurityAuth(false, false, false);
  NimBLEDevice::setMTU(255);

  gServer = NimBLEDevice::createServer();
  gServer->setCallbacks(&gServerCallbacks);
  gServer->advertiseOnDisconnect(true);

  NimBLEService* service = gServer->createService(kNusServiceUuid);
  NimBLECharacteristic* rxChar = service->createCharacteristic(
      kNusRxCharUuid, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  rxChar->setCallbacks(&gRxCallbacks);

  gTxChar = service->createCharacteristic(
      kNusTxCharUuid, NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ);
  gTxChar->setValue("ready");

  service->start();
  gServer->start();

  // Keep the 128-bit NUS UUID out of the 31-byte primary ADV packet so the full
  // device name ("ESP32-S3-Bridge") fits directly in primary ADV (20 bytes <= 31).
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->setName(deviceName);
  adv->setScanResponse(true);
  return adv->start();
}

void BleBridge::poll(MessageHandler handler) {
  if (gRxQueue == nullptr || handler == nullptr) {
    return;
  }

  RxPacket pkt{};
  while (xQueueReceive(gRxQueue, &pkt, 0) == pdTRUE) {
    handler(pkt.data, pkt.len);
  }
}

void BleBridge::notifyText(const char* text) {
  if (gTxChar == nullptr || text == nullptr ||
      gConnectedCount.load(std::memory_order_relaxed) == 0) {
    return;
  }
  gTxChar->setValue(reinterpret_cast<const uint8_t*>(text), strlen(text));
  gTxChar->notify();
}

bool BleBridge::isConnected() const {
  return gConnectedCount.load(std::memory_order_relaxed) > 0;
}

uint8_t BleBridge::connectedCount() const {
  return gConnectedCount.load(std::memory_order_relaxed);
}

bool BleBridge::isAdvertising() const {
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  return adv != nullptr && adv->isAdvertising();
}

uint32_t BleBridge::droppedPackets() const {
  return gDropped.load(std::memory_order_relaxed);
}
