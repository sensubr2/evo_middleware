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
#include "systemlang.h"
#include "memman_api.h"

#include <nds/xnet.h>

#include "CUnit.h"
#include "Automated.h"
#include "cmdc_api_pb.h"
#include "Basic.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

#include "cmdc.h"
#include "cmdc_test.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"
#include "test_cmdc_v2.h"


CMDC_API_ResponseListenerCb    test_respose_callback;
CMDC_API_Object_Handle         g_response_handle;
SYSTEM_STATUS                  response_status_flag;
CMDC_API_Client_Handle         f_client_handle;
CMDC_API_Error_Response_t      error_response;
uint32_t                       g_cmdcFreeMemorySize;
uint32_t                       g_syslocFreeMemorySize;
uint32_t                       g_sysstrFreeMemorySize;
bool                           g_cmdcMemLeakEnable = true;
uint32_t                       g_cmdcExpectedMemLeakSize = 0U;


void cmdc_pb_server_set(uint32_t isNull);
void cmdc_v2_test_main(CU_pSuite pSuite);

extern int cmdc_init_suite(void);
extern int cmdc_clean_suite(void);
extern DIAG_LOG_uiSegmentId_t      g_cmdc_diag_test_id;
extern sem_t                       sync_semaphore;
extern uint8_t     cmdc_server_loc[256];
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;
extern MEMMAN_API_MemoryPoolHandle *SYSTEMLOCATOR_memoryPool;
extern MEMMAN_API_MemoryPoolHandle *SYSTEMSTRING_PoolHandle;


SYSTEM_STATUS TEST_WaitForResponse(int timeout)
{
    struct timespec ts;
    SYSTEM_STATUS   ret_val = TEST_CMDC_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("TEST_WaitForResponse"));

    if(clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        CMDC_TEST_ERROR(("TEST_WaitForResponse : clock_gettime() FAILED"));
    }
    else
    {
        ts.tv_sec += timeout;
        if (sem_timedwait(&sync_semaphore, &ts) == 0)
        {
            ret_val = TEST_CMDC_STATUS_OK;
        }
        else
        {
            if(errno != ETIMEDOUT)
            {
                CMDC_TEST_ERROR(("TEST_WaitForResponse : sem_timedwait() FAILED"));
            }
        }
    }

    CMDC_TEST_FUNC_EXIT((ret_val));
    return ret_val;
}

void cmdc_response_listener_Cb(CMDC_API_Notify_Response_t *response)
{

    uint32_t count = 0U;

    CMDC_TEST_DECLARE_FUNC(("cmdc_response_listener_Cb"));

    switch(response->status)
    {
        case CMDC_API_STATUS_OK :
            CMDC_TEST_PRINT(("Response successfully retrieved"));
            g_response_handle = response->response_handle;
            break;

        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_ERROR(("Response partially retrieved"));
            break;

        case CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_ERROR(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            if(response->error_response != NULL)
            {
                (void)memcpy(&error_response, response->error_response, sizeof(CMDC_API_Error_Response_t));
                error_response.description = malloc(response->error_response->num_of_description*sizeof(SYSTEMSTRING_Handle));
                for(count = 0U; count < response->error_response->num_of_description; count++)
                {
                    SYSTEMSTRING_Clone(response->error_response->description[count], &error_response.description[count]);
                }
            }
            CMDC_TEST_ERROR(("Response retrieval failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_ERROR(("Response retrieval failed due to bad requests"));
            break;

        case CMDC_API_STATUS_MEMORY_UNAVAILABLE:
            CMDC_TEST_ERROR(("Response retrieval failed due to memory unavailability"));
            break;

        default :
            break;
    }
    response_status_flag = response->status;

    (void)sem_post(&sync_semaphore);
    CMDC_TEST_FUNC_EXIT((0U));
}

void urlgenerate(uint8_t * out_str,uint8_t * in_str)
{

    strcpy((char*)out_str,(char*)cmdc_server_loc);
    strcat((char*)out_str,(char*)in_str);

}

void cmdc_pb_server_set(uint32_t isNull)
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

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_SetServerLocation success"));

    SYSTEMSTRING_Destroy(handle);

    CMDC_TEST_FUNC_EXIT(0);
}

SYSTEM_STATUS cmdc_pb_set_clientIdInfo(uint8_t *stbIdStr, uint8_t *householdIdStr)
{
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    SYSTEMLANG_ISO639       default_lang;
    SYSTEMSTRING_Handle     stb_id;
    SYSTEMSTRING_Handle     household_id;

    CMDC_TEST_DECLARE_FUNC("cmdc_pb_set_clientIdInfo");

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

    CMDC_API_PB_SetClientInfo(stb_id, household_id);

    SYSTEMSTRING_Destroy(stb_id);
    SYSTEMSTRING_Destroy(household_id);

    CMDC_TEST_FUNC_EXIT(lStatus);
    return lStatus;
}

/* This function should be used to set the memory leak size which is expected.

For Eg:

    1. Because of some known issues the test is leaking, we know the size of the expected memory leak
    2. due to thread synchronization, some tests are shown as leaking 40 bytes in case of Cancel request is called
       immediately after perform
*/

void cmdc_SetExpectedMemLeakSize(uint32_t expectedMemLeakSize)
{
    g_cmdcExpectedMemLeakSize = expectedMemLeakSize;
}

/*This should be called only in case if a testcase makes a call to CMDC-C,
which allocates memory, but it's freed only during CMDC terminate like CMDC_SetDeviceInfo*/
void cmdc_updateFreeMemory(void)
{
    CMDC_TEST_DECLARE_FUNC(("cmdc_updateFreeMemory"));

    g_cmdcFreeMemorySize = MEMMAN_API_GetMemorySizeP(cmdcMemPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);
    g_syslocFreeMemorySize = MEMMAN_API_GetMemorySizeP(SYSTEMLOCATOR_memoryPool,MEMMAN_API_MemInfoPoolFreeSize);
    g_sysstrFreeMemorySize = MEMMAN_API_GetMemorySizeP(SYSTEMSTRING_PoolHandle,MEMMAN_API_MemInfoPoolFreeSize);

    CMDC_TEST_FUNC_EXIT(0);
}


void cmdc_pb_test_init_all(CMDC_API_Client_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                               char *stbIdStr, char *householdIdStr)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint8_t       component_name[] = "TestApp";
    uint8_t       lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    SYSTEMLOCATOR_Handle    sysloc_handle;

    CMDC_TEST_DECLARE_FUNC(("cmdc_pb_test_init_all"));

    lStatus = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_pb_server_set(0);

    lStatus = cmdc_pb_set_clientIdInfo((uint8_t *)stbIdStr, (uint8_t *)householdIdStr);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("cmdc_pb_set_clientIdInfo success"));

    lStatus = CMDC_API_Register_Client((char *)component_name, clientHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));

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


    /* Creating a dummy system locator before the test starts, as System locator allocs huge memory(around 4k), which is deleted only in terminate */
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(sysloc_handle)) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }

    /*resetting it*/
    cmdc_SetExpectedMemLeakSize(0U);
    cmdc_updateFreeMemory();

    g_response_handle = CMDC_API_INVALID_HANDLE;

    CMDC_TEST_FUNC_EXIT (0);
}

void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t tempCmdcFreeMemorySize = 0U;
    uint32_t tempSyslocFreeMemorySize = 0U;
    uint32_t tempSysstrFreeMemorySize = 0U;

    CMDC_TEST_DECLARE_FUNC(("cmdc_pb_test_destroy_all"));

    sleep(1);

    tempCmdcFreeMemorySize = MEMMAN_API_GetMemorySizeP(cmdcMemPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);
    tempSyslocFreeMemorySize = MEMMAN_API_GetMemorySizeP(SYSTEMLOCATOR_memoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    tempSysstrFreeMemorySize = MEMMAN_API_GetMemorySizeP(SYSTEMSTRING_PoolHandle, MEMMAN_API_MemInfoPoolFreeSize);

/*Check if the cmdc memory size is equal to initial memory*/
    if(g_cmdcExpectedMemLeakSize == 0U)
    {
        CU_ASSERT_EQUAL(tempCmdcFreeMemorySize, g_cmdcFreeMemorySize);
    }
    /* if not check if the memory leak is less than or equal to the expected memory leak*/
    else
    {
        CMDC_TEST_DEBUG(("comparing if memory leak is less than the expected memory leak %d", g_cmdcExpectedMemLeakSize));
        CU_ASSERT_EQUAL(((g_cmdcFreeMemorySize - tempCmdcFreeMemorySize) <= g_cmdcExpectedMemLeakSize), 1);
    }

    CU_ASSERT_EQUAL(tempSyslocFreeMemorySize, g_syslocFreeMemorySize);
    CU_ASSERT_EQUAL(tempSysstrFreeMemorySize, g_sysstrFreeMemorySize);

    if((g_cmdcFreeMemorySize - tempCmdcFreeMemorySize) > g_cmdcExpectedMemLeakSize)
    {
        CMDC_TEST_ERROR(("Memory leak in CMDC pool"));
        CMDC_TEST_ERROR(("initial size = %d, final size = %d Total leak = %d", g_cmdcFreeMemorySize, tempCmdcFreeMemorySize, (g_cmdcFreeMemorySize - tempCmdcFreeMemorySize)));
    }

    if(tempSyslocFreeMemorySize != g_syslocFreeMemorySize)
    {
        CMDC_TEST_ERROR(("Memory leak in System locator pool"));
        CMDC_TEST_ERROR(("initial size = %d, final size = %d Total leak = %d", g_syslocFreeMemorySize, tempSyslocFreeMemorySize, (g_syslocFreeMemorySize - tempSyslocFreeMemorySize)));
    }

    if(tempSysstrFreeMemorySize != g_sysstrFreeMemorySize)
    {
        CMDC_TEST_ERROR(("Memory leak in System string pool"));
        CMDC_TEST_ERROR(("initial size = %d, final size = %d Total leak = %d", g_sysstrFreeMemorySize, tempSysstrFreeMemorySize, (g_sysstrFreeMemorySize - tempSysstrFreeMemorySize)));
    }

    lStatus = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    lStatus = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT(0);
}

void cmdc_pb_destroy_request_response(CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("cmdc_pb_destroy_request_response"));

    lStatus =  CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Destroy_Request Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Destroy_Request Success"));
    }

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        lStatus = CMDC_API_Destroy_Response(client_handle, g_response_handle);
        CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
        if(lStatus != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Destroy_Response Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("CMDC_API_Destroy_Response Success"));
        }
        g_response_handle = CMDC_API_INVALID_HANDLE;
    }
    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT(0);

}


void cmdc_v2_test_main(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("cmdc_v2_test_main"));

    pSuite = CU_add_suite("1. PROPERTY RELATED TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_property_related(pSuite);

    pSuite = CU_add_suite("2. REQUEST CONFIGUARTION TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_request_configuration(pSuite);

    pSuite = CU_add_suite("3. FILTERS CONFIGUARTION TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_filters_configuration(pSuite);

    pSuite = CU_add_suite("4. CONTENT LIST API TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_content_list_api(pSuite);

    pSuite = CU_add_suite("5. CLASSIFICATION API TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_classification_api(pSuite);

    pSuite = CU_add_suite("6. CMDC CONTENT DETAIL TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ContentDetail(pSuite);

    pSuite = CU_add_suite("7. CMDC CONTENT OFFER LIST TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ContentOfferList(pSuite);

    pSuite = CU_add_suite("8. CMDC SERVER STATUS TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ServerStatus(pSuite);

    pSuite = CU_add_suite("9. CMDC CATALOGUE TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_CatalogueId(pSuite);

    pSuite = CU_add_suite("10. CONTENT DELIVERY RESPONSE TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ContentDelivery(pSuite);

	
    pSuite = CU_add_suite("11. SET SEVER LOCATION,LOCALISATION INFO,CLIENT INFO TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_set_server_localisation_client_info(pSuite);


    pSuite = CU_add_suite("12. PROPERTY COLLECTION TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_prop_collection(pSuite);

    pSuite = CU_add_suite("13. REQUEST CREATE DESTROY CLONE TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_create_clone_destroy_request(pSuite);

    pSuite = CU_add_suite("14. REGISTER UNREGISTER TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
         CU_cleanup_registry();
         CU_get_error();
    }
    test_v2_cmdc_add_test_suite_register_unregister(pSuite);

    pSuite = CU_add_suite("15. SB MOCK TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_SB_mock(pSuite);
#if 0   /* Disabling testing of create propid as its not supported at the moment, this needs new API */
    pSuite = CU_add_suite("16. PROPERTY ID TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_property_id(pSuite);
#endif

    pSuite = CU_add_suite("17. SETTING FILTER PARAMS TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    test_v2_cmdc_add_test_suite_filter_params(pSuite);

    pSuite = CU_add_suite("18. NEGATIVE TESTS FOR RESPONSE V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_negative_response(pSuite);

    pSuite = CU_add_suite("19. CONTENT SUGGESTION TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_content_suggestion(pSuite);

    pSuite = CU_add_suite("20. PROVIDER GROUP LIST", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ProviderGroup(pSuite);

    pSuite = CU_add_suite("21. OFFER CONTENT LIST", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_OfferContentList(pSuite);
    pSuite = CU_add_suite("22. CMDC GET VERSION TESTCASE", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "23.1 CMDC GET VERSION", test_cmdcGetVersionString_cunit))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    pSuite = CU_add_suite("23. CONTENT GROUP MEMBER", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ContentGroupMember(pSuite);

    pSuite = CU_add_suite("24. RESPONSE APIs Negative Test Cases :", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_ResponseAPIs_NegativeCases(pSuite);

    pSuite = CU_add_suite("25. SERVICE LIST TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_service_list_api(pSuite);

    pSuite = CU_add_suite("26. TEST UPGRADE SET PARAMETER", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_upgradesetparameter(pSuite);

    pSuite = CU_add_suite("27. MARKET TARGET API V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_market_api(pSuite);

    pSuite = CU_add_suite("28. CONTENT RECOMMENDATIONS", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_content_recommendations(pSuite);

    pSuite = CU_add_suite("29. OOB CONFIG API V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_oob_config(pSuite);

    pSuite = CU_add_suite("30. OOB CONFIGURATION TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_oob_configuration(pSuite);

    pSuite = CU_add_suite("31. OFFER DETAIL TEST V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_OfferDetail(pSuite);

    pSuite = CU_add_suite("32. GRID LIST TEST V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_grid_list_api(pSuite);

    pSuite = CU_add_suite("33. TIME OFFSET", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_time_offset(pSuite);

    pSuite = CU_add_suite("34. SET UNSET MONITOR CALLBACK TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_set_unset_monitor_callback(pSuite);

    pSuite = CU_add_suite("35. CJASON WRAPPER TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_cJSON_wrapper_tests(pSuite);

    pSuite = CU_add_suite("36. SET DEVICE INFO", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_test_add_test_suite_set_device_info(pSuite);

    pSuite = CU_add_suite("37. PSET TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_pset(pSuite);

    pSuite = CU_add_suite("38. CMDC AVAILABILITY STATUS TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_cmdc_availability_status(pSuite);

    pSuite = CU_add_suite("39. SET COMMUNICATION PARAM", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    test_v2_cmdc_test_add_test_suite_set_communication_params(pSuite);

    pSuite = CU_add_suite("40. STATE MACHINE TESTS V2", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_stateMachine(pSuite);

    pSuite = CU_add_suite("41. CMDC SELECT OBJECT BY CRITERIA API TESTS V2", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_Util_SelectObjectsByCriteria_api(pSuite);

    pSuite = CU_add_suite("42 MULTIWORD CONTENT SUGGESTION", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_MultiwordSuggestion(pSuite);

    pSuite = CU_add_suite("43 CHAPTER API", cmdc_init_suite, cmdc_clean_suite);

    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_chapter_api(pSuite);

    pSuite = CU_add_suite("44. CMDC JSON REQUEST CREATE APIS", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_test_add_test_suite_json_request_create(pSuite);

    pSuite = CU_add_suite("45. Invalid parameters to APIs", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_test_add_test_suite_invalidParametersToAPIs(pSuite);

    pSuite = CU_add_suite("46. CMDC Server Health API", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_test_add_test_suite_CMDCServerHealthAPI(pSuite);

    pSuite = CU_add_suite("47. CMDC Labeled suggestion", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    test_v2_cmdc_add_test_suite_LabeledSuggestion(pSuite);

    CMDC_TEST_FUNC_EXIT (0);
}


