#include "version.h"

  /* Macro to build RCSID */
  #define EPGENGINE_BUILD_RCSID(version, target, buildtype) \
  	"@@EpgEngine@ObjectVer@"version"@"target"@"buildtype"@"EPGENGINE_VERSION_DATE" "EPGENGINE_VERSION_TIME"@"

  static const char EPGEngine_RcsId[] =
  	EPGENGINE_BUILD_RCSID(EPGENGINE_VERSION_STRING, EPGENGINE_BUILD_TARGET, EPGENGINE_BUILD_TYPE);

  char * GetMHCoreEPGEngVersion(void);
  char * GetMHCoreEPGEngineRcsId(void);

 

  /*******************************************************************************
   *
   *  Function Name 	: APPENGINE_GetVersion
   *  Description   	: Returns the AppEngine version.
   *
   *  Parameters    	: None
   *
   *  Returns      	: Version string.
   *
   ******************************************************************************/
  char * GetMHCoreEPGEngVersion(void)
  {
  	return(EPGENGINE_VERSION_STRING " "EPGENGINE_VERSION_DATE " " EPGENGINE_VERSION_TIME);
  }

  /*******************************************************************************
   *
   *  Function Name 	: GetAPPENGINERcsId
   *  Description   	: Returns the RCSID for AppEngine.
   *
   *  Parameters     	: None
   *
   *  Returns       	: Charter pointer pointing to the RCSID string.
   *
   ******************************************************************************/
  char * GetMHCoreEPGEngineRcsId(void)
  {
  	return((char *)EPGEngine_RcsId);
  }




