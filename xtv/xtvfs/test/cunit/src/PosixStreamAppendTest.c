/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamIOTest.c $    $Revision: 13 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:27 $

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
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixStreamAppendTest.c", XFS)

#define MAX_STREAM_NUM 3

#define outerCount  10
#define innerCount  3

#define BUFFER_SIZE 2048
#define BUFFER_SIZE2 (BUFFER_SIZE * 2)
#define MASK         (BUFFER_SIZE2 - 1)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int           buf1[BUFFER_SIZE];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int           *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static XI64          s_diskfreespace, s_diskfreespace0;
static unsigned long s_StreamAllocationUnit =0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/**
 @brief  Do simple append on stream file.  defined for all environments, looks like not appropriate for FUSION.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamAppendTest (void)
{
	XDEBUG_DEFINE_FUNC(StreamAppendTest)
	XTVFSSTATUS			stat;
	int			i, j, k, res = 1;
	char		fileName[80] = "A.STR";
	XTVFSFileStatus info;
	xtvfsFile     swhandle;  

	XDEBUG_LOW_REPORT_0(0U, "StreamAppendTest started ");

	/* Precondition: Alignment the buffers */
	i = (int)buf1;
	j = (i + MASK) & ~MASK;
	buf = (int*)j;

	/* Step 0: open stream file */
	stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &swhandle);
	XDEBUG_ASSERT(!stat);

	/* Step 1: Get Stream Cluster size (sectors)*/
	XTVFS_stat(fileName, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;

	/* Step 2: Calculate 2 stream cluster size (bytes) */
	for(k = info.st_blksize * 2 / BUFFER_SIZE2; k > 20; k--){
		stat = XTVFS_Write (swhandle,(char *) buf, BUFFER_SIZE2, 0);
		XDEBUG_ASSERT(stat == BUFFER_SIZE2);
	}

	/* Step 3: Close the file */
	stat = XTVFS_Close(swhandle);
	XDEBUG_ASSERT(!stat);

	/* Step 4: Open the file in append mode	*/
	stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &swhandle);
	XDEBUG_ASSERT(!stat);

	/* Step 5: Calculate 2 stream cluster size (bytes)	*/
	for(k = 4; k > 0; k--){
		stat = XTVFS_Write (swhandle,(char *) buf, BUFFER_SIZE2, 0);
		XDEBUG_ASSERT(stat == BUFFER_SIZE2);
	}

	/* Cleanup:  Close and delete the file */
	stat = XTVFS_Close(swhandle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Delete(fileName);
	XDEBUG_ASSERT(!stat);
	return res;
}




