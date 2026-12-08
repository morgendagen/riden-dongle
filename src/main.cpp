// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#include <riden_config/riden_config.h>
#include <riden_http_server/riden_http_server.h>
#include <riden_logging/riden_logging.h>
#include <riden_modbus/riden_modbus.h>
#include <riden_modbus_bridge/riden_modbus_bridge.h>
#include <riden_scpi/riden_scpi.h>
#include <vxi11_server/rpc_bind_server.h>
#include <vxi11_server/vxi_server.h>
#include <scpi_bridge/scpi_bridge.h>
#ifdef ESP32
#include <riden_ble/riden_ble.h>
#endif

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <EEPROM.h>
#include <riden_compat.h>
#ifndef ESP32
#include <ESP8266WiFiGratuitous.h>
#include <coredecls.h>
#else
#include <esp_sntp.h>
#endif
#include <Ticker.h>
#include <WiFiManager.h>
#include <time.h>

#define NTP_SERVER "pool.ntp.org"

#ifdef MOCK_RIDEN
#define MODBUS_USE_SOFWARE_SERIAL
#endif

using namespace RidenDongle;

static Ticker led_ticker;
static char hostname[100];

static bool has_time = false;
static bool did_update_time = false;

static bool connected = false;

static RidenModbus riden_modbus;                      ///< The modbus server
static RidenScpi riden_scpi(riden_modbus);            ///< The raw socket server + the SCPI command handler
static RidenModbusBridge modbus_bridge(riden_modbus); ///< The modbus TCP server
static SCPI_handler scpi_handler(riden_scpi);         ///< The bridge from the vxi server to the SCPI command handler
static VXI_Server vxi_server(scpi_handler);           ///< The vxi server
static RPC_Bind_Server rpc_bind_server(vxi_server);   ///< The RPC_Bind_Server for the vxi server
#ifdef ESP32
static RidenBle riden_ble(riden_scpi);                ///< BLE Nordic UART Service SCPI server
static RidenHttpServer http_server(riden_modbus, riden_scpi, modbus_bridge, vxi_server, &riden_ble); ///< The web server
#else
static RidenHttpServer http_server(riden_modbus, riden_scpi, modbus_bridge, vxi_server); ///< The web server
#endif

/**
 * Invoked by led_ticker to flash the LED.
 */
static void tick();

/**
 *  Gets called when WiFiManager enters configuration mode.
 */
static void wifi_manager_config_mode_callback(WiFiManager *myWiFiManager);

/**
 * Connect to WiFi.
 *
 * Start WiFiManager access point if no WiFi credentials are found
 * or the WiFi module fails to connect.
 *
 * @param hostname Name to advertise as hostname and WiFiManager access point.
 */
static bool connect_wifi(const char *hostname);

/**
 * Invoked when time has been received from an NTP server.
 */
#ifdef ESP32
static void on_time_received(struct timeval *tv);
static String serial_rx_line;
static bool handle_serial_console();
#else
static void on_time_received();
#endif

void setup()
{
    pinMode(STATUS_LED_PIN, OUTPUT);
    led_ticker.attach(0.6, tick);

#if defined(ESP32) || defined(MODBUS_USE_SOFWARE_SERIAL)
    Serial.begin(115200);
    delay(500);
#endif

    riden_config.begin();

    // Wait for power supply firmware to boot
    unsigned long boot_delay_start = millis();
    while(!riden_modbus.begin()){
        if(millis() - boot_delay_start >= 5000L) break;
        delay(100);
    }

    // We need modbus initialised to read type and serial number
    if (riden_modbus.is_connected()) {
        uint32_t serial_number;
        riden_modbus.get_serial_number(serial_number);
        sprintf(hostname, "%s-%08u", riden_modbus.get_type().c_str(), serial_number);

        if (!connect_wifi(hostname)) {
            riden_restart();
            delay(1000);
        }

        riden_scpi.begin();
        modbus_bridge.begin();
        vxi_server.begin();
        rpc_bind_server.begin();
#ifdef ESP32
        riden_ble.begin(hostname);
#endif

        // turn off led
        led_ticker.detach();
        digitalWrite(STATUS_LED_PIN, HIGH);

        connected = true;
    } else {
        if (!connect_wifi(nullptr)) {
            riden_restart();
            delay(1000);
        }
        led_ticker.attach(0.1, tick);
        connected = false;
    }

    http_server.begin();
}

static bool connect_wifi(const char *hostname)
{
    LOG_LN("WiFi initializing");

    WiFiManager wifiManager;
    if (hostname != nullptr) {
        wifiManager.setHostname(hostname);
    }
    wifiManager.setDebugOutput(false);
    wifiManager.setAPCallback(wifi_manager_config_mode_callback);

    bool force_wifi_configuration = riden_config.get_and_reset_config_portal_on_boot();

    bool wifi_connected = false;
#ifdef ESP32
    wifiManager.setConfigPortalBlocking(false);
    if (force_wifi_configuration) {
        LOG_LN("WiFi starting configuration portal");
        wifi_connected = hostname != nullptr ? wifiManager.startConfigPortal(hostname) : wifiManager.startConfigPortal();
    } else {
        LOG_LN("WiFi auto-connecting");
        wifi_connected = hostname != nullptr ? wifiManager.autoConnect(hostname) : wifiManager.autoConnect();
    }
    if (!wifi_connected) {
        Serial.println("READY: WiFi portal active. Send: WIFI <ssid> <password> | WIFI STATUS | UART <rx> <tx> [baud] | HELP");
        while (WiFi.status() != WL_CONNECTED) {
            wifiManager.process();
            if (handle_serial_console()) {
                break;
            }
            delay(10);
        }
        wifi_connected = (WiFi.status() == WL_CONNECTED);
        if (wifi_connected) {
            wifiManager.stopConfigPortal();
            WiFi.mode(WIFI_STA);
        }
    }
#else
    if (force_wifi_configuration) {
        LOG_LN("WiFi starting configuration portal");
        wifi_connected = hostname != nullptr ? wifiManager.startConfigPortal(hostname) : wifiManager.startConfigPortal();
    } else {
        LOG_LN("WiFi auto-connecting");
        wifi_connected = hostname != nullptr ? wifiManager.autoConnect(hostname) : wifiManager.autoConnect();
    }
#endif
    if (wifi_connected) {

        LOG_F("WiFi SSID: %s\r\n", WiFi.SSID().c_str());
        LOG_F("IP: %s\r\n", WiFi.localIP().toString().c_str());

#ifndef ESP32
        experimental::ESP8266WiFiGratuitous::stationKeepAliveSetIntervalMs();
#endif
        if (hostname != nullptr) {
            if (!MDNS.begin(hostname)) {
                while (true) {
                    delay(100);
                }
            }
            String tz = riden_config.get_timezone_spec();
            if (tz.length() > 0) {
                // Get time via NTP
#ifdef ESP32
                sntp_set_time_sync_notification_cb(on_time_received);
                configTzTime(tz.c_str(), NTP_SERVER);
#else
                settimeofday_cb(on_time_received);
                configTime(tz.c_str(), NTP_SERVER);
#endif
            }
        }
        if (hostname != nullptr) {
            ArduinoOTA.setHostname(hostname);
        }
        ArduinoOTA.begin();
        MDNS.addServiceTxt("arduino", "tcp", "app_version", RidenDongle::version_string);
        if (RidenDongle::build_time != nullptr) {
            MDNS.addServiceTxt("arduino", "tcp", "build_date", RidenDongle::build_time);
        }
        MDNS.addServiceTxt("arduino", "tcp", "mac", WiFi.macAddress());
        LOG_LN("WiFi initialized");
    } else {
        LOG_LN("WiFi failed to initialize");
    }

    return wifi_connected;
}

void loop()
{
    if (connected) {
        if (has_time && !did_update_time) {
            LOG_LN("Setting PSU clock");
            // Read time and convert to local timezone
            time_t now;
            tm tm;
            time(&now);
            localtime_r(&now, &tm);

            riden_modbus.set_clock(tm);
            did_update_time = true;
        }

        riden_mdns_update();
        riden_modbus.loop();
        riden_scpi.loop();
        modbus_bridge.loop();
        rpc_bind_server.loop();
        vxi_server.loop();
#ifdef ESP32
        riden_ble.loop();
#endif
    }
    http_server.loop();
    ArduinoOTA.handle();
#ifdef ESP32
    handle_serial_console();
    delay(1); // Yield single-core ESP32-C3 CPU cleanly to BLE/Wi-Fi tasks
#endif
}

void tick()
{
    // Toggle led state
    int state = digitalRead(STATUS_LED_PIN);
    digitalWrite(STATUS_LED_PIN, !state);
}

void wifi_manager_config_mode_callback(WiFiManager *myWiFiManager)
{
    // entered config mode, make led toggle faster
    led_ticker.attach(0.2, tick);
}

#ifdef ESP32
void on_time_received(struct timeval *tv)
{
    (void)tv;
    LOG_LN("Time has been received");
    has_time = true;
}

static bool handle_serial_console()
{
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\r') continue;
        if (c != '\n') {
            if (serial_rx_line.length() < 256) serial_rx_line += c;
            continue;
        }
        String line = serial_rx_line;
        serial_rx_line = "";
        line.trim();
        if (line.length() == 0) continue;

        if (line.equalsIgnoreCase("HELP")) {
            Serial.println("Commands: WIFI <ssid> <password> | WIFI STATUS | WIFI RESET | UART <rx> <tx> [baud] | REBOOT");
        } else if (line.equalsIgnoreCase("WIFI STATUS")) {
            Serial.printf("STATUS connected=%d ssid=%s ip=%s rssi=%d rx=%d tx=%d baud=%u\r\n",
                          WiFi.status() == WL_CONNECTED ? 1 : 0,
                          WiFi.SSID().c_str(),
                          WiFi.localIP().toString().c_str(),
                          WiFi.RSSI(),
                          riden_config.get_uart_rx_pin(),
                          riden_config.get_uart_tx_pin(),
                          riden_config.get_uart_baudrate());
        } else if (line.equalsIgnoreCase("WIFI RESET")) {
            Serial.println("OK resetting WiFi credentials...");
            WiFi.disconnect(true, true);
            delay(300);
            riden_restart();
        } else if (line.equalsIgnoreCase("REBOOT")) {
            Serial.println("OK rebooting...");
            delay(200);
            riden_restart();
        } else if (line.startsWith("WIFI ") || line.startsWith("wifi ")) {
            String rest = line.substring(5);
            rest.trim();
            int sp = rest.indexOf(' ');
            String ssid = sp > 0 ? rest.substring(0, sp) : rest;
            String pass = sp > 0 ? rest.substring(sp + 1) : "";
            ssid.trim();
            pass.trim();
            if (ssid.length() == 0) {
                Serial.println("ERR usage: WIFI <ssid> <password>");
                continue;
            }
            Serial.printf("Connecting to SSID '%s'...\r\n", ssid.c_str());
            WiFi.mode(WIFI_STA);
            WiFi.persistent(true);
            WiFi.begin(ssid.c_str(), pass.c_str());
            unsigned long t0 = millis();
            while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000UL) {
                delay(200);
            }
            if (WiFi.status() == WL_CONNECTED) {
                Serial.printf("OK WIFI CONNECTED ip=%s rssi=%d\r\n",
                              WiFi.localIP().toString().c_str(), WiFi.RSSI());
                return true;
            } else {
                Serial.printf("ERR WIFI TIMEOUT status=%d\r\n", (int)WiFi.status());
            }
        } else if (line.startsWith("UART ") || line.startsWith("uart ")) {
            int rx = -1, tx = -1;
            unsigned long baud = riden_config.get_uart_baudrate();
            int n = sscanf(line.c_str() + 5, "%d %d %lu", &rx, &tx, &baud);
            if (n >= 2 && rx >= 0 && rx <= 21 && tx >= 0 && tx <= 21) {
                riden_config.set_uart_rx_pin((int8_t)rx);
                riden_config.set_uart_tx_pin((int8_t)tx);
                if (n >= 3) riden_config.set_uart_baudrate((uint32_t)baud);
                riden_config.commit();
                Serial.printf("OK UART rx=%d tx=%d baud=%u (send REBOOT to apply)\r\n",
                              rx, tx, (unsigned)baud);
            } else {
                Serial.println("ERR usage: UART <rx_gpio> <tx_gpio> [baud]");
            }
        } else {
            Serial.println("ERR unknown command (send HELP)");
        }
    }
    return false;
}
#else
void on_time_received()
{
    LOG_LN("Time has been received");
    has_time = true;
}
#endif
