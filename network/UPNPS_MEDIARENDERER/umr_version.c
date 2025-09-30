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
*  Task/Module Name     :
*  File Name            :  umr_version.c
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:     $$Date:    16:40:00  $
*
*****************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------
Syntax:
    Version is in x.x.y format

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.

Description:
CR: 01504902-[CD-AVT] Companion Device(Playback) Pin Handling
----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define UMR_VERSION_STRING    ("1.0.22")


/*Function Prototypes*/
char * UMR_GetVersion ( void );

/*******************************************************************************
*  Function Name   : UMR_GetVersion
*  Description     : Returns the MHC version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * UMR_GetVersion ( void )
{
    return (UMR_VERSION_STRING);
}

