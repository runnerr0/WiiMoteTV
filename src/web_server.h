#pragma once
#include <cstdint>

void web_server_init();
void web_server_broadcast_status(const char *wii_state, bool ble_connected);
void web_server_broadcast_button(const char *label);
void web_server_broadcast_input(uint16_t buttons, uint8_t ax, uint8_t ay, uint8_t az);
