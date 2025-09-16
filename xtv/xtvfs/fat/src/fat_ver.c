/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: fat_ver.c $    $Revision: 5 $
  VSS last change:    $Author: Obeneliy $    $Date: 30/08/04 1:47p $    $Modtime: 30/08/04 1:47p $
  
\*****************************************************************************/
#include "xtvfs.h"
#include "xtvdisk.h"
#include "fat.h"

#define VER_VERSION_STR "1.3"

#if DFAT_SIZE >= 896
#define _DFAT_ "DataFAT160GB"
#else
#if DFAT_SIZE >= 448
#define _DFAT_ "DataFAT80GB"
#else
#define _DFAT_ "DataFAT40GB"
#endif
#endif

#if XFAT_SIZE >= 896
#define _XFAT_ "StreamFAT160GB"
#else
#if XFAT_SIZE >= 448
#define _XFAT_ "StreamFAT80GB"
#else
#define _XFAT_ "StreamFAT40GB"
#endif
#endif

#define BUILD_DATE __DATE__" " __TIME__
const char *fat_ver_version_str =
	"XTVFS.FAT "VER_VERSION_STR" "_DFAT_" "_XFAT_" "BUILD_DATE;
