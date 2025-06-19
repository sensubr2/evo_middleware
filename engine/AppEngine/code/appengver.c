#include "version.h"

  /* Macro to build RCSID */
  #define APPENGINE_BUILD_RCSID(version, target, buildtype) \
    "@@AppEngine@ObjectVer@"version"@"target"@"buildtype"@"APPENGINE_VERSION_DATE" "APPENGINE_VERSION_TIME"@"

  static const char APPEngine_RcsId[] =
    APPENGINE_BUILD_RCSID(APPENGINE_VERSION_STRING, APPENGINE_BUILD_TARGET, APPENGINE_BUILD_TYPE);
  char * GetMHCoreAppEngVersion(void);
  char * GetMHCoreAppEngineRcsId(void);

  /*******************************************************************************
   *
   *  Function Name     : APPENGINE_GetVersion
   *  Description       : Returns the AppEngine version.
   *
   *  Parameters        : None
   *
   *  Returns           : Version string.
   *
   ******************************************************************************/
  char * GetMHCoreAppEngVersion(void)
  {
    return(APPENGINE_VERSION_STRING " "APPENGINE_VERSION_DATE " " APPENGINE_VERSION_TIME);
  }

  /*******************************************************************************
   *
   *  Function Name     : GetAPPENGINERcsId
   *  Description       : Returns the RCSID for AppEngine.
   *
   *  Parameters        : None
   *
   *  Returns           : Charter pointer pointing to the RCSID string.
   *
   ******************************************************************************/
  char * GetMHCoreAppEngineRcsId(void)
  {
    return((char *)APPEngine_RcsId);
  }

