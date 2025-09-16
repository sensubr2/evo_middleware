/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: NDS release version name

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#include "xtvser_common.h"


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#define VERSION_STR		"3.4.1zl"


#define XTVSER_VERSION_STRING_RPT(version_str, target, buildtype) \
  "@@XTVser@ObjectVer@" version_str "@" target "@" buildtype "@" __DATE__ "@"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char XtvserRcsId[] = XTVSER_VERSION_STRING_RPT(VERSION_STR, XTVSER_CONFIG_PLATFORM_NAME, XTVSER_BUILD_TYPE);

/* version string for WHAT.COM */
static const char* XTV_VER_VersionString = XTVSER_VERSION_STRING("XTV_VERSION", VERSION_STR);
#if defined XTV_TOOLS_UTILS_VERSION
static const char* MAKE_SYSTEM_VER_VersionString = XTVSER_VERSION_STRING("XTV_TOOLS_UTILS_VERSION", XTV_TOOLS_UTILS_VERSION);
#else
#if defined XTV_BUILD_ROOT_VERSION
static const char* MAKE_SYSTEM_VER_VersionString = XTVSER_VERSION_STRING("XTV_BUILD_ROOT_VERSION", XTV_BUILD_ROOT_VERSION);
#endif //XTV_BUILD_ROOT_VERSION
#endif //XTV_TOOLS_UTILS_VERSION
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
char * XTV_VER_VersionName(void);
char *GetMHCoreXtvserRcsId(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
char * XTV_VER_VersionName(void)
{
	return (char *) XTV_VER_VersionString;
}

#if defined XTV_TOOLS_UTILS_VERSION || defined XTV_BUILD_ROOT_VERSION
char * MAKE_SYSTEM_VER_VersionName(void)
{
	return (char *) MAKE_SYSTEM_VER_VersionString;
}
#endif //XTV_TOOLS_UTILS_VERSION || XTV_BUILD_ROOT_VERSION

char *GetMHCoreXtvserRcsId(void)
{
    return((char *)XtvserRcsId);
}

