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
*  Task/Module Name     :  MH.Carousel
*  File Name            :  mhc_version.c
*  Author               :  D G Patel
*  Originated           :  27/02/2009
*
*  Description          : Contains the latest version of MH Carousel Component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $$Author:   mahindpg  $$Date:   Jan 13 2012 19:13:00  $
*
*****************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
ULive02057909- [LIVE][Intermittent 8/10][Crash & Reboot] Box reboots on relocking and channel zap across BAT services

----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define MHC_VERSION_STRING    ("1.1.71")

/*Function Prototypes*/
char * MHC_GetVersion ( void );

/*******************************************************************************
*  Function Name   : MHC_GetVersion
*  Description     : Returns the MHC version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * MHC_GetVersion ( void )
{
    return (MHC_VERSION_STRING);
}

