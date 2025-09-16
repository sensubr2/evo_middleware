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
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILES_NUM 400
XDEBUG_DEFINE_FILE("MountPerformaceTest.c",XFS)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64				numbytes;
static xtvfsFile		handle[FILES_NUM], handleAlt[FILES_NUM];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XTVFSSTATUS CreateAndAllocateFiles(char DriveLetter);
int MountPerformaceTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

 /**
 @brief  Test how long it takes to do a mount operation (includes xtvfs_init) for 
 		internal & external drives.  Defined for the PC only.  
 		This test must run with release version.
 @return  Always 1
 @ingroup General_Tests
*/
/*===========================================================================*/
 int MountPerformaceTest(void)
/*
  \Description: InitPerformaceTest : Testing the xtvfs_init perfromance.
		N o t e:	This test must run with release version
  \Parameters: None.
  \Returns: 1 on success; 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MountPerformaceTest)
	XTVFSSTATUS		status;
	unsigned long start_time, end_time; 


    XDEBUG_LOW_REPORT_0(0U, " : started ");

	/* at this point drive A is formatted and mounted.
		Fill the drive with content */
	CreateAndAllocateFiles('A');

	/* now prepare B drive */
	status = XTVFS_Bind("/dev/hdb","/dev/hdb","B:", -1);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_Format("B:");
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	CreateAndAllocateFiles('B');

	status = XTVFS_UnMount ("A:", 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_UnMount ("B:", 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* Now unmount and mount again while measuring the time. 
		Make sure to mount B while A is mounted, so perfromance 
		optimization will not be applied */
	start_time = XtvCurrentTime(); 
	status = XTVFS_Mount ("A:");
	end_time = XtvCurrentTime(); 
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	printf(" Mount time of drive A is %lu msec\n", end_time - start_time);

	start_time = XtvCurrentTime(); 
	status = XTVFS_Mount ("B:");
	end_time = XtvCurrentTime(); 
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	printf(" Mount time of drive B is %lu msec\n", end_time - start_time);

	XDEBUG_LOW_REPORT_0(0U, " finished ");

	return 1;
}

/*===========================================================================*/
XTVFSSTATUS CreateAndAllocateFiles(char DriveLetter)
/*
  \Description: Create stream files and allocate space using XTVFS_GetFreeContiguousBlocks.
             a.  Open two files at a time.  
	   b.  Allcate two cluster to each cuasing fragmented allocation
	   c  Close the files.
	   d. Repeat as needed
  \Parameters: DriveLetter in 
	.
  \Returns: XSTATUS.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CreateAndAllocateFiles)
	XTVFSSTATUS		status;
	long			k, j;
	char			name[16];
	char			nameAlt[16];
	int				ret = 0;
	LBA				lba;


    XDEBUG_LOW_REPORT_0(0U, " started ");

	/* Open files and allocate space */
	for(k = 0; k < FILES_NUM; k++){
		
		sprintf(name, "A:\\%d.STR", k);
		name[0] = DriveLetter;
		sprintf(nameAlt, "A:\\%dALT.STR", k);
		nameAlt[0] = DriveLetter;
		status = XTVFS_Open(name,    XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_CREATE, 0, &handle[k]);
		CU_ASSERT_FATAL(!status);
		status = XTVFS_Open(nameAlt, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_CREATE, 0, &handleAlt[k]);
		CU_ASSERT_FATAL(!status);
		XI64SetLong(&numbytes, 0, 3008*512);
		for(j = 0; j < 10; j++){
			status = XTVFS_GetFreeContiguousBlocks (handle[k], &numbytes , &lba, 0);
			CU_ASSERT_FATAL(!status);
			status = XTVFS_GetFreeContiguousBlocks (handleAlt[k], &numbytes , &lba, 0);
			CU_ASSERT_FATAL(!status);
		}
		status = XTVFS_Close(handle[k]);
		CU_ASSERT_FATAL(!status);
		status = XTVFS_Close(handleAlt[k]);
		CU_ASSERT_FATAL(!status);

	}
	XDEBUG_LOW_REPORT_0(0U, " finished ");

	return status;
}


