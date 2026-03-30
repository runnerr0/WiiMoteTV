#include "keyboard_ble.h"
#include <Arduino.h>
#include <BleKeyboard.h>

static BleKeyboard bleKeyboard("WiiMoteTV", "WiiMoteTV", 100);

void keyboard_ble_init() {
    bleKeyboard.begin();
    Serial.println("[BLE] Keyboard advertising as 'WiiMoteTV'");
}

bool keyboard_ble_connected() {
    return bleKeyboard.isConnected();
}

void keyboard_ble_press(uint8_t keycode) {
    if (!bleKeyboard.isConnected()) return;

    KeyReport report = {};
    report.keys[0] = keycode;
    report.modifiers = 0;
    bleKeyboard.sendReport(&report);
}

void keyboard_ble_release_all() {
    if (!bleKeyboard.isConnected()) return;

    KeyReport report = {};
    report.modifiers = 0;
    bleKeyboard.sendReport(&report);
}
