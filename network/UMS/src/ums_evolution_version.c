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
*  Project Name         :  Fusion
*  Task/Module Name     :  UMS
*  File Name            :  ums_version_evolution.c
*  Author               :  Madhusudhan Nagaraju
*  Originated           :  20/07/2007
*
*  Description          : Contains the latest version UMS component.
*
******************************************************************************
/*
 * For automating the version generation of all components, removed the CORE_4_0_VERSION_STRING,
 * MHCORE_DATE_STRING and MHCORE_TIME_STRING from core_version.c and include version.h which
 * inturn has CORE_4_0_VERSION_STRING, CORE_4_0_VERSION_DATE and CORE_4_0_VERSION_TIME.
 *
 * On rebasing to baseline: MHC_BUILD_TOOLS_13.47_MHC_BUILD_TOOLS_MAIN_2_Int@\MHC_UTILITIES_PROJECTS,
 * version.h is generated in build time which resides in path \MHC_BUILD\MHC_BuildTree
 * No need to modify core version in core_version.c anymore. If Needed the version can be refered
 * from \MHC_BUILD\MHC_BuildTree\version.h
 */
#include "version.h"

/* Macro to build RCSID */
#define UMS_BUILD_RCSID(version, target, buildtype) \
    "@@UMS@ObjectVer@"version"@"target"@"buildtype"@"UMS_VERSION_DATE" "UMS_VERSION_TIME"@"

static const char UMS_RcsId[] =
    UMS_BUILD_RCSID(UMS_VERSION_STRING, UMS_BUILD_TARGET, UMS_BUILD_TYPE);

/*Function Prototypes*/
char * UMS_GetVersion(void);
char * GetUMSRcsId(void);

/*******************************************************************************
 *
 *  Function Name   : UMS_GetVersion
 *  Description     : Returns the UMS version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * UMS_GetVersion(void)
{
    return(UMS_VERSION_STRING " "UMS_VERSION_DATE " " UMS_VERSION_TIME);
}

/*******************************************************************************
 *
 *  Function Name   : GetUMSRcsId
 *  Description     : Returns the RCSID for UMS
 *
 *  Parameters      : None
 *
 *  Returns         : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetUMSRcsId(void)
{
    return((char *)UMS_RcsId);
}

