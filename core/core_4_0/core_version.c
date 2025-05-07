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
*  Task/Module Name     :  MH Core
*  File Name            :  core_version.c
*  Author               :  DG Patel
*  Originated           :  20/07/2007
*
*  Description          : Contains the latest version of MH Core component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 25 2007 16:40:00  $
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  ------------------------------*/
/******************************************************************************
Version (8.2.14)

Description:
ULive01931494: Long URL support to support Youtube playback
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
#define MHCORE_BUILD_RCSID(version, target, buildtype) \
    "@@MH Core@ObjectVer@"version"@"target"@"buildtype"@"CORE_4_0_VERSION_DATE" "CORE_4_0_VERSION_TIME"@"

static const char MHCore_RcsId[] =
    MHCORE_BUILD_RCSID(CORE_4_0_VERSION_STRING, MHCORE_BUILD_TARGET, MHCORE_BUILD_TYPE);

/*Function Prototypes*/
char * MHCore_GetVersion(void);
char * GetMHCoreRcsId(void);

/*******************************************************************************
 *
 *  Function Name   : MHCore_GetVersion
 *  Description     : Returns the MH Core version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * MHCore_GetVersion(void)
{
    return(CORE_4_0_VERSION_STRING " "CORE_4_0_VERSION_DATE " " CORE_4_0_VERSION_TIME);
}

/*******************************************************************************
 *
 *  Function Name   : GetMHCoreRcsId
 *  Description     : Returns the RCSID for MH Core.
 *
 *  Parameters      : None
 *
 *  Returns         : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetMHCoreRcsId(void)
{
    return((char *)MHCore_RcsId);
}

