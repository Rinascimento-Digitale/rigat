#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsClient.h>
#include <WiFi.h>

#include "irrigation_controller.h"

namespace {

constexpr std::array<uint8_t, rigat::kNumZones> kZonePins = {2, 3, 4, 5, 6, 7};
constexpr uint8_t kPinStatusLed = 8;
constexpr uint8_t kPinBootBtn = 9;
constexpr uint8_t kPinMasterValveDrv = 10;
constexpr uint8_t kPinRainSenseN = 11;

Preferences prefs;
WebServer server(80);
WebSocketsClient wsClient;
rigat::IrrigationController controller;

String deviceId;
String wifiSsid;
String wifiPass;
String cloudHost;
uint16_t cloudPort = 443;
String cloudToken;
bool cloudEnabled = false;
uint32_t lastPushMs = 0;

String buildStateJson() {
    const auto& st = controller.state();
    JsonDocument doc;
    doc["device_id"] = deviceId;
    doc["active_zone"] = st.active_zone;
    doc["zone_remaining_s"] = st.zone_remaining_s;
    JsonArray zonesArr = doc["zones"].to<JsonArray>();
    for (size_t i = 0; i < rigat::kNumZones; ++i) {
        zonesArr.add(st.zones[i]);
    }
    doc["master_valve_active"] = st.master_valve_active;
    doc["rain_detected"] = st.rain_detected;
    doc["rain_delay_remaining_s"] = st.rain_delay_remaining_s;
    doc["queued_zones"] = st.queued_zones;
    doc["default_duration_s"] = st.default_duration_s;
    doc["total_runs"] = st.total_runs;
    doc["uptime_s"] = millis() / 1000U;
    String out;
    serializeJson(doc, out);
    return out;
}

void applyCommandJson(const String& body) {
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        return;
    }
    const uint32_t now = millis();
    const bool force = doc["force"] | false;

    if (doc["default_duration_s"].is<uint32_t>()) {
        controller.set_default_duration_s(doc["default_duration_s"].as<uint32_t>());
        prefs.putUInt("def_dur_s", controller.state().default_duration_s);
    }
    if (doc["rain_delay_s"].is<uint32_t>()) {
        controller.set_rain_delay_s(doc["rain_delay_s"].as<uint32_t>(), now);
    }
    if (doc["stop_all"].is<bool>() && doc["stop_all"].as<bool>()) {
        controller.stop_all();
    }
    if (doc["stop_zone"].is<int>()) {
        int z = doc["stop_zone"].as<int>();
        if (z >= 0 && z < static_cast<int>(rigat::kNumZones)) {
            controller.stop_zone(static_cast<uint8_t>(z));
        }
    }
    if (doc["start_zone"].is<int>()) {
        int z = doc["start_zone"].as<int>();
        if (z >= 0 && z < static_cast<int>(rigat::kNumZones)) {
            uint32_t dur = doc["duration_s"] | 0U;
            controller.start_zone(static_cast<uint8_t>(z), dur, now, force);
        }
    }
    if (doc["start_sequence"].is<JsonArray>()) {
        std::array<uint32_t, rigat::kNumZones> durations{};
        JsonArray arr = doc["start_sequence"].as<JsonArray>();
        size_t idx = 0;
        for (JsonVariant v : arr) {
            if (idx >= rigat::kNumZones) {
                break;
            }
            durations[idx++] = v.as<uint32_t>();
        }
        controller.start_sequence(durations, now, force);
    }
}

void pushCloudState() {
    if (!cloudEnabled || !wsClient.isConnected()) {
        return;
    }
    String payload = "{\"type\":\"state\",\"data\":" + buildStateJson() + "}";
    wsClient.sendTXT(payload);
}

void setupHttpApi() {
    server.on("/api/v1/state", HTTP_GET, []() {
        server.send(200, "application/json", buildStateJson());
    });
    server.on("/api/v1/command", HTTP_POST, []() {
        applyCommandJson(server.arg("plain"));
        pushCloudState();
        server.send(200, "application/json", buildStateJson());
    });
    server.on("/", HTTP_GET, []() {
        String html = "<!doctype html><meta charset=utf-8><title>Rigat</title>"
                      "<h1>Limen Rigat (" + deviceId + ")</h1>"
                      "<p>Local 6-zone 24V AC irrigation API active at <code>/api/v1/state</code>.</p>";
        server.send(200, "text/html", html);
    });
    server.begin();
}

void onWsEvent(WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        pushCloudState();
    } else if (type == WStype_TEXT) {
        String msg(reinterpret_cast<const char*>(payload), length);
        applyCommandJson(msg);
        pushCloudState();
    }
}

void writeOutputs() {
    const auto out = controller.outputs();
    for (size_t i = 0; i < rigat::kNumZones; ++i) {
        digitalWrite(kZonePins[i], out.zone_drv[i] ? HIGH : LOW);
    }
    digitalWrite(kPinMasterValveDrv, out.master_valve_drv ? HIGH : LOW);
    digitalWrite(kPinStatusLed, out.master_valve_drv ? HIGH : LOW);
}

}  // namespace

void setup() {
    Serial.begin(115200);
    // Wi-Fi only (no BLE): explicitly keep Bluetooth disabled
    btStop();

    for (uint8_t pin : kZonePins) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
    pinMode(kPinMasterValveDrv, OUTPUT);
    digitalWrite(kPinMasterValveDrv, LOW);
    pinMode(kPinStatusLed, OUTPUT);
    digitalWrite(kPinStatusLed, LOW);
    pinMode(kPinRainSenseN, INPUT_PULLUP);
    pinMode(kPinBootBtn, INPUT_PULLUP);

    prefs.begin("rigat", false);
    uint64_t mac = ESP.getEfuseMac();
    char idBuf[24];
    snprintf(idBuf, sizeof(idBuf), "rigat-%04x", static_cast<uint16_t>(mac & 0xFFFF));
    deviceId = prefs.getString("device_id", idBuf);

    controller.set_default_duration_s(prefs.getUInt("def_dur_s", rigat::kDefaultDurationS));

    wifiSsid = prefs.getString("wifi_ssid", "");
    wifiPass = prefs.getString("wifi_pass", "");
    cloudHost = prefs.getString("cloud_host", "");
    cloudPort = prefs.getUShort("cloud_port", 443);
    cloudToken = prefs.getString("cloud_token", "");

    if (wifiSsid.length() > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
            delay(100);
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (MDNS.begin(deviceId.c_str())) {
            MDNS.addService("rigat", "tcp", 80);
            MDNS.addServiceTxt("rigat", "tcp", "id", deviceId);
            MDNS.addServiceTxt("rigat", "tcp", "zones", "6");
        }
        if (cloudHost.length() > 0) {
            cloudEnabled = true;
            String path = "/ws/device?id=" + deviceId + "&token=" + cloudToken;
            wsClient.beginSSL(cloudHost.c_str(), cloudPort, path.c_str());
            wsClient.onEvent(onWsEvent);
            wsClient.setReconnectInterval(5000);
        }
    } else {
        // Fallback onboarding SoftAP with per-device passphrase
        WiFi.mode(WIFI_AP);
        String apPass = prefs.getString("ap_pass", "rigat-setup-2026");
        WiFi.softAP(deviceId.c_str(), apPass.c_str());
    }

    setupHttpApi();
}

void loop() {
    const uint32_t now = millis();
    const bool rawRain = (digitalRead(kPinRainSenseN) == LOW);
    const bool changed = controller.tick(now, rawRain);
    writeOutputs();

    server.handleClient();
    if (cloudEnabled) {
        wsClient.loop();
        if (changed || (now - lastPushMs >= 15000U)) {
            pushCloudState();
            lastPushMs = now;
        }
    }
    delay(2);
}
