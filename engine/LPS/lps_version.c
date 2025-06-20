/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_version.c
 *  \brief LPS version details.
 *
 *  Provides version details of Local Planner service module.
 *

 *
 *  $$Author: Chinnusamy R $
 */

 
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
 
#define LOCAL_PLANNER_SERVICE_VERSION_STRING       "28.22.02"
#define LOCAL_PLANNER_SERVICE_VERSION_DATE         "May 26 2015"
#define LOCAL_PLANNER_SERVICE_VERSION_TIME         "12:01:00"
 
#define LOCAL_PLANNER_SERVICE__BUILD_TARGET
#define LOCAL_PLANNER_SERVICE__BUILD_TYPE
 
 /* Macro to build RCSID */
#define LOCAL_PLANNER_SERVICE_BUILD_RCSID(version, target, buildtype) \
     "@@ServiceDBManager@ObjectVer@"version"@"target"@"buildtype"@"LOCAL_PLANNER_SERVICE_VERSION_DATE" "LOCAL_PLANNER_SERVICE_VERSION_TIME"@"
 
 static const char LPS_RcsId[] =  \
     {LOCAL_PLANNER_SERVICE_BUILD_RCSID(LOCAL_PLANNER_SERVICE_VERSION_STRING, LOCAL_PLANNER_SERVICE__BUILD_TARGET, LOCAL_PLANNER_SERVICE__BUILD_TYPE)};
 
 char* GetLPSVersion(void);
 char* GetLPSRcsId(void);
 
 /******************************************************************************
 *
 * Function Name :   GetLPSVersion
 * Description   :   Returns the LPS version
 *
 * Parameters    :   None
 *
 * Returns       :   version string
 *
 ******************************************************************************/
 char* GetLPSVersion(void)
 {
     return(LOCAL_PLANNER_SERVICE_VERSION_STRING " "LOCAL_PLANNER_SERVICE_VERSION_DATE " " LOCAL_PLANNER_SERVICE_VERSION_TIME);
 }
 
 /******************************************************************************
 *
 * Function Name :   GetLPSRcsId
 * Description   :   Returns the LPS RcsId
 *
 * Parameters    :   None
 *
 * Returns       :   RCSID string
 *
 ******************************************************************************/
 char* GetLPSRcsId(void)
 {
     return((char *)LPS_RcsId);
 }

