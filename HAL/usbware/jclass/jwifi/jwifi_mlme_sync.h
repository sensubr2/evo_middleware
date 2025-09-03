/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MLME_SYNC_H_INCLUDED_
#define _JWIFI_MLME_SYNC_H_INCLUDED_

#define SCAN_PASSIVE			18
#define SCAN_ACTIVE			19
#define FAST_SCAN_ACTIVE		24

/* State machine: states, events, total function # */
#define SYNC_IDLE                       0
#define JOIN_WAIT_BEACON                1
#define SCAN_LISTEN                     2
#define MAX_SYNC_STATE                  3

#define MT2_MLME_SCAN_REQ               0
#define MT2_MLME_JOIN_REQ               1
#define MT2_MLME_START_REQ              2
#define MT2_PEER_BEACON                 3
#define MT2_PEER_PROBE_RSP              4
#define MT2_PEER_ATIM                   5
#define MT2_SCAN_TIMEOUT                6
#define MT2_BEACON_TIMEOUT              7
#define MT2_ATIM_TIMEOUT                8
#define MT2_PEER_PROBE_REQ              9
#define MAX_SYNC_MSG                    10

typedef struct jrt_mlme_scan_req {
    uint8_t	bssid[MAC_ADDR_LEN];
    uint8_t	bss_type;
    uint8_t	scan_type;
    uint8_t	ssid_len;
    uint8_t	ssid[MAX_LEN_OF_SSID];
} jrt_mlme_scan_req_t;

typedef struct jwifi_mlme_join_req {
    jwifi_bss_t	bss;
} jwifi_mlme_join_req_t;

result_t jwifi_mlme_sync_init(jrt_softc_t *sc, void **stm_handler);
void jwifi_mlme_sync_uninit(void *stm_handler);
void *jwifi_mlme_sync_get_stm(void *stm_handler);
void jwifi_mlme_sync_reset(void *stm_handler);
    
#endif

