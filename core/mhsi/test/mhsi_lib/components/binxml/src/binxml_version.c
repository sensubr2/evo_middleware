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
*  Project Name        : BinXML
*  Task/Module Name    : BinXML
*  File Name           : binxml_version.c
*  Author              : LokeshB
*  Originated          : 20/12/2010
*
*  Description         : Contains the latest version information of BinXML.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
Making a .REL Baseline.

----------------  END OF VERSION DESCRIPTION  -----------------------------*/


#define BINXML_VERSION_STRING    ("1.0.10.REL")

/*******************************************************************************
*  Function Name   : MHSI_GetVersion
*  Description     : Returns the MHSI version.
*
*  Parameters      : None
*
*  Returns         : MHSI Version string.
*
******************************************************************************/
char* BINXML_GetVersion(void)
{
    return (BINXML_VERSION_STRING);
}

