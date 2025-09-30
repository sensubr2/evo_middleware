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
*  Task/Module Name     :  Network Wrapper
*  File Name            :  nw_version.c
*  Author               :  Susant Rathod
*  Originated           :  30/07/2008
*
*  Description          : Contains the latest version number of Network
*                         wrapper component.
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/******************************************************************************
  Version (1.1.27)
         (x.y.z)
        x,y and z               - Represents any digit from 0-99.
        x                       - Increment with major functionality change
        y                       - Increment with addition of new function
        z                       - Increment with any bug fix

ULive01164599-CLONE of 1160448: [SCTV] STB failed to obtain correct IP address 
				if power on with LAN connected

******************************************************************************/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
  * For automating the version generation of all components, removed the MHC_NETWORK_WRAP_VERSION_STRING
  * from Nw_version.c and include version.h which inturn has MHC_NETWORK_WRAP_VERSION_STRING,
  * MHC_NETWORK_WRAP_VERSION_DATE and MHC_NETWORK_WRAP_VERSION_TIME.
  * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/

#include "version.h"
#ifdef ENABLE_LP64_SUPPORT
/* network wrapper include */
#include "nwtype.h"
#include "nwapi.h"    //NK added prototype to header file for strict compiler warning removal
#endif
/*******************************************************************************
 *
 *  Function Name   : NW_GetVersion
 *  Description     : Returns the Network Wrapper version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * NW_GetVersion(void)
{
    return(MHC_NETWORK_WRAP_VERSION_STRING  " "MHC_NETWORK_WRAP_VERSION_DATE " "MHC_NETWORK_WRAP_VERSION_TIME);
}

