
/* version.h is generated in build time which resides in .\MHC_BUILD\MHC_BuildTree path */
#include "version.h"
#include "wkcommon.h"

/* Macro to build RCSID */
#define WEBKIT_BROWSER_BUILD_RCSID(version, target, buildtype) \
        "@@WebKitBrowser@"version"@"target"@"buildtype"@"\
        MHC_WEBKIT_BROWSER_LAYER_VERSION_DATE" "MHC_WEBKIT_BROWSER_LAYER_VERSION_TIME"@"


static char WEBKIT_BROWSER_RcsId[] =
    WEBKIT_BROWSER_BUILD_RCSID(MHC_WEBKIT_BROWSER_LAYER_VERSION_STRING,\
    WEBKIT_BROWSER_BUILD_TARGET, \
    WEBKIT_BROWSER_BUILD_TYPE);


/*******************************************************************************
*  Function Name    : getWebkitBrowserVersion
*  Description      : Returns the Netfront Browser version.
*
*  Parameters       : None
*
*  Returns          : Version string.
******************************************************************************/

const char* getWebkitBrowserVersion(void)
{
    return (MHC_WEBKIT_BROWSER_LAYER_VERSION_STRING);
}

/*******************************************************************************
*  Function Name    : getWebkitBrowserVersionDateTime
*  Description      : Returns the Netfront Browser version, build date and time
*
*  Parameters       : None
*
*  Returns          : Version string.
******************************************************************************/

const char* getWebkitBrowserVersionDateTime(void)
{
    return (MHC_WEBKIT_BROWSER_LAYER_VERSION_STRING" "
            MHC_WEBKIT_BROWSER_LAYER_VERSION_DATE " "
            MHC_WEBKIT_BROWSER_LAYER_VERSION_TIME);
}

/*******************************************************************************
*  Function Name    : getWebkitBrowserRcsId
*  Description      : Returns the RCSID for Netfront Browser.
*
*  Parameters       : None
*
*  Returns          : Charter pointer pointing to the RCSID string.
******************************************************************************/

const char* getWebkitBrowserRcsId(void)
{
    return ((char *)WEBKIT_BROWSER_RcsId);

}

