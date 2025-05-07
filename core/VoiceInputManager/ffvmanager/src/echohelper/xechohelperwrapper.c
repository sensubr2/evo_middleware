/*****************************************************************************
        Copyright (c) Synamedia Limited 
     
        P R O P R I E T A R Y & C O N F I D E N T I A L
     
        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
    *******************************************************************************
    *
    * Project Name             : FFV
    * Task/Module Name         : FFV Process
    * File Name                : xechohelperwrapper.c
    * Author                   : Atul
    * Description              : Wrapper on top of OEM libs.
    ***********************************************************************/

#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h> 


/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"

#include "ffvdebug.h"
#include "xecho_mode.h"
#include "xechoipc.h"
#include "xechohelperwrapper.h"
#include "xaudioio.h"


SYSTEM_STATUS xecho_helper_warpper_init(const int priority)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret=0;
    ret = xecho_mode_initialize(priority);
    if (ret != 0)
    {
        FFV_D_ERROR(("xecho init Failed !!!ret {%d} ",ret));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
    }
    return (status);
}
SYSTEM_STATUS xecho_helper_warpper_start_capture(void)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret=0;
    ret = xecho_mode_start_capture();
    if (ret != 0)
    {
        FFV_D_ERROR(("xecho start capture Failed !!!ret {%d}",ret));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
    }
    return (status);
}

SYSTEM_STATUS xecho_helper_warpper_stop_capture(void)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret=0;
    ret = xecho_mode_stop_capture();
    if (ret != 0)
    {
        FFV_D_ERROR(("xecho stop capture Failed !!!ret {%d}",ret));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
    }
    return (status);
}

SYSTEM_STATUS xecho_helper_warpper_terminate(void)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret=0;
    ret = xecho_mode_terminate();
    if (ret != 0)
    {
        FFV_D_ERROR(("xecho terminate Failed !!!ret {%d}",ret));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
    }
    return (status);
}


