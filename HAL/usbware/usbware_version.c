/*****************************************************************************
* Copyright (c) 2010  : NDS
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
*  Project Name        : USBware
*  Task/Module Name    : USBware
*  File Name           : usbware_version.c
*  Author              : Thangarasu K
*  Originated          : 03/08/2011
*
*  Description         : Contains the latest version information of USBware.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Version (1.0.5)

Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
ULive01462248 : CLONE of 1290595: [USBware] CDMA dongle is not working in 1X mode in DS340T
----------------  END OF VERSION DESCRIPTION  -----------------------------*/

#define USBWARE_VERSION_STRING    ("1_0_5")

/*******************************************************************************
*  Function Name   : USBWARE_GetVersion
*  Description     : Returns the USBware version.
*
*  Parameters      : None
*
*  Returns         : USBware Version string.
*
******************************************************************************/
char* USBWARE_GetVersion(void)
{
    return (USBWARE_VERSION_STRING);
}

