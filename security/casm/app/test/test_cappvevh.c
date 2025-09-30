/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CASM
*  Task/Module Name    :  unit test.
*  File Name           :  test_cappvevh.c
*  Author              :  Anil Chatty
*  Originated          :  23 Feb 2015
*
*  Description         :  cunit for cappvevh.c
*			           :
*
******************************************************************************
*/

#include "CUnit.h"
#include "Automated.h"

#include <string.h>
#include "type.h"
#include "_n3t008.h"
#include "n3t009.h"

#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

#include "coredbg.h"
#include "ca_core.h"
#include "caerr.h"
#include "cautil.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_api.h"
#include "vg_session.h"
#endif /*VG_SESSION_SUPPORT*/
#include "casm_ev.h"
#include "cappv.h"
#include "cappvevh.h"

int Cunit_Cappvevh_init_suite( void );
int Cunit_Cappvevh_clean_suite( void );
void Test_Cappvevh( void );

static void CUT_Cappvevh_CaPpvHandlePurchaseOptionData_FED(void);

extern UBYTE fed_test_caseValue;

/**
* compilation command :
*gcc -m32 -Os -fno-strict-aliasing -Wall -fno-builtin -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith  -I/vobs/MHC_BUILD/MHC_BuildTree -I/vobs/MHC_BUILD/MHC_BuildTree/components/api_4_0/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/hdi4/INC -I/vobs/MHC_BUILD/MHC_BuildTree/components/casm/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/casm/inc/../internal/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include -I/vobs/MHC_BUILD/MHC_BuildTree/components/ucos_wrap/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/xtv/xtvser/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/xtv/include -I/vobs/MHC_BUILD/MHC_BuildTree/components/interactiveheaders -I/vobs/MHC_BUILD/MHC_BuildTree/components/verifier/include -I/vobs/MHC_BUILD/MHC_BuildTree/components/verifier_glue/inc -I/vobs/MHC_BUILD/MHC_BuildTree/../../MOROS/BLD_PACE_BCM_MIPS4K_LNUX_OI_01/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_22/nds/inc -I/vobs/MHC_BUILD/MHC_BuildTree/../../MOROS/BLD_PACE_BCM_MIPS4K_LNUX_OI_01/platform_cfg/linux/inc -I/vobs/MHC_BUILD/MHC_BuildTree/../../MOROS/BLD_PACE_BCM_MIPS4K_LNUX_OI_01/platform_cfg/linux/inc/nds -I../code -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/cunit/code -include /vobs/MHC_BUILD/MHC_BuildTree/../../MOROS/BLD_PACE_BCM_MIPS4K_LNUX_OI_01/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_22/nds/inc/clocks.h  ../code/cappvevh.c ../code/cautil.c test_cappvevh.c stubs_cappvevh.c -L. -lcunit -o test
*
* to run : ./test
*/
int main()
{
  Test_Cappvevh();

  return 0;
}

void Test_Cappvevh( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

    /*for console mode*/
	CU_initialize_registry();

    suite_handle = CU_add_suite( "FuncParamValidation", Cunit_Cappvevh_init_suite, Cunit_Cappvevh_clean_suite);

    /*ParamValid_DownloadManager_Clean*/
    test_handle  = CU_add_test(suite_handle, "ParamValid_Cappvevh_CaPpvHandlePurchaseOptionData_FED", CUT_Cappvevh_CaPpvHandlePurchaseOptionData_FED);

	CU_set_output_filename("casm_cappvevh_testReport");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static void CUT_Cappvevh_CaPpvHandlePurchaseOptionData_FED(void)
{
  ULONG payload_len = 0,short_payload_len = 0;
  UBYTE payload_ptr[43] = {0x23,1,1,0x14,21,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  							0x39,0xF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x2,0,0x2};

  UBYTE short_payload_ptr[40] = {0x23,1,1,0x14,21,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  							0x39,0xC,0x7,0xdf,0x0,0x1,0x0,0x13,0x0,0x17,0x0,0x3b,0x0,0x3a};
  UBYTE validDate[12] = {0x7,0xdf,0x0,0x1,0x0,0x13,0x0,0x17,0x0,0x3b,0x0,0x3a};
  UBYTE in_validDate[12] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};

  GCA_STATUS status;

  payload_len = 43;
  short_payload_len = 40;

/*unlimited validity*/
  fed_test_caseValue = 1;

  status = CaPpvHandlePurchaseOptionData(payload_len,payload_ptr);

  CU_ASSERT_EQUAL(status,GCA_OK);

  /*Limited validity*/
  fed_test_caseValue = 2;
  (void)memcpy(&payload_ptr[28], &validDate[0], FED_DATE_LENGTH);
  payload_ptr[42] = 0;
  status = CaPpvHandlePurchaseOptionData(payload_len,payload_ptr);
  
  CU_ASSERT_EQUAL(status,GCA_OK);

/*limited validity date with info byte 2 set*/
  fed_test_caseValue = 4;
  (void)memcpy(&payload_ptr[28], &validDate[0], FED_DATE_LENGTH);
  payload_ptr[42] = FED_UNLIMITED_VALIDITY;
  status = CaPpvHandlePurchaseOptionData(payload_len,payload_ptr);

  CU_ASSERT_EQUAL(status,GCA_OK);

/*Limited validity with 12 bytes FED desc length*/
  fed_test_caseValue = 2;
  (void)memcpy(&short_payload_ptr[28], &validDate[0], FED_DATE_LENGTH);
  status = CaPpvHandlePurchaseOptionData(short_payload_len,short_payload_ptr);

  CU_ASSERT_EQUAL(status,GCA_OK);

/*unlimited validity with 12 bytes FED desc length*/
  fed_test_caseValue = 5;
  (void)memcpy(&short_payload_ptr[28], &in_validDate[0], FED_DATE_LENGTH);
  status = CaPpvHandlePurchaseOptionData(short_payload_len,short_payload_ptr);

  CU_ASSERT_EQUAL(status,GCA_OK);

/*failure : invalid data for unlimited validity*/
  fed_test_caseValue = 3;
  (void)memcpy(&payload_ptr[28], &in_validDate[0], FED_DATE_LENGTH);
  payload_ptr[42] = 0;//invalid byte 2 info
  status = CaPpvHandlePurchaseOptionData(payload_len,payload_ptr);

  CU_ASSERT_EQUAL(status,GCA_OK);


}

int Cunit_Cappvevh_init_suite( void )
{
	return 0;
}

int Cunit_Cappvevh_clean_suite( void )
{
	return 0;
}

