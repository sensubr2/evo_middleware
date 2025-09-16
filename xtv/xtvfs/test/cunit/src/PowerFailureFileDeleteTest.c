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

static int CountFiles(void)
{
	XTVFSSTATUS stat;
	int			n;
	xtvfsStatusObject	statobj;		
	stat = XTVFS_GFirst(&statobj, "*.*");
	assert(!stat);
	for(n = 0; !stat; n++){
		stat = XTVFS_GNext(&statobj);
	}
	XTVFS_GDone(&statobj);
	return n;
}
/**
 @brief   Test that after unmount/mount of disk, we still have the same number
 		  of files, even if the Garbage Collection system did not have time to
 		  finish its work on deleted files.
 		  This test was failing before the 3TB project.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureFileDeleteTest(void)
{
	XSTATUS stat;
	int			i, n, n0;
	char		*name, name2[2][16] = {"FILE", "STREAM.STR"}; 
	xtvfsFile	handle;
	char*		buf = (char*)(((((int)s_buf) + 511)/512)*512);
	xtvfsMode	mode = XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE;
	n0 = CountFiles();
	for(i = 0; i < 2; i++){
		name = &name2[i][0];
		stat = XTVFS_Open(name, mode, 0, &handle);
		assert(!stat);
		buf[0] = i;
		n = XTVFS_Write(handle, buf, 512, 0);
		assert(n == 512);
		stat = XTVFS_Open(name, mode, 0, &handle);
		assert(!stat);
		stat = XTVFS_Delete(name);
		assert(!stat);
		mode |= XFS_MODE_VFS;
	}
	n = CountFiles();
	assert(n > n0);
		/*  Unmount/mount disc	*/
	stat = UnmountInternalDisc ("A:", 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Mount ("A:");
	XDEBUG_ASSERT(!stat);
	n = CountFiles();
	assert(n == n0);
	return 1;
}

