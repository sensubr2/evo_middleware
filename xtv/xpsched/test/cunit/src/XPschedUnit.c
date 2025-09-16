#include "CUnit.h"
#include "Automated.h"
//#include "xdebug.h"


#include "TestResource_test_support.h"
#include "xtv_stubs.h"
#include "xutil_disk_tr_iface.h"
#include "ctlg_tr_iface.h"
#include "rb_tr_iface.h"
#include "xdevman_tr_iface.h"
#include "record_tr_iface.h"
#include "xsetup_tr_iface.h"
#include "xtvfsapi_tr_iface.h"
#include "xt_t048_ci_stubs.h"
#include "xinit_int.h"
#include "XQuotaUnit.h"

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif


void InitializeResources(void)
{
	TEST_RESOURCE_Initialize(20,30);

	XTVFS_RES_TestsInitialize();

	XDEV_RES_TestsInitialize();

	XUD_RES_TestsInitialize();

	RB_RES_TestsInitialize();

	XCAT_RES_TestsInitialize();

	REC_RES_TestsInitialize();

	XSETUP_RES_TestsInitialize();
}

void FreeResources(void)
{
	XSETUP_RES_TestsFree();

	Rec_RES_TestsFree();

	XCAT_RES_TestsFree();

	RB_RES_TestsFree();

	XUD_RES_TestsFree();

	XDEV_RES_TestsFree();

	XTVFS_RES_TestsFree();

	TEST_RESOURCE_Free();
}

void PrepareStubs(void)
{
	CTLG_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	EVENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	RCM_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	X37_CTLG_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	X37_XDEVMAN_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	RB_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	XCLIENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	XDEVMAN_XTV_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	RECORD_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	XINIT_INT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	XTVFSAPI_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	XUTIL_DISK_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);

	XI64API_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);

	X37_XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_TEST_RESOURCE);
}

void XPSCHED_AddTests(void)
{
	XULONG nFlags = 0;

	/* XQuota tests */
	nFlags = XPSCHED_XQUOTA_COMMON_TESTS|XPSCHED_XQUOTA_SIZE_CONFIG_TESTS;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	nFlags |= XPSCHED_XQUOTA_EXPANSION_DISK_TESTS;
#endif

#ifdef XTVSER_FEATURE_PDL
	nFlags |= XPSCHED_XQUOTA_EXPANSION_DISK_TESTS;
#endif

	XPSCHED_AddXQuotaSuite(nFlags, XTRUE);
}


int main(void)
{
	CU_ErrorCode err;
	int noOfTestFail = 0;

	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		printf("XPschedTest : CU_initialize_registry failed \n");
		return -1;
	}

	XDEBUG_Init();

	XDEBUG_Start();

	InitializeResources();

	PrepareStubs();
		
	XPSCHED_AddTests();

	XINIT_XTV_Init();

	XINIT_XTV_Run();

	CU_set_output_filename("XPSched"); //ConfigureOutput(); 
	CU_list_tests_to_file();

	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d XPSCHED TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	XINIT_XTV_Term();

	FreeResources();

	getch();
	return noOfTestFail;
}
