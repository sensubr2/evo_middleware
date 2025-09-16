/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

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
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char			s_name[] = "FILE.STR";
static char			s_buf1[1024]; 
static char			*s_buf;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void TestIo(int io, int flags, int count, int start_value);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief Write to end of file opened with append mode, then opened without append
  		 mode.  Read to check you get the expected results.
  @return Always 1
  @ingroup General_Tests
*/
/*
	check correctness of append mode (write to the end of file):
	1. create and write stream file (4 sectors with valuses 0-3) 
	2. write stream file with append mode (add 2 sectors with values 4-5)
	3. read file - check append mode (no overwrite: 6 sectors with values 0-5)
	4. write stream file without append mode (6 sectors with values 10-15) 
	5. read file - check there was overwrite (overwrite: 6 sectors with values 10-15) 

	the test is for all platforms (fusion / mor / pc )
*/
int AppendModeTest(void)
{	
	XTVFSSTATUS 	status;
	int 			flags;

	/* init buffer */
	s_buf = (char*)(((int)s_buf1 + 511)/512*512);

	/* 1. create and write stream file (4 sectors with valuses 0-3) */
	flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS;
	TestIo(1, flags, 4, 0);
	
	/* 2. write stream file with append mode (add 2 sectors with values 4-5) */
	flags = XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_APPEND;
	TestIo(1, flags, 2, 4);

	/* 3. read file - check append mode (no overwrite: 6 sectors with values 0-5) */
	flags = XFS_MODE_RDWR | XFS_MODE_VFS;
	TestIo(0, flags, 6, 0);

	/* 4. write stream file without append mode (6 sectors with values 10-15) */
	flags = XFS_MODE_RDWR | XFS_MODE_VFS;
	TestIo(1, flags, 6, 10);
	
	/* 5. read file - check there was overwrite (overwrite: 6 sectors with values 10-15) */
	flags = XFS_MODE_RDWR | XFS_MODE_VFS;
	TestIo(0, flags, 6, 10);
	
	status = XTVFS_Delete(s_name);
	CU_ASSERT(status == XTVFS_SUCCEED);

	return 1; 	
}

/*
	performs IO on s_name file according to input parameters
	params:
		in - io 		0 - read. else write.
		in - flags		the flags to open the file with
		in - count	num of sectors to write/read
		in - start_value	value of first sector to be read/written.
						the next sector value will be start_value++ and so on..
*/
static void TestIo(int io, int flags, int count, int start_value){

	XTVFSSTATUS 	status;
	xtvfsFile		handle;
	int 			io_bytes, i;

	status = XTVFS_Open(s_name, flags, 0, &handle);
	CU_ASSERT(status == XTVFS_SUCCEED);
	for(i = start_value; i < (count + start_value); i++){ /* write/read count sectors with value */
		if (io){
			s_buf[0] = i;
			status = XTVFS_WriteEx(handle, s_buf, 512, &io_bytes);
			CU_ASSERT(status == XTVFS_SUCCEED);
			CU_ASSERT(io_bytes == 512);
		}else{
			s_buf[0] = -1;
			status = XTVFS_ReadEx(handle, s_buf, 512, &io_bytes);
			CU_ASSERT(status == XTVFS_SUCCEED);
			CU_ASSERT(io_bytes == 512);
			CU_ASSERT(s_buf[0] == i); /* check value */
		}
	}
	status = XTVFS_Close(handle);
	CU_ASSERT(status == XTVFS_SUCCEED);
}


