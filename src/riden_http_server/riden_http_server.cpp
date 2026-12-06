// SPDX-FileCopyrightText: 2024 Peder Toftegaard Olsen
//
// SPDX-License-Identifier: MIT

#include "http_static.h"
#include <riden_config/riden_config.h>
#include <riden_http_server/riden_http_server.h>
#include <riden_logging/riden_logging.h>
#include <vxi11_server/vxi_server.h>

#include <ESP8266mDNS.h>
#include <TinyTemplateEngineMemoryReader.h>
#include <list>

using namespace RidenDongle;

static const String scpi_protocol = "SCPI RAW";
static const String modbustcp_protocol = "Modbus TCP";
static const String vxi11_protocol = "VXI-11";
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

static const char *protection_to_cstr(Protection protection)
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

static const char *outputmode_to_cstr(OutputMode output_mode)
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
    switch (language_id) {
    case 0:
        return "English";
    case 1:
        return "Chinese";
    case 2:
        return "German";
    case 3:
        return "French";
    case 4:
        return "Russian";
    default:
        return "Unknown (" + String(language_id, 10) + ")";
    }
}

static void append_json_str(String &out, const char *s)
{
    out += '"';
    if (s != nullptr) {
        for (const char *p = s; *p != '\0'; ++p) {
            char c = *p;
            if (c == '"' || c == '\\') {
                out += '\\';
                out += c;
            } else if (c == '\n') {
                out += "\\n";
            } else if (c == '\r') {
                out += "\\r";
            } else if (c == '\t') {
                out += "\\t";
            } else if (static_cast<unsigned char>(c) >= 0x20) {
                out += c;
            }
        }
    }
    out += '"';
}

bool RidenHttpServer::begin()
{
    server.on("/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_root_get, this));
    server.on("/psu/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_psu_get, this));
    server.on("/config/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_config_get, this));
    server.on("/config/", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_config_post, this));
    server.on("/control/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_control_get, this));
    server.on("/status", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_status_get, this));
    server.on("/set_i", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_set_i, this));
    server.on("/set_i_range", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_set_i_range, this));
    server.on("/set_v", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_set_v, this));
    server.on("/toggle_out", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_toggle_out, this));
    server.on("/api/info", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_api_info, this));
    server.on("/api/psu", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_api_psu, this));
    server.on("/api/config", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_api_config, this));
    server.on("/disconnect_client/", HTTPMethod::HTTP_POST, std::bind(&RidenHttpServer::handle_disconnect_client_post, this));
    server.on("/reboot/dongle/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_reboot_dongle_get, this));
    server.on("/firmware/update/", HTTPMethod::HTTP_POST,
              std::bind(&RidenHttpServer::finish_firmware_update_post, this),
              std::bind(&RidenHttpServer::handle_firmware_update_post, this));
    server.on("/lxi/identification", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_lxi_identification, this));
    server.on("/qps/modbus/", HTTPMethod::HTTP_GET, std::bind(&RidenHttpServer::handle_modbus_qps, this));
    server.onNotFound(std::bind(&RidenHttpServer::handle_not_found, this));
    server.begin(port());

    if (MDNS.isRunning() && modbus.is_connected()) {
        auto lxi_service = MDNS.addService(NULL, "lxi", "tcp", port()); // allows discovery by lxi-tools
        MDNS.addServiceTxt(lxi_service, "path", "/");
        auto http_service = MDNS.addService(NULL, "http", "tcp", port());
        MDNS.addServiceTxt(http_service, "path", "/");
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

void RidenHttpServer::send_page(PGM_P body, bool cacheable)
{
    server.client().setNoDelay(true);
    if (cacheable) {
        server.sendHeader("Cache-Control", "public, max-age=300");
    } else {
        server.sendHeader("Cache-Control", "no-store");
    }
    size_t total_len = strlen_P(HTML_HEADER) + strlen_P(body) + strlen_P(HTML_FOOTER);
    server.setContentLength(total_len);
    server.send(200, "text/html; charset=utf-8", "");
    server.sendContent_P(HTML_HEADER);
    server.sendContent_P(body);
    server.sendContent_P(HTML_FOOTER);
}

void RidenHttpServer::handle_root_get()
{
    send_page(HTML_HOME_BODY, true);
}

void RidenHttpServer::handle_psu_get()
{
    send_page(HTML_PSU_BODY, true);
}

void RidenHttpServer::handle_config_get()
{
    send_page(HTML_CONFIG_BODY, true);
}

void RidenHttpServer::handle_control_get(void)
{
    send_page(HTML_CONTROL_BODY, true);
}

void RidenHttpServer::handle_api_info()
{
    server.client().setNoDelay(true);
    server.sendHeader("Cache-Control", "no-store");

    bool connected = modbus.is_connected();
    if (!connected) {
        identity_cached = false;
    }

    const char *hostname = WiFi.getHostname();
    String ip = WiFi.localIP().toString();

    String json;
    json.reserve(1024);
    json += "{\"connected\":";
    json += connected ? "true" : "false";
    json += ",\"version\":";
    append_json_str(json, RidenDongle::version_string);
    json += ",\"build_time\":";
    append_json_str(json, RidenDongle::build_time != nullptr ? RidenDongle::build_time : "");
    json += ",\"hostname\":";
    append_json_str(json, hostname != nullptr ? hostname : "");
    json += ",\"ip\":";
    append_json_str(json, ip.c_str());

    if (connected) {
        String model = modbus.get_type();
        String ssid = WiFi.SSID();
        String subnet = WiFi.subnetMask().toString();
        String gateway = WiFi.gatewayIP().toString();

        json += ",\"model\":";
        append_json_str(json, model.c_str());
        json += ",\"firmware\":";
        append_json_str(json, get_firmware_version());
        json += ",\"serial\":";
        append_json_str(json, get_serial_number());
        json += ",\"ssid\":";
        append_json_str(json, ssid.c_str());
        json += ",\"subnet\":";
        append_json_str(json, subnet.c_str());
        json += ",\"gateway\":";
        append_json_str(json, gateway.c_str());

        json += ",\"dns\":[";
        bool first_dns = true;
        for (int i = 0; i < 2; i++) {
            auto dns = WiFi.dnsIP(i);
            if (!dns.isSet()) {
                break;
            }
            if (!first_dns) {
                json += ',';
            }
            first_dns = false;
            String dns_str = dns.toString();
            append_json_str(json, dns_str.c_str());
        }
        json += ']';

        char ports_buf[96];
        snprintf(ports_buf, sizeof(ports_buf),
                 ",\"http_port\":%u,\"modbus_port\":%u,\"vxi_port\":%u,\"scpi_port\":%u",
                 this->port(), bridge.port(), vxi_server.port(), scpi.port());
        json += ports_buf;

        json += ",\"visa_vxi\":";
        append_json_str(json, vxi_server.get_visa_resource());
        json += ",\"visa_raw\":";
        append_json_str(json, scpi.get_visa_resource());

        json += ",\"clients\":[";
        bool first_client = true;
        auto add_clients = [&](const std::list<IPAddress> &list, const String &proto) {
            for (auto const &cip : list) {
                if (!first_client) {
                    json += ',';
                }
                first_client = false;
                String cip_str = cip.toString();
                json += "{\"ip\":";
                append_json_str(json, cip_str.c_str());
                json += ",\"protocol\":";
                append_json_str(json, proto.c_str());
                json += '}';
            }
        };
        add_clients(vxi_server.get_connected_clients(), vxi11_protocol);
        add_clients(scpi.get_connected_clients(), scpi_protocol);
        add_clients(bridge.get_connected_clients(), modbustcp_protocol);
        json += ']';
    }

    json += '}';
    server.send(200, "application/json", json);
}

void RidenHttpServer::handle_api_psu()
{
    server.client().setNoDelay(true);
    server.sendHeader("Cache-Control", "no-store");

    AllValues v;
    if (!modbus.is_connected() || !modbus.get_all_values(v)) {
        server.send(503, "application/json", "{\"error\":\"Not connected to power supply\"}");
        return;
    }

    String json;
    json.reserve(2200);

    char buf[512];
    snprintf(buf, sizeof(buf),
             "{\"out_on\":%s,\"set_v\":%.3f,\"set_c\":%.3f,\"out_v\":%.3f,\"out_c\":%.3f,\"out_p\":%.3f,"
             "\"prot\":\"%s\",\"mode\":\"%s\",\"i_range\":%u,\"batt_mode\":%s,\"batt_v\":%.3f,"
             "\"ah\":%.3f,\"wh\":%.3f,\"in_v\":%.3f,"
             "\"int_t_c\":%.1f,\"int_t_f\":%.1f,\"ext_t_c\":%.1f,\"ext_t_f\":%.1f,",
             v.output_on ? "true" : "false",
             v.voltage_set, v.current_set, v.voltage_out, v.current_out, v.power_out,
             protection_to_cstr(v.protection), outputmode_to_cstr(v.output_mode),
             v.current_range, v.is_battery_mode ? "true" : "false", v.voltage_battery,
             v.ah, v.wh, v.voltage_in,
             v.system_temperature_celsius, v.system_temperature_fahrenheit,
             v.probe_temperature_celsius, v.probe_temperature_fahrenheit);
    json += buf;

    String lang = language_to_string(v.language);
    snprintf(buf, sizeof(buf),
             "\"keypad\":%s,\"clock\":\"%04u-%02u-%02u %02u:%02u:%02u\","
             "\"take_ok\":%s,\"take_out\":%s,\"power_on_boot\":%s,\"buzzer\":%s,\"logo\":%s,"
             "\"brightness\":%u,\"language\":",
             v.keypad_locked ? "true" : "false",
             v.clock.tm_year + 1900, v.clock.tm_mon + 1, v.clock.tm_mday,
             v.clock.tm_hour, v.clock.tm_min, v.clock.tm_sec,
             v.is_take_ok ? "true" : "false", v.is_take_out ? "true" : "false",
             v.is_power_on_boot ? "true" : "false", v.is_buzzer_enabled ? "true" : "false",
             v.is_logo ? "true" : "false", v.brightness);
    json += buf;
    append_json_str(json, lang.c_str());

    snprintf(buf, sizeof(buf),
             ",\"cal\":[%u,%u,%u,%u,%u,%u,%u,%u],\"presets\":[",
             v.calibration.V_OUT_ZERO, v.calibration.V_OUT_SCALE,
             v.calibration.V_BACK_ZERO, v.calibration.V_BACK_SCALE,
             v.calibration.I_OUT_ZERO, v.calibration.I_OUT_SCALE,
             v.calibration.I_BACK_ZERO, v.calibration.I_BACK_SCALE);
    json += buf;

    for (int i = 0; i < NUMBER_OF_PRESETS; i++) {
        snprintf(buf, sizeof(buf), "%s{\"v\":%.3f,\"i\":%.3f,\"ovp\":%.3f,\"ocp\":%.3f}",
                 i > 0 ? "," : "",
                 v.presets[i].voltage,
                 v.presets[i].current,
                 v.presets[i].over_voltage_protection,
                 v.presets[i].over_current_protection);
        json += buf;
    }
    json += "]}";

    server.send(200, "application/json", json);
}

void RidenHttpServer::handle_api_config()
{
    server.client().setNoDelay(true);
    server.sendHeader("Cache-Control", "no-store");

    String configured_tz = riden_config.get_timezone_name();
    uint32_t uart_baudrate = riden_config.get_uart_baudrate();
    int num_tz = riden_config.get_number_of_timezones();

    String prefix;
    prefix.reserve(256);
    prefix += "{\"timezone\":";
    append_json_str(prefix, configured_tz.c_str());
    prefix += ",\"uart_baudrate\":";
    prefix += String(uart_baudrate);
    prefix += ",\"baudrates\":[";
    bool first_b = true;
    for (uint32_t b : uart_baudrates) {
        if (!first_b) {
            prefix += ',';
        }
        first_b = false;
        prefix += String(b);
    }
    prefix += "],\"timezones\":[";

    // Try single-buffer response first; fall back to 1 KB buffered writes if heap is tight.
    String json;
    if (json.reserve(11500)) {
        json += prefix;
        for (int i = 0; i < num_tz; i++) {
            const Timezone &tz = riden_config.get_timezone(i);
            if (i > 0) {
                json += ',';
            }
            append_json_str(json, tz.name);
        }
        json += "]}";
        server.send(200, "application/json", json);
    } else {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        String chunk;
        chunk.reserve(1024);
        chunk += prefix;
        for (int i = 0; i < num_tz; i++) {
            const Timezone &tz = riden_config.get_timezone(i);
            if (i > 0) {
                chunk += ',';
            }
            append_json_str(chunk, tz.name);
            if (chunk.length() >= 960) {
                server.sendContent(chunk);
                chunk = "";
            }
        }
        chunk += "]}";
        server.sendContent(chunk);
        server.sendContent("");
    }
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
    riden_config.commit();

    server.client().setNoDelay(true);
    server.send(200, "application/json", "{\"ok\":true}");
}

void RidenHttpServer::handle_firmware_update_post()
{
    HTTPUpload &upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        uint32_t maxSketchSpace;

        WiFiUDP::stopAll();
        maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;

        if (!Update.begin(maxSketchSpace)) { // start with max available size
            Update.end();
        }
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
        server.send(200, "text/html; charset=utf-8", HTML_HEADER);
        server.sendContent_P(HTML_DONGLE_UPDATE_1);
        server.sendContent(Update.getErrorString());
        server.sendContent_P(HTML_DONGLE_UPDATE_2);
        server.sendContent_P(HTML_FOOTER);
        server.sendContent("");
    } else {
        send_page(HTML_REBOOTING_DONGLE_UPDATE_BODY, false);
        delay(100);
        server.client().stop();
        ESP.restart();
    }
}

void RidenHttpServer::handle_disconnect_client_post()
{
    String ip_string = server.arg("ip");
    String protocol = server.arg("protocol");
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

    server.client().setNoDelay(true);
    server.send(200, "application/json", "{\"ok\":true}");
}

void RidenHttpServer::handle_reboot_dongle_get()
{
    String config_arg = server.arg("config_portal");

    server.client().setNoDelay(true);
    if (config_arg == "true") {
        riden_config.set_config_portal_on_boot();
        riden_config.commit();
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html; charset=utf-8", HTML_HEADER);
        server.sendContent_P(HTML_REBOOTING_DONGLE_CONFIG_PORTAL_BODY_1);
        server.sendContent(WiFi.getHostname());
        server.sendContent_P(HTML_REBOOTING_DONGLE_CONFIG_PORTAL_BODY_2);
        server.sendContent_P(HTML_FOOTER);
        server.sendContent("");
    } else {
        send_page(HTML_REBOOTING_DONGLE_BODY, false);
    }
    delay(500);
    ESP.reset();
    delay(1000);
}

void RidenHttpServer::handle_status_get(void)
{
    server.client().setNoDelay(true);
    server.sendHeader("Cache-Control", "no-store");

    AllValues v;
    if (modbus.is_connected() && modbus.get_all_values(v, true)) {
        char ext_buf[16];
        if (v.probe_temperature_celsius < -50.0) {
            strcpy(ext_buf, "null");
        } else {
            snprintf(ext_buf, sizeof(ext_buf), "%.2f", v.probe_temperature_celsius);
        }

        char ranges_buf[48] = "";
        if (modbus.supports_current_ranges()) {
            snprintf(ranges_buf, sizeof(ranges_buf), ",\"ranges\":[\"%s\",\"%s\"]",
                     modbus.get_current_range_label(0), modbus.get_current_range_label(1));
        }

        char buf[448];
        snprintf(buf, sizeof(buf),
                 "{\"out_on\":%s,\"set_v\":%.3f,\"set_c\":%.3f,\"out_v\":%.3f,\"out_c\":%.3f,"
                 "\"in_v\":%.3f,\"batt_mode\":%s,\"cvmode\":%s,\"prot\":\"%s\",\"batt_v\":%.3f,"
                 "\"ext_t_c\":%s,\"int_t_c\":%.2f,\"ah\":%.3f,\"wh\":%.3f,"
                 "\"max_v\":%.3f,\"max_c\":%.3f,\"i_range\":%u,\"range_button\":%s%s,\"precision\":%u}",
                 v.output_on ? "true" : "false",
                 v.voltage_set, v.current_set, v.voltage_out, v.current_out,
                 v.voltage_in, v.is_battery_mode ? "true" : "false",
                 v.output_mode == OutputMode::CONSTANT_VOLTAGE ? "true" : "false",
                 protection_to_cstr(v.protection), v.voltage_battery,
                 ext_buf, v.system_temperature_celsius, v.ah, v.wh,
                 modbus.get_max_voltage(), modbus.get_max_current(),
                 v.current_range, modbus.supports_current_ranges() ? "true" : "false",
                 ranges_buf, modbus.get_precision());
        server.send(200, "application/json", buf);
    } else {
        server.send(500, "text/plain", "Not connected to power supply");
    }
}

void RidenHttpServer::handle_set_i()
{
    server.client().setNoDelay(true);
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
    server.client().setNoDelay(true);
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
    server.client().setNoDelay(true);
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
            handle_status_get();
        } else {
            server.client().setNoDelay(true);
            server.send(500, "text/plain", "Failed to toggle output");
        }
    } else {
        server.client().setNoDelay(true);
        server.send(500, "text/plain", "Not connected to power supply");
    }
}

void RidenHttpServer::send_redirect_root()
{
    server.client().setNoDelay(true);
    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
}

void RidenHttpServer::send_redirect_self()
{
    server.client().setNoDelay(true);
    server.sendHeader("Location", server.uri());
    server.send(303, "text/plain", "");
}

void RidenHttpServer::handle_not_found()
{
    server.send(404, "text/plain", "404: Not found");
}

void RidenHttpServer::handle_modbus_qps()
{
    server.client().setNoDelay(true);
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html; charset=utf-8", HTML_HEADER);
    unsigned long start = millis();
    double voltage;
    for (int i = 0; i < 200; i++) {
        modbus.get_voltage_set(voltage);
    }
    unsigned long end = millis();
    double qps = 1000.0 * double(100) / double(end - start);
    LOG_F("qps = %f\r\n", qps);
    server.sendContent("<div class='box'><h2>Modbus Benchmark</h2><p>Result = ");
    server.sendContent(String(qps, 1));
    server.sendContent(" queries/second</p></div>");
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

    server.client().setNoDelay(true);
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
    if (!identity_cached && modbus.is_connected()) {
        uint16_t fw = 0;
        uint32_t sn = 0;
        modbus.get_firmware_version(fw);
        modbus.get_serial_number(sn);
        snprintf(cached_fw, sizeof(cached_fw), "%u.%u", fw / 100u, fw % 100u);
        snprintf(cached_sn, sizeof(cached_sn), "%08u", sn);
        identity_cached = true;
    }
    return cached_fw;
}

const char *RidenHttpServer::get_serial_number()
{
    if (!identity_cached && modbus.is_connected()) {
        get_firmware_version();
    }
    return cached_sn;
}
