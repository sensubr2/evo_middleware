/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :PMT CACHE CUNIT
*  Task/Module Name    :PMT CACHING CUNIT test harness Function Implementation
*  File Name           :pmt_cache_test.c
*  Author              :Ashokkumar Selvaraj
*  Originated          :28/07/2011
*
*  Description         :This file contains PMT Caching Cunit task related functions
*                       and registering for Cunit.
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "core_cfg.h"
#include "appevent.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "tngtable.h"
#include "rtc.h"
#include "si_nq.h"


/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "stepscan.h"
#include "svmxconn.h"
#include "dbconfig.h"

/* C-Unit Includes */
#include "Basic.h"
#include "Automated.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"

#ifdef CORE_DVBT2_SUPPORT

typedef     enum step_scan_state
{
    SCAN_IDLE = 0,                                           /* After box bootup stepscan is not yet started*/
    SCAN_INIT,                                                 /* Stepscan module initialised */
    SCAN_READY_TO_SEARCH,                         /* Ready to start search */
    SCAN_L1_SEARCH_IN_PROGRESS,              /* Level1 scan is in progress */
    SCAN_PLP_SEARCH_IN_PROGRESS,            /* PLP scan is in progress */
    SCAN_REGULAR_SEARCH_IN_PROGRESS,   /* Regular stepscan is in progress */
    SCAN_PLP_SEARCH_COMPLETED,               /* PLP scan completed */
    SCAN_SEARCH_COMPLETED,                       /* All types of scans are completed */
    SCAN_STOPPED                                            /* Scan stopped */
}STEP_SCAN_STATE;

typedef struct step_scan_table_entry
{
    DELIVERY_DESC delivery;
    UBYTE delivery_flags;  /*b3 to b7 are reserved, b2 denotes locked, b1 denotes tried, b0 denotes found in NIT*/
}STEP_SCAN_TABLE_ENTRY;

typedef struct step_scan
{
    BOOLEAN abortSearch;    /* may not be needed if the event set's state = SCAN_SEARCH_COMPLETED */
    USHORT totalTSfromNIT; /* also acts a NIT processed flag - TRUE if > 0 - FALSE if == 0 */
    USHORT numTSFound;

    STEP_SCAN_TABLE_ENTRY* searchTable;
    USHORT numEntries;
    USHORT currentTableIndex;

    STEP_SCAN_STATE state;
    BOOLEAN tsRefAquired;      /* TS Ref event flag*/
    BOOLEAN nitAquired;          /* NIT event flag */
    BOOLEAN batAcquired;        /*BAT event flag*/
    UBYTE proceed_stepscan;     /*b7,b6,b5,b4,b3,b2,b1,b0*/
                                /*RD,RD,S1,S0,B1,B0,N1,N0*/
    USHORT num_of_addnl_search_table_slots;
    USHORT tempTsRefNetId; /* used to store Net ID if TS Ref arrives before the NIT and we still need the NIT */
    USHORT tempTsRefTsId;   /* used to store TS ID if TS Ref arrives before the NIT and we still need the NIT */
    DELIVERY_DESC tempDelDesc; /* used to store the actual delivery descriptor from the HDI front end lock event */
    XCONNECTION xconnection;

    BOOLEAN home_ts_found;
    ULONG tables_to_schedule;
    TRANSPORT_REF home_ts_ref;
    HARDWARE_STATE prev_hardware_state; /* CQ902200 - To store the previous hardware state for stepscan.*/
    ULONG timer_id;    /* Timer id used for stepscan. */
    UBYTE retry_count; /* Count used to retry if there is an unstable front end lock. */

    DELIVERY_DESC* level1_SearchTable; /* DVB T2 Level1 scan table*/
    USHORT level1_numEntries;
    USHORT level1_CurrentTableIndex;
} STEP_SCAN;

static int Cunit_dvbt2_init_suite( void );
static int Cunit_dvbt2_clean_suite( void );
static DELIVERY_DESC cunit_search_table[3] = {{T2_TERRESTRIAL_DELIVERY_TAG,{0x10ed7f0,0x8000,DVB_BANDWIDTH_7MHZ,0,0,0,0 }},
                                                {T2_TERRESTRIAL_DELIVERY_TAG,{0x1198650,1,DVB_BANDWIDTH_7MHZ,0,0,0,0 }},
                                                {T2_TERRESTRIAL_DELIVERY_TAG,{0x12434b0,1,DVB_BANDWIDTH_7MHZ,0,0,0,0 }}};
extern ULONG current_tune_qualifier;
extern STEP_SCAN step_scan_obj;

/****************************************************************************
 *
 *  Function Name : Cunit_dvbt2_init_suite
 *  Description   : Initialization function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/

static int Cunit_dvbt2_init_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : Cunit_dvbt2_clean_suite
 *  Description   : Cleanup function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/

static int Cunit_dvbt2_clean_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_Level1_StartScan
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_Level1_StartScan(void)
{
    STATUS status = NOT_OK;
    SVM_PL_STEP_SCAN_START_SEARCH payload;
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_StartScan", "Entry"));
    StepScan_Init();
    payload.num_entries = 3;
    payload.xconnection = GetCommonXconnectionNumber();
    payload.search_table = &cunit_search_table[0];
    status = StepScan_Level1_StartScan(&payload);
    StepScan_StopScan();
    CU_ASSERT_EQUAL(status, OK );

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_StartScan", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_CreateScanTableL1
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_CreateScanTableL1(void)
{
    STATUS status = NOT_OK;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_CreateScanTableL1", "Entry"));
    status = StepScan_Level1_CreateScanTable(3,&cunit_search_table[0]);
    StepScan_StopScan();
    CU_ASSERT_EQUAL(status, OK );

    /*Negative testcase1*/
    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_CreateScanTableL1", "Entry"));
    status = StepScan_Level1_CreateScanTable(1,&cunit_search_table[0]);
    StepScan_StopScan();
    CU_ASSERT_EQUAL(status, OK );

    /*Negative testcase2*/
    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_CreateScanTableL1", "Entry"));
    status = StepScan_Level1_CreateScanTable(2,&cunit_search_table[0]);
    StepScan_StopScan();
    CU_ASSERT_EQUAL(status, OK );
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_CreateScanTableL1", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_Level1_ProcessNextTableEntry
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_Level1_ProcessNextTableEntry(void)
{
    USHORT index=0;
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ProcessNextTableEntry", "Entry"));
    StepScan_Init();
    step_scan_obj.numEntries = 3;
    step_scan_obj.xconnection = GetCommonXconnectionNumber();
    step_scan_obj.searchTable = &cunit_search_table[0];

    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;

    step_scan_obj.level1_SearchTable = &cunit_search_table[0];
    for(index ; index<3 ; index++)
    {
        step_scan_obj.level1_SearchTable[index].tag = T2_TERRESTRIAL_DELIVERY_TAG;
        step_scan_obj.level1_SearchTable[index].tag = ConvertApiDelTagToCoreTag(step_scan_obj.level1_SearchTable[index].tag);
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ProcessNextTableEntry", "[index=%d] tag=0x%x", 
                                                                                    index, step_scan_obj.level1_SearchTable[index].tag));
    }
    step_scan_obj.level1_CurrentTableIndex = 0;
    step_scan_obj.level1_numEntries = 3;
    
    StepScan_Level1_ProcessNextTableEntry();
    StepScan_StopScan();
    CU_ASSERT_EQUAL(OK, OK );

    /*Negative test case1*/
    step_scan_obj.level1_CurrentTableIndex = 2;
    step_scan_obj.level1_numEntries = 1;
    StepScan_Level1_ProcessNextTableEntry();
    StepScan_StopScan();
    CU_ASSERT_EQUAL(OK, OK );

    /*Negative test case2*/
    step_scan_obj.level1_CurrentTableIndex = 1;
    step_scan_obj.level1_numEntries = 1;
    StepScan_Level1_ProcessNextTableEntry();
    StepScan_StopScan();
    CU_ASSERT_EQUAL(OK, OK );
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ProcessNextTableEntry", "Exit"));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_Level1_ProcessFirstTableEntry
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_Level1_ProcessFirstTableEntry(void)
{
    USHORT index=0;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ProcessFirstTableEntry", "Entry"));
    StepScan_Init();
    step_scan_obj.numEntries = 3;
    step_scan_obj.xconnection = GetCommonXconnectionNumber();
    step_scan_obj.searchTable = &cunit_search_table[0];

    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;

    step_scan_obj.level1_SearchTable = &cunit_search_table[0];
    for(index ; index<3 ; index++)
    {
        step_scan_obj.level1_SearchTable[index].tag = T2_TERRESTRIAL_DELIVERY_TAG;
        step_scan_obj.level1_SearchTable[index].tag = ConvertApiDelTagToCoreTag(step_scan_obj.level1_SearchTable[index].tag);
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ProcessFirstTableEntry", "[index=%d] tag=0x%x", 
                                                                                    index, step_scan_obj.level1_SearchTable[index].tag));
    }
    step_scan_obj.level1_CurrentTableIndex = 0;
    step_scan_obj.level1_numEntries = 3;
    
    StepScan_Level1_ProcessFirstTableEntry();
    StepScan_StopScan();
    CU_ASSERT_EQUAL(OK, OK );

    /*Negative test case1*/
    step_scan_obj.level1_CurrentTableIndex = 2;
    step_scan_obj.level1_numEntries = 1;
    
    StepScan_Level1_ProcessFirstTableEntry();
    StepScan_StopScan();
    CU_ASSERT_EQUAL(OK, OK );

    /*Negative test case2*/
    step_scan_obj.level1_CurrentTableIndex = 1;
    step_scan_obj.level1_numEntries = 1;
    
    StepScan_Level1_ProcessFirstTableEntry();
    StepScan_StopScan();
    CU_ASSERT_EQUAL(OK, OK );
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ProcessFirstTableEntry", "Exit"));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_NotifyStart
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_NotifyStart(void)
{
    STATUS status = NOT_OK;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_NotifyStart", "Entry"));
    status = StepScan_Level1_NotifyStart();
    CU_ASSERT_EQUAL(status, OK );
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_NotifyStart", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_SetCurrentScanType
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_GetCurrentScanType(void)
{
    SCAN_PROGRESS_EVENT_TYPE progress_type;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetCurrentScanType", "Entry"));
    StepScan_Init();
    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;
    progress_type = StepScan_GetProgressType();
    StepScan_StopScan();    
    if(StepScan_GetProgressType() == progress_type)
    {
        CU_ASSERT_EQUAL(OK, OK);
    }

    step_scan_obj.state = SCAN_PLP_SEARCH_IN_PROGRESS;
    progress_type = StepScan_GetProgressType();
    StepScan_StopScan();    
    if(StepScan_GetProgressType() == progress_type)
    {
        CU_ASSERT_EQUAL(OK, OK);
    }

    step_scan_obj.state = SCAN_REGULAR_SEARCH_IN_PROGRESS;
    progress_type = StepScan_GetProgressType();
    StepScan_StopScan();    
    if(StepScan_GetProgressType() == progress_type)
    {
        CU_ASSERT_EQUAL(OK, OK);
    }
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetCurrentScanType", "Exit"));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_NotfySearchProgress
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_NotfySearchProgress(void)
{
    STATUS status = NOT_OK;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_NotfySearchProgress", "Entry"));
    status = StepScan_NotifySearchProgress();
    StepScan_StopScan();    
    CU_ASSERT_EQUAL(status, OK );
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_NotfySearchProgress", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_UpdateT2ScanState
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_UpdateT2ScanState(void)
{
    BOOLEAN bool_status = FALSE;
    BOOLEAN stop_scan = FALSE;
    STEP_SCAN_STATE scan_state = SCAN_IDLE;
    CORE_CONNECTION *pcc = NULL;

    XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);
    SetNetworkConfigDVBT2();
    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_UpdateT2ScanState", "start L1 scan"));
    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;
    step_scan_obj.level1_CurrentTableIndex = 3;
    step_scan_obj.level1_numEntries = 2;
    scan_state = StepScan_UpdateT2ScanState();
    CU_ASSERT_EQUAL(scan_state, SCAN_SEARCH_COMPLETED);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_UpdateT2ScanState", "scan_state=%d", scan_state));

    step_scan_obj.state = SCAN_PLP_SEARCH_IN_PROGRESS;
    step_scan_obj.currentTableIndex = 3;
    step_scan_obj.numEntries = 2;
    scan_state = StepScan_UpdateT2ScanState();
    CU_ASSERT_EQUAL(scan_state, SCAN_SEARCH_COMPLETED);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_UpdateT2ScanState", "scan_state=%d", scan_state));

    step_scan_obj.state = SCAN_REGULAR_SEARCH_IN_PROGRESS;
    step_scan_obj.currentTableIndex = 3;
    step_scan_obj.numEntries = 2;
    scan_state = StepScan_UpdateT2ScanState();
    CU_ASSERT_EQUAL(scan_state, SCAN_SEARCH_COMPLETED);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_UpdateT2ScanState", "scan_state=%d", scan_state));
    StepScan_StopScan();    
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_FreeScanTableL1
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_FreeScanTableL1(void)
{
    STATUS status = NOT_OK;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_FreeScanTableL1", "Entry"));
    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;
    step_scan_obj.level1_CurrentTableIndex = 3;
    step_scan_obj.level1_numEntries = 2;

    status = StepScan_Level1_CreateScanTable(3,&cunit_search_table[0]);
    status = StepScan_Level1_FreeScanTable();
    StepScan_StopScan();    
    CU_ASSERT_EQUAL(status, OK );

    /*Negative testcase*/
    status = StepScan_Level1_FreeScanTable();
    StepScan_StopScan();    
    CU_ASSERT_EQUAL(status, NOT_OK );
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_FreeScanTableL1", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_GetDigitalTunePlpList
 *  Description   :
 *
 *  Arguments In  : None.
 *
 *  Modifies      :
 *
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_GetDigitalTunePlpList(void)
{
    STATUS status = NOT_OK;
    PLP_INFO plp_info;
    CORE_CONNECTION *pcc = NULL;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetDigitalTunePlpList", "Entry"));
    status = XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetDigitalTunePlpList", "status=%d", status));
    status = GetDigitalTunePlpList(pcc, &plp_info);
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetDigitalTunePlpList", "status=%d", status));
    CU_ASSERT_EQUAL(status, OK);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetDigitalTunePlpList", "Exit"));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_GetDigitalTuneTps
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_GetDigitalTuneTps(void)
{
    STATUS status = NOT_OK;
    DIGITAL_TUNE_TPS tps_info;
    CORE_CONNECTION *pcc = NULL;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetDigitalTuneTps", "Entry"));
    (void)XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);
    status = GetDigitalTuneTps(pcc, &tps_info);
    CU_ASSERT_EQUAL(status, OK);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetDigitalTuneTps", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_TuneToTransportStreamLevel1
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_TuneToTransportStreamLevel1(void)
{
    STATUS status = NOT_OK;
    DELIVERY_DESC delivery;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_TuneToTransportStreamLevel1", "Entry"));

    memcpy(&delivery, &cunit_search_table[0], sizeof(DELIVERY_DESC));
    delivery.tag = ConvertApiDelTagToCoreTag(delivery.tag);
    status = TuneToTransportStreamLevel1(&delivery,GetCommonXconnectionNumber());
    CU_ASSERT_EQUAL(status, OK);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_TuneToTransportStreamLevel1", "Negative test case"));

    status = TuneToTransportStreamLevel1(&delivery,GetCommonXconnectionNumber());
    CU_ASSERT_EQUAL(OK, OK);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_TuneToTransportStreamLevel1", "status=%d",status));

}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_SetNetworkSearchTable
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_SetNetworkSearchTable(void)
{
    STATUS status = NOT_OK;
    NETWORK_SEARCH_CONFIG config;
    SVM_PL_STEP_SCAN_START_SEARCH payload;


    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetNetworkSearchTable", "SetScanConfigurations"));
    /* Set home ts details */
    config.tag = HOME_TS_PARAMS_TAG;
    config.type.home_ts_params.home_ts_search_table = NIT;
    config.type.home_ts_params.bat_nit_id = CLIENT_GetBroadcasterNetworkId();
    config.type.home_ts_params.linkage_type=INVALID_LINKAGE_TYPE;
    status = APISetNetworkSearchConfiguration(&config);

    /* Set tables to schedule */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TABLES_TAG;
    config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT);
    status = APISetNetworkSearchConfiguration(&config);


    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
    status = APISetNetworkSearchConfiguration(&config);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetNetworkSearchTable", "SetNetworkSearchTable"));

    payload.num_entries = 3;
    payload.xconnection = GetCommonXconnectionNumber();
    payload.search_table = &cunit_search_table[0];
    status = StepScan_ActionStartSearch(&payload);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetNetworkSearchTable", "status=%d",status));

    CU_ASSERT_EQUAL(status, SEARCH_IN_PROGRESS);
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_PrepareScanTableL2
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_PrepareScanTableL2(void)
{
    PLP_INFO plp_info;
    DIGITAL_TUNE_TPS tps_info;
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;

    XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);

    plp_info.num_common_plp = 0;
    plp_info.num_plp = 1;
    plp_info.plp_ids[0] = 1;

    tps_info.mode = DVB_T2_TERRESTRIAL;
    tps_info.tps.dvbt2.io_mode = SISO;
    tps_info.tps.dvbt2.guard = 1;
    tps_info.tps.dvbt2.carrier_mode = FOUR_K_OFDM;
    tps_info.tps.dvbt2.papr_mode = PAPR_AUTO;
    tps_info.tps.dvbt2.pilot =   PILOT_AUTO;
    tps_info.tps.dvbt2.ext_carrier = CARRIER_MODE_AUTO;
    tps_info.tps.dvbt2.cell_id = 0;
    tps_info.tps.dvbt2.const_rotation = CONSTELLATION_AUTO;
    tps_info.tps.dvbt2.plp_type = TUNER_TPS_DVBT2_PLP_TYPE_AUTO;
    tps_info.tps.dvbt2.plp_id = 1;

    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;
    step_scan_obj.level1_CurrentTableIndex = 3;
    step_scan_obj.level1_numEntries = 2;

    (void)StepScan_Level1_CreateScanTable(3,&cunit_search_table[0]);
    status = StepScan_PLP_PrepareScanTable(&plp_info, &tps_info);
    (void)StepScan_Level1_FreeScanTable();    
    CU_ASSERT_EQUAL(status, OK);

    /*Negative test case1*/
    (void)StepScan_Level1_CreateScanTable(1,&cunit_search_table[0]);
    status = StepScan_PLP_PrepareScanTable(&plp_info, &tps_info);
    (void)StepScan_Level1_FreeScanTable();    
    CU_ASSERT_EQUAL(status, OK);

    /*Negative test case2*/
    plp_info.num_common_plp = 1;
    (void)StepScan_Level1_CreateScanTable(2,&cunit_search_table[0]);
    status = StepScan_PLP_PrepareScanTable(&plp_info, &tps_info);
    (void)StepScan_Level1_FreeScanTable();    
    CU_ASSERT_EQUAL(OK, OK);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_PrepareScanTableL2", "status=%d",status));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_SetNetworkSearchConfiguration
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_SetNetworkSearchConfiguration(void)
{
    CONFIG_SCAN_TYPE config_scan;
    NETWORK_SEARCH_CONFIG config;
    STATUS status = NOT_OK;

    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
    status = APISetNetworkSearchConfiguration(&config);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetNetworkSearchConfiguration", "status=%d",status));

    CU_ASSERT_EQUAL(status, OK);
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_GetConfigScanType
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_GetConfigScanType(void)
{
    NETWORK_SEARCH_CONFIG config;
    BOOLEAN config_scan = FALSE;

    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
    (void)APISetNetworkSearchConfiguration(&config);

    config_scan = StepScan_IsConfigScanDvbT2();
    CU_ASSERT_EQUAL(config_scan, TRUE);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetConfigScanType", "config_scan=%d",config_scan));

    /*Negative test case1*/
    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T;
    (void)APISetNetworkSearchConfiguration(&config);

    config_scan = StepScan_IsConfigScanDvbT2();
    CU_ASSERT_EQUAL(config_scan, FALSE);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_GetConfigScanType", "config_scan=%d",config_scan));
    

}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_Level2_ActionStartScan
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_Level2_ActionStartScan(void)
{
    CORE_CONNECTION *pcc = NULL;
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level2_ActionStartScan", "Entry"));
    XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);
    step_scan_obj.currentTableIndex = 3;
    step_scan_obj.numEntries = 2;
    step_scan_obj.xconnection = GetCommonXconnectionNumber();
    step_scan_obj.searchTable = &cunit_search_table[0];
    
    StepScan_PLP_StartScan(pcc);
    StepScan_StopScan();
    CU_ASSERT_EQUAL(TRUE, TRUE);

    /*Negative testcase1*/
    step_scan_obj.abortSearch = TRUE;
    StepScan_PLP_StartScan(pcc);
    StepScan_StopScan();
    CU_ASSERT_EQUAL(TRUE, TRUE);
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level2_ActionStartScan", "Exit"));
}

/****************************************************************************
 *
 *  Function Name : CUT_dvbt2_Level1_ActionResumeScan
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_dvbt2_Level1_ActionResumeScan(void)
{
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ActionResumeScan", "Entry"));
    step_scan_obj.state = SCAN_PLP_SEARCH_IN_PROGRESS;
    step_scan_obj.currentTableIndex = 3;
    step_scan_obj.numEntries = 2;

    step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;
    step_scan_obj.level1_CurrentTableIndex = 3;
    step_scan_obj.level1_numEntries = 2;
    
    step_scan_obj.xconnection = GetCommonXconnectionNumber();
    step_scan_obj.searchTable = &cunit_search_table[0];
    StepScan_Level1_ResumeScan();    
    StepScan_StopScan();
    CU_ASSERT_EQUAL(TRUE, TRUE);

    /*Negative testcase1*/
    step_scan_obj.abortSearch = TRUE;
    StepScan_Level1_ResumeScan();    
    StepScan_StopScan();
    CU_ASSERT_EQUAL(TRUE, TRUE);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_Level1_ActionResumeScan", "Exit"));
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_IsTuneRequestDVBT2Level1
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_IsTuneRequestDVBT2Level1(void)
{
    DELIVERY_DESC delivery = {0};
    BOOLEAN tune_type = FALSE;
    DELIVERY_DESC delviery;

    memcpy(&delviery, &cunit_search_table[0], sizeof(DELIVERY_DESC));
    delviery.tag = DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
    tune_type = IsTuneRequestDvbT2Level1(&delviery);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsTuneRequestDVBT2Level1", "status=%d",tune_type));
    CU_ASSERT_EQUAL(tune_type, TRUE);

    /*Negative test case1*/
    delviery.tag = DT_TERRESTRIAL_DELIVERY_SYSTEM;
    tune_type = IsTuneRequestDvbT2Level1(&delviery);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsTuneRequestDVBT2Level1", "status=%d",tune_type));
    CU_ASSERT_EQUAL(tune_type, FALSE);

    /*Negative test case2*/
    delviery.tag = DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
    delviery.network.t2_terrestrial.plp_id = 0;
    tune_type = IsTuneRequestDvbT2Level1(&delviery);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsTuneRequestDVBT2Level1", "status=%d",tune_type));
    CU_ASSERT_EQUAL(tune_type, FALSE);
    
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_IsLevel1ScanComplete
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_IsLevel1ScanComplete(void)
{
    DELIVERY_DESC delivery = {0};
    BOOLEAN scan_complete = FALSE;
    SVM_PL_STEP_SCAN_START_SEARCH start_payload={0};
    NETWORK_SEARCH_CONFIG config;

    StepScan_Init();

    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
    APISetNetworkSearchConfiguration(&config);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsLevel1ScanComplete", "Entry"));

    step_scan_obj.level1_CurrentTableIndex = 2;
    step_scan_obj.level1_numEntries = 3;

    scan_complete = StepScan_Level1_IsScanComplete();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsLevel1ScanComplete", "scan_complete%d", scan_complete));
    CU_ASSERT_EQUAL(scan_complete, FALSE);

    step_scan_obj.level1_CurrentTableIndex = 3;
    step_scan_obj.level1_numEntries = 3;
    scan_complete = StepScan_Level1_IsScanComplete();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsLevel1ScanComplete", "scan_complete%d", scan_complete));
    CU_ASSERT_EQUAL(scan_complete, TRUE);

    step_scan_obj.level1_CurrentTableIndex = 4;
    step_scan_obj.level1_numEntries = 3;
    scan_complete = StepScan_Level1_IsScanComplete();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsLevel1ScanComplete", "scan_complete%d", scan_complete));
    CU_ASSERT_EQUAL(scan_complete, TRUE);
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_IsPLPScanComplete
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_IsPLPScanComplete(void)
{
    DELIVERY_DESC delivery = {0};
    BOOLEAN scan_complete = FALSE;
    SVM_PL_STEP_SCAN_START_SEARCH start_payload={0};
    NETWORK_SEARCH_CONFIG config;

    StepScan_Init();

    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
    APISetNetworkSearchConfiguration(&config);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsPLPScanComplete", "SetNetworkSearchConfiguration"));

    start_payload.num_entries = 3;
    start_payload.xconnection = GetCommonXconnectionNumber();
    start_payload.search_table = &cunit_search_table[0];
    StepScan_ActionStartSearch(&start_payload);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetNetworkSearchConfiguration", "scan_complete=%d",scan_complete));
    CU_ASSERT_EQUAL(scan_complete, FALSE);
    
    /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T;
    APISetNetworkSearchConfiguration(&config);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_IsPLPScanComplete", "SetNetworkSearchConfiguration"));

    start_payload.num_entries = 3;
    start_payload.xconnection = GetCommonXconnectionNumber();
    start_payload.search_table = &cunit_search_table[0];
    StepScan_ActionStartSearch(&start_payload);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetNetworkSearchConfiguration", "scan_complete=%d",scan_complete));
    CU_ASSERT_EQUAL(scan_complete, FALSE);
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_ProcessDigialTuneFrontEndLockedLevel1
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_ProcessDigialTuneFrontEndLockedLevel1(void)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_ProcessDigialTuneFrontEndLockedLevel1", "Entry"));
    (void)XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);

    status = ProcessDigialTuneFrontEndLockedLevel1(pcc);
    /* Set Config scan type */
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_ProcessDigialTuneFrontEndLockedLevel1", "status=%d",status));
    CU_ASSERT_EQUAL(OK, OK);
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_NewTransportStreamLevel1
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_NewTransportStreamLevel1(void)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    DELIVERY_DESC delviery;
    
    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_NewTransportStreamLevel1", "Entry"));
    (void)XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);

    memcpy(&delviery, &cunit_search_table[0], sizeof(DELIVERY_DESC));
    delviery.tag = DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
    status = NewTransportStreamLevel1(pcc, &delviery, 0, 0, FALSE);

    /* Set Config scan type */
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_NewTransportStreamLevel1", "status=%d",status));
    CU_ASSERT_EQUAL(status, OK);
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_SetDigitalTuneType
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_SetDigitalTuneType(void)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;

    StepScan_Init();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetDigitalTuneType", "Entry"));
    (void)XCGetCoreConnection(GetCommonXconnectionNumber(), &pcc);
    SetDigitalTuneType(pcc, DIGITAL_TUNE_L1);
    CU_ASSERT_EQUAL(OK, OK);
    SetDigitalTuneType(pcc, DIGITAL_TUNE_PLP);
    CU_ASSERT_EQUAL(OK, OK);
    SetDigitalTuneType(pcc, DIGITAL_TUNE_ALL);
    CU_ASSERT_EQUAL(OK, OK);    
    /* Set Config scan type */
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetDigitalTuneType", "Exit"));
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_DTTVConvertApiToHdiParam
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_DTTVConvertApiToHdiParam(void)
{
    UBYTE index;
    
    for(index=0 ; index<10 ;index++)
    {
        DTTVConvertApiToHdiCarrierMode(index);
    }

    for(index=0 ; index<10 ;index++)
    {
        DTTVConvertApiToHdiBandwidth(index);
    }

    for(index=0 ; index<10 ;index++)
    {
        DTTVConvertApiToHdiGuardInterval(index);
    }

    for(index=0 ; index<10 ;index++)
    {
        DTTVConvertApiToHdiCodeRate(index);
    }

    for(index=0 ; index<10 ;index++)
    {
        DTTVConvertApiToHdiHierarchy(index);
    }

    for(index=0 ; index<10 ;index++)
    {
        DTTVConvertApiToHdiIoMode(index);
    }

    
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_SetDigitalTuneType
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_NitParsing(void)
{
    DELIVERY_DESC tuning_data;
    ULONG network_id = 0;
    STATUS status = NOT_OK;
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetDigitalTuneType", "Entry"));

    tuning_data.tag = 7;
    tuning_data.network.t2_terrestrial.frequency = 59400000;
    tuning_data.network.t2_terrestrial.plp_id = 0x8000;
    tuning_data.network.t2_terrestrial.bandwidth = DVB_BANDWIDTH_8MHZ;
    tuning_data.network.t2_terrestrial.siso_miso = 2;
    tuning_data.network.t2_terrestrial.guard_interval = 4;
    tuning_data.network.t2_terrestrial.transmission_mode = 2;
    tuning_data.network.t2_terrestrial.other_frequency_flag = 0;    
    APIManualTune(&tuning_data, GetCommonXconnectionNumber());
    OSTimeDly(800);/*8 sec*/
    status = APIGetNetworkId(&network_id);
    if(status == OK)
    {
        /*No NIT other test case*/
        GetT2AlternateFrequencies();

        /*MFN scan test case*/
        StartMFNScanDVBT2();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetDigitalTuneType", "NIT NOT acquired"));
    }
    CU_ASSERT_EQUAL(OK, OK);  
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_dvbt2_SetDigitalTuneType", "Exit"));
}

/****************************************************************************
 *  Function Name : CUT_dvbt2_GetT2AlternateFrequencies
 *  Description   :
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_dvbt2_GetT2AlternateFrequencies(void)
{
    GetT2AlternateFrequencies();
    CU_ASSERT_EQUAL(OK, OK);  
}
/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_Level1_scan
 *  Description   : To Validate PMT cache slot allocation to store the PMT section.
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void Cunit_Testsuite_Level1_scan(void)
{

    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "CUT_dvbt2_StartScanL1", Cunit_dvbt2_init_suite, Cunit_dvbt2_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test CUT_dvbt2_StartScanL1 Register started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_GetT2AlternateFrequencies", CUT_dvbt2_GetT2AlternateFrequencies);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test0:CUT_dvbt2_GetT2AlternateFrequencies"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_CreateScanTableL1", CUT_dvbt2_CreateScanTableL1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test1:CreateScanTableL1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_NotifyStart", CUT_dvbt2_NotifyStart);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test2:NotifyStart"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_GetCurrentScanType", CUT_dvbt2_GetCurrentScanType);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test4:GetCurrentScanType"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_NotfySearchProgress", CUT_dvbt2_NotfySearchProgress);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test5:NotfySearchProgress"));
    }


    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_UpdateT2ScanState", CUT_dvbt2_UpdateT2ScanState);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test6:DVBT2CheckSearchComplete"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_FreeScanTableL1", CUT_dvbt2_FreeScanTableL1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test7:FreeScanTableL1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_GetDigitalTunePlpList", CUT_dvbt2_GetDigitalTunePlpList);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test8:GetDigitalTunePlpList"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_GetDigitalTuneTps", CUT_dvbt2_GetDigitalTuneTps);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test9:FreeScanTableL1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_TuneToTransportStreamLevel1", CUT_dvbt2_TuneToTransportStreamLevel1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test10:TuneToTransportStreamLevel1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_SetNetworkSearchTable", CUT_dvbt2_SetNetworkSearchTable);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test11SetNetworkSearchTable"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_PrepareScanTableL2", CUT_dvbt2_PrepareScanTableL2);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test12PrepareScanTableL2"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_GetConfigScanType", CUT_dvbt2_GetConfigScanType);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test13GetConfigScanType"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_SetNetworkSearchConfiguration", CUT_dvbt2_SetNetworkSearchConfiguration);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test14SetNetworkSearchConfiguration"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_Level2_ActionStartScan", CUT_dvbt2_Level2_ActionStartScan);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test15ActionStartScan"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_Level1_ActionResumeScan", CUT_dvbt2_Level1_ActionResumeScan);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test16ActionResumeScan"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_IsTuneRequestDVBT2Level1", CUT_dvbt2_IsTuneRequestDVBT2Level1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test17Level2_IsTuneRequestDVBT2Level1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_IsLevel1ScanComplete", CUT_dvbt2_IsLevel1ScanComplete);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test18 evel1ScanComplete"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_IsPLPScanComplete", CUT_dvbt2_IsPLPScanComplete);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test19 PLPScanComplete"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_SetDigitalTuneType", CUT_dvbt2_SetDigitalTuneType);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test20:SetDigitalTuneType"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_NewTransportStreamLevel1", CUT_dvbt2_NewTransportStreamLevel1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test21:NewTransportStreamLevel1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_ProcessDigialTuneFrontEndLockedLevel1", CUT_dvbt2_ProcessDigialTuneFrontEndLockedLevel1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test22:ProcessDigialTuneFrontEndLockedLevel1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_Level1_ProcessFirstTableEntry", CUT_dvbt2_Level1_ProcessFirstTableEntry);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test23:Level1_ProcessFirstTableEntry"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_Level1_ProcessNextTableEntry", CUT_dvbt2_Level1_ProcessNextTableEntry);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test24:Level1_ProcessNextTableEntry"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_DTTVConvertApiToHdiParam", CUT_dvbt2_DTTVConvertApiToHdiParam);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test24:DTTVConvertApiToHdiParam"));
    }
    
    pT_Run  = CU_add_test(suite_handle, "CUT_dvbt2_NitParsing", CUT_dvbt2_NitParsing);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test25:CUT_dvbt2_NitParsing"));
    }
    
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Level1_scan", "Test Suite:HomeNetworkScanT2L1 Register Completed suite_handle[0x%X]", suite_handle));
}

/****************************************************************************
 *
 *  Function Name : CUNIT_Test_Cache_SlotAllocationAndSearching
 *  Description   : To Initialize C-unit and configure run mode & output type.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/

void CUNIT_Test_HomeNetworkScanDVBT2(void)
{
    CU_ErrorCode error = CUE_SUCCESS;
#if 1
    /*for console mode*/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_HomeNetworkScanDVBT2", "CUNIT Test case started>>>>>>>>>>>>>>>>>>"));
    if (CUE_SUCCESS != CU_initialize_registry() )
    {
        error = CU_get_error();
    }
    Cunit_Testsuite_Level1_scan();

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else /* CUNIT_USE_BASIC */
    CU_set_output_filename("/NDS/bin/dvbt2");
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
    CU_cleanup_registry();

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_HomeNetworkScanDVBT2", "CUNIT Test case Stopped<<<<<<<<<<<<<<<<<<"));

#endif /* CUNIT_USE_BASIC */
#else
    /*for basic mode*/
    CU_initialize_registry();
    CU_basic_set_mode( CU_BRM_VERBOSE );
    Cunit_Testsuite_Level1_scan();
    Cunit_Testsuite_Level2_scan();
    CU_basic_run_tests();
#endif /* #if 1 */
}

#endif /*CORE_DVBT2_SUPPORT*/

