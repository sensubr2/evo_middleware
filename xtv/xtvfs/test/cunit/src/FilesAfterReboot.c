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
#include "xtvfsapi.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char			s_buf1[1024]; 
static char			*s_buf;	

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void Io(int io, int flags, int is_delete);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  check file correctness after reboot
 @return  Always 1
 @ingroup General_Tests
*/
/*
\testscenario FilesAfterReboot
	check file correctness after reboot:
	1. create data/stream file - write 30 sectors for each
	2. read data/stream file and check content
	3. reboot
	4. read data/stream file and check content

	the test is for all platforms (fusion / mor / pc )
*/
int FilesAfterReboot(void)
{
	XTVFSSTATUS 	status;
	int 			flags;

	s_buf = (char*)(((int)s_buf1 + 511)/512*512);

	/* 1. create data/stream file - write 30 sectors for each */
	flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	Io(1, flags, 0);

	/* 2. read data/stream file and check content */
	flags = XFS_MODE_RDWR;
	Io(0, flags, 0);
	
	/* 3. reboot */
#ifdef FUSION 
	MountUmount("/NDS"); 
#else
	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	status = XTVFS_Mount("A:");
	CU_ASSERT(status == XTVFS_SUCCEED); 
#endif

	/* 4. read data/stream file and check content */
	flags = XFS_MODE_RDWR;
	Io(0, flags, 1);

	return 1;	
}

/*
	performs IO ( read/write 30 sectors) on data and stream files.
	
	params:
		in - io 		0 - read. else write.
		in - flags		the flags to open the files with
		in - is_delete	if !=0 - delete file at the end.
*/

static void Io(int io, int flags, int is_delete){

	XTVFSSTATUS 	status;
	xtvfsFile		handle;
	char*			name[] = {"DATA","STREAM.STR"};
	int 			io_bytes, i, ifile;

	for (ifile = 0; ifile < 2; ifile++){
		status = XTVFS_Open(name[ifile],  flags , 0, &handle);
		CU_ASSERT(status == XTVFS_SUCCEED); 
		for(i = 0; i < 30; i++){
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
		if (is_delete){
			status = XTVFS_Delete(name[ifile]);
			CU_ASSERT(status == XTVFS_SUCCEED);
		}
		flags|= XFS_MODE_VFS; 
	}
}




