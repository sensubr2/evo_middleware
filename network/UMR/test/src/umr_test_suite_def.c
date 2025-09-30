/*****************************************************************************
 *	File name : ssm_upnp_cmc_test_suite_def.c
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* C-Unit */
#include "CUnit.h"

#include "ssm_upnp.h"

/* UMR test */
#include "umr_test_internal.h"


/*---------------------------------------------------------------------------------
 * CUNIT_UMR_Suite1 for different API's
  *--------------------------------------------------------------------------------*/
CU_ErrorCode CUNIT_UMR_Suite1(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	uint8_t	        cunit_suite_no[10];

	TEST_DBG_FN_ENTRY();
    /* *****************************  NOTE  **********************************/
    /* Use OSQEasyPostTemp() only for UNIT TESTING purpose in
     *    UMRAVT_PostEventtoEngine(); instead of OSQEasyPost(). */
    /*  Make necessary changes to avoid ssm upnp compilation.   */
    /* *****************************  NOTE  **********************************/

	CU_TestInfo test_client[] = {
        { "[UMR_Test_Suite1]  :: UMR_TEST_FRAMEWORK_Init",                              UMR_TEST_FRAMEWORK_Init},
        { "[UMR_Test_Suite2]  :: UMR_Test_Suite_Action_AVT_Valid_ActionName",           AVT_testcase1},
        { "[UMR_Test_Suite3]  :: UMR_Test_Suite_Action_AVT_Invalid_ActionName",         AVT_testcase2},
        { "[UMR_Test_Suite4]  :: AVT_test_GetCurrTranspActions",                        AVT_test_GetCurrTranspActions},
        { "[UMR_Test_Suite5]  :: AVT_test_GetTransportSettings",                        AVT_test_GetTransportSettings},
        { "[UMR_Test_Suite6]  :: AVT_test_GetDeviceCapabilities",                       AVT_test_GetDeviceCapabilities},
        { "[UMR_Test_Suite7]  :: AVT_test_GetPositionInfo",                             AVT_test_GetPositionInfo},
        { "[UMR_Test_Suite8]  :: AVT_test_GetMediaInfo_Ext",                            AVT_test_GetMediaInfo_Ext},
        { "[UMR_Test_Suite9]  :: AVT_test_GetMediaInfo",                                AVT_test_GetMediaInfo},
        { "[UMR_Test_Suite10]  :: AVT_Test_GetTransportInfo",                           AVT_Test_GetTransportInfo},
        { "[UMR_Test_Suite11]  :: AVT_test_SetAVTransportURI_Live",                      AVT_test_SetAVTransportURI_Live},
        { "[UMR_Test_Suite12]  :: AVT_test_Pause",                                       AVT_test_Pause},
        { "[UMR_Test_Suite13]  :: AVT_test_Play",                                        AVT_test_Play},
        { "[UMR_Test_Suite14]  :: AVT_test_Seek",                                        AVT_test_Seek},
        { "[UMR_Test_Suite15]  :: UMR_Test_Suite_Action_Stop",                           AVT_test_Stop},
        { "[UMR_Test_Suite16]  :: UMR_Test_Parse_Start_Play_Desc_Live",                  UMR_Test_Parse_Start_Play_Desc_Live},
        { "[UMR_Test_Suite17]  :: UMR_Test_Parse_Play_Speed_Desc_RB",                    UMR_Test_Parse_Play_Speed_Desc_RB},
        { "[UMR_Test_Suite18]  :: UMR_Test_Parse_Play_Jump_Desc_RB",                     UMR_Test_Parse_Play_Jump_Desc_RB},
        { "[UMR_Test_Suite19]  :: UMR_Test_Parse_Play_Stop_Desc_RB",                     UMR_Test_Parse_Play_Stop_Desc_RB},
        { "[UMR_Test_Suite20]  :: AVT_test_SetAVTransportURI_Record",                    AVT_test_SetAVTransportURI_Record},
        { "[UMR_Test_Suite21]  :: UMR_Test_Parse_Play_Speed_Desc_Record",                UMR_Test_Parse_Play_Speed_Desc_Record},
        { "[UMR_Test_Suite22]  :: UMR_Test_Parse_Play_Jump_Desc_Record",                 UMR_Test_Parse_Play_Jump_Desc_Record},
        { "[UMR_Test_Suite23]  :: UMR_Test_Parse_Play_Stop_Desc_Record",                 UMR_Test_Parse_Play_Stop_Desc_Record},
        { "[UMR_Test_Suite24]  :: UMR_Test_ControlAllServices",                           UMR_Test_ControlAllServices},
        { "[UMR_Test_Suite25]  :: UMR_Test_ControlRCSService",                            UMR_Test_ControlRCSService},
        { "[UMR_Test_Suite26]  :: UMR_Test_ControlAVTService",                            UMR_Test_ControlAVTService},
        { "[UMR_Test_Suite27]  :: UMR_Test_ControlCMService",                             UMR_Test_ControlCMService},
        { "[UMR_Test_Suite28]  :: UMR_Test_DisableRCSServiceTwice",                       UMR_Test_DisableRCSServiceTwice},
        { "[UMR_Test_Suite29]  :: UMR_Test_DisableAVTServiceTwice",                       UMR_Test_DisableAVTServiceTwice},
        { "[UMR_Test_Suite30]  :: UMR_Test_DisableCMServiceTwice",                        UMR_Test_DisableCMServiceTwice},
        { "[UMR_Test_Suite31]  :: UMR_Test_ControlOnlyAVTService",                        UMR_Test_ControlOnlyAVTService},
        { "[UMR_Test_Suite32]  :: UMR_Test_DisableAVTCMServices",                         UMR_Test_DisableAVTCMServices},
        { "[UMR_Test_Suite33]  :: UMR_Test_EnableAVTCMServices",                          UMR_Test_EnableAVTCMServices},
        { "[UMR_Test_Suite34]  :: UMR_Test_Suite_Action_GetProtocolInfo",                 UMR_Test_Suite_Action_GetProtocolInfo},
        { "[UMR_Test_Suite35]  :: UMR_Test_Suite_Action_GetCurrentConnectionIDs",         UMR_Test_Suite_Action_GetCurrentConnectionIDs},
        { "[UMR_Test_Suite36]  :: UMR_Test_Suite_Action_GetCurrentConnectionInfo",        UMR_Test_Suite_Action_GetCurrentConnectionInfo},
        { "[UMR_Test_Suite37]  :: UMR_Test_Suite_Action_CM_Invalid_ActionName",           UMR_Test_Suite_Action_CM_Invalid_ActionName},
        { CU_TEST_INFO_NULL }
    };

    CU_SuiteInfo suite1[] = {
                { "[S1]: CUNIT_UMR_Suite1", NULL, NULL, test_client },
                { CU_SUITE_INFO_NULL }
            };
    printf("Inside CUNIT_UMR_Suite1\n");

    error_code = CU_register_suites(suite1);
    CUNIT_UMR_SUITE_REGISTER(cunit_suite_no, suite_num);
    UMR_Set_Result_Format(cunit_suite_no);

    TEST_DBG_INFO(("error_code:[%d]", error_code));
    TEST_DBG_FN_EXIT();

    return (error_code);
}


