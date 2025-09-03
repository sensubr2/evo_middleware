/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MLME_AUTH_H_INCLUDED_
#define _JWIFI_MLME_AUTH_H_INCLUDED_

#define AUTH_TIMEOUT		5000

/*
 * State machine: states, evvents, total function #
 */

#define AUTH_REQ_IDLE		0
#define AUTH_WAIT_SEQ2		1
#define AUTH_WAIT_SEQ4		2
#define MAX_AUTH_STATE		3

#define MT2_MLME_AUTH_REQ	0
#define MT2_PEER_AUTH_EVEN	1
#define MT2_AUTH_TIMEOUT	2
#define MT2_PEER_DEAUTH		3
#define MAX_AUTH_MSG		4

typedef struct jwifi_mlme_auth_req {
    uint8_t	addr[MAC_ADDR_LEN];
    uint16_t	alg;
    uint32_t	timeout;
} jwifi_mlme_auth_req_t;

result_t jwifi_mlme_auth_init(jrt_softc_t *sc, void **stm_handler);
void jwifi_mlme_auth_uninit(void *stm_handler);
void *jwifi_mlme_auth_get_stm(void *stm_handler);
void jwifi_mlme_auth_reset(void *stm_handler);

#endif

