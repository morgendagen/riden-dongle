// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#include "http_static.h"
#include <riden_config/riden_config.h>
#include <riden_http_server/riden_http_server.h>
#include <riden_logging/riden_logging.h>
#include <vxi11_server/vxi_server.h>

#include <riden_compat.h>
#include <TinyTemplateEngineMemoryReader.h>
#include <list>

using namespace RidenDongle;

static const String scpi_protocol = "SCPI RAW";
static const String modbustcp_protocol = "Modbus TCP";
static const String vxi11_protocol = "VXI-11";
#ifdef ESP32
static const String ble_protocol = "BLE NUS";
#endif
static const std::list<uint32_t> uart_baudrates = {
    9600,
    19200,
    38400,
    57600,
    115200,
    230400,
    250000,
    460800,
    921600,
    1000000,
};

static String voltage_to_string(double voltage)
{
    if (voltage < 1) {
        return String(voltage * 1000, 0) + " mV";
    } else {
        return String(voltage, 3) + " V";
    }
}

static String current_to_string(double current)
{
    if (current < 1) {
        return String(current * 1000, 0) + " mA";
    } else {
        return String(current, 3) + " A";
    }
}

static String power_to_string(double power)
{
    if (power < 1) {
        return String(power * 1000, 0) + " mW";
    } else {
        return String(power, 3) + " W";
    }
}

static String protection_to_string(Protection protection)
{
    switch (protection) {
    case Protection::OVP:
        return "OVP";
    case Protection::OCP:
        return "OCP";
    default:
        return "None";
    }
}

static String outputmode_to_string(OutputMode output_mode)
{
    switch (output_mode) {
    case OutputMode::CONSTANT_VOLTAGE:
        return "Constant Voltage";
    case OutputMode::CONSTANT_CURRENT:
        return "Constant Current";
    default:
        return "Unknown";
    }
}

static String language_to_string(uint16_t language_id)
{
    String language;
    switch (language_id) {
    case 0:
        language = "English";
        break;
    case 1:
        language = "Chinese";
        break;
    case 2:
        language = "German";
        break;
    case 3:
        language = "French";
        break;
    case 4:
        language = "Russian";
        break;
    default:
        language = "Unknown (" + String(language_id, 10) + ")";
        break;
    }
    return language;
}

bool RidenHttpServer::begin()
{
    server.on("/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_root_get, this));
    server.on("/psu/", HTTP_GET, std::bind(&RidenHttpServer::handle_psu_get, this));
    server.on("/config/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_config_get, this));
    server.on("/config/", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_config_post, this));
    server.on("/control/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_control_get, this));
    server.on("/status", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_status_get, this));
    server.on("/set_i", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_set_i, this));
    server.on("/set_i_range", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_set_i_range, this));
    server.on("/set_v", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_set_v, this));
    server.on("/toggle_out", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_toggle_out, this));
    server.on("/disconnect_client/", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_disconnect_client_post, this));
#ifdef ESP32
    server.on("/ble/clear_bonds/", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_ble_clear_bonds_post, this));
#endif
    server.on("/reboot/dongle/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_reboot_dongle_get, this));
    server.on("/firmware/update/", HTTPMethod::HTTP_POST,
              std::bind(&RidenHttpServer::finish_firmware_update_post, this),
              std::bind(&RidenHttpServer::handle_firmware_update_post, this));
    server.on("/lxi/identification", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_lxi_identification, this));
    server.on("/qps/modbus/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_modbus_qps, this));
    server.onNotFound(std::bind(&RidenHttpServer::handle_not_found, this));
    server.begin(port());

    if (riden_mdns_is_running() && modbus.is_connected()) {
        riden_mdns_add_service("lxi", "tcp", port(), "path", "/"); // allows discovery by lxi-tools
        riden_mdns_add_service("http", "tcp", port(), "path", "/");
    }

    return true;
}

void RidenHttpServer::loop(void)
{
    server.handleClient();
}

uint16_t RidenHttpServer::port()
{
    return HTTP_RAW_PORT;
}

void RidenHttpServer::handle_root_get()
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", HTML_HEADER);
    if (modbus.is_connected()) {
        send_dongle_info();
        send_power_supply_info();
        send_network_info();
        send_services();
        send_connected_clients();
    } else {
        server.sendContent_P(HTML_NO_CONNECTION_BODY);
    }
    server.sendContent_P(HTML_FOOTER);
    server.sendContent("");
}

void RidenHttpServer::handle_psu_get()
{
    AllValues all_values;

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", HTML_HEADER);
    if (modbus.is_connected() && modbus.get_all_values(all_values)) {
        server.sendContent("        <div class='box'>");
        server.sendContent("            <a style='float:right' href='.'>Refresh</a><h2>Power Supply Details</h2>");
        server.sendContent("            <table class='info'>");
        server.sendContent("                <tbody>");
        send_info_row("Output", all_values.output_on ? "On" : "Off");
        send_info_row("Set", voltage_to_string(all_values.voltage_set) + " / " + current_to_string(all_values.current_set));
        send_info_row("Out",
                      voltage_to_string(all_values.voltage_out) + " / " + current_to_string(all_values.current_out) + " / " + power_to_string(all_values.power_out));
        send_info_row("Protection", protection_to_string(all_values.protection));
        send_info_row("Output Mode", outputmode_to_string(all_values.output_mode));
        send_info_row("Current Range", String(all_values.current_range, 10));
        send_info_row("Battery Mode", all_values.is_battery_mode ? "Yes" : "No");
        send_info_row("Voltage Battery", voltage_to_string(all_values.voltage_battery));
        send_info_row("Ah", String(all_values.ah, 3) + " Ah");
        send_info_row("Wh", String(all_values.wh, 3) + " Wh");
        server.sendContent("                </tbody>");
        server.sendContent("            </table>");
        server.sendContent("        </div>");

        server.sendContent("        <div class='box'>");
        server.sendContent("            <h2>Environment</h2>");
        server.sendContent("            <table class='info'>");
        server.sendContent("                <tbody>");
        send_info_row("Voltage In", voltage_to_string(all_values.voltage_in));
        send_info_row("System Temperature", String(all_values.system_temperature_celsius, 0) + "&deg;C" + " / " + String(all_values.system_temperature_fahrenheit, 0) + "&deg;F");
        send_info_row("Probe Temperature", String(all_values.probe_temperature_celsius, 0) + "&deg;C" + " / " + String(all_values.probe_temperature_fahrenheit, 0) + "&deg;F");
        server.sendContent("                </tbody>");
        server.sendContent("            </table>");
        server.sendContent("        </div>");

        server.sendContent("        <div class='box'>");
        server.sendContent("            <h2>Settings</h2>");
        server.sendContent("            <table class='info'>");
        server.sendContent("                <tbody>");
        send_info_row("Keypad Locked", all_values.keypad_locked ? "Yes" : "No");
        char clock_string[20];
        sprintf(clock_string, "%04u-%02u-%02u %02u:%02u:%02u",
                all_values.clock.tm_year + 1900,
                all_values.clock.tm_mon + 1,
                all_values.clock.tm_mday,
                all_values.clock.tm_hour,
                all_values.clock.tm_min,
                all_values.clock.tm_sec);
        send_info_row("Time", clock_string);
        send_info_row("Take OK", all_values.is_take_ok ? "Yes" : "No");
        send_info_row("Take Out", all_values.is_take_out ? "Yes" : "No");
        send_info_row("Power on boot", all_values.is_power_on_boot ? "Yes" : "No");
        send_info_row("Buzzer enabled", all_values.is_buzzer_enabled ? "Yes" : "No");
        send_info_row("Logo", all_values.is_logo ? "Yes" : "No");
        send_info_row("Language", language_to_string(all_values.language));
        send_info_row("Brightness", String(all_values.brightness, 10));
        server.sendContent("                </tbody>");
        server.sendContent("            </table>");
        server.sendContent("        </div>");

        server.sendContent("        <div class='box'>");
        server.sendContent("            <h2>Calibration</h2>");
        server.sendContent("            <table class='info'>");
        server.sendContent("                <tbody>");
        send_info_row("V_OUT_ZERO", String(all_values.calibration.V_OUT_ZERO, 10));
        send_info_row("V_OUT_SCALE", String(all_values.calibration.V_OUT_SCALE, 10));
        send_info_row("V_BACK_ZERO", String(all_values.calibration.V_BACK_ZERO, 10));
        send_info_row("V_BACK_SCALE", String(all_values.calibration.V_BACK_SCALE, 10));
        send_info_row("I_OUT_ZERO", String(all_values.calibration.I_OUT_ZERO, 10));
        send_info_row("I_OUT_SCALE", String(all_values.calibration.I_OUT_SCALE, 10));
        send_info_row("I_BACK_ZERO", String(all_values.calibration.I_BACK_ZERO, 10));
        send_info_row("I_BACK_SCALE", String(all_values.calibration.I_BACK_SCALE, 10));
        server.sendContent("                </tbody>");
        server.sendContent("            </table>");
        server.sendContent("        </div>");

        server.sendContent("        <div class='box'>");
        server.sendContent("            <h2>Presets</h2>");
        server.sendContent("            <table class='info'>");
        server.sendContent("                <tbody>");
        for (int preset = 0; preset < NUMBER_OF_PRESETS; preset++) {
            server.sendContent("<tr><th colspan='2' style='text-align:left'>Preset " + String(preset + 1, 10) + " (M" + String(preset + 1, 10) + ")" + "</th></tr>");
            send_info_row("Preset Voltage", voltage_to_string(all_values.presets[preset].voltage));
            send_info_row("Preset Current", current_to_string(all_values.presets[preset].current));
            send_info_row("Preset OVP", voltage_to_string(all_values.presets[preset].over_voltage_protection));
            send_info_row("Preset OCP", current_to_string(all_values.presets[preset].over_current_protection));
        }
        server.sendContent("                </tbody>");
        server.sendContent("            </table>");
        server.sendContent("        </div>");
    } else {
        server.sendContent_P(HTML_NO_CONNECTION_BODY);
    }
    server.sendContent_P(HTML_FOOTER);
    server.sendContent("");
}

void RidenHttpServer::handle_config_get()
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", HTML_HEADER);
    server.sendContent_P(HTML_CONFIG_BODY_1);
    String configured_tz = riden_config.get_timezone_name();
    for (int i = 0; i < riden_config.get_number_of_timezones(); i++) {
        const Timezone &timezone = riden_config.get_timezone(i);
        String name = timezone.name;
        if (name == configured_tz) {
            server.sendContent("<option value='" + name + "' selected>" + name + "</option>");
        } else {
            server.sendContent("<option value='" + name + "'>" + name + "</option>");
        }
    }
    server.sendContent_P(HTML_CONFIG_BODY_2);
    uint32_t uart_baudrate = riden_config.get_uart_baudrate();
    for (uint32_t option : uart_baudrates) {
        String option_string(option, 10);
        if (option == uart_baudrate) {
            server.sendContent("<option value='" + option_string + "' selected>" + option_string + "</option>");
        } else {
            server.sendContent("<option value='" + option_string + "'>" + option_string + "</option>");
        }
    }
#ifdef ESP32
    server.sendContent("</select></td></tr>");
    server.sendContent("<tr><th>UART RX Pin (GPIO)</th><td><input type='number' name='uart_rx_pin' min='0' max='21' value='" + String(riden_config.get_uart_rx_pin()) + "'></td></tr>");
    server.sendContent("<tr><th>UART TX Pin (GPIO)</th><td><input type='number' name='uart_tx_pin' min='0' max='21' value='" + String(riden_config.get_uart_tx_pin()) + "'></td></tr>");
    bool ble_en = riden_config.get_ble_enabled();
    String ble_name = riden_config.get_ble_name();
    ble_name.replace("'", "&#39;");
    ble_name.replace("<", "&lt;");
    ble_name.replace(">", "&gt;");
    uint32_t ble_pin = riden_config.get_ble_pin();
    server.sendContent(String("<tr><th>BLE SCPI (Nordic UART)</th><td><select name='ble_enabled'><option value='0'") +
                       (ble_en ? "" : " selected") + ">Disabled</option><option value='1'" +
                       (ble_en ? " selected" : "") + ">Enabled</option></select></td></tr>");
    server.sendContent("<tr><th>BLE Device Name</th><td><input type='text' name='ble_name' maxlength='29' placeholder='Default (hostname)' value='" + ble_name + "'></td></tr>");
    server.sendContent("<tr><th>BLE Pairing PIN</th><td><input type='number' name='ble_pin' min='0' max='999999' placeholder='0 (no PIN)' value='" + String(ble_pin) + "'></td></tr>");
    server.sendContent("<tr><th></th><td><input type='submit' value='Save'></td></tr></tbody></table></div></form>");
    server.sendContent("<form method='post' action='/ble/clear_bonds/'><div class='box'><h2>Bluetooth LE Pairing</h2><table class='info'><tbody><tr><th>Stored Bonds</th><td><input type='submit' value='Clear BLE Bonds'></td></tr></tbody></table></div></form>");
    server.sendContent("<form method='post' action='/firmware/update/' enctype='multipart/form-data'><div class='box'><h2>Firmware Update</h2><table class='info'><tbody><tr><th>Firmware .bin file</th><td><input type='file' name='firmware' accept='.bin'></td></tr><tr><th></th><td><input type='submit' value='Update'></td></tr></tbody></table></div></form>");
    server.sendContent("<div class='box danger'><h2>Danger Zone</h2><a href='/reboot/dongle/'>Reboot Dongle</a><br><a href='/reboot/dongle/?config_portal=true'>Reboot Dongle to Web Configuration Portal</a><br></div>");
#else
    server.sendContent_P(HTML_CONFIG_BODY_3);
#endif
    server.sendContent_P(HTML_FOOTER);
    server.sendContent("");
}

void RidenHttpServer::handle_config_post()
{
    String tz = server.arg("timezone");
    String uart_baudrate_string = server.arg("uart_baudrate");
    uint32_t uart_baudrate = std::strtoull(uart_baudrate_string.c_str(), nullptr, 10);
    LOG_F("Selected timezone: %s\r\n", tz.c_str());
    LOG_F("Selected baudrate: %u\r\n", uart_baudrate);
    riden_config.set_timezone_name(tz);
    riden_config.set_uart_baudrate(uart_baudrate);
#ifdef ESP32
    if (server.hasArg("uart_rx_pin") && server.hasArg("uart_tx_pin")) {
        int8_t rx_pin = (int8_t)std::strtol(server.arg("uart_rx_pin").c_str(), nullptr, 10);
        int8_t tx_pin = (int8_t)std::strtol(server.arg("uart_tx_pin").c_str(), nullptr, 10);
        LOG_F("Selected UART RX/TX pins: %d / %d\r\n", rx_pin, tx_pin);
        riden_config.set_uart_rx_pin(rx_pin);
        riden_config.set_uart_tx_pin(tx_pin);
    }
    if (server.hasArg("ble_enabled")) {
        bool ble_en = server.arg("ble_enabled") == "1" || server.arg("ble_enabled") == "true";
        String ble_name = server.arg("ble_name");
        ble_name.trim();
        uint32_t ble_pin = server.hasArg("ble_pin") ? (uint32_t)std::strtoul(server.arg("ble_pin").c_str(), nullptr, 10) : 0;
        riden_config.set_ble_enabled(ble_en);
        riden_config.set_ble_name(ble_name);
        riden_config.set_ble_pin(ble_pin);
        if (ble != nullptr) {
            ble->reconfigure(ble_en, ble_name.c_str(), ble_pin);
        }
    }
#endif
    riden_config.commit();

    send_redirect_self();
}

void RidenHttpServer::handle_firmware_update_post()
{
    HTTPUpload &upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        // if(_debug) Serial.setDebugOutput(true);
        riden_udp_stop_all();
#ifdef ESP32
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.end();
        }
#else
        uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
        if (!Update.begin(maxSketchSpace)) { // start with max available size
            Update.end();
        }
#endif
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        Update.end(true);
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.end();
    }
    yield();
}

void RidenHttpServer::finish_firmware_update_post()
{
    if (Update.hasError()) {
        server.client().setNoDelay(true);
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html", HTML_HEADER);
        server.sendContent_P(HTML_DONGLE_UPDATE_1);
        server.sendContent(riden_update_error_string());
        server.sendContent_P(HTML_DONGLE_UPDATE_2);
        server.sendContent_P(HTML_FOOTER);
        server.sendContent("");
    } else {
        server.client().setNoDelay(true);
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html", HTML_HEADER);
        server.sendContent_P(HTML_REBOOTING_DONGLE_UPDATE_BODY);
        server.sendContent_P(HTML_FOOTER);
        server.sendContent("");
        delay(100);
        server.client().stop();
        ESP.restart();
    }
}

void RidenHttpServer::handle_disconnect_client_post()
{
    String ip_string = server.arg("ip");
    String protocol = server.arg("protocol");
#ifdef ESP32
    if (protocol == ble_protocol && ble != nullptr) {
        ble->disconnect_client();
        send_redirect_root();
        return;
    }
#endif
    IPAddress ip;
    if (ip.fromString(ip_string)) {
        if (protocol == scpi_protocol) {
            scpi.disconnect_client(ip);
        } else if (protocol == modbustcp_protocol) {
            bridge.disconnect_client(ip);
        } else if (protocol == vxi11_protocol) {
            vxi_server.disconnect_client(ip);
        }
    }

    send_redirect_root();
}

#ifdef ESP32
void RidenHttpServer::handle_ble_clear_bonds_post()
{
    if (ble != nullptr) {
        ble->clear_bonds();
    }
    server.sendHeader("Location", "/config/");
    server.send(303);
}
#endif

void RidenHttpServer::handle_reboot_dongle_get()
{
    String config_arg = server.arg("config_portal");

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", HTML_HEADER);
    if (config_arg == "true") {
        riden_config.set_config_portal_on_boot();
        riden_config.commit();
        server.sendContent_P(HTML_REBOOTING_DONGLE_CONFIG_PORTAL_BODY_1);
        server.sendContent(WiFi.getHostname());
        server.sendContent_P(HTML_REBOOTING_DONGLE_CONFIG_PORTAL_BODY_2);
    } else {
        server.sendContent_P(HTML_REBOOTING_DONGLE_BODY);
    }
    server.sendContent_P(HTML_FOOTER);
    server.sendContent("");
    delay(500);
    riden_restart();
    delay(1000);
}

void RidenHttpServer::handle_control_get(void)
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", HTML_HEADER);
    server.sendContent_P(HTML_CONTROL_BODY);
    server.sendContent_P(HTML_FOOTER);
    server.sendContent("");
}

void RidenHttpServer::handle_status_get(void)
{
    AllValues all_values;
    // get a subset of the values, reading in bulk to be fast
    // Make sure this is below 800ms, because otherwise the graph will suffer
    if (modbus.is_connected() && modbus.get_all_values(all_values, true)) {
        String s = "{";
        s += "\"out_on\": " + String(all_values.output_on ? "true" : "false");
        s += ",\"set_v\": " + String(all_values.voltage_set, 3);
        s += ",\"set_c\": " + String(all_values.current_set, 3);
        s += ",\"out_v\": " + String(all_values.voltage_out, 3);
        s += ",\"out_c\": " + String(all_values.current_out, 3);
        s += ",\"batt_mode\": " + String(all_values.is_battery_mode ? "true" : "false");
        s += ",\"cvmode\": " + String(all_values.output_mode == OutputMode::CONSTANT_VOLTAGE ? "true" : "false");
        s += ",\"prot\": \"" + protection_to_string(all_values.protection) + "\"";
        s += ",\"batt_v\": " + String(all_values.voltage_battery, 3);
        if (all_values.probe_temperature_celsius < -50.0) {
            s += ",\"ext_t_c\": null";
        } else {
            s += ",\"ext_t_c\": " + String(all_values.probe_temperature_celsius, 2);
        }
        s += ",\"int_t_c\": " + String(all_values.system_temperature_celsius, 2);
        s += ",\"ah\": " + String(all_values.ah, 3);
        s += ",\"wh\": " + String(all_values.wh, 3);
        s += ",\"max_v\": " + String(modbus.get_max_voltage(), 3);
        s += ",\"max_c\": " + String(modbus.get_max_current(), 3);
        s += ",\"i_range\": " + String(all_values.current_range);
        s += ",\"range_button\": " + String(modbus.supports_current_ranges() ? "true" : "false");
        if (modbus.supports_current_ranges()) {
            s += ",\"ranges\": [\"" + String(modbus.get_current_range_label(0)) + "\",\"" + String(modbus.get_current_range_label(1)) + "\"]";
        }
        s += ",\"precision\": " + String(modbus.get_precision());
        s += "}";
        server.send(200, "application/json", s);
    } else {
        server.send(500, "text/plain", "Not connected to power supply");
    }
    server.sendContent("");
}

void RidenHttpServer::handle_set_i()
{
    String s = server.arg("plain");
    double v = std::strtod(s.c_str(), nullptr);
    if (modbus.is_connected() && modbus.set_current_set(v)) {
        server.send(200, "text/plain", "OK");
    } else {
        server.send(500, "text/plain", "Failed to set");
    }
}

void RidenHttpServer::handle_set_i_range()
{
    String s = server.arg("plain");
    uint16_t range = (uint16_t)strtoul(s.c_str(), nullptr, 10); // 0 = 6A, 1 = 12A
    if (modbus.is_connected() && modbus.set_current_range(range)) {
        server.send(200, "text/plain", "OK");
    } else {
        server.send(500, "text/plain", "Failed to set");
    }
}

void RidenHttpServer::handle_set_v()
{
    String s = server.arg("plain");
    double v = std::strtod(s.c_str(), nullptr);
    if (modbus.is_connected() && modbus.set_voltage_set(v)) {
        server.send(200, "text/plain", "OK");
    } else {
        server.send(500, "text/plain", "Failed to set");
    }
}

void RidenHttpServer::handle_toggle_out()
{
    if (modbus.is_connected()) {
        bool get_output_on;
        if (!modbus.get_output_on(get_output_on)) {
            get_output_on = false;
        }
        if (modbus.set_output_on(!get_output_on)) {
            // and reply with full data set
            handle_status_get();
        } else {
            server.send(500, "text/plain", "Failed to toggle output");
        }
    } else {
        server.send(500, "text/plain", "Not connected to power supply");
    }
}

void RidenHttpServer::send_redirect_root()
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", "<html><body><script>window.location = '/';</script></body></html>");
    server.sendContent("");
}

void RidenHttpServer::send_redirect_self()
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", "<html>");
    server.sendContent("<body>");
    server.sendContent("<script>");
    server.sendContent("  location.replace('");
    server.sendContent(server.uri());
    server.sendContent("');");
    server.sendContent("</script>");
    server.sendContent("</body>");
    server.sendContent("</html>");
    server.sendContent("");
}

void RidenHttpServer::send_dongle_info()
{
    server.sendContent("        <div class='box'>");
    server.sendContent("            <h2>Riden Dongle</h2>");
    server.sendContent("            <table class='info'>");
    server.sendContent("                <tbody>");
    send_info_row("Version", RidenDongle::version_string);
    if (RidenDongle::build_time != nullptr) {
        send_info_row("Build Time", RidenDongle::build_time);
    }
    server.sendContent("                </tbody>");
    server.sendContent("            </table>");
    server.sendContent("        </div>");
}

void RidenHttpServer::send_power_supply_info()
{
    String type = modbus.get_type();

    server.sendContent("        <div class='box'>");
    server.sendContent("            <a style='float:right' href='/psu/'>Details</a><h2>Power Supply</h2>");
    server.sendContent("            <table class='info'>");
    server.sendContent("                <tbody>");
    send_info_row("Model", type);
    send_info_row("Firmware", get_firmware_version());
    send_info_row("Serial Number", get_serial_number());
    server.sendContent("                </tbody>");
    server.sendContent("            </table>");
    server.sendContent("        </div>");
}

void RidenHttpServer::send_network_info()
{
    server.sendContent("        <div class='box'>");
    server.sendContent("            <h2>Network Configuration</h2>");
    server.sendContent("            <table class='info'>");
    server.sendContent("                <tbody>");
    send_info_row("Hostname", WiFi.getHostname());
    send_info_row("MDNS", String(WiFi.getHostname()) + ".local");
    send_info_row("WiFi network", WiFi.SSID());
    send_info_row("IP", WiFi.localIP().toString());
    send_info_row("Subnet", WiFi.subnetMask().toString());
    send_info_row("Default Gateway", WiFi.gatewayIP().toString());
    for (int i = 0; i < 2; i++) {
        auto dns = WiFi.dnsIP(i);
        if (!riden_ip_is_set(dns)) {
            break;
        }
        send_info_row("DNS", dns.toString());
    }
    server.sendContent("                </tbody>");
    server.sendContent("            </table>");
    server.sendContent("        </div>");
}

void RidenHttpServer::send_services()
{
    server.sendContent("        <div class='box'>");
    server.sendContent("            <h2>Network Services</h2>");
    server.sendContent("            <table class='info'>");
    server.sendContent("                <tbody>");
    send_info_row("Web Server Port", String(this->port(), 10));
    send_info_row("Modbus TCP Port", String(bridge.port(), 10));
    send_info_row("VXI-11 Port", String(vxi_server.port(), 10));
    send_info_row("SCPI RAW Port", String(scpi.port(), 10));
    send_info_row("VISA Resource Address VXI-11", vxi_server.get_visa_resource());
    send_info_row("VISA Resource Address RAW", scpi.get_visa_resource());
#ifdef ESP32
    if (ble != nullptr) {
        String ble_status = ble->is_enabled() ? ("Enabled (" + String(ble->get_device_name()) + ")") : String("Disabled");
        send_info_row("BLE SCPI (Nordic UART)", ble_status);
    }
#endif
    server.sendContent("                </tbody>");
    server.sendContent("            </table>");
    server.sendContent("        </div>");
}

void RidenHttpServer::send_connected_clients()
{
    server.sendContent("        <div class='box'>");
    server.sendContent("            <h2>Connected Clients</h2>");
    server.sendContent("            <table class='clients'>");
    server.sendContent("                <thead><tr>");
    server.sendContent("                <th>IP address</th>");
    server.sendContent("                <th>Protocol</th>");
    server.sendContent("                <th></th>");
    server.sendContent("                </tr></thead>");
    server.sendContent("                <tbody>");
    for (auto const &ip : vxi_server.get_connected_clients()) {
        send_client_row(ip, vxi11_protocol);
    }
    for (auto const &ip : scpi.get_connected_clients()) {
        send_client_row(ip, scpi_protocol);
    }
    for (auto const &ip : bridge.get_connected_clients()) {
        send_client_row(ip, modbustcp_protocol);
    }
#ifdef ESP32
    if (ble != nullptr && ble->is_client_connected()) {
        String addr(ble->get_client_address());
        server.sendContent("<tr><td>" + addr + "</td><td>" + ble_protocol + "</td><td><form method='post' action='/disconnect_client/'><input type='hidden' name='ip' value='" + addr + "'><input type='hidden' name='protocol' value='" + ble_protocol + "'><input type='submit' value='Disconnect'></form></td></tr>");
    }
#endif
    server.sendContent("                </tbody>");
    server.sendContent("            </table>");
    server.sendContent("        </div>");
}

void RidenHttpServer::send_client_row(const IPAddress &ip, const String protocol)
{
    server.sendContent("<tr>");
    server.sendContent("<td>");
    server.sendContent(ip.toString());
    server.sendContent("</td>");
    server.sendContent("<td>");
    server.sendContent(protocol);
    server.sendContent("</td>");
    server.sendContent("<td><form method='post' action='/disconnect_client/'>");
    server.sendContent("<input type='hidden' name='ip' value='" + ip.toString() + "'>");
    server.sendContent("<input type='hidden' name='protocol' value='" + protocol + "'>");
    server.sendContent("<input type='submit' value='Disconnect'>");
    server.sendContent("</form></td>");
    server.sendContent("</tr>");
}

void RidenHttpServer::send_info_row(const String key, const String value)
{
    server.sendContent("                    <tr>");
    server.sendContent("                        <th>");
    server.sendContent(key);
    server.sendContent("</th>");
    server.sendContent("                        <td>");
    server.sendContent(value);
    server.sendContent("</td>");
    server.sendContent("                    </tr>");
}

void RidenHttpServer::handle_not_found()
{
    server.send(404, "text/plain", "404: Not found");
}

void RidenHttpServer::handle_modbus_qps()
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", HTML_HEADER);
    unsigned long start = millis();
    double voltage;
    for (int i = 0; i < 200; i++) {
        modbus.get_voltage_set(voltage);
    }
    unsigned long end = millis();
    double qps = 1000.0 * double(100) / double(end - start);
    LOG_F("qps = %f\r\n", qps);
    server.sendContent("<p>Result = ");
    server.sendContent(String(qps, 1));
    server.sendContent(" queries/second</p>");
    server.sendContent_P(HTML_FOOTER);
    server.sendContent("");
}

void RidenHttpServer::handle_lxi_identification()
{
    String model = modbus.get_type();
    String ip = WiFi.localIP().toString();
    String subnet_mask = WiFi.subnetMask().toString();
    String mac_address = WiFi.macAddress();
    String gateway = WiFi.gatewayIP().toString();
    // The values to be substituted
    const char *values[] = {
        model.c_str(),
        get_serial_number(),
        get_firmware_version(),
        WiFi.getHostname(),
        ip.c_str(),
        subnet_mask.c_str(),
        mac_address.c_str(),
        gateway.c_str(),
        vxi_server.get_visa_resource(),
        scpi.get_visa_resource(),
        0 // Guard against wrong parameters, such as ${9999}
    };
    TinyTemplateEngineMemoryReader reader(LXI_IDENTIFICATION_TEMPLATE);
    reader.keepLineEnds(true);

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/xml");
    TinyTemplateEngine engine(reader);
    engine.start(values);
    while (const char *line = engine.nextLine()) {
        server.sendContent(line);
    }
    engine.end();
    server.sendContent(""); // Done
}

const char *RidenHttpServer::get_firmware_version()
{
    static char firmware_version_string[10];

    uint16_t firmware_version;
    modbus.get_firmware_version(firmware_version);
    sprintf(firmware_version_string, "%u.%u", firmware_version / 100u, firmware_version % 100u);
    return firmware_version_string;
}

const char *RidenHttpServer::get_serial_number()
{
    static char serial_number_string[10];
    uint32_t serial_number;
    modbus.get_serial_number(serial_number);
    sprintf(serial_number_string, "%08u", serial_number);
    return serial_number_string;
}
