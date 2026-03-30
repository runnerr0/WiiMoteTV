#include "wiimote_bt.h"
#include <Arduino.h>
#include <cstring>

extern "C" {
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_bt_api.h"
#include "l2cap_shim.h"
}

// ─── Constants ───────────────────────────────────────────────────────

#define WIIMOTE_NAME_PREFIX  "Nintendo RVL-CNT-01"

// Wiimote HID output report header + command IDs
#define WII_HID_OUTPUT     0xA2
#define WII_HID_INPUT      0xA1
#define WII_CMD_LED         0x11
#define WII_CMD_REPORT_MODE 0x12
#define WII_REPORT_BUTTONS  0x30
#define WII_REPORT_BTN_ACCEL 0x31

// ─── State ───────────────────────────────────────────────────────────

enum WiimoteState {
    WII_DISCONNECTED,
    WII_SCANNING,
    WII_CONNECTING,
    WII_CONNECTED
};

static volatile WiimoteState s_state = WII_DISCONNECTED;
static esp_bd_addr_t s_wiimote_addr = {};
static wiimote_button_callback_t s_button_callback = nullptr;
static uint16_t s_last_buttons = 0;

// L2CAP channel state
static uint16_t s_ctrl_cid = 0;
static uint16_t s_intr_cid = 0;
static bool s_ctrl_configured = false;
static bool s_intr_configured = false;

// Accelerometer (8-bit MSBs from report 0x31, ~128 at rest)
static uint8_t s_accel_x = 128;
static uint8_t s_accel_y = 128;
static uint8_t s_accel_z = 128;

// ─── L2CAP Send Helper ──────────────────────────────────────────────

static void l2cap_send(uint16_t cid, const uint8_t *data, size_t len) {
    BT_HDR *p_buf = (BT_HDR *)osi_malloc_func(BT_HDR_SIZE + L2CAP_MIN_OFFSET + len);
    if (!p_buf) {
        Serial.println("[WII] L2CAP send: malloc failed");
        return;
    }
    p_buf->len = len;
    p_buf->offset = L2CAP_MIN_OFFSET;
    p_buf->event = 0;
    p_buf->layer_specific = 0;
    memcpy((uint8_t *)(p_buf + 1) + L2CAP_MIN_OFFSET, data, len);

    uint8_t result = L2CA_DataWrite(cid, p_buf);
    if (result == L2CAP_DW_FAILED) {
        osi_free_func(p_buf);
        Serial.println("[WII] L2CAP send failed");
    }
}

// ─── Wiimote Commands ────────────────────────────────────────────────

static void wiimote_request_reports() {
    if (s_intr_cid == 0) return;
    uint8_t cmd[] = { WII_HID_OUTPUT, WII_CMD_REPORT_MODE, 0x00, WII_REPORT_BTN_ACCEL };
    l2cap_send(s_intr_cid, cmd, sizeof(cmd));
    Serial.println("[WII] Requested button+accel reports (mode 0x31)");
}

static void wiimote_set_leds_internal(uint8_t led_mask) {
    if (s_intr_cid == 0) return;
    // Bits 4-7 of byte 2 = LEDs 1-4
    uint8_t cmd[] = { WII_HID_OUTPUT, WII_CMD_LED, (uint8_t)(led_mask << 4) };
    l2cap_send(s_intr_cid, cmd, sizeof(cmd));
    Serial.printf("[WII] Set LEDs: 0x%02X\n", led_mask);
}

static void wiimote_on_channels_ready() {
    s_state = WII_CONNECTED;
    Serial.println("[WII] === WIIMOTE CONNECTED ===");
    Serial.println("[WII] Both L2CAP channels established");

    // Prevent idle disconnection
    L2CA_SetIdleTimeoutByBdAddr(s_wiimote_addr, 0, BT_TRANSPORT_BR_EDR);

    // Small delay to let Wiimote settle after L2CAP config
    vTaskDelay(pdMS_TO_TICKS(200));

    // Request button + accelerometer reports
    wiimote_request_reports();

    // Light LED 1 (player 1)
    vTaskDelay(pdMS_TO_TICKS(100));
    wiimote_set_leds_internal(0x01);
}

// ─── L2CAP Callbacks ─────────────────────────────────────────────────

// Incoming connection (Wiimote reconnecting to us)
static void l2cap_connect_ind(BD_ADDR bd_addr, uint16_t lcid, uint16_t psm, uint8_t id) {
    Serial.printf("[WII] L2CAP connect ind: PSM=0x%04X CID=0x%04X\n", psm, lcid);

    // Accept connection
    L2CA_ConnectRsp(bd_addr, id, lcid, L2CAP_CONN_OK, 0);

    // Start configuration
    tL2CAP_CFG_INFO cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.mtu_present = true;
    cfg.mtu = 672;
    L2CA_ConfigReq(lcid, &cfg);

    if (psm == HID_PSM_CONTROL) {
        s_ctrl_cid = lcid;
        memcpy(s_wiimote_addr, bd_addr, BD_ADDR_LEN);
        s_state = WII_CONNECTING;
    } else if (psm == HID_PSM_INTERRUPT) {
        s_intr_cid = lcid;
    }
}

// Our outgoing connection confirmed
static void l2cap_connect_cfm(uint16_t lcid, uint16_t result) {
    Serial.printf("[WII] L2CAP connect cfm: CID=0x%04X result=%d\n", lcid, result);

    if (result == L2CAP_CONN_OK) {
        tL2CAP_CFG_INFO cfg;
        memset(&cfg, 0, sizeof(cfg));
        cfg.mtu_present = true;
        cfg.mtu = 672;
        L2CA_ConfigReq(lcid, &cfg);
    } else {
        Serial.printf("[WII] L2CAP connect failed: %d\n", result);
        if (lcid == s_ctrl_cid) s_ctrl_cid = 0;
        if (lcid == s_intr_cid) s_intr_cid = 0;

        if (s_ctrl_cid == 0 && s_intr_cid == 0) {
            s_state = WII_DISCONNECTED;
        }
    }
}

// Remote sent config request
static void l2cap_config_ind(uint16_t lcid, tL2CAP_CFG_INFO *p_cfg) {
    Serial.printf("[WII] L2CAP config ind: CID=0x%04X\n", lcid);

    tL2CAP_CFG_INFO cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.result = L2CAP_CFG_OK;
    L2CA_ConfigRsp(lcid, &cfg);
}

// Config exchange complete for a channel
static void l2cap_config_cfm(uint16_t lcid, tL2CAP_CFG_INFO *p_cfg) {
    Serial.printf("[WII] L2CAP config cfm: CID=0x%04X result=%d\n",
        lcid, p_cfg ? p_cfg->result : -1);

    if (p_cfg && p_cfg->result != L2CAP_CFG_OK) {
        Serial.printf("[WII] Config rejected: %d\n", p_cfg->result);
        return;
    }

    if (lcid == s_ctrl_cid) {
        s_ctrl_configured = true;
        Serial.println("[WII] Control channel ready");

        // Connect interrupt channel if not already connected (incoming case)
        if (s_intr_cid == 0) {
            s_intr_cid = L2CA_ConnectReq(HID_PSM_INTERRUPT, s_wiimote_addr);
            Serial.printf("[WII] Connecting interrupt channel... CID=0x%04X\n", s_intr_cid);
        }
    } else if (lcid == s_intr_cid) {
        s_intr_configured = true;
        Serial.println("[WII] Interrupt channel ready");
    }

    // Both channels configured = fully connected
    if (s_ctrl_configured && s_intr_configured &&
        s_ctrl_cid != 0 && s_intr_cid != 0) {
        wiimote_on_channels_ready();
    }
}

// Data received
static void l2cap_data_ind(uint16_t lcid, BT_HDR *p_buf) {
    if (!p_buf) return;

    uint8_t *data = (uint8_t *)(p_buf + 1) + p_buf->offset;
    uint16_t len = p_buf->len;

    if (lcid == s_intr_cid && len >= 4 && data[0] == WII_HID_INPUT) {
        // Mask button bits (exclude accel LSBs in bits 5-6 of button bytes)
        uint16_t buttons = (data[2] & 0x1F) | (((uint16_t)(data[3] & 0x9F)) << 8);

        // Accelerometer from report 0x31 (7 bytes: A1 31 BB BB AX AY AZ)
        if (data[1] == WII_REPORT_BTN_ACCEL && len >= 7) {
            s_accel_x = data[4];
            s_accel_y = data[5];
            s_accel_z = data[6];
        }

        if (buttons != s_last_buttons) {
            s_last_buttons = buttons;
            if (s_button_callback) {
                s_button_callback(buttons);
            }
        }
    }

    osi_free_func(p_buf);
}

// Channel disconnected
static void l2cap_disconnect_ind(uint16_t lcid, BOOLEAN ack_needed) {
    Serial.printf("[WII] L2CAP disconnect: CID=0x%04X\n", lcid);

    if (ack_needed) {
        L2CA_DisconnectRsp(lcid);
    }

    // Tear down the other channel too
    if (lcid == s_ctrl_cid) {
        s_ctrl_cid = 0;
        s_ctrl_configured = false;
        if (s_intr_cid) { L2CA_DisconnectReq(s_intr_cid); }
    }
    if (lcid == s_intr_cid) {
        s_intr_cid = 0;
        s_intr_configured = false;
        if (s_ctrl_cid) { L2CA_DisconnectReq(s_ctrl_cid); }
    }

    s_state = WII_DISCONNECTED;
    s_last_buttons = 0;
    Serial.println("[WII] Wiimote disconnected");
}

static void l2cap_disconnect_cfm(uint16_t lcid, uint16_t result) {
    Serial.printf("[WII] L2CAP disconnect cfm: CID=0x%04X\n", lcid);
    if (lcid == s_ctrl_cid) { s_ctrl_cid = 0; s_ctrl_configured = false; }
    if (lcid == s_intr_cid) { s_intr_cid = 0; s_intr_configured = false; }
}

static void l2cap_congestion(uint16_t lcid, BOOLEAN congested) {
    Serial.printf("[WII] L2CAP %s: CID=0x%04X\n",
        congested ? "congested" : "clear", lcid);
}

// ─── L2CAP Registration ──────────────────────────────────────────────

static void register_l2cap() {
    tL2CAP_APPL_INFO appl;
    memset(&appl, 0, sizeof(appl));

    appl.pL2CA_ConnectInd_Cb      = l2cap_connect_ind;
    appl.pL2CA_ConnectCfm_Cb      = l2cap_connect_cfm;
    appl.pL2CA_ConfigInd_Cb       = l2cap_config_ind;
    appl.pL2CA_ConfigCfm_Cb       = l2cap_config_cfm;
    appl.pL2CA_DisconnectInd_Cb   = l2cap_disconnect_ind;
    appl.pL2CA_DisconnectCfm_Cb   = l2cap_disconnect_cfm;
    appl.pL2CA_DataInd_Cb         = l2cap_data_ind;
    appl.pL2CA_CongestionStatus_Cb = l2cap_congestion;

    uint16_t r1 = L2CA_Register(HID_PSM_CONTROL, &appl);
    Serial.printf("[WII] L2CA_Register(0x0011) = 0x%04X\n", r1);

    uint16_t r2 = L2CA_Register(HID_PSM_INTERRUPT, &appl);
    Serial.printf("[WII] L2CA_Register(0x0013) = 0x%04X\n", r2);
}

// ─── GAP Callback ────────────────────────────────────────────────────

static void gap_callback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param) {
    switch (event) {
        case ESP_BT_GAP_DISC_RES_EVT: {
            auto *disc = &param->disc_res;
            char name[64] = {0};
            bool is_wiimote = false;

            for (int i = 0; i < disc->num_prop; i++) {
                if (disc->prop[i].type == ESP_BT_GAP_DEV_PROP_BDNAME) {
                    int len = disc->prop[i].len;
                    if (len > 63) len = 63;
                    memcpy(name, disc->prop[i].val, len);
                    name[len] = '\0';
                    if (strstr(name, WIIMOTE_NAME_PREFIX)) {
                        is_wiimote = true;
                    }
                }
            }

            if (is_wiimote && s_state == WII_SCANNING) {
                memcpy(s_wiimote_addr, disc->bda, sizeof(esp_bd_addr_t));
                Serial.printf("[WII] Found: %s (%02x:%02x:%02x:%02x:%02x:%02x)\n",
                    name,
                    disc->bda[0], disc->bda[1], disc->bda[2],
                    disc->bda[3], disc->bda[4], disc->bda[5]);

                esp_bt_gap_cancel_discovery();

                // Start L2CAP connection — control channel first
                s_state = WII_CONNECTING;
                s_ctrl_configured = false;
                s_intr_configured = false;

                s_ctrl_cid = L2CA_ConnectReq(HID_PSM_CONTROL, s_wiimote_addr);
                Serial.printf("[WII] Connecting control channel... CID=0x%04X\n", s_ctrl_cid);
            }
            break;
        }

        case ESP_BT_GAP_DISC_STATE_CHANGED_EVT: {
            if (param->disc_st_chg.state == ESP_BT_GAP_DISCOVERY_STOPPED) {
                if (s_state == WII_SCANNING) {
                    vTaskDelay(pdMS_TO_TICKS(2000));
                    Serial.println("[WII] Restarting scan...");
                    esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, 10, 0);
                }
            }
            break;
        }

        case ESP_BT_GAP_PIN_REQ_EVT: {
            Serial.println("[WII] PIN requested — sending reversed MAC");
            const uint8_t *local = esp_bt_dev_get_address();
            esp_bt_pin_code_t pin;
            for (int i = 0; i < 6; i++) {
                pin[i] = local[5 - i];
            }
            esp_bt_gap_pin_reply(param->pin_req.bda, true, 6, pin);
            break;
        }

        case ESP_BT_GAP_AUTH_CMPL_EVT: {
            if (param->auth_cmpl.stat == ESP_BT_STATUS_SUCCESS) {
                Serial.println("[WII] Auth OK");
            } else {
                Serial.printf("[WII] Auth fail: %d\n", param->auth_cmpl.stat);
            }
            break;
        }

        default:
            break;
    }
}

// ─── Public API ──────────────────────────────────────────────────────

void wiimote_bt_init(wiimote_button_callback_t callback) {
    s_button_callback = callback;

    // Register GAP callback for discovery and pairing
    esp_bt_gap_register_callback(gap_callback);

    // Wiimote uses legacy PIN pairing (no SSP)
    esp_bt_sp_param_t sp_type = ESP_BT_SP_IOCAP_MODE;
    esp_bt_io_cap_t iocap = ESP_BT_IO_CAP_NONE;
    esp_bt_gap_set_security_param(sp_type, &iocap, sizeof(uint8_t));

    // Register L2CAP PSMs for HID control + interrupt
    register_l2cap();

    // Start scanning
    s_state = WII_SCANNING;
    Serial.println("[WII] Scanning for Wiimote... (press SYNC button)");
    esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, 30, 0);
}

bool wiimote_bt_connected() {
    return s_state == WII_CONNECTED;
}

void wiimote_bt_set_leds(uint8_t led_mask) {
    if (s_state == WII_CONNECTED) {
        wiimote_set_leds_internal(led_mask);
    }
}

void wiimote_bt_reconnect() {
    if (s_state == WII_CONNECTED || s_state == WII_SCANNING) return;

    // Clean up partial L2CAP state
    if (s_ctrl_cid) { L2CA_DisconnectReq(s_ctrl_cid); s_ctrl_cid = 0; }
    if (s_intr_cid) { L2CA_DisconnectReq(s_intr_cid); s_intr_cid = 0; }
    s_ctrl_configured = false;
    s_intr_configured = false;
    s_last_buttons = 0;

    s_state = WII_SCANNING;
    Serial.println("[WII] Restarting scan...");
    esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, 30, 0);
}

uint16_t wiimote_bt_get_buttons() {
    return s_last_buttons;
}

void wiimote_bt_get_accel(uint8_t *x, uint8_t *y, uint8_t *z) {
    if (x) *x = s_accel_x;
    if (y) *y = s_accel_y;
    if (z) *z = s_accel_z;
}
