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
*  Project Name         :  Evolution
*  Task/Module Name     :  UPNPS UMS DM
*  File Name            :  ums_dm_version.c
*  Author               :  Madhusudhan Nagaraju
*  Originated           :
*
*  Description          : Contains the latest version UMS DM component.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  ------------------------------*/
/******************************************************************************
Version (1.0.42_1)

Description:
ULive01715808 - BillonView CR without SAC4 from CORE

******************************************************************************/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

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
#define UPNPS_UMS_DM_BUILD_RCSID(version, target, buildtype) \
    "@@UPNPS_UMS_DM@ObjectVer@"version"@"target"@"buildtype"@"UPNPS_UMS_DM_VERSION_DATE" "UPNPS_UMS_DM_VERSION_TIME"@"

static const char UPNPS_UMS_DM_RcsId[] =
    UPNPS_UMS_DM_BUILD_RCSID(UPNPS_UMS_DM_VERSION_STRING, UPNPS_UMS_DM_BUILD_TARGET, UPNPS_UMS_DM_BUILD_TYPE);

/*Function Prototypes*/
char * UPNPS_UMS_DM_GetVersion(void);
char * GetUMSDMRcsId(void);

/*******************************************************************************
 *
 *  Function Name   : UPNPS_UMS_DM_GetVersion
 *  Description     : Returns the UMS DM version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * UPNPS_UMS_DM_GetVersion(void)
{
    return(UPNPS_UMS_DM_VERSION_STRING " "UPNPS_UMS_DM_VERSION_DATE " " UPNPS_UMS_DM_VERSION_DATE);
}

/*******************************************************************************
 *
 *  Function Name   : GetUMSDMRcsId
 *  Description     : Returns the RCSID for UMS DM
 *
 *  Parameters      : None
 *
 *  Returns         : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetUMSDMRcsId(void)
{
    return((char *)UPNPS_UMS_DM_RcsId);
}

