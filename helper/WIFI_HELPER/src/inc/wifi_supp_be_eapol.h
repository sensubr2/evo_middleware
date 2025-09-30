/**
*   @file wifi_supp+be_eapol.h
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*
*
*/


#ifndef _WIFI_SUPP_BE_EAPOL_H_
#define _WIFI_SUPP_BE_EAPOL_H_


#ifdef WIFI_SUPP_SM_SUPPORT
#include "wifi_supp_pae_sm.h"


int wifi_eapol_send_hm2(void *data);
int wifi_eapol_send_hm4(void *data);
int wifi_eapol_process_hm(void *data);
#endif /* WIFI_SUPP_SM_SUPPORT */

#endif


