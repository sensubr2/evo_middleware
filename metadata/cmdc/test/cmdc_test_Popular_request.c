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


void  test_single_cmdc_request_response_popularSearch_cunit()
{
	test_single_cmdc_request_response_popularSearch();
}


void popularSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                CMDC_API_UserTag          user_tag,
                                                SYSTEM_STATUS             status,
                                                CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("popularSearchResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            printPopularSearchResponse(&response->response_tag.popular_searches_response);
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

void printPopularSearchResponse(CMDC_API_Popular_Searches_Response_t *popularSearchResponse)
{
    uint16_t                    i, j, lNumSearches = 0U;
    uint32_t                    lBytelength = 0U, actualLength = 0U;
    CMDC_API_Search_Response_t  *lSearchResponse;
    SYSTEMSTRING_Encoding       lEncoding = SYSTEMSTRING_ENCODING_UNDEF;
    uint8_t                     *lStr = NULL;
    SYSTEMSTRING_Handle         lHdl;

    CMDC_TEST_DECLARE_FUNC(("printPopularSearchResponse"));

    lNumSearches = popularSearchResponse->num_of_searches;
    CMDC_TEST_DEBUG(("Number of searches = %d", lNumSearches));

    for(i = 0; i < lNumSearches; i++)
    {
        lSearchResponse = popularSearchResponse->searches + i;

        lHdl = lSearchResponse->name;
        for(j = 0; j < 2; j++)
        {
            if (SYSTEMSTRING_GetEncoding(lHdl, &lEncoding) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMSTRING_GetEncoding failed"));
            }

            if (SYSTEMSTRING_GetByteLength(lHdl, lEncoding, &lBytelength) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMSTRING_GetByteLength failed"));
            }

            if (lBytelength)
            {
                if ((lStr = malloc(lBytelength + 1)) == NULL)
                {
                    CMDC_TEST_ERROR(("CMDC_MALLOC failed"));
                }
                else
                {
                    if (SYSTEMSTRING_GetBytes(lHdl, lEncoding, lBytelength,&actualLength, lStr) != SYSTEMSTRING_STATUS_OK)
                    {
                        CMDC_TEST_ERROR(("CMDC Problem System String Get ByTe "));
                    }
                    else
                    {
                        if(*(lStr + actualLength) != '\0')
                        {
                            *(lStr + actualLength) = '\0';
                        }
                        CMDC_TEST_DEBUG(("%s", lStr));
                    }
                    free(lStr);
                }
            }

            lHdl = lSearchResponse->query;
        }
        CMDC_TEST_DEBUG((""));
    }

CMDC_TEST_FUNC_EXIT(0);
}


void	test_single_cmdc_request_response_popularSearch()
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    uint8_t component_name[] = "TestApp";
    CMDC_API_Popular_Search_Request_t request;
    SYSTEMLANG_ISO639               sysLang;

    CMDC_TEST_DECLARE_FUNC(("test_single_cmdc_request_response_popularSearch"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = cmdc_server_set(0);

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_SINGLE_CONTEXT);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

#if 0
    request.lang = SYSTEMLANG_NONE;
#else
    if (SYSTEMLANG_MapIso639("eng", &sysLang) == SYSTEMLANG_STATUS_OK)
    {
        request.lang = sysLang;
    }
    else
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }
#endif

    status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popularSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Popular_Search_Request success"));

    test_cmdc_sem_lock();
    //CMDC_TEST_DEBUG(("sem_locked"));

    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}


