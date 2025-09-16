/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_api_ver.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 8/05/04 11:01 $    $Modtime: 7/29/04 14:01 $
  
\*****************************************************************************/


#include "xtvfs.h"
#define VER_VERSION_STR "1.4"

#ifdef FREE_SPACE
#define _FREE_SPACE_ "FSM"
#else
#define _FREE_SPACE_
#endif

#ifdef XTVFS_TASK
#define _XTVFS_TASK_ "TASK"
#else
#define _XTVFS_TASK_
#endif


#define BUILD_DATE __DATE__" " __TIME__
const char *xtvfs_api_ver_version_str = VER_VERSION_STR" "_FREE_SPACE_" "_XTVFS_TASK_" "BUILD_DATE;
