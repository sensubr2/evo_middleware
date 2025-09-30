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
#include "http_api.h"
#include "CUnit.h"


#define CMDC_MAX_SYSLOC_STRING_SIZE         128U

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;

static void reserveProductResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
static void test_cmdc_request_reserveProduct_RequestBeforeCmdcInit(void);
static void test_cmdc_request_reserveProduct_RequestBeforeServerLocSet(void);
static void test_cmdc_request_reserveProduct_Send_illegal_Params(void);
static void test_cmdc_request_reserveProduct_SetIllegalProfileID(void);
static void test_cmdc_request_reserveProduct_SetIllegalProductProposalId(void);
static void test_cmdc_request_reserveProduct_SetIllegalPrice(void);
static void test_cmdc_request_reserveProduct_Success(void);
static void test_cmdc_set_reserve_product_mandatory_params(char *funcName, 
													CMDC_API_Product_Request_t *request, 
													SYSTEMLANG_ISO639 default_lang);
static void test_cmdc_request_reserveProduct_SetNoRequestType(void);
													
extern SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url);

													
static void reserveProductResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("reserveProductResponseListenerCb"));

    switch (status)
	{
		case CMDC_API_STATUS_OK:
		{
			CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));
			if ( response->responseType != CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT)	
			{
				CMDC_TEST_DEBUG(("ResponseType is wrong"));
			}
			else
			{
				if ( response->response_tag.reserve_product_response == NULL )
				{
					CMDC_TEST_ERROR(("reserve_product_response is NULL"));
				}	
				else
				{
					CMDC_TEST_DEBUG(("reserve_product_response successfully retrieved reserve_product_response = %s", 
																													 response->response_tag.reserve_product_response));
				}				
			}
			break;
		}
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

static void test_cmdc_set_reserve_product_mandatory_params(char *funcName, CMDC_API_Product_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Reserve_Product_Request_t   *reserveProduct = NULL;

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT, request);
    reserveProduct = &request->request_tag.reserveProduct;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &reserveProduct->profileId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
     else if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_PROPOSAL, &reserveProduct->productProposalId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if(SYSTEMLOCATOR_SetStringProperty(reserveProduct->productProposalId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, (uint8_t *)"2o1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(reserveProduct->productProposalId, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID, (uint8_t *)"3o1") != SYSTEMLOCATOR_STATUS_OK)
	{
			CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty for SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID failed"));
	}
	else
	{
		reserveProduct->price = 10;
		CMDC_TEST_DEBUG(("sucessfully created the mandatory params"));
	}
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_reserve_product_request(CMDC_API_Reserve_Product_Request_t *reserveProduct)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_reserve_product_request"));
    
	if (reserveProduct->profileId != SYSTEMSTRING_NULL_HANDLE)
	{
		SYSTEMSTRING_Destroy(reserveProduct->profileId);
		reserveProduct->profileId = SYSTEMSTRING_NULL_HANDLE;
	}

	if(reserveProduct->productProposalId != SYSTEMLOCATOR_NULL_HANDLE)
	{
		 SYSTEMLOCATOR_Delete(reserveProduct->productProposalId);
		 reserveProduct->productProposalId = SYSTEMLOCATOR_NULL_HANDLE;
	}


	CMDC_TEST_DEBUG(("sucessfully free request"));
	
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_reserveProduct_Send_illegal_Params()
{
    SYSTEM_STATUS              											lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle 										clientHandle = -1;
    CMDC_API_Product_Request_t 								request = {0};

	CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_Send_illegal_Params"));

	test_init_all(&clientHandle, NULL, "1234", "101");
	request.requestType = CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT;

	CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT, &request);    

	/* sending NULL request handle */
	lStatus = CMDC_API_Product_Request(
										NULL,
										clientHandle,
										reserveProductResponseListenerCb,
										&request,
										0);	
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));										
	CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
	CMDC_TEST_DEBUG(("Giving NULL request handle is sucessfully passsed"));

	/* sending Illegal client handle */
	lStatus = CMDC_API_Product_Request(
										&g_request_handle,
										-1,
										reserveProductResponseListenerCb,
										&request,
										0);	
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));										
	CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
	CMDC_TEST_DEBUG(("Giving Illegal client handle is sucessfully passsed"));

	/* sending NULL call back */
	lStatus = CMDC_API_Product_Request(
										&g_request_handle,
										clientHandle,
										NULL,
										&request,
										0); 
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));										
	CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
	CMDC_TEST_DEBUG(("Giving NULL CB is sucessfully passsed"));
	
	/* sending NULL request structure */
	lStatus = CMDC_API_Product_Request(
										&g_request_handle,
										clientHandle,
										reserveProductResponseListenerCb,
										NULL,
										0); 
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));										
	CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
	CMDC_TEST_DEBUG(("Giving NULL reserveProduct struct is sucessfully passsed"));

	test_cmdc_free_reserve_product_request(&request.request_tag.reserveProduct);
	test_destroy_all(clientHandle);
	
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_reserveProduct_RequestBeforeCmdcInit()
{
    SYSTEM_STATUS              											lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle 										clientHandle = -1;
    CMDC_API_Product_Request_t 		request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));										
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request without initialization is passed"));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_reserveProduct_RequestBeforeServerLocSet()
{
    SYSTEM_STATUS              				lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle 			clientHandle = -1;
    CMDC_API_Product_Request_t 		request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_RequestBeforeServerLocSet"));
    
    lStatus = CMDC_API_Init();
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));										
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
  
	lStatus = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus)); 									
	CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
	CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus)); 									
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request without server location is passed"));

    lStatus = CMDC_API_Terminate();
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus)); 									
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_reserveProduct_SetNoRequestType()
{
    SYSTEM_STATUS                          	 							lStatus =CMDC_API_STATUS_OK;    
    CMDC_ClientRegister_Handle              						clientHandle = 0;
    CMDC_API_Product_Request_t     request = {0};
        
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_SetNoRequestType"));
    
    test_init_all(&clientHandle, NULL, "1234", "101");
	
    lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus)); 									
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving Get Message Request without request type is passed"));

	test_cmdc_free_reserve_product_request(&request.request_tag.reserveProduct);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_reserveProduct_SetIllegalProfileID()
{
    SYSTEM_STATUS                       										lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          								clientHandle = 0;
    CMDC_API_Product_Request_t         request = {0};
    SYSTEMLANG_ISO639                   									default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_SetIllegalProfileID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_reserve_product_mandatory_params("test_cmdc_request_reserveProduct_SetIllegalProfileID",
																							    &request, default_lang);

	if (request.request_tag.reserveProduct.profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.reserveProduct.profileId);
        request.request_tag.reserveProduct.profileId = SYSTEMSTRING_NULL_HANDLE;
    }
   	
    lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus)); 									
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request with Illegal profile ID"));

	test_cmdc_free_reserve_product_request(&request.request_tag.reserveProduct);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_reserveProduct_SetIllegalProductProposalId()
{
    SYSTEM_STATUS                       										lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          								clientHandle = 0;
    CMDC_API_Product_Request_t         							request = {0};
    SYSTEMLANG_ISO639                   									default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_SetIllegalClassificationIdList"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_reserve_product_mandatory_params("test_cmdc_request_reserveProduct_SetIllegalClassificationIdList",
																							    &request, default_lang);

	if(request.request_tag.reserveProduct.productProposalId != SYSTEMLOCATOR_NULL_HANDLE)
	{
		SYSTEMLOCATOR_Delete(request.request_tag.reserveProduct.productProposalId);
		request.request_tag.reserveProduct.productProposalId = SYSTEMLOCATOR_NULL_HANDLE;
	}
   	
    lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus)); 									
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request with Illegal Classification ID List"));

	test_cmdc_free_reserve_product_request(&request.request_tag.reserveProduct);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_reserveProduct_SetIllegalPrice()
{
	SYSTEM_STATUS 													lStatus =CMDC_API_STATUS_OK;
	CMDC_ClientRegister_Handle								clientHandle = 0;
	CMDC_API_Product_Request_t								request = {0};
	SYSTEMLANG_ISO639 											default_lang;

	CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_SetIllegalProfileID"));

	test_init_all(&clientHandle, &default_lang, "1234", "101");
	test_cmdc_set_reserve_product_mandatory_params("test_cmdc_request_reserveProduct_SetIllegalProfileID",
																				&request, default_lang);

	request.request_tag.reserveProduct.price = -15;
	
	lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));									
	CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
	CMDC_TEST_DEBUG(("Giving Get Message Request with Illegal profile ID"));

	test_cmdc_free_reserve_product_request(&request.request_tag.reserveProduct);
	test_destroy_all(clientHandle);

	CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_reserveProduct_Success()
{
    SYSTEM_STATUS                       										lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          								clientHandle = 0;
    CMDC_API_Product_Request_t         request = {0};
    SYSTEMLANG_ISO639                   									default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_reserveProduct_Success"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_reserve_product_mandatory_params("test_cmdc_request_reserveProduct_Success",
																							    &request, default_lang);

    lStatus = CMDC_API_Product_Request(&g_request_handle, clientHandle, reserveProductResponseListenerCb, &request, 0);
	CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus)); 									
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Get Message Request with valid parameters"));

	test_cmdc_free_reserve_product_request(&request.request_tag.reserveProduct);
	test_cmdc_sem_lock(0);
	
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


const char *greserveProductTestCaseNames[] = 
{

    "REQ WITH ILLEGAL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                 		/*1*/                                 
    "REQ BEFORE SERVER LOC SET",                            	/*2*/
    "REQ WITH INVALID REQ TYPE",                            	/*3*/
    "REQ WITH ILLEGAL PROFILE ID",                          	/*4*/
    "REQ WITH ILLEGAL PROPOSAL PRODUCT ID",         /*5*/
    "REQ WITH ILLEGAL PRICE",			                				/*6*/
    "REQ WITH VALID PARAMS"											/*7*/
};

const CU_TestFunc greserveProductTestsArr[] = 
{
    test_cmdc_request_reserveProduct_Send_illegal_Params,									/*0*/
    test_cmdc_request_reserveProduct_RequestBeforeCmdcInit,								/*1*/  
    test_cmdc_request_reserveProduct_RequestBeforeServerLocSet,						/*2*/
    test_cmdc_request_reserveProduct_SetNoRequestType,										/*3*/
    test_cmdc_request_reserveProduct_SetIllegalProfileID,										/*4*/
    test_cmdc_request_reserveProduct_SetIllegalProductProposalId,						/*5*/
    test_cmdc_request_reserveProduct_SetIllegalPrice,												/*6*/
    test_cmdc_request_reserveProduct_Success															/*7*/
};

CU_ErrorCode test_cmdc_add_test_suite_reserve_product(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_reserve_product"));

    lMax = sizeof(greserveProductTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, greserveProductTestCaseNames[lCount], greserveProductTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }    
    }
   
    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}



