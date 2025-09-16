/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"

/* xpvr include files */
#include "pvr.h"
#include "record.h"
/* xutils include files */
#include "fsm.h"
/* test utilities include files */
#include "CUnit.h"
#include "xpvr_test_common.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "xpvr_test_mw_simulation.h"
#include "xpvr_test_description.h"
#include "testDB.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
RECORD_HANDLE		rec_handle		= RECORD_HANDLE_ILLEGAL;
XBOOL bIsRecordingStarted = XFALSE;
XBOOL bIsRecordingStopped = XFALSE;
XBOOL startRecord =	XFALSE; 
unsigned int RecordTestCaseIndex = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS PVR_TESTS_RECORD_InitDependentModules(void);

PUBFUNC void PVR_TESTS_InitPVR(void);

PUBFUNC void PVR_TESTS_StartRecord(void);

PUBFUNC void PVR_TESTS_StopRecord(void);

PUBFUNC void PVR_TESTS_TerminatePVR(void);

PUBFUNC void PVR_TESTS_RECORD_TerminateDependentModules(void);

PUBFUNC int PVR_TESTS_SetRecordTestScenario1(void);

PUBFUNC int PVR_TESTS_TunerConflictScenario(void);

PUBFUNC int PVR_TESTS_DiskFullScenario(void);

PUBFUNC void PVR_TESTS_DisableRecording(void);

PUBFUNC int PVR_TESTS_SetDisableScenario(void);

PUBFUNC void PVR_TESTS_EnableRecording(void);




/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestArray_RecordTest_Success [] = {
	{ "Initialize dependent modules", PVR_TESTS_RECORD_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },	
	{ "Start Recording and check states", PVR_TESTS_StartRecord },	
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RECORD_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_RecordTest_IsRecordingAvailable [] = {
	{ "Initialize dependent modules", PVR_TESTS_RECORD_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },
	{ "Start Recording and check states", PVR_TESTS_StartRecord },	
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RECORD_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_RecordTest_TunerConflict [] = {
	{ "Initialize dependent modules", PVR_TESTS_RECORD_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },
	{ "Start Recording and check states", PVR_TESTS_StartRecord },	
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RECORD_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_RecordTest_DiskFull [] = {
	{ "Initialize dependent modules", PVR_TESTS_RECORD_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },
	{ "Start Recording and check states", PVR_TESTS_StartRecord },	
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RECORD_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_RecordTest_RecordingDisable [] = {
	{ "Initialize dependent modules", PVR_TESTS_RECORD_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },
	{ "Disable the recording", PVR_TESTS_DisableRecording },
	{ "Start Recording and check states", PVR_TESTS_StartRecord },	
	{ "Enable the recording", PVR_TESTS_EnableRecording },
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RECORD_TerminateDependentModules },
	CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArray[] = {
	{ RecordStart_Test_case1 , PVR_TESTS_SetRecordTestScenario1,XPVR_TEST_NULL, TestArray_RecordTest_Success},
	{ RecordStart_Test_case2 , PVR_TESTS_SetDisableScenario,XPVR_TEST_NULL, TestArray_RecordTest_IsRecordingAvailable},	
	{ RecordStart_Test_case3 , PVR_TESTS_TunerConflictScenario,XPVR_TEST_NULL, TestArray_RecordTest_TunerConflict},	
	{ RecordStart_Test_case4 , PVR_TESTS_DiskFullScenario,XPVR_TEST_NULL, TestArray_RecordTest_DiskFull},
	{ RecordStart_Test_case5 , PVR_TESTS_SetRecordTestScenario1,XPVR_TEST_NULL, TestArray_RecordTest_RecordingDisable},
	CU_SUITE_INFO_NULL
};




/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC void XPVR_TEST_AddSuite_Record(void)
{
	CU_register_suites(SuitesArray); 
}

/*===========================================================================*/

XPROGRAM_ID	g_prog_id;
XPROGHANDLE g_prog_handle;



XPVR_TEST_Cleanup_Record()
{
	printf("cleanup Record \n");

	g_prog_id = 0;
	g_prog_handle = 0;
}


/*===========================================================================*/


PUBFUNC int PVR_TESTS_SetRecordTestScenario1(void)
{
	XSTATUS stat = X_OK;
	startRecord = XTRUE;
	printf(" PVR_TESTS_SetRecordTestScenario1 \n");
	stat = PVR_TESTS_SetRCMCurrentScenario(E_RECORD_CONN_SYNC_TUNER_ASSIGNED_DISK_ASSIGNED);
	stat = PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC);
	return stat;
}
/*===========================================================================*/

PUBFUNC int PVR_TESTS_TunerConflictScenario(void)
{
	XSTATUS stat = X_OK;
	startRecord = XTRUE;
	RecordTestCaseIndex = 3;
	printf("PVR_TEST set conflict scenario \n");
	stat = PVR_TESTS_SetRCMCurrentScenario(E_RECORD_CONN_SYNC_TUNER_CONFLICT);
	stat = PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC);
	return 0;
}

/*===========================================================================*/

PUBFUNC int PVR_TESTS_DiskFullScenario(void)
{
	XSTATUS stat = X_OK;
	startRecord = XTRUE;
	RecordTestCaseIndex = 4;

	printf("PVR_TESTS_DiskFullScenario \n");
	
	stat = PVR_TESTS_SetRCMCurrentScenario(E_RECORD_CONN_SYNC_TUNER_ASSIGNED_DISK_FULL);
	stat = PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC);
	return 0;
}

/*===========================================================================*/



PUBFUNC XSTATUS PVR_TESTS_RECORD_InitDependentModules(void)
{

	XDEBUG_DEFINE_FUNC(PVR_TESTS_RECORD_InitDependentModules)

	CTLG_ENTERY_TO_RECORD	ctlg_entry;
	XSTATUS	status;
	XCATHANDLE cat_handle;
    	static XBOOL IsFirstInit=XTRUE;
	XTIME 			current_time; 

	bIsRecordingStarted = XFALSE;
	bIsRecordingStopped = XFALSE;

	

	
	XDEBUG_Init();
	
	XDEBUG_Start();
	
	PVR_TESTS_MW_init();
	
	PVR_TESTS_RCM_init();
	
	status = ALARM_Init();
	
	CU_ASSERT(status == XSTATUS_OK);
	

	SQLITE_XCATALOG_SIM_Init();
	XCATALOG_Open(&cat_handle, "XPVR_CAT_HANDLE");	
	PVR_TESTS_CAT_SetHandle(cat_handle);	
	
	PVR_TESTS_InitXconnDb();

	/* 1 Insert the program for recording */	
	TDATE_GetCurrent (&current_time) ;
	g_prog_id++;
	g_prog_handle++;
	printf(" Adding prog_id %d prog_hdl %d current time %d  ",g_prog_id,g_prog_handle,current_time.time);
	ctlg_entry.prog_id	= g_prog_id;
	ctlg_entry.prog_handle	= g_prog_handle;
	ctlg_entry.start_time = current_time.time+20;
	//ctlg_entry.start_time = 1000;
	ctlg_entry.duration	= 10000;
	ctlg_entry.record_state = E_RECORD_STATE_UNDEF;
	ctlg_entry.temp		= XFALSE;
	ctlg_entry.is_manual_record = XFALSE;
	ctlg_entry.is_review_buffer = XFALSE;
	
	
	status = SQLITE_XCATALOG_SIM_SetPartialEntryToRecord(&ctlg_entry);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
	return status;
	
	
}

/*===========================================================================*/
PUBFUNC int PVR_TESTS_SetDisableScenario(void)
{
	XSTATUS stat = X_OK;
	startRecord = XTRUE;
	RecordTestCaseIndex = 2;
	stat = PVR_TESTS_SetRCMCurrentScenario(E_RECORD_CONN_SYNC_TUNER_ASSIGNED_DISK_ASSIGNED);
	stat = PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC);
	return stat;

	
}
/*===========================================================================*/
PUBFUNC void PVR_TESTS_DisableRecording(void)
{
	XSTATUS stat =X_OK;

	RecordTestCaseIndex = 5;

	stat = XPVR_SetDisabled(XTRUE);

	CU_ASSERT(stat == X_OK);
}
/*===========================================================================*/
PUBFUNC void PVR_TESTS_EnableRecording(void)
{
	XSTATUS stat =X_OK;

	stat = XPVR_SetDisabled(XFALSE);

	CU_ASSERT(stat == X_OK);
}
/*===========================================================================*/


PUBFUNC void PVR_TESTS_StartRecord(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_StartRecord)
	XSTATUS stat;
	XCATHANDLE c_handle;
	XULONG record_state = E_RECORD_STATE_UNDEF;  
	int c=0;
	XPROGRAM_ID			prog_id			= 1;// XPROGRAM_ID_ILLEGAL; 

	

	printf("Call record_start RecordTestCaseIndex %d for prog_id %d \n ",RecordTestCaseIndex,g_prog_id);
	stat = Record_Start (g_prog_id, &rec_handle);

	printf("Record start returned %d  for prog_id %d \n ",stat,g_prog_id);

	switch(RecordTestCaseIndex)
		{
			case 2: CU_ASSERT(stat == X_ERROR);
				break;
				
			case 3: CU_ASSERT(stat == XSTATUS_TUNER_CONFLICT);
				break;

			case 4:	
			case 5:
				CU_ASSERT(stat == X_ERROR);
				break; 
				
			default:
		
				if(stat == X_OK)
				{

					stat = CATALOG_GetHandle(&c_handle);
					if(stat == X_OK)
					{

						XDEBUG_LOW_REPORT_0(0u," PRE_TUNE give delay ");
						X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
						
						stat = XCATALOG_GetPropNumber (c_handle, g_prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG *) &record_state);

						XDEBUG_LOW_REPORT_1(0u," STATE 1 %d  ",record_state);
						
						printf("1 state %d \n",record_state);

						CU_ASSERT(record_state == E_RECORD_STATE_PRE_TUNE);
					
						X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*8);

						stat = XCATALOG_GetPropNumber (c_handle, g_prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG *) &record_state);

						XDEBUG_LOW_REPORT_1(0u," STATE 2 %d  ",record_state);
						
						printf("2 state %d \n",record_state);
						
						CU_ASSERT(record_state == E_RECORD_STATE_SGT)
						
						X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*12);


						stat = XCATALOG_GetPropNumber (c_handle, g_prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG *) &record_state);

						XDEBUG_LOW_REPORT_1(0u," STATE 3 %d  ",record_state);
						
						printf("3 state %d \n",record_state);
						
						
						CU_ASSERT(record_state == E_RECORD_STATE_BODY);
						
						X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*8);

						
						stat = XCATALOG_GetPropNumber (c_handle,g_prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG *) &record_state);

						XDEBUG_LOW_REPORT_1(0u," STATE 4 %d  ",record_state);
						
						printf("4 state %d \n",record_state);
						

						CU_ASSERT(record_state == E_RECORD_STATE_EGT);


						
						X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*10);

						
						stat = XCATALOG_GetPropNumber (c_handle, g_prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG *) &record_state);

						
						printf("5 state %d \n",record_state);

						
						CU_ASSERT(record_state == E_RECORD_STATE_PAST_EGT);
						

					}
					else
					{
						CU_ASSERT(0);
					}
				}
				else
				{
					CU_ASSERT(0);
				}
				break;
		}
		
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	

 }
/*===========================================================================*/

PUBFUNC void PVR_TESTS_StopRecord(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_StopRecord)

	XSTATUS stat;
	printf("PVR_TESTS_StopRecord \n");
	stat=Record_Stop(rec_handle,XFALSE);
	CU_ASSERT(stat == XSTATUS_OK);
	
}

/*===========================================================================*/

PUBFUNC void PVR_TESTS_RECORD_TerminateDependentModules ( void )
{
	PVR_TESTS_RCM_Term();
	RecordTestCaseIndex = 0;
	PVR_TESTS_MW_terminate();	
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


