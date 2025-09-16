/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*!
 feature Xtvfs_tests
 testtopic General
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvfsapi.h"
#include "TestXtvfs.h"

static char buf[512];

/*===========================================================================*/
/*!
  @brief Check that File Size reported correctly after writing to the file.
  @return Always 1
  @ingroup General_Tests
*/
int AllocatedSizeTest(void)
{
	XSTATUS stat;
	int			n;
	char		name[16] = "FILE"; 
	xtvfsFile	handle;
	XTVFSFileStatus info;

	/* open write, read  FILE */
	stat = XTVFS_Open(name, XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle);
	assert(!stat);
	buf[0] = 0;
	n = XTVFS_Write(handle, buf, 512, 0);
	assert(n == 512);
	stat = XTVFS_stat(name, &info);
	XDBG_Printf("info.st_blocks = %d", info.st_blocks);
	assert(64 == info.st_blocks);
	XTVFS_Close(handle);
	return 1;
}

