// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#pragma once

#include <Arduino.h>

namespace RidenDongle
{

struct Timezone {
    const char *name;
    const char *tz;
};

extern const char *version_string;
extern const char *build_time;

class RidenConfig
{
  public:
    bool begin();
    bool commit();
    void set_timezone_name(String tz_name);
    String get_timezone_name();
    String get_timezone_spec();
    int get_number_of_timezones();
    const Timezone &get_timezone(int index);
    void set_config_portal_on_boot();
    bool get_and_reset_config_portal_on_boot();
    uint32_t get_uart_baudrate();
    void set_uart_baudrate(uint32_t baudrate);
    int8_t get_uart_rx_pin();
    void set_uart_rx_pin(int8_t pin);
    int8_t get_uart_tx_pin();
    void set_uart_tx_pin(int8_t pin);
    bool get_ble_enabled();
    void set_ble_enabled(bool enabled);
    uint32_t get_ble_pin();
    void set_ble_pin(uint32_t pin);
    String get_ble_name();
    void set_ble_name(String name);

  private:
    String tz_name = "";
    bool config_portal_on_boot = false;
    uint32_t uart_baudrate = DEFAULT_UART_BAUDRATE;
    int8_t uart_rx_pin = -1;
    int8_t uart_tx_pin = -1;
    bool ble_enabled = false;
    uint32_t ble_pin = 0;
    String ble_name = "";
};

extern RidenConfig riden_config;

} // namespace RidenDongle
