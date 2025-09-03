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
*  Task/Module Name     :  MH.Navigator
*  File Name            :  nav_version.c
*  Author               :  Chandrashekar D kadlajji
*  Originated           :  04/10/2010
*
*  Description          : Contains the latest version of Navigator Component.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Version (2.1.30)

Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
    ULive01754730:[Self Raised CQ] Compilation Error in Navtools

----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the NAV_VERSION_STRING
 * from Nav_version.c and include version.h which inturn has MHC_NAVIGATOR_VERSION_STRING, MHC_NAVIGATOR_VERSION_DATE and MHC_NAVIGATOR_VERSION_TIME.
 * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/
#include "version.h"

/*******************************************************************************
*  Function Name   : NAV_GetVersion
*  Description     : Returns the NAV version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * NAV_GetVersion ( void )
{
    return ((char*)(MHC_NAVIGATOR_VERSION_STRING " " MHC_NAVIGATOR_VERSION_DATE " " MHC_NAVIGATOR_VERSION_TIME));
}

