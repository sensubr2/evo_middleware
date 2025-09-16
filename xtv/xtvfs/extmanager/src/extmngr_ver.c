/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: extmngr_ver.c $    $Revision: 13 $
  VSS last change:    $Author: Obeneliy $    $Date: 29/08/04 2:12p $    $Modtime: 29/08/04 2:12p $
  
\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "3.03"

#ifdef FREE_SPACE
#define _FREE_SPACE_ "FSM"
#else
#define _FREE_SPACE_
#endif

#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
#define _PUSH_ "XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE"
#else
#define _PUSH_
#endif


#define BUILD_DATE __DATE__" " __TIME__
const char *extmngr_ver_version_str =
	"XTVFS.ExtManager "VER_VERSION_STR" WRITE EVERY EXTENT "_FREE_SPACE_" "_PUSH_" "BUILD_DATE;
