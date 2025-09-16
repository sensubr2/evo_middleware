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
#include "TestXtvfs.h"
#include "test_auxiliaries.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DATA_CLUSTER 32768

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
	static char* s_buff;
	static char *s_buff_rw;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int Create8000DataFilesTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief MSCQ729043:failure in opening file after creating 8000 data 
			   files under one directory
  @return Always 1
  @ingroup General_Tests
*/
/*
\	Test Create8000DataFilesTest
	ran the scenario:
	1.       Open and write 1 cluster (32KB) to 8000 data files under DIR
	2.       Close files and do remount
	3.       Open each file and read the first sector

	see MSCQ729043:failure in opening file after creating 8000 data 
			   files under one directory

   should be added to long test suite.
   run in all platforms.
*/
int Create8000DataFilesTest(void)
{
	XTVFSSTATUS 	status;
	char			file_path[16];
	long			tmp;
	xtvfsFile		handle;
	int 			numbytes;
	int 			b_dir,i;
	int				*ibuff;

	// init buffer - stream cluster size 	
	s_buff = malloc(DATA_CLUSTER + 512);
	memset(s_buff, '1',DATA_CLUSTER + 512);	
	tmp = (long)s_buff;	
	s_buff_rw = s_buff + (512-(tmp%512));
	ibuff = (int*)s_buff_rw;

	/* step 1: create 8000 data file under dir. size of 32k each. */
	status = XTVFS_MkDir("DIR");
    CU_ASSERT(!status);

	for (i = 0; i < 8000 ; i++)
	{
		sprintf(file_path, "%s\\%d", "DIR",i);
		status = XTVFS_Open(file_path, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE ,0,&handle);
		CU_ASSERT(!status);

		*ibuff = i; /* write unique value to file */
		status = XTVFS_WriteEx(handle, s_buff_rw,DATA_CLUSTER , &numbytes); 
		CU_ASSERT(numbytes == DATA_CLUSTER);

		status = XTVFS_Close(handle);
		CU_ASSERT(!status);

	}
	/* step 2: unmount and remount */
#ifdef FUSION 
	MountUmount("/NDS"); 
#else
	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT(status == XTVFS_SUCCEED);	
	status = XTVFS_Mount("A:");
	CU_ASSERT(status == XTVFS_SUCCEED);	
#endif

	/* step 3: open files. for each read first sector */
	for (i = 0; i < 8000 ; i++)
	{
		sprintf(file_path, "%s\\%d", "DIR",i);
		status = XFS_IsDir(file_path,&b_dir);
		CU_ASSERT(!status);

		status = XTVFS_Open(file_path, XFS_MODE_RD_ONLY ,0,&handle);
		CU_ASSERT_FATAL(!status);
		
		memset(s_buff_rw, '0',512);	
		status = XTVFS_ReadEx(handle, s_buff_rw, 512 , &numbytes); 
		CU_ASSERT(numbytes == 512);
		CU_ASSERT(*ibuff == i);/* verify the unique value */

		status = XTVFS_Close(handle);
		CU_ASSERT(!status);
	}	
	return 1 ; 
}


