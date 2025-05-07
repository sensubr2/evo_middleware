/*******************************************************************************
 * File name : mhsi_test_suite_xsi_service_key.c
 * Purpose   : This file contains test cases related to use of the XSI service
 *             key as service reference.
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlang.h"

#include "apimhsi.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_test_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_cc_iftoqc.h"
#include "dbengine_api.h"
#include "mhsi_qc_internal.h"
#include "mhsi_test_bb.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "semaphore.h"

/** Path to test database files. */
#define TEST_MHSI_XSI_DATABASE_PATH          ("/NDS/test/upc_db/xsi/")

/** Comparisson definitions to show when param bag parameters are used. */
#define TEST_MHSI_XSI_PARAM_NOT_USED         (0u)
#define TEST_MHSI_XSI_POINTER_PARAM_NOT_USED (NULL)

/** Human readable definitions to show when not using params for input. */
#define TEST_MHSI_XSI_SERVICE_ID_NOT_USED    (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_START_TIME_NOT_USED    (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_END_TIME_NOT_USED      (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_EVENT_ID_NOT_USED      (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_GROUP_ID_NOT_USED      (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_SHOW_ID_NOT_USED       (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_PROG_ID_NOT_USED       (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_FLAGS_NOT_USED         (TEST_MHSI_XSI_PARAM_NOT_USED)
#define TEST_MHSI_XSI_TITLE_STRING_NOT_USED  (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED)
#define TEST_MHSI_XSI_COUNTRY_CODE_NOT_USED  (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED)
#define TEST_MHSI_XSI_EVENT_REF_NOT_USED     (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED)
#define TEST_MHSI_XSI_CONTENT_REF_NOT_USED   (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED)
#define TEST_MHSI_XSI_RELATIVE_MOVE_NOT_USED (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED)

/* Flags to configure A-Z search parameters. */
#define TEST_MHSI_XSI_FLAGS_AZ_ADULT             (0x01u << 0U)
#define TEST_MHSI_XSI_FLAGS_AZ_NOT_ADULT         (0x01u << 1U)
#define TEST_MHSI_XSI_FLAGS_AZ_COUNTRY_MATCH     (0x01u << 2U)
#define TEST_MHSI_XSI_FLAGS_AZ_COUNTRY_NO_MATCH  (0x01u << 3U)
#define TEST_MHSI_XSI_FLAGS_AZ_COMPARE_TEXT_ONLY (0x01u << 4U)
#define TEST_MHSI_XSI_SEARCH_TIMEOUT             (2U)

/*
 * Test information.
 */

/* Number of services in Service table. */
#define TEST_MHSI_XSI_NUM_SERVICES              (8u)
#define TEST_MHSI_XSI_SERVICE_IDS               { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u }

/* Number of services in ServiceGroup table. */
#define TEST_MHSI_XSI_NUM_SERVICE_GROUPS        (2u)
#define TEST_MHSI_XSI_SERVICE_GROUP_ID_1        (2u) /* Note: all services are part of this group ID. */
#define TEST_MHSI_XSI_SERVICE_GROUP_ID_2        (1u) /* Note: no services use this group ID. */

#define TEST_MHSI_XSI_SERVICE_GROUP_IDS         { TEST_MHSI_XSI_SERVICE_GROUP_ID_1, TEST_MHSI_XSI_SERVICE_GROUP_ID_2 }

/*
 * Test information about service 1.
 */

/* Number of events for service 1. */
#define TEST_MHSI_XSI_SVC_1_SERVICE_KEY         (1u)
#define TEST_MHSI_XSI_SVC_1_NUM_EVENTS          (72u)

/* Properties of event 1 on service 1. */
#define TEST_MHSI_XSI_SVC_1_EVENT_1_START_TIME  (1342087597u)
#define TEST_MHSI_XSI_SVC_1_EVENT_1_EVENT_ID    (1u)
#define TEST_MHSI_XSI_SVC_1_EVENT_1_EVENT_TITLE ("Random event name -3968389337343254466")
#define TEST_MHSI_XSI_SVC_1_EVENT_1_CONTENT_REF ("crid://nds.com/auto_test#imi:-3697143197908419373")
#define TEST_MHSI_XSI_SVC_1_EVENT_1_EVENT_REF   ("crid://nds.com/auto_test#imi:-3711491817515515352")

/* Start times for other events. */
#define TEST_MHSI_XSI_SVC_1_EVENT_10_START_TIME (1342119997u)
#define TEST_MHSI_XSI_SVC_1_EVENT_60_START_TIME (1342299997u)
#define TEST_MHSI_XSI_SVC_1_EVENT_72_START_TIME (1342343197u)

/*
 * Test information about service groups.
 */

/* Properties of group type MHSI_API_GROUP_TYPE_SERIES. */
#define TEST_MHSI_XSI_GROUP_ID_SERIES               (1u)
#define TEST_MHSI_XSI_GROUP_ID_SERIES_NUM_EVENTS    (25u)
#define TEST_MHSI_XSI_GROUP_ID_SERIES_PROG_1_ID     (680220407u)
#define TEST_MHSI_XSI_GROUP_ID_SERIES_PROG_1_SVC_ID (1u)
#define TEST_MHSI_XSI_GROUP_ID_SERIES_PROG_1_EVT_ID (14u)


/* Properties of group type MHSI_API_GROUP_TYPE_SHOW. */
#define TEST_MHSI_XSI_SHOW_ID                       (5u)
#define TEST_MHSI_XSI_SHOW_NUM_EVENTS               (23u)

/*
 * Test information about service searches.
 */

/* Event title values for A-Z search. */
#define TEST_MHSI_XSI_SVC_INVALID_REF               ("abcdefghijklmnoprstuvwxyz")
#define TEST_MHSI_XSI_SVC_EVENT_TITLE_PREFIX        ("Random event name 1")
#define TEST_MHSI_XSI_SVC_EVENT_TITLE_MATCHES       (7u)

/* Event title values for time window search.*/
#define TEST_MHSI_XSI_SVC_TIME_WINDOW_START               (TEST_MHSI_XSI_SVC_1_EVENT_1_START_TIME)
#define TEST_MHSI_XSI_SVC_TIME_WINDOW_END                 (TEST_MHSI_XSI_SVC_1_EVENT_10_START_TIME)
#define TEST_MHSI_XSI_SVC_TIME_WINDOW_MATCHES             (39u)
/* There are 3 events at the end of the list that have the
 * same start time. Therefore when we move to one of them using
 * the service locator we expect all 3 to be returned. */
#define TEST_MHSI_XSI_SVC_TIME_WINDOW_LAST_MATCH_SVC_KEY  (1u)
#define TEST_MHSI_XSI_SVC_TIME_WINDOW_LAST_MATCH_EVT_ID   (10u)
#define TEST_MHSI_XSI_SVC_TIME_WINDOW_LAST_MATCH_NUM_SVCS (3u)

/** Previous configuration of database columns (to avoid impacting other tests) */
static uint32_t f_test_mhsi_xsi_prev_cfg_svc_db_cols = 0u;

/* Semaphore used when creating lists. */
static sem_t    f_test_mhsi_xsi_search_az_sem;

/**
 * @brief Pends on semphore with timeout.
 */
static MHSI_CUNIT_STATUS TEST_mhsi_xsi_PendOnAsyncReturn(
                                                    sem_t      *p_sem,
                                                    int         timeout,
                                                    const char *description)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;
    struct timespec ts;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_mhsi_xsi_PendOnAsyncReturn"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        TEST_FAIL("clock_gettime() FAILED");
        MHSI_CUNIT_LOG_INFO(("TEST_mhsi_xsi_PendOnAsyncReturn(%s): clock_gettime() FAILED", description));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Waiting on semaphore for %u seconds: \"%s\"", timeout, description));
        ts.tv_sec += timeout;
        if (sem_timedwait(p_sem, &ts) == 0)
        {
            status = MHSI_CUNIT_STATUS_OK;
        }
        else
        {
            TEST_FAIL("sem_timedwait() FAILED");
            MHSI_CUNIT_LOG_ERR(("TEST_mhsi_xsi_PendOnAsyncReturn(%s): sem_timedwait() FAILED with TIMED OUT", description));
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return status;
}

/**
 * Configure to use XSI service key in MHSI configuration.
 */
static void MHSI_suite_xsi_SetConfigurationToXsi(bool use_xsi_service_key)
{
    MHSI_CFG_ALL_INFO *p_mhsi_cfg;
    bool               new_val;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_SetConfigurationToXsi"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&p_mhsi_cfg);

    /* Set expecting to use service key. */
    p_mhsi_cfg->use_service_key_reference = use_xsi_service_key;
    new_val = MHSI_CFG_UsingServiceKeyReference();
    TEST_ASSERT_EQUAL(new_val, use_xsi_service_key);

    /* Set expecting to retrieve service key column in Service table. */
    if (true == use_xsi_service_key)
    {
        f_test_mhsi_xsi_prev_cfg_svc_db_cols = p_mhsi_cfg->service_db_columns;

        MHSI_SET_STATUS(p_mhsi_cfg->service_db_columns,
                        MHSI_CONFIG_SERVICE_DB_FIELD_KEY);

        MHSI_SET_STATUS(p_mhsi_cfg->service_db_columns,
                        MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG);

        MHSI_SET_STATUS(p_mhsi_cfg->service_db_columns,
                        MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG);

    }
    else
    {
        /* Revert previous configuration. */
        p_mhsi_cfg->service_db_columns = f_test_mhsi_xsi_prev_cfg_svc_db_cols;
    }

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * @brief Prints an out param returned from a query.
 */
static void MHSI_suite_xsi_PrintParam(const MHSI_API_OUT_PARAM_BAG_PARAMETER *p_out_param)
{
    MHSI_API_OUT_PARAM_EVENT_BASIC_INFO  *p_basic_info;
    MHSI_API_OUT_PARAM_CONTENT_REF       *p_content_ref;
    MHSI_API_OUT_PARAM_EVENT_REF         *p_event_ref;
    MHSI_API_OUT_PARAM_GROUP_INFO        *p_group_info;
    MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS *p_offer_ids;
    MHSI_API_GROUP_INFO_EX               *p_group;
    SYSTEMSTRING_Handle                   string;
    uint8_t                               title[MHSI_MAX_EVT_DESCR_LEN] = {0};
    uint32_t                              length;
    uint32_t                              actual_length = 0u;
    char                                  tmp_dump[360];
    uint32_t                              ii;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_PrintParamBag"));

    if (p_out_param->validity == MHSI_API_PARAMETER_VALIDITY_VALID)
    {
        switch (p_out_param->result_params)
        {
            /* ===== Basic Information ==== */
            case MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO:
                p_basic_info = p_out_param->element.aggr_data.pdata;
                MHSI_CUNIT_LOG_INFO(("Service Key: %u  Event ID: %u  Start Time: %u  Duration: %u  Flag: %X  Genre: %X  SubGenre: %X",
                            p_basic_info->skey,
                            p_basic_info->event_id,
                            p_basic_info->start_date_time,
                            p_basic_info->duration,
                            p_basic_info->flags,
                            p_basic_info->genre,
                            p_basic_info->sub_genre,
                            p_basic_info->sref.network_id,
                            p_basic_info->sref.ts_id,
                            p_basic_info->sref.service_id));
                break;

            /* ===== Service service Key  ==== */
            case MHSI_API_RESULT_PARAM_TYPE_SERVICE_SERVICE_KEY:
                MHSI_CUNIT_LOG_INFO(("Service Key: %u", p_out_param->element.int_value));
                break;

            /* ===== Service offer ID ==== */
            case MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID:
                p_offer_ids = p_out_param->element.aggr_data.pdata;
                for (ii = 0u; ii < p_offer_ids->numOfferIds; ii++)
                {
                    MHSI_CUNIT_LOG_INFO(("Offer ID %u: %u", ii, p_offer_ids[ii].offerIds));
                }
                break;

            /* ===== Service Logo ==== */
            case MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI:
                if (MHSI_API_STRING_TYPE_PLAINSTRING == p_out_param->element.string_data.string_type)
                {
                    MHSI_CUNIT_LOG_INFO(("Service Logo: '%s'",
                                         p_out_param->element.string_data.string_element.plain_string.string));
                }
                break;

            /* ===== Service Flags ==== */
            case MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS:
                MHSI_CUNIT_LOG_INFO(("Service Flags: %u", p_out_param->element.int_value));
                break;

            /* ===== Event Title ==== */
            case MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE:
                string = p_out_param->element.string_data.string_element.system_string;
                if (SYSTEMSTRING_STATUS_OK ==
                        SYSTEMSTRING_GetByteLength(string,
                                                   SYSTEMSTRING_ENCODING_UNCHANGED,
                                                   &length))
                {
                    if (0U != length)
                    {
                        if (SYSTEMSTRING_STATUS_OK ==
                                SYSTEMSTRING_GetBytes(string,
                                                      SYSTEMSTRING_ENCODING_UNCHANGED,
                                                      length,
                                                      &actual_length,
                                                      title))
                        {
                            MHSI_CUNIT_LOG_INFO(("Event Title: '%s'",title));
                        }
                        else
                        {
                            MHSI_CUNIT_LOG_ERR(("SYSTEMSTRING_GetBytes() failed"));
                        }
                    }
                }
                else
                {
                    MHSI_CUNIT_LOG_ERR(("SYSTEMSTRING_GetByteLength() failed"));
                }
                break;

            /* ===== Event Group ==== */
            case MHSI_API_RESULT_PARAM_TYPE_GROUP_INFO:
                p_group_info = p_out_param->element.aggr_data.pdata;
                MHSI_CUNIT_LOG_INFO(("Group universal PID: %u  Universal expiration time: %u",
                                     p_group_info->upid,
                                     p_group_info->upid_expiration_time));

                for (ii = 0u; ii < p_group_info->n_groups; ii++)
                {
                    p_group = &(p_group_info->group_info[ii]);
                    MHSI_CUNIT_LOG_INFO(("Group %u: Expiration Time: %u  Group ID: %u  Group type: %u",
                                         ii,
                                         p_group->group_expiration_time,
                                         p_group->group_id,
                                         p_group->group_type));
                }
                break;

            /* ===== Event event ref ==== */
            case MHSI_API_RESULT_PARAM_TYPE_EVENT_REF:
                p_event_ref = p_out_param->element.aggr_data.pdata;
                length = p_out_param->element.aggr_data.data_len;
                if (0u != length)
                {
                    strncpy(tmp_dump,(char *)p_event_ref->event_ref,p_event_ref->event_ref_length);
                    tmp_dump[p_event_ref->event_ref_length] = 0;
                    MHSI_CUNIT_LOG_INFO(("Event Ref (%u): '%s'",
                                         p_event_ref->event_ref_length,
                                         tmp_dump));
                }
                break;

            /* ===== Event content ref ==== */
            case MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF:
                p_content_ref = p_out_param->element.aggr_data.pdata;
                length = p_out_param->element.aggr_data.data_len;
                if (0u != length)
                {
                    strncpy(tmp_dump,(char *)p_content_ref->content_ref,p_content_ref->content_ref_length);
                    tmp_dump[p_content_ref->content_ref_length] = 0;
                    MHSI_CUNIT_LOG_INFO(("Content Ref (%u): '%s'",
                                         p_content_ref->content_ref_length,
                                         tmp_dump));
                }
                break;

            default:
                break;
        }
    }
}

/**
 * @brief Checks the output event info, currently just printing the out parameters.
 */
static void MHSI_suite_xsi_CheckOutputEvents(const MHSI_API_OUTPUT_EVENT_EX *p_output_events)
{
    MHSI_API_EVENT_RESULT *p_event_results;
    uint32_t pp;
    uint32_t ii;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CheckOutput"));

    MHSI_CUNIT_LOG_INFO(("Total Event Count: %u",
                         p_output_events->num_of_results));

    for (ii = 0u; ii < p_output_events->num_of_results; ii++)
    {
        p_event_results = &(p_output_events->event_results[ii]);

        MHSI_CUNIT_LOG_INFO(("Event %u: (%u params)",
                             ii, p_event_results->num_of_result_params));

        for (pp = 0u; pp < p_event_results->num_of_result_params; pp++)
        {
            MHSI_suite_xsi_PrintParam(&(p_event_results->result_param_bag[pp]));
        }
    }
}

/**
 * @brief Checks the output service info, currently just printing the out parameters.
 */
static void MHSI_suite_xsi_CheckOutputServices(const MHSI_API_OUTPUT_SERVICE_INFO *p_output_services)
{
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO *p_service_results;
    uint32_t pp;
    uint32_t ii;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CheckOutput"));

    MHSI_CUNIT_LOG_INFO(("Total Event Count: %u",
                         p_output_services->numResults));

    for (ii = 0u; ii < p_output_services->numResults; ii++)
    {
        p_service_results = &(p_output_services->info_param_bag[ii]);

        MHSI_CUNIT_LOG_INFO(("Service %u: (%u params)",
                             ii, p_service_results->num_of_result_params));

        for (pp = 0u; pp < p_service_results->num_of_result_params; pp++)
        {
            MHSI_suite_xsi_PrintParam(&(p_service_results->result_param_bag[pp]));
        }
    }
}

/**
 * @brief Checks the output search info, currently just printing the out parameters.
 */
static void MHSI_suite_xsi_CheckSearchOutput(uint32_t                      num_results,
                                             const MHSI_API_SEARCH_RESULT *p_search_results)
{
    MHSI_API_EVENT_RESULT *p_event_results;
    uint32_t pp;
    uint32_t ii;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CheckSearchOutput"));

    /* Verify the results */
    for (ii = 0U; ii < num_results; ii++)
    {
        p_event_results = &p_search_results->result_element.relative_event_info->event_results[ii];

        MHSI_CUNIT_LOG_INFO(("Event %u: (%u params)",
                             ii, p_event_results->num_of_result_params));

        for (pp = 0u; pp < p_event_results->num_of_result_params; pp++)
        {
            MHSI_suite_xsi_PrintParam(&(p_event_results->result_param_bag[pp]));
        }
    }
}

/**
 * @brief Creates a start time in param.
 */
static void MHSI_suite_xsi_CreateStartTimeParam(uint32_t                         start_time,
                                                MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    MHSI_API_IN_PARAM_START_TIME *p_start_time_param;

    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_UNDEF;
    p_in_param->element.aggr_data.pdata    = malloc(sizeof(MHSI_API_IN_PARAM_START_TIME));
    if (NULL != p_in_param->element.aggr_data.pdata)
    {
        p_in_param->param_type                 = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
        p_in_param->operator                   = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
        p_in_param->element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);
        p_start_time_param = ((MHSI_API_IN_PARAM_START_TIME*)p_in_param->element.aggr_data.pdata);
        p_start_time_param->start_time           = start_time;
        p_start_time_param->inclusive_start_time = true;
    }
}

/**
 * @brief Creates a end time in param.
 */
static void MHSI_suite_xsi_CreateEndTimeParam(uint32_t                         end_time,
                                              MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    MHSI_API_IN_PARAM_END_TIME *p_end_time_param;

    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_UNDEF;
    p_in_param->element.aggr_data.pdata    = malloc(sizeof(MHSI_API_IN_PARAM_END_TIME));
    if (NULL != p_in_param->element.aggr_data.pdata)
    {
        p_in_param->param_type                 = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
        p_in_param->operator                   = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
        p_in_param->element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);
        p_end_time_param = ((MHSI_API_IN_PARAM_END_TIME*)p_in_param->element.aggr_data.pdata);
        p_end_time_param->end_time           = end_time;
        p_end_time_param->inclusive_end_time = true;
    }
}

/**
 * @brief Creates a service key in param.
 */
static void MHSI_suite_xsi_CreateServiceKeyParam(uint32_t                            num_svc_ids,
                                                 const uint32_t                     *p_svc_id,
                                                 MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    uint32_t                            ii;
    MHSI_API_IN_PARAM_SERVICE_KEY_LIST *p_svc_list_param;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CreateServiceKeyParam"));

    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_UNDEF;
    p_in_param->element.aggr_data.pdata  = malloc(sizeof(MHSI_API_IN_PARAM_SERVICE_KEY_LIST));
    if (NULL != p_in_param->element.aggr_data.pdata)
    {
        p_svc_list_param = ((MHSI_API_IN_PARAM_SERVICE_KEY_LIST*)p_in_param->element.aggr_data.pdata);
        p_svc_list_param->service_keys = malloc(num_svc_ids * sizeof(uint32_t));
        if (NULL != p_svc_list_param->service_keys)
        {
            p_in_param->param_type                 = MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST;
            p_in_param->operator                   = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
            p_in_param->element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_KEY_LIST);

            p_svc_list_param->num_of_service_keys  = num_svc_ids;
            for (ii = 0u; ii < num_svc_ids; ii++)
            {
                p_svc_list_param->service_keys[ii]     = p_svc_id[ii];
            }
        }
    }
}

/**
 * @brief Creates a service group in param.
 */
static void MHSI_suite_xsi_CreateServiceGroupParam(uint32_t                            num_svc_groups,
                                                   const uint32_t                     *p_svc_groups,
                                                   MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    uint32_t                             ii;
    MHSI_API_IN_PARAM_SERVICE_GROUP_IDS *p_svc_group_ids;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CreateServiceKeyParam"));

    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_UNDEF;
    p_in_param->element.aggr_data.pdata  = malloc(sizeof(MHSI_API_IN_PARAM_SERVICE_GROUP_IDS));
    if (NULL != p_in_param->element.aggr_data.pdata)
    {
        p_svc_group_ids = ((MHSI_API_IN_PARAM_SERVICE_GROUP_IDS*)p_in_param->element.aggr_data.pdata);
        p_svc_group_ids->service_group_ids = malloc(num_svc_groups * sizeof(uint32_t));
        if (NULL != p_svc_group_ids->service_group_ids)
        {
            p_in_param->param_type                 = MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS;
            p_in_param->operator                   = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
            p_in_param->element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_GROUP_IDS);

            p_svc_group_ids->num_service_group_ids = num_svc_groups;
            for (ii = 0u; ii < num_svc_groups; ii++)
            {
                p_svc_group_ids->service_group_ids[ii] = p_svc_groups[ii];
            }
        }
    }
}

/**
 * @brief Creates a event ID in param.
 */
static void MHSI_suite_xsi_CreateEventIdParam(uint32_t                            event_id,
                                              MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    p_in_param->param_type        = MHSI_API_IN_PARAM_TYPE_I_EVENT_ID;
    p_in_param->operator          = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    p_in_param->element.int_value = event_id;
}

/**
 * @brief Creates a group ID in param.
 */
static void MHSI_suite_xsi_CreateGroupIdParam(uint32_t                            group_id,
                                              MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    p_in_param->param_type        = MHSI_API_IN_PARAM_TYPE_I_GROUP_ID;
    p_in_param->operator          = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    p_in_param->element.int_value = group_id;
}

/**
 * @brief Creates a show ID in param.
 */
static void MHSI_suite_xsi_CreateShowIdParam(uint32_t                            show_id,
                                             MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    p_in_param->param_type        = MHSI_API_IN_PARAM_TYPE_I_SHOW_ID;
    p_in_param->operator          = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    p_in_param->element.int_value = show_id;
}

/**
 * @brief Creates a prog ID in param.
 */
static void MHSI_suite_xsi_CreateProgIdParam(uint32_t                            prog_id,
                                             MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    p_in_param->param_type        = MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID;
    p_in_param->operator          = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    p_in_param->element.int_value = prog_id;
}

/**
 * @brief Creates a group ID in param.
 */
static void MHSI_suite_xsi_CreateServiceGroupIdParam(uint32_t                            service_group_id,
                                                     MHSI_API_IN_PARAM_BAG_PARAMETER    *p_in_param)
{
    p_in_param->param_type        = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID;
    p_in_param->operator          = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    p_in_param->element.int_value = service_group_id;
}

/**
 * @brief Creates a string in param.
 */
static MHSI_INT_STATUS MHSI_suite_xsi_CreateStringParam(const char                      *p_content_ref,
                                                        MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    MHSI_INT_STATUS     status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       sys_status;
    SYSTEMSTRING_Handle sys_string;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CreateContentRefParam"));

    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_UNDEF;
    sys_status = SYSTEMSTRING_Create((uint8_t*)p_content_ref,
                                     (uint8_t)(strlen(p_content_ref)),
                                     SYSTEMSTRING_ENCODING_DVB,
                                     SYSTEMLANG_TO_NUMBER('e','n','g'),
                                     true,
                                     &sys_string);
    TEST_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
    if (SYSTEMSTRING_STATUS_OK == sys_status)
    {
        p_in_param->element.string_data.string_type                  = MHSI_API_STRING_TYPE_SYSTEMSTRING;
        p_in_param->element.string_data.string_element.system_string = sys_string;
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/**
 * @brief Creates a content ref in param.
 */
static void MHSI_suite_xsi_CreateContentRefParam(const char                      *p_content_ref,
                                                 MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    if (MHSI_INT_STATUS_OK == MHSI_suite_xsi_CreateStringParam(p_content_ref, p_in_param))
    {
        p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF;
        p_in_param->operator   = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    }
}

/**
 * @brief Creates a event ref in param.
 */
static void MHSI_suite_xsi_CreateEventRefParam(const char                      *p_event_ref,
                                               MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    if (MHSI_INT_STATUS_OK == MHSI_suite_xsi_CreateStringParam(p_event_ref, p_in_param))
    {
        p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
        p_in_param->operator   = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    }
}

/**
 * @brief Creates a event title in param.
 */
static void MHSI_suite_xsi_CreateEventTitleParam(const char                      *p_title_string,
                                                 MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    if (MHSI_INT_STATUS_OK == MHSI_suite_xsi_CreateStringParam(p_title_string, p_in_param))
    {
        p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE;
        p_in_param->operator   = MHSI_API_PARAMETER_OPERATOR_CONTAINS;
    }
}

/**
 * @brief Creates a adult flag in param.
 */
static void MHSI_suite_xsi_CreateAdultFlagParam(bool                             equal_to,
                                                MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT;
    if (true == equal_to)
    {
        p_in_param->operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    }
    else
    {
        p_in_param->operator = MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO;
    }
}

/**
 * @brief Creates a country code in param.
 */
static void MHSI_suite_xsi_CreateCountryCodeParam(bool                             equal_to,
                                                  uint8_t                         *p_country_code,
                                                  MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_param)
{
    MHSI_API_STRING_DATA string_data;

    p_in_param->param_type = MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE;
    if (true == equal_to)
    {
        p_in_param->operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    }
    else
    {
        p_in_param->operator = MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO;
    }

    string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    string_data.string_element.plain_string.string        = p_country_code;
    string_data.string_element.plain_string.string_length = 3u;
    p_in_param->element.string_data = string_data;
}

/**
 * @brief Cleans up memory allocated for in params.
 */
static void MHSI_suite_xsi_CleanUpInParams(uint32_t                         num_params,
                                           MHSI_API_IN_PARAM_BAG_PARAMETER *p_in_params)
{
    uint32_t                             ii;
    MHSI_API_IN_PARAM_SERVICE_KEY_LIST  *p_svc_list_param;
    MHSI_API_IN_PARAM_SERVICE_GROUP_IDS *p_svc_group_ids;
    SYSTEMSTRING_Handle                  sys_string;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_CleanUpInParams"));

    /* Free input memory */
    for (ii = 0u; ii < num_params; ii++)
    {
        switch (p_in_params[ii].param_type)
        {
            case MHSI_API_IN_PARAM_TYPE_A_START_TIME:
            case MHSI_API_IN_PARAM_TYPE_A_END_TIME:
                if (NULL != p_in_params[ii].element.aggr_data.pdata)
                {
                    free(p_in_params[ii].element.aggr_data.pdata);
                }
                break;

            case MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST:
                if (NULL != p_in_params[ii].element.aggr_data.pdata)
                {
                    p_svc_list_param = ((MHSI_API_IN_PARAM_SERVICE_KEY_LIST*)
                                         p_in_params[ii].element.aggr_data.pdata);
                    if (NULL != p_svc_list_param->service_keys)
                    {
                        free(p_svc_list_param->service_keys);
                    }
                    free(p_in_params[ii].element.aggr_data.pdata);
                }
                break;

            case MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS:
                if (NULL != p_in_params[ii].element.aggr_data.pdata)
                {
                    p_svc_group_ids = ((MHSI_API_IN_PARAM_SERVICE_GROUP_IDS*)
                                         p_in_params[ii].element.aggr_data.pdata);
                    if (NULL != p_svc_group_ids->service_group_ids)
                    {
                        free(p_svc_group_ids->service_group_ids);
                    }
                    free(p_in_params[ii].element.aggr_data.pdata);
                }
                break;

            case MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF:
            case MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF:
            case MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE:
                if (p_in_params[ii].element.string_data.string_type == MHSI_API_STRING_TYPE_SYSTEMSTRING)
                {
                    sys_string = p_in_params[ii].element.string_data.string_element.system_string;
                    if (SYSTEMSTRING_NULL_HANDLE != sys_string)
                    {
                        (void)SYSTEMSTRING_Destroy(sys_string);
                    }
                }
                break;

            case MHSI_API_IN_PARAM_TYPE_I_EVENT_ID:
            case MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID:
            case MHSI_API_IN_PARAM_TYPE_I_GROUP_ID:
            case MHSI_API_IN_PARAM_TYPE_I_SHOW_ID:
            case MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID:
            case MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT:
            case MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE:
                /* Nothing to free */
                break;

            default:
                TEST_FAIL(("Unexpected in param type in input bag - potential memory leak"));
                TEST_ASSERT_EQUAL(p_in_params[ii].param_type, MHSI_API_IN_PARAM_TYPE_UNDEF);
                break;
        }
    }
}

/**
 * @brief Configures the memory requirement for an event query.
 */
static void MHSI_suite_xsi_ConfigureMemoryForEventQuery(MHSI_API_INPUT_EVENT_EX *p_input_event)
{
    MHSI_API_STATUS status;
    uint32_t        memory_chunk_value = 0;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_ConfigureMemoryForEventQuery"));

    status = MHSI_API_ComputeMemorySize(p_input_event->request_fields,
                                        p_input_event->in_param_bag,
                                        p_input_event->num_of_params,
                                        &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    p_input_event->memory_chunk = (uint8_t*)malloc(p_input_event->num_of_results *
                                                   memory_chunk_value);
    p_input_event->memory_size  = (p_input_event->num_of_results *
                                   memory_chunk_value);
}

/**
 * @brief Configures the memory requirement for a service query.
 */
static void MHSI_suite_xsi_ConfigureMemoryForServiceQuery(MHSI_API_INPUT_SERVICE_INFO *p_input_service)
{
    MHSI_API_STATUS                    status;
    uint32_t                           memory_chunk_value = 0;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_ConfigureMemoryForServiceQuery"));

    request_fields.request_type    = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE;
    request_fields.request.service = p_input_service->request_fields;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    p_input_service->memory_chunk = (uint8_t *)malloc(p_input_service->num_of_results *
                                                      memory_chunk_value);
    p_input_service->memory_size = (p_input_service->num_of_results *
                                    memory_chunk_value);

}

/**
 * @brief Configures the memory requirement for a service query.
 */
static void MHSI_suite_xsi_ConfigureMemoryForServiceListQuery(const MHSI_API_INPUT_SERVICE_LIST    *p_input_service_list,
                                                              MHSI_API_INPUT_SERVICE_LIST_RETRIEVE *p_list_retrieve)
{
    MHSI_API_STATUS                    status;
    uint32_t                           memory_chunk_value = 0;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_ConfigureMemoryForServiceListQuery"));

    request_fields.request_type    = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE;
    request_fields.request.service = p_input_service_list->request_fields;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    p_list_retrieve->memory_chunk = (uint8_t *)malloc(p_list_retrieve->num_of_results *
                                                      memory_chunk_value);
    p_list_retrieve->memory_size = (p_list_retrieve->num_of_results *
                                    memory_chunk_value);

}

/**
 * @brief Cleans up memory allocated for the query.
 */
static void MHSI_suite_xsi_CleanUpMemoryChunk(void *p_memory_chunk)
{
    /* Free memory chunk */
    if (NULL != p_memory_chunk)
    {
        free(p_memory_chunk);
    }
}

/**
 * @brief Callback when search completes.
 */
static MHSI_CUNIT_STATUS MHSI_suite_xsi_SearchCallback(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        MHSI_API_SEARCH_STATUS search_status)
{
    if ((search_status == MHSI_API_SEARCH_STATUS_COMPLETE) ||
        (search_status == MHSI_API_SEARCH_STATUS_PARTIAL))
    {
        (void)sem_post(&f_test_mhsi_xsi_search_az_sem);
    }

    return MHSI_API_STATUS_OK;
}

/**
 * @brief Starts a search.
 */
static MHSI_API_STATUS MHSI_suite_xsi_StartSearch(const MHSI_API_SEARCH_CRITERIA *p_search_criteria,
                                                  MHSI_API_SEARCH_HANDLE         *p_search_handle)
{
    MHSI_API_STATUS ret_status = MHSI_API_STATUS_OK;
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_StartSearch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Create a search session */
    status = MHSI_API_CreateSearchSession(MHSI_suite_xsi_SearchCallback,
                                          p_search_handle);
    if (MHSI_API_STATUS_OK != status)
    {
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        ret_status = MHSI_API_STATUS_NOT_OK;
    }

    /* Start a search.
     * This will construct and prepare queries that will be used by MHSI_API_GetSearchResults() */
    status = MHSI_API_StartSearch(p_search_criteria,
                                  *p_search_handle);
    if (MHSI_API_STATUS_OK != status)
    {
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        ret_status = MHSI_API_STATUS_NOT_OK;
    }

    status = TEST_mhsi_xsi_PendOnAsyncReturn(
                                &f_test_mhsi_xsi_search_az_sem,
                                TEST_MHSI_XSI_SEARCH_TIMEOUT,
                                "Waiting for MHSI_API_StartSearch() callback");
    if (MHSI_CUNIT_STATUS_OK != status)
    {
        TEST_ASSERT_EQUAL(status, MHSI_CUNIT_STATUS_OK);
        ret_status = MHSI_API_STATUS_NOT_OK;
    }

    MHSI_CUNIT_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/**
 * @brief Retrieves the search results.
 */
static MHSI_CUNIT_STATUS MHSI_suite_xsi_GetSearchResults(
                            MHSI_API_SEARCH_HANDLE          search_handle,
                            const MHSI_API_SEARCH_RELATIVE *p_search_relative,
                            uint32_t                        expected_num_results)
{
    MHSI_API_STATUS                     status;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria = {0};
    MHSI_API_OUTPUT_EVENT_EX            output_event = {0};
    uint32_t                            get_count    = 100u;
    int32_t                             result_count = 0u;
    MHSI_API_SEARCH_RESULT              search_results;
    uint32_t                            memory_chunk_value;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_GetSearchResults"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    output_event.num_of_results = 0u;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING;
    status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    p_search_relative->in_param_bag,
                    p_search_relative->num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_results.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_results.result_element.relative_event_info = &output_event;


    status = MHSI_API_GetSearchResults(search_handle,
                                       &get_criteria,
                                       &search_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    status = MHSI_API_GetSearchResultsCount(search_handle,
                                            &result_count);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    TEST_ASSERT_EQUAL(result_count, expected_num_results);
    MHSI_CUNIT_LOG_INFO(("Got %u results, expected %u", result_count, expected_num_results));

    if (MHSI_API_STATUS_OK == status)
    {
        MHSI_suite_xsi_CheckSearchOutput(result_count, &search_results);
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Perform search based on input parameters.
 *
 * Exercises:
 *  - MHSI_API_StartSearch()
 *  - MHSI_API_MoveSearchRelative() (not all cases)
 *  - MHSI_API_GetSearchResults()
 *  - MHSI_API_GetSearchResultsCount()
 */
static MHSI_API_STATUS MHSI_suite_xsi_TestSearchBy(const char                   *p_search_text,
                                                   uint8_t                      *p_country_code,
                                                   uint32_t                      filter_flags,
                                                   uint32_t                      start_time,
                                                   uint32_t                      end_time,
                                                   uint32_t                      num_svc_ids,
                                                   const uint32_t               *p_svc_ids,
                                                   const MHSI_API_RELATIVE_MOVE *p_rel_move,
                                                   uint32_t                      expected_num_results)
{
    MHSI_API_STATUS                  status;
    MHSI_API_SEARCH_CRITERIA         search_criteria;
    MHSI_API_SEARCH_RELATIVE         search_relative;
    MHSI_API_SEARCH_HANDLE           search_handle;
    MHSI_API_IN_PARAM_BAG_PARAMETER  in_param_bag[10u];

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_TestSearchBy"));

    search_relative.in_param_bag  = &in_param_bag[0];
    search_relative.num_of_params = 0u;

    p_country_code = p_country_code;

    /* Configure input params (can allocate memory). */
    if (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED != p_search_text)
    {
        MHSI_suite_xsi_CreateEventTitleParam(p_search_text, &in_param_bag[search_relative.num_of_params]);
        search_relative.num_of_params++;
        search_relative.order         = MHSI_API_EVENT_SORT_BY_AZ_ORDER;
    }

    if (TEST_MHSI_XSI_PARAM_NOT_USED != filter_flags)
    {
        if (filter_flags & TEST_MHSI_XSI_FLAGS_AZ_ADULT)
        {
            MHSI_suite_xsi_CreateAdultFlagParam(true, &in_param_bag[search_relative.num_of_params]);
            search_relative.num_of_params++;
        }
        if (filter_flags & TEST_MHSI_XSI_FLAGS_AZ_NOT_ADULT)
        {
            MHSI_suite_xsi_CreateAdultFlagParam(false, &in_param_bag[search_relative.num_of_params]);
            search_relative.num_of_params++;
        }
        if (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED != p_country_code)
        {
            if (filter_flags & TEST_MHSI_XSI_FLAGS_AZ_COUNTRY_MATCH)
            {
                MHSI_suite_xsi_CreateCountryCodeParam(true, p_country_code, &in_param_bag[search_relative.num_of_params]);
                search_relative.num_of_params++;
            }
            if (filter_flags & TEST_MHSI_XSI_FLAGS_AZ_COUNTRY_NO_MATCH)
            {
                MHSI_suite_xsi_CreateCountryCodeParam(false, p_country_code, &in_param_bag[search_relative.num_of_params]);
                search_relative.num_of_params++;
            }
        }
    }

    if ((TEST_MHSI_XSI_PARAM_NOT_USED         != num_svc_ids) &&
        (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED != p_svc_ids))
    {
        MHSI_suite_xsi_CreateServiceKeyParam(num_svc_ids, p_svc_ids, &in_param_bag[search_relative.num_of_params]);
        search_relative.num_of_params++;
        search_relative.order         = MHSI_API_EVENT_SORT_BY_TIME_AND_LCN;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != start_time)
    {
        MHSI_suite_xsi_CreateStartTimeParam(start_time, &in_param_bag[search_relative.num_of_params]);
        search_relative.num_of_params++;
        search_relative.order         = MHSI_API_EVENT_SORT_BY_TIME;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != end_time)
    {
        MHSI_suite_xsi_CreateEndTimeParam(end_time, &in_param_bag[search_relative.num_of_params]);
        search_relative.num_of_params++;
    }

    search_criteria.criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
    search_criteria.search_element.relative = &search_relative;

    /* Search for information. */
    status = MHSI_suite_xsi_StartSearch(&search_criteria,
                                           &search_handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    if (MHSI_API_STATUS_OK == status)
    {
        /* Perform relative move if required.. */
        if (NULL != p_rel_move)
        {
            status = MHSI_API_MoveSearchRelative(search_handle,
                                                 p_rel_move);
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        }

        /* Retrieve results and display output. */
        status = MHSI_suite_xsi_GetSearchResults(search_handle,
                                                 &search_relative,
                                                 expected_num_results);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

        status = MHSI_API_StopSearch(search_handle);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        (void)sleep(5U);
    }

    /* Clean up any allocated memory. */
    MHSI_suite_xsi_CleanUpInParams(search_relative.num_of_params,
                                   search_relative.in_param_bag);

    return status;
}

/**
 * @brief Perform event query based on input parameters.
 *
 * Exercises:
 *  - MHSI_API_GetEventInformationEx()
 *  - MHSI_API_GetEventResultsCount()
 *  - MHSI_API_GetLastEventResultWithOffset() (not all cases)
 */
static MHSI_API_STATUS MHSI_suite_xsi_TestGetEventBy(uint32_t    svc_id,
                                                     uint32_t    start_time,
                                                     uint32_t    end_time,
                                                     uint32_t    event_id,
                                                     uint32_t    group_id,
                                                     uint32_t    show_id,
                                                     uint32_t    prog_id,
                                                     const char *p_content_ref,
                                                     const char *p_event_ref,
                                                     uint32_t    expected_num_results)
{
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     expected_status;
    MHSI_API_INPUT_EVENT_EX             input_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER     in_param_bag[10u];
    uint16_t                            offset         = 0u;
    MHSI_API_EVENT_BASIC_INFO           basic_evt_info = {0u};
    uint16_t                            num_results    = 0U;
    uint32_t                            max_results    = 100u;
    MHSI_API_EVENT_RESULT               event_results[max_results];
    MHSI_API_OUTPUT_EVENT_EX            output_event;
    bool                                include_offset_api = true;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_TestGetEventBy"));

    /* Configure input params (can allocate memory). */
    input_event.num_of_params   = 0u;
    input_event.in_param_bag    = &in_param_bag[0];
    input_event.num_of_results  = max_results;
    output_event.num_of_results = 0u;
    output_event.event_results  = event_results;

    if (TEST_MHSI_XSI_PARAM_NOT_USED != svc_id)
    {
        MHSI_suite_xsi_CreateServiceKeyParam(1u, &svc_id, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != start_time)
    {
        MHSI_suite_xsi_CreateStartTimeParam(start_time, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != end_time)
    {
        MHSI_suite_xsi_CreateEndTimeParam(end_time, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != event_id)
    {
        MHSI_suite_xsi_CreateEventIdParam(event_id, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != group_id)
    {
        MHSI_suite_xsi_CreateGroupIdParam(group_id, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != show_id)
    {
        MHSI_suite_xsi_CreateShowIdParam(show_id, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_PARAM_NOT_USED != prog_id)
    {
        MHSI_suite_xsi_CreateProgIdParam(prog_id, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
    }
    if (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED != p_content_ref)
    {
        MHSI_suite_xsi_CreateContentRefParam(p_content_ref, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
        include_offset_api = true;
    }
    if (TEST_MHSI_XSI_POINTER_PARAM_NOT_USED != p_event_ref)
    {
        MHSI_suite_xsi_CreateEventRefParam(p_event_ref, &in_param_bag[input_event.num_of_params]);
        input_event.num_of_params++;
        include_offset_api = true;
    }

    if (expected_num_results == 0u)
    {
        expected_status = MHSI_API_STATUS_INFO_NOT_FOUND;
    }
    else
    {
        expected_status = MHSI_API_STATUS_OK;
    }

    /* Configure requested information. */
    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID;


    /* Query using result interface if required. */
    if (false == include_offset_api)
    {
        input_event.num_of_results = expected_num_results;
        status = MHSI_API_GetLastEventResultWithOffset(&input_event, &basic_evt_info, &offset);
        TEST_ASSERT_EQUAL(status, expected_status);
        if (MHSI_API_STATUS_OK == status)
        {
            MHSI_LOG_INFO2(("Retrieved last event: offset: %u, event_id: %u, start_time: %u, duration: %u",
                            offset,
                            basic_evt_info.event_id,
                            basic_evt_info.start_date_time,
                            basic_evt_info.duration));
        }
    }

    /* Allocate memory for query (will allocate memory). */
    MHSI_suite_xsi_ConfigureMemoryForEventQuery(&input_event);

    /* Query for result count. */
    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, expected_status);
    TEST_ASSERT_EQUAL(num_results, expected_num_results);
    MHSI_LOG_INFO2(("Query complete: result_count = %u expected count = %u",
                    num_results,
                    expected_num_results));


    /* Perform query. */
    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);
    TEST_ASSERT_EQUAL(status, expected_status);

    /* Check and display output. */
    if (MHSI_API_STATUS_OK == status)
    {
        MHSI_suite_xsi_CheckOutputEvents(&output_event);
    }

    /* Clean up any allocated memory. */
    MHSI_suite_xsi_CleanUpMemoryChunk(input_event.memory_chunk);
    MHSI_suite_xsi_CleanUpInParams(input_event.num_of_params,
                                   input_event.in_param_bag);

    return status;
}

/**
 * @brief Perform service query based on input parameters.
 *
 * Exercises:
 *  - MHSI_API_GetServiceInfo()
 */
static MHSI_API_STATUS MHSI_suite_xsi_TestGetServiceBy(uint32_t        num_svc_ids,
                                                       const uint32_t *p_svc_ids,
                                                       uint32_t        num_svc_groups,
                                                       const uint32_t *p_svc_groups,
                                                       bool            result_query,
                                                       uint32_t        expected_num_results)
{
    MHSI_API_STATUS                    status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_SERVICE_INFO        input_service;
    MHSI_API_OUTPUT_SERVICE_INFO       output_service;
    MHSI_API_IN_PARAM_BAG_PARAMETER    in_param_bag[10];
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[100];

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_TestGetServiceBy"));

    /* Configure input params (can allocate memory). */
    input_service.in_param_bag    = &in_param_bag[0];
    input_service.num_of_params   = 0u;
    input_service.num_of_results  = expected_num_results;
    output_service.numResults     = 0u;
    output_service.info_param_bag = &results[0];

    if (0u != num_svc_ids)
    {
        MHSI_suite_xsi_CreateServiceKeyParam(num_svc_ids,
                                             p_svc_ids,
                                             &in_param_bag[input_service.num_of_params]);
        input_service.num_of_params++;
    }

    if (0u != num_svc_groups)
    {
        MHSI_suite_xsi_CreateServiceGroupParam(num_svc_groups,
                                               p_svc_groups,
                                               &in_param_bag[input_service.num_of_params]);
        input_service.num_of_params++;
    }

    /* Configure requested information. */
    input_service.request_fields  = MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST;
    input_service.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
    input_service.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_URI;
    input_service.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;
    if (true == result_query)
    {
        input_service.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT;
    }

    /* Allocate memory for query (will allocate memory). */
    MHSI_suite_xsi_ConfigureMemoryForServiceQuery(&input_service);

    /* Perform query. */
    status = MHSI_API_GetServiceInfo(&input_service, &output_service);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    /* Check and display output. */
    if (status == MHSI_API_STATUS_OK)
    {
        MHSI_suite_xsi_CheckOutputServices(&output_service);
    }

    /* Clean up any allocated memory. */
    MHSI_suite_xsi_CleanUpMemoryChunk(input_service.memory_chunk);
    MHSI_suite_xsi_CleanUpInParams(input_service.num_of_params,
                                   input_service.in_param_bag);

    return status;
}

/**
 * @brief Perform service list query based on input parameters.
 *
 * Exercises:
 *  - MHSI_API_ServiceListCreate()
 *  - MHSI_API_ServiceListRetrieveNext()
 */
static MHSI_INT_STATUS MHSI_suite_xsi_TestGetServiceListBy(uint32_t  group_id,
                                                           uint32_t  expected_num_results)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS mhsi_status;

    uint32_t                             max_results = 100u;
    MHSI_API_INPUT_SERVICE_LIST          input_service_list;
    MHSI_API_IN_PARAM_BAG_PARAMETER      in_param_bag[10u];
    MHSI_API_INPUT_SERVICE_LIST_RETRIEVE list_retrieve;
    MHSI_API_OUTPUT_SERVICE_INFO         output;
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO   results[max_results];
    MHSI_API_LIST_HANDLE                 list_handle;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_suite_xsi_TestGetServiceListBy"));

    /* Configure input params (can allocate memory). */
    input_service_list.num_of_params = 0u;
    input_service_list.in_param_bag  = in_param_bag;
    list_retrieve.num_of_results = max_results;

    if (TEST_MHSI_XSI_GROUP_ID_NOT_USED != group_id)
    {
        MHSI_suite_xsi_CreateServiceGroupIdParam(group_id, &in_param_bag[input_service_list.num_of_params]);
        input_service_list.num_of_params++;
    }

    /* Configure requested information. */
    input_service_list.request_fields  = MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_KEY;
    input_service_list.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_LCN;
    input_service_list.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
    input_service_list.request_fields |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET;

    /* Allocate memory for query (will allocate memory). */
    MHSI_suite_xsi_ConfigureMemoryForServiceListQuery(&input_service_list,
                                                      &list_retrieve);

    /* Perform query. */
    mhsi_status = MHSI_API_ServiceListCreate(&input_service_list, &list_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    if (MHSI_API_STATUS_OK == mhsi_status)
    {
        /* Retrieve output. */
        output.info_param_bag = results;
        status = MHSI_API_ServiceListRetrieveNext(list_handle, &list_retrieve, &output);
        if (0u == expected_num_results)
        {
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
        }
        else
        {
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        }
        TEST_ASSERT_EQUAL(output.numResults, expected_num_results);

        /* Check and display output. */
        if (MHSI_API_STATUS_OK == status)
        {
            MHSI_suite_xsi_CheckOutputServices(&output);
        }

        mhsi_status = MHSI_API_ServiceListDestroy(list_handle);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    }


    /* Clean up any allocated memory. */
    MHSI_suite_xsi_CleanUpMemoryChunk(list_retrieve.memory_chunk);
    MHSI_suite_xsi_CleanUpInParams(input_service_list.num_of_params,
                                   input_service_list.in_param_bag);

    return status;
}

/**
 * XSI suite initialisation.
 */
static int MHSI_SUITE_XSI_Init(void)
{
    int ret;
    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    ret = TEST_MHSI_BB_Init();

    if (0 != sem_init(&f_test_mhsi_xsi_search_az_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init(f_test_mhsi_xsi_search_az_sem) FAILED"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/**
 * XSI suite termination.
 */
static int MHSI_SUITE_XSI_Term(void)
{
    int ret;
    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    ret = TEST_MHSI_BB_Term();

    (void)sem_destroy(&f_test_mhsi_xsi_search_az_sem);

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/**
 * XSI suite configure and start MHSI.
 */
static void MHSI_SUITE_XSI_Start(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_Start"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_suite_xsi_SetConfigurationToXsi(true);

    if (MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks(TEST_MHSI_XSI_DATABASE_PATH, "eng"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * XSI suite stop MHSI.
 */
static void MHSI_SUITE_XSI_Stop(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_Stop"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StopAcquisition())
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StopAcquisition() FAILED"));
    }

    MHSI_suite_xsi_SetConfigurationToXsi(false);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * XSI add service lineup.
 */
static void MHSI_SUITE_XSI_AddServiceLineup(void)
{
    MHSI_API_STATUS                       status;
    MHSI_API_SERVICE_PROPERTIES_EX        service_properties;
    uint32_t                              ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_AddServiceLineup"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    for (ii = 0u; ii < TEST_MHSI_XSI_NUM_SERVICES; ii++)
    {
        service_properties.lcn                  = 0u;
        service_properties.service_genre        = 0u;
        params.type                             = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
        params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                  MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        service_properties.props.num_params     = 1u;
        service_properties.props.params         = &params;

        service_properties.service_reference.type    = MHSI_API_SERVICE_REF_KEY;
        service_properties.service_reference.ref.key = (ii + 1u); /* Numbering starts at 1 */

        status = MHSI_API_ServiceLineUpChange(MHSI_API_SERVICE_LINE_UP_CHANGE_ADD_SERVICES,
                                              1u,
                                              &service_properties);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    }

    status = MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * XSI clear service lineup.
 */
static void MHSI_SUITE_XSI_ClearServiceLineup(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_ClearServiceLineup"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_API_ClearServiceLineUp();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by start time param.
 */
static void MHSI_SUITE_XSI_TestGetEventByStartTime(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    /* Set to return last 13 events for service 1 (60 -> 72). */
    uint32_t        service_id       = TEST_MHSI_XSI_SVC_1_SERVICE_KEY;
    uint32_t        start_time       = TEST_MHSI_XSI_SVC_1_EVENT_60_START_TIME;
    uint32_t        expected_results = 13u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByStartTime"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(service_id,
                                           start_time,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by start time window param.
 */
static void MHSI_SUITE_XSI_TestGetEventByTimeWindow(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    /* Set to return first 10 events for service 1 (1 -> 10). */
    uint32_t        service_id       = TEST_MHSI_XSI_SVC_1_SERVICE_KEY;
    uint32_t        start_time       = TEST_MHSI_XSI_SVC_1_EVENT_1_START_TIME;
    uint32_t        end_time         = (TEST_MHSI_XSI_SVC_1_EVENT_10_START_TIME + 1u);
    uint32_t        expected_results = 10u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByTimeWindow"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(service_id,
                                           start_time,
                                           end_time,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by invalid start time window param.
 */
static void MHSI_SUITE_XSI_TestGetEventByInvalidTimeWindow(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    /* Set to return 0 events as start time before first event's start time. */
    uint32_t        service_id       = TEST_MHSI_XSI_SVC_1_SERVICE_KEY;
    uint32_t        end_time         = (TEST_MHSI_XSI_SVC_1_EVENT_1_START_TIME - 1u);
    uint32_t        start_time       = (end_time - 100u);
    uint32_t        expected_results = 0u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByInvalidTimeWindow"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(service_id,
                                           start_time,
                                           end_time,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by default start time.
 */
static void MHSI_SUITE_XSI_TestGetEventByDefaultTime(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    /* Test get by default time and service key */
    uint32_t        service_id       = TEST_MHSI_XSI_SVC_1_SERVICE_KEY;
    uint32_t        expected_results = TEST_MHSI_XSI_SVC_1_NUM_EVENTS;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByDefaultTime"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(service_id,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by event ID param.
 */
static void MHSI_SUITE_XSI_TestGetEventByEventId(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    /* Get by service key and event id */
    uint32_t        service_id       = TEST_MHSI_XSI_SVC_1_SERVICE_KEY;
    uint32_t        event_id         = TEST_MHSI_XSI_SVC_1_EVENT_1_EVENT_ID;
    uint32_t        expected_results = 1u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByEventId"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(service_id,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           event_id,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}


/**
 * Retrieve events by group ID param.
 */
static void MHSI_SUITE_XSI_TestGetEventByGroupId(void)
{
    MHSI_API_STATUS status           = MHSI_API_STATUS_NOT_OK;
    uint32_t        group_id         = TEST_MHSI_XSI_GROUP_ID_SERIES;
    uint32_t        expected_results = TEST_MHSI_XSI_GROUP_ID_SERIES_NUM_EVENTS;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByGroupId"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           group_id,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by show ID param.
 */
static void MHSI_SUITE_XSI_TestGetEventByShowId(void)
{
    MHSI_API_STATUS status           = MHSI_API_STATUS_NOT_OK;
    uint32_t        show_id          = TEST_MHSI_XSI_SHOW_ID;
    uint32_t        expected_results = TEST_MHSI_XSI_SHOW_NUM_EVENTS;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByShowId"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           show_id,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by group ID and prog ID param.
 */
static void MHSI_SUITE_XSI_TestGetEventByGroupIdAndProgId(void)
{
    MHSI_API_STATUS status           = MHSI_API_STATUS_NOT_OK;
    uint32_t        group_id         = TEST_MHSI_XSI_GROUP_ID_SERIES;
    uint32_t        prog_id          = TEST_MHSI_XSI_GROUP_ID_SERIES_PROG_1_ID;
    uint32_t        expected_results = 1u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByGroupIdAndProgId"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           group_id,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           prog_id,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by content ref param.
 */
static void MHSI_SUITE_XSI_TestGetEventByContentRef(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    char           *p_content_ref    = TEST_MHSI_XSI_SVC_1_EVENT_1_CONTENT_REF;
    uint32_t        expected_results = 1u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByContentRef"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           p_content_ref,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by invalid content ref aram.
 */
static void MHSI_SUITE_XSI_TestGetEventByInvalidContentRef(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    char           *p_content_ref    = TEST_MHSI_XSI_SVC_INVALID_REF;
    uint32_t        expected_results = 0u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByInvalidContentRef"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           p_content_ref,
                                           TEST_MHSI_XSI_EVENT_REF_NOT_USED,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by event ref param.
 */
static void MHSI_SUITE_XSI_TestGetEventByEventRef(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    char           *p_event_ref      = TEST_MHSI_XSI_SVC_1_EVENT_1_EVENT_REF;
    uint32_t        expected_results = 1u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByEventRef"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           p_event_ref,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by invalid event ref param.
 */
static void MHSI_SUITE_XSI_TestGetEventByInvalidEventRef(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    char           *p_event_ref      = TEST_MHSI_XSI_SVC_INVALID_REF;
    uint32_t        expected_results = 0u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetEventByInvalidEventRef"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestGetEventBy(TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                           TEST_MHSI_XSI_START_TIME_NOT_USED,
                                           TEST_MHSI_XSI_END_TIME_NOT_USED,
                                           TEST_MHSI_XSI_EVENT_ID_NOT_USED,
                                           TEST_MHSI_XSI_GROUP_ID_NOT_USED,
                                           TEST_MHSI_XSI_SHOW_ID_NOT_USED,
                                           TEST_MHSI_XSI_PROG_ID_NOT_USED,
                                           TEST_MHSI_XSI_CONTENT_REF_NOT_USED,
                                           p_event_ref,
                                           expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by title string (exact match).
 */
static void MHSI_SUITE_XSI_TestSearchForEventByUniqueTitle(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    char           *p_event_title    = TEST_MHSI_XSI_SVC_1_EVENT_1_EVENT_TITLE;
    uint8_t        *p_country_code   = (uint8_t *)"ENG";
    uint32_t        expected_results = 1u;
    uint32_t        filter_flags     = TEST_MHSI_XSI_FLAGS_AZ_COUNTRY_MATCH;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestSearchForEventByUniqueTitle"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestSearchBy(p_event_title,
                                         p_country_code,
                                         filter_flags,
                                         TEST_MHSI_XSI_START_TIME_NOT_USED,
                                         TEST_MHSI_XSI_END_TIME_NOT_USED,
                                         TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                         TEST_MHSI_XSI_POINTER_PARAM_NOT_USED,
                                         TEST_MHSI_XSI_RELATIVE_MOVE_NOT_USED,
                                         expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by title string (common prefix).
 */
static void MHSI_SUITE_XSI_TestSearchForEventByTitlePrefix(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    char     *p_event_title    = TEST_MHSI_XSI_SVC_EVENT_TITLE_PREFIX;
    uint8_t  *p_country_code   = (uint8_t *)"ENG";
    uint32_t  expected_results = TEST_MHSI_XSI_SVC_EVENT_TITLE_MATCHES;
    uint32_t  filter_flags     = TEST_MHSI_XSI_FLAGS_AZ_COUNTRY_MATCH;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestSearchForEventByTitlePrefix"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestSearchBy(p_event_title,
                                         p_country_code,
                                         filter_flags,
                                         TEST_MHSI_XSI_START_TIME_NOT_USED,
                                         TEST_MHSI_XSI_END_TIME_NOT_USED,
                                         TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                         TEST_MHSI_XSI_POINTER_PARAM_NOT_USED,
                                         TEST_MHSI_XSI_RELATIVE_MOVE_NOT_USED,
                                         expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by title string (common prefix).
 */
static void MHSI_SUITE_XSI_TestSearchForEventByTimeWindow(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    uint32_t start_time       = TEST_MHSI_XSI_SVC_TIME_WINDOW_START;
    uint32_t end_time         = TEST_MHSI_XSI_SVC_TIME_WINDOW_END;
    uint32_t expected_results = TEST_MHSI_XSI_SVC_TIME_WINDOW_MATCHES;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestSearchForEventByTimeWindow"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestSearchBy(TEST_MHSI_XSI_TITLE_STRING_NOT_USED,
                                         TEST_MHSI_XSI_COUNTRY_CODE_NOT_USED,
                                         TEST_MHSI_XSI_FLAGS_NOT_USED,
                                         start_time,
                                         end_time,
                                         TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                         TEST_MHSI_XSI_POINTER_PARAM_NOT_USED,
                                         TEST_MHSI_XSI_RELATIVE_MOVE_NOT_USED,
                                         expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by service key search.
 */
static void MHSI_SUITE_XSI_TestSearchForEventBySvcKeys(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    uint32_t num_svcs         = 1u;
    uint32_t svc_key          = TEST_MHSI_XSI_SVC_1_SERVICE_KEY;
    uint32_t expected_results = TEST_MHSI_XSI_SVC_1_NUM_EVENTS;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestSearchForEventBySvcKeys"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestSearchBy(TEST_MHSI_XSI_TITLE_STRING_NOT_USED,
                                         TEST_MHSI_XSI_COUNTRY_CODE_NOT_USED,
                                         TEST_MHSI_XSI_FLAGS_NOT_USED,
                                         TEST_MHSI_XSI_START_TIME_NOT_USED,
                                         TEST_MHSI_XSI_END_TIME_NOT_USED,
                                         num_svcs,
                                         &svc_key,
                                         TEST_MHSI_XSI_RELATIVE_MOVE_NOT_USED,
                                         expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve events by title string (common prefix).
 */
static void MHSI_SUITE_XSI_TestSearchForEventWithRelMove(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_API_RELATIVE_MOVE rel_move;
    uint32_t               start_time       = TEST_MHSI_XSI_SVC_1_EVENT_1_START_TIME;
    uint32_t               end_time         = TEST_MHSI_XSI_SVC_1_EVENT_10_START_TIME;
    uint32_t               expected_results = TEST_MHSI_XSI_SVC_TIME_WINDOW_LAST_MATCH_NUM_SVCS;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestSearchForEventWithRelMove"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure move operation to move list to last element in list.
     * As multiple events have same start time we still expect more
     * than one event to be returned. */
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_EVENT_XSI;
    rel_move.property.xsi_event.event_id = TEST_MHSI_XSI_SVC_TIME_WINDOW_LAST_MATCH_EVT_ID;
    rel_move.property.xsi_event.svc_key  = TEST_MHSI_XSI_SVC_TIME_WINDOW_LAST_MATCH_SVC_KEY;

    /* Test get by default time and service key */
    status = MHSI_suite_xsi_TestSearchBy(TEST_MHSI_XSI_TITLE_STRING_NOT_USED,
                                         TEST_MHSI_XSI_COUNTRY_CODE_NOT_USED,
                                         TEST_MHSI_XSI_FLAGS_NOT_USED,
                                         start_time,
                                         end_time,
                                         TEST_MHSI_XSI_SERVICE_ID_NOT_USED,
                                         TEST_MHSI_XSI_POINTER_PARAM_NOT_USED,
                                         (const MHSI_API_RELATIVE_MOVE*)&rel_move,
                                         expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}


/**
 * Retrieve service info by service keys.
 */
static void MHSI_SUITE_XSI_TestGetServicesByKeys(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    uint32_t        num_svcs          = TEST_MHSI_XSI_NUM_SERVICES;
    uint32_t        svc_ids[]         = TEST_MHSI_XSI_SERVICE_IDS;
    uint32_t        expected_results  = TEST_MHSI_XSI_NUM_SERVICES;
    bool            do_result_query   = false;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetServicesByKeys"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get services by service keys */
    status = MHSI_suite_xsi_TestGetServiceBy(num_svcs,
                                             svc_ids,
                                             0u,
                                             NULL,
                                             do_result_query,
                                             expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve service info (result interface) by service keys.
 */
static void MHSI_SUITE_XSI_TestGetServicesResultByKeys(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    uint32_t        num_svcs          = TEST_MHSI_XSI_NUM_SERVICES;
    uint32_t        svc_ids[]         = TEST_MHSI_XSI_SERVICE_IDS;
    uint32_t        num_svc_groups    = TEST_MHSI_XSI_NUM_SERVICE_GROUPS;
    uint32_t        svc_groups[]      = TEST_MHSI_XSI_SERVICE_GROUP_IDS;
    uint32_t        expected_results  = TEST_MHSI_XSI_NUM_SERVICES;
    bool            do_result_query   = true;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetServicesResultByKeys"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Test get services by service keys (result query) */
    status = MHSI_suite_xsi_TestGetServiceBy(num_svcs,
                                             svc_ids,
                                             num_svc_groups,
                                             svc_groups,
                                             do_result_query,
                                             expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Retrieve service list by service keys.
 */
static void MHSI_SUITE_XSI_TestGetServiceListByGroupId(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    uint32_t        svc_group_id;
    uint32_t        expected_results;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestGetServiceListByGroupId"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* As all services use group 1 expect to get them all. */
    svc_group_id     = TEST_MHSI_XSI_SERVICE_GROUP_ID_1;
    expected_results = TEST_MHSI_XSI_NUM_SERVICES;

    status = MHSI_suite_xsi_TestGetServiceListBy(svc_group_id,
                                                 expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    /* As no services use group 2 expect to get 0. */
    svc_group_id     = TEST_MHSI_XSI_SERVICE_GROUP_ID_2;
    expected_results = 0u;

    status = MHSI_suite_xsi_TestGetServiceListBy(svc_group_id,
                                                 expected_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * Test copy control macros.
 */
static void MHSI_SUITE_XSI_TestCopyControlMacros(void)
{
    uint16_t copy_control_bytes = 0xABCDu;
    uint8_t  copy_control_desc  = 0xABu;
    uint8_t  copy_control_info  = 0xCDu;
    uint8_t  output             = 0u;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_SUITE_XSI_TestCopyControlMacros"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    output = MHSI_API_RETRIEVE_COPY_CONTROL_INFO(copy_control_bytes);
    TEST_ASSERT_EQUAL(output, copy_control_info);

    output = MHSI_API_RETRIEVE_COPY_CONTROL_DESC(copy_control_bytes);
    TEST_ASSERT_EQUAL(output, copy_control_desc);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/**
 * XSI suite tests.
 */
CU_ErrorCode MHSI_CUNIT_Suite_XsiServiceKey(uint32_t suite_num)
{
    CU_ErrorCode    error_code;
    char            cunit_suite_no[10];

    static CU_TestInfo suite_tests[] =
    {
        { "[MHSI_XSI]: Init MHSI",                     MHSI_SUITE_XSI_Start                           },
        { "[MHSI_XSI]: Add Service lineup",            MHSI_SUITE_XSI_AddServiceLineup                },
        { "[MHSI_XSI]: Extract by event id",           MHSI_SUITE_XSI_TestGetEventByEventId           },
        { "[MHSI_XSI]: Extract by start time",         MHSI_SUITE_XSI_TestGetEventByStartTime         },
        { "[MHSI_XSI]: Extract by time window",        MHSI_SUITE_XSI_TestGetEventByTimeWindow        },
        { "[MHSI_XSI]: Extract by default time",       MHSI_SUITE_XSI_TestGetEventByDefaultTime       },
        { "[MHSI_XSI]: Extract by group id",           MHSI_SUITE_XSI_TestGetEventByGroupId           },
        { "[MHSI_XSI]: Extract by group and prog id",  MHSI_SUITE_XSI_TestGetEventByGroupIdAndProgId  },
        { "[MHSI_XSI]: Extract by show id",            MHSI_SUITE_XSI_TestGetEventByShowId            },
        { "[MHSI_XSI]: Extract by content ref",        MHSI_SUITE_XSI_TestGetEventByContentRef        },
        { "[MHSI_XSI]: Extract by event ref",          MHSI_SUITE_XSI_TestGetEventByEventRef          },
        { "[MHSI_XSI]: Invalid extract time window",   MHSI_SUITE_XSI_TestGetEventByInvalidTimeWindow },
        { "[MHSI_XSI]: Invalid extract content ref",   MHSI_SUITE_XSI_TestGetEventByInvalidContentRef },
        { "[MHSI_XSI]: Invalid extract event ref",     MHSI_SUITE_XSI_TestGetEventByInvalidEventRef   },
        { "[MHSI_XSI]: Search A-Z title - single",     MHSI_SUITE_XSI_TestSearchForEventByUniqueTitle },
        { "[MHSI_XSI]: Search A-Z title - multiple",   MHSI_SUITE_XSI_TestSearchForEventByTitlePrefix },
        { "[MHSI_XSI]: Search by svc keys - multiple", MHSI_SUITE_XSI_TestSearchForEventBySvcKeys     },
        { "[MHSI_XSI]: Search time window - multiple", MHSI_SUITE_XSI_TestSearchForEventByTimeWindow  },
        { "[MHSI_XSI]: Search time window - move",     MHSI_SUITE_XSI_TestSearchForEventWithRelMove   },
        { "[MHSI_XSI]: Extract service info",          MHSI_SUITE_XSI_TestGetServicesByKeys           },
        { "[MHSI_XSI]: Extract service info (result)", MHSI_SUITE_XSI_TestGetServicesResultByKeys     },
        { "[MHSI_XSI]: Get service list by group id",  MHSI_SUITE_XSI_TestGetServiceListByGroupId     },
        { "[MHSI_XSI]: Clear Service lineup",          MHSI_SUITE_XSI_ClearServiceLineup              },
        { "[MHSI_XSI]: Terminate MHSI",                MHSI_SUITE_XSI_Stop                            },
        { "[MHSI_XSI]: Test CCI macros",               MHSI_SUITE_XSI_TestCopyControlMacros           },
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suite_info[] =
    {
        {
            "MHSI_CUNIT_Suite_XsiServiceKey",
            MHSI_SUITE_XSI_Init,
            MHSI_SUITE_XSI_Term,
            &suite_tests[0]
        },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_XsiServiceKey"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));

    error_code = CU_register_suites(suite_info);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_FN_EXIT("MHSI_CUNIT_Suite_XsiServiceKey");

    return (error_code);
}

