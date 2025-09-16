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

#define COUNT 2048
static char s_buf[1024];

/*===========================================================================*/
/**
 @brief  Open, write, delete and close data files.
 @return  Always 1
 @ingroup General_Tests
*/
int MultipleFileDeleteTest(void)
{
	XSTATUS stat;
	int			n;
	char		name[3][16] = {"FILE", "MILE", "NEW"}; 
	xtvfsFile	handle[3], rhandle;
	char*		buf = (char*)(((((int)s_buf) + 511)/512)*512);

	/* open write, read and delete FILE */
	stat = XTVFS_Open(name[0], XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle[0]);
	assert(!stat);
	buf[0] = 0;
	n = XTVFS_Write(handle[0], buf, 512, 0);
	assert(n == 512);
	stat = XTVFS_Open(name[0], XFS_MODE_CREATE | XFS_MODE_RDWR, 0, &rhandle);
	assert(!stat);
	n = XTVFS_Read(rhandle, buf, 512);
	assert(n == 512);
	assert(0 == buf[0]);
	stat = XTVFS_Delete(name[0]);
	assert(!stat);
	stat = XTVFS_IsDir(name[0], &n);
	assert(stat);
	buf[0] = 1;
	n = XTVFS_Write(handle[0], buf, 512, 0);
	assert(n == 512);
	/* open write delete and close MILE */	   
	stat = XTVFS_Open(name[1], XFS_MODE_CREATE | XFS_MODE_RDWR, 0, &handle[1]);
	assert(!stat);
	buf[0] = 2;
	n = XTVFS_Write(handle[1], buf, 512, 0);
	stat = XTVFS_Delete(name[1]);
	assert(!stat);
	XTVFS_Close(handle[1]);

		   /* open and write NEW */
	stat = XTVFS_Open(name[2], XFS_MODE_CREATE | XFS_MODE_RDWR, 0, &handle[2]);
	assert(!stat);
	buf[0] = 3;
	n = XTVFS_Write(handle[2], buf, 512, 0);
		   /* read and check FILE */
	stat = XTVFS_Seek(rhandle, 0, 0, 0);	   
	assert(!stat);
	n = XTVFS_Read(rhandle, buf, 512);
	assert(n == 512);
	assert(0 == buf[0]);

	stat = XTVFS_Delete(name[2]);
	assert(!stat);
	XTVFS_Close(handle[2]);
	XTVFS_Close(handle[0]);
	XTVFS_Close(rhandle);
	return 1;
}

