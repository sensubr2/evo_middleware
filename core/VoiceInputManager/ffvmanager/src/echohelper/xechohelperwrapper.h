/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef _XECHO_HELPERWRAPPER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"




#define _XECHO_HELPERWRAPPER_H_

SYSTEM_STATUS xecho_helper_warpper_init(const int priority);
SYSTEM_STATUS xecho_helper_warpper_start_capture(void);
SYSTEM_STATUS xecho_helper_warpper_stop_capture(void);
SYSTEM_STATUS xecho_helper_warpper_terminate(void);


#endif /*_XECHO_HELPERWRAPPER_H_*/

