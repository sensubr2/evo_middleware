#define DL_VERSION_STRING    "1.0.18"
#define DL_VERSION_DATE      "Feb 24 2012"
#define DL_VERSION_TIME      "10:00:00"

/* Macro to build RCSID */
#define DL_BUILD_RCSID(version, target, buildtype) \
"@@DynamicLite@ObjectVer@"version"@"target"@"buildtype"@"DL_VERSION_DATE" "DL_VERSION_TIME"@"

static const char DL_RcsId[] =
        DL_BUILD_RCSID(DL_VERSION_STRING, DYNAMICLITE_BUILD_TYPE, DYNAMICLITE_BUILD_TARGET);

char * GetMHCoreDynamicLiteVersion(void);
char * GetMHCoreDynamicLiteRcsId(void);

/*******************************************************************************
*
*  Function Name : GetMHCoreDynamicLiteVersion
*  Description   : Returns the DynamicLite version.
*
*  Parameters    : None
*
*  Returns       : Version string.
*
******************************************************************************/
char * GetMHCoreDynamicLiteVersion(void)
{
  return(DL_VERSION_STRING " " DL_VERSION_DATE " " DL_VERSION_TIME);
}

/*******************************************************************************
*
*  Function Name : GetMHCoreDynamicLiteRcsId
*  Description   : Returns the RCSID for DynamicLite.
*
*  Parameters    : None
*
*  Returns       : Charter pointer pointing to the RCSID string.
*
******************************************************************************/
char * GetMHCoreDynamicLiteRcsId(void)
{
  return((char *)DL_RcsId);
}

