/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: powermngr_ver.c $    $Revision: 3 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/04/04 9:09 $    $Modtime: 18/04/04 9:08 $
  
\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "1.2"

#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
#define _PUSH_ "PUSH_SEM"
#else
#define _PUSH_
#endif

#ifdef FLUSH_FAT
#define _FLUSH_FAT_ "FLUSH FAT"
#else
#define _FLUSH_FAT_
#endif


#define BUILD_DATE __DATE__" " __TIME__
const char *powermngr_ver_version_str =
	"XTVFS.PowerMngr "VER_VERSION_STR" "_PUSH_" "_FLUSH_FAT_" "BUILD_DATE;
