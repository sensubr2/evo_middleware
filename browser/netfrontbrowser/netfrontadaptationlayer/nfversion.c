#include <string.h>
#include "type.h"
#include <slim/basis/base.h>
#include <slim/config/stb_patches.h>
#include <eblversion.h>

/* version.h is generated in build time which resides in .\MHC_BUILD\MHC_BuildTree path */
#include "version.h"

/* NF Core Version Check */
#ifdef NF_4_1
    /* Macro to build RCSID */
    #define NETFRONT_BROWSER_BUILD_RCSID(version, nfversion, target, buildtype) \
        "@@NetFrontBrowser v4.1@ObjectVer@"version"("nfversion")@"target"@"buildtype"@"\
        MHC_NF_BROWSER_VERSION_DATE" "MHC_NF_BROWSER_VERSION_TIME"@"
#else
    /* Macro to build RCSID */
    #define NETFRONT_BROWSER_BUILD_RCSID(version, nfversion, target, buildtype) \
        "@@NetFrontBrowser v3.5@ObjectVer@"version"("nfversion")@"target"@"buildtype"@"\
        MHC_NF_BROWSER_VERSION_DATE" "MHC_NF_BROWSER_VERSION_TIME"@"
#endif /* NF Core Version Check */

#define NETFRONT_EBL_RELEASE_VERSION_DUMMY "XX.XX.XX"

static char NETFRONT_BROWSER_RcsId[] =
    NETFRONT_BROWSER_BUILD_RCSID(MHC_NF_BROWSER_VERSION_STRING,\
    NETFRONT_EBL_RELEASE_VERSION_DUMMY, NETFRONT_BROWSER_BUILD_TARGET, \
    NETFRONT_BROWSER_BUILD_TYPE);

char* GetMHCoreNetFrontBrowserVersion(void);
char* GetMHCoreNetFrontBrowserRcsId(void);

/*******************************************************************************
*  Function Name    : GetMHCoreNetFrontBrowserVersion
*  Description      : Returns the Netfront Browser version.
*
*  Parameters       : None
*
*  Returns          : Version string.
******************************************************************************/
char* GetMHCoreNetFrontBrowserVersion(void)
{
    return (MHC_NF_BROWSER_VERSION_STRING" "
            MHC_NF_BROWSER_VERSION_DATE " "
            MHC_NF_BROWSER_VERSION_TIME);
}

/*******************************************************************************
*  Function Name    : GetMHCoreNetFrontBrowserRcsId
*  Description      : Returns the RCSID for Netfront Browser.
*
*  Parameters       : None
*
*  Returns          : Charter pointer pointing to the RCSID string.
******************************************************************************/
char* GetMHCoreNetFrontBrowserRcsId(void)
{
    char * s = strstr(NETFRONT_BROWSER_RcsId, NETFRONT_EBL_RELEASE_VERSION_DUMMY);
    if (s != NULL)
        strncpy(s, (const char *)NETFRONT_EBL_RELEASE_VERSION, 8);
    return ((char *)NETFRONT_BROWSER_RcsId);
}

