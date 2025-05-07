/****************************Copyright (c) 2011  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name              : Core-DROID
*  Task/Module Name          : MHSI
*  File Name                 : mhsi_testcase.c
*  Author                    : Shridevi
*  Originated                : 4/3/2013
*
*  Description               : MHSI test cases
*
**************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apimhsi.h"
#include "apimhsi_common_ext.h"
#include "apimhsi_event.h"
#include "apimhsi_event_ext.h"
#include "apimhsi_search.h"
#include "apimhsi_service.h"
#include "apimhsi_service_ext.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apisienq.h"

/* Intermodule includes */
#include "coredbg.h"
#include "ca_core.h"
#include "tv_core.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"

/* Intramodule includes */
#include "testsuite.h"
#include "mhsi_testcase.h"


/* MACRO DECLERATIONS */
/* MHSI - Retrieve */
/* Service Reference */
#define TEST_MHSI_TS_ID                             (0001)                              /* transport stream id */
#define TEST_MHSI_N_ID                              (172)                               /* network id */
#define TEST_MHSI_RETR_S_ID                         (101)                               /* service id tuned to test retrieve scenarios */
#define TEST_MHSI_NONTUNED_S_ID                     (105)                               /* non tuned service id to test retrieve scenarios */
#define TEST_MHSI_OPPV_S_ID                         (102)                               /* oppv service id */

#define TEST_MHSI_INVALID_SERVICE_ID                (0XFFFF)                            /* invalid service id */
#define TEST_MHSI_INVALID_TS_ID                     (0XFFFF)                            /* invalid transport stream id */
#define TEST_MHSI_INVALID_NW_ID                     (0XFFFF)                            /* invalid network id */

#define TEST_MHSI_004_EVE_START_TIME                (1362987000)                        /* 11/3/2013 1:00pm */  
#define TEST_MHSI_004_EVE_END_TIME                  (1362987600)                        /* 11/3/2013 1:15pm */  

#define TEST_MHSI_SINGLE_EVENT                      (1)                                 /* single event */
#define TEST_MHSI_MULTIPLE_EVENTS                   (500)                               /* multiple events */
#define TEST_MHSI_EVENT_ID                          (4233)                              /* event id, (101_56362_Event_30) */
#define TEST_MHSI_OPPV_EVENT_ID                     (876)                               /* OPPV event id, (102_56378_Event_32)*/

#define TEST_MHSI_OPPV_EVE_PRICE                    (75)                                /* OPPV event price*/

#define TEST_MHSI_DURATION_1HR                      (1 * 60 * 60)                       /* 1 Hr window duration in MJD form */
#define TEST_MHSI_DURATION_24HR                     (24 * 60 * 60)                      /* 24 Hr window duration in MJD form */
#define TEST_MHSI_DURATION_48HR                     (48 * 60 * 60)                      /* 48 Hr window duration in MJD form */

#define TEST_MHSI_001_SEM_TIMEOUT                   (30000)                             /* (100*60*2 = 12000) 2min, timeout in ticks */

/* MHSI - Update */
#define TEST_MHSI_UPD_S_ID                          (110)                               /* service id tuned to test update scenarios */
#define TEST_MHSI_MAX_SEARCH_COUNT                  (100)                               /* maximum search result that can be retrieved once */

/* series link event */
#define TEST_MHSI_031_EVE_START_TIME                (1375245000)                        /* event start time for series link update */
#define TEST_MHSI_031_NUM_EVENTS                    (10)                                /* num of events for series link */
#define TEST_MHSI_031_GROUP_ID                      (11948)                             /* group id for series link */
#define TEST_MHSI_031_NUM_OF_RESULTS                (6)                                 /* num of results for series link */

#define TEST_MHSI_039_EVE_START_TIME                (1378961040)                        /* event start time for 5 min events for 4 days */
#define TEST_MHSI_039_NUM_EVENTS                    (288)                               /* num of events */
#define TEST_MHSI_039_NUM_SERVICES                  (1)                                 /* num of services */
#define TEST_MHSI_039_DURATION                      (24 * 60 * 60)                      /* duration in MJD form */
#define TEST_MHSI_039_NUM_OF_RESULTS                (33)                                /* num of results */

/* stream length */
#define TEST_MHSI_021_STREAM_LENGTH                 (5*60*100)                          /* stream length(in ticks) */
#define TEST_MHSI_022_STREAM_LENGTH                 (10*60*100)                         /* stream length(in ticks) */
#define TEST_MHSI_023_STREAM_LENGTH                 (11*60*100)                         /* stream length(in ticks) */
#define TEST_MHSI_024_STREAM_LENGTH                 (4*60*100)                          /* stream length(in ticks) */
#define TEST_MHSI_025_STREAM_LENGTH                 (8*60*100)                          /* stream length(in ticks) */
#define TEST_MHSI_026_STREAM_LENGTH                 (9*60*100)                          /* stream length(in ticks) */
#define TEST_MHSI_027_STREAM_LENGTH                 (11*60*100)                         /* stream length(in ticks) */
#define TEST_MHSI_029_STREAM_LENGTH                 (18*60*100)                         /* stream length(in ticks) */
#define TEST_MHSI_030_STREAM_LENGTH                 (26*60*100)                         /* stream length(in ticks) */
#define TEST_MHSI_031_STREAM_LENGTH                 (7*60*100)                          /* stream length(in ticks) */
#define TEST_MHSI_040_STREAM_LENGTH                 (12*60*100)                         /* stream length(in ticks) */
#define TEST_MHSI_041_STREAM_LENGTH                 (7*60*100)                          /* stream length(in ticks) */

/* PCR Values */
#define TEST_MHSI_021_PCR_VAL_AT_STREAM_START       (24941650)                          /* PCR value at stream start for eve del for non tuned services  */
#define TEST_MHSI_021_PCR_VAL_AT_UPDATE             (25743854)                          /* PCR value at update */
#define TEST_MHSI_021_PCR_VAL_AT_STREAM_END         (25784179)                          /* PCR value at the stream end */
#define TEST_MHSI_021_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_022_PCR_VAL_AT_STREAM_START       (268740049)                         /* PCR value at stream start for eve del for tuned services */
#define TEST_MHSI_022_PCR_VAL_AT_1ST_UPDATE         (269546501)                         /* PCR value at first update */
#define TEST_MHSI_022_PCR_VAL_AT_2ND_UPDATE         (270372093)                         /* PCR value at second update */
#define TEST_MHSI_022_PCR_VAL_AT_STREAM_END         (270428809)                         /* PCR value at the stream end */
#define TEST_MHSI_022_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_023_PCR_VAL_AT_STREAM_START       (114827852)                         /* PCR value at stream start for event del in each segment */
#define TEST_MHSI_023_PCR_VAL_AT_UPDATE             (116442662)                         /* PCR value at update */
#define TEST_MHSI_023_PCR_VAL_AT_STREAM_END         (116681503)                         /* PCR value at the stream end */
#define TEST_MHSI_023_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_024_PCR_VAL_AT_STREAM_START       (62424267)                          /* PCR value at stream start for eve duration update for non - tuned services */
#define TEST_MHSI_024_PCR_VAL_AT_UPDATE             (63000473)                          /* PCR value at first update */
#define TEST_MHSI_024_PCR_VAL_AT_STREAM_END         (63098844)                          /* PCR value at the stream end */
#define TEST_MHSI_024_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_025_PCR_VAL_AT_STREAM_START       (203596134)                         /* PCR value at stream start for eve duration update for tuned services */
#define TEST_MHSI_025_PCR_VAL_AT_1ST_UPDATE         (203849215)                         /* PCR value at first update */
#define TEST_MHSI_025_PCR_VAL_AT_2ND_UPDATE         (204759560)                         /* PCR value at second update */
#define TEST_MHSI_025_PCR_VAL_AT_STREAM_END         (204942812)                         /* PCR value at the stream end */
#define TEST_MHSI_025_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_026_PCR_VAL_AT_STREAM_START       (533320905)                         /* PCR value at stream start for name and synopsis update */
#define TEST_MHSI_026_PCR_VAL_AT_UPDATE             (534493635)                         /* PCR value at update */
#define TEST_MHSI_026_PCR_VAL_AT_STREAM_END         (534841274)                         /* PCR value at the stream end */
#define TEST_MHSI_026_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_027_PCR_VAL_AT_STREAM_START       (107155389)                         /* PCR value at stream start for name and synopsis update in each segment */
#define TEST_MHSI_027_PCR_VAL_AT_UPDATE             (108535366)                         /* PCR value at update */
#define TEST_MHSI_027_PCR_VAL_AT_STREAM_END         (109012094)                         /* PCR value at the stream end */
#define TEST_MHSI_027_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_029_PCR_VAL_AT_STREAM_START       (218145257)                         /* PCR value at stream start for day cross over update */
#define TEST_MHSI_029_PCR_VAL_AT_1ST_UPDATE         (219766656)                         /* PCR value at first update */
#define TEST_MHSI_029_PCR_VAL_AT_2ND_UPDATE         (221018186)                         /* PCR value at second update */
#define TEST_MHSI_029_PCR_VAL_AT_STREAM_END         (221182302)                         /* PCR value at the stream end */
#define TEST_MHSI_029_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_030_PCR_VAL_AT_STREAM_START       (42554017)                          /* PCR value at stream start for event cross over update */
#define TEST_MHSI_030_PCR_VAL_AT_1ST_UPDATE         (44750005)                          /* PCR value at first update */
#define TEST_MHSI_030_PCR_VAL_AT_2ND_UPDATE         (46548781)                          /* PCR value at second update */
#define TEST_MHSI_030_PCR_VAL_AT_STREAM_END         (46942512)                          /* PCR value at the stream end */
#define TEST_MHSI_030_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_031_PCR_VAL_AT_STREAM_START       (295891053)                         /* PCR value at stream start for series link event update */
#define TEST_MHSI_031_PCR_VAL_AT_UPDATE             (296856636)                         /* PCR value at update */
#define TEST_MHSI_031_PCR_VAL_AT_STREAM_END         (297072963)                         /* PCR value at the stream end */
#define TEST_MHSI_031_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_040_PCR_VAL_AT_STREAM_START       (73130965)                          /* PCR value at stream start for deletion and adding of same event */
#define TEST_MHSI_040_PCR_VAL_AT_1ST_UPDATE         (74071638)                          /* PCR value at first update */
#define TEST_MHSI_040_PCR_VAL_AT_2ND_UPDATE         (74853354)                          /* PCR value at second update */
#define TEST_MHSI_040_PCR_VAL_AT_STREAM_END         (75156379)                          /* PCR value at the stream end */
#define TEST_MHSI_040_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

#define TEST_MHSI_041_PCR_VAL_AT_STREAM_START       (344192273)                         /* PCR value at stream start for event genre update */
#define TEST_MHSI_041_PCR_VAL_AT_UPDATE             (344943665)                         /* PCR value at update */
#define TEST_MHSI_041_PCR_VAL_AT_STREAM_END         (345237659)                         /* PCR value at the stream end */
#define TEST_MHSI_041_5SEC_PCR_VAL                  (30198)                             /* PCR value diff for every five seconds */

/* Validation */
#define TEST_MHSI_021_CUR_EV_NAME_AFT_UPDATE        ("105_56483_Event_19")              /* current event name after first update */
#define TEST_MHSI_021_FUT_EV_NAME_AFT_UPDATE        ("105_56483_Event_22")              /* future event name after second update */

#define TEST_MHSI_022_EV_NAME_AFT_1ST_UPDATE        ("110_56422_Event_33")              /* current event name at first update */
#define TEST_MHSI_022_EV_NAME_AFT_2ND_UPDATE        ("110_56422_Event_37")              /* future event name at second update */

#define TEST_MHSI_023_CUR_EV_NAME_AFT_UPDATE        ("110_56492_Event_39")              /* current event name after update */
#define TEST_MHSI_023_FUT_EV_NAME_AFT_UPDATE        ("110_56492_Event_41")              /* future event name after update */
#define TEST_MHSI_023_SEC_SEG_EV_NAME_AFT_UPDATE    ("110_56493_Event_36")              /* second segment event name after update */
#define TEST_MHSI_023_THIRD_SEG_EV_NAME_AFT_UPDATE  ("110_56494_Event_36")              /* third segment event name after update */
#define TEST_MHSI_023_FOURTH_SEG_EV_NAME_AFT_UPDATE ("110_56495_Event_36")              /* fourth segment event name after update */

#define TEST_MHSI_024_CUR_EVENT_NAME                ("105_56483_Event_33")              /* current event name at update */

#define TEST_MHSI_025_CUR_EVENT_NAME                ("110_56415_Event_42")              /* current event name at update */
#define TEST_MHSI_025_FUT_EVENT_NAME                ("110_56415_Event_43")              /* future event name at update */
#define TEST_MHSI_025_EV_DURATION_AFT_1ST_UPDATE    (600)                               /* event duration after first update */
#define TEST_MHSI_025_EV_DURATION_AFT_2ND_UPDATE    (1200)                              /* event duration after second update */

#define TEST_MHSI_026_CUR_EV_NAME_AFT_UPDATE        ("110_56485_Event_27_Droid_Upd")    /* current event name after update */
#define TEST_MHSI_026_FUT_EV_NAME_AFT_UPDATE        ("110_56485_Event_29_Droid_Upd")    /* future event name after update */
#define TEST_MHSI_026_CUR_EV_SYNOP_AFT_UPDATE       ("110_Descr_27_Droid_Upd")          /* current event synopsis after update */
#define TEST_MHSI_026_FUT_EV_SYNOP_AFT_UPDATE       ("110_Descr_29_Droid_Upd")          /* current event synopsis after update */

#define TEST_MHSI_027_CUR_EV_NAME_AFT_UPDATE        ("110_56492_Event_35_Droid_Upd")    /* current event name after update */
#define TEST_MHSI_027_NEXT_EV_NAME_AFT_UPDATE       ("110_56492_Event_36_Droid_Upd")    /* future event name after update */
#define TEST_MHSI_027_FUT_EV_NAME_AFT_UPDATE        ("110_56492_Event_38_Droid_Upd")    /* future event name after update */

#define TEST_MHSI_029_CUR_EV_NAME_AFT_1ST_UPDATE    ("110_56497_Event_95_Droid_Upd")    /* current event name after first update */
#define TEST_MHSI_029_FUT_EV_NAME_AFT_1ST_UPDATE    ("110_56498_Event_0_Droid_Upd")     /* future event name after first update */
#define TEST_MHSI_029_CUR_EV_NAME_AFT_2ND_UPDATE    ("110_56498_Event_1")               /* current event name after second update */
#define TEST_MHSI_029_FUT_EV_NAME_AFT_2ND_UPDATE    ("110_56498_Event_2")               /* future event name after second update */

#define TEST_MHSI_030_CUR_EV_NAME_AFT_1ST_UPDATE    ("110_56505_Event_39_Droid_Upd")    /* current event name after first update */
#define TEST_MHSI_030_FUT_EV_NAME_AFT_1ST_UPDATE    ("110_56505_Event_40_Droid_Upd")    /* future event name after first update */
#define TEST_MHSI_030_CUR_EV_NAME_AFT_2ND_UPDATE    ("110_56505_Event_41")              /* current event name after second update */
#define TEST_MHSI_030_FUT_EV_NAME_AFT_2ND_UPDATE    ("110_56505_Event_42")              /* future event name after second update */

#define TEST_MHSI_040_FUT_EV_NAME_AFT_1ST_UPDATE    ("110_56503_Event_29")              /* future event name after first update */
#define TEST_MHSI_040_FUT_EV_NAME_AFT_2ND_UPDATE    ("110_56503_Event_28")              /* future event name after second update */

#define TEST_MHSI_41_UPD_GENRE_EVE_19               (137)                               /* genre update for event "110_56555_Event_19" */
#define TEST_MHSI_41_UPD_GENRE_EVE_20               (58)                                /* genre update for event "110_56555_Event_20" */
#define TEST_MHSI_41_UPD_GENRE_EVE_21               (208)                               /* genre update for event "110_56555_Event_21" */
#define TEST_MHSI_41_UPD_GENRE_EVE_22               (163)                               /* genre update for event "110_56555_Event_22" */
#define TEST_MHSI_41_UPD_GENRE_EVE_23               (0)                                 /* genre update for event "110_56555_Event_23" */

/* timeout for sempend */
#define TEST_MHSI_021_SEM_TIMEOUT                   (54000)                     /* (100*60*9 = 54000) 9 mins timeout in ticks */
#define TEST_MHSI_042_SEM_TIMEOUT                   (6000)                      /* (100*60 = 6000) 6 secs timeout in ticks */

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_mhsi_grid_window_input
{
    ULONG testcase_id;              /* testcase_id */
    ULONG window_duration;       /* window duration */
    ULONG no_of_services;        /* num of services */
    ULONG no_of_events;          /* num of events */
    
}TEST_MHSI_GRID_WINDOW_INPUT;

typedef struct test_mhsi_eve_date_input
{
    ULONG testcase_id;              /* testcase_id */
    ULONG num_events;            /* num of events */
    ULONG start_date_time;       /* event start date time */
    
}TEST_MHSI_EVE_DATE_INPUT;

typedef struct test_mhsi_search_input
{
    ULONG testcase_id;                          /* testcase_id */
    uint8_t content_nibbles;                    /* genre */
    char input_text[MHSI_MAX_EVT_NAME_LEN];     /* input_text */
    MHSI_API_SEARCH_COMBINATION search_combo;   /* search combo */
    
}TEST_MHSI_SEARCH_INPUT;

/* STATIC VARIABLE DECLERATIONS */
static ULONG f_test_mhsi_1st_segment_start_time = 0;
static ULONG f_test_mhsi_1st_segment_end_time = 0;
static ULONG f_test_mhsi_search_handle = 0;

/* GLOBAL VARIABLE DECLERATIONS */
bool g_test_mhsi_schedule_complete_notify_flag = false;
bool g_test_mhsi_search_complete_status_flag = false;

TEST_MHSI_GRID_WINDOW_INPUT g_test_mhsi_grid_window_input[] = 
{
/*-- index ----|-- testcase_id --|---- window duration ----|-- services --|-- events --*/
/*0 - 26008*/   {MHSI_TESTCASE_008, TEST_MHSI_DURATION_1HR,     1,              8},
/*1 - 26009*/   {MHSI_TESTCASE_009, TEST_MHSI_DURATION_24HR,    1,              8},
/*2 - 26010*/   {MHSI_TESTCASE_010, TEST_MHSI_DURATION_48HR,    1,              255},
/*3 - 26011*/   {MHSI_TESTCASE_011, TEST_MHSI_DURATION_1HR,     5,              8},
/*4 - 26012*/   {MHSI_TESTCASE_012, TEST_MHSI_DURATION_24HR,    5,              8},
/*5 - 26013*/   {MHSI_TESTCASE_013, TEST_MHSI_DURATION_48HR,    5,              255},
};

TEST_MHSI_EVE_DATE_INPUT g_test_mhsi_eve_date_input[] = 
{
/*-- index ----|-- testcase_id --|---- num of events ----|-- start_date_time --*/
/*0 - 26021*/   {MHSI_TESTCASE_021,         4,                  1373430600},
/*1 - 26022*/   {MHSI_TESTCASE_022,         5,                  1368172800},
/*2 - 26023*/   {MHSI_TESTCASE_023,         255,                1374226200},
/*3 - 26024*/   {MHSI_TESTCASE_024,         1,                  1373444100},
/*4 - 26025*/   {MHSI_TESTCASE_025,         2,                  1367577000},
/*5 - 26026*/   {MHSI_TESTCASE_026,         4,                  1373611500},
/*6 - 26027*/   {MHSI_TESTCASE_027,         255,                1374223500},
/*7 - 26028*/   {MHSI_TESTCASE_028,         255,                1373611500},
/*8 - 26029*/   {MHSI_TESTCASE_029,         255,                1374644700},
/*9 - 26030*/   {MHSI_TESTCASE_030,         255,                1375345800},
/*10 - 26031*/  {MHSI_TESTCASE_031,         10,                 1375245000},
/*11 - 26032*/  {MHSI_TESTCASE_032,         255,                1376644500},  
/*12 - 26033*/  {MHSI_TESTCASE_033,         255,                1377145800},  
/*13 - 26034*/  {MHSI_TESTCASE_034,         255,                1377156600},  
/*14 - 26035*/  {MHSI_TESTCASE_035,         255,                1377599400}, 
/*15 - 26036*/  {MHSI_TESTCASE_036,         255,                1375248600},  
/*16 - 26037*/  {MHSI_TESTCASE_037,         255,                1377747900},  
/*17 - 26038*/  {MHSI_TESTCASE_038,         255,                1378276200},  
/*18 - 26039*/  {MHSI_TESTCASE_039,         288,                1378961040},    
/*19 - 26040*/  {MHSI_TESTCASE_040,         4,                  1375165800},    
/*20 - 26041*/  {MHSI_TESTCASE_041,         5,                  1379652300}
};

TEST_MHSI_SEARCH_INPUT g_test_mhsi_search_input[] = 
{
/*-- index ----|-- testcase_id --|---- genre ----|---- input text ------|---- search combo ----*/
/*0 - 26043*/   {MHSI_TESTCASE_042,     0,          "Event",                MHSI_API_SEARCH_ON_EVENT_NAME},
/*1 - 26044*/   {MHSI_TESTCASE_043,     0,          "Descr",                MHSI_API_SEARCH_ON_EVENT_SYNOPSIS},
/*2 - 26045*/   {MHSI_TESTCASE_044,     0,          "110",                  MHSI_API_SEARCH_ON_EVENT_NAME},
/*3 - 26046*/   {MHSI_TESTCASE_045,     0,          "abc",                  MHSI_API_SEARCH_ON_EVENT_NAME},
/*4 - 26047*/   {MHSI_TESTCASE_046,     0,          "104_56362_Event_34",   MHSI_API_SEARCH_ON_EVENT_NAME},
/*5 - 26048*/   {MHSI_TESTCASE_047,     0,          "110_Descr_29",         MHSI_API_SEARCH_ON_EVENT_SYNOPSIS}
};


void Test_MHSI_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                MHSI_API_SCHEDULE_INFO* schedule_info);
MHSI_API_STATUS Test_MHSI_SearchCallback(MHSI_API_SEARCH_HANDLE search_handle,
                MHSI_API_SEARCH_STATUS search_status);

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_MHSI_RetrEveInfoByDateTime(ULONG testcase_id);
static STATUS Test_MHSI_RetrEveInfoByEveId(ULONG testcase_id);
static STATUS Test_MHSI_RetrEveInfoByEveIdAndTime(ULONG testcase_id);
static STATUS Test_MHSI_RetrPurchaseInfo(ULONG testcase_id);
static STATUS Test_MHSI_RetrRecReplayInfo(ULONG testcase_id);
static STATUS Test_MHSI_RetrEpgInfoBits(ULONG testcase_id);
static STATUS Test_MHSI_RetrGridInfo(USHORT indx);
static STATUS Test_MHSI_RetrGridInfoForMultiServ(USHORT indx);
static STATUS Test_MHSI_ValidateGridInfoRetr(USHORT indx);
static STATUS Test_MHSI_ValidateEventInfoRetr(ULONG testcase_id);
static STATUS Test_MHSI_RetrEventInfoWithInvalidServRef(ULONG testcase_id);
static STATUS Test_MHSI_RetrEventInfoWithInvalidTSId(ULONG testcase_id);
static STATUS Test_MHSI_RetrEventInfoWithInvalidNWId(ULONG testcase_id);
static STATUS Test_MHSI_RetrEventInfoWithZeroReqType(ULONG testcase_id);
static STATUS Test_MHSI_RetrEventInfoWithNullEveInpCrit(ULONG testcase_id);
static STATUS Test_MHSI_RetrEventInfoWithNullEveOtp(ULONG testcase_id);
static STATUS Test_MHSI_GetEventInfo(ULONG testcase_id,
                MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
                MHSI_API_EVENT_OUTPUT *event_output_event);
static STATUS Test_MHSI_ChannelTune(ULONG testcase_id,
                MHSI_API_EVENT_INPUT_DATE_TIME * event_input_date,
                XCONNECTION * xconn);
static STATUS Test_MHSI_GetGridResponse(GRID_WINDOW_RESP  *grid_resp,
                GRID_WINDOW_REQ    *grid_req,
                NDS_TIME           *nds_time);
static STATUS Test_MHSI_ValidateInvalidInput(ULONG testcase_id, 
                MHSI_API_EVENT_INPUT_DATE_TIME  *event_input_date,
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria);
static STATUS Test_MHSI_UpdEveDurTunedServ(USHORT indx,
                XCONNECTION * xconn,
                MHSI_API_EVENT_INPUT_CRITERIA * event_input_criteria,
                MHSI_API_EVENT_OUTPUT * event_output_event);
static STATUS Test_MHSI_UpdEveDurNonTunedServ(USHORT indx,
                XCONNECTION *xconn,
                MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
                MHSI_API_EVENT_OUTPUT *event_output_event);
static STATUS Test_MHSI_UpdEveDelTunedServ(USHORT indx,
                XCONNECTION * xconn,
                MHSI_API_EVENT_INPUT_CRITERIA * event_input_criteria,
                MHSI_API_EVENT_OUTPUT * event_output_event);
static STATUS Test_MHSI_UpdEveDelNonTunedServ(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
                MHSI_API_EVENT_OUTPUT  *event_output_event);
static STATUS Test_MHSI_UpdEveNameAndSynop(USHORT indx,
                XCONNECTION * xconn,
                MHSI_API_EVENT_INPUT_CRITERIA * event_input_criteria,
                MHSI_API_EVENT_OUTPUT * event_output_event);
static STATUS Test_MHSI_ValidateUpdate(USHORT indx);
static STATUS Test_MHSI_UpdEveDelEachSeg(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_UpdEveInEachSeg(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_UpdDayCrossOver(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_UpdSeriesLinkEve(USHORT indx,
                XCONNECTION                     *xconn,                     
                MHSI_API_GROUP_INPUT_CRITERIA   *input_criteria,
                MHSI_API_GROUP_OUTPUT           *output);
static STATUS Test_MHSI_UpdEveCrossOver(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_UpdEveDelAndAdd(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_UpdSIModification(USHORT indx,
                XCONNECTION                     *xconn,                     
                MHSI_API_GROUP_INPUT_CRITERIA   *input_criteria,
                MHSI_API_GROUP_OUTPUT           *output);
static STATUS Test_MHSI_UpdFiveMinEveForFourDays(USHORT indx);
static STATUS Test_MHSI_UpdEveDelAndAdd(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_UpdEveGenre(USHORT indx,
                XCONNECTION *xconn,                     
                MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                MHSI_API_EVENT_OUTPUT           *event_output_event);
static STATUS Test_MHSI_InputCriteriaForSearch(USHORT indx,
                MHSI_QC_SEARCH_ELEM_BASIC_EVENT *basic_event);
static STATUS Test_MHSI_GetSearchResults(USHORT indx, 
                MHSI_API_SEARCH_HANDLE *search_handle);
static STATUS Test_MHSI_Search(USHORT indx);

/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MHSI_ScheduleInfoListener
 *
 * Description   : Callback function for notification
 *
 * Param         :  [out]MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
 *                  [out]MHSI_API_SCHEDULE_INFO* schedule_info
 * Return        : 
 *                          
 *****************************************************************************/
void Test_MHSI_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                MHSI_API_SCHEDULE_INFO* schedule_info)
{                                                   
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ScheduleInfoListener", "- Entry"));

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
        {
            /* assign first segment start time and end time to global variable, only if its not updated */
            if(f_test_mhsi_1st_segment_start_time == 0)
            {
                f_test_mhsi_1st_segment_start_time = 
                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time;
                f_test_mhsi_1st_segment_end_time = 
                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_ScheduleInfoListener",
                    "f_test_mhsi_1st_segment_start_time:[%u],  epoch_start_date_time:[%u], f_test_mhsi_1st_segment_end_time:[%u], epoch_end_date_time:[%u]",
                    f_test_mhsi_1st_segment_start_time, 
                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time,
                    f_test_mhsi_1st_segment_end_time,
                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time));
            }
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
        {
                /* Enabling the flag on schedule complete notification */
                g_test_mhsi_schedule_complete_notify_flag = true;

                /* sem post on schedule complete notification */            
                CoreDroidSemPost();
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE"));
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ScheduleInfoListener",
                "default case, schedule_info_notification:[%u]",
                schedule_info_notification));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ScheduleInfoListener", "- Exit"));
}

/******************************************************************************
 * Function Name : Test_MHSI_SearchCallback
 *
 * Description   : Callback function for search
 *
 * Param         :  [out]MHSI_API_SEARCH_HANDLE search_handle,
 *                  [out]MHSI_API_SEARCH_STATUS search_status
 * Return        :  MHSI_API_STATUS
 *                          
 *****************************************************************************/
MHSI_API_STATUS Test_MHSI_SearchCallback(MHSI_API_SEARCH_HANDLE search_handle,
                            MHSI_API_SEARCH_STATUS search_status)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;
    ULONG result_count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_SearchCallback", "- Entry"));

    switch(search_status)
    {
        case MHSI_API_SEARCH_STATUS_INITIATED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "MHSI_API_SEARCH_STATUS_INITIATED"));
        }
        break;

        case MHSI_API_SEARCH_STATUS_PARTIAL:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "MHSI_API_SEARCH_STATUS_PARTIAL"));
        }
        break;

        case MHSI_API_SEARCH_STATUS_COMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "MHSI_API_SEARCH_STATUS_COMPLETE"));

            mhsi_status = MHSI_API_GetSearchResultsCount(search_handle, 
                                                        &result_count);
            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_SearchCallback",
                    "!!!!!MHSI_API_GetSearchResultsCount Failed, mhsi_status=[%u]", mhsi_status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "\n\n=======result_count:[%u]\n\n", result_count));

            f_test_mhsi_search_handle = search_handle;

            CoreDroidSemPost();
        }
        break;
        
        case MHSI_API_SEARCH_STATUS_INTERRUPTED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "MHSI_API_SEARCH_STATUS_INTERRUPTED"));
        }
        break;

        case MHSI_API_SEARCH_STATUS_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "MHSI_API_SEARCH_STATUS_FAILED"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_SearchCallback",
                "default case, search_status:[%u]",
                search_status));
            mhsi_status = MHSI_API_STATUS_NOT_OK;
        }
        break;      
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_SearchCallback", "- Exit"));

    return(mhsi_status);
}

/******************************************************************************
 * Function Name : Test_MHSI_GetEventInfo
 *
 * Description   : Retrieve and Print Event Info
 *
 * Param         : [in]ULONG testcase_id,
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_GetEventInfo(ULONG testcase_id,
                            MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
                            MHSI_API_EVENT_OUTPUT *event_output_event)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS              status = OK;
    ULONG            event_index = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_GetEventInfo", 
        "testcase_id:[%u] - Entry", testcase_id));

    if((NULL != event_input_criteria) && (NULL != event_output_event))
    {
        /* Retrieves event information based on the given input criteria */
        mhsi_status = MHSI_API_GetEventInformation(event_input_criteria, 
                                                    event_output_event);
        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_GetEventInfo", 
                "\n==================\n->num_of_results:[%u]",
                event_output_event->num_of_results));

            if(event_output_event->num_of_results != 0)
            {           
                for(event_index = 0; event_index < (event_output_event->num_of_results); event_index++)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "Test_MHSI_GetEventInfo", 
                        "\n==================\n->service_id:[%u]\n->event_id:[%u]\n->duration:[%u]\n->event_name:[%s]\n->event_name_length:[%u]",
                        event_output_event->elem.event_info[event_index].sref.service_id,
                        event_output_event->elem.event_info[event_index].event_id,
                        event_output_event->elem.event_info[event_index].duration,
                        event_output_event->elem.event_info[event_index].event_name,
                        event_output_event->elem.event_info[event_index].event_name_length));
            
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "Test_MHSI_GetEventInfo", 
                        "\n->event_description:[%s]\n->event_description_length:[%u]\n->event_rating:[%u]\n->start_date_time:[%u]\n->content_nibbles:[%u]\n->user_nibbles:[%u]\n==================\n",
                        event_output_event->elem.event_info[event_index].event_description,                         
                        event_output_event->elem.event_info[event_index].event_description_length,                                              
                        event_output_event->elem.event_info[event_index].event_rating,  
                        event_output_event->elem.event_info[event_index].start_date_time,
                        event_output_event->elem.event_info[event_index].content_nibbles,
                        event_output_event->elem.event_info[event_index].user_nibbles));    
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_GetEventInfo", 
                    "!!!!!!Num_of_results is zero, MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_GetEventInfo", 
                "MHSI_API_GetEventInformation, mhsi_status:[0x%x]",
                mhsi_status));

            status = NOT_OK;
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_GetEventInfo", 
            "!!!!!!invalid params, event_input_criteria , event_output_event NULL"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_GetEventInfo", 
        "testcase_id:[%u] status:[%u] - Exit", 
        testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_MHSI_GetGridEventInfo
 *
 * Description   : Retrieve and Print Event Info in a grid
 *
 * Param         : [in]ULONG testcase_id,
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_GetGridEventInfo(ULONG testcase_id,
                            MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
                            MHSI_API_EVENT_OUTPUT *event_output_event)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS              status = OK;
    ULONG            event_index = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_GetGridEventInfo", 
        "testcase_id:[%u] - Entry", testcase_id));

    if((NULL != event_input_criteria) && (NULL != event_output_event))
    {
        /* Retrieves event information based on the given input criteria */
        mhsi_status = MHSI_API_GetEventInformation(event_input_criteria, 
                                                    event_output_event);
        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_GetGridEventInfo", 
                "\n==================\n->num_of_results:[%u]",
                event_output_event->num_of_results));

            if(event_output_event->num_of_results != 0)
            {           
                for(event_index = 0; event_index < (event_output_event->num_of_results); event_index++)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "Test_MHSI_GetGridEventInfo", 
                        "\n==================\n->service_id:[%u], \n->content_nibbles:[%u], \n->duration:[%u], \n->event_description_length:[%u], \n->event_description:[%s]",
                        event_output_event->elem.grid_event_info[event_index].sref.service_id,
                        event_output_event->elem.grid_event_info[event_index].content_nibbles,
                        event_output_event->elem.grid_event_info[event_index].duration,
                        event_output_event->elem.grid_event_info[event_index].event_description_length,
                        event_output_event->elem.grid_event_info[event_index].event_description));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "Test_MHSI_GetGridEventInfo", 
                        "\n->program_id:[%u], \n->event_rating:[%u],\n->group_expiration_time:[%u],\n->group_id:[%u],\n->program_expiration_time:[%u]",
                        event_output_event->elem.grid_event_info[event_index].program_id,
                        event_output_event->elem.grid_event_info[event_index].event_rating,
                        event_output_event->elem.grid_event_info[event_index].group_expiration_time,
                        event_output_event->elem.grid_event_info[event_index].group_id,
                        event_output_event->elem.grid_event_info[event_index].program_expiration_time));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "Test_MHSI_GetGridEventInfo", 
                        "\n->event_id:[%u], \n->event_name_length:[%u],\n->event_name:[%s], \n->start_date_time:[%u],\n->user_nibbles:[%u]",            
                        event_output_event->elem.grid_event_info[event_index].event_id,
                        event_output_event->elem.grid_event_info[event_index].event_name_length,
                        event_output_event->elem.grid_event_info[event_index].event_name,
                        event_output_event->elem.grid_event_info[event_index].start_date_time,
                        event_output_event->elem.grid_event_info[event_index].user_nibbles));
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_GetGridEventInfo", 
                    "!!!!!!Num_of_results is zero, MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_GetGridEventInfo", 
                "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                mhsi_status));

            status = NOT_OK;
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_GetGridEventInfo", 
            "!!!!!invalid params, event_input_criteria, event_output_event is NULL"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_GetGridEventInfo", 
        "testcase_id:[%u] status:[%u] - Exit", 
        testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_ChannelTune
 *
 * Description   : Tune to channel
 *
 * Param         : [in]ULONG testcase_id,
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_date
 *                 [in]XCONNECTION *xconn
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_ChannelTune(ULONG testcase_id,
                            MHSI_API_EVENT_INPUT_DATE_TIME  *event_input_date,
                            XCONNECTION                     *xconn)
{
    STATUS                          status = OK;
    USHORT                          ch_no = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ChannelTune",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        /* Get the pseudo channel number from service_reference */
        status = APIServiceRefToPseudoCh(&event_input_date->service_ref, &ch_no, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ChannelTune",
                "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ChannelTune",
                "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
        }

        /* Tune to pseudo channel number using the droid tuning func */
        status = DROID_Channel_Tune(ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ChannelTune",
                "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));

            break;
        }
        
        status = APIGetXConnectionByType(xconn, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_ChannelTune",
                "!!!!! APIGetXConnectionByType - FAILED, status=[%u]", status));
        }

    }while(0);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ChannelTune", 
        "testcase_id:[%u] status:[%u],ch_no:[%u] - Exit", testcase_id, status, ch_no));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEveInfoByDateTime
 *
 * Description   : Retrieve event info based on the stat time of the event
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEveInfoByDateTime(ULONG testcase_id)
{
    STATUS                          status = OK;
    USHORT                          ch_no = 0;
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    void*                           mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEveInfoByDateTime",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_RETR_S_ID;
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = TEST_MHSI_004_EVE_START_TIME; 

        /* single event */
        if(testcase_id == MHSI_TESTCASE_001)        
        {
            event_input_date.num_of_events = TEST_MHSI_SINGLE_EVENT;    
        }

        /* multiple events */
        else if(testcase_id == MHSI_TESTCASE_002)   
        {
            event_input_date.num_of_events = TEST_MHSI_MULTIPLE_EVENTS;
        }

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(sizeof(MHSI_API_EVENT_INFO) * (event_input_date.num_of_events));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_date.num_of_events)));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;

            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&event_input_date.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByDateTime",
                    "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));

                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByDateTime",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByDateTime",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
                break;
            }
            
            /* Retrieves event information based on the given input criteria */
            status = Test_MHSI_GetEventInfo(testcase_id,
                                            &event_input_criteria,
                                            &event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByDateTime",
                    "!!!!!!Test_MHSI_GetEventInfo Failed", status));  
                break;
            }

            /* validate */
            if(event_output_event.elem.event_info->start_date_time == TEST_MHSI_004_EVE_START_TIME)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByDateTime",
                    "Start Date time matches successfully"));                                   
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByDateTime",
                    "!!!!!!!Start Date time miss match"));   
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEveInfoByDateTime", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    
    }while(0); 

    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info = NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEveInfoByDateTime", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEveInfoByEveId
 *
 * Description   : Retrieve event info based on the event id
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEveInfoByEveId(ULONG testcase_id)
{
    STATUS                              status = OK;
    USHORT                              ch_no = 0;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID    input_event_id;
    MHSI_API_EVENT_INPUT_CRITERIA       event_input_criteria;
    MHSI_API_EVENT_OUTPUT               event_output_event;
    void*                               mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEveInfoByEveId",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        input_event_id.service_ref.service_id = TEST_MHSI_RETR_S_ID;
        input_event_id.service_ref.ts_id = TEST_MHSI_TS_ID;
        input_event_id.service_ref.network_id = TEST_MHSI_N_ID;
        input_event_id.event_id = TEST_MHSI_EVENT_ID;

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
        event_input_criteria.criteria.by_event_id = &input_event_id;

        mem_handle_event_info = (void *)APIMalloc(1 * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * 1));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;
            
            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&input_event_id.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveId",
                    "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));

                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveId",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveId",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            status = Test_MHSI_GetEventInfo(testcase_id,
                                            &event_input_criteria,
                                            &event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveId",
                    "!!!!!!Test_MHSI_GetEventInfo Failed", status));  
                break;
            }

            /* validate */
            if(event_output_event.elem.event_info->event_id == TEST_MHSI_EVENT_ID)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveId",
                    "Event ID matches successfully"));                                  
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveId",
                    "!!!!!!!Event ID miss match"));   
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEveInfoByEveId", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }

    }while(0);
    
    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info = NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEveInfoByEveId", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEveInfoByEveIdAndTime
 *
 * Description   : retrieve event info based on the event id and start date time
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEveInfoByEveIdAndTime(ULONG testcase_id)
{
    STATUS                                      status = OK;
    USHORT                                      ch_no = 0;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME   event_id_time;
    MHSI_API_EVENT_INPUT_CRITERIA               event_input_criteria;
    MHSI_API_EVENT_OUTPUT                       event_output_event;
    void*                                       mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEveInfoByEveIdAndTime",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        event_id_time.service_ref.service_id = TEST_MHSI_RETR_S_ID;
        event_id_time.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_id_time.service_ref.network_id = TEST_MHSI_N_ID;
        event_id_time.event_id = TEST_MHSI_EVENT_ID;
        event_id_time.window_start_time =  TEST_MHSI_004_EVE_START_TIME;    /* event start time */ 
        event_id_time.window_end_time = TEST_MHSI_004_EVE_END_TIME;         /* event end time */

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME;
        event_input_criteria.criteria.evt_id_time = &event_id_time;

        mem_handle_event_info = (void *)APIMalloc(1 * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * 1));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;
            
            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&event_id_time.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveIdAndTime",
                    "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));

                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveIdAndTime",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
            
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveIdAndTime",
                    "DROID_Channel_Tune Failed, status:[%u]\n", status));

                break;
            }

            /* Retrieves event information based on the given input criteria */
            status = Test_MHSI_GetEventInfo(testcase_id,
                                            &event_input_criteria,
                                            &event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveIdAndTime",
                    "!!!!!!Test_MHSI_GetEventInfo Failed", status));  
                break;
            }

            /* validate */
            if(event_output_event.elem.event_info->start_date_time ==  TEST_MHSI_004_EVE_START_TIME &&
                event_output_event.elem.event_info->event_id == TEST_MHSI_EVENT_ID)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveIdAndTime",
                    "Event start time and Event ID matches successfully"));                                 
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEveInfoByEveIdAndTime",
                    "!!!!!!!Event start time and Event ID miss match"));   
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEveInfoByEveIdAndTime", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
        
    }while(0);

    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEveInfoByEveIdAndTime", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrPurchaseInfo
 *
 * Description   : Retrieve event's purchase info
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrPurchaseInfo(ULONG testcase_id)
{
    STATUS                              status = OK;
    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    USHORT                              ch_no = 0;
    MHSI_API_EVENT_INPUT_PURCHASE_INFO  purchase_info;
    MHSI_API_EVENT_INPUT_CRITERIA       event_input_criteria;
    MHSI_API_EVENT_OUTPUT               event_output_event;
    void*                               mem_handle_purchase_info = NULL;
    USHORT                              currency_id;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrPurchaseInfo",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        purchase_info.service_ref.service_id = TEST_MHSI_OPPV_S_ID;     /* OPPV service id */
        purchase_info.service_ref.ts_id = TEST_MHSI_TS_ID;
        purchase_info.service_ref.network_id = TEST_MHSI_N_ID;
        purchase_info.event_id = TEST_MHSI_OPPV_EVENT_ID;

        /* Get currency_id */
        CA_GetCurrencyCode(&currency_id);
        
        purchase_info.currency_id = currency_id;
        
        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO;
        event_input_criteria.criteria.content_id = &purchase_info;

        mem_handle_purchase_info = (void *)APIMalloc(1 * sizeof(MHSI_API_PURCHASE_INFO));
        if(NULL != mem_handle_purchase_info)
        {
            memset(mem_handle_purchase_info, 
                    0x00, 
                    (sizeof(MHSI_API_PURCHASE_INFO) * 1));

            event_output_event.elem.purchase_info = 
                                    (MHSI_API_PURCHASE_INFO*)mem_handle_purchase_info;
            
            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&purchase_info.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo",
                    "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
            
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo",
                    "DROID_Channel_Tune Failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, 
                                                        &event_output_event);
            if(mhsi_status == MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo", 
                    "\n==================\n->num_of_results:[%u], \n->currency_code:[%s], \n->price:[%u], \n->purchase_model:[%d]",
                    event_output_event.num_of_results,
                    event_output_event.elem.purchase_info->currency_code,
                    event_output_event.elem.purchase_info->price,
                    event_output_event.elem.purchase_info->purchase_model));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }

            /* validate */
            if(event_output_event.elem.purchase_info->price == TEST_MHSI_OPPV_EVE_PRICE)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo",
                    "Price matches successfully"));                                 
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrPurchaseInfo",
                    "!!!!!!!Price miss match"));   
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrPurchaseInfo", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
        
    }while(0);
    
    /* free mem */      
    if(mem_handle_purchase_info != NULL)
    {
        APIFree(mem_handle_purchase_info);
        mem_handle_purchase_info = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrPurchaseInfo", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrRecReplayInfo
 *
 * Description   : Retrieve event info with record and replay option
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrRecReplayInfo(ULONG testcase_id)
{
    STATUS                          status = OK;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    USHORT                          ch_no = 0;
    MHSI_API_EVENT_INPUT_REC_REPLAY rec_replay_info;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    void*                           mem_handle_rec_replay = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrRecReplayInfo",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        rec_replay_info.service_ref.service_id = TEST_MHSI_RETR_S_ID;
        rec_replay_info.service_ref.ts_id = TEST_MHSI_TS_ID;
        rec_replay_info.service_ref.network_id = TEST_MHSI_N_ID;
        rec_replay_info.event_id = TEST_MHSI_EVENT_ID;
        
        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO;
        event_input_criteria.criteria.record_replay = &rec_replay_info;

        mem_handle_rec_replay = (void *)APIMalloc(1 * sizeof(MHSI_API_REC_REPLAY));
        if(NULL != mem_handle_rec_replay)
        {
            memset(mem_handle_rec_replay, 
                    0x00, 
                    (sizeof(MHSI_API_REC_REPLAY) * 1));

            event_output_event.elem.record_replay = 
                                    (MHSI_API_REC_REPLAY*)mem_handle_rec_replay;
            
            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&rec_replay_info.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrRecReplayInfo",
                    "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrRecReplayInfo",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrRecReplayInfo",
                    "DROID_Channel_Tune Failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, 
                                                        &event_output_event);
            if(mhsi_status == MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrRecReplayInfo", 
                    "\n==================\n->num_of_results:[%u], \n->record:[%u], \n->replay:[%u]",
                    event_output_event.num_of_results,
                    event_output_event.elem.record_replay->record,
                    event_output_event.elem.record_replay->replay));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrRecReplayInfo", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrRecReplayInfo", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);

    /* free mem */      
    if(mem_handle_rec_replay != NULL)
    {
        APIFree(mem_handle_rec_replay);
        mem_handle_rec_replay = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrRecReplayInfo", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEpgInfoBits
 *
 * Description   : Retrieve event's epg info bit details 
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEpgInfoBits(ULONG testcase_id)
{
    STATUS                              status = OK;
    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    USHORT                              ch_no = 0;
    MHSI_API_EVENT_INPUT_EPG_INFO_BITS  epg_info_bits;
    MHSI_API_EVENT_INPUT_CRITERIA       event_input_criteria;
    MHSI_API_EVENT_OUTPUT               event_output_event;
    void*                               mem_handle_epg_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEpgInfoBits",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        epg_info_bits.service_ref.service_id = TEST_MHSI_RETR_S_ID;
        epg_info_bits.service_ref.ts_id = TEST_MHSI_TS_ID;
        epg_info_bits.service_ref.network_id = TEST_MHSI_N_ID;
        epg_info_bits.event_id = TEST_MHSI_EVENT_ID;
        
        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS;
        event_input_criteria.criteria.epg_info_bits = &epg_info_bits;

        mem_handle_epg_info = (void *)APIMalloc(1 * sizeof(MHSI_API_EPG_INFO_BITS));
        if(NULL != mem_handle_epg_info)
        {
            memset(mem_handle_epg_info, 
                    0x00, 
                    (sizeof(MHSI_API_EPG_INFO_BITS) * 1));

            event_output_event.elem.epg_info_bits = 
                                    (MHSI_API_EPG_INFO_BITS*)mem_handle_epg_info;
            
            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&epg_info_bits.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEpgInfoBits",
                    "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEpgInfoBits",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEpgInfoBits",
                    "DROID_Channel_Tune Failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, 
                                                        &event_output_event);
            if(mhsi_status == MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEpgInfoBits", 
                    "\n==================\n->num_of_results:[%u], \n->epg_info_bits:[%u]",
                    event_output_event.num_of_results,
                    event_output_event.elem.epg_info_bits->epg_info_bits));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEpgInfoBits", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEpgInfoBits", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
        
    }while(0);

    /* free mem */      
    if(mem_handle_epg_info != NULL)
    {
        APIFree(mem_handle_epg_info);
        mem_handle_epg_info = NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEpgInfoBits", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrGridInfo
 *
 * Description   : Retrieve event info within the grid window for single service
 *
 * Param         : [in]USHORT indx,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrGridInfo(USHORT indx)
{
    STATUS                              status = OK;
    USHORT                              ch_no = 0;
    MHSI_API_EVENT_INPUT_GRID_WINDOW    grid_window;
    MHSI_API_EVENT_INPUT_CRITERIA       event_input_criteria;
    MHSI_API_EVENT_OUTPUT               event_output_event;
    void*                               mem_handle_grid_info = NULL;
    NDS_TIME                            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrGridInfo",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_grid_window_input[indx].testcase_id));

    do
    {
        /* Function to get the local Current date & time */
        status = APIGetLocalNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfo",
                "!!!!!APIGetLocalNdsCurrentTime Failed, status:[%u]\n", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_RetrGridInfo",
            "APIGetLocalNdsCurrentTime nds_time:[%u], status:[%u]\n", nds_time, status));

        grid_window.service_ref = APIMalloc(sizeof(MHSI_API_SERVICE_REF));
        if(NULL == grid_window.service_ref)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfo", 
                "!!!!!!APIMalloc Failed for grid_window.service_ref"));
            status = NOT_OK;
            break;
        }

        memset(grid_window.service_ref,0,sizeof(MHSI_API_SERVICE_REF));
        
        grid_window.service_ref->service_id = 
                    TEST_MHSI_RETR_S_ID;
        grid_window.service_ref->ts_id = 
                    TEST_MHSI_TS_ID;
        grid_window.service_ref->network_id = 
                    TEST_MHSI_N_ID;
        grid_window.win_start_time = 
                    MHSI_CONVERT_TO_EPOCH(nds_time.mjd, nds_time.mutc);
        grid_window.win_end_time   = 
                    grid_window.win_start_time + g_test_mhsi_grid_window_input[indx].window_duration;
        grid_window.max_no_of_events_per_service = 
                    g_test_mhsi_grid_window_input[indx].no_of_events;
        grid_window.num_of_services = 
                    g_test_mhsi_grid_window_input[indx].no_of_services;

        event_input_criteria.request_type = 
                    MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS;
        event_input_criteria.criteria.grid_window = 
                    &grid_window;

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_RetrGridInfo",
            "service_id:[%u], ts_id:[%u], network_id:[%u], win_start_time:[%u] ", 
            grid_window.service_ref->service_id,
            grid_window.service_ref->ts_id,
            grid_window.service_ref->network_id,
            grid_window.win_start_time));
        
        mem_handle_grid_info = (void *)APIMalloc(grid_window.max_no_of_events_per_service * 
                                    sizeof(MHSI_API_GRID_EVENT_INFO));
        if(NULL != mem_handle_grid_info)
        {
            memset(mem_handle_grid_info, 
                    0x00, 
                    (sizeof(MHSI_API_GRID_EVENT_INFO) * grid_window.max_no_of_events_per_service));
            
            event_output_event.elem.grid_event_info = 
                                    (MHSI_API_GRID_EVENT_INFO*)mem_handle_grid_info;

            /* Get the pseudo channel number from service_reference */      
            status = APIServiceRefToPseudoCh(grid_window.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrGridInfo",
                    "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrGridInfo",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrGridInfo",
                    "DROID_Channel_Tune Failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            status = Test_MHSI_GetGridEventInfo(g_test_mhsi_grid_window_input[indx].testcase_id,
                                                &event_input_criteria,
                                                &event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrGridInfo",
                    "!!!!!!Test_MHSI_GetGridEventInfo Failed", status));                        
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfo", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);  

    /* free mem */      
    if(mem_handle_grid_info != NULL)
    {
        APIFree(mem_handle_grid_info);
        mem_handle_grid_info = NULL;
    }
    
    if(grid_window.service_ref != NULL)
    {
        APIFree(grid_window.service_ref);
        grid_window.service_ref = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrGridInfo", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_grid_window_input[indx].testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_MHSI_RetrGridInfoForMultiServ
 *
 * Description   : Retrieve event info within the grid window for multiple services
 *
 * Param         : [in]USHORT indx,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrGridInfoForMultiServ(USHORT indx)
{
    STATUS                              status = OK;
    USHORT                              ch_no = 0;
    MHSI_API_EVENT_INPUT_GRID_WINDOW    grid_window;
    MHSI_API_EVENT_INPUT_CRITERIA       event_input_criteria;
    MHSI_API_EVENT_OUTPUT               *event_output_event;
    NDS_TIME                            nds_time;
    ULONG                            service_index;
    SERVICE_REF                         service_ref;
    USHORT                              bouquet_id;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrGridInfoForMultiServ",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_grid_window_input[indx].testcase_id));

    do
    {
        /* Function to get the local Current date & time */
        status = APIGetLocalNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ",
                "!!!!!APIGetLocalNdsCurrentTime Failed, status:[%u]\n", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_RetrGridInfoForMultiServ",
            "APIGetLocalNdsCurrentTime nds_time:[%u], status:[%u]\n", nds_time, status));


        /* function to get the bouquet-id */
        bouquet_id = (USHORT)DBM_GetBouquetId();

        grid_window.service_ref = (MHSI_API_SERVICE_REF *)APIMalloc(sizeof(MHSI_API_SERVICE_REF));
        if(NULL == grid_window.service_ref)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ", 
                "!!!!!!APIMalloc Failed for grid_window.service_ref"));
            status = NOT_OK;
            break;
        }
        memset(grid_window.service_ref,0,sizeof(MHSI_API_SERVICE_REF));
    

        for(service_index = 0; 
                service_index < g_test_mhsi_grid_window_input[indx].no_of_services; 
                    service_index++)
        {
            /* Get service-ref for all the services found in BAT */
            status = APIBouquetServiceRef(ST_ALL_TYPES, bouquet_id,
                                          service_index, &service_ref);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ",
                "!!!!!APIBouquetServiceRef---FAILED, STATUS=[%u], service_index=[%u]",
                status, service_index));
                break;
            }
            grid_window.service_ref[service_index].service_id = 
                                service_ref.service_id;
            grid_window.service_ref[service_index].ts_id = 
                                service_ref.transport_stream_id;
            grid_window.service_ref[service_index].network_id = 
                                service_ref.original_network_id;

            DROID_CORE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ", 
                "service_id [%u], ts_id:[%u], network_id: [%u]",
                grid_window.service_ref[service_index].service_id,
                grid_window.service_ref[service_index].ts_id,
                grid_window.service_ref[service_index].network_id));
        }
    
        grid_window.win_start_time = 
                    MHSI_CONVERT_TO_EPOCH(nds_time.mjd, nds_time.mutc);
        grid_window.win_end_time   = 
                    grid_window.win_start_time + g_test_mhsi_grid_window_input[indx].window_duration;
        grid_window.max_no_of_events_per_service = 
                    g_test_mhsi_grid_window_input[indx].no_of_events;
        grid_window.num_of_services = 
                    g_test_mhsi_grid_window_input[indx].no_of_services;

        event_input_criteria.request_type = 
                    MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS;
        event_input_criteria.criteria.grid_window = 
                    &grid_window;

        /* allocate memory */
        event_output_event = (MHSI_API_EVENT_OUTPUT *)APIMalloc(sizeof(MHSI_API_EVENT_OUTPUT));
        if(NULL == event_output_event)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ", 
                "!!!!!!APIMalloc Failed for event_output_event"));
            status = NOT_OK;
            break;
        }
        memset(event_output_event, 0, (sizeof(MHSI_API_EVENT_OUTPUT)));

        /* allocate memory */
        event_output_event->elem.grid_event_info = 
                                    (MHSI_API_GRID_EVENT_INFO *)APIMalloc(sizeof(MHSI_API_GRID_EVENT_INFO) 
                                    * (grid_window.max_no_of_events_per_service * grid_window.num_of_services));
        
        if(NULL == event_output_event->elem.grid_event_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ", 
                "!!!!!!APIMalloc Failed for event_output_event->elem.grid_event_info"));
            status = NOT_OK;
            break;
        }
        memset(event_output_event->elem.grid_event_info,
                0, 
                (sizeof(MHSI_API_GRID_EVENT_INFO) * 
                (grid_window.max_no_of_events_per_service * grid_window.num_of_services)));
        
        /* Get the pseudo channel number from service_reference */
        status = APIServiceRefToPseudoCh(grid_window.service_ref, &ch_no, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ",
                "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));
            break;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ",
                "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
        }
        
        /* Tune to pseudo channel number using the droid tuning func */
        status = DROID_Channel_Tune(ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ",
                "DROID_Channel_Tune Failed, status:[%u]\n", status));
            break;
        }

        /* Retrieves event information based on the given input criteria */
        status = Test_MHSI_GetGridEventInfo(g_test_mhsi_grid_window_input[indx].testcase_id,
                                            &event_input_criteria,
                                            event_output_event);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrGridInfoForMultiServ",
                "!!!!!!Test_MHSI_GetGridEventInfo Failed", status));                        
        }

    }while(0);
    
    /* free mem */      
    if(event_output_event != NULL)
    {
        if(event_output_event->elem.grid_event_info != NULL)
        {   
            APIFree(event_output_event->elem.grid_event_info);
            event_output_event->elem.grid_event_info = NULL;
        }
        APIFree(event_output_event);
        event_output_event = NULL;
    }

    if(grid_window.service_ref != NULL)
    {
        APIFree(grid_window.service_ref);
        grid_window.service_ref = NULL;
    }


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrGridInfoForMultiServ", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_grid_window_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEventInfoWithInvalidServRef
 *
 * Description   : Retrieve event info with invalid service id
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEventInfoWithInvalidServRef(ULONG testcase_id)
{
    STATUS                          status = OK;
    USHORT                          ch_no = 0;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    void*                           mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithInvalidServRef",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_RETR_S_ID;   
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = TEST_MHSI_004_EVE_START_TIME; 
        event_input_date.num_of_events = TEST_MHSI_SINGLE_EVENT;    

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(event_input_date.num_of_events * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * event_input_date.num_of_events));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;

            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&event_input_date.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithInvalidServRef",
                    "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithInvalidServRef",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithInvalidServRef",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
                break;
            }
            
            /* invalid inputs */
            status = Test_MHSI_ValidateInvalidInput(testcase_id, 
                                            &event_input_date, 
                                            &event_input_criteria);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithInvalidServRef",
                    "!!!!!!Test_MHSI_ValidateInvalidInput failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, 
                                                        &event_output_event);
            if(mhsi_status == MHSI_API_STATUS_INFO_NOT_FOUND)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithInvalidServRef", 
                    "EXPECTED RESULT for invalid SERVICE ID"));         
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithInvalidServRef", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEventInfoWithInvalidServRef", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
        
    }while(0);
    
    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info = NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithInvalidServRef", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEventInfoWithZeroReqType
 *
 * Description   : Retrieve event info with null request type
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEventInfoWithZeroReqType(ULONG testcase_id)
{
    STATUS                          status = OK;
    USHORT                          ch_no = 0;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    void*                           mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithZeroReqType",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_RETR_S_ID;   
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = TEST_MHSI_004_EVE_START_TIME; 
        event_input_date.num_of_events = TEST_MHSI_SINGLE_EVENT;    

        /* NULL request type */
        event_input_criteria.request_type = 0;      

        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(event_input_date.num_of_events * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * event_input_date.num_of_events));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;

            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&event_input_date.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithZeroReqType",
                    "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithZeroReqType",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithZeroReqType",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, 
                                                        &event_output_event);
            if(mhsi_status == MHSI_API_STATUS_NOT_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithZeroReqType", 
                    "EXPECTED RESULT for NULL REQUEST TYPE"));          
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithZeroReqType", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEventInfoWithZeroReqType", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);
    
    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info= NULL;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithZeroReqType", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEventInfoWithNullEveInpCrit
 *
 * Description   : Retrieve event info with null event input
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEventInfoWithNullEveInpCrit(ULONG testcase_id)
{
    STATUS                          status = OK;
    USHORT                          ch_no = 0;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    void*                           mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithNullEveInpCrit",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_RETR_S_ID;   
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = TEST_MHSI_004_EVE_START_TIME; 
        event_input_date.num_of_events = TEST_MHSI_SINGLE_EVENT;    

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;        
        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(event_input_date.num_of_events * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * event_input_date.num_of_events));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;

            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&event_input_date.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveInpCrit",
                    "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveInpCrit",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveInpCrit",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information with NULL input criteria */
            mhsi_status = MHSI_API_GetEventInformation(NULL, 
                                                        &event_output_event);
            if(mhsi_status == MHSI_API_STATUS_NOT_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveInpCrit", 
                    "EXPECTED RESULT for NULL EVENT INPUT"));           
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveInpCrit", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEventInfoWithNullEveInpCrit", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);
    
    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info= NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithNullEveInpCrit", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_RetrEventInfoWithNullEveOtp
 *
 * Description   : Retrieve event info with null event output
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_RetrEventInfoWithNullEveOtp(ULONG testcase_id)
{
    STATUS                          status = OK;
    USHORT                          ch_no = 0;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    void*                           mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithNullEveOtp",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_RETR_S_ID;   
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = TEST_MHSI_004_EVE_START_TIME; 
        event_input_date.num_of_events = TEST_MHSI_SINGLE_EVENT;    

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;        
        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(event_input_date.num_of_events * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * event_input_date.num_of_events));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;

            /* Get the pseudo channel number from service_reference */
            status = APIServiceRefToPseudoCh(&event_input_date.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveOtp",
                    "!!!!!!APIServiceRefToPseudoCh failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveOtp",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveOtp",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information with NULL output criteria */
            mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, 
                                                        NULL);
            if(mhsi_status == MHSI_API_STATUS_NOT_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveOtp", 
                    "EXPECTED RESULT for NULL EVENT OUTPUT"));          
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_RetrEventInfoWithNullEveOtp", 
                    "!!!!!!MHSI_API_GetEventInformation Failed, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEventInfoWithNullEveOtp", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);
    
    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info= NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_RetrEventInfoWithNullEveOtp", 
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveDelNonTunedServ
 *
 * Description   : function to get PCR and validate event deletion
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveDelNonTunedServ(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        cur_eve_upd = false;
    bool        fut_eve_upd = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_021_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelNonTunedServ",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelNonTunedServ",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelNonTunedServ",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event deletion validation after first update */
        if((pcr > TEST_MHSI_021_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_021_PCR_VAL_AT_STREAM_END)) && 
            (cur_eve_upd == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelNonTunedServ",
                "curr_pcr:[%u] updt_pcr:[%u] str_end_pcr:[%u] cur_eve_upd:[%u]\n", 
                pcr, TEST_MHSI_021_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_021_PCR_VAL_AT_STREAM_END - TEST_MHSI_021_5SEC_PCR_VAL),
                cur_eve_upd));

            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));

            /* override, to get event info for non tuned service */
            event_input_criteria->criteria.event_date_time->service_ref.service_id = TEST_MHSI_NONTUNED_S_ID;
            
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelNonTunedServ",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate current event, which remain same before and after update */
            if(strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_021_CUR_EV_NAME_AFT_UPDATE) == 0) 
            {
                cur_eve_upd = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelNonTunedServ",
                    "event name miss match after first update"));

                status = NOT_OK;
                break;
            }  

            /* after update(future event deletion), the second event from current event(105_56483_Event_19) 
                will be "105_56483_Event_22", which was "105_56483_Event_21" before update.
                validate the same */
                
            if(strcmp(event_output_event->elem.event_info[2].event_name, 
                TEST_MHSI_021_FUT_EV_NAME_AFT_UPDATE) == 0) 
            {
                fut_eve_upd = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelNonTunedServ",
                    "event name miss match after first update"));

                status = NOT_OK;
                break;
            }   
        }

        /* on current and future event name match after update, break the loop */
        if((cur_eve_upd == true) && 
            (fut_eve_upd == true))
        {
            status = OK;
            break;
        }

        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelNonTunedServ",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
            
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelNonTunedServ", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveDelTunedServ
 *
 * Description   : function to get PCR and validate event deletion
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveDelTunedServ(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        after_1st_update = false;
    bool        after_2nd_update = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_022_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelTunedServ",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelTunedServ",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelTunedServ",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event duration validation after first update */
        if((pcr > TEST_MHSI_022_PCR_VAL_AT_1ST_UPDATE) && 
            (pcr < (TEST_MHSI_022_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_022_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelTunedServ",
                "curr_pcr:[%u] 1st_updt_pcr:[%u] 2nd_updt_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_022_PCR_VAL_AT_1ST_UPDATE,
                (TEST_MHSI_022_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_022_5SEC_PCR_VAL),
                after_1st_update));

            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                                
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelTunedServ",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* after update(current event deletion), the current event 
            will be "110_56422_Event_33", which was " 110_56422_Event_32" before update.
            validate the same */
                
            if(strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_022_EV_NAME_AFT_1ST_UPDATE) == 0) 
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelTunedServ",
                    "event name miss match after first update"));

                status = NOT_OK;
                break;
            }               
        }

        /* event deletion validation after second update */
        if((pcr > TEST_MHSI_022_PCR_VAL_AT_2ND_UPDATE) && 
            (pcr < (TEST_MHSI_022_PCR_VAL_AT_STREAM_END - TEST_MHSI_022_5SEC_PCR_VAL)) &&
            (after_2nd_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelTunedServ",
                "curr_pcr:[%u] 2nd_updt_pcr:[%u] s_end_pcr:[%u] after_2nd_update:[%u]\n", 
                pcr, TEST_MHSI_022_PCR_VAL_AT_2ND_UPDATE,
                (TEST_MHSI_022_PCR_VAL_AT_STREAM_END - TEST_MHSI_022_5SEC_PCR_VAL),
                after_2nd_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));

            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelTunedServ",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }
        
            /* after update(future event deletion), the third event from current event
            will be "110_56422_Event_37", which was "110_56422_Event_36" before update.
            validate the same */
            
            if(strcmp(event_output_event->elem.event_info[3].event_name, 
                TEST_MHSI_022_EV_NAME_AFT_2ND_UPDATE) == 0) 
            {
                after_2nd_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelTunedServ",
                    "event name miss match after second update"));

                status = NOT_OK;
                break;
            }
        }           

        /* on event name match after 1st and 2nd update break the loop */
        if((after_1st_update == true) && 
            (after_2nd_update == true))
        {
            status = OK;
            break;
        }
            
        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelTunedServ",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelTunedServ", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveDelEachSeg
 *
 * Description   : function to get PCR and validate event deletion for each segment
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveDelEachSeg(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        eve_upd = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_023_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelEachSeg",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelEachSeg",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelEachSeg",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event name validation after first update */
        if((pcr > TEST_MHSI_023_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_023_PCR_VAL_AT_STREAM_END - TEST_MHSI_023_5SEC_PCR_VAL)) && 
            (eve_upd == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelEachSeg",
                "curr_pcr:[%u] updt_pcr:[%u] str_end_pcr:[%u] cur_eve_upd:[%u]\n", 
                pcr, TEST_MHSI_023_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_023_PCR_VAL_AT_STREAM_END - TEST_MHSI_023_5SEC_PCR_VAL),
                eve_upd));

            memset(event_output_event->elem.event_info, 
                    0x00, 
                (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelEachSeg",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate */
            if((strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_023_CUR_EV_NAME_AFT_UPDATE) == 0) &&
               (strcmp(event_output_event->elem.event_info[1].event_name, 
                TEST_MHSI_023_FUT_EV_NAME_AFT_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[91].event_name, 
                TEST_MHSI_023_SEC_SEG_EV_NAME_AFT_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[186].event_name, 
                TEST_MHSI_023_THIRD_SEG_EV_NAME_AFT_UPDATE) == 0))
            {
                eve_upd = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelEachSeg",
                    "event name miss match after current or future update"));

                status = NOT_OK;
                break;
            }               
        }

        /* on event name match after update, break the loop */
        if(eve_upd == true) 
        {
            status = OK;
            break;
        }

        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelEachSeg",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelEachSeg", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveDurNonTunedServ
 *
 * Description   : function to get PCR and validate event duration
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveDurNonTunedServ(USHORT indx,
                        XCONNECTION *xconn,
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        after_1st_update = false;
    
    cur_time = OSTimeGet(); /* current time */
    stream_len_time = cur_time + TEST_MHSI_024_STREAM_LENGTH; /* current time + stream length(in ticks) */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDurNonTunedServ",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurNonTunedServ",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);
        
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurNonTunedServ",
                "PCR Value, pcr:[%u]\n", pcr));
        }   
    
        /* event duration validation after first update */
        if((pcr > TEST_MHSI_024_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_024_PCR_VAL_AT_STREAM_END - TEST_MHSI_024_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurNonTunedServ",
                "curr_pcr:[%u] updt_pcr:[%u] stream_end_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_024_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_024_PCR_VAL_AT_STREAM_END - TEST_MHSI_024_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));


            /* override service id , for non tuned service event info */
            event_input_criteria->criteria.event_date_time->service_ref.service_id = TEST_MHSI_NONTUNED_S_ID;

                        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDurNonTunedServ",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }
        
            /* after update(change in current event duration),
            non tuned current event("105_56483_Event_33") duration will be "600s", which was "900s" before update.
            validate the same and also event name */
            
            if((strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_024_CUR_EVENT_NAME) == 0) &&
                (event_output_event->elem.event_info->duration 
                == TEST_MHSI_025_EV_DURATION_AFT_1ST_UPDATE))
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDurNonTunedServ",
                    "Test_MHSI_GetEventInfo, event duration miss match after first update"));

                status = NOT_OK;
                break;
            }               
        }
    
        /* on event name match after 1st update break the loop */
        if(after_1st_update == true)
        {
            status = OK;
            break;
        }

        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurNonTunedServ",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
        
    }while(1);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDurNonTunedServ", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveDurTunedServ
 *
 * Description   : function to get PCR and validate event duration
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveDurTunedServ(USHORT indx,
                        XCONNECTION *xconn,
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        after_1st_update = false;
    bool        after_2nd_update = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_025_STREAM_LENGTH;/* current time + stream length(in ticks) */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDurTunedServ",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurTunedServ",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);
        
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurTunedServ",
                "PCR Value, pcr:[%u]\n", pcr));
        }   
    
        /* event duration validation after first update */
        if((pcr > TEST_MHSI_025_PCR_VAL_AT_1ST_UPDATE) && 
            (pcr < (TEST_MHSI_025_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_025_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurTunedServ",
                "curr_pcr:[%u] 1st_updt_pcr:[%u] 2nd_updt_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_025_PCR_VAL_AT_1ST_UPDATE,
                (TEST_MHSI_025_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_025_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDurTunedServ",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* after update(change in current event duration),
            current event(110_56415_Event_42) duration will be "600s", which was "900s" before update.
            validate the same and also event name */
            
            if((strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_025_CUR_EVENT_NAME) == 0) &&
                (event_output_event->elem.event_info->duration == 
                TEST_MHSI_025_EV_DURATION_AFT_1ST_UPDATE))
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDurTunedServ",
                    "Test_MHSI_GetEventInfo, event duration miss match after first update"));

                status = NOT_OK;
                break;
            }               
        }
        
        /* event duration validation after second update */
        if((pcr > TEST_MHSI_025_PCR_VAL_AT_2ND_UPDATE) && 
            (pcr < (TEST_MHSI_025_PCR_VAL_AT_STREAM_END - (TEST_MHSI_025_5SEC_PCR_VAL + TEST_MHSI_025_5SEC_PCR_VAL))) &&
            (after_2nd_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurTunedServ",
                "curr_pcr:[%u] 2nd_updt_pcr:[%u] s_end_pcr:[%u] after_2nd_update:[%u]\n", 
                pcr, TEST_MHSI_025_PCR_VAL_AT_2ND_UPDATE,
                (TEST_MHSI_025_PCR_VAL_AT_STREAM_END - (TEST_MHSI_025_5SEC_PCR_VAL + TEST_MHSI_025_5SEC_PCR_VAL)),
                after_2nd_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
        
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDurTunedServ",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* after update(change in future event duration),
            future event(110_56415_Event_43) duration will be "1200s", which was "900s" before update.
            validate the same and also event name */
            
            event_output_event->elem.event_info++;
            if((strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_025_FUT_EVENT_NAME) == 0) &&
                (event_output_event->elem.event_info->duration 
                == TEST_MHSI_025_EV_DURATION_AFT_2ND_UPDATE))
            {
                after_2nd_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDurTunedServ",
                    "Test_MHSI_GetEventInfo, event duration miss match after second update"));
            
                status = NOT_OK;
                break;
            }
        }   
        

        /* on event name match after 1st and 2nd update break the loop */
        if((after_1st_update == true) && 
            (after_2nd_update == true))
        {
            status = OK;
            break;
        }

        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)    /* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDurTunedServ",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
        
    }while(1);
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDurTunedServ", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveNameAndSynop
 *
 * Description   : function to get PCR and validate name, synopsis and parental rating
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveNameAndSynop(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    bool        cur_eve_upd = false;
    bool        fut_eve_upd = false;
    UBYTE       *PCR_data1 = pcr_val.value;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_026_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveNameAndSynop",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveNameAndSynop",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveNameAndSynop",
                "PCR Value, pcr:[%u]\n", pcr));
        }   


        /* event duration validation after first update */
        if((pcr > TEST_MHSI_026_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_026_PCR_VAL_AT_STREAM_END - TEST_MHSI_026_5SEC_PCR_VAL)) && 
            (cur_eve_upd == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveNameAndSynop",
                "curr_pcr:[%u] updt_pcr:[%u] str_end_pcr:[%u] cur_eve_upd:[%u]\n", 
                pcr, TEST_MHSI_026_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_026_PCR_VAL_AT_STREAM_END - TEST_MHSI_026_5SEC_PCR_VAL),
                cur_eve_upd));

            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveNameAndSynop",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }
            
            /* after update(change in current event name and event synopsis),
            current event name will be "110_56485_Event_27_Droid_Upd", which was "110_56485_Event_27" before update and
            current event synopsis will be "110_Descr_27_Droid_Upd", which was "110_Descr_27" before update
            validate the same*/
            
            if((strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_026_CUR_EV_NAME_AFT_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info->event_description, 
                TEST_MHSI_026_CUR_EV_SYNOP_AFT_UPDATE) == 0))
            {
                cur_eve_upd = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveNameAndSynop",
                    "event name miss match after current update"));

                status = NOT_OK;
                break;
            }               

            /* after update(change in future event name and event synopsis),
            future event name will be "110_56485_Event_29_Droid_Upd", which was "110_56485_Event_29" before update and
            future event synopsis will be "110_Descr_29_Droid_Upd", which was "110_Descr_29" before update
            validate the same*/
            
            if((strcmp(event_output_event->elem.event_info[2].event_name, 
                TEST_MHSI_026_FUT_EV_NAME_AFT_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[2].event_description, 
                TEST_MHSI_026_FUT_EV_SYNOP_AFT_UPDATE) == 0))
            {
                fut_eve_upd = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveNameAndSynop",
                    "event name miss match after future update"));

                status = NOT_OK;
                break;
            }               
        }

        /* on current and future event name match after update, break the loop */
        if((cur_eve_upd == true) &&
            (fut_eve_upd == true))
        {
            status = OK;
            break;
        }

        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveNameAndSynop",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveNameAndSynop", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveInEachSeg
 *
 * Description   : function to get PCR and validate event update in all segment
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveInEachSeg(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    bool        eve_upd = false;
    UBYTE       *PCR_data1 = pcr_val.value;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_027_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveInEachSeg",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveInEachSeg",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveInEachSeg",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event name validation after first update */
        if((pcr > TEST_MHSI_027_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_027_PCR_VAL_AT_STREAM_END - TEST_MHSI_027_5SEC_PCR_VAL)) && 
            (eve_upd == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveInEachSeg",
                "curr_pcr:[%u] updt_pcr:[%u] str_end_pcr:[%u] cur_eve_upd:[%u]\n", 
                pcr, TEST_MHSI_027_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_027_PCR_VAL_AT_STREAM_END - TEST_MHSI_027_5SEC_PCR_VAL),
                eve_upd));

            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveInEachSeg",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate */
            if((strcmp(event_output_event->elem.event_info->event_name, 
                TEST_MHSI_027_CUR_EV_NAME_AFT_UPDATE) == 0) &&
              (strcmp(event_output_event->elem.event_info[1].event_name, 
                    TEST_MHSI_027_NEXT_EV_NAME_AFT_UPDATE) == 0) &&         
                (strcmp(event_output_event->elem.event_info[3].event_name, 
                  TEST_MHSI_027_FUT_EV_NAME_AFT_UPDATE) == 0))
            {
                eve_upd = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveInEachSeg",
                    "event name miss match after current update"));

                status = NOT_OK;
                break;
            }               
        }

        /* on current and future event name match after update, break the loop */
        if(eve_upd == true) 
        {
            status = OK;
            break;
        }

        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveInEachSeg",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));
            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveInEachSeg", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdDayCrossOver
 *
 * Description   : function to get PCR and validate day cross over update
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdDayCrossOver(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    bool        after_1st_update = false;
    bool        after_2nd_update = false;
    UBYTE       *PCR_data1 = pcr_val.value;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_029_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdDayCrossOver",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdDayCrossOver",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdDayCrossOver",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event name validation after first update */
        if((pcr > TEST_MHSI_029_PCR_VAL_AT_1ST_UPDATE) && 
            (pcr < (TEST_MHSI_029_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_029_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdDayCrossOver",
                "curr_pcr:[%u] 1st_updt_pcr:[%u] 2nd_updt_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_029_PCR_VAL_AT_1ST_UPDATE,
                (TEST_MHSI_029_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_029_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdDayCrossOver",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate day cross over event name after event name update */
            if((strcmp(event_output_event->elem.event_info[72].event_name, 
                TEST_MHSI_029_CUR_EV_NAME_AFT_1ST_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[73].event_name, 
                TEST_MHSI_029_FUT_EV_NAME_AFT_1ST_UPDATE) == 0))
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdDayCrossOver",
                    "event name miss match after first update"));
        
                status = NOT_OK;
                break;
            }               
        }
            
        /* event deletion validation after second update */
        if((pcr > TEST_MHSI_029_PCR_VAL_AT_2ND_UPDATE) && 
            (pcr < (TEST_MHSI_029_PCR_VAL_AT_STREAM_END - TEST_MHSI_029_5SEC_PCR_VAL)) &&
            (after_2nd_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdDayCrossOver",
                "curr_pcr:[%u] 2nd_updt_pcr:[%u] s_end_pcr:[%u] after_2nd_update:[%u]\n", 
                pcr, TEST_MHSI_029_PCR_VAL_AT_2ND_UPDATE,
                (TEST_MHSI_029_PCR_VAL_AT_STREAM_END - TEST_MHSI_029_5SEC_PCR_VAL),
                after_2nd_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
        
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdDayCrossOver",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate day cross over event name after event delete update */
            if((strcmp(event_output_event->elem.event_info[72].event_name, 
                TEST_MHSI_029_CUR_EV_NAME_AFT_2ND_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[73].event_name, 
                TEST_MHSI_029_FUT_EV_NAME_AFT_2ND_UPDATE) == 0))
            {
                after_2nd_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdDayCrossOver",
                    "event name miss match after second update"));
        
                status = NOT_OK;
                break;
            }
        }           
        
        /* on event name match after 1st and 2nd update break the loop */
        if((after_1st_update == true) && 
            (after_2nd_update == true))
        {
            status = OK;
            break;
        }
        
        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdDayCrossOver",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));

            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdDayCrossOver", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveCrossOver
 *
 * Description   : function to get PCR and validate event cross over update
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveCrossOver(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    bool        after_1st_update = false;
    bool        after_2nd_update = false;
    UBYTE       *PCR_data1 = pcr_val.value;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_030_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveCrossOver",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveCrossOver",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveCrossOver",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event name validation after first update */
        if((pcr > TEST_MHSI_030_PCR_VAL_AT_1ST_UPDATE) && 
            (pcr < (TEST_MHSI_030_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_030_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveCrossOver",
                "curr_pcr:[%u] 1st_updt_pcr:[%u] 2nd_updt_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_030_PCR_VAL_AT_1ST_UPDATE,
                (TEST_MHSI_030_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_030_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveCrossOver",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate event name after event cross over update */
            if((strcmp(event_output_event->elem.event_info[5].event_name, 
                TEST_MHSI_030_CUR_EV_NAME_AFT_1ST_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[6].event_name, 
                TEST_MHSI_030_FUT_EV_NAME_AFT_1ST_UPDATE) == 0))
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveCrossOver",
                    "event name miss match after first update"));
        
                status = NOT_OK;
                break;
            }
        }
            
        /* event deletion validation after second update */
        if((pcr > TEST_MHSI_030_PCR_VAL_AT_2ND_UPDATE) && 
            (pcr < (TEST_MHSI_030_PCR_VAL_AT_STREAM_END - TEST_MHSI_030_5SEC_PCR_VAL)) &&
            (after_2nd_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveCrossOver",
                "curr_pcr:[%u] 2nd_updt_pcr:[%u] s_end_pcr:[%u] after_2nd_update:[%u]\n", 
                pcr, TEST_MHSI_030_PCR_VAL_AT_2ND_UPDATE,
                (TEST_MHSI_030_PCR_VAL_AT_STREAM_END - TEST_MHSI_030_5SEC_PCR_VAL),
                after_2nd_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
        
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveCrossOver",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate event after event cross over update */
            if((strcmp(event_output_event->elem.event_info[5].event_name, 
                TEST_MHSI_030_CUR_EV_NAME_AFT_2ND_UPDATE) == 0) &&
                (strcmp(event_output_event->elem.event_info[6].event_name, 
                TEST_MHSI_030_FUT_EV_NAME_AFT_2ND_UPDATE) == 0))
            {
                after_2nd_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveCrossOver",
                    "event name miss match after second update"));
        
                status = NOT_OK;
                break;
            }
        }           
        
        /* on event name match after 1st and 2nd update break the loop */
        if((after_1st_update == true) && (after_2nd_update == true))
        {
            status = OK;
            break;
        }
        
        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveCrossOver",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));

            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveCrossOver", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdSeriesLinkEve
 *
 * Description   : function to get PCR and validate series link event addition update
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_GROUP_INPUT_CRITERIA *input_criteria,
 *                 [out]MHSI_API_GROUP_OUTPUT  *output
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdSeriesLinkEve(USHORT indx,
                        XCONNECTION                     *xconn,                     
                        MHSI_API_GROUP_INPUT_CRITERIA   *input_criteria,
                        MHSI_API_GROUP_OUTPUT           *output)
{
    APP_PCR             pcr_val = {{0}};
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS              status = NOT_OK;
    STATUS              api_status = NOT_OK;
    ULONG               cur_time =0;
    ULONG               loop_time =0;
    ULONG               stream_len_time = 0;
    ULONG               group_index = 0;
    long                pcr;
    UBYTE               *PCR_data1 = pcr_val.value;
    bool                after_1st_update = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_031_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdSeriesLinkEve",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdSeriesLinkEve",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdSeriesLinkEve",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event name validation after first update */
        if((pcr > TEST_MHSI_031_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_031_PCR_VAL_AT_STREAM_END - TEST_MHSI_031_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdSeriesLinkEve",
                "curr_pcr:[%u] updt_pcr:[%u] s_end_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_031_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_031_PCR_VAL_AT_STREAM_END - TEST_MHSI_031_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(output->elem.by_crid_info, 
                    0x00, 
                    sizeof(MHSI_API_CRID_AND_EVENT_INFO));

            /* get group info, retrieve only group events */
            mhsi_status =  MHSI_API_GetGroupInformation(input_criteria,
                                                        output);
            if(mhsi_status == MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSeriesLinkEve", 
                    "\n==================\n->num_of_results:[%u]",
                    output->num_of_results));
            
                if(output->num_of_results != 0)
                {           
                    for(group_index = 0; group_index < (output->num_of_results); group_index++)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdSeriesLinkEve", 
                            "\n==================\n->service_id:[%u]\n->event_id:[%u]\n->duration:[%u]\n->event_name:[%s]\n->event_name_length:[%u]",
                            output->elem.by_crid_info[group_index].serv_ref.service_id,
                            output->elem.by_crid_info[group_index].event_id,
                            output->elem.by_crid_info[group_index].duration,
                            output->elem.by_crid_info[group_index].event_name,
                            output->elem.by_crid_info[group_index].event_name_length));
                
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdSeriesLinkEve", 
                            "\n->event_rating:[%u]\n->start_date_time:[%u]\n->content_nibbles:[%u]\n->user_nibbles:[%u]\n",
                            output->elem.by_crid_info[group_index].event_rating,
                            output->elem.by_crid_info[group_index].start_date_time,
                            output->elem.by_crid_info[group_index].content_nibbles,
                            output->elem.by_crid_info[group_index].user_nibbles));  

                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdSeriesLinkEve", 
                            "\n->group_id:[%u]\n->group_type:[%d]\n->group_expiration_time:[%u]\n->program_id:[%u]\n->program_expiration_time:[%u]\n==================\n",
                            output->elem.by_crid_info[group_index].group_id,
                            output->elem.by_crid_info[group_index].group_type,
                            output->elem.by_crid_info[group_index].group_expiration_time,
                            output->elem.by_crid_info[group_index].program_id,
                            output->elem.by_crid_info[group_index].program_expiration_time));

                        /* validate, num_of_results(num of series link event) should always be 6 and 
                        the group id for all these events should be same, 11948 */
                        if((output->elem.by_crid_info[group_index].group_id == TEST_MHSI_031_GROUP_ID) &&
                            (output->num_of_results == TEST_MHSI_031_NUM_OF_RESULTS))
                        {
                            after_1st_update = true;
                        }
                        else
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                                "Test_MHSI_UpdSeriesLinkEve",
                                "event name miss match after first update"));
                            
                            status = NOT_OK;
                            break;
                        }
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "Test_MHSI_UpdSeriesLinkEve", 
                        "!!!!!!Num_of_results is zero, MHSI_API_GetGroupInformation Failed, mhsi_status:[0x%x]",
                        mhsi_status));
                    status = NOT_OK;
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSeriesLinkEve", 
                    "MHSI_API_GetGroupInformation, mhsi_status:[0x%x]",
                    mhsi_status));
            
                status = NOT_OK;
            }
        }
        
        /* on event name match after 1st and 2nd update break the loop */
        if(after_1st_update == true) 
        {
            status = OK;
            break;
        }
        
        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdSeriesLinkEve",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));

            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdSeriesLinkEve", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdSIModification
 *
 * Description   : function to test SI modification
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_GROUP_INPUT_CRITERIA *input_criteria,
 *                 [out]MHSI_API_GROUP_OUTPUT  *output
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdSIModification(USHORT indx,
                        XCONNECTION                     *xconn,                     
                        MHSI_API_GROUP_INPUT_CRITERIA   *input_criteria,
                        MHSI_API_GROUP_OUTPUT           *output)
{
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    STATUS                          status = OK;
    ULONG                           cur_time =0;
    void*                           mem_handle_event_info = NULL;
    NDS_TIME                        *nds_time = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdSIModification",
        "[indx]:[%u],testcase_id:[%u] ------ Entry", 
        indx, g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_UPD_S_ID;
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = g_test_mhsi_eve_date_input[indx].start_date_time; 
        event_input_date.num_of_events = g_test_mhsi_eve_date_input[indx].num_events;   
        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(sizeof(MHSI_API_EVENT_INFO) * (event_input_date.num_of_events));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * event_input_date.num_of_events));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;
            
            /* Retrieves event information based on the given input criteria */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            &event_input_criteria,
                                            &event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSIModification",
                    "!!!!!!Test_MHSI_GetEventInfo Failed, status:[%u]", status));   

                break;
            }

            nds_time = (ULONG *)APIMalloc(sizeof(ULONG));
            if(NULL == nds_time)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSIModification", 
                    "!!!!!memory allocation failed for nds_time"));
                
                status = NOT_OK;
                break;
            }

            memset(nds_time, 0x00, (sizeof(ULONG)));

            /* Function to get the local Current date & time */
            status = APIGetLocalNdsCurrentTime(nds_time);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSIModification",
                    "!!!!!APIGetLocalNdsCurrentTime Failed, status:[%u]\n", status));
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdSIModification",
                "APIGetLocalNdsCurrentTime nds_time:[%u], status:[%u]\n", nds_time, status));
            
            /* convert current time to epoch */
            cur_time = MHSI_CONVERT_TO_EPOCH(nds_time->mjd, nds_time->mutc);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdSIModification",
                "\n->cur_time:[%u], f_test_mhsi_1st_segment_start_time:[%u], f_test_mhsi_1st_segment_end_time:[%u]\n", 
                cur_time, 
                f_test_mhsi_1st_segment_start_time,
                f_test_mhsi_1st_segment_end_time));
            
            /* validate current time to be between start and end time of first segment */
            if((f_test_mhsi_1st_segment_start_time < cur_time) &&
                (cur_time < f_test_mhsi_1st_segment_end_time))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSIModification",
                    "Current time is in between first segment start and end time. Hence Validated"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdSIModification",
                    "!!!!!!Current time is not in between first segment start and end time"));
                status = NOT_OK;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdSIModification", 
                "!!!!!memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
        
    }while(0); 

    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
        mem_handle_event_info = NULL;
    }

    if(nds_time != NULL)
    {
        APIFree(nds_time);
        nds_time = NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdSIModification", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdFiveMinEveForFourDays
 *
 * Description   : Update five mins event for 4 days
 *
 * Param         : [in]USHORT indx,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdFiveMinEveForFourDays(USHORT indx)
{
    STATUS                              status = OK;
    USHORT                              ch_no = 0;
    MHSI_API_EVENT_INPUT_GRID_WINDOW    grid_window;
    MHSI_API_EVENT_INPUT_CRITERIA       event_input_criteria;
    MHSI_API_EVENT_OUTPUT               event_output_event;
    void*                               mem_handle_grid_info = NULL;
    NDS_TIME                            *nds_time = NULL;
    bool                                after_1st_update = false;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdFiveMinEveForFourDays",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_grid_window_input[indx].testcase_id));

    do
    {
        nds_time = (ULONG *)APIMalloc(sizeof(ULONG));
        if(NULL == nds_time)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdFiveMinEveForFourDays", 
                "!!!!!memory allocation failed for nds_time"));

            status = NOT_OK;
            break;
        }
        memset(nds_time, 0x00, (sizeof(ULONG)));

        /* Function to get the local Current date & time */
        status = APIGetLocalNdsCurrentTime(nds_time);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdFiveMinEveForFourDays",
                "!!!!!APIGetLocalNdsCurrentTime Failed, status:[%u]\n", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_UpdFiveMinEveForFourDays",
            "APIGetLocalNdsCurrentTime nds_time:[%u], mjd:[%u], mutc:[%u], status:[%u]\n", 
            *nds_time, nds_time->mjd, nds_time->mutc, status));


        grid_window.service_ref = APIMalloc(sizeof(MHSI_API_SERVICE_REF));
        if(NULL == grid_window.service_ref)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdFiveMinEveForFourDays", 
                "!!!!!!APIMalloc Failed for grid_window.service_ref"));
            status = NOT_OK;
            break;
        }

        memset(grid_window.service_ref,0,sizeof(MHSI_API_SERVICE_REF));
        
        grid_window.service_ref->service_id = TEST_MHSI_UPD_S_ID;
        grid_window.service_ref->ts_id = TEST_MHSI_TS_ID;
        grid_window.service_ref->network_id = TEST_MHSI_N_ID;
        grid_window.win_start_time =  g_test_mhsi_eve_date_input[indx].start_date_time;
        grid_window.win_end_time  = grid_window.win_start_time + TEST_MHSI_039_DURATION;
        grid_window.max_no_of_events_per_service = g_test_mhsi_eve_date_input[indx].num_events;
        grid_window.num_of_services = TEST_MHSI_039_NUM_SERVICES;
                    
        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS;
        event_input_criteria.criteria.grid_window = &grid_window;

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_UpdFiveMinEveForFourDays",
            "service_id:[%u], ts_id:[%u], network_id:[%u], win_start_time:[%u]", 
            grid_window.service_ref->service_id,
            grid_window.service_ref->ts_id,
            grid_window.service_ref->network_id,
            grid_window.win_start_time));
        
        mem_handle_grid_info = (void *)APIMalloc(grid_window.max_no_of_events_per_service * 
                                    sizeof(MHSI_API_GRID_EVENT_INFO));
        if(NULL != mem_handle_grid_info)
        {
            memset(mem_handle_grid_info, 
                    0x00, 
                        (grid_window.max_no_of_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO)));

            event_output_event.elem.grid_event_info = 
                                    (MHSI_API_GRID_EVENT_INFO*)mem_handle_grid_info;

            /* Get the pseudo channel number from service_reference */      
            status = APIServiceRefToPseudoCh(grid_window.service_ref, &ch_no, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdFiveMinEveForFourDays",
                    "!!!!!!!APIServiceRefToPseudoCh Failed, status:[%u]\n", status));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdFiveMinEveForFourDays",
                    "APIServiceRefToPseudoCh PASSED, ch_no:[%u], status:[%u]\n", ch_no, status));
            }
        
            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdFiveMinEveForFourDays",
                    "DROID_Channel_Tune Failed, status:[%u]\n", status));
                break;
            }

            /* Retrieves event information based on the given input criteria */
            status = Test_MHSI_GetGridEventInfo(g_test_mhsi_grid_window_input[indx].testcase_id,
                                                &event_input_criteria,
                                                &event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdFiveMinEveForFourDays",
                    "!!!!!!Test_MHSI_GetGridEventInfo Failed", status));  
                break;
            }

            /* validate, num of results should be (288-255 = 33), 
            as requested number of events(288) for 24 hrs with duration each of 5 mins, is greater than 255, 
            which is threshold for num_of_events provided by MHSI */
            if(event_output_event.num_of_results == TEST_MHSI_039_NUM_OF_RESULTS)
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdFiveMinEveForFourDays",
                    "event name miss match after first update"));
                
                status = NOT_OK;
                break;
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdFiveMinEveForFourDays", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);  

    /* free mem */      
    if(mem_handle_grid_info != NULL)
    {
        APIFree(mem_handle_grid_info);
        mem_handle_grid_info = NULL;
    }
    
    if(grid_window.service_ref != NULL)
    {
        APIFree(grid_window.service_ref);
        grid_window.service_ref = NULL;
    }
    
    if(nds_time != NULL)
    {
        APIFree(nds_time);
        nds_time = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdFiveMinEveForFourDays", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_grid_window_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveDelAndAdd
 *
 * Description   : function to get PCR and validate deletion and adding the same event
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveDelAndAdd(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        after_1st_update = false;
    bool        after_2nd_update = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_040_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelAndAdd",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelAndAdd",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelAndAdd",
                "PCR Value, pcr:[%u]\n", pcr));
        }   

        /* event name validation after first update */
        if((pcr > TEST_MHSI_040_PCR_VAL_AT_1ST_UPDATE) && 
            (pcr < (TEST_MHSI_040_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_040_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelAndAdd",
                "curr_pcr:[%u] 1st_updt_pcr:[%u] 2nd_updt_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_040_PCR_VAL_AT_1ST_UPDATE,
                (TEST_MHSI_040_PCR_VAL_AT_2ND_UPDATE - TEST_MHSI_040_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelAndAdd",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate future event name("110_56505_Event_29") 
            after deleting the event "110_56505_Event_28" */
            if(strcmp(event_output_event->elem.event_info[2].event_name, 
                TEST_MHSI_040_FUT_EV_NAME_AFT_1ST_UPDATE) == 0)
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelAndAdd",
                    "event name miss match after first update"));
        
                status = NOT_OK;
                break;
            }               
        }
            
        /* event deletion validation after second update */
        if((pcr > TEST_MHSI_040_PCR_VAL_AT_2ND_UPDATE) && 
            (pcr < (TEST_MHSI_040_PCR_VAL_AT_STREAM_END - TEST_MHSI_040_5SEC_PCR_VAL)) &&
            (after_2nd_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelAndAdd",
                "curr_pcr:[%u] 2nd_updt_pcr:[%u] s_end_pcr:[%u] after_2nd_update:[%u]\n", 
                pcr, TEST_MHSI_040_PCR_VAL_AT_2ND_UPDATE,
                (TEST_MHSI_040_PCR_VAL_AT_STREAM_END - TEST_MHSI_040_5SEC_PCR_VAL),
                after_2nd_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
        
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelAndAdd",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate future event name after adding the deleted event "110_56505_Event_28" */
            if(strcmp(event_output_event->elem.event_info[2].event_name, 
                TEST_MHSI_040_FUT_EV_NAME_AFT_2ND_UPDATE) == 0)
            {
                after_2nd_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveDelAndAdd",
                    "event name miss match after second update"));
        
                status = NOT_OK;
                break;
            }
        }           
        
        /* on event name match after 1st and 2nd update break the loop */
        if((after_1st_update == true) && 
            (after_2nd_update == true))
        {
            status = OK;
            break;
        }
        
        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveDelAndAdd",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));

            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveDelAndAdd", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdEveGenre
 *
 * Description   : function to get PCR and validate event genre update
 *
 * Param         : [in]USHORT indx
 *                 [in]XCONNECTION *xconn,                      
 *                 [in]MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria,
 *                 [out]MHSI_API_EVENT_OUTPUT  *event_output_event
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdEveGenre(USHORT indx,
                        XCONNECTION *xconn,                     
                        MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria,
                        MHSI_API_EVENT_OUTPUT           *event_output_event)
{
    APP_PCR     pcr_val = {{0}};
    STATUS      status = NOT_OK;
    STATUS      api_status = NOT_OK;
    ULONG       cur_time =0;
    ULONG       loop_time =0;
    ULONG       stream_len_time = 0;
    long        pcr;
    UBYTE       *PCR_data1 = pcr_val.value;
    bool        after_1st_update = false;
    
    cur_time = OSTimeGet();/* current time */
    stream_len_time = cur_time + TEST_MHSI_041_STREAM_LENGTH;/* current time + stream length(in ticks) */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveGenre",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        /* get PCR values */
        api_status = APIGetLastPcrAndPts(*xconn, 
                                        0, 
                                        NULL, 
                                        &pcr_val);
        if(OK != api_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_UpdEveGenre",
                "!!!!! APIGetLastPcrAndPts - FAILED, api_status=[%u]", api_status));
            break;
        }
        else
        {
            pcr = ((long)PCR_data1[0]>>4)|((long)PCR_data1[1]<<4)|
                  ((long)PCR_data1[2]<<12)|((long)PCR_data1[3]<<20)|
                  ((long)(PCR_data1[4]&0x01)<<28);

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveGenre",
                "PCR Value, pcr:[%u]\n", pcr));
        }

        /* event name validation after first update */
        if((pcr > TEST_MHSI_041_PCR_VAL_AT_UPDATE) && 
            (pcr < (TEST_MHSI_041_PCR_VAL_AT_STREAM_END - TEST_MHSI_041_5SEC_PCR_VAL)) && 
            (after_1st_update == false))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveGenre",
                "curr_pcr:[%u] updt_pcr:[%u] s_end_pcr:[%u] after_1st_update:[%u]\n", 
                pcr, TEST_MHSI_041_PCR_VAL_AT_UPDATE,
                (TEST_MHSI_041_PCR_VAL_AT_STREAM_END - TEST_MHSI_041_5SEC_PCR_VAL),
                after_1st_update));
        
            memset(event_output_event->elem.event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_criteria->criteria.event_date_time->num_of_events)));
                        
            /* get event info */
            status = Test_MHSI_GetEventInfo(g_test_mhsi_eve_date_input[indx].testcase_id,
                                            event_input_criteria, 
                                            event_output_event);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdEveGenre",
                    "!!!!! Test_MHSI_GetEventInfo - FAILED, status=[%u]", status));
                break;
            }

            /* validate the updated genres */           
            if((event_output_event->elem.event_info[0].content_nibbles == TEST_MHSI_41_UPD_GENRE_EVE_19) &&
               (event_output_event->elem.event_info[1].content_nibbles == TEST_MHSI_41_UPD_GENRE_EVE_20) &&
               (event_output_event->elem.event_info[2].content_nibbles == TEST_MHSI_41_UPD_GENRE_EVE_21) &&
               (event_output_event->elem.event_info[3].content_nibbles == TEST_MHSI_41_UPD_GENRE_EVE_22) &&
               (event_output_event->elem.event_info[4].content_nibbles == TEST_MHSI_41_UPD_GENRE_EVE_23)) 
            {
                after_1st_update = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdEveGenre",
                    "event genre miss match after second update"));
        
                status = NOT_OK;
                break;
            }
        }

        
        /* on event name match after 1st and 2nd update break the loop */
        if(after_1st_update == true) 
        {
            status = OK;
            break;
        }

        
        loop_time = OSTimeGet();    
        if(loop_time >= stream_len_time)/* if looping time exceeds stream length */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdEveGenre",
                "!!!!!!!Loop time exceeded max time: loop_time:[%u], stream_len_time:[%u]\n", 
                loop_time, stream_len_time));

            status = NOT_OK;
            break;
        }
        
    }while(1);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdEveGenre", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);

}

/******************************************************************************
 * Function Name : Test_MHSI_InputCriteriaForSearch
 *
 * Description   : function for input to perform search
 *
 * Param         : [in]USHORT indx,
 *                 [in]MHSI_QC_SEARCH_ELEM_BASIC_EVENT *basic_event
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_InputCriteriaForSearch(USHORT indx,
                                    MHSI_QC_SEARCH_ELEM_BASIC_EVENT *basic_event)
{
    STATUS          status = OK;
    ULONG           cur_time =0;
    NDS_TIME        *nds_time = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_InputCriteriaForSearch",
        "[testcase_id]:[%u] ------ Entry", g_test_mhsi_search_input[indx].testcase_id));

    do
    {
        /* get the current nds time */
        nds_time = (ULONG *)APIMalloc(sizeof(ULONG));
        if(NULL == nds_time)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_InputCriteriaForSearch", 
                "!!!!!memory allocation failed for nds_time"));
            
            status = NOT_OK;
            break;
        }
        memset(nds_time, 0x00, (sizeof(ULONG)));
            
        /* Function to get the local Current date & time */
        status = APIGetLocalNdsCurrentTime(nds_time);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_InputCriteriaForSearch",
                "!!!!!APIGetLocalNdsCurrentTime Failed, status:[%u]\n", status));
            break;
        }
    
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_InputCriteriaForSearch",
            "APIGetLocalNdsCurrentTime nds_time:[%u], status:[%u]\n", 
            nds_time, status));

        /* convert current time to epoch */
        cur_time = MHSI_CONVERT_TO_EPOCH(nds_time->mjd, nds_time->mutc);
    
        switch(g_test_mhsi_search_input[indx].testcase_id)
        {
            case MHSI_TESTCASE_042: /* search a string in an event name */
            case MHSI_TESTCASE_043: /* search a string in a synopsis */
            case MHSI_TESTCASE_044: /* search minimum character */
            case MHSI_TESTCASE_045: /* search invalid event name */
            case MHSI_TESTCASE_046: /* search complete event name */
            case MHSI_TESTCASE_047: /* search complete synopsis */
            {
                strcpy(basic_event->input_text, g_test_mhsi_search_input[indx].input_text);
                basic_event->input_text_length = strlen(basic_event->input_text); 
                basic_event->input_time.events_at_time.event_date_time = cur_time;
                basic_event->search_combo = g_test_mhsi_search_input[indx].search_combo;
                basic_event->sort_field = MHSI_API_SORT_ON_EVENT_START_TIME;
                basic_event->search_type = MHSI_API_SEARCH_TYPE_WILD_CARD;
            }
            break;
            
            default:
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_InputCriteriaForSearch",
                    "!!!!!!!!!default case"));
                status = NOT_OK;
            }
            break;      
        }
    }while(0);
    
    /* free mem */
    if(nds_time != NULL)
    {
        APIFree(nds_time);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_InputCriteriaForSearch", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_search_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_GetSearchResults
 *
 * Description   : function to retrieve search results
 *
 * Param         : [in]USHORT indx, 
 *                 [in]MHSI_API_SEARCH_HANDLE *search_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_GetSearchResults(USHORT indx, 
                                        MHSI_API_SEARCH_HANDLE *search_handle)
{
    STATUS                              status = OK;
    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria;
    MHSI_API_SEARCH_RESULT              search_results;
    MHSI_API_SEARCH_EVENT_INFO          *search_event_info;
    ULONG                               get_n_items = TEST_MHSI_MAX_SEARCH_COUNT;   /* max result given by MHSI Search */
    ULONG                               result_count = 0;
    UBYTE                               search_result_index = 0; 

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_GetSearchResults",
        "[testcase_id]:[%u] ------ Entry", g_test_mhsi_search_input[indx].testcase_id));

    do
    {
        get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_INDEX;
        get_criteria.criteria_element.index_retrieve.index = 0;
        get_criteria.criteria_element.index_retrieve.get_n_items = get_n_items;

        search_event_info = (MHSI_API_SEARCH_EVENT_INFO *)
                        APIMalloc(get_n_items * sizeof(MHSI_API_SEARCH_EVENT_INFO));
        if (NULL == search_event_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_GetSearchResults",
                "!!!!!APIMalloc Failed for search_event_info"));

            status = NOT_OK;
            break;
        }
        memset(search_event_info, 0x00, (get_n_items * sizeof(MHSI_API_SEARCH_EVENT_INFO)));

        search_results.result_type = MHSI_API_SEARCH_RESULT_TYPE_BASIC_EVENT;
        search_results.result_element.search_event_info = search_event_info;

        /* get search results */
        mhsi_status = MHSI_API_GetSearchResults(*search_handle,
                                                &get_criteria, 
                                                &search_results);
        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_GetSearchResults",
                "!!!!!MHSI_API_GetSearchResults Failed, mhsi_status=[%u]", mhsi_status));

            status = NOT_OK;
            break;
        }

        /* get search result count  */
        mhsi_status = MHSI_API_GetSearchResultsCount(*search_handle, 
                                                    &result_count);
        if(MHSI_API_STATUS_OK == mhsi_status)
        {
            if(result_count != 0)
            {
                for(search_result_index = 0; search_result_index < result_count; search_result_index++)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_MHSI_GetSearchResults",
                        "\n============\n->network_id:[%u], \n->ts_id:[%u], \n->service_id:[%u], \n->start_date_time:[%u], \n->duration:[%u]",
                        search_results.result_element.search_event_info[search_result_index].sref.network_id,
                        search_results.result_element.search_event_info[search_result_index].sref.ts_id,
                        search_results.result_element.search_event_info[search_result_index].sref.service_id,
                        search_results.result_element.search_event_info[search_result_index].start_date_time,
                        search_results.result_element.search_event_info[search_result_index].duration));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_MHSI_GetSearchResults",
                        "\n->event_id:[%u], \n->content_nibbles:[%u], \n->user_nibbles:[%u], \n->event_rating:[%u]",
                        search_results.result_element.search_event_info[search_result_index].event_id,
                        search_results.result_element.search_event_info[search_result_index].content_nibbles,
                        search_results.result_element.search_event_info[search_result_index].user_nibbles,
                        search_results.result_element.search_event_info[search_result_index].event_rating));

                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_MHSI_GetSearchResults",
                        "\n->event_name:[%s], \n->event_name_length:[%u]",
                        search_results.result_element.search_event_info[search_result_index].event_name,
                        search_results.result_element.search_event_info[search_result_index].event_name_length));
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_GetSearchResults",
                    "!!!!!ResultsCount is 0, mhsi_status=[%u]", mhsi_status));

                status = NOT_OK;
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_GetSearchResults",
                "!!!!!MHSI_API_GetSearchResultsCount Failed, mhsi_status=[%u]", mhsi_status));

            status = NOT_OK;
            break;
        }
        
    }while(0);
    
    /* free mem */      
    if(search_event_info != NULL)
    {
        APIFree(search_event_info);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_GetSearchResults", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_search_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_Search
 *
 * Description   : function to perform and validate search
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_Search(USHORT indx)
{
    STATUS                          status = OK;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA        search_criteria;
    MHSI_QC_SEARCH_ELEM_BASIC_EVENT basic_event;
    MHSI_API_SEARCH_HANDLE          search_handle;
    USHORT                          ch_no = TEST_MHSI_UPD_S_ID;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_Search",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_search_input[indx].testcase_id));

    do
    {
        /* Tune to pseudo channel number using the droid tuning func */
        status = DROID_Channel_Tune(ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_RetrEveInfoByDateTime",
                "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
            break;
        }
        
        /* input criteria for search */
        status = Test_MHSI_InputCriteriaForSearch(indx, &basic_event);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_Search",
                "!!!!!Test_MHSI_InputCriteriaForSearch Failed, status:[%u]\n", 
                status));

            break;
        }
                
        search_criteria.criteria_type = MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES;
        search_criteria.search_element.basic_event = &basic_event;

        /* create search session */
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MHSI_Search",
            "MHSI_API_CreateSearchSession called"));
        mhsi_status = MHSI_API_CreateSearchSession(Test_MHSI_SearchCallback,
                                                    &search_handle);
        if(MHSI_API_STATUS_OK == mhsi_status)
        {
            /* Perform start search */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_Search",
                "MHSI_API_StartSearch called"));
            mhsi_status = MHSI_API_StartSearch(&search_criteria,
                                                search_handle);
            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_Search",
                    "!!!!!MHSI_API_StartSearch Failed, mhsi_status:[%u]", mhsi_status));

                status = NOT_OK;
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_Search", 
                "MHSI_API_StartSearch successful, Search_handle:[%u]", search_handle));

            /* pend to get search callback */
            CoreDroidSemPend(6000);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_Search",
                "!!!!!MHSI_API_CreateSearchSession Failed, mhsi_status:[%u]", mhsi_status));

            status = NOT_OK;
            break;
        }

        /* Get search results */
        status = Test_MHSI_GetSearchResults(indx, &search_handle);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MHSI_Search",
                "!!!!!Test_MHSI_GetSearchResults Failed, status:[%u]", status));
            
            break;
        }
        
    }while(0);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_Search", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_search_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdateEvent
 *
 * Description   : function to test update event
 *
 * Param         : [in]USHORT indx
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdateEvent(USHORT indx)
{
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    STATUS                          status = OK;
    XCONNECTION                     xconn;
    void*                           mem_handle_event_info = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdateEvent",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        event_input_date.service_ref.service_id = TEST_MHSI_UPD_S_ID;
        event_input_date.service_ref.ts_id = TEST_MHSI_TS_ID;
        event_input_date.service_ref.network_id = TEST_MHSI_N_ID;
        event_input_date.start_date_time = g_test_mhsi_eve_date_input[indx].start_date_time;
        event_input_date.num_of_events = g_test_mhsi_eve_date_input[indx].num_events;

        event_input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
        event_input_criteria.criteria.event_date_time = &event_input_date;

        mem_handle_event_info = (void *)APIMalloc(event_input_date.num_of_events * sizeof(MHSI_API_EVENT_INFO));
        if(NULL != mem_handle_event_info)
        {
            memset(mem_handle_event_info, 
                    0x00, 
                    (sizeof(MHSI_API_EVENT_INFO) * (event_input_date.num_of_events)));

            event_output_event.elem.event_info = 
                                    (MHSI_API_EVENT_INFO*)mem_handle_event_info;

            /* tune to channel and get xconnection */
            status = Test_MHSI_ChannelTune(g_test_mhsi_eve_date_input[indx].testcase_id, 
                                            &event_input_date, 
                                            &xconn);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdateEvent",
                    "!!!!!!!Test_MHSI_ChannelTune Failed, status:[%u]\n", status));
                break;
            }

            switch(g_test_mhsi_eve_date_input[indx].testcase_id)
            {
                case MHSI_TESTCASE_021:
                {
                    /* Get PCR values and validate event deletion for non tuned services */
                    status = Test_MHSI_UpdEveDelNonTunedServ(indx, 
                                                            &xconn, 
                                                            &event_input_criteria, 
                                                            &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveDelNonTunedServ Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_022:
                {
                    /* Get PCR values and validate event deletion for tuned services */
                    status = Test_MHSI_UpdEveDelTunedServ(indx, 
                                                            &xconn, 
                                                            &event_input_criteria, &
                                                            event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveDelTunedServ Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_023:
                {
                    /* Get PCR values and validate delete event from each segment */
                    status = Test_MHSI_UpdEveDelEachSeg(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveDelEachSeg Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_024:
                {
                    /* Get PCR values and validate event duration for non tuned services */
                    status = Test_MHSI_UpdEveDurNonTunedServ(indx,
                                                            &xconn,
                                                            &event_input_criteria, 
                                                            &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveDurNonTunedServ Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_025:
                {
                    /* Get PCR values and validate event duration for tuned services */
                    status = Test_MHSI_UpdEveDurTunedServ(indx,
                                                            &xconn,
                                                            &event_input_criteria, 
                                                            &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveDurTunedServ Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_026:
                case MHSI_TESTCASE_028:
                {
                    /* Get PCR values and validate event name and synopsis */
                    status = Test_MHSI_UpdEveNameAndSynop(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveNameAndSynop Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_027:
                {
                    /* Get PCR values and validate update event name and synopsis from each segment */
                    status = Test_MHSI_UpdEveInEachSeg(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveInEachSeg Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_029:
                {
                    /* Get PCR values and validate day cross over update */
                    status = Test_MHSI_UpdDayCrossOver(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdDayCrossOver Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_030:
                {
                    /* Get PCR values and validate event cross over update */
                    status = Test_MHSI_UpdEveCrossOver(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveCrossOver Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_032: /* 1 day SI in each segment */ 
                case MHSI_TESTCASE_033: /* 2 day SI in first segment */
                case MHSI_TESTCASE_034: /* 3 day SI in first segment */
                case MHSI_TESTCASE_035: /* all 4 day SI in first segment */
                case MHSI_TESTCASE_036: /* only 1 day SI from HE */
                case MHSI_TESTCASE_037: /* only 2 day SI from HE */ 
                case MHSI_TESTCASE_038: /* only 3 day SI from HE */ 
                {
                    /* validate segment modification update */
                    status = Test_MHSI_UpdSIModification(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdSIModification Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_040:
                {
                    /* Get PCR values and validate deleting and adding event update */
                    status = Test_MHSI_UpdEveDelAndAdd(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveDelAndAdd Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                case MHSI_TESTCASE_041:
                {
                    /* Get PCR values and validate event genre update */
                    status = Test_MHSI_UpdEveGenre(indx, 
                                                        &xconn, 
                                                        &event_input_criteria, 
                                                        &event_output_event);
                    if(OK != status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "Test_MHSI_UpdateEvent",
                            "!!!!!!!Test_MHSI_UpdEveGenre Failed, status:[%u]\n", status));
                        break;
                    }
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MHSI_UpdateEvent", 
                        "!!!!!! default case, testcase:[%u]",
                        g_test_mhsi_eve_date_input[indx].testcase_id));

                    status = NOT_OK;
                }
                break;          
            }
        }
        else
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdateEvent", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
        
    }while(0);

    /* free mem */      
    if(mem_handle_event_info != NULL)
    {
        APIFree(mem_handle_event_info);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdateEvent", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_UpdateGroupEvent
 *
 * Description   : function to test update group event
 *
 * Param         : [in]USHORT indx
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_UpdateGroupEvent(USHORT indx)
{
    MHSI_API_GROUP_INPUT_CRITERIA       input_criteria;
    MHSI_API_GROUP_OUTPUT               output;
    MHSI_API_INPUT_GROUP_INFO_BY_CRID   info_by_crid;
    STATUS                              status = OK;
    XCONNECTION                         xconn;
    void*                               mem_handle_group_info = NULL;
    USHORT                              ch_no = 110;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdateGroupEvent",
        "[testcase_id]:[%u] ------ Entry", g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        info_by_crid.selection = MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID;
        info_by_crid.event_filter = MHSI_API_FILTER_WINDOW_EVENTS_SKIP_PRESENT_EVENT;
        info_by_crid.start_time = g_test_mhsi_eve_date_input[indx].start_date_time;
        info_by_crid.end_time = 0;
        info_by_crid.start_index = 0;
        info_by_crid.num_of_events = g_test_mhsi_eve_date_input[indx].num_events;

        info_by_crid.element.req_by_grp_id = (MHSI_API_CRID_REQ_BY_GRP_ID *)
                                    APIMalloc(sizeof(MHSI_API_CRID_REQ_BY_GRP_ID));
        if (NULL == info_by_crid.element.req_by_grp_id)
        {
            return NOT_OK;
            break;
        }
    
        info_by_crid.element.req_by_grp_id->group_id = TEST_MHSI_031_GROUP_ID;

        input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_EVENT_INFO_BY_CRID;
        input_criteria.criteria.info_by_crid = &info_by_crid;

        mem_handle_group_info = (void *)APIMalloc(sizeof(MHSI_API_CRID_AND_EVENT_INFO));
        if(NULL != mem_handle_group_info)
        {
            memset(output.elem.by_crid_info, 
                    0x00, 
                    sizeof(MHSI_API_CRID_AND_EVENT_INFO));

            output.elem.by_crid_info = 
                                    (MHSI_API_CRID_AND_EVENT_INFO*)mem_handle_group_info;

            /* Tune to pseudo channel number using the droid tuning func */
            status = DROID_Channel_Tune(ch_no);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_MHSI_UpdateGroupEvent",
                    "!!!!!!DROID_Channel_Tune failed, status:[%u]\n", status));
            
                break;
            }
        
            /* get connection */
            status = APIGetXConnectionByType(&xconn, XCONNTYPE_LIVE_VIEWING);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdateGroupEvent",
                    "!!!!! APIGetXConnectionByType - FAILED, status=[%u]", status));
            }

            /* update series link */
            status = Test_MHSI_UpdSeriesLinkEve(indx, 
                                                &xconn, 
                                                &input_criteria, 
                                                &output);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MHSI_UpdateGroupEvent",
                    "!!!!! Test_MHSI_UpdSeriesLinkEve - FAILED, status=[%u]", status));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_UpdateGroupEvent", 
                "memory allocation failed for mem_handle_event_info"));

            status = NOT_OK;
        }
    }while(0);

    /* free mem */      
    if(mem_handle_group_info != NULL)
    {
        APIFree(mem_handle_group_info);
        mem_handle_group_info = NULL;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_UpdateEvent", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_ValidateEventInfoRetr
 *
 * Description   : Validate testcases for event info retrieval
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_ValidateEventInfoRetr(ULONG testcase_id)
{
    STATUS status = NOT_OK;;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateEventInfoRetr",
        "[testcase_id]:[%u] ------ Entry", testcase_id));
    
    switch(testcase_id)
    {
        case MHSI_TESTCASE_001: /* Retrieve event info by start time for single event */
        case MHSI_TESTCASE_002: /* Retrieve event info by start time for multiple events */
        {
            status = Test_MHSI_RetrEveInfoByDateTime(testcase_id);
        }
        break;

        case MHSI_TESTCASE_003: /* Retrieve event info by event id */
        {
            status = Test_MHSI_RetrEveInfoByEveId(testcase_id);
        }
        break;

        case MHSI_TESTCASE_004: /* Retrieve event info by event id, start time and end time */
        {
            status = Test_MHSI_RetrEveInfoByEveIdAndTime(testcase_id);
        }
        break;

        case MHSI_TESTCASE_005: /* Retrieve epg info bits */
        {
            status = Test_MHSI_RetrEpgInfoBits(testcase_id);
        }
        break;

        case MHSI_TESTCASE_006: /* Retrieve purchase info */
        {
            status = Test_MHSI_RetrPurchaseInfo(testcase_id);
        }
        break;

        case MHSI_TESTCASE_007: /* Retrieve events with record and replay option */
        {
            status = Test_MHSI_RetrRecReplayInfo(testcase_id);
        }
        break;

        case MHSI_TESTCASE_014: /* invalid service id */
        case MHSI_TESTCASE_015: /* invalid ts id */
        case MHSI_TESTCASE_016: /* invalid network id */
        case MHSI_TESTCASE_017: /* invalid service reference */
        {

            status = Test_MHSI_RetrEventInfoWithInvalidServRef(testcase_id);
        }
        break;

        case MHSI_TESTCASE_018: /* zero request type */
        {

            status = Test_MHSI_RetrEventInfoWithZeroReqType(testcase_id);
        }
        break;

        case MHSI_TESTCASE_019: /* null event input criteria */
        {

            status = Test_MHSI_RetrEventInfoWithNullEveInpCrit(testcase_id);
        }
        break;
        
        case MHSI_TESTCASE_020: /* null event output criteria */
        {

            status = Test_MHSI_RetrEventInfoWithNullEveOtp(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ValidateEventInfoRetr",
                "default case, testcase_id:[%u]", testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateEventInfoRetr",
        "testcase_id:[%u] status:[%u] - Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_ValidateGridInfoRetr
 *
 * Description   : Validate testcase for grid event info retrieval
 *
 * Param         : [in]USHORT indx,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_ValidateGridInfoRetr(USHORT indx)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateGridInfoRetr",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_grid_window_input[indx].testcase_id));
    
    switch(g_test_mhsi_grid_window_input[indx].testcase_id)
    {
        case MHSI_TESTCASE_008: /* Grid window event info for 1 hr, 8 events, 1 service */
        case MHSI_TESTCASE_009: /* Grid window event info for 24 hrs, 8 events, 1 service */
        case MHSI_TESTCASE_010: /* Grid window event info for 48 hrs, 8 events, 1 service */
        {

            status = Test_MHSI_RetrGridInfo(indx);
        }
        break;
    
        case MHSI_TESTCASE_011: /* Grid window event info for 1 hr, 8 events, 5 services */
        case MHSI_TESTCASE_012: /* Grid window event info for 24 hrs, 8 events, 5 services */
        case MHSI_TESTCASE_013: /* Grid window event info for 48 hrs, 8 events, 5 services */
        {

            status = Test_MHSI_RetrGridInfoForMultiServ(indx);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ValidateGridInfoRetr",
                "default case, testcase_id:[%u]", 
                g_test_mhsi_grid_window_input[indx].testcase_id));
            status = NOT_OK;
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateGridInfoRetr",
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_grid_window_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_ValidateInvalidInput
 *
 * Description   :  
 *
 * Param         : [in] ULONG testcase_id, 
 *                 [in] MHSI_API_EVENT_INPUT_DATE_TIME  *event_input_date,
 *                 [in] MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_ValidateInvalidInput(ULONG testcase_id, 
                            MHSI_API_EVENT_INPUT_DATE_TIME  *event_input_date,
                            MHSI_API_EVENT_INPUT_CRITERIA   *event_input_criteria)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateInvalidInput",
        "[testcase_id]:[%u] ------ Entry", testcase_id));


    switch(testcase_id)
    {
        case MHSI_TESTCASE_014: /* invalid service id */
        {
            event_input_date->service_ref.service_id = TEST_MHSI_INVALID_SERVICE_ID; 
        }
        break;

        case MHSI_TESTCASE_015: /* invalid ts id */
        {
            event_input_date->service_ref.ts_id = TEST_MHSI_INVALID_TS_ID; 
        }
        break;

        case MHSI_TESTCASE_016: /* invalid network id */
        {
            event_input_date->service_ref.network_id = TEST_MHSI_INVALID_NW_ID;
        }
        break;

        case MHSI_TESTCASE_017: /* invalid service reference */
        {
            event_input_date->service_ref.service_id = TEST_MHSI_INVALID_SERVICE_ID; 
            event_input_date->service_ref.ts_id = TEST_MHSI_INVALID_TS_ID; 
            event_input_date->service_ref.network_id = TEST_MHSI_INVALID_NW_ID;
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_MHSI_ValidateInvalidInput",
                "!!!No matching case [testcase_id]:[%u] ------ Entry", testcase_id));
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateInvalidInput", 
        "testcase_id:[%u] status:[%u] - Exit", 
        testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MHSI_ValidateUpdate
 *
 * Description   :  Function to validate for update test cases
 *
 * Param         : [in] USHORT indx
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MHSI_ValidateUpdate(USHORT indx)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateUpdate",
        "[testcase_id]:[%u] ------ Entry",
        g_test_mhsi_eve_date_input[indx].testcase_id));


    switch(g_test_mhsi_eve_date_input[indx].testcase_id)
    {
        case MHSI_TESTCASE_021: /* event deletion update for non tuned service */
        case MHSI_TESTCASE_022: /* event deletion update for tuned service */
        case MHSI_TESTCASE_023: /* event deletion update for all the segment */
        case MHSI_TESTCASE_024: /* event duration update for non tuned service */
        case MHSI_TESTCASE_025: /* event duration update for tuned service */
        case MHSI_TESTCASE_026: /* event name, synopsis and parental rating update  */
        case MHSI_TESTCASE_027: /* event name and synopsis update for all the segment */
        case MHSI_TESTCASE_028: /* update while on standby */
        case MHSI_TESTCASE_029: /* day cross over update */
        case MHSI_TESTCASE_030: /* event cross over update */
        case MHSI_TESTCASE_032: /* 1 day SI in each segment */
        case MHSI_TESTCASE_033: /* 2 day SI in first segment */
        case MHSI_TESTCASE_034: /* 3 day SI in first segment */
        case MHSI_TESTCASE_035: /* all 4 day SI in first segment */
        case MHSI_TESTCASE_036: /* only 1 day SI from HE */
        case MHSI_TESTCASE_037: /* only 2 day SI from HE */
        case MHSI_TESTCASE_038: /* only 3 day SI from HE */
        case MHSI_TESTCASE_040: /* Event add and delete */
        case MHSI_TESTCASE_041: /* Genre Upd */
        {
            status = Test_MHSI_UpdateEvent(indx);
        }
        break;
        
        case MHSI_TESTCASE_031: /* series link update */
        {
            status = Test_MHSI_UpdateGroupEvent(indx);
        }
        break;

        case MHSI_TESTCASE_039: /* 5 min event for 4 days */
        {
            status = Test_MHSI_UpdFiveMinEveForFourDays(indx);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MHSI_ValidateUpdate", 
                "!!!!!! default case, testcase:[%u]",
                g_test_mhsi_eve_date_input[indx].testcase_id));
            status = NOT_OK;
        }
        break;
    }
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MHSI_ValidateUpdate", 
        "testcase_id:[%u] status:[%u] - Exit", 
        g_test_mhsi_eve_date_input[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : MHSI_001_RetrieveEventInfo
 *
 * Description   : Test case to retrieve event info
 *
 * Param         : [in]ULONG testcase_id
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS MHSI_001_RetrieveEventInfo(ULONG testcase_id)
{
    STATUS          status = OK;
    STATUS          unreg_stop_status = OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_001_RetrieveEventInfo",
        "[testcase_id]:[%u] ------ Entry", testcase_id));

    do
    {
        if(g_test_mhsi_schedule_complete_notify_flag == false)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_001_RetrieveEventInfo",
                "MHSI_API_RegisterScheduleInfoListener called"));
            mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener, 
                                                MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_001_RetrieveEventInfo",
                    "MHSI_API_RegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;

                break;
            }

            /* pend for schedule complete notification */
            CoreDroidSemPend(TEST_MHSI_001_SEM_TIMEOUT);

            /* Unregister the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_001_RetrieveEventInfo",
                "MHSI_API_UnRegisterScheduleInfoListener called"));    
            mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_001_RetrieveEventInfo",
                    "MHSI_API_UnRegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            
                break;
            }
        }
        
        /* check for the schedule complete notification, unregister schd listener and validate */
        if(g_test_mhsi_schedule_complete_notify_flag == true)
        {
            /* validate scenarios */
            status = Test_MHSI_ValidateEventInfoRetr(testcase_id);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "MHSI_001_RetrieveEventInfo",
                    "!!!!!Test_MHSI_ValidateEventInfoRetr---FAILED, status=[%u]", status));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_001_RetrieveEventInfo",
                "SCHEDULE_COMPLETED not posted within pend time"));

            status = NOT_OK;
        }

    }while(0);

    if((status == OK) && 
        (g_test_mhsi_schedule_complete_notify_flag == true))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_001_RetrieveEventInfo", 
            "testcase_id:[%u] - PASSED", testcase_id));     
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_001_RetrieveEventInfo", 
            "testcase_id:unreg_stop_status:status-[%u][%u][%u] - FAILED", 
            testcase_id, unreg_stop_status, status));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_001_RetrieveEventInfo", "status:[%u] - Exit", status));

    return(status);
}

/******************************************************************************
 * Function Name : MHSI_008_RetrieveGridEventInfo
 *
 * Description   : Test case to retrieve grid window event info
 *
 * Param         : [in]USHORT indx,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS MHSI_008_RetrieveGridEventInfo(USHORT indx)
{
    STATUS          status = OK;
    STATUS          unreg_stop_status = OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_008_RetrieveGridEventInfo",
        "[testcase_id]:[%u] ------ Entry", 
        g_test_mhsi_grid_window_input[indx].testcase_id));

    do
    {
        if(g_test_mhsi_schedule_complete_notify_flag == false)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_008_RetrieveGridEventInfo",
                "MHSI_API_RegisterScheduleInfoListener called"));
            mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener, 
                                                MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_008_RetrieveGridEventInfo",
                    "MHSI_API_RegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;

                break;
            }

            /* pend for schedule complete notification */
            CoreDroidSemPend(TEST_MHSI_001_SEM_TIMEOUT);

            /* Unregister the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_008_RetrieveGridEventInfo",
                "MHSI_API_UnRegisterScheduleInfoListener called"));    
            mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_008_RetrieveGridEventInfo",
                    "MHSI_API_UnRegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            
                break;
            }
        }
        
        /* check for the schedule complete notification, unregister schd listener and validate */
        if(g_test_mhsi_schedule_complete_notify_flag == true)
        {
            /* validate scenarios */
            status = Test_MHSI_ValidateGridInfoRetr(indx);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "MHSI_008_RetrieveGridEventInfo",
                    "!!!!!Test_MHSI_ValidateGridInfoRetr---FAILED, status=[%u]", status));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_008_RetrieveGridEventInfo",
                "SCHEDULE_COMPLETED not posted within pend time"));

            status = NOT_OK;
        }

    }while(0);

    if((status == OK) && 
        (g_test_mhsi_schedule_complete_notify_flag == true))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_008_RetrieveGridEventInfo", 
            "testcase_id:[%u] - PASSED", 
            g_test_mhsi_grid_window_input[indx].testcase_id));      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_008_RetrieveGridEventInfo", 
            "testcase_id:unreg_stop_status:status-[%u][%u][%u] - FAILED", 
            g_test_mhsi_grid_window_input[indx].testcase_id, unreg_stop_status, status));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_008_RetrieveGridEventInfo", "status:[%u] - Exit", status));

    return(status);
}

/******************************************************************************
 * Function Name : MHSI_021_Update
 *
 * Description   : Test case to update 
 *
 * Param         : [in]USHORT indx
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS MHSI_021_Update(USHORT indx)
{
    STATUS          status = OK;
    STATUS          unreg_stop_status = OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_021_Update",
        "[indx]:[%u], [testcase_id]:[%u] ------ Entry", 
        indx, g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        if(g_test_mhsi_schedule_complete_notify_flag == false)
        {
            /* Register the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_021_Update",
                "MHSI_API_RegisterScheduleInfoListener called"));
            mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener, 
                                                MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_021_Update",
                    "MHSI_API_RegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;

                break;
            }

            /* pend for schedule complete notification */
            CoreDroidSemPend(TEST_MHSI_021_SEM_TIMEOUT);

            /* Unregister the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_021_Update",
                "MHSI_API_UnRegisterScheduleInfoListener called"));    
            mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_021_Update",
                    "MHSI_API_UnRegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            
                break;
            }
        }
        
        /* check for the schedule complete notification, unregister schd listener and validate */
        if(g_test_mhsi_schedule_complete_notify_flag == true)
        {
            /* validate scenarios */
            status = Test_MHSI_ValidateUpdate(indx);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "MHSI_021_Update",
                    "!!!!!Test_MHSI_ValidateUpdate---FAILED, status=[%u]", status));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_021_Update",
                "SCHEDULE_COMPLETED not posted within pend time"));

            status = NOT_OK;
        }

    }while(0);

    if((status == OK) && 
        (g_test_mhsi_schedule_complete_notify_flag == true))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_021_Update", 
            "testcase_id:[%u] - PASSED", 
            g_test_mhsi_eve_date_input[indx].testcase_id));      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_021_Update", 
            "testcase_id:unreg_stop_status:status-[%u][%u][%u] - FAILED", 
            g_test_mhsi_eve_date_input[indx].testcase_id, unreg_stop_status, status));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_021_Update", "status:[%u] - Exit", status));

    return(status);
}

/******************************************************************************
 * Function Name : MHSI_028_UpdateWhileOnStandBy
 *
 * Description   : Test case to update while on standby
 *
 * Param         : [in]USHORT indx,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS MHSI_028_UpdateWhileOnStandBy(USHORT indx)
{
    STATUS          status = OK;
    STATUS          unreg_stop_status = OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_028_UpdateWhileOnStandBy",
        "[indx]:[%u], [testcase_id]:[%u] ------ Entry", 
        indx, g_test_mhsi_eve_date_input[indx].testcase_id));

    do
    {
        if(g_test_mhsi_schedule_complete_notify_flag == false)
        {
            /* Register the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_028_UpdateWhileOnStandBy",
                "MHSI_API_RegisterScheduleInfoListener called"));
            mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener, 
                                                MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_028_UpdateWhileOnStandBy",
                    "MHSI_API_RegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;

                break;
            }

            /* pend for schedule complete notification */
            CoreDroidSemPend(TEST_MHSI_021_SEM_TIMEOUT);

            /* Unregister the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_028_UpdateWhileOnStandBy",
                "MHSI_API_UnRegisterScheduleInfoListener called"));    
            mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_028_UpdateWhileOnStandBy",
                    "MHSI_API_UnRegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            
                break;
            }
        }
        
        /* check for the schedule complete notification, unregister schd listener and validate */
        if(g_test_mhsi_schedule_complete_notify_flag == true)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_028_UpdateWhileOnStandBy",
                "APISetStandby(STANDBY_MODE) called")); 
            
            /* go to standby */
            status = APISetStandby(STANDBY_MODE);           
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "MHSI_028_UpdateWhileOnStandBy",
                    "!!!!!APISetStandby(STANDBY_MODE)---FAILED, status=[%u]", status));
                break;
            }
            
            /* validate scenarios */
            status = Test_MHSI_ValidateUpdate(indx);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "MHSI_028_UpdateWhileOnStandBy",
                    "!!!!!Test_MHSI_ValidateUpdate---FAILED, status=[%u]", status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_028_UpdateWhileOnStandBy",
                "APISetStandby(NORMAL_MODE) called")); 
            
            /* go to normal mode */
            status = APISetStandby(NORMAL_MODE);            
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "MHSI_028_UpdateWhileOnStandBy",
                "!!!!!APISetStandby(NORMAL_MODE)---FAILED, status=[%u]", status));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_028_UpdateWhileOnStandBy",
                "SCHEDULE_COMPLETED not posted within pend time"));

            status = NOT_OK;
        }

    }while(0);

    if((status == OK) && 
        (g_test_mhsi_schedule_complete_notify_flag == true))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_028_UpdateWhileOnStandBy", 
            "[indx]:[%u], testcase_id:[%u] - PASSED", 
            indx, g_test_mhsi_eve_date_input[indx].testcase_id));      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_028_UpdateWhileOnStandBy", 
            "!!!!!testcase_id:unreg_stop_status:status-[%u][%u][%u] - FAILED", 
            g_test_mhsi_eve_date_input[indx].testcase_id, unreg_stop_status, status));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_028_UpdateWhileOnStandBy", "status:[%u] - Exit", status));

    return(status);

}

/******************************************************************************
 * Function Name : MHSI_042_Search
 *
 * Description   : Test case to search
 *
 * Param         : [in]USHORT indx
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS MHSI_042_Search(USHORT indx)
{
    STATUS          status = OK;
    STATUS          unreg_stop_status = OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_042_Search",
        "[testcase_id]:[%u] ------ Entry", g_test_mhsi_search_input[indx].testcase_id));

    do
    {
        if(g_test_mhsi_schedule_complete_notify_flag == false)
        {
            /* Register the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_042_Search",
                "MHSI_API_RegisterScheduleInfoListener called"));
            mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener, 
                                                MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_042_Search",
                    "MHSI_API_RegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;

                break;
            }

            /* pend for schedule complete notification */
            CoreDroidSemPend(TEST_MHSI_021_SEM_TIMEOUT);

            /* Unregister the schedule info listener */
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "MHSI_042_Search",
                "MHSI_API_UnRegisterScheduleInfoListener called"));    
            mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                                Test_MHSI_ScheduleInfoListener);
            if(mhsi_status != MHSI_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_021_Update",
                    "MHSI_API_UnRegisterScheduleInfoListener FAILED, mhsi_status:[0x%x]",
                    mhsi_status));
                status = NOT_OK;
            
                break;
            }
        }
        
        /* check for the schedule complete notification, unregister schd listener and validate */
        if(g_test_mhsi_schedule_complete_notify_flag == true)
        {
            status = Test_MHSI_Search(indx);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MHSI_042_Search",
                    "Test_MHSI_Search FAILED, status:[%u]",
                    status));
                break;
            }
        }
    }while(0);

    if((status == OK) && 
        (g_test_mhsi_schedule_complete_notify_flag == true))
    {
        g_test_mhsi_schedule_complete_notify_flag = false;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_042_Search", 
            "testcase_id:[%u] - PASSED", 
            g_test_mhsi_search_input[indx].testcase_id));      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "MHSI_042_Search", 
            "testcase_id:unreg_stop_status:status-[%u][%u][%u] - FAILED", 
            g_test_mhsi_search_input[indx].testcase_id, unreg_stop_status, status));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHSI_042_Search", "status:[%u] - Exit", status));

    return(status);
}
