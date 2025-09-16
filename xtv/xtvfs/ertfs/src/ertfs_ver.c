/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: ertfs_ver.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 16:25 $    $Modtime: 7/29/04 14:00 $
  
\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "1.1"

#ifdef PC_DEBUG
#define EXTENT_WINDOW "SMALL EXT WIN"
#else
#define EXTENT_WINDOW
#endif

#ifdef FILE_CONTEXT
#define CONTEXT_SOURCE "file context"
#else
#define CONTEXT_SOURCE
#endif

#ifdef FREE_SPACE
#define _FREE_SPACE_ "FSM"
#else
#define _FREE_SPACE_
#endif


#define BUILD_DATE __DATE__" " __TIME__
const char *ertfs_ver_version_str =
	"XTVFS.ERTFS "VER_VERSION_STR" "_FREE_SPACE_" "CONTEXT_SOURCE" "EXTENT_WINDOW" "BUILD_DATE;
