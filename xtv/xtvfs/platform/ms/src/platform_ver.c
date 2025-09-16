/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: Platform_Ms_ver.c $    $Revision: 2 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/04/04 9:08 $    $Modtime: 18/04/04 9:08 $

\*****************************************************************************/
/*#include "xtvfs_config.h"*/
#include "xtvdisk.h"

#define VER_VERSION_STR "1.1"
#define BUILD_DATE __DATE__" " __TIME__
const char *Platform_ver_version_str =
	"@(#)XTVFS.Platform Ms "VER_VERSION_STR" "BUILD_DATE;




DEFINE_HIDDEN_SPACE_STR;

