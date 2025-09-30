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
*  Project Name        : MDM
*  Task/Module Name    : MDM Version
*  File Name           : mdm_version.c
*  Author              : Mahind PG
*  Originated          : 25/04/13
*
*  Description         : Contains the latest version information of MDM.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
    ULive02348569 - PCLint Warning Removal

----------------  END OF VERSION DESCRIPTION  -----------------------------*/

#define MDM_VERSION_STRING    ("0.0.0")


char* MDM_GetVersion(void);

/*******************************************************************************
*  Function Name   : MDM_GetVersion
*  Description     : Returns the MDM version.
*
*  Parameters      : None
*
*  Returns         : MDM Version string.
*
******************************************************************************/
char* MDM_GetVersion(void)
{
    return (MDM_VERSION_STRING);
}


