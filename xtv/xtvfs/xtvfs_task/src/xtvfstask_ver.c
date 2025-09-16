/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: XtvfsTask_ver.c $    $Revision: 6 $
  VSS last change:    $Author: Szak $    $Date: 8/05/04 11:02 $    $Modtime: 12/31/12 14:16 $
  
\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "1.4"

#define BUILD_DATE __DATE__" " __TIME__
const char *xtvfs_task_ver_version_str =
	"@(#)XTVFS.XTVFS_Task "VER_VERSION_STR" "BUILD_DATE;
