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
*  Project Name        	:  MOR
*  Task/Module Name	:  cdi_proxy
*  File Name        		:  cdi_pro_ver.c
*  Author             	 	:  sajith
*  Originated         		: 
*
*  Description         	: Contains the latest version of CDI-Proxy component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*ULive01506569-Transcoding support in CDI Proxy CI_005_1*/
/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*
Version (CI_0010)

Syntex:
	@@<Component Name>@ObjectVer@<x.x.x>@<TARGET>@<PRODUCT|DEBUG>@DATE@

	where,
		x 			- Represents any digit from 0-99.
		<String> 		- Represents any string.
		<String1|String2>	- Represent selection between String1
					  and String2, Not other value can be
					  specified.
		other charater		- Fix string.

Description:
CQ=>ULive02249862 - Video decoder capabilities v5 support needed CI_0010

Modified file: cdi_proxy.c

*/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#ifndef OLD_VERSION_CONFIG
#include <version.h> 
#else
#define CDI_PROXY_VERSION			"CI_0010"
#endif

#ifndef MS_STUBS_INCLUDE
#include "xtvser_common.h"
#else
#define XTVSER_VERSION_STRING(component_str, version_str)\
	"Compoenet Name: "component_str" Version String:"version_str
#endif

#ifndef OLD_VERSION_CONFIG

const char *CDI_PROXY_VersionString = XTVSER_VERSION_STRING("CDI_PROXY", CDI_PROXY_VERSION_STRING);

/* CDI_PROXY RCSID */
#define CDI_PROXY_BUILD_RCSID(version, target, buildtype) \
	"@@CDI_PROXY@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

static const char CDI_PROXY_RcsId[] = 
	CDI_PROXY_BUILD_RCSID(CDI_PROXY_VERSION_STRING, CDI_PROXY_BUILD_TARGET, CDI_PROXY_BUILD_TYPE);
#else
const char *CDI_PROXY_VersionString = XTVSER_VERSION_STRING("CDI_PROXY", CDI_PROXY_VERSION);

/* CDI_PROXY RCSID */
#define CDI_PROXY_BUILD_RCSID(version, target, buildtype) \
	"@@CDI_PROXY@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

static const char CDI_PROXY_RcsId[] = 
	CDI_PROXY_BUILD_RCSID(CDI_PROXY_VERSION, CDI_PROXY_BUILD_TARGET, CDI_PROXY_BUILD_TYPE);
#endif /* OLD_VERSION_CONFIG */
	
const char *CDI_PROXY_GetVersionString(void);
const char* GetCDI_ProxyRcsId (void);


/*******************************************************************************
 *
 *  Function Name 	: CDI_PROXY_GetVersionString
 *  Description   	: Returns the CDI_PROXY version.
 *
 *  Parameters    	: None
 *
 *  Returns       	: Version string.
 *
 ******************************************************************************/
const char *CDI_PROXY_GetVersionString(void)
{
    return CDI_PROXY_VersionString;
}

/*******************************************************************************
 *
 *  Function Name 	: GetCDI_ProxyRcsId
 *  Description   	: Returns the RCSID for CDI_PROXY.
 *
 *  Parameters    	: None
 *
 *  Returns       	: Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
const char* GetCDI_ProxyRcsId (void)
{
	return(CDI_PROXY_RcsId); 
}


