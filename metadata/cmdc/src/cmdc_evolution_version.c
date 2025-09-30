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
*  Project Name        : CMDC
*  Task/Module Name    : Content Metadata Discover Component
*  File Name           : cmdc_evolution_version.c
*  Author              : Aravind HT
*  Originated          : 30/11/2011
*
*  Description         : Contains the latest version information of CMDC.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Version (10.9.10)

Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
ULive02238913-[CMDC-C]Event id of content reponse is not retrieved properly.

----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#include "version.h"

#define CMDC_VERSION_STRING    ("10_9_10")

/*TBC: Added proptotype to avoid warning*/
char* CMDC_GetVersion(void);


/*******************************************************************************
*  Function Name   : CMDC_GetVersion
*  Description     : Returns the CMDC version.
*
*  Parameters      : None
*
*  Returns         : Returns the CMDC version.
*
******************************************************************************/
char* CMDC_GetVersion(void)
{
    return (CMDC_VERSION_STRING);
}

