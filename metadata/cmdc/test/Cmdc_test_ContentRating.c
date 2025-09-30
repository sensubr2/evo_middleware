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

/*Bharath*/

#include "cmdc_test.h"

/* Enum  */

typedef enum
{
    CMDC_TEST_PROFILE_ID     = 1,
    CMDC_TEST_CLI_ID         = 1 << 1,
    CMDC_TEST_CONTENT_SRC    = 1 << 2,
    CMDC_TEST_CONTENTID      = 1 << 3,
    CMDC_TEST_RATING         = 1 << 4,  
    
}CMDC_TEST_OPTIONS_RATING;

/*global*/
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
extern  CMDC_API_Request_Handle           g_request_handle;

void test_ContentRatingRecomm_No_Server_Set(void);
void test_ContentRatingRecomm_No_Client_Registration(void);
void test_ContentRatingRecomm_With_Null(void);
void test_ContentRatingRecomm_Success(CMDC_API_Content_Recommendation_Request_t *contentRecReq);
void Cmdc_Test_Get_ContentRating_InputParams (CMDC_TEST_OPTIONS_RATING enType, CMDC_API_Content_Recommendation_Request_t *contentRecReq);
void Cmdc_Test_ContentRating_Terminate (CMDC_TEST_OPTIONS_RATING enType, CMDC_API_Content_Rating_Request_t *pstRecContentContent);

void ContentRatingRecommResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                           CMDC_API_UserTag          user_tag,
                                           SYSTEM_STATUS             status,
                                           CMDC_API_Response_t       *response);
                                           
void test_ContentRatingRecomm_No_Server_Set_cunit(void)
{
    test_ContentRatingRecomm_No_Server_Set();
}

void test_ContentRatingRecomm_No_Client_Registration_cunit(void)
{
    test_ContentRatingRecomm_No_Client_Registration();
}

void test_ContentRatingRecomm_With_Null_cunit(void)
{
    test_ContentRatingRecomm_With_Null();
}

void test_ContentRatingRecomm_Success_cunit (void)
{
    test_ContentRatingRecomm_Success_All ();
}

void ContentRatingRecommResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                           CMDC_API_UserTag          user_tag,
                                           SYSTEM_STATUS             status,
                                           CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("ContentRatingRecommResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            /*have to print the response given*/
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

    
void test_ContentRatingRecomm_No_Server_Set(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Content_Recommendation_Request_t contentRecReq;

    CMDC_TEST_DECLARE_FUNC(("test_ContentRatingRecomm_No_Server_Set"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    test_cmdc_sem_init();

    contentRecReq.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentRatingRecommResponseListenerCb, &contentRecReq, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request success"));

    test_cmdc_sem_lock(0);

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}
    
void test_ContentRatingRecomm_No_Client_Registration(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Content_Recommendation_Request_t contentRecReq;

    CMDC_TEST_DECLARE_FUNC(("test_ContentRatingRecomm_No_Client_Registration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    test_cmdc_sem_init();

    contentRecReq.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentRatingRecommResponseListenerCb, &contentRecReq, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request success"));

    test_cmdc_sem_lock(0);

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);

}

void test_ContentRatingRecomm_With_Null(void)
{
    SYSTEM_STATUS                             status;
    CMDC_ClientRegister_Handle                clientHandle = 0;
    uint8_t                                   component_name[] = "TestApp";
    CMDC_API_Content_Recommendation_Request_t contentRecReq;

    CMDC_TEST_DECLARE_FUNC(("test_ContentRatingRecomm_With_Null"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    status = CMDC_API_Content_Recommendation_Request(NULL, clientHandle, ContentRatingRecommResponseListenerCb, &contentRecReq, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);

    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);

}

void test_ContentRatingRecomm_Success(CMDC_API_Content_Recommendation_Request_t *contentRecReq)
{
    SYSTEM_STATUS              status;
    CMDC_ClientRegister_Handle clientHandle;
    uint8_t                    component_name[] = "TestApp";

    CMDC_TEST_DECLARE_FUNC(("test_ContentRatingRecomm_Success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    contentRecReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentRatingRecommResponseListenerCb, contentRecReq, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request success"));

    test_cmdc_sem_lock(0);

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}

void test_ContentRatingRecomm_Success_All (void)
{
    CMDC_API_Content_Recommendation_Request_t contentRecReq;
    
    CMDC_TEST_DECLARE_FUNC(("test_ContentRatingRecomm_Success_All"));

    Cmdc_Test_Get_ContentRating_InputParams (CMDC_TEST_PROFILE_ID 
                                             | CMDC_TEST_CLI_ID | CMDC_TEST_CONTENT_SRC
                                             | CMDC_TEST_CONTENTID | CMDC_TEST_RATING, &contentRecReq);

    test_ContentRatingRecomm_Success(&contentRecReq);

    Cmdc_Test_ContentRating_Terminate (CMDC_TEST_PROFILE_ID 
                                       | CMDC_TEST_CLI_ID | CMDC_TEST_CONTENT_SRC
                                       | CMDC_TEST_CONTENTID | CMDC_TEST_RATING,
                                       &contentRecReq.request_tag.rateContent);
    
    CMDC_TEST_FUNC_EXIT (0);
}

void Cmdc_Test_Get_ContentRating_InputParams(CMDC_TEST_OPTIONS_RATING enType, CMDC_API_Content_Recommendation_Request_t *contentRecReq)
{
    SYSTEM_STATUS                      status;
    uint8_t                           *contentIdStr = "eventis.nl%2F00000000-0000-1000-0004-00000012D827";
    SYSTEMLANG_ISO639                 lang;
    CMDC_API_Content_Rating_Request_t *pstRecContentContent = NULL;

    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Get_Recommendation_InputParams"));

    pstRecContentContent = &contentRecReq->request_tag.rateContent;

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    Set_ClientIdInfo("1234", "101");
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set_ClientIdInfo success"));
    
    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING, contentRecReq);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    /*Lang*/    
    if(SYSTEMLANG_MapIso639((const uint8_t *) "eng", &lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if(enType & CMDC_TEST_PROFILE_ID)
    {
        /*Profile ID*/
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 5U,  SYSTEMSTRING_ENCODING_DVB, lang, false, &pstRecContentContent->profileId))
        {
            CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
        }
    }

    if(enType & CMDC_TEST_CLI_ID)
    {
        /*CLIENT ID*/
        pstRecContentContent->clientType = 101;
    }

    if(enType & CMDC_TEST_CONTENT_SRC)
    {
        /*Classfication ID*/    
        pstRecContentContent->contentSource = CMDC_API_CONTENT_SOURCE_LTV;
    }   

    if(enType & CMDC_TEST_CONTENTID)
    {
        /* ContentId */ 
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &pstRecContentContent->contentId))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else
        {
            if(SYSTEMLOCATOR_SetStringProperty(pstRecContentContent->contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
            }
        }
    }

    if (enType & CMDC_TEST_RATING)
    {
        /*Count*/
        pstRecContentContent->rating = 2;
    }
        
    CMDC_TEST_FUNC_EXIT (0);

}

void Cmdc_Test_ContentRating_Terminate (CMDC_TEST_OPTIONS_RATING enType , CMDC_API_Content_Rating_Request_t *pstRecContentContent)
{
    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Get_Recommendation_InputParams"));
    if (enType & CMDC_TEST_PROFILE_ID)
    {
        /*Profile ID*/
        if (SYSTEMLOCATOR_STATUS_OK !=  SYSTEMSTRING_Destroy(pstRecContentContent->profileId))
        {
            CMDC_TEST_DEBUG(("SYSTEMSTRING_Destroy failed"));
        }

        pstRecContentContent->profileId = 0;
    }

    if (enType & CMDC_TEST_CLI_ID)
    {
        /*CLIENT ID*/
        pstRecContentContent->clientType = 0;
    }

    if (enType & CMDC_TEST_CONTENT_SRC)
    {
        /*Classfication ID*/    
        pstRecContentContent->contentSource = CMDC_API_CONTENT_SOURCE_UNDEF;
    }   

    if (enType & CMDC_TEST_CONTENTID)
    {
        /* Channels */  
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete (pstRecContentContent->contentId))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete  Failed"));
        }
    }

    if (enType & CMDC_TEST_RATING)
    {
        /*Count*/   
        pstRecContentContent->rating= 0;
    }

    CMDC_TEST_FUNC_EXIT (0);
}



