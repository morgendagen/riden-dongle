// SPDX-FileCopyrightText: 2026 Riden Dongle Contributors
//
// SPDX-License-Identifier: MIT

#ifdef ESP32

#include <riden_ble/riden_ble.h>
#include <riden_config/riden_config.h>
#include <riden_logging/riden_logging.h>

#include <NimBLEDevice.h>
#include <esp_coexist.h>
#include <esp_wifi.h>

using namespace RidenDongle;

namespace
{

class RidenBleServerCallbacks : public NimBLEServerCallbacks
{
  public:
    explicit RidenBleServerCallbacks(RidenBle &owner) : owner_(owner) {}

    void onConnect(NimBLEServer *server, NimBLEConnInfo &connInfo) override
    {
        (void)server;
        owner_.on_client_connect(connInfo.getConnHandle(), connInfo.getAddress().toString().c_str());
    }

    void onDisconnect(NimBLEServer *server, NimBLEConnInfo &connInfo, int reason) override
    {
        (void)server;
        owner_.on_client_disconnect(connInfo.getConnHandle(), reason);
    }

    uint32_t onPassKeyDisplay() override
    {
        uint32_t pin = owner_.get_pin();
        owner_.on_passkey_display(pin);
        return pin;
    }

    void onConfirmPassKey(NimBLEConnInfo &connInfo, uint32_t pin) override
    {
        (void)pin;
        NimBLEDevice::injectConfirmPasskey(connInfo, true);
    }

    void onAuthenticationComplete(NimBLEConnInfo &connInfo) override
    {
        owner_.on_auth_complete(connInfo.getConnHandle(), connInfo.isEncrypted(),
                                connInfo.isBonded(), connInfo.isAuthenticated());
    }

  private:
    RidenBle &owner_;
};

class RidenBleRxCallbacks : public NimBLECharacteristicCallbacks
{
  public:
    explicit RidenBleRxCallbacks(RidenBle &owner) : owner_(owner) {}

    void onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &connInfo) override
    {
        (void)connInfo;
        std::string val = pCharacteristic->getValue();
        if (!val.empty()) {
            owner_.on_rx_data(reinterpret_cast<const uint8_t *>(val.data()), val.size());
        }
    }

  private:
    RidenBle &owner_;
};

RidenBleServerCallbacks *s_server_cb = nullptr;
RidenBleRxCallbacks *s_rx_cb = nullptr;

} // namespace

RidenBle::RidenBle(RidenScpi &scpi) : scpi_(scpi)
{
    rx_mutex_ = xSemaphoreCreateMutex();
}

bool RidenBle::begin(const char *default_name)
{
    if (default_name != nullptr && default_name[0] != '\0') {
        default_name_ = default_name;
    }
    String cfg_name = riden_config.get_ble_name();
    // Preserve existing bonds across normal reboots (pin_ initialized to match config)
    pin_ = riden_config.get_ble_pin();
    reconfigure(riden_config.get_ble_enabled(), cfg_name.c_str(), pin_);
    return true;
}

void RidenBle::reconfigure(bool enabled, const char *name, uint32_t pin)
{
    std::string target_name = (name != nullptr && name[0] != '\0') ? std::string(name) : default_name_;
    if (target_name.size() > 29) {
        target_name.resize(29);
    }
    uint32_t clamped_pin = pin > 999999u ? 999999u : pin;

    bool pin_changed = (clamped_pin != pin_);
    bool changed = (enabled != enabled_) || (target_name != device_name_) || pin_changed;
    enabled_ = enabled;
    device_name_ = target_name;
    pin_ = clamped_pin;

    if (!enabled_) {
        if (running_) {
            stop_stack();
        }
        return;
    }

    if (running_ && changed) {
        stop_stack();
    }
    if (!running_) {
        start_stack(pin_changed);
    }
}

void RidenBle::start_advertising()
{
    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    if (adv == nullptr) {
        return;
    }
    adv->reset();

    // Match OpenOSC ESP32-C3 layout exactly:
    // Primary ADV (21 B <= 31 B): Flags (3 B) + 128-bit NUS Service UUID (18 B)
    NimBLEAdvertisementData advData;
    advData.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
    advData.addServiceUUID(RIDEN_BLE_NUS_SERVICE_UUID);
    adv->setAdvertisementData(advData);

    // Scan Response (<= 31 B): Complete Local Name
    NimBLEAdvertisementData scanRespData;
    std::string adv_name = device_name_.substr(0, 26);
    scanRespData.setName(adv_name, true);
    adv->setScanResponseData(scanRespData);

    adv->enableScanResponse(true);
    adv->setMinInterval(0x30); // 30 ms — fast discovery & connect
    adv->setMaxInterval(0x50); // 50 ms
    bool started = adv->start(0);
    LOG_F("RidenBle: Advertising %s (name='%s')\r\n", started ? "started" : "FAILED", adv_name.c_str());
    (void)started;
}

void RidenBle::start_stack(bool clear_bonds)
{
    LOG_F("RidenBle: Starting NUS BLE server '%s' (pin=%s, clear_bonds=%s)\r\n",
          device_name_.c_str(), pin_ > 0 ? "set" : "none", clear_bonds ? "yes" : "no");

    // Prioritize BLE timing on the shared ESP32-C3 2.4 GHz radio so advertising,
    // connection establishment, and SCPI exchanges don't drop packets to Wi-Fi beacons
    esp_wifi_set_max_tx_power(56); // 14 dBm (strong Wi-Fi without 3.3V brownout spikes)
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    esp_coex_preference_set(ESP_COEX_PREFER_BT);

    NimBLEDevice::init(device_name_);
    NimBLEDevice::setPower(9);
    NimBLEDevice::setPower(9, NimBLETxPowerType::Advertise);
    NimBLEDevice::setPower(9, NimBLETxPowerType::Scan);
    NimBLEDevice::setMTU(247);

    if (clear_bonds) {
        NimBLEDevice::deleteAllBonds();
        LOG_LN("RidenBle: Cleared stored BLE bonds due to PIN change");
    }

    // Match OpenOSC RX characteristic flags (WRITE only, no WRITE_NR when authenticated)
    uint32_t rx_props = NIMBLE_PROPERTY::WRITE;
    uint32_t tx_props = NIMBLE_PROPERTY::NOTIFY;

    // Windows 10/11 requires both ENC and ID (IRK) key distribution for BLE bonding
    NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);

    if (pin_ > 0) {
        NimBLEDevice::setSecurityAuth(true, true, true);
        NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
        NimBLEDevice::setSecurityPasskey(pin_);
        rx_props |= NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN;
    } else {
        // Just Works with bonding enabled so Windows Bluetooth Settings can pair cleanly
        rx_props |= NIMBLE_PROPERTY::WRITE_NR;
        NimBLEDevice::setSecurityAuth(true, false, true);
        NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    }

    server_ = NimBLEDevice::createServer();
    server_->advertiseOnDisconnect(false); // managed explicitly to avoid duplicate/stale adv states
    if (s_server_cb == nullptr) {
        s_server_cb = new RidenBleServerCallbacks(*this);
    }
    server_->setCallbacks(s_server_cb);

    NimBLEService *service = server_->createService(RIDEN_BLE_NUS_SERVICE_UUID);
    tx_char_ = service->createCharacteristic(RIDEN_BLE_NUS_TX_CHAR_UUID, tx_props);
    rx_char_ = service->createCharacteristic(RIDEN_BLE_NUS_RX_CHAR_UUID, rx_props);
    if (s_rx_cb == nullptr) {
        s_rx_cb = new RidenBleRxCallbacks(*this);
    }
    rx_char_->setCallbacks(s_rx_cb);
    service->start();

    start_advertising();
    running_ = true;
    last_watchdog_ms_ = millis();
}

void RidenBle::stop_stack()
{
    LOG_LN("RidenBle: Stopping BLE stack");
    client_connected_ = false;
    conn_handle_ = 0xFFFF;
    client_addr_.clear();
    if (rx_mutex_ != nullptr && xSemaphoreTake(rx_mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        rx_buffer_.clear();
        xSemaphoreGive(rx_mutex_);
    }
    NimBLEDevice::deinit(true);
    server_ = nullptr;
    tx_char_ = nullptr;
    rx_char_ = nullptr;
    running_ = false;
}

void RidenBle::disconnect_client()
{
    if (running_ && server_ != nullptr && client_connected_ && conn_handle_ != 0xFFFF) {
        server_->disconnect(conn_handle_);
    }
}

void RidenBle::clear_bonds()
{
    if (running_) {
        disconnect_client();
        delay(50);
        NimBLEDevice::deleteAllBonds();
        LOG_LN("RidenBle: Cleared all BLE bonds");
        if (!client_connected_) {
            start_advertising();
        }
    } else {
        // Temporarily init NimBLE to wipe NVS bonds even when BLE is disabled
        NimBLEDevice::init(device_name_);
        NimBLEDevice::deleteAllBonds();
        NimBLEDevice::deinit(true);
        LOG_LN("RidenBle: Cleared all BLE bonds (while stopped)");
    }
}

void RidenBle::on_client_connect(uint16_t conn_handle, const char *addr)
{
    conn_handle_ = conn_handle;
    client_connected_ = true;
    security_requested_ = false;
    connect_ms_ = millis();
    client_addr_ = (addr != nullptr) ? addr : "";
    if (rx_mutex_ != nullptr && xSemaphoreTake(rx_mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        rx_buffer_.clear();
        xSemaphoreGive(rx_mutex_);
    }
    LOG_F("RidenBle: Client connected (%s, handle=%u)\r\n", client_addr_.c_str(), conn_handle);
}

void RidenBle::on_client_disconnect(uint16_t conn_handle, int reason)
{
    (void)reason;
    if (conn_handle != conn_handle_ && server_ != nullptr && server_->getConnectedCount() > 0) {
        LOG_F("RidenBle: Ignoring stale disconnect for handle=%u (active=%u)\r\n", conn_handle, conn_handle_);
        return;
    }
    LOG_F("RidenBle: Client disconnected (%s, handle=%u, reason=0x%x)\r\n", client_addr_.c_str(), conn_handle, reason);
    client_connected_ = false;
    conn_handle_ = 0xFFFF;
    client_addr_.clear();
    if (rx_mutex_ != nullptr && xSemaphoreTake(rx_mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        rx_buffer_.clear();
        xSemaphoreGive(rx_mutex_);
    }
    if (running_ && enabled_) {
        start_advertising();
    }
}

void RidenBle::on_passkey_display(uint32_t pin)
{
    LOG_F("RidenBle: Passkey requested -> %06u\r\n", pin);
    (void)pin;
}

void RidenBle::on_auth_complete(uint16_t conn_handle, bool encrypted, bool bonded, bool authenticated)
{
    (void)bonded;
    (void)authenticated;
    if (encrypted && server_ != nullptr) {
        // Request fast 15-20 ms connection interval (matching OpenOSC) with 4 s supervision timeout
        server_->updateConnParams(conn_handle, 12, 16, 0, 400);
    }
}

void RidenBle::on_rx_data(const uint8_t *data, size_t len)
{
    if (rx_mutex_ == nullptr || data == nullptr || len == 0) {
        return;
    }
    if (xSemaphoreTake(rx_mutex_, pdMS_TO_TICKS(20)) == pdTRUE) {
        if (rx_buffer_.size() + len > 512) {
            rx_buffer_.clear();
        }
        rx_buffer_.append(reinterpret_cast<const char *>(data), len);
        xSemaphoreGive(rx_mutex_);
    }
}

void RidenBle::send_tx(const char *data, size_t len)
{
    if (!running_ || !client_connected_ || tx_char_ == nullptr || data == nullptr || len == 0) {
        return;
    }
    uint16_t mtu = (server_ != nullptr && conn_handle_ != 0xFFFF)
                       ? server_->getPeerMTU(conn_handle_)
                       : 23;
    size_t chunk_max = (mtu > 23) ? (mtu - 3) : 20;
    if (chunk_max > 240) {
        chunk_max = 240;
    }

    size_t offset = 0;
    while (offset < len) {
        size_t n = len - offset;
        if (n > chunk_max) {
            n = chunk_max;
        }
        tx_char_->setValue(reinterpret_cast<const uint8_t *>(data + offset), n);
        tx_char_->notify();
        offset += n;
    }
}

void RidenBle::loop()
{
    if (!running_ || rx_mutex_ == nullptr) {
        return;
    }

    // Periodic stale-state & advertising watchdog (every 2 s)
    unsigned long now = millis();
    if (now - last_watchdog_ms_ >= 2000) {
        last_watchdog_ms_ = now;
        size_t conn_count = (server_ != nullptr) ? server_->getConnectedCount() : 0;
        if (client_connected_ && conn_count == 0) {
            LOG_LN("RidenBle: Watchdog cleared stale connected state");
            client_connected_ = false;
            conn_handle_ = 0xFFFF;
            client_addr_.clear();
            if (xSemaphoreTake(rx_mutex_, pdMS_TO_TICKS(20)) == pdTRUE) {
                rx_buffer_.clear();
                xSemaphoreGive(rx_mutex_);
            }
        }
        if (conn_count == 0 && enabled_) {
            NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
            if (adv != nullptr && !adv->isAdvertising()) {
                LOG_LN("RidenBle: Watchdog restarting stopped advertising");
                start_advertising();
            }
        }
    }

    if (!client_connected_) {
        return;
    }

    // Trigger SMP Security Request 250 ms after connect if PIN is enabled and link is not yet
    // encrypted. Matches OpenOSC's ble_gap_security_initiate() so Windows 11 Settings GUI and
    // Chrome Web Bluetooth actively open the OS PIN prompt instead of disconnecting (0x213).
    if (pin_ > 0 && !security_requested_ && server_ != nullptr && conn_handle_ != 0xFFFF &&
        (now - connect_ms_ >= 250)) {
        security_requested_ = true;
        NimBLEConnInfo ci = server_->getPeerInfoByHandle(conn_handle_);
        if (!ci.isEncrypted()) {
            NimBLEDevice::startSecurity(conn_handle_);
        }
    }

    std::string line;
    if (xSemaphoreTake(rx_mutex_, 0) == pdTRUE) {
        size_t pos = rx_buffer_.find_first_of("\r\n");
        if (pos != std::string::npos) {
            line = rx_buffer_.substr(0, pos);
            size_t next = pos + 1;
            while (next < rx_buffer_.size() && (rx_buffer_[next] == '\r' || rx_buffer_[next] == '\n')) {
                next++;
            }
            rx_buffer_.erase(0, next);
        }
        xSemaphoreGive(rx_mutex_);
    }

    if (line.empty()) {
        return;
    }

    char resp[WRITE_BUFFER_LENGTH];
    size_t resp_len = 0;
    if (scpi_.execute_external(line.c_str(), line.size(), resp, &resp_len, sizeof(resp)) && resp_len > 0) {
        send_tx(resp, resp_len);
    }
}

#endif // ESP32
