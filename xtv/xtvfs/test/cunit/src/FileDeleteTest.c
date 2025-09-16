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

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define COUNT 2048

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
static char s_buf[1024];
/*---------------------------------------------------------------------------*/
/**
 @brief  open, write, delete and close file.
 @return  Always 1
 @ingroup General_Tests
*/
int FileDeleteTest(void)
{
	XSTATUS stat;
	int			i, n;
	char		*name, name2[2][16] = {"FILE", "STREAM.STR"}; 
	xtvfsFile	handle, rhandle;
	char*		buf = (char*)(((((int)s_buf) + 511)/512)*512);
	xtvfsMode 		mode;

	mode = XFS_MODE_CREATE | XFS_MODE_RDWR;
	for(i = 0; i < 2; i++){
		name = &name2[i][0];
		stat = XTVFS_Open(name, mode | XFS_MODE_TRUNCATE, 0, &handle);
		assert(!stat);
		buf[0] = i;
		n = XTVFS_Write(handle, buf, 512, 0);
		assert(n == 512);
		stat = XTVFS_Delete(name);
		assert(!stat);
		stat = XTVFS_IsDir(name, &n);
		assert(stat);
		buf[0] = i + 2;
		n = XTVFS_Write(handle, buf, 512, 0);
		assert(n == 512);
		stat = XTVFS_Open(name, mode, 0, &rhandle);
		assert(!stat);
		n = XTVFS_Read(handle, buf, 512);
		assert(n == 0);

		stat = XTVFS_Delete(name);
		assert(!stat);
		XTVFS_Close(handle);
		XTVFS_Close(rhandle);
		stat = XTVFS_IsDir(name, &n);
		assert(stat);
		mode |= XFS_MODE_VFS;
	}
	return 1;
}

