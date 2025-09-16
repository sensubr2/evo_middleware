/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Stream append test whith open read handle and no SetSize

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


/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("StreamWriteReadTest.c", XFS)

#define NUM_BYTES 4096


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int  buf1[1024+128];             
static int  *buf;                       /*page aligned*/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Stream append test whith open read handle and no SetSize.
 @return  Always 1
 @ingroup General_Tests
*/
/*	1. Open file for write
	2. Open file for read
	3. Write NUM_BYTES
	4. Close the write handle
	5. Open file for write
	6. Write till cluster size
	7. Write NUM_BYTES
	8. Write 1 cluster
	9. Close the write handle
	10. Read with 1 cluster offset
	11. Check the buffer.
	
	Note: allways return 1
*/
int StreamWriteReadTest(void)
{
	XTVFSSTATUS	stat;
	int			i, j;
	int         numBytes = NUM_BYTES, residual;
	char		fileName[] = "STREAM.STR";
	XI64        offset, delta, newOffset;
    xtvfsFile   writeHandle = (xtvfsFile) -1;
    xtvfsFile   readHandle  = (xtvfsFile) -1;

	printf("StreamWriteReadTest started ");


	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*) j;
	memset(buf, 0, 4096);
    stat = XTVFS_Open(fileName, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &writeHandle);
    CU_ASSERT_FATAL(!stat);
    stat = XTVFS_Open(fileName, XFS_MODE_READ | XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &readHandle);
    CU_ASSERT_FATAL(!stat);
	
	numBytes = XTVFS_Write(writeHandle, (char *) buf, NUM_BYTES, 0);
	CU_ASSERT_FATAL(NUM_BYTES == numBytes);
	stat = XTVFS_Close(writeHandle);
    stat = XTVFS_Open(fileName, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_APPEND, 0, &writeHandle);
    CU_ASSERT_FATAL(!stat);
	buf[0] = 1;
	residual = 6008 * 512;
	numBytes = XTVFS_Write(writeHandle, (char *) buf, residual, 0);
	CU_ASSERT_FATAL(residual == numBytes);
	buf[0] = 2;
	numBytes = XTVFS_Write(writeHandle, (char *) buf, NUM_BYTES, 0);
	CU_ASSERT_FATAL(NUM_BYTES == numBytes);
	buf[0] = 3;
	residual = 6016 * 512;
	numBytes = XTVFS_Write(writeHandle, (char *) buf, residual, 0);
	CU_ASSERT_FATAL(residual == numBytes);
	stat = XTVFS_Close(writeHandle);
	XI64SetLong(&offset, 0, 6016 * 512);
	stat = XTVFS_Seek(readHandle, &offset, XFS_SEEK_MODE_SET, &newOffset);
	CU_ASSERT_FATAL(!stat);
	stat = XTVFS_ReadEx(readHandle, (char *) buf, NUM_BYTES, &numBytes);
	CU_ASSERT_FATAL(numBytes == NUM_BYTES);
	CU_ASSERT_FATAL(2 == buf[0]);
	stat = XTVFS_Close(readHandle);
	CU_ASSERT_FATAL(!stat);
	return 1;
}


