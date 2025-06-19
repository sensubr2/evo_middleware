
/* Macro to build RCSID */
#define EPGENGINE_BUILD_RCSID(version, target, buildtype) \
	"@@EpgEngine@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

static const char EPGEngine_RcsId[] =
	EPGENGINE_BUILD_RCSID(EPGENGINE_VERSION_STRING, EPGENGINE_BUILD_TARGET, EPGENGINE_BUILD_TYPE);

char * GetMHCoreEPGEngVersion(void);
char * GetMHCoreEPGEngineRcsId(void);
char *Microchai_GetVersion(void);
char *GetMHCoreVMEngineRcsId(void);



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
	return(EPGENGINE_VERSION_STRING " "__DATE__ " " __TIME__);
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

/*CQ#180087*/
/* Macro to build RCSID */
#define VMENGINE_BUILD_RCSID(version, target, buildtype) \
	"@@VMEngine@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

static const char MicrochaiRcsId[] =
	VMENGINE_BUILD_RCSID(EPGENGINE_VERSION_STRING, EPGENGINE_BUILD_TARGET, EPGENGINE_BUILD_TYPE);

char *Microchai_GetVersion(void)
{
    return(EPGENGINE_VERSION_STRING " "__DATE__);
}
char *GetMHCoreVMEngineRcsId(void) { return((char *)MicrochaiRcsId); }


