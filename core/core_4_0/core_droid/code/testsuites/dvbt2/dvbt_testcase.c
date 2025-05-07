/****************************Copyright (c) 2010  : NDS**************************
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
********************************************************************************
*
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : DVBT2 Terrestrial scanning testcases
*  File Name            : dvbt2_testcase.c
*  Author               : Manjunath B
*  Originated           : 02/01/2012
*
*  Description          : Droid testcases for DVBT2 scanning & Tuning
*
*******************************************************************************/
/* ANSI */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "tv_core.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"

/* Intramodule includes */
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coretask.h"
#include "coredbg.h"
#include "dvb.h"
#include "dvbt2_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
#define TEST_DVBT2_SIGNALLOCK_FREQ      (59400000)  /* Signal Locking frequency */
#define TEST_DVBT2_OTHER_TS_FREQ        (60200000)  /* The other signal lock freq */
#define TEST_DVBT2_STARTING_FREQ        (47400000)  /* starting range of the freq */
#define TEST_DVBT2_INVALID_FREQ         (17750000)  /* Some unlock freq entry */
#define TEST_DVBT2_FREQ_DIFF            (800000)    /* The diff b/w the freqs */
#define TEST_DVBT2_NETWORK_ID           (41007)     /* Network-id for KTR proj */
#define TEST_DVBT2_HOME_TS_ID           (2)         /* HomeTs for KTR proj */
#define TEST_DVBT2_NETWORK_NAME         ("KTR")     /* Network Name for KTR Proj */
#define TEST_DVBT2_TOTAL_SEARCH_PARAMS  (49)        /* Total number of step scan entries */
#define TEST_DVBT2_MAX_EVENTS_LIMIT     (500)       /* Max limit to get the scanning events */
#define TEST_DVBT2_INVALID_ENTRY        (99)        /* Some invalid value */
#define TEST_DVBT2_SERVICE_NUM          (101)       /* Service num for tuning */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_dvbt2_network_configs
{
    ULONG               testcase_id;            /* Testcase Id */
    TABLE_TYPE          home_ts_search_table;   /* HomeTs search table */
    USHORT              table_id;               /* NIT/BAT id */
    ULONG               stepscan_tables;        /* required tables from step scan */
    //CONFIG_SCAN_TYPE    scan_type;              /* Type of scan */
}TEST_DVBT2_NETWORK_CONFIGS;

TEST_DVBT2_NETWORK_CONFIGS g_test_dvbt2_network_configs[] =
{
    /*INDX*//****TESTCASE_ID****//******SEARCH_TABLE******//********NETWORK_ID***********//***********SEARCH_TABLES***************************************//********SCAN_TYPE*******/
    /* 00 */ {DVBT2_TESTCASE_027, BAT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)(STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT)}, //CONFIG_SCAN_TYPE_DVB_T},
    /* 01 */ {DVBT2_TESTCASE_028, (TABLE_TYPE)TEST_DVBT2_INVALID_ENTRY,(USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)(STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT)}, //CONFIG_SCAN_TYPE_DVB_T},
    /* 02 */ {DVBT2_TESTCASE_029, NIT,                     (USHORT)0,                     (ULONG)(STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT)}, //CONFIG_SCAN_TYPE_DVB_T},
    /* 03 */ {DVBT2_TESTCASE_030, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)STEP_SCAN_SELECT_TABLE_SDTA                               }, //CONFIG_SCAN_TYPE_DVB_T},
    /* 04 */ {DVBT2_TESTCASE_031, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)STEP_SCAN_SELECT_TABLE_NIT                                }, //CONFIG_SCAN_TYPE_DVB_T},
    /* 05 */ {DVBT2_TESTCASE_032, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)STEP_SCAN_SELECT_TABLE_BAT                                }, //CONFIG_SCAN_TYPE_DVB_T},
    /* 06 */ {DVBT2_TESTCASE_033, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)STEP_SCAN_SELECT_TABLE_NONE                               }, //CONFIG_SCAN_TYPE_DVB_T},
    /* 07 */ {DVBT2_TESTCASE_034, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)TEST_DVBT2_INVALID_ENTRY                                  }, //CONFIG_SCAN_TYPE_DVB_T},
    /* 08 */ {DVBT2_TESTCASE_035, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)(STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT)}, //CONFIG_SCAN_TYPE_DVB_T2},
    /* 09 */ {DVBT2_TESTCASE_036, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)(STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT)}, //CONFIG_SCAN_TYPE_DVB_S},
    /* 10 */ {DVBT2_TESTCASE_037, NIT,                     (USHORT)TEST_DVBT2_NETWORK_ID, (ULONG)(STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT)}, //(CONFIG_SCAN_TYPE)TEST_DVBT2_INVALID_ENTRY}
};

/* STATIC VARIABLE DECLERATIONS */
static USHORT  f_test_dvbt2_prev_ts  =  TEST_DVBT2_INVALID_ENTRY;


/* STATIC FUNCTION DECLERATIONS */
static void Test_DVBT2_OSQPend(
                        ULONG i_event, 
                        ULONG *o_event, 
                        OS_PAYLOAD *payload);

static void Test_DVBT2_CreateNullXconnection
                        (void);

static STATUS Test_DVBT2_GetShortDeliveryDescStepScanParams(
                        DELIVERY_DESC *search_table);

static STATUS Test_DVBT2_GetLongDeliveryDescStepScanParams(
                        DELIVERY_DESC *search_table);

static STATUS Test_DVBT2_GetShortDeliveryDescManualScanParams(
                        DELIVERY_DESC *search_table);

static STATUS Test_DVBT2_GetLongDeliveryDescManualScanParams(
                        DELIVERY_DESC *search_table);

static STATUS Test_DVBT2_GetDVBTManualScanParams(
                        DELIVERY_DESC *search_table);

static STATUS Test_DVBT2_GetDeliveryDescParams(
                        DELIVERY_DESC *search_table,
                        ULONG testcase_id);

static STATUS Test_DVBT2_SetNetworkSearchConfig(
                        NETWORK_SEARCH_CONFIG *config,
                        USHORT network_id,
                        UBYTE search_tag);

static STATUS Test_DVBT2_HomeNetworkScanning(
                        DELIVERY_DESC *search_table,
                        USHORT table_entries);

static STATUS Test_DVBT2_OSEventValidation
                        (void);

static STATUS Test_DVBT2_GetAndCompareDeliveryDesc
                        (void);

static STATUS Test_DVBT2_GetAndCompareDeliveryDescByXCon(
                        SERVICE_REF *service_ref, 
                        XCONNECTION xcon);

static STATUS Test_DVBT2_TuneAndValidateService(
                        SERVICE_REF *service_ref);

static STATUS Test_DVBT2_ServiceTuneFromBouquetSerRef
                        (void);


/* STATIC FUNCTION IMPLEMENTATIONS */
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : Test_DVBT2_OSQPend()
*
*  Description     : Function to pend the OS to get the APP events
*
*  Parameters      : [IN] ULONG event
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_DVBT2_OSQPend(ULONG i_event, ULONG *o_event, OS_PAYLOAD *payload)
{
    ULONG   loop_time   =  0;
    ULONG   system_time =  0;
    USHORT payload_size;
    
    system_time = OSTimeGet();

    for(;;)
    {
        /* Get the current system time */
        loop_time = OSTimeGet();
        if(loop_time >= (system_time + (2*60*100)))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EXPECTED EVENT NOT RECIEVED>>>>>>"));
            break;
        }

        OSQPendPayload(APP_EV_QUEUE, o_event, payload, &payload_size, 0);
#if 1
        if(*o_event == EV_NETWORK_SEARCH_MODE_START)
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
			"Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NETWORK_SEARCH_MODE_START"));
			//break;
		}

        if(*o_event == EV_NETWORK_SEARCH_MODE_PROGRESS)
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
			"Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NETWORK_SEARCH_MODE_PROGRESS"));
			//break;
		}

        if(*o_event == EV_NETWORK_SEARCH_MODE_TS_FOUND_EX)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NETWORK_SEARCH_MODE_TS_FOUND_EX"));
            //break;
        }

        if(*o_event == EV_NOTIFY_HOME_TS_FOUND)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NOTIFY_HOME_TS_FOUND"));
            //break;
        }

        if(*o_event == EV_NEW_CHANNEL_DEFINITION)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NEW_CHANNEL_DEFINITION"));
            //break;
        }

        if(*o_event == EV_NETWORK_SEARCH_MODE_STOP)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NETWORK_SEARCH_MODE_STOP"));
        }

        if(*o_event == EV_NIT_ACQUIRED_ON_HOME_TS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NIT_ACQUIRED_ON_HOME_TS"));
            //break;
        }

        if(*o_event == EV_HOME_TS_MONITORING_STATUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_HOME_TS_MONITORING_STATUS"));
            //break;
        }

        if(*o_event == EV_MFN_ALTERNATE_FREQUENCY_LOCKED)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_MFN_ALTERNATE_FREQUENCY_LOCKED"));
            //break;
        }

        if(*o_event == EV_NEW_NIT_SUB_TABLE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSQPend", "<<<<<<EVENT RECIEVED>>>>>>EV_NEW_NIT_SUB_TABLE"));
            //break;
        }   
#endif
        if(i_event == *o_event)
        {
            break;
        }
    }
}


/*******************************************************************************
*
*  Function Name   : Test_DVBT2_CreateNullXconnection()
*
*  Description     : Function to create NULL xconnection for scanning
*
*  Parameters      : NONE
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_DVBT2_CreateNullXconnection()
{
    STATUS      status     = NOT_OK;
    XCONNECTION xconnection;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_CreateNullXconnection", "ENTRY"));

    /* API to get the current xcon value */
    status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
    if(OK == status)
    {
        /* To stop the current xconnection */
        XMW_CONN_Stop(xconnection, XSTOP_MODE_DEFAULT);
       
        OSTimeDly(500);

        /* Free the xcon after stopped */
        XMW_CONN_FreeConn(xconnection);
      
        OSTimeDly(500);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_CreateNullXconnection", "EXIT"));
}


/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetShortDeliveryDescStepScanParams()
*
*  Description     : Function to prepare the stepscan search table for both 
*                    L1 & L2 DVBT2 scanning
*
*  Parameters      : [OUT] DELIVERY_DESC *search_table
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetShortDeliveryDescStepScanParams(
                                                    DELIVERY_DESC *search_table)
{       
    UBYTE count = 0;
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetShortDeliveryDescStepScanParams", "ENTRY"));

    if(NULL != search_table)
    {

        /****************************** FOR DVBT2 **************************************
        for(count = 0; count < TEST_DVBT2_TOTAL_SEARCH_PARAMS; count++)
        {
            search_table[count].tag                              = T2_TERRESTRIAL_DELIVERY_TAG;
            search_table[count].network.t2_terrestrial.plp_id    = DVBT2_PLP_ID_UNKNOWN;
            search_table[count].network.t2_terrestrial.bandwidth = 0;
			search_table[count].network.t2_terrestrial.frequency = TEST_DVBT2_STARTING_FREQ + (count * TEST_DVBT2_FREQ_DIFF);
        }
        *******************************************************************************/

        for(count = 0; count < TEST_DVBT2_TOTAL_SEARCH_PARAMS; count++)
        {
            search_table[count].tag                                      = TERRESTRIAL_DELIVERY_TAG;
            search_table[count].network.terrestrial.guard_interval       = 1;
            search_table[count].network.terrestrial.transmission_mode    = 0;
            search_table[count].network.terrestrial.other_frequency_flag = 0;
            search_table[count].network.terrestrial.hierarchy_info       = 0x00;
            search_table[count].network.terrestrial.code_rate_lo         = 0x03;
            search_table[count].network.terrestrial.code_rate_hi         = 0x03;
            search_table[count].network.terrestrial.constellation        = 2;
            search_table[count].network.terrestrial.bandwidth            = 0;

			search_table[count].network.terrestrial.frequency = TEST_DVBT2_STARTING_FREQ + (count * TEST_DVBT2_FREQ_DIFF);
        }

		
/*
        search_table[0].network.terrestrial.frequency    = 17750000;
        search_table[1].network.terrestrial.frequency    = 18450000;
        search_table[2].network.terrestrial.frequency    = 19150000;
        search_table[3].network.terrestrial.frequency    = 19850000;
        search_table[4].network.terrestrial.frequency    = 20550000;
        search_table[5].network.terrestrial.frequency    = 21250000;
        search_table[6].network.terrestrial.frequency    = 21950000;
        search_table[7].network.terrestrial.frequency    = 22650000;
        search_table[8].network.terrestrial.frequency    = 47400000;
        search_table[9].network.terrestrial.frequency    = 48200000;
        search_table[10].network.terrestrial.frequency   = 49000000;
        search_table[11].network.terrestrial.frequency   = 49800000;
        search_table[12].network.terrestrial.frequency   = 50600000;
        search_table[13].network.terrestrial.frequency   = 51400000;
        search_table[14].network.terrestrial.frequency   = 52200000;
        search_table[15].network.terrestrial.frequency   = 53000000;
        search_table[16].network.terrestrial.frequency   = 53800000;
        search_table[17].network.terrestrial.frequency   = 54600000;
        search_table[18].network.terrestrial.frequency   = 55400000;
        search_table[19].network.terrestrial.frequency   = 56200000;
        search_table[20].network.terrestrial.frequency   = 57000000;
        search_table[21].network.terrestrial.frequency   = 57800000;
        search_table[22].network.terrestrial.frequency   = 58600000;
        search_table[23].network.terrestrial.frequency   = 59400000;
        search_table[24].network.terrestrial.frequency   = 60200000;
        search_table[25].network.terrestrial.frequency   = 61000000;
        search_table[26].network.terrestrial.frequency   = 61800000;
        search_table[27].network.terrestrial.frequency   = 62600000;
        search_table[28].network.terrestrial.frequency   = 63400000;
        search_table[29].network.terrestrial.frequency   = 64200000;
        search_table[30].network.terrestrial.frequency   = 65000000;
        search_table[31].network.terrestrial.frequency   = 65800000;
        search_table[32].network.terrestrial.frequency   = 66600000;
        search_table[33].network.terrestrial.frequency   = 67400000;
        search_table[34].network.terrestrial.frequency   = 68200000;
        search_table[35].network.terrestrial.frequency   = 69000000;
        search_table[36].network.terrestrial.frequency   = 69800000;
        search_table[37].network.terrestrial.frequency   = 70600000;
        search_table[38].network.terrestrial.frequency   = 71400000;
        search_table[39].network.terrestrial.frequency   = 72200000;
        search_table[40].network.terrestrial.frequency   = 73000000;
        search_table[41].network.terrestrial.frequency   = 73800000;
        search_table[42].network.terrestrial.frequency   = 74600000;
        search_table[43].network.terrestrial.frequency   = 75400000;
        search_table[44].network.terrestrial.frequency   = 76200000;
        search_table[45].network.terrestrial.frequency   = 77000000;
        search_table[46].network.terrestrial.frequency   = 77800000;
        search_table[47].network.terrestrial.frequency   = 78600000;
        search_table[48].network.terrestrial.frequency   = 79400000;
        search_table[49].network.terrestrial.frequency   = 80200000;
        search_table[50].network.terrestrial.frequency   = 81000000;
        search_table[51].network.terrestrial.frequency   = 81800000;
        search_table[52].network.terrestrial.frequency   = 82600000;
        search_table[53].network.terrestrial.frequency   = 83400000;
        search_table[54].network.terrestrial.frequency   = 84200000;
        search_table[55].network.terrestrial.frequency   = 85000000;
        search_table[56].network.terrestrial.frequency   = 85800000;
        search_table[57].network.terrestrial.frequency   = 20550000;*/

        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetShortDeliveryDescStepScanParams", 
        "!!!!!PASSING NULL search_table"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetShortDeliveryDescStepScanParams", 
    "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetLongDeliveryDescStepScanParams()
*
*  Description     : Function to prepare the stepscan search table for 
*                    DVBT2 scanning
*
*  Parameters      : [OUT] DELIVERY_DESC *search_table
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetLongDeliveryDescStepScanParams(
                                                    DELIVERY_DESC *search_table)
{
    //UBYTE  count  = 0;
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetLongDeliveryDescStepScanParams", "ENTRY"));

    if(NULL != search_table)
    {
        /* Func to get the freq & bandwidth values */
        status = Test_DVBT2_GetShortDeliveryDescStepScanParams(search_table);
        if(OK == status)
        {

            /****************************** FOR DVBT2 **************************************
            for(count = 0; count < TEST_DVBT2_TOTAL_SEARCH_PARAMS; count++)
            {
                search_table[count].network.t2_terrestrial.plp_id             =;
                search_table[count].network.t2_terrestrial.siso_miso          = 
                search_table[count].network.t2_terrestrial.guard_interval       = 1;
                search_table[count].network.t2_terrestrial.transmission_mode    = 0;
                search_table[count].network.t2_terrestrial.other_frequency_flag = 0;
            }
            ****************************** FOR DVBT2 **************************************/
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetLongDeliveryDescStepScanParams", "!!!!!NULL search_table"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetLongDeliveryDescStepScanParams", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetShortDeliveryDescManualScanParams()
*
*  Description     : Function to prepare the manual scan search table for both 
*                    L1 & L2 DVBT2 scanning
*
*  Parameters      : [OUT] DELIVERY_DESC *search_table
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetShortDeliveryDescManualScanParams(
                                                    DELIVERY_DESC *search_table)
{       
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetShortDeliveryDescManualScanParams", "ENTRY"));

    if(NULL != search_table)
    {
        /****************************** FOR DVBT2 **************************************
        search_table->tag                                = T2_TERRESTRIAL_DELIVERY_TAG;
        search_table->network.t2_terrestrial.plp_id      = DVBT2_PLP_ID_UNKNOWN;
        search_table->network.t2_terrestrial.bandwidth   = 0;
        search_table->network.t2_terrestrial.frequency   = TEST_DVBT2_SIGNALLOCK_FREQ;
        ****************************** FOR DVBT2 **************************************/

        search_table->tag                                      = TERRESTRIAL_DELIVERY_TAG;
        search_table->network.terrestrial.bandwidth            = 0;
        search_table->network.terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
        search_table->network.terrestrial.guard_interval       = 1;
        search_table->network.terrestrial.transmission_mode    = 0;
        search_table->network.terrestrial.other_frequency_flag = 0;
        search_table->network.terrestrial.hierarchy_info       = 0x00;
        search_table->network.terrestrial.code_rate_lo         = 0x03;
        search_table->network.terrestrial.code_rate_hi         = 0x03;
        search_table->network.terrestrial.constellation        = 2;

        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetShortDeliveryDescManualScanParams", 
        "!!!!!PASSING NULL search_table"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetShortDeliveryDescManualScanParams", "EXIT"));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetLongDeliveryDescManualScanParams()
*
*  Description     : Function to prepare the ManualScan search table for 
*                    DVBT2 scanning
*
*  Parameters      : [OUT] DELIVERY_DESC *search_table
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetLongDeliveryDescManualScanParams(
                                                    DELIVERY_DESC *search_table)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetLongDeliveryDescManualScanParams", "ENTRY"));

    if(NULL != search_table)
    {
        /* Func to get the freq & bandwidth values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK == status)
        {
            /****************************** FOR DVBT2 **************************************          
            search_table->network.t2_terrestrial.plp_id               = ;
            search_table->network.t2_terrestrial.siso_miso            = ;
            search_table->network.t2_terrestrial.guard_interval       = 1;
            search_table->network.t2_terrestrial.transmission_mode    = 0;
            search_table->network.t2_terrestrial.other_frequency_flag = 0;
            ****************************** FOR DVBT2 **************************************/
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetLongDeliveryDescManualScanParams", 
        "!!!!!NULL search_table"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetLongDeliveryDescManualScanParams", 
    "EXIT, STATUS=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetDVBTManualScanParams()
*
*  Description     : Function to prepare the ManualScan search table for 
*                    DVBT scanning
*
*  Parameters      : [OUT] DELIVERY_DESC *search_table
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetDVBTManualScanParams(DELIVERY_DESC *search_table)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetDVBTManualScanParams", "ENTRY"));

    if(NULL != search_table)
    {
        /* DVBT Delivery Desc params */
        search_table->tag                                      = TERRESTRIAL_DELIVERY_TAG;
        search_table->network.terrestrial.bandwidth            = 0;
        search_table->network.terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
        search_table->network.terrestrial.guard_interval       = 1;
        search_table->network.terrestrial.transmission_mode    = 0;
        search_table->network.terrestrial.other_frequency_flag = 0;
        search_table->network.terrestrial.hierarchy_info       = 0x00;
        search_table->network.terrestrial.code_rate_lo         = 0x03;
        search_table->network.terrestrial.code_rate_hi         = 0x03;
        search_table->network.terrestrial.constellation        = 2;

        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetDVBTManualScanParams", "!!!!!NULL search_table"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetDVBTManualScanParams", "EXIT, STATUS=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetDeliveryDescParams()
*
*  Description     : Function to get the corresponding search table parameters 
*                    from the testcase-id
*
*  Parameters      : [OUT] DELIVERY_DESC *search_table
*                    [IN]  ULONG         testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetDeliveryDescParams(DELIVERY_DESC *search_table,
                                               ULONG         testcase_id)
{
    STATUS status = NOT_OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetDeliveryDescParams", "ENTRY, TC_ID=[%u]", testcase_id));

    if(NULL != search_table)
    {
        switch(testcase_id)
        {
            case DVBT2_TESTCASE_001:
            {
                 /* Func to perform only L2 step-scan by providing 
                    long delivery desc */
                status = Test_DVBT2_GetLongDeliveryDescStepScanParams
                                                                 (search_table);
            }
            break;

            case DVBT2_TESTCASE_002:
            case DVBT2_TESTCASE_005:
            case DVBT2_TESTCASE_008:
            case DVBT2_TESTCASE_038:
            {
                /* Testcase to perform both L1 & L2 step-scan by assigning 
                   short delivery desc */
                status = Test_DVBT2_GetShortDeliveryDescStepScanParams
                                                                 (search_table);
            }
            break;

            case DVBT2_TESTCASE_003:
            case DVBT2_TESTCASE_010:
            {
                /* Func to perform only L2 manual-scan by providing 
                   long delivery desc */
                status = Test_DVBT2_GetLongDeliveryDescManualScanParams
                                                                 (search_table);
            }
            break;

            case DVBT2_TESTCASE_004:
            case DVBT2_TESTCASE_006:
            case DVBT2_TESTCASE_009:
            case DVBT2_TESTCASE_011:
            case DVBT2_TESTCASE_039:
            {
                /* Testcase to perform both L1 & L2 manual-scan by assigning 
                   short delivery desc */
                status = Test_DVBT2_GetShortDeliveryDescManualScanParams
                                                                 (search_table);
            }
            break;

            default:
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_DVBT2_GetDeliveryDescParams", 
                "!!!!!PLEASE CHECK THE TESTCASE-ID"));
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetDeliveryDescParams", "!!!!!NULL search_table"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetDeliveryDescParams", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_SetNetworkSearchConfig()
*
*  Description     : Function to set the network config parameters for DVBT/DVBT2
*                    Scanning
*
*  Parameters      : [IN] NETWORK_SEARCH_CONFIG *config
*                    [IN] ULONG                  network_id
*                    [IN] UBYTE                  search_tag
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_SetNetworkSearchConfig(
                                               NETWORK_SEARCH_CONFIG *config,
                                               USHORT                network_id,
                                               UBYTE                 search_tag)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_SetNetworkSearchConfig", "ENTRY"));

    do
    {
        if(NULL == config)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_SetNetworkSearchConfig", 
            "!!!!!PASSING NULL 'NETWORK_SEARCH_CONFIG' PARAM"));
            status = NOT_OK;
            break;
        }

        config->tag                                      = HOME_TS_PARAMS_TAG;
        config->type.home_ts_params.home_ts_search_table = NIT;
        config->type.home_ts_params.bat_nit_id           = (USHORT)network_id;
        config->type.home_ts_params.linkage_type         = INVALID_LINKAGE_TYPE;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_SetNetworkSearchConfig", 
        "APISetNetworkSearchConfiguration() CALLED FOR 'HOME_TS_PARAMS_TAG'"));

        /* Set the HOME TS Parameters */
        status = APISetNetworkSearchConfiguration(config);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_SetNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'HOME_TS_PARAMS_TAG', status=[%d]",
            status));
            status = NOT_OK;
            break;
        }

        memset(config, 0, sizeof(NETWORK_SEARCH_CONFIG));
        config->tag                   = STEP_SCAN_TABLES_TAG;
        config->type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_SetNetworkSearchConfig", 
        "APISetNetworkSearchConfiguration() CALLED FOR 'STEP_SCAN_TABLES_TAG'"));

        /* Set the Step Scan config parameters */       
        status = APISetNetworkSearchConfiguration(config);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_SetNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'STEP_SCAN_TABLES_TAG', status=[%d]",
            status));
            status = NOT_OK;
            break;
        }
#if 0
        memset(config, 0, sizeof(NETWORK_SEARCH_CONFIG));
        config->tag = STEP_SCAN_TYPE_TAG;

        if(TERRESTRIAL_DELIVERY_TAG == search_tag)
        {
            config->type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T;
        }
        else
        {
            config->type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_SetNetworkSearchConfig", 
        "APISetNetworkSearchConfiguration() CALLED FOR 'STEP_SCAN_TYPE_TAG'"));

        /* Set the scan type which is DVBT2/DVBT */
        status = APISetNetworkSearchConfiguration(config);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_SetNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'STEP_SCAN_TYPE_TAG', status=[%d]",
            status));
            status = NOT_OK;
            break;
        }
#endif
      
    }while(FALSE);
            

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_SetNetworkSearchConfig", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_HomeNetworkScanning()
*
*  Description     : Function to perform Home network scanning by either Step
*                    Scann or Manual Scan
*
*  Parameters      : [IN] DELIVERY_DESC *search_table
*                    [IN] USHORT        table_entries
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_HomeNetworkScanning(DELIVERY_DESC *search_table,
                                             USHORT        table_entries)
{
    STATUS                status         = NOT_OK;
    ULONG                 network_id     = TEST_DVBT2_NETWORK_ID;
    NETWORK_SEARCH_CONFIG config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_HomeNetworkScanning", "ENTRY"));

    do
    {
        /* API to get the current n/w id */
        status = APIGetNetworkId(&network_id);
        if(OK != status)
        {
            network_id = (ULONG)TEST_DVBT2_NETWORK_ID;
            status = APISetNetworkId((USHORT)network_id);
        }

        /* Function to set the network config values */
        status = Test_DVBT2_SetNetworkSearchConfig(&config, (USHORT)network_id,
                                                   search_table->tag);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_HomeNetworkScanning", 
        "APISetNetworkSearchTable() CALLED"));

        /* API to start the Step Scan search */
        status = APISetNetworkSearchTable(table_entries, search_table);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_HomeNetworkScanning", 
            "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
            break;
        }

        status = OK;
        
    }while(FALSE);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_HomeNetworkScanning", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_OSEventValidation()
*
*  Description     : Function to validate the testcase from the scanning 
*                    OS events & its payload
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_OSEventValidation()
{
    STATUS                     status = NOT_OK;
    PL_SEARCH_MODE_TS_FOUND_EX *ts_found_payload_ex;
    PL_NOTIFY_HOME_TS_FOUND    *home_ts_payload;
    PL_NIT_ACQUIRED_ON_HOME_TS *nit_payload;
    PL_SEARCH_MODE_STOP        *stop_payload;
    ULONG                      o_event;
    OS_PAYLOAD                 payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_OSEventValidation", "ENTRY"));

    do
    {
        /* Local droid func to pend the OS to get the scanning events */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_START, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_START != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation", 
        "<<<<<<EV_NETWORK_SEARCH_MODE_START>>>>>>"));

        /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_PROGRESS' event */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_PROGRESS, 
                                 &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_PROGRESS != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation", 
        "<<<<<<EV_NETWORK_SEARCH_MODE_PROGRESS>>>>>>"));

        /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_TS_FOUND_EX' event */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_TS_FOUND_EX, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_TS_FOUND_EX != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation", 
        "<<<<<<EV_NETWORK_SEARCH_MODE_TS_FOUND_EX>>>>>>"));

        ts_found_payload_ex = (PL_SEARCH_MODE_TS_FOUND_EX *)payload.buffer;
        if((TERRESTRIAL_DELIVERY_TAG != ts_found_payload_ex->found.tag) ||
           (TEST_DVBT2_NETWORK_ID    != ts_found_payload_ex->original_network_id))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSEventValidation", 
            "!!!!!ts_found_payload_ex--FAILED, EXP_TAG&NW=[%u][%u], ACT_TAG&NW=[%u][%u]",
            (UBYTE)TERRESTRIAL_DELIVERY_TAG, 
            (USHORT)TEST_DVBT2_NETWORK_ID, 
            ts_found_payload_ex->found.tag, 
            ts_found_payload_ex->original_network_id));
            break;
        }

        /* To call OSPend to get 'EV_NEW_CHANNEL_DEFINITION' event */
        Test_DVBT2_OSQPend(EV_NEW_CHANNEL_DEFINITION, &o_event, &payload);
        if(EV_NEW_CHANNEL_DEFINITION != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation", 
        "<<<<<<EV_NEW_CHANNEL_DEFINITION>>>>>>"));

        /* To call OSPend to get 'EV_NOTIFY_HOME_TS_FOUND' event */
        Test_DVBT2_OSQPend(EV_NOTIFY_HOME_TS_FOUND, &o_event, &payload);
        if(EV_NOTIFY_HOME_TS_FOUND != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation", 
        "<<<<<<EV_NOTIFY_HOME_TS_FOUND>>>>>>"));

        home_ts_payload = (PL_NOTIFY_HOME_TS_FOUND *)payload.buffer;
        if(TEST_DVBT2_NETWORK_ID != home_ts_payload->original_network_id)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSEventValidation", 
            "!!!!!home_ts_payload--FAILED, EXP_NW&TS=[%u][%u], ACT_NW&TS=[%u][%u]",
            (USHORT)TEST_DVBT2_NETWORK_ID, 
            (USHORT)TEST_DVBT2_HOME_TS_ID, 
            home_ts_payload->original_network_id, 
            home_ts_payload->transport_stream_id));
            break;
        }

        /* To call OSPend to get 'EV_NIT_ACQUIRED_ON_HOME_TS' event */
        Test_DVBT2_OSQPend(EV_NIT_ACQUIRED_ON_HOME_TS, &o_event, &payload);
        if(EV_NIT_ACQUIRED_ON_HOME_TS != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation", 
        "<<<<<<EV_NIT_ACQUIRED_ON_HOME_TS>>>>>>"));

        nit_payload = (PL_NIT_ACQUIRED_ON_HOME_TS *)payload.buffer;
        if((TEST_DVBT2_NETWORK_ID != nit_payload->network_id) ||
           (0 == nit_payload->number_of_new_transports))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSEventValidation", 
            "!!!!!nit_payload--FAILED, NW_ID=[%u]!=[%u], NO+OF+TS=[%u]",
            nit_payload->network_id, 
            (USHORT)TEST_DVBT2_NETWORK_ID, 
            nit_payload->number_of_new_transports));
            break;
        }

        /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event) 
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_OSEventValidation",
        "<<<<<<EV_NETWORK_SEARCH_MODE_STOP>>>>>>"));

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_OSEventValidation", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]",
            stop_payload->tsTotal));
            break;
        }

        status = OK;
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_OSEventValidation", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetAndCompareDeliveryDesc()
*
*  Description     : Function to get the delivery desc to validate the testcase
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetAndCompareDeliveryDesc()
{
    STATUS          status          = NOT_OK;
    ULONG           num_of_del_desc = 0;
    DELIVERY_DESC   *delivery_desc  = {0};
    UBYTE           count           = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetAndCompareDeliveryDesc", "ENTRY"));

    do
    {
        /* API to get the number of delivery decs supporting */
        status = APIGetNumberOfDeliveryDescriptors((USHORT)TEST_DVBT2_NETWORK_ID, 
                                                   TERRESTRIAL_DELIVERY_TAG,
                                                   &num_of_del_desc);
        if((OK != status) || (0 == num_of_del_desc))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDesc", 
            "APIGetNumberOfDeliveryDescriptors()---FAILED, STATUS=[%u], NUM-OF-DEL-DESC=[%u]", 
            status, num_of_del_desc));
            break;
        }

        delivery_desc = (DELIVERY_DESC *) APIMalloc(sizeof(DELIVERY_DESC) * 
                                                    num_of_del_desc);
        if(NULL == delivery_desc)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDesc", 
            "!!!!!MEMORY ALLOCATION FAILED, delivery_desc"));
            status = NOT_OK;
            break;
        }

        memset(delivery_desc, 0, (sizeof(DELIVERY_DESC) * num_of_del_desc));

        for(count = 0; count < num_of_del_desc; count++)
        {
            delivery_desc[count].tag = TERRESTRIAL_DELIVERY_TAG;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_GetAndCompareDeliveryDesc", 
        "APIGetDeliveryDescriptors() CALLED"));

        /* API to get the Delivery Desc values */
        status = APIGetDeliveryDescriptors((USHORT)TEST_DVBT2_NETWORK_ID, 
                                           delivery_desc, 
                                           (UBYTE *)&num_of_del_desc);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDesc", 
            "APIGetNumberOfDeliveryDescriptors()---DOESNT RETURN 'OK', STATUS=[%u]", 
            status));
            break;
        }

		status = NOT_OK;

        for(count = 0; count < num_of_del_desc; count++)
        {
            /* Check for HOME TS locking freq */
            if(delivery_desc[count].network.terrestrial.frequency == TEST_DVBT2_SIGNALLOCK_FREQ)
            {
                status = OK;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDesc", 
            "delivery_desc params ==> FREQ=[%u], B/W=[%u]", 
            delivery_desc[count].network.terrestrial.frequency,
            delivery_desc[count].network.terrestrial.bandwidth));
        }
        
    }while(FALSE);

    if(NULL != delivery_desc)
    {
        APIFree(delivery_desc);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetAndCompareDeliveryDesc", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_GetAndCompareDeliveryDescByXCon()
*
*  Description     : Function to get the delivery desc by the xconnection 
*                    & service ref
*
*  Parameters      : [IN] SERVICE_REF  *service_ref
*                    [IN] XCONNECTION  xcon
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_GetAndCompareDeliveryDescByXCon(SERVICE_REF *service_ref, 
                                                         XCONNECTION xcon)
{
    STATUS        status = NOT_OK;
    DELIVERY_DESC delivery_desc;
    DELIVERY_DESC xcon_del_desc;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_GetAndCompareDeliveryDescByXCon", "ENRTY"));

    do
    {
        delivery_desc.tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;

        /* API to get the delivery desc using service ref */
        status = APIGetDeliveryDescriptor(service_ref, &delivery_desc);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDescByXCon", 
            "!!!!!APIGetDeliveryDescriptor---STATUS=[%u]", status));
            status = NOT_OK;
            break;
        }

        /* API to get the delivery desc by xcon value */
        status = APIGetDeliveryDescByXconnection(&xcon_del_desc, xcon);
        if((OK != status) || (TERRESTRIAL_DELIVERY_TAG != xcon_del_desc.tag))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDescByXCon", 
            "!!!!!APIGetDeliveryDescByXconnection---FAILED, STATUS=[%d], EXP+TAG=[%u] ACT+TAG=[%u]",
            status, (UBYTE)TERRESTRIAL_DELIVERY_TAG, xcon_del_desc.tag));
            status = NOT_OK;
            break;
        }

        if((delivery_desc.network.terrestrial.frequency != xcon_del_desc.network.terrestrial.frequency) ||
           (delivery_desc.network.terrestrial.bandwidth != xcon_del_desc.network.terrestrial.bandwidth))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_DVBT2_GetAndCompareDeliveryDescByXCon", 
            "!!!!!COMPARISION FAILED, frequency==>[%u][%u], bandwidth==>[%u][%u]",
            delivery_desc.network.terrestrial.frequency,
            xcon_del_desc.network.terrestrial.frequency,
            delivery_desc.network.terrestrial.bandwidth,
            xcon_del_desc.network.terrestrial.bandwidth));
            status = NOT_OK;
        }
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_GetAndCompareDeliveryDescByXCon", "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_TuneAndValidateService()
*
*  Description     : Function to tune to the service & check the service status
*                    and get & compare the delivery descriptor from the tuned 
*                    service
*
*  Parameters      : [IN] SERVICE_REF *service_ref
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_TuneAndValidateService(SERVICE_REF *service_ref)
{
    STATUS         status     = NOT_OK;
    STATUS         ret_status = NOT_OK;
    SERVICE_REF    service;
    SERVICE_STATUS service_status;
    XCONNECTION    xconnection;
    USHORT         ch_no;
    
    if(NULL != service_ref)
    {
        /* condition check for tune to only differetnt TS service */
        if(service_ref->transport_stream_id == f_test_dvbt2_prev_ts)
        {
            ret_status = OK;
        }
        else
        {
            do
            {
                /* Get the Psuedo Ch-no by passing service_ref  */
                status = APIServiceRefToPseudoCh(service_ref,
                                                 &ch_no, BAT);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_DVBT2_TuneAndValidateService", 
                    "!!!!!APIServiceRefToPseudoCh---FAILED, status=[%d], service_ref=[%u:%u:%u], ch_no=[%u]",
                    status, service_ref->original_network_id, 
                            service_ref->transport_stream_id, 
                            service_ref->service_id, ch_no));
                     break;
                }

                if(ch_no > 100)
                {
                    ret_status = OK;
                    break;
                }

                printf("----------------------------------------------------------------------------------------------------------------------------------------------------\n");
                
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_DVBT2_TuneAndValidateService", 
                "<<<TUNING CALLED>>> service_ref=[%u:%u:%u], ch_no=[%u]",
                service_ref->original_network_id, 
                service_ref->transport_stream_id, 
                service_ref->service_id, ch_no));

                /* Function to tune to the service */
                status = DROID_Channel_Tune(ch_no);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_DVBT2_TuneAndValidateService", 
                    "!!!!!DROID_Channel_Tune---TUNING FAILED, status=[%d], TS_ID=[%u], CH_NO=[%u]",
                    status, service_ref->transport_stream_id, ch_no));
                    break;
                }
                
                f_test_dvbt2_prev_ts = service_ref->transport_stream_id;
                OSTimeDly(300);

                /* Get the xcon value for the live viewing service */
                status = APIGetXConnectionByType(&xconnection, 
                                                 XCONNTYPE_LIVE_VIEWING);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_DVBT2_TuneAndValidateService", 
                    "!!!!!APIGetXConnectionByType---FAILED, status=[%d]",
                    status));
                    break;
                }

                /* Get the DeliveryDesc to the currently tuned service */
                status = Test_DVBT2_GetAndCompareDeliveryDescByXCon(service_ref, 
                                                                   xconnection);
                if(OK != status)
                {
                    break;
                }

                /* Get the service_ref & service status for the live viewing 
                   xcon to validate where service tuned properly or not */
                status = APICurrentServiceStatus(&service, &service_status, 
                                                 xconnection);
                if(OK != status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_DVBT2_TuneAndValidateService", 
                    "!!!!!APICurrentServiceStatus---FAILED, status=[%d]",
                    status));
                    break;
                }

                /* Compare the service_ref values & check the service status */
                if((service.service_id          == service_ref->service_id)          &&
                   (service.original_network_id == service_ref->original_network_id) &&
                   (service.transport_stream_id == service_ref->transport_stream_id) &&
                   (service_status == SS_SERVICE_RUNNING))
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_DVBT2_TuneAndValidateService", 
                    "<<<SERVICE TUNED SUCCESSFULLY>>>"));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_DVBT2_TuneAndValidateService", 
                    "!!!!!SERVICE IS NOT TUNED, SER_REF==>[%u:%u:%u]!=[%u:%u:%u], status=[%u]!=[%u]",
                    service.service_id, service.original_network_id, service.transport_stream_id,
                    service_ref->service_id, service_ref->original_network_id, service_ref->transport_stream_id,
                    service_status, SS_SERVICE_RUNNING));
                    //status = NOT_OK;
                    //break;
                }

                printf("----------------------------------------------------------------------------------------------------------------------------------------------------\n");

            }while(0);
            
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_TuneAndValidateService", 
        "!!!!!PASSING NULL service_ref"));
    }

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_DVBT2_ServiceTuneFromBouquetSerRef()
*
*  Description     : Function to prepare the service list from the bouquet & Tune 
*                    to the various TS services
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_DVBT2_ServiceTuneFromBouquetSerRef()
{
    USHORT         bouquet_id;
    STATUS         status        = NOT_OK;
    USHORT         count         = 0;
    SERVICE_REF    service_ref;
    USHORT         service_count = 0;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_DVBT2_ServiceTuneFromBouquetSerRef", "ENTRY"));
    
    /* function to get the bouquet-id */
    bouquet_id = (USHORT)DBM_GetBouquetId();

    /* API to get the service count using the bouquet id */
    status = APINumBouquetServices(ST_ALL_TYPES, bouquet_id, &service_count);
    if((OK == status) && (0 != service_count))
    {   
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_ServiceTuneFromBouquetSerRef", 
        "APINumBouquetServices, NO+OF+SERVICES=[%u]", service_count));
        
        for(count = 0; count < service_count; count++)
        {
            /* Get service-ref for all the services present in BAT */
            status = APIBouquetServiceRef(ST_ALL_TYPES, bouquet_id,
                                          count, &service_ref);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_DVBT2_ServiceTuneFromBouquetSerRef", 
                "!!!!!APIBouquetServiceRef---FAILED, status=[%d]", status));
                 break;
            }

            /* func to tune to the service & validate for its desc values & 
               the service status */
            status = Test_DVBT2_TuneAndValidateService(&service_ref);
            if(OK != status)
            {
                break;
            }
        }
        f_test_dvbt2_prev_ts = TEST_DVBT2_INVALID_ENTRY;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_DVBT2_ServiceTuneFromBouquetSerRef", 
        "!!!!!APINumBouquetServices---FAILED, status=[%d], service_count=[%u]",
        status, service_count));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_DVBT2_ServiceTuneFromBouquetSerRef", "EXIT, STATUS=[%u]", status));

    return(status);
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */

/*******************************************************************************
*
*  Function Name   : DVBT2_001_HomeNetworkScanAndTuneDiffTSServices()
*
*  Description     : Testcase to perform home network scan (Step/Manual) & Tuning 
*                    to the various transponder services
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetDeliveryDescParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Pend the OS to get the scanning events using
*                      Test_DVBT2_OSEventValidation()
*                    4)Get the service list & tune to the various TS services
*                      using Test_DVBT2_ServiceTuneFromBouquetSerRef()
*                    5)Get & Compare the delivery Desc values using the func
*                      Test_DVBT2_GetAndCompareDeliveryDesc()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_001_HomeNetworkScanAndTuneDiffTSServices(ULONG testcase_id)
{
    STATUS          status          = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    USHORT          table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    DELIVERY_DESC   *search_table;
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_001_HomeNetworkScanAndTuneDiffTSServices", 
    "ENTRY, TC=[%u]", testcase_id));

    if((testcase_id == DVBT2_TESTCASE_003) ||
       (testcase_id == DVBT2_TESTCASE_004))
    {
        /* No.of table entries for manual scan */
        table_entries = 1;
    }

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_001_HomeNetworkScanAndTuneDiffTSServices", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);

        /* Function to prepare the search table based on the testcase id */
        status = Test_DVBT2_GetDeliveryDescParams(search_table, testcase_id);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, table_entries);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* Function to get the service list from the bouquet &
           to tune to the various TS services */
        status = Test_DVBT2_ServiceTuneFromBouquetSerRef();
        if(OK != status)
        {
            break;
        }

        /* Function to get & compare the delivery desc values */
        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_001_HomeNetworkScanAndTuneDiffTSServices", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* Create the null xconnection for the further scanning */
    Test_DVBT2_CreateNullXconnection();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_001_HomeNetworkScanAndTuneDiffTSServices", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_005_AbortScanWhenSearchInProgress()
*
*  Description     : Testcase to abort the scan when search is in progress
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetDeliveryDescParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Get the 'EV_NETWORK_SEARCH_MODE_PROGRESS or 
*                      EV_NOTIFY_HOME_TS_FOUND' event using Test_DVBT2_OSQPend()
*                    4)Abort the step-scan using APIAbortNetworkSearch()
*                    5)Check for EV_NETWORK_SEARCH_MODE_STOP event after abort  
*                      the scan process
*
*                 [PASS CRITERIA] : TC shall get EV_NETWORK_SEARCH_MODE_STOP
*                      after abort the scan & no. of TS should be '0' in payload
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_005_AbortScanWhenSearchInProgress(ULONG testcase_id)
{
    STATUS           status          = NOT_OK;
    STATUS           ret_status      = NOT_OK;
    DELIVERY_DESC    *search_table;
    UBYTE            table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    PL_SEARCH_MODE_STOP *stop_payload;
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_005_AbortScanWhenSearchInProgress", "ENTRY, TC=[%u]", testcase_id));

    if(testcase_id == DVBT2_TESTCASE_006)
    {
        /* No.of table entries for manual scan */
        table_entries = 1;
    }

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_005_AbortScanWhenSearchInProgress", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);
        
        /* Function to prepare the search table based on the TC id */
        status = Test_DVBT2_GetDeliveryDescParams(search_table, testcase_id);
        if(OK != status)
        {
            break;
        }
        
        /* Local droid Func to initiate the scan process */
        status = Test_DVBT2_HomeNetworkScanning(search_table, table_entries);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_005 == testcase_id)
        {
            /* Function to get the 'EV_NETWORK_SEARCH_MODE_PROGRESS' event */
            Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_PROGRESS, 
                               &o_event, &payload);
            if(EV_NETWORK_SEARCH_MODE_PROGRESS != o_event)
            {
                break;
            }
        }

        /* This testcase is for abort the scan after getting HOME TS */
        if(DVBT2_TESTCASE_006 == testcase_id)
        {
            /* Function to get the 'EV_NOTIFY_HOME_TS_FOUND' event */
            Test_DVBT2_OSQPend(EV_NOTIFY_HOME_TS_FOUND, &o_event, &payload);
            if(EV_NOTIFY_HOME_TS_FOUND != o_event)
            {
                break;
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_005_AbortScanWhenSearchInProgress", 
        "APIAbortNetworkSearch() CALLED"));
        
        /* Abort the step-scan when the search is in progress */
        status = APIAbortNetworkSearch();
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_005_AbortScanWhenSearchInProgress", 
            "!!!!!FAILED---APIAbortNetworkSearch(), STATUS=[%u]", status));
            break;
        }
        
        /* Check for SEARCH_MODE_STOP event after abort the 
           scan process */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event)
        {
            break;
        }

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(((stop_payload->tsTotal == 0) && (DVBT2_TESTCASE_005 == testcase_id))
        || ((stop_payload->tsTotal != 0) && (DVBT2_TESTCASE_006 == testcase_id)))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_005_AbortScanWhenSearchInProgress", 
            "<<<<TESTCASE PASSED>>>>, TsTotal=[%u]", stop_payload->tsTotal));
            
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_005_AbortScanWhenSearchInProgress", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]", stop_payload->tsTotal));
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* Free the allocated memory */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_005_AbortScanWhenSearchInProgress", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_007_AbortHomeNetworkScanAfterSearch()
*
*  Description     : Testcase to abort the scan after search has completed
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Get the 'EV_NETWORK_SEARCH_MODE_STOP' event using
*                      Test_DVBT2_OSQPend()
*                    4)Try to abort the scan using APIAbortNetworkSearch()
*
*                 [PASS CRITERIA] : step-4 shall return the status 
*                                   NETWORK_SEARCH_NOT_IN_PROGRESS
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_007_AbortHomeNetworkScanAfterSearch()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_007_AbortHomeNetworkScanAfterSearch", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_007_AbortHomeNetworkScanAfterSearch", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));
        
        /* Function to prepare the short desc search table for scanning */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Local droid Func to initiate the scan process */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }
        
        /* Local droid func to pend the OS to get the 
           scanning events */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_007_AbortHomeNetworkScanAfterSearch", 
        "APIAbortNetworkSearch() CALLED AFTER N/W SEARCH"));
        
        /* Abort the step-scan after the scan completed */
        status = APIAbortNetworkSearch();
        if(NETWORK_SEARCH_NOT_IN_PROGRESS == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_007_AbortHomeNetworkScanAfterSearch", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        else
        {           
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_007_AbortHomeNetworkScanAfterSearch", 
            "!!!!!FAILED---APIAbortNetworkSearch() DOESNT RETURN 'NETWORK_SEARCH_NOT_IN_PROGRESS'"));
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* Free the allocated memory */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_007_AbortHomeNetworkScanAfterSearch",  
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_008_PerformHomeNetworkScanTwice()
*
*  Description     : Testcase to perform home-network scan twice when previous 
*                    search in progress 
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetDeliveryDescParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Get the 'EV_NETWORK_SEARCH_MODE_PROGRESS or 
*                      EV_NOTIFY_HOME_TS_FOUND' event using Test_DVBT2_OSQPend()
*                    4)Again start the scan using APISetNetworkSearchTable()
*
*                 [PASS CRITERIA] : Step-4 shall return the status 
*                                   SEARCH_IN_PROGRESS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_008_PerformHomeNetworkScanTwice(ULONG testcase_id)
{
    STATUS          status          = NOT_OK;
    STATUS          exp_status      = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    DELIVERY_DESC   *search_table;
    UBYTE           table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_008_PerformHomeNetworkScanTwice", "ENTRY, TC=[%u]", testcase_id));

    if(testcase_id == DVBT2_TESTCASE_009)
    {
        /* No.of table entries for manual scan */
        table_entries = 1;
    }
        
    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_008_PerformHomeNetworkScanTwice", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);
        
        /*Function to prepare the search table based on the TC id for scanning*/
        status = Test_DVBT2_GetDeliveryDescParams(search_table, testcase_id);
        if(OK != status)
        {
            break;
        }
        
        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, table_entries);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_008 == testcase_id)
        {
            /* Function to get the OS event 'EV_NETWORK_SEARCH_MODE_PROGRESS' */
            Test_DVBT2_OSQPend((ULONG)EV_NETWORK_SEARCH_MODE_PROGRESS, 
                               &o_event, &payload);
            if((ULONG)EV_NETWORK_SEARCH_MODE_PROGRESS != o_event)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_008_PerformHomeNetworkScanTwice", 
                "!!!!!Test_DVBT2_OSQPend() FAILED FOR 'EV_NETWORK_SEARCH_MODE_PROGRESS'"));
                break;
            }

            exp_status = (STATUS)SEARCH_IN_PROGRESS;
        }
        else
        {
            /* Function to get the OS event 'EV_NOTIFY_HOME_TS_FOUND' */
            Test_DVBT2_OSQPend((ULONG)EV_NOTIFY_HOME_TS_FOUND, &o_event, &payload);
            if((ULONG)EV_NOTIFY_HOME_TS_FOUND != o_event)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_008_PerformHomeNetworkScanTwice", 
                "!!!!!Test_DVBT2_OSQPend() FAILED FOR 'EV_NOTIFY_HOME_TS_FOUND'"));
                break;
            }

            exp_status = ERROR;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_008_PerformHomeNetworkScanTwice", 
        "APISetNetworkSearchTable() CALLED AGAIN WHEN PREVIOUS SEARCH IS IN PROGRESS"));

        /* Start the Step Scan when previous search is in progress */
        status = APISetNetworkSearchTable(1, search_table);
        if(exp_status == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_008_PerformHomeNetworkScanTwice", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_008_PerformHomeNetworkScanTwice", 
            "!!!!!APISetNetworkSearchTable---FAILED, EXP_STATUS=[%u] ACT_STATUS=[%u]",
            exp_status, status));
        }

		Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
                
    }while(0);

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    if(NULL != search_table)
    {
        /* Free the allocated memory */
        APIFree(search_table);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_008_PerformHomeNetworkScanTwice", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_010_RepeatHomeNetworkScanAfterFinish()
*
*  Description     : Testcase to repeat the home network scan again
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetDeliveryDescParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*                    4)Again start the scanning using 
*                      Test_DVBT2_HomeNetworkScanning()
*                    5)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_010_RepeatHomeNetworkScanAfterFinish(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_010_RepeatHomeNetworkScanAfterFinish", "ENTRY, TC=[%u]", testcase_id));
        
    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_010_RepeatHomeNetworkScanAfterFinish", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));
        
        /* Function to prepare the search table based on the TC id for scanning*/
        status = Test_DVBT2_GetDeliveryDescParams(search_table, testcase_id);
        if(OK != status)
        {
            break;
        }
        
        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OS events */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_010_RepeatHomeNetworkScanAfterFinish", 
        "REPEATING THE HOME NW SCAN AGAIN"));
        
        /* Again start the scanning */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Again verify the OS events */
        status = Test_DVBT2_OSEventValidation();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_010_RepeatHomeNetworkScanAfterFinish", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
                
    }while(0);

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    if(NULL != search_table)
    {
        /* Free the allocated memory */
        APIFree(search_table);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_010_RepeatHomeNetworkScanAfterFinish", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_012_HomeNetworkScanInStandByMode()
*
*  Description     : Testcase to perform complete home network scan in 
*                    STANDBY mode
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescStepScanParams()
*                    2)Set standby mode using APISetStandby(STANDBY_MODE)
*                    3)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    4)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*                    5)Revert back to normal mode using 
*                      APISetStandby(NORMAL_MODE)
*                    6)Get the service list & tune to the various TS services
*                      using Test_DVBT2_ServiceTuneFromBouquetSerRef()
*                    7)Get & Compare the delivery Desc values using the func
*                      Test_DVBT2_GetAndCompareDeliveryDesc()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_012_HomeNetworkScanInStandByMode()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    USHORT                  table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_012_HomeNetworkScanInStandByMode", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_012_HomeNetworkScanInStandByMode", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);
        
        /* Function to prepare the short desc search table */
        status = Test_DVBT2_GetShortDeliveryDescStepScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_012_HomeNetworkScanInStandByMode", 
        "APISetStandby(STANDBY_MODE) CALLED BEFORE SCANNING"));
        
        /* Set standby mode */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_012_HomeNetworkScanInStandByMode", 
            "!!!!!FAILED---APISetStandby(STANDBY_MODE), status=[%u]", status));
            break;
        }
        
        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, table_entries);
        if(OK != status)
        {
            APISetStandby(NORMAL_MODE);
            break;
        }
        
        /* Function to validate the testcase based on the OSEvents*/
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            APISetStandby(NORMAL_MODE);
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_012_HomeNetworkScanInStandByMode", 
        "APISetStandby(NORMAL_MODE) CALLED AFTER SCANNING"));

        /* Revert back to normal mode */
        status = APISetStandby(NORMAL_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_012_HomeNetworkScanInStandByMode", 
            "!!!!!FAILED---APISetStandby(NORMAL_MODE), status=[%u]", status));
        }
        
        /* Function to get the service list from the bouquet &
           to tune to the various TS services */
        status = Test_DVBT2_ServiceTuneFromBouquetSerRef();
        if(OK != status)
        {
            break;
        }
        
        /* Function to get & compare the delivery 
           desc values */
        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_012_HomeNetworkScanInStandByMode", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }

    }while(0);

    if(NULL != search_table)
    {
        /* Free the allocated memory */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* function to create the NULL xconnection */
    Test_DVBT2_CreateNullXconnection();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_012_HomeNetworkScanInStandByMode", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_013_StandByModeWhenSearchInProgress()
*
*  Description     : Goto standby mode when the search is in progress
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Get the 'EV_NETWORK_SEARCH_MODE_PROGRESS' event using
*                      Test_DVBT2_OSQPend()
*                    4)Set standby mode using APISetStandby(STANDBY_MODE)
*                    5)Get the 'EV_NOTIFY_HOME_TS_FOUND' event using
*                      Test_DVBT2_OSQPend() & verify its payload
*                    6)Revert back to normal mode using 
*                      APISetStandby(NORMAL_MODE)
*
*                 [PASS CRITERIA] : All steps shall return the status OK &
*                       n/w id & TS id shall match in the homeTs payload
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_013_StandByModeWhenSearchInProgress()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    PL_NOTIFY_HOME_TS_FOUND *home_ts_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;
    PL_SEARCH_MODE_STOP     *stop_payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_013_StandByModeWhenSearchInProgress", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_013_StandByModeWhenSearchInProgress", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));
        
        /* Function to prepare the search table */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }
        
        /* Local droid Func to initiate the scan process */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }
        
        /* Local droid func to pend the OS to get the scanning events */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_PROGRESS, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_PROGRESS != o_event)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_013_StandByModeWhenSearchInProgress", 
        "APISetStandby(STANDBY_MODE) CALLED WHEN SEARCH IS IN PROGRESS"));
        
        /* Set StandBy mode */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_013_StandByModeWhenSearchInProgress", 
            "!!!!!FAILED---APISetStandby(STANDBY_MODE), status=[%u]", 
            status));
            break;
        }
        
        /* Function to validate the testcase based on 
           the OSEvents */
        Test_DVBT2_OSQPend(EV_NOTIFY_HOME_TS_FOUND, &o_event, &payload);
        if(EV_NOTIFY_HOME_TS_FOUND != o_event)
        {
            break;
        }

        home_ts_payload = (PL_NOTIFY_HOME_TS_FOUND *)payload.buffer;
        if((TEST_DVBT2_NETWORK_ID != home_ts_payload->original_network_id) ||
           (TEST_DVBT2_HOME_TS_ID != home_ts_payload->transport_stream_id))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_013_StandByModeWhenSearchInProgress", 
            "!!!!!home_ts_payload--FAILED, EXP_NW&TS=[%u][%u], ACT_NW&TS=[%u][%u]",
            (USHORT)TEST_DVBT2_NETWORK_ID, 
            (USHORT)TEST_DVBT2_HOME_TS_ID, 
            home_ts_payload->original_network_id, 
            home_ts_payload->transport_stream_id));
            break;
        }

        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event)
        {
            break;
        }

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal != 0)
        {
            ret_status = OK;
        }  
        
    }while(0);

    /* Revert back to normal mode */
    status = APISetStandby(NORMAL_MODE);
    if(OK != status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_013_StandByModeWhenSearchInProgress", 
        "!!!!!FAILED---APISetStandby(NORMAL_MODE), status=[%u]", 
        status));
        ret_status = NOT_OK;
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    if(NULL != search_table)
    {
        /* Free the allocated memory */
        APIFree(search_table);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_013_StandByModeWhenSearchInProgress", 
        "<<<<TESTCASE PASSED>>>>"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_013_StandByModeWhenSearchInProgress", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_014_StepScanByFirstAndLastLockingEntries()
*
*  Description     : Testcase to perform DVBT2 step-scanning by passing first/Last
*                    parameter as HomeTS entries
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescStepScanParams()
*                    2)Assign to the First/Last value as signal lock entries 
*                    3)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    4)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_014_StepScanByFirstAndLastLockingEntries(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    UBYTE                   indx            = 0;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_014_StepScanByFirstAndLastLockingEntries", 
    "ENTRY, TC=[%u]", testcase_id));

    if(testcase_id == DVBT2_TESTCASE_015)
    {
        /* last indx of the search table */
        indx = (UBYTE)TEST_DVBT2_TOTAL_SEARCH_PARAMS - 1;
    }

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * 
                                 TEST_DVBT2_TOTAL_SEARCH_PARAMS);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_014_StepScanByFirstAndLastLockingEntries", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * 
                                                TEST_DVBT2_TOTAL_SEARCH_PARAMS);

        //search_table[indx].tag                              = T2_TERRESTRIAL_DELIVERY_TAG;
        //search_table[indx].network.t2_terrestrial.plp_id    = DVBT2_PLP_ID_UNKNOWN;
        //search_table[indx].network.t2_terrestrial.bandwidth = 0;
        //search_table[indx].network.terrestrial.frequency    = TEST_DVBT2_SIGNALLOCK_FREQ;

        search_table[indx].tag                                      = TERRESTRIAL_DELIVERY_TAG;
        search_table[indx].network.terrestrial.guard_interval       = 1;
        search_table[indx].network.terrestrial.transmission_mode    = 0;
        search_table[indx].network.terrestrial.other_frequency_flag = 0;
        search_table[indx].network.terrestrial.hierarchy_info       = 0x00;
        search_table[indx].network.terrestrial.code_rate_lo         = 0x03;
        search_table[indx].network.terrestrial.code_rate_hi         = 0x03;
        search_table[indx].network.terrestrial.constellation        = 2;
        search_table[indx].network.terrestrial.bandwidth            = 0;
        search_table[indx].network.terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 
                                        (USHORT)TEST_DVBT2_TOTAL_SEARCH_PARAMS);
        if(OK != status)
        {
            break;
        }
        
        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_014_StepScanByFirstAndLastLockingEntries", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }       
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_014_StepScanByFirstAndLastLockingEntries", "EXIT, STATUS=[%u]", 
    ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_016_SignalLockByOtherTSParams()
*
*  Description     : Testcase to perform the scanning for OtherTs frequency
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Assign OtheTs entry values & perform home n/w scan
*                      using Test_DVBT2_HomeNetworkScanning()
*                    3)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*                    4)get & compare the delivery desc values using
*                      Test_DVBT2_GetAndCompareDeliveryDesc()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_016_SignalLockByOtherTSParams()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    ULONG                   o_event;
    OS_PAYLOAD              payload;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_016_SignalLockByOtherTSParams", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_016_SignalLockByOtherTSParams", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Other TS freq */
        //search_table->network.t2_terrestrial.frequency  = TEST_DVBT2_OTHER_TS_FREQ;
        search_table->network.terrestrial.frequency  = TEST_DVBT2_OTHER_TS_FREQ;

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* Function to get the service list from the bouquet &
           to tune to the various TS services */
        status = Test_DVBT2_ServiceTuneFromBouquetSerRef();
        if(OK != status)
        {
            break;
        }

        /* Function to get & compare the delivery desc values */
        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_016_SignalLockByOtherTSParams", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }   
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* Create the null xconnection for the further scanning */
    Test_DVBT2_CreateNullXconnection();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_016_SignalLockByOtherTSParams", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_017_Dvbt2ScanningForUnlockFreqs()
*
*  Description     : Testcase to perform the scanning for unlock frequency
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Assign some unlock freq to the search table 
*                    3)Perform the home network scan based on the search_table
*                      descriptors using Test_DVBT2_HomeNetworkScanning()
*                    4)Get the 'EV_NETWORK_SEARCH_MODE_STOP' event using
*                      Test_DVBT2_OSQPend()
*
*                 [PASS CRITERIA] : All steps shall return the status OK &
*                       no. of TS should be '0' in 'EV_NETWORK_SEARCH_MODE_STOP'
*                       payload
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_017_Dvbt2ScanningForUnlockFreqs()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_017_Dvbt2ScanningForUnlockFreqs", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_017_Dvbt2ScanningForUnlockFreqs", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Function to prepare the search table for scanning */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        //search_table->network.t2_terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
        search_table->network.terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on 
           the OSEvents */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(o_event != EV_NETWORK_SEARCH_MODE_STOP)
        {
            break;
        }

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_017_Dvbt2ScanningForUnlockFreqs", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }       
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_017_Dvbt2ScanningForUnlockFreqs", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}




/*******************************************************************************
*
*  Function Name   : DVBT2_018_NormalDvbtManualScanning()
*
*  Description     : Testcase to perform normal DVBT scanning
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetDVBTManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Pend the OS to get the scanning events using
*                      Test_DVBT2_OSEventValidation()
*                    4)Get the service list & tune to the various TS services
*                      using Test_DVBT2_ServiceTuneFromBouquetSerRef()
*                    5)Get & Compare the delivery Desc values using the func
*                      Test_DVBT2_GetAndCompareDeliveryDesc()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_018_NormalDvbtManualScanning()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_018_NormalDvbtManualScanning", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_018_NormalDvbtManualScanning", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Function to get the delivery desc values for DVBT scanning */
        status = Test_DVBT2_GetDVBTManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* Function to get the service list from the bouquet &
           to tune to the various TS services */
        status = Test_DVBT2_ServiceTuneFromBouquetSerRef();
        if(OK != status)
        {
            break;
        }

        /* Function to get & compare the delivery desc values */
        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_018_NormalDvbtManualScanning", "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }           
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* Create the null xconnection for the further scanning */
    Test_DVBT2_CreateNullXconnection();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_018_NormalDvbtManualScanning", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_019_DvbtScanningAfterDvbt2Locked()
*
*  Description     : Testcase to start the DVBT scanning after DVBT2 entry has
*                    locked 
*
*                 [Steps]:
*                   1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                   2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                   3)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*                   4)Again get the search table values for scan using the func
*                      Test_DVBT2_GetDVBTManualScanParams()
*                   5)Again start the scan process for
*                       a) HomeTs freq in DVBT2_TESTCASE_019
*                       b) Invalid freq in DVBT2_TESTCASE_020 
*                       using the droid func Test_DVBT2_HomeNetworkScanning()
*
*                 [PASS CRITERIA] : Test_DVBT2_OSEventValidation shall return 
*                    status OK in DVBT2_TESTCASE_019 & No.Of Ts should be '0'
*                    in DVBT2_TESTCASE_020
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_019_DvbtScanningAfterDvbt2Locked(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_019_DvbtScanningAfterDvbt2Locked", "ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_019_DvbtScanningAfterDvbt2Locked", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_019_DvbtScanningAfterDvbt2Locked", 
        "<<<<DVBT2 SCANNING STARTED>>>>"));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_019_DvbtScanningAfterDvbt2Locked", 
        "<<<<DVBT SCANNING STARTED>>>>"));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetDVBTManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_020 == testcase_id)
        {
            //search_table->network.t2_terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
            search_table->network.terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_020 == testcase_id)
        {
            /* Function to get the network search stop event */
            Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);

            if(o_event == EV_NETWORK_SEARCH_MODE_STOP)
            {
                stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
                ret_status = ((stop_payload->tsTotal == 0) ? OK : NOT_OK);
            }
        }
        else
        {
            /* Function to validate the testcase based on the OSEvents */
            status = Test_DVBT2_OSEventValidation();

            ret_status = ((OK == status) ? OK : NOT_OK);
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_019_DvbtScanningAfterDvbt2Locked", "<<<<TESTCASE PASSED>>>>"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_019_DvbtScanningAfterDvbt2Locked", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_021_Dvbt2ScanningAfterDvbtLocked()
*
*  Description     : Testcase to start the DVBT2 scanning after DVBT entry has 
*                    locked 
*
*                 [Steps]:
*                   1)Get the search table values for scan using the func
*                       Test_DVBT2_GetDVBTManualScanParams()
*                   2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                   3)Validate the scanning based on the OS events using
*                      Test_DVBT2_OSEventValidation()
*                   4)Again get the search table values for scan using the func
*                      Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                   5)Again start the scan process for
*                       a) HomeTs freq in DVBT2_TESTCASE_021
*                       b) Invalid freq in DVBT2_TESTCASE_022 
*                       using the droid func Test_DVBT2_HomeNetworkScanning()
*
*                 [PASS CRITERIA] : Test_DVBT2_OSEventValidation shall return 
*                    status OK in DVBT2_TESTCASE_021 & No.Of Ts should be '0'
*                    in DVBT2_TESTCASE_022
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_021_Dvbt2ScanningAfterDvbtLocked(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_021_Dvbt2ScanningAfterDvbtLocked", "ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_021_Dvbt2ScanningAfterDvbtLocked", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_021_Dvbt2ScanningAfterDvbtLocked", 
        "<<<<DVBT SCANNING STARTED>>>>"));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetDVBTManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_021_Dvbt2ScanningAfterDvbtLocked", 
        "<<<<DVBT2 SCANNING STARTED>>>>"));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_022 == testcase_id)
        {
            //search_table->network.t2_terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
            search_table->network.terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_022 == testcase_id)
        {
            /* Function to validate the testcase based on 
               the OSEvents */
            Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);

            if(o_event == EV_NETWORK_SEARCH_MODE_STOP)
            {
                stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
                ret_status = ((stop_payload->tsTotal == 0) ? OK : NOT_OK);
            }

        }
        else
        {
            /* Function to validate the testcase based on the OSEvents */
            status = Test_DVBT2_OSEventValidation();
            ret_status = ((OK == status) ? OK : NOT_OK);
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_021_Dvbt2ScanningAfterDvbtLocked", "<<<<TESTCASE PASSED>>>>"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_021_Dvbt2ScanningAfterDvbtLocked", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_023_RepeatScanWithHomeTsEntry()
*
*  Description     : Testcase to repeat the scanning with HomeTs entries after 
*                    the scanning by non homeTs entries 
*
*                 [Steps]:
*                   1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                   2)Assign invalid freq to the serach table param
*                   3)Start the scan process for unlock freq using 
*                      Test_DVBT2_HomeNetworkScanning()
*                   4)Get the stop event & check its payload using
*                      Test_DVBT2_OSQPend()
*                   5)Again get the search table values for scan using the func
*                      Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                   6)Again start the scan process  for valid values 
*                      using the droid func Test_DVBT2_HomeNetworkScanning()
*                   7)Validate the testcase based on the OSEvents using 
*                     Test_DVBT2_OSEventValidation()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_023_RepeatScanWithHomeTsEntry()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_023_RepeatScanWithHomeTsEntry", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_023_RepeatScanWithHomeTsEntry", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_023_RepeatScanWithHomeTsEntry", 
        "<<<<DVBT2 SCANNING STARTED FOR NON HOME-TS ENTRY>>>>"));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        //search_table->network.t2_terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
        search_table->network.terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* get the stop event & check its payload */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event)
        {
            break;
        }

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal != 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_023_RepeatScanWithHomeTsEntry", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]", stop_payload->tsTotal));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_023_RepeatScanWithHomeTsEntry", 
        "<<<<DVBT2 SCANNING STARTED FOR HOME TS ENTRY>>>>"));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_023_RepeatScanWithHomeTsEntry", "<<<<TESTCASE PASSED>>>>"));

            ret_status = OK;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_023_RepeatScanWithHomeTsEntry", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_024_ScanForIncompleteNetworkConfigs()
*
*  Description     : Testcase to perform DVBT2 Scanning for incomplete network
*                    configs
*
*                 [Steps]:
*                  1)Get the search table values for scan using
*                    Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                  2)a)DVBT2_TESTCASE_024:-Scan without set HOME_TS_PARAMS_TAG
*                    b)DVBT2_TESTCASE_025:-Scan without set STEP_SCAN_TABLES_TAG
*                    c)DVBT2_TESTCASE_026:-Scan without set STEP_SCAN_TYPE_TAG
*                  3)Start the Step Scan search using APISetNetworkSearchTable()
*                  4)Wait for 'EV_NETWORK_SEARCH_MODE_STOP' event
*
*                 [PASS CRITERIA] :
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_024_ScanForIncompleteNetworkConfigs(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    NETWORK_SEARCH_CONFIG   config;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_024_ScanForIncompleteNetworkConfigs", 
    "ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_024_ScanForIncompleteNetworkConfigs", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_024 != testcase_id)
        {
            memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
            config.tag = HOME_TS_PARAMS_TAG;
            config.type.home_ts_params.home_ts_search_table =  NIT;
            config.type.home_ts_params.bat_nit_id           =  (USHORT)TEST_DVBT2_NETWORK_ID;
            config.type.home_ts_params.linkage_type         =  INVALID_LINKAGE_TYPE;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_024_ScanForIncompleteNetworkConfigs", 
            "APISetNetworkSearchConfiguration() CALLED FOR 'HOME_TS_PARAMS_TAG'"));

            /* Set the HOME TS Parameters */
            status = APISetNetworkSearchConfiguration(&config);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_024_ScanForIncompleteNetworkConfigs", 
                "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'HOME_TS_PARAMS_TAG', status=[%d]",
                status));
                status = NOT_OK;
                break;
            }
        }

        if(DVBT2_TESTCASE_025 != testcase_id)
        {
            memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
            config.tag = STEP_SCAN_TABLES_TAG;
            config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT);

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_024_ScanForIncompleteNetworkConfigs", 
            "APISetNetworkSearchConfiguration() CALLED FOR 'STEP_SCAN_TABLES_TAG'"));

            /* Set the Step Scan config parameters */       
            status = APISetNetworkSearchConfiguration(&config);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_024_ScanForIncompleteNetworkConfigs", 
                "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'STEP_SCAN_TABLES_TAG', status=[%d]",
                status));
                status = NOT_OK;
                break;
            }
        }
#if 0
        if(DVBT2_TESTCASE_026 != testcase_id)
        {
            memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
            config.tag = STEP_SCAN_TYPE_TAG;
            config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_024_ScanForIncompleteNetworkConfigs", 
            "APISetNetworkSearchConfiguration() CALLED FOR 'STEP_SCAN_TYPE_TAG'"));

            status = APISetNetworkSearchConfiguration(&config);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_024_ScanForIncompleteNetworkConfigs", 
                "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'STEP_SCAN_TYPE_TAG', status=[%d]",
                status));
                status = NOT_OK;
                break;
            }
        }
#endif
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_024_ScanForIncompleteNetworkConfigs", 
        "APISetNetworkSearchTable() CALLED"));

        /* API to start the Step Scan search */
        status = APISetNetworkSearchTable(1, search_table);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_024_ScanForIncompleteNetworkConfigs", 
            "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
            break;
        }

        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);

        ret_status = ((o_event == EV_NETWORK_SEARCH_MODE_STOP) ? OK : NOT_OK);

        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_024_ScanForIncompleteNetworkConfigs", "<<<<TESTCASE PASSED>>>>"));
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_024_ScanForIncompleteNetworkConfigs", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_027_ScanForVariousNetworkSearchConfig()
*
*  Description     : Testcase to perform DVBT2 scanning for various types of 
*                    network configs
*
*                 [Steps]:
*                    1)Get the search table values using 
*                      Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Set the network configs for the various i/p values 
*                      using APISetNetworkSearchConfiguration()
*                    3)start the Step Scan search using 
*                      APISetNetworkSearchTable()
*
*                 [PASS CRITERIA] :
*
*  Parameters      : [IN] UBYTE indx - Array index values
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_027_ScanForVariousNetworkSearchConfig(UBYTE indx)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    NETWORK_SEARCH_CONFIG   config;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_027_ScanForVariousNetworkSearchConfig", "ENTRY, INDX=[%u], TC=[%u]", 
    indx, g_test_dvbt2_network_configs[indx].testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_027_ScanForVariousNetworkSearchConfig", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

        config.tag                                      =  HOME_TS_PARAMS_TAG;
        config.type.home_ts_params.home_ts_search_table =  g_test_dvbt2_network_configs[indx].home_ts_search_table;
        config.type.home_ts_params.bat_nit_id           =  g_test_dvbt2_network_configs[indx].table_id;
        config.type.home_ts_params.linkage_type         =  INVALID_LINKAGE_TYPE;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_027_ScanForVariousNetworkSearchConfig", 
        "APISetNetworkSearchConfiguration() CALLED FOR 'HOME_TS_PARAMS_TAG', TABLE=[%u], NIT-ID=[%u]",
        g_test_dvbt2_network_configs[indx].home_ts_search_table, 
        g_test_dvbt2_network_configs[indx].table_id));

        /* Set the HOME TS Parameters */
        status = APISetNetworkSearchConfiguration(&config);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_027_ScanForVariousNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'HOME_TS_PARAMS_TAG', status=[%d]",
            status));
            status = NOT_OK;
            break;
        }
            
        memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

        config.tag                   = STEP_SCAN_TABLES_TAG;
        config.type.step_scan_tables = g_test_dvbt2_network_configs[indx].stepscan_tables;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_027_ScanForVariousNetworkSearchConfig", 
        "APISetNetworkSearchConfiguration() CALLED FOR 'STEP_SCAN_TABLES_TAG', SCAN_TABLE=[%u]",
        g_test_dvbt2_network_configs[indx].stepscan_tables));

        /* Set the Step Scan config parameters */       
        status = APISetNetworkSearchConfiguration(&config);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_027_ScanForVariousNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'STEP_SCAN_TABLES_TAG', status=[%d]",
            status));
            status = NOT_OK;
            break;
        }
#if 0
        memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

        config.tag                   = STEP_SCAN_TYPE_TAG;
        config.type.config_scan_type = g_test_dvbt2_network_configs[indx].scan_type;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_027_ScanForVariousNetworkSearchConfig", 
        "APISetNetworkSearchConfiguration() CALLED FOR 'STEP_SCAN_TYPE_TAG', SCAN_TYPE=[%u]",
        g_test_dvbt2_network_configs[indx].scan_type));

        status = APISetNetworkSearchConfiguration(&config);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_027_ScanForVariousNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR 'STEP_SCAN_TYPE_TAG', status=[%d]",
            status));
            status = NOT_OK;
            break;
        }
#endif
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_027_ScanForVariousNetworkSearchConfig", 
        "APISetNetworkSearchTable() CALLED"));

        /* API to start the Step Scan search */
        status = APISetNetworkSearchTable(1, search_table);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_027_ScanForVariousNetworkSearchConfig", 
            "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
            break;
        }

        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);

        ret_status = ((o_event == EV_NETWORK_SEARCH_MODE_STOP) ? OK : NOT_OK);
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_027_ScanForVariousNetworkSearchConfig", 
        "<<<<TESTCASE PASSED>>>>"));
    }
    
    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_027_ScanForVariousNetworkSearchConfig", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_038_MisMatchTableEntryValues()
*
*  Description     : Scanning by sending mis match in table entry values
*
*                 [Steps]:
*                    1)Get search_table values using 
*                      Test_DVBT2_GetDeliveryDescParams()
*                    2)Set the network configurations using the local droid func
*                      Test_DVBT2_SetNetworkSearchConfig()
*                    3)Start the Step Scan search by assigning mismatch in the 
*                      no. of table values to the APISetNetworkSearchTable()
*                    4)Pend the OS to get the scanning events using the API
*                      Test_DVBT2_OSQPend
*
*                 [PASS CRITERIA] : All steps shall return the status OK & TsToal
*                     should be '0' in the stop payload
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_038_MisMatchInTableEntryValues(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    USHORT                  table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    NETWORK_SEARCH_CONFIG   config;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_038_MisMatchTableEntryValues","ENTRY, TC=[%u]", testcase_id));

    if(testcase_id == DVBT2_TESTCASE_039)
    {
        /* No.of table entries for manual scan */
        table_entries = 1;
    }

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_038_MisMatchTableEntryValues", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetDeliveryDescParams(search_table, testcase_id);
        if(OK != status)
        {
            break;
        }

        if(testcase_id == DVBT2_TESTCASE_039)
        {
            //search_table->network.t2_terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
            search_table->network.terrestrial.frequency = TEST_DVBT2_INVALID_FREQ;
        }

        /* Function to set the network configurations */
        status = Test_DVBT2_SetNetworkSearchConfig(&config, 
                                                   (ULONG)TEST_DVBT2_NETWORK_ID,
                                                   search_table->tag);
        if(OK != status)
        {
            break;
        }

        table_entries = ((testcase_id == DVBT2_TESTCASE_038) 
                          ? 1 : TEST_DVBT2_TOTAL_SEARCH_PARAMS);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_038_MisMatchTableEntryValues", 
        "APISetNetworkSearchTable() CALLED, NO+OF+ENTRIES=[%u]", table_entries));

        /* API to start the Step Scan search */
        status = APISetNetworkSearchTable(table_entries, search_table);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_038_MisMatchTableEntryValues", 
            "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
            break;
        }

        /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event) 
        {
            break;
        }

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_038_MisMatchTableEntryValues", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        } 
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_038_MisMatchTableEntryValues", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]",
            stop_payload->tsTotal));
            break;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_038_MisMatchTableEntryValues", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_040_ScanForVariousSearchTableParams()
*
*  Description     : Scanning by sending various descriptor parameters
*
*                 [Steps]:
*                    1)Assign various types of parameters to the search table
*                    2)Set the network configurations using the droid func 
*                      Test_DVBT2_SetNetworkSearchConfig()
*
*                 [PASS CRITERIA] :
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_040_ScanForVariousSearchTableParams(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    UBYTE                   search_tag;
    DELIVERY_DESC           *search_table;
    NETWORK_SEARCH_CONFIG   config;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_040_ScanForVariousSearchTableParams","ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_040_ScanForVariousSearchTableParams", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Testcase to search for 'T2_TERRESTRIAL_DELIVERY_TAG' by set the
           'TERRESTRIAL_DELIVERY_TAG' n/w config */
        if(DVBT2_TESTCASE_040 == testcase_id)
        {
#if 0
            search_table->tag                                         = T2_TERRESTRIAL_DELIVERY_TAG;
            search_table->network.t2_terrestrial.plp_id               = DVBT2_PLP_ID_UNKNOWN;
            search_table->network.t2_terrestrial.bandwidth            = 0;
            search_table->network.t2_terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
#endif
        }

        /* Testcase to search for 'TERRESTRIAL_DELIVERY_TAG' by set the
           'T2_TERRESTRIAL_DELIVERY_TAG' n/w config */
        if(DVBT2_TESTCASE_041 == testcase_id)
        {
            search_table->tag                                         = TERRESTRIAL_DELIVERY_TAG;
            search_table->network.terrestrial.bandwidth               = 0;
            search_table->network.terrestrial.frequency               = TEST_DVBT2_SIGNALLOCK_FREQ;
            search_table->network.terrestrial.guard_interval          = 1;
            search_table->network.terrestrial.transmission_mode       = 0;
            search_table->network.terrestrial.other_frequency_flag    = 0;
            search_table->network.terrestrial.hierarchy_info          = 0x00;
            search_table->network.terrestrial.code_rate_lo            = 0x03;
            search_table->network.terrestrial.code_rate_hi            = 0x03;
            search_table->network.terrestrial.constellation           = 2;
        }

        /* Testcase to search for other source delivery tag */
        if(DVBT2_TESTCASE_042 == testcase_id)
        {
            /*search_table->tag                                       = SATELLITE_DELIVERY_TAG;
            search_table->network.t2_terrestrial.plp_id               = DVBT2_PLP_ID_UNKNOWN;
            search_table->network.t2_terrestrial.bandwidth            = 0;
            search_table->network.t2_terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
            search_table->network.t2_terrestrial.siso_miso            = ;
            search_table->network.t2_terrestrial.guard_interval       = 1;
            search_table->network.t2_terrestrial.transmission_mode    = 0;
            search_table->network.t2_terrestrial.other_frequency_flag = 0;*/

            search_table->tag                                       = SATELLITE_DELIVERY_TAG;
            search_table->network.terrestrial.bandwidth             = 0;
            search_table->network.terrestrial.frequency             = TEST_DVBT2_SIGNALLOCK_FREQ;
            search_table->network.terrestrial.guard_interval        = 1;
            search_table->network.terrestrial.transmission_mode     = 0;
            search_table->network.terrestrial.other_frequency_flag  = 0;
            search_table->network.terrestrial.hierarchy_info        = 0x00;
            search_table->network.terrestrial.code_rate_lo          = 0x03;
            search_table->network.terrestrial.code_rate_hi          = 0x03;
            search_table->network.terrestrial.constellation         = 2;
        }

        /* Testcase to search for other invalid source delivery tag */
        if(DVBT2_TESTCASE_043 == testcase_id)
        {
            /*search_table->tag                                       = TEST_DVBT2_INVALID_ENTRY;
            search_table->network.t2_terrestrial.plp_id               = DVBT2_PLP_ID_UNKNOWN;
            search_table->network.t2_terrestrial.bandwidth            = 0;
            search_table->network.t2_terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
            search_table->network.t2_terrestrial.siso_miso            = ;
            search_table->network.t2_terrestrial.guard_interval       = 1;
            search_table->network.t2_terrestrial.transmission_mode    = 0;
            search_table->network.t2_terrestrial.other_frequency_flag = 0;*/

            search_table->tag                                       = TEST_DVBT2_INVALID_ENTRY;
            search_table->network.terrestrial.bandwidth             = 0;
            search_table->network.terrestrial.frequency             = TEST_DVBT2_SIGNALLOCK_FREQ;
            search_table->network.terrestrial.guard_interval        = 1;
            search_table->network.terrestrial.transmission_mode     = 0;
            search_table->network.terrestrial.other_frequency_flag  = 0;
            search_table->network.terrestrial.hierarchy_info        = 0x00;
            search_table->network.terrestrial.code_rate_lo          = 0x03;
            search_table->network.terrestrial.code_rate_hi          = 0x03;
            search_table->network.terrestrial.constellation         = 2;
        }

        /* Testcase to perform direct L2 scan by assigning the PLP id manually */
        if(DVBT2_TESTCASE_044 == testcase_id)
        {
 //           search_table->tag                                         = T2_TERRESTRIAL_DELIVERY_TAG;
 //           search_table->network.t2_terrestrial.plp_id               = 0;
 //           search_table->network.t2_terrestrial.bandwidth            = 0;
 //           search_table->network.t2_terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
        }

        /* Testcase to perform scan by assign the invalid PLP id */
        if(DVBT2_TESTCASE_045 == testcase_id)
        {
 //         search_table->tag                                         = T2_TERRESTRIAL_DELIVERY_TAG;
 //         search_table->network.t2_terrestrial.plp_id               = TEST_DVBT2_INVALID_ENTRY;
 //         search_table->network.t2_terrestrial.bandwidth            = 0;
 //         search_table->network.t2_terrestrial.frequency            = TEST_DVBT2_SIGNALLOCK_FREQ;
        }

        search_tag = ((DVBT2_TESTCASE_040 == testcase_id) ? 
                       TERRESTRIAL_DELIVERY_TAG : search_table->tag);
        
        /* Function to set the network configurations */
        status = Test_DVBT2_SetNetworkSearchConfig(&config, 
                                                   (ULONG)TEST_DVBT2_NETWORK_ID,
                                                   search_tag);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_040_ScanForVariousSearchTableParams", 
        "APISetNetworkSearchTable() CALLED"));

        /* API to start the Step Scan search */
        status = APISetNetworkSearchTable(1, search_table);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_040_ScanForVariousSearchTableParams", 
            "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
            break;
        }

        if(DVBT2_TESTCASE_041 == testcase_id)
        {
            status = Test_DVBT2_OSEventValidation();
            ret_status = ((OK == status) ? OK : NOT_OK);
        }

        if((DVBT2_TESTCASE_042 == testcase_id) ||
           (DVBT2_TESTCASE_043 == testcase_id))
        {
            /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
            Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
            if(EV_NETWORK_SEARCH_MODE_STOP != o_event) 
            {
                break;
            }

            stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
            if(stop_payload->tsTotal != 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_040_ScanForVariousSearchTableParams", 
                "!!!!!stop_payload--FAILED, TsTotal=[%u]", 
                stop_payload->tsTotal));
                break;
            }

            ret_status = OK;
        }

        if(ret_status == OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_040_ScanForVariousSearchTableParams", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        } 
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_040_ScanForVariousSearchTableParams", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_046_ScanWithoutPassingEntryValues()
*
*  Description     : Testcase to perform DVBT2 scan without sending entry values
*
*                 [Steps]:
*                  1)Set the network configurations using the droid func 
*                    Test_DVBT2_SetNetworkSearchConfig()
*                  2)start the scan process using the API 
*                    APISetNetworkSearchTable()
*                  3)validate the testcase based on the EV_NETWORK_SEARCH_MODE_STOP 
*                    event using Test_DVBT2_OSQPend()
*
*                 [PASS CRITERIA] : All steps shall return the status OK & the 
*                                   no. of TS should be '0' in stop_payload 
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_046_ScanWithoutPassingEntryValues()
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    NETWORK_SEARCH_CONFIG   config;
    PL_SEARCH_MODE_STOP     *stop_payload;
    ULONG                   o_event;
    OS_PAYLOAD              payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_046_ScanWithoutPassingEntryValues", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_046_ScanWithoutPassingEntryValues", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));
        
        /* Function to set the network config values */
        status = Test_DVBT2_SetNetworkSearchConfig(
                                            &config, 
                                            (USHORT)TEST_DVBT2_NETWORK_ID,
                                            (UBYTE)TERRESTRIAL_DELIVERY_TAG);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_046_ScanWithoutPassingEntryValues", 
        "APISetNetworkSearchTable() CALLED"));

        /* API to start the Manual scan search */
        status = APISetNetworkSearchTable(1, search_table);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_046_ScanWithoutPassingEntryValues", 
            "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
            break;
        }
      
        /* Get the network stop event & check its payload */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event)
        {
            break;
        }

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_046_ScanWithoutPassingEntryValues", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_046_ScanWithoutPassingEntryValues", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]",
            stop_payload->tsTotal));
        }

    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_046_ScanWithoutPassingEntryValues", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_047_SetNetworkSearchConfigForInvalidParams()
*
*  Description     : Testacse to scan by set invalid/NULL network search config
*
*                 [Steps]:
*                    1)DVBT2_TESTCASE_047:
*                      Call APISetNetworkSearchConfiguration() for invalid tag
*                      DVBT2_TESTCASE_048:
*                      Call APISetNetworkSearchConfiguration() for NULL config
*
*                 [PASS CRITERIA] : APISetNetworkSearchConfiguration() shall 
*                                   return ILLEGAL_PARAMETER
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_047_SetNetworkSearchConfigForInvalidParams(ULONG testcase_id)
{
    STATUS                 status       = NOT_OK;
    NETWORK_SEARCH_CONFIG  config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_047_SetNetworkSearchConfigForInvalidParams",
    "ENTRY, TC=[%u]", testcase_id));


    if(DVBT2_TESTCASE_047 == testcase_id)
    {
        config.tag                                      =  TEST_DVBT2_INVALID_ENTRY;
        config.type.home_ts_params.home_ts_search_table =  NIT;
        config.type.home_ts_params.bat_nit_id           =  (USHORT)TEST_DVBT2_NETWORK_ID;
        config.type.home_ts_params.linkage_type         =  INVALID_LINKAGE_TYPE;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_047_SetNetworkSearchConfigForInvalidParams", 
        "APISetNetworkSearchConfiguration() CALLED FOR INVALID TAG"));

        /* Set the HOME TS Parameters */
        status = APISetNetworkSearchConfiguration(&config);
        if(ILLEGAL_PARAMETER == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_047_SetNetworkSearchConfigForInvalidParams",
            "<<<<TESTCASE PASSED>>>>"));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_047_SetNetworkSearchConfigForInvalidParams", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR INVALID TAG, status=[%d]",
            status));
            status = NOT_OK;
        }
    }

    if(DVBT2_TESTCASE_048 == testcase_id)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_047_SetNetworkSearchConfigForInvalidParams", 
        "APISetNetworkSearchConfiguration() CALLED FOR NULL CONFIG"));

        /* Set the HOME TS Parameters */
        status = APISetNetworkSearchConfiguration(NULL);
        if(ILLEGAL_PARAMETER == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_047_SetNetworkSearchConfigForInvalidParams", 
            "<<<<TESTCASE PASSED>>>>"));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_047_SetNetworkSearchConfigForInvalidParams", 
            "!!!!!APISetNetworkSearchConfiguration FAILED FOR NULL CONFIG, status=[%d]",
            status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_047_SetNetworkSearchConfigForInvalidParams", 
    "EXIT, STATUS=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_049_NetworkSearchForInvalidParams()
*
*  Description     : Testcase to perform DVBT2 scanning for invalid network 
*                    search table
*
*                 [Steps]:
*                    1)Get search_table parameters using
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)set the network config values using
*                      Test_DVBT2_SetNetworkSearchConfig()
*                    3)DVBT2_TESTCASE_049 : Start the stepscan for '0' table 
*                                       entries using APISetNetworkSearchTable()
*                      DVBT2_TESTCASE_050 : Start the stepscan for NULL search
*                                       table using APISetNetworkSearchTable()
*
*                 [PASS CRITERIA] : APISetNetworkSearchTable shall return the 
*                                   status ILLEGAL_PARAMETER
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_049_NetworkSearchForInvalidParams(ULONG testcase_id)
{
    STATUS                  status          = NOT_OK;
    STATUS                  ret_status      = NOT_OK;
    DELIVERY_DESC           *search_table;
    NETWORK_SEARCH_CONFIG   config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_049_NetworkSearchForInvalidParams", "ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_049_NetworkSearchForInvalidParams", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to set the network config values */
        status = Test_DVBT2_SetNetworkSearchConfig(&config, 
                                                   (ULONG)TEST_DVBT2_NETWORK_ID,
                                                   search_table->tag);
        if(OK != status)
        {
            break;
        }

        if(DVBT2_TESTCASE_049 == testcase_id)
        {
            /* API to start the Step Scan search */
            status = APISetNetworkSearchTable(0, search_table);
            if(ILLEGAL_PARAMETER != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_049_NetworkSearchForInvalidParams", 
                "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
                break;
            }
        }

        if(DVBT2_TESTCASE_050 == testcase_id)
        {
            /* API to start the Step Scan search */
            status = APISetNetworkSearchTable(1, NULL);
            if(ILLEGAL_PARAMETER != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_049_NetworkSearchForInvalidParams", 
                "!!!!!APISetNetworkSearchTable FAILED, STATUS=[%d]", status));
                break;
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_049_NetworkSearchForInvalidParams", "<<<<TESTCASE PASSED>>>>"));
        ret_status = OK;
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_049_NetworkSearchForInvalidParams", "EXIT, STATUS=[%u]", status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_051_CheckNetworkName()
*
*  Description     : Testcase to check the network name after DVBT2 scanning
*
*                 [Steps]:
*                    1)Get the search table values for DVBT2 scanning using
*                      Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Validate the testcase based on the OSEvents using
*                      Test_DVBT2_OSEventValidation()
*                    4)Get the network name using APINetworkName()
*
*                 [PASS CRITERIA] : All steps shall return the status OK & 
*                           the n/w name should be "KTR"
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_051_CheckNetworkName()
{
    STATUS          status          = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    DELIVERY_DESC   *search_table;
    UBYTE           *network_name;
    UBYTE           nw_name_length  = 50; /* To get max 50 chars of n/w name */
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_051_CheckNetworkName", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_051_CheckNetworkName", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Func to perform only L2 manual-scan by providing 
           long delivery desc */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        network_name = (UBYTE *)APIMalloc(nw_name_length);
        if(NULL == network_name)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_051_CheckNetworkName", 
            "!!!!!MEMORY ALLOCATION FAILED, network_name"));
            break;
        }

        memset(network_name, 0, nw_name_length);

        /* API to get the network name for max 50 chars */
        status = APINetworkName(network_name, nw_name_length);
        if((OK == status) && 
            (!strcmp((char *)TEST_DVBT2_NETWORK_NAME, (char *)network_name)))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_051_CheckNetworkName", "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_051_CheckNetworkName", 
            "!!!!!TESTCASE FAILED, STATUS=[%u], EXP+NW+NAME=[%s], ACT+NW+NAME=[%s]",
            status, (char *)TEST_DVBT2_NETWORK_NAME, network_name));
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    if(NULL != network_name)
    {
        /* API to free the allocated memory to network_name */
        APIFree(network_name);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_051_CheckNetworkName", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_052_CheckTunerStatus()
*
*  Description     : Testcase to check tuner status after DVBT/DVBT2 scanning.
*
*                 [Steps]:
*                    1)Set the search table values for scanning using
*                       if DVBT2_TESTCASE_052 & DVBT2_TESTCASE_053:
*                           Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                       if DVBT2_TESTCASE_054:
*                           Test_DVBT2_GetDVBTManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)validate the testcase based on the OSEvents using
*                      Test_DVBT2_OSEventValidation()
*                    4)Tune to any of the service using DROID_Channel_Tune()
*                    5)Get the tuner status using 
*                       APIGetTunerStatus()/APIGetTunerStatusEx()
*
*                 [PASS CRITERIA] : Tuner status should be TUNER_LOCKED
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_052_CheckTunerStatus(ULONG testcase_id)
{
    STATUS        status        = NOT_OK;
    STATUS        ret_status    = NOT_OK;
    DELIVERY_DESC *search_table;
    DEVICE_NO     device_num    = 0;
    TUNER_STATUS  tuner_status  = TUNER_NOT_USED;
    ULONG         o_event;
    OS_PAYLOAD    payload;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_052_CheckTunerStatus", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_052_CheckTunerStatus", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Get the search table step scan lists */
        if(testcase_id != DVBT2_TESTCASE_054)
        {
            status = Test_DVBT2_GetShortDeliveryDescManualScanParams
                                                       (search_table);
        }
        else
        {
            status = Test_DVBT2_GetDVBTManualScanParams(search_table);
        }

        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table values */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* Tune to any of the service using the droid tuning func */
        status = DROID_Channel_Tune((USHORT)TEST_DVBT2_SERVICE_NUM);
        if(OK != status)
        {
            break;
        }

        if((testcase_id == DVBT2_TESTCASE_052) ||
           (testcase_id == DVBT2_TESTCASE_054))
        {
            status = APIGetTunerStatus(device_num, &tuner_status);
        }
        
        if(testcase_id == DVBT2_TESTCASE_053)
        {
            status = APIGetTunerStatusEx(TERRESTRIAL_FRONTEND, 
                                         device_num, &tuner_status);
        }
        
        if((OK == status) && (TUNER_LOCKED == tuner_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_052_CheckTunerStatus", "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_052_CheckTunerStatus",
            "!!!!!API FAILED, STATUS=[%u], TUNER_STATUS=[%u]", 
            status, tuner_status));
            ret_status = NOT_OK;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* Function to create null xcon */
    Test_DVBT2_CreateNullXconnection();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_052_CheckTunerStatus", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_055_PrepareServiceListFromNIT()
*
*  Description     : Testcase to prepare the service list from NIT table
*
*                 [Steps]:
*                    1)Get search_table parameter for DVBT2 scanning using
*                      Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)validate the testcase based on the OSEvents using
*                      Test_DVBT2_OSQPend()
*                    4)Get the service count present in the NIT using the API
*                      APINumNetworkServices()
*                    5)Get the service_ref for all services in the NIT using
*                        APINetworkServiceRef()
*                    6)Tune to the service & validate by its desc values & 
*                      the service status using the droid func 
*                      Test_DVBT2_TuneAndValidateService()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_055_PrepareServiceListFromNIT()
{
    STATUS        status        = NOT_OK;
    STATUS        ret_status    = NOT_OK;
    USHORT        count         = 0;
    DELIVERY_DESC *search_table;
    SERVICE_REF   service_ref;
    USHORT        service_count = 0;
    ULONG         o_event;
    OS_PAYLOAD    payload;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_055_PrepareServiceListFromNIT", "ENTRY"));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_055_PrepareServiceListFromNIT", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Func to prepare the search table for DVBT2 scanning */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* API to get the no. of services present in the NIT */
        status = APINumNetworkServices(ST_ALL_TYPES,&service_count);
        if((OK != status) || (0 == service_count))
        {   
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_055_PrepareServiceListFromNIT",
            "!!!!!APINumNetworkServices FAILED, STATUS=[%u]", status));
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_055_PrepareServiceListFromNIT", 
        "APINumNetworkServices, NO_OF_SERVICES=[%u]", service_count));
            
        for(count = 0; count < service_count; count++)
        {
            /* Get service-ref for all the services found in NIT */
            status = APINetworkServiceRef(ST_ALL_TYPES, count, &service_ref);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "DVBT2_055_PrepareServiceListFromNIT", 
                "!!!!!APINetworkServiceRef---FAILED, status=[%d], SER_REF=[%u:%u:%u], SER_COUNT=[%u]",
                status, service_ref.original_network_id, 
                        service_ref.transport_stream_id, 
                        service_ref.service_id, 
                        service_count));
                 ret_status = NOT_OK;
                 break;
            }

            /* func to tune to the service & validate by its desc values & 
               the service status */
            status = Test_DVBT2_TuneAndValidateService(&service_ref);
            if(OK != status)
            {
                ret_status = NOT_OK;
                break;
            }
            ret_status = OK;
        }

        f_test_dvbt2_prev_ts = TEST_DVBT2_INVALID_ENTRY;
            
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* Function to create null xcon for further scanning in next TCs */
    Test_DVBT2_CreateNullXconnection();

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_055_PrepareServiceListFromNIT", "<<<<TESTCASE PASSED>>>>"));
        ret_status = OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_055_PrepareServiceListFromNIT", "EXIT, STATUS=[%u]", status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_056_MFNScanning()
*
*  Description     : Testcase to perform MFN Scanning for DVBT2
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescManualScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)Pend the OS to get the scanning events using
*                      Test_DVBT2_OSEventValidation()
*                    4)Call APIGetNumberOfDeliveryDescriptors() to get the number 
*                       of delivery decs supporting for the NIT
*                    5)Call APIGetDeliveryDescriptors() to get the Delivery Desc 
*                       values
*                    6)Again start the scan process for the delivery desc values 
*                      using Test_DVBT2_HomeNetworkScanning()
*                    7)validate the testcase based on the OSEvents using
*                      Test_DVBT2_OSEventValidation()
*                    8)Get the service list & tune to the various TS services
*                      using Test_DVBT2_ServiceTuneFromBouquetSerRef()
*                
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_056_MFNScanning()
{
    STATUS          status          = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    DELIVERY_DESC   *search_table;
    DELIVERY_DESC   *delivery_desc;
    ULONG           num_of_del_desc;
    UBYTE           count;
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_056_MFNScanning", "ENTRY"));
    
    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC));
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_MFNScanning", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC));

        /* Function to get the delivery desc values */
        status = Test_DVBT2_GetShortDeliveryDescManualScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, 1);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* API to get the number of delivery decs supporting for the n/w */
        status = APIGetNumberOfDeliveryDescriptors((USHORT)TEST_DVBT2_NETWORK_ID, 
                                                   TERRESTRIAL_DELIVERY_TAG,
                                                   &num_of_del_desc);
        if((OK != status) || (0 == num_of_del_desc))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_MFNScanning", 
            "APIGetNumberOfDeliveryDescriptors()---FAILED, STATUS=[%u], NUM-OF-DEL-DESC=[%u]", 
            status, num_of_del_desc));

            status = NOT_OK;
            break;
        }

        delivery_desc = (DELIVERY_DESC *) APIMalloc(sizeof(DELIVERY_DESC) * 
                                                    num_of_del_desc);
        if(NULL == delivery_desc)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_MFNScanning", 
            "!!!!!MEMORY ALLOCATION FAILED, delivery_desc"));
            status = NOT_OK;
            break;
        }

        memset(delivery_desc, 0, (sizeof(DELIVERY_DESC) * num_of_del_desc));

        for(count = 0; count < num_of_del_desc; count++)
        {
            delivery_desc[count].tag = TERRESTRIAL_DELIVERY_TAG;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_056_MFNScanning", "APIGetDeliveryDescriptors() CALLED"));

        /* API to get the Delivery Desc values */
        status = APIGetDeliveryDescriptors((USHORT)TEST_DVBT2_NETWORK_ID, 
                                           delivery_desc, 
                                           (UBYTE *)&num_of_del_desc);
        if((OK != status) || (0 == num_of_del_desc))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_MFNScanning", 
            "APIGetNumberOfDeliveryDescriptors()---FAILED, STATUS=[%u], NUM-OF-DEL-DESC=[%u]", 
            status, num_of_del_desc));

            status = NOT_OK;
            break;
        }

         /* Function to perform the home network scanning based on the 
            delivery descriptors */
        status = Test_DVBT2_HomeNetworkScanning(delivery_desc, num_of_del_desc);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase based on the OSEvents */
        status = Test_DVBT2_OSEventValidation();
        if(OK != status)
        {
            break;
        }

        /* Function to get the service list from the bouquet &
           to tune to the various TS services */
        status = Test_DVBT2_ServiceTuneFromBouquetSerRef();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_MFNScanning", "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        APIFree(search_table);
    }

    if(NULL != delivery_desc)
    {
        APIFree(delivery_desc);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    /* Create the null xconnection for the further scanning */
    Test_DVBT2_CreateNullXconnection();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_056_MFNScanning", "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : DVBT2_056_HomeNwScanWithoutSmartCard()
*
*  Description     : Testcase to perform home network scan without smartcard
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescStepScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)DVBT2_TESTCASE_057 : Remove the smartcard before scan is 
*                                           started
*                      DVBT2_TESTCASE_058 : Remove the smartcard while scan is 
*                                           in progress
*                    4)Check the no. of TS found in scanning by stop_payload
*                    5)Get & Compare the delivery Desc values using the func
*                      Test_DVBT2_GetAndCompareDeliveryDesc()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_057_HomeNwScanWithoutSmartCard(ULONG testcase_id)
{
    STATUS          status          = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    USHORT          table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    DELIVERY_DESC   *search_table;
    PL_SEARCH_MODE_STOP *stop_payload;
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_056_HomeNwScanWithoutSmartCard", "ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_HomeNwScanWithoutSmartCard", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);

        if(testcase_id == DVBT2_TESTCASE_057)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_HomeNwScanWithoutSmartCard", 
            "************PLEASE REMOVE SMART CARD****************"));
            OSTimeDly(1000);
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_GetShortDeliveryDescStepScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, table_entries);
        if(OK != status)
        {
            break;
        }

        if(testcase_id == DVBT2_TESTCASE_058)
        {
            /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
            Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_PROGRESS, &o_event, &payload);
            if(EV_NETWORK_SEARCH_MODE_PROGRESS != o_event) 
            {
                break;
            }
        
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_HomeNwScanWithoutSmartCard", 
            "************PLEASE REMOVE SMART CARD****************"));
            OSTimeDly(1000);
        }

        /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event) 
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_056_HomeNwScanWithoutSmartCard",
        "<<<<<<EV_NETWORK_SEARCH_MODE_STOP>>>>>>"));

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_HomeNwScanWithoutSmartCard", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]",
            stop_payload->tsTotal));
            break;
        }

        /* Function to get & compare the delivery desc values */
        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_056_HomeNwScanWithoutSmartCard", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_056_HomeNwScanWithoutSmartCard", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : DVBT2_058_HomeNwScanWithoutRFConnection()
*
*  Description     : Testcase to perform home network scan without RF connection
*
*                 [Steps]:
*                    1)Get the search table values for scan using the func
*                       Test_DVBT2_GetShortDeliveryDescStepScanParams()
*                    2)Initiate the scan process using the droid func 
*                      Test_DVBT2_HomeNetworkScanning()
*                    3)DVBT2_TESTCASE_059 : Remove the RF cable before scan is 
*                                           started
*                      DVBT2_TESTCASE_060 : Remove the RF cable while scan is 
*                                           in progress
*                    4)Check the no. of TS found in scanning by stop_payload
*                    5)Get & Compare the delivery Desc values using the func
*                      Test_DVBT2_GetAndCompareDeliveryDesc()
*
*                 [PASS CRITERIA] : All steps shall return the status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS DVBT2_059_HomeNwScanWithoutRFConnection(ULONG testcase_id)
{
    STATUS          status          = NOT_OK;
    STATUS          ret_status      = NOT_OK;
    USHORT          table_entries   = TEST_DVBT2_TOTAL_SEARCH_PARAMS;
    DELIVERY_DESC   *search_table;
    PL_SEARCH_MODE_STOP *stop_payload;
    ULONG           o_event;
    OS_PAYLOAD      payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DVBT2_058_HomeNwScanWithoutRFConnection", 
    "ENTRY, TC=[%u]", testcase_id));

    do
    {
        search_table = APIMalloc(sizeof(DELIVERY_DESC) * table_entries);
        if(NULL == search_table)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_058_HomeNwScanWithoutRFConnection", 
            "!!!!!MEMORY ALLOCATION FAILED, search_table"));
            break;
        }

        memset(search_table, 0, sizeof(DELIVERY_DESC) * table_entries);

        if(testcase_id == DVBT2_TESTCASE_059)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_058_HomeNwScanWithoutRFConnection", 
            "************PLEASE REMOVE RF****************"));
            OSTimeDly(1000);
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_GetShortDeliveryDescStepScanParams(search_table);
        if(OK != status)
        {
            break;
        }

        /* Function to perform the home network scanning based on the 
           search_table descriptors */
        status = Test_DVBT2_HomeNetworkScanning(search_table, table_entries);
        if(OK != status)
        {
            break;
        }

        if(testcase_id == DVBT2_TESTCASE_060)
        {
            /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
            Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_PROGRESS, &o_event, &payload);
            if(EV_NETWORK_SEARCH_MODE_PROGRESS != o_event) 
            {
                break;
            }
        
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_058_HomeNwScanWithoutRFConnection", 
            "************PLEASE REMOVE RF****************"));
            OSTimeDly(1000);
        }

        /* To call OSPend to get 'EV_NETWORK_SEARCH_MODE_STOP' event */
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
        if(EV_NETWORK_SEARCH_MODE_STOP != o_event) 
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "DVBT2_058_HomeNwScanWithoutRFConnection",
        "<<<<<<EV_NETWORK_SEARCH_MODE_STOP>>>>>>"));

        stop_payload = (PL_SEARCH_MODE_STOP *)payload.buffer;
        if(stop_payload->tsTotal != 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_058_HomeNwScanWithoutRFConnection", 
            "!!!!!stop_payload--FAILED, TsTotal=[%u]",
            stop_payload->tsTotal));
            break;
        }

        /* Function to get & compare the delivery desc values */
        status = Test_DVBT2_GetAndCompareDeliveryDesc();
        if(DATA_NOT_AVAILABLE == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "DVBT2_058_HomeNwScanWithoutRFConnection", 
            "<<<<TESTCASE PASSED>>>>"));
            ret_status = OK;
        }
        
    }while(0);

    if(NULL != search_table)
    {
        /* API to free the allocated memory to search_table */
        APIFree(search_table);
    }

    /* Abort the network search incase of TC failure */
    status = APIAbortNetworkSearch();
    if(OK == status)
    {
        Test_DVBT2_OSQPend(EV_NETWORK_SEARCH_MODE_STOP, &o_event, &payload);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DVBT2_058_HomeNwScanWithoutRFConnection", 
    "EXIT, STATUS=[%u]", ret_status));

    return(ret_status);
}

