#pragma once

#include <cstdint>

// Callback type for button state changes
// buttons: 16-bit bitmask of currently pressed buttons
typedef void (*wiimote_button_callback_t)(uint16_t buttons);

// Initialize Classic Bluetooth and start scanning for Wiimote
void wiimote_bt_init(wiimote_button_callback_t callback);

// Check if Wiimote is connected
bool wiimote_bt_connected();

// Set Wiimote LEDs (bitmask: bits 4-7 = LEDs 1-4)
void wiimote_bt_set_leds(uint8_t led_mask);

// Reconnect to last known Wiimote
void wiimote_bt_reconnect();

// Get current button bitmask (0 if disconnected)
uint16_t wiimote_bt_get_buttons();

// Get accelerometer values (0-255 each, ~128 at rest for X/Y, ~154 for Z)
void wiimote_bt_get_accel(uint8_t *x, uint8_t *y, uint8_t *z);
