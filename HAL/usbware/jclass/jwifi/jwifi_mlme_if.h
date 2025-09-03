/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MLME_IF_H_INCLUDED_
#define _JWIFI_MLME_IF_H_INCLUDED_

/* State machine: states, events, total function # */

#define STM_IF_STATE_IDLE		0
#define STM_IF_STATE_SCANNING		1
#define STM_IF_STATE_ASSOC_BSSID	2
#define STM_IF_STATE_ASSOC_SSID		4
#define STM_IF_STATE_DISASSOC		5
#define STM_IF_STATE_MAX	        6

#define STM_IF_MSG_SCAN_START		0
#define STM_IF_MSG_SCAN_FINISH		1
#define STM_IF_MSG_ASSOC_BSSID_START	2
#define STM_IF_MSG_ASSOC_BSSID_FINISH	3
#define STM_IF_MSG_ASSOC_SSID_START	4
#define STM_IF_MSG_ASSOC_SSID_FINISH	5
#define STM_IF_MSG_ASSOC_BSS_START	6
#define STM_IF_MSG_ASSOC_BSS_FINISH	7
#define STM_IF_MSG_DISASSOC_START	8
#define STM_IF_MSG_DISASSOC_FINISH	9
#define STM_IF_MSG_LINK_DOWN		10
#define STM_IF_MSG_MAX			11

result_t jwifi_mlme_if_init(jrt_softc_t *sc, void **stm_handler);
void jwifi_mlme_if_uninit(void *stm_handler);
void *jwifi_mlme_if_get_stm(void *stm_handler);
void jwifi_mlme_if_reset(void *stm_handler);

#endif


