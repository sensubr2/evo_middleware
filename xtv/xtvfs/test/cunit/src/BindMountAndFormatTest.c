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
#include "test_auxiliaries.h"
#include "xtvfstest.h"
#include "format_auxiliaries.h"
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
/*!
  @brief Test XTVFS_Format and XTVFS_Bind functions in various scenarios.
         Suitable for MOR/PC environment only.
  @return Always 1
  @ingroup General_Tests
*/
int GeneralFormatTest(void)
{
	XTVFSSTATUS stat ;	
	char *		DeviceName2;
	/*========================================================*/
	/*
		1. Test format on the external disk can not be performed if xtvfs is not initialized
		2. Test format on the internal disk can not be performed if xtvfs is not initialized
		3. Test format on the external disk can not be performed if external disk is not bound
		4. Test format on the external disk can be performed if external disk is bound
		5. Test mount on the external disk can be performed if external disk is bound and then formatted
		6. Test format on the external disk can be performed if external disk is mounted
		7. Test mount on the external disk can not be performed if external disk is mounted and then formatted
	*/
	stat = XTVFS_Format("B:") ; 
	CU_ASSERT( XTVFS_SUCCEED != stat ) ; 
	
	stat = XTVFS_Format("A:"); 
	CU_ASSERT (XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Format("B:"); 
	CU_ASSERT( XTVFS_SUCCEED != stat ) ; 

	
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();

	stat = XTVFS_Bind(DeviceName2,DeviceName2,"B:",-1); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Format("B:"); 
	CU_ASSERT( XTVFS_SUCCEED == stat ) ; 

	stat = XTVFS_ShutDown(); 
	CU_ASSERT( XTVFS_SUCCEED == stat ) ;
	stat = XTVFS_Init() ; 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ; 

	/*========================================================*/
	return 1 ; 

}
/*!
  @brief Test that files can be opened on the external disk, once is it bound, mounted, and 
	then the internal disk is formatted.  Suitable for MOR/PC environment only.
   @return Always 1
  @ingroup General_Tests
*/
int ExternalDiskOpenFileTest(void)
{
	xtvfsFile handle ; 
	XTVFSSTATUS stat ;	
	char *		DeviceName2;

	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();

	stat = XTVFS_Bind(DeviceName2,DeviceName2,"B:",-1); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Mount("B:"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Format("A:"); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat); 
	stat = XTVFS_Open("B:\\TEST.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle); 
	CU_ASSERT( XTVFS_SUCCEED == stat ) ;

	stat = XTVFS_Close(handle); 
	CU_ASSERT( XTVFS_SUCCEED == stat ) ;

	WaitFreeSpaceTaskEnd("B:");
	stat = XTVFS_UnMount("B:", 0);
	CU_ASSERT( XTVFS_SUCCEED == stat ) ;

	stat = XTVFS_UnBind("B:");
	CU_ASSERT( XTVFS_SUCCEED == stat ) ;
	return 1 ; 
}
/*!
  @brief Test that unmount works with open files, and that these open files are no longer reachable,
		not by name and not by handle. Suitable for MOR/PC environment only.
  @return Always 1
  @ingroup General_Tests
*/

int ZombieTest(void)
{
	xtvfsFile handle ; 
	XTVFSFileStatus info ;
	XTVFSSTATUS stat ;	

	stat = TSTAUX_Rebind_format_by_config(WITH_FORMAT); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Open("TEST.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat); 

	stat = UnmountInternalDisc("A:", 1);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_stat("TEST.STR", &info);
	CU_ASSERT(XTVFS_SUCCEED != stat) ; 

	stat = XTVFS_Mount("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Close(handle) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Open("AATEST.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat); 

	stat = XTVFS_Close(handle) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = UnmountInternalDisc("A:", 0); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Mount("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_stat("AATEST.STR",&info); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	FreeZombies();
	/*========================================================*/
	return 1 ; 
}

