/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: freespace_ver.c $    $Revision: 7 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/04/04 9:02 $    $Modtime: 18/04/04 9:01 $

\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "3.3"

#ifdef XTVFS_TASK
#define _XTVFS_TASK_ "TASK"
#else
#define _XTVFS_TASK_
#endif

#define BUILD_DATE __DATE__" " __TIME__
const char *freespc_ver_version_str =
	"XTVFS.FreeSpace "VER_VERSION_STR" "_XTVFS_TASK_" "BUILD_DATE;
