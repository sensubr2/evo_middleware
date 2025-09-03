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
*  Task/Module Name     :  HDI Platform 
*  File Name            :  hdi_plat_helper_version.c
*  Author               :  Mahind PG
*  Originated           :  09/01/2012
*
*  Description          : Contains the latest version of HDI Platform Helper Component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   mahindpg  $$Date:   Jan 9 2012 16:40:00  $
*
*****************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
ULive01142620 - [HDI Platform Helper] Compilation issue for Bharthi HDI platform.

----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define HPH_VERSION_STRING    ("0.0.3")


/*Function Prototypes*/
char * HDIPlatHelper_GetVersion ( void );

/*******************************************************************************
*  Function Name   : HDIPlatHelper_GetVersion
*  Description     : Returns the HDIPlatHelper version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * HDIPlatHelper_GetVersion ( void )
{
    return (HPH_VERSION_STRING);
}

