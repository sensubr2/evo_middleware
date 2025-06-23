 /*
  * For automating the version generation of all components, removed the VERSION_STR,
  * IENGINE_VERSION_DATE and IENGINE_VERSION_TIME from ieng_ver.c and include version.h which
  * inturn has IENGINE_VERSION_STRING, IENGINE_VERSION_DATE and IENGINE_VERSION_TIME.
  *
  * [Replaced all VERSION_STR in this file with IENGINE_VERSION_STRING]
  *
  * On rebasing to baseline: MHC_BUILD_TOOLS_13.47_MHC_BUILD_TOOLS_MAIN_2_Int@\MHC_UTILITIES_PROJECTS,
  * version.h is generated in build time which resides in path \MHC_BUILD\MHC_BuildTree
  * No need to modify iengine version in ieng_ver.c anymore. If Needed the version can be refered
  * from \MHC_BUILD\MHC_BuildTree\version.h
  */
#include "version.h"

  #define IENG_VERSION_STRING(version_str, target, buildtype) \
      "@@iEngine@ObjectVer@" version_str"@"target"@"buildtype"@"IENGINE_VERSION_DATE" "IENGINE_VERSION_TIME"@"
  
  char *iEngine_GetVersion(void);
  char *GetMHCoreiEngineRcsId(void);
  
  #ifndef IENGINE_BUILD_TARGET
      #define IENGINE_BUILD_TARGET "EMMA2"
  #endif
  
  #ifndef IENGINE_BUILD_TYPE
      #define IENGINE_BUILD_TYPE "PRODUCT"
  #endif


  static const char iEngRcsId[] = IENG_VERSION_STRING(IENGINE_VERSION_STRING, IENGINE_BUILD_TARGET, IENGINE_BUILD_TYPE);

  char *iEngine_GetVersion(void)
  {
      if(iEngRcsId != (void *)0)
      {
          return(IENGINE_VERSION_STRING IENGINE_VERSION_DATE);
      }
      else
      {
          return(IENGINE_VERSION_STRING IENGINE_VERSION_DATE);
      }
  }
  
  char *GetMHCoreiEngineRcsId(void)
  {
      return((char *)iEngRcsId);
  }
  
