#define RP_VERSION_STRING       "0.0.3"

 /* Macro to build RCSID */
 #define RP_BUILD_RCSID(version, target, buildtype) \
    "@@RP@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

 static const char RP_RcsId[] =
    RP_BUILD_RCSID(RP_VERSION_STRING, RP_BUILD_TARGET, RP_BUILD_TYPE);
 char * GetResourcePoolVersion(void);
 char * GetResourcePoolRcsId(void);

 /*******************************************************************************
  *
  *  Function Name      : GetResourcePoolVersion
  *  Description    : Returns the RP version.
  *
  *  Parameters     : None
  *
  *  Returns        : Version string.
  *
  ******************************************************************************/
 char * GetResourcePoolVersion(void)
 {
    return(RP_VERSION_STRING " "__DATE__ " " __TIME__);
 }

 /*******************************************************************************
  *
  *  Function Name  : GetResourcePoolRcsId
  *  Description    : Returns the RCSID for RP.
  *
  *  Parameters     : None
  *
  *  Returns        : Charter pointer pointing to the RCSID string.
  *
  ******************************************************************************/
 char * GetResourcePoolRcsId(void)
 {
    return((char *)RP_RcsId);
 }

