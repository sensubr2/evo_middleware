/******************************************************************************
*
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*
*  Project Name         :  MOR
*  Task/Module Name     :  HDI_CDI_SHIM
*  File Name            :  hdi2cdi_ver.c
*  Author               :  srinivasc
*  Originated           :
*
*
*  Description          : Contains the latest version of HDI_CDI_SHIM component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*
*
*******************************************************************************/
/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*



------------------------------------------------------------
Version (CI_617)

Syntex:
    @@<Component Name>@ObjectVer@<x.x.x>@<TARGET>@<PRODUCT|DEBUG>@DATE@

    where,
        x           - Represents any digit from 0-99.
        <String>        - Represents any string.
        <String1|String2>   - Represent selection between String1
                      and String2, Not other value can be
                      specified.
        other charater      - Fix string.

------------------------------------------------------------

SHIM_2.0 Version CI_617
- US121018- X-HN-AppInfo to store only the latest signal status to be sent to client on CD pause

Files changed:
-----------------
hdishim_common.h
shim_mswrapper.c
shim_playback.c

Compiled for:
----------------
MGW



------------------  END OF VERSION DESCRIPTION  -----------------------------*/

#ifndef OLD_VERSION_COFIG
#include <version.h>
#else
#define HDI_CDI_SHIM_VERSION                    "CI_620"
#define HDI_CDI_SHIM_BASELINE_DATE             "Feb 13 2017"
#define HDI_CDI_SHIM_BASELINE_TIME      "13:00:00"
#endif

#ifndef MS_STUBS_INCLUDE
#include "xtvser_common.h"
#else
#define XTVSER_VERSION_STRING(component_str, version_str)\
    "Compoenet Name: "component_str" Version String:"version_str
#endif

#ifndef OLD_VERSION_COFIG
char *hdi2cdi_VersionString = XTVSER_VERSION_STRING("HDI_CDI_SHIM", HDI_CDI_SHIM_VERSION_STRING);

/* HDI2CDI_Shim RCSID */
#define HDI_CDI_SHIM_BUILD_RCSID(version, target, buildtype) \
    "@@HDI_CDI_SHIM@ObjectVer@"version"@"target"@"buildtype"@"HDI_CDI_SHIM_VERSION_DATE" "HDI_CDI_SHIM_VERSION_TIME"@"

static const char HDI2CDI_RcsId[] =
    HDI_CDI_SHIM_BUILD_RCSID(HDI_CDI_SHIM_VERSION_STRING, HDI_CDI_SHIM_BUILD_TARGET, HDI_CDI_SHIM_BUILD_TYPE);
#else
char *hdi2cdi_VersionString = XTVSER_VERSION_STRING("HDI_CDI_SHIM", HDI_CDI_SHIM_VERSION);

/* HDI2CDI_Shim RCSID */
#define HDI_CDI_SHIM_BUILD_RCSID(version, target, buildtype) \
    "@@HDI_CDI_SHIM@ObjectVer@"version"@"target"@"buildtype"@"HDI_CDI_SHIM_BASELINE_DATE" "HDI_CDI_SHIM_BASELINE_TIME"@"

static const char HDI2CDI_RcsId[] =
    HDI_CDI_SHIM_BUILD_RCSID(HDI_CDI_SHIM_VERSION, HDI_CDI_SHIM_BUILD_TARGET, HDI_CDI_SHIM_BUILD_TYPE);

#endif  /* OLD_VERSION_COFIG */

char *HDI2CDI_GetVersionString(void);
const char* GetHDI2CDI_ShimRcsId (void);

/*******************************************************************************
 *
 *  Function Name   : HDI2CDI_GetVersionString
 *  Description     : Returns the SHIM version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char *HDI2CDI_GetVersionString(void)
{
    return hdi2cdi_VersionString;
}

/*******************************************************************************
 *
 *  Function Name   : GetHDI2CDI_ShimRcsId
 *  Description     : Returns the RCSID for HDI2CDI Shim.
 *
 *  Parameters      : None
 *
 *  Returns         : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
const char* GetHDI2CDI_ShimRcsId (void)
{
    return(HDI2CDI_RcsId);
}


