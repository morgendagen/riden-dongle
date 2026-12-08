// SPDX-FileCopyrightText: 2026 Riden Dongle Contributors
//
// SPDX-License-Identifier: MIT

#pragma once

#ifdef ESP32

#include <Arduino.h>
#include <riden_scpi/riden_scpi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <string>

// Standard Nordic UART Service (NUS) UUIDs (same transport as OpenOSC ESP32-C3 module)
#define RIDEN_BLE_NUS_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define RIDEN_BLE_NUS_RX_CHAR_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define RIDEN_BLE_NUS_TX_CHAR_UUID "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

class NimBLEServer;
class NimBLECharacteristic;

namespace RidenDongle
{

class RidenBle
{
  public:
    explicit RidenBle(RidenScpi &scpi);

    bool begin(const char *default_name);
    void reconfigure(bool enabled, const char *name, uint32_t pin);
    void loop();

    bool is_enabled() const { return enabled_; }
    bool is_running() const { return running_; }
    bool is_client_connected() const { return client_connected_; }
    const char *get_device_name() const { return device_name_.c_str(); }
    const char *get_client_address() const { return client_addr_.c_str(); }
    uint32_t get_pin() const { return pin_; }
    void disconnect_client();
    void clear_bonds();

    // Internal callbacks invoked from NimBLE host task
    void on_client_connect(uint16_t conn_handle, const char *addr);
    void on_client_disconnect(uint16_t conn_handle, int reason);
    void on_auth_complete(uint16_t conn_handle, bool encrypted, bool bonded, bool authenticated);
    void on_passkey_display(uint32_t pin);
    void on_rx_data(const uint8_t *data, size_t len);

  private:
    void start_stack(bool clear_bonds);
    void stop_stack();
    void start_advertising();
    void send_tx(const char *data, size_t len);

    RidenScpi &scpi_;
    NimBLEServer *server_ = nullptr;
    NimBLECharacteristic *tx_char_ = nullptr;
    NimBLECharacteristic *rx_char_ = nullptr;

    bool enabled_ = false;
    bool running_ = false;
    bool client_connected_ = false;
    bool security_requested_ = false;
    uint16_t conn_handle_ = 0xFFFF;
    uint32_t pin_ = 0;
    unsigned long connect_ms_ = 0;
    unsigned long last_watchdog_ms_ = 0;
    std::string default_name_ = "Riden-Dongle";
    std::string device_name_ = "Riden-Dongle";
    std::string client_addr_;

    SemaphoreHandle_t rx_mutex_ = nullptr;
    std::string rx_buffer_;
};

} // namespace RidenDongle

#endif // ESP32
