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
*  Project Name            :  MOR
*  Task/Module Name        :  CASM
*  File Name               :  casm_version.c
*  Author                  :  DG Patel
*  Originated              :  25/07/2007
*
*  Description             : Contains the latest version of CASM component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 25 2007 16:40:00  $
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*
Version (3.0.12)
CASM_CI_20.14.01.7

Description:
ULive01484330-[OTT DRM- WP02] OTT DRM Live Streaming Support for CASM

*/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the CASM_VERSION_STRING, CASM_DATE_STRING and CASM_TIME_STRING
 * from casm_version.c and include version.h which inturn has CASM_VERSION_STRING, CASM_VERSION_DATE and CASM_VERSION_TIME.
 *
 * On rebasing to baseline:MHC_BUILD_TOOLS_13.32.11_ashwatthb_MHC_BUILD_TOOLS_MAIN_version@\MHC_UTILITIES_PROJECTS,
 * version.h is generated in build time which resides in path /MHC_BUILD/MHC_BuildTree
 * No need to modify casm version in casm_version.c anymore. If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
 */
#include "version.h"

/* Macro to build RCSID */
#define CASM_BUILD_RCSID(version, target, buildtype) \
    "@@CASM@ObjectVer@"version"@"target"@"buildtype"@"CASM_VERSION_DATE" "CASM_VERSION_TIME"@"

static const char CASM_RcsId[] =
    CASM_BUILD_RCSID(CASM_VERSION_STRING, CASM_BUILD_TARGET, CASM_BUILD_TYPE);

/*Function Prototypes*/
char * CASM_GetVersion(void);
char * GetMHCoreCASMRcsId(void);


/*******************************************************************************
 *
 *  Function Name     : CASM_GetVersion
 *  Description       : Returns the RCSID for CASM.
 *
 *  Parameters        : None
 *
 *  Returns           : Version string.
 *
 ******************************************************************************/
char * CASM_GetVersion(void)
{
    return(CASM_VERSION_STRING " "CASM_VERSION_DATE" "CASM_VERSION_TIME);
}

/*******************************************************************************
 *
 *  Function Name     : GetMHCoreCASMRcsId
 *  Description       : Returns the RCSID for CASM.
 *
 *  Parameters        : None
 *
 *  Returns           : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetMHCoreCASMRcsId(void)
{
    return((char *)CASM_RcsId);
}

