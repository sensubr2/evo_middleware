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
*  Task/Module Name	:  UCOS_wrap
*  File Name        	:  ucos_ver.c
*  Author             	:  sajith
*  Originated         	: 
*
*  Description         	: Contains the latest version of UCOS-Wrap component.
*
******************************************************************************
*
*  Last Modification  (Ref. Clear Case for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*
Version (CI_0050)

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
Enabled compilation for vSTB.

Modified Files: 
ucos_opt.c
makefile

*/

/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/
#define UCOS_WRAP_VERSION				"CI_0050"
#define UCOS_WRAP_BASELINE_DATE		"Mar 03 2016"
#define UCOS_WRAP_BASELINE_TIME		"16:00:00"

#ifndef MS_STUBS_INCLUDE
#include "xtvser_common.h"
#else
#define XTVSER_VERSION_STRING(component_str, version_str)\
	"Compoenet Name: "component_str" Version String:"version_str
#endif

char *UCOS_WRAP_VersionString = XTVSER_VERSION_STRING("UCOS_WRAP", UCOS_WRAP_VERSION);

/* UCOS_WRAP RCSID */
#define UCOS_WRAP_BUILD_RCSID(version, target, buildtype) \
	"@@UCOS_WRAP@ObjectVer@"version"@"target"@"buildtype"@"UCOS_WRAP_BASELINE_DATE" "UCOS_WRAP_BASELINE_TIME"@"

static const char UCOS_WRAP_RcsId[] = 
	UCOS_WRAP_BUILD_RCSID(UCOS_WRAP_VERSION, UCOS_WRAP_BUILD_TARGET, UCOS_WRAP_BUILD_TYPE);

char *UCOS_WRAP_GetVersionString(void);
const char* GetUCOS_WrapRcsId (void);


/*******************************************************************************
 *
 *  Function Name 	: UCOS_WRAP_GetVersionString
 *  Description   	: Returns the UCOS_WRAP version.
 *
 *  Parameters    	: None
 *
 *  Returns       	: Version string.
 *
 ******************************************************************************/
char *UCOS_WRAP_GetVersionString(void)
{
    return UCOS_WRAP_VersionString;
}

/*******************************************************************************
 *
 *  Function Name 	: GetUCOS_WrapRcsId
 *  Description   	: Returns the RCSID for UCOS_WRAP.
 *
 *  Parameters    	: None
 *
 *  Returns       	: Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
const char* GetUCOS_WrapRcsId (void)
{
	return(UCOS_WRAP_RcsId); 
}



