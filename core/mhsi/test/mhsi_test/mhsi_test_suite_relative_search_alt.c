/*******************************************************************************
 *	File name : mhsi_test_suite_relative_search.c
 *	Purpose	  : This file contains test cases related to searching using
 *              relative iterators.
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"

#include "apimhsi.h"
#include "dbengine_api.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"

#include "mhsi_test_internal.h"

/* C-Unit */
#include "Automated.h"

#include "mhsi_test_bb.h"

/** Macro for setting function return status to "NOT_OK" if a condition is false */

#define TEST_MHSI_ALT_EVENTS_SVC_ID_1             (1U)
#define TEST_MHSI_ALT_EVENTS_NET_ID_1             (1U)
#define TEST_MHSI_ALT_EVENTS_TS_ID_1              (1U)

#define TEST_MHSI_ALT_EVENTS_SVC_ID_2             (2U)
#define TEST_MHSI_ALT_EVENTS_NET_ID_2             (0U)
#define TEST_MHSI_ALT_EVENTS_TS_ID_2              (2U)

static MHSI_API_SERVICE_REF f_service_reference[2];
static MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST f_service_ref;

#define TEST_SET_RETURN_STATUS(v)                       \
    do                                                  \
    {                                                   \
        if (!(v))                                       \
        {                                               \
            cunit_status = MHSI_CUNIT_STATUS_NOT_OK;    \
        }                                               \
    } while(0)

#define TEST_MHSI_SEARCH_DVB_GENRE                  (2U)
            /**< Genre filter used in all searches */
#define TEST_MHSI_SEARCH_DVB_SUB_GENRE              (13U)

/* Macros for initialising test structures */
#define TEST_MHSI_NO_MOVE_POS_DATA          {0}
            /**< Initialises a MHSI_API_RELATIVE_MOVE_POSITION structure with default values */
#define TEST_MHSI_NO_MOVE_DVB_DATA          { {0}, 0U }
            /**< Initialises a MHSI_API_RELATIVE_MOVE_EVENT_DVB structure with default values */
#define TEST_MHSI_NO_MOVE_TVA_DATA          { {0}, {0} }
            /**< Initialises a MHSI_API_RELATIVE_MOVE_EVENT_TVA structure with default values */

#define TEST_MHSI_NO_MOVE_DATA              { 0, {0}, TEST_MHSI_NO_MOVE_DVB_DATA, TEST_MHSI_NO_MOVE_TVA_DATA, 0U,  0U }
            /**< Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with default values */
#define TEST_MHSI_NO_GET_DATA               {0}
            /**< Initialises a TEST_MHSI_RELSEARCH_GET_DATA structure with default values */

/** Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with a position offset */
#define TEST_MHSI_MOVE_POS_CURR_DATA(offset, expected_status)   \
    {                                                   \
        MHSI_API_RELATIVE_MOVE_TYPE_POSITION,           \
        {                                               \
            MHSI_API_ORIGIN_CURRENT,                    \
            (offset)                                    \
        },                                              \
        TEST_MHSI_NO_MOVE_DVB_DATA,                     \
        TEST_MHSI_NO_MOVE_TVA_DATA,                     \
        0U,                                             \
        (expected_status)                               \
    }

/** Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with a beginning position */
#define TEST_MHSI_MOVE_POS_BEG_DATA(expected_status)    \
    {                                                   \
        MHSI_API_RELATIVE_MOVE_TYPE_POSITION,           \
        {                                               \
            MHSI_API_ORIGIN_BEGINNING,                  \
            0                                           \
        },                                              \
        TEST_MHSI_NO_MOVE_DVB_DATA,                     \
        TEST_MHSI_NO_MOVE_TVA_DATA,                     \
        0U,                                             \
        (expected_status)                               \
    }

/** Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with an end position */
#define TEST_MHSI_MOVE_POS_END_DATA(expected_status)    \
    {                                                   \
        MHSI_API_RELATIVE_MOVE_TYPE_POSITION,           \
        {                                               \
            MHSI_API_ORIGIN_END,                        \
            0                                           \
        },                                              \
        TEST_MHSI_NO_MOVE_DVB_DATA,                     \
        TEST_MHSI_NO_MOVE_TVA_DATA,                     \
        0U,                                             \
        (expected_status)                               \
    }

/** Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with DVB Event position */
#define TEST_MHSI_MOVE_DVB_DATA(net_id, ts_id, svc_id, ev_id, expected_status)  \
    {                                                   \
        MHSI_API_RELATIVE_MOVE_TYPE_EVENT_DVB,          \
        TEST_MHSI_NO_MOVE_POS_DATA,                     \
        {                                               \
            { (svc_id), (ts_id), (net_id) },            \
            (ev_id)                                     \
        },                                              \
        TEST_MHSI_NO_MOVE_TVA_DATA,                     \
        0U,                                             \
        (expected_status)                               \
    }

/** Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with TVA Event position */
#define TEST_MHSI_MOVE_TVA_DATA(event, content, expected_status) \
    {                                                   \
        MHSI_API_RELATIVE_MOVE_TYPE_EVENT_TVA,          \
        TEST_MHSI_NO_MOVE_POS_DATA,                     \
        TEST_MHSI_NO_MOVE_DVB_DATA,                     \
        { (content), (event) },                              \
        0U,                                             \
        (expected_status)                               \
    }

/** Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with a start time position */
#define TEST_MHSI_MOVE_TIME_DATA(start_time, expected_status)   \
    {                                                   \
        MHSI_API_RELATIVE_MOVE_TYPE_START_TIME,         \
        TEST_MHSI_NO_MOVE_POS_DATA,                     \
        TEST_MHSI_NO_MOVE_DVB_DATA,                     \
        TEST_MHSI_NO_MOVE_TVA_DATA,                     \
        (start_time),                                   \
        (expected_status)                               \
    }


/** Initialises a TEST_MHSI_RELSEARCH_GET_DATA structure with a start time position */
#define TEST_MHSI_GET_DATA(count, expected_count, expected_status, results_index)  \
    { (count), (expected_count), (expected_status), (results_index) }


/** Macro to determine the number of elements in an array */
#define TEST_MHSI_SIZEOF_ARRAY(array)       (uint32_t)(sizeof(array) / sizeof(*(array)))

/** Typedef to make a test timer type */
typedef struct timespec TEST_MHSI_TIMER;

/** Struct type for storing relative list "move" data and expected status after the move */
typedef struct TEST_MHSI_RELSEARCH_MOVE_DATA
{
    MHSI_API_RELATIVE_MOVE_TYPE type;           /**< The type of move being performed */

    MHSI_API_RELATIVE_MOVE_POSITION position;   /**< Position move information */
    MHSI_API_RELATIVE_MOVE_EVENT_DVB dvb_event; /**< DVB event move information */
    MHSI_API_RELATIVE_MOVE_EVENT_TVA tva_event; /**< TVA event move information */
    uint32_t start_time;                        /**< Start time move information */

    MHSI_API_STATUS expected_status;            /**< Expected status returned from the move request */
} TEST_MHSI_RELSEARCH_MOVE_DATA;

/** Struct type for storing relative list "get" data and expected status and count */
typedef struct TEST_MHSI_RELSEARCH_GET_DATA
{
    uint32_t get_count;                 /**< Number of elements to get */
    MHSI_API_STATUS expected_count;     /**< Number of elements expected to be returned */
    MHSI_API_STATUS expected_status;    /**< Expected status returned from get get request */
    uint32_t results_index;             /**< The first returned event should match the event in @a f_test_mhsi_event_info at this index */
} TEST_MHSI_RELSEARCH_GET_DATA;

/** Combined move and get data suitable for making an array from */
typedef struct TEST_MHSI_RELSEARCH_DATA
{
    bool is_move;                       /**< If true, "move" will be populated, otherwise "get" will be populated. */
    TEST_MHSI_RELSEARCH_MOVE_DATA move; /**< Move data */
    TEST_MHSI_RELSEARCH_GET_DATA get;   /**< Get data */
} TEST_MHSI_RELSEARCH_DATA;

/** Structure holding service information */
typedef struct TEST_MHSI_SVC_INFO
{
    uint32_t svc_id;
    uint32_t ts_id;
    uint32_t net_id;
} TEST_MHSI_SVC_INFO;

/** Structure used to store expected results data from event segments 0 and 1 */
typedef struct TEST_MHSI_EVENT_INFO_TAG
{
    uint32_t start_time;
    uint32_t duration;
    uint32_t lcn;
    uint8_t genre;
    uint8_t sub_genre;
    uint16_t svc_id;
    uint16_t ts_id;
    uint16_t net_id;
    uint16_t event_id;
    uint32_t flags;
    uint8_t event_ref[MHSI_API_MAX_CONT_BLOB_LENGTH];
    uint8_t content_ref[MHSI_API_MAX_CONT_BLOB_LENGTH];
    uint32_t alternative_type;
} TEST_MHSI_EVENT_INFO_ALT_SEARCH;


/** Semaphore used to wait for asynchronous functions to complete */
static sem_t f_test_mhsi_rel_search_alt_sem;
static uint32_t f_test_mhsi_search_alt_mem_free_size = 0U;
static MHSI_API_SEARCH_STATUS f_expected_start_search_status = MHSI_API_SEARCH_STATUS_COMPLETE;

/********************************   extern variables   **********************************/
extern MEMMAN_API_MemoryPoolHandle* g_mhsi_mem_pool;

/*============================================================================*/
/*  Support Functions                                                         */
/*============================================================================*/

/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_PendOnAsyncReturn
 * Waits a given time for a semaphore to be posted to.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_Alt_PendOnAsyncReturn(
                                                    sem_t      *p_sem,
                                                    int         timeout,
                                                    const char *description)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;
    struct timespec ts;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_PendOnAsyncReturn"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        TEST_FAIL("clock_gettime() FAILED");
        MHSI_CUNIT_LOG_INFO(("SuiteRelSearch_Alt_PendOnAsyncReturn(%s): clock_gettime() FAILED with errno %d", description, errno));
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

            if (errno != ETIMEDOUT)
            {
                MHSI_CUNIT_LOG_ERR(("SuiteRelSearch_Alt_PendOnAsyncReturn(%s): sem_timedwait() FAILED with errno = %u", description, errno));
            }
            else
            {
                MHSI_CUNIT_LOG_ERR(("SuiteRelSearch_Alt_PendOnAsyncReturn(%s): sem_timedwait() FAILED with TIMED OUT", description));
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return status;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_MHSISearchCallback
 * Callback that syncronises test case with asyncronous callback from function
 * MHSI_API_CreateSearchSession().
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_Alt_MHSISearchCallback(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        MHSI_API_SEARCH_STATUS search_status)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_MHSISearchCallback"));

    if ((search_status == MHSI_API_SEARCH_STATUS_COMPLETE) ||
        (search_status == MHSI_API_SEARCH_STATUS_PARTIAL)  ||
        (search_status == MHSI_API_SEARCH_STATUS_INFO_NOT_FOUND) ||
        (search_status == MHSI_API_SEARCH_STATUS_FAILED))
    {
        (void)sem_post(&f_test_mhsi_rel_search_alt_sem);

        TEST_ASSERT_EQUAL(f_expected_start_search_status, search_status);
    }


    return MHSI_API_STATUS_OK;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_StartTimer
 * Starts a timer.
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_Alt_StartTimer(TEST_MHSI_TIMER *p_timer)
{
    (void)clock_gettime(CLOCK_REALTIME, p_timer);
}


static int Test_mhsi_Search_alt_CheckMemLeak(void)
{
    uint32_t poolsize = 0U, poolfree = 0U;
    int ret = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_alt_CheckMemLeak"));

    /*wait for a few seconds for the test to complete i.e. the callback to execute and the memory to be freed*/
    sleep(2U);

    poolsize = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolTotalSize);
    poolfree = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolFreeSize);
    MHSI_CUNIT_LOG_INFO(("MHSI MEMORY STATS : TOTAL = %d   FREE = %d",poolsize,poolfree));

    if((poolfree != f_test_mhsi_search_alt_mem_free_size) && (f_test_mhsi_search_alt_mem_free_size > poolfree))
    {
        MHSI_CUNIT_LOG_ERR(("MEMORY LEAK AFTER TEST ==>> before : %d , after : %d",
                            f_test_mhsi_search_alt_mem_free_size,
                            poolfree));

        TEST_ASSERT_EQUAL(f_test_mhsi_search_alt_mem_free_size,poolfree);
    }
    else
    {
        ret = 0;
    }

    f_test_mhsi_search_alt_mem_free_size = poolfree;

    return ret;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_StartSearch
 * Starts a search with certain criteria specified in the arguments.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_Alt_StartSearch(
                                        MHSI_API_ALTERNATIVE_EVENT_TYPES alternate_types,
                                        char  *event_ref,
                                        bool apply_genre,
                                        bool apply_sub_genre,
                                        bool apply_service,
                                        bool apply_svc_flag,
                                        bool apply_time_window,
                                        bool apply_invalid_start_time,
                                        MHSI_API_SEARCH_CRITERIA *search_criteria,
                                        MHSI_API_SEARCH_RELATIVE *search_relative,
                                        MHSI_API_IN_PARAM_BAG_PARAMETER *params,
                                        MHSI_API_IN_PARAM_GENRE *genre,
                                        MHSI_API_IN_PARAM_SERVICE_FLAGS *svc_flags,
                                        MHSI_API_SEARCH_HANDLE *search_handle,
                                        MHSI_API_IN_PARAM_START_TIME *start_time_info,
                                        MHSI_API_IN_PARAM_END_TIME *end_time_info
                                        )
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_STATUS                   tmp_cunit_status;
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_IN_PARAM_ALTERNATIVE       alternative;
    SYSTEMTIME_TIMEDATE                 curr_time;
    uint32_t                            param_num = 0u;
    SYSTEMSTRING_Handle                 system_string_event_ref;
    SYSTEM_STATUS                       sys_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_StartSearch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    sys_status = SYSTEMSTRING_Create((uint8_t*)event_ref,
                                     (uint8_t)(strlen(event_ref)),
                                     SYSTEMSTRING_ENCODING_DVB,
                                     SYSTEMLANG_TO_NUMBER('e','n','g'),
                                     true,
                                     &system_string_event_ref);
    TEST_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    if (SYSTEMSTRING_STATUS_OK == sys_status)
    {
        /* Create a search session */
        mhsi_status = MHSI_API_CreateSearchSession(SuiteRelSearch_Alt_MHSISearchCallback,
                                                   search_handle);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

        /* add a alternative type parameter by default */
        alternative.alternative_types_mask = alternate_types;
        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_ALTERNATIVE;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        params[param_num].element.aggr_data.pdata       = &alternative;
        params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_ALTERNATIVE);

        param_num++;

        /* add a event ref type parameter by default */
        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        params[param_num].element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
        params[param_num].element.string_data.string_element.system_string = system_string_event_ref;

        param_num++;

        if (apply_genre == true)
        {
            genre->genre = TEST_MHSI_SEARCH_DVB_GENRE;
            if (apply_sub_genre == true)
            {
                genre->sub_genre_status = MHSI_API_SUBGENRE_STATUS_VALID;
                genre->sub_genre        = TEST_MHSI_SEARCH_DVB_SUB_GENRE;
            }
            else
            {
                genre->sub_genre_status = MHSI_API_SUBGENRE_STATUS_INVALID;
            }

            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_GENRE;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
            params[param_num].element.aggr_data.pdata       = genre;
            params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_GENRE);

            param_num++;
        }

        if (apply_service == true)
        {
            f_service_reference[0].service_id = TEST_MHSI_ALT_EVENTS_SVC_ID_1;
            f_service_reference[0].network_id = TEST_MHSI_ALT_EVENTS_NET_ID_1;
            f_service_reference[0].ts_id = TEST_MHSI_ALT_EVENTS_TS_ID_1;

            f_service_reference[1].service_id = TEST_MHSI_ALT_EVENTS_SVC_ID_2;
            f_service_reference[1].network_id = TEST_MHSI_ALT_EVENTS_NET_ID_2;
            f_service_reference[1].ts_id = TEST_MHSI_ALT_EVENTS_TS_ID_2;

            f_service_ref.service_reference = &f_service_reference[0];
            f_service_ref.num_of_service_refs = 2U;

            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
            params[param_num].element.aggr_data.pdata       = &f_service_ref;
            params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

            param_num++;
        }

        if (apply_svc_flag == true)
        {
            /* Exclude all hidden and adult services */
            svc_flags->mask  = MHSI_API_SERVICE_FLAGS_HAS_RELATED;
            svc_flags->value = MHSI_API_SERVICE_FLAGS_HAS_RELATED;

            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
            params[param_num].element.aggr_data.pdata       = svc_flags;
            params[param_num].element.aggr_data.data_len    = sizeof(svc_flags);

            param_num++;
        }

        if (apply_time_window == true)
        {
            (void)SYSTEMTIME_GetTime(&curr_time);

            start_time_info->start_time     = curr_time;
            start_time_info->inclusive_start_time = false;

            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
            params[param_num].element.aggr_data.pdata       = start_time_info;
            params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_START_TIME);

            param_num++;

            end_time_info->end_time         = curr_time + (1U * SYSTEMTIME_SECS_IN_DAY);
            end_time_info->inclusive_end_time = false;

            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_LESS_THAN;
            params[param_num].element.aggr_data.pdata       = end_time_info;
            params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_END_TIME);

            param_num++;
        }

        if (apply_invalid_start_time == true)
        {
            (void)SYSTEMTIME_GetTime(&curr_time);

            /* Set the time window to far in the future */

            start_time_info->start_time     = curr_time + (SYSTEMTIME_SECS_IN_DAY * 365U);
            start_time_info->inclusive_start_time = false;

            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
            params[param_num].element.aggr_data.pdata       = start_time_info;
            params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_START_TIME);

            param_num++;
        }


        search_relative->in_param_bag    = params;
        search_relative->num_of_params   = param_num;
        search_relative->order           = MHSI_API_EVENT_SORT_BY_TIME;

        search_criteria->criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
        search_criteria->search_element.relative = search_relative;

        /* Start a search.
           This will construct and prepare queries that will be used by MHSI_API_GetSearchResults() */
        mhsi_status = MHSI_API_StartSearch(search_criteria,
                                           *search_handle);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

        tmp_cunit_status = SuiteRelSearch_Alt_PendOnAsyncReturn(
                                    &f_test_mhsi_rel_search_alt_sem,
                                    20U,
                                    "Waiting for MHSI_API_StartSearch() callback");

        TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
        TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);

        (void)SYSTEMSTRING_Destroy(system_string_event_ref);
    }
    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}


/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_GetResults
 * Gets event data from a search and validates it against expected results.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_Alt_GetResults(
                            MHSI_API_SEARCH_HANDLE search_handle,
                            MHSI_API_SEARCH_RELATIVE *search_relative,
                            MHSI_API_SEARCH_RESULT *search_results,
                            uint32_t get_count,
                            uint32_t expected_count,
                            MHSI_API_STATUS expected_status,
                            uint32_t results_index,
                            const TEST_MHSI_EVENT_INFO_ALT_SEARCH *compare_data,
                            uint32_t compare_data_count)
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria = {0};
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_OUTPUT_EVENT_EX            output_event = {0};
    TEST_MHSI_TIMER                     timer;
    const TEST_MHSI_EVENT_INFO_ALT_SEARCH          *event_info = NULL;
    uint32_t                            event_info_count = 0U;
    int32_t                             result_count;
    uint32_t                            memory_chunk_value;
    MHSI_API_EVENT_RESULT               *event_result;
    MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *basic_ev_info;
    MHSI_API_OUT_PARAM_EVENT_REF        *event_ref;
    MHSI_API_OUT_PARAM_CONTENT_REF      *content_ref;
    uint32_t                            result_index;
    uint32_t                            param_index;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_GetResults"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (compare_data != NULL)
    {
        event_info =  compare_data;
        event_info_count = compare_data_count;
    }
    else
    {
        event_info =  NULL;
        event_info_count = compare_data_count;
    }

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_ALTERNATIVE_TYPE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative->in_param_bag,
                    search_relative->num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_results->result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_results->result_element.relative_event_info = &output_event;

    SuiteRelSearch_Alt_StartTimer(&timer);

    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            search_results);
    TEST_ASSERT_EQUAL(mhsi_status, expected_status);
    TEST_SET_RETURN_STATUS(mhsi_status == expected_status);

    mhsi_status = MHSI_API_GetSearchResultsCount(search_handle,
                                                 &result_count);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    TEST_ASSERT_EQUAL(result_count, expected_count);
    TEST_SET_RETURN_STATUS(result_count == expected_count);
    MHSI_CUNIT_LOG_INFO(("Got %u results, expected %u", result_count, expected_count));

    if(NULL != event_info)
    {
        /* Verify the results */
        for (result_index = 0U; result_index < result_count; result_index++, results_index++)
        {
            MHSI_CUNIT_LOG_INFO(("Testing result %u", result_index));

            if (result_index == event_info_count)
            {
                MHSI_CUNIT_LOG_ERR(("Received result count (%u) exceeds test comparison count (%u)", result_count, event_info_count));
                break;
            }

            event_result = &search_results->result_element.relative_event_info->event_results[result_index];

            for (param_index = 0U; param_index < event_result->num_of_result_params; param_index++)
            {
                MHSI_CUNIT_LOG_INFO(("Testing param %u", param_index));
                TEST_ASSERT_EQUAL(event_result->result_param_bag[param_index].validity, MHSI_API_PARAMETER_VALIDITY_VALID);

                switch (event_result->result_param_bag[param_index].result_params)
                {
                    case MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO:
                    {
                        basic_ev_info = (MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *)
                                            event_result->result_param_bag[param_index].element.aggr_data.pdata;
                        TEST_ASSERT_EQUAL(basic_ev_info->start_date_time, event_info[results_index].start_time);
                        TEST_ASSERT_EQUAL(basic_ev_info->duration, event_info[results_index].duration);
                        TEST_ASSERT_EQUAL(basic_ev_info->genre, event_info[results_index].genre);
                        TEST_ASSERT_EQUAL(basic_ev_info->sub_genre, event_info[results_index].sub_genre);
                        TEST_ASSERT_EQUAL(basic_ev_info->sref.service_id, event_info[results_index].svc_id);
                        TEST_ASSERT_EQUAL(basic_ev_info->sref.ts_id, event_info[results_index].ts_id);
                        TEST_ASSERT_EQUAL(basic_ev_info->sref.network_id, event_info[results_index].net_id);
                        TEST_ASSERT_EQUAL(basic_ev_info->event_id, event_info[results_index].event_id);
                        TEST_ASSERT_EQUAL(basic_ev_info->flags, event_info[results_index].flags);
                    }
                    break;

                    case MHSI_API_RESULT_PARAM_TYPE_EVENT_REF:
                    {
                        event_ref = (MHSI_API_OUT_PARAM_EVENT_REF *)
                                        event_result->result_param_bag[param_index].element.aggr_data.pdata;
                        TEST_ASSERT_EQUAL(event_ref->event_ref_length, (uint16_t)strlen((char*)&event_info[results_index].event_ref[0]));
                        TEST_ASSERT_NSTRING_EQUAL(
                            &event_ref->event_ref[0],
                            &event_info[results_index].event_ref[0],
                            event_ref->event_ref_length);
                    }
                    break;

                    case MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF:
                    {
                        content_ref = (MHSI_API_OUT_PARAM_CONTENT_REF *)
                                        event_result->result_param_bag[param_index].element.aggr_data.pdata;
                        TEST_ASSERT_EQUAL(content_ref->content_ref_length, (uint16_t)strlen((char*)&event_info[results_index].content_ref[0]));
                        TEST_ASSERT_NSTRING_EQUAL(
                            &content_ref->content_ref[0],
                            &event_info[results_index].content_ref[0],
                            content_ref->content_ref_length);
                    }
                    break;

                    case MHSI_API_RESULT_PARAM_TYPE_ALTERNATIVE_TYPE:
                    {
                        MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE alt_type;

                        alt_type = (MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE)event_result->result_param_bag[param_index].element.int_value;
                        TEST_ASSERT_EQUAL(alt_type, event_info->alternative_type);
                    }
                    break;

                    default:
                    {
                        MHSI_CUNIT_LOG_ERR(("Unexpected output parameter %u", event_result->result_param_bag[param_index].result_params));
                    }
                    break;
                }
            }
        }
    }

    (void)free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}


/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_MovePosition
 * Moves position of search based on @a move data.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_Alt_MovePosition(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        const TEST_MHSI_RELSEARCH_MOVE_DATA *move)
{
    MHSI_CUNIT_STATUS       cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_STATUS         mhsi_status;
    MHSI_API_RELATIVE_MOVE  rel_move;
    TEST_MHSI_TIMER         timer;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_MovePosition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    rel_move.type = move->type;

    switch (rel_move.type)
    {
        case MHSI_API_RELATIVE_MOVE_TYPE_POSITION:
            rel_move.property.position = move->position;
            break;

        case MHSI_API_RELATIVE_MOVE_TYPE_EVENT_DVB:
            rel_move.property.dvb_event = move->dvb_event;
            break;

        case MHSI_API_RELATIVE_MOVE_TYPE_EVENT_TVA:
            rel_move.property.tva_event = move->tva_event;
            break;

        case MHSI_API_RELATIVE_MOVE_TYPE_START_TIME:
            rel_move.property.start_time = move->start_time;
            break;

        default:
            break;
    }

    SuiteRelSearch_Alt_StartTimer(&timer);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, move->expected_status);
    TEST_SET_RETURN_STATUS(mhsi_status == move->expected_status);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}


/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_PerformTests
 * Performs test based on supplied @a test_data array.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_Alt_PerformTests(
                                    MHSI_API_ALTERNATIVE_EVENT_TYPES alternate_types,
                                    char *event_ref,
                                    bool apply_genre,
                                    bool apply_sub_genre,
                                    bool apply_service,
                                    bool apply_svc_flag,
                                    bool apply_time_window,
                                    bool apply_invalid_start_time,
                                    bool no_alternatives,
                                    const TEST_MHSI_RELSEARCH_DATA *test_data,
                                    uint32_t test_data_count,
                                    const TEST_MHSI_EVENT_INFO_ALT_SEARCH *compare_data,
                                    uint32_t compare_data_count)
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_STATUS                   tmp_cunit_status;
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_SEARCH_CRITERIA            search_criteria = {0};
    MHSI_API_SEARCH_RELATIVE            search_relative = {0};
    MHSI_API_SEARCH_RESULT              search_results = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER     params[10];
    MHSI_API_IN_PARAM_GENRE             genre = {0};
    MHSI_API_IN_PARAM_SERVICE_FLAGS     svc_flags = {0};
    MHSI_API_SEARCH_HANDLE              search_handle;
    uint32_t                            data_count;
    const TEST_MHSI_RELSEARCH_DATA      *p_data;
    MHSI_API_IN_PARAM_END_TIME          end_time_info = {0};
    MHSI_API_IN_PARAM_START_TIME        start_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_PerformTests"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (alternate_types == 0U) /* invalid alternatives */
    {
        f_expected_start_search_status = MHSI_API_SEARCH_STATUS_FAILED;
    }
    else if (no_alternatives == true)
    {
        f_expected_start_search_status = MHSI_API_SEARCH_STATUS_INFO_NOT_FOUND;
    }
    else
    {
        f_expected_start_search_status = MHSI_API_SEARCH_STATUS_COMPLETE;
    }

    tmp_cunit_status = SuiteRelSearch_Alt_StartSearch(
                                                  alternate_types,
                                                  event_ref,
                                                  apply_genre,
                                                  apply_sub_genre,
                                                  apply_service,
                                                  apply_svc_flag,
                                                  apply_time_window,
                                                  apply_invalid_start_time,
                                                  &search_criteria,
                                                  &search_relative,
                                                  &params[0],
                                                  &genre,
                                                  &svc_flags,
                                                  &search_handle,
                                                  &start_time_info,
                                                  &end_time_info);
    TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
    TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);

    if ((tmp_cunit_status == MHSI_CUNIT_STATUS_OK) &&
        (f_expected_start_search_status == MHSI_API_SEARCH_STATUS_COMPLETE))
    {
        for (data_count = 0U; data_count < test_data_count; data_count++)
        {
            p_data = &test_data[data_count];
            if (p_data->is_move == true)
            {
                /* This is a Move operation */
                MHSI_CUNIT_LOG_INFO(("Performing operation [%d] - MOVE", data_count));
                tmp_cunit_status = SuiteRelSearch_Alt_MovePosition(search_handle,
                                                               &p_data->move);
                TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
                TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);
            }
            else
            {
                /* This is a Get Results operation */
                MHSI_CUNIT_LOG_INFO(("Performing operation [%d] - GET", data_count));
                tmp_cunit_status = SuiteRelSearch_Alt_GetResults(
                                                    search_handle,
                                                    &search_relative,
                                                    &search_results,
                                                    p_data->get.get_count,
                                                    p_data->get.expected_count,
                                                    p_data->get.expected_status,
                                                    p_data->get.results_index,
                                                    compare_data,
                                                    compare_data_count);
                TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
                TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);
            }
        }
    }

    mhsi_status = MHSI_API_StopSearch(search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}

/*============================================================================*/
/*  Main Test Functions                                                       */
/*============================================================================*/


/*============================================================================*/
/*  Main Test Functions                                                       */
/*============================================================================*/

/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_TestCase_SearchGenre
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_Alt_TestCase_AllAlternative(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 4U, MHSI_API_STATUS_OK, 5U) },
        /*{true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA }*/

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359020398U, 18000U, 100U, 6U,  11U, 5U, 5U, 1U, 61U, 2899584U, "crid://nds.com/auto_test#imi:5345517760687901918",  "crid://nds.com/auto_test#imi:-2519424970910548764", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359056398U, 18000U, 105U, 4U,  9U,  1U, 1U, 1U, 3U,  4470688U, "crid://nds.com/auto_test#imi:-2422554186485415760", "crid://nds.com/auto_test#imi:5772591136687674489" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359110398U, 18000U, 105U, 12U, 0U,  1U, 1U, 1U, 6U,  4986752U, "crid://nds.com/auto_test#imi:-5499310873674179852", "crid://nds.com/auto_test#imi:-7290113210442735216", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359146398U, 18000U, 100U, 6U,  2U,  5U, 5U, 1U, 68U, 4462208U, "crid://nds.com/auto_test#imi:-6150864576974475439", "crid://nds.com/auto_test#imi:2416503574256925109" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359146398U, 18000U, 103U, 3U,  14U, 4U, 4U, 0U, 53U, 7089792U, "crid://nds.com/auto_test#imi:-8576518669384911206", "crid://nds.com/auto_test#imi:7507835471668919856" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 103U, 11U, 12U, 2U, 2U, 0U, 24U, 794368U,  "crid://nds.com/auto_test#imi:6622984575131765941",  "crid://nds.com/auto_test#imi:3289948786993743445" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 105U, 9U,  4U,  1U, 1U, 1U, 9U,  264064U,  "crid://nds.com/auto_test#imi:6423076068200098540",  "crid://nds.com/auto_test#imi:-6599679872557486458", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359182398U, 18000U, 102U, 11U, 6U,  2U, 2U, 0U, 25U, 2367232U, "crid://nds.com/auto_test#imi:8048860288808329995",  "crid://nds.com/auto_test#imi:-6952161754030668139", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359236398U, 18000U, 103U, 3U,  4U,  4U, 4U, 0U, 58U, 6561408U, "crid://nds.com/auto_test#imi:-695043699031296628",  "crid://nds.com/auto_test#imi:2355668793384682686" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD}
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_AllAlternative"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* all alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   /* "crid://nds.com/auto_test#imi:-7782389150056768399", service_db*/
                                                   /* "crid://nds.com/auto_test#imi:-3691803294227618582", alternative */
                                                   "crid://nds.com/auto_test#imi:-5602153024995441463",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_Alt_TestCase_SearchGenre
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_Alt_TestCase_AllAlternativeBackwards(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        /* Get 7 results from the end */
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(1U, 1U, MHSI_API_STATUS_OK, 8U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-2,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(2U, 2U, MHSI_API_STATUS_OK, 6U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-3,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(3U, 3U, MHSI_API_STATUS_OK, 3U) },

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359020398U, 18000U, 100U, 6U,  11U, 5U, 5U, 1U, 61U, 2899584U, "crid://nds.com/auto_test#imi:5345517760687901918",  "crid://nds.com/auto_test#imi:-2519424970910548764", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359056398U, 18000U, 105U, 4U,  9U,  1U, 1U, 1U, 3U,  4470688U, "crid://nds.com/auto_test#imi:-2422554186485415760", "crid://nds.com/auto_test#imi:5772591136687674489",  MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359110398U, 18000U, 105U, 12U, 0U,  1U, 1U, 1U, 6U,  4986752U, "crid://nds.com/auto_test#imi:-5499310873674179852", "crid://nds.com/auto_test#imi:-7290113210442735216", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359146398U, 18000U, 100U, 6U,  2U,  5U, 5U, 1U, 68U, 4462208U, "crid://nds.com/auto_test#imi:-6150864576974475439", "crid://nds.com/auto_test#imi:2416503574256925109",  MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359146398U, 18000U, 103U, 3U,  14U, 4U, 4U, 0U, 53U, 7089792U, "crid://nds.com/auto_test#imi:-8576518669384911206", "crid://nds.com/auto_test#imi:7507835471668919856",  MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 103U, 11U, 12U, 2U, 2U, 0U, 24U, 794368U,  "crid://nds.com/auto_test#imi:6622984575131765941",  "crid://nds.com/auto_test#imi:3289948786993743445",  MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 105U, 9U,  4U,  1U, 1U, 1U, 9U,  264064U,  "crid://nds.com/auto_test#imi:6423076068200098540",  "crid://nds.com/auto_test#imi:-6599679872557486458", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359182398U, 18000U, 102U, 11U, 6U,  2U, 2U, 0U, 25U, 2367232U, "crid://nds.com/auto_test#imi:8048860288808329995",  "crid://nds.com/auto_test#imi:-6952161754030668139", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359236398U, 18000U, 103U, 3U,  4U,  4U, 4U, 0U, 58U, 6561408U, "crid://nds.com/auto_test#imi:-695043699031296628",  "crid://nds.com/auto_test#imi:2355668793384682686",  MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD}
    };


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_AllAlternativeBackwards"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* all alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "crid://nds.com/auto_test#imi:-5602153024995441463",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_Shared(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(2U, 2U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(2,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(2U, 2U, MHSI_API_STATUS_OK, 2U) },
    };


    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359020398U, 18000U, 101U, 10U, 3U,  3U, 3U, 1U, 31U, 4990752U, "crid://nds.com/auto_test#imi:-6918641645494514168",  "crid://nds.com/auto_test#imi:6708815887255666767", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED},
    { 1359056398U, 18000U, 102U, 5U,  4U,  2U, 2U, 0U, 18U, 2369280U, "crid://nds.com/auto_test#imi:5276897855666537003", "crid://nds.com/auto_test#imi:6708815887255666767" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED},
    { 1359182398U, 18000U, 100U, 3U,  2U,  5U, 5U, 1U, 70U, 7079552U, "crid://nds.com/auto_test#imi:-4071795171730227519", "crid://nds.com/auto_test#imi:6708815887255666767", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED},
    { 1359200398U, 18000U, 101U, 4U,  0U,  3U, 3U, 1U, 41U, 7081760U, "crid://nds.com/auto_test#imi:-1544103244272519757", "crid://nds.com/auto_test#imi:6708815887255666767" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED}
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Shared"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* shared alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED,
                                                   /*"crid://nds.com/auto_test#imi:-4071795171730227519",*/
                                                   "crid://nds.com/auto_test#imi:-4677542106014278898",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_Equivalent(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 4U, MHSI_API_STATUS_OK, 5U) }

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359020398U, 18000U, 105U, 14U, 8U, 1U, 1U, 1U, 1U, 2889600U, "crid://nds.com/auto_test#imi:-3995892763223435091", "crid://nds.com/auto_test#imi:-6324460683980351314", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT},
    { 1359038398U, 18000U, 100U, 10U, 0U, 5U, 5U, 1U, 62U, 7089792U, "crid://nds.com/auto_test#imi:-1809470687827660507", "crid://nds.com/auto_test#imi:-8695146344790924111", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT },
    { 1359056398U, 18000U, 101U, 9U, 9U, 3U, 3U, 1U, 33U, 2891552U, "crid://nds.com/auto_test#imi:-6965183232949732421", "crid://nds.com/auto_test#imi:8343555058388186289", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT},
    { 1359074398U, 18000U, 103U, 14U, 13U, 4U, 4U, 0U, 49U, 2897536U, "crid://nds.com/auto_test#imi:-8321302242967093045", "crid://nds.com/auto_test#imi:-4138127245940226732", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT },
    { 1359146398U, 18000U, 100U, 6U, 2U, 5U, 5U, 1U, 68U, 4462208U, "crid://nds.com/auto_test#imi:-6150864576974475439", "crid://nds.com/auto_test#imi:2416503574256925109", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT },
    { 1359146398U, 18000U, 105U, 11U, 9U, 1U, 1U, 1U, 8U, 2367360U, "crid://nds.com/auto_test#imi:8096968307338665070", "crid://nds.com/auto_test#imi:-9114687799700083978", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT },
    { 1359182398U, 18000U, 103U, 8U, 6U, 4U, 4U, 0U, 55U, 4468352U, "crid://nds.com/auto_test#imi:-1096442659257277605", "crid://nds.com/auto_test#imi:615230961126382206", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT },
    { 1359218398U, 18000U, 101U, 8U, 7U, 3U, 3U, 1U, 42U, 7085824U, "crid://nds.com/auto_test#imi:-4103771998913541918", "crid://nds.com/auto_test#imi:3254920011215681736", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT },
    { 1359236398U, 18000U, 100U, 13U, 8U, 5U, 5U, 1U, 73U, 4464256U, "crid://nds.com/auto_test#imi:8579832058463963340", "crid://nds.com/auto_test#imi:-1262117205602500632", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Equivalent"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* Equivalent alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "crid://nds.com/auto_test#imi:2950150481663228428",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_AlternateSD(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 3U, MHSI_API_STATUS_OK, 5U) }

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359056398U, 18000U, 100U, 13U, 6U, 5U, 5U, 1U, 63U, 4982400U, "crid://nds.com/auto_test#imi:6207372919109863107", "crid://nds.com/auto_test#imi:-8590629299082018308", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD},
    { 1359056398U, 18000U, 101U, 9U, 9U, 3U, 3U, 1U, 33U, 2891552U, "crid://nds.com/auto_test#imi:-6965183232949732421", "crid://nds.com/auto_test#imi:8343555058388186289", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD },
    { 1359146398U, 18000U, 100U, 6U, 2U, 5U, 5U, 1U, 68U, 4462208U, "crid://nds.com/auto_test#imi:-6150864576974475439", "crid://nds.com/auto_test#imi:2416503574256925109", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD },
    { 1359164398U, 18000U, 102U, 11U, 12U, 2U, 2U, 0U, 24U, 794368U, "crid://nds.com/auto_test#imi:6622984575131765941", "crid://nds.com/auto_test#imi:3289948786993743445", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD },
    { 1359182398U, 18000U, 101U, 12U, 0U, 3U, 3U, 1U, 40U, 4992768U, "crid://nds.com/auto_test#imi:1914564046588706088", "crid://nds.com/auto_test#imi:-961217157790454590", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD },
    { 1359182398U, 18000U, 105U, 6U, 14U, 1U, 1U, 1U, 10U, 2899840U, "crid://nds.com/auto_test#imi:-3484337944559929748", "crid://nds.com/auto_test#imi:-2515960708371506368", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD },
    { 1359200398U, 18000U, 105U, 6U, 12U, 1U, 1U, 1U, 11U, 264064U, "crid://nds.com/auto_test#imi:2439797919248960711", "crid://nds.com/auto_test#imi:2778513705646740247", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD },
    { 1359236398U, 18000U, 103U, 3U, 4U, 4U, 4U, 0U, 58U, 6561408U, "crid://nds.com/auto_test#imi:-695043699031296628", "crid://nds.com/auto_test#imi:2355668793384682686", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_AlternateSD"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* SD alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_SD,
                                                   "crid://nds.com/auto_test#imi:-4677542106014278898",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_AlternateHD(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 4U, MHSI_API_STATUS_OK, 5U) }

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359020398U, 18000U, 105U, 14U, 8U, 1U, 1U, 1U, 1U, 2889600U, "crid://nds.com/auto_test#imi:-3995892763223435091", "crid://nds.com/auto_test#imi:-6324460683980351314", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359038398U, 18000U, 101U, 0U, 1U, 3U, 3U, 1U, 32U, 4470528U, "crid://nds.com/auto_test#imi:-3032262412978401945", "crid://nds.com/auto_test#imi:4611337475582175020", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359074398U, 18000U, 102U, 10U, 5U, 2U, 2U, 0U, 19U, 2899712U, "crid://nds.com/auto_test#imi:-8077554983660803281", "crid://nds.com/auto_test#imi:-5596366157083579020", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359092398U, 18000U, 103U, 6U, 2U, 4U, 4U, 0U, 50U, 790144U, "crid://nds.com/auto_test#imi:1805804121182895059", "crid://nds.com/auto_test#imi:2925156883715579693", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359110398U, 18000U, 103U, 5U, 11U, 4U, 4U, 0U, 51U, 7091840U, "crid://nds.com/auto_test#imi:1001369899571857076", "crid://nds.com/auto_test#imi:-1874646882627653865", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359146398U, 18000U, 101U, 13U, 0U, 3U, 3U, 1U, 38U, 4982560U, "crid://nds.com/auto_test#imi:-6512723068240334389", "crid://nds.com/auto_test#imi:1015232543932419240", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359164398U, 18000U, 101U, 0U, 13U, 3U, 3U, 1U, 39U, 2887456U, "crid://nds.com/auto_test#imi:6674451153803004411", "crid://nds.com/auto_test#imi:8432158136622224192", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359182398U, 18000U, 103U, 8U, 6U, 4U, 4U, 0U, 55U, 4468352U, "crid://nds.com/auto_test#imi:-1096442659257277605", "crid://nds.com/auto_test#imi:615230961126382206", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },
    { 1359200398U, 18000U, 103U, 6U, 5U, 4U, 4U, 0U, 56U, 4996736U, "crid://nds.com/auto_test#imi:-5602153024995441463", "crid://nds.com/auto_test#imi:-9140586408714379306", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD },


    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_AlternateHD"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* HD alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_HD,
                                                   "crid://nds.com/auto_test#imi:5276897855666537003",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#if 0 /* not being used, no database to test this at present */
static void SuiteRelSearch_Alt_TestCase_Alternate3D(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 5U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA }

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1299585600U, 2940U, 107U, 2U, 15U, 8U, 20U, 12345U, 0U, 347296U, "2099585600", "/102-0-00000011#imi:2099585600" },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Alternate3D"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* 3D alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_3D,
                                                   "EVENT_REF",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void SuiteRelSearch_Alt_TestCase_NoAlternate(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_NoAlternate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* no alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(0U,
                                                   "crid://nds.com/auto_test#imi:-0000000",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   true,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   NULL,
                                                   0U);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_InvalidEvtRefNoAlternate(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_InvalidEvtRefNoAlternate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* no alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "crid://nds.com/auto_test#imi:-0000000",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   true,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   NULL,
                                                   0U);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_EventRefWithNoAlternate(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    MHSI_API_ALTERNATIVE_EVENT_TYPES alt_types;
    alt_types = (MHSI_API_ALTERNATIVE_EVENT_TYPES_EQUIVALENT |   \
                 MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_SD | \
                 MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_HD | \
                 MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_3D );
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_EventRefWithNoAlternate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* event ref has no alternative types */
    cunit_status = SuiteRelSearch_Alt_PerformTests(alt_types,
                                                   "crid://nds.com/auto_test#imi:-4932383822119241001",
                                                   true,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   true,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   NULL,
                                                   0U);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#if 0 /* not being used */
static void SuiteRelSearch_Alt_TestCase_InvalidEventRef(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_InvalidEventRef"));
    MHSI_CUNIT_LOG_FN_ENTRY();

                                                   /* event ref doesn't exist */
    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "INVALID_EVENT_REF",
                                                   false,    /* Genre        */
                                                   false,   /* Sub Genre    */
                                                   false,   /* service triplet */
                                                   false,   /* Svc Flags    */
                                                   false,   /* Time Window  */
                                                   false,   /* Invalid Time Window */
                                                   true,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   NULL,
                                                   0U);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void SuiteRelSearch_Alt_TestCase_Alternative_ServiceTriplet(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 5 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(2U, 2U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(2,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(3U, 3U, MHSI_API_STATUS_OK, 2U) },

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359056398U, 18000U, 105U, 4U,  9U,  1U, 1U, 1U, 3U,  4470688U, "crid://nds.com/auto_test#imi:-2422554186485415760", "crid://nds.com/auto_test#imi:5772591136687674489" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359110398U, 18000U, 105U, 12U, 0U,  1U, 1U, 1U, 6U,  4986752U, "crid://nds.com/auto_test#imi:-5499310873674179852", "crid://nds.com/auto_test#imi:-7290113210442735216", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 103U, 11U, 12U, 2U, 2U, 0U, 24U, 794368U,  "crid://nds.com/auto_test#imi:6622984575131765941",  "crid://nds.com/auto_test#imi:3289948786993743445" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 105U, 9U,  4U,  1U, 1U, 1U, 9U,  264064U,  "crid://nds.com/auto_test#imi:6423076068200098540",  "crid://nds.com/auto_test#imi:-6599679872557486458", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359182398U, 18000U, 102U, 11U, 6U,  2U, 2U, 0U, 25U, 2367232U, "crid://nds.com/auto_test#imi:8048860288808329995",  "crid://nds.com/auto_test#imi:-6952161754030668139", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Alternative_ServiceTriplet"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "crid://nds.com/auto_test#imi:-5602153024995441463",
                                                   false,
                                                   false,
                                                   true,    /* apply service triplet */
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_TestCase_Alternative_ServiceFlags(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(10U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(4,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, 4U) },

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1359056398U, 18000U, 105U, 4U,  9U,  1U, 1U, 1U, 3U,  4470688U, "crid://nds.com/auto_test#imi:-2422554186485415760", "crid://nds.com/auto_test#imi:5772591136687674489" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359110398U, 18000U, 105U, 12U, 0U,  1U, 1U, 1U, 6U,  4986752U, "crid://nds.com/auto_test#imi:-5499310873674179852", "crid://nds.com/auto_test#imi:-7290113210442735216", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359146398U, 18000U, 103U, 3U,  14U, 4U, 4U, 0U, 53U, 7089792U, "crid://nds.com/auto_test#imi:-8576518669384911206", "crid://nds.com/auto_test#imi:7507835471668919856" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359164398U, 18000U, 105U, 9U,  4U,  1U, 1U, 1U, 9U,  264064U,  "crid://nds.com/auto_test#imi:6423076068200098540",  "crid://nds.com/auto_test#imi:-6599679872557486458", MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD},
    { 1359236398U, 18000U, 103U, 3U,  4U,  4U, 4U, 0U, 58U, 6561408U, "crid://nds.com/auto_test#imi:-695043699031296628",  "crid://nds.com/auto_test#imi:2355668793384682686" , MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD}
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Alternative_ServiceFlags"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "crid://nds.com/auto_test#imi:-5602153024995441463",
                                                   false,
                                                   false,
                                                   false,
                                                   true,   /* Svc Flags    */
                                                   false,
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#if 0 /* not being used */
static void SuiteRelSearch_Alt_TestCase_Alternative_TimeWindow(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 5U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA }

    };

    const TEST_MHSI_EVENT_INFO_ALT_SEARCH exp_results[] =
    {
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       subgenre ts_id            flags    event_ref       content_ref                          */
    { 1299585600U, 2940U, 107U, 2U, 15U, 8U, 20U, 12345U, 0U, 347296U, "2099585600", "/102-0-00000011#imi:2099585600" },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Alternative_ServiceFlags"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "EVENT_REF",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   true,   /* Time Window  */
                                                   false,
                                                   false,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   exp_results,
                                                   TEST_MHSI_SIZEOF_ARRAY(exp_results));

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#if 0 /* not being used */
static void SuiteRelSearch_Alt_TestCase_Alternative_InvalidTimeWindow(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(10U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_TestCase_Alternative_InvalidTimeWindow"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_Alt_PerformTests(MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL,
                                                   "EVENT_REF",
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   false,
                                                   true,   /* Invalid Time Window */
                                                   true,
                                                   &test_data[0],
                                                   TEST_MHSI_SIZEOF_ARRAY(test_data),
                                                   NULL,
                                                   0U);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_alt_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void SuiteRelSearch_Alt_Start(void)
{
    MHSI_API_STATUS status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_Start"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/alternative/",
                                                           "eng"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    else
    {
        TEST_ASSERT_EQUAL(status, MHSI_CUNIT_STATUS_OK);
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_Stop( void )
{
    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_Stop"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StopAcquisition())
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StopAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SuiteRelSearch_Alt_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;
    uint32_t ii;

    MHSI_API_SERVICE_REF service_reference[] =
    {
        {5,5,1},
        {3,3,1},
        {2,2,0},
        {4,4,0},
        {6,6,0},
        {1,1,1}
    };

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    for(ii = 0U; ii < TEST_MHSI_SIZEOF_ARRAY(service_reference); ii++)
    {
        service_properties.lcn = 100U + ii;

        params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;

        if (ii%2 == 0)
        {
            params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                       MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
            params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                       MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        }
        else
        {
            params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                       MHSI_API_SERVICE_FLAGS_HAS_RELATED |
                                                       MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
            params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                      MHSI_API_SERVICE_FLAGS_HAS_RELATED |
                                                      MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        }
        service_properties.service_genre = 0U;

        service_properties.props.num_params = 1U;
        service_properties.props.params = &params;

        service_properties.service_genre = (ii%2 == 0)? 1U: 0U;

        service_properties.service_reference.network_id = service_reference[ii].network_id;
        service_properties.service_reference.ts_id = service_reference[ii].ts_id;
        service_properties.service_reference.service_id = service_reference[ii].service_id;

        MHSI_API_AddToServiceLineUp(1U,&service_properties);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

static void SuiteRelSearch_Alt_InitMemCheck(void)
{
    uint32_t poolsize = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_InitMemCheck"));
    MHSI_LOG_FN_ENTRY();

    poolsize = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolTotalSize);
    f_test_mhsi_search_alt_mem_free_size = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolFreeSize);

    MHSI_CUNIT_LOG_INFO(("INIT MEM CHECK : MHSI MEMORY STATS : TOTAL = %d   FREE = %d",
                         poolsize,
                         f_test_mhsi_search_alt_mem_free_size));
}

/*============================================================================*/
/*  Suite Init, Clean and Setup Functions                                     */
/*============================================================================*/

/******************************************************************************/
static int SuiteRelSearch_Alt_Init_Func(void)
/******************************************************************************/
{
    int ret;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_Init_Func"));

    ret = TEST_MHSI_BB_Init();

    ret |= sem_init(&f_test_mhsi_rel_search_alt_sem, 0, 0u);

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/******************************************************************************/
static int SuiteRelSearch_Alt_CleanUp_Func(void)
/******************************************************************************/
{
    int ret;
    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_Alt_CleanUp_Func"));

    ret = TEST_MHSI_BB_Term();

    ret |= sem_destroy(&f_test_mhsi_rel_search_alt_sem);

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_SuiteRel_Search_AlternateEvents,
 * Priority-1   MHSI Test cases for retrieving event information using
 *              Generic API interface.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode  MHSI_CUNIT_SuiteRel_Search_AlternateEvents(uint32_t suite_num)
{
    CU_ErrorCode    error_code;
    char            cunit_suite_no_str[10];

    static CU_TestInfo test_cases[] = {
        { "[RelSearch_Alt_TC001]: Init MHSI",                     SuiteRelSearch_Alt_Start },
        { "[RelSearch_Alt_TC001]: Add Svc lineup",                SuiteRelSearch_Alt_AddServiceLineup},
        { "[RelSearch_Alt_TC001] Init Mem Check",                 SuiteRelSearch_Alt_InitMemCheck},

        { "[RelSearch_Alt_TC02]: Search All Alternate",           SuiteRelSearch_Alt_TestCase_AllAlternative},
        { "[RelSearch_Alt_TC03]: Search All Alternate, Backwards",SuiteRelSearch_Alt_TestCase_AllAlternativeBackwards},
        { "[RelSearch_Alt_TC04]: Search Shared",                  SuiteRelSearch_Alt_TestCase_Shared},
        { "[RelSearch_Alt_TC05]: Search Equivalent",              SuiteRelSearch_Alt_TestCase_Equivalent},
        { "[RelSearch_Alt_TC06]: Search Alternate SD",            SuiteRelSearch_Alt_TestCase_AlternateSD},
        { "[RelSearch_Alt_TC07]: Search Alternate HD",            SuiteRelSearch_Alt_TestCase_AlternateHD },
        /*{ "[RelSearch_Alt_TC08]: Search Alternate 3D",            SuiteRelSearch_Alt_TestCase_Alternate3D },*/
        { "[RelSearch_Alt_TC09]: No Alternate",                   SuiteRelSearch_Alt_TestCase_NoAlternate},
        { "[RelSearch_Alt_TC10]: EventRef with 0 Alternate events",SuiteRelSearch_Alt_TestCase_EventRefWithNoAlternate},
        { "[RelSearch_Alt_TC11]: Invalid EventRef",               SuiteRelSearch_Alt_TestCase_InvalidEvtRefNoAlternate},

        { "[RelSearch_Alt_TC15]: With Service Triplet",           SuiteRelSearch_Alt_TestCase_Alternative_ServiceTriplet},
        { "[RelSearch_Alt_TC16]: With Service Flags",             SuiteRelSearch_Alt_TestCase_Alternative_ServiceFlags},
        /*{ "[RelSearch_Alt_TC17]: With Time Window",               SuiteRelSearch_Alt_TestCase_Alternative_TimeWindow},
        { "[RelSearch_Alt_TC18]: With Invalid Time Window",       SuiteRelSearch_Alt_TestCase_Alternative_InvalidTimeWindow},*/

        { "[RelSearch_Alt_TC20]: Terminate MHSI",                 SuiteRelSearch_Alt_Stop},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo SuiteRelAltSearch[] =
    {
        {
            "[S5]: MHSI_CUNIT_SuiteRel_Search_AlternateEvents",
            SuiteRelSearch_Alt_Init_Func,
            SuiteRelSearch_Alt_CleanUp_Func,
            &test_cases[0]
        },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_SuiteRel_Search_AlternateEvents"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));

    error_code = CU_register_suites(SuiteRelAltSearch);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no_str, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no_str);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


