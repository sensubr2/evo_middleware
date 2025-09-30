#include "cmdc_hep_test.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern SYSTEM_STATUS                     cmdc_hep_response_status_flag;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;

static void cmdc_hep_test_create_purchaseHistory_success(void);
static void verifyPurchaseHistoryResponseObj0(CMDC_HEP_API_ObjectHandle_t objHdl);
static void verifyPurchaseHistoryResponseObj1(CMDC_HEP_API_ObjectHandle_t objHdl);
static void verifyPurchaseHistoryRecordDevObj(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseHistoryRecordBundleOfferObj(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseHistoryRecordPaymentInfoObj(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyPurchaseHistoryMetadataObj0(CMDC_HEP_API_ObjectHandle_t objHandle);
static void verifyItemObjectforPurchaseHistory(CMDC_HEP_API_ObjectHandle_t objHdl);

static void* test_hep_AllocMem(uint32_t size)
{
    return ((void *)malloc(size));
}

static SYSTEM_STATUS test_hep_FreeMem(void *ptr)
{
    free(ptr);
    return CMDC_HEP_API_STATUS_OK;
}

static void verifyItemObjectforPurchaseHistory(CMDC_HEP_API_ObjectHandle_t objHdl)
{
    SYSTEM_STATUS               status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryrecordObj[2] = {0U};
    SYSTEMSTRING_Handle         strHandle;
    uint32_t                    numBool = 1U, num_string = 1U, num_int = 1;
    uint32_t                    num_purchase_rec = 0, total_purchase_rec = 0, required_bytes = 0;
    uint32_t                    numPurchaseHistoryObj = 1U;
    CMDC_HEP_API_BooleanType_t  firstPage = 0, lastPage = 0;

    num_string = 1U;
    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_S_HOUSEHOLD_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "123456");

    num_int = 1;
    status = CMDC_HEP_API_Get_PropertyInt(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_NUM_PURCHASE_RECORDS,
                                       0U,
                                       &num_int,
                                       &num_purchase_rec);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(2, num_purchase_rec);

    num_int = 1;
    status = CMDC_HEP_API_Get_PropertyInt(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_TOTAL_PURCHASE_RECORDS,
                                       0U,
                                       &num_int,
                                       &total_purchase_rec);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(2, total_purchase_rec);

    numBool = 1U;
    status = CMDC_HEP_API_Get_PropertyBool(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_B_FIRST_PAGE,
                                       0U,
                                       &numBool,
                                       &firstPage);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_TRUE, firstPage);

    numBool = 1U;
    status = CMDC_HEP_API_Get_PropertyBool(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_B_LAST_PAGE,
                                       0U,
                                       &numBool,
                                       &lastPage);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_TRUE, lastPage);

    num_int = 1;
    status = CMDC_HEP_API_Get_PropertyInt(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_REQUIRED_BYTES,
                                       0U,
                                       &num_int,
                                       &required_bytes);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1204, required_bytes);


    /*purchase history objects*/

    status = CMDC_HEP_API_Get_PropertyCount(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT_PURCHASE_RECORD,
                                        &numPurchaseHistoryObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(2, numPurchaseHistoryObj);

    numPurchaseHistoryObj = 2;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT_PURCHASE_RECORD,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        purchaseHistoryrecordObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(2, numPurchaseHistoryObj);

    verifyPurchaseHistoryResponseObj0(purchaseHistoryrecordObj[0]);
    verifyPurchaseHistoryResponseObj1(purchaseHistoryrecordObj[1]);
}

static void verifyPurchaseHistoryResponseObj0(CMDC_HEP_API_ObjectHandle_t objHdl)
{
    SYSTEM_STATUS               status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordDevObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordBundleOfferObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordPurchaseOptionObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistorymetadatObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordPaymentObj = {0U};
    SYSTEMSTRING_Handle         strHandle;
    SYSTEMTIME_TIMEDATE         timeVal = 0U;
    uint32_t                    num_string = 1U, num_int = 1;
    uint32_t                    numPurchaseHistoryObj = 1U, record_status = 0;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PURCHASE_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "3faf6320-c3c9-4060-849b-3caf922f93ac");

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "18556");

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_BILLING_RECORD,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "biilingRecord");

    num_int = 1;
    status = CMDC_HEP_API_Get_PropertyInt(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_I_RECORD_STATUS,
                                       0U,
                                       &num_int,
                                       &record_status);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, record_status);


    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PRICE,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "9.99");

    timeVal = 0U;
    num_string = 1U;
    status = CMDC_HEP_API_Create_PropertyTime(objHdl,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_SYSTIME_PURCHASE_DATE,
                                              0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);
    //CU_ASSERT_EQUAL(1385890200, timeVal);


    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_DEVICE,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordDevObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryRecordDevObj(purchaseHistoryRecordDevObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_OFFER_BUNDLE,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordBundleOfferObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryRecordBundleOfferObj(purchaseHistoryRecordBundleOfferObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_OPTION,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordPurchaseOptionObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PAYMENT_INFO,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordPaymentObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryRecordPaymentInfoObj(purchaseHistoryRecordPaymentObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_METADATA,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistorymetadatObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryMetadataObj0(purchaseHistorymetadatObj);

}

static void verifyPurchaseHistoryResponseObj1(CMDC_HEP_API_ObjectHandle_t objHdl)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordDevObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordBundleOfferObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordPurchaseOptionObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistorymetadatObj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistoryRecordPaymentObj = {0U};
    SYSTEMSTRING_Handle         strHandle;
    SYSTEMTIME_TIMEDATE         timeVal = 0U;
    uint32_t                    num_string = 1U, num_int = 1;
    uint32_t                    numPurchaseHistoryObj = 1U;
    uint32_t                    record_status = 0;
    
    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PURCHASE_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "3faf6320-c3c9-4060-849b-3caf922f93ac");

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "18556");

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_BILLING_RECORD,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "biilingRecord");

    num_int = 1;
    status = CMDC_HEP_API_Get_PropertyInt(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_I_RECORD_STATUS,
                                       0U,
                                       &num_int,
                                       &record_status);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, record_status);


    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PRICE,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "100.00");

    timeVal = 0U;
    num_string = 1U;
    status = CMDC_HEP_API_Create_PropertyTime(objHdl,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_SYSTIME_PURCHASE_DATE,
                                              0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);
    //CU_ASSERT_EQUAL(1385890200, timeVal);


    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_DEVICE,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordDevObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryRecordDevObj(purchaseHistoryRecordDevObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_OFFER_BUNDLE,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordBundleOfferObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryRecordBundleOfferObj(purchaseHistoryRecordBundleOfferObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_OPTION,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordPurchaseOptionObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PAYMENT_INFO,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistoryRecordPaymentObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryRecordPaymentInfoObj(purchaseHistoryRecordPaymentObj);

    numPurchaseHistoryObj = 1;
    status = CMDC_HEP_API_Get_PropertyObject(objHdl,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_METADATA,
                                        0U,
                                        &numPurchaseHistoryObj,
                                        &purchaseHistorymetadatObj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numPurchaseHistoryObj);

    verifyPurchaseHistoryMetadataObj0(purchaseHistorymetadatObj);
}

static void verifyPurchaseHistoryRecordDevObj(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint32_t                    numInt = 1U, intValue = 0U;

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_S_DEVICE_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "87541253");

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_I_DEVICE_ID_TYPE,
                                                 0U,
                                                 &numInt,
                                                 &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(2, intValue);
}

static void verifyPurchaseHistoryRecordBundleOfferObj(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_OFFER_BUNDLE_S_OFFER_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "18556");
}

static void verifyPurchaseHistoryRecordPaymentInfoObj(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    uint32_t                    num_string  = 1U;
    SYSTEMSTRING_Handle         strHandle;
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint32_t                    numInt = 1U, intValue = 0U;

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PAYMENT_INFO_S_METADATA,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "payment_metadata");

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PAYMENT_INFO_I_PAYMENT_TYPE,
                                                 0U,
                                                 &numInt,
                                                 &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, intValue);
}

static void cmdc_hep_test_create_purchaseHistory_success(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info1, filter_info2, filter_info3, filter_info4, filter_info5 ;
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 offerStr1[] = "5989";
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    CMDC_HEP_API_Sort_Info_t                sort_info1;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_purchaseHistory_success"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Configure request */
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle, 
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offer_id"));
    }
    else
    {
        /* Setting filter params */
        filter_info1.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info1.num_of_values = 1;
        filter_info1.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info1.value.str_handle[0] = str_handle_1;

        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info1);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    }
    
    /* Setting filter params */
    filter_info2.filter_param_id = CMDC_HEP_API_FILTER_I_PURCHASE_STATUS;
    filter_info2.num_of_values = 1;
    filter_info2.value.int_value = test_hep_AllocMem(1 * sizeof(uint32_t));
    filter_info2.value.int_value[0] = CMDC_HEP_API_PURCHASE_STATUS_ALL;

    status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info2);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    filter_info3.filter_param_id = CMDC_HEP_API_FILTER_I_EXPIRATION_STATUS;
    filter_info3.num_of_values = 1;
    filter_info3.value.int_value = test_hep_AllocMem(1 * sizeof(uint32_t));
    filter_info3.value.int_value[0] = CMDC_HEP_API_EXPIRATION_STATUS_ALL;

    status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info3);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    filter_info4.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_NUM;
    filter_info4.num_of_values = 1;
    filter_info4.value.int_value = test_hep_AllocMem(1 * sizeof(uint32_t));
    filter_info4.value.int_value[0] = 2;

    status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info4);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    filter_info5.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_SIZE;
    filter_info5.num_of_values = 1;
    filter_info5.value.int_value = test_hep_AllocMem(1 * sizeof(uint32_t));
    filter_info5.value.int_value[0] = 10;

    status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info5);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Setting Sort parameters */
    sort_info1.sort_criteria = CMDC_HEP_API_SORT_TYPE_PURCHASE_DATE;
    sort_info1.sort_direction = CMDC_HEP_API_SORT_DIRECTION_ASCENDING;
    sort_info1.num_of_values = 0;
    
    status = CMDC_HEP_API_Set_SortParam(request_handle, &sort_info1);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Perform the request */
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        verifyItemObjectforPurchaseHistory(g_cmdc_hep_response_handle);
    }
    else
    {
        cmdc_hep_test_destroy_error_response();
    }

    (void)SYSTEMSTRING_Destroy(str_handle_1);
    test_hep_FreeMem(filter_info1.value.str_handle);

    test_hep_FreeMem(filter_info2.value.int_value);
    test_hep_FreeMem(filter_info3.value.int_value);
    test_hep_FreeMem(filter_info4.value.int_value);
    test_hep_FreeMem(filter_info5.value.int_value);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_DestroyResponse(g_cmdc_hep_response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_purchaseHistory_success : Exit");
}

static void verifyPurchaseHistoryMetadataObj0(CMDC_HEP_API_ObjectHandle_t objHandle)
{
    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t purchaseHistorymetadataProp1Obj = {0U};
    CMDC_HEP_API_ObjectHandle_t purchaseHistorymetadatProp2Obj = {0U};
    SYSTEMSTRING_Handle strHandle;
    SYSTEMTIME_TIMEDATE timeVal = 0U;
    uint32_t                    num_string  = 1U;
    uint32_t                    numInt = 1U, intValue = 0U;
    uint32_t                    numRecords = 1;

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_DISPLAY_PRICE,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "9.99");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PURCHASED_ENTITY,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "purchasedEntity");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_NAME,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Channel Name");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_DESCRIPTION,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "About the channel");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_ASSET_TITLE,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "Movie Name");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PROFILE_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "profileId");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_CONTENT_ID,
                                       0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "contentId");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_SMS_ID,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "1");

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_AUTHORIZATION_TYPE,
                                       0U,
                                                 &numInt,
                                                 &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, intValue);

    lStatus = CMDC_HEP_API_Get_PropertyInt(objHandle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_PURCHASE_STATUS,
                                                 0U,
                                                 &numInt,
                                                 &intValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, intValue);
    
    timeVal = 0U;
    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyTime(objHandle,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_SYSTIME_START_DATE,
                                       0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1008581447, timeVal);

    timeVal = 0U;
    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyTime(objHandle,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_SYSTIME_END_DATE,
                                       0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1329471047, timeVal);


    numRecords = 1U;
    lStatus = CMDC_HEP_API_Get_PropertyObject(objHandle,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT_METADATA_EXTENDED,
                                        0U,
                                        &numRecords,
                                        &purchaseHistorymetadataProp1Obj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numRecords);

    numRecords = 1U;
    lStatus = CMDC_HEP_API_Get_PropertyObject(purchaseHistorymetadataProp1Obj,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT_EXTENDED_PROPERTY,
                                        0U,
                                        &numRecords,
                                        &purchaseHistorymetadatProp2Obj);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, numRecords);

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(purchaseHistorymetadatProp2Obj,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_PROPPERTY_S_NAME,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "property_name");

    num_string = 1U;
    lStatus = CMDC_HEP_API_Create_PropertyString(purchaseHistorymetadatProp2Obj,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_EXTENDED_PROPPERTY_S_VALUE,
                                                 0U,
                                                 &num_string,
                                                 &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "property_value");
}

static const char *fTestCaseNames[] =
{
    "SUCCESSFUL EXECUTION OF PURCHASE HISTORY"
};

static const CU_TestFunc fPurHistoryCheckTestsArr[] =
{
    cmdc_hep_test_create_purchaseHistory_success
};

CU_ErrorCode cmdc_hep_test_add_test_suite_purchasehistory_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_purchasehistory_request"));

    lMax = sizeof(fTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, fTestCaseNames[lCount], fPurHistoryCheckTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

