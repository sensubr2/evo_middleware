/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MLME_WPA_H_INCLUDED_
#define _JWIFI_MLME_WPA_H_INCLUDED_

/* State machine: states, events, total function # */
#define STM_WPA_STATE_IDLE              0
#define STM_WPA_STATE_STARTED           1
#define STM_WPA_STATE_WAIT_PAIR3        2
#define STM_WPA_STATE_WAIT_GROUP1       3
#define STM_WPA_STATE_READY       	4
#define STM_WPA_STATE_MAX	        5

#define STM_WPA_MSG_START		0
#define STM_WPA_MSG_STOP		1
#define STM_WPA_MSG_EAP_PACKET		2
#define STM_WPA_MSG_EAPOL_START		3
#define STM_WPA_MSG_EAPOL_LOGOFF	4
#define STM_WPA_MSG_EAPOL_KEY		5
#define STM_WPA_MSG_EAPOL_ASF_ALERT	6
#define STM_WPA_MSG_PAIR1		7
#define STM_WPA_MSG_PAIR3		8
#define STM_WPA_MSG_GROUP1		9
#define STM_WPA_MSG_READY		10
#define STM_WPA_MSG_MAX			11

result_t jwifi_mlme_wpa_init(jrt_softc_t *sc, void **stm_handler);
void jwifi_mlme_wpa_uninit(void *stm_handler);
void *jwifi_mlme_wpa_get_stm(void *stm_handler);
void jwifi_mlme_wpa_reset(void *stm_handler);

#endif

