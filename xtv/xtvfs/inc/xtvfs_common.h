/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: xtvfs_common.h $    $Revision: 14 $
  VSS last change:    $Author: Szak $    $Date: 2/18/04 18:02 $    $Modtime: 2/18/04 17:27 $

\*****************************************************************************/
#ifndef H_XTVFS_COMMON
#define H_XTVFS_COMMON

#ifndef FLUSH_FAT
#define FLUSH_FAT
#endif
#ifndef FREE_SPACE
#define FREE_SPACE
#endif
#ifndef LOW_FREE_SPACE
#define LOW_FREE_SPACE
#endif

#ifndef MAX_IO_SIZE
#define MAX_IO_SIZE 64 /* Sectors */ /* Becuase of H/W limitation in some of the platforms, a maximum of
                                         64 sectors will be used in one I/O command */
#endif

/*#ifndef XTVFS_FSM_CONFIG_FREE_SPACE_CHECK*/
/*#define XTVFS_FSM_CONFIG_FREE_SPACE_CHECK*/
/*#endif*/
#undef XTVFS_FSM_CONFIG_FREE_SPACE_CHECK
#endif	/* H_XTVFS_COMMON */
