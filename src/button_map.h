#pragma once

#include <cstdint>

// Wiimote button bitmask (2 bytes, big-endian from report)
// Byte 1 (buttons_high)
#define WII_BTN_DPAD_LEFT   0x0001
#define WII_BTN_DPAD_RIGHT  0x0002
#define WII_BTN_DPAD_DOWN   0x0004
#define WII_BTN_DPAD_UP     0x0008
#define WII_BTN_PLUS        0x0010
// Byte 2 (buttons_low)
#define WII_BTN_TWO         0x0100
#define WII_BTN_ONE         0x0200
#define WII_BTN_B           0x0400
#define WII_BTN_A           0x0800
#define WII_BTN_MINUS       0x1000
#define WII_BTN_HOME        0x8000

// USB HID Keyboard key codes (from HID Usage Tables)
#define KEY_NONE            0x00
#define KEY_RETURN          0x28  // Return/Enter
#define KEY_ESCAPE          0x29  // Escape
#define KEY_SPACEBAR        0x2C  // Spacebar
#define KEY_F3              0x3C  // F3
#define KEY_F4              0x3D  // F4
#define KEY_F11             0x44  // F11
#define KEY_F12             0x45  // F12
#define KEY_RIGHT_ARROW     0x4F
#define KEY_LEFT_ARROW      0x50
#define KEY_DOWN_ARROW      0x51
#define KEY_UP_ARROW        0x52

// Button-to-key mapping entry
struct ButtonMapping {
    uint16_t wiimote_mask;
    uint8_t  hid_keycode;
    const char* label;
};

// Complete mapping table
static const ButtonMapping BUTTON_MAP[] = {
    { WII_BTN_DPAD_UP,    KEY_UP_ARROW,    "Up"         },
    { WII_BTN_DPAD_DOWN,  KEY_DOWN_ARROW,  "Down"       },
    { WII_BTN_DPAD_LEFT,  KEY_LEFT_ARROW,  "Left"       },
    { WII_BTN_DPAD_RIGHT, KEY_RIGHT_ARROW, "Right"      },
    { WII_BTN_A,          KEY_RETURN,      "A->Select"  },
    { WII_BTN_B,          KEY_ESCAPE,      "B->Back"    },
    { WII_BTN_ONE,        KEY_SPACEBAR,    "1->Play"    },
    { WII_BTN_TWO,        KEY_F4,          "2->Home"    },
    { WII_BTN_PLUS,       KEY_F12,         "+->VolUp"   },
    { WII_BTN_MINUS,      KEY_F11,         "-->VolDn"   },
    { WII_BTN_HOME,       KEY_F3,          "Home->Apps" },
};

static const int BUTTON_MAP_SIZE = sizeof(BUTTON_MAP) / sizeof(BUTTON_MAP[0]);
