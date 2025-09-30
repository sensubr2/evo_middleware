
#include "cmdc_hep_test.h"

static void cmdc_hep_test_set_server_location_with_invalid_param(void);
static void cmdc_hep_test_set_server_location_without_init(void);
static void cmdc_hep_test_set_server_location_twice(void);
static void cmdc_hep_set_server_location_with_drm_security_scheme(void);



static void cmdc_hep_set_server_location_with_drm_security_scheme(void)
{

    SYSTEM_STATUS           status;
    uint8_t                 str[256] = ""; 
    SYSTEMLANG_ISO639       cmdc_hep_default_lang = SYSTEMLANG_NONE;
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_set_server_location_with_drm_security_scheme"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    test_get_cmdc_hep_server_with_drm(str);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
    }

    if (SYSTEMSTRING_CreateLong(str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
        SYSTEMSTRING_Destroy(handle);
    }    

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_server_location_with_invalid_param(void)
{
    SYSTEMSTRING_Handle location = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_server_location_with_invalid_param"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    status = CMDC_HEP_API_SetServerLocation(location);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_server_location_without_init(void)
{
    SYSTEMSTRING_Handle location = (SYSTEMSTRING_Handle)10;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_set_server_location_without_init"));

    status = CMDC_HEP_API_SetServerLocation(location);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_set_server_location_twice(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 str[] = "http:random";

    CMDC_HEP_TEST_DECLARE_FUNC("cmdc_hep_test_set_server_location_twice");

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    test_cmdc_hep_server_set();

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong(str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }

    status = CMDC_HEP_API_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
    }

    SYSTEMSTRING_Destroy(handle);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

}

static const char *gTestCaseNames[] =
{
    "SET SERVER LOCATION WITH INVALID PARAM",
    "SET SERVER LOCATION WITHOUT CMDC_HEP INIT",
    "SET SERVER LOCATION TWICE",
    "SET SERVER LOCATION WITH SECURITY SCHEME"
};

static const CU_TestFunc gSetServerLocTestsArr[] =
{
    cmdc_hep_test_set_server_location_with_invalid_param,
    cmdc_hep_test_set_server_location_without_init,
    cmdc_hep_test_set_server_location_twice,
    cmdc_hep_set_server_location_with_drm_security_scheme
};

CU_ErrorCode cmdc_hep_test_add_test_suite_set_server_location(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_set_server_location"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gSetServerLocTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}
