#pragma once
// Bluedroid internal L2CAP API declarations for ESP32 Arduino framework
// These types and functions exist in libbt.a but have no public Arduino headers.
// Sourced from ESP-IDF v4.4: components/bt/host/bluedroid/stack/include/stack/

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ─── Basic Bluedroid types ───────────────────────────────────────────

typedef uint8_t  UINT8;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef bool     BOOLEAN;

#define BD_ADDR_LEN 6
typedef uint8_t BD_ADDR[BD_ADDR_LEN];

// ─── BT_HDR — Bluetooth packet header ───────────────────────────────

typedef struct {
    uint16_t event;
    uint16_t len;
    uint16_t offset;
    uint16_t layer_specific;
    uint8_t  data[];
} BT_HDR;

#define BT_HDR_SIZE (sizeof(BT_HDR))
#define L2CAP_MIN_OFFSET 13

// ─── HID L2CAP PSMs ─────────────────────────────────────────────────

#define HID_PSM_CONTROL   0x0011
#define HID_PSM_INTERRUPT 0x0013

// ─── L2CAP result codes ─────────────────────────────────────────────

#define L2CAP_CONN_OK              0
#define L2CAP_CONN_PENDING         1
#define L2CAP_CONN_NO_PSM          2
#define L2CAP_CONN_SECURITY_BLOCK  3
#define L2CAP_CONN_NO_RESOURCES    4

#define L2CAP_CFG_OK                     0
#define L2CAP_CFG_UNACCEPTABLE_PARAMS    1

#define L2CAP_DW_SUCCESS   0
#define L2CAP_DW_FAILED    1
#define L2CAP_DW_CONGESTED 2

// ─── Transport types ────────────────────────────────────────────────

typedef uint8_t tBT_TRANSPORT;
#define BT_TRANSPORT_BR_EDR 1
#define BT_TRANSPORT_LE     2

// ─── L2CAP config sub-structures ────────────────────────────────────

typedef struct {
    UINT8  qos_flags;
    UINT8  service_type;
    UINT32 token_rate;
    UINT32 token_bucket_size;
    UINT32 peak_bandwidth;
    UINT32 latency;
    UINT32 delay_variation;
} FLOW_SPEC;

typedef struct {
    UINT8  id;
    UINT8  stype;
    UINT16 max_sdu_size;
    UINT32 sdu_inter_time;
    UINT32 access_latency;
    UINT32 flush_timeout;
} tHCI_EXT_FLOW_SPEC;

typedef struct {
    UINT8  mode;
    UINT8  tx_win_sz;
    UINT8  max_transmit;
    UINT16 rtrans_tout;
    UINT16 mon_tout;
    UINT16 mps;
} tL2CAP_FCR_OPTS;

// ─── L2CAP configuration info ───────────────────────────────────────

typedef struct {
    UINT16             result;
    BOOLEAN            mtu_present;
    UINT16             mtu;
    BOOLEAN            qos_present;
    FLOW_SPEC          qos;
    BOOLEAN            flush_to_present;
    UINT16             flush_to;
    BOOLEAN            fcr_present;
    tL2CAP_FCR_OPTS    fcr;
    BOOLEAN            fcs_present;
    UINT8              fcs;
    BOOLEAN            ext_flow_spec_present;
    tHCI_EXT_FLOW_SPEC ext_flow_spec;
    UINT16             flags;
} tL2CAP_CFG_INFO;

// ─── L2CAP callback typedefs ────────────────────────────────────────

typedef void (tL2CA_CONNECT_IND_CB)(BD_ADDR, UINT16, UINT16, UINT8);
typedef void (tL2CA_CONNECT_CFM_CB)(UINT16, UINT16);
typedef void (tL2CA_CONNECT_PND_CB)(UINT16);
typedef void (tL2CA_CONFIG_IND_CB)(UINT16, tL2CAP_CFG_INFO *);
typedef void (tL2CA_CONFIG_CFM_CB)(UINT16, tL2CAP_CFG_INFO *);
typedef void (tL2CA_DISCONNECT_IND_CB)(UINT16, BOOLEAN);
typedef void (tL2CA_DISCONNECT_CFM_CB)(UINT16, UINT16);
typedef void (tL2CA_QOS_VIOLATION_IND_CB)(BD_ADDR);
typedef void (tL2CA_DATA_IND_CB)(UINT16, BT_HDR *);
typedef void (tL2CA_CONGESTION_STATUS_CB)(UINT16, BOOLEAN);
typedef void (tL2CA_TX_COMPLETE_CB)(UINT16, UINT16);

// ─── L2CAP registration struct ──────────────────────────────────────

typedef struct {
    tL2CA_CONNECT_IND_CB       *pL2CA_ConnectInd_Cb;
    tL2CA_CONNECT_CFM_CB       *pL2CA_ConnectCfm_Cb;
    tL2CA_CONNECT_PND_CB       *pL2CA_ConnectPnd_Cb;
    tL2CA_CONFIG_IND_CB        *pL2CA_ConfigInd_Cb;
    tL2CA_CONFIG_CFM_CB        *pL2CA_ConfigCfm_Cb;
    tL2CA_DISCONNECT_IND_CB    *pL2CA_DisconnectInd_Cb;
    tL2CA_DISCONNECT_CFM_CB    *pL2CA_DisconnectCfm_Cb;
    tL2CA_QOS_VIOLATION_IND_CB *pL2CA_QoSViolationInd_Cb;
    tL2CA_DATA_IND_CB          *pL2CA_DataInd_Cb;
    tL2CA_CONGESTION_STATUS_CB *pL2CA_CongestionStatus_Cb;
    tL2CA_TX_COMPLETE_CB       *pL2CA_TxComplete_Cb;
} tL2CAP_APPL_INFO;

// ─── L2CAP API functions (linked from libbt.a) ─────────────────────

extern UINT16  L2CA_Register(UINT16 psm, tL2CAP_APPL_INFO *p_cb_info);
extern UINT16  L2CA_ConnectReq(UINT16 psm, BD_ADDR p_bd_addr);
extern BOOLEAN L2CA_ConnectRsp(BD_ADDR p_bd_addr, UINT8 id, UINT16 lcid,
                               UINT16 result, UINT16 status);
extern BOOLEAN L2CA_ConfigReq(UINT16 cid, tL2CAP_CFG_INFO *p_cfg);
extern BOOLEAN L2CA_ConfigRsp(UINT16 cid, tL2CAP_CFG_INFO *p_cfg);
extern UINT8   L2CA_DataWrite(UINT16 cid, BT_HDR *p_data);
extern BOOLEAN L2CA_DisconnectReq(UINT16 cid);
extern BOOLEAN L2CA_DisconnectRsp(UINT16 cid);
extern BOOLEAN L2CA_SetIdleTimeoutByBdAddr(BD_ADDR bd_addr, UINT16 timeout,
                                           tBT_TRANSPORT transport);

// ─── OSI memory (linked from libbt.a) ───────────────────────────────

extern void *osi_malloc_func(size_t size);
extern void  osi_free_func(void *ptr);

#ifdef __cplusplus
}
#endif
