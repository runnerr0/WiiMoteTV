#include <Arduino.h>
#include "wiimote_bt.h"
#include "keyboard_ble.h"
#include "button_map.h"
#include "web_server.h"

// ─── State ───────────────────────────────────────────────────────────

static bool s_ble_was_connected = false;
static bool s_wii_was_connected = false;
static unsigned long s_last_status_print = 0;
static const unsigned long STATUS_INTERVAL_MS = 5000;
static unsigned long s_last_input_broadcast = 0;
static const unsigned long INPUT_INTERVAL_MS = 50;  // 20 Hz

// ─── Wiimote Button Handler ─────────────────────────────────────────

static void on_wiimote_buttons(uint16_t buttons) {
    bool any_pressed = false;

    for (int i = 0; i < BUTTON_MAP_SIZE; i++) {
        if (buttons & BUTTON_MAP[i].wiimote_mask) {
            Serial.printf("[MAP] %s -> 0x%02X\n",
                BUTTON_MAP[i].label, BUTTON_MAP[i].hid_keycode);
            // Send to Apple TV if BLE connected
            if (keyboard_ble_connected()) {
                keyboard_ble_press(BUTTON_MAP[i].hid_keycode);
            }
            // Broadcast to web dashboard
            web_server_broadcast_button(BUTTON_MAP[i].label);
            any_pressed = true;
            delay(10);
        }
    }

    if (!any_pressed && keyboard_ble_connected()) {
        keyboard_ble_release_all();
    }
}

// ─── Setup ───────────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("========================================");
    Serial.println("       WiiMoteTV Bridge v1.0");
    Serial.println("  Wii Remote -> ESP32 -> Apple TV");
    Serial.println("========================================");
    Serial.println();

    // Step 1: Init BLE Keyboard
    // BleKeyboard::begin() calls BLEDevice::init() which calls btStart()
    // btStart() initializes BT controller in BTDM (dual) mode
    // and then initializes Bluedroid. This sets up the shared stack
    // for both BLE and Classic BT.
    Serial.println("[INIT] Starting BLE Keyboard...");
    keyboard_ble_init();

    // Give Bluedroid a moment to fully initialize
    delay(500);

    // Step 2: Layer Classic BT on top of the already-initialized Bluedroid
    // wiimote_bt_init() registers GAP and HID Host callbacks, then scans.
    // It does NOT re-initialize the BT controller or Bluedroid.
    Serial.println("[INIT] Starting Wiimote scanner...");
    Serial.println("[INIT] Press SYNC button on your Wii Remote now!");
    wiimote_bt_init(on_wiimote_buttons);

    Serial.println();
    // Step 3: Start WiFi AP + Web Dashboard
    Serial.println("[INIT] Starting WiFi AP + Web Dashboard...");
    web_server_init();

    Serial.println();
    Serial.println("[INIT] Setup complete.");
    Serial.println("[INIT] 1. On Apple TV: Settings > Remotes > Bluetooth");
    Serial.println("[INIT]    Look for 'WiiMoteTV' and pair it.");
    Serial.println("[INIT] 2. Press SYNC on Wii Remote (under battery cover).");
    Serial.printf("[INIT] 3. Connect to WiFi '%s' and open http://%s\n",
        "WiiMoteTV", "192.168.4.1");
    Serial.println();
}

// ─── Loop ────────────────────────────────────────────────────────────

void loop() {
    bool ble_connected = keyboard_ble_connected();
    bool wii_connected = wiimote_bt_connected();

    // Log connection state changes + broadcast to web dashboard
    bool state_changed = false;
    if (ble_connected != s_ble_was_connected) {
        s_ble_was_connected = ble_connected;
        Serial.printf("[STATUS] Apple TV: %s\n",
            ble_connected ? "CONNECTED" : "DISCONNECTED");
        state_changed = true;
    }

    if (wii_connected != s_wii_was_connected) {
        s_wii_was_connected = wii_connected;
        Serial.printf("[STATUS] Wiimote: %s\n",
            wii_connected ? "CONNECTED" : "DISCONNECTED");
        if (wii_connected && ble_connected) {
            Serial.println("[STATUS] === BRIDGE ACTIVE ===");
        }
        state_changed = true;
    }

    if (state_changed) {
        web_server_broadcast_status(
            wii_connected ? "connected" : "disconnected",
            ble_connected);
    }

    // Periodic status broadcast (serial + web)
    if (millis() - s_last_status_print > STATUS_INTERVAL_MS) {
        s_last_status_print = millis();
        Serial.printf("[STATUS] BLE:%s WII:%s\n",
            ble_connected ? "OK" : "--",
            wii_connected ? "OK" : "--");
        web_server_broadcast_status(
            wii_connected ? "connected" : "disconnected",
            ble_connected);
    }

    // Broadcast live input state at 20Hz when Wiimote is connected
    if (wii_connected && millis() - s_last_input_broadcast > INPUT_INTERVAL_MS) {
        s_last_input_broadcast = millis();
        uint8_t ax, ay, az;
        wiimote_bt_get_accel(&ax, &ay, &az);
        web_server_broadcast_input(wiimote_bt_get_buttons(), ax, ay, az);
    }

    // Auto-reconnect Wiimote if disconnected
    if (!wii_connected) {
        static unsigned long last_reconnect = 0;
        if (millis() - last_reconnect > 15000) {
            last_reconnect = millis();
            wiimote_bt_reconnect();
        }
    }

    delay(1);
}
