/* For automating the version generation of all components, removed the VERSION_STRING, VERSION_DATE and VERSION_TIME, 
 * from appengver.c and include version.h which inturn has VERSION_STRING, VERSION_DATE and VERSION_TIME.  
 * On rebasing to baseline: MHC_BUILD_TOOLS_13.47_MHC_BUILD_TOOLS_MAIN_2_Int@\MHC_UTILITIES_PROJECTS, 
 * version.h is generated in build time which resides in path \MHC_BUILD\MHC_BuildTree 
 * No need to modify Graphics version in graphics_version.c anymore. If Needed the version can be refered 
 * from \MHC_BUILD\MHC_BuildTree\version.h 
 */ 

 
#include "version.h" 

#define GRAPHICS_BUILD_RCSID(version_str, target, buildtype) \
    "@@Graphics@ObjectVer@"version_str"@"target"@"buildtype"@"GRAPHICS_VERSION_DATE" "GRAPHICS_VERSION_TIME"@"

#ifndef GRAPHICS_BUILD_TARGET
 #define GRAPHICS_BUILD_TARGET "EMMA2"
#endif

#ifndef GRAPHICS_BUILD_TYPE
 #define GRAPHICS_BUILD_TYPE "PRODUCT"
#endif

char *GraphicsInfr_GetVersion(void);
const char *GetMHCoreGraphicsInfrRcsId(void);

static const char GraphicsInfrRcsId[] = GRAPHICS_BUILD_RCSID(GRAPHICS_VERSION_STRING, GRAPHICS_BUILD_TARGET, GRAPHICS_BUILD_TYPE);

const char *GetMHCoreGraphicsInfrRcsId(void)

{
 return((char *)GraphicsInfrRcsId);
}
