#define APPLICATION_VER_STRING		"2.1.24"
#define APPLICATION_VER_DATE		"June 06 2011"
#define APPLICATION_VER_TIME		"20:20:37"

 /* Macro to build RCSID */
 #define APPLICATION_BUILD_RCSID(version, target, buildtype) \
 	"@@MHC_DROID@ObjectVer@"version"@"target"@"buildtype"@"APPLICATION_VER_DATE" "APPLICATION_VER_TIME"@"

 static const char Application_RcsId[] =
 	APPLICATION_BUILD_RCSID(APPLICATION_VER_STRING, APPLICATION_BUILD_TARGET, APPLICATION_BUILD_TYPE);



 /*******************************************************************************
  *
  *  Function Name 	: GetMHCoreApplicationRcsId
  *  Description   		: Returns the RCSID for Droid Test Framework.
  *
  *  Parameters    		: None
  *
  *  Returns       		: Charter pointer pointing to the RCSID string.
  *
  ******************************************************************************/
 char* GetMHCoreApplicationRcsId (void)
 {

 		return ((char *)Application_RcsId);
 }

