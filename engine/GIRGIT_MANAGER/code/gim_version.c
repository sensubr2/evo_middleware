#define GiM_VERSION_STRING      "0.0.3"

 /* Macro to build RCSID */
 #define GiM_BUILD_RCSID(version, target, buildtype) \
    "@@GiM@ObjectVer@"version"@"target"@"buildtype"@"__DATE__" "__TIME__"@"

 static const char GiM_RcsId[] =
    GiM_BUILD_RCSID(GiM_VERSION_STRING, GiM_BUILD_TARGET, GiM_BUILD_TYPE);
 char * GetGirgitManagerVersion(void);
 char * GetGirgitManagerRcsId(void);

 /*******************************************************************************
  *
  *  Function Name      : GetGirgitManagerVersion
  *  Description    : Returns the GiM version.
  *
  *  Parameters     : None
  *
  *  Returns        : Version string.
  *
  ******************************************************************************/
 char * GetGirgitManagerVersion(void)
 {
    return(GiM_VERSION_STRING " "__DATE__ " " __TIME__);
 }

 /*******************************************************************************
  *
  *  Function Name  : GetGirgitManagerRcsId
  *  Description    : Returns the RCSID for GiM.
  *
  *  Parameters     : None
  *
  *  Returns        : Charter pointer pointing to the RCSID string.
  *
  ******************************************************************************/
 char * GetGirgitManagerRcsId(void)
 {
    return((char *)GiM_RcsId);
 }

