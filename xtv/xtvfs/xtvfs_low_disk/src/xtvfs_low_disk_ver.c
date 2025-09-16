/*****************************************************************************\
  Copyright (C) 2010  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_low_ver.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 9/02/03 11:06a $    $Modtime: 9/01/03 5:43p $
  
\*****************************************************************************/
#include "xtvfs_common.h"

#define VER_VERSION_STR "1.0"

#define BUILD_DATE __DATE__" " __TIME__
const char *xtvfs_low_disk_ver_version_str =
	"XTVFS.XTVFS_Low_Disk "VER_VERSION_STR" "BUILD_DATE;
