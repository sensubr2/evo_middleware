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
*  Task/Module Name     :  SSM_UPNP
*  File Name            :  ssm_upnp_version.c
*  Author               :  Raghav
*  Originated           :  29/12/2011
*
*  Description          : Contains the latest version of SSM_UPNP Component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   sujitp  $$Date:   Sep 20 2011 16:40:00  $
*
*****************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:

----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define SSM_UPNP_VERSION_STRING    ("66.0.1")

/*Function Prototypes*/
char * SSM_UPNP_GetVersion ( void );

/*******************************************************************************
*  Function Name   : SSM_UPNP_GetVersion
*  Description     : Returns the SSM_UPNP version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * SSM_UPNP_GetVersion ( void )
{
    return (SSM_UPNP_VERSION_STRING);
}























