#ifndef _NCM_SERVER_NGI_EVENT_H_
#define _NCM_SERVER_NGI_EVENT_H_
/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <ncm_server_scheduler.h>

#include <ncm_server_ngi_main.h>    /* for NGI defines */


SYSTEM_STATUS ncm_ngi_event_init_wanip_listener(void);

SYSTEM_STATUS ncm_ngi_event_term_wanip_listener(void);

SYSTEM_STATUS ncm_ngi_event_init_wifi_listener(void);

SYSTEM_STATUS ncm_ngi_event_term_wifi_listener(void);

#endif /* _NCM_SERVER_NGI_EVENT_H_ */
