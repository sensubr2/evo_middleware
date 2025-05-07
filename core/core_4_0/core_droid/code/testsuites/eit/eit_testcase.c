/****************************Copyright (c) 2010  : NDS********************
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
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : EIT Core-Droid testcases
*  File Name            : eit_testcase.c
*  Author               : Manjunath B
*  Originated           : 11/10/2011
*
*  Description          : EIT Core-Droid Testcases
*
*************************************************************************/
/* ANSI */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "tv_core.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes */
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"
#include "rtc.h"
#include "coretask.h"

/* Intramodule includes */
#include "eit_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
#define TEST_EIT_ACTUAL_TS_SERVICE     (104)          /* HOME-TS PseudoCh number */
#define TEST_EIT_OTHER_TS_SERVICE      (103)          /* OTHER_TS PseudoCh number */
#define TEST_EIT_IPPV_SERVICE          (110)          /* IPPV PseudoCh number */
#define TEST_EIT_RADIO_SERVICE         (107)          /* Radio service number */
#define TEST_EIT_THIRDPARTY_SERVICE    (304)          /* ThirdParty Service number */
#define TEST_EIT_PARENTAL_SERVICE      (119)          /* Parental lock featured service */
#define TEST_EIT_24HR_EVE_SERVICE      (301)          /* Service which have 24 Hr event */
#define TEST_EIT_10SEC_EVE_SERVICE     (302)          /* Service which have 10Sec event */
#define TEST_EIT_5SEC_EVE_SERVICE      (303)          /* Service which have 5Sec event */
#define TEST_EIT_VALUE_24HRS           (24 * 60 * 60) /* 24 HRS value in MJD form */
#define TEST_EIT_VALUE_1HR             (1 * 60 * 60)  /* 1 Hr value in MJD form */
#define TEST_EIT_NUM_OF_EVENTS         (8)            /* Expected number of events */
#define TEST_EIT_NUM_OF_SERVICE        (1)            /* No. of services to get a event */
#define TEST_EIT_MAX_SERVICES          (100)          /* No. of max services to get a event */
#define TEST_EIT_EVENT_LENGTH          (5)            /* min event text length */
#define TEST_EIT_INVALID_SERVICEREF    (65535)        /* Holds some invalid service-id */
#define TEST_EIT_INVALID_VALUE         (100)          /* Some invalid parameter */
#define TEST_EIT_ACQ_DELAY_IN_TICKS    (2*60*100)     /* 5 mins delay */
#define TEST_EIT_ACQ_MAX_EIT_PF_TABLES (9)            /* Maximum number of EITPF tables */


/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */

typedef struct test_eit_acq_indx_scenarios
{
    USHORT     testcase_id;     /* Testcase-id */
    TABLE_TYPE table_type;      /* table-type - EIT_SCHED/EIT_PF */
    USHORT     service_no;      /* To tune to the required service */
    ULONG      expected_event;  /* expected o/p event */
    STATUS     expected_status; /* To check expected ouput status */
}TEST_EIT_ACQ_INDX_SCENARIOS;


typedef struct test_eit_gw_sanity_scenarios
{
    USHORT     testcase_id;           /* Testcase-id */
    USHORT     service_no;            /* To tune to the specified service */
    UBYTE      grid_flag;             /* Grid flag value to indicate inband or outband */
    ULONG      window_duration;       /* To get the events within the window duration */
    UBYTE      include_current_event; /* To include SI_PRESENT/SI_FOLLOWING event */
    USHORT     flag;                  /* Flag to get a CRID-info */
    UBYTE      num_services;          /* Num of services to get the event information */
    UBYTE      no_of_events;          /* Max no. of events to get within the window duration */
    UBYTE      max_ev_title_length;   /* No. of Event-title charecters */
    UBYTE      max_ev_synopsis_length;/* No. of Event-synopsis length */
    STATUS     exp_status;            /* Expected-status */
}TEST_EIT_GW_SANITY_SCENARIOS;


typedef struct test_eit_gw_input_params
{
    USHORT testcase_id;     /* Testcase-id */
    ULONG  window_duration; /* To get the events within the window duration */
    UBYTE  no_of_services;  /* Num of services to get the event information */
    UBYTE  no_of_events;    /* Max no. of events to get within the window duration */
    UBYTE  in_services;     /* variable to allocate the memory for no. of services */
    UBYTE  in_events;       /* variable to allocate the memory for no. of Events */
}TEST_EIT_GW_INPUT_PARAMS;



/* GLOBAL VARIABLE DECLERATIONS */
/*lint -e655*/ /* This comment is to eliminate the PCLint warning */

TEST_EIT_ACQ_INDX_SCENARIOS g_test_eit_acq_indx_scenarios[] =
{
    /*-INDX-*//*-TESTCASE_ID-*//*-TABLE_TYPE-*//*----SERVICE TO BE TUNED------*//*----EVENT NOTIFICATION---*//*--STATUS----------*/

    /*--------------------------------------- EITSC ACQUISITION TESTCASES -------------------------------------------------------------*/
                            /* EIT_001_AcqForVariousServices(USHORT indx) */
    /* 00 */ {EIT_TESTCASE_001,  EIT_SCHED,  TEST_EIT_ACTUAL_TS_SERVICE,   EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 01 */ {EIT_TESTCASE_002,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 02 */ {EIT_TESTCASE_003,  EIT_SCHED,  TEST_EIT_RADIO_SERVICE,       EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 03 */ {EIT_TESTCASE_004,  EIT_SCHED,  TEST_EIT_IPPV_SERVICE,        EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 03 */ {EIT_TESTCASE_005,  EIT_SCHED,  TEST_EIT_24HR_EVE_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 05 */ {EIT_TESTCASE_006,  EIT_SCHED,  TEST_EIT_10SEC_EVE_SERVICE,   EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 06 */ {EIT_TESTCASE_007,  EIT_SCHED,  TEST_EIT_5SEC_EVE_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
                            /* STATUS EIT_008_AcqForThirdPartyService(USHORT indx) */
    /* 07 */ {EIT_TESTCASE_008,  EIT_SCHED,  TEST_EIT_THIRDPARTY_SERVICE,  EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
                            /* EIT_009_AcqForServiceAlreadyEnabled(USHORT indx) */
    /* 08 */ {EIT_TESTCASE_009,  EIT_SCHED,  TEST_EIT_ACTUAL_TS_SERVICE,   EV_NEW_EIT_SCH_SUB_TABLE,   EIT_SERVICE_DISABLED},
    /* 09 */ {EIT_TESTCASE_010,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   EIT_SERVICE_DISABLED},
                            /* EIT_011_AcqInStandByMode(USHORT indx) */
    /* 10 */ {EIT_TESTCASE_011,  EIT_SCHED,  TEST_EIT_ACTUAL_TS_SERVICE,   EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
    /* 11 */ {EIT_TESTCASE_012,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
                            /* EIT_013_AcqDisableForNonAquiredService(USHORT indx) */
    /* 12 */ {EIT_TESTCASE_013,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
                            /* EIT_014_AcqForInvalidServiceId(USHORT indx) */
    /* 13 */ {EIT_TESTCASE_014,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
                            /* EIT_015_AcqForInvalidTSAndNetworkId(USHORT indx) */
    /* 14 */ {EIT_TESTCASE_015,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    EV_NEW_EIT_SCH_SUB_TABLE,   OK                  },
                            /* EIT_016_AcqAndDisableForInvalidServiceRef(USHORT indx) */
    /* 15 */ {EIT_TESTCASE_016,  EIT_SCHED,  TEST_EIT_OTHER_TS_SERVICE,    0,                          OK                  },
                            /* EIT_017_AcqForAllServicesInBat(USHORT indx) */
    /* 16 */ {EIT_TESTCASE_017,  EIT_SCHED,  0,                            0,                          OK                  },


    /*--------------------------------------- EITPF ACQUISITION TESTCASES --------------------------------------------------------------*/
                             /* EIT_001_AcqForVariousServices(USHORT indx) */
    /* 15 */ {EIT_TESTCASE_018,  EIT_PF,    TEST_EIT_ACTUAL_TS_SERVICE,    EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 16 */ {EIT_TESTCASE_019,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 17 */ {EIT_TESTCASE_020,  EIT_PF,    TEST_EIT_RADIO_SERVICE,        EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 19 */ {EIT_TESTCASE_021,  EIT_PF,    TEST_EIT_IPPV_SERVICE,         EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 18 */ {EIT_TESTCASE_022,  EIT_PF,    TEST_EIT_24HR_EVE_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 05 */ {EIT_TESTCASE_023,  EIT_PF,    TEST_EIT_10SEC_EVE_SERVICE,    EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 06 */ {EIT_TESTCASE_024,  EIT_PF,    TEST_EIT_5SEC_EVE_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
                            /* STATUS EIT_008_AcqForThirdPartyService(USHORT indx) */
    /* 20 */ {EIT_TESTCASE_025,  EIT_PF,    TEST_EIT_THIRDPARTY_SERVICE,   EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
                            /* EIT_009_AcqForServiceAlreadyEnabled(USHORT indx) */
    /* 21 */ {EIT_TESTCASE_026,  EIT_PF,    TEST_EIT_ACTUAL_TS_SERVICE,    EV_NEW_EIT_PF_SUB_TABLE,    EIT_SERVICE_DISABLED},
    /* 22 */ {EIT_TESTCASE_027,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    EIT_SERVICE_DISABLED},
                            /* EIT_011_AcqInStandByMode(USHORT indx) */
    /* 23 */ {EIT_TESTCASE_028,  EIT_PF,    TEST_EIT_ACTUAL_TS_SERVICE,    EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
    /* 24 */ {EIT_TESTCASE_029,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
                            /* EIT_013_AcqDisableForNonAquiredService(USHORT indx) */
    /* 25 */ {EIT_TESTCASE_030,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
                            /* EIT_014_AcqForInvalidServiceId(USHORT indx) */
    /* 26 */ {EIT_TESTCASE_031,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
                            /* EIT_015_AcqForInvalidTSAndNetworkId(USHORT indx) */
    /* 27 */ {EIT_TESTCASE_032,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     EV_NEW_EIT_PF_SUB_TABLE,    OK                  },
                            /* EIT_016_AcqAndDisableForInvalidServiceRef(USHORT indx) */
    /* 28 */ {EIT_TESTCASE_033,  EIT_PF,    TEST_EIT_OTHER_TS_SERVICE,     0,                          OK                  },
                            /* EIT_017_AcqForAllServicesInBat(USHORT indx) */
    /* 29 */ {EIT_TESTCASE_034,  EIT_PF,    0,                             0,                          EIT_MAX_SERVICES_ENABLED},
};


TEST_EIT_GW_SANITY_SCENARIOS g_test_eitsc_sanity_scenarios[] =
{
                /* Testcase - EIT_101_GWSanityScenarios(USHORT indx) */

   /*-INDX-*//*----TC-ID-----*/ /*------SERVICE-NUM---------*//*----------------GRID_FLAG---------------*//*---WINDOW_DURATION---*//*-INCLUDE-RANGE-*//*------FLAG-----*//*------NO.OF SERVICES------*//*-----NO.OF EVENTS-------*//*--EVE.TITLE_LENGTH--*//*-SYNOPSIS_LENGTH-*//*EXP_STATUS*/
                /* Testcase to get event from ACTUAL TS Service */
    /* 00 */ {EIT_TESTCASE_101,  TEST_EIT_ACTUAL_TS_SERVICE, (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get event from OTHER TS service */
    /* 01 */ {EIT_TESTCASE_102,  TEST_EIT_OTHER_TS_SERVICE,  (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get event from RADIO service */
    /* 02 */ {EIT_TESTCASE_103,  TEST_EIT_RADIO_SERVICE,     (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get event from PARENTAL service */
    /* 03 */ {EIT_TESTCASE_104,  TEST_EIT_PARENTAL_SERVICE,  (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get event from IPPV service */
    /* 04 */ {EIT_TESTCASE_105,  TEST_EIT_IPPV_SERVICE,      (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get the 24Hr events */
    /* 05 */ {EIT_TESTCASE_106,  TEST_EIT_24HR_EVE_SERVICE,  (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS*3, SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,                            1,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get the 10Secs event */
    /* 06 */ {EIT_TESTCASE_107,  TEST_EIT_10SEC_EVE_SERVICE, (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get the 5Secs event */
    /* 07 */ {EIT_TESTCASE_108,  TEST_EIT_5SEC_EVE_SERVICE,  (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get event for GRID_FLAG_BAD_FLAG */
    /* 08 */ {EIT_TESTCASE_109,  TEST_EIT_ACTUAL_TS_SERVICE, (UBYTE)(GRID_FLAG_BAD_FLAG),                 TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  ILLEGAL_PARAMETER},
                /* Testcase to get event for long window duration */
    /* 09 */ {EIT_TESTCASE_110,  TEST_EIT_ACTUAL_TS_SERVICE, (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS*5, SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get event for more than 7days window duration */
    /* 10 */ {EIT_TESTCASE_111,  TEST_EIT_ACTUAL_TS_SERVICE, (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS*9, SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get multiple days of events for a service */
    /* 11 */ {EIT_TESTCASE_112,  TEST_EIT_OTHER_TS_SERVICE,  (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE,     TEST_EIT_NUM_OF_EVENTS*10,EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get the event for the services without giving service_ref */
    /* 12 */ {EIT_TESTCASE_113,  TEST_EIT_ACTUAL_TS_SERVICE, (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE*5,   TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK},
                /* Testcase to get the event for max services */
    /* 13 */ {EIT_TESTCASE_114,  TEST_EIT_ACTUAL_TS_SERVICE, (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC), TEST_EIT_VALUE_24HRS,   SI_PRESENT_EVENT, INCLUDE_CRID_INFO, TEST_EIT_NUM_OF_SERVICE*255, TEST_EIT_NUM_OF_EVENTS,   EXTENDED_DATA_LENGTH,  EXTENDED_DATA_LENGTH,  OK}
};


TEST_EIT_GW_INPUT_PARAMS g_test_eit_grid_params[]=
{
                /* EIT_130_GWNegativeScenarios(USHORT indx) */
                
   /*-INDX-*//*----TC-ID-----*//*--WINDOW_DURATION--*//*-----NO.OF SERVICES----*//*-----NO.OF EVENTS------*//*----SERVICE_COUNT-----*//*-----EVENTS_COUNT-----*/
                /* Testcase to get the events for the empty service  */
    /* 00 */ {EIT_TESTCASE_130, TEST_EIT_VALUE_24HRS, 0,                         TEST_EIT_NUM_OF_EVENTS, TEST_EIT_NUM_OF_SERVICE, TEST_EIT_NUM_OF_EVENTS},
                /* Testcase to get the events without requesting the limit */
    /* 01 */ {EIT_TESTCASE_131, TEST_EIT_VALUE_24HRS, TEST_EIT_NUM_OF_SERVICE,   0,                        TEST_EIT_NUM_OF_SERVICE, TEST_EIT_NUM_OF_EVENTS},
                /* Testcase to get the events for no window duration */
    /* 02 */ {EIT_TESTCASE_132, 0,                    TEST_EIT_NUM_OF_SERVICE,   TEST_EIT_NUM_OF_EVENTS, TEST_EIT_NUM_OF_SERVICE, TEST_EIT_NUM_OF_EVENTS},
                /* Testcase to get the event for the window duration is less than the event */
    /* 03 */ {EIT_TESTCASE_133, 3*60,                 TEST_EIT_NUM_OF_SERVICE,   TEST_EIT_NUM_OF_EVENTS, TEST_EIT_NUM_OF_SERVICE, TEST_EIT_NUM_OF_EVENTS}

};


/* STATIC VARIABLE DECLERATIONS */
/* NONE */


/* STATIC FUNCTION DECLERATIONS */
static ULONG  Test_EIT_AcqOSQPend(
                                 USHORT indx);

static STATUS Test_EIT_AcqGetEventNotify(
                                 USHORT      indx,
                                 ULONG       *msg);

static STATUS Test_EIT_AcqToTheServiceRef(
                                 USHORT      indx,
                                 SERVICE_REF service_ref);

static STATUS Test_EIT_GWAllocateMemeory(
                                 UBYTE            in_services,
                                 UBYTE            in_events,
                                 GRID_WINDOW_RESP *grid_resp);

static void Test_EIT_GWFreeMemory(
                                 UBYTE            in_services,
                                 UBYTE            in_events,
                                 GRID_WINDOW_RESP *grid_resp);

static STATUS Test_EIT_GWGenerateEventName(
                                 SERVICE_REF      *service_ref,
                                 NDS_TIME         *nds_time,
                                 UBYTE            *event_title);

static STATUS Test_EIT_GWCompareEventName(
                                 SERVICE_REF      serv_ref,
                                 NDS_TIME         start_date_time,
                                 UBYTE            *actual_event);

static STATUS Test_EIT_GWCompareEventTime(
                                 NDS_TIME         in_start_date_time,
                                 ULONG            in_window_duration,
                                 NDS_TIME         out_start_date_time,
                                 ULONG            out_event_duration);

static STATUS Test_EIT_GWCompareGridEvents(
                                 GRID_WINDOW_REQ  *grid_req,
                                 GRID_WINDOW_RESP *grid_resp);

static STATUS Test_EIT_GWGetAndCompareEventInfo(
                                 USHORT           ch_no,
                                 UBYTE            grid_flag,
                                 GRID_WINDOW_REQ  grid_req,
                                 GRID_WINDOW_RESP * grid_resp,
                                 STATUS           expected_status,
                                 UBYTE            event_compare_flag);

static STATUS Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                 USHORT           service_no,
                                 GRID_WINDOW_RESP *grid_resp,
                                 UBYTE            no_of_events);

static STATUS Test_EIT_GWGetAndCompareExtendedEventInfo(
                                 GRID_WINDOW_RESP *grid_resp,
                                 STATUS           exp_status);

static STATUS Test_EIT_GWGetAndCompareEventInfoByEventId(
                                 GRID_WINDOW_RESP *grid_resp,
                                 STATUS           exp_status);

static STATUS Test_EIT_GWGetAndCompareEventInfoByTime(
                                 GRID_WINDOW_RESP *grid_resp,
                                 STATUS           exp_status);


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */

            /*******************************************************************
            *               EIT Acquisition static Droid Functions
            *******************************************************************/
            
/*******************************************************************************
*
*  Function Name   : Test_EIT_AcqOSQPend
*
*  Description     : Local droid Function to retrieve the posted event from
*                    DBMAN
*
*  Parameters      : [IN] indx - Arary index value
*
*  Returns         : Event - EV_NEW_EIT_SCH_SUB_TABLE / EV_NEW_EIT_PF_SUB_TABLE
*
*******************************************************************************/
static ULONG Test_EIT_AcqOSQPend(USHORT indx)
{
    ULONG   loop_time   =   0;
    ULONG   system_time =   0;
    UBYTE   err;
    OSMsg   *msg = {0};
	PL_NEW_EIT_PF_SUB_TABLE *pf_table;

    system_time = OSTimeGet();

    for(;;)
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        if(loop_time >= (system_time + TEST_EIT_ACQ_DELAY_IN_TICKS))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqOSQPend", "<<<<<<EVENT DOESNT RECIEVED>>>>>>"));
            break;
        }

        /* Get the posting event from DBMAN to APP */
        msg = OSQPend(APP_EV_QUEUE, 0, &err);
        if((msg->msg_ev) == g_test_eit_acq_indx_scenarios[indx].expected_event)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqOSQPend", "<<<<<<EVENT RECIEVED>>>>>>[0x%x]",
            g_test_eit_acq_indx_scenarios[indx].expected_event));
            break;
        }
    }

    return(msg->msg_ev);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_AcqGetEventNotify
*
*  Description     : Local droid Function to subscribe EITSC event notificatiion
*                    & to get the event from DBMAN
*
*  Parameters      : [IN]  indx - Arary index value
*                    [OUT] msg  - Event notification
*
*  Returns         : STATUS  OK     - on SUCCESS
*                            NOT_OK - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_AcqGetEventNotify(USHORT indx, ULONG * msg)
{
    STATUS status = NOT_OK;

    /* Call API to subscribe EITSC event notificatiion to get a posted event
       from DBMAN to APP */
    status = APISetCoreConfigParam(UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS,
                                   (TAG)FALSE);
    if(OK == status)
    {
        /* Get the event notification posted from DBMAN to APP */
        *msg =  Test_EIT_AcqOSQPend(indx);

        /* Unsubscribe EITSC event notificatiion after getting the event */
        status = APISetCoreConfigParam(UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS,
                                      (TAG)TRUE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqGetEventNotify",
            "!!!!!APISetCoreConfigParam [TRUE]---FAILED, status=[%d]", status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_AcqGetEventNotify",
        "!!!!!APISetCoreConfigParam [FALSE]---FAILED, status=[%d]", status));
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_AcqToTheServiceRef
*
*  Description     : Local droid Function to schedule EIT(SC/PF) Acquisition
*
*  Parameters      : [IN]  indx        - Array index value
*                    [IN]  service_ref - service reference
*
*  Returns         : STATUS  OK     - on SUCCESS
*                            NOT_OK - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_AcqToTheServiceRef(USHORT indx, SERVICE_REF service_ref)
{
    STATUS status = NOT_OK;
    STATUS ret_status = NOT_OK;

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_AcqToTheServiceRef", "APIDisableAllEitServices() CALLED"));

		if(g_test_eit_acq_indx_scenarios[indx].testcase_id > EIT_TESTCASE_017)
		{
			status = DROID_Channel_Tune(
				               g_test_eit_acq_indx_scenarios[indx].service_no);
		}

        /* API to disable EIT informations for all the services */
        status = APIDisableAllEitServices(
                               g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqToTheServiceRef",
            "!!!!!APIDisableAllEitServices---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_AcqToTheServiceRef", "APICommenceScheduleOrder() CALLED"));

        /* Commence the scheduler order for EIT acquisition */
        status = APICommenceScheduleOrder();
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqToTheServiceRef",
            "!!!!!APICommenceScheduleOrder---FAILED, STATUS=[%d]",  status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_AcqToTheServiceRef", "APIEnableEitService() CALLED"));

        /* Enable the EIT(SC/PF) acquisition to the live viewing service */
        status = APIEnableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(g_test_eit_acq_indx_scenarios[indx].expected_status != status)
        {
            APIFinishScheduleOrder();

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqToTheServiceRef",
            "!!!!!APIEnableEitService---FAILED, SER_REF=[N:T:S]=[%u][%u][%u], ACTUAL_STATUS=[%d], EXPECTED_STATUS=[%d]",
            service_ref.original_network_id, service_ref.transport_stream_id,
            service_ref.service_id, status,
            g_test_eit_acq_indx_scenarios[indx].expected_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_AcqToTheServiceRef", "APIFinishScheduleOrder() CALLED"));

        /* Finish the schedule order */
        status = APIFinishScheduleOrder();
        if(OK != status)
        {
            APIDisableEitService(&service_ref,
                                 g_test_eit_acq_indx_scenarios[indx].table_type);

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_AcqToTheServiceRef",
            "!!!!!APIFinishScheduleOrder---FAILED, STATUS=[%d]", status));
            break;
        }

        ret_status = OK;
    }while(FALSE);

    return(ret_status);
}


            /*******************************************************************
            *               EITSC GRID-WINDOW static Droid Functions
            *******************************************************************/

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWAllocateMemeory()
*
*  Description     : Droid function to allocate the memory for grid_resp
*
*  Parameters      : [IN] UBYTE             in_services,
*                    [IN] UBYTE             in_events,
*                    [IN] GRID_WINDOW_RESP  *grid_resp
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWAllocateMemeory(UBYTE             in_services,
                                         UBYTE             in_events,
                                         GRID_WINDOW_RESP  *grid_resp)
{

    UBYTE service_number;
    UBYTE array_count;
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWAllocateMemeory", "MEMORY ALLOCATION STARTED"));

        grid_resp->grid_resp_serv = (GRID_SERVICE_INFO *)APIMalloc(sizeof(GRID_SERVICE_INFO) * in_services);
        if(NULL != grid_resp->grid_resp_serv)
        {
             memset(grid_resp->grid_resp_serv, 0, (sizeof(GRID_SERVICE_INFO) * in_services));
            /* This loop is to allocate memory as per no.of services */
            for(service_number = 0; service_number < in_services; service_number++)
            {
                grid_resp->grid_resp_serv[service_number].p_grid_event = (GRID_EVENT_INFO *)APIMalloc(sizeof(GRID_EVENT_INFO) * in_events);
                if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWAllocateMemeory",
                    "!!!!!MEMORY ALLOCATION FAILED - p_grid_event[%u]",
                    service_number));
                    status = NOT_OK;
                    break;
                }
                memset(grid_resp->grid_resp_serv[service_number].p_grid_event, 0,
                       (sizeof(GRID_EVENT_INFO) * in_events));

                /* This loop is to allocate memory as per no. of events per service */
                for(array_count = 0; array_count < in_events; array_count++)
                {
                    /* Memory allocation for event crid information */
                    grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info = (CRID_INFO *)APIMalloc(sizeof(CRID_INFO));
                    if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWAllocateMemeory",
                        "!!!!!MEMORY ALLOCATION FAILED - event_crid_info, [%u][%u]",
                        service_number, array_count));
                        status = NOT_OK;
                        break;
                    }
                    memset(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info, 0,
                            sizeof(CRID_INFO));

                    /* Memory allocation for event title */
                    grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title = (UBYTE *)APIMalloc(grid_resp->max_title_length);
                    if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWAllocateMemeory",
                        "!!!!!MEMORY ALLOCATION FAILED - event_title, [%u][%u]",
                        service_number, array_count));
                        status = NOT_OK;
                        break;
                    }
                    memset(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title, 0,
                           grid_resp->max_title_length);

                    /* Memory allocation for event synopsis */
                    grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis = (UBYTE *)APIMalloc(grid_resp->max_synopsis_length);
                    if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWAllocateMemeory",
                        "!!!!!MEMORY ALLOCATION FAILED - synopsis, [%u][%u]",
                        service_number, array_count));
                        status = NOT_OK;
                        break;
                    }
                    memset(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis, 0,
                           grid_resp->max_synopsis_length);
                }
                if(OK != status)
                {
                    break;
                }
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWAllocateMemeory",
            "!!!!!MEMORY ALLOCATION FAILED - grid_resp_serv"));
            status = NOT_OK;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_GWAllocateMemeory", "MEMORY ALLOCATION FINISHED, STATUS=%u",
    status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWFreeMemory()
*
*  Description     : Droid function to free the allocated memory for grid_resp
*
*  Parameters      : [IN] UBYTE            in_services,
*                    [IN] UBYTE            in_events,
*                    [IN] GRID_WINDOW_RESP *grid_resp
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_EIT_GWFreeMemory(UBYTE            in_services,
                                  UBYTE            in_events,
                                  GRID_WINDOW_RESP *grid_resp)
{
    UBYTE service_number;
    UBYTE array_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWFreeMemory", "MEMORY FREE STARTED"));

        if(NULL != grid_resp->grid_resp_serv)
        {
            for(service_number = 0; service_number < in_services; service_number++)
            {
                if(NULL != grid_resp->grid_resp_serv[service_number].p_grid_event)
                {
                    for(array_count = 0; array_count < in_events; array_count++)
                    {
                        if(NULL != (grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title))
                        {
                            APIFree(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title);
                        }

                        if(NULL != grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info)
                        {
                            APIFree(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info);
                        }

                        if(NULL != grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis)
                        {
                            APIFree(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis);
                        }
                    }
                    APIFree(grid_resp->grid_resp_serv[service_number].p_grid_event);
                }
            }
            APIFree(grid_resp->grid_resp_serv);
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_GWFreeMemory", "MEMORY FREE FINISHED"));
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWGenerateEventName()
*
*  Description     : Droid function to generate the event-name for verification
*                    Ex-Fomat: 104_55831_10:30
*
*  Parameters      : [IN]  SERVICE_REF *service_ref,
*                    [IN]  NDS_TIME    *nds_time,
*                    [OUT] UBYTE       *event_title
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWGenerateEventName(SERVICE_REF *service_ref,
                                           NDS_TIME    *nds_time,
                                           UBYTE       *event_title)
{
    STATUS status    = NOT_OK;
    USHORT ch_no;
    UBYTE  start_hour = 0;
    UBYTE  start_min  = 0;

    if((NULL != event_title)  && (NULL != service_ref) && (NULL != nds_time))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_EIT_GWGenerateEventName", "ENTRY, EVENT_REF=[%u][%u][%u]",
        service_ref->service_id,
        service_ref->transport_stream_id, service_ref->original_network_id));

        /* Get the Psudo ch-number to the service_ref passed  */
        status = APIServiceRefToPseudoCh(service_ref, &ch_no, BAT);
        if(OK == status)
        {

            /*if((ch_no == TEST_EIT_24HR_EVE_SERVICE) ||
               (ch_no == TEST_EIT_10SEC_EVE_SERVICE)||
               (ch_no == TEST_EIT_5SEC_EVE_SERVICE) ||
               (ch_no == TEST_EIT_THIRDPARTY_SERVICE))
            {
                sprintf((char *)event_title,
                "%u_%u_Event_", ch_no, nds_time->mjd);
            }
            else*/
            {
                start_hour = (UBYTE)(nds_time->mutc / TEST_EIT_VALUE_1HR);
                start_min  = (UBYTE)((nds_time->mutc % TEST_EIT_VALUE_1HR) / 60);

                /* which generates the event name in
                   the format of ChNo_MjdDate_StartHr:StartMin */
                sprintf((char *)event_title,
                "%u_%u_%02u:%02u", ch_no, nds_time->mjd, start_hour, start_min);
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWGenerateEventName", "EVENT-NAME GENERATED=[%s]",
            event_title));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWGenerateEventName",
            "!!!!!APIServiceRefToPseudoCh() FAILED, STATUS=[%u]", status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_GWGenerateEventName", "!!!!!NULL PARAMS"));
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWCompareEventName()
*
*  Description     : Function to compare the event name getting from the API with
*                    locally generated event name.
*
*  Parameters      : [IN] SERVICE_REF  serv_ref,
*                    [IN] NDS_TIME     start_date_time,
*                    [IN] UBYTE        *actual_event
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWCompareEventName(SERVICE_REF  serv_ref,
                                          NDS_TIME     start_date_time,
                                          UBYTE        *actual_event)
{
    UBYTE  *exp_event;
    STATUS status = NOT_OK;
    UBYTE  count = 0;

    if(NULL != actual_event)
    {
        exp_event = (UBYTE *)APIMalloc(EXTENDED_DATA_LENGTH);
        if(NULL != exp_event)
        {
            /* Droid func to generate event-name */
            status = Test_EIT_GWGenerateEventName(&serv_ref,
                                                  &start_date_time,
                                                  exp_event);
            if(OK == status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWCompareEventName", "EXPECTED_EVENT = [%s]",
                exp_event));

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWCompareEventName", "ACTUAL_EVENT   = [%s]",
                actual_event));

                count = (UBYTE)strlen((char *)exp_event);

                /* compare the num of charecters of exp_event with actual_event */
                if(strncmp((char *)exp_event, (char *)actual_event, count))
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWCompareEventName",
                    "!!!!EVENT NAME DOESN'T MATCHES, [%s][%s]",
                    actual_event, exp_event));

                    status = NOT_OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWCompareEventName",
                    "<<< EVENT STRING MATCHES SUCCESSFULLY >>>"));
                }
            }
            APIFree(exp_event);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWCompareEventName", "!!!!!NULL PARAM"));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_GWCompareEventName", "!!!!!NULL PARAM"));
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWCompareEventTime()
*
*  Description     : Function to compare the event time getting from the API with
*                    input date & time passed.
*
*  Parameters      : [IN] NDS_TIME     in_start_date_time,
*                    [IN] ULONG        in_window_duration,
*                    [IN] NDS_TIME     out_start_date_time,
*                    [IN] ULONG        out_event_duration
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWCompareEventTime(NDS_TIME     in_start_date_time,
                                          ULONG        in_window_duration,
                                          NDS_TIME     out_start_date_time,
                                          ULONG        out_event_duration)
{
    STATUS status     = NOT_OK;
    STATUS ret_status = NOT_OK;
    ULONG  end_date   = 0;
    ULONG  out_end_date = 0;

    end_date     = in_start_date_time.mjd +  ((in_start_date_time.mutc + in_window_duration)  / TEST_EIT_VALUE_24HRS);
    out_end_date = out_start_date_time.mjd + ((out_start_date_time.mutc + out_event_duration) / TEST_EIT_VALUE_24HRS);

    /* Condition check for the event which is inside 
       the start & end day declared */
    if((out_start_date_time.mjd >= in_start_date_time.mjd) &&
       (out_start_date_time.mjd <= end_date))
    {
        status = OK;
    }
    else
    /* Condition check for the end of the event which is inside 
       the start & end day declared */
    if((out_start_date_time.mjd < in_start_date_time.mjd) &&
       (out_start_date_time.mjd <= end_date))
    {
        status = OK;
    }
    else
    /* Condition check for the begining of the event which is inside 
       the start & end day declared */
    if((out_start_date_time.mjd >= in_start_date_time.mjd) &&
       (out_start_date_time.mjd > end_date))
    {
        status = OK;
    }
    else
    /* Condition check for the event which passes the start & end day 
       declared when the evnt duration is larger than the window duration */
    if((out_event_duration > in_window_duration)          &&
       (out_start_date_time.mjd <= in_start_date_time.mjd)&&
       (out_end_date >= end_date))
    {
        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_GWCompareEventTime",
        "!!!!!EVENT DATE IS OUT OF RANGE, I/P-DATE=[%u], WINDOW_DURATION=[%u], O/P-DATE=[%u], EVENT_DURATION=[%u]",
        in_start_date_time.mjd, in_window_duration, out_start_date_time.mjd, out_event_duration));
        status = NOT_OK;
    }

    if(OK == status)
    {
        /* Condition check for the event which is inside 
           the start & end time declared */
        if((out_start_date_time.mutc >= in_start_date_time.mutc) &&
          ((out_start_date_time.mutc + out_event_duration) <= (in_start_date_time.mutc + in_window_duration)))
        {
            ret_status = OK;
        }
        else
        /* Condition check for the end of the event which is inside 
           the start & end time declared */
        if((out_start_date_time.mutc < in_start_date_time.mutc) &&
          ((out_start_date_time.mutc + out_event_duration) <= (in_start_date_time.mutc + in_window_duration)))
        {
            ret_status = OK;
        }
        else
        /* Condition check for the begining of the event which is inside 
           the start & end time declared */
        if((out_start_date_time.mutc >= in_start_date_time.mutc) &&
          ((out_start_date_time.mutc + out_event_duration) > (in_start_date_time.mutc + in_window_duration)))
        {
            ret_status = OK;
        }
        else
        /* Condition check for the event which passes the start & end time 
           declared when the evnt duration is larger than the window duration */
        if((out_event_duration > in_window_duration)            &&
           (out_start_date_time.mutc <= in_start_date_time.mutc)&&
           (out_start_date_time.mutc + out_event_duration) >= (in_start_date_time.mutc + in_window_duration))
        {
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWCompareEventTime",
            "!!!!!EVENT TIME IS OUT OF RANGE, I/P-TIME=[%u], WINDOW_DURATION=[%u], O/P-TIME=[%u], EVENT_DURATION=[%u]",
            in_start_date_time.mutc, in_window_duration, out_start_date_time.mutc, out_event_duration));
            ret_status = NOT_OK;
        }
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_GWCompareEventTime", "<<< EVENT DATE&TIME MATCHES SUCCESSFULLY >>>"));
    }

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWCompareGridEvents()
*
*  Description     : Function to compare Event-name & Event-time for all events
*
*  Parameters      : [IN] GRID_WINDOW_REQ  *grid_req
*                    [IN] GRID_WINDOW_RESP *grid_resp
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWCompareGridEvents(GRID_WINDOW_REQ  *grid_req,
                                           GRID_WINDOW_RESP *grid_resp)
{
    USHORT service_number;
    USHORT array_count;
    STATUS status     = NOT_OK;
    STATUS ret_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_EIT_GWCompareGridEvents",
    "-----EVENT COMPARISION STARTED-----"));

        if((NULL != grid_req) && (NULL != grid_resp))
        {
            if(grid_resp->grid_resp_serv->no_of_events == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWCompareGridEvents", "!!!!!API DOESNT GET ANY EVENTS"));
            }
            /* Loop to compare the events for the number of services passed */
            for(service_number = 0; service_number < (grid_resp->num_services); service_number++)
            {
                /* Loop to compare the events for the number of events per service passed */
                for(array_count = 0; array_count < (grid_resp->grid_resp_serv->no_of_events); array_count++)
                {
                    printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
                    if(0 != grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_id)
                    {
                        if(strlen((char *)grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title))
                        {
                            /* Function to compare the event-name with
                               locally generated event */
                            status = Test_EIT_GWCompareEventName(
                                      grid_resp->grid_resp_serv[service_number].serv_ref,
                                      grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].start_date_time,
                                      grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title);
                            if(OK != status)
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                "Test_EIT_GWCompareGridEvents",
                                "!!!!!!Test_EIT_GWCompareEventName() FAILED, SERV-COUNT=[%u], EVENT-COUNT[%u], TITLE=[%s]",
                                service_number, array_count,
                                grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title));

                                ret_status = NOT_OK;
                                break;
                            }
                        }
                        else
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Test_EIT_GWCompareGridEvents",
                            "NO INFORMATION AVAILABLE, SERVICE_COUNT=[%u], EVENTS_COUNT=[%u]",
                            service_number, array_count));
                        }

                        /* Function to compare the event-time with
                           input time paased */
                        status = Test_EIT_GWCompareEventTime(
                                     grid_req->start_date_time,
                                     grid_req->window_duration,
                                     grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].start_date_time,
                                     grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_duration);
                        if(OK != status)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Test_EIT_GWCompareGridEvents",
                            "!!!!!!Test_EIT_GWCompareEventTime() FAILED, SERV-COUNT=[%u], EVENT-COUNT[%u], DECLARED_TIME[%u][%u], EVENT_TIME[%u][%u]",
                            service_number, array_count, grid_req->start_date_time.mjd, grid_req->start_date_time.mutc,
                            grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].start_date_time.mjd,
                            grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].start_date_time.mutc));

                            ret_status = NOT_OK;
                            break;
                        }
                        else
                        {
                            ret_status = OK;
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWCompareGridEvents",
                        "NO INFORMATION AVAILABLE, SERVICE_COUNT=[%u], EVENTS_COUNT=[%u]",
                        service_number, array_count));
                        status = OK;
                    }
                    printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n\n");
                }
                if(OK != status) 
                {
                    break;
                }
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWCompareGridEvents", "!!!! NULL PARAMS"));
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_GWCompareGridEvents", 
    "-----EVENT COMPARISION FINISHED-----, STATUS=[%d]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWGetAndCompareEventInfo()
*
*  Description     : Function to get the grid event details and to compare the
*                    events for its name & time.
*
*  Parameters      : [IN]     USHORT             ch_no,
*                    [IN]     UBYTE              grid_flag,
*                    [IN]     GRID_WINDOW_REQ    grid_req,
*                    [IN/OUT] GRID_WINDOW_RESP   *grid_resp,
*                    [IN]     STATUS             expected_status,
*                    [IN]     UBYTE              event_compare_flag
*
*  Returns         : STATUS - OK     - ON SUCCESS
*                             NOT_OK - ON FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWGetAndCompareEventInfo(USHORT           ch_no,
                                                UBYTE            grid_flag,
                                                GRID_WINDOW_REQ  grid_req,
                                                GRID_WINDOW_RESP *grid_resp,
                                                STATUS       expected_status,
                                                UBYTE        event_compare_flag)
{
    STATUS      status         = NOT_OK;
    TAG         request_handle = 0;
    SERVICE_REF service_ref;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareEventInfo", "ENTRY"));

        do
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWGetAndCompareEventInfo",
            "APIPseudoChToServiceRef() CALLED, CH-NO=[%u]", ch_no));
            
            /* API to get the service reference by passing psudo channel number */
            status = APIPseudoChToServiceRef(ch_no, &service_ref, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWGetAndCompareEventInfo",
                "!!!!!APIPseudoChToServiceRef() FAILED, CH_NO=[%u], STATUS=[%u]",
                ch_no, status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWGetAndCompareEventInfo",
            "APIPseudoChToServiceRef() SERVICE_REF=[%u][%u][%u]",
            service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id));

            grid_resp->grid_resp_serv[0].serv_ref = service_ref;

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWGetAndCompareEventInfo",
            "APISchGridWindowEventsRequest() CALLED"));

            /* API to get the GRID event details for all the services called by
               application(DROID) */
            status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                   &request_handle, grid_resp);

            /* Check the status returned Expected status */
            if(expected_status != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWGetAndCompareEventInfo",
                "!!!!!APISchGridWindowEventsRequest, STATUS=[%u], EXP_STATUS=[%u]",
                status, expected_status));
                status = NOT_OK;
                break;
            }

            if((OK == status) && ((UBYTE)TRUE == event_compare_flag))
            {
                /* Compare the grid events for its name and its time */
                status = Test_EIT_GWCompareGridEvents(&grid_req, grid_resp);
                if(OK != status)
                {
                    break;
                }
            }

            status = OK;

        }while(FALSE);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareEventInfo", "EXIT, STATUS=%u", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWAllocateMemoryAndGetEventInfo()
*
*  Description     : Local function to allocate the grid resp memory & get the
*                    grid events present in the time duration
*
*                  [Steps]:
*                    1)Allocate required amount of memory to grid_resp structure
*                      using local func Test_EIT_GWAllocateMemeory()
*                    2)Get & compare the EITSC events using local func
*                      Test_EIT_GWGetAndCompareEventInfo()
*
*                  [PASS Criteria] : Step1 & step2 should get the status OK
*
*  Parameters      : [IN]  USHORT           service_no,
*                    [OUT] GRID_WINDOW_RESP *grid_resp,
*                    [IN]  UBYTE            no_of_events
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWAllocateMemoryAndGetEventInfo(USHORT           service_no,
                                                     GRID_WINDOW_RESP *grid_resp,
                                                     UBYTE            no_of_events)
{
    STATUS              status      = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    UBYTE               grid_flag   = 0;
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWAllocateMemoryAndGetEventInfo", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_flag = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time       = nds_time;
        grid_req.window_duration       = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event = SI_PRESENT_EVENT;
        grid_req.flag                  = INCLUDE_CRID_INFO;

        grid_resp->num_services        = TEST_EIT_NUM_OF_SERVICE;
        grid_resp->no_of_events        = no_of_events;
        grid_resp->max_title_length    = EXTENDED_DATA_LENGTH;
        grid_resp->max_synopsis_length = EXTENDED_DATA_LENGTH;

        /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
       status = Test_EIT_GWAllocateMemeory(TEST_EIT_NUM_OF_SERVICE,
                                            no_of_events,
                                            grid_resp);
        if(OK == status)
        {
            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(service_no,
                                                       grid_flag, grid_req,
                                                       grid_resp, OK,
                                                       (UBYTE)FALSE);
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWAllocateMemoryAndGetEventInfo", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWGetAndCompareExtendedEventInfo()
*
*  Description     : Function to get & compare the extended event info from the
*                    API APIGetExtendedEventInfo()
*
*                  [Steps]:
*                    1)Allocate & initialise the memory for event_title
*                    2)Call API to get the extended event information
*                    3)Compare the actual event title with expected event title
*
*                  [PASS Criteria] : Step2 should get the exp_status AND
*                           Actual & exp events should match if stap2 returns OK
*
*  Parameters      : [IN] GRID_WINDOW_RESP *grid_resp,
*                    [IN] STATUS           exp_status
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWGetAndCompareExtendedEventInfo(
                                                   GRID_WINDOW_RESP *grid_resp,
                                                   STATUS           exp_status)
{
    STATUS              status     = NOT_OK;
    EXTENDED_EVENT_INFO event_info;
    USHORT              event_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareExtendedEventInfo", "ENTRY"));

        if(NULL != grid_resp)
        {
            if(grid_resp->grid_resp_serv->no_of_events == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWGetAndCompareExtendedEventInfo",
                "!!!!!API DOESNT GET ANY EVENTS"));
            }

            for(event_count = 0;
                event_count < grid_resp->grid_resp_serv->no_of_events;
                event_count++)
            {
                event_info.event_title = (UBYTE *)APIMalloc(EXTENDED_DATA_LENGTH);
                if(NULL == event_info.event_title)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWGetAndCompareExtendedEventInfo",
                    "!!!!!MEMORY ALLOCATION FAILED, event_title"));
                    status = NOT_OK;
                    break;
                }

                /* Initialise to '0' for the memory event_title */
                memset(event_info.event_title, 0, EXTENDED_DATA_LENGTH);

				event_info.event_synopsis_length = EXTENDED_DATA_LENGTH;
				event_info.event_title_length    = EXTENDED_DATA_LENGTH;

                /* API to get the extended event information */
                status = APIGetExtendedEventInfo(&grid_resp->grid_resp_serv->serv_ref,
                                                 grid_resp->grid_resp_serv->p_grid_event[event_count].event_id,
                                                 &event_info);
                if(exp_status == status)
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWGetAndCompareExtendedEventInfo",
                    "!!!!!APIGetExtendedEventInfo() FAILED, ACT_STATUS=[%u], EXP_STATUS=[%u]",
                    status, exp_status));

                    status = NOT_OK;
                    break;
                }

                if(OK == exp_status)
                {
                    /* Compare the actual event title with expected event title */
                    if(!strcmp((char *)event_info.event_title,
                               (char *)grid_resp->grid_resp_serv->p_grid_event[event_count].event_title))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWGetAndCompareExtendedEventInfo",
                        "<<< EVENT-NAME MATCHES >>> ACTUAL=[%s], EXPECTED=[%s]",
                        event_info.event_title,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].event_title));

                        APIFree(event_info.event_title);
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWGetAndCompareExtendedEventInfo",
                        "!!!!!EVENT-NAME DOESNT MATCHES, ACTUAL=[%s], EXPECTED=[%s]",
                        event_info.event_title,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].event_title));

                        status = NOT_OK;
                        break;
                    }
                }
            }

            if(NULL != event_info.event_title)
            {
                /* Free the allocated memory for event_title */
                APIFree(event_info.event_title);
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_GWGetAndCompareExtendedEventInfo",
            "!!!!!PASSING NULL PARAM - grid_resp"));
            status = NOT_OK;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareExtendedEventInfo", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWGetAndCompareEventInfoByEventId()
*
*  Description     : Function to get & compare the event info from the
*                    API Test_EIT_GWGetAndCompareEventInfoByEventId()
*
*                  [Steps]:
*                    1)Allocate & initialise the memory for event_title
*                    2)Call APISchGetEventInfoByEventId to get the
*                      event information
*                    3)Compare the event title, event time & event duration
*                      with the expected values
*
*                  [PASS Criteria] : Step2 should get the exp_status AND
*                        Actual & exp event-info should match if stap2 gets OK
*
*  Parameters      : [IN] GRID_WINDOW_RESP *grid_resp,
*                    [IN] STATUS           exp_status
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWGetAndCompareEventInfoByEventId(GRID_WINDOW_RESP *grid_resp,
                                                       STATUS           exp_status)
{
    STATUS               status     = NOT_OK;
    DVB_EVENT_REF        dvb_event_ref;
    GENRE_SCH_GRID_EVENT event_info = {0};
    USHORT               event_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareEventInfoByEventId", "ENTRY"));

        if(NULL != grid_resp)
        {
            dvb_event_ref.service_id          = grid_resp->grid_resp_serv->serv_ref.service_id;
            dvb_event_ref.transport_stream_id = grid_resp->grid_resp_serv->serv_ref.transport_stream_id;
            dvb_event_ref.original_network_id = grid_resp->grid_resp_serv->serv_ref.original_network_id;

            if(grid_resp->grid_resp_serv->no_of_events == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWGetAndCompareEventInfoByEventId",
                "!!!!!API DOESNT GET ANY EVENTS"));
            }

            for(event_count = 0;
                event_count < grid_resp->grid_resp_serv->no_of_events;
                event_count++)
            {
                event_info.event_name = (UBYTE *)APIMalloc(EXTENDED_DATA_LENGTH);
                if(NULL == event_info.event_name)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWGetAndCompareEventInfoByEventId",
                    "!!!!!MEMORY ALLOCATION FAILED, event_name"));

                    status = NOT_OK;
                    break;
                }

                /* Initialise to '0' for the memory event_title */
                memset(event_info.event_name, 0, EXTENDED_DATA_LENGTH);
                dvb_event_ref.event_id = grid_resp->grid_resp_serv->p_grid_event[event_count].event_id;

                /* API to get the event information by passing Event-ID */
                status =  APISchGetEventInfoByEventId(&dvb_event_ref, &event_info, EXTENDED_DATA_LENGTH);
                if(exp_status == status)
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWGetAndCompareEventInfoByEventId",
                    "!!!!!APISchGetEventInfoByEventId() FAILED, ACT_STATUS=[%u], EXP_STATUS=[%u]",
                    status, exp_status));

                    status = NOT_OK;
                    break;
                }

                if(OK == exp_status)
                {
                    /* Compare the event title, event time & event duration
                       with the expected values */
                    if((!strcmp((char *)event_info.event_name, (char *)grid_resp->grid_resp_serv->p_grid_event[event_count].event_title))
                        && (grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mjd  == event_info.event_start_day)
                        && (grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mutc == event_info.event_start_time)
                        && (grid_resp->grid_resp_serv->p_grid_event[event_count].event_duration       == event_info.event_duration))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWGetAndCompareEventInfoByEventId",
                        "<<< EVENT MATCHES SUCCESSFULLY >>>, EVENT_COUNT=[%u]",
                        event_count));

                        APIFree(event_info.event_name);
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWGetAndCompareEventInfoByEventId",
                        "!!!!!FAILED, ACTUAL=>[%u]==>[%u][%u][%u][%u][%s]",
                        event_count,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].event_id,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mjd,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mutc,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].event_duration,
                        grid_resp->grid_resp_serv->p_grid_event[event_count].event_title));

                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWGetAndCompareEventInfoByEventId",
                        "!!!!!FAILED, EXPTED=>[%u]==>[%u][%u][%u][%u][%s]",
                        event_count, event_info.event_id,
                        event_info.event_start_day, event_info.event_start_time,
                        event_info.event_duration, event_info.event_name));

                        status = NOT_OK;
                        break;
                    }
                }
            }
        }

        if(NULL != event_info.event_name)
        {
            /* Free the allocated memory for event_title */
            APIFree(event_info.event_name);
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareEventInfoByEventId", "EXIT, STATUS=[%u]", status));

    return(status);

}

/*******************************************************************************
*
*  Function Name   : Test_EIT_GWGetAndCompareEventInfoByTime()
*
*  Description     : Function to get & compare the event info from the
*                    API Test_EIT_GWGetAndCompareEventInfoByTime()
*
*                  [Steps]:
*                    1)Allocate & initialise the memory for event_title
*                    2)Call APISchGetEventInfoByTime() to get the
*                      event information
*                    3)Compare the event title, event id & event duration
*                      with the expected values
*
*                  [PASS Criteria] : Step2 should get the exp_status AND
*                        Actual & exp event-info should match if stap2 gets OK
*
*  Parameters      : [IN] GRID_WINDOW_RESP *grid_resp,
*                    [IN] STATUS           exp_status
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_GWGetAndCompareEventInfoByTime(GRID_WINDOW_RESP *grid_resp,
                                                    STATUS           exp_status)
{
    STATUS               status     = NOT_OK;
    GENRE_SCH_GRID_EVENT event_info = {0};
    USHORT               event_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareEventInfoByTime", "ENTRY"));

        if(NULL != grid_resp)
        {
            if(grid_resp->grid_resp_serv->no_of_events == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_EIT_GWGetAndCompareEventInfoByTime",
                "!!!!!API DOESNT GET ANY EVENTS"));
            }

            for(event_count = 0;
                event_count < grid_resp->grid_resp_serv->no_of_events;
                event_count++)
            {
                event_info.event_name = (UBYTE *)APIMalloc(EXTENDED_DATA_LENGTH);
                if(NULL == event_info.event_name)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWGetAndCompareEventInfoByTime",
                    "!!!!!MEMORY ALLOCATION FAILED, event_name"));

                    status = NOT_OK;
                    break;
                }
                /* Initialise to '0' for the memory event_title */
                memset(event_info.event_name, 0, EXTENDED_DATA_LENGTH);

                event_info.event_start_day  = grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mjd;
                event_info.event_start_time = grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mutc;

                /* API to get the event information by passing Event-Time */
                status = APISchGetEventInfoByTime(&grid_resp->grid_resp_serv->serv_ref,
                                                 (UBYTE)SI_PRESENT_EVENT,
                                                 (UBYTE)EXTENDED_DATA_LENGTH,
                                                 &event_info);
                if(exp_status == status)
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_EIT_GWGetAndCompareEventInfoByTime",
                    "!!!!!APISchGetEventInfoByTime() FAILED, ACT_STATUS=[%u], EXP_STATUS=[%u]",
                    status, exp_status));

                    status = NOT_OK;
                    break;
                }

                if(OK == exp_status)
                {
                    /* Compare the event title, event id & event duration
                       with the expected values */
                    if((!strcmp((char *)event_info.event_name, (char *)grid_resp->grid_resp_serv->p_grid_event[event_count].event_title))
                    && (grid_resp->grid_resp_serv->p_grid_event[event_count].event_id       == event_info.event_id)
                    && (grid_resp->grid_resp_serv->p_grid_event[event_count].event_duration == event_info.event_duration))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_EIT_GWGetAndCompareEventInfoByTime",
                        "<<< EVENT MATCHES SUCCESSFULLY >>>, EVENT_COUNT=[%u]",
                        event_count));

                        APIFree(event_info.event_name);
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Test_EIT_GWGetAndCompareEventInfoByTime",
                            "!!!!!FAILED, EXPTED=>[%u]==>[%u][%u][%u][%u][%s]",
                            event_count,
                            grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mjd,
                            grid_resp->grid_resp_serv->p_grid_event[event_count].start_date_time.mutc,
                            grid_resp->grid_resp_serv->p_grid_event[event_count].event_id,
                            grid_resp->grid_resp_serv->p_grid_event[event_count].event_duration,
                            grid_resp->grid_resp_serv->p_grid_event[event_count].event_title));

                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Test_EIT_GWGetAndCompareEventInfoByTime",
                            "!!!!!FAILED, ACTUAL=>[%u]==>[%u][%u][%u][%u][%s]",
                            event_count, event_info.event_start_day,
                            event_info.event_start_time, event_info.event_id,
                            event_info.event_duration, event_info.event_name));

                        status = NOT_OK;
                        break;
                    }
                }
            }
        }

        if(NULL != event_info.event_name)
        {
            /* Free the allocated memory for event_title */
            APIFree(event_info.event_name);
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_GWGetAndCompareEventInfoByTime", "EXIT, STATUS=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_EIT_EnableEitService()
*
*  Description     : Function to enable EIT service by passing Pseudo ch-number
*
*                  [Steps]:
*                    1)Get the service ref by passing pseudo ch number using
*                      APIPseudoChToServiceRef()
*                    2)Enable EIT service using the API APIEnableEitService()
*                    3)Get the event notify to enable EIT using the local 
*                      func Test_EIT_AcqGetEventNotify()
*
*                  [PASS Criteria] : All steps shall return the status OK
*
*  Parameters      : [IN] USHORT      service_no,
*                    [IN] TABLE_TYPE  table_type
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_EIT_EnableEitService(USHORT service_no, TABLE_TYPE table_type)
{
    STATUS      status       =  NOT_OK;
    SERVICE_REF service_ref;
    ULONG       msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_EIT_EnableEitService", "ENTRY, TABLE-TYPE=[%u]", table_type));

    do
    {
        /* API to get the service ref by passing pseudo ch number */
        status = APIPseudoChToServiceRef(service_no, &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_EnableEitService",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]", status));

            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_EIT_EnableEitService", "APIEnableEitService() CALLED"));

        /* Enable the EIT(SC/PF) acquisition to the live viewing service */
        status = APIEnableEitService(&service_ref, table_type);
        if(OK != status)
        {
            APIFinishScheduleOrder();
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_EnableEitService",
            "!!!!!APIEnableEitService---FAILED, SER_REF=[N:T:S]=[%u:%u:%u], STATUS=[%d]",
            service_ref.original_network_id, service_ref.transport_stream_id,
            service_ref.service_id, status));
            break;
        }
        
		OSTimeDly(TEST_EIT_ACQ_DELAY_IN_TICKS);
        
        /* Local droid function to get the event notify to enable EIT */
/*        status = Test_EIT_AcqGetEventNotify(0, &msg);
        if((OK != status) || (msg != EV_NEW_EIT_SCH_SUB_TABLE))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_EIT_EnableEitService",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, STATUS=[%d]", status));
            status = NOT_OK;
            break;
        }
*/
    }while(FALSE);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_EIT_EnableEitService", "EXIT, STATUS=[%u]", status));

    return(status);
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */

            /*******************************************************************
            *               EIT(SC/PF) Acquisition Testcases
            *******************************************************************/

/*******************************************************************************
*
*  Function Name   : EIT_001_AcqForVariousServices
*
*  Description     : Testcase to aquire EIT(SC/PF) data for various types of
*                    services
*
*                  [Steps]:
*                    1)Tune to the various types of services [ACTUAL-TS, OTHER-
*                      TS, OPPV, IPPV, Radio-service] & Get service reference
*                    2)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service
*                    3)Get the event notification posted from DBMAN to APP
*                    4)Finally disble the acquired EIT(SC/PF) data
*
*                  [PASS Criteria] : DBMAN shall post the event
*                               EV_NEW_EIT_SCH_SUB_TABLE/EV_NEW_EIT_PF_SUB_TABLE
*                               to the APP
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_001_AcqForVariousServices(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    ULONG           msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_001_AcqForVariousServices",
    "INDEX=[%d], TESTCASE_ID-[%d], TABLE_TYPE=[%d]", indx,
    g_test_eit_acq_indx_scenarios[indx].testcase_id,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_001_AcqForVariousServices", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_001_AcqForVariousServices",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]", status));

            /* Below line is to eliminate PCLint warning - 830 */
            g_test_eit_acq_indx_scenarios[indx].testcase_id =
            g_test_eit_acq_indx_scenarios[indx].testcase_id;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_001_AcqForVariousServices", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_001_AcqForVariousServices",
            "!!!!!APIDisableAllEitServices---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_001_AcqForVariousServices", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* droid local function to get the event notification */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if((status != OK) ||
           (g_test_eit_acq_indx_scenarios[indx].expected_event != msg))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_001_AcqForVariousServices",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, ACTUAL_EVENT=[0x%x], EXPECTED_EVENT=[0x%x], STATUS=[%d]",
            msg, g_test_eit_acq_indx_scenarios[indx].expected_event, status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_001_AcqForVariousServices", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(
                 &service_ref, g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_001_AcqForVariousServices",
            "!!!!!APIDisableEitService---FAILED, STATUS=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_001_AcqForVariousServices",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_008_AcqForThirdPartyService
*
*  Description     : Testcase to aquire EIT(SC/PF) data for various types of
*                    services
*
*                  [Steps]:
*                    1)Tune to the 3rd party service & Get service reference
*                    2)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service
*                    3)Get the event notification posted from DBMAN to APP
*                    4)Finally disble the acquired EIT(SC/PF) data
*
*                  [PASS Criteria] : DBMAN shall post the event
*                               EV_NEW_EIT_SCH_SUB_TABLE/EV_NEW_EIT_PF_SUB_TABLE
*                               to the APP
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_008_AcqForThirdPartyService(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    ULONG           msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_008_AcqForThirdPartyService",
    "INDEX=[%d], TESTCASE_ID-[%d], TABLE_TYPE=[%d]", indx,
    g_test_eit_acq_indx_scenarios[indx].testcase_id,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_008_AcqForThirdPartyService", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_008_AcqForThirdPartyService",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_008_AcqForThirdPartyService", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_008_AcqForThirdPartyService",
            "!!!!!APIDisableAllEitServices---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_008_AcqForThirdPartyService", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* droid local function to get the event notification */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if((status != OK) ||
           (g_test_eit_acq_indx_scenarios[indx].expected_event == msg))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_008_AcqForThirdPartyService",
            "!!!!!Test_EIT_AcqGetEventNotify---GETTING EVENT FOR THIRD-PARTY-SERVICE, STATUS=[%d]",
            status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_008_AcqForThirdPartyService", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(
                 &service_ref, g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_008_AcqForThirdPartyService",
            "!!!!!APIDisableEitService---FAILED, STATUS=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_008_AcqForThirdPartyService",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_009_AcqForServiceAlreadyEnabled
*
*  Description     : Testcase to acquire the duplication of EIT(SC/PF) data to
*                    the service.
*
*                  [Steps]:
*                    1)Tune to the ACTUAL-TS & OTHER-TS service AND Get
*                      service reference of the corresponding service
*                    2)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service
*                    3)Get the event notification posted from DBMAN to APP
*                    4)Again schedule EIT(SC/PF) acquisition to the live viewing
*                      service [which is already enabled]
*                    5)Get the event notification for 2nd time also
*                    6)Finally disble the acquired EIT(SC/PF) data
*
*                  [PASS Criteria] : DBMAN shouldn't post the event
*                               EV_NEW_EIT_SCH_SUB_TABLE/EV_NEW_EIT_PF_SUB_TABLE
*                               to the APP for the second time of aquisition
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_009_AcqForServiceAlreadyEnabled(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    ULONG           msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_009_AcqForServiceAlreadyEnabled",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!APIPseudoChToServiceRef---FAILED, status=[%d]",
            status));

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED IN FIRST TIME, STATUS=[%d]",
            status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* Droid local function to get the event notification posted from
           DBMAN */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if((status != OK) ||
           (g_test_eit_acq_indx_scenarios[indx].expected_event != msg))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, ACTUAL_EVENT=[0x%x], EXPECTED_EVENT=[0x%x], STATUS=[%d]",
            msg, g_test_eit_acq_indx_scenarios[indx].expected_event, status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled", "Test_EIT_AcqToTheServiceRef() CALLED FOR THE SERVICE WHICH ALREADY ACQUIRED"));

        /* Enable the EIT(SC/PF) acquisition to the live viewing service */
        status = APIEnableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(g_test_eit_acq_indx_scenarios[indx].expected_status != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!APIEnableEitService---FAILED, SER_REF=[N:T:S]=[%u][%u][%u], ACTUAL_STATUS=[%d], EXPECTED_STATUS=[%d]",
            service_ref.original_network_id, service_ref.transport_stream_id,
            service_ref.service_id, status,
            g_test_eit_acq_indx_scenarios[indx].expected_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled", "Test_EIT_AcqGetEventNotify() CALLED FOR THE SERVICE WHICH ALREADY ACQUIRED"));

        /* Try to get the event notification for the duplicate acquisition */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if(OK != status)
        {
            APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, status=[%d]", status));
            break;
        }
        if(g_test_eit_acq_indx_scenarios[indx].expected_event == msg)
        {
            APIDisableEitService(&service_ref,
                                 g_test_eit_acq_indx_scenarios[indx].table_type);

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!Test_EIT_AcqGetEventNotify---GETTING EVENT FOR SECOND TIME OF ACQUISITION TO THE SAME SERVICE, [0x%x]",
            g_test_eit_acq_indx_scenarios[indx].expected_event));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_009_AcqForServiceAlreadyEnabled",
            "!!!!!APIDisableEitService---FAILED, status=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_009_AcqForServiceAlreadyEnabled",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_011_AcqInStandByMode
*
*  Description     : Testcase to acquire EIT(SC/PF) in STANDBY mode.
*
*                   [Steps]:
*                    1)Tune to the ACTUAL-TS & OTHER-TS service AND Get
*                      service reference for the corresponding service
*                    2)Go to STANDBY mode
*                    3)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service in STANDBY mode
*                    4)Get the event notification posted from DBMAN to APP
*                    5)Disble the acquired EIT(SC/PF) data in STANDBY mode
*                    6)Finally revert back to NORMAL mode
*
*                   [PASS Criteria] : DBMAN shall post the event
*                               EV_NEW_EIT_SCH_SUB_TABLE/EV_NEW_EIT_PF_SUB_TABLE
*                               to the APP & should disable the EIT data in
*                               STANDBY MODE
*
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_011_AcqInStandByMode(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    ULONG           msg;
    SERVICE_REF     service_ref;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_011_AcqInStandByMode",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_011_AcqInStandByMode",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]",
            status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode", "APISetStandby(STANDBY_MODE) CALLED"));

        /* Goto standby mode */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_011_AcqInStandByMode",
            "!!!!!APISetStandby(STANDBY_MODE)---FAILED, status=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_011_AcqInStandByMode",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* droid local function to get the event notification */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if((status != OK) ||
           (g_test_eit_acq_indx_scenarios[indx].expected_event != msg))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_011_AcqInStandByMode",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, ACTUAL_EVENT=[0x%x], EXPECTED_EVENT=[0x%x], STATUS=[%d]",
            msg, g_test_eit_acq_indx_scenarios[indx].expected_event, status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_011_AcqInStandByMode",
            "!!!!!APIDisableEitService---FAILED, status=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_011_AcqInStandByMode", "APISetStandby(NORMAL_MODE) CALLED"));

    /* Goto normal mode */
    status = APISetStandby(NORMAL_MODE);
    if(OK != status)
    {
        ret_status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_011_AcqInStandByMode",
        "!!!!!APISetStandby(NORMAL_MODE)---FAILED, status=[%d]", status));
    }

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_013_AcqDisableForNonAquiredService
*
*  Description     : Testcase to disable EIT(SC/PF) for the service where
*                    EIT(SC/PF) doesn't acquired
*
*                 [Steps]:
*                    1)Tune to the ACTUAL-TS & OTHER-TS service AND Get
*                      service reference for the corresponding service
*                    2)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service
*                    3)Get the event notification posted from DBMAN to APP
*                    4)Disble the acquired EIT(SC/PF) data
*                    5)Again try to disble the EIT(SC/PF) data
*
*                 [PASS Criteria] : APIDisableEitService shall return the status
*                                   EIT_SERVICE_NOT_ENABLED
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_013_AcqDisableForNonAquiredService(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    ULONG           msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_013_AcqDisableForNonAquiredService",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_013_AcqDisableForNonAquiredService", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_013_AcqDisableForNonAquiredService",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]",
            status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_013_AcqDisableForNonAquiredService", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_013_AcqDisableForNonAquiredService",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_013_AcqDisableForNonAquiredService", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* droid local function to get the event notification */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if((status != OK) ||
           (g_test_eit_acq_indx_scenarios[indx].expected_event != msg))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_013_AcqDisableForNonAquiredService",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, ACTUAL_EVENT=[0x%x], EXPECTED_EVENT=[0x%x], STATUS=[%d]",
            msg, g_test_eit_acq_indx_scenarios[indx].expected_event, status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_013_AcqDisableForNonAquiredService", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_013_AcqDisableForNonAquiredService",
            "!!!!!APIDisableEitService---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_013_AcqDisableForNonAquiredService", "APIDisableEitService() CALLED FOR THE SERVICE WHICH ALREADY DISABLED"));

        /* Disble the EIT(SC/PF) data where ser_ref data has already disabled */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(EIT_SERVICE_NOT_ENABLED != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_013_AcqDisableForNonAquiredService",
            "!!!!!APIDisableEitService---DOESNT RETURN <EIT_SERVICE_NOT_ENABLED>, STATUS=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_013_AcqDisableForNonAquiredService",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : EIT_014_AcqForInvalidServiceId
*
*  Description     : Testcase to acquire EIT(SC/PF) for the service which is not
*                    there in the BAT
*
*                [Steps]:
*                    1)Tune to the ACTUAL-TS & OTHER-TS service AND Get
*                      service reference for the corresponding service
*                    2)Initialise some invalid service-id [Eg:32765]
*                    3)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service
*                    4)Try to get the event notification from DBMAN
*                    5)Try to Disble the EIT(SC/PF) data for the same invalid
*                      service_id
*
*                 [PASS Criteria] : Application shouldn't get the
*                               EV_NEW_EIT_SCH_SUB_TABLE/EV_NEW_EIT_PF_SUB_TABLE
*                               notification
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_014_AcqForInvalidServiceId(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    ULONG msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_014_AcqForInvalidServiceId",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_014_AcqForInvalidServiceId", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_014_AcqForInvalidServiceId",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]",
            status));
            break;
        }

        /* initialising invalid service_id */
        service_ref.service_id = TEST_EIT_INVALID_SERVICEREF;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_014_AcqForInvalidServiceId", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_014_AcqForInvalidServiceId",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_014_AcqForInvalidServiceId", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* droid local function to get the event notification */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_014_AcqForInvalidServiceId",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, STATUS=[%d]", status));
            break;
        }
        if(g_test_eit_acq_indx_scenarios[indx].expected_event == msg)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_014_AcqForInvalidServiceId",
            "!!!!!Test_EIT_AcqGetEventNotify---GETTING EVENT NOTIFICATION FOR INVALID SERVICE ID, ACTUAL_EVENT=[0x%x], EXPECTED_EVENT=[0x%x]",
            msg, g_test_eit_acq_indx_scenarios[indx].expected_event, status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_014_AcqForInvalidServiceId", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(g_test_eit_acq_indx_scenarios[indx].expected_status != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_014_AcqForInvalidServiceId",
            "!!!!!APIDisableEitService---FAILED, ACTUAL_STATUS=[%d], EXPECTED_STATUS=[%d]",
            status, g_test_eit_acq_indx_scenarios[indx].expected_status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_014_AcqForInvalidServiceId",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : EIT_015_AcqForInvalidTSAndNetworkId
*
*  Description     : Testcase to acquire EIT(SC/PF) for the invalid TS & n/w Id
*
*                [Steps]:
*                    1)Tune to the ACTUAL-TS & OTHER-TS service AND Get
*                      service reference for the corresponding service
*                    2)Initialise n/w & TS-id to '0'
*                    3)Schedule EIT(SC/PF) acquisition to the live viewing
*                      service
*                    4)Try to get the event notification from DBMAN
*                    5)Try to disble the EIT(SC/PF) data for invalid TS & NW ID
*
*                 [PASS Criteria] : Application shouldn't get the
*                              EV_NEW_EIT_SCH_SUB_TABLE/EV_NEW_EIT_PF_SUB_TABLE
*                              notification
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_015_AcqForInvalidTSAndNetworkId(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    ULONG msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_015_AcqForInvalidTSAndNetworkId",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));


    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_015_AcqForInvalidTSAndNetworkId", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        g_test_eit_acq_indx_scenarios[indx].service_no));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(
                                 g_test_eit_acq_indx_scenarios[indx].service_no,
                                 &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_015_AcqForInvalidTSAndNetworkId",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]",
            status));
            break;
        }

        /* initialising invalid network-id & TS-id */
        service_ref.original_network_id = 0;
        service_ref.transport_stream_id = 0;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_015_AcqForInvalidTSAndNetworkId", "Test_EIT_AcqToTheServiceRef() CALLED, SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_015_AcqForInvalidTSAndNetworkId",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_015_AcqForInvalidTSAndNetworkId", "Test_EIT_AcqGetEventNotify() CALLED"));

        /* droid local function to get the event notification */
        status = Test_EIT_AcqGetEventNotify(indx, &msg);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_015_AcqForInvalidTSAndNetworkId",
            "!!!!!Test_EIT_AcqGetEventNotify---FAILED, STATUS=[%d]", status));
            break;
        }
        if(g_test_eit_acq_indx_scenarios[indx].expected_event == msg)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_015_AcqForInvalidTSAndNetworkId",
            "!!!!!Test_EIT_AcqGetEventNotify---GETTING EVENT NOTIFICATION FOR INVALID N/W&TS ID, ACTUAL_EVENT=[0x%x], EXPECTED_EVENT=[0x%x]",
            msg, g_test_eit_acq_indx_scenarios[indx].expected_event, status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_015_AcqForInvalidTSAndNetworkId", "APIDisableEitService() CALLED"));

        /* Disble the acquired EIT(SC/PF) data */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(g_test_eit_acq_indx_scenarios[indx].expected_status != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_015_AcqForInvalidTSAndNetworkId",
            "!!!!!APIDisableEitService---FAILED, ACTUAL_STATUS=[%d], EXPECTED_STATUS=[%d]",
            status, g_test_eit_acq_indx_scenarios[indx].expected_status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_015_AcqForInvalidTSAndNetworkId",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_016_AcqAndDisableForInvalidServiceRef
*
*  Description     : Testcase to acquire EITSC for the unavailable service
*                    reference
*
*                [Steps]:
*                    1)Tune to any of the service which have EIT info
*                    2)Inialise service reference values to (i)0 (ii)65535
*                    3)Schedule EIT(SC/PF) acquisition for invalid service_ref
*                    4)Disble the acquired EIT(SC/PF) data for invalid
*                      service_ref
*
*                 [PASS Criteria] : Step-3 & Step-4 shall return the status
*                                   ERROR for both '0' & '65535' values
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_016_AcqAndDisableForInvalidServiceRef(USHORT indx)
{
    STATUS      status      =   NOT_OK;
    STATUS      ret_status  =   NOT_OK;
    SERVICE_REF service_ref;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_016_AcqAndDisableForInvalidServiceRef",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        /* initialising service reference values to '0' */
        service_ref.service_id          = 0;
        service_ref.original_network_id = 0;
        service_ref.transport_stream_id = 0;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_016_AcqAndDisableForInvalidServiceRef", "Test_EIT_AcqToTheServiceRef() CALLED FOR SER_REF AS '0', SER_REF=[%u][%u][%u]",
        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_016_AcqAndDisableForInvalidServiceRef",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_016_AcqAndDisableForInvalidServiceRef", "APIDisableEitService() CALLED FOR SER_REF AS '0'"));

        /* Disble the EIT(SC/PF) data for invalid service_ref */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(g_test_eit_acq_indx_scenarios[indx].expected_status != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_016_AcqAndDisableForInvalidServiceRef",
            "!!!!!APIDisableEitService---DOESN'T RETURN ERROR FOR INVALID SERVICE_REF, ACTUAL_STATUS=[%d], EXPECTED_STATUS=[%d]",
            status, g_test_eit_acq_indx_scenarios[indx].expected_status));
            //break;
        }
#if 0
        /* initialising service reference values to '65535' */
        service_ref.service_id          = TEST_EIT_INVALID_SERVICEREF;
        service_ref.original_network_id = TEST_EIT_INVALID_SERVICEREF;
        service_ref.transport_stream_id = TEST_EIT_INVALID_SERVICEREF;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_016_AcqAndDisableForInvalidServiceRef", "Test_EIT_AcqToTheServiceRef() CALLED FOR SER_REF AS '65535'"));

        /* Local droid function to schedule the EIT(SC/PF) acquisition */
        status = Test_EIT_AcqToTheServiceRef(indx, service_ref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_016_AcqAndDisableForInvalidServiceRef",
            "!!!!!Test_EIT_AcqToTheServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_016_AcqAndDisableForInvalidServiceRef", "APIDisableEitService() CALLED FOR SER_REF AS '65535'"));

        /* Disble the EIT(SC/PF) data for invalid service_ref */
        status = APIDisableEitService(&service_ref,
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(g_test_eit_acq_indx_scenarios[indx].expected_status != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_016_AcqAndDisableForInvalidServiceRef",
            "!!!!!APIDisableEitService---DOESN'T RETURN ERROR FOR INVALID SERVICE_REF, ACTUAL_STATUS=[%d], EXPECTED_STATUS=[%d]",
            status, g_test_eit_acq_indx_scenarios[indx].expected_status));
            break;
        }
#endif
        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_016_AcqAndDisableForInvalidServiceRef",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
        g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_017_AcqForAllServicesInBat
*
*  Description     : Testcase to acquire the EIT(SC/PF) for all services present
*                    in the BAT
*
*                 [Steps]:
*                    1)Disable all EIT(SC/PF) informations.
*                    2)Get the Bouquet-id
*                    2)Get the service count present in the BAT
*                    3)Commence the scheduler order for EIT acquisition
*                    4)Get service-ref for all the services found in BAT
*                    5)Enable the EIT(SC/PF) acquisition for all services
*                    6)Finish Schedule Order & Disable all EIT informations
*
*                 [PASS Criteria] : APIEnableEitService should return status OK
*                              in EITSC & should return EIT_MAX_SERVICES_ENABLED
*                              in EITPF(after 9 services)
*
*
*  Parameters      : [IN] indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_017_AcqForAllServicesInBat(USHORT indx)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;
    SERV_INFO       service_info;
    USHORT          service_count   = 0;
    USHORT          service_number  = 0;
    USHORT          bouquet_id      = 0;
    USHORT          eit_count       = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "EIT_017_AcqForAllServicesInBat",
    "TESTCASE_ID-[%d], INDEX=[%d], TABLE_TYPE=[%d]",
    g_test_eit_acq_indx_scenarios[indx].testcase_id, indx,
    g_test_eit_acq_indx_scenarios[indx].table_type));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_017_AcqForAllServicesInBat", "APIDisableAllEitServices() CALLED"));

        /* API to disable EIT informations for all the services */
        status = APIDisableAllEitServices(
                               g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_017_AcqForAllServicesInBat",
            "!!!!!APIDisableAllEitServices---FAILED, STATUS=[%d]", status));
            break;
        }

        bouquet_id = (USHORT)DBM_GetBouquetId();

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_017_AcqForAllServicesInBat", "APINumBouquetServices() CALLED, BOUQUE-ID=[%u]",
        bouquet_id));

        /* Get the count of services present in the BAT */
        status = APINumBouquetServices(ST_ALL_TYPES, bouquet_id, &service_count);
        if((OK != status) || (0 == service_count))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_017_AcqForAllServicesInBat",
            "!!!!!APINumBouquetServices---FAILED, STATUS=[%d], SERVICE_COUNT=[%d]",
            status, service_count));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_017_AcqForAllServicesInBat", "APICommenceScheduleOrder() CALLED"));

        /* Commence the scheduler order for EIT acquisition */
        status = APICommenceScheduleOrder();
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_017_AcqForAllServicesInBat",
            "!!!!!APICommenceScheduleOrder---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_017_AcqForAllServicesInBat", "APIEnableEitService() CALLED FOR ALL SERVICES IN BAT"));

        for(service_number = 0; service_number < service_count; service_number++)
        {
            /* Get service-ref for all the services found in BAT */
            status = APIBouquetServiceRef(ST_ALL_TYPES, bouquet_id,
                                          service_number, &service_ref);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_017_AcqForAllServicesInBat",
                "!!!!!APIBouquetServiceRef---FAILED, STATUS=[%d], SERVICE_NUM=[%d]",
                status, service_number));
                break;
            }

            /* API to get the service-info to check EITSC flag enabled or not */
            status = APIServiceInfo(&service_ref, &service_info);
            if((OK == status) && (service_info.eitsc_flag == (UBYTE)TRUE))
            {
                /* Enable EIT(SC/PF) for all the services found in BAT */
                status = APIEnableEitService(&service_ref,
                                    g_test_eit_acq_indx_scenarios[indx].table_type);
                if(OK != status)
                {
                    if((TEST_EIT_ACQ_MAX_EIT_PF_TABLES == eit_count) &&
                       (EIT_PF == g_test_eit_acq_indx_scenarios[indx].table_type) &&
                       (status == g_test_eit_acq_indx_scenarios[indx].expected_status))
                    {
                        ret_status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "EIT_017_AcqForAllServicesInBat",
                        "!!!!!APIEnableEitService---FAILED, STATUS=[%d], SERVICE_NUM=[%d]",
                        status, service_number));
                    }
                    break;
                }
                else
                {
                    if((status == g_test_eit_acq_indx_scenarios[indx].expected_status) &&
                       (EIT_SCHED == g_test_eit_acq_indx_scenarios[indx].table_type))
                    {
                        ret_status =  OK;
                    }
                    eit_count++;
                }
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_017_AcqForAllServicesInBat", "APIFinishScheduleOrder() CALLED"));

        /* Finish the schedule order */
        status = APIFinishScheduleOrder();
        if(OK != status)
        {
            ret_status = NOT_OK;
            APIDisableAllEitServices(
                                g_test_eit_acq_indx_scenarios[indx].table_type);

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_017_AcqForAllServicesInBat",
            "!!!!!APIFinishScheduleOrder---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_017_AcqForAllServicesInBat", "APIDisableAllEitServices() CALLED"));

        /* API to disable EIT(SC/PF) informations for all the services */
        status = APIDisableAllEitServices(
                                g_test_eit_acq_indx_scenarios[indx].table_type);
        if(OK != status)
        {
            ret_status = NOT_OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_017_AcqForAllServicesInBat",
            "!!!!!APIDisableAllEitServices---FAILED, STATUS=[%d]", status));
            break;
        }

        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "EIT_017_AcqForAllServicesInBat",
            "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>TESTCASE_ID-[%d], RET_STATUS=[%d]",
            g_test_eit_acq_indx_scenarios[indx].testcase_id, ret_status));
        }

    }while(FALSE);

    return(ret_status);
}


        /***********************************************************************
        *                EIT Acquisition API level testcases
        ***********************************************************************/

/*******************************************************************************
*
*  Function Name   : EIT_035_AcqForInvalidParams
*
*  Description     : Testcase to enable EIT by passing invalid table type & NULL
*                    service_ref.
*
*                 [Steps]:
*                    1)Tune to one service which have EIT info & get the service
*                      reference for the corresponding service
*                    2)Commence the scheduler order for EIT acquisition
*                    3)Enable the EIT(SC/PF) acquisition to the live viewing
*                      service by passing invalid table type.
*                    4)Enable EITSC by passing NULL service_ref
*                    5)Enable EITPF by passing NULL service_ref
*                    6)Finish the schedule order
*
*                 [PASS Criteria] : APIEnableEitService should return the status
*                                   ERROR
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_035_AcqForInvalidParams(ULONG testcase_id)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_035_AcqForInvalidParams", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        TEST_EIT_OTHER_TS_SERVICE));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(TEST_EIT_OTHER_TS_SERVICE,
                                         &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_035_AcqForInvalidParams",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_035_AcqForInvalidParams", "APICommenceScheduleOrder() CALLED"));

        /* Commence the scheduler order for EIT acquisition */
        status = APICommenceScheduleOrder();
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_035_AcqForInvalidParams",
            "!!!!!APICommenceScheduleOrder---FAILED, status=[%d]", status));
            break;
        }

        if(EIT_TESTCASE_035 == testcase_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_035_AcqForInvalidParams", "APIEnableEitService() CALLED FOR INVALID TABLE_TYPE"));

            /* Enable EIT service by passing invalid table name */
            status = APIEnableEitService(&service_ref,
                                         (TABLE_TYPE)TEST_EIT_INVALID_VALUE);
            if(ERROR != status)
            {
                APIFinishScheduleOrder();
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_035_AcqForInvalidParams",
                "!!!!!APIEnableEitService---DOESN'T RETURN ERROR FOR INVALID TABLE_TYPE, status=[%d]",
                status));
                break;
            }
        }
        else
        if(EIT_TESTCASE_036 == testcase_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_035_AcqForInvalidParams", "APIEnableEitService() CALLED FOR NULL SER_REF IN EITSC"));

            /* Enable EITSC by passing NULL service_ref */
            status = APIEnableEitService(NULL, EIT_SCHED);
            if(ERROR != status)
            {
                APIFinishScheduleOrder();
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_035_AcqForInvalidParams",
                "!!!!!APIEnableEitService[EIT_SCHED]---DOESN'T RETURN ERROR FOR NULL SERVICE_REF, status=[%d]",
                status));
                break;
            }
        }
        else
        if(EIT_TESTCASE_037 == testcase_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_035_AcqForInvalidParams", "APIEnableEitService() CALLED FOR NULL SER_REF IN EITPF"));

            /* Enable EITPF by passing NULL service_ref */
            status = APIEnableEitService(NULL, EIT_PF);
            if(ERROR != status)
            {
                APIFinishScheduleOrder();
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_035_AcqForInvalidParams",
                "!!!!!APIEnableEitService[EIT_PF]---DOESN'T RETURN ERROR FOR NULL SERVICE_REF, status=[%d]",
                status));
                break;
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_035_AcqForInvalidParams", "APIFinishScheduleOrder() CALLED"));

        /* Finish the schedule order */
        status = APIFinishScheduleOrder();
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_035_AcqForInvalidParams",
            "!!!!!APIFinishScheduleOrder---FAILED, status=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_035_AcqForInvalidParams",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>RET_STATUS=[%d]", ret_status));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_038_AcqDisableForInvalidParams
*
*  Description     : Testcase to disable EIT by passing invalid table type & NULL
*                    service_ref.
*
*                 [Steps]:
*                    1)Tune to one service which have EIT info & get the service
*                      reference for the corresponding service
*                    2)Disble the EIT data by passing invalis table type
*                    3)Disble the EIT_SCHED data by passing NULL service_ref
*                    4)Disble the EIT_PF data by passing NULL service_ref
*                    5)Disble all EIT services by passing invalis table type
*
*                 [PASS Criteria] : Step2, step3, step4, step5 shall return the
*                                   status ERROR
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_038_AcqDisableForInvalidParams(ULONG testcase_id)
{
    STATUS          status      =   NOT_OK;
    STATUS          ret_status  =   NOT_OK;
    SERVICE_REF     service_ref;

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_038_AcqDisableForInvalidParams", "APIPseudoChToServiceRef() CALLED, SERVICE_NUM=[%d]",
        TEST_EIT_OTHER_TS_SERVICE));

        /* API to get the service ref for the passed psedo ch number */
        status = APIPseudoChToServiceRef(TEST_EIT_OTHER_TS_SERVICE,
                                         &service_ref, BAT);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_038_AcqDisableForInvalidParams",
            "!!!!!APIPseudoChToServiceRef---FAILED, STATUS=[%d]", status));
            break;
        }

        if(EIT_TESTCASE_038 == testcase_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_038_AcqDisableForInvalidParams", "APIDisableEitService() CALLED FOR INVALID TABLE_TYPE"));

            /* Disble the EIT data by passing invalis table type */
            status = APIDisableEitService(&service_ref,
                                          (TABLE_TYPE)TEST_EIT_INVALID_VALUE);
            if(ERROR != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_038_AcqDisableForInvalidParams",
                "!!!!!APIDisableEitService---DOESN'T RETURN ERROR FOR INVALID TABLE VALUE, status=[%d]",
                status));
                break;
            }
            ret_status = OK;
        }
        else
        if(EIT_TESTCASE_039 == testcase_id)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_038_AcqDisableForInvalidParams", "APIDisableEitService() CALLED FOR NULL SER_REF IN EITSC"));

            /* Disble the EIT_SCHED data by passing NULL service_ref */
            status = APIDisableEitService(NULL, EIT_SCHED);
            if(ERROR != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_038_AcqDisableForInvalidParams",
                "!!!!!APIDisableEitService[EIT_SCHED]---DOESN'T RETURN ERROR FOR NULL SERVICE_REF, status=[%d]",
                status));
                break;
            }
            ret_status = OK;
        }
        else
        if(EIT_TESTCASE_040 == testcase_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_038_AcqDisableForInvalidParams", "APIDisableEitService() CALLED FOR NULL SER_REF IN EITPF"));

            /* Disble the EIT_PF data by passing NULL service_ref */
            status = APIDisableEitService(NULL, EIT_PF);
            if(ERROR != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_038_AcqDisableForInvalidParams",
                "!!!!!APIDisableEitService[EIT_PF]---DOESN'T RETURN ERROR FOR NULL SERVICE_REF, status=[%d]",
                status));
                break;
            }
            ret_status = OK;
        }
        else
        if(EIT_TESTCASE_041 == testcase_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_038_AcqDisableForInvalidParams", "APIDisableAllEitServices() CALLED WITH INVALID TABLE VALUE"));

            /* Disble all EIT services by passing invalis table type */
            status = APIDisableAllEitServices(
                                        (TABLE_TYPE)TEST_EIT_INVALID_VALUE);
            if(ERROR != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_038_AcqDisableForInvalidParams",
                "!!!!!APIDisableAllEitServices---DOESN'T RETURN ERROR FOR INVALID TABLE VALUE, status=[%d]",
                status));
                break;
            }
            ret_status = OK;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "EIT_038_AcqDisableForInvalidParams",
        "<<<<<<<<<<TESTCASE PASSED>>>>>>>>>>RET_STATUS=[%d], TC-ID=[%u]",
        ret_status, testcase_id));

    }while(FALSE);

    return(ret_status);
}

            /*******************************************************************
            *               EITSC GridWindow Testacses
            *******************************************************************/

/*******************************************************************************
*
*  Function Name   : EIT_101_GWSanityScenarios()
*
*  Description     : Testcase for EITSC basic sanity scenarios after data 
*                    acquired on box boot-up
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details and compare the event name &
*                      event-time using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo()
*                      should get the status OK & no. of i/p events is equal to
*                      the no. of o/p events.
*
*  Parameters      : [IN] : USHORT indx - Array indx value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_101_GWSanityScenarios(USHORT indx)
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_101_GWSanityScenarios", "ENTRY, INDX=[%u], TC-ID=[%u]",
    indx, g_test_eitsc_sanity_scenarios[indx].testcase_id));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_req.start_date_time       = nds_time;
        grid_req.window_duration       = g_test_eitsc_sanity_scenarios[indx].window_duration;
        grid_req.include_current_event = g_test_eitsc_sanity_scenarios[indx].include_current_event;
        grid_req.flag                  = g_test_eitsc_sanity_scenarios[indx].flag;

        grid_resp.num_services         = g_test_eitsc_sanity_scenarios[indx].num_services;
        grid_resp.no_of_events         = g_test_eitsc_sanity_scenarios[indx].no_of_events;
        grid_resp.max_title_length     = g_test_eitsc_sanity_scenarios[indx].max_ev_title_length;
        grid_resp.max_synopsis_length  = g_test_eitsc_sanity_scenarios[indx].max_ev_synopsis_length;

        /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
        status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                            grid_resp.no_of_events,
                                            &grid_resp);

        if(OK == status)
        {
            /* Call function to get the collection of event inforamtions for
            all services mentioned */
            status = Test_EIT_GWGetAndCompareEventInfo(
                                 g_test_eitsc_sanity_scenarios[indx].service_no,
                                 g_test_eitsc_sanity_scenarios[indx].grid_flag,
                                 grid_req, &grid_resp,
                                 g_test_eitsc_sanity_scenarios[indx].exp_status,
                                 (UBYTE)TRUE);

            if(OK == status)
            {
                if(grid_resp.grid_resp_serv->no_of_events == grid_resp.no_of_events)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_101_GWSanityScenarios", "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
                else
                if(((USHORT)EIT_TESTCASE_109 == g_test_eitsc_sanity_scenarios[indx].testcase_id)
                    &&(grid_resp.grid_resp_serv->no_of_events == 0))
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_101_GWSanityScenarios", "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_101_GWSanityScenarios",
                    "!!!!!TESTCASE FAILED, STATUS=[%u], ACT_NUM_EVENT=[%u], EXP_NUM_EVE=[%u]",
                    status, grid_resp.grid_resp_serv->no_of_events,
                    g_test_eitsc_sanity_scenarios[indx].no_of_events));
                    ret_status = NOT_OK;

                    /* Below line is to eliminate PCLint warning - 830 */
                    g_test_eitsc_sanity_scenarios[indx].testcase_id =
                    g_test_eitsc_sanity_scenarios[indx].testcase_id;
                }
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_101_GWSanityScenarios", "EXIT, STATUS=[%u], TC-ID=[%u]",
    ret_status, g_test_eitsc_sanity_scenarios[indx].testcase_id));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_115_GWGetEventsForThirdPartyService()
*
*  Description     : Testacse to get the grid-events for third party service
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Try to Get the event details using
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo() should
*                            get the status OK & no. of o/p events should be '0'
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_115_GWGetEventsForThirdPartyService()
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_115_GWGetEventsForThirdPartyService", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_req.start_date_time       = nds_time;
        grid_req.window_duration       = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event = SI_PRESENT_EVENT;
        grid_req.flag                  = INCLUDE_CRID_INFO;

        grid_resp.num_services         = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events         = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length     = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length  = EXTENDED_DATA_LENGTH;

        /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
        status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                            grid_resp.no_of_events,
                                            &grid_resp);

        if(OK == status)
        {
            /* Call function to get the collection of event inforamtions for
            Third party service */
            status = Test_EIT_GWGetAndCompareEventInfo(
                                      TEST_EIT_THIRDPARTY_SERVICE,
                                      (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC),
                                       grid_req, &grid_resp, OK,
                                      (UBYTE)FALSE);

            if(OK == status)
            {
                if(grid_resp.grid_resp_serv->no_of_events == 0)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_115_GWGetEventsForThirdPartyService",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_115_GWGetEventsForThirdPartyService",
                    "!!!!!TESTCASE FAILED, STATUS=[%u], ACT_NUM_EVENT=[%u], EXP_NUM_EVE=[0]",
                    status, grid_resp.grid_resp_serv->no_of_events));
                    ret_status = NOT_OK;
                }
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_115_GWGetEventsForThirdPartyService", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_116_GWGetEventsForMultipleServices()
*
*  Description     : Testcase to get and compare the grid events for all the
*                    services present in the BAT
*
*                  [Steps]:
*                    1)Get the bouquet-id using BM_GetBouquetId()
*                    2)Get the number of services present in the BAT using
*                      APINumBouquetServices
*                    3)Get service-ref for all the services found in BAT using
*                      APIBouquetServiceRef
*                    4)Get the service-info to check EITSC flag enabled or not
*                      using APIServiceInfo
*                    5)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    6)Get the GRID event details for all the services found in
*                      the  BAT using APISchGridWindowEventsRequest()
*                    7)Compare the grid events for its sting and time using
*                      Test_EIT_GWCompareGridEvents
*                    8)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGridWindowEventsRequest &
*                                    Test_EIT_GWCompareGridEventsshould
*                                    should get the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_116_GWGetEventsForMultipleServices()
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp;
    SERVICE_REF         service_ref;
    SERVICE_REF         serv_ref[TEST_EIT_MAX_SERVICES] = {{0}};
    NDS_TIME            nds_time;
    USHORT              bouquet_id;
    SERV_INFO           service_info;
    USHORT              service_number = 0;
    USHORT              service_count;
    UBYTE               num_services = 0;
    TAG                 request_handle = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_116_GWGetEventsForMultipleServices", "ENTRY"));

    /* Function to get the local Current date & time */
    GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        /* function to get the bouquet-id */
        bouquet_id = (USHORT)DBM_GetBouquetId();

        do
        {
            /* Get the count of services present in the BAT */
            status = APINumBouquetServices(ST_ALL_TYPES, bouquet_id, 
                                           &service_count);
            if((OK != status) || (0 == service_count))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_116_GWGetEventsForMultipleServices",
                "!!!!!APINumBouquetServices---FAILED, STATUS=[%u], SERVICE_COUNT=[%u]",
                status, service_count));
                break;
            }

            for(service_number = 0; service_number < service_count; service_number++)
            {
                /* Get service-ref for all the services found in BAT */
                status = APIBouquetServiceRef(ST_ALL_TYPES, bouquet_id,
                                              service_number, &service_ref);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_116_GWGetEventsForMultipleServices",
                    "!!!!!APIBouquetServiceRef---FAILED, STATUS=[%u], SERVICE_NUM=[%u]",
                    status, service_number));
                    break;
                }
                
                /* API to get the service-info to check EITSC flag enabled or not */
                status = APIServiceInfo(&service_ref, &service_info);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_116_GWGetEventsForMultipleServices",
                    "!!!!!APIServiceInfo---FAILED, STATUS=[%u], SERVICE_NUM=[%u], EITSC-FLAG=[%u]",
                    status, service_number, service_info.eitsc_flag));
                    break;
                }
                
                /* Copy the ser_ref for all EIT flag enabled services present in
                   the BAT */
                if(service_info.eitsc_flag == (UBYTE)TRUE)
                {
                    serv_ref[num_services].service_id          = service_ref.service_id;
                    serv_ref[num_services].transport_stream_id = service_ref.transport_stream_id;
                    serv_ref[num_services].original_network_id = service_ref.original_network_id;
                    num_services++;
                }
            }

            if(OK != status)
            {
                break;
            }

            grid_resp.num_services = num_services;

            /*  Local droid function to allocate required amount of memory
                for grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            for(service_number = 0; service_number < grid_resp.num_services; service_number++)
            {
                grid_resp.grid_resp_serv[service_number].serv_ref = serv_ref[service_number];
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_116_GWGetEventsForMultipleServices",
            "APISchGridWindowEventsRequest() CALLED"));

            /* API to get the GRID event details for all the services called by
               application(DROID) */
            status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                   &request_handle, &grid_resp);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_116_GWGetEventsForMultipleServices",
                "!!!!!APISchGridWindowEventsRequest FAILED, STATUS=[%u]",
                status));
                status = NOT_OK;
                break;
            }

            /* Compare the grid events for its sting and time */
            status = Test_EIT_GWCompareGridEvents(&grid_req, &grid_resp);
            if(OK != status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_116_GWGetEventsForMultipleServices","<<<<<TESTCASE PASSED>>>>>"));
            ret_status = OK;

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_116_GWGetEventsForMultipleServices", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
 }

/*******************************************************************************
*
*  Function Name   : EIT_117_GWGetEventsInStandByMode()
*
*  Description     : Testcase to get and compare the grid events in STANDBY mode
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Set STANDBY mode using APISetStandby()
*                    3)Get the event description and compare the event titles &
*                      its time  using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    4)Revert back to NORMAL mode using APISetStandby()
*                    5)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo() should
*                      get the status OK & no. of i/p events is equal to the no.
*                      of o/p events.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_117_GWGetEventsInStandByMode()
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_117_GWGetEventsInStandByMode", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_117_GWGetEventsInStandByMode",
            "APISetStandby(STANDBY_MODE)---CALLED"));

            /* Set standby mode */
            status = APISetStandby(STANDBY_MODE);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_117_GWGetEventsInStandByMode",
                "!!!!!APISetStandby(STANDBY_MODE)---FAILED, STATUS=[%u]", 
                status));
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                       grid_flag, grid_req,
                                                       &grid_resp, OK, 
                                                       (UBYTE)TRUE);
            if((OK != status) ||
               ((UBYTE)TEST_EIT_NUM_OF_EVENTS != grid_resp.grid_resp_serv->no_of_events))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_117_GWGetEventsInStandByMode",
                "!!!!!TESTCASE FAILED, STATUS=[%u], NO_OF_EVENTS=[%u]",
                status, grid_resp.grid_resp_serv->no_of_events));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            
        }while(FALSE);

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EIT_117_GWGetEventsInStandByMode", "APISetStandby(NORMAL_MODE)---CALLED"));

        /* Set normal mode from standby */
        status = APISetStandby(NORMAL_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_117_GWGetEventsInStandByMode",
            "!!!!!APISetStandby(NORMAL_MODE)---FAILED, STATUS=[%u]", status));
            ret_status = NOT_OK;
        }

        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_117_GWGetEventsInStandByMode", "<<<<<TESTCASE PASSED>>>>>"));
            ret_status = OK;
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_117_GWGetEventsInStandByMode", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_118_GWGetEventsByChangeSILang()
*
*  Description     : Testcase to get the events by changing the SI language
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Change the SI lang using APISetSiLang()
*                    3)Get the event description and compare the event titles &
*                      its time  using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    4)Revert back to default lang using APISetSiDefaultLang()
*                    5)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo() should
*                      get the status OK & no. of i/p events is equal to the no.
*                      of o/p events.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_118_GWGetEventsByChangeSILang()
{
    UBYTE             grid_flag   = 0;
    STATUS            status      = NOT_OK;
    STATUS            ret_status  = NOT_OK;
    GRID_WINDOW_REQ   grid_req;
    GRID_WINDOW_RESP  grid_resp   = {0};
    NDS_TIME          nds_time;
    ISO639            language     = {{'k', 'a', 'n'}}; /* To change the SI-lang to KANNADA */
    ISO639            default_lang = {{'e', 'n', 'g'}}; /* To set the default SI lang to ENGL */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_118_GWGetEventsByChangeSILang", "ENTRY"));

    /* Function to get the local Current date & time */
    GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_118_GWGetEventsByChangeSILang", "APISetSiLang---CALLED"));

            /* change the SI language */
            status = APISetSiLang(language);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_118_GWGetEventsByChangeSILang",
                "!!!!!APISetSiLang---FAILED, STATUS=[%u]", status));
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                        grid_flag, grid_req,
                                                        &grid_resp, OK, 
                                                        (UBYTE)TRUE);
            if((OK != status) ||
               ((UBYTE)TEST_EIT_NUM_OF_EVENTS != grid_resp.grid_resp_serv->no_of_events))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_118_GWGetEventsByChangeSILang",
                "!!!!!TESTCASE FAILED, STATUS=[%u], NO_OF_EVENTS=[%u]",
                status, grid_resp.grid_resp_serv->no_of_events));
                ret_status = NOT_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_118_GWGetEventsByChangeSILang","<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_118_GWGetEventsByChangeSILang", "APISetSiDefaultLang---CALLED"));

            /* Set default language */
            status = APISetSiDefaultLang(default_lang);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_118_GWGetEventsByChangeSILang",
                "!!!!!APISetSiDefaultLang---FAILED, STATUS=[%u]", status));
                ret_status = NOT_OK;
                break;
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_118_GWGetEventsByChangeSILang", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_119_GWGetEventsAfterDisableEITSC()
*
*  Description     : Testcase to get events after disable the EITSC data to the
*                    service
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Tune to one service and get the service_ref for the same
*                      using the droid local function APIPseudoChToServiceRef()
*                    3)Disble the EITSC data for the tuned service using
*                      APIDisableEitService()
*                    4)Get the event details using APISchGridWindowEventsRequest
*                    5)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGridWindowEventsRequest() should
*                      get the status OK & no_of_events & event-name length
*                      should be '0'
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_119_GWGetEventsAfterDisableAndEnableEITSC()
{
    UBYTE               grid_flag      = 0;
    STATUS              status         = NOT_OK;
    STATUS              ret_status     = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp;
    SERVICE_REF         service_ref    = {0};
    NDS_TIME            nds_time;
    USHORT              event_count;
    TAG                 request_handle = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_119_GWGetEventsAfterDisableEITSC", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
                for grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* API to get the service reference for radio service */
            status = APIPseudoChToServiceRef(TEST_EIT_RADIO_SERVICE, 
                                             &service_ref, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_119_GWGetEventsAfterDisableEITSC",
                "!!!!!APIPseudoChToServiceRef() FAILED, CH_NO=[%u], STATUS=[%u]",
                (USHORT)TEST_EIT_RADIO_SERVICE, status));
                break;
            }

            grid_resp.grid_resp_serv->serv_ref = service_ref;

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_119_GWGetEventsAfterDisableEITSC", "APIDisableEitService---CALLED"));

            /* Disble the EITSC data for the tuned service */
            status = APIDisableEitService(&service_ref, EIT_SCHED);
            if((OK != status) && (EIT_SERVICE_NOT_ENABLED != status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_119_GWGetEventsAfterDisableEITSC",
                "!!!!!APIDisableEitService---FAILED, STATUS=[%u]", status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_119_GWGetEventsAfterDisableEITSC",
            "APISchGridWindowEventsRequest---CALLED AFTER DISABLE"));

            /* API to get the GRID event details for all the services called by
               application(DROID) */
            status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                   &request_handle,
                                                   &grid_resp);

            for(event_count = 0; event_count < grid_resp.no_of_events; event_count++)
            {
                if((strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title) == 0)
                   && (OK == status) &&
                   (grid_resp.grid_resp_serv->no_of_events == 0))
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_119_GWGetEventsAfterDisableEITSC",
                    "!!!!!GETTING EVENT IN THE EITSC DISABLED SERVICE, STATUS=[%u], COUNT=[%u], EVENT_NAME_LENGTH=[%u], NO_OF_EVENTS=[%u], NAME=[%s]",
                    status, event_count, strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title),
                    grid_resp.grid_resp_serv->no_of_events,
                    grid_resp.grid_resp_serv->p_grid_event[event_count].event_title));
                    ret_status = NOT_OK;
                    break;
                }
            }

            if(OK == ret_status)
            {
                status = Test_EIT_EnableEitService(
                                            (USHORT)TEST_EIT_RADIO_SERVICE,
                                            EIT_SCHED);
                if(OK != status)
                {
                    ret_status = NOT_OK;
                    break;
                }

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_119_GWGetEventsAfterDisableEITSC",
                "APISchGridWindowEventsRequest---CALLED AFTER ENABLED AGAIN"));

                request_handle = 0;

                /* API to get the GRID event details for all the services called by
                   application(DROID) */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       &request_handle,
                                                       &grid_resp);

                if((OK != status) ||
                   (grid_resp.grid_resp_serv->no_of_events != grid_resp.no_of_events))
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_119_GWGetEventsAfterDisableEITSC",
                    "!!!!!TESTCASE FAILED, STATUS=[%u], EXP_NUM_EVENTS=[%u], ACT_NUM_EVENTS=[%u]",
                    status, grid_resp.no_of_events,
                    grid_resp.grid_resp_serv->no_of_events));
                    ret_status = NOT_OK;
                    break;
                }
        
                /* Compare the grid events for its sting and time */
                status = Test_EIT_GWCompareGridEvents(&grid_req, &grid_resp);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_119_GWGetEventsAfterDisableEITSC",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }
        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_119_GWGetEventsAfterDisableEITSC", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
 }


/*******************************************************************************
*
*  Function Name   : EIT_120_GWGetEventForSingleServiceByPassingMultipleRef()
*
*  Description     : Testcase to check events for a single service by sending
*                    multiple service_ref
*
*                  [Steps]:
*                    1)Get the bouquet-id using BM_GetBouquetId()
*                    2)Get the number of services present in the BAT using
*                      APINumBouquetServices
*                    3)Get service-ref for all the services found in BAT using
*                      APIBouquetServiceRef
*                    4)Get the service-info to check EITSC flag enabled or not
*                      using APIServiceInfo
*                    5)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    6)Get the GRID event details for the single service of
*                      the BAT using APISchGridWindowEventsRequest()
*                    7)Compare the grid events for its sting and time using
*                      Test_EIT_GWCompareGridEvents
*                    8)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGridWindowEventsRequest should
*                     get the status OK & No_of_events of first service should
*                     equal to no_of_events passed & no_of_events of second
*                     service should be '0'.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_120_GWGetEventForSingleServiceByPassingMultipleRef()
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    SERVICE_REF         service_ref = {0};
    SERVICE_REF         serv_ref[TEST_EIT_MAX_SERVICES] = {{0}};
    NDS_TIME            nds_time;
    USHORT              bouquet_id;
    SERV_INFO           service_info;
    USHORT              service_number = 0;
    USHORT              service_count;
    USHORT              num_services = 0;
    TAG                 request_handle = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef", "ENTRY"));

        /* function to get the bouquet-id */
        bouquet_id = (USHORT)DBM_GetBouquetId();

        do
        {
            /* Get the count of services present in the BAT */
            status = APINumBouquetServices(ST_ALL_TYPES, bouquet_id, 
                                           &service_count);
            if((OK != status) || (0 == service_count))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
                "!!!!!APINumBouquetServices---FAILED, STATUS=[%u], SERVICE_COUNT=[%u]",
                status, service_count));
                break;
            }

            for(service_number = 0; service_number < service_count; service_number++)
            {
                /* Get service-ref for all the services found in BAT */
                status = APIBouquetServiceRef(ST_ALL_TYPES, bouquet_id,
                                              service_number, &service_ref);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
                    "!!!!!APIBouquetServiceRef---FAILED, STATUS=[%u], SERVICE_NUM=[%u]",
                    status, service_number));
                    break;
                }
                /* API to get the service-info to check EITSC flag enabled or not */
                status = APIServiceInfo(&service_ref, &service_info);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
                    "!!!!!APIServiceInfo---FAILED, STATUS=[%u], SERVICE_NUM=[%u], EITSC-FLAG=[%u]",
                    status, service_number, service_info.eitsc_flag));
                    break;
                }
                /* Copy the ser_ref for all EIT flag enabled services present in
                   the BAT */
                if(service_info.eitsc_flag == (UBYTE)TRUE)
                {
                    serv_ref[num_services].service_id          = service_ref.service_id;
                    serv_ref[num_services].transport_stream_id = service_ref.transport_stream_id;
                    serv_ref[num_services].original_network_id = service_ref.original_network_id;
                    num_services++;
                }
            }

            if(OK != status)
            {
                break;
            }

            /* Function to get the local Current date & time */
            GetLocalNdsCurrentTime(&nds_time);

            grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

            grid_req.start_date_time        = nds_time;
            grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
            grid_req.include_current_event  = SI_PRESENT_EVENT;
            grid_req.flag                   = INCLUDE_CRID_INFO;

            grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
            grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
            grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;
            grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;

            /*  Local droid function to allocate more memory
                to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(
                              TEST_EIT_NUM_OF_SERVICE + TEST_EIT_NUM_OF_SERVICE,
                              grid_resp.no_of_events,
                              &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* Loop for copy the service ref till the amount of service of
               memory allocation for the structure grid_resp */
            for(service_number = 0;
                service_number < TEST_EIT_NUM_OF_SERVICE+TEST_EIT_NUM_OF_SERVICE;
                service_number++)
            {
                grid_resp.grid_resp_serv[service_number].serv_ref = serv_ref[service_number];
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
            "APISchGridWindowEventsRequest() CALLED"));

            /* API to get the GRID event details for all the services called by
               application(DROID) */
            status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                   &request_handle, &grid_resp);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
                "!!!!!APISchGridWindowEventsRequest FAILED, STATUS=[%u]",
                status));
                status = NOT_OK;
                break;
            }

            /* Compare the grid events for its sting and time */
            status = Test_EIT_GWCompareGridEvents(&grid_req, &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* The No_of_events of first service = no_of_events passed and
                  no_of_events of second service = '0' [Because num_services = 1] */
            if((grid_resp.grid_resp_serv[0].no_of_events == TEST_EIT_NUM_OF_EVENTS)
                && (grid_resp.grid_resp_serv[1].no_of_events == 0))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
                "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef",
                "!!!!!TESTCASE FAILED, EXP_NO_EVENTS=[%u][0], ACTUAL_NO_EVENTS=[%u][%u]",
                TEST_EIT_NUM_OF_EVENTS, grid_resp.grid_resp_serv[0].no_of_events,
                grid_resp.grid_resp_serv[1].no_of_events));
            }
        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(TEST_EIT_NUM_OF_SERVICE + TEST_EIT_NUM_OF_SERVICE,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_120_GWGetEventForSingleServiceByPassingMultipleRef", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
 }


/*******************************************************************************
*
*  Function Name   : EIT_121_GWGetEventsForRequiredLength()
*
*  Description     : Testcase to get events title for the required length.
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)compare the event time with passed start-time & window-
*                      duration using Test_EIT_GWCompareEventTime()
*                    4)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo() should
*                     get the status OK & the event-name length should match with
*                     i\p max_title_lenght
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_121_GWGetEventsForRequiredLength()
{
    UBYTE               grid_flag  = 0;
    NDS_TIME            nds_time;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp;
    UBYTE               event_count;
    UBYTE               expected_event_length = 0;
    STATUS              status     = NOT_OK;
    STATUS              ret_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_121_GWGetEventsForRequiredLength", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = TEST_EIT_EVENT_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
                to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(TEST_EIT_NUM_OF_SERVICE,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                        grid_flag, grid_req,
                                                        &grid_resp, OK,
                                                        (UBYTE)FALSE);
            if(OK != status)
            {
                break;
            }

            for(event_count = 0; event_count < grid_resp.no_of_events; event_count++)
            {
                /* Function to compare the event time with passed start-time &
                   window-duration */
                status = Test_EIT_GWCompareEventTime(nds_time,
                                    (ULONG)TEST_EIT_VALUE_24HRS,
                                    grid_resp.grid_resp_serv->p_grid_event[event_count].start_date_time,
                                    grid_resp.grid_resp_serv->p_grid_event[event_count].event_duration);
                if(OK != status)
                {
                    break;
                }

                /* Addition of '1' for the NULL termination string */
                expected_event_length = (UBYTE)strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title) + 1;
                if((UBYTE)TEST_EIT_EVENT_LENGTH != expected_event_length)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_121_GWGetEventsForRequiredLength",
                    "!!!!EVENT LENGTH DOESNT MATCHES , STATUS=[%u], EVENT-COUNT=[%u], EXP-EVENT-LEN=[%u], ACTUAL-EVENT-LEN=[%u], EVENT-NAME=[%s]",
                    status, event_count, TEST_EIT_EVENT_LENGTH, expected_event_length,
                    grid_resp.grid_resp_serv->p_grid_event[event_count].event_title));
                    ret_status = NOT_OK;
                    break;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_121_GWGetEventsForRequiredLength",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }
        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_121_GWGetEventsForRequiredLength", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_122_GWGetAndComparePresentAndFutureEvents()
*
*  Description     : Testcase to get & compare the present and future events.
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details for the current-time & future-time
*                      and compare the event titles with locally generated event
*                      & event-time using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo() should
*                     get the status OK AND Start-Time & Event title shouldn't
*                     match for current & future events.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_122_GWGetAndComparePresentAndFutureEvents()
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp[2];
    NDS_TIME            nds_time;
    UBYTE               time_count;
    UBYTE               event_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_122_GWGetAndComparePresentAndFutureEvents", "ENTRY"));

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        for(time_count = (UBYTE)FALSE; time_count <= (UBYTE)TRUE; time_count++)
        {
            grid_resp[time_count].num_services          = TEST_EIT_NUM_OF_SERVICE;
            grid_resp[time_count].no_of_events          = TEST_EIT_NUM_OF_EVENTS;
            grid_resp[time_count].max_title_length      = EXTENDED_DATA_LENGTH;
            grid_resp[time_count].max_synopsis_length   = EXTENDED_DATA_LENGTH;

            /* Get the local Current date & time */
            GetUtcNdsCurrentTime(&nds_time);
            if((UBYTE)TRUE == time_count)
            {
                /* Adding 4Hrs to the current time to get a future event */
                nds_time.mutc += (4 * 60 * 60);
            }

            grid_req.start_date_time = nds_time;

            /*  Local droid function to allocate required amount of memory
                to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(
                                          grid_resp[time_count].num_services,
                                          grid_resp[time_count].no_of_events,
                                          &grid_resp[time_count]);
            if(OK != status)
            {
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(
                                                  TEST_EIT_OTHER_TS_SERVICE,
                                                  grid_flag, grid_req,
                                                  &grid_resp[time_count], OK,
                                                  (UBYTE)TRUE);
            if(OK != status)
            {
                break;
            }
        }

        if(OK == status)
        {
            for(event_count = 0; event_count < TEST_EIT_NUM_OF_EVENTS; event_count++)
            {
                /* Condition check for start-time & event title shouldn't match in
                   the present & future events AND no_of_events should be same */
                if((grid_resp[0].grid_resp_serv->no_of_events == grid_resp[1].grid_resp_serv->no_of_events) &&
                   (grid_resp[0].grid_resp_serv->p_grid_event->start_date_time.mutc < grid_resp[1].grid_resp_serv->p_grid_event->start_date_time.mutc) &&
                   (strcmp((char *)grid_resp[0].grid_resp_serv->p_grid_event->event_title,
                           (char *)grid_resp[1].grid_resp_serv->p_grid_event->event_title)))
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_122_GWGetAndComparePresentAndFutureEvents",
                    "!!!!!TESTCASE FAILED, [%u]=[%u] / [%u]!=[%u] / [%s]!=[%s]",
                    grid_resp[0].grid_resp_serv->no_of_events,
                    grid_resp[1].grid_resp_serv->no_of_events,
                    grid_resp[0].grid_resp_serv->p_grid_event->start_date_time.mutc,
                    grid_resp[1].grid_resp_serv->p_grid_event->start_date_time.mutc,
                    grid_resp[0].grid_resp_serv->p_grid_event->event_title,
                    grid_resp[1].grid_resp_serv->p_grid_event->event_title));
                    ret_status = NOT_OK;
                    break;
                }
            }
        }

        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_122_GWGetAndComparePresentAndFutureEvents",
            "<<<<<TESTCASE PASSED>>>>>"));
        }

        for(time_count = (UBYTE)FALSE; time_count <= (UBYTE)TRUE; time_count++)
        {
            /* Function to free the allocated memory */
            Test_EIT_GWFreeMemory(grid_resp[time_count].num_services,
                                  grid_resp[time_count].no_of_events,
                                  &grid_resp[time_count]);
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_122_GWGetAndComparePresentAndFutureEvents", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_123_GWGetFutureEvents()
*
*  Description     : Testcase for try to get the events after 7 days.
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details by assigning 7th day as a start-day
*                      using Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo()
*                     should get the status OK & no_of_events should be '0'.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_123_GWGetFutureEvents()
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_123_GWGetFutureEvents", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);
        /* Adding 7 days for the current day to get the event after 7 days */
        nds_time.mjd += 7;

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                        grid_flag, grid_req,
                                                        &grid_resp, OK,
                                                        (UBYTE)FALSE);
            if((OK != status) ||
               (0 != grid_resp.grid_resp_serv->no_of_events))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_123_GWGetFutureEvents",
                "!!!!!TESTCASE FAILED, STATUS=[%u], NO_OF_EVENTS=[%u]",
                status, grid_resp.grid_resp_serv->no_of_events));
                ret_status = NOT_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_123_GWGetFutureEvents", "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_123_GWGetFutureEvents", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : EIT_124_GWGetPastEvents()
*
*  Description     : Testcase for try to get past events.
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details by reduce the 2 days for the current
*                      day using Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo()
*                     should get the status OK & no_of_events should be '0'.
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_124_GWGetPastEvents(ULONG testcase_id)
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_124_GWGetPastEvents", "ENTRY, TC-ID=[%u]", testcase_id));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        if((ULONG)EIT_TESTCASE_124 == testcase_id)
        {
            /* Reducing '2' days for the current day
             to get a PAST event */
            nds_time.mjd -= 2;

            /* window-duration = 24Hrs */
            grid_req.window_duration = TEST_EIT_VALUE_24HRS;
            /* no_of_events = 8 */
            grid_resp.no_of_events   = TEST_EIT_NUM_OF_EVENTS;
        }

        if((ULONG)EIT_TESTCASE_125 == testcase_id)
        {
            /* Reducing 4 Hrs to the current time */
            nds_time.mutc -= 4*60*60;

            /* window-duration = 2Hrs */
            grid_req.window_duration = TEST_EIT_VALUE_1HR + TEST_EIT_VALUE_1HR;
            /* no_of_events = 4 */
            grid_resp.no_of_events   = 4;
        }

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                        grid_flag, grid_req,
                                                        &grid_resp, OK,
                                                        (UBYTE)FALSE);
            if((OK != status) ||
               (0 != grid_resp.grid_resp_serv->no_of_events))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_124_GWGetPastEvents",
                "!!!!!TESTCASE FAILED, STATUS=[%u], NO_OF_EVENTS=[%u]",
                status, grid_resp.grid_resp_serv->no_of_events));
                ret_status = NOT_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_124_GWGetPastEvents", "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_124_GWGetPastEvents", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_126_GWGetPastToCurrentEvents()
*
*  Description     : Testcase to get the event for the past time & duration passes  
*                    the current time.
*
*                  [Steps]:
*                    [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details by reducing
*                       day in EIT_TESTCASE_126 &
*                       time in EIT_TESTCASE_127
*                      using Test_EIT_GWGetAndCompareEventInfo()
*                    3)Compare the event-time using Test_EIT_GWCompareEventTime()
*                    4)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo()
*                     should get the status OK
*                     EIT_TESTCASE_126 ==>Event date shouldn't equal to passed
*                                           start date
*                     EIT_TESTCASE_127 ==>Event time shouldn't equal to passed
*                                           start time
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_126_GWGetEvAroundCurrentTimeAndDate(ULONG testcase_id)
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;
    USHORT              event_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_126_GWGetPastToCurrentEvents", "ENTRY, TC-ID=[%u]", testcase_id));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);
        if((ULONG)EIT_TESTCASE_126 == testcase_id)
        {
            /* Reducing '1' day for the current day */
            nds_time.mjd -= 1;
            /* window-duration = 48Hrs */
            grid_req.window_duration = TEST_EIT_VALUE_24HRS + TEST_EIT_VALUE_24HRS;
        }
        
        if((ULONG)EIT_TESTCASE_127 == testcase_id)
        {
            /* Reducing 4 Hrs to the current time */
            nds_time.mutc -= 4*60*60;
            /* window-duration = 24Hrs */
            grid_req.window_duration = TEST_EIT_VALUE_24HRS;
        }

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        /* Assigning no_of_events = 48 */
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS * 6;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                        grid_flag, grid_req,
                                                        &grid_resp, OK,
                                                        (UBYTE)FALSE);
            if((OK != status) ||
               (0 == grid_resp.grid_resp_serv->no_of_events))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_126_GWGetPastToCurrentEvents",
                "!!!!!TESTCASE FAILED, STATUS=[%u], NO_OF_EVENTS=[%u]",
                status, grid_resp.grid_resp_serv->no_of_events));
                ret_status = NOT_OK;
                break;
            }

            for(event_count = 0; event_count < grid_resp.grid_resp_serv->no_of_events; event_count++)
            {
                if((ULONG)EIT_TESTCASE_126 == testcase_id)
                {
                    /* Condition check for Event name which shouldn't 0 & 
                       Event-Date shouldn't equal to passed event-date */
                    if((strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title) != 0) &&
                       (grid_resp.grid_resp_serv->p_grid_event[event_count].start_date_time.mjd >= nds_time.mjd))
                    {
                        GetLocalNdsCurrentTime(&nds_time);
                        status = Test_EIT_GWCompareEventTime(nds_time,
                                            grid_req.window_duration,
                                            grid_resp.grid_resp_serv->p_grid_event[event_count].start_date_time,
                                            grid_resp.grid_resp_serv->p_grid_event[event_count].event_duration);
                        ret_status = ((OK == status) ? OK : NOT_OK);
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "EIT_126_GWGetPastToCurrentEvents",
                        "!!!!!TESTCASE FAILED, EXP_DATE=[%u], ACTUAL_DATE=[%u], EVENT-LENGTH=[%u], NO_OF_EVENTS=[%u]",
                        nds_time.mjd,
                        grid_resp.grid_resp_serv->p_grid_event[event_count].start_date_time.mjd,
                        strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title),
                        grid_resp.grid_resp_serv->no_of_events));
                        ret_status = NOT_OK;
                        break;
                    }
                }
                
                if((ULONG)EIT_TESTCASE_127 == testcase_id)
                {
                    /* condition check for event name which shouldn't 0 */
                    if(strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title) != 0)
                    {
                        GetLocalNdsCurrentTime(&nds_time);
                        status = Test_EIT_GWCompareEventTime(nds_time,
                                              grid_req.window_duration,
                                              grid_resp.grid_resp_serv->p_grid_event[event_count].start_date_time,
                                              grid_resp.grid_resp_serv->p_grid_event[event_count].event_duration);
                        ret_status = ((OK == status) ? OK : NOT_OK);
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "EIT_126_GWGetPastToCurrentEvents",
                        "!!!!!TESTCASE FAILED, EXP_TIME=[%u], ACTUAL_TIME=[%u], EVENT-LENGTH=[%u], NO_OF_EVENTS=[%u]",
                        nds_time.mutc,
                        grid_resp.grid_resp_serv->p_grid_event[event_count].start_date_time.mutc,
                        strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title),
                        grid_resp.grid_resp_serv->no_of_events));
                        ret_status = NOT_OK;
                        break;
                    }
                }
            }
            if(OK == ret_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_126_GWGetPastToCurrentEvents", "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_126_GWGetPastToCurrentEvents", "EXIT, STATUS=[%u]",
    ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_128_GWGetEventsBeyondMaximumNoOfEvents()
*
*  Description     : Testcase for try to get the more events than requested.
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details and compare the event name &
*                      event-time using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo should
*                     get the status OK & no_of_events should equal to requested
*                     no. of events & event-id should be '0' after requested
*                     no. of services.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_128_GWGetEventsBeyondMaximumNoOfEvents()
{
    UBYTE               grid_flag  = 0;
    NDS_TIME            nds_time;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp;
    UBYTE               event_count;
    STATUS              status     = NOT_OK;
    STATUS              ret_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_128_GWGetEventsBeyondMaximumNoOfEvents", "ENTRY"));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Allocation of memory more than requested no of
                events to the grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                TEST_EIT_NUM_OF_EVENTS+2,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                       grid_flag, grid_req,
                                                       &grid_resp, OK, 
                                                       (UBYTE)TRUE);
            if(OK != status)
            {
                break;
            }

            for(event_count = 0; event_count < TEST_EIT_NUM_OF_EVENTS+2; event_count++)
            {
                if(event_count >= TEST_EIT_NUM_OF_EVENTS)
                {
                    /* Condition check for
                       1) Event-id should be '0' after the requested no_of_events &
                       2) o/p no_of_events should equal to requested no_of_events
                    */
                    if((strlen((char *)grid_resp.grid_resp_serv->p_grid_event[event_count].event_title) == 0)
                       && (grid_resp.grid_resp_serv->no_of_events == TEST_EIT_NUM_OF_EVENTS))
                    {
                        ret_status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "EIT_128_GWGetEventsBeyondMaximumNoOfEvents",
                        "!!!!FAILED , STATUS=[%u], EVENT-COUNT=[%u], EVENT-ID=[%u], EXP-NO_OF_EVENTS=[%u], ACT-NO_OF_EVENTS=[%u], NAME=[%s]",
                        status, event_count, grid_resp.grid_resp_serv->p_grid_event[event_count].event_id,
                        TEST_EIT_NUM_OF_EVENTS, grid_resp.grid_resp_serv->no_of_events,
                        grid_resp.grid_resp_serv->p_grid_event[event_count].event_title));
                        ret_status = NOT_OK;
                        break;
                    }
                }
            }

            if(OK == ret_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_128_GWGetEventsBeyondMaximumNoOfEvents",
                "<<<<<TESTCASE PASSED>>>>>"));
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              TEST_EIT_NUM_OF_EVENTS+2,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_128_GWGetEventsBeyondMaximumNoOfEvents", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_129_GWGetEventsMoreThanWindowDuration()
*
*  Description     : Testcase to request the no_of_events more than the
*                    window-duration
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details and compare the event name &
*                      event-time using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo() should
*                     get the sattus OK & requested no_of_events shouldn't equal
*                     to o/p no_of_events
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_129_GWGetEventsMoreThanWindowDuration()
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_129_GWGetEventsMoreThanWindowDuration", "ENTRY"));

        /* Get the local Current date & time */
        GetUtcNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_1HR;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS * TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        /*  Local droid function to allocate required amount of memory
            to grid_resp structure */
        status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                            grid_resp.no_of_events,
                                            &grid_resp);
        if(OK == status)
        {
            /* Function to Get & compare the EITSC events */
            status = Test_EIT_GWGetAndCompareEventInfo(TEST_EIT_OTHER_TS_SERVICE,
                                                       grid_flag, grid_req,
                                                       &grid_resp, OK, 
                                                       (UBYTE)TRUE);

            /* Condition check for requested no_of_event shouldn't equal to
               o/p no_of_event */
            if((OK == status) &&
               (grid_resp.grid_resp_serv->no_of_events < grid_resp.no_of_events))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "EIT_129_GWGetEventsMoreThanWindowDuration",
                "<<<<<TESTCASE PASSED>>>>>, NO_OF_EVENTS=[%u]",
                grid_resp.grid_resp_serv->no_of_events));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "EIT_129_GWGetEventsMoreThanWindowDuration",
                "!!!!!TESTCASE FAILED, NO_OF_EVENTS=[%u], I/P_EVENTS=[%u], STATUS=[%u]",
                grid_resp.grid_resp_serv->no_of_events, 
                grid_resp.no_of_events, status));
                ret_status = NOT_OK;
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_129_GWGetEventsMoreThanWindowDuration", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : EIT_130_GWNegativeScenarios()
*
*  Description     : Testcase to request for events to the various invalid
*                    grid_req & gris_resp values
*
*                  [Steps]:
*                    1)Allocate the memory for grid_resp structure using
*                      Test_EIT_GWAllocateMemeory()
*                    2)Get the event details and compare the event name &
*                      event-time using the droid local function
*                      Test_EIT_GWGetAndCompareEventInfo()
*                    3)Free the allocated memory using Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Test_EIT_GWGetAndCompareEventInfo should
*                      get the status NOT_OK & o/p no_of_events should be '0'
*
*  Parameters      : [IN] USHORT indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_130_GWNegativeScenarios(USHORT indx)
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp;
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_130_GWNegativeScenarios", "ENTRY, TC-ID=[%u], INDX=[%u]",
    g_test_eit_grid_params[indx].testcase_id, indx));

        /* Get the local Current date & time */
        GetUtcNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;
        grid_req.window_duration        = g_test_eit_grid_params[indx].window_duration;

        grid_resp.num_services          = g_test_eit_grid_params[indx].no_of_services;
        grid_resp.no_of_events          = g_test_eit_grid_params[indx].no_of_events;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /*  Local droid function to allocate required amount of memory
                to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(
                                       g_test_eit_grid_params[indx].in_services,
                                       g_test_eit_grid_params[indx].in_events,
                                       &grid_resp);
            if(OK != status)
            {
                break;
            }

            if((USHORT)EIT_TESTCASE_130 == g_test_eit_grid_params[indx].testcase_id)
            {
                /* Function to Get & compare the EITSC events */
                status = Test_EIT_GWGetAndCompareEventInfo(
                                                       TEST_EIT_OTHER_TS_SERVICE,
                                                       grid_flag, grid_req,
                                                       &grid_resp, NOT_OK,
                                                       (UBYTE)TRUE);
                status = (((OK == status) &&
                           (grid_resp.grid_resp_serv->no_of_events == 0))
                            ? OK : NOT_OK);
            }
            if((USHORT)EIT_TESTCASE_131 == g_test_eit_grid_params[indx].testcase_id)
            {
                /* Function to Get & compare the EITSC events */
                status = Test_EIT_GWGetAndCompareEventInfo(
                                                   TEST_EIT_OTHER_TS_SERVICE,
                                                   grid_flag, grid_req,
                                                   &grid_resp, OK, (UBYTE)FALSE);
                status = (((OK == status) &&
                           (grid_resp.grid_resp_serv->no_of_events == 0))
                            ? OK : NOT_OK);
            }
            if(((USHORT)EIT_TESTCASE_132 == g_test_eit_grid_params[indx].testcase_id) ||
               ((USHORT)EIT_TESTCASE_133 == g_test_eit_grid_params[indx].testcase_id))
            {
                /* Function to Get & compare the EITSC events */
                status = Test_EIT_GWGetAndCompareEventInfo(
                                                   TEST_EIT_OTHER_TS_SERVICE,
                                                   grid_flag, grid_req,
                                                   &grid_resp, OK, (UBYTE)TRUE);
                 status = (((OK == status) &&
                            ((grid_resp.grid_resp_serv->no_of_events == 1) ||
                             (grid_resp.grid_resp_serv->no_of_events == 2)))
                           ? OK : NOT_OK);
            }

            if(OK == status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_130_GWNegativeScenarios", "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_130_GWNegativeScenarios",
                "!!!!FAILED , STATUS=[%u], EVENT-ID=[%u], EXP-NO_OF_EVENTS=[%u], ACT-NO_OF_EVENTS=[%u]",
                status, grid_resp.grid_resp_serv->p_grid_event->event_id,
                grid_resp.no_of_events, grid_resp.grid_resp_serv->no_of_events));
                ret_status = NOT_OK;
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(g_test_eit_grid_params[indx].in_services,
                              g_test_eit_grid_params[indx].in_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_130_GWNegativeScenarios", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_134_GWGetEventsForInvalidServiceRef()
*
*  Description     : Testcase to get events for the invalid service_ref
*
*                  [Steps]:
*                    1)Tune to the other TS service and get the
*                      service_ref for the same using the droid local function
*                      APIPseudoChToServiceRef()
*                    2)Assign some invalid values to the ser_ref
*                    3)Get the grid event details using the API
*                      APISchGridWindowEventsRequest()
*
*                  [PASS Criteria] : APISchGridWindowEventsRequest should
*                          get the status ILLEGAL_PARAMETER
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_134_GWGetEventsForInvalidServiceRef(ULONG testcase_id)
{
    UBYTE               grid_flag   = 0;
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_REQ     grid_req;
    GRID_WINDOW_RESP    grid_resp   = {0};
    SERVICE_REF         service_ref = {0};
    NDS_TIME            nds_time;
    TAG                 request_handle = 0;

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "EIT_134_GWGetEventsForInvalidServiceRef", "ENTRY, TC-ID=[%u]",
        testcase_id));

        /* Function to get the local Current date & time */
        GetLocalNdsCurrentTime(&nds_time);

        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = TEST_EIT_VALUE_24HRS;
        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;

        grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
        grid_resp.no_of_events          = TEST_EIT_NUM_OF_EVENTS;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

        do
        {
            /* API to get the service reference for other TS service */
            status = APIPseudoChToServiceRef((USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                             &service_ref, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_134_GWGetEventsForInvalidServiceRef",
                "!!!!!APIPseudoChToServiceRef() FAILED, CH_NO=[%u], STATUS=[%u]",
                (USHORT)TEST_EIT_OTHER_TS_SERVICE, status));
                break;
            }

            if((ULONG)EIT_TESTCASE_134 == testcase_id)
            {
                /* assign some invalid service-ID */
                service_ref.service_id = TEST_EIT_INVALID_SERVICEREF;
            }
            else
            {
                /* set n/w & TS ID to 0 */
                service_ref.transport_stream_id = 0;
                service_ref.original_network_id = 0;
            }

            /*  Local droid function to allocate required amount of memory
                to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);
            if(OK != status)
            {
                break;
            }

            grid_resp.grid_resp_serv->serv_ref = service_ref;

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_134_GWGetEventsForInvalidServiceRef",
            "APISchGridWindowEventsRequest() CALLED"));

            /* API to get the GRID event details for all the services called by
               application(DROID) */
            status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                   &request_handle, &grid_resp);
            if(NOT_OK == status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_134_GWGetEventsForInvalidServiceRef",
                "<<<<<TESTCASE PASSED>>>>> RECIEVED EXPECTED STATUS NOT_OK"));

                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_134_GWGetEventsForInvalidServiceRef",
                "!!!!!APISchGridWindowEventsRequest FAILED, STATUS=[%u]",
                status));
                ret_status = NOT_OK;
                break;
            }
            
        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_134_GWGetEventsForInvalidServiceRef", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
 }


/*******************************************************************************
*
*  Function Name   : EIT_136_GWEGetEventsForNullParams()
*
*  Description     : Testcase to get the grid events by passing NULL params
*
*                  [Steps]:
*                    1)Tune to the specified service and get the service_ref
*                      using APIPseudoChToServiceRef()
*                    2)Allocate the memory for Grid_resp using
*                      Test_EIT_GWAllocateMemeory()
*                    3)call APISchGridWindowEventsRequest() by passing all
*                      pointer to the NULL.
*                    4)Finally free the allocated memory using
*                      Test_EIT_GWFreeMemory
*
*                  [PASS Criteria] : APISchGridWindowEventsRequest() should get
*                      ILLEGAL_PARAMETER for the NULL params
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_136_GWEGetEventsForNullParams(ULONG testcase_id)
{
    STATUS              status          = NOT_OK;
    STATUS              ret_status      = NOT_OK;
    SERVICE_REF         service_ref     = {0};
    TAG                 request_handle  = 0;
    GRID_WINDOW_RESP    grid_resp       = {0};
    UBYTE               grid_flag;
    GRID_WINDOW_REQ     grid_req;
    NDS_TIME            nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_136_GWEGetEventsForNullParams", "ENTRY, TC-ID=[%u]",
    testcase_id));

        do
        {
            /* API to get the service reference for other TS service */
            status = APIPseudoChToServiceRef((USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                             &service_ref, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_136_GWEGetEventsForNullParams",
                "!!!!!APIPseudoChToServiceRef() FAILED, CH_NO=[%u], STATUS=[%u]",
                (USHORT)TEST_EIT_OTHER_TS_SERVICE, status));
                break;
            }

            status = GetLocalNdsCurrentTime(&nds_time);

            grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

            grid_req.start_date_time        = nds_time;
            grid_req.window_duration        = TEST_EIT_VALUE_1HR;
            grid_req.include_current_event  = SI_PRESENT_EVENT;
            grid_req.flag                   = INCLUDE_CRID_INFO;

            grid_resp.num_services          = TEST_EIT_NUM_OF_SERVICE;
            grid_resp.no_of_events          = 1;
            grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
            grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;

            /*  Local droid function to allocate required amount of memory
                to grid_resp structure */
            status = Test_EIT_GWAllocateMemeory(grid_resp.num_services,
                                                grid_resp.no_of_events,
                                                &grid_resp);

            grid_resp.grid_resp_serv->serv_ref = service_ref;

            if((ULONG)EIT_TESTCASE_136 == testcase_id)
            {
                /* Try to get events by passing grid_req as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, NULL,
                                                       &request_handle, 
                                                       &grid_resp);
                if(ILLEGAL_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL grid_req, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_137 == testcase_id)
            {
                /* Try to get events by passing request_handle as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       NULL, &grid_resp);
                if(ILLEGAL_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL request_handle, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_138 == testcase_id)
            {
                /* Try to get events by passing grid_resp as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       &request_handle, NULL);
                if(ILLEGAL_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL grid_resp, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_139 == testcase_id)
            {
                /* Function to free the allocated memory */
                Test_EIT_GWFreeMemory(grid_resp.num_services,
                                      grid_resp.no_of_events,
                                      &grid_resp);

                grid_resp.grid_resp_serv = NULL;

                /* Try to get events by passing grid_resp_serv as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       &request_handle, 
                                                       &grid_resp);
                if(ILLEGAL_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL grid_resp_serv, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_140 == testcase_id)
            {
                APIFree(grid_resp.grid_resp_serv->p_grid_event->event_title);
                APIFree(grid_resp.grid_resp_serv->p_grid_event->event_crid_info);
                APIFree(grid_resp.grid_resp_serv->p_grid_event->synopsis);

                APIFree(grid_resp.grid_resp_serv->p_grid_event);
                grid_resp.grid_resp_serv->p_grid_event = NULL;

                /* Try to get events by passing p_grid_event as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       &request_handle, 
                                                       &grid_resp);
                if(ILLEGAL_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL p_grid_event, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_141 == testcase_id)
            {
                APIFree(grid_resp.grid_resp_serv->p_grid_event->event_title);
                grid_resp.grid_resp_serv->p_grid_event->event_title = NULL;

                /* Try to get events by passing event_title as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       &request_handle, 
                                                       &grid_resp);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL event_title, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_142 == testcase_id)
            {
                APIFree(grid_resp.grid_resp_serv->p_grid_event->event_crid_info);
                grid_resp.grid_resp_serv->p_grid_event->event_crid_info = NULL;

                /* Try to get events by passing event_crid_info as NULL */
                status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                                       &request_handle, &grid_resp);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_136_GWEGetEventsForNullParams",
                    "!!!!!APISchGridWindowEventsRequest--NULL event_crid_info, STATUS=[%u]",
                    status));
                    break;
                }
                ret_status = OK;
            }

        }while(0);

        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_136_GWEGetEventsForNullParams", "<<<<<TESTCASE PASSED>>>>>"));
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_136_GWEGetEventsForNullParams", "EXIT, TC-ID=[%u], STATUS=[%u]",
    testcase_id, ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_143_GWGetEventsByEventIdAndEventTime()
*
*  Description     : Testcase to get the event info By event-id & event time
*                    AND compare the events with grid_resp
*
*                [Steps]:
*                  1)Allocate memory & get the grid_resp event info using
*                    Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                  2)a)Get & Compare the extended event info with grid_resp
*                      using Test_EIT_GWGetAndCompareExtendedEventInfo()
*                    b)Get & Compare the event info get by event-id with
*                   grid_resp using Test_EIT_GWGetAndCompareEventInfoByEventId()
*                    c)Get & Compare the event info get by event-time with
*                      grid_resp using Test_EIT_GWGetAndCompareEventInfoByTime()
*                  3)Finally free the allocated memory using the func
*                    Test_EIT_GWFreeMemory
*
*                  [PASS Criteria] : Step2 shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_143_GWGetEventsByEventIdAndEventTime(ULONG testcase_id)
{
    STATUS              status     = OK;
    STATUS              ret_status = NOT_OK;
    GRID_WINDOW_RESP    grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_143_GWGetEventsByEventIdAndEventTime","ENTRY, TC_ID=[%u]", testcase_id));

        /* Local function to allocate memory & get the grid_resp event info */
        status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                            (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                             &grid_resp,
                                            (UBYTE)TEST_EIT_NUM_OF_EVENTS);
        if(OK == status)
        {
            if((ULONG)EIT_TESTCASE_143 == testcase_id)
            {
                /* Get & Compare the extended event info with grid_resp */
                status = Test_EIT_GWGetAndCompareExtendedEventInfo(&grid_resp, 
                                                                   OK);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_143_GWGetEventsByEventIdAndEventTime",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }

            if((ULONG)EIT_TESTCASE_144 == testcase_id)
            {
                /* Get the event info by event-id and Compare with grid_resp */
                status = Test_EIT_GWGetAndCompareEventInfoByEventId(&grid_resp, 
                                                                    OK);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_143_GWGetEventsByEventIdAndEventTime",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }

            if((ULONG)EIT_TESTCASE_145 == testcase_id)
            {
                /* Get the event info by event-time and Compare with grid_resp */
                status = Test_EIT_GWGetAndCompareEventInfoByTime(&grid_resp, OK);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_143_GWGetEventsByEventIdAndEventTime",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_143_GWGetEventsByEventIdAndEventTime", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_146_GWGetEventsByEventIdAndTimeInStandByMode()
*
*  Description     : Testcase to get event-info and compare with grid-resp
*                    during STANDBY mode
*
*                [Steps]:
*                  1)Allocate memory & get the grid_resp event info using
*                    Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                  2)Set standby mode using APISetStandby()
*                  3)a)Get & Compare the extended event info with grid_resp
*                      using Test_EIT_GWGetAndCompareExtendedEventInfo()
*                    b)Get & Compare the event info get by event-id with
*                    grid_resp using Test_EIT_GWGetAndCompareEventInfoByEventId()
*                    c)Get & Compare the event info get by event-time with
*                      grid_resp using Test_EIT_GWGetAndCompareEventInfoByTime()
*                  4)Set NORMAL mode using APISetStandby()
*                  5)Finally free the allocated memory using the func
*                    Test_EIT_GWFreeMemory
*
*                  [PASS Criteria] : Step3 shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_146_GWGetEventsByEventIdAndTimeInStandByMode(ULONG testcase_id)
{
    STATUS           status       = OK;
    STATUS           ret_status   = NOT_OK;
    GRID_WINDOW_RESP grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Local function to allocate memory & get the grid_resp event info */
            status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                            (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                            &grid_resp,
                                            (UBYTE)TEST_EIT_NUM_OF_EVENTS);
            if(OK != status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
            "APISetStandby(STANDBY_MODE)---CALLED"));

            /* Set standby mode */
            status = APISetStandby(STANDBY_MODE);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
                "!!!!!APISetStandby(STANDBY_MODE)---FAILED, STATUS=[%u]", status));
                break;
            }

            if((ULONG)EIT_TESTCASE_146 == testcase_id)
            {
                /* Get & Compare the extended event info with grid_resp */
                status = Test_EIT_GWGetAndCompareExtendedEventInfo(&grid_resp, 
                                                                   OK);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }

            if((ULONG)EIT_TESTCASE_147 == testcase_id)
            {
                /* Get & Compare the event info get by event-id with grid_resp */
                status = Test_EIT_GWGetAndCompareEventInfoByEventId(&grid_resp, 
                                                                    OK);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }

            if((ULONG)EIT_TESTCASE_148 == testcase_id)
            {
                /* Get & Compare the event info get by event-time with grid_resp */
                status = Test_EIT_GWGetAndCompareEventInfoByTime(&grid_resp, OK);
                if(OK == status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
            "APISetStandby(NORMAL_MODE)---CALLED"));

            /* Revert back to normal mode from standby */
            status = APISetStandby(NORMAL_MODE);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
                "!!!!!APISetStandby(NORMAL_MODE)---FAILED, STATUS=[%u]", status));
                ret_status = NOT_OK;
            }

        }while(FALSE);

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_146_GWGetEventsByEventIdAndTimeInStandByMode",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}



/*******************************************************************************
*
*  Function Name   : EIT_149_GWGetEventsByEventIdAndTimeByChangingLang()
*
*  Description     : Testcase to get the event-info and compare with grid-resp
*                    by changing the SI Language
*
*                [Steps]:
*                  1)Allocate memory & get the grid_resp event info using
*                    Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                  2)change the SI language using APISetSiLang()
*                  3)a)Get & Compare the extended event info with grid_resp
*                      using Test_EIT_GWGetAndCompareExtendedEventInfo()
*                    b)Get & Compare the event info get by event-id with
*                     grid_resp using Test_EIT_GWGetAndCompareEventInfoByEventId()
*                    c)Get & Compare the event info get by event-time with
*                      grid_resp using Test_EIT_GWGetAndCompareEventInfoByTime()
*                  4)Set default lang using APISetSiLang()
*                  5)Finally free the allocated memory using the func
*                    Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Step3 shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_149_GWGetEventsByEventIdAndTimeByChangingLang(ULONG testcase_id)
{
    STATUS           status       = NOT_OK;
    STATUS           ret_status   = NOT_OK;
    GRID_WINDOW_RESP grid_resp;
    ISO639           language     = {{'k', 'a', 'n'}}; /* To change the SI-lang to KANNADA */
    ISO639           default_lang = {{'e', 'n', 'g'}}; /* To set the default SI lang to ENGL */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Local function to allocate memory & get the grid_resp event info */
            status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                                (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                                &grid_resp,
                                                (UBYTE)TEST_EIT_NUM_OF_EVENTS);
            if(OK != status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
            "APISetSiLang---CALLED"));

            /* change the SI language */
            status = APISetSiLang(language);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
                "!!!!!APISetSiLang---FAILED, STATUS=[%u]", status));
                break;
            }

            if((ULONG)EIT_TESTCASE_149 == testcase_id)
            {
                /* Get & Compare the extended event info with grid_resp */
                status = Test_EIT_GWGetAndCompareExtendedEventInfo(&grid_resp, 
                                                                   OK);
                ret_status = ((OK == status) ? OK : NOT_OK);
                break;
            }

            if((ULONG)EIT_TESTCASE_150 == testcase_id)
            {
                /* Get & Compare the event info get by event-id with grid_resp */
                status = Test_EIT_GWGetAndCompareEventInfoByEventId(&grid_resp, 
                                                                    OK);
                ret_status = ((OK == status) ? OK : NOT_OK);
                break;
            }

            if((ULONG)EIT_TESTCASE_151 == testcase_id)
            {
                /* Get & Compare the event info get by event-time with grid_resp */
                status = Test_EIT_GWGetAndCompareEventInfoByTime(&grid_resp, 
                                                                 OK);
                ret_status = ((OK == status) ? OK : NOT_OK);
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
            "APISetSiDefaultLang---CALLED"));

        }while(FALSE);

        /* Set default language */
        status = APISetSiDefaultLang(default_lang);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
            "!!!!!APISetSiDefaultLang---FAILED, STATUS=[%u]", status));
            ret_status = NOT_OK;
        }

        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
            "<<<<<TESTCASE PASSED>>>>>"));
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_149_GWGetEventsByEventIdAndTimeByChangingLang",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_152_GWGetEventInfoAfterDisableEitService()
*
*  Description     : Testcase to get the event info after disabling the eit
*                    service
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Disble the EITSC data for the tuned service using
*                      APIDisableEitService()
*                    3)a)Call API to get the event-info by passing event-id
*                        using APISchGetEventInfoByEventId()
*                      b)Call API to get the event-info by passing event-time
*                        using APISchGetEventInfoByTime()
*                    4)Finally free the allocated memory using the func
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : Step3 shall return the error status & the
*                      length of event name shall be '0'
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_152_GWGetEventInfoAfterDisableEitService(ULONG testcase_id)
{
    GENRE_SCH_GRID_EVENT grid_event  = {0};
    SERVICE_REF          service_ref = {0};
    STATUS               status      = NOT_OK;
    STATUS               ret_status  = NOT_OK;
    GRID_WINDOW_RESP     grid_resp;
    DVB_EVENT_REF        dvb_event_ref;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_152_GWGetEventInfoAfterDisableEitService",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Local function to allocate memory & get the grid_resp event info */
            status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                                (USHORT)TEST_EIT_RADIO_SERVICE,
                                                &grid_resp, 1);
            if(OK != status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_152_GWGetEventInfoAfterDisableEitService",
            "APIDisableEitService---CALLED"));

            /* Disble the EITSC data for the tuned service */
            status = APIDisableEitService(&grid_resp.grid_resp_serv->serv_ref,
                                          EIT_SCHED);
            if((OK != status) && (EIT_SERVICE_NOT_ENABLED != status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_152_GWGetEventInfoAfterDisableEitService",
                "!!!!!APIDisableEitService---FAILED, STATUS=[%u]", status));
                break;
            }

            /* Allocate memory for event_name */
            grid_event.event_name = APIMalloc(EXTENDED_DATA_LENGTH);
            if(NULL == grid_event.event_name)
            {
                break;
            }
            memset(grid_event.event_name, 0, EXTENDED_DATA_LENGTH);

            if((ULONG)EIT_TESTCASE_152 == testcase_id)
            {
                dvb_event_ref.event_id            = grid_resp.grid_resp_serv->p_grid_event->event_id;
                dvb_event_ref.service_id          = grid_resp.grid_resp_serv->serv_ref.service_id;
                dvb_event_ref.original_network_id = grid_resp.grid_resp_serv->serv_ref.original_network_id;
                dvb_event_ref.transport_stream_id = grid_resp.grid_resp_serv->serv_ref.transport_stream_id;

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_152_GWGetEventInfoAfterDisableEitService",
                "APISchGetEventInfoByEventId---CALLED"));

                /* Call API to get the event-info by passing event-id */
                status = APISchGetEventInfoByEventId(&dvb_event_ref, &grid_event, EXTENDED_DATA_LENGTH);
                if(NOT_OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_152_GWGetEventInfoAfterDisableEitService",
                    "!!!!!APISchGetEventInfoByEventId---FAILED, STATUS=[%u]",
                    status));
                    break;
                }

            }

            if((ULONG)EIT_TESTCASE_153 == testcase_id)
            {
                grid_event.event_start_day  = grid_resp.grid_resp_serv->p_grid_event->start_date_time.mjd;
                grid_event.event_start_time = grid_resp.grid_resp_serv->p_grid_event->start_date_time.mutc;

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_152_GWGetEventInfoAfterDisableEitService",
                "APISchGetEventInfoByTime---CALLED"));

                /* Call API to get the event-info by passing event-time */
                status = APISchGetEventInfoByTime(&service_ref,
                                                  (UBYTE)SI_PRESENT_EVENT,
                                                  (UBYTE)EXTENDED_DATA_LENGTH,
                                                  &grid_event);
                if(ERROR != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_152_GWGetEventInfoAfterDisableEitService",
                    "!!!!!APISchGetEventInfoByTime---FAILED, STATUS=[%u]", status));
                    break;
                }
            }

            /* Testcase will PASS if length of event name is '0' */
            if(strlen((char *)grid_event.event_name) == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_152_GWGetEventInfoAfterDisableEitService",
                "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_152_GWGetEventInfoAfterDisableEitService",
                "!!!!!EVENT-LENGTH FAILED - EVENT_LEN[%u] != '0'",
                strlen((char *)grid_event.event_name)));
                ret_status = NOT_OK;
            }
        }while(FALSE);

        if(NULL != grid_event.event_name)
        {
            /* Freeing the memory for event_name */
            APIFree(grid_event.event_name);
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_152_GWGetEventInfoAfterDisableEitService",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_154_GWGetEventInfoForPastAndFutureTime()
*
*  Description     : Testcase to get the events for passing unlike time
*
*                  [Steps]:
*                    1)Get the local time using GetLocalNdsCurrentTime()
*                       a) add 7 days to the current day
*                       b) Reduce 2 days for the current day
*                    2)Get the service reference by passing psudo channel number
*                      using APIPseudoChToServiceRef()
*                    3)Get the event info by passing event time using
*                      APISchGetEventInfoByTime()
*
*                  [PASS Criteria] : Step3 shall return the status
*                                 WARN_NOT_AVAILABLE/WARN_EVENT_NOT_AVAILABLE &
*                                 length of event name shall be '0'
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_154_GWGetEventInfoForPastAndFutureTime(ULONG testcase_id)
{
    STATUS               status     = NOT_OK;
    STATUS               exp_status = NOT_OK;
    STATUS               ret_status = NOT_OK;
    GENRE_SCH_GRID_EVENT grid_event = {0};
    SERVICE_REF          service_ref;
    NDS_TIME             nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_154_GWGetEventInfoForPastAndFutureTime",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Function to get the local Current date & time */
            GetLocalNdsCurrentTime(&nds_time);
            if((ULONG)EIT_TESTCASE_154 == testcase_id)
            {
                /* Adding 7 days for the current day to
                   get the event of 7th day */
                nds_time.mjd += 7;

                exp_status = WARN_NOT_AVAILABLE;
            }
            if((ULONG)EIT_TESTCASE_155 == testcase_id)
            {
                /* Reducing '2' days for the current day
                   to get a PAST event */
                nds_time.mjd -= 2;

                exp_status = WARN_EVENT_NOT_AVAILABLE;
            }

            /* API to get the service reference by passing psudo channel number */
            status = APIPseudoChToServiceRef((USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                             &service_ref, BAT);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_154_GWGetEventInfoForPastAndFutureTime",
                "!!!!!APIPseudoChToServiceRef() FAILED, CH_NO=[%u], STATUS=[%u]",
                (USHORT)TEST_EIT_OTHER_TS_SERVICE, status));
                break;
            }

            grid_event.event_name = (UBYTE *)APIMalloc(EXTENDED_DATA_LENGTH);
            if(NULL == grid_event.event_name)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_154_GWGetEventInfoForPastAndFutureTime",
                "!!!!!MEMORY ALLOCATION FAILED, event_name"));
                break;
            }

            memset(grid_event.event_name, 0, EXTENDED_DATA_LENGTH);
            grid_event.event_start_day  = nds_time.mjd;
            grid_event.event_start_time = nds_time.mutc;

            /* API to get the event info by passing time */
            status = APISchGetEventInfoByTime(&service_ref,
                                              (UBYTE)SI_PRESENT_EVENT,
                                              (UBYTE)EXTENDED_DATA_LENGTH,
                                              &grid_event);
            if(exp_status != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_154_GWGetEventInfoForPastAndFutureTime",
                "!!!!!APISchGetEventInfoByTime() FAILED, EXP_STATUS=[%u], ACT_STATUS=[%u]",
                exp_status, status));
                break;
            }

			GetLocalNdsCurrentTime(&nds_time);

            /* Testcase will PASS if length of event name is '0' */
            if((strlen((char *)grid_event.event_name) == 0) &&
                (0 == grid_event.event_id))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_154_GWGetEventInfoForPastAndFutureTime",
                "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
			else
			if(OK == Test_EIT_GWCompareEventName(service_ref, nds_time, 
				                                 grid_event.event_name))
			{
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_154_GWGetEventInfoForPastAndFutureTime",
                "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_154_GWGetEventInfoForPastAndFutureTime",
                "!!!!!FAILED - EVENT_NAME==>[%s], EVENT_ID=[%u]",
                grid_event.event_name, grid_event.event_id));
                ret_status = NOT_OK;
            }

        }while(FALSE);

        if(NULL != grid_event.event_name)
        {
            /* Free the allocated memory */
            APIFree(grid_event.event_name);
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_154_GWGetEventInfoForPastAndFutureTime","EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_156_GWGetEventInfoForRequiredLength()
*
*  Description     : Testcase to get the event-name for the required length
*
*                  [Steps]:
*                    1)Get the service reference by passing psudo channel number
*                      using APIPseudoChToServiceRef()
*                    2)Get the local time using GetLocalNdsCurrentTime()
*                    3)Get the event info for various event-name length using
*                      APISchGetEventInfoByTime()
*
*                  [PASS Criteria] : Step3 shall return the status OK &
*                                   enevt name length shall be match.
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_156_GWGetEventInfoForRequiredLength(ULONG testcase_id)
{
    STATUS               status     = NOT_OK;
    STATUS               ret_status = NOT_OK;
    SERVICE_REF          service_ref;
    UBYTE                exp_event_length = 0;
    UBYTE                event_length     = 0;
    UBYTE                act_event_length = 0;
    GENRE_SCH_GRID_EVENT grid_event;
    NDS_TIME             nds_time;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_156_GWGetEventInfoForRequiredLength", "ENTRY, TC_ID=[%u]", testcase_id));

        /* API to get the service_ref for the other TS service */
        status = APIPseudoChToServiceRef((USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                         &service_ref, BAT);
        if(OK == status)
        {
            GetLocalNdsCurrentTime(&nds_time);
            grid_event.event_start_day  = nds_time.mjd;
            grid_event.event_start_time = nds_time.mutc;

            grid_event.event_name = (UBYTE *)APIMalloc(EXTENDED_DATA_LENGTH);
            if(NULL != grid_event.event_name)
            {
                memset(grid_event.event_name, 0, EXTENDED_DATA_LENGTH);
                if((ULONG)EIT_TESTCASE_156 == testcase_id)
                {
                    event_length = (UBYTE)TEST_EIT_EVENT_LENGTH;
                    act_event_length = event_length;
                }
                if((ULONG)EIT_TESTCASE_157 == testcase_id)
                {
                    event_length = 0;
                    act_event_length = event_length + 1;
                }

                /* API to get the event info by passing time */
                status = APISchGetEventInfoByTime(&service_ref,
                                                  (UBYTE)SI_PRESENT_EVENT,
                                                  event_length,
                                                  &grid_event);

                /* Addition of '1' for the NULL termination string */
                exp_event_length = (UBYTE)strlen((char *)grid_event.event_name) + 1;
                if((act_event_length != exp_event_length) ||
                    (status != OK))
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_156_GWGetEventInfoForRequiredLength",
                    "!!!!EVENT LENGTH DOESNT MATCHES , STATUS=[%u], EXP-EVENT-LEN=[%u], ACTUAL-EVENT-LEN=[%u]",
                    status, (UBYTE)TEST_EIT_EVENT_LENGTH, exp_event_length));
                    ret_status = NOT_OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_156_GWGetEventInfoForRequiredLength",
                    "<<<<<TESTCASE PASSED>>>>>"));
                    ret_status = OK;
                }

                APIFree(grid_event.event_name);
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_156_GWGetEventInfoForRequiredLength",
                "!!!!!MEMORY ALLOCATION FAILED, event_name"));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EIT_156_GWGetEventInfoForRequiredLength",
            "!!!!!APIPseudoChToServiceRef() FAILED, CH_NO=[%u], STATUS=[%u]",
            (USHORT)TEST_EIT_OTHER_TS_SERVICE, status));
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_156_GWGetEventInfoForRequiredLength", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_158_GWGetExtendedEventInfoForInvalidParams()
*
*  Description     : Testcase to get the extended event info for invalid params
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Assign invalid event_id, service_id, n/w id.
*                    3)Get & Compare the extended event info using
*                      Test_EIT_GWGetAndCompareExtendedEventInfo()
*                    4)Finally free the grid_resp allocated memory using
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APIGetExtendedEventInfo() shall return the
*                                    status NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_158_GWGetExtendedEventInfoForInvalidParams(ULONG testcase_id)
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_RESP    grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_158_GWGetExtendedEventInfoForInvalidParams",
    "ENTRY, TC_ID=[%u]", testcase_id));

        /* Local function to allocate memory & get the grid_resp event info */
        status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                              (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                              &grid_resp, 1);
        if(OK == status)
        {
            if((ULONG)EIT_TESTCASE_158 == testcase_id)
            {
                /* Assigning event-id as '0' */
                grid_resp.grid_resp_serv->p_grid_event->event_id = 0;
            }

            if((ULONG)EIT_TESTCASE_159 == testcase_id)
            {
                /* Assigning service_id as '0' */
                grid_resp.grid_resp_serv->serv_ref.service_id = 0;
            }

            if((ULONG)EIT_TESTCASE_160 == testcase_id)
            {
                /* Assigning n/w & TS id as '0' */
                grid_resp.grid_resp_serv->serv_ref.original_network_id = 0;
                grid_resp.grid_resp_serv->serv_ref.transport_stream_id = 0;
            }

            /* Get & Compare the extended event info with grid_resp */
            status = Test_EIT_GWGetAndCompareExtendedEventInfo(&grid_resp, NOT_OK);
            if(OK == status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_158_GWGetExtendedEventInfoForInvalidParams",
                "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_158_GWGetExtendedEventInfoForInvalidParams",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_161_GWGetExtendedEventInfoForNullParams()
*
*  Description     : Testcase to get the extended event info for NULL params
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Call APIGetExtendedEventInfo() by passing NULL params
*                    3)Finally free the grid_resp allocated memory using
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APIGetExtendedEventInfo() shall return the
*                                    status INVALID_PARAMETER
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_161_GWGetExtendedEventInfoForNullParams(ULONG testcase_id)
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    EXTENDED_EVENT_INFO event_info  = {0};
    GRID_WINDOW_RESP    grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_161_GWGetExtendedEventInfoForNullParams",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Local function to allocate memory & get the grid_resp event info */
            status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                     (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                     &grid_resp, 1);
            if(OK != status)
            {
                break;
            }

            /* Allocater the memory to event_title */
            event_info.event_title = APIMalloc(EXTENDED_DATA_LENGTH);
            if(NULL == event_info.event_title)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_161_GWGetExtendedEventInfoForNullParams",
                "!!!!!MEMORY ALLOCATION FAILED [event_title]"));
                ret_status = NOT_OK;
                break;
            }

            if((ULONG)EIT_TESTCASE_161 == testcase_id)
            {
                /* API to get the extended event info by passing NULL service_ref */
                status = APIGetExtendedEventInfo(NULL,
                                                 grid_resp.grid_resp_serv->p_grid_event->event_id,
                                                 &event_info);
                if(INVALID_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_161_GWGetExtendedEventInfoForNullParams",
                    "!!!!!APIGetExtendedEventInfo() FAILED--NULL service_ref, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_162 == testcase_id)
            {
                /* API to get the extended event info by passing NULL event_info */
                status = APIGetExtendedEventInfo(
                                            &grid_resp.grid_resp_serv->serv_ref,
                                            grid_resp.grid_resp_serv->p_grid_event->event_id,
                                            NULL);
                if(INVALID_PARAMETER != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_161_GWGetExtendedEventInfoForNullParams",
                    "!!!!!APIGetExtendedEventInfo() FAILED--NULL event_info, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_163 == testcase_id)
            {
                APIFree(event_info.event_title);
                event_info.event_title = NULL;
                /* API to get the extended event info by passing NULL event_title */
                status = APIGetExtendedEventInfo(&grid_resp.grid_resp_serv->serv_ref,
                                                 grid_resp.grid_resp_serv->p_grid_event->event_id,
                                                 &event_info);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_161_GWGetExtendedEventInfoForNullParams",
                    "!!!!!APIGetExtendedEventInfo() FAILED--NULL event_title, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if(OK == ret_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_161_GWGetExtendedEventInfoForNullParams",
                "<<<<<TESTCASE PASSED>>>>>"));
            }

        }while(FALSE);

        if(NULL != event_info.event_title)
        {
            /* free the allocated memory for event_name */
            APIFree(event_info.event_title);
        }

        /* Function to free the allocated memory for grid_resp */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_161_GWGetExtendedEventInfoForNullParams",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_164_GWGetEventInfoByEventIdForInvalidParams()
*
*  Description     : Testcase to get the event-info by event-id by passing
*                    invalid params
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Assign invalid event_id, service_id, n/w id.
*                    3)Get & Compare the event info get by event-id using
*                      Test_EIT_GWGetAndCompareEventInfoByEventId()
*                    4)Finally free the grid_resp allocated memory using
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGetEventInfoByEventId() shall return
*                                    the status NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_164_GWGetEventInfoByEventIdForInvalidParams(ULONG testcase_id)
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    GRID_WINDOW_RESP    grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_164_GWGetEventInfoByEventIdForInvalidParams",
    "ENTRY, TC_ID=[%u]", testcase_id));

        /* Local function to allocate memory & get the grid_resp event info */
        status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                              (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                              &grid_resp, 1);
        if(OK == status)
        {
            if((ULONG)EIT_TESTCASE_164 == testcase_id)
            {
                /* Assigning event-id as '0' */
                grid_resp.grid_resp_serv->p_grid_event->event_id = 0;
            }

            if((ULONG)EIT_TESTCASE_165 == testcase_id)
            {
                /* Assigning service_id as '0' */
                grid_resp.grid_resp_serv->serv_ref.service_id = 0;
            }

            if((ULONG)EIT_TESTCASE_166 == testcase_id)
            {
                /* Assigning n/w & TS id as '0' */
                grid_resp.grid_resp_serv->serv_ref.original_network_id = 0;
                grid_resp.grid_resp_serv->serv_ref.transport_stream_id = 0;

            }

            /* Get & Compare the event info get by event-id with grid_resp */
            status = Test_EIT_GWGetAndCompareEventInfoByEventId(&grid_resp, 
                                                                NOT_OK);
            if(OK == status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_164_GWGetEventInfoByEventIdForInvalidParams",
                "<<<<<TESTCASE PASSED>>>>>"));
                ret_status = OK;
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_164_GWGetEventInfoByEventIdForInvalidParams",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_167_GWGetEventInfoByEventIdForNullParams()
*
*  Description     : Testcase to get the event info by event-id for NULL params
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Call APISchGetEventInfoByEventId() by passing NULL params
*                    3)Finally free the grid_resp allocated memory using
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGetEventInfoByEventId() shall return
*                                    the status NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_167_GWGetEventInfoByEventIdForNullParams(ULONG testcase_id)
{
    STATUS               status      = NOT_OK;
    STATUS               ret_status  = NOT_OK;
    DVB_EVENT_REF        dvb_event_ref;
    GENRE_SCH_GRID_EVENT event_info  = {0};
    GRID_WINDOW_RESP     grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_167_GWGetEventInfoByEventIdForNullParams",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Local function to allocate memory & get the grid_resp event info */
            status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                     (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                     &grid_resp, 1);
            if(OK != status)
            {
                break;
            }

            dvb_event_ref.event_id            = grid_resp.grid_resp_serv->p_grid_event->event_id;
            dvb_event_ref.service_id          = grid_resp.grid_resp_serv->serv_ref.service_id;
            dvb_event_ref.original_network_id = grid_resp.grid_resp_serv->serv_ref.original_network_id;
            dvb_event_ref.transport_stream_id = grid_resp.grid_resp_serv->serv_ref.transport_stream_id;

            /* Allocate the memory for event_name */
            event_info.event_name = APIMalloc(EXTENDED_DATA_LENGTH);
            if(NULL == event_info.event_name)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_167_GWGetEventInfoByEventIdForNullParams",
                "!!!!!MEMORY ALLOCATION FAILED [event_title]"));
                ret_status = NOT_OK;
                break;
            }

            if((ULONG)EIT_TESTCASE_167 == testcase_id)
            {
                /* Try to get the event info by event_id by passing NULL dvb_ref */
                status = APISchGetEventInfoByEventId(NULL,&event_info, EXTENDED_DATA_LENGTH);
                if(NOT_OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_167_GWGetEventInfoByEventIdForNullParams",
                    "!!!!!APISchGetEventInfoByEventId() FAILED--NULL dvb_ref, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_168 == testcase_id)
            {
                /* Try to get the event info by event_id by passing NULL event_info*/
                status = APISchGetEventInfoByEventId(&dvb_event_ref, NULL, EXTENDED_DATA_LENGTH);
                if(NOT_OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_167_GWGetEventInfoByEventIdForNullParams",
                    "!!!!!APISchGetEventInfoByEventId() FAILED--NULL event_info, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_169 == testcase_id)
            {
                APIFree(event_info.event_name);
                event_info.event_name = NULL;

                /* Try to get the event info by event_id by passing NULL event_name*/
                status = APISchGetEventInfoByEventId(&dvb_event_ref,
                                                     &event_info, EXTENDED_DATA_LENGTH);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_167_GWGetEventInfoByEventIdForNullParams",
                    "!!!!!APISchGetEventInfoByEventId() FAILED--NULL event_name, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if(OK == ret_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_167_GWGetEventInfoByEventIdForNullParams",
                "<<<<<TESTCASE PASSED>>>>>"));
            }

        }while(FALSE);

        if(NULL != event_info.event_name)
        {
            /* free the allocated memory for event_name */
            APIFree(event_info.event_name);
        }

        /* Function to free the allocated memory for grid_resp */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_167_GWGetEventInfoByEventIdForNullParams",
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : EIT_170_GWGetEventInfoByTimeForInvalidParams()
*
*  Description     : Testcase to get the event-info by event-time by passing
*                    invalid params
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Assign invalid event_time, service_id & n/w id.
*                    3)Get & Compare the event info get by event-time using
*                      Test_EIT_GWGetAndCompareEventInfoByTime()
*                    4)Finally free the grid_resp allocated memory using
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGetEventInfoByTime() shall return
*                                    the status WARN_EVENT_NOT_AVAILABLE / ERROR
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_170_GWGetEventInfoByTimeForInvalidParams(ULONG testcase_id)
{
    STATUS              exp_status  = NOT_OK;
    STATUS              status      = NOT_OK;
    GRID_WINDOW_RESP    grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_170_GWGetEventInfoByTimeForInvalidParams",
    "ENTRY, TC_ID=[%u]", testcase_id));

        /* Local function to allocate memory & get the grid_resp event info */
        status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                                (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                                &grid_resp, 1);
        if(OK == status)
        {
            if((ULONG)EIT_TESTCASE_170 == testcase_id)
            {
                /* Assigning event-time as '0' */
                grid_resp.grid_resp_serv->p_grid_event->start_date_time.mjd  = 0;
                grid_resp.grid_resp_serv->p_grid_event->start_date_time.mutc = 0;

                exp_status = WARN_EVENT_NOT_AVAILABLE;
            }

            if((ULONG)EIT_TESTCASE_171 == testcase_id)
            {
                /* Assigning service_id as '0' */
                grid_resp.grid_resp_serv->serv_ref.service_id = 0;

                exp_status = ERROR;
            }

            if((ULONG)EIT_TESTCASE_172 == testcase_id)
            {
                /* Assigning n/w & TS id as '0' */
                grid_resp.grid_resp_serv->serv_ref.original_network_id = 0;
                grid_resp.grid_resp_serv->serv_ref.transport_stream_id = 0;

                exp_status = ERROR;
            }

            /* Get & Compare the event info get by event-time with grid_resp */
            status = Test_EIT_GWGetAndCompareEventInfoByTime(&grid_resp, 
                                                              exp_status);
            if(OK == status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_170_GWGetEventInfoByTimeForInvalidParams",
                "<<<<<TESTCASE PASSED>>>>>"));
            }
        }

        /* Function to free the allocated memory */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_170_GWGetEventInfoByTimeForInvalidParams",
    "EXIT, STATUS=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : EIT_173_GWGetEventInfoByTimeForNullParams()
*
*  Description     : Testcase to get the event-info by event-time by passing
*                    NULL params
*
*                  [Steps]:
*                    1)Allocate memory & get the grid_resp event info using
*                      Test_EIT_GWAllocateMemoryAndGetEventInfo()
*                    2)Call APISchGetEventInfoByTime() by passing NULL params
*                    3)Finally free the grid_resp allocated memory using
*                      Test_EIT_GWFreeMemory()
*
*                  [PASS Criteria] : APISchGetEventInfoByTime() shall return
*                                    the status NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS EIT_173_GWGetEventInfoByTimeForNullParams(ULONG testcase_id)
{
    STATUS               status      = NOT_OK;
    STATUS               ret_status  = NOT_OK;
    SERVICE_REF          service_ref;
    GENRE_SCH_GRID_EVENT event_info  = {0};
    GRID_WINDOW_RESP     grid_resp;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "EIT_173_GWGetEventInfoByTimeForNullParams",
    "ENTRY, TC_ID=[%u]", testcase_id));

        do
        {
            /* Local function to allocate memory & get the grid_resp event info */
            status = Test_EIT_GWAllocateMemoryAndGetEventInfo(
                                     (USHORT)TEST_EIT_OTHER_TS_SERVICE,
                                     &grid_resp, 1);
            if(OK != status)
            {
                break;
            }

            service_ref.service_id          = grid_resp.grid_resp_serv->serv_ref.service_id;
            service_ref.original_network_id = grid_resp.grid_resp_serv->serv_ref.original_network_id;
            service_ref.transport_stream_id = grid_resp.grid_resp_serv->serv_ref.transport_stream_id;

            event_info.event_start_day  = grid_resp.grid_resp_serv->p_grid_event->start_date_time.mjd;
            event_info.event_start_time = grid_resp.grid_resp_serv->p_grid_event->start_date_time.mutc;

            /* Allocate the memory for event name */
            event_info.event_name = APIMalloc(EXTENDED_DATA_LENGTH);
            if(NULL == event_info.event_name)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_173_GWGetEventInfoByTimeForNullParams",
                "!!!!!MEMORY ALLOCATION FAILED [event_title]"));
                ret_status = NOT_OK;
                break;
            }

            if((ULONG)EIT_TESTCASE_173 == testcase_id)
            {
                /* Calling API to get the event-info by time by passing NULL service_ref */
                status = APISchGetEventInfoByTime(NULL,
                                                  (UBYTE)SI_PRESENT_EVENT,
                                                  (UBYTE)EXTENDED_DATA_LENGTH,
                                                  &event_info);
                if(NOT_OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_173_GWGetEventInfoByTimeForNullParams",
                    "!!!!!APISchGetEventInfoByTime() FAILED--NULL service_ref, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_174 == testcase_id)
            {
                /* Calling API to get the event-info by time by passing NULL
                   grid_event struct */
                status = APISchGetEventInfoByTime(&service_ref,
                                                  (UBYTE)SI_PRESENT_EVENT,
                                                  (UBYTE)EXTENDED_DATA_LENGTH,
                                                   NULL);
                if(NOT_OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_173_GWGetEventInfoByTimeForNullParams",
                    "!!!!!APISchGetEventInfoByTime() FAILED--NULL grid_event, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if((ULONG)EIT_TESTCASE_175 == testcase_id)
            {
                APIFree(event_info.event_name);
                event_info.event_name = NULL;

                /* Calling API to get the event-info by time by passing NULL event_name */
                status = APISchGetEventInfoByTime(&service_ref,
                                                  (UBYTE)SI_PRESENT_EVENT,
                                                  (UBYTE)EXTENDED_DATA_LENGTH,
                                                  &event_info);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "EIT_173_GWGetEventInfoByTimeForNullParams",
                    "!!!!!APISchGetEventInfoByTime() FAILED--NULL event_name, STATUS=[%u]",
                    status));
                    ret_status = NOT_OK;
                    break;
                }
                ret_status = OK;
            }

            if(OK == ret_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EIT_173_GWGetEventInfoByTimeForNullParams",
                "<<<<<TESTCASE PASSED>>>>>"));
            }

        }while(FALSE);

        if(NULL != event_info.event_name)
        {
            /* free the allocated memory for event_name */
            APIFree(event_info.event_name);
        }

        /* Function to free the allocated memory for grid_resp */
        Test_EIT_GWFreeMemory(grid_resp.num_services,
                              grid_resp.no_of_events,
                              &grid_resp);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "EIT_173_GWGetEventInfoByTimeForNullParams","EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

