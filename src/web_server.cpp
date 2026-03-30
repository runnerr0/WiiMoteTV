#include "web_server.h"
#include "web_ui.h"
#include "wiimote_bt.h"
#include "keyboard_ble.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>

// ─── WiFi Config ────────────────────────────────────────────────────

static const char *AP_SSID = "WiiMoteTV";
static const char *AP_PASS = "wiimote1";  // 8 char minimum

static Preferences prefs;
static bool s_sta_connected = false;

// ─── Server & WebSocket ─────────────────────────────────────────────

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");

// ─── Time formatting helper ─────────────────────────────────────────

static void fmt_time(char *buf, size_t len) {
    unsigned long s = millis() / 1000;
    unsigned long h = s / 3600;
    unsigned long m = (s % 3600) / 60;
    unsigned long sec = s % 60;
    snprintf(buf, len, "%02lu:%02lu:%02lu", h, m, sec);
}

// ─── WiFi Setup ─────────────────────────────────────────────────────

static void wifi_try_saved() {
    prefs.begin("wifi", false);  // read-write to create namespace if needed
    String ssid = prefs.getString("ssid", "");
    String pass = prefs.getString("pass", "");
    prefs.end();

    if (ssid.length() > 0) {
        Serial.printf("[WEB] Trying saved WiFi: %s\n", ssid.c_str());
        WiFi.mode(WIFI_AP_STA);
        WiFi.softAP(AP_SSID, AP_PASS);
        WiFi.begin(ssid.c_str(), pass.c_str());

        // Wait up to 10s for connection
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500);
            Serial.print(".");
            attempts++;
        }
        Serial.println();

        if (WiFi.status() == WL_CONNECTED) {
            s_sta_connected = true;
            Serial.printf("[WEB] Connected to %s, IP: %s\n",
                ssid.c_str(), WiFi.localIP().toString().c_str());
        } else {
            Serial.println("[WEB] Saved WiFi failed, AP-only mode");
            WiFi.disconnect();
            WiFi.mode(WIFI_AP);
            WiFi.softAP(AP_SSID, AP_PASS);
        }
    } else {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASS);
    }

    delay(100);
    Serial.printf("[WEB] AP '%s' active, IP: %s, pass: %s\n",
        AP_SSID, WiFi.softAPIP().toString().c_str(), AP_PASS);
}

// ─── WebSocket Event Handler ────────────────────────────────────────

static void on_ws_event(AsyncWebSocket *server, AsyncWebSocketClient *client,
                        AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_CONNECT) {
        Serial.printf("[WEB] WebSocket client #%u connected\n", client->id());
        web_server_broadcast_status(
            wiimote_bt_connected() ? "connected" : "disconnected",
            keyboard_ble_connected()
        );
    } else if (type == WS_EVT_DISCONNECT) {
        Serial.printf("[WEB] WebSocket client #%u disconnected\n", client->id());
    }
}

// ─── Public API ─────────────────────────────────────────────────────

void web_server_init() {
    wifi_try_saved();

    // Serve dashboard
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send_P(200, "text/html", INDEX_HTML);
    });

    // REST: GET /api/status
    server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request) {
        StaticJsonDocument<384> doc;
        doc["wii"] = wiimote_bt_connected() ? "connected" : "disconnected";
        doc["ble"] = keyboard_ble_connected() ? "connected" : "disconnected";
        doc["heap"] = ESP.getFreeHeap();
        doc["uptime"] = millis() / 1000;
        doc["clients"] = WiFi.softAPgetStationNum();
        doc["wifi_ssid"] = WiFi.SSID();
        doc["wifi_ip"] = s_sta_connected ? WiFi.localIP().toString() : "";
        doc["wifi_connected"] = s_sta_connected;

        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });

    // REST: POST /api/reconnect
    server.on("/api/reconnect", HTTP_POST, [](AsyncWebServerRequest *request) {
        Serial.println("[WEB] Reconnect requested");
        wiimote_bt_reconnect();
        request->send(200, "application/json", "{\"status\":\"reconnecting\"}");
    });

    // REST: GET /api/wifi/scan — trigger WiFi scan
    server.on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest *request) {
        int n = WiFi.scanNetworks(false, false, false, 300);
        StaticJsonDocument<1024> doc;
        JsonArray networks = doc.createNestedArray("networks");
        for (int i = 0; i < n && i < 15; i++) {
            JsonObject net = networks.createNestedObject();
            net["ssid"] = WiFi.SSID(i);
            net["rssi"] = WiFi.RSSI(i);
            net["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        }
        WiFi.scanDelete();

        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });

    // REST: POST /api/wifi/connect — join a network
    server.on("/api/wifi/connect", HTTP_POST,
        [](AsyncWebServerRequest *request) {},
        NULL,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len,
           size_t index, size_t total) {
            StaticJsonDocument<256> doc;
            if (deserializeJson(doc, data, len) != DeserializationError::Ok) {
                request->send(400, "application/json", "{\"error\":\"bad json\"}");
                return;
            }
            const char *ssid = doc["ssid"];
            const char *pass = doc["pass"] | "";

            if (!ssid) {
                request->send(400, "application/json", "{\"error\":\"missing ssid\"}");
                return;
            }

            // Save credentials
            prefs.begin("wifi", false);
            prefs.putString("ssid", ssid);
            prefs.putString("pass", pass);
            prefs.end();

            Serial.printf("[WEB] Connecting to: %s\n", ssid);

            // Switch to AP+STA mode
            WiFi.mode(WIFI_AP_STA);
            WiFi.softAP(AP_SSID, AP_PASS);
            WiFi.begin(ssid, pass);

            // Wait up to 10s
            int attempts = 0;
            while (WiFi.status() != WL_CONNECTED && attempts < 20) {
                delay(500);
                attempts++;
            }

            StaticJsonDocument<128> resp;
            if (WiFi.status() == WL_CONNECTED) {
                s_sta_connected = true;
                resp["status"] = "connected";
                resp["ip"] = WiFi.localIP().toString();
                Serial.printf("[WEB] Connected! IP: %s\n",
                    WiFi.localIP().toString().c_str());
            } else {
                s_sta_connected = false;
                resp["status"] = "failed";
                WiFi.disconnect();
                Serial.println("[WEB] Connection failed");
            }

            String response;
            serializeJson(resp, response);
            request->send(200, "application/json", response);
        }
    );

    // REST: POST /api/wifi/disconnect — forget saved network
    server.on("/api/wifi/disconnect", HTTP_POST, [](AsyncWebServerRequest *request) {
        prefs.begin("wifi", false);
        prefs.clear();
        prefs.end();
        WiFi.disconnect();
        s_sta_connected = false;
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASS);
        request->send(200, "application/json", "{\"status\":\"disconnected\"}");
    });

    // WebSocket
    ws.onEvent(on_ws_event);
    server.addHandler(&ws);

    server.begin();
    Serial.println("[WEB] Server started on port 80");
}

void web_server_broadcast_status(const char *wii_state, bool ble_connected) {
    if (ws.count() == 0) return;

    StaticJsonDocument<256> doc;
    doc["type"] = "status";
    doc["wii"] = wii_state;
    doc["ble"] = ble_connected ? "connected" : "disconnected";
    doc["heap"] = ESP.getFreeHeap();
    doc["uptime"] = millis() / 1000;
    doc["clients"] = WiFi.softAPgetStationNum();

    String msg;
    serializeJson(doc, msg);
    ws.textAll(msg);
}

void web_server_broadcast_button(const char *label) {
    if (ws.count() == 0) return;

    char time_buf[12];
    fmt_time(time_buf, sizeof(time_buf));

    StaticJsonDocument<128> doc;
    doc["type"] = "button";
    doc["label"] = label;
    doc["time"] = time_buf;

    String msg;
    serializeJson(doc, msg);
    ws.textAll(msg);
}

void web_server_broadcast_input(uint16_t buttons, uint8_t ax, uint8_t ay, uint8_t az) {
    if (ws.count() == 0) return;

    StaticJsonDocument<128> doc;
    doc["type"] = "input";
    doc["btn"] = buttons;
    doc["ax"] = ax;
    doc["ay"] = ay;
    doc["az"] = az;

    String msg;
    serializeJson(doc, msg);
    ws.textAll(msg);
}
