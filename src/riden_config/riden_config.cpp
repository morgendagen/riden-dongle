// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#include "timezones.h"
#include <riden_compat.h>
#include <riden_config/riden_config.h>
#include <riden_logging/riden_logging.h>

#include <EEPROM.h>

#define MAGIC "RD"
#define CURRENT_CONFIG_VERSION 3

using namespace RidenDongle;

// NOTE: This struct must never change
struct RidenConfigHeader {
    char magic[sizeof(MAGIC)];
    uint8_t config_version;
};

// V1 Configuration Struct
struct RidenConfigStructV1 {
    RidenConfigHeader header;
    char tz_name[100];
    bool config_portal_on_boot;
};

// V2 Configuration Struct
struct RidenConfigStructV2 {
    RidenConfigHeader header;
    char tz_name[100];
    bool config_portal_on_boot;
    uint32_t uart_baudrate;
};

// V3 Configuration Struct
struct RidenConfigStructV3 {
    RidenConfigHeader header;
    char tz_name[100];
    bool config_portal_on_boot;
    uint32_t uart_baudrate;
    int8_t uart_rx_pin;
    int8_t uart_tx_pin;
};

#define STRINGIZER(arg) #arg
#define STR_VALUE(arg) STRINGIZER(arg)

const char *RidenDongle::version_string = STR_VALUE(BUILD_VERSION);
#ifdef BUILD_TIME
const char *RidenDongle::build_time = STR_VALUE(BUILD_TIME);
#else
const char *RidenDongle::build_time = nullptr;
#endif

bool RidenConfig::begin()
{
#ifdef MOCK_RIDEN
    return true;
#else
    uart_rx_pin = MODBUS_RX;
    uart_tx_pin = MODBUS_TX;
    EEPROM.begin(512);
    RidenConfigHeader header{0};
    EEPROM.get(0, header);
    bool success = false;
    if (memcmp(header.magic, "RD", sizeof(MAGIC)) == 0) {
        switch (header.config_version) {
        case 1: {
            RidenConfigStructV1 config;
            EEPROM.get(0, config);
            tz_name = config.tz_name;
            config_portal_on_boot = config.config_portal_on_boot;
            success = true;
            break;
        }
        case 2: {
            RidenConfigStructV2 config;
            EEPROM.get(0, config);
            tz_name = config.tz_name;
            config_portal_on_boot = config.config_portal_on_boot;
            uart_baudrate = config.uart_baudrate;
            success = true;
            break;
        }
        case 3: {
            RidenConfigStructV3 config;
            EEPROM.get(0, config);
            tz_name = config.tz_name;
            config_portal_on_boot = config.config_portal_on_boot;
            uart_baudrate = config.uart_baudrate;
            uart_rx_pin = config.uart_rx_pin;
            uart_tx_pin = config.uart_tx_pin;
            success = true;
            break;
        }
        default:
            success = false;
        }
    }
    if (!success) {
        LOG_LN("RidenConfig: Incorrect magic");
        // Creating a default config
        success = commit();
    }
    if (success) {
        LOG_F("Loaded configuration\r\n");
        LOG_F("\tTimezone: %s\r\n", tz_name.c_str());
        LOG_F("\tPortal on boot: %s\r\n", (config_portal_on_boot) ? "Yes" : "No");
        LOG_F("\tUART baudrate: %u\r\n", uart_baudrate);
    }

    return success;
#endif
}

void RidenConfig::set_timezone_name(String tz_name)
{
    this->tz_name = tz_name;
}

String RidenConfig::get_timezone_name()
{
    return tz_name;
}

String RidenConfig::get_timezone_spec()
{
    for (int i = 0; i < get_number_of_timezones(); i++) {
        Timezone timezone = TIMEZONES[i];
        if (tz_name.compareTo(timezone.name) == 0) {
            return timezone.tz;
        }
    }
    return "";
}

int RidenConfig::get_number_of_timezones()
{
    return NOF_TIMEZONES;
}

const Timezone &RidenConfig::get_timezone(int index)
{
    return TIMEZONES[index];
}

void RidenConfig::set_config_portal_on_boot()
{
    config_portal_on_boot = true;
}

bool RidenConfig::get_and_reset_config_portal_on_boot()
{
    if (config_portal_on_boot) {
        config_portal_on_boot = false;
        commit();
        return true;
    }
    return false;
}

uint32_t RidenConfig::get_uart_baudrate()
{
    return uart_baudrate;
}

void RidenConfig::set_uart_baudrate(uint32_t baudrate)
{
    this->uart_baudrate = baudrate;
}

int8_t RidenConfig::get_uart_rx_pin()
{
    return uart_rx_pin;
}

void RidenConfig::set_uart_rx_pin(int8_t pin)
{
    this->uart_rx_pin = pin;
}

int8_t RidenConfig::get_uart_tx_pin()
{
    return uart_tx_pin;
}

void RidenConfig::set_uart_tx_pin(int8_t pin)
{
    this->uart_tx_pin = pin;
}

bool RidenConfig::commit()
{
#ifdef MOCK_RIDEN
    return true;
#else
    RidenConfigStructV3 config;
    memcpy(config.header.magic, MAGIC, sizeof(MAGIC));
    config.header.config_version = CURRENT_CONFIG_VERSION;
    strcpy(config.tz_name, tz_name.c_str());
    config.config_portal_on_boot = config_portal_on_boot;
    config.uart_baudrate = uart_baudrate;
    config.uart_rx_pin = uart_rx_pin;
    config.uart_tx_pin = uart_tx_pin;
    LOG_F("Saving configuration (%u bytes)\r\n", sizeof(config));
    LOG_F("\tTimezone: %s\r\n", config.tz_name);
    LOG_F("\tPortal on boot: %s\r\n", (config.config_portal_on_boot) ? "Yes" : "No");
    LOG_F("\tUART baudrate: %u\r\n", config.uart_baudrate);
    LOG_F("\tUART RX/TX pins: %d / %d\r\n", config.uart_rx_pin, config.uart_tx_pin);
    EEPROM.put(0, config);
    bool success = EEPROM.commit();
    if (success) {
        LOG_LN("RidenConfig: Saved configuration");
    } else {
        LOG_LN("RidenConfig: Failed to save configuration");
    }
    return success;
#endif
}

RidenConfig RidenDongle::riden_config;
