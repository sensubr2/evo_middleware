/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: PlatformConexant_ver.c $    $Revision: 6 $
  VSS last change:    $Author: Szak $    $Date: 5/20/04 16:51 $    $Modtime: 5/20/04 15:39 $

\*****************************************************************************/
#include "xtvfs_config.h"

#define VER_VERSION_STR "2.0"
#define BUILD_DATE __DATE__" " __TIME__
const char *Platform_ver_version_str =
	"@(#)XTVFS.Platform DTV_R15_Conexant: "VER_VERSION_STR" "BUILD_DATE;

DEFINE_HIDDEN_SPACE_STR;

