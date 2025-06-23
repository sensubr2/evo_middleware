  /*
   * For automating the version generation of all components, removed the VERSION_STR,
   * APPMGR_VERSION_DATE and APPMGR_VERSION_TIME from appmgrver.c and include version.h which
   * inturn has APPMANAGER_VERSION_STRING, APPMANAGER_VERSION_DATE and APPMANAGER_VERSION_TIME.
   *
   * [Replaced all VERSION_STR,APPMGR_VERSION_DATE and APPMGR_VERSION_TIME in this file with
   * APPMANAGER_VERSION_STRING, APPMANAGER_VERSION_DATE and APPMANAGER_VERSION_TIME]
   *
   * On rebasing to baseline: MHC_BUILD_TOOLS_13.47_MHC_BUILD_TOOLS_MAIN_2_Int@\MHC_UTILITIES_PROJECTS,
   * version.h is generated in build time which resides in path \MHC_BUILD\MHC_BuildTree
   * No need to modify appmgr version in appmgrver.c anymore. If Needed the version can be refered
   * from \MHC_BUILD\MHC_BuildTree\version.h
   */
#include "version.h"
 
  #define APPMGR_VERSION_STRING(version_str, target, buildtype) \
      "@@AppManager@ObjectVer@" version_str "@" target "@" buildtype"@"APPMANAGER_VERSION_DATE" "APPMANAGER_VERSION_TIME"@"

  char *AppManager_GetVersion(void);
  char *GetMHCoreAppmgrRcsId(void);
  
  
  #ifndef APPMGR_BUILD_TARGET
      #define APPMGR_BUILD_TARGET "EMMA2"
  #endif
  
  #ifndef APPMGR_BUILD_TYPE
      #define APPMGR_BUILD_TYPE "PRODUCT"
  #endif

  static const char AppManagerRcsId[] = APPMGR_VERSION_STRING(APPMANAGER_VERSION_STRING, APPMGR_BUILD_TARGET, APPMGR_BUILD_TYPE);

  char *AppManager_GetVersion(void)
  {
      if(AppManagerRcsId != (void *)0)
      {
          return(APPMANAGER_VERSION_STRING APPMANAGER_VERSION_DATE);
      }
      else
      {
          return(APPMANAGER_VERSION_STRING APPMANAGER_VERSION_DATE);
      }
  }
  
  char *GetMHCoreAppmgrRcsId(void)
  {
      return((char *)AppManagerRcsId);
  }
  
