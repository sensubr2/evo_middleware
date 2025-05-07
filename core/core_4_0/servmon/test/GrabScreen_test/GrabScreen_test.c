/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :PMT CACHE CUNIT
*  Task/Module Name    :PMT CACHING CUNIT test harness Function Implementation
*  File Name           :pmt_cache_test.c
*  Author              :Ashokkumar Selvaraj
*  Originated          :28/07/2011
*
*  Description         :This file contains PMT Caching Cunit task related functions
*                       and registering for Cunit.
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdievent.h"

/* CEB-L includes. */
#include "cebl_api.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "core_cfg.h"
#include "appevent.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "tngtable.h"
#include "rtc.h"
#include "si_nq.h"

/* C-Unit Includes */
#include "Basic.h"
#include "Automated.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"

#ifdef ENABLE_RCE_SUPPORT


#define SCREEN_BUFFER_SIZE               (4 * 1024)

static XMW_PARAM_BASIC_INFO basic_info = {XMW_SCREENSHOT_ENCODING_TYPE_BMP, {40, 40}};
static XMW_SCREENSHOT_PARAM screenshot_params = {XMW_PARAM_TYPE_BASIC_INFO, {&basic_info}};
static XUCHAR screen_buffer[SCREEN_BUFFER_SIZE] = {0};
static XULONG buffer_len = SCREEN_BUFFER_SIZE;
static CEBL_API_STATUS ceb_api_status = CEBL_API_STATUS_OK;

static int GrabScreen_CUNIT_Init_Suite(void);
static int GrabScreen_CUNIT_Clean_Suite(void);

/****************************************************************************
 *
 *  Function Name : GrabScreen_CUNIT_Init_Suite
 *  Description   : Initialization function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/
static int GrabScreen_CUNIT_Init_Suite( void )
{
    return 0;
}

/****************************************************************************
 *
 *  Function Name : GrabScreen_CUNIT_Clean_Suite
 *  Description   : Cleanup function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/
static int GrabScreen_CUNIT_Clean_Suite( void )
{
    return 0;
}

/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_NULL_ScreenShot_Param
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_NULL_ScreenShot_Param(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, NULL, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_PARAM_ERROR);
}

/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_Incorrect_NumOfParams
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_Incorrect_NumOfParams(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &screenshot_params, 0, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_PARAM_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_SetCurrentScanType
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_NULL_ScreenBuffer(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &screenshot_params, 1, NULL, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_PARAM_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_NULL_ScreenBufferLen
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_NULL_ScreenBufferLen(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &screenshot_params, 1, screen_buffer, NULL);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_PARAM_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_0_ScreenBufferLen
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_0_ScreenBufferLen(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;
    XULONG temp_buffer_len = 0;

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &screenshot_params, 1, screen_buffer, &temp_buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_PARAM_ERROR);
    CU_ASSERT_EQUAL(temp_buffer_len, 0);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_NULL_BasicInfo
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_NULL_BasicInfo(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;
    XMW_PARAM_BASIC_INFO temp_basic_info = {XMW_SCREENSHOT_ENCODING_TYPE_BMP, {40, 40}};
    XMW_SCREENSHOT_PARAM temp_screenshot_params = {XMW_PARAM_TYPE_BASIC_INFO, {NULL}};

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &temp_screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_Invalid_EncodingType
 *  Description   :
 *
 *  Arguments In  : None.
 *
 *  Modifies      :
 *
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_Invalid_EncodingType(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;
    XMW_PARAM_BASIC_INFO temp_basic_info = {XMW_SCREENSHOT_ENCODING_TYPE_UNDEF, {40, 40}};
    XMW_SCREENSHOT_PARAM temp_screenshot_params = {XMW_PARAM_TYPE_BASIC_INFO, {&temp_basic_info}};

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &temp_screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_Invalid_Resolution
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_Invalid_Resolution(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;
    XMW_PARAM_BASIC_INFO temp_basic_info = {XMW_SCREENSHOT_ENCODING_TYPE_BMP, {0, 0}};
    XMW_SCREENSHOT_PARAM temp_screenshot_params = {XMW_PARAM_TYPE_BASIC_INFO, {&temp_basic_info}};

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &temp_screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_InvalidParam_Invalid_ParamType
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_Invalid_ParamType(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;
    XMW_PARAM_BASIC_INFO temp_basic_info = {XMW_SCREENSHOT_ENCODING_TYPE_BMP, {40, 40}};
    XMW_SCREENSHOT_PARAM temp_screenshot_params = {XMW_PARAM_TYPE_UNDEF, {&temp_basic_info}};

    xconn = XCGetDecXconnection();

    xstatus = XMW_CONN_GrabScreen(xconn, &temp_screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_APIFail
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_APIFail(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;

    xconn = XCGetDecXconnection();

    ceb_api_status = CEBL_API_STATUS_ERROR;
    xstatus = XMW_CONN_GrabScreen(xconn, &screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_ERROR);
}


/****************************************************************************
 *
 *  Function Name : CUNIT_GrabScreen_APIPass
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUNIT_GrabScreen_APIPass(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = 0;

    xconn = XCGetDecXconnection();

    ceb_api_status = CEBL_API_STATUS_OK;
    xstatus = XMW_CONN_GrabScreen(xconn, &screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_OK);
}

/****************************************************************************
 *  Function Name : CUNIT_GrabScreen_InvalidParam_XCONN
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUNIT_GrabScreen_InvalidParam_XCONN(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION invalid_xconn = (XCONNECTION)(-1);

    xstatus = XMW_CONN_GrabScreen(invalid_xconn, &screenshot_params, 1, screen_buffer, &buffer_len);

    CU_ASSERT_EQUAL(xstatus, XSTATUS_PARAM_ERROR);
}

/****************************************************************************
 *
 *  Function Name : CUNIT_TestSuite_GrabScreen
 *  Description   : To Validate PMT cache slot allocation to store the PMT section.
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void CUNIT_TestSuite_GrabScreen(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "GrabScreen_CUNIT_Init_Suite", GrabScreen_CUNIT_Init_Suite, GrabScreen_CUNIT_Clean_Suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test GrabScreen_CUNIT_Init_Suite Register started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_XCONN", CUNIT_GrabScreen_InvalidParam_XCONN);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test0:CUNIT_GrabScreen_InvalidParam_XCONN"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_NULL_ScreenShot_Param", CUNIT_GrabScreen_InvalidParam_NULL_ScreenShot_Param);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test1:CUNIT_GrabScreen_InvalidParam_NULL_ScreenShot_Param"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_Incorrect_NumOfParams", CUNIT_GrabScreen_InvalidParam_Incorrect_NumOfParams);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test2:CUNIT_GrabScreen_InvalidParam_Incorrect_NumOfParams"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_NULL_ScreenBuffer", CUNIT_GrabScreen_InvalidParam_NULL_ScreenBuffer);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test3:CUNIT_GrabScreen_InvalidParam_NULL_ScreenBuffer"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_NULL_ScreenBufferLen", CUNIT_GrabScreen_InvalidParam_NULL_ScreenBufferLen);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test4:CUNIT_GrabScreen_InvalidParam_NULL_ScreenBufferLen"));
    }


    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_0_ScreenBufferLen", CUNIT_GrabScreen_InvalidParam_0_ScreenBufferLen);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test5:CUNIT_GrabScreen_InvalidParam_0_ScreenBufferLen"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_NULL_BasicInfo", CUNIT_GrabScreen_InvalidParam_NULL_BasicInfo);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test6:CUNIT_GrabScreen_InvalidParam_NULL_BasicInfo"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_Invalid_EncodingType", CUNIT_GrabScreen_InvalidParam_Invalid_EncodingType);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test7:CUNIT_GrabScreen_InvalidParam_Invalid_EncodingType"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_Invalid_Resolution", CUNIT_GrabScreen_InvalidParam_Invalid_Resolution);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test8:CUNIT_GrabScreen_InvalidParam_Invalid_Resolution"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_InvalidParam_Invalid_ParamType", CUNIT_GrabScreen_InvalidParam_Invalid_ParamType);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test9:CUNIT_GrabScreen_InvalidParam_Invalid_ParamType"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_APIFail", CUNIT_GrabScreen_APIFail);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test10:CUNIT_GrabScreen_APIFail"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUNIT_GrabScreen_APIPass", CUNIT_GrabScreen_APIPass);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test11:CUNIT_GrabScreen_APIPass"));
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_TestSuite_GrabScreen", "Test Suite:CUNIT_TestSuite_GrabScreen Register Completed suite_handle[0x%X]", suite_handle));
}

/****************************************************************************
 *
 *  Function Name : CUNIT_Test_Cache_SlotAllocationAndSearching
 *  Description   : To Initialize C-unit and configure run mode & output type.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/

void CUNIT_Test_GrabScreen(void)
{
    CU_ErrorCode error = CUE_SUCCESS;

    /*for console mode*/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_GrabScreen", "CUNIT Test case started>>>>>>>>>>>>>>>>>>"));
    if (CUE_SUCCESS != CU_initialize_registry() )
    {
        error = CU_get_error();
    }
    CUNIT_TestSuite_GrabScreen();

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else /* CUNIT_USE_BASIC */
    CU_set_output_filename("/NDS/bin/GrabScreen");
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
    CU_cleanup_registry();

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_GrabScreen", "CUNIT Test case Stopped<<<<<<<<<<<<<<<<<<"));

#endif /* CUNIT_USE_BASIC */
#else
    /*for basic mode*/
    CU_initialize_registry();
    CU_basic_set_mode( CU_BRM_VERBOSE );
    CUNIT_TestSuite_GrabScreen();
    Cunit_Testsuite_Level2_scan();
    CU_basic_run_tests();
}

CEBL_API_STATUS CEBL_API_GetSnapshot (_in_ CEBL_MEDIA_CONNECTION connection_handle ,
                                     _in_ CEBL_IN_PARAM *in_param ,
                                     _in_ uint8_t num_params ,
                                     _out_ uint8_t *image_buffer,
                                     _in_out_ uint32_t *p_buffer_size)
{
    return ceb_api_status;
}

#endif /*CORE_DVBT2_SUPPORT*/

