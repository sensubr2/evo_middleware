#define INTERACTIVEHEADER_VERSION_STRING     "3.5.2"
#define INTERACTIVEHEADERS_VERSION_DATE     "May 24 2011"
#define INTERACTIVEHEADERS_VERSION_TIME     "12:55:28"

 
 /*this is a dummy version file.
 The below portion is added just to follow the version file format.
 The functions exposed in this file should not be used for displaying version info for interactive headers.*/
 
 #if 0
 
 #define INTERACTIVEHEADER_BUILD_RCSID(version, target, buildtype) \
 	 "@@InteractiveHeader@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"
 
 static const char InteractiveHeaderRcsId[] =
  	INTERACTIVEHEADER_BUILD_RCSID(INTERACTIVEHEADER_VERSION_STRING, INTERACTIVEHEADER_BUILD_TARGET, INTERACTIVEHEADER_BUILD_TYPE);
 
 char *InteractiveHeader_GetVersion(void);
 char *GetMHCoreInteractiveHeaderRcsId(void);
 
 
 /*******************************************************************************
 *
 *  Function Name 	: InteractiveHeader_GetVersion
 *  Description   	: Returns the InteractiveHeader version.
 *
 *  Parameters    	: None
 *
 *  Returns      	: Version string.
 *
 ******************************************************************************/
 char *InteractiveHeader_GetVersion(void)
 {
 	return(INTERACTIVEHEADER_VERSION_STRING " "__DATE__);
 }
 
 /*******************************************************************************
 *
 *  Function Name 	: GetMHCoreInteractiveHeaderRcsId
 *  Description   	: Returns the RCSID for InteractiveHeader.
 *
 *  Parameters     	: None
 *
 *  Returns       	: Charter pointer pointing to the RCSID string.
 *
 ******************************************************************************/
 char *GetMHCoreInteractiveHeaderRcsId(void)
 {
 	return((char *)InteractiveHeaderRcsId);
 }
 
 #endif
 
 
