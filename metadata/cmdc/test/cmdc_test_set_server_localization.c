#include "cmdc_test.h"
#include "cmdc_test_set_server_localization.h"
#include "cmdc_api.h"
#include "systemstring.h"
#include "systemlang.h"
#include "CUnit.h"


extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;


static void test_cmdc_set_server_location_invalidParam(void);
static void test_cmdc_set_server_location_noCmdcInit(void);
static void test_cmdc_set_server_location_Null(void);
static void test_cmdc_set_server_location_noNull(void);
static void test_cmdc_set_server_location_twice(void);

static void test_cmdc_set_server_details_invalidParam(void);
static void test_cmdc_set_server_details_noCmdcInit(void);
static void test_cmdc_set_server_details_Null(void);
static void test_cmdc_set_server_details_noNull(void);
static void test_cmdc_set_server_details_twice(void);


static void test_cmdc_set_localization_nullParam(void);
static void test_cmdc_set_localization_noCmdcInit(void);
static void test_cmdc_set_localization_success(void);

static void test_cmdc_set_clientInfo_invalidParam(void);
static void test_cmdc_set_clientInfo_noCmdcInit(void);
static void test_cmdc_set_clientInfo_success(void);


void test_cmdc_set_server_location_invalidParam_cunit(void)
{
    test_cmdc_set_server_location_invalidParam();
}

void test_cmdc_set_server_location_noCmdcInit_cunit(void)
{
    test_cmdc_set_server_location_noCmdcInit();
}

void test_cmdc_set_server_location_noNull_cunit(void)
{
    test_cmdc_set_server_location_noNull();
}

void test_cmdc_set_server_location_Null_cunit(void)
{
    test_cmdc_set_server_location_Null();
}

void test_cmdc_set_server_location_twice_cunit(void)
{
    test_cmdc_set_server_location_twice();
}

void test_cmdc_set_server_details_invalidParam_cunit(void)
{
    test_cmdc_set_server_details_invalidParam();
}

void test_cmdc_set_server_details_noCmdcInit_cunit(void)
{
    test_cmdc_set_server_details_noCmdcInit();
}

void test_cmdc_set_server_details_noNull_cunit(void)
{
    test_cmdc_set_server_details_noNull();
}

void test_cmdc_set_server_details_Null_cunit(void)
{
    test_cmdc_set_server_details_Null();
}

void test_cmdc_set_server_details_twice_cunit(void)
{
    test_cmdc_set_server_details_twice();
}


void test_cmdc_set_localization_nullParam_cunit(void)
{
    test_cmdc_set_localization_nullParam();
}

void test_cmdc_set_localization_noCmdcInit_cunit(void)
{
    test_cmdc_set_localization_noCmdcInit();
}

void test_cmdc_set_localization_success_cunit(void)
{
    test_cmdc_set_localization_success();
}

void test_cmdc_set_clientInfo_invalidParam_cunit(void)
{
    test_cmdc_set_clientInfo_invalidParam();
}

void test_cmdc_set_clientInfo_noCmdcInit_cunit(void)
{
    test_cmdc_set_clientInfo_noCmdcInit();
}

void test_cmdc_set_clientInfo_success_cunit(void)
{
    test_cmdc_set_clientInfo_success();
}


static void test_cmdc_set_server_location_invalidParam(void)
{
    SYSTEM_STATUS  status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_location_invalidParam");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Invalid parameter passed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_location_noCmdcInit(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = (SYSTEMSTRING_Handle)10;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_location_noCmdcInit");

    status = CMDC_API_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_location_Null(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_location_Null");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(1);

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_location_noNull(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_location_noNull");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_location_twice(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 str[] = "http:random";

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_location_twice");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("Trying to set server location twice"));
    }

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_details_invalidParam(void)
{
    SYSTEM_STATUS  status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_details_invalidParam");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetServerDetails(handle,0U, 0U);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Invalid parameter passed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_details_noCmdcInit(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = (SYSTEMSTRING_Handle)10;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_details_noCmdcInit");

    status = CMDC_API_SetServerDetails(handle,5U,0U);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_details_Null(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_details_Null");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_details_set(1);

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_details_noNull(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_details_noNull");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_details_set(0);

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_server_details_twice(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 str[] = "http:random";

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_server_details_twice");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_details_set(0);

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_SetServerDetails(handle,21U,2);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("Trying to set server details twice"));
    }

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}



static void test_cmdc_set_localization_nullParam(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_localization_nullParam");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetLocalizationInformation(NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Null parameter passed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_localization_noCmdcInit(void)
{
    SYSTEM_STATUS  status;
    CMDC_API_Localization_Info_t localizationInfo;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_localization_noCmdcInit");

    status = CMDC_API_SetLocalizationInformation(&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_localization_success(void)
{
    SYSTEM_STATUS  status;
    CMDC_API_Localization_Info_t localizationInfo;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_localization_success");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    localizationInfo.country = 10;
    localizationInfo.province = 20;
    localizationInfo.city = 30;
    localizationInfo.network_id = 40;    
    localizationInfo.catalogue_id = CMDC_API_CATALOG_ID_UNDEFINED;

    status = CMDC_API_SetLocalizationInformation(&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetLocalizationInformation success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_clientInfo_invalidParam(void)
{
    SYSTEM_STATUS  status;
    SYSTEMSTRING_Handle stbId, householdId;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_clientInfo_invalidParam");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    stbId = SYSTEMSTRING_NULL_HANDLE;
    householdId = SYSTEMSTRING_NULL_HANDLE;
    status = CMDC_API_SetClientInfo(stbId, householdId);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Invalid parameter passed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_clientInfo_noCmdcInit(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     stbId =(SYSTEMSTRING_Handle)10, householdId = (SYSTEMSTRING_Handle)20;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_clientInfo_noCmdcInit");

    status = CMDC_API_SetClientInfo(stbId, householdId);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_clientInfo_success(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     stbId, householdId;
    uint8_t                 stbIdStr[] = "1234";
    uint8_t                 householdIdStr[] = "5678";
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_set_clientInfo_success");

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(stbIdStr, (uint16_t)strlen((char *)stbIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &stbId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMSTRING_CreateLong(householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &householdId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_SetClientInfo(stbId, householdId);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_SetClientInfo success"));
    }

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}


