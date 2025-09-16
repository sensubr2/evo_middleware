/*****************************************************************************
*
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  MOR
*  Task/Module Name     :  Media Session Provider (MSP)
*  File Name            :  msp_version.c
*  Author               :  Prabhu Murali
*  Originated           :  17/02/2009
*
*  Description          : Contains the latest version of msp component.
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/******************************************************************************
Version (1.0.78.1)

Syntax:
    @@<Component Name>@ObjectVer@<x.x.y>@<TARGET>@<PRODUCT|DEBUG>@DATE@

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.
        <String>        - Represents any string.
        <String1|String2>   - Represent selection between String1
                      and String2, Not other value can be
                      specified.
        other charater      - Fix string.

Description: ULive01490410-Support for foxtel REPG requirements

******************************************************************************/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the MSP_VERSION_STRING, __DATE__  and _TIME_
 * from Msp_version.c and include version.h which inturn has MSP_VERSION_STRING, MSP_VERSION_DATE and MSP_VERSION_DATE.
 * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/
#ifdef MW_CORE
#include "version.h"
#else
#define MSP_VERSION_STRING "1.0.78"
#define MSP_VERSION_DATE __DATE__
#define MSP_VERSION_TIME __TIME__
#endif

/* Macro to build RCSID */
#define MSP_BUILD_RCSID(version, target, buildtype) \
    "@@msp@ObjectVer@"version"@"target"@"buildtype"@"MSP_VERSION_DATE" "MSP_VERSION_TIME"@"

/* Macro to build WHAT.com version string */
#define MSP_BUILD_VERSION_WHAT(version, target, buildtype) \
     "@(#) MSP Version: " version \
     " Target: " target \
     " Buildtype: " buildtype \
     " Date: "__DATE__" "__TIME__


/* Function prototypes. Refer CQ 1142765 */
char * Msp_GetVersion(void); 
char * GetMspRcsId(void); 
const char* MSP_WhatComId(void); 


static const char Msp_RcsId[] =
    MSP_BUILD_RCSID(MSP_VERSION_STRING, MSP_BUILD_TARGET, MSP_BUILD_TYPE);

static const char Msp_What_Com_Id[] =
    MSP_BUILD_VERSION_WHAT(MSP_VERSION_STRING, MSP_BUILD_TARGET, MSP_BUILD_TYPE);

/*******************************************************************************
 *
 *  Function Name   : Msp_GetVersion
 *  Description     : Returns the MSP version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * Msp_GetVersion(void)
{
    return(MSP_VERSION_STRING " "MSP_VERSION_DATE " " MSP_VERSION_TIME);
}


/*******************************************************************************
 *
 *  Function Name   : GetMspRcsId
 *  Description     : Returns the RCSID for MSP.
 *
 *  Parameters      : None
 *
 *  Returns         : Character pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetMspRcsId(void)
{
    return((char *)Msp_RcsId);
}


/*******************************************************************************
 *
 *  Function Name   : MSP_WhatComId
 *  Description     : Returns the WHAT.com for MSP.
 *
 *  Parameters      : None
 *
 *  Returns         : Character pointer pointing to the WHAT.com string.
 *
 ******************************************************************************/
const char* MSP_WhatComId(void)
{
    return Msp_What_Com_Id;
}


