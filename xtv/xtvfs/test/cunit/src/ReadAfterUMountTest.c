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
#include "test_auxiliaries.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define COUNT 2048
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
static char s_buf[1024];
/*---------------------------------------------------------------------------*/
/**
 @brief  Write to the disk on stream file and data file, check that after unmount/remount,
 		can read it as expected.  This test currently requires user input. For PC/Mor only.
 @return  Always 1
 @ingroup General_Tests
*/
int ReadAfterUMountTest(void)
{
	XSTATUS stat;
	int			i, n;
	char		*name, name2[2][16] = {"FILE", "STREAM.STR"}, dev[9]="/dev/sda", c; 
	xtvfsFile	handle;
	char*		buf = (char*)(((((int)s_buf) + 511)/512)*512);
	xtvfsMode	mode = XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE;

	stat = XTVFS_SetPartitionLabel ("A", "A");
	assert(!stat);
	
	for(i = 0; i < 2; i++){
		name = &name2[i][0];
		stat = XTVFS_Open(name, mode, 0, &handle);
		assert(!stat);
		buf[0] = i;
		n = XTVFS_Write(handle, buf, 512, 0);
		assert(n == 512);
		stat = XTVFS_Close(handle);
		assert(!stat);
		mode |= XFS_MODE_VFS;
	}

   	mode =  XFS_MODE_RD_ONLY ;
	for(i = 0; i < 2; i++){
		name = &name2[i][0];
		stat = XTVFS_Open(name, mode, 0, &handle);
		assert(!stat);
		n = XTVFS_Read(handle, buf, 512);
		assert(n == 512);
		assert(buf[0] == i);
		stat = XTVFS_Close(handle);
		assert(!stat);
		mode |= XFS_MODE_VFS;
	}
		/*  Unmount/mount disc	*/
	stat = UnmountInternalDisc ("A:", 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_UnBind("A:");
	XDEBUG_ASSERT(!stat);
	printf("\n take out / reinsert the disk entry device char: a for /dev/sda, b for /dev/sdb \n");
	c=getchar();
	printf("\n continuing, c = %c \n ", c);
	dev[7] = c;
	stat = XTVFS_Bind(dev, "/dev/sda", "A:", -1);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Mount ("A:");
	XDEBUG_ASSERT(!stat);

   	mode =  XFS_MODE_RD_ONLY ;
	for(i = 0; i < 2; i++){
		name = &name2[i][0];
		stat = XTVFS_Open(name, mode, 0, &handle);
		assert(!stat);
		n = XTVFS_Read(handle, buf, 512);
		assert(n == 512);
		assert(buf[0] == i);
		stat = XTVFS_Close(handle);
		assert(!stat);
		stat = XTVFS_Delete(name);
		assert(!stat);
		mode |= XFS_MODE_VFS;
	}
	return 1;
}

