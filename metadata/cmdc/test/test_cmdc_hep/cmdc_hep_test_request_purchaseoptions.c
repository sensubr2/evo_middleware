#include "cmdc_hep_test.h"


extern CMDC_HEP_API_ClientHandle_t  g_cmdc_hep_client_handle;
extern SYSTEM_STATUS               cmdc_hep_response_status_flag;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;

static void cmdc_hep_test_request_purchaseOptions_using_encoding(void);

static void cmdc_hep_test_request_purchaseOptions_reInsertingProperty(void);

static void cmdc_hep_test_request_purchaseOptions_BeforeHepInit(void);

static void cmdc_hep_test_request_purchaseOptions_destroyReqBeforeresponse(void);

static void verifyPurchaseInfoProperties(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseOptionObject1(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseOptionObject2(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseOptionObject3(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseOptionObject4(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyChildOffers(CMDC_HEP_API_ObjectHandle_t objHandle);


static void cmdc_hep_test_request_purchaseOptions_BeforeHepInit(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t    request_handle = 2;
    CMDC_HEP_API_ObjectHandle_t     lObject_handle ;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseOptions_BeforeHepInit"));

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_ROOT_OBJECT,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseOptions_BeforeHepInit : Exit");
}


static void  cmdc_hep_test_request_purchaseOptions_using_encoding()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    char* string1 = "127095";
    char* string2 = "682481";
    SYSTEMSTRING_Handle sysStrHandle_1[2] ;
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseOptions_using_encoding"));

    cmdc_hep_test_init_all();

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_1[0]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string2, (uint16_t)strlen((char *)string2), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_1[1]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_ROOT_OBJECT,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option's property - Offer Id
    status = CMDC_HEP_API_Set_String(lObject_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_OFFERID,
                                     2,
                                     sysStrHandle_1);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
        uint32_t                    num_string  = 1U, numInfo = 0U;
        uint32_t                    numPurchaseOptions = 0U;
        SYSTEMSTRING_Handle         strHandle;
        CMDC_HEP_API_ObjectHandle_t infoObjects = 0U;
        CMDC_HEP_API_ObjectHandle_t purchaseOptionObj[10] = {0U};

        /*purchase option response*/

        lStatus = CMDC_HEP_API_Create_PropertyString(g_cmdc_hep_response_handle,
                                                     CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,
                                                     0U,
                                                     &num_string,
                                                     &strHandle);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
        CU_ASSERT_EQUAL(1, num_string);
        assert_systemString(strHandle, "41394644363445313243");

        /*purchase info object*/

       lStatus = CMDC_HEP_API_Get_PropertyCount(g_cmdc_hep_response_handle,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_RESPONSE_OBJECT_PURCHASE_INFO,
                                                &numInfo);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
        CU_ASSERT_EQUAL(1, numInfo);

        lStatus = CMDC_HEP_API_Get_PropertyObject(g_cmdc_hep_response_handle,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTIONS_RESPONSE_OBJECT_PURCHASE_INFO,
                                                0U,
                                                &numInfo,
                                                &infoObjects);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
        CU_ASSERT_EQUAL(1, numInfo);

        verifyPurchaseInfoProperties(infoObjects);

        /*purchase option objects*/

       lStatus = CMDC_HEP_API_Get_PropertyCount(infoObjects,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_OBJECT_PURCHASE_OPTION,
                                                &numPurchaseOptions);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
        CU_ASSERT_EQUAL(4, numPurchaseOptions);

        lStatus = CMDC_HEP_API_Get_PropertyObject(infoObjects,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_OBJECT_PURCHASE_OPTION,
                                                0U,
                                                &numPurchaseOptions,
                                                purchaseOptionObj);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
        CU_ASSERT_EQUAL(4, numPurchaseOptions);
        num_string = 1U;

        verifyPurchaseOptionObject1(purchaseOptionObj[0]);
        verifyPurchaseOptionObject2(purchaseOptionObj[1]);
        verifyPurchaseOptionObject3(purchaseOptionObj[2]);
        verifyPurchaseOptionObject4(purchaseOptionObj[3]);

    }

    status = CMDC_HEP_API_DestroyRequest(request_handle);

    status = CMDC_HEP_API_DestroyResponse(g_cmdc_hep_response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(sysStrHandle_1[0]);
    (void)SYSTEMSTRING_Destroy(sysStrHandle_1[1]);
    
    cmdc_hep_test_mem_check_end();
    
    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseOptions_using_encoding : Exit");

}

static void  cmdc_hep_test_request_purchaseOptions_reInsertingProperty()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    char* string1 = "456890";
    char* string2 = "245689";
    char* string3 = "347891";
    SYSTEMSTRING_Handle sysStrHandle_1[2], sysStrHandle_2 ;
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseOptions_reInsertingProperty"));

    cmdc_hep_test_init_all();

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_1[0]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string2, (uint16_t)strlen((char *)string2), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_1[1]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string3, (uint16_t)strlen((char *)string2), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_2) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_ROOT_OBJECT,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Encode Purchase Option's property - Offer Id */
    status = CMDC_HEP_API_Set_String(lObject_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_OFFERID,
                                     1,
                                     &sysStrHandle_2);

    /* Encode Purchase Option's property - 2 Offer Id's */
    status = CMDC_HEP_API_Set_String(lObject_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_OFFERID,
                                     2,
                                     sysStrHandle_1);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    sleep(1);

    (void)SYSTEMSTRING_Destroy(sysStrHandle_1[0]);
    (void)SYSTEMSTRING_Destroy(sysStrHandle_1[1]);
    (void)SYSTEMSTRING_Destroy(sysStrHandle_2);
    
    CMDC_HEP_API_DestroyRequest(request_handle);

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseOptions_reInsertingProperty : Exit");

}

static void cmdc_hep_test_request_purchaseOptions_destroyReqBeforeresponse(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    char* string1 = "127095";
    char* string2 = "682481";
    SYSTEMSTRING_Handle sysStrHandle_1[2] ;
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseOptions_destroyReqBeforeresponse"));

    cmdc_hep_test_init_all();

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_1[0]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string2, (uint16_t)strlen((char *)string2), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &sysStrHandle_1[1]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_ROOT_OBJECT,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option's property - Offer Id
    status = CMDC_HEP_API_Set_String(lObject_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_OFFERID,
                                     2,
                                     sysStrHandle_1);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Destroy the Request*/
    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    (void)SYSTEMSTRING_Destroy(sysStrHandle_1[0]);
    (void)SYSTEMSTRING_Destroy(sysStrHandle_1[1]);
    
    cmdc_hep_test_mem_check_end();
    
    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseOptions_destroyReqBeforeresponse : Exit");

}

void    verifyPurchaseInfoProperties(CMDC_HEP_API_ObjectHandle_t objHandle)
{

    uint32_t                    num_string  = 1U, numBool = 1U;
    SYSTEMSTRING_Handle         strHandle;
    CMDC_HEP_API_BooleanType_t  boolValue   = CMDC_HEP_API_BOOLEAN_UNDEF;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;

    lStatus = CMDC_HEP_API_Get_PropertyBool(objHandle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_B_AUTHORIZED,
                                           0U,
                                           &numBool,
                                           &boolValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numBool);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_FALSE, boolValue);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_INFO_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "12505");

}

void verifyPurchaseOptionObject1(CMDC_HEP_API_ObjectHandle_t objHandle)
{

    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint32_t                    numInt = 1U, intValue = 0U;
    uint32_t                    numSwapOffr = 0U, numOffertoSwap = 0U;
    CMDC_HEP_API_ObjectHandle_t swapOfferObject = 0U;
    CMDC_HEP_API_ObjectHandle_t offerToSwap[2] = {0U};

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "12345");

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(3, intValue);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_UID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "541632ed-3f65-4337-9e31-296aa1ec75c5");

    /*swap offer object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_OFFER_SWAP,
                                            &numSwapOffr);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numSwapOffr);

    lStatus = CMDC_HEP_API_Get_PropertyObject(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_OFFER_SWAP,
                                            0U,
                                            &numSwapOffr,
                                            &swapOfferObject);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numSwapOffr);

    /*offer to swap object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(swapOfferObject,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_SWAP_OBJECT_OFFER_TO_SWAP,
                                            &numOffertoSwap);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(2, numOffertoSwap);

    lStatus = CMDC_HEP_API_Get_PropertyObject(swapOfferObject,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_SWAP_OBJECT_OFFER_TO_SWAP,
                                            0U,
                                            &numOffertoSwap,
                                            offerToSwap);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(2, numOffertoSwap);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToSwap[0],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "667");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToSwap[0],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 1");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToSwap[1],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "668");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToSwap[1],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_SWAP_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 2");
}


void verifyPurchaseOptionObject2(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint32_t                    numInt = 1U, intValue = 0U;
    CMDC_HEP_API_ObjectHandle_t bundleReselectObject = 0U;
    CMDC_HEP_API_ObjectHandle_t offerToReselect[2] = {0U};
    uint32_t                    numOfferReselect = 0U, numBundleReselect = 0U;;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "12345");

    numInt = 1U;

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(5, intValue);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_UID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "541632ed-3f65-4337-9e31-296aa1ec75c6");

    /*bundleReselect object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_BUNDLE_RESELECT,
                                            &numBundleReselect);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numBundleReselect);

    lStatus = CMDC_HEP_API_Get_PropertyObject(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_BUNDLE_RESELECT,
                                            0U,
                                            &numBundleReselect,
                                            &bundleReselectObject);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numBundleReselect);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(bundleReselectObject,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_S_BUNDLE_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "6785");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(bundleReselectObject,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_S_BUNDLE_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport package bundle");

    /*offer to reselect object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(bundleReselectObject,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_OBJECT_OFFER_TO_RESELECT,
                                            &numOfferReselect);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(2, numOfferReselect);

    lStatus = CMDC_HEP_API_Get_PropertyObject(bundleReselectObject,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_BUNDLE_RESELECT_OBJECT_OFFER_TO_RESELECT,
                                            0U,
                                            &numOfferReselect,
                                            offerToReselect);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(2, numOfferReselect);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToReselect[0],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "4444");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToReselect[0],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 1");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToReselect[1],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "55555");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(offerToReselect[1],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_TO_RESELECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 2");



}

void verifyPurchaseOptionObject3(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint32_t                    numInt = 1U, intValue = 0U;
    CMDC_HEP_API_ObjectHandle_t newBundleObject = 0U;
    uint32_t                    numnewBundle = 0U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "12345");

    numInt = 1U;

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(7, intValue);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_UID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "541632ed-3f65-4337-9e31-296aa1ec75c7");

    /*New Bundle object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_BUNDLE_NEW,
                                            &numnewBundle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numnewBundle);

    lStatus = CMDC_HEP_API_Get_PropertyObject(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_BUNDLE_NEW,
                                            0U,
                                            &numnewBundle,
                                            &newBundleObject);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numnewBundle);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(newBundleObject,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_S_BUNDLE_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "9876");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(newBundleObject,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_S_BUNDLE_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Advanced sport package bundle");


   lStatus = CMDC_HEP_API_Get_PropertyInt(newBundleObject,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_I_BUNDLE_PRICE,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(5, intValue);

    lStatus = CMDC_HEP_API_Get_PropertyInt(newBundleObject,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_I_RETENTION_PERIOD,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(30, intValue);

    lStatus = CMDC_HEP_API_Get_PropertyInt(newBundleObject,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_I_SELECT_CHILD_OFFER_NUM,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(6, intValue);

    verifyChildOffers(newBundleObject);
}

void verifyChildOffers(CMDC_HEP_API_ObjectHandle_t objHandle)
{

    CMDC_HEP_API_ObjectHandle_t ChildofferObject[6] = {0U};
    uint32_t                    numChildOffer = 0U;;
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;

    /*child offer object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_OBJECT_CHILD_OFFER,
                                            &numChildOffer);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(6, numChildOffer);

    lStatus = CMDC_HEP_API_Get_PropertyObject(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_BUNDLE_NEW_OBJECT_CHILD_OFFER,
                                            0U,
                                            &numChildOffer,
                                            ChildofferObject);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(6, numChildOffer);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[0],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "1111");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[0],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 1");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[1],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "2222");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[1],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 2");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[2],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "6666");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[2],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 3");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[3],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "7777");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[3],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 4");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[4],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "8888");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[4],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 5");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[5],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "9999");

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(ChildofferObject[5],
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHILD_OFFER_OBJECT_S_OFFER_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Sport Channel 6");

}

void verifyPurchaseOptionObject4(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint32_t                    numInt = 1U, intValue = 0U;
    CMDC_HEP_API_ObjectHandle_t monetaryObject = 0U;
    uint32_t                    numMonetary = 0U;
    SYSTEMTIME_TIMEDATE         timeVal = 0U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "12345");

    numInt = 1U;

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(7, intValue);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_S_UID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "541632ed-3f65-4337-9e31-296aa1ec75c7");

    /*monetary object*/

   lStatus = CMDC_HEP_API_Get_PropertyCount(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_OFFER_MONETARY,
                                            &numMonetary);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numMonetary);

    lStatus = CMDC_HEP_API_Get_PropertyObject(objHandle,
                                            CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OPTION_OBJECT_PURCHASE_OFFER_MONETARY,
                                            0U,
                                            &numMonetary,
                                            &monetaryObject);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numMonetary);

    num_string = 1U;

    lStatus = CMDC_HEP_API_Create_PropertyString(monetaryObject,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_S_TYPE,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "DISCOUNT");

   lStatus = CMDC_HEP_API_Get_PropertyInt(monetaryObject,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_I_PROMOTION,
                                           0U,
                                           &numInt,
                                           &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numInt);
    CU_ASSERT_EQUAL(300, intValue);

    lStatus = CMDC_HEP_API_Create_PropertyTime(monetaryObject,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_OFFER_MONETARY_SYSTIME_EXPIRATION_DATE,
                                              0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    CU_ASSERT_EQUAL(timeVal, 1349083800);

}

static const char *fTestCaseNames[] =
{
    "PURCHASE TRANSACTION REQUEST WITHOUT HEP INIT",
    "PURCHASE TRANSACTION REQUEST WITH CMDC_HEP_ENCODE APIS WITH DESCRIPTION",
    "PURCHASE TRANSACTION REQUEST WITH - REINSERTING THE PROPERTY",
    "PURCHASE TRANSACTION REQUEST WITH - DESTROY REQUEST BEFORE RESPONSE"
};

static const CU_TestFunc fPurchaseOptionsTestsArr[] =
{
    cmdc_hep_test_request_purchaseOptions_BeforeHepInit,
    cmdc_hep_test_request_purchaseOptions_using_encoding,
    cmdc_hep_test_request_purchaseOptions_reInsertingProperty,
    cmdc_hep_test_request_purchaseOptions_destroyReqBeforeresponse,
};
CU_ErrorCode cmdc_hep_test_add_test_suite_purchaseoptions_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_purchaseoptions_request"));

    lMax = sizeof(fTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test(pSuite, fTestCaseNames[lCount], fPurchaseOptionsTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

