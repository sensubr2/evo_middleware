#include <stdlib.h>

#include "cmdc_test.h"
#include "cmdc_test_v2.h"
#include "cmdc_api_pb.h"

#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

static void test_cmdc_v2_request_filter_config_SetFilterBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_SetFilterWithNullParams(void);
static void test_cmdc_v2_request_filter_config_SetFilterWithSingleFilter(void);
static void test_cmdc_v2_request_filter_config_SetFilterWithMultipleFilters(void);
static void test_cmdc_v2_request_filter_config_SetFilterWithMultipleValuesForAFilter(void);
static void test_cmdc_v2_request_filter_config_SetFilterWithAllFiltersFailing(void);
static void test_cmdc_v2_request_filter_config_SetFilterWithSomeFiltersFailing(void);

static void test_cmdc_v2_request_filter_config_SetSortParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_SetSortParamsWithNullParams(void);
static void test_cmdc_v2_request_filter_config_SetSortParamsWithSingleSortParam(void);
static void test_cmdc_v2_request_filter_config_SetSortParamsWithMultipleSortParams(void);

static void test_cmdc_v2_request_filter_config_ClearFilterBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_ClearFilterWithNullParams(void);
static void test_cmdc_v2_request_filter_config_ClearFilterWithSingleFilter(void);
static void test_cmdc_v2_request_filter_config_ClearFilterWithMultipleValuesForAFilter(void);
static void test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFiltersButNumParamsZero(void);
static void test_cmdc_v2_ClearFilterfailHalfwayThrough(void);
static void test_cmdc_v2_ClearFilterAllFiltersFailed(void);

static void test_cmdc_v2_request_filter_config_ClearSortParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_ClearSortParamsWithNullParams(void);
static void test_cmdc_v2_request_filter_config_ClearSortParamsWithSingleSortParam(void);
static void test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParams(void);
static void test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParamsZeroFilters(void);
static void test_cmdc_v2_request_filter_config_ClearSortParamsWithNullSortParamsZeroFilters(void);

static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsWithNullParams(void);
static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeSet(void);
static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsAfterSet(void);

static void test_cmdc_v2_request_filter_config_GetFilterParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_GetFilterParamsWithNullParams(void);
static void test_cmdc_v2_request_filter_config_GetFilterParamsBeforeSet(void);
static void test_cmdc_v2_request_filter_config_GetFilterParamsAfterSet(void);

static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsWithNullParams(void);
static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeSet(void);
static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsAfterSet(void);

static void test_cmdc_v2_request_filter_config_GetSortParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_filter_config_GetSortParamsWithNullParams(void);
static void test_cmdc_v2_request_filter_config_GetSortParamsBeforeSet(void);
static void test_cmdc_v2_request_filter_config_GetSortParamsAfterSet(void);

extern void cmdc_pb_test_init_all(CMDC_API_Client_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                           char *stbIdStr, char *householdIdStr);

extern void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle);

static void test_cmdc_v2_request_filter_config_SetFilterBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterBeforeCmdcInit"));

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetFilterWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Set_FilterParams(request_handle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetFilterWithSingleFilter(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithSingleFilter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info.num_of_values = 1U;
    filter_info.value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"imi://instance1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[0]);
    free(filter_info.value.sysloc_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_v2_request_filter_config_SetFilterWithMultipleFilters(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithMultipleFilters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info[0].num_of_values = 1U;
    filter_info[0].value.sysloc_handle = malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(*(filter_info[0].value.sysloc_handle), SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(*(filter_info[0].value.sysloc_handle), SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"imi://instance1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filter_info[1].filter_param_id = CMDC_API_FILTER_I_CONTENT_SIZE;
    filter_info[1].num_of_values = 1U;
    filter_info[1].value.int_value = (uint32_t *)malloc(1 * sizeof(CMDC_API_Content_Size_t));
    *(filter_info[1].value.int_value) = CMDC_API_PB_CONTENT_SIZE_DETAILED;

    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info[0].value.sysloc_handle[0]);
    free(filter_info[0].value.sysloc_handle);
    free(filter_info[1].value.int_value);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetFilterWithMultipleValuesForAFilter(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithMultipleValuesForAFilter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
    filter_info.num_of_values = 2U;
    filter_info.value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(2 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://classif1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://classif2") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[1]);

    free(filter_info.value.sysloc_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetFilterWithAllFiltersFailing(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithAllFiltersFailing"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);


    filter_info[0].filter_param_id = CMDC_API_FILTER_S_GENRE;
    filter_info[0].num_of_values = 1;
    filter_info[0].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    lStatus = SYSTEMSTRING_CreateLong((uint8_t *)"e~2", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     false, (SYSTEMSTRING_Handle *)&(filter_info[0].value.str_handle[0]));

    CU_ASSERT_EQUAL(lStatus, SYSTEMSTRING_STATUS_OK);

    filter_info[1].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filter_info[1].num_of_values    = 1U;
    filter_info[1].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    lStatus = SYSTEMSTRING_CreateLong((uint8_t *)"CATAlOGUE", 9U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     false, (SYSTEMSTRING_Handle *)&(filter_info[1].value.str_handle[0]));

    CU_ASSERT_EQUAL(lStatus, SYSTEMSTRING_STATUS_OK);

    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    SYSTEMSTRING_Destroy(filter_info[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filter_info[1].value.str_handle[0]);
    free(filter_info[0].value.str_handle);
    free(filter_info[1].value.str_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_v2_request_filter_config_SetFilterWithSomeFiltersFailing(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithAllFiltersFailing"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    /*filter should not set successfully*/
    filter_info[0].filter_param_id = CMDC_API_FILTER_S_GENRE;
    filter_info[0].num_of_values = 1;
    filter_info[0].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    lStatus = SYSTEMSTRING_CreateLong((uint8_t *)"e~2", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     false, (SYSTEMSTRING_Handle *)&(filter_info[0].value.str_handle[0]));

    CU_ASSERT_EQUAL(lStatus, SYSTEMSTRING_STATUS_OK);

    /*filter should set successfully*/
    filter_info[1].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filter_info[1].num_of_values    = 1U;
    filter_info[1].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    lStatus = SYSTEMSTRING_CreateLong((uint8_t *)"CATAlOGUE", 9U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, (SYSTEMSTRING_Handle *)&(filter_info[1].value.str_handle[0]));

    CU_ASSERT_EQUAL(lStatus, SYSTEMSTRING_STATUS_OK);


    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(filter_info[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filter_info[1].value.str_handle[0]);
    free(filter_info[0].value.str_handle);
    free(filter_info[1].value.str_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_v2_request_filter_config_SetSortParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t filter_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetSortParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Set_SortParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetSortParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetFilterWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Set_SortParams(request_handle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetSortParamsWithSingleSortParam(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetSortParamsWithSingleSortParam"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info.sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info.num_of_values = 1U;
    sort_info.value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info.value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Set_SortParams(request_handle, 1U, &sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info.value.str_handle[0]);
    free(sort_info.value.str_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_SetSortParamsWithMultipleSortParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetSortParamsWithMultipleSortParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info[0].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info[0].num_of_values = 1U;
    sort_info[0].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    sort_info[1].sort_criteria = CMDC_API_PB_SORT_TYPE_STAR_RATING;
    sort_info[1].num_of_values = 0U;

    lStatus = CMDC_API_Set_SortParams(request_handle, 2U, (CMDC_API_Sort_Info_t *)&sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info[0].value.str_handle[0]);
    free(sort_info[0].value.str_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Params_t filter_params;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterBeforeCmdcInit"));

    lStatus = CMDC_API_Clear_Filter(request_handle, 0U, &filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Clear_Filter(request_handle, 1U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterWithSingleFilter(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;
    CMDC_API_Filter_Params_t filter_params;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterWithSingleFilter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info.num_of_values = 1U;
    filter_info.value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(*(filter_info.value.sysloc_handle), SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[0]);
    free(filter_info.value.sysloc_handle);

    filter_params = CMDC_API_FILTER_SYSLOC_CONTENT_ID;

    lStatus = CMDC_API_Clear_Filter(request_handle, 1U, &filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFilters(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info[2];
    CMDC_API_Filter_Params_t filter_params[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFilters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info[0].num_of_values = 1U;
    filter_info[0].value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filter_info[1].filter_param_id = CMDC_API_FILTER_I_CONTENT_SIZE;
    filter_info[1].num_of_values = 1U;
    filter_info[1].value.int_value = (uint32_t *)malloc(1 * sizeof(CMDC_API_Content_Size_t));
    *(filter_info[1].value.int_value) = CMDC_API_CONTENT_SIZE_DETAILED;

    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info[0].value.sysloc_handle[0]);
    free(filter_info[0].value.sysloc_handle);
    free(filter_info[1].value.int_value);

    filter_params[0] = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_params[1] = CMDC_API_FILTER_I_CONTENT_SIZE;

    lStatus = CMDC_API_Clear_Filter(request_handle, 2U, filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterWithMultipleValuesForAFilter(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;
    CMDC_API_Filter_Params_t filter_params;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterWithMultipleValuesForAFilter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
    filter_info.num_of_values = 2U;
    filter_info.value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(2 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://classif1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://classif2") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[1]);
    free(filter_info.value.sysloc_handle);

    filter_params = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;

    lStatus = CMDC_API_Clear_Filter(request_handle, 1U, &filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFiltersButNumParamsZero(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info[2];
    CMDC_API_Filter_Params_t filter_params[2];
    CMDC_API_Filter_Sort_Value_t values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFiltersButNumParamsZero"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info[0].num_of_values = 1U;
    filter_info[0].value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filter_info[1].filter_param_id = CMDC_API_FILTER_I_CONTENT_SIZE;
    filter_info[1].num_of_values = 1U;
    filter_info[1].value.int_value = (uint32_t *)malloc(1 * sizeof(CMDC_API_Content_Size_t));
    *(filter_info[1].value.int_value) = CMDC_API_CONTENT_SIZE_DETAILED;

    values.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(sizeof(SYSTEMLOCATOR_Handle));

    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Get_FilterParam(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, 0U, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info[0].value.sysloc_handle[0]);
    free(filter_info[0].value.sysloc_handle);
    free(filter_info[1].value.int_value);

    filter_params[0] = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_params[1] = CMDC_API_FILTER_I_CONTENT_SIZE;

    lStatus = CMDC_API_Clear_Filter(request_handle, 0U, filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Get_FilterParam(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, 0U, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    lStatus = CMDC_API_Get_FilterParam(request_handle, CMDC_API_FILTER_I_CONTENT_SIZE, 0U, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    SYSTEMLOCATOR_Delete(*(values.sysloc_handle));
    free(values.sysloc_handle);

    filter_info[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info[0].num_of_values = 1U;
    filter_info[0].value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filter_info[1].filter_param_id = CMDC_API_FILTER_I_CONTENT_SIZE;
    filter_info[1].num_of_values = 1U;
    filter_info[1].value.int_value = (uint32_t *)malloc(1 * sizeof(CMDC_API_Content_Size_t));
    *(filter_info[1].value.int_value) = CMDC_API_CONTENT_SIZE_DETAILED;

    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info[0].value.sysloc_handle[0]);
    free(filter_info[0].value.sysloc_handle);
    free(filter_info[1].value.int_value);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearFilterWithNullparamsAndZeroNumFilters(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info[2];
    CMDC_API_Filter_Params_t filter_params[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearFilterWithNullparamsAndZeroNumFilters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info[0].num_of_values = 1U;
    filter_info[0].value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filter_info[1].filter_param_id = CMDC_API_FILTER_I_CONTENT_SIZE;
    filter_info[1].num_of_values = 1U;
    filter_info[1].value.int_value = (uint32_t *)malloc(1 * sizeof(CMDC_API_Content_Size_t));
    *(filter_info[1].value.int_value) = CMDC_API_CONTENT_SIZE_DETAILED;

    lStatus = CMDC_API_Set_FilterParams(request_handle, 2U, (CMDC_API_Filter_Info_t *)&filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info[0].value.sysloc_handle[0]);
    free(filter_info[0].value.sysloc_handle);
    free(filter_info[1].value.int_value);

    filter_params[0] = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_params[1] = CMDC_API_FILTER_I_CONTENT_SIZE;

    lStatus = CMDC_API_Clear_Filter(request_handle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_ClearFilterfailHalfwayThrough(void)
{

    /*Test request*/

    SYSTEM_STATUS                         lStatus;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] =  "/cmdc/content?parentalRating=14&starRating=5&filter=source~vod&count=100&skipIndex=5&locator=locator";
    uint8_t                               test_url1[] = "/cmdc/content?parentalRating=14&starRating=5&filter=source~vod&skipIndex=5";
    uint32_t                              dif = 0U,i =0U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[512]="";
    uint8_t                               url_str1[512]="";
    CMDC_API_Filter_Params_t              filter_params[4] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_ClearFilterfailHalfwayThrough"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);
    urlgenerate(url_str1,test_url1);

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }

    filterInfo = CMDC_MALLOC(6 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_PARENTAL_RATING;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 14;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_STAR_RATING;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 5;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = 100;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = 5;

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"locator", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[5].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    /*Set filter parameters*/

    lStatus = CMDC_API_Set_FilterParams(request_handle, 6,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    }

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    lStatus=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));
    }

    lStatus = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
    }

    lStatus = CMDC_URLG_FreeRequestURL_test(cmdc_url);

    filter_params[0] = CMDC_API_FILTER_S_CURRENCY;
    filter_params[1] = CMDC_API_FILTER_I_COUNT;
    filter_params[2] = CMDC_API_FILTER_I_DELIVERY_TYPE;
    filter_params[3] = CMDC_API_FILTER_S_LOCATOR;

    lStatus = CMDC_API_Clear_Filter(request_handle, 4U, filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    dif = strcmp((char*)cmdc_url,(char*)url_str1);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
    }

    lStatus = CMDC_URLG_FreeRequestURL_test(cmdc_url);

    for(i = 0;i < 5;i++)
    {
        free(filterInfo[i].value.int_value);
    }

    SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    free(filterInfo[5].value.str_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_ClearFilterAllFiltersFailed(void)
{

    /*Test request*/

    SYSTEM_STATUS                         lStatus;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] =  "/cmdc/content?parentalRating=14&starRating=5&filter=source~vod&count=100&skipIndex=5&locator=locator";
    uint32_t                              dif = 0U,i =0U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[512]="";
    CMDC_API_Filter_Params_t              filter_params[4] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_ClearFilterfailHalfwayThrough"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }

    filterInfo = CMDC_MALLOC(6 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_PARENTAL_RATING;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 14;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_STAR_RATING;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 5;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = 100;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = 5;

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"locator", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[5].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    /*Set filter parameters*/

    lStatus = CMDC_API_Set_FilterParams(request_handle, 6,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    }

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    lStatus=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));
    }

    lStatus = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
    }

    lStatus = CMDC_URLG_FreeRequestURL_test(cmdc_url);

    filter_params[0] = CMDC_API_FILTER_S_CURRENCY;
    filter_params[1] = CMDC_API_FILTER_I_DIRECTION;
    filter_params[2] = CMDC_API_FILTER_I_DELIVERY_TYPE;
    filter_params[3] = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;

    lStatus = CMDC_API_Clear_Filter(request_handle, 4U, filter_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
    }

    lStatus = CMDC_URLG_FreeRequestURL_test(cmdc_url);

    for(i = 0;i < 5;i++)
    {
        free(filterInfo[i].value.int_value);
    }

    SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    free(filterInfo[5].value.str_handle);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearSortParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Type_t sort_params;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetSortParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Clear_Sort(request_handle, 1U, (CMDC_API_PB_Sort_Type_t *)&sort_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearSortParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearSortParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Clear_Sort(request_handle, 1U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearSortParamsWithSingleSortParam(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info;
    CMDC_API_Sort_Type_t sort_params;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearSortParamsWithSingleSortParam"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info.sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info.num_of_values = 1U;
    sort_info.value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info.value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Set_SortParams(request_handle, 1U, &sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info.value.str_handle[0]);
    free(sort_info.value.str_handle);

    sort_params = CMDC_API_PB_SORT_TYPE_RELEVANCY;

    lStatus = CMDC_API_Clear_Sort(request_handle, 1U, (CMDC_API_PB_Sort_Type_t *)&sort_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info[2];
    CMDC_API_Sort_Type_t sort_params[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_SetSortParamsWithMultipleSortParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info[0].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info[0].num_of_values = 1U;
    sort_info[0].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    sort_info[1].sort_criteria = CMDC_API_PB_SORT_TYPE_STAR_RATING;
    sort_info[1].num_of_values = 0U;

    lStatus = CMDC_API_Set_SortParams(request_handle, 2U, (CMDC_API_Sort_Info_t *)&sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info[0].value.str_handle[0]);
    free(sort_info[0].value.str_handle);

    sort_params[0] = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_params[1] = CMDC_API_PB_SORT_TYPE_STAR_RATING;

    lStatus = CMDC_API_Clear_Sort(request_handle, 2U, (CMDC_API_PB_Sort_Type_t *)&sort_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParamsZeroFilters(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info[2];
    CMDC_API_Sort_Type_t sort_params[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParamsZeroFilters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info[0].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info[0].num_of_values = 1U;
    sort_info[0].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    sort_info[1].sort_criteria = CMDC_API_PB_SORT_TYPE_STAR_RATING;
    sort_info[1].num_of_values = 0U;

    lStatus = CMDC_API_Set_SortParams(request_handle, 2U, (CMDC_API_Sort_Info_t *)&sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info[0].value.str_handle[0]);
    free(sort_info[0].value.str_handle);

    sort_params[0] = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_params[1] = CMDC_API_PB_SORT_TYPE_STAR_RATING;

    lStatus = CMDC_API_Clear_Sort(request_handle, 0U, (CMDC_API_PB_Sort_Type_t *)&sort_params);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_ClearSortParamsWithNullSortParamsZeroFilters(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info[2];
    CMDC_API_Sort_Type_t sort_params[2];

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_ClearSortParamsWithNullSortParamsZeroFilters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info[0].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info[0].num_of_values = 1U;
    sort_info[0].value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    sort_info[1].sort_criteria = CMDC_API_PB_SORT_TYPE_STAR_RATING;
    sort_info[1].num_of_values = 0U;

    lStatus = CMDC_API_Set_SortParams(request_handle, 2U, (CMDC_API_Sort_Info_t *)&sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info[0].value.str_handle[0]);
    free(sort_info[0].value.str_handle);

    sort_params[0] = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_params[1] = CMDC_API_PB_SORT_TYPE_STAR_RATING;

    lStatus = CMDC_API_Clear_Sort(request_handle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 1U;
    uint32_t num_of_values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Get_NumberOfFilterParamValues(request_handle, 0U, &num_of_values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfFilterParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Get_NumberOfFilterParamValues(request_handle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    uint32_t num_of_values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Get_NumberOfFilterParamValues(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, &num_of_values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_DEBUG(("num_of_values = %d", num_of_values));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfFilterParamsAfterSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;
    uint32_t num_of_values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfFilterParamsAfterSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info.num_of_values = 1U;
    filter_info.value.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[0]);
    free(filter_info.value.sysloc_handle);

    lStatus = CMDC_API_Get_NumberOfFilterParamValues(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, &num_of_values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CMDC_TEST_DEBUG(("num_of_values = %d", num_of_values));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetFilterParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 1U;
    CMDC_API_Filter_Sort_Value_t values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetFilterParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Get_FilterParam(request_handle, 0U, 0U, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetFilterParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetFilterParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Get_FilterParam(request_handle, 0U, 0U, 1U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetFilterParamsBeforeSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Sort_Value_t values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetFilterParamsBeforeSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Get_FilterParam(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, 0U, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_DEBUG(("values.sysloc_handle = %p", values.sysloc_handle));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetFilterParamsAfterSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Info_t filter_info;
    CMDC_API_Filter_Sort_Value_t values;
    bool  matchPtr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetFilterParamsAfterSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filter_info.num_of_values = 1U;
    filter_info.value.sysloc_handle = malloc(1 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filter_info.value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filter_info.value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://content1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    values.sysloc_handle = (SYSTEMLOCATOR_Handle *)malloc(sizeof(SYSTEMLOCATOR_Handle));

    lStatus = CMDC_API_Get_FilterParam(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, 0U, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CMDC_TEST_DEBUG(("values.sysloc_handle = %p", values.sysloc_handle));

    lStatus = SYSTEMLOCATOR_Compare(*(filter_info.value.sysloc_handle), *(values.sysloc_handle), &matchPtr);
    CU_ASSERT_EQUAL(lStatus, SYSTEMLOCATOR_STATUS_OK);

    CU_ASSERT_EQUAL(matchPtr, true);

    SYSTEMLOCATOR_Delete(*(values.sysloc_handle));
    free(values.sysloc_handle);
    SYSTEMLOCATOR_Delete(filter_info.value.sysloc_handle[0]);
    free(filter_info.value.sysloc_handle);



    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 1U;
    uint32_t num_of_values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Get_NumberOfSortParamValues(request_handle, CMDC_API_PB_SORT_TYPE_ALPHA, (uint32_t *)&num_of_values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfSortParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Get_NumberOfSortParamValues(request_handle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    uint32_t num_of_values;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Get_NumberOfSortParamValues(request_handle, CMDC_API_PB_SORT_TYPE_RELEVANCY, &num_of_values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_DEBUG(("num_of_values = %d", num_of_values));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetNumOfSortParamsAfterSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    uint32_t num_of_values;
    CMDC_API_Sort_Info_t sort_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetNumOfSortParamsAfterSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info.sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info.num_of_values = 1U;
    sort_info.value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info.value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Set_SortParams(request_handle, 1U, &sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    SYSTEMSTRING_Destroy(sort_info.value.str_handle[0]);
    free(sort_info.value.str_handle);

    lStatus = CMDC_API_Get_NumberOfSortParamValues(request_handle, CMDC_API_PB_SORT_TYPE_RELEVANCY, &num_of_values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CMDC_TEST_DEBUG(("num_of_values = %d", num_of_values));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetSortParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 1;
    CMDC_API_Filter_Sort_Value_t values;
    CMDC_API_Direction_t sort_direction;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetSortParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Get_SortParam(request_handle, CMDC_API_PB_SORT_TYPE_ALPHA, 0U, (CMDC_API_PB_Direction_t *)&sort_direction, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetSortParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetSortParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Get_SortParam(request_handle, 0U, 0U, NULL, 1U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetSortParamsBeforeSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Filter_Sort_Value_t values;
    CMDC_API_Direction_t sort_direction;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetSortParamsBeforeSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Get_SortParam(request_handle, CMDC_API_FILTER_SYSLOC_CONTENT_ID, 0U, (CMDC_API_PB_Direction_t *)&sort_direction, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_DEBUG(("values.sysloc_handle = %p", values.sysloc_handle));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_GetSortParamsAfterSet(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Sort_Info_t sort_info;
    CMDC_API_Filter_Sort_Value_t values;
    SYSTEMSTRING_CompareResult result;
    CMDC_API_PB_Direction_t sort_direction;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_GetSortParamsAfterSet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    sort_info.sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sort_info.num_of_values = 1U;
    sort_info.sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
    sort_info.value.str_handle = (SYSTEMSTRING_Handle *)malloc(1 * sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"testRelStr", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sort_info.value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Set_SortParams(request_handle, 1U, &sort_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    values.str_handle = (SYSTEMSTRING_Handle *)malloc(sizeof(SYSTEMSTRING_Handle));

    lStatus = CMDC_API_Get_SortParam(request_handle, CMDC_API_PB_SORT_TYPE_RELEVANCY, 0U, &sort_direction, 1U, &values);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CMDC_TEST_DEBUG(("values.sysloc_handle = %p", values.sysloc_handle));

    CU_ASSERT_EQUAL(sort_info.sort_direction, sort_direction);

    lStatus = SYSTEMSTRING_Compare(sort_info.value.str_handle[0], *(values.str_handle), default_lang, &result);
    CU_ASSERT_EQUAL(lStatus, SYSTEMSTRING_STATUS_OK);

    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_EQUAL);

    SYSTEMSTRING_Destroy(*(values.str_handle));
    free(values.str_handle);
    SYSTEMSTRING_Destroy(sort_info.value.str_handle[0]);
    free(sort_info.value.str_handle);



    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_CreateFilterSortParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_CreateFilterSortParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Create_FilterSortParams(0U, NULL, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_CreateFilterSortParamsWithNullParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_CreateFilterSortParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_FilterSortParams(0U, NULL, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_filter_config_CreateFilterSortParamsWithValidParams(void)
{
    SYSTEM_STATUS       lStatus;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;
    CMDC_API_Request_Handle request_handle = 10U;
    CMDC_API_Filter_Sort_Config_Values_t filter_sort_config_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_filter_config_CreateFilterSortParamsWithValidParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_sort_config_info.num_of_config_values = 1U;

    lStatus = CMDC_API_Create_FilterSortParams(request_handle, (uint8_t *)"filter_sort_name", &filter_sort_config_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "SET FILTER BEFORE CMDC INIT",
    "SET FILTER WITH NULL PARAMS",
    "SET FILTER WITH SINGLE FILTER",
    "SET FILTER WITH MULTIPLE FILTERS",
    "SET FILTER WITH MULTIPLE VALUES FOR A FILTER",
    "SET FILTER WITH ALL FILTERS FAILING",
    "SET FILTER WITH SOME FILTERS FAILING",

    "SET SORT PARAMS BEFORE CMDC INIT",
    "SET SORT PARAMS WITH NULL PARAMS",
    "SET SORT PARAMS WITH SINGLE SORT PARAM",
    "SET SORT PARAMS WITH MULITPLE SORT PARAMS",

    "CLEAR FILTER BEFORE CMDC INIT",
    "CLEAR FILTER WITH NULL PARAMS",
    "CLEAR FILTER WITH SINGLE FILTER",
    "CLEAR FILTER WITH MULTIPLE FILTERS",
    "CLEAR FILTER WITH MULTIPLE VALUES FOR A FILTER",
    "CLEAR FILTER WITH MULTIPLE FILTERS ZERO PARAMS",
    "CLEAR FILTER WITH NULL PARAMS ZERO FILTERS",
    "CLEAR FILTER FAIL HALFWAY THROUGH",
    "CLEAR FILTER ALL FILTER FAILED",

    "CLEAR SORT PARAMS BEFORE CMDC INIT",
    "CLEAR SORT PARAMS WITH NULL PARAMS",
    "CLEAR SORT PARAMS WITH SINGLE SORT PARAM",
    "CLEAR SORT PARAMS WITH MULITPLE SORT PARAMS",
    "CLEAR SORT PARAMS WITH MULTIPLE SORT PARAMS ZERO FILTERS",
    "CLEAR SORT PARAMS WITH NULL SORT PARAMS ZERO FILTERS",

    "GET NUM OF FILTERS BEFORE CMDC INIT",
    "GET NUM OF FILTERS WITH NULL PARAMS",
    "GET NUM OF FILTERS BEFORE SET",
    "GET NUM OF FILTERS AFTER SET",

    "GET FILTERS BEFORE CMDC INIT",
    "GET FILTERS WITH NULL PARAMS",
    "GET FILTERS BEFORE SET",
    "GET FILTERS AFTER SET",

    "GET NUM OF SORT PARAMS BEFORE CMDC INIT",
    "GET NUM OF SORT PARAMS WITH NULL PARAMS",
    "GET NUM OF SORT PARAMS BEFORE SET",
    "GET NUM OF SORT PARAMS AFTER SET",

    "GET SORT PARAMS BEFORE CMDC INIT",
    "GET SORT PARAMS WITH NULL PARAMS",
    "GET SORT PARAMS BEFORE SET",
    "GET SORT PARAMS AFTER SET",

    "CREATE FILTER SORT PARAMS BEFORE CMDC INIT",
    "CREATE FILTER SORT PARAMS WITH NULL PARAMS",
    "CREATE FILTER SORT PARAMS WITH VALID PARAMS"

};

static const CU_TestFunc gReqFilterConfigTestsArr[] =
{
    test_cmdc_v2_request_filter_config_SetFilterBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_SetFilterWithNullParams,
    test_cmdc_v2_request_filter_config_SetFilterWithSingleFilter,
    test_cmdc_v2_request_filter_config_SetFilterWithMultipleFilters,
    test_cmdc_v2_request_filter_config_SetFilterWithMultipleValuesForAFilter,
    test_cmdc_v2_request_filter_config_SetFilterWithAllFiltersFailing,
    test_cmdc_v2_request_filter_config_SetFilterWithSomeFiltersFailing,

    test_cmdc_v2_request_filter_config_SetSortParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_SetSortParamsWithNullParams,
    test_cmdc_v2_request_filter_config_SetSortParamsWithSingleSortParam,
    test_cmdc_v2_request_filter_config_SetSortParamsWithMultipleSortParams,

    test_cmdc_v2_request_filter_config_ClearFilterBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_ClearFilterWithNullParams,
    test_cmdc_v2_request_filter_config_ClearFilterWithSingleFilter,
    test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFilters,
    test_cmdc_v2_request_filter_config_ClearFilterWithMultipleValuesForAFilter,
    test_cmdc_v2_request_filter_config_ClearFilterWithMultipleFiltersButNumParamsZero,
    test_cmdc_v2_request_filter_config_ClearFilterWithNullparamsAndZeroNumFilters,
    test_cmdc_v2_ClearFilterfailHalfwayThrough,
    test_cmdc_v2_ClearFilterAllFiltersFailed,

    test_cmdc_v2_request_filter_config_ClearSortParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_ClearSortParamsWithNullParams,
    test_cmdc_v2_request_filter_config_ClearSortParamsWithSingleSortParam,
    test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParams,
    test_cmdc_v2_request_filter_config_ClearSortParamsWithMultipleSortParamsZeroFilters,
    test_cmdc_v2_request_filter_config_ClearSortParamsWithNullSortParamsZeroFilters,

    test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_GetNumOfFilterParamsWithNullParams,
    test_cmdc_v2_request_filter_config_GetNumOfFilterParamsBeforeSet,
    test_cmdc_v2_request_filter_config_GetNumOfFilterParamsAfterSet,

    test_cmdc_v2_request_filter_config_GetFilterParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_GetFilterParamsWithNullParams,
    test_cmdc_v2_request_filter_config_GetFilterParamsBeforeSet,
    test_cmdc_v2_request_filter_config_GetFilterParamsAfterSet,

    test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_GetNumOfSortParamsWithNullParams,
    test_cmdc_v2_request_filter_config_GetNumOfSortParamsBeforeSet,
    test_cmdc_v2_request_filter_config_GetNumOfSortParamsAfterSet,

    test_cmdc_v2_request_filter_config_GetSortParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_GetSortParamsWithNullParams,
    test_cmdc_v2_request_filter_config_GetSortParamsBeforeSet,
    test_cmdc_v2_request_filter_config_GetSortParamsAfterSet,

    test_cmdc_v2_request_filter_config_CreateFilterSortParamsBeforeCmdcInit,
    test_cmdc_v2_request_filter_config_CreateFilterSortParamsWithNullParams,
    test_cmdc_v2_request_filter_config_CreateFilterSortParamsWithValidParams
};

CU_ErrorCode test_v2_cmdc_add_test_suite_filters_configuration(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_filters_configuration"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gReqFilterConfigTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

