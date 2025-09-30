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
*  Task/Module Name     :  Real Time Streaming Protocol (RTSP)
*  File Name            :  rtsp_version.c
*  Author               :  Prabhu Murali
*  Originated           :  17/02/2009
*
*  Description          : Contains the latest version of rtsp component.
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/******************************************************************************
Version (1.0.63)

Syntax:
    @@<Component Name>@ObjectVer@<x.x.y>@<TARGET>@<PRODUCT|DEBUG>@DATE@

    where,
        x           - Represents any digit from 0-99.
        y           - Represents any digit from 0-999.
        <String>        - Represents any string.
        <String1|String2>   - Represent selection between String1
                      and String2, Not other value can be
                      specified.
        other charater      - Fix string.

Description:
ULive01496668 - Vod playback failed in the month of DEC in GET and KBW.

 ******************************************************************************/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

/*
 * For automating the version generation of all components, removed the RTSP_VERSION_STRING, __DATE__ and __TIME__
 * from Rtsp_version.c and include version.h which inturn has RTSP_VERSION_STRING, RTSP_VERSION_DATE and RTSP_VERSION_TIME.
 * If Needed the version can be refered from \MHC_BUILD\MHC_BuildTree\version.h
*/
#include "version.h"

/* Macro to build RCSID */
#define RTSP_BUILD_RCSID(version, target, buildtype) \
    "@@rtsp@ObjectVer@"version"@"target"@"buildtype"@"RTSP_VERSION_DATE" "RTSP_VERSION_TIME"@"

static const char Rtsp_RcsId[] =
    RTSP_BUILD_RCSID(RTSP_VERSION_STRING, RTSP_BUILD_TARGET, RTSP_BUILD_TYPE);

char * Rtsp_GetVersion(void) ;
char * GetRtspRcsId(void) ;

/*******************************************************************************
 *
 *  Function Name   : Rtsp_GetVersion
 *  Description     : Returns the RTSP version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char * Rtsp_GetVersion(void)
{
    return(RTSP_VERSION_STRING " "RTSP_VERSION_DATE " " RTSP_VERSION_TIME);
}


/*******************************************************************************
 *
 *  Function Name   : GetRtspRcsId
 *  Description     : Returns the RCSID for RTSP.
 *
 *  Parameters      : None
 *
 *  Returns         : Character pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char * GetRtspRcsId(void)
{
    return((char *)Rtsp_RcsId);
}

