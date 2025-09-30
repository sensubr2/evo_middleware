/**
 ******************************************************************
 *
 * @file nw_version.c
 *
 * Copyright (c) CISCO Video Technology 2016-2017
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
/*----------------------- VERSION DESCRIPTION  -------------------------------*/
/*


Syntex:
	@@<Component Name>@ObjectVer@<x.x.x>@<TARGET>@<PRODUCT|DEBUG>@DATE@

	where,
		x 			- Represents any digit from 0-99.
		<String> 		- Represents any string.
		<String1|String2>	- Represent selection between String1
					  and String2, Not other value can be
					  specified.
		other charater		- Fix string.



*/
/*----------------  END OF VERSION DESCRIPTION  -----------------------------*/

#define NW_CONF_VERSION_STRING			"1.0.0"



/* CDI_PROXY RCSID */
#define NW_CONF_BUILD_RCSID(version, target, buildtype) \
	"@@NW_CONFIG@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

static const char NW_CONF_RcsId[] = 
	NW_CONF_BUILD_RCSID(NW_CONF_VERSION_STRING, NW_CONF_BUILD_TARGET, NW_CONF_BUILD_TYPE);

	
char* Get_NW_CONF_RcsId (void);



/*******************************************************************************
 *
 *  Function Name 	: Get_NW_CONIG_RcsId
 *  Description   	: Returns the RCSID for NW_CONFIG.
 *
 *  Parameters    	: None
 *
 *  Returns       	: Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
char* Get_NW_CONF_RcsId (void)
{
	return((char *)NW_CONF_RcsId); 
}


