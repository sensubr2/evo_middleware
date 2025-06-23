/*****************************************************************************
*
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  ServiceDBManager
*  Task/Module Name     :  ServiceDBManager
*  File Name            :  sdbm_version.c
*  Author               :  Ravichandranr
*  Originated           :
*
*  Description          : Contains the latest version of servicedbmanager
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:     $$Date:     $
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*
Version (xx.xx.xx)
Syntex: @@<Component Name>@ObjectVer@<x.x.x>@<TARGET>@<PRODUCT|DEBUG>@DATE@
    where,
        x                   - Represents any digit from 0-99.
        <String>            - Represents any string.
        <String1|String2>   - Represent selection between String1
                              and String2, Not other value can be
                              specified.
        other charater      - Fix string.
*/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

#define SERVICE_DB_MANAGER_VERSION_STRING       "0.0.1"
#define SERVICE_DB_MANAGER_VERSION_DATE         "june 01 2012"
#define SERVICE_DB_MANAGER_VERSION_TIME         "17:04:03"

#define SERVICE_DB_MANAGER__BUILD_TARGET
#define SERVICE_DB_MANAGER__BUILD_TYPE

/* Macro to build RCSID */
#define SERVICE_DB_MANAGER_BUILD_RCSID(version, target, buildtype) \
    "@@ServiceDBManager@ObjectVer@"version"@"target"@"buildtype"@"SERVICE_DB_MANAGER_VERSION_DATE" "SERVICE_DB_MANAGER_VERSION_TIME"@"

static const char SDBM_RcsId[] =  \
    {SERVICE_DB_MANAGER_BUILD_RCSID(SERVICE_DB_MANAGER_VERSION_STRING, SERVICE_DB_MANAGER__BUILD_TARGET, SERVICE_DB_MANAGER__BUILD_TYPE)};

char* GetSdbmVersion(void);
char* GetSdbmRcsId(void);

/******************************************************************************
*
* Function Name :   GetSdbmVersion
* Description   :   Returns the servicedbmanager version
*
* Parameters    :   None
*
* Returns       :   version string
*
******************************************************************************/
char* GetSdbmVersion(void)
{
    return(SERVICE_DB_MANAGER_VERSION_STRING " "SERVICE_DB_MANAGER_VERSION_DATE " " SERVICE_DB_MANAGER_VERSION_TIME);
}

/******************************************************************************
*
* Function Name :   GetSdbmRcsId
* Description   :   Returns the Servicedbmanager RcsId
*
* Parameters    :   None
*
* Returns       :   RCSID string
*
******************************************************************************/
char* GetSdbmRcsId(void)
{
    return((char *)SDBM_RcsId);
}
