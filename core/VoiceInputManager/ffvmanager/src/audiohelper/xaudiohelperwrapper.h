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
#ifndef _XAUDIO_HELPERWRAPPER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
//#include "diag_log.h"




#define _XAUDIO_HELPERWRAPPER_H_


SYSTEM_STATUS xaudio_helper_warpper_init_and_configure(const int priority);
SYSTEM_STATUS xaudio_helper_warpper_start_audio(void);
SYSTEM_STATUS xaudio_helper_warpper_stop_audio(void);
SYSTEM_STATUS xaudio_helper_warpper_terminate(void);
SYSTEM_STATUS xaudio_helper_warpper_set_write_fd(int32_t fd);




#endif /*_XAUDIO_HELPERWRAPPER_H_*/

