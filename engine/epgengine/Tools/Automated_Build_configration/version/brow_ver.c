
#define HTMLENGINE_VERSION_STRING(version_str, target, buildtype) \
    "@@HTML Engine@ObjectVer@" version_str "@" target "@" buildtype "@" __DATE__ "@"

char *Browser_GetVersion(void);
char *GetMHCoreBrowserRcsId(void);


#ifndef HTMLENGINE_BUILD_TARGET
    #define HTMLENGINE_BUILD_TARGET "EMMA2"
#endif

#ifndef HTMLENGINE_BUILD_TYPE
    #define HTMLENGINE_BUILD_TYPE "PRODUCT"
#endif


static const char RcsId[] = HTMLENGINE_VERSION_STRING(VERSION_STR, HTMLENGINE_BUILD_TARGET, HTMLENGINE_BUILD_TYPE);

char *Browser_GetVersion(void)
{
    if(RcsId != (void *)0)
    {
        return(VERSION_STR __DATE__);
    }
    else
    {
        return(VERSION_STR __DATE__);
    }
}

char *GetMHCoreBrowserRcsId(void)
{
    return((char *)RcsId);
}


