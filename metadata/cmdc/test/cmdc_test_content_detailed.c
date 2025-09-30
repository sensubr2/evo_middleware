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


#include "cmdc_test.h"

/* Defines */

/*global*/

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
extern  CMDC_API_Request_Handle           g_request_handle;
extern  sem_t sync_semaphore;

void test_single_cmdc_request_response_contentDetail(void);

void test_single_cmdc_request_response_contentDetail_cunit(void)
{
    test_single_cmdc_request_response_contentDetail();
}

void contentDetailResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                     CMDC_API_UserTag          user_tag,
                                     SYSTEM_STATUS             status,
                                     CMDC_API_Response_t       *response);


void contentDetailResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                     CMDC_API_UserTag          user_tag,
                                     SYSTEM_STATUS             status,
                                     CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentDetailResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            //printPopularSearchResponse(&response->response_tag.popular_searches_response);
            break;

        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_DEBUG(("Response partially retrieved"));
            break;

        case  CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Response retrieval failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
            break;
    }

    test_cmdc_sem_unlock();
    CMDC_TEST_FUNC_EXIT(0);
}

void test_single_cmdc_request_response_contentDetail(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    uint8_t                             component_name[] = "TestApp";
    CMDC_API_Content_Request_t          request;
    SYSTEMLANG_ISO639                   sysLang = SYSTEMLANG_NONE;
    uint8_t                             lStr[256] = "imi:0010014A00000214,imi:056351329be74425b0b3ca5566212620";

    CMDC_TEST_DECLARE_FUNC(("test_single_cmdc_request_response_contentDetail"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = cmdc_server_set(0);

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_SINGLE_CONTEXT);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
    request.request_tag.contentDetail.contentId = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &request.request_tag.contentDetail.contentId[0]) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentId[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        request.request_tag.contentDetail.num_of_contents   = 1;
        request.request_tag.contentDetail.profileId         = SYSTEMSTRING_NULL_HANDLE;
        request.request_tag.contentDetail.detailed          = CMDC_API_BOOLEAN_TRUE;

        if (SYSTEMLANG_MapIso639((const uint8_t *)"nld", &sysLang) == SYSTEMLANG_STATUS_OK)
        {
            request.request_tag.contentDetail.lang          = sysLang;
        }
        else
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }

        status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentDetailResponseListenerCb, &request, 0);
        CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_Content_Request success"));

        test_cmdc_sem_lock();
    }
    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}

