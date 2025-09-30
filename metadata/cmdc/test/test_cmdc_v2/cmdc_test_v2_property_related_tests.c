#include "cmdc_test.h"
#include "cmdc_test_v2.h"
#include "cmdc_api_pb.h"

#include "test_cmdc_v2.h"

static void test_cmdc_v2_property_related_CreatePropertyBeforeCmdcInit(void);
static void test_cmdc_v2_property_related_CreatePropertyWithNullParams(void);
static void test_cmdc_v2_property_related_CreatePropertyWithExistingProperty(void);
#if 0
static void test_cmdc_v2_property_related_CreatePropertyWithNewProperty(void);
static void test_cmdc_v2_property_related_CreatePropertyCollectionWithNewProperty(void);
#endif

static void test_cmdc_v2_property_related_CreatePropertyCollectionBeforeCmdcInit(void);
static void test_cmdc_v2_property_related_CreatePropertyCollectionWithNullParams(void);
static void test_cmdc_v2_property_related_CreatePropertyCollectionWithExistingProperty(void);
static void test_cmdc_v2_property_related_DestroyPropertyCollectionBeforeCmdcInit(void);
static void test_cmdc_v2_property_related_DestroyPropertyCollectionWithValidHandle(void);
static void test_cmdc_v2_property_related_CreatePropertyCollectionRequestingWholeObject(void);
static void test_cmdc_v2_property_related_CreatePropertyCollectionWithZeroNumOfProps(void);
static void test_cmdc_v2_property_related_CreatePropCollctonDestroyAllHdls(void);

extern void cmdc_pb_test_init_all(CMDC_API_Client_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                           char *stbIdStr, char *householdIdStr);
extern void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle);
extern void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle);


static void test_cmdc_v2_property_related_CreatePropertyBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    uint32_t        prop_id;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyBeforeCmdcInit"));

    lStatus = CMDC_API_Create_PropertyId((uint8_t *)"contents", (uint8_t *)"media", &prop_id);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    uint32_t            prop_id;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyWithNullParams"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyId((uint8_t *)NULL, (uint8_t *)NULL, &prop_id);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyWithExistingProperty(void)
{
    SYSTEM_STATUS       lStatus;
    uint32_t            prop_id;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyWithExistingProperty"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyId((uint8_t *)"contents", (uint8_t *)"media", &prop_id);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CU_ASSERT_EQUAL(prop_id, CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA);

    cmdc_pb_test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}
#if 0
static void test_cmdc_v2_property_related_CreatePropertyWithNewProperty(void)
{
    SYSTEM_STATUS       lStatus;
    uint32_t            prop_id;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyWithNewProperty"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyId((uint8_t *)"contents", (uint8_t *)"newProp", &prop_id);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyCollectionWithNewProperty(void)
{
    SYSTEM_STATUS   lStatus;
    uint32_t        prop_id = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    CMDC_ClientRegister_Handle clientHandle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_PropertyCollection_Handle propCollectionHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyCollectionWithNewProperty"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyId((uint8_t *)"contents", (uint8_t *)"newProp", &prop_id);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, &prop_id, &propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}
#endif

static void test_cmdc_v2_property_related_CreatePropertyCollectionBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    uint32_t        prop_id = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    CMDC_ClientRegister_Handle clientHandle = 0U;
    CMDC_API_PropertyCollection_Handle propCollectionHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyCollectionBeforeCmdcInit"));

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, &prop_id, &propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyCollectionWithNullParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_ClientRegister_Handle clientHandle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyCollectionWithNullParams"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, NULL, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyCollectionWithExistingProperty(void)
{
    SYSTEM_STATUS   lStatus;
    uint32_t        prop_id = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    CMDC_ClientRegister_Handle clientHandle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_PropertyCollection_Handle propCollectionHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyCollectionWithNullParams"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, &prop_id, &propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_DestroyPropertyCollectionBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0U;
    CMDC_API_PropertyCollection_Handle propCollectionHandle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_DestroyPropertyCollectionBeforeCmdcInit"));

    lStatus = CMDC_API_Destroy_PropertyCollection(clientHandle, propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_DestroyPropertyCollectionWithValidHandle(void)
{
    SYSTEM_STATUS   lStatus;
    uint32_t        prop_id = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    CMDC_ClientRegister_Handle clientHandle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_PropertyCollection_Handle propCollectionHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_DestroyPropertyCollectionWithValidHandle"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, &prop_id, &propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_PropertyCollection(clientHandle, propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyCollectionRequestingWholeObject(void)
{
    SYSTEM_STATUS   lStatus;
    uint32_t        prop_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
    CMDC_ClientRegister_Handle clientHandle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_PropertyCollection_Handle propCollectionHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_DestroyPropertyCollectionWithValidHandle"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, &prop_id, &propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropertyCollectionWithZeroNumOfProps(void)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0U;
    SYSTEMLANG_ISO639           default_lang;

    uint32_t                              num_prop_ids = 0U;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropertyCollectionWithZeroNumOfProps"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    num_prop_ids = 3;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY;
    prop_ids[2] = CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE;

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 0U, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    free(prop_ids);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_v2_property_related_CreatePropCollctonDestroyAllHdls(void)
{
    SYSTEM_STATUS                           lStatus = CMDC_API_STATUS_OK;
    uint32_t                                prop_id = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    CMDC_ClientRegister_Handle              clientHandle = 0U;
    SYSTEMLANG_ISO639                       default_lang;
    CMDC_API_PropertyCollection_Handle      propCollectionHandle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_property_related_CreatePropCollctonDestroyAllHdls"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Destroy_PropertyCollection(clientHandle, 0U);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    lStatus = CMDC_API_Create_PropertyCollection(clientHandle, 1, &prop_id, &propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CU_ASSERT_EQUAL(propCollectionHandle, 1U);
    lStatus = CMDC_API_Destroy_PropertyCollection(clientHandle, propCollectionHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle);
    CMDC_TEST_FUNC_EXIT (0);
}

static const char *gTestCaseNames[] =
{

    "CREATE PROPERTY BEFORE CMDC INIT",
    "CREATE PROPERTY WITH NULL PARAMS",
    "CREATE EXISTING PROPERTY",
#if 0
    "CREATE NEW PROPERTY",
    "CREATE PROPERTY COLLECTION WITH NEW PROPERTY",
#endif
    "CREATE PROPERTY COLLECTION BEFORE CMDC INIT",
    "CREATE PROPERTY COLLECTION WITH NULL PARAMS",
    "CREATE PROPERTY COLLECTION WITH EXISTING PROPERTY",
    "DESTROY PROPERTY COLLECTION BEFORE CMDC INIT",
    "DESTROY PROPERTY COLLECTION WITH VALID HANDLE",
    "CREATE PROPERTY COLLECTION REQUESTING WHOLE OBJECT",
    "CREATE PROPERTY COLEECTION ZERO NUM OF PROPERTY",
    "CREATE PROP COLLCTN HDL AFTER DESTROY ALL HDLS"
};

static const CU_TestFunc gPropertyRelatedTestsArr[] =
{

    test_cmdc_v2_property_related_CreatePropertyBeforeCmdcInit,
    test_cmdc_v2_property_related_CreatePropertyWithNullParams,
    test_cmdc_v2_property_related_CreatePropertyWithExistingProperty,
#if 0
    test_cmdc_v2_property_related_CreatePropertyWithNewProperty,
    test_cmdc_v2_property_related_CreatePropertyCollectionWithNewProperty,
#endif
    test_cmdc_v2_property_related_CreatePropertyCollectionBeforeCmdcInit,
    test_cmdc_v2_property_related_CreatePropertyCollectionWithNullParams,
    test_cmdc_v2_property_related_CreatePropertyCollectionWithExistingProperty,

    test_cmdc_v2_property_related_DestroyPropertyCollectionBeforeCmdcInit,
    test_cmdc_v2_property_related_DestroyPropertyCollectionWithValidHandle,
    test_cmdc_v2_property_related_CreatePropertyCollectionRequestingWholeObject,
    test_cmdc_v2_property_related_CreatePropertyCollectionWithZeroNumOfProps,
    test_cmdc_v2_property_related_CreatePropCollctonDestroyAllHdls
};

CU_ErrorCode test_v2_cmdc_add_test_suite_property_related(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_property_related"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPropertyRelatedTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

