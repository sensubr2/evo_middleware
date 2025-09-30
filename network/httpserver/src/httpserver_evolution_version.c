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
*  Task/Module Name     :  HTTPSERVER
*  File Name            :  httpserver_evolution_version.c
*  Author               :  Kishan Godugu
*  Originated           :  06/07/2013
*
*  Description          : Contains the latest version HTTPSEVER component.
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
#define HTTPSERVER_BUILD_RCSID(version, target, buildtype) \
    "@@HTTPSEVER@ObjectVer@"version"@"target"@"buildtype"@"HTTPSERVER_VERSION_DATE" "HTTPSERVER_VERSION_TIME"@"

static const char HTTPSERVER_RcsId[] =
    HTTPSERVER_BUILD_RCSID(HTTPSERVER_VERSION_STRING, HTTPSERVER_BUILD_TARGET, HTTPSERVER_BUILD_TYPE);

/*Function Prototypes*/
char * HTTPSERVER_GetVersion(void);
char * GetHTTPSERVERRcsId(void);

/*******************************************************************************
 *
 *  Function Name   : HTTPSERVER_GetVersion
 *  Description     : Returns the HTTPSERVER version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * HTTPSERVER_GetVersion(void)
{
    return(HTTPSERVER_VERSION_STRING " "HTTPSERVER_VERSION_DATE " " HTTPSERVER_VERSION_TIME);
}

/*******************************************************************************
 *
 *  Function Name   : GetHTTPSERVERRcsId
 *  Description     : Returns the RCSID for HTTPSERVER
 *
 *  Parameters      : None
 *
 *  Returns         : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetHTTPSERVERRcsId(void)
{
    return((char *)HTTPSERVER_RcsId);
}


