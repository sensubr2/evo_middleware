/******************************************************************************
*
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without 
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name         :  MOR
*  Task/Module Name     :  CDI Device Broker
*  File Name            :  cdidb_ver.c
*  Author               :  karthiks
*  Originated           :
*
*  Description          : Contains the latest version of CDI Device Broker (CDIDB) component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*
*******************************************************************************/
/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*
Version (1.00)

Syntex:
    @@<Component Name>@ObjectVer@<x.x.x>@<TARGET>@<PRODUCT|DEBUG>@DATE@

    where,
        x           - Represents any digit from 0-99.
        <String>        - Represents any string.
        <String1|String2>   - Represent selection between String1
                      and String2, Not other value can be
                      specified.
        other charater      - Fix string.

Deliverables:
 
CQs Fixed
------------


Modified Files: 
cdidb.c, cdidb.h, cdidb_dbg.h, cdidb_priv.h, cdidb_ver.c, makefile, src.mk

Compiled for:
XH1

Tested for:
Xh1

*/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define CDIDB_VERSION            "1.00"
#define CDIDB_BASELINE_DATE      "Dec 01 2010"         
#define CDIDB_BASELINE_TIME      "19:00:00"

#ifndef MS_STUBS_INCLUDE
#include "xtvser_common.h"
#else
#define XTVSER_VERSION_STRING(component_str, version_str)\
    "Component Name: "component_str" Version String:"version_str
#endif

char *cdidb_ver_string = XTVSER_VERSION_STRING("CDIDB", CDIDB_VERSION);

/* CDIDB RCSID */
#define CDIDB_BUILD_RCSID(version, target, buildtype) \
    "@@CDIDB@ObjectVer@"version"@"target"@"buildtype"@"CDIDB_BASELINE_DATE" "CDIDB_BASELINE_TIME"@"

static const char cdidb_RcsId[] =
    CDIDB_BUILD_RCSID(CDIDB_VERSION, CDIDB_BUILD_TARGET, CDIDB_BUILD_TYPE);

char *CDIDB_GetVersionString(void);
const char* GetCDIDB_RcsId (void);

/*******************************************************************************
 *
 *  Function Name   : CDIDB_GetVersionString
 *  Description     : Returns the CDIDB version.
 *
 *  Parameters      : None
 *
 *  Returns         : Version string.
 *
 ******************************************************************************/
char *CDIDB_GetVersionString(void)
{
    return cdidb_ver_string;
}

/*******************************************************************************
 *
 *  Function Name   : GetCDIDB_RcsId
 *  Description     : Returns the RCSID for CDIDB.
 *
 *  Parameters      : None
 *
 *  Returns         : Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
const char* GetCDIDB_RcsId (void)
{
    return(cdidb_RcsId);
}




