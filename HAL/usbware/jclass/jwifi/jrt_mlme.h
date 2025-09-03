/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_MLME_H_INCLUDED_
#define _JRT_MLME_H_INCLUDED_

/* Status code definitions */
#define MLME_SUCCESS				0
#define MLME_UNSPECIFY_FAIL			1
#define MLME_CANNOT_SUPPORT_CAP			10
#define MLME_REASSOC_DENY_ASSOC_EXIST		11 
#define MLME_ASSOC_DENY_OUT_SCOPE		12
#define MLME_ALG_NOT_SUPPORT			13
#define MLME_SEQ_NR_OUT_OF_SEQUENCE		14
#define MLME_REJ_CHALLENGE_FAILURE		15
#define MLME_REJ_TIMEOUT			16
#define MLME_ASSOC_REJ_UNABLE_HANDLE_STA	17
#define MLME_ASSOC_REJ_DATA_RATE		18

#define MLME_ASSOC_REJ_NO_EXT_RATE		22
#define MLME_ASSOC_REJ_NO_EXT_RATE_PBCC		23
#define MLME_ASSOC_REJ_NO_CCK_OFDM		24

#define MLME_INVALID_FORMAT			0x51
#define MLME_FAIL_NO_RESOURCE			0x52
#define MLME_STATE_MACHINE_REJECT		0x53
#define MLME_MAC_TABLE_FAIL			0x54

#define MAX_LEN_OF_MLME_BUFFER			2048
#define MAX_LEN_OF_MLME_QUEUE			10

 /* STA MLME state mahcines */
#define ASSOC_STATE_MACHINE		1
#define AUTH_STATE_MACHINE		2
#define SYNC_STATE_MACHINE		4
#define MLME_CNTL_STATE_MACHINE		5
#define WPA_STATE_MACHINE		6
#define IF_STATE_MACHINE		7

typedef struct jwifi_mlme_queue_elem {
    uint32_t	machine;
    uint32_t	msg_type;
    uint32_t	msg_len;
    uint32_t	time_stamp;
    uint8_t	rssi;
    uint8_t	signal;
    uint8_t	channel;
    bool_t	occupied;
    bool_t	req_is_from_ndis;
    uint8_t	msg[MAX_LEN_OF_MLME_BUFFER];
} jwifi_mlme_queue_elem_t;

result_t jwifi_mlme_init(jrt_softc_t *sc, void **mlme_handler);
void jwifi_mlme_uninit(void *mlme_handler);

result_t jwifi_mlme_start(void *mlme_handler);
void jwifi_mlme_stop(void *mlme_handler);

void jwifi_mlme_reset(void *mlme_handler);

void jwifi_mlme_stm_set_state(void *mlme_handler, uint32_t machine, 
    uint32_t state);

uint32_t jwifi_mlme_stm_get_state(void *mlme_handler, uint32_t machine);

bool_t jwifi_mlme_enqueue(void *mlme_handler, uint32_t machine, 
    uint32_t msg_type, uint32_t msg_len, void *msg);

bool_t jwifi_mlme_enqueue_for_receive(void *mlme_handler, uint8_t rssi,
    uint32_t msg_len, void *msg, uint8_t signal);

#endif

