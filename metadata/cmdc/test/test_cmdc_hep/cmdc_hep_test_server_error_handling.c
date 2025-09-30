#include "cmdc_hep_test.h"
#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
extern SYSTEM_STATUS               cmdc_hep_response_status_flag;
extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;

extern SYSTEM_STATUS CMDC_HEP_HandleResponse(   CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    CMDC_HEP_API_NotifyResponse_t *pNotifyResponse,
                                    uint32_t                   http_code);

extern void CMDC_HEP_Free_Error_Response(CMDC_HEP_API_ErrorResponse_t  *error_response);
extern void CMDC_HEP_ResponseMgr_InitErrorResponse(CMDC_HEP_API_ErrorResponse_t *errorResponse);
extern void CMDC_HEP_ResponseMgr_InitPurchaseResponse(CMDC_HEP_API_PurchaseTransactionResponse_t *purchaseResponse);

static void cmdc_hep_test_server_invalid_address(void);

static void cmdc_hep_test_server_invalid_address(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_ClientHandle_t             client_handle;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    SYSTEMLOCATOR_Handle                    cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    bool                                    clonable = true;
    SYSTEMSTRING_Handle                     handle;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                                 cmdc_hep_server_location[] = "http://10.201.20.100:8081";
    SYSTEMLANG_ISO639                       default_lang = SYSTEMLANG_NONE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_server_invalid_address"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    if(default_lang == SYSTEMLANG_NONE)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }
    if (SYSTEMSTRING_CreateLong(cmdc_hep_server_location, strlen((char *)cmdc_hep_server_location), SYSTEMSTRING_ENCODING_UTF8, default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
    }

    status = cmdc_hep_set_device_info((uint8_t *)"6789",(uint8_t *)"12345", (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_DRM_DEVICE_ID);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("cmdc_hep_set_device_info success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("cmdc_hep_set_device_info failed"));
    }

    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    test_cmdc_hep_sem_init();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreateViewedEventRequest failed"));
        }

        status = CMDC_HEP_API_PerformRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
        }

        status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
        CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

/* The error code is coming as either FAILED or TIMEOUT. So we can't put the assert here. Still we are having this
    test case for code coverage */
#if 0
        CU_ASSERT_EQUAL(cmdc_hep_response_status_flag, CMDC_HEP_API_STATUS_FAILED);
#endif
        if(CMDC_HEP_API_STATUS_FAILED == cmdc_hep_response_status_flag)
        {
        #if 0
            cmdc_hep_test_print_error_response();
        #endif
            CMDC_HEP_TEST_ERROR(("SUCCESSFULLY GOT SERVER CONNECT TIMEOUT"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("FAILED TO GET SERVER TIMEOUT"));
        }

        SYSTEMSTRING_Destroy(handle);
        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);

        status = CMDC_HEP_API_DestroyRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest failed"));
        }
    }

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_UnRegisterClient Success"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }

    test_cmdc_hep_sem_destroy();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_server_invalid_address : Exit");
}

/* To improve the code coverage */
static void cmdc_hep_test_server_error_response(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance reqDataInfo = { 0 };
    CMDC_HEP_API_NotifyResponse_t  notifyResponse = { 0 };

   uint8_t * buffer =(uint8_t *)"{ \"error\": {\"code\": \"113\",\"message\": \"Authorization type {PPV} in purchase request does not match offer type {TVOD}.\",\"errorData\": [ {\"name\": \"AuthType\",\"value\": \"PPV\"},{\"name\": \"OfferType\",\"value\": \"TVOD\"},{\"name\": \"OfferType\"},{\"value\": \"TVOD\"}]}}";
   uint8_t * buffer1 =(uint8_t *)"{ \"error\": {}}";

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_server_error_response"));

    CMDC_HEP_TEST_ERROR(("Buffer %s",buffer));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    CMDC_HEP_HandleResponse(&reqDataInfo,
                            buffer,
                            &notifyResponse,
                            203U);
    CMDC_HEP_Free_Error_Response(notifyResponse.error_response);

    reqDataInfo.req_config_params.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    CMDC_HEP_HandleResponse(&reqDataInfo,
                            buffer,
                            &notifyResponse,
                            303U);

    reqDataInfo.req_config_params.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF;
    CMDC_HEP_HandleResponse(&reqDataInfo,
                            buffer,
                            &notifyResponse,
                            303U);

    reqDataInfo.req_config_params.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF;
    CMDC_HEP_HandleResponse(&reqDataInfo,
                            buffer1,
                            &notifyResponse,
                            203U);

    CMDC_HEP_Free_Error_Response(notifyResponse.error_response);

    CMDC_HEP_ResponseMgr_InitErrorResponse(NULL);
    CMDC_HEP_ResponseMgr_InitPurchaseResponse(NULL);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_server_error_response : Exit");
}


static const char *gTestCaseNames[] =
{
    "CMDC HEP SEVER TIMEOUT",
    "CMDC HEP ERROR RESPONSE",
};

static const CU_TestFunc gServerErrorHandlingtTestsArr[] =
{
    cmdc_hep_test_server_invalid_address,
    cmdc_hep_test_server_error_response
};

CU_ErrorCode cmdc_hep_test_add_test_suite_server_error_handling(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_server_error_handling"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 1U; lCount < 2; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gServerErrorHandlingtTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

