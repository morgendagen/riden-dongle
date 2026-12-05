// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#pragma once

#include <Arduino.h>

#ifndef STATUS_LED_PIN
#ifdef ESP32
#define STATUS_LED_PIN 8
#else
#define STATUS_LED_PIN LED_BUILTIN
#endif
#endif

#ifdef ESP32
#include <ESPmDNS.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>

using RidenWebServer = WebServer;

#ifndef MODBUS_RX
#define MODBUS_RX 20
#endif
#ifndef MODBUS_TX
#define MODBUS_TX 21
#endif

inline bool riden_mdns_is_running() { return true; }
inline void riden_mdns_update() {}
inline void riden_mdns_add_service(const char *service, const char *proto, uint16_t port, const char *txt_key, const char *txt_val)
{
    MDNS.addService(service, proto, port);
    if (txt_key != nullptr && txt_val != nullptr) {
        MDNS.addServiceTxt(service, proto, txt_key, txt_val);
    }
}
inline void riden_mdns_add_service(const char *service, const char *proto, uint16_t port, const char *txt_key, uint32_t txt_val)
{
    MDNS.addService(service, proto, port);
    if (txt_key != nullptr) {
        MDNS.addServiceTxt(service, proto, txt_key, String(txt_val));
    }
}
inline void riden_restart() { ESP.restart(); }
inline String riden_update_error_string() { return String(Update.errorString()); }
inline bool riden_ip_is_set(const IPAddress &ip) { return ip != IPAddress(0, 0, 0, 0); }
inline void riden_udp_stop_all() {}

#else // ESP8266

#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>

using RidenWebServer = ESP8266WebServer;

#ifndef MODBUS_RX
#define MODBUS_RX -1
#endif
#ifndef MODBUS_TX
#define MODBUS_TX -1
#endif

inline bool riden_mdns_is_running() { return MDNS.isRunning(); }
inline void riden_mdns_update() { MDNS.update(); }
inline void riden_mdns_add_service(const char *service, const char *proto, uint16_t port, const char *txt_key, const char *txt_val)
{
    auto h = MDNS.addService(NULL, service, proto, port);
    if (txt_key != nullptr && txt_val != nullptr) {
        MDNS.addServiceTxt(h, txt_key, txt_val);
    }
}
inline void riden_mdns_add_service(const char *service, const char *proto, uint16_t port, const char *txt_key, uint32_t txt_val)
{
    auto h = MDNS.addService(NULL, service, proto, port);
    if (txt_key != nullptr) {
        MDNS.addServiceTxt(h, txt_key, txt_val);
    }
}
inline void riden_restart() { ESP.reset(); }
inline String riden_update_error_string() { return Update.getErrorString(); }
inline bool riden_ip_is_set(const IPAddress &ip) { return ip.isSet(); }
inline void riden_udp_stop_all() { WiFiUDP::stopAll(); }

#endif
