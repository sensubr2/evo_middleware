
#define IENGINE_VERSION_STRING(version_str, target, buildtype) \
    "@@iEngine@ObjectVer@" version_str "@" target "@" buildtype "@" __DATE__ "@"

char *iEngine_GetVersion(void);
char *GetMHCoreiEngineRcsId(void);

#ifndef IENGINE_BUILD_TARGET
    #define IENGINE_BUILD_TARGET "EMMA2"
#endif

#ifndef IENGINE_BUILD_TYPE
    #define IENGINE_BUILD_TYPE "PRODUCT"
#endif


static const char iEngRcsId[] = IENGINE_VERSION_STRING(VERSION_STR, IENGINE_BUILD_TARGET, IENGINE_BUILD_TYPE);

char *iEngine_GetVersion(void)
{
    if(iEngRcsId != (void *)0)
    {
        return(VERSION_STR __DATE__);
    }
    else
    {
        return(VERSION_STR __DATE__);
    }
}

char *GetMHCoreiEngineRcsId(void)
{
    return((char *)iEngRcsId);
}

