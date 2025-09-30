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

#include <stdlib.h>

#include "cmdc_test.h"

/* Defines */


/* Enum  */
typedef enum
{
    CMDC_TEST_PROFILE_ID         = 1,
    CMDC_TEST_CONTENT_LIST       = 1 << 1,
    CMDC_TEST_CLASSFICATION_ID   = 1 << 2
    
}CMDC_TEST_OPTIONS_PRD_LIST;

/* Struct */


/*global*/

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
extern  CMDC_API_Request_Handle           g_request_handle;


/* Defines */

void Cmdc_Test_Get_ContentProdList_InputParams (CMDC_TEST_OPTIONS_PRD_LIST enType , CMDC_API_Content_Product_List_Request_t **ppstRecContentContent);
void Cmdc_Test_ContentProdList_Terminate (CMDC_TEST_OPTIONS_PRD_LIST enType , CMDC_API_Content_Product_List_Request_t *pstRecContentContent);
void test_ContentProductList_No_Server_Set (void);
void test_ContentProductList_No_Client_Registration(void);
void test_ContentProductList_With_Null_Client_Handle (void);
void test_ContentProductList_Success (CMDC_API_Content_Product_List_Request_t *pstRecContentContent);
void test_ContentProductList_No_Init (void);

void test_ContentProductList_Set_All_Mandatory_params (void);

void PrintContentProductListResponse(CMDC_API_Product_List_Response_t *productListResponse);


void PrintContentProductListResponse(CMDC_API_Product_List_Response_t *productListResponse)
{
    int lCounter1;
    int lCounter2;
    uint8_t  lContentInstanceId[128];

    CMDC_TEST_DECLARE_FUNC(("PrintContentProductListResponse"));

    CMDC_TEST_DEBUG(("productListResponse->num_of_product_respones = %d", productListResponse->num_of_product_respones));
        
    for(lCounter1 = 0; lCounter1 < productListResponse->num_of_product_respones; lCounter1++)
    {
        CMDC_TEST_DEBUG(("productListResponse->productListResponse->productResponses[%d].productListKeyType = %d", lCounter1, productListResponse->productResponses[lCounter1].productListKeyType));
        if((productListResponse->productResponses[lCounter1].productListKeyType == CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID)
            || (productListResponse->productResponses[lCounter1].productListKeyType == CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID_AND_INSTANCE_ID))
        {            
            if(SYSTEMLOCATOR_GetStringProperty(productListResponse->productResponses[lCounter1].productListKey.contentIdAndInstanceId,
                                              SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                              128,
                                              lContentInstanceId))
            {
                CMDC_TEST_DEBUG(("productListResponse->productResponses[%d].productListKey.contentInstance = %s", lCounter1, lContentInstanceId));
            }
        }

        if(productListResponse->productResponses[lCounter1].productListKeyType == CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID_AND_INSTANCE_ID)
        {            
            if(SYSTEMLOCATOR_GetStringProperty(productListResponse->productResponses[lCounter1].productListKey.contentIdAndInstanceId,
                                              SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                              128,
                                              lContentInstanceId))
            {
                CMDC_TEST_DEBUG(("productListResponse->productResponses[%d].productListKey.contentInstance = %s", lCounter1, lContentInstanceId));
            }
        }
        
        CMDC_TEST_DEBUG(("productListResponse->productResponses[%d].num_of_products = %d", lCounter1, productListResponse->productResponses[lCounter1].num_of_products));
        for(lCounter2 = 0; lCounter2 < productListResponse->productResponses[lCounter1].num_of_products; lCounter2++)
        {
            PrintDetailedProduct(&productListResponse->productResponses[lCounter1].products[lCounter2]);
        }
    }
}

void ContentProductListResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                          CMDC_API_UserTag          user_tag,
                                          SYSTEM_STATUS             status,
                                          CMDC_API_Response_t       *response);


void test_ContentProductList_No_Server_Set_cunit(void)
{
    test_ContentProductList_No_Server_Set ();
}

void test_ContentProductList_No_Client_Registration_cunit(void)
{
    test_ContentProductList_No_Client_Registration();
}

void test_ContentProductList_With_Null_Client_Handle_cunit(void)
{
    test_ContentProductList_With_Null_Client_Handle ();
}

void test_ContentProductList_Success_cunit (void)
{
   test_ContentProductList_Set_All_Mandatory_params ();
}
    
void ContentProductListResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                          CMDC_API_UserTag          user_tag,
                                          SYSTEM_STATUS             status,
                                          CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("ContentProductListResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            PrintContentProductListResponse(&response->response_tag.product_list_response);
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
    

void test_ContentProductList_No_Init (void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Product_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_ContentProductList_No_Init"));
   
    status = CMDC_API_Product_Request(&g_request_handle, clientHandle, ContentProductListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request status = %d", status));

    CMDC_TEST_FUNC_EXIT (0);
}

void test_ContentProductList_No_Server_Set (void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Product_Request_t request;
    
    CMDC_TEST_DECLARE_FUNC(("test_ContentProductList_No_Server_Set"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
    
    status = CMDC_API_Product_Request(&g_request_handle, clientHandle, ContentProductListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}
    
void test_ContentProductList_No_Client_Registration(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Product_Request_t request;
    
    CMDC_TEST_DECLARE_FUNC(("test_ContentProductList_No_Client_Registration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Product_Request(&g_request_handle, clientHandle, ContentProductListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

void test_ContentProductList_With_Null_Client_Handle (void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Product_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_ContentProductList_With_Null_Client_Handle"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Product_Request(&g_request_handle, clientHandle, ContentProductListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

void test_ContentProductList_Set_All_Mandatory_params(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    uint8_t component_name[] = "TestApp";
    CMDC_API_Product_Request_t request;
    CMDC_API_Content_Product_List_Request_t *lContentProductList;
    uint8_t       lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    SYSTEMLANG_ISO639 default_lang;
    uint32_t i;
    uint8_t *contentIds[] = {(uint8_t *)"upc.com/1001/00000001600p1",
                           (uint8_t *)"upc.com/1001/00000000063p1"};
    uint8_t *contentInstanceIds[] = {(uint8_t *)"fadde1d1fba34f57ff1bc0fe3d5caac4",
                                   (uint8_t *)"4b013f16b5735e842d25147ad45dbb2d"};

    CMDC_TEST_DECLARE_FUNC(("test_ContentProductList_Set_All_Mandatory_params"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    Set_ClientIdInfo((uint8_t *)"9876", (uint8_t *)"1234");

    test_cmdc_sem_init();

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    lContentProductList = &request.request_tag.contentProductList;

    if(SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"wxyz", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lContentProductList->profileId))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }
    
    lContentProductList->num_of_contents = 2;
    
    lContentProductList->contentInstanceIdList =  (SYSTEMLOCATOR_Handle*)malloc(2 * sizeof(SYSTEMLOCATOR_Handle));
    
    if(!lContentProductList->contentInstanceIdList)
    {
        printf ("Malloc failed "); 
    }

    for(i = 0; i < lContentProductList->num_of_contents; ++i)
    {
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lContentProductList->contentInstanceIdList[i]))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else if(SYSTEMLOCATOR_SetStringProperty(lContentProductList->contentInstanceIdList[i], SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIds[i]) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }                       
        else if(SYSTEMLOCATOR_SetStringProperty(lContentProductList->contentInstanceIdList[i], SYSTEMLOCATOR_PROPID_S_IMI_URI, contentInstanceIds[i]) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
    }

    lContentProductList->lang = default_lang;

    lContentProductList->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lContentProductList->defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty( lContentProductList->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis://classif1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    

    status = CMDC_API_Product_Request(&g_request_handle, clientHandle, ContentProductListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request success"));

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


