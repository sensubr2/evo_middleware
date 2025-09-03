
/*
    Copyright (c) Synamedia Limited 2019


    P R O P R I E T A R Y & C O N F I D E N T I A L


    The copyright of this code and related documentation together with

    any other associated intellectual property rights are vested in

    Synamedia Limited and may not be used except in accordance with the terms

    of the licence that you have entered into with Synamedia Limited.

    Use of this material without an express license from Synamedia Limited

    shall be an infringement of copyright and any other intellectual

    property rights that may be incorporated with this material.

*/

/******************************************************************************
*  Project Name        :  EVO_CONNECT
*
*  Task/Module Name    :
*
*  File Name           :  shim_dev_share.h
*
******************************************************************************/

#ifndef _SHIM_DEV_SHARE_H
#define _SHIM_DEV_SHARE_H

/* Std Lib Headers */
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>

/*cdi*/
#include "swconfig.h"

/*hdi*/
#include "ucos.h"
#include "type.h"

#include "hditype.h"

int  SHIMDEVSHARE_CloseDevices();

int  SHIMDEVSHARE_ReopenDevices();

void Notify_GFX_Device_Release_ToSHIM(void);

void Notify_GFX_Device_ReInit_ToSHIM(void);

HDI_STATUS SHIMDEVSHARE_BlenderRelease();

HDI_STATUS SHIMDEVSHARE_BlenderReInit();

#endif // _SHIM_DEV_SHARE_H
