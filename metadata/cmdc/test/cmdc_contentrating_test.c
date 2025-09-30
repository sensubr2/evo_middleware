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
#include "cmdc_api.h"
#include "CUnit.h"

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;

static void contentRatingResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
static void test_cmdc_request_contentRating_RequestBeforeCmdcInit(void);
static void test_cmdc_request_contentRating_RequestBeforeServerLocSet(void);
static void test_cmdc_request_contentRating_Send_illegal_Params(void);
static void test_cmdc_request_contentRating_SetIllegalContentID(void);
static void test_cmdc_request_contentRating_SetIllegalProfileID(void);
static void test_cmdc_request_contentRating_SetIllegalRating(void);
static void test_cmdc_request_contentRating_SetIllegalSource(void);
static void test_cmdc_request_contentRating_SetNoRequestType(void);
static void test_cmdc_request_contentRating_Success(void);
static void test_cmdc_set_content_rating_mandatory_params(char *funcName, 
                                                    CMDC_API_Content_Recommendation_Request_t *request, 
                                                    SYSTEMLANG_ISO639 default_lang);


static void contentRatingResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentRatingResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));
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

static void test_cmdc_set_content_rating_mandatory_params(char *funcName, CMDC_API_Content_Recommendation_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Content_Rating_Request_t   *rateContent = NULL;
    uint8_t                                                         contentId[] = "eventis.nl/00000000-0000-1000-0004-00000012D827";

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING, request);
    rateContent = &request->request_tag.rateContent;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &rateContent->profileId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &rateContent->contentId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(rateContent->contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
         rateContent->clientType = 15;
         rateContent->contentSource = CMDC_API_CONTENT_SOURCE_LTV;  
         rateContent->rating = 3;
         CMDC_TEST_DEBUG(("sucessfully created the mandatory params"));
    }
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_content_rating_request(CMDC_API_Content_Rating_Request_t *rateContent)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_rating_request"));

    
    if (rateContent->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(rateContent->profileId);
        rateContent->profileId = SYSTEMSTRING_NULL_HANDLE;
    }
    
    if(rateContent->contentId != SYSTEMLOCATOR_NULL_HANDLE)
    {
         SYSTEMLOCATOR_Delete(rateContent->contentId);
         rateContent->contentId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_Send_illegal_Params()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Content_Recommendation_Request_t       request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_Send_illegal_Params"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING, &request);    

    /* sending NULL request handle */
    lStatus = CMDC_API_Content_Recommendation_Request(
                                        NULL,
                                        clientHandle,
                                        contentRatingResponseListenerCb,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL request handle is sucessfully passsed"));

    /* sending Illegal client handle */
    lStatus = CMDC_API_Content_Recommendation_Request(
                                        &g_request_handle,
                                        -1,
                                        contentRatingResponseListenerCb,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Illegal client handle is sucessfully passsed"));

    /* sending NULL call back */
    lStatus = CMDC_API_Content_Recommendation_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        NULL,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL CB is sucessfully passsed"));
    
    /* sending NULL request structure */
    lStatus = CMDC_API_Content_Recommendation_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        contentRatingResponseListenerCb,
                                        NULL,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL recommentation struct is sucessfully passsed"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_RequestBeforeCmdcInit()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Content_Recommendation_Request_t       request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content Rating Request without initialization is passed"));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_RequestBeforeServerLocSet()
{
    SYSTEM_STATUS                           lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          clientHandle = -1;
    CMDC_API_Content_Recommendation_Request_t       request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_RequestBeforeServerLocSet"));
    
    lStatus = CMDC_API_Init();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
  
    lStatus = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content Rating Request without server location is passed"));

    lStatus = CMDC_API_Terminate();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_SetNoRequestType()
{
    SYSTEM_STATUS                                                       lStatus =CMDC_API_STATUS_OK;    
    CMDC_ClientRegister_Handle                                      clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t     request = {0};
        
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_SetNoRequestType"));
    
    test_init_all(&clientHandle, NULL, "1234", "101");
    
    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving Content Rating Request without request type is passed"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_SetIllegalProfileID()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_SetIllegalProfileID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_rating_mandatory_params("test_cmdc_request_contentRating_SetIllegalProfileID",
                                                                                                &request, default_lang);

    if (request.request_tag.rateContent.profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.rateContent.profileId);
        request.request_tag.rateContent.profileId = SYSTEMSTRING_NULL_HANDLE;
    }
    
    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content rating Request with Illegal profile ID"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_contentRating_SetIllegalContentID()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_SetIllegalContentID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_rating_mandatory_params("test_cmdc_request_contentRating_SetIllegalContentID",
                                                                                                &request, default_lang);

     if(request.request_tag.rateContent.contentId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(request.request_tag.rateContent.contentId);
        request.request_tag.rateContent.contentId = SYSTEMLOCATOR_NULL_HANDLE;
    }
    
    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content rating Request with Illegal Content ID"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_contentRating_SetIllegalSource()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_SetIllegalSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_rating_mandatory_params("test_cmdc_request_contentRating_SetIllegalSource",
                                                                                                &request, default_lang);

    request.request_tag.rateContent.contentSource = CMDC_API_CONTENT_SOURCE_UNDEF;
    
    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content rating Request with Illegal Rating"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_SetIllegalRating()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_SetIllegalRating"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_rating_mandatory_params("test_cmdc_request_contentRating_SetIllegalRating",
                                                                                                &request, default_lang);

    request.request_tag.rateContent.rating = 15;
    
    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content rating Request with Illegal profile ID"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentRating_Success()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentRating_Success"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_rating_mandatory_params("test_cmdc_request_contentRating_Success",
                                                                                                &request, default_lang);

    lStatus = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, contentRatingResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content rating Request with valid parameters"));

    test_cmdc_free_content_rating_request(&request.request_tag.rateContent);
    
    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


const char *gcontentRatingTestCaseNames[] = 
{
    "REQ WITH ILLEGAL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                         /*1*/                                 
    "REQ BEFORE SERVER LOC SET",                                /*2*/
    "REQ WITH INVALID REQ TYPE",                                /*3*/
    "REQ WITH ILLEGAL PROFILE ID",                              /*4*/
    "REQ WITH ILLEGAL CONTENT ID",                              /*5*/
    "REQ WITH ILLEGAL SOURCE",                                  /*6*/
    "REQ WITH ILLEGAL RATING",                                      /*7*/
    "REQ WITH VALID PARAMS"                                         /*8*/
};

const CU_TestFunc gcontentRatingTestsArr[] = 
{
    test_cmdc_request_contentRating_Send_illegal_Params,                                    /*0*/
    test_cmdc_request_contentRating_RequestBeforeCmdcInit,                              /*1*/  
    test_cmdc_request_contentRating_RequestBeforeServerLocSet,                      /*2*/
    test_cmdc_request_contentRating_SetNoRequestType,                                       /*3*/
    test_cmdc_request_contentRating_SetIllegalProfileID,                                        /*4*/
    test_cmdc_request_contentRating_SetIllegalContentID,                                    /*5*/
    test_cmdc_request_contentRating_SetIllegalSource,                                           /*6*/
    test_cmdc_request_contentRating_SetIllegalRating,                                           /*7*/
    test_cmdc_request_contentRating_Success                                                         /*8*/
};


CU_ErrorCode test_cmdc_add_test_suite_content_rating(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_rating"));

    lMax = sizeof(gcontentRatingTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gcontentRatingTestCaseNames[lCount], gcontentRatingTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }    
    }
   
    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

