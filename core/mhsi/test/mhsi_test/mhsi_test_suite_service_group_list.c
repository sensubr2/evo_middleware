/*******************************************************************************
 *	File name : mhsi_test_suite_show_evt_list.c
 *	Purpose	  : This file contains test cases related to event information
 *              extraction using show_id.
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"

#include "apimhsi.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_test_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_cc_iftoqc.h"
#include "dbengine_api.h"
#include "mhsi_qc_internal.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "semaphore.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

#include "mhsi_test_bb.h"


#define MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS (MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_TYPE |             \
                                                        MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_COUNTRY_CODE |    \
                                                        MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_DESCRIPTION |     \
                                                        MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_NAME |            \
                                                        MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_ID)         \

#define MHSI_TEST_SUITE_SERVICE_GROUP_ROOT_GROUP_ID     (1234912863U)
#define MHSI_TEST_SUITE_SERVICE_GROUP_NUM_EXPECTED_CHLD (3U)
#define MHSI_TEST_SUITE_SERVICE_GROUP_NUM_EXPECTED_ROOT (2U)


typedef struct TEST_SERVICE_GROUP_PROPERTIES_TAG
{
    uint32_t group_id;
    MHSI_API_SERVICE_GROUP_TYPE group_type;
    char *country_code;
    char *name;
    char *desc;
} TEST_SERVICE_GROUP_PROPERTIES;

static TEST_SERVICE_GROUP_PROPERTIES f_test_service_group_child_properties_list[] =
{
    {
        944070149U,
        MHSI_API_SERVICE_GROUP_TYPE_CHILD,
        "NOR",
        "944070149name",
        "944070149descr"
    },
    {
        1320738175U,
        MHSI_API_SERVICE_GROUP_TYPE_CHILD,
        "NOR",
        "1320738175name",
        "1320738175descr"
    },
    {
        781542085,
        MHSI_API_SERVICE_GROUP_TYPE_CHILD,
        "NOR",
        "781542085name",
        "781542085descr"
    }
};

/* not being used
static TEST_SERVICE_GROUP_PROPERTIES f_test_service_group_root_properties_list[] =
{
    {
        1234912863U,
        MHSI_API_SERVICE_GROUP_TYPE_ROOT,
        "NOR",
        "1234912863name",
        "1234912863descr"
    },
    {
        1582184260U,
        MHSI_API_SERVICE_GROUP_TYPE_ROOT,
        "NOR",
        "1582184260name",
        "1582184260descr"
    }
};
*/

static void Test_ServiceGroupList_Init(char *lang)
{
    MHSI_API_STATUS status;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_SercviceGroupList_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/service_group/",
                                                           lang))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_SERVICE,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    else
    {
        status = MHSI_Test_CreateMemPool();

        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_ServiceGroupList_Term( void )
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StopAcquisition())
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StopAcquisition() FAILED"));
    }
    else
    {
        MHSI_Test_DestroyMemPool();
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#if 0 /* not being used */
static void Test_ServiceGroupList_InitValidLang(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_InitValidLang"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ServiceGroupList_Init("nor");

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*
*  If no description is available in the primary language,
*  MHSI should chose the description in secondary language
*/
static void Test_ServiceGroupList_InitSecondaryLang(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_InitSecondaryLang"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ServiceGroupList_Init("engswe");

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static MHSI_API_STATUS Test_ServiceGroup_VerifyProps(MHSI_API_OUTPUT_SERVICE_GROUP_INFO *service_group_info,
                                          TEST_SERVICE_GROUP_PROPERTIES *props,
                                          uint32_t                       num_verify)
{
    MHSI_API_STATUS status;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    uint32_t event_count;
    uint32_t param_count;
    uint32_t value;
    uint8_t *string;

    MHSI_CUNIT_LOG_DECLARE_FN(("test_svcgroup_RetrieveAll"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_ASSERT_EQUAL(service_group_info->num_results, num_verify);

    if(service_group_info->num_results != num_verify)
    {
        status = MHSI_API_STATUS_NOT_OK;
    }
    else
    {
        status = MHSI_API_STATUS_OK;
        for ( event_count = 0U; event_count< service_group_info->num_results; ++event_count)
        {
            MHSI_QC_LOG_INFO1(("Service Group indx: %d",event_count));

            for ( param_count = 0U;
                  param_count< service_group_info->info_param_bag->num_of_result_params;
                  ++param_count )
            {
                output_param_bag = &(service_group_info->info_param_bag[event_count].result_param_bag[param_count]);

                switch (output_param_bag->result_params)
                {
                    case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_TYPE:
                        value = output_param_bag->element.int_value;
                        TEST_ASSERT_EQUAL(value, props[event_count].group_type);
                        break;

                    case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_ID:
                        value = output_param_bag->element.int_value;
                        TEST_ASSERT_EQUAL(value, props[event_count].group_id);
                        break;

                    case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_COUNTRY_CODE:
                        string = output_param_bag->element.string_data.string_element.plain_string.string;
                        TEST_ASSERT_STRING_EQUAL(string, props[event_count].country_code);
                        break;

                    case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_NAME:
                        string = output_param_bag->element.string_data.string_element.plain_string.string;
                        TEST_ASSERT_STRING_EQUAL(string, props[event_count].name);
                        break;

                    case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_DESC:
                        string = output_param_bag->element.string_data.string_element.plain_string.string;
                        TEST_ASSERT_STRING_EQUAL(string, props[event_count].desc);
                        break;

                    default:
                        MHSI_QC_LOG_ERROR(("Invalid parameter type %d", output_param_bag->result_params));
                        status = MHSI_API_STATUS_NOT_OK;
                        break;
                }
            }
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


static MHSI_API_STATUS test_svcgroup_RetrieveAll(MHSI_API_LIST_HANDLE handle,
                                                 TEST_SERVICE_GROUP_PROPERTIES *props,
                                                 uint32_t num_results)
{
    MHSI_API_STATUS status;
    MHSI_API_OUTPUT_SERVICE_GROUP_INFO service_group_info;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[100];
    MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE retrieval_criteria;

    MHSI_CUNIT_LOG_DECLARE_FN(("test_svcgroup_RetrieveAll"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    service_group_info.num_results = 0U;
    service_group_info.info_param_bag = (MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO*)&results[0];

    request_fields.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE_GROUP;
    request_fields.request.service_group = MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &(retrieval_criteria.memory_size));
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    retrieval_criteria.num_of_results = num_results + 1U;

    retrieval_criteria.memory_size *= retrieval_criteria.num_of_results;
    retrieval_criteria.memory_chunk = MHSI_Test_MemMalloc(retrieval_criteria.memory_size);

    status = MHSI_API_ServiceGroupListRetrieve(handle,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                               &retrieval_criteria,
                                               &service_group_info);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);


    status = Test_ServiceGroup_VerifyProps(&service_group_info, props, num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_Test_MemFree(retrieval_criteria.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}


static MHSI_API_STATUS test_svcgroup_RetrieveOneByOne(MHSI_API_LIST_HANDLE handle,
                                                      TEST_SERVICE_GROUP_PROPERTIES *props,
                                                      uint32_t num_results)
{
    MHSI_API_STATUS status;
    MHSI_API_OUTPUT_SERVICE_GROUP_INFO service_group_info;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[100];
    MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE retrieval_criteria;
    int ii;

    MHSI_CUNIT_LOG_DECLARE_FN(("test_svcgroup_RetrieveOneByOne"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    for(ii = 0U; ii <= num_results + 1U; ii++)
    {
        service_group_info.num_results = 0U;
        service_group_info.info_param_bag = (MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO*)&results[0];

        request_fields.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE_GROUP;
        request_fields.request.service_group = MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS;

        status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                        &(retrieval_criteria.memory_size));
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

        retrieval_criteria.num_of_results = 1U;

        retrieval_criteria.memory_size *= retrieval_criteria.num_of_results;
        retrieval_criteria.memory_chunk = MHSI_Test_MemMalloc(retrieval_criteria.memory_size);

        status = MHSI_API_ServiceGroupListRetrieve(handle,
                                                   MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                                   &retrieval_criteria,
                                                   &service_group_info);
        if((num_results) <= ii)
        {
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
            if(status == MHSI_API_STATUS_INFO_NOT_FOUND)
            {
                status = MHSI_API_STATUS_OK;
            }
        }
        else
        {
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

            status = Test_ServiceGroup_VerifyProps(&service_group_info, &props[ii], 1U);
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        }

        MHSI_Test_MemFree(retrieval_criteria.memory_chunk);
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_API_STATUS test_svcgroup_CreateAndRetrieve(MHSI_API_SERVICE_GROUP_TYPE retrieval_type,
                                            uint32_t group_id,
                                            bool retrieve_all,
                                            TEST_SERVICE_GROUP_PROPERTIES *props,
                                            uint32_t num_expected)
{
    MHSI_API_STATUS status;
    MHSI_API_INPUT_SERVICE_GROUP_LIST svc_grp_crit;
    MHSI_API_LIST_HANDLE handle;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];

    MHSI_CUNIT_LOG_DECLARE_FN(("test_svcgroup_CreateAndRetrieve"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_RETRIEVAL_TYPE;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = retrieval_type;

    svc_grp_crit.num_of_params = 1U;

    if(MHSI_API_SERVICE_GROUP_TYPE_CHILD == retrieval_type)
    {
        in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID;
        in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[1].element.int_value = group_id;

        svc_grp_crit.num_of_params = 2U;
    }

    svc_grp_crit.request_fields = MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS;
    svc_grp_crit.in_param_bag = in_param_bag;

    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    if(true == retrieve_all)
    {
        status = test_svcgroup_RetrieveAll(handle, props, num_expected);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    }
    else
    {
        status = test_svcgroup_RetrieveOneByOne(handle, props, num_expected);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    }

    status = MHSI_API_ServiceGroupListDestroy(handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

#if 0 /* not being used */
static void Test_ServiceGroupList_InvalidParam(void)
{
    MHSI_API_STATUS status;
    MHSI_API_INPUT_SERVICE_GROUP_LIST svc_grp_crit;
    MHSI_API_LIST_HANDLE handle;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE retrieval_criteria;
    MHSI_API_OUTPUT_SERVICE_GROUP_INFO service_group_info;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[100];

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_InvalidParam"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* NULL params to Create */
    status = MHSI_API_ServiceGroupListCreate(NULL, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INVALID_PARAMETER);

    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, NULL);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INVALID_PARAMETER);


    /* Insufficient param combination to Create */
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_RETRIEVAL_TYPE;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = MHSI_API_SERVICE_GROUP_TYPE_CHILD;

    svc_grp_crit.num_of_params = 1U;
    svc_grp_crit.request_fields = MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS;
    svc_grp_crit.in_param_bag = in_param_bag;

    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INVALID_PARAMETER);


    /* Invalid param combination to Create */
    in_param_bag[0].element.int_value = 0x1234U; /* invalid group type */

    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INVALID_PARAMETER);


    /* Invalid service group ID
     * Session create should not fail.
     */
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_RETRIEVAL_TYPE;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = MHSI_API_SERVICE_GROUP_TYPE_CHILD;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[1].element.int_value = 100U;

    svc_grp_crit.num_of_params = 2U;
    svc_grp_crit.request_fields = MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS;
    svc_grp_crit.in_param_bag = in_param_bag;

    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    status = MHSI_API_ServiceGroupListDestroy(handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);


    /* Valid service group id but belongs to a child group.
     * Session create should not fail.
     */
    in_param_bag[1].element.int_value = 1600405012U;
    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    /* Try creating another session,
     * Session create should fail.
     */
    status = MHSI_API_ServiceGroupListCreate(&svc_grp_crit, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_NOT_OK);


    /* Pass NULL params to Retrieve */
    status = MHSI_API_ServiceGroupListRetrieve(0xFFU,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                               &retrieval_criteria,
                                               &service_group_info);

    status = MHSI_API_ServiceGroupListRetrieve(handle,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_LASTVALUE,
                                               &retrieval_criteria,
                                               &service_group_info);

    status = MHSI_API_ServiceGroupListRetrieve(handle,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                               NULL,
                                               &service_group_info);

    status = MHSI_API_ServiceGroupListRetrieve(handle,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                               &retrieval_criteria,
                                               NULL);


    /* 0 memory size of Retrieve */
    service_group_info.num_results = 0U;
    service_group_info.info_param_bag = (MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO*)&results[0];


    retrieval_criteria.memory_size = 0U;
    retrieval_criteria.num_of_results = 1U;

    status = MHSI_API_ServiceGroupListRetrieve(handle,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                               &retrieval_criteria,
                                               &service_group_info);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_NOT_ENOUGH_MEMORY);


    /* Retrieval fails since the group id belongs to child group  */
    request_fields.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE_GROUP;
    request_fields.request.service_group = MHSI_TEST_SUITE_SERVICE_GROUP_LIST_ALL_FIELDS;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &(retrieval_criteria.memory_size));
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    retrieval_criteria.memory_chunk = MHSI_Test_MemMalloc(retrieval_criteria.memory_size);
    retrieval_criteria.num_of_results = 1U;
    status = MHSI_API_ServiceGroupListRetrieve(handle,
                                               MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,
                                               &retrieval_criteria,
                                               &service_group_info);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);


    /* invalid handle to Destroy */
    status = MHSI_API_ServiceGroupListDestroy(0xFFU);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INVALID_PARAMETER);

    status = MHSI_API_ServiceGroupListDestroy(handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif


#if 0 /* not being used */
static void Test_ServiceGroupList_RetreiveAllRootGroups(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_RetreiveAllRootGroups"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = test_svcgroup_CreateAndRetrieve(MHSI_API_SERVICE_GROUP_TYPE_ROOT,
                                             0U,
                                             true,
                                             f_test_service_group_root_properties_list,
                                             sizeof(f_test_service_group_root_properties_list)/
                                                 sizeof(f_test_service_group_root_properties_list[0]));

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#if 0 /* not being used */
static void Test_ServiceGroupList_RetreiveRootGroups_OneByOne(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_RetreiveRootGroups_OneByOne"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = test_svcgroup_CreateAndRetrieve(MHSI_API_SERVICE_GROUP_TYPE_ROOT,
                                             0U,
                                             false,
                                             f_test_service_group_root_properties_list,
                                             sizeof(f_test_service_group_root_properties_list)/
                                                 sizeof(f_test_service_group_root_properties_list[0]));
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#if 0 /* not being used */
static void Test_ServiceGroupList_RetreiveChildGroups_OneByOne(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_RetreiveChildGroups_OneByOne"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = test_svcgroup_CreateAndRetrieve(MHSI_API_SERVICE_GROUP_TYPE_CHILD,
                                             MHSI_TEST_SUITE_SERVICE_GROUP_ROOT_GROUP_ID,
                                             false,
                                             f_test_service_group_child_properties_list,
                                             sizeof(f_test_service_group_child_properties_list)/
                                                 sizeof(f_test_service_group_child_properties_list[0]));
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#if 0 /* not being used */
static void Test_ServiceGroupList_RetreiveAllChildGroups(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_RetreiveAllChildGroups"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = test_svcgroup_CreateAndRetrieve(MHSI_API_SERVICE_GROUP_TYPE_CHILD,
                                             MHSI_TEST_SUITE_SERVICE_GROUP_ROOT_GROUP_ID,
                                             true,
                                             f_test_service_group_child_properties_list,
                                             sizeof(f_test_service_group_child_properties_list)/
                                                 sizeof(f_test_service_group_child_properties_list[0]));

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void Test_ServiceGroupList_InvalidLanguage(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_ServiceGroupList_InvalidLanguage");
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = test_svcgroup_CreateAndRetrieve(MHSI_API_SERVICE_GROUP_TYPE_CHILD,
                                             MHSI_TEST_SUITE_SERVICE_GROUP_ROOT_GROUP_ID,
                                             true,
                                             f_test_service_group_child_properties_list,
                                             sizeof(f_test_service_group_child_properties_list)/
                                                 sizeof(f_test_service_group_child_properties_list[0]));

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

int Test_ServiceGroupList_SuiteInit(void)
{
    int ret;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_SuiteInit"));

    ret = TEST_MHSI_BB_Init();

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

int Test_ServiceGroupList_SuiteTerm(void)
{
    int ret;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ServiceGroupList_SuiteTerm"));

    ret = TEST_MHSI_BB_Term();

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ShowEventList,
 * Tests for retreiving event list using show_id
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_Test_SercviceGroupList(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
 //       { "[ServiceGroupList]Init MHSI 1",      Test_ServiceGroupList_InitValidLang},
  //      { "[ServiceGroupList]Create Invalid Params",      Test_ServiceGroupList_InvalidParam},
  //      { "[ServiceGroupList]Retreive root groups - all at once",     Test_ServiceGroupList_RetreiveAllRootGroups},
  //      { "[ServiceGroupList]Retreive root groups - one by one",      Test_ServiceGroupList_RetreiveRootGroups_OneByOne},
 //       { "[ServiceGroupList]Retreive child groups - all at once",    Test_ServiceGroupList_RetreiveAllChildGroups},
 //       { "[ServiceGroupList]Retreive child groups - one by one",     Test_ServiceGroupList_RetreiveChildGroups_OneByOne},
 //       { "[ServiceGroupList] Term MHSI 1",     Test_ServiceGroupList_Term},
        { "[ServiceGroupList]Init MHSI 2",      Test_ServiceGroupList_InitSecondaryLang},
        { "[ServiceGroupList]Set Invalid Language ",      Test_ServiceGroupList_InvalidLanguage},
        { "[ServiceGroupList] Term MHSI 2",     Test_ServiceGroupList_Term},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_Test_SercviceGroupList", Test_ServiceGroupList_SuiteInit, Test_ServiceGroupList_SuiteTerm, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_Test_SercviceGroupList"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

