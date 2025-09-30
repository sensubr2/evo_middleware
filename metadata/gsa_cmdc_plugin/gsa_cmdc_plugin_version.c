/*****************************************************************************
* Copyright (c) 2011  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : GSA CMDC Plugin
*  File Name           : gsa_cmdc_plugin_version.c
*  Author              : Dilip Kumar
*  Originated          : 09/11/2011
*
*  Description         : Contains the latest version information of GSA CMDC
*                        Plugin.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Version (1.9.35)

Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
Version (1.9.34)
MSCQ2393633 : [GSA_CMDC_PLUGIN] CLONE of 2393621: [EPGEngine] CLONE of 2393570: 
                        IApp to vod:Asset id verification
Version (1.9.35)
MSCQ012345 : Fetching Content DRM Attributes like is_ippv and is_subscription
                       from GSA results. 						
----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#include "version.h"

#define GSA_CMDC_PLUGIN_VERSION_STRING    ("1_9_35")

char* GSA_CMDC_Plugin_GetVersion(void);

/*******************************************************************************
*  Function Name   : GSA_CMDC_Plugin_GetVersion
*  Description     : Returns the GSA CMDC Plugin version.
*
*  Parameters      : None
*
*  Returns         : GSA Version string.
*
******************************************************************************/
char* GSA_CMDC_Plugin_GetVersion(void)
{
    return (GSA_CMDC_PLUGIN_VERSION_STRING);
}

