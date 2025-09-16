/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  Copyright © 2014 by Cisco Systems, Inc. All rights reserved

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: ReadAfterEOFtest.c $    $Revision: 13 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:27 $

\*****************************************************************************/

/*!
\feature Xtvfs_tests
\testtopic StreamTest
*/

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
XDEBUG_DEFINE_FILE("ReadAfterEOFtest.c", XFS)

#define NUM_BYTES 4096


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int  buf1[4096+512];             /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int  *buf;                       /*page aligned*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int ReadAfterEOFTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
\testscenario ReadAfterEOFTest
Description: Testing read after EOF os a stream file.
	Note: allways return 1
*/
int ReadAfterEOFTest(void)
{
	XTVFSSTATUS	stat;
	int			i, j;
	int         numBytes = NUM_BYTES;
	char		fileName[] = "STREAM.STR";
	XI64        offset;
    xtvfsFile   writeHandle = (xtvfsFile) -1;
    xtvfsFile   readHandle  = (xtvfsFile) -1;

	printf("ReadAfterEOFTest started ");


	/*!
	\testcase - Precondition 
	Description: alignment
	*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*) j;

	/*!
	\testcase - step 0
	Description: Write NUM_BYTES to the file.
	\trigger XTVFS_Open + XTVFS_Write + XTVFS_Close
	\result Status OK
	*/
    stat = XTVFS_Open(fileName, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &writeHandle);
    CU_ASSERT_FATAL(!stat);
	for(i = 0; i < (6016/8); i++){
		numBytes = XTVFS_Write(writeHandle, (char *) buf, NUM_BYTES, 0);
		CU_ASSERT_FATAL(NUM_BYTES == numBytes);
	}
	if ( -1 != writeHandle ) {
		stat = XTVFS_Close(writeHandle);
		CU_ASSERT_FATAL(!stat);
	}

	/*!
	\testcase - step 1
	Description: Seek very close to EOF.
	\trigger XTVFS_Seek
	\result Status OK
	*/
    stat = XTVFS_Open(fileName, XFS_MODE_READ | XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &readHandle);
    CU_ASSERT_FATAL(!stat);

	XI64SetLong(&offset, 0, 6014);
	XI64ShiftL(&offset, &offset, 9);
	stat = XTVFS_Seek(readHandle, &offset, XFS_SEEK_MODE_SET, 0);
    CU_ASSERT_FATAL(!stat);


	/*!
	\testcase - step 2
	Description: Try to read twice (second time beyond EOF).
	\trigger XTVFS_Read
	\result Status OK
	*/
	stat = XTVFS_ReadEx(readHandle, (char *) buf, NUM_BYTES, &numBytes);
	if (XTVFS_E_EOF != stat) {
	    printf("XTVFS_Read for handle %d returned: %d (bytes) stat =%d!!!!!\n",
                      readHandle, numBytes, stat);
        CU_ASSERT_FATAL(numBytes != -1);
        return 0;
	}
	else {
	    printf("XTVFS_Read for handle %d returned: %d (bytes)\n", readHandle, numBytes);		
        CU_ASSERT_FATAL(numBytes == 1024);
	}

	stat = XTVFS_ReadEx(readHandle, (char *) buf, NUM_BYTES,&numBytes);
	if (XTVFS_E_EOF != stat) {
	    printf("XTVFS_Read for handle %d returned: %d (bytes) stat=%d !!!!!\n",
                      readHandle, numBytes, stat);
        CU_ASSERT_FATAL(numBytes != -1);
        return 0;
	}
	else {
	    printf("Second XTVFS_Read for handle %d returned: %d (bytes)\n", readHandle, numBytes);		
        CU_ASSERT_FATAL(numBytes == 0);
	}

	/*!
	\testcase - step 3
	Description: Seek beyond EOF.
	\trigger 
	\result 
	*/
	XI64SetLong(&offset, 0, 6018);
	XI64ShiftL(&offset, &offset, 9);
	stat = XTVFS_Seek(readHandle, &offset, XFS_SEEK_MODE_SET, 0);
    CU_ASSERT_FATAL(!stat || (XTVFS_E_EOF == stat));

	/*!
	\testcase - step 4
	Description: Try to read (beyond EOF).
	\trigger 
	\result 
	*/
	stat = XTVFS_ReadEx(readHandle, (char *) buf, NUM_BYTES, &numBytes);
	if (XTVFS_E_EOF != stat) {
	    printf("XTVFS_Read for handle %d returned: %d (bytes) stat=%d!!!!!\n",
                      readHandle, numBytes, stat);
        CU_ASSERT_FATAL(numBytes != -1);
        return 0;
	}
	else {
	    printf("Third XTVFS_Read for handle %d returned: %d (bytes)\n", readHandle, numBytes);		
        CU_ASSERT_FATAL(numBytes == 0);
	}

	/*!
	\testcase - step 5
	Description: Close the read handle.
	\trigger XTVFS_Close
	\result Status OK
	*/
	if ( -1 != readHandle ) {
		stat = XTVFS_Close(readHandle);
		CU_ASSERT_FATAL(!stat);
	}

	/*!
	\testcase - step 6
	Description: Delete the file
	*/
	stat = XTVFS_Delete(fileName);
	CU_ASSERT_FATAL(!stat);

	return 1;
}


