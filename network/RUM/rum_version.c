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
*  Task/Module Name     :  RUM
*  File Name            :  rum_version.c
*  Author               :  Sujit P
*  Originated           :  20/09/2011
*
*  Description          : Contains the latest version of Remote UI Manager Component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sujitp  $$Date:   Sep 20 2011 16:40:00  $
*
*
*****************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
ULive01715722-VNC Task Creation fails in debug selected build

----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define RUM_VERSION_STRING    ("1.0.11")


/*Function Prototypes*/
char * RUM_GetVersion ( void );

/*******************************************************************************
*  Function Name   : MHC_GetVersion
*  Description     : Returns the MHC version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * RUM_GetVersion ( void )
{
    return (RUM_VERSION_STRING);
}

