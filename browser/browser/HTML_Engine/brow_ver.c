#define VERSION_STR     "2.2.4"
#define BROWSER_VERSION_DATE     "Apr 19 2011"
#define BROWSER_VERSION_TIME     "13:47:38"

 
 
 
  #define HTMLENGINE_VERSION_STRING(version_str, target, buildtype) \
      "@@HTML Engine@ObjectVer@" version_str "@" target "@" buildtype "@" BROWSER_VERSION_DATE" "BROWSER_VERSION_TIME"@"
  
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
          return(VERSION_STR BROWSER_VERSION_DATE);
      }
      else
      {
          return(VERSION_STR BROWSER_VERSION_DATE);
      }
  }
  
  char *GetMHCoreBrowserRcsId(void)
  {
      return((char *)RcsId);
  }
  
  
