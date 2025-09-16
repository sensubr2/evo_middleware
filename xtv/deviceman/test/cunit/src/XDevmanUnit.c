/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "XDevmanTestCommon.h"
#include "TestResource_test_support.h"
#include "xtv_stubs.h"
#include "x37_client.h"
#include "xinit_int.h"
#include "DVRLitePack.h"
#include "FoxtelShrekPack.h"
#include "DevicemanWrapperPack.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* added to allow link. Should be removed when xtv_stubs component
will take care of the link error*/
const char *xtvfs_ver_version_str = "@(#)XTVFSPC: XTVFS APIs wrapper Ver. 3.14 ";

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* added to allow link. Should be removed when xtv_stubs component
will take care of the link error*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void InitializeResources(void);

PRVFUNC void FreeResources(void);

PRVFUNC void PrepareStubs(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* added to allow link. Should be removed when xtv_stubs component
will take care of the link error*/
/*===========================================================================*/
PUBFUNC void dir(char *root, char *PATTERN)
{
}

/* added to allow link. Should be removed when xtv_stubs component
will take care of the link error*/
/*===========================================================================*/
PUBFUNC void XQUOTA_ReceiveMessage(XMSG* msg)
{

}

/*===========================================================================*/
PUBFUNC int main(void)
{
	CU_ErrorCode err;
	int noOfTestFail = 0;

	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		printf("XDevman tests : CU_initialize_registry failed \n");
		return -1;
	}

	XDEBUG_Init();

	XDEBUG_Start();

	InitializeResources();

	PrepareStubs();

	XDEVMAN_AddCommonTests(XTRUE);

#ifdef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDEVMAN_AddDevicemanWrapperTests(XTRUE);
#endif

#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	/* ifdef dvr lite project */
#ifdef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDEVMAN_AddDVRLiteTests(XTRUE);
#endif

	XDEVMAN_AddShrekTests(XTRUE);
#endif

	XINIT_XTV_Init();

	XINIT_XTV_Run();
	CU_set_output_filename("XDevman"); //ConfigureOutput();
	CU_list_tests_to_file();
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d XDEVMAN TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	XINIT_XTV_Term();

	FreeResources();

	/*getch(); should be configured by function parameter */
	return noOfTestFail;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void InitializeResources(void)
{
	TEST_RESOURCE_Initialize(20,30);

	XTVFS_RES_TestsInitialize();
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FreeResources(void)
{
	XTVFS_RES_TestsFree();

	TEST_RESOURCE_Free();
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PrepareStubs(void)
{
	XINIT_INT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	XI64API_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	XTVFSAPI_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	X37_CLIENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
}



