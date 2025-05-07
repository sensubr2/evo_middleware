/*****************************************************************************
 *	File name : mhsi_test_suite_evt_extract_ex_partial.c
 *	Purpose	  : This file contains suite definitions for test cases which extract partial event lists.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <semaphore.h>
#include <time.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "systemstring.h"

/* mhsi */
/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_log.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

/* mhsi test */
#include "mhsi_test_internal.h"
#include "mhsi_test_bb.h"

/******************************** macros **********************************/

#define TEST_MHSI_SEARCH_AZ_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_SEARCH_AZ_SCHEDULE_START_TIME       (1325700000U)
#define TEST_MHSI_SEARCH_AZ_SCHEDULE_END_TIME         (TEST_MHSI_SEARCH_AZ_SCHEDULE_START_TIME + (TEST_MHSI_SEARCH_AZ_DEFAULT_DEPTH * 3600U))

#define TEST_MHSI_SEARCH_AZ_NUM_SEGMENTS              (4U)

#define TEST_MHSI_SEARCH_AZ_NUM_FILES                 (14U)
#define TEST_MHSI_SEARCH_AZ_SRC_FILE_PATH             ("/NDS/test/upc_db/config_acqu/")
#define TEST_MHSI_SEARCH_AZ_DIR_DB_PATH               ("/NDS/test/upc_db/config_acqu/directory.db")


#define TEST_MHSI_SEARCH_AZ_TIMEOUT                   (120U)

#define TEST_MHSI_SEARCH_AZ_SVC_ID                    (102U)
#define TEST_MHSI_SEARCH_AZ_TS_ID                     (65501U)
#define TEST_MHSI_SEARCH_AZ_NET_ID                    (1U)

#define TEST_MHSI_SEARCH_AZ_SIZE_DEFAULT              (20800U)

#define TEST_MHSI_SEARCH_AZ_RAM_PATH                  ("/NDS/MHSI/")
#define TEST_MHSI_SEARCH_AZ_HDD_PATH                  ("/NDS/etc/")
#define TEST_MHSI_SEARCH_AZ_PATH_MAX_NUM_SEGMENTS     (255U)

#define TEST_MHSI_SEARCH_AZ_APPLICATION_PID           (141U)

#define TEST_MHSI_SEARCH_AZ_MAX_RESULTS_REQD          (100U)


#define TEST_MHSI_START_SEARCH_TIMEOUT              (20U)
            /**< Time limit for completion of MHSI_API_StartSearch() call */
#define TEST_MHSI_MOVE_POS_TIME_LIMIT_MS            (1000U)
            /**< Time limit for move position tests */
#define TEST_MHSI_GET_EVENTS_TIME_LIMIT_MS          (1000U)
            /**< Time limit for get events tests */

/** Macro for setting function return status to "NOT_OK" if a condition is false */
#define TEST_SET_RETURN_STATUS(v)                       \
    do                                                  \
    {                                                   \
        if (!(v))                                       \
        {                                               \
            cunit_status = MHSI_CUNIT_STATUS_NOT_OK;    \
        }                                               \
    } while(0)


/* Macros for initialising test structures */

#define TEST_MHSI_NO_MOVE_POS_DATA          {0}
            /**< Initialises a MHSI_API_RELATIVE_MOVE_POSITION structure with default values */
#define TEST_MHSI_NO_MOVE_DATA              { 0, {0}, TEST_MHSI_NO_MOVE_DVB_DATA, TEST_MHSI_NO_MOVE_TVA_DATA, 0U,  0U }
            /**< Initialises a TEST_MHSI_RELSEARCH_MOVE_DATA structure with default values */
#define TEST_MHSI_NO_GET_DATA               {0}
            /**< Initialises a TEST_MHSI_RELSEARCH_GET_DATA structure with default values */
#define TEST_MHSI_NO_MOVE_DVB_DATA          { {0}, 0U }
            /**< Initialises a MHSI_API_RELATIVE_MOVE_EVENT_DVB structure with default values */
#define TEST_MHSI_NO_MOVE_TVA_DATA          { {0}, {0} }
            /**< Initialises a MHSI_API_RELATIVE_MOVE_EVENT_TVA structure with default values */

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


/** Initialises a TEST_MHSI_RELSEARCH_GET_DATA structure with a start time position */
#define TEST_MHSI_GET_DATA(count, expected_count, expected_status, results_index)  \
    { (count), (expected_count), (expected_status), (results_index) }


/** Macro to determine the number of elements in an array */
#define TEST_MHSI_SIZEOF_ARRAY(array)       (uint32_t)(sizeof(array) / sizeof(*(array)))

#define TEST_MHSI_REL_AZ_ADULT_EQUALS           (0x01 << 0U)
#define TEST_MHSI_REL_AZ_ADULT_NOT_EQUALS       (0x01 << 1U)
#define TEST_MHSI_REL_AZ_COUNTRY_MATCH          (0x01 << 2U)
#define TEST_MHSI_REL_AZ_COUNTRY_NO_MATCH       (0x01 << 3U)
#define TEST_MHSI_REL_AZ_COMPARE_TEXT_ONLY      (0x01 << 4U)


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
typedef struct TEST_AZ_MHSI_EVENT_INFO
{
    uint32_t start_time;
    uint32_t duration;
    uint8_t genre;
    uint8_t sub_genre;
    uint16_t svc_id;
    uint16_t ts_id;
    uint16_t net_id;
    uint16_t event_id;
    uint32_t flags;
    uint8_t event_name[255];
    MHSI_API_PARENTAL_RATING parental_rating;
} TEST_AZ_MHSI_EVENT_INFO;

typedef struct TEST_MHSI_EVENT_TITLE_INFO
{
    char    *text_to_match;
    bool     is_backwards;
    char    prev_event_title[255];
} TEST_MHSI_EVENT_TITLE_INFO;

static void Test_mhsi_Search_AZ_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                         MHSI_API_SCHEDULE_INFO* schedule_info);

static void Test_AZAdult_Start(void);
int Test_AZAdult_SuiteInit(void);
int Test_AZAdult_SuiteTerm(void);

/********************************   extern variables   **********************************/
extern MEMMAN_API_MemoryPoolHandle* g_mhsi_mem_pool;

/******************************** file scope variables **********************************/

static sem_t           f_test_mhsi_search_az_sem;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_search_az_status;
static uint32_t f_test_mhsi_search_az_mem_free_size = 0U;


static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_search_az_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SEARCH_AZ_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SEARCH_AZ_RAM_PATH,
      TEST_MHSI_SEARCH_AZ_PATH_MAX_NUM_SEGMENTS,
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SEARCH_AZ_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SEARCH_AZ_HDD_PATH,
      TEST_MHSI_SEARCH_AZ_PATH_MAX_NUM_SEGMENTS,
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_search_az_dual_memory =
{
    1U,
    &f_mhsi_search_az_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_search_az_dual_path =
{
    TEST_MHSI_SEARCH_AZ_APPLICATION_PID,
    TEST_MHSI_SEARCH_AZ_DEFAULT_DEPTH,
    TEST_MHSI_SEARCH_AZ_DEFAULT_DEPTH,
    &f_mhsi_search_az_dual_memory
};

static TEST_MHSI_START_PARAMS  f_mhsi_search_az_start_params =
{
    Test_mhsi_Search_AZ_ScheduleInfoListener,
    &f_mhsi_test_search_az_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    NULL,
};

static const TEST_AZ_MHSI_EVENT_INFO f_test_mhsi_event_info_verify[] =
{
/*                duration genre  svc_id     net_id ev_id                                                         */
/*    start_time              sub_genre  ts_id          flags event_name                          */
    { 1326067200U, 1800U, 0U, 0U, 102U, 65501U, 1U, 658U, 0U, "Event-11021-Title"},
    { 1326069000U, 5400U, 0U, 0U, 102U, 65501U, 1U, 659U, 0U, "Event-11022-Title"},
    { 1326074400U, 3600U, 0U, 0U, 102U, 65501U, 1U, 747U, 0U, "Event-11023-Title"},
    { 1326078000U, 1800U, 0U, 0U, 102U, 65501U, 1U, 746U, 0U, "Event-11024-Title"},
    { 1326079800U, 5400U, 0U, 0U, 102U, 65501U, 1U, 745U, 0U, "Event-11025-Title"},
    { 1326085200U, 3600U, 0U, 0U, 102U, 65501U, 1U, 744U, 0U, "Event-11026-Title"},
    { 1326088800U, 1800U, 0U, 0U, 102U, 65501U, 1U, 751U, 0U, "Event-11027-Title"},
    { 1326090600U, 5400U, 0U, 0U, 102U, 65501U, 1U, 750U, 0U, "Event-11028-Title"},
    { 1326096000U, 3600U, 0U, 0U, 102U, 65501U, 1U, 749U, 0U, "Event-11029-Title"},
    { 1326099600U, 1800U, 0U, 0U, 102U, 65501U, 1U, 748U, 0U, "Event-11030-Title"},

    { 1326063600U, 3600U, 0U, 0U, 110U, 65501U, 1U, 755U, 0U, "Event-8379-Title"},

    { 1326025800U, 5400U, 0U, 0U, 110U, 65501U, 1U, 740U, 0U, "Event-8369-Title"},
    { 1326031200U, 3600U, 0U, 0U, 110U, 65501U, 1U, 762U, 0U, "Event-8370-Title"},
    { 1326034800U, 1800U, 0U, 0U, 110U, 65501U, 1U, 763U, 0U, "Event-8371-Title"},
    { 1326036600U, 5400U, 0U, 0U, 110U, 65501U, 1U, 760U, 0U, "Event-8372-Title"},
    { 1326042000U, 3600U, 0U, 0U, 110U, 65501U, 1U, 761U, 0U, "Event-8373-Title"},
    { 1326045600U, 1800U, 0U, 0U, 110U, 65501U, 1U, 766U, 0U, "Event-8374-Title"},
    { 1326047400U, 5400U, 0U, 0U, 110U, 65501U, 1U, 767U, 0U, "Event-8375-Title"},
    { 1326052800U, 3600U, 0U, 0U, 110U, 65501U, 1U, 764U, 0U, "Event-8376-Title"},
    { 1326056400U, 1800U, 0U, 0U, 110U, 65501U, 1U, 765U, 0U, "Event-8377-Title"},
    { 1326058200U, 5400U, 0U, 0U, 110U, 65501U, 1U, 754U, 0U, "Event-8378-Title"},
};

/*********************************************************************************
 *                            Private Functions                                  *
 *********************************************************************************/

static int Test_mhsi_Search_AZ_WaitForResponse(sem_t      *p_sem,
                                int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_WaitForResponse"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        MHSI_CUNIT_LOG_ERR(("clock_gettime() FAILED"));
    }
    else
    {
        ts.tv_sec += timeout;
        if (sem_timedwait(p_sem, &ts) == 0)
        {
            rv = 0;
        }
        else
        {
            MHSI_CUNIT_LOG_ERR(("sem_timedwait() FAILED"));
        }
    }
    MHSI_CUNIT_LOG_FN_EXIT(rv);

    return rv;
}


static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_PendOnAsyncReturn(
                                                    sem_t      *p_sem,
                                                    int         timeout,
                                                    const char *description)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;
    struct timespec ts;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_PendOnAsyncReturn"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        TEST_FAIL("clock_gettime() FAILED");
        MHSI_CUNIT_LOG_INFO(("Test_mhsi_Search_AZ_PendOnAsyncReturn(%s): clock_gettime() FAILED with errno %d", description, errno));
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
                MHSI_CUNIT_LOG_ERR(("Test_mhsi_Search_AZ_PendOnAsyncReturn(%s): sem_timedwait() FAILED with errno = %u", description, errno));
            }
            else
            {
                MHSI_CUNIT_LOG_ERR(("Test_mhsi_Search_AZ_PendOnAsyncReturn(%s): sem_timedwait() FAILED with TIMED OUT", description));
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return status;
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_mhsi_Search_AZ_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            f_test_mhsi_search_az_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED;

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            f_test_mhsi_search_az_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post(&f_test_mhsi_search_az_sem);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_SEARCH_AZ_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_SEARCH_AZ_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 5;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-group-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}

static void Test_mhsi_Search_AZ_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;
    uint32_t ii;

    MHSI_API_ClearServiceLineUp();

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 13U; ii++)
    {
        service_properties.lcn = 0U;
        service_properties.service_flag = 0U;
        service_properties.service_genre = 0U;

        service_properties.service_reference.network_id = TEST_MHSI_SEARCH_AZ_NET_ID;
        service_properties.service_reference.ts_id = TEST_MHSI_SEARCH_AZ_TS_ID;
        service_properties.service_reference.service_id = TEST_MHSI_SEARCH_AZ_SVC_ID + ii;

        MHSI_API_AddToServiceLineUp(1U,&service_properties);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}


static void Test_mhsi_Search_AZAdult_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;
    uint32_t ii;

    MHSI_API_ClearServiceLineUp();

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 6U; ii++)
    {
        service_properties.lcn = 0U;
        service_properties.service_flag = 0U;
        service_properties.service_genre = 0U;

        service_properties.service_reference.network_id = (ii + 1U)%2;
        service_properties.service_reference.ts_id = ii + 1U;
        service_properties.service_reference.service_id = ii + 1U;

        MHSI_API_AddToServiceLineUp(1U,&service_properties);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_MHSISearchCallback(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        MHSI_API_SEARCH_STATUS search_status)
{
    if ((search_status == MHSI_API_SEARCH_STATUS_COMPLETE) ||
        (search_status == MHSI_API_SEARCH_STATUS_PARTIAL))
    {
        (void)sem_post(&f_test_mhsi_search_az_sem);
    }

    return MHSI_API_STATUS_OK;
}

/*------------------------------------------------------------------------------
 * Test_mhsi_Search_AZ_StartSearch
 * Starts a search with certain criteria specified in the arguments.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_StartSearch(
                                        MHSI_API_SEARCH_CRITERIA *search_criteria,
                                        MHSI_API_SEARCH_RELATIVE *search_relative,
                                        MHSI_API_IN_PARAM_BAG_PARAMETER *params,
                                        uint32_t                        param_num,
                                        MHSI_API_SEARCH_HANDLE *search_handle
                                        )
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_STATUS                   tmp_cunit_status;
    MHSI_API_STATUS                     mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_StartSearch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Create a search session */
    mhsi_status = MHSI_API_CreateSearchSession(Test_mhsi_Search_AZ_MHSISearchCallback,
                                               search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    /* Setup the search criteria using the new relative search type. */

    search_relative->in_param_bag    = params;
    search_relative->num_of_params   = param_num;
    search_relative->order           = MHSI_API_EVENT_SORT_BY_AZ_ORDER;

    search_criteria->criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
    search_criteria->search_element.relative = search_relative;

    /* Start a search.
     * This will construct and prepare queries that will be used by MHSI_API_GetSearchResults() */
    mhsi_status = MHSI_API_StartSearch(search_criteria,
                                       *search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    tmp_cunit_status = Test_mhsi_Search_AZ_PendOnAsyncReturn(
                                &f_test_mhsi_search_az_sem,
                                TEST_MHSI_START_SEARCH_TIMEOUT,
                                "Waiting for MHSI_API_StartSearch() callback");
    TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
    TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}


/*------------------------------------------------------------------------------
 * Test_mhsi_Search_AZ_GetResults
 * Gets event data from a search and validates it against expected results.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_GetResults(
                            MHSI_API_SEARCH_HANDLE search_handle,
                            MHSI_API_SEARCH_RELATIVE *search_relative,
                            MHSI_API_SEARCH_RESULT *search_results,
                            uint32_t get_count,
                            uint32_t expected_count,
                            MHSI_API_STATUS expected_status,
                            uint32_t results_index,
                            const TEST_AZ_MHSI_EVENT_INFO *compare_data,
                            uint32_t compare_data_count,
                            uint32_t filter_flags,
                            TEST_MHSI_EVENT_TITLE_INFO *compare_title_info)
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria = {0};
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_OUTPUT_EVENT_EX            output_event = {0};
    const TEST_AZ_MHSI_EVENT_INFO          *event_info = NULL;
    uint32_t                            event_info_count = 0U;
    int32_t                             result_count;
    uint32_t                            memory_chunk_value;
    MHSI_API_EVENT_RESULT               *event_result;
    MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *basic_ev_info;
    uint32_t                            result_index;
    uint32_t                            param_index;
    char                                adjacent_event_title[255] = {0};
    char                                first_title[255] = {0};
    int                                 diff;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_GetResults"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (compare_data != NULL)
    {
        event_info =  compare_data;
        event_info_count = compare_data_count;
    }
    else
    {
        event_info =  NULL;
        event_info_count = 0U;
    }

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING;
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


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            search_results);
    TEST_ASSERT_EQUAL(mhsi_status, expected_status);
    TEST_SET_RETURN_STATUS(mhsi_status == expected_status);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    mhsi_status = MHSI_API_GetSearchResultsCount(search_handle,
                                                 &result_count);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    TEST_ASSERT_EQUAL(result_count, expected_count);
    TEST_SET_RETURN_STATUS(result_count == expected_count);
    MHSI_CUNIT_LOG_INFO(("Got %u results, expected %u", result_count, expected_count));

    /* Verify the results */
    for (result_index = 0U; result_index < result_count; result_index++, results_index++)
    {
        MHSI_CUNIT_LOG_INFO(("Testing result %u", result_index));

        if ((result_index == event_info_count) &&
            (false == (filter_flags & TEST_MHSI_REL_AZ_COMPARE_TEXT_ONLY)))
        {
            MHSI_CUNIT_LOG_ERR(("Received result count (%u) exceeds test comparison count (%u)", result_count, event_info_count));
            break;
        }

        event_result = &search_results->result_element.relative_event_info->event_results[result_index];

        for (param_index = 0U; param_index < event_result->num_of_result_params; param_index++)
        {
            MHSI_CUNIT_LOG_INFO(("Testing param %u", param_index));
            TEST_ASSERT_EQUAL(event_result->result_param_bag[param_index].validity, MHSI_API_PARAMETER_VALIDITY_VALID);

            if(false == (filter_flags & TEST_MHSI_REL_AZ_COMPARE_TEXT_ONLY))
            {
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

                    case MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE:
                    {
                        SYSTEMSTRING_Handle string = event_result->result_param_bag[param_index].element.string_data.string_element.system_string;
                        uint8_t title_string[MHSI_MAX_EVT_DESCR_LEN] = {0};
                        uint32_t byteLength = 0U;
                        uint32_t actualLength = 0U;

                        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(string, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength))
                        {
                            if(0U != byteLength)
                            {
                                if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(string, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, title_string))
                                {
                                    MHSI_QC_LOG_INFO1(("Event Title => %s",title_string));
                                }
                                else
                                {
                                    MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                                }
                            }
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                        }

                        TEST_ASSERT_STRING_EQUAL(title_string,
                                                (char*)event_info[results_index].event_name);
                    }
                    break;

                    case MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING:
                    {
                        MHSI_API_OUT_PARAM_PARENTAL_RATING *op_parental_rating;
                        MHSI_API_PARENTAL_RATING  *par_rating;

                        op_parental_rating = event_result->result_param_bag[param_index].element.aggr_data.pdata;

                        MHSI_QC_LOG_INFO1(("Parental Count %u \n",op_parental_rating->num_of_parental_ratings));

                        if(filter_flags & TEST_MHSI_REL_AZ_COUNTRY_NO_MATCH)
                        {
                            TEST_ASSERT_EQUAL(0U,op_parental_rating->num_of_parental_ratings);
                        }
                        else
                        {
                            if(filter_flags & TEST_MHSI_REL_AZ_COUNTRY_MATCH)
                            {
                                TEST_ASSERT_EQUAL(1U, op_parental_rating->num_of_parental_ratings);

                                par_rating = &(op_parental_rating->par_rating[0]);
                                MHSI_CUNIT_LOG_INFO(("Parental Value=>%X",par_rating->parental_rating));
                                MHSI_CUNIT_LOG_INFO(("Country:%c%c%c ",
                                                   par_rating->country_code[0],
                                                   par_rating->country_code[1],
                                                   par_rating->country_code[2]));
                                MHSI_CUNIT_LOG_INFO(("Adult Flag=>%u",par_rating->is_adult));

                                TEST_ASSERT_NSTRING_EQUAL(par_rating->country_code,
                                                          event_info[results_index].parental_rating.country_code,
                                                          MHSI_API_ISO_COUNTRY_CODE_LENGTH);
                                TEST_ASSERT_EQUAL(par_rating->is_adult,
                                                  event_info[results_index].parental_rating.is_adult);
                            }
                        }
                    }
                    break;

                    default:
                    {
                        MHSI_CUNIT_LOG_ERR(("Unexpected output parameter %u", event_result->result_param_bag[param_index].result_params));
                    }
                    break;
                }
            }
            else
            {
                switch (event_result->result_param_bag[param_index].result_params)
                {
                    case MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO:
                    {
                        MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *op_basic_info;

                        op_basic_info = event_result->result_param_bag[param_index].element.aggr_data.pdata;

                        MHSI_CUNIT_LOG_INFO(("EvtID:%u StartTime: %u Dur:%u Flag:%X Genre:%X SubGenre:%X NID:%u TS:%u ServID:%u",
                                    op_basic_info->event_id,
                                    op_basic_info->start_date_time,
                                    op_basic_info->duration,
                                    op_basic_info->flags,
                                    op_basic_info->genre,
                                    op_basic_info->sub_genre,
                                    op_basic_info->sref.network_id,
                                    op_basic_info->sref.ts_id,
                                    op_basic_info->sref.service_id));
                    }
                    break;

                    case MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE:
                    {
                        SYSTEMSTRING_Handle string = event_result->result_param_bag[param_index].element.string_data.string_element.system_string;
                        char     title_string[MHSI_MAX_EVT_DESCR_LEN] = {0};
                        uint32_t byteLength = 0U;
                        uint32_t actualLength = 0U;

                        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(string, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength))
                        {
                            if(0U != byteLength)
                            {
                                if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(string, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, (uint8_t*)title_string))
                                {
                                    MHSI_QC_LOG_INFO1(("Event Title => %s",title_string));
                                }
                                else
                                {
                                    MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                                }
                            }
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                        }

                        MHSI_CUNIT_LOG_INFO(("****Comparing text only in in %s direction",
                                    (compare_title_info->is_backwards)?"backwards":"forwards"));;


                        if(0 == adjacent_event_title[0])
                        {
                            strcpy(adjacent_event_title,compare_title_info->prev_event_title);
                        }

                        MHSI_CUNIT_LOG_INFO(("****Event name=>          %s",title_string));
                        MHSI_CUNIT_LOG_INFO(("****Text to_match=>       %s",compare_title_info->text_to_match));
                        MHSI_CUNIT_LOG_INFO(("****Adjacent event name=> %s",adjacent_event_title));
                        MHSI_CUNIT_LOG_INFO(("****Prev event name=>     %s",compare_title_info->prev_event_title));

                        if(0 == first_title[0])
                        {
                            strcpy(first_title, title_string);
                        }

                        if(NULL == strstr(title_string,compare_title_info->text_to_match))
                        {
                            TEST_ASSERT_EQUAL(0,1);
                        }
                        else if(true == compare_title_info->is_backwards)
                        {
                            if((diff = strncmp(compare_title_info->prev_event_title,
                                       title_string,
                                       strlen(title_string))) <= 0)
                            {
                                TEST_ASSERT_EQUAL(0,diff);
                            }
                        }
                        else
                        {
                            if((diff = strncmp(compare_title_info->prev_event_title,
                                       title_string,
                                       strlen(title_string))) >= 0)
                            {
                                TEST_ASSERT_EQUAL(0,diff);
                            }
                        }

                        if(strcmp(adjacent_event_title,compare_title_info->prev_event_title))
                        {
                            if(strncmp(adjacent_event_title,
                                       title_string,
                                       strlen(title_string)) >= 0)
                            {
                                TEST_ASSERT_EQUAL(0,1);
                            }
                        }
                        strcpy(adjacent_event_title,title_string);
                    }
                    break;

                    case MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING:
                    {
                        MHSI_API_OUT_PARAM_PARENTAL_RATING *op_parental_rating;
                        MHSI_API_PARENTAL_RATING  *par_rating;

                        op_parental_rating = event_result->result_param_bag[param_index].element.aggr_data.pdata;

                        if(0 != op_parental_rating->num_of_parental_ratings)
                        {
                            MHSI_CUNIT_LOG_INFO(("Parental Count %u \n",
                                                op_parental_rating->num_of_parental_ratings));

                            par_rating = &(op_parental_rating->par_rating[0]);
                            MHSI_CUNIT_LOG_INFO(("Parental Value=>%X",par_rating->parental_rating));
                            MHSI_CUNIT_LOG_INFO(("Country:%c%c%c ",
                                               par_rating->country_code[0],
                                               par_rating->country_code[1],
                                               par_rating->country_code[2]));
                            MHSI_CUNIT_LOG_INFO(("Adult Flag=>%u",par_rating->is_adult));
                        }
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

    if(0 != first_title[0])
    {
        strcpy(compare_title_info->prev_event_title,first_title);
    }

    (void)free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}

/*------------------------------------------------------------------------------
 * Test_mhsi_Search_AZ_MovePosition
 * Moves position of search based on @a move data.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_MovePosition(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        const TEST_MHSI_RELSEARCH_MOVE_DATA *move)
{
    MHSI_CUNIT_STATUS       cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_STATUS         mhsi_status;
    MHSI_API_RELATIVE_MOVE  rel_move;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_MovePosition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    rel_move.type = move->type;

    switch (rel_move.type)
    {
        case MHSI_API_RELATIVE_MOVE_TYPE_POSITION:
            rel_move.property.position = move->position;
            break;

        default:
            break;
    }

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, move->expected_status);
    TEST_SET_RETURN_STATUS(mhsi_status == move->expected_status);

    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}

/*------------------------------------------------------------------------------
 * Test_mhsi_Search_AZ_StartMHSI
 * While shcedule is being acquired, query for events and verify that partial results are give.
 *------------------------------------------------------------------------------
 */
static void Test_mhsi_Search_AZ_StartMHSI(void)
{

    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_StartMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(Test_mhsi_Search_AZ_OpenModuleByName);
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener, configure acquisition parameters and Do MHSI Satrt */
        mhsi_status = Test_MHSI_SchInfoListConfigAndStart(&f_mhsi_search_az_start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ConfigAcquisition_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }
    Test_mhsi_Search_AZ_WaitForResponse(&f_test_mhsi_search_az_sem,
                         TEST_MHSI_SEARCH_AZ_TIMEOUT);

    TEST_ASSERT_EQUAL(f_test_mhsi_search_az_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_mhsi_Search_AZ_PerformTests
 * Performs test based on supplied @a test_data array.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS Test_mhsi_Search_AZ_PerformTests(
                                    char *text_to_match,
                                    uint32_t filter_flags,
                                    const TEST_MHSI_RELSEARCH_DATA *test_data,
                                    uint32_t test_data_count,
                                    const TEST_AZ_MHSI_EVENT_INFO *compare_data,
                                    uint32_t compare_data_count)
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_STATUS                   tmp_cunit_status;
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_SEARCH_CRITERIA            search_criteria = {0};
    MHSI_API_SEARCH_RELATIVE            search_relative = {0};
    MHSI_API_SEARCH_RESULT              search_results = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER     params[5];
    uint32_t                            param_num = 0U;
    MHSI_API_SEARCH_HANDLE              search_handle;
    uint32_t                            data_count;
    const TEST_MHSI_RELSEARCH_DATA      *p_data;
    TEST_MHSI_EVENT_TITLE_INFO          compare_title_info = {NULL, false,{0}};
    SYSTEMSTRING_Handle                 system_string_text_to_match;
    SYSTEM_STATUS                       sys_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_PerformTests"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    MHSI_QC_LOG_INFO1(("original string: %s", text_to_match));

    sys_status = SYSTEMSTRING_Create((uint8_t*)text_to_match,
                                     (uint8_t)(strlen(text_to_match)),
                                     SYSTEMSTRING_ENCODING_DVB,
                                     SYSTEMLANG_TO_NUMBER('e','n','g'),
                                     true,
                                     &system_string_text_to_match);
    TEST_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    if (SYSTEMSTRING_STATUS_OK == sys_status)
    {
        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_CONTAINS;
        params[param_num].element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
        params[param_num].element.string_data.string_element.system_string = system_string_text_to_match;

        param_num++;

        if((filter_flags & TEST_MHSI_REL_AZ_ADULT_EQUALS)||
           (filter_flags & TEST_MHSI_REL_AZ_ADULT_NOT_EQUALS))
        {
            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO;
            if(filter_flags & TEST_MHSI_REL_AZ_ADULT_EQUALS)
            {
                params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
            }

            param_num++;
        }

        if((filter_flags & TEST_MHSI_REL_AZ_COUNTRY_MATCH)||
           (filter_flags & TEST_MHSI_REL_AZ_COUNTRY_NO_MATCH))
        {

            MHSI_API_PLAIN_STRING country_code = {(uint8_t *)"SWE", 3U};
            MHSI_API_STRING_DATA string_data ;

            string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;

            if(filter_flags & TEST_MHSI_REL_AZ_COUNTRY_NO_MATCH)
            {
                country_code.string = (uint8_t *)"ENG";
            }

            string_data.string_element.plain_string = country_code;


            params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE;
            params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO;
            params[param_num].element.string_data = string_data;

            param_num++;
        }

        tmp_cunit_status = Test_mhsi_Search_AZ_StartSearch(
                                                      &search_criteria,
                                                      &search_relative,
                                                      &params[0],
                                                      param_num,
                                                      &search_handle
                                                      );
        TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
        TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);

        if (tmp_cunit_status == MHSI_CUNIT_STATUS_OK)
        {
            for (data_count = 0U; data_count < test_data_count; data_count++)
            {
                p_data = &test_data[data_count];
                if (p_data->is_move == true)
                {
                    compare_title_info.is_backwards = (p_data->move.position.offset < 0);
                    /* This is a Move operation */
                    MHSI_CUNIT_LOG_INFO(("Performing operation [%d] - MOVE", data_count));
                    tmp_cunit_status = Test_mhsi_Search_AZ_MovePosition(search_handle,
                                                                   &p_data->move);
                    TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
                    TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);
                }
                else
                {
                    compare_title_info.text_to_match = text_to_match;
                    /* This is a Get Results operation */
                    MHSI_CUNIT_LOG_INFO(("Performing operation [%d] - GET", data_count));
                    tmp_cunit_status = Test_mhsi_Search_AZ_GetResults(
                                                        search_handle,
                                                        &search_relative,
                                                        &search_results,
                                                        p_data->get.get_count,
                                                        p_data->get.expected_count,
                                                        p_data->get.expected_status,
                                                        p_data->get.results_index,
                                                        compare_data,
                                                        compare_data_count,
                                                        (NULL == compare_data),
                                                        &compare_title_info);

                    TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
                    TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);
                }
            }

            params[0].param_type = 0U;
            params[0].operator = 0U;

            mhsi_status = MHSI_API_StopSearch(search_handle);
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
            TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

            (void)sleep(5U);
        }

        (void)SYSTEMSTRING_Destroy(system_string_text_to_match);
    }

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}


static void Test_mhsi_Search_AZ_StopMHSI(void)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("Test_mhsi_Search_AZ_StopMHSI");
    MHSI_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_SEARCH_AZ_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_search_az_start_params.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));
    MHSI_CUNIT_LOG_FN_EXIT(0);
}


static int Test_mhsi_Search_AZ_CheckMemLeak(void)
{
    uint32_t poolsize = 0U, poolfree = 0U;
    int ret = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_CheckMemLeak"));

    /*wait for a few seconds for the test to complete i.e. the callback to execute and the memory to be freed*/
    sleep(2U);

    poolsize = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolTotalSize);
    poolfree = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolFreeSize);
    MHSI_CUNIT_LOG_INFO(("MHSI MEMORY STATS : TOTAL = %d   FREE = %d",poolsize,poolfree));

    if((poolfree != f_test_mhsi_search_az_mem_free_size) && (f_test_mhsi_search_az_mem_free_size > poolfree))
    {
        MHSI_CUNIT_LOG_ERR(("MEMORY LEAK AFTER TEST ==>> before : %d , after : %d",
                            f_test_mhsi_search_az_mem_free_size,
                            poolfree));

        TEST_ASSERT_EQUAL(f_test_mhsi_search_az_mem_free_size,poolfree);
    }
    else
    {
        ret = 0;
    }

    f_test_mhsi_search_az_mem_free_size = poolfree;

    return ret;
}

static void Test_mhsi_Search_AZ_InitMemCheck(void)
{
    uint32_t poolsize = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_InitMemCheck"));
    MHSI_LOG_FN_ENTRY();

    poolsize = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolTotalSize);
    f_test_mhsi_search_az_mem_free_size = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolFreeSize);

    MHSI_CUNIT_LOG_INFO(("INIT MEM CHECK : MHSI MEMORY STATS : TOTAL = %d   FREE = %d",
                         poolsize,
                         f_test_mhsi_search_az_mem_free_size));
}


/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_InvalidString
*******************************************************************************/
/*!
* @brief  Run a search with invalid(one that does not exist in the DB) string
*         as the text to match.
*         Verify that the search handles it well and returns error.
*******************************************************************************/
#ifdef TEST_MHSI_SEARCH_AZ_INVALID_STRING
static void Test_mhsi_Search_AZ_InvalidString(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },
        /* Move from current */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(5U, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },
        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_InvalidString"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "ZXZXZXZXZX",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#ifdef MHSI_TEST_SEARCH_AZ_MISC
/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_MoveToStartAndEnd
*******************************************************************************/
/*!
* @brief  Move to start and end of results.
*         Verify that the search works fine and results are retreived.
*******************************************************************************/
static void Test_mhsi_Search_AZ_MoveToStartAndEnd(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 1U, MHSI_API_STATUS_OK, 0U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_MoveToStartAndEnd"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_BrowseForward
*******************************************************************************/
/*!
* @brief  Move to start and browse forward through the list.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_BrowseForward(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_BrowseForward"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_BrowseBackward
*******************************************************************************/
/*!
* @brief  Move to start and browse backward through the list.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_BrowseBackward(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the end */
        { true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, 0U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_BrowseBackward"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_AlternateFwdBckwd
*******************************************************************************/
/*!
* @brief  Move to start and browse backward and forwards alternately through the list.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_AlternateFwdBckwd(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the end */
        { true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, 0U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-10,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-10,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-10,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_AlternateFwdBckwd"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_ReachEndOfResults_Beginning
*******************************************************************************/
/*!
* @brief  Move to start, browse forwards and then backwards so as to reach
*         end of results in backward direction.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_ReachEndOfResults_Beginning(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* now we are at the beginning, Move back should fail */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_ReachEndOfResults_Beginning"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-111",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_ReachEndOfResults_End
*******************************************************************************/
/*!
* @brief  Move to end, browse backwards and then forwards so as to reach
*         end of results in forwards direction.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_ReachEndOfResults_End(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the end */
        { true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, 0U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move back and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, 0U) },

        /* now we are at the end, Move fwd should fail */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(5,MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, 0U) },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_ReachEndOfResults_End"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-111",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_MoveFromStartToEnd
*******************************************************************************/
/*!
* @brief  Move to start, browse forwards so as to reach end of results
*         in forwards direction.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_MoveFromStartToEnd(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        /* we've moved 100 results now, further move should fail */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(20,MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_MoveFromStartToEnd"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-111",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_MoveFromEndToStart
*******************************************************************************/
/*!
* @brief  Move to end, browse backwards so as to reach end of results
*         in backwards direction.
*         Verify that the search works fine and results are retreived in
*         correct order.
*******************************************************************************/
static void Test_mhsi_Search_AZ_MoveFromEndToStart(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Move fwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-20,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        /* we've moved 100 results now, further move should fail */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-20,MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_MoveFromEndToStart"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-111",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_ExpiredEvent
*******************************************************************************/
/*!
* @brief  Verify that an expired event is not returned in search results.
*******************************************************************************/
static void Test_mhsi_Search_AZ_ExpiredEvent(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move fwd and get results */
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(1, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_ExpiredEvent"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_SEARCH_AZ_SCHEDULE_END_TIME,
                                                                         &clock_cal))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
        TEST_ASSERT_EQUAL(0, 1);
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                       0))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
        TEST_ASSERT_EQUAL(0, 1);
    }

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-11105-Title",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_SEARCH_AZ_SCHEDULE_START_TIME,
                                                                         &clock_cal))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
        TEST_ASSERT_EQUAL(0, 1);
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                       0))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_SearchOnEmptyString
*******************************************************************************/
/*!
* @brief  Run a search with invalid(one that does not exist in the DB) string
*         as the text to match.
*         Verify that the search works fine.
*******************************************************************************/
#ifdef MHSI_TEST_SEARCH_AZ_SEARCH_ON_EMPTY_STRING
static void Test_mhsi_Search_AZ_SearchOnEmptyString(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 1U, MHSI_API_STATUS_OK, 0U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_SearchOnEmptyString"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZ_VerifyEventProps
*******************************************************************************/
/*!
* @brief  Browse through search results and verify that the expected events are
*         retreived and no events are missed. Verify event properties.
*******************************************************************************/
static void Test_mhsi_Search_AZ_VerifyEventProps(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move fwd and get results */
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5, 5U, MHSI_API_STATUS_OK, 0U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(4,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(6, 6U, MHSI_API_STATUS_OK, 4U) },

        /* Move to end and get last result */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(1U, 1U, MHSI_API_STATUS_OK, 10U) },

        /* Move bckwd and get results */
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-4,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(4U, 4U, MHSI_API_STATUS_OK, 17U) },
        {true, TEST_MHSI_MOVE_POS_CURR_DATA(-6,MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(6U, 6U, MHSI_API_STATUS_OK, 11U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZ_VerifyEventProps"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "Event-",
                                               0U,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               f_test_mhsi_event_info_verify,
                                               TEST_MHSI_SIZEOF_ARRAY(f_test_mhsi_event_info_verify));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#if 0
/*  long test whic htests all basic scenarios */
void Test_MHSI_BasicSearchOnText(void)
{
    MHSI_API_SEARCH_HANDLE search_handle;
    MHSI_API_STATUS mhsi_status;
    MHSI_API_SEARCH_CRITERIA search_criteria;
    MHSI_API_SEARCH_RELATIVE search_relative;
    MHSI_API_IN_PARAM_BAG_PARAMETER params[5];
    uint32_t param_num = 0U;
    char *search_string = "Event-";
    MHSI_API_RELATIVE_MOVE  rel_move;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria = {0};
    uint32_t                            memory_chunk_value;
    uint32_t                            get_count = 3U;
    MHSI_API_SEARCH_RESULT search_result;
    MHSI_API_OUTPUT_EVENT_EX            output_event = {0};

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_BasicSearchOnText");
    MHSI_LOG_FN_ENTRY();


    /* Create a search session */
    mhsi_status = MHSI_API_CreateSearchSession(Test_mhsi_Search_AZ_MHSISearchCallback,
                                               &search_handle);

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE;
    params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_NONE;
    params[param_num].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    params[param_num].element.string_data.string_element.plain_string.string_length = strlen(search_string) + 1U;
    params[param_num].element.string_data.string_element.plain_string.string = search_string;

    param_num++;


    search_relative.in_param_bag    = params;
    search_relative.num_of_params   = param_num;
    search_relative.order           = MHSI_API_EVENT_SORT_BY_AZ_ORDER;

    search_criteria.criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
    search_criteria.search_element.relative = &search_relative;


    MHSI_CUNIT_LOG_ERR(("/*********** start search ***********/"));
    mhsi_status = MHSI_API_StartSearch(&search_criteria,
                                       search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    Test_mhsi_Search_AZ_WaitForResponse(&f_test_mhsi_search_az_sem,
                         TEST_MHSI_SEARCH_AZ_TIMEOUT);

    while(1)
    {

    MHSI_CUNIT_LOG_ERR(("/*********** get results ***********/"));

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/********** jump by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = (int)get_count;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    if(mhsi_status != MHSI_API_STATUS_OK)
    {
        MHSI_CUNIT_LOG_ERR(("/*********** END OF NAVIGATION ***********/"));
        break;
    }
    }


    while(1)
    {

    MHSI_CUNIT_LOG_ERR(("/*********** get results ***********/"));

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/********** jump back by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = (int)get_count * -1;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    if(mhsi_status != MHSI_API_STATUS_OK)
    {
        MHSI_CUNIT_LOG_ERR(("/*********** END OF NAVIGATION ***********/"));
        break;
    }
    }

    MHSI_CUNIT_LOG_ERR(("/*********** move to start ***********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_BEGINNING;
    rel_move.property.position.offset = 0;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);
    MHSI_CUNIT_LOG_ERR(("/*********** get results ***********/"));

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);
    MHSI_CUNIT_LOG_ERR(("/*********** get results ***********/"));

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/*********** move to start ***********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_BEGINNING;
    rel_move.property.position.offset = 0;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);
    MHSI_CUNIT_LOG_ERR(("/*********** get results ***********/"));

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);


    MHSI_CUNIT_LOG_ERR(("/********** jump by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = (int)get_count;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

   MHSI_CUNIT_LOG_ERR(("/********** jump back by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = ((int)get_count) * (-1);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

   MHSI_CUNIT_LOG_ERR(("/********** jump back by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = ((int)get_count) * (-1);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_NOT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/************ move few results ************/"));
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = get_count;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/************ move few results ************/"));
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = get_count;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);


    MHSI_CUNIT_LOG_ERR(("/************ move to end ************/"));
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_END;
    rel_move.property.position.offset = 0;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** now get last results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);


   MHSI_CUNIT_LOG_ERR(("/********** jump back by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = ((int)get_count) * (-1);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/************ move few results ************/"));
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = get_count;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

   MHSI_CUNIT_LOG_ERR(("/********** jump back by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = ((int)get_count) * (-1);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

   MHSI_CUNIT_LOG_ERR(("/********** jump back by few results *********/"));

    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = ((int)get_count) * (-1);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** again get few results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/************ move to end ************/"));
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_END;
    rel_move.property.position.offset = 0;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);


    MHSI_CUNIT_LOG_ERR(("/********** now get last results **********/"));
    output_event.num_of_results = 0U;

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
    mhsi_status = MHSI_API_ComputeMemorySize(
                    get_criteria.criteria_element.by_relative.request_fields,
                    search_relative.in_param_bag,
                    search_relative.num_of_params,
                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    get_criteria.criteria_element.by_relative.memory_chunk   = malloc((size_t)(get_count * memory_chunk_value));
    get_criteria.criteria_element.by_relative.memory_size    = get_count * memory_chunk_value;

    search_result.result_type = MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT;
    search_result.result_element.relative_event_info = &output_event;


    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            &search_result);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    TEST_example_CheckInfo(&output_event);

    free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_ERR(("/************ move few results ************/"));
    rel_move.type = MHSI_API_RELATIVE_MOVE_TYPE_POSITION;
    rel_move.property.position.origin = MHSI_API_ORIGIN_CURRENT;
    rel_move.property.position.offset = get_count;

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_NOT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    sleep(5U);

    MHSI_CUNIT_LOG_ERR(("/************** stop search ************/"));

    mhsi_status = MHSI_API_StopSearch(search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

}
#endif

static int Suite_Search_AZ_Init(void)
/******************************************************************************/
{
    int retval = -1;
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_Search_AZ_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_search_az_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_SEARCH_AZ_SCHEDULE_START_TIME,
                                                                              &clock_cal))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                       0))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
    }
    else
    {
        retval = 0U;
    }

    MHSI_Test_BB_RemoveSvcBinxmlSupport((MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG),
                                                 (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

/******************************************************************************/
static int Suite_Search_AZ_Cleanup(void)
/******************************************************************************/
{
    (void)sem_destroy(&f_test_mhsi_search_az_sem);
    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    return 0;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_RelSearch_AZ
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_RelSearch_AZ(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {   { "Text Rel Search - MHSI Start",                        Test_mhsi_Search_AZ_StartMHSI},
        { "Text Rel Search - Add Svc lineup",                    Test_mhsi_Search_AZ_AddServiceLineup},
        { "Text Rel Search - Init Mem Check",                    Test_mhsi_Search_AZ_InitMemCheck},
#ifdef TEST_MHSI_SEARCH_AZ_INVALID_STRING
        { "Text Rel Search - Invalid text",                      Test_mhsi_Search_AZ_InvalidString},
#endif
#ifdef MHSI_TEST_SEARCH_AZ_SEARCH_ON_EMPTY_STRING
        { "Text Rel Search - Empty Text",                        Test_mhsi_Search_AZ_SearchOnEmptyString},
#endif
        { "Text Rel Search - Verify event props",                Test_mhsi_Search_AZ_VerifyEventProps},
#ifdef MHSI_TEST_SEARCH_AZ_MISC
        { "Text Rel Search - Move to start and end",             Test_mhsi_Search_AZ_MoveToStartAndEnd},
        { "Text Rel Search - Aternate Backward Fwd",             Test_mhsi_Search_AZ_AlternateFwdBckwd},
        { "Text Rel Search - Move Beyond start",                 Test_mhsi_Search_AZ_ReachEndOfResults_Beginning},
        { "Text Rel Search - Move Beyond end",                   Test_mhsi_Search_AZ_ReachEndOfResults_End},
        { "Text Rel Search - Browse Forward",                    Test_mhsi_Search_AZ_BrowseForward},
        { "Text Rel Search - Browse Backward",                   Test_mhsi_Search_AZ_BrowseBackward},
        { "Text Rel Search - Start to End",                      Test_mhsi_Search_AZ_MoveFromStartToEnd},
        { "Text Rel Search - End to Start",                      Test_mhsi_Search_AZ_MoveFromEndToStart},
        {"Text Rel Search - Expired event",                      Test_mhsi_Search_AZ_ExpiredEvent},
#endif
        { "Text Rel Search - MHSI Stop",                         Test_mhsi_Search_AZ_StopMHSI},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_RelSearch_AZ", Suite_Search_AZ_Init, Suite_Search_AZ_Cleanup, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_RelSearch_AZ"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


/*******************************************************************************
* Function Name: Test_mhsi_Search_AZAdult_InvalidParams
*******************************************************************************/
/*!
* @brief
*
*
*******************************************************************************/
static void Test_mhsi_Search_AZAdult_InvalidParams(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    MHSI_API_STATUS mhsi_status;
    MHSI_API_SEARCH_HANDLE search_handle;
    MHSI_API_IN_PARAM_BAG_PARAMETER     params[5];
    MHSI_API_SEARCH_CRITERIA search_criteria;
    MHSI_API_SEARCH_RELATIVE search_relative;

    MHSI_QC_DECLARE_FUNCTION("Test_mhsi_Search_AZAdult_InvalidParams");
    MHSI_LOG_FN_ENTRY();

    params[0].param_type    = MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE;
    params[0].operator      = MHSI_API_PARAMETER_OPERATOR_CONTAINS;
    params[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    params[0].element.string_data.string_element.plain_string.string_length = strlen("name") + 1U;
    params[0].element.string_data.string_element.plain_string.string = (uint8_t *)"name";

    params[1].param_type    = MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT;
    params[1].operator      = MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO;


    /* Create a search session */
    mhsi_status = MHSI_API_CreateSearchSession(Test_mhsi_Search_AZ_MHSISearchCallback,
                                               &search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    /* Setup the search criteria using the new relative search type. */
    search_relative.in_param_bag    = params;
    search_relative.num_of_params   = 2U;
    search_relative.order           = MHSI_API_EVENT_SORT_BY_AZ_ORDER;

    search_criteria.criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
    search_criteria.search_element.relative = &search_relative;

    /* Start a search.
     * Should fail since adult filter is set but country is not set. */
    mhsi_status = MHSI_API_StartSearch(&search_criteria,
                                       search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);


    /* set non supported operator */
    params[1].operator      = MHSI_API_PARAMETER_OPERATOR_NONE;

    /* Create a search session */
    mhsi_status = MHSI_API_CreateSearchSession(Test_mhsi_Search_AZ_MHSISearchCallback,
                                               &search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    /* Start a search.
     * Should fail since adult filter is set but operator is not supported. */
    mhsi_status = MHSI_API_StartSearch(&search_criteria,
                                       search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);


}


/*******************************************************************************
* Function Name: Test_mhsi_Search_AZAdult_NoAdultFilters
*******************************************************************************/
/*!
* @brief  Run a search with no adult filters.
*         Verify that the search works fine.
*******************************************************************************/
static void Test_mhsi_Search_AZAdult_NoAdultFilters(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 1U, MHSI_API_STATUS_OK, 10U) },

    };

    /* This is a union of the above two test's results. Contains both adult and non-adult events. */
    const TEST_AZ_MHSI_EVENT_INFO all_adult_events_info_verify[] =
    {
    /*                duration genre  svc_id     net_id ev_id                                                         */
    /*    start_time              sub_genre  ts_id          flags event_name                          */
        { 1359020398U, 18000U, 1U,   0xEU, 4U, 4U, 0U, 46U, 0x241E80U, "name 1359038397602", {0U, "SWE", false}},
        { 1359020398U, 18000U, 6U,   0xBU, 5U, 5U, 1U, 61U, 0x2C3E80U, "name 1359038397605", {0U, "SWE", false}},
        { 1359038398U, 18000U, 0xAU, 0x1U, 1U, 1U, 1U, 2U,  0xC1FA0U,  "name 1359056397581", {0U, "SWE", false}},
        { 1359038398U, 18000U, 0xDU, 0xCU, 2U, 2U, 0U, 17U, 0x2C1F00U, "name 1359056397597", {0U, "SWE", false}},
        { 1359056398U, 18000U, 9U,   0x9U, 3U, 3U, 1U, 33U, 0x2C1F20U, "name 1359074397601", {0U, "SWE", false}},
        { 1359056398U, 18000U, 8U,   0x8U, 4U, 4U, 0U, 48U, 0x440680U, "name 1359074397604", {0U, "SWE", false}},
        { 1359074398U, 18000U, 0xAU, 0x5U, 2U, 2U, 0U, 19U, 0x2C3F00U, "name 1359092397599", {0U, "SWE", true}},
        { 1359074398U, 18000U, 0xEU, 0xDU, 4U, 4U, 0U, 49U, 0x2C3680U, "name 1359092397605", {0U, "SWE", false}},
        { 1359092398U, 18000U, 0U,   0x7U, 1U, 1U, 1U, 5U,  0xC3F80U,  "name 1359110397584", {0U, "SWE", false}},
        { 1359092398U, 18000U, 0xCU, 0x4U, 2U, 2U, 0U, 20U, 0x4C2720U, "name 1359110397600", {0U, "SWE", false}},

        { 1359236398U, 18000U, 6U,   0x9U, 1U, 1U, 1U, 13U, 0x6C2F80U, "Ã¦Ã†Ã¤Ã„Ã¸Ã˜Ã¶Ã–Ã¥Ã…Ã© Normalised event name", {0U, "SWE", false}}
    };


    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZAdult_NoAdultFilters"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "name",
                                               (0U),
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               all_adult_events_info_verify,
                                               TEST_MHSI_SIZEOF_ARRAY(all_adult_events_info_verify));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZAdult_NonAdultCountryMatch
*******************************************************************************/
/*!
* @brief  Run a search with invalid(one that does not exist in the DB) string
*         as the text to match.
*         Verify that the search works fine.
*******************************************************************************/
static void Test_mhsi_Search_AZAdult_NonAdultCountryMatch(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 1U, MHSI_API_STATUS_OK, 10U) },

    };

    const TEST_AZ_MHSI_EVENT_INFO non_adult_events_info_verify[] =
    {
    /*                duration genre  svc_id     net_id ev_id                                                         */
    /*    start_time              sub_genre  ts_id          flags event_name                          */
        { 1359020398U, 18000U, 1U,   0xEU, 4U, 4U, 0U, 46U, 0x241E80U, "name 1359038397602", {0U, "SWE", false}},
        { 1359020398U, 18000U, 6U,   0xBU, 5U, 5U, 1U, 61U, 0x2C3E80U, "name 1359038397605", {0U, "SWE", false}},
        { 1359038398U, 18000U, 0xAU, 0x1U, 1U, 1U, 1U, 2U,  0xC1FA0U,  "name 1359056397581", {0U, "SWE", false}},
        { 1359038398U, 18000U, 0xDU, 0xCU, 2U, 2U, 0U, 17U, 0x2C1F00U, "name 1359056397597", {0U, "SWE", false}},
        { 1359056398U, 18000U, 9U,   0x9U, 3U, 3U, 1U, 33U, 0x2C1F20U, "name 1359074397601", {0U, "SWE", false}},
        { 1359056398U, 18000U, 8U,   0x8U, 4U, 4U, 0U, 48U, 0x440680U, "name 1359074397604", {0U, "SWE", false}},
        { 1359074398U, 18000U, 0xEU, 0xDU, 4U, 4U, 0U, 49U, 0x2C3680U, "name 1359092397605", {0U, "SWE", false}},
        { 1359092398U, 18000U, 0U,   0x7U, 1U, 1U, 1U, 5U,  0xC3F80U,  "name 1359110397584", {0U, "SWE", false}},
        { 1359092398U, 18000U, 0xCU, 0x4U, 2U, 2U, 0U, 20U, 0x4C2720U, "name 1359110397600", {0U, "SWE", false}},
        { 1359092398U, 18000U, 3U,   0x5U, 3U, 3U, 1U, 35U, 0x41F00U,  "name 1359110397603", {0U, "SWE", false}},

        { 1359236398U, 18000U, 6U,   0x9U, 1U, 1U, 1U, 13U, 0x6c2f80U, "Ã¦Ã†Ã¤Ã„Ã¸Ã˜Ã¶Ã–Ã¥Ã…Ã© Normalised event name", {0U, "SWE", false}}
    };


    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZAdult_NonAdultCountryMatch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "name",
                                               TEST_MHSI_REL_AZ_ADULT_NOT_EQUALS| TEST_MHSI_REL_AZ_COUNTRY_MATCH,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               non_adult_events_info_verify,
                                               TEST_MHSI_SIZEOF_ARRAY(non_adult_events_info_verify));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZAdult_AdultCountryMatch
*******************************************************************************/
/*!
* @brief  Run a search with invalid(one that does not exist in the DB) string
*         as the text to match.
*         Verify that the search works fine.
*******************************************************************************/
static void Test_mhsi_Search_AZAdult_AdultCountryMatch(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(3U, 3U, MHSI_API_STATUS_OK, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 1U, MHSI_API_STATUS_OK, 3U) },

    };

    const TEST_AZ_MHSI_EVENT_INFO non_adult_events_info_verify[] =
    {
    /*                duration genre  svc_id     net_id ev_id                                                         */
    /*    start_time              sub_genre  ts_id          flags event_name                          */
        { 1359074398U, 18000U, 0xAU, 0x5U, 2U, 2U, 0U, 19U, 0x2C3F00U, "name 1359092397599", {0U, "SWE", true}},
        { 1359182398U, 18000U, 0xCU, 0x0U, 3U, 3U, 1U, 40U, 0x4C2F00U, "name 1359200397608", {0U, "SWE", true}},
        { 1359182398U, 18000U, 0x3U, 0x2U, 5U, 5U, 1U, 70U, 0x6C0680U, "name 1359200397614", {0U, "SWE", true}},


        { 1359200398U, 18000U, 0x6U, 0xCU, 1U, 1U, 1U, 11U, 0x40780U, "Ã¦Ã†Ã¤Ã„Ã¸Ã˜Ã¶Ã–Ã¥Ã…Ã© Normalised event name", {0U, "SWE", true}},
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZAdult_AdultCountryMatch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "name",
                                               TEST_MHSI_REL_AZ_ADULT_EQUALS| TEST_MHSI_REL_AZ_COUNTRY_MATCH,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               non_adult_events_info_verify,
                                               TEST_MHSI_SIZEOF_ARRAY(non_adult_events_info_verify));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_Search_AZAdult_NonAdultCountryNoMatch(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 1U, MHSI_API_STATUS_OK, 10U) },

    };

    /* This is a union of the above two test's results. Contains both adult and non-adult events. */
    const TEST_AZ_MHSI_EVENT_INFO non_adult_events_info_verify[] =
    {
    /*                duration genre  svc_id     net_id ev_id                                                         */
    /*    start_time              sub_genre  ts_id          flags event_name                          */
        { 1359020398U, 18000U, 1U,   0xEU, 4U, 4U, 0U, 46U, 0x241E80U, "name 1359038397602", {0U, "SWE", false}},
        { 1359020398U, 18000U, 6U,   0xBU, 5U, 5U, 1U, 61U, 0x2C3E80U, "name 1359038397605", {0U, "SWE", false}},
        { 1359038398U, 18000U, 0xAU, 0x1U, 1U, 1U, 1U, 2U,  0xC1FA0U,  "name 1359056397581", {0U, "SWE", false}},
        { 1359038398U, 18000U, 0xDU, 0xCU, 2U, 2U, 0U, 17U, 0x2C1F00U, "name 1359056397597", {0U, "SWE", false}},
        { 1359056398U, 18000U, 9U,   0x9U, 3U, 3U, 1U, 33U, 0x2C1F20U, "name 1359074397601", {0U, "SWE", false}},
        { 1359056398U, 18000U, 8U,   0x8U, 4U, 4U, 0U, 48U, 0x440680U, "name 1359074397604", {0U, "SWE", false}},
        { 1359074398U, 18000U, 0xAU, 0x5U, 2U, 2U, 0U, 19U, 0x2C3F00U, "name 1359092397599", {0U, "SWE", true}},
        { 1359074398U, 18000U, 0xEU, 0xDU, 4U, 4U, 0U, 49U, 0x2C3680U, "name 1359092397605", {0U, "SWE", false}},
        { 1359092398U, 18000U, 0U,   0x7U, 1U, 1U, 1U, 5U,  0xC3F80U,  "name 1359110397584", {0U, "SWE", false}},
        { 1359092398U, 18000U, 0xCU, 0x4U, 2U, 2U, 0U, 20U, 0x4C2720U, "name 1359110397600", {0U, "SWE", false}},

        { 1359236398U, 18000U, 6U,   0x9U, 1U, 1U, 1U, 13U, 0x6C2F80U, "Ã¦Ã†Ã¤Ã„Ã¸Ã˜Ã¶Ã–Ã¥Ã…Ã© Normalised event name", {0U, "SWE", false}}
    };


    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZAdult_NonAdultCountryNoMatch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "name",
                                               (TEST_MHSI_REL_AZ_ADULT_NOT_EQUALS|TEST_MHSI_REL_AZ_COUNTRY_NO_MATCH),
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               non_adult_events_info_verify,
                                               TEST_MHSI_SIZEOF_ARRAY(non_adult_events_info_verify));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*******************************************************************************
* Function Name: Test_mhsi_Search_AZAdult_AdultCountryNoMatch
*******************************************************************************/
/*!
* @brief  Run a search with invalid(one that does not exist in the DB) string
*         as the text to match.
*         Verify that the search works fine.
*******************************************************************************/
static void Test_mhsi_Search_AZAdult_AdultCountryNoMatch(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },

        /* Move to the end */
        {true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },

    };

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Search_AZAdult_AdultCountryNoMatch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = Test_mhsi_Search_AZ_PerformTests(
                                               "name",
                                               TEST_MHSI_REL_AZ_ADULT_EQUALS| TEST_MHSI_REL_AZ_COUNTRY_NO_MATCH,
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    if(0 != Test_mhsi_Search_AZ_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_AZAdult_Start(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_AZAdult_Start"));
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
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_AZAdult_Stop( void )
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_AZAdult_Stop"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StopAcquisition())
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StopAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

int Test_AZAdult_SuiteInit(void)
{
    int ret;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_AZAdult_SuiteInit"));

    ret = TEST_MHSI_BB_Init();

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

int Test_AZAdult_SuiteTerm(void)
{
    int ret;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_AZAdult_SuiteTerm"));

    ret = TEST_MHSI_BB_Term();

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_RelSearch_AZ
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_RelSearch_AZAdult(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {   { "Text Adult Rel Search - MHSI Start",                        Test_AZAdult_Start},
        { "Text Adult Rel Search - Add Svc lineup",                    Test_mhsi_Search_AZAdult_AddServiceLineup},
        { "Text Adult Rel Search - Init Mem Check",                    Test_mhsi_Search_AZ_InitMemCheck},

        { "Text Adult Rel Search - Invalid Params",                    Test_mhsi_Search_AZAdult_InvalidParams},
        { "Text Adult Rel Search - No Adult filters",                  Test_mhsi_Search_AZAdult_NoAdultFilters},
        { "Text Adult Rel Search - Non Adult Country Match",           Test_mhsi_Search_AZAdult_NonAdultCountryMatch},
        { "Text Adult Rel Search - Non Adult Country No Match",        Test_mhsi_Search_AZAdult_NonAdultCountryNoMatch},
        { "Text Adult Rel Search - Adult Country Match",               Test_mhsi_Search_AZAdult_AdultCountryMatch},
        { "Text Adult Rel Search - Adult Country No Match",            Test_mhsi_Search_AZAdult_AdultCountryNoMatch},
        { "Text Adult Rel Search - MHSI Stop",                         Test_AZAdult_Stop},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_RelSearch_AZAdult", Test_AZAdult_SuiteInit, Test_AZAdult_SuiteTerm, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_RelSearch_AZAdult"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

