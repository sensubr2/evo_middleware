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
#include "systemstring.h"

#include "apimhsi.h"
#include "dbengine_api.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"

#include "mhsi_test_internal.h"

/* C-Unit */
#include "Automated.h"



#define TEST_MHSI_SEARCH_DVB_GENRE                  (2U)
            /**< Genre filter used in all searches */
#define TEST_MHSI_SEARCH_DVB_SUB_GENRE              (13U)
            /**< Sub-genre filter used in some searches */
#define TEST_MHSI_BOUNDARY_INDEX                    (21U)
            /**< Index into f_test_mhsi_event_info where overlapping events start */
#define TEST_MHSI_MOVE_TO_INDEX_SEG_0               (8U)
            /**< Index into f_test_mhsi_event_info identifying event used for segment 0 move tests */
#define TEST_MHSI_MOVE_TO_INDEX_SEG_1               (50U)
            /**< Index into f_test_mhsi_event_info identifying event used for segment 1 move tests */
#define TEST_MHSI_START_SEARCH_TIMEOUT              (2U)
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
typedef struct TEST_MHSI_EVENT_INFO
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
} TEST_MHSI_EVENT_INFO;

/*
    To create this table follow these steps:

    1) Open the MHSI Service DB

    2) Perform the following query:

        SELECT
            service_id,
            ts_id,
            network_id
        FROM
            Service;

    3) Copy the results to the clipboard
       (in SQLiteSpy, this is done by Edit->Select All, Edit->Copy).

    4) Paste the contents into a text editor cable of regular expression Search
       and Replace (e.g. TextPad).

    5) Perfrom the following RegEx Search and Replace:

SEARCH:
^\([[:digit:]]*\)\t\([[:digit:]]*\)\t\([[:digit:]]*\)$
REPLACE:
{ \1U, \2U, \3U },

    7) Copy and Paste the results into the structure initialisation, removing
       the comma on the final line.
*/

/** Array holding service information from the MHSI Service DB */
static TEST_MHSI_SVC_INFO f_test_mhsi_svc_info[] =
{
    { 1U, 20U, 12345U },
    { 2U, 20U, 12345U },
    { 3U, 20U, 12345U },
    { 4U, 20U, 12345U },
    { 5U, 20U, 12345U },
    { 6U, 20U, 12345U },
    { 7U, 20U, 12345U },
    { 8U, 20U, 12345U },
    { 9U, 20U, 12345U },
    { 10U, 20U, 12345U },
    { 11U, 20U, 12345U },
    { 12U, 20U, 12345U },
    { 13U, 20U, 12345U },
    { 14U, 20U, 12345U },
    { 15U, 20U, 12345U },
    { 16U, 20U, 12345U },
    { 17U, 20U, 12345U },
    { 18U, 20U, 12345U },
    { 19U, 20U, 12345U },
    { 20U, 20U, 12345U }
};

/*
    To create this table follow these steps:

    1) Open the Event segment 0 DB
    2) Attach in_services.db and the MHSI Service DB:

        ATTACH "in_service.db" AS IntSvcs;
        ATTACH "services.db-v00000.db" AS Svc;

    3) Perform the following query, replacing :SEG_START_TIME with the segment
       start time (see directory.db) and :GENRE with the value of
       #TEST_MHSI_SEARCH_DVB_GENRE:

        SELECT
            ((e_handle & 524287) + :SEG_START_TIME - duration) AS start_time,
            duration,
            lcn,
            (genre_rating & 61440) >> 12 AS genre,
            (genre_rating & 3840) >> 8 AS sub_genre,
            service_id,
            ts_id,
            network_id,
            event_id,
            flags,
            event_ref,
            content_ref
        FROM
            Event E,
            ServiceList SL,
            Service S,
            Content C
        WHERE
            ((e_handle >> 19) = S.s_handle) AND
            ((e_handle >> 19) = SL.s_handle) AND
            (E.c_handle = C.c_handle) AND
            (genre = :GENRE)
        ORDER BY
            start_time,
            lcn;

    4) Perform steps 1 to 3 for the Event segment 1 DB in another instance of
       your SQLite application.

    5) Ensure there are some overlapping events. Try with a different genre if
       there aren't.

    For each set of results:

    6) Copy the results to the clipboard
       (in SQLiteSpy, this is done by Edit->Select All, Edit->Copy).

    7) Paste the contents into a text editor cable of regular expression Search
       and Replace (e.g. TextPad).

    8) Perfrom the following two RegEx Search and Replaces:

SEARCH:
^\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t\([^\t]*\)\t
REPLACE:
{ \1U, \2U, \3U, \4U, \5U, \6U, \7U, \8U, \9U, \t


SEARCH:
\t\([^\t]*\)\t\([^\t]*\)\t\(.*\)$
REPLACE:
\1U, "\2", "\3" },

    9) Copy and Paste the results into the structure initialisation, removing
       the comma on the final line.

    10) Set TEST_MHSI_BOUNDARY_INDEX to the index of the first event in
        f_test_mhsi_event_info that appears in both segments.

    11) Chose an event in segment 0 and 1 used to test "move to" functionality.
        Adjust TEST_MHSI_MOVE_TO_INDEX_SEG_0 and TEST_MHSI_MOVE_TO_INDEX_SEG_1
        values accordingly.

    12) Remove duplicate event from f_test_mhsi_event_info.

*/

/** Array holding event result information from event segments 0 and 1 */
static const TEST_MHSI_EVENT_INFO f_test_mhsi_event_info[] =
{
/*                 duration     genre    svc_id    net_id ev_id                                                         */
/*    start_time          lcn       sub_genre ts_id            flags    event_ref       content_ref                          */
    { 1299585600U, 2940U, 107U, 2U, 15U, 8U, 20U, 12345U, 0U, 347296U, "2099585600", "/102-0-00000011#imi:2099585600" },
    { 1299586800U, 3540U, 103U, 2U, 9U, 4U, 20U, 12345U, 1U, 270496U, "1699586800", "/102-0-00000011#imi:1699586800" },
    { 1299588300U, 3240U, 114U, 2U, 11U, 15U, 20U, 12345U, 2U, 330880U, "2799588300", "/102-0-00000011#imi:2799588300" },
    { 1299590400U, 1440U, 103U, 2U, 5U, 4U, 20U, 12345U, 2U, 354432U, "1699590400", "/102-0-00000011#imi:1699590400" },
    { 1299590700U, 1740U, 101U, 2U, 0U, 2U, 20U, 12345U, 3U, 288896U, "1499590700", "/102-0-00000011#imi:1499590700" },
    { 1299591300U, 2340U, 115U, 2U, 9U, 16U, 20U, 12345U, 2U, 281728U, "2899591300", "/102-0-00000011#imi:2899591300" },
    { 1299591600U, 5340U, 110U, 2U, 13U, 11U, 20U, 12345U, 3U, 273536U, "2399591600", "/102-0-00000011#imi:2399591600" },
    { 1299592200U, 2940U, 102U, 2U, 14U, 3U, 20U, 12345U, 3U, 273536U, "1599592200", "/102-0-00000011#imi:1599592200" },
    { 1299597600U, 2340U, 119U, 2U, 12U, 20U, 20U, 12345U, 4U, 336032U, "3299597600", "/102-0-00000011#imi:3299597600" },
    /* "Move to" event [8] - Set TEST_MHSI_MOVE_TO_INDEX_SEG_0 accordingly */
    { 1299598200U, 2640U, 107U, 2U, 15U, 8U, 20U, 12345U, 5U, 275584U, "2099598200", "/102-0-00000011#imi:2099598200" },
    { 1299600000U, 1140U, 119U, 2U, 6U, 20U, 20U, 12345U, 5U, 265344U, "3299600000", "/102-0-00000011#imi:3299600000" },
    { 1299600900U, 2640U, 104U, 2U, 15U, 5U, 20U, 12345U, 6U, 263296U, "1799600900", "/102-0-00000011#imi:1799600900" },
    { 1299602400U, 5340U, 113U, 2U, 6U, 14U, 20U, 12345U, 7U, 273536U, "2699602400", "/102-0-00000011#imi:2699602400" },
    { 1299603900U, 2640U, 110U, 2U, 9U, 11U, 20U, 12345U, 6U, 329856U, "2399603900", "/102-0-00000011#imi:2399603900" },
    { 1299604800U, 2340U, 101U, 2U, 2U, 2U, 20U, 12345U, 8U, 270496U, "1499604800", "/102-0-00000011#imi:1499604800" },
    { 1299606600U, 1740U, 104U, 2U, 5U, 5U, 20U, 12345U, 8U, 279584U, "1799606600", "/102-0-00000011#imi:1799606600" },
    { 1299613500U, 3240U, 117U, 2U, 11U, 18U, 20U, 12345U, 11U, 266368U, "3099613500", "/102-0-00000011#imi:3099613500" },
    { 1299618300U, 2640U, 108U, 2U, 3U, 9U, 20U, 12345U, 13U, 277632U, "2199618300", "/102-0-00000011#imi:2199618300" },
    { 1299620100U, 2940U, 102U, 2U, 15U, 3U, 20U, 12345U, 14U, 276640U, "1599620100", "/102-0-00000011#imi:1599620100" },
    { 1299621900U, 2040U, 117U, 2U, 2U, 18U, 20U, 12345U, 15U, 289920U, "3099621900", "/102-0-00000011#imi:3099621900" },
    { 1299624300U, 1740U, 107U, 2U, 13U, 8U, 20U, 12345U, 15U, 294016U, "2099624300", "/102-0-00000011#imi:2099624300" },

    /* Overlapping boundary [21] - Set TEST_MHSI_BOUNDARY_INDEX accordingly */
    { 1299627900U, 1740U, 114U, 2U, 7U, 15U, 20U, 12345U, 17U, 272512U, "2799627900", "/102-0-00000011#imi:2799627900" },
    { 1299628500U, 5340U, 100U, 2U, 13U, 1U, 20U, 12345U, 17U, 262272U, "1399628500", "/102-0-00000011#imi:1399628500" },
    { 1299628500U, 2640U, 118U, 2U, 0U, 19U, 20U, 12345U, 18U, 273536U, "3199628500", "/102-0-00000011#imi:3199628500" },
    /* Overlapping boundary */

    { 1299629400U, 3540U, 117U, 2U, 3U, 18U, 20U, 12345U, 17U, 262272U, "3099629400", "/102-0-00000011#imi:3099629400" },
    { 1299630900U, 3240U, 106U, 2U, 3U, 7U, 20U, 12345U, 18U, 270464U, "1999630900", "/102-0-00000011#imi:1999630900" },
    { 1299630900U, 3240U, 109U, 2U, 13U, 10U, 20U, 12345U, 17U, 333984U, "2299630900", "/102-0-00000011#imi:2299630900" },
    { 1299631500U, 3240U, 102U, 2U, 15U, 3U, 20U, 12345U, 18U, 286848U, "1599631500", "/102-0-00000011#imi:1599631500" },
    { 1299632700U, 2040U, 111U, 2U, 10U, 12U, 20U, 12345U, 17U, 273536U, "2499632700", "/102-0-00000011#imi:2499632700" },
    { 1299634200U, 1440U, 106U, 2U, 7U, 7U, 20U, 12345U, 19U, 267392U, "1999634200", "/102-0-00000011#imi:1999634200" },
    { 1299639600U, 1740U, 110U, 2U, 0U, 11U, 20U, 12345U, 21U, 347264U, "2399639600", "/102-0-00000011#imi:2399639600" },
    { 1299640200U, 1140U, 118U, 2U, 5U, 19U, 20U, 12345U, 21U, 286720U, "3199640200", "/102-0-00000011#imi:3199640200" },
    { 1299646200U, 2340U, 117U, 2U, 1U, 18U, 20U, 12345U, 24U, 285856U, "3099646200", "/102-0-00000011#imi:3099646200" },
    { 1299650400U, 2940U, 105U, 2U, 14U, 6U, 20U, 12345U, 24U, 275616U, "1899650400", "/102-0-00000011#imi:1899650400" },
    { 1299651300U, 2040U, 112U, 2U, 0U, 13U, 20U, 12345U, 25U, 264320U, "2599651300", "/102-0-00000011#imi:2599651300" },
    { 1299655800U, 840U, 113U, 2U, 2U, 14U, 20U, 12345U, 27U, 269440U, "2699655800", "/102-0-00000011#imi:2699655800" },
    { 1299656700U, 1440U, 113U, 2U, 5U, 14U, 20U, 12345U, 28U, 290976U, "2699656700", "/102-0-00000011#imi:2699656700" },
    { 1299657600U, 1140U, 106U, 2U, 13U, 7U, 20U, 12345U, 28U, 285824U, "1999657600", "/102-0-00000011#imi:1999657600" },
    { 1299666000U, 840U, 105U, 2U, 11U, 6U, 20U, 12345U, 31U, 330752U, "1899666000", "/102-0-00000011#imi:1899666000" },
    { 1299666300U, 1140U, 110U, 2U, 8U, 11U, 20U, 12345U, 31U, 276480U, "2399666300", "/102-0-00000011#imi:2399666300" },
    { 1299668400U, 840U, 109U, 2U, 4U, 10U, 20U, 12345U, 32U, 354464U, "2299668400", "/102-0-00000011#imi:2299668400" },
    { 1299672300U, 2940U, 110U, 2U, 2U, 11U, 20U, 12345U, 35U, 359584U, "2399672300", "/102-0-00000011#imi:2399672300" },
    { 1299675900U, 3240U, 112U, 2U, 3U, 13U, 20U, 12345U, 35U, 270464U, "2599675900", "/102-0-00000011#imi:2599675900" },
    { 1299677400U, 2940U, 115U, 2U, 14U, 16U, 20U, 12345U, 36U, 269440U, "2899677400", "/102-0-00000011#imi:2899677400" },
    { 1299677700U, 3540U, 119U, 2U, 13U, 20U, 20U, 12345U, 36U, 286848U, "3299677700", "/102-0-00000011#imi:3299677700" },
    { 1299678300U, 2940U, 105U, 2U, 10U, 6U, 20U, 12345U, 35U, 267424U, "1899678300", "/102-0-00000011#imi:1899678300" },
    { 1299680400U, 2640U, 115U, 2U, 2U, 16U, 20U, 12345U, 37U, 291968U, "2899680400", "/102-0-00000011#imi:2899680400" },
    { 1299685500U, 1140U, 106U, 2U, 9U, 7U, 20U, 12345U, 39U, 284800U, "1999685500", "/102-0-00000011#imi:1999685500" },
    { 1299685500U, 5340U, 114U, 2U, 9U, 15U, 20U, 12345U, 40U, 282784U, "2799685500", "/102-0-00000011#imi:2799685500" },
    { 1299688800U, 2940U, 117U, 2U, 10U, 18U, 20U, 12345U, 40U, 265248U, "3099688800", "/102-0-00000011#imi:3099688800" },
        /* "Move to" event [50] - Set TEST_MHSI_MOVE_TO_INDEX_SEG_1 accordingly */
    { 1299690600U, 1740U, 112U, 2U, 6U, 13U, 20U, 12345U, 40U, 274592U, "2599690600", "/102-0-00000011#imi:2599690600" },
    { 1299691800U, 1740U, 115U, 2U, 4U, 16U, 20U, 12345U, 40U, 289952U, "2899691800", "/102-0-00000011#imi:2899691800" },
    { 1299692100U, 3540U, 107U, 2U, 10U, 8U, 20U, 12345U, 42U, 265376U, "2099692100", "/102-0-00000011#imi:2099692100" },
    { 1299692400U, 840U, 112U, 2U, 2U, 13U, 20U, 12345U, 41U, 281728U, "2599692400", "/102-0-00000011#imi:2599692400" },
    { 1299697200U, 3240U, 113U, 2U, 3U, 14U, 20U, 12345U, 44U, 342144U, "2699697200", "/102-0-00000011#imi:2699697200" },
    { 1299698100U, 1440U, 101U, 2U, 4U, 2U, 20U, 12345U, 45U, 282752U, "1499698100", "/102-0-00000011#imi:1499698100" },
    { 1299700800U, 2640U, 109U, 2U, 15U, 10U, 20U, 12345U, 45U, 332928U, "2299700800", "/102-0-00000011#imi:2299700800" },
    { 1299704700U, 2040U, 108U, 2U, 9U, 9U, 20U, 12345U, 47U, 273536U, "2199704700", "/102-0-00000011#imi:2199704700" },
    { 1299708000U, 2640U, 111U, 2U, 11U, 12U, 20U, 12345U, 47U, 336000U, "2499708000", "/102-0-00000011#imi:2499708000" },
    { 1299709800U, 2640U, 107U, 2U, 7U, 8U, 20U, 12345U, 49U, 288896U, "2099709800", "/102-0-00000011#imi:2099709800" },
    { 1299710100U, 2040U, 109U, 2U, 13U, 10U, 20U, 12345U, 48U, 271520U, "2299710100", "/102-0-00000011#imi:2299710100" },
    { 1299711600U, 840U, 113U, 2U, 12U, 14U, 20U, 12345U, 49U, 280704U, "2699711600", "/102-0-00000011#imi:2699711600" },
    { 1299715200U, 2940U, 104U, 2U, 14U, 5U, 20U, 12345U, 51U, 269440U, "1799715200", "/102-0-00000011#imi:1799715200" },
    { 1299718500U, 1740U, 112U, 2U, 3U, 13U, 20U, 12345U, 51U, 267392U, "2599718500", "/102-0-00000011#imi:2599718500" },
    { 1299720600U, 1740U, 117U, 2U, 12U, 18U, 20U, 12345U, 53U, 264320U, "3099720600", "/102-0-00000011#imi:3099720600" },
    { 1299721200U, 2940U, 109U, 2U, 12U, 10U, 20U, 12345U, 53U, 355456U, "2299721200", "/102-0-00000011#imi:2299721200" },
    { 1299723600U, 1440U, 111U, 2U, 5U, 12U, 20U, 12345U, 54U, 263168U, "2499723600", "/102-0-00000011#imi:2499723600" },
    { 1299726000U, 1440U, 101U, 2U, 2U, 2U, 20U, 12345U, 56U, 346272U, "1499726000", "/102-0-00000011#imi:1499726000" },
    { 1299735600U, 2640U, 116U, 2U, 3U, 17U, 20U, 12345U, 61U, 284832U, "2999735600", "/102-0-00000011#imi:2999735600" },
    { 1299738600U, 5340U, 103U, 2U, 12U, 4U, 20U, 12345U, 61U, 329888U, "1699738600", "/102-0-00000011#imi:1699738600" },
    { 1299739500U, 5340U, 112U, 2U, 11U, 13U, 20U, 12345U, 60U, 262176U, "2599739500", "/102-0-00000011#imi:2599739500" },
    { 1299741000U, 3540U, 117U, 2U, 1U, 18U, 20U, 12345U, 61U, 340096U, "3099741000", "/102-0-00000011#imi:3099741000" },
    { 1299742200U, 1140U, 108U, 2U, 8U, 9U, 20U, 12345U, 62U, 291840U, "2199742200", "/102-0-00000011#imi:2199742200" },
    { 1299743400U, 2640U, 110U, 2U, 14U, 11U, 20U, 12345U, 61U, 286720U, "2399743400", "/102-0-00000011#imi:2399743400" },
    { 1299747300U, 1740U, 113U, 2U, 10U, 14U, 20U, 12345U, 63U, 331904U, "2699747300", "/102-0-00000011#imi:2699747300" },
    { 1299747900U, 840U, 119U, 2U, 7U, 20U, 20U, 12345U, 63U, 265344U, "3299747900", "/102-0-00000011#imi:3299747900" },
    { 1299753000U, 840U, 110U, 2U, 2U, 11U, 20U, 12345U, 66U, 265344U, "2399753000", "/102-0-00000011#imi:2399753000" },
    { 1299753000U, 2040U, 116U, 2U, 7U, 17U, 20U, 12345U, 66U, 262272U, "2999753000", "/102-0-00000011#imi:2999753000" },
    { 1299754200U, 3540U, 103U, 2U, 7U, 4U, 20U, 12345U, 67U, 279680U, "1699754200", "/102-0-00000011#imi:1699754200" },
    { 1299754800U, 2940U, 108U, 2U, 11U, 9U, 20U, 12345U, 67U, 266368U, "2199754800", "/102-0-00000011#imi:2199754800" },
    { 1299757800U, 1440U, 103U, 2U, 13U, 4U, 20U, 12345U, 68U, 276608U, "1699757800", "/102-0-00000011#imi:1699757800" },
    { 1299758700U, 2940U, 113U, 2U, 0U, 14U, 20U, 12345U, 68U, 277664U, "2699758700", "/102-0-00000011#imi:2699758700" },
    { 1299759000U, 2040U, 114U, 2U, 9U, 15U, 20U, 12345U, 69U, 273536U, "2799759000", "/102-0-00000011#imi:2799759000" },
    { 1299762000U, 5340U, 101U, 2U, 15U, 2U, 20U, 12345U, 71U, 285824U, "1499762000", "/102-0-00000011#imi:1499762000" },
    { 1299762300U, 2340U, 118U, 2U, 9U, 19U, 20U, 12345U, 71U, 350336U, "3199762300", "/102-0-00000011#imi:3199762300" },
    { 1299765900U, 2340U, 106U, 2U, 14U, 7U, 20U, 12345U, 70U, 275584U, "1999765900", "/102-0-00000011#imi:1999765900" },
    { 1299766500U, 5340U, 103U, 2U, 14U, 4U, 20U, 12345U, 72U, 294048U, "1699766500", "/102-0-00000011#imi:1699766500" },
    { 1299767400U, 1140U, 119U, 2U, 7U, 20U, 20U, 12345U, 71U, 277664U, "3299767400", "/102-0-00000011#imi:3299767400" },
    { 1299775200U, 3540U, 102U, 2U, 1U, 3U, 20U, 12345U, 75U, 330880U, "1599775200", "/102-0-00000011#imi:1599775200" },
    { 1299775200U, 1740U, 109U, 2U, 4U, 10U, 20U, 12345U, 74U, 343168U, "2299775200", "/102-0-00000011#imi:2299775200" },
    { 1299775500U, 840U, 117U, 2U, 1U, 18U, 20U, 12345U, 74U, 286848U, "3099775500", "/102-0-00000011#imi:3099775500" },
    { 1299777300U, 1440U, 115U, 2U, 13U, 16U, 20U, 12345U, 74U, 274560U, "2899777300", "/102-0-00000011#imi:2899777300" },
    { 1299778200U, 2640U, 119U, 2U, 3U, 20U, 20U, 12345U, 76U, 292992U, "3299778200", "/102-0-00000011#imi:3299778200" },
    { 1299779700U, 1140U, 112U, 2U, 4U, 13U, 20U, 12345U, 76U, 273536U, "2599779700", "/102-0-00000011#imi:2599779700" },
    { 1299779700U, 1140U, 118U, 2U, 14U, 19U, 20U, 12345U, 76U, 287872U, "3199779700", "/102-0-00000011#imi:3199779700" },
    { 1299780900U, 1740U, 111U, 2U, 3U, 12U, 20U, 12345U, 77U, 352384U, "2499780900", "/102-0-00000011#imi:2499780900" },
    { 1299783300U, 3240U, 104U, 2U, 5U, 5U, 20U, 12345U, 78U, 346272U, "1799783300", "/102-0-00000011#imi:1799783300" },
    { 1299786900U, 2040U, 114U, 2U, 6U, 15U, 20U, 12345U, 80U, 290976U, "2799786900", "/102-0-00000011#imi:2799786900" },
    { 1299789900U, 2940U, 105U, 2U, 10U, 6U, 20U, 12345U, 79U, 286720U, "1899789900", "/102-0-00000011#imi:1899789900" },
    { 1299792900U, 2340U, 119U, 2U, 6U, 20U, 20U, 12345U, 81U, 264352U, "3299792900", "/102-0-00000011#imi:3299792900" },
    { 1299793200U, 2040U, 113U, 2U, 5U, 14U, 20U, 12345U, 81U, 277632U, "2699793200", "/102-0-00000011#imi:2699793200" },
    { 1299793500U, 5340U, 102U, 2U, 9U, 3U, 20U, 12345U, 83U, 268416U, "1599793500", "/102-0-00000011#imi:1599793500" },
    { 1299794400U, 5340U, 103U, 2U, 8U, 4U, 20U, 12345U, 83U, 284800U, "1699794400", "/102-0-00000011#imi:1699794400" },
    { 1299795300U, 1740U, 114U, 2U, 1U, 15U, 20U, 12345U, 83U, 268416U, "2799795300", "/102-0-00000011#imi:2799795300" },
    { 1299797100U, 1140U, 106U, 2U, 13U, 7U, 20U, 12345U, 83U, 344192U, "1999797100", "/102-0-00000011#imi:1999797100" },
    { 1299799200U, 840U, 108U, 2U, 9U, 9U, 20U, 12345U, 85U, 274560U, "2199799200", "/102-0-00000011#imi:2199799200" }
};

/** Number of events in the results array @a f_test_mhsi_event_info */
static const uint32_t f_test_mhsi_num_events = TEST_MHSI_SIZEOF_ARRAY(f_test_mhsi_event_info);

/** Pointer to the event result that matches the "move to event in seg 0" test */
static const TEST_MHSI_EVENT_INFO *f_test_mhsi_move_seg0_event_info = &f_test_mhsi_event_info[TEST_MHSI_MOVE_TO_INDEX_SEG_0];

/** Pointer to the event result that matches the "move to event in seg 1" test */
static const TEST_MHSI_EVENT_INFO *f_test_mhsi_move_seg1_event_info = &f_test_mhsi_event_info[TEST_MHSI_MOVE_TO_INDEX_SEG_1];

/** Semaphore used to wait for asynchronous functions to complete */
static sem_t f_test_mhsi_sem;

/** Stores the current system time */
static uint32_t f_test_mhsi_curr_time = 0U;



/*============================================================================*/
/*  Support Functions                                                         */
/*============================================================================*/

/*------------------------------------------------------------------------------
 * SuiteRelSearch_PendOnAsyncReturn
 * Waits a given time for a semaphore to be posted to.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_PendOnAsyncReturn(
                                                    sem_t      *p_sem,
                                                    int         timeout,
                                                    const char *description)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;
    struct timespec ts;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIGetResultsFromStart"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        TEST_FAIL("clock_gettime() FAILED");
        MHSI_CUNIT_LOG_INFO(("SuiteRelSearch_PendOnAsyncReturn(%s): clock_gettime() FAILED with errno %d", description, errno));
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
                MHSI_CUNIT_LOG_ERR(("SuiteRelSearch_PendOnAsyncReturn(%s): sem_timedwait() FAILED with errno = %u", description, errno));
            }
            else
            {
                MHSI_CUNIT_LOG_ERR(("SuiteRelSearch_PendOnAsyncReturn(%s): sem_timedwait() FAILED with TIMED OUT", description));
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return status;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_MHSISearchCallback
 * Callback that syncronises test case with asyncronous callback from function
 * MHSI_API_CreateSearchSession().
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_MHSISearchCallback(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        MHSI_API_SEARCH_STATUS search_status)
{
    if ((search_status == MHSI_API_SEARCH_STATUS_COMPLETE) ||
        (search_status == MHSI_API_SEARCH_STATUS_PARTIAL))
    {
        (void)sem_post(&f_test_mhsi_sem);
    }

    return MHSI_API_STATUS_OK;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_StartTimer
 * Starts a timer.
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_StartTimer(TEST_MHSI_TIMER *p_timer)
{
    (void)clock_gettime(CLOCK_REALTIME, p_timer);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_CheckTimer
 * Checks a timer is within a time limit.
 * @a max_milli_sec may be 0 to prevent time check.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_CheckTimer(TEST_MHSI_TIMER *p_timer,
                                                   const char      *p_msg,
                                                   uint32_t         max_milli_sec)
{
    MHSI_CUNIT_STATUS cuint_status = MHSI_CUNIT_STATUS_OK;
    struct timespec ts;
    uint32_t elapsed_milli_sec;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_CheckTimer"));

    (void)clock_gettime(CLOCK_REALTIME, &ts);

    if (ts.tv_nsec < p_timer->tv_nsec)
    {
        ts.tv_nsec += 1000000000;
        ts.tv_sec -= 1;
    }
    ts.tv_nsec -= p_timer->tv_nsec;
    ts.tv_sec  -= p_timer->tv_sec;

    elapsed_milli_sec = (ts.tv_sec * 1000u) + (ts.tv_nsec / 1000000u);

    MHSI_CUNIT_LOG_INFO(("[TIMER] %s %u.%03us.",
        p_msg, ts.tv_sec, ts.tv_nsec / 1000000));

    /* A zero max_milli_sec is treated as 'no fail time'. */
    if (max_milli_sec != 0u)
    {
        /* Calculate milliseconds elapsed and compare with max.
           We only do the test for 7401 release build. */
        if (elapsed_milli_sec > max_milli_sec)
        {
            TEST_FAIL("FAILED Test did not finish within the allowed time.");
            cuint_status = MHSI_CUNIT_STATUS_NOT_OK;
        }
    }

    (void)clock_gettime(CLOCK_REALTIME, p_timer);

    return cuint_status;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_StartSearch
 * Starts a search with certain criteria specified in the arguments.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_StartSearch(
                                        bool apply_genre,
                                        bool apply_sub_genre,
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
    uint32_t                            param_num = 0u;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_StartSearch"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Create a search session */
    mhsi_status = MHSI_API_CreateSearchSession(SuiteRelSearch_MHSISearchCallback,
                                               search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    /* Setup the search criteria using the new relative search type. */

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

    if (apply_svc_flag == true)
    {
        /* Exclude all hidden and adult services */
        svc_flags->mask  = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE |
                          MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        svc_flags->value = 0u;

        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        params[param_num].element.aggr_data.pdata       = svc_flags;
        params[param_num].element.aggr_data.data_len    = sizeof(svc_flags);

        param_num++;
    }

    if (apply_time_window == true)
    {
        /* Set a time window between 2 hours before the end of the first segment
           and 2 hours after the start of the second segment. */
        start_time_info->start_time     = f_test_mhsi_curr_time - (2 * SYSTEMTIME_SECS_IN_HOUR);
        start_time_info->inclusive_start_time = false;

        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
        params[param_num].element.aggr_data.pdata       = start_time_info;
        params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_START_TIME);

        param_num++;

        end_time_info->end_time         = f_test_mhsi_curr_time + (30 * SYSTEMTIME_SECS_IN_MIN);
        end_time_info->inclusive_end_time = false;

        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_LESS_THAN;
        params[param_num].element.aggr_data.pdata       = end_time_info;
        params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_END_TIME);

        param_num++;
    }

    if (apply_invalid_start_time == true)
    {
        /* Set the time window to far in the future */

        start_time_info->start_time     = f_test_mhsi_curr_time + (SYSTEMTIME_SECS_IN_DAY * 365U);
        start_time_info->inclusive_start_time = false;

        params[param_num].param_type    = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
        params[param_num].operator      = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
        params[param_num].element.aggr_data.pdata       = start_time_info;
        params[param_num].element.aggr_data.data_len    = sizeof(MHSI_API_IN_PARAM_START_TIME);

        param_num++;
    }


    search_relative->in_param_bag    = params;
    search_relative->num_of_params   = param_num;
    search_relative->order           = MHSI_API_EVENT_SORT_BY_TIME_AND_LCN;

    search_criteria->criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
    search_criteria->search_element.relative = search_relative;

    /* Start a search.
       This will construct and prepare queries that will be used by MHSI_API_GetSearchResults() */
    mhsi_status = MHSI_API_StartSearch(search_criteria,
                                       *search_handle);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);

    tmp_cunit_status = SuiteRelSearch_PendOnAsyncReturn(
                                &f_test_mhsi_sem,
                                TEST_MHSI_START_SEARCH_TIMEOUT,
                                "Waiting for MHSI_API_StartSearch() callback");
    TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
    TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_GetResults
 * Gets event data from a search and validates it against expected results.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_GetResults(
                            MHSI_API_SEARCH_HANDLE search_handle,
                            MHSI_API_SEARCH_RELATIVE *search_relative,
                            MHSI_API_SEARCH_RESULT *search_results,
                            uint32_t get_count,
                            uint32_t expected_count,
                            MHSI_API_STATUS expected_status,
                            uint32_t results_index,
                            const TEST_MHSI_EVENT_INFO *compare_data,
                            uint32_t compare_data_count)
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria = {0};
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_OUTPUT_EVENT_EX            output_event = {0};
    TEST_MHSI_TIMER                     timer;
    const TEST_MHSI_EVENT_INFO          *event_info = NULL;
    uint32_t                            event_info_count = 0U;
    int32_t                             result_count;
    uint32_t                            memory_chunk_value;
    MHSI_API_EVENT_RESULT               *event_result;
    MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *basic_ev_info;
    MHSI_API_OUT_PARAM_EVENT_REF        *event_ref;
    MHSI_API_OUT_PARAM_CONTENT_REF      *content_ref;
    uint32_t                            result_index;
    uint32_t                            param_index;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_GetResults"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (compare_data != NULL)
    {
        event_info =  compare_data;
        event_info_count = compare_data_count;
    }
    else
    {
        event_info =  &f_test_mhsi_event_info[0];
        event_info_count = f_test_mhsi_num_events;
    }

    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
    get_criteria.criteria_element.by_relative.no_of_elements = get_count;
    get_criteria.criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF |
                                                               MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF;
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

    SuiteRelSearch_StartTimer(&timer);

    mhsi_status = MHSI_API_GetSearchResults(search_handle,
                                            &get_criteria,
                                            search_results);
    TEST_ASSERT_EQUAL(mhsi_status, expected_status);
    TEST_SET_RETURN_STATUS(mhsi_status == expected_status);

    cunit_status = SuiteRelSearch_CheckTimer(
                                    &timer,
                                    "Get events",
                                    TEST_MHSI_GET_EVENTS_TIME_LIMIT_MS);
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

                default:
                {
                    MHSI_CUNIT_LOG_ERR(("Unexpected output parameter %u", event_result->result_param_bag[param_index].result_params));
                }
                break;
            }
        }
    }

    (void)free(get_criteria.criteria_element.by_relative.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_MovePosition
 * Moves position of search based on @a move data.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_MovePosition(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        const TEST_MHSI_RELSEARCH_MOVE_DATA *move)
{
    MHSI_CUNIT_STATUS       cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_STATUS         mhsi_status;
    MHSI_API_RELATIVE_MOVE  rel_move;
    TEST_MHSI_TIMER         timer;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_MovePosition"));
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

    SuiteRelSearch_StartTimer(&timer);

    mhsi_status = MHSI_API_MoveSearchRelative(search_handle,
                                              &rel_move);
    TEST_ASSERT_EQUAL(mhsi_status, move->expected_status);
    TEST_SET_RETURN_STATUS(mhsi_status == move->expected_status);

    cunit_status = SuiteRelSearch_CheckTimer(
                                    &timer,
                                    "Move position",
                                    TEST_MHSI_MOVE_POS_TIME_LIMIT_MS);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_PerformTests
 * Performs test based on supplied @a test_data array.
 *------------------------------------------------------------------------------
 */
static MHSI_CUNIT_STATUS SuiteRelSearch_PerformTests(
                                    bool apply_genre,
                                    bool apply_sub_genre,
                                    bool apply_svc_flag,
                                    bool apply_time_window,
                                    bool apply_invalid_start_time,
                                    const TEST_MHSI_RELSEARCH_DATA *test_data,
                                    uint32_t test_data_count,
                                    const TEST_MHSI_EVENT_INFO *compare_data,
                                    uint32_t compare_data_count)
{
    MHSI_CUNIT_STATUS                   cunit_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_STATUS                   tmp_cunit_status;
    MHSI_API_STATUS                     mhsi_status;
    MHSI_API_SEARCH_CRITERIA            search_criteria = {0};
    MHSI_API_SEARCH_RELATIVE            search_relative = {0};
    MHSI_API_SEARCH_RESULT              search_results = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER     params[5];
    MHSI_API_IN_PARAM_GENRE             genre = {0};
    MHSI_API_IN_PARAM_SERVICE_FLAGS     svc_flags = {0};
    MHSI_API_SEARCH_HANDLE              search_handle;
    uint32_t                            data_count;
    const TEST_MHSI_RELSEARCH_DATA      *p_data;
    MHSI_API_IN_PARAM_END_TIME          end_time_info = {0};
    MHSI_API_IN_PARAM_START_TIME        start_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_PerformTests"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    tmp_cunit_status = SuiteRelSearch_StartSearch(apply_genre,
                                                  apply_sub_genre,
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

    if (tmp_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        for (data_count = 0U; data_count < test_data_count; data_count++)
        {
            p_data = &test_data[data_count];
            if (p_data->is_move == true)
            {
                /* This is a Move operation */
                MHSI_CUNIT_LOG_INFO(("Performing operation [%d] - MOVE", data_count));
                tmp_cunit_status = SuiteRelSearch_MovePosition(search_handle,
                                                               &p_data->move);
                TEST_ASSERT_EQUAL(tmp_cunit_status, MHSI_CUNIT_STATUS_OK);
                TEST_SET_RETURN_STATUS(tmp_cunit_status == MHSI_CUNIT_STATUS_OK);
            }
            else
            {
                /* This is a Get Results operation */
                MHSI_CUNIT_LOG_INFO(("Performing operation [%d] - GET", data_count));
                tmp_cunit_status = SuiteRelSearch_GetResults(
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

        mhsi_status = MHSI_API_StopSearch(search_handle);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        TEST_SET_RETURN_STATUS(mhsi_status == MHSI_API_STATUS_OK);
    }

    MHSI_CUNIT_LOG_FN_EXIT(cunit_status);
    return cunit_status;
}



/*============================================================================*/
/*  Main Test Functions                                                       */
/*============================================================================*/

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_Init
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_Init(void)
{
    MHSI_API_STATUS                 mhsi_status;
    SYSTEM_STATUS                   sys_status;
    MHSI_CUNIT_STATUS               cunit_status = MHSI_CUNIT_STATUS_OK;
    uint32_t                        ii;
    uint32_t                        num_svcs;
    TEST_MHSI_SVC_INFO              *svc_info;
    MHSI_API_SERVICE_PROPERTIES     service_properties;
    SYSTEMTIME_CLOCK_CALENDAR       utc_time;
    int                             rv;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    extern sem_t                    mhsi_cunit_semaphore;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    cunit_status = Relative_TestcaseCfg();

    if(cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Delay added after MHSI_API_Start() so that enough time for data collection */
        (void)sem_wait(&mhsi_cunit_semaphore);

        /* Populate the in_services DB */
        num_svcs = TEST_MHSI_SIZEOF_ARRAY(f_test_mhsi_svc_info);

        mhsi_status = MHSI_API_ClearServiceLineUp();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        mhsi_status = MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
        params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

        for (ii = 0U; ii < num_svcs; ii++)
        {
            svc_info = &f_test_mhsi_svc_info[ii];
            (void)memset(&service_properties, 0, sizeof(service_properties));

            service_properties.service_reference.service_id = (uint16_t)svc_info->svc_id;
            service_properties.service_reference.ts_id      = (uint16_t)svc_info->ts_id;
            service_properties.service_reference.network_id = (uint16_t)svc_info->net_id;
            service_properties.lcn                          = 100U + ii;
            service_properties.service_genre                = (uint8_t)(ii % 10U);

            params.service_param.service_flags.value        = (uint32_t)(1U << (ii % 4U));

            service_properties.props.num_params = 1U;
            service_properties.props.params = &params;

            mhsi_status = MHSI_API_AddToServiceLineUp(1u, &service_properties);
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        }
        mhsi_status = MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Set the time to be just after the the first event start time */
        f_test_mhsi_curr_time = f_test_mhsi_event_info[0].start_time + 5U;
        sys_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(f_test_mhsi_curr_time,
                                                               &utc_time);
        TEST_ASSERT_EQUAL(sys_status, SYSTEMTIME_STATUS_OK);

        sys_status = SYSTEMTIME_SetTime(&utc_time, 0);
        TEST_ASSERT_EQUAL(sys_status, SYSTEMTIME_STATUS_OK);

        MHSI_CUNIT_LOG_INFO(("SYSTEMTIME set to %u", f_test_mhsi_curr_time));

        rv = sem_init(&f_test_mhsi_sem, 0, 0u);
        TEST_ASSERT_EQUAL(rv, 0);
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, cunit_status:[0x%x]", cunit_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_Term
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_Term(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Stop the MHSI component */
	MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Stop()"));
	mhsi_status = MHSI_API_Stop();
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

	/* delay added after MHSI_API_Stop() so that enough time to cancel all the
	* request given to collect the files
	*/
	sleep(50); /* 50sec delay */

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_SearchGenre
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_SearchGenre(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA,  TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_SearchGenre"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_SearchSubGenre
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_SearchSubGenre(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 3 results from the start position (beginning) */
        {false,  TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(2U, 2U, MHSI_API_STATUS_OK, 0U) }
    };

    /* This subset of results are for services that match both the test genre
       and sub-genre. This can be found by running the query that created
       f_test_mhsi_event_info, and adding an additional WHERE clause:

               (sub_genre = :SUB_GENRE)

       where :SUB_GENRE must be set to the value of
       #TEST_MHSI_SEARCH_DVB_SUB_GENRE.
    */
    const TEST_MHSI_EVENT_INFO sub_genre_event_info[] =
    {
        { 1299591600U, 5340U, 110U, 2U, 13U, 11U, 20U, 12345U, 3U, 273536U, "2399591600", "/102-0-00000011#imi:2399591600" },
        { 1299624300U, 1740U, 107U, 2U, 13U, 8U, 20U, 12345U, 15U, 294016U, "2099624300", "/102-0-00000011#imi:2099624300" },
        { 1299628500U, 5340U, 100U, 2U, 13U, 1U, 20U, 12345U, 17U, 262272U, "1399628500", "/102-0-00000011#imi:1399628500" }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_SearchSubGenre"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               true,    /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               &sub_genre_event_info[0],
                                               TEST_MHSI_SIZEOF_ARRAY(sub_genre_event_info));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_SearchGenreAndTime
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_SearchGenreAndTime(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 2U, MHSI_API_STATUS_OK, 0U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_SearchGenreAndTime"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               true,    /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_SearchGenreAndSvcFlag
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_SearchGenreAndSvcFlag(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 12 results from the start position (beginning) */
        {false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(12U, 12U, MHSI_API_STATUS_OK, 0U) }
    };

    /* This subset of results are for services that do not have the Hidden or
       Adult flags set. This can be found by running the query that created
       f_test_mhsi_event_info, and adding an additional WHERE clause:

           (s_flag BETWEEN 2 AND 4)
    */
    const TEST_MHSI_EVENT_INFO svc_filter_event_info[] =
    {
        { 1299588300U, 3240U, 114U, 2U, 11U, 15U, 20U, 12345U, 2U, 330880U, "2799588300", "/102-0-00000011#imi:2799588300" },
        { 1299590700U, 1740U, 101U, 2U, 0U, 2U, 20U, 12345U, 3U, 288896U, "1499590700", "/102-0-00000011#imi:1499590700" },
        { 1299591600U, 5340U, 110U, 2U, 13U, 11U, 20U, 12345U, 3U, 273536U, "2399591600", "/102-0-00000011#imi:2399591600" },
        { 1299592200U, 2940U, 102U, 2U, 14U, 3U, 20U, 12345U, 3U, 273536U, "1599592200", "/102-0-00000011#imi:1599592200" },
        { 1299602400U, 5340U, 113U, 2U, 6U, 14U, 20U, 12345U, 7U, 273536U, "2699602400", "/102-0-00000011#imi:2699602400" },
        { 1299603900U, 2640U, 110U, 2U, 9U, 11U, 20U, 12345U, 6U, 329856U, "2399603900", "/102-0-00000011#imi:2399603900" },
        { 1299604800U, 2340U, 101U, 2U, 2U, 2U, 20U, 12345U, 8U, 270496U, "1499604800", "/102-0-00000011#imi:1499604800" },
        { 1299613500U, 3240U, 117U, 2U, 11U, 18U, 20U, 12345U, 11U, 266368U, "3099613500", "/102-0-00000011#imi:3099613500" },
        { 1299620100U, 2940U, 102U, 2U, 15U, 3U, 20U, 12345U, 14U, 276640U, "1599620100", "/102-0-00000011#imi:1599620100" },
        { 1299621900U, 2040U, 117U, 2U, 2U, 18U, 20U, 12345U, 15U, 289920U, "3099621900", "/102-0-00000011#imi:3099621900" },
        { 1299627900U, 1740U, 114U, 2U, 7U, 15U, 20U, 12345U, 17U, 272512U, "2799627900", "/102-0-00000011#imi:2799627900" },
        { 1299628500U, 2640U, 118U, 2U, 0U, 19U, 20U, 12345U, 18U, 273536U, "3199628500", "/102-0-00000011#imi:3199628500" }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_SearchGenreAndSvcFlag"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               true,    /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               &svc_filter_event_info[0],
                                               TEST_MHSI_SIZEOF_ARRAY(svc_filter_event_info));
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveCurrent
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveCurrent(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the start position (beginning) */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move 5 elements forward (offset 5) */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(5, MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 10 results */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 5U) },

        /* Move 5 elements backward (offset 0 - beginning) */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(-5, MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 10 results */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) },

        /* Move 1 element backward.
           This should take us off the start of the list. */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(-1, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* The current position should not have moved.
           Get 5 results from the current position (beginning). */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 0U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveCurrent"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveBeginning
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveBeginning(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move 9 elements forward */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(9, MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 5 results */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 5U, MHSI_API_STATUS_OK, 9U) },

        /* Move back to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 10 results */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, 0U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveBeginning"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveEnd
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveEnd(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to last element (this should be in the final segment) */
        { true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 5 results from the current position (end).
           Only 1 should be returned (the last element). */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, f_test_mhsi_num_events - 1U) },

        /* Move 1 element forward.
           This should take us off the end of the list. */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(1, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* The current position should not have moved.
           Get 5 results from the current position (end).
           Only 1 should be returned (the last element). */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(5U, 1U, MHSI_API_STATUS_OK, f_test_mhsi_num_events - 1U) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveEnd"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveStartTimeSeg0
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveStartTimeSeg0(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to a start time in segment 0 */
        { true, TEST_MHSI_MOVE_TIME_DATA(f_test_mhsi_move_seg0_event_info->start_time,
                                         MHSI_API_STATUS_OK),
            TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_MOVE_TO_INDEX_SEG_0) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveStartTimeSeg0"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveDvbEventSeg0
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveDvbEventSeg0(void)
{
    MHSI_CUNIT_STATUS cunit_status;
    const TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to a specific event identified by DVB ref and event ID */
        { true, TEST_MHSI_MOVE_DVB_DATA(f_test_mhsi_move_seg0_event_info->net_id,
                                        f_test_mhsi_move_seg0_event_info->ts_id,
                                        f_test_mhsi_move_seg0_event_info->svc_id,
                                        f_test_mhsi_move_seg0_event_info->event_id,
                                        MHSI_API_STATUS_OK),
            TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_MOVE_TO_INDEX_SEG_0) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveDvbEventSeg0"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveTvaEventSeg0
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveTvaEventSeg0(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to a specific event identified by EVENT REF and CONTENT REF */
        { true, TEST_MHSI_MOVE_TVA_DATA("", "", MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_MOVE_TO_INDEX_SEG_0) }
    };

    (void)memcpy(&test_data[0].move.tva_event.event[0],
                 &f_test_mhsi_move_seg0_event_info->event_ref[0],
                 MHSI_API_MAX_CONT_BLOB_LENGTH);

    (void)memcpy(&test_data[0].move.tva_event.content[0],
                 &f_test_mhsi_move_seg0_event_info->content_ref[0],
                 MHSI_API_MAX_CONT_BLOB_LENGTH);

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveTvaEventSeg0"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveCurrentAcrossSegBoundary
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveCurrentAcrossSegBoundary(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
         /* Move elements forward to near the seg0/1 boundary */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(TEST_MHSI_BOUNDARY_INDEX, MHSI_API_STATUS_OK) },

        /* Get 20 results from seg 0 and 1 */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(20U, 20U, MHSI_API_STATUS_OK, TEST_MHSI_BOUNDARY_INDEX) },

        /* Move 20 elements forward */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(20, MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from seg 1 */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_BOUNDARY_INDEX + 20U) },

        /* Move 10 elements forward */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(10, MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

         /* Get 10 results from seg 1 */
         { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_BOUNDARY_INDEX + 30U) },

        /* Move 30 elements backward (back to where first move position) */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(-30, MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 20 results from seg 0 and 1 */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(20U, 20U, MHSI_API_STATUS_OK, TEST_MHSI_BOUNDARY_INDEX) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveCurrentAcrossSegBoundary"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveStartTimeSeg1
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveStartTimeSeg1(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to a start time in segment 0 */
        { true, TEST_MHSI_MOVE_TIME_DATA(f_test_mhsi_move_seg1_event_info->start_time,
                                         MHSI_API_STATUS_OK),
            TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_MOVE_TO_INDEX_SEG_1) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveStartTimeSeg1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveDvbEventSeg1
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveDvbEventSeg1(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to a specific event identified by DVB ref and event ID */
        { true, TEST_MHSI_MOVE_DVB_DATA(f_test_mhsi_move_seg1_event_info->net_id,
                                        f_test_mhsi_move_seg1_event_info->ts_id,
                                        f_test_mhsi_move_seg1_event_info->svc_id,
                                        f_test_mhsi_move_seg1_event_info->event_id,
                                        MHSI_API_STATUS_OK),
            TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_MOVE_TO_INDEX_SEG_1) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveDvbEventSeg1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_MoveTvaEventSeg1
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_MoveTvaEventSeg1(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move to a specific event identified by EVENT REF and CONTENT REF */
        { true, TEST_MHSI_MOVE_TVA_DATA("", "", MHSI_API_STATUS_OK), TEST_MHSI_NO_GET_DATA },

        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 10U, MHSI_API_STATUS_OK, TEST_MHSI_MOVE_TO_INDEX_SEG_1) }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_MoveTvaEventSeg1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    (void)memcpy(&test_data[0].move.tva_event.event[0],
                 &f_test_mhsi_move_seg1_event_info->event_ref[0],
                 MHSI_API_MAX_CONT_BLOB_LENGTH);

    (void)memcpy(&test_data[0].move.tva_event.content[0],
                 &f_test_mhsi_move_seg1_event_info->content_ref[0],
                 MHSI_API_MAX_CONT_BLOB_LENGTH);

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_SearchNoResults
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_SearchNoResults(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Get 10 results from the current position */
        { false, TEST_MHSI_NO_MOVE_DATA, TEST_MHSI_GET_DATA(10U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND, 0U) },

        /* Move to the beginning */
        { true, TEST_MHSI_MOVE_POS_BEG_DATA(MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* Move to the end */
        { true, TEST_MHSI_MOVE_POS_END_DATA(MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* Move to the "now" time */
        { true, TEST_MHSI_MOVE_TIME_DATA(f_test_mhsi_curr_time, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_SearchNoResults"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(false,   /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               true,    /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * SuiteRelSearch_TestCase_InvalidMoves
 *------------------------------------------------------------------------------
 */
static void SuiteRelSearch_TestCase_InvalidMoves(void)
{
    MHSI_CUNIT_STATUS        cunit_status;
    TEST_MHSI_RELSEARCH_DATA test_data[] =
    {
        /* Move off the start of the list  */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(-1, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* Move off the end of the list  */
        { true, TEST_MHSI_MOVE_POS_CURR_DATA(1000, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* Move to an unknown DVB event  */
        { true, TEST_MHSI_MOVE_DVB_DATA(0U, 0U, 0U, 0U, MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* Move to an unknown TVA event  */
        { true, TEST_MHSI_MOVE_TVA_DATA("Hello", "World!", MHSI_API_STATUS_INFO_NOT_FOUND), TEST_MHSI_NO_GET_DATA },

        /* Move to a time in the distant future beyond schedule depth */
        { true, TEST_MHSI_MOVE_TIME_DATA(f_test_mhsi_curr_time + (SYSTEMTIME_SECS_IN_DAY * 365U),
                                         MHSI_API_STATUS_INFO_NOT_FOUND),
            TEST_MHSI_NO_GET_DATA }
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteRelSearch_TestCase_InvalidMoves"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    cunit_status = SuiteRelSearch_PerformTests(true,    /* Genre        */
                                               false,   /* Sub Genre    */
                                               false,   /* Svc Flags    */
                                               false,   /* Time Window  */
                                               false,   /* Invalid Time Window */
                                               &test_data[0],
                                               TEST_MHSI_SIZEOF_ARRAY(test_data),
                                               NULL,
                                               0U);
    TEST_ASSERT_EQUAL(cunit_status, MHSI_CUNIT_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}



/*============================================================================*/
/*  Suite Init, Clean and Setup Functions                                     */
/*============================================================================*/

/******************************************************************************/
static int SuiteRelSearch_Init_Func(void)
/******************************************************************************/
{
    MHSI_Test_BB_RemoveSvcBinxmlSupport((MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG),
                                                 (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    return (SuiteCommonInitFunc());
}

/******************************************************************************/
static int SuiteRelSearch_CleanUp_Func(void)
/******************************************************************************/
{
    MHSI_Test_BB_RestoreSvcBinxmlSupport();
    return (SuiteCommonCleanUpFunc());
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_SuiteRelSearch,
 * Priority-1   MHSI Test cases for retrieving event information using
 *              Generic API interface.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_SuiteRelSearch(uint32_t suite_num)
{
    CU_ErrorCode    error_code;
    char            cunit_suite_no_str[10];

    static CU_TestInfo test_cases[] = {
        { "[RelSearch_TC000]: Init MHSI",                           SuiteRelSearch_TestCase_Init },

        /* Tests basic search with filters operating on a single segment */
        { "[RelSearch_TC001]: SearchGenre",                         SuiteRelSearch_TestCase_SearchGenre },
        { "[RelSearch_TC002]: SearchSubGenre",                      SuiteRelSearch_TestCase_SearchSubGenre },
        { "[RelSearch_TC003]: SearchGenreAndTime",                  SuiteRelSearch_TestCase_SearchGenreAndTime },
        { "[RelSearch_TC004]: SearchGenreAndSvcFlag",               SuiteRelSearch_TestCase_SearchGenreAndSvcFlag },

        /* Tests moving within a single segment */
        { "[RelSearch_TC005]: Move Current",                        SuiteRelSearch_TestCase_MoveCurrent },
        { "[RelSearch_TC006]: Move Beginning",                      SuiteRelSearch_TestCase_MoveBeginning },
        { "[RelSearch_TC007]: Move End",                            SuiteRelSearch_TestCase_MoveEnd },
        { "[RelSearch_TC008]: Move by Start Time, Seg 0",           SuiteRelSearch_TestCase_MoveStartTimeSeg0 },
        { "[RelSearch_TC009]: Move by DVB Event, Seg 0",            SuiteRelSearch_TestCase_MoveDvbEventSeg0 },
        { "[RelSearch_TC010]: Move by TVA Event, Seg 0",            SuiteRelSearch_TestCase_MoveTvaEventSeg0 },

        /* Tests operating on multiple segments */
        { "[RelSearch_TC011]: Move Current, across Seg Boundary",   SuiteRelSearch_TestCase_MoveCurrentAcrossSegBoundary },
        { "[RelSearch_TC012]: Move by Start Time, Seg 1",           SuiteRelSearch_TestCase_MoveStartTimeSeg1 },
        { "[RelSearch_TC013]: Move by DVB Event, Seg 1",            SuiteRelSearch_TestCase_MoveDvbEventSeg1 },
        { "[RelSearch_TC014]: Move by TVA Event, Seg 1",            SuiteRelSearch_TestCase_MoveTvaEventSeg1 },

        /* Negative testing */
        { "[RelSearch_TC015]: Search with no results",              SuiteRelSearch_TestCase_SearchNoResults },
        { "[RelSearch_TC016]: Invalid Moves",                       SuiteRelSearch_TestCase_InvalidMoves },

        { "[RelSearch_TC017]: Terminate MHSI",                      SuiteRelSearch_TestCase_Term },

  CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo SuiteRelSearch[] = {
        { "[S5]: CUNIT_MHSI_SuiteRelSearch", SuiteRelSearch_Init_Func, SuiteRelSearch_CleanUp_Func, &test_cases[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_SuiteRelSearch"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));

    error_code = CU_register_suites(SuiteRelSearch);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no_str, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no_str);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

