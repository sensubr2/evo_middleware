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
*  Task/Module Name     :  Common Utils
*  File Name            :  common_utils_version.c
*  Author               :  Prabhu Murali
*  Originated           :  17/02/2009
*
*  Description          : Contains the latest version of common_utils component.
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/******************************************************************************
Version (2.0.2)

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

Description:
ULive01490444: [MH Core ] Need to Handle FLM properly in the case of FEATURE_IP_PDL  is off FEATURE_IP_ABR_STREAMING is on

 ******************************************************************************/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the COMMON_UTILS_VERSION_STRING, __DATE__ and __TIME__
 * from common_utils_version.c and include version.h which inturn has COMMON_UTILS_VERSION_STRING, COMMON_UTILS_VERSION_DATE and  COMMON_UTILS_VERSION_TIME.
 * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/
#include "version.h"

/* Macro to build RCSID */
#define COMMON_UTILS_BUILD_RCSID(version, target, buildtype) \
    "@@common utils@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

/* Macro to build WHAT.com version string */
#define COMMON_UTILS_BUILD_VERSION_WHAT(version, target, buildtype) \
     "@(#) COMMON_UTILS Version: " version \
     " Target: " target \
     " Buildtype: " buildtype \
     " Date: "__DATE__" "__TIME__


static const char CommonUtils_RcsId[] =
    COMMON_UTILS_BUILD_RCSID(COMMON_UTILS_VERSION_STRING, COMMON_UTILS_BUILD_TARGET, COMMON_UTILS_BUILD_TYPE);

static const char CommonUtils_What_Com_Id[] =
    COMMON_UTILS_BUILD_VERSION_WHAT(COMMON_UTILS_VERSION_STRING, COMMON_UTILS_BUILD_TARGET, COMMON_UTILS_BUILD_TYPE);

#ifdef ENABLE_LP64_SUPPORT
char * CommonUtils_GetVersion(void);
char * GetCommonUtilsRcsId(void);
const char * CommonUtils_WhatComId(void);
#endif /* ENABLE_LP64_SUPPORT */


/*******************************************************************************
 *
 *  Function Name   : CommonUtils_GetVersion
 *  Description     : Returns the COMMON_UTILS version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * CommonUtils_GetVersion(void)
{
    return(COMMON_UTILS_VERSION_STRING " "COMMON_UTILS_VERSION_DATE" " COMMON_UTILS_VERSION_TIME);
}


/*******************************************************************************
 *
 *  Function Name   : GetCommonUtilsRcsId
 *  Description     : Returns the RCSID for COMMON_UTILS.
 *
 *  Parameters      : None
 *
 *  Returns         : Character pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetCommonUtilsRcsId(void)
{
    return((char *)CommonUtils_RcsId);
}


/*******************************************************************************
 *
 *  Function Name   : CommonUtils_WhatComId
 *  Description     : Returns the WHAT.com for COMMON_UTILS.
 *
 *  Parameters      : None
 *
 *  Returns         : Character pointer pointing to the WHAT.com string.
 *
 ******************************************************************************/
const char * CommonUtils_WhatComId(void)
{
    return CommonUtils_What_Com_Id;
}


