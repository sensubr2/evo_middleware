/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  File System drivers subs
*  Task/Module Name    :
*  File Name           :  
*  Author              :
*
*  Description         :
*                      :
*
******************************************************************************
*
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xtvhdtests.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xhddlowtestexecuteondisk_stub.c", XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

const char *xtvfs_xhddlowtestexecuteondisk_ver_version_str =
  "@(#)XTVFS: XHddLowTestExecuteOnDisk is stubbed in XTVFS !!!!! stub ver 1.0 " __DATE__" " __TIME__;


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
XSTATUS XHddLowTestExecuteOnDisk (int driveno, int test_id, void *inParams, void *outParams, XHddLowTestCallback callback) 
{
   XHddTest_SupportedTests *presult = ( XHddTest_SupportedTests*)outParams;

	static int stub_warning_print = 0;
	XDEBUG_DEFINE_FUNC(XHddLowTestExecuteOnDisk); 
	
	if (!stub_warning_print) {
		XDEBUG_LOW_REPORT_1(0u,"%s", xtvfs_xhddlowtestexecuteondisk_ver_version_str);
		stub_warning_print = 1;
	}

	if (XHDDTEST_TESTS_SUPPORTED == test_id) {
		presult->Size = sizeof (XHddTest_SupportedTests);
		presult->ResultCode = XHDDTEST_TEST_NO_ERROR;
		presult->SupportedTest = XHDDTEST_TESTS_SUPPORTED;
		return X_OK;
	}
	else {
		return X_ERROR; 
	}
}





