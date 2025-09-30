/*
*    Copyright (c) NDS Limited 2010
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*/

#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <semaphore.h>
#include <time.h>
#include "diag_log.h"
#include "time.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include <nds/xnet.h>

#include "CUnit.h"
#include "Automated.h"
#include "cmdc_api.h"
#include "Basic.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

#include "cmdc.h"
#include "cmdc_test.h"
#include "cmdc_test_init_term.h"
#include "cmdc_test_register_unregister.h"
#include "cmdc_test_set_server_localization.h"
#include "cmdc_test_popularSearch.h"
#include "cmdc_test_contentDetail.h"
#include "cmdc_test_cancelRequest.h"
#include "cmdc_test_classificationHierarchy.h"
#include "cmdc_test_contentList.h"
#include "cmdc_test_contentRecommendation.h"
#include "cmdc_test_promotion.h"
#include "cmdc_test_product.h"
#include "cmdc_test_content_Bookmark.h"
#include "cmdc_test_set_unset_monitor.h"
#include "cmdc_api_pb.h"


#define CMDC_TEST_PROCESS_NAME          "SCD_Process"
#define TEST_CMDC_CONFIG_FILENAME       "test_cmdc.cfg"
#define CMDC_SERVER_SECTION_NAME        "CMDC_SERVER"
#define CMDC_SERVER_NAME_LEN            100
#define SEM_TIMEOUT                     105

DIAG_LOG_uiSegmentId_t      g_cmdc_diag_test_id;
CMDC_API_Request_Handle     g_request_handle;
sem_t                       sync_semaphore;

uint8_t     cmdc_server_loc[256] = "";
struct timeval gTimeEnd;
struct timeval gTimeInit;

int cmdc_init_suite(void);
int cmdc_clean_suite(void);
static SYSTEM_STATUS test_cmdc_GetCmdcServer(void);
static void test_cmdcGetVersionString(void);
static void CMDC_CU_display_run_summary(void);
void test_cmdc_create_channel_locator(uint32_t onId, uint32_t tsId, uint32_t sId, SYSTEMLOCATOR_Handle *channelLocator);

extern void cmdc_v2_test_main(CU_pSuite pSuite);
extern void cmdc_hep_test_main(CU_pSuite pSuite);

void test_init_all(CMDC_ClientRegister_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                   char *stbIdStr, char *householdIdStr)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint8_t       component_name[] = "TestApp";
    uint8_t       lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };

    CMDC_TEST_DECLARE_FUNC(("test_init_all"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
    CMDC_API_SetAvailability(CMDC_API_AVAILABLE);

    lStatus = Set_ClientIdInfo((uint8_t *)stbIdStr, (uint8_t *)householdIdStr);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set_ClientIdInfo success"));

    lStatus = CMDC_RegisterClientComponent(component_name, clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    if(default_lang != NULL)
    {
        if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("SYSTEMSTRING_Init failed"));
        }

        if(SYSTEMLANG_MapIso639(lang_buf, default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
        }
    }

    test_cmdc_sem_init();

    CMDC_TEST_FUNC_EXIT (0);
}

void test_destroy_all(CMDC_ClientRegister_Handle clientHandle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("test_destroy_all"));

    sleep(1);

    lStatus =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}

/* The suite initialization function.
 * Returns zero on success, non-zero otherwise.
 */
int cmdc_init_suite (void)
{
    int retVal = 0;

    return retVal;
}

/* The suite cleanup function.
 * Returns zero on success, non-zero otherwise.
 */
int cmdc_clean_suite (void)
{
    int retVal = 0;

    return retVal;
}

void test_cmdc_sem_init(void)
{
    int status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_sem_init"));

    status = sem_init(&sync_semaphore, 0, 0);
    CU_ASSERT_EQUAL(status, 0);
    CMDC_TEST_DEBUG(("test_cmdc_sem_init success"));

    CMDC_TEST_FUNC_EXIT(0);
}

void test_cmdc_sem_destroy(void)
{
    int status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_sem_destroy"));

    status = sem_destroy(&sync_semaphore);
    CU_ASSERT_EQUAL(status, 0);
    CMDC_TEST_DEBUG(("test_cmdc_sem_destroy success"));

    CMDC_TEST_FUNC_EXIT(0);
}

void test_cmdc_sem_lock(int expectedStatus)
{
    int                 status;
    struct timespec     timeout;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_sem_lock"));

    status = clock_gettime(CLOCK_REALTIME, &timeout);
    CU_ASSERT_EQUAL(status, 0);

    timeout.tv_sec += SEM_TIMEOUT;
    status = sem_timedwait(&sync_semaphore, &timeout);
    sleep(1);
    CU_ASSERT_EQUAL(status, expectedStatus);
    CMDC_TEST_DEBUG(("test_cmdc_sem_lock success"));

    CMDC_TEST_FUNC_EXIT(0);
}

void test_cmdc_sem_unlock(void)
{
    int status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_sem_unlock"));

    status = sem_post(&sync_semaphore);
    CU_ASSERT_EQUAL(status, 0);
    CMDC_TEST_DEBUG(("test_cmdc_sem_unlock success"));

    CMDC_TEST_FUNC_EXIT(0);
}

void cmdc_server_set(uint32_t isNull)
{
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang;
    SYSTEM_STATUS           status;

    CMDC_TEST_DECLARE_FUNC("cmdc_server_set");

    if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong(cmdc_server_loc, strlen((char *)cmdc_server_loc) + isNull, SYSTEMSTRING_ENCODING_UTF8, default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cannot Create System String"));
    }

    status = CMDC_API_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetServerLocation success"));

    CMDC_TEST_FUNC_EXIT(0);
}

void cmdc_server_details_set(uint32_t isNull)
{
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang;
    SYSTEM_STATUS           status;

    CMDC_TEST_DECLARE_FUNC("cmdc_server_set");

    if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong(cmdc_server_loc, strlen((char *)cmdc_server_loc) + isNull, SYSTEMSTRING_ENCODING_UTF8, default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));
    }

    status = CMDC_API_SetServerDetails(handle,15U,2U);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetServerLocation success"));

    CMDC_TEST_FUNC_EXIT(0);
}


SYSTEM_STATUS Set_ClientIdInfo(uint8_t *stbIdStr, uint8_t *householdIdStr)
{
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    SYSTEMLANG_ISO639       default_lang;
    SYSTEMSTRING_Handle     stb_id;
    SYSTEMSTRING_Handle     household_id;

    CMDC_TEST_DECLARE_FUNC("Set_ClientIdInfo");

    if(SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong(stbIdStr, (uint16_t)strlen((char *)stbIdStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &stb_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    if (SYSTEMSTRING_CreateLong(householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &household_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_API_SetClientInfo(stb_id, household_id);

    SYSTEMSTRING_Destroy(stb_id);
    SYSTEMSTRING_Destroy(household_id);

    CMDC_TEST_FUNC_EXIT(lStatus);
    return lStatus;
}


void Set_LocalizationInfo()
{
    CMDC_API_Localization_Info_t localization_info;

    CMDC_TEST_DECLARE_FUNC("Set_LocalizationInfo");

    localization_info.city = 100U;
    localization_info.country = 200U;
    localization_info.province = 210U;
    localization_info.network_id = 400U;
    localization_info.catalogue_id = CMDC_API_CATALOG_ID_UNDEFINED;

    CMDC_API_SetLocalizationInformation((const CMDC_API_Localization_Info_t *)&localization_info);

    CMDC_TEST_FUNC_EXIT(0);
}


static SYSTEM_STATUS test_cmdc_GetCmdcServer(void)
{
    SYSTEMCONFIG_HANDLE configHandle;
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint8_t cmdcServerName[CMDC_SERVER_NAME_LEN];
    uint32_t cmdcServerNameLen = CMDC_SERVER_NAME_LEN;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_GetCmdcServer");

    if (SYSTEMCONFIG_OpenFile(TEST_CMDC_CONFIG_FILENAME, &configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cannot open config file"));
    }
    else if (SYSTEMCONFIG_GetStringValue(configHandle, CMDC_SERVER_SECTION_NAME,
            "SERVER_NAME", &cmdcServerNameLen, (char *)cmdcServerName) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cannot read CMDC server name"));
    }
    else if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cannot close config file"));
    }
    else
    {
        strcpy((char *)cmdc_server_loc, (char *)cmdcServerName);
        CMDC_TEST_DEBUG(("CMDC server info successfully got: server = %s", cmdc_server_loc));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_TEST_FUNC_EXIT(0);
    return status;
}

static void test_cmdcGetVersionString(void)
{
    SYSTEM_STATUS   status;
    char            cmdcVersionString[256] = "";

    CMDC_TEST_DECLARE_FUNC(("test_cmdcGetVersionString"));

    status = CMDC_GetVersionString(cmdcVersionString);
    CMDC_TEST_DEBUG(("CMDC_GetVersionString success"));

    CMDC_TEST_FUNC_EXIT(0);
}

void test_cmdcGetVersionString_cunit(void)
{
    test_cmdcGetVersionString();
}

int main(int argc, char *argv[])
{
    char path[100];
    CU_pSuite pSuite = NULL;
    SYSTEM_STATUS status;
    int retVal = 0;

    status = SYSTEMUTIL_THR_Init();
    if (status != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_TEST_PRINT(("Cannot initialize SYSTEMUTIL"));
        retVal = -1;
    }

    status = SYSTEMUTIL_THR_SetProcessName(CMDC_TEST_PROCESS_NAME, strlen(CMDC_TEST_PROCESS_NAME));
    if ((status != SYSTEMUTIL_STATUS_OK) && (status != SYSTEMUTIL_STATUS_ALREADY_DONE))
    {
        CMDC_TEST_PRINT(("Cannot set process name with SYSTEMUTIL"));
        retVal = -1;
    }

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_TEST_PRINT(("DIAG_LOG_Init failed"));
        retVal = -1;
    }

    if (DIAG_LOG_RegisterTraceSegment("CMDC_TEST", (uint32_t)strlen((const char *)"CMDC_TEST"), NULL, &g_cmdc_diag_test_id) != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_TEST_PRINT(("DIAG_LOG_RegisterTraceSegment failed"));
        retVal = -1;
    }

    test_cmdc_GetCmdcServer();

    /* initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry ())
    {
        return CU_get_error();
    }

    (void)gettimeofday(&gTimeInit, NULL);
    /* add cmdc suite to the registry */


#if defined (HEADEND_METADATA_CMDC)  || defined (HEADEND_METADATA_CMDC_LEGACY)
    pSuite = CU_add_suite("1.CMDC INIT AND TERM TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "1.1 INIT AND THEN TERM ", test_cmdc_init_term_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "1.2 INIT TWICE", test_cmdc_init_twice_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "1.3 TERM WITHOUT INIT", test_cmdc_term_noInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "1.4 INIT AND TERM TWICE",test_cmdc_init_termTwice_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "1.5 MULTIPLE INIT AND TERM",test_cmdc_multiple_init_term_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("2.CMDC REGISTER AND UNREGISTER TESTCASES - SINGLE CONTEXT", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.1 REGISTER WITH NULL CLIENT HANDLE", test_cmdc_reg_nullClientHdl_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.2 REGISTER BEFORE INIT ", test_cmdc_reg_before_init_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.3 REGISTER AND THEN UNREGISTER", test_cmdc_reg_unreg_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.4 REGISTER TWICE", test_cmdc_reg_twice_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.5 UNREGISTER BEFORE INIT ", test_cmdc_unreg_noInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.6 UNREGISTER WITHOUT REGISTER", test_cmdc_unreg_noreg_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.7 UNREGISTER AFTER TERM", test_cmdc_unreg_after_term_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.8 REGISTER AND UNREGISTER TWICE", test_cmdc_reg_unregTwice_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "2.9 MULTIPLE REGISTER AND UNREGISTER", test_cmdc_multiple_reg_unreg_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("3.CMDC REGISTER AND UNREGISTER TESTCASES - MULTI CONTEXT", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.1 REGISTER AND THEN UNREGISTER - MULTI CONTEXT", test_cmdc_reg_unreg_multi_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.2 REGISTER TWICE - MULTI CONTEXT", test_cmdc_reg_twice_multi_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.3 UNREGISTER WITHOUT REGISTER- MULTI CONTEXT", test_cmdc_unreg_noreg_multi_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.4 REGISTER AND UNREGISTER TWICE- MULTI CONTEXT", test_cmdc_reg_unregTwice_multi_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.5 REGISTER BEFORE INIT - MULTI CONTEXT", test_cmdc_reg_before_init_multi_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.6 UNREGISTER AFTER TERM - MULTI CONTEXT", test_cmdc_unreg_after_term_multi_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "3.7 MULTIPLE REGISTER AND UNREGISTER - MULTI CONTEXT", test_cmdc_multiple_reg_multi_unreg_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    pSuite = CU_add_suite("4.CMDC SET SERVER LOCATION", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "4.1 SET SERVER LOCATION CALLED WITH INVALID PARAM", test_cmdc_set_server_location_invalidParam_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "4.2 SET SERVER LOCATION WITHOUT INITIALIZING CMDC", test_cmdc_set_server_location_noCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "4.3 SERVER LOCATION STRING IS NULL CHARACTER TERMINATED", test_cmdc_set_server_location_Null_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "4.4 SERVER LOCATION STRING IS NOT NULL CHARACTER TERMINATED", test_cmdc_set_server_location_noNull_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "4.5 SET SERVER LOCATION CALLED TWICE", test_cmdc_set_server_location_twice_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pSuite = CU_add_suite("5.CMDC SET LOCALIZATION INFO", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "5.1 SET LOCALIZATION INFO CALLED WITH NULL PARAM", test_cmdc_set_localization_nullParam_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "5.2 SET LOCALIZATION WITHOUT INITIALIZING CMDC", test_cmdc_set_localization_noCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "5.3 SUCCESSFUL EXECUTION OF SET LOCALIZATION INFO", test_cmdc_set_localization_success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pSuite = CU_add_suite("6.CMDC SET CLIENT INFO", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "6.1 SET CLIENT INFO CALLED WITH INVALID PARAM", test_cmdc_set_clientInfo_invalidParam_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "6.2 SET CLIENT WITHOUT INITIALIZING CMDC", test_cmdc_set_clientInfo_noCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "6.3 SUCCESSFUL EXECUTION OF SET CLIENT INFO", test_cmdc_set_clientInfo_success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("7. INITIALIZE REQUESTS TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.1 CALL INIT BEFORE CMDC INIT ", test_cmdc_initialize_before_CMDC_init))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.2 SEND INVALID RETRIEVAL TYPE ", test_cmdc_initialize_send_Invalid_retrievalType))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.3 SEND NULL REQUEST ", test_cmdc_initialize_send_null_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.4 INIT CLASSIFICATION DETAIL REQUEST ", test_cmdc_initialize_classificationDetail_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.5 INIT CLASSIFICATION HIERARCHY REQUEST ", test_cmdc_initialize_classificationHierarchy_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.6 INIT CLASSIFICATION SEARCH REQUEST ", test_cmdc_initialize_classificationSearch_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.7 INIT CONTENT DETAIL REQUEST ", test_cmdc_initialize_contentDetail_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.8 INIT CONTENT DELIVERY REQUEST ", test_cmdc_initialize_contentDelivery_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.9 INIT CONTENT GROUP MEMBER REQUEST  ", test_cmdc_initialize_contentGroupMember_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.10 INIT CONTENT LIST REQUEST ", test_cmdc_initialize_contentList_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.11 INIT CONTENT SEARCH REQUEST  ", test_cmdc_initialize_contentSearch_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.12 INIT CONTENT SUGGESTION REQUEST  ", test_cmdc_initialize_contentSuggestion_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.13 INIT CONTENT BOOKMARK REQUEST  ", test_cmdc_initialize_contentBookmark_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.14 INIT PRODUCT CONTENT LIST REQUEST  ", test_cmdc_initialize_productContentList_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.15 INIT POPULAR SEARCH REQUEST  ", test_cmdc_initialize_popularSearch_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.16 INIT RECOMMEND CONTENT BY PREF REQUEST  ", test_cmdc_initialize_recommendContentByPref_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.17 INIT RECOMMEND CONTENT BY CONTEXT REQUEST  ", test_cmdc_initialize_recommendContentByContext_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.18 INIT CONTENT RATING REQUEST ", test_cmdc_initialize_contentRating_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.19 INIT REDEEM COUPON REQUEST ", test_cmdc_initialize_redeemCoupon_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.20 INIT BUNDLE PROPOSAL REQUEST ", test_cmdc_initialize_bundleProposal_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.21 INIT GET MESSAGE REQUEST  ", test_cmdc_initialize_getMessage_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.22 INIT CLICK MESSAGE REQUEST ", test_cmdc_initialize_clickMessage_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.23 INIT PROMOTION MESSAGE REQUEST ", test_cmdc_initialize_promotionMessage_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.24 INIT PRODUCT DETAIL REQUEST", test_cmdc_initialize_productDetail_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.25 INIT CHANNEL PRODUCT LIST REQUEST", test_cmdc_initialize_channelProductList_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.26 INIT CONTENT PRODUCT LIST REQUEST", test_cmdc_initialize_contentProductList_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.27 INIT PURCHASE PRODUCT REQUEST", test_cmdc_initialize_purchaseProduct_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.28 INIT RESERVE PRODUCT REQUEST", test_cmdc_initialize_reserveProduct_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "7.29 INIT PURCHASED PRODUCT LIST REQUEST", test_cmdc_initialize_purchasedProductList_request))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pSuite = CU_add_suite("8. CMDC POPULAR SEARCH REQUEST RESPONSE TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "8.1 CMDC POPULAR SEARCH - NULL PARAMETER PASSED", test_PopularSearchReq_NullParameter_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "8.2 CMDC POPULAR SEARCH - CMDC NOT INITIALIZED", test_PopularSearchReq_NoCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "8.3 CMDC POPULAR SEARCH - CMDC SERVER NOT SET", test_PopularSearchReq_NoCmdcServerSet_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "8.4 CMDC POPULAR SEARCH - CLIENT NOT REGISTERED", test_PopularSearchReq_NoClientRegistration_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "8.5 CMDC POPULAR SEARCH - SINGLE REQUEST", test_PopularSearchReq_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("9. CMDC CANCEL REQUEST ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "9.1 CMDC CANCEL REQUEST - CMDC NOT INITIALIZED", test_cancelRequest_NoCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "9.2 CMDC CANCEL REQUEST - CMDC SERVER NOT SET", test_cancelRequest_NoCmdcServerSet_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "9.3 CMDC CANCEL REQUEST - CLIENT NOT REGISTERED", test_cancelRequest_NoClientRegistration_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "9.4 CMDC CANCEL REQUEST - SUCCESSFUL SCENARIO", test_cancelRequest_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("10. CMDC DETAILED CONTENT REQUEST RESPONSE TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.1 CMDC DETAILED CONTENT - NULL PARAMETER PASSED", test_contentDetailReq_NullParameter_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.2 CMDC DETAILED CONTENT - CMDC NOT INITIALIZED", test_contentDetailReq_NoCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.3 CMDC DETAILED CONTENT - CMDC SERVER NOT SET", test_contentDetailReq_NoCmdcServerSet_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.4 CMDC DETAILED CONTENT - CLIENT NOT REGISTERED", test_contentDetailReq_NoClientRegistration_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.5 CMDC DETAILED CONTENT - SINGLE REQUEST", test_contentDetailReq_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.6 CMDC DETAILED CONTENT DELAYED - SINGLE REQUEST", test_contentDetailDelayedReq_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "10.7 CMDC DETAILED CONTENT DELAEYD AND CANCELLED - SINGLE REQUEST", test_contentDetailDelayedReq_Cancelled_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("11. CMDC CLASSIFICATION HIERARCHY REQUEST RESPONSE TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "11.1 CMDC CLASSIFICATION HIERARCHY - NULL PARAMETER PASSED", test_classificationHierarchyReq_NullParameter_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "11.2 CMDC CLASSIFICATION HIERARCHY - CMDC NOT INITIALIZED", test_classificationHierarchyReq_NoCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "11.3 CMDC CLASSIFICATION HIERARCHY - CMDC SERVER NOT SET", test_classificationHierarchyReq_NoCmdcServerSet_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "11.4 CMDC CLASSIFICATION HIERARCHY - CLIENT NOT REGISTERED", test_classificationHierarchyReq_NoClientRegistration_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "11.5 CMDC CLASSIFICATION HIERARCHY - SINGLE REQUEST", test_classificationHierarchyReq_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "11.6 CMDC CLASSIFICATION HIERARCHY - TEST CACHE", test_classificationHierarchyReq_Cache_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("12. CMDC CONTENT LIST REQUEST RESPONSE TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    test_cmdc_add_test_suite_content_list(pSuite);


    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("13. CMDC PROMOTION REQUEST RESPONSE TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "13.1 CMDC PROMOTION - SINGLE REQUEST", test_promotionReq_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    pSuite = CU_add_suite("14. CMDC GET VERSION TESTCASE", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "14.1 CMDC GET VERSION", test_cmdcGetVersionString_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("15. CMDC CONTENT SEARCH TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }
    test_cmdc_add_test_suite_content_search(pSuite);


    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("16. CMDC CONTENT SUGGESTION TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_content_suggestion(pSuite);


    /* add Recommendation by pereference suite to the registry */
    pSuite = CU_add_suite ("17.RECOMMENTATION PREFERENCE TESTCASES - SINGLE CONTEXT", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_content_recommend_by_pref(pSuite);

    /* add Recommendation by context suite to the registry */
    pSuite = CU_add_suite ("18.RECOMMENTATION BY CONTEXT TESTCASES - SINGLE CONTEXT", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }
    test_cmdc_add_test_suite_content_recommend_by_ctx(pSuite);

    /* add Content product list suite to the registry */
    pSuite = CU_add_suite ("19.CONTENT PRODUCT LIST TESTCASES - SINGLE CONTEXT", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    if (NULL == CU_add_test (pSuite, "19.1 Content Product list - No Server Set ", test_ContentProductList_No_Server_Set_cunit))
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    if (NULL == CU_add_test (pSuite, "19.2 Content Product list - No client Registration ", test_ContentProductList_No_Client_Registration_cunit))
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    if (NULL == CU_add_test (pSuite, "19.3 Content Product list - NULL Client Handle ", test_ContentProductList_With_Null_Client_Handle_cunit))
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    if (NULL == CU_add_test (pSuite, "19.4 Content Product list - Success ", test_ContentProductList_Success_cunit))
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

     /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("20. CMDC CONTENT RATING TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_content_rating(pSuite);


     /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("21. CMDC REDEEM COUPON TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
            CU_cleanup_registry ();
            return CU_get_error ();
    }

    test_cmdc_add_test_suite_redeem_coupon(pSuite);

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("22. CMDC GET MESSAGES TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_get_message(pSuite);


    pSuite = CU_add_suite("23. CMDC CONTENT BOOKMARK REQUEST RESPONSE TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }
    if (NULL == CU_add_test(pSuite, "23.1 CMDC CONTENT BOOKMARK - NULL PARAMETER PASSED", test_contentBookmarkReq_NullParameter_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "23.2 CMDC CONTENT BOOKMARK - CMDC NOT INITIALIZED", test_contentBookmarkReq_NoCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "23.3 CMDC CONTENT BOOKMARK - CMDC SERVER NOT SET", test_contentBookmarkReq_NoCmdcServerSet_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "23.4 CMDC CONTENT BOOKMARK - CLIENT NOT REGISTERED", test_contentBookmarkReq_NoClientRegistration_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "23.5 CMDC CONTENT BOOKMARK - CLIENT INSTANCE ID NULL", test_contentBookmarkReq_NullInstanceId_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "23.6 CMDC CONTENT BOOKMARK - SUCCESS REQUEST", test_contentBookmarkReq_Success_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

  /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("24.CMDC PRODUCT DETAIL TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_product_detail(pSuite);

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("25.CMDC PURCHASE PRODUCT TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_purchase_product(pSuite);
#if 0/*Commented during Profiling, Need to be enabled*/

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("26.CMDC PRODUCT CONTENT LIST TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_product_content_list(pSuite);
#endif
     /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("27.CMDC RESERVE PRODUCT TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_reserve_product(pSuite);

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("28.CMDC CONTENT GROUP MEMBER TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_content_group_member(pSuite);

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite ("29.CMDC CONTENT NEXT GROUP MEMBER TESTCASES ", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry ();
        return CU_get_error ();
    }

    test_cmdc_add_test_suite_content_next_group_member(pSuite);

    /* add cmdc suite to the registry */
    pSuite = CU_add_suite("30.CMDC SET AND UNSET ERROR MONITOR TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    test_cmdc_add_test_suite_set_unset_monitor(pSuite);

   pSuite = CU_add_suite("31.CMDC SET SERVER LOCATION", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "31.1 SET SERVER DETAILS CALLED WITH INVALID PARAM", test_cmdc_set_server_details_invalidParam_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "31.2 SET SERVER DETAILS WITHOUT INITIALIZING CMDC", test_cmdc_set_server_details_noCmdcInit_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "31.3 SERVER DETAILS STRING IS NULL CHARACTER TERMINATED", test_cmdc_set_server_details_Null_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "31.4 SERVER DETAILS STRING IS NOT NULL CHARACTER TERMINATED", test_cmdc_set_server_details_noNull_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "31.5 SET SERVER DETAILS CALLED TWICE", test_cmdc_set_server_details_twice_cunit))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }
#else  /* V2 related test cases Property bag */

    /*Calling V2 testcases*/
    cmdc_v2_test_main(pSuite);
#endif
#if defined (HEP)
    cmdc_hep_test_main(pSuite);
#endif
    memset(path, 0, sizeof (path));
    sprintf(path, "/NDS/CMDC_AutomatedTest-");
    CU_set_output_filename (path);
    CU_list_tests_to_file ();

    CU_automated_run_tests ();

    /* Run all tests using the CUnit Basic interface */

    //CU_basic_set_mode (CU_BRM_VERBOSE);
    //CU_basic_run_tests ();
    CMDC_CU_display_run_summary();
    CU_cleanup_registry();

    /* Terminate Diag */
    if (DIAG_LOG_UnregisterTraceSegment(g_cmdc_diag_test_id) != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_TEST_PRINT(("DIAG_LOG_UnregisterTraceSegment failed"));
        retVal = -1;
    }
    else if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_TEST_PRINT(("DIAG_LOG_Term failed"));
        retVal = -1;
    }
    else
    {
        /*MISRA*/
        CMDC_TEST_PRINT(("DIAG_LOG_Term Passed"));
    }
    return CU_get_error();
}


void Get_systemLocator_Channels(SYSTEMLOCATOR_Handle    *plocator_handle,
                                 uint32_t               on_d,
                                 uint32_t               ts_id,
                                 uint32_t               svc_id)
{
    bool                    set_props = false;
    SYSTEMLOCATOR_Handle    locator_handle;

    CMDC_TEST_DECLARE_FUNC(("Get_systemLocator_Channels"));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                  SYSTEMLOCATOR_TYPE_SERVICE,
                                  &locator_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR (("SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB - SYSTEMLOCATOR_TYPE_SERVICE) FAILED"));
    }
    else
    {
        if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                                  SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                  on_d) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR (("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                                  SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                  ts_id) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR (("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID) FAILED"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                                  SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                  svc_id) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
        }
        else
        {
            set_props = true;
        }

        if (set_props == false)
        {
            (void)SYSTEMLOCATOR_Delete(locator_handle);
        }
        else
        {
            CMDC_TEST_DEBUG (("Service locator created ok"));
            *plocator_handle = locator_handle;
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void test_cmdc_create_channel_locator(uint32_t onId, uint32_t tsId, uint32_t sId, SYSTEMLOCATOR_Handle *channelLocator)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_create_channel_locator"));

    CMDC_TEST_DEBUG(("tsId = %d onId = %d, sId = %d", tsId, onId, sId));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, channelLocator) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*channelLocator, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, onId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(*channelLocator,
                                         SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                         &onId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*channelLocator, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, tsId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(*channelLocator,
                                         SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                         &tsId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*channelLocator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, sId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(*channelLocator,
                                         SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                         &sId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
    }
    else
    {
        /*MISRA*/
        CMDC_TEST_DEBUG (("SYSTEMLOCATOR_GetIntegerProperty ok"));
    }
    CMDC_TEST_DEBUG(("tsId = %d onId = %d, sId = %d", tsId, onId, sId));
    CMDC_TEST_FUNC_EXIT (0);
}

static void CMDC_CU_display_run_summary(void)
{
   uint32_t     lNbOfSecond = 0U;
   uint32_t     lNbOfMinut = 0U;
   uint32_t     lNbOfHour = 0U;

   CMDC_TEST_DECLARE_FUNC(("CMDC_CU_display_run_summary"));
   (void)gettimeofday(&gTimeEnd, NULL);

   lNbOfHour  = ((uint32_t)gTimeEnd.tv_sec - (uint32_t)gTimeInit.tv_sec) / 3600U;
   lNbOfMinut = (((uint32_t)gTimeEnd.tv_sec - (uint32_t)gTimeInit.tv_sec) % 3600U) / 60U;
   lNbOfSecond  = ((uint32_t)gTimeEnd.tv_sec - (uint32_t)gTimeInit.tv_sec)- ((lNbOfHour*3600U) + (lNbOfMinut *60U));


   CMDC_TEST_ERROR(("\n\n\
                    ***** CMDC REQUEST AND RESPONSE UT  *****\n\
                    ***** DURATION = %d:%d:%d*****\n\
                    ======  Suite Run Summary  ======\n\
                    Run:    %d\n\
                    Failed: %d\n\
                    ",
                    lNbOfHour,
                    lNbOfMinut,
                    lNbOfSecond,
                    CU_get_number_of_suites_run(),
                    CU_get_number_of_suites_failed()));

   CMDC_TEST_ERROR(("\n\n\
                    ======  Test Run Summary  =======\n\
                    Run:    %d\n\
                    Failed: %d\n\
                    \n\
                    ======  Assertion Summary  ======\n\
                    Passed: %d\n\
                    Failed: %d\n\n\n",
                    CU_get_number_of_tests_run(),
                    CU_get_number_of_tests_failed(),
                    CU_get_number_of_successes(),
                    CU_get_number_of_failures()));


   CMDC_TEST_FUNC_EXIT (0);
}
