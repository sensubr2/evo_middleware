/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: Platform1c_ver.c $    $Revision: 3 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/04/04 9:05 $    $Modtime: 18/04/04 9:05 $

\*****************************************************************************/
#include "xtvfs_config.h"

#define VER_VERSION_STR "2.0"
#define BUILD_DATE __DATE__" " __TIME__
const char *Platform_ver_version_str =
	"@(#)XTVFS.Platform SkyPVR1 (1c): "VER_VERSION_STR" "BUILD_DATE;

DEFINE_HIDDEN_SPACE_STR;

