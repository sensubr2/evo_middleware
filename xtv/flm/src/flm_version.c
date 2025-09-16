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
*  Project Name             :  MOR
*  Task/Module Name     :   File Loader Manager (FLM)
*  File Name                  :  flm_version.c
*  Author                      :  Srikanta Agrawala
*  Originated                 :  09/08/2012
*
*  Description          : Contains the latest version of flm component.
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/******************************************************************************
Version (3.0.5)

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
ULive01491238 - Handling of proper freeing of FLM session.

 ******************************************************************************/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the FLM_VERSION_STRING, __DATE__ and __TIME__
 * from Flm_version.c and include version.h which inturn has FLM_VERSION_STRING, FLM_VERSION_DATE and FLM_VERSION_TIME.
 * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/
#include "version.h"

/* Macro to build RCSID */
#define FLM_BUILD_RCSID(version, target, buildtype) \
    "@@flm@ObjectVer@"version"@"target"@"buildtype"@"FLM_VERSION_DATE" "FLM_VERSION_TIME"@"


/* Function prototypes */
char * Flm_GetVersion(void); /* Refer CQ 1142771 */
char * GetFlmRcsId(void); /* Refer CQ 1142771 */


static const char Flm_RcsId[] =
    FLM_BUILD_RCSID(FLM_VERSION_STRING, FLM_BUILD_TARGET, FLM_BUILD_TYPE);

/*******************************************************************************
 *
 *  Function Name   : Flm_GetVersion
 *  Description     : Returns the FLM version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * Flm_GetVersion(void)
{
    return(FLM_VERSION_STRING " "FLM_VERSION_DATE " " FLM_VERSION_TIME);
}


/*******************************************************************************
 *
 *  Function Name   : GetFlmRcsId
 *  Description     : Returns the RCSID for FLM.
 *
 *  Parameters      : None
 *
 *  Returns         : Character pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetFlmRcsId(void)
{
    return((char *)Flm_RcsId);
}

