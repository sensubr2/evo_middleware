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

static void redeemCouponResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
static void test_cmdc_request_redeemCoupon_RequestBeforeCmdcInit(void);
static void test_cmdc_request_redeemCoupon_RequestBeforeServerLocSet(void);
static void test_cmdc_request_redeemCoupon_Send_illegal_Params(void);
static void test_cmdc_request_redeemCoupon_SetIllegalCouponID(void);
static void test_cmdc_request_redeemCoupon_SetIllegalProfileID(void);
static void test_cmdc_request_redeemCoupon_SetNoRequestType(void);
static void test_cmdc_request_redeemCoupon_Success(void);
static void test_cmdc_set_redeem_coupon_mandatory_params(char *funcName, 
                                                    CMDC_API_Promotion_Request_t *request, 
                                                    SYSTEMLANG_ISO639 default_lang);


static void redeemCouponResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("redeemCouponResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Redeem Coupon Response successfully retrieved response->responseType = %d", response->responseType));
            break;

        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_DEBUG(("Redeem Coupon Response partially retrieved"));
            break;

        case  CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Redeem Coupon Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Redeem Coupon Redeem Coupon Response retrieval failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Redeem Coupon Response retrieval failed due to bad requests"));
            break;
    }

	 test_cmdc_sem_unlock(); 
    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_redeem_coupon_mandatory_params(char *funcName, CMDC_API_Promotion_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Redeem_Coupon_Request_t   *redeemCoupon = NULL;

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON, request);
    redeemCoupon = &request->request_tag.redeemCoupon;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &redeemCoupon->profileId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if(SYSTEMSTRING_CreateLong((const uint8_t *)"xyz", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &redeemCoupon->couponId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("sucessfully created the mandatory params"));
    }
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_redeem_coupon_request(CMDC_API_Redeem_Coupon_Request_t *redeemCoupon)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_redeem_coupon_request"));

    
    if (redeemCoupon->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(redeemCoupon->profileId);
        redeemCoupon->profileId = SYSTEMSTRING_NULL_HANDLE;
    }
    
    if(redeemCoupon->couponId != SYSTEMSTRING_NULL_HANDLE)
    {
         SYSTEMSTRING_Destroy(redeemCoupon->couponId);
         redeemCoupon->couponId = SYSTEMSTRING_NULL_HANDLE;
    }

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_redeemCoupon_Send_illegal_Params()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Promotion_Request_t        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_Send_illegal_Params"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON, &request);    

    /* sending NULL request handle */
    lStatus = CMDC_API_Promotion_Request(
                                        NULL,
                                        clientHandle,
                                        redeemCouponResponseListenerCb,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL request handle is sucessfully passsed"));

    /* sending Illegal client handle */
    lStatus = CMDC_API_Promotion_Request(
                                        &g_request_handle,
                                        -1,
                                        redeemCouponResponseListenerCb,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Illegal client handle is sucessfully passsed"));

    /* sending NULL call back */
    lStatus = CMDC_API_Promotion_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        NULL,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL CB is sucessfully passsed"));
    
    /* sending NULL request structure */
    lStatus = CMDC_API_Promotion_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        redeemCouponResponseListenerCb,
                                        NULL,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL recommentation struct is sucessfully passsed"));

    test_cmdc_free_redeem_coupon_request(&request.request_tag.redeemCoupon);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_redeemCoupon_RequestBeforeCmdcInit()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Promotion_Request_t        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, redeemCouponResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Redeem Coupon Request without initialization is passed"));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_redeemCoupon_RequestBeforeServerLocSet()
{
    SYSTEM_STATUS                           lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          clientHandle = -1;
    CMDC_API_Promotion_Request_t        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_RequestBeforeServerLocSet"));
    
    lStatus = CMDC_API_Init();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
  
    lStatus = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, redeemCouponResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Redeem Coupon Request without server location is passed"));

    lStatus = CMDC_API_Terminate();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_redeemCoupon_SetNoRequestType()
{
    SYSTEM_STATUS                                                       lStatus =CMDC_API_STATUS_OK;    
    CMDC_ClientRegister_Handle                                      clientHandle = 0;
    CMDC_API_Promotion_Request_t     request = {0};
        
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_SetNoRequestType"));
    
    test_init_all(&clientHandle, NULL, "1234", "101");
    
    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, redeemCouponResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving Redeem Coupon Request without request type is passed"));

    test_cmdc_free_redeem_coupon_request(&request.request_tag.redeemCoupon);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_redeemCoupon_SetIllegalProfileID()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Promotion_Request_t                                    request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_SetIllegalProfileID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_redeem_coupon_mandatory_params("test_cmdc_request_redeemCoupon_SetIllegalProfileID",
                                                                                                &request, default_lang);

    if (request.request_tag.redeemCoupon.profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.redeemCoupon.profileId);
        request.request_tag.redeemCoupon.profileId = SYSTEMSTRING_NULL_HANDLE;
    }
    
    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, redeemCouponResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Redeem Coupon Request with Illegal profile ID"));

    test_cmdc_free_redeem_coupon_request(&request.request_tag.redeemCoupon);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_redeemCoupon_SetIllegalCouponID()
{
    SYSTEM_STATUS                                                                                   lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                                  clientHandle = 0;
    CMDC_API_Promotion_Request_t                                            request = {0};
    SYSTEMLANG_ISO639                                                                       default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_SetIllegalCouponID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_redeem_coupon_mandatory_params("test_cmdc_request_redeemCoupon_SetIllegalCouponID",
                                                                                &request, default_lang);

    if (request.request_tag.redeemCoupon.couponId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.redeemCoupon.couponId);
        request.request_tag.redeemCoupon.couponId = SYSTEMSTRING_NULL_HANDLE;
    }

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, redeemCouponResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Redeem Coupon Request with Illegal Coupon ID"));

    test_cmdc_free_redeem_coupon_request(&request.request_tag.redeemCoupon);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_redeemCoupon_Success()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Promotion_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_redeemCoupon_Success"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_redeem_coupon_mandatory_params("test_cmdc_request_redeemCoupon_Success",
                                                                                                &request, default_lang);

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, redeemCouponResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Redeem Coupon Request with valid parameters"));

    test_cmdc_free_redeem_coupon_request(&request.request_tag.redeemCoupon);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


const char *gredeemCouponTestCaseNames[] = 
{
    "REQ WITH ILLEGAL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                    /*1*/                                 
    "REQ BEFORE SERVER LOC SET",                               /*2*/
    "REQ WITH INVALID REQ TYPE",                               /*3*/
    "REQ WITH ILLEGAL PROFILE ID",                             /*4*/
    "REQ WITH ILLEGAL COUPON ID",                              /*5*/
    "REQ WITH VALID PARAMS"                                    /*6*/
};

const CU_TestFunc gredeemCouponTestsArr[] = 
{
    test_cmdc_request_redeemCoupon_Send_illegal_Params,                    /*0*/
    test_cmdc_request_redeemCoupon_RequestBeforeCmdcInit,                  /*1*/  
    test_cmdc_request_redeemCoupon_RequestBeforeServerLocSet,              /*2*/
    test_cmdc_request_redeemCoupon_SetNoRequestType,                       /*3*/
    test_cmdc_request_redeemCoupon_SetIllegalProfileID,                    /*4*/
    test_cmdc_request_redeemCoupon_SetIllegalCouponID,                     /*5*/
    test_cmdc_request_redeemCoupon_Success                                 /*6*/
};


CU_ErrorCode test_cmdc_add_test_suite_redeem_coupon(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_redeem_coupon"));

    lMax = sizeof(gredeemCouponTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gredeemCouponTestCaseNames[lCount], gredeemCouponTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }    
    }
   
    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}


