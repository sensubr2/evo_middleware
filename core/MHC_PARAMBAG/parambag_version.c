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
*  Task/Module Name     :  PARAMBAG
*  File Name            :  parambag_version.c
*  Author               :  Chandrashekar D kadlajji 
*  Originated           :  04/10/2010
*
*  Description          : Contains the latest version of paramabg Component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   chandrashekark  $$Date:   Feb 27 2009 16:40:00  $
*
*****************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Version (2.0.0)

Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description: CQ 1281350 - [Self Raised CQ] MRDVR WP1.5 - Development changes - Parambag.

Note:
    Apart from the above version define following defines are expected from
    makefile
        1. MHC_BUILD_TARGET - Target name (string).
        2. MHC_BUILD_TYPE - Build type (release/debug/debug_selected).

----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the PARAMBAG_VERSION_STRING
 * from parambag_version.c and include version.h which inturn has MHC_PARAMBAG_VERSION_STRING,
 * MHC_PARAMBAG_VERSION_DATE and MHC_PARAMBAG_VERSION_TIME.
 * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/
#include "version.h"


/* Function prototype. Refer CQ 1142780 */
char * PARAMBAG_GetVersion ( void );


/*******************************************************************************
*  Function Name   : PARAMBAG_GetVersion
*  Description     : Returns the PARAMBAG version string.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * PARAMBAG_GetVersion ( void )
{
    return ((char*)(MHC_PARAMBAG_VERSION_STRING " " MHC_PARAMBAG_VERSION_DATE " " MHC_PARAMBAG_VERSION_TIME ));
}

