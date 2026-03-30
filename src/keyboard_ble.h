#pragma once

#include <cstdint>

// Initialize BLE HID Keyboard
// Advertises as "WiiMoteTV" keyboard device
void keyboard_ble_init();

// Send a key press + release for the given HID keycode
void keyboard_ble_press(uint8_t keycode);

// Release all keys
void keyboard_ble_release_all();

// Check if a BLE client (Apple TV) is connected
bool keyboard_ble_connected();
