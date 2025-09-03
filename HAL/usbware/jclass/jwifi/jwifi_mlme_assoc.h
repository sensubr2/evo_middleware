/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MLME_ASSOC_H_INCLUDED_
#define _JWIFI_MLME_ASSOC_H_INCLUDED_

/* Reason code definitions */
#define REASON_RESERVED                   0
#define REASON_UNSPECIFY                  1
#define REASON_NO_LONGER_VALID            2
#define REASON_DEAUTH_STA_LEAVING         3
#define REASON_DISASSOC_INACTIVE          4
#define REASON_DISASSPC_AP_UNABLE         5
#define REASON_CLS2ERR                    6
#define REASON_CLS3ERR                    7
#define REASON_DISASSOC_STA_LEAVING       8
#define REASON_STA_REQ_ASSOC_NOT_AUTH     9
#define	REASON_INVALID_IE                 13
#define	REASON_MIC_FAILURE                14
#define REASON_4_WAY_TIMEOUT              15
#define REASON_GROUP_KEY_HS_TIMEOUT       16
#define REASON_IE_DIFFERENT               17
#define REASON_MCIPHER_NOT_VALID          18
#define REASON_UCIPHER_NOT_VALID          19
#define REASON_AKMP_NOT_VALID             20
#define REASON_UNSUPPORT_RSNE_VER         21
#define REASON_INVALID_RSNE_CAP           22
#define REASON_8021X_AUTH_FAIL            23
#define REASON_CIPHER_SUITE_REJECTED      24

/* State machine: states, events, total function # */
#define ASSOC_IDLE                      0
#define ASSOC_WAIT_RSP                  1
#define REASSOC_WAIT_RSP                2
#define DISASSOC_WAIT_RSP               3
#define MAX_ASSOC_STATE                 4

#define MT2_MLME_ASSOC_REQ              0
#define MT2_MLME_REASSOC_REQ            1
#define MT2_MLME_DISASSOC_REQ           2  
#define MT2_PEER_DISASSOC_REQ           3
#define MT2_PEER_ASSOC_REQ              4
#define MT2_PEER_ASSOC_RSP              5
#define MT2_PEER_REASSOC_REQ            6
#define MT2_PEER_REASSOC_RSP            7
#define MT2_DISASSOC_TIMEOUT            8
#define MT2_ASSOC_TIMEOUT               9
#define MT2_REASSOC_TIMEOUT             10
#define MAX_ASSOC_MSG                   11

#define ASSOC_TIMEOUT			10000
#define DISASSOC_TIMEOUT		5000

typedef struct jwifi_mlme_assoc_req {
    uint8_t	addr[MAC_ADDR_LEN];
    uint16_t	capability_info;
    uint16_t	listen_intv;
    uint32_t	timeout;
} jwifi_mlme_assoc_req_t;

typedef struct jwifi_mlme_disassoc_req {
    uint8_t	addr[MAC_ADDR_LEN];
    uint16_t	reason;
    uint32_t	timeout;
} jwifi_mlme_disassoc_req_t;

result_t jwifi_mlme_assoc_init(jrt_softc_t *sc, void **stm_handler);
void jwifi_mlme_assoc_uninit(void *stm_handler);
void *jwifi_mlme_assoc_get_stm(void *stm_handler);
void jwifi_mlme_assoc_reset(void *stm_handler);

#endif

