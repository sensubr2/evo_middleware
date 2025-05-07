/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MLME_CNTL_H_INCLUDED_
#define _JWIFI_MLME_CNTL_H_INCLUDED_

#define OID_802_11_BSSID_LIST_SCAN	0x0508
#define OID_802_11_BSSID		0x050A
#define OID_802_11_SSID			0x0509
#define OID_802_11_DISASSOCIATE		0x0114
#define OID_802_11_LINK_DOWN		0x1000

/* State machine: states, events, total function # */
#define CNTL_IDLE                       0
#define CNTL_WAIT_DISASSOC              1
#define CNTL_WAIT_JOIN                  2
#define CNTL_WAIT_REASSOC               3
#define CNTL_WAIT_START                 4
#define CNTL_WAIT_AUTH                  5
#define CNTL_WAIT_ASSOC                 6
#define CNTL_WAIT_AUTH2                 7
#define CNTL_WAIT_OID_LIST_SCAN         8
#define CNTL_WAIT_OID_DISASSOC          9

#define MT2_ASSOC_CONF                  34
#define MT2_AUTH_CONF                   35
#define MT2_DEAUTH_CONF                 36
#define MT2_DISASSOC_CONF               37
#define MT2_REASSOC_CONF                38
#define MT2_PWR_MGMT_CONF               39
#define MT2_JOIN_CONF                   40
#define MT2_SCAN_CONF                   41
#define MT2_START_CONF                  42
#define MT2_GET_CONF                    43
#define MT2_SET_CONF                    44
#define MT2_RESET_CONF                  45

#define MT2_DEAUTH_IND              	46
#define MT2_ASSOC_IND               	47
#define MT2_DISASSOC_IND            	48
#define MT2_REASSOC_IND             	49
#define MT2_AUTH_IND                	50

#define MT2_SCAN_END_CONF               51
#define MT2_MLME_ROAMING_REQ            52

result_t jwifi_mlme_cntl_init(jrt_softc_t *sc, void **stm_handler);
void jwifi_mlme_cntl_uninit(void *stm_handler);
void *jwifi_mlme_cntl_get_stm(void *stm_handler);
void jwifi_mlme_cntl_reset(void *stm_handler);
void jwifi_mlme_cntl_do_cmd(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem);

#endif

