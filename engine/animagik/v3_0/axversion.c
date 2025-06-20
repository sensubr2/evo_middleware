#define VERSION_STR     "3.0.0"
#define VERSION_DATE    "May 14 2012"
#define VERSION_TIME    "14:00:00"


 #define ANIMAGIK_VERSION_STRING(version_str, target, buildtype) \
 	"@@Animagik@ObjectVer@" version_str "@" target "@" buildtype"@"VERSION_DATE" "VERSION_TIME"@"

 #ifndef ANIMAGIK_BUILD_TARGET
     #define ANIMAGIK_BUILD_TARGET "UNKNOWN"
 #endif

 #ifndef ANIMAGIK_BUILD_TYPE
     #define ANIMAGIK_BUILD_TYPE "PRODUCT"
 #endif

 char *Animagik_GetVersion(void);
 char *GetAnimagikRcsId(void);

 static const char AnimagikRcsId[] = ANIMAGIK_VERSION_STRING(VERSION_STR, ANIMAGIK_BUILD_TARGET, ANIMAGIK_BUILD_TYPE);

 /*The below function is not used anywhere. Pls update the function to be in sync with GetAnimagikRcsId() before using it*/
 /*char *Animagik_GetVersion(void)
 {
     if(AnimagikRcsId != (void *)0)
     {
         return(VERSION_STR __DATE__);
     }
     else
     {
         return(VERSION_STR __DATE__);
     }
 }*/

 char *GetAnimagikRcsId(void)
 {
     return((char *)AnimagikRcsId);
 }


