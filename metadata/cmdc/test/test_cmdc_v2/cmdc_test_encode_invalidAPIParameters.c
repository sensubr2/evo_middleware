#include "cmdc_test.h"
#include "test_cmdc_v2.h"
#include "cmdc_encoder_api.h"

static void cmdc_test_api_invalid_parameters(void);

static void cmdc_test_api_invalid_parameters(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t      lUnit = 1U;
    CMDC_API_Request_Handle lrequest_handle = (CMDC_API_Request_Handle)CMDC_API_INVALID_HANDLE;
    CMDC_API_DeviceInfo_t device_config_params = {CMDC_API_DEVICE_PROPERTY_LAST, 1, {.int_values = (uint32_t *)(&lUnit)}};
    CMDC_API_Request_Config_Params_t  configParam = {CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST, 0U, NULL, 20, cmdc_response_listener_Cb};
    CMDC_API_Client_Handle lClientHdl = 0U;
    SYSTEMLANG_ISO639           lLang;
    SYSTEMLOCATOR_Handle        llocatorHdl;
    xuint64_t                   lInt64;
    CMDC_API_Filter_Params_t filter_params;

/*Null req hdl*/
    lStatus = CMDC_API_Create_RequestHandle(123456, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*before init*/
    lStatus = CMDC_API_Create_RequestHandle(123456, &lrequest_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*invalid req hdl*/
    lStatus = CMDC_API_Configure_Request((CMDC_API_Client_Handle)CMDC_API_INVALID_HANDLE, CMDC_API_REQUEST_CONFIG_PARAMS, &configParam);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*before init */
    lStatus = CMDC_API_Get_PropertyCount((CMDC_API_Object_Handle)123, 1, &lrequest_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*valid init*/
    lStatus = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

/*invalid device Id type*/
    lStatus = CMDC_API_PB_SetDeviceInfo(1, &device_config_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*valid client register*/
    lStatus = CMDC_API_Register_Client("TEST", &lClientHdl);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

/*valid req hdl*/
    lStatus = CMDC_API_Create_RequestHandle(lClientHdl, &lrequest_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

/*INVALID config param name*/
    lStatus = CMDC_API_Configure_Request(lrequest_handle, CMDC_API_CONFIG_PARAM_END, &configParam);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*NULL config para,*/
    lStatus = CMDC_API_Configure_Request(lrequest_handle, CMDC_API_REQUEST_CONFIG_PARAMS, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*NULL object handle*/
    lStatus = CMDC_API_Create_Object(lrequest_handle, (CMDC_API_Encode_Object_Handle)123, 1, 1, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*parent handle is invalid*/
    lStatus = CMDC_API_Create_Object(lrequest_handle, CMDC_API_INVALID_OBJECT_HANDLE, 1, 1, (CMDC_API_Encode_Object_Handle *)1234);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*requesy handle is invalid*/
    lStatus = CMDC_API_Create_Object(CMDC_API_INVALID_HANDLE, (CMDC_API_Encode_Object_Handle)123, 1, 1, (CMDC_API_Encode_Object_Handle)1234);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*invalid parent handle*/
    lStatus = CMDC_API_Set_Integer(CMDC_API_INVALID_OBJECT_HANDLE, 1,1, &lUnit);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*null val*/
    lStatus = CMDC_API_Set_Integer((CMDC_API_Encode_Object_Handle)1234, 1,1, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*val = 0*/
    lStatus = CMDC_API_Set_Integer((CMDC_API_Encode_Object_Handle)1234, 1,0, &lUnit);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*invalid parent handle*/
    lStatus = CMDC_API_Set_Integer64(CMDC_API_INVALID_OBJECT_HANDLE, 1,1, (xuint64_t *)(&lUnit));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*null val*/
    lStatus = CMDC_API_Set_Integer64((CMDC_API_Encode_Object_Handle)1234, 1,1, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*invalid parent handle*/
    lStatus = CMDC_API_Set_String(CMDC_API_INVALID_OBJECT_HANDLE, 1,1, (SYSTEMSTRING_Handle *)(&lUnit));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*null val*/
    lStatus = CMDC_API_Set_String((CMDC_API_Encode_Object_Handle)1234, 1,1, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*Invalid req hadle*/
    filter_params = CMDC_API_FILTER_B_ADULT;

    lStatus = CMDC_API_Clear_Filter((CMDC_API_Request_Handle)CMDC_API_INVALID_HANDLE, 1U, &filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

/*invalid obj hdl*/
    lStatus = CMDC_API_Get_PropertyCount((CMDC_API_Object_Handle)0U, 1, &lUnit);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*Invalid num of elem*/
    lStatus = CMDC_API_Get_PropertyCount((CMDC_API_Object_Handle)123, 1, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*invalid obj hdl*/
    lUnit = 1U;
    CMDC_API_Boolean_Type_t boolValue;
    lStatus = CMDC_API_Get_PropertyBool((CMDC_API_Object_Handle)0U, 1, 0U, &lUnit, &boolValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num elems is NULL*/
    lStatus = CMDC_API_Get_PropertyBool((CMDC_API_Object_Handle)123, 1, 0U, NULL, &boolValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*values is NULL*/
    lStatus = CMDC_API_Get_PropertyBool((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num of elems = 0U*/
    lUnit = 0U;
    lStatus = CMDC_API_Get_PropertyBool((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &boolValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*invalid obj hdl*/
    lUnit = 1U;
    CMDC_API_Object_Handle objValue;
    lStatus = CMDC_API_Get_PropertyObject((CMDC_API_Object_Handle)0U, 1, 0U, &lUnit, &objValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num elems is NULL*/
    lStatus = CMDC_API_Get_PropertyObject((CMDC_API_Object_Handle)123, 1, 0U, NULL, &objValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*values is NULL*/
    lStatus = CMDC_API_Get_PropertyObject((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num of elems = 0U*/
    lUnit = 0U;
    lStatus = CMDC_API_Get_PropertyObject((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &objValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*invalid obj hdl*/
    lUnit = 1U;
    SYSTEMSTRING_Handle strHdl;
    lStatus = CMDC_API_Create_PropertyString((CMDC_API_Object_Handle)0U, 1, 0U, &lUnit, &strHdl);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num elems is NULL*/
    lStatus = CMDC_API_Create_PropertyString((CMDC_API_Object_Handle)123, 1, 0U, NULL, &strHdl);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*values is NULL*/
    lStatus = CMDC_API_Create_PropertyString((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num of elems = 0U*/
    lUnit = 0U;
    lStatus = CMDC_API_Create_PropertyString((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &strHdl);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    /*invalid obj hdl*/
    lUnit = 1U;
    SYSTEMTIME_TIMEDATE tmval;
    lStatus = CMDC_API_Create_PropertyTime((CMDC_API_Object_Handle)0U, 1, 0U, &lUnit, &tmval);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num elems is NULL*/
    lStatus = CMDC_API_Create_PropertyTime((CMDC_API_Object_Handle)123, 1, 0U, NULL, &tmval);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*values is NULL*/
    lStatus = CMDC_API_Create_PropertyTime((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num of elems = 0U*/
    lUnit = 0U;
    lStatus = CMDC_API_Create_PropertyTime((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &tmval);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    /*invalid obj hdl*/
    lUnit = 1U;
    uint32_t intval;
    lStatus = CMDC_API_Get_PropertyInt((CMDC_API_Object_Handle)0U, 1, 0U, &lUnit, &intval);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num elems is NULL*/
    lStatus = CMDC_API_Get_PropertyInt((CMDC_API_Object_Handle)123, 1, 0U, NULL, &intval);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*values is NULL*/
    lStatus = CMDC_API_Get_PropertyInt((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

/*num of elems = 0U*/
    lUnit = 0U;
    lStatus = CMDC_API_Get_PropertyInt((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &intval);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lUnit = 0U;
    lStatus = CMDC_API_Create_PropertyLang((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &lLang);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lUnit = 0U;
    lStatus = CMDC_API_Create_PropertyLocator((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &llocatorHdl);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lUnit = 0U;
    lStatus = CMDC_API_Get_PropertyInt64((CMDC_API_Object_Handle)123, 1, 0U, &lUnit, &lInt64);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lStatus = CMDC_API_Clear_Sort(lrequest_handle, 1U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lStatus = CMDC_API_Destroy_Request(lrequest_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus =  CMDC_API_UnRegister_Client(lClientHdl);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
}

static const char *fTestCaseNames[] =
{
    "INVALID API PARAMETERS"
};

static const CU_TestFunc fPurchaseTransactionTestsArr[] =
{
    cmdc_test_api_invalid_parameters
};

CU_ErrorCode cmdc_test_add_test_suite_invalidParametersToAPIs(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("cmdc_test_add_test_suite_invalidParametersToAPIs"));

    lMax = sizeof(fTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test(pSuite, fTestCaseNames[lCount], fPurchaseTransactionTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

