/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: Coding standards C file template

===========================================================================
VSS file:    $Workfile: TestPersistentAdditionalInfo.c $    $Revision: 1 $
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

/*===========================================================================*/
/**
 @brief  Parition drive for stream and data files, then open a stream file.
 		Then partition the drive for data only, try to open a data file.
 		For PC/MOR only (user space).
 @return  Always 1
 @ingroup General_Tests
*/
/*
Step 1 : Format the partition as stream and data, and try to open a stream file.
Step 2 : Format the partition as data only, and try to open a data file (TBD: should be stream file when XTVFS will not crash over this). 
*/
int TestPersistentAdditionalInfo(void)
{
	int handle ; 
	XTVFSSTATUS  stat ; 

	stat = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_FormatEx("A:", handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);
	
	stat = XTVFS_Open("TEST.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_SetPpartInfoPartitionType(handle,E_XPARTITION_TYPE_DATA_ONLY); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_SetPpartInfoDontUpdateModificationTime(handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);
	
	stat = XTVFS_FormatEx("A:", handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_Open("TEST.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);
	
	stat = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);
	
	stat = XTVFS_SetPpartInfoAdditionalConstSize(handle, 5000); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_FormatEx("A:", handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_Open("TEST.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat);
	

	return 1 ; 
}


