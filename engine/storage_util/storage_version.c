/*****************************************************************************
* Copyright (c) 2012  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : STORAGE
*  Task/Module Name    : STORAGE
*  File Name           : storage_version.c
*  Author              : RavichandranR
*  Originated          : December 13 2012
*  Description         : Contains the latest version information of STORAGE.
*
*******************************************************************************/
/*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:     $$Date:     $
*
*******************************************************************************/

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

#define STORAGE_UTIL_VERSION_STRING       "0.0.37"
#define STORAGE_UTIL_VERSION_DATE         "June 03 2013"
#define STORAGE_UTIL_VERSION_TIME         "22:30:00"

#define STORAGE_UTIL_VERSION_BUILD_TARGET
#define STORAGE_UTIL_VERSION_BUILD_TYPE

/* Macro to build RCSID */
#define STORAGE_UTIL_BUILD_RCSID(version, target, buildtype) \
    "@@StorageUtil@ObjectVer@"version"@"target"@"buildtype"@"STORAGE_UTIL_VERSION_DATE" "STORAGE_UTIL_VERSION_TIME"@"

static const char STORAGE_UTIL_Rcsid[] =  \
    {STORAGE_UTIL_BUILD_RCSID(STORAGE_UTIL_VERSION_STRING, STORAGE_UTIL_VERSION_BUILD_TARGET, STORAGE_UTIL_VERSION_BUILD_TYPE)};

char* GetStorageUtilVersion(void);
char* GetStorageUtilRcsId(void);

/******************************************************************************
*
* Function Name :   GetStorageUtilVersion
* Description   :   Returns the StorageUtil version
*
* Parameters    :   None
*
* Returns       :   version string
*
******************************************************************************/
char* GetStorageUtilVersion(void)
{
    return(STORAGE_UTIL_VERSION_STRING " "STORAGE_UTIL_VERSION_DATE " " STORAGE_UTIL_VERSION_TIME);
}

/******************************************************************************
*
* Function Name :   GetStorageUtilRcsId
* Description   :   Returns the StorageUtil RcsId
*
* Parameters    :   None
*
* Returns       :   RCSID string
*
******************************************************************************/
char* GetStorageUtilRcsId(void)
{
    return((char *)STORAGE_UTIL_Rcsid);
}

