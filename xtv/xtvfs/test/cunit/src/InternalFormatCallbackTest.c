/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: InternalFormatCallbacktest.c $    $Revision: 1 $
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
static int s_should_callback_be_called; 
static int s_should_status_be_ok;
static int s_should_check_cb;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

void cb(XTVFSSTATUS status) 
{
	/* 
	   If other tests run after this test and call format then this callback
	   will be called (it is not possible to unregsiter the callback). 
	   As the call is a result of another test we should not check anything.
	 */
	if (s_should_check_cb == 1) {
		printf("status=0x%x",status); 
		CU_ASSERT(1 == s_should_callback_be_called); 
		if (1 == s_should_status_be_ok) 
		{
			CU_ASSERT(XTVFS_SUCCEED == status); 
		} else {
			CU_ASSERT(XTVFS_SUCCEED != status); 
		}
	}
}


void cb_one(XTVFSSTATUS status) 
{
	CU_ASSERT(0 == 1); 
}

/**
 @brief  Test the XTVFS_RequestInternalDiskFormatNotification function.  Test
 		that no notification on format of external disk.  Not for Fusion. Requires
 		external disk.
 @return  Always 1
 @ingroup General_Tests
*/
/*	step1 : Format internal disk (check that call back is not called)
	step2 : Register callback
	step3 : Register callback (should not be allowed)
	step4 : Format internal using Format (expect correct callback to be called). 
	step5 : Format internal using FormatEx (expect correct callback to be called). 
	step6 : Format external using FormatEx (expect correct callback to NOT be called). 
	step7 : Format external using Format (expect correct callback to NOT be called). 
*/

int InternalFormatCallbackTest(void)
{
	int handle ; 
	XTVFSSTATUS status ; 
	char *		DeviceName2;
	
	s_should_callback_be_called = 0; 
	s_should_status_be_ok 		= 1; 
	s_should_check_cb 			= 1;
	
	status = XTVFS_Format("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_RequestInternalDiskFormatNotification(cb) ;
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_RequestInternalDiskFormatNotification(cb_one) ;
	CU_ASSERT(XTVFS_SUCCEED != status); 
	
	s_should_callback_be_called = 1 ; 
	s_should_status_be_ok = 1 ; 
	
	status = XTVFS_Format("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT(XTVFS_SUCCEED == status);

	s_should_callback_be_called = 1 ; 
	s_should_status_be_ok = 1 ; 
	
	status = XTVFS_FormatEx("A:", handle);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();
	status = XTVFS_Bind(DeviceName2,DeviceName2,"B:",-1); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
	
	s_should_callback_be_called = 0 ; 
	s_should_status_be_ok = 1 ; 
	
	status = XTVFS_FormatEx("B:", handle);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_Format("B:");
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount ("B:",1);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_UnBind("B:");
	CU_ASSERT(status == XTVFS_SUCCEED);

	s_should_check_cb = 0;

	return 1 ; 
}

