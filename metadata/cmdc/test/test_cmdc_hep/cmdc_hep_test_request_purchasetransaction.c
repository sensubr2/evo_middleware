#include "cmdc_hep_test.h"


extern CMDC_HEP_API_ClientHandle_t  g_cmdc_hep_client_handle;
extern SYSTEM_STATUS               cmdc_hep_response_status_flag;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;
extern SYSTEMLANG_ISO639           cmdc_hep_default_lang;

static void cmdc_hep_test_request_purchaseTransaction_using_encoding(void);

static void cmdc_hep_test_request_purchaseTransaction_reInsertingIntProperty(void);

static void cmdc_hep_test_request_purchaseTransaction_multipleOfferObjects(void);

static void cmdc_hep_test_request_purchaseTransaction_withoutSettingServerInfo(void);

static void cmdc_hep_test_request_purchaseTransaction_withoutSettingDeviceInfo(void);
#if 0
static void verifyPurchaseObject1(CMDC_HEP_API_ObjectHandle_t objHdl);
static void verifyPurchaseObject2(CMDC_HEP_API_ObjectHandle_t objHdl);
#endif
static void  cmdc_hep_test_request_purchaseTransaction_withoutSettingServerInfo(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle ={0};
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;
    char* string = "123456";
    char* string1 = "NEW_PRICE";
    SYSTEMSTRING_Handle offerIdHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle monetoryTypeHandle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                price = 100,
                            promotion_price = 60;
    uint32_t                expiration_date = 7678688;
                            

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseTransaction_withoutSettingServerInfo"));

    cmdc_hep_test_init_withInvalidServerInfo();

    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &offerIdHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &monetoryTypeHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option's property - Offer Id
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                          1,
                                          &offerIdHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,//num of elements in array
                                       &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                        1,
                                         &price);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

     status = CMDC_HEP_API_Create_Object(request_handle,
                                             lPurchaseOption_handle,
                                             CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                             1,//num of elements in array
                                             &lmonetory_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                          1,
                                          &monetoryTypeHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                          1,
                                         &promotion_price);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION,
                                          1,
                                          &expiration_date);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(offerIdHandle);
    (void)SYSTEMSTRING_Destroy(monetoryTypeHandle);
    
    cmdc_hep_test_mem_check_end();
    
    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseTransaction_withoutSettingServerInfo : Exit");
}

static void cmdc_hep_test_request_purchaseTransaction_withoutSettingDeviceInfo(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseTransaction_withoutSettingDeviceInfo"));

    cmdc_hep_test_init_withInvalidDeviceInfo();

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();
    
    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseTransaction_withoutSettingDeviceInfo : Exit");
}

static void  cmdc_hep_test_request_purchaseTransaction_using_encoding()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle ={0};
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;
    char* string = "789101";
    char* string1 = "NEW_PRICE";
    SYSTEMSTRING_Handle offerIdHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle monetoryTypeHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint32_t                price = 100,
                            promotion_price = 60;
    uint32_t                expiration_date = 7678688;
                            

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseTransaction_using_encoding"));

    cmdc_hep_test_init_all();

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &offerIdHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &monetoryTypeHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option's property - Offer Id
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                          1,
                                          &offerIdHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,//num of elements in array
                                       &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                        1,
                                         &price);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

     status = CMDC_HEP_API_Create_Object(request_handle,
                                             lPurchaseOption_handle,
                                             CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                             1,//num of elements in array
                                             &lmonetory_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                          1,
                                          &monetoryTypeHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                          1,
                                         &promotion_price);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION,
                                          1,
                                          &expiration_date);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);
#if 0
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        uint32_t numElmts = 0U;
        CMDC_HEP_API_ObjectHandle_t values[2] = {0U};

        status = CMDC_HEP_API_Get_PropertyCount(g_cmdc_hep_response_handle,
                                               CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_RESPONSE_OBJECT_PURCHASE_TRANSACTION,
                                               &numElmts);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
        CU_ASSERT_EQUAL(2, numElmts);

        status = CMDC_HEP_API_Get_PropertyObject(g_cmdc_hep_response_handle,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_RESPONSE_OBJECT_PURCHASE_TRANSACTION,
                                                0U,
                                                &numElmts,
                                                values);
        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
        CU_ASSERT_EQUAL(2, numElmts);

        verifyPurchaseObject1(values[0]);
        verifyPurchaseObject2(values[1]);

    }
#endif
    (void)SYSTEMSTRING_Destroy(offerIdHandle);
    (void)SYSTEMSTRING_Destroy(monetoryTypeHandle);

    status = CMDC_HEP_API_DestroyResponse(g_cmdc_hep_response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseTransaction_using_encoding : Exit");
}
#if 0
static void verifyPurchaseObject1(CMDC_HEP_API_ObjectHandle_t objHdl)
{

    uint32_t num_string = 1U;
    SYSTEMSTRING_Handle strHandle;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "545185");

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_PURCHASE_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "ff3bef32-2e5c-4d3a-a0b6-744913ca4da7");



}

static void verifyPurchaseObject2(CMDC_HEP_API_ObjectHandle_t objHdl)
{

    uint32_t num_string = 1U;
    SYSTEMSTRING_Handle strHandle;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "985411");

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_PURCHASE_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "adc45fc2-975c-4dc4-5936-74d593ca23ac");

}
#endif
static void  cmdc_hep_test_request_purchaseTransaction_reInsertingIntProperty()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle ={0};
    char* string = "123456";
    char* string1 = "NEW_PRICE";
    SYSTEMSTRING_Handle offerIdHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle monetoryTypeHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint32_t                price1 = 100,
                            price2 = 150,
                            promotion_price = 60;
    uint32_t                expiration_date = 7678688;
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseTransaction_reInsertingIntProperty"));

    cmdc_hep_test_init_all();

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &offerIdHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &monetoryTypeHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option's property - Offer Id
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                          1,
                                          &offerIdHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,//num of elements in array
                                       &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                        1,
                                         &price1);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                        1,
                                         &price2);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

     status = CMDC_HEP_API_Create_Object(request_handle,
                                             lPurchaseOption_handle,
                                             CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                             1,//num of elements in array
                                             &lmonetory_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                          1,
                                          &monetoryTypeHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                          1,
                                         &promotion_price);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION,
                                          1,
                                          &expiration_date);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(offerIdHandle);
    (void)SYSTEMSTRING_Destroy(monetoryTypeHandle);
    
    cmdc_hep_test_mem_check_end();
    
    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseTransaction_reInsertingIntProperty : Exit");
}

static void  cmdc_hep_test_request_purchaseTransaction_multipleOfferObjects(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle[2];
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle ={0};
    char* string = "123456";
    char* string2 = "978897";
    char* string1 = "NEW_PRICE";
    SYSTEMSTRING_Handle offerIdHandle_1 = SYSTEMSTRING_NULL_HANDLE,
                        offerIdHandle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle monetoryTypeHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint32_t                price = 100,
                            promotion_price = 60;
    uint32_t                expiration_date = 7678688;
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_purchaseTransaction_multipleOfferObjects"));

    cmdc_hep_test_init_all();

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &offerIdHandle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string2, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &offerIdHandle_2) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    else if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, true, &monetoryTypeHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /* Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    printf("creating offer object with elements 2\n");
    //Encode Purchase Option's property - Offer Id
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        2,
                                        (CMDC_HEP_API_ObjectHandle_t *)&lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lOffer_handle[0],
                                          CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                          1,
                                          &offerIdHandle_1);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lOffer_handle[1],
                                          CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                          1,
                                          &offerIdHandle_2);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,//num of elements in array
                                       &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                        1,
                                         &price);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

     status = CMDC_HEP_API_Create_Object(request_handle,
                                             lPurchaseOption_handle,
                                             CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                             1,//num of elements in array
                                             &lmonetory_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Set_String(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                          1,
                                          &monetoryTypeHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                          1,
                                         &promotion_price);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    status = CMDC_HEP_API_Set_Integer(lmonetory_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION,
                                          1,
                                          &expiration_date);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(offerIdHandle_1);
    (void)SYSTEMSTRING_Destroy(offerIdHandle_2);
    (void)SYSTEMSTRING_Destroy(monetoryTypeHandle);
    
    cmdc_hep_test_mem_check_end();
    
    cmdc_hep_test_destroy_all();
    
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_purchaseTransaction_multipleOfferObjects : Exit");
}


static const char *fTestCaseNames[] =
{
    "PURCHASE TRANSACTION REQUEST WITHOUT SETTING SERVER INFO",
    "PURCHASE TRANSACTION REQUEST WITHOUT SETTING DEVICE INFO",
    "PURCHASE TRANSACTION REQUEST WITH CMDC_HEP_ENCODE APIS WITH DESCRIPTION",
    "PURCHASE TRANSACTION REQUEST WITH REINSERTING INTEGER PROPERTY ",
    "PURCHASE TRANSACTION REQUEST WITH MULTIPLE OFFER OBJECTS "
};

static const CU_TestFunc fPurchaseTransactionTestsArr[] =
{
    cmdc_hep_test_request_purchaseTransaction_withoutSettingServerInfo,
    cmdc_hep_test_request_purchaseTransaction_withoutSettingDeviceInfo,
    cmdc_hep_test_request_purchaseTransaction_using_encoding,
    cmdc_hep_test_request_purchaseTransaction_reInsertingIntProperty,
    cmdc_hep_test_request_purchaseTransaction_multipleOfferObjects
};

CU_ErrorCode cmdc_hep_test_add_test_suite_purchasetransaction_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_purchasetransaction_request"));

    lMax = sizeof(fTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test(pSuite, fTestCaseNames[lCount], fPurchaseTransactionTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

