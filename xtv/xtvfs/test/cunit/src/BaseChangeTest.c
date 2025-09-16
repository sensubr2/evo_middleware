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
#include "xtvdisk.h"
#include "PFR_auxiliaries.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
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



static xtvfsFile OpenFile(void)
{
	XTVFSSTATUS 	status;
	xtvfsFile file_handle;
	char 		name[] = "A.STR";
	status = XTVFS_Open(name,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, NULL, &file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	return file_handle;
}

static char* GetBuffer(void)
{
	static char buf[1024];
	int adr = ((((int)buf)+511)/512)*512;
	return (char*)adr;
}

static XTVFSSTATUS Write(int writeBase)
{
	XTVFSSTATUS status;
	int 		bytesWritten;
	xtvfsFile 	handle = OpenFile();
	char 		*buffer = GetBuffer();
	buffer[0] = writeBase;
	status = XTVFS_WriteEx(handle, buffer, 512, &bytesWritten);
	CU_ASSERT(512 == bytesWritten); 
	XTVFS_Close(handle);
	return status;
}

static XTVFSSTATUS ReadCheck(int writeBase)
{
	XTVFSSTATUS status;
	int 		bytes_read;
	xtvfsFile 	handle = OpenFile();
	char 		*buffer = GetBuffer();
	
	buffer[0] = -1;
	status = XTVFS_ReadEx(handle, buffer, 512, &bytes_read);
	CU_ASSERT(512 == bytes_read); 
	CU_ASSERT(buffer[0] == writeBase); 
	XTVFS_Close(handle);
	return status;
}
/*!
  @brief Check what happens when switching from disk/partition/cluster based extent files.
  @return Always 1
  @ingroup General_Tests
*/
int BaseChangeTest(void)
{ 
	EXTENT_FILE_BASE write_base, read_base, start_base = EXTENT_FILE_BASED_PARTITION;
	XTVFSSTATUS 	status;
//	start_base = EXTENT_FILE_BASED_CLUSTER;
	for (write_base = start_base; write_base < EXTENT_FILE_BASES_COUNT; write_base++){
		status = PFRAUX_Rebind(write_base, 1);
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
		status = Write(write_base);
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
		for (read_base = start_base; read_base < EXTENT_FILE_BASES_COUNT; read_base++){ 
			status = PFRAUX_Rebind(read_base, 0);
			CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
			status = ReadCheck(write_base);
			CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
		}
	}
	return 1; 	
}
