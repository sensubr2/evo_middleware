/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: infrastructure_ver.c $    $Revision: 4 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/04/04 9:03 $    $Modtime: 18/04/04 9:03 $

\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "2.0"



#define BUILD_DATE __DATE__" " __TIME__
const char *infrastructure_ver_version_str =
	"XTVFS.Infrastructure "VER_VERSION_STR" "BUILD_DATE;
