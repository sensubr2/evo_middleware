/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: Platform_lnx_ver.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 18:05 $    $Modtime: 5/17/04 6:19 $

\*****************************************************************************/
#include "xtvfs_config.h"

#define BUILD_DATE __DATE__" " __TIME__
#define VER_VERSION_STR "1.0"
const char *Platform_ver_version_str =
	"@(#)XTVFS.Platform2c: "VER_VERSION_STR" "BUILD_DATE;

DEFINE_HIDDEN_SPACE_STR;

/*
void __put_user_bad(void)
{
  printk("put_user_bad");
}
*/
