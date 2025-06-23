
#define APPMGR_VERSION_STRING(version_str, target, buildtype) \
    "@@AppManager@ObjectVer@" version_str "@" target "@" buildtype "@" __DATE__ "@"

char *AppManager_GetVersion(void);
char *GetMHCoreAppmgrRcsId(void);


#ifndef APPMGR_BUILD_TARGET
    #define APPMGR_BUILD_TARGET "EMMA2"
#endif

#ifndef APPMGR_BUILD_TYPE
    #define APPMGR_BUILD_TYPE "PRODUCT"
#endif

static const char AppManagerRcsId[] = APPMGR_VERSION_STRING(VERSION_STR, APPMGR_BUILD_TARGET, APPMGR_BUILD_TYPE);

char *AppManager_GetVersion(void)
{
    if(AppManagerRcsId != (void *)0)
    {
        return(VERSION_STR __DATE__);
    }
    else
    {
        return(VERSION_STR __DATE__);
    }
}

char *GetMHCoreAppmgrRcsId(void)
{
    return((char *)AppManagerRcsId);
}

