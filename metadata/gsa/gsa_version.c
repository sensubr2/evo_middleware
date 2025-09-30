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
*  Project Name        : GSA
*  Task/Module Name    : Global Search Aggregator
*  File Name           : GSA_version.c
*  Author              : Biswajit C
*  Originated          : 06/07/2011
*
*  Description         : Contains the latest version information of GSA.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
    Version (1.7.49)

Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
ULive02391718: [TRUNK]CLONE of 2391032: [GSA][Get Fusion]: Channel logo is not displayed for focused catch up assets under MM -> Anbefalt.
----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#include "gsa.h"

#define GSA_VERSION_STRING    ("1_7_54")

/*******************************************************************************
*  Function Name   : GSA_GetVersion
*  Description     : Returns the GSA version.
*
*  Parameters      : None
*
*  Returns         : GSA Version string.
*
******************************************************************************/
char* GSA_GetVersion(void)
{
    return (GSA_VERSION_STRING);
}

