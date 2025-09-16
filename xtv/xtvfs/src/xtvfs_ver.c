/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: xtvfs_ver.c $    $Revision: 34 $
  VSS last change:    $Author: Obeneliy $    $Date: 22/09/04 5:56p $    $Modtime: 22/09/04 5:56p $

\*****************************************************************************/


#include "xtvfs.h"
#include "xtvdisk.h"
#include "xtvfs_version.h"


#ifdef DEBUG
#define BUILD_TYPE "DEBUG7"
#else
#ifdef MASS_PRODUCTION
#define BUILD_TYPE "PRODUCT"
#else
#define BUILD_TYPE "DEBUG1"
#endif
#endif

#ifdef NO_KERNEL_LOC
#define LOC "NO_KERNEL_LOC"
#else
#define LOC 
#endif


#define TARGET_PROC "  "

#define BUILD_DATE __DATE__" " __TIME__

/* Version string for "what" utility */
const char *xtvfs_ver_version_str =
	"@(#)XTVFS : "XTVFS_VERSION_EXT" "BUILD_TYPE" "BUILD_DATE" "LOC;

/* Version string for dmvident utility */
const char *RcsId =
    "@@ XTVSer: XTVFS @ObjectVer@"XTVFS_VERSION_EXT"@"TARGET_PROC"@"BUILD_TYPE"@"BUILD_DATE"@";

/* recovery option string */
const char Recovery_version_str[] = \
	{ '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', \

	'R','e','c','o','v','e','r','y',' ','U','S','E','_','2','n','d','_','F','A','T','=',' ', \
	'0' + XFS_USE_2nd_FAT_COPY,' ', 'I','O','_','T','I','M','E','O','U','T',' ','=', ' ',\
	'0' + XFS_IO_TIMEOUT,' ', 'R','E','C','O','V','E','R','Y','_','L','E','V','E','L',' ','=',' ', \
	 NUM_TO_STR_6(XFS_RECOVERY_LEVEL) \
	 0, 0, 0};



#ifdef XTVFS_INIT_TIMEOUT_DEFAULT
 #define XTVFS_INIT_TIMEOUT_SRC_STR ' ','(','d','e','f','a','u','l','t',')',
#elif defined XTVFS_INIT_TIMEOUT_CONFIG
 #define XTVFS_INIT_TIMEOUT_SRC_STR ' ','(','p','l','a','t','f','o','r','m',' ','c','o','n','f','i','g',')',
#elif defined XTVFS_INIT_TIMEOUT_MAKE
 #define XTVFS_INIT_TIMEOUT_SRC_STR ' ','(','b','u','i','l','d',' ','c','o','n','f','i','g',')',
#endif

const char Xtvfs_Init_TimeOut_str[] = \
	{ '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', \
      'I','n','i','t',' ','T','i','m','e','o','u','t','=',
      NUM_TO_STR_3(XTVFS_INIT_TIMEOUT) \
      ' ','S','e','c', \
      XTVFS_INIT_TIMEOUT_SRC_STR \
      0, 0, 0};


