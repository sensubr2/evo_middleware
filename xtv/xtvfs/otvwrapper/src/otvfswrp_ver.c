/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: otvfswrp_ver.c $    $Revision: 6 $
  VSS last change:    $Author: Obeneliy $    $Date: 21/04/04 14:32 $    $Modtime: 21/04/04 14:32 $
  
\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "Ver 1.03 $ 64 bit Meta"

#ifdef OTV_WORKAROUND
#define _OTV_WORKAROUND_ "OTV_WORKAROUND"
#else
#define _OTV_WORKAROUND_ "NO OTV_WORKAROUND"
#endif

#define BUILD_DATE __DATE__" " __TIME__
const char *otvfswrap_ver_version_str =
	"@(#)XTVFS.otvfswrp.c: "VER_VERSION_STR" "_OTV_WORKAROUND_" "BUILD_DATE;
