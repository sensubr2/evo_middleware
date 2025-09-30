#include "cmdc_api.h"
#include "diag_log.h"
#include "CUnit.h"
#include "Automated.h"
#include "cmdc_test.h"
#include "systemconfig.h"

static CMDC_API_Request_Handle g_request_handle;
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void purchaseProductResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             lStatus,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("purchaseProductResponseListenerCb"));

    switch (lStatus)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Product purchased successfully"));
            break;

        case  CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Product purchase failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
            break;
    }

    test_cmdc_sem_unlock();
    
    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_free_purchase_product_request(CMDC_API_Purchase_Product_Request_t *purchaseProductRequest)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_purchase_product_request"));

    if(purchaseProductRequest->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(purchaseProductRequest->profileId);
    }

    if(purchaseProductRequest->productProposalId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(purchaseProductRequest->productProposalId);
    }

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_response_purchaseProduct_SendNullParams(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle lClientHandle = 0;
    CMDC_API_Product_Request_t lRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_SendNullParams"));

    lStatus = CMDC_API_Product_Request(NULL, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
       
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle lClientHandle = 0;
    CMDC_API_Product_Request_t lRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_RequestBeforeCmdcInit"));
           
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle lClientHandle = 0;
    CMDC_API_Product_Request_t lRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_RequestBeforeServerLocSet"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
  
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_SendNulllClientHandle(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle lClientHandle = 0;
    CMDC_API_Product_Request_t lRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_SendNulllClientHandle"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
  
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_RequestBeforeClientInfoIsSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle lClientHandle = 0;
    uint8_t                    component_name[] = "TestApp";
    CMDC_API_Product_Request_t lRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_RequestBeforeClientInfoIsSet"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
           
    lStatus = CMDC_RegisterClientComponent(component_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_SetNoRequestType(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          lClientHandle = 0;
    CMDC_API_Product_Request_t          lRequest = {0};
        
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_SetNoRequestType"));
    
    test_init_all(&lClientHandle, NULL, "9876", "1234");
    
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CMDC_TEST_DEBUG(("Request sent for lRequest handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(lClientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_SetNoProfileId(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle lClientHandle = 0;
    CMDC_API_Product_Request_t lRequest = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_SetNoProfileId"));
    
    test_init_all(&lClientHandle, NULL, "9876", "1234");

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT, &lRequest);
        
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CMDC_TEST_DEBUG(("Request sent for lRequest handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(lClientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_SetNullProductID(void)
{
    SYSTEM_STATUS                         lStatus;
    CMDC_ClientRegister_Handle            lClientHandle = 0;
    CMDC_API_Product_Request_t            lRequest = {0};
    CMDC_API_Purchase_Product_Request_t   *lPurchaseProductReq;
    
    SYSTEMLANG_ISO639 default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_SetNullProductID"));
    
    test_init_all(&lClientHandle, &default_lang, "9876", "1234");

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT, &lRequest);

    lPurchaseProductReq = &lRequest.request_tag.purchaseProduct;
    
    if(SYSTEMSTRING_CreateLong((const uint8_t *)"wxyz", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lPurchaseProductReq->profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("lPurchaseProductReq->profileId = %d", lPurchaseProductReq->profileId));
    }
    
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CMDC_TEST_DEBUG(("Request sent for lRequest handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_free_purchase_product_request(lPurchaseProductReq);
    test_destroy_all(lClientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_purchaseProduct_SetProductID(void)
{
    SYSTEM_STATUS                         lStatus;
    CMDC_ClientRegister_Handle            lClientHandle = 0;
    CMDC_API_Product_Request_t            lRequest = {0};
    CMDC_API_Purchase_Product_Request_t   *lPurchaseProductReq;
    
    SYSTEMLANG_ISO639 default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_purchaseProduct_SetProductID"));
    
    test_init_all(&lClientHandle, &default_lang, "9876", "1234");

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT, &lRequest);

    lPurchaseProductReq = &lRequest.request_tag.purchaseProduct;
    
    if(SYSTEMSTRING_CreateLong((const uint8_t *)"wxyz", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lPurchaseProductReq->profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("lPurchaseProductReq->profileId = %d", lPurchaseProductReq->profileId));
    }
    
    if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_PROPOSAL, &lPurchaseProductReq->productProposalId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if(SYSTEMLOCATOR_SetStringProperty(lPurchaseProductReq->productProposalId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, (uint8_t *)"crid://upc.com/1001/00000000002o1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    lPurchaseProductReq->price = 54000;
        
    lStatus = CMDC_API_Product_Request(&g_request_handle, lClientHandle, purchaseProductResponseListenerCb, &lRequest, 0);
    CMDC_TEST_DEBUG(("Request sent for lRequest handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_purchase_product_request(lPurchaseProductReq);
    test_destroy_all(lClientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static const char *gTestCaseNames[] = 
{
    "REQ WITH NULL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                 /*1*/                                 
    "REQ BEFORE SERVER LOC SET",                            /*2*/
    "REQ WITH NULL CLIENT HANDLE",                          /*3*/
    "REQ BEFORE CLIENT INFO SET",                           /*4*/
    "REQ WITH INVALID REQ TYPE",                            /*5*/
    "REQ WITH NO PROFILE ID",                               /*6*/
    "REQ WITH NULL PRODUCT LIST",                           /*7*/
    "REQ WITH SET PRODUCT LIST",                            /*8*/
};

static const CU_TestFunc gPurchaseProductTestsArr[] = 
{
    test_cmdc_request_response_purchaseProduct_SendNullParams,
    test_cmdc_request_response_purchaseProduct_RequestBeforeCmdcInit,
    test_cmdc_request_response_purchaseProduct_RequestBeforeServerLocSet,
    test_cmdc_request_response_purchaseProduct_SendNulllClientHandle,
    test_cmdc_request_response_purchaseProduct_RequestBeforeClientInfoIsSet,
    test_cmdc_request_response_purchaseProduct_SetNoRequestType,
    test_cmdc_request_response_purchaseProduct_SetNoProfileId,
    test_cmdc_request_response_purchaseProduct_SetNullProductID,
    test_cmdc_request_response_purchaseProduct_SetProductID
};

CU_ErrorCode test_cmdc_add_test_suite_purchase_product(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_purchase_product"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPurchaseProductTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }    
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}
