/*
 * For automating the version generation of all components, removed the VMENGINE_VERSION_STRING,
 * VMENGINE_VERSION_DATE and VMENGINE_VERSION_TIME from mchaiver.c and include version.h which
 * inturn has MCHAI_VMENGINE_VERSION_STRING, MCHAI_VMENGINE_VERSION_DATE and MCHAI_VMENGINE_VERSION_TIME.
 *
 *
 * [Replaced all VMENGINE_VERSION_STRING,VMENGINE_VERSION_DATE and VMENGINE_VERSION_TIME in this file with
 * MCHAI_VMENGINE_VERSION_STRING, MCHAI_VMENGINE_VERSION_DATE and MCHAI_VMENGINE_VERSION_TIME]
 *
 * On rebasing to baseline: MHC_BUILD_TOOLS_13.47_MHC_BUILD_TOOLS_MAIN_2_Int@\MHC_UTILITIES_PROJECTS,
 * version.h is generated in build time which resides in path \MHC_BUILD\MHC_BuildTree
 * No need to modify vm engine version in mchaiver.c anymore. If Needed the version can be refered
 * from \MHC_BUILD\MHC_BuildTree\version.h
 */
#include "version.h"

#define VMENGINE_BUILD_RCSID(version, target, buildtype) \
 	 "@@VMEngine@ObjectVer@"version"@"target"@"buildtype"@"MCHAI_VMENGINE_VERSION_DATE" "MCHAI_VMENGINE_VERSION_TIME"@"

static const char MicrochaiRcsId[] =
  	VMENGINE_BUILD_RCSID(MCHAI_VMENGINE_VERSION_STRING, VMENGINE_BUILD_TARGET, VMENGINE_BUILD_TYPE);

char *Microchai_GetVersion(void);
char *GetMHCoreVMEngineRcsId(void);


 /*******************************************************************************
 *
 *  Function Name 	: Microchai_GetVersion
 *  Description   	: Returns the MicroChai version.
 *
 *  Parameters    	: None
 *
 *  Returns      	: Version string.
 *
 ******************************************************************************/
 char *Microchai_GetVersion(void)
 {
 	return(MCHAI_VMENGINE_VERSION_STRING " " MCHAI_VMENGINE_VERSION_DATE);
 }

/*******************************************************************************
*
*  Function Name 	: GetMHCoreVMEngineRcsId
*  Description   	: Returns the RCSID for MicroChai.
*
*  Parameters     	: None
*
*  Returns       	: Charter pointer pointing to the RCSID string.
*
******************************************************************************/
char *GetMHCoreVMEngineRcsId(void)
{
	return((char *)MicrochaiRcsId);
}


