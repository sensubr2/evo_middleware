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
 *  Task/Module Name     :  CMCF Evolution
 *  File Name            :  cmcf_version.c
 *  Author               :  D G Patel
 *  Originated           :  27/02/2009
 *
 *  Description          : Contains the latest version of CMCF Component.
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. Clear Case for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Feb 27 2009 16:40:00  $
 *
 *****************************************************************************/

 /*----------------------- VERSION DESCRIPTION  -------------------------------
Version (22.36.01)

 Syntax:
     Version is in x.x.y format

     where,
         x           - Represents any digit from 0-99.
         y           - Represents any digit from 0-999.

 Description:
ULive01738245-Support for DIAG levels change through Configuration

 ----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the MHMW_SERV_CMCF_VERSION_STRING, MHMW_SERV_CMCF_DATE_STRING and MHMW_SERV_CMCF_TIME_STRING
 * from core_version.c and include version.h which inturn has CMCF_EVOLUTION_VERSION_STRING, CMCF_EVOLUTION_VERSION_DATE and CMCF_EVOLUTION_VERSION_TIME.
 *
 * On rebasing to baseline:MHC_BUILD_TOOLS_13.32.11_ashwatthb_MHC_BUILD_TOOLS_MAIN_version@\MHC_UTILITIES_PROJECTS,
 * version.h is generated in build time which resides in path /MHC_BUILD/MHC_BuildTree
 * No need to modify core version in cmcf_version.c anymore. If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
 */

#include "version.h"

/*Function Prototypes*/
char * CMCF_GetVersion(void);

/*******************************************************************************
 *
 *  Function Name   : CMCF_GetVersion
 *  Description     : Returns the CMCF Evolution version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * CMCF_GetVersion(void)
{
    return(CMCF_EVOLUTION_VERSION_STRING " "CMCF_EVOLUTION_VERSION_DATE " " CMCF_EVOLUTION_VERSION_TIME);
}

