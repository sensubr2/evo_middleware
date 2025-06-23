

#define GRAPHICS_VERSION_STRING(version_str, target, buildtype) \
    "@@Graphics@ObjectVer@" version_str "@" target "@" buildtype "@" __DATE__ "@"

#ifndef GRAPHICS_BUILD_TARGET
    #define GRAPHICS_BUILD_TARGET "EMMA2"
#endif

#ifndef GRAPHICS_BUILD_TYPE
    #define GRAPHICS_BUILD_TYPE "PRODUCT"
#endif

static const char GraphicsInfrRcsId[] = GRAPHICS_VERSION_STRING(VERSION_STR, GRAPHICS_BUILD_TARGET, GRAPHICS_BUILD_TYPE);

char *GraphicsInfr_GetVersion(void)
{
    if(GraphicsInfrRcsId != (void *)0)
    {
        return(VERSION_STR __DATE__);
    }
    else
    {
        return(VERSION_STR __DATE__);
    }
}

char *GetMHCoreGraphicsInfrRcsId(void)
{
    return((char *)GraphicsInfrRcsId);
}

