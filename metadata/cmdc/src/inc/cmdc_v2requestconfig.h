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

#ifndef _CMDC_V2REQUESTCONFIG_H
#define _CMDC_V2REQUESTCONFIG_H

#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_filter_sort.h"
#include "cmdc_api.h"

CMDC_Urlg_Request_Config_t *CMDC_Get_requestConfigArray(void);

#ifdef BSKYB_SUPPORT_HEP_WITH_OIG
uint32_t CMDC_Get_requestConfigArraySize(void);
#endif

#endif /* _CMDC_V2REQUESTCONFIG_H */





