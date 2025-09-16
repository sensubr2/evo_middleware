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

#define	NO_OF_RB_EVENTS					(5)

/* When RB started in the first event after event start time */
#define START_OFFSET_OF_FIRST_EVENT		(5)


struct NEW_XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  service_id[2];
    XUCHAR  transport_stream_id[2];
    XUCHAR  original_network_id[2];
};
typedef struct NEW_XLOCATOR_EVENT_		NEW_XLOCATOR_EVENT;



typedef struct _EVENT_INFO
{
	NEW_XLOCATOR_EVENT	event;
	XULONG				skevt_start_time;
	XULONG				scheduled_st_offset;
	XDURATION			evt_duration;
	XDURATION			st_offset_in_ms;
	
} EVENT_INFO;



/*****************************************************************************\
  \Variables
\*****************************************************************************/
XBOOL bIsRBRecStarted = XFALSE;
XBOOL bIsRBRecStopped = XFALSE;

XBOOL startRB = XFALSE;


XPVR_RB_HANDLE	rb_handle;
extern int recordResources;
extern XBOOL startRecord; 


EVENT_INFO evt_list[ NO_OF_RB_EVENTS ] = { \
								{{ 16, {0,1}, {0,1}, {0,1}, {0,1}},	00, 	0, 			10000,	0},\
								{{ 16, {0,2}, {0,2}, {0,2}, {0,2}},	10, 	100000, 	10000, 	10000},\
								{{ 16, {0,3}, {0,3}, {0,3}, {0,3}},	20, 	200000, 	10000,	20000},\
								{{ 16, {0,4}, {0,4}, {0,4}, {0,4}},	30, 	300000, 	10000,	30000},\
								{{ 16, {0,5}, {0,5}, {0,5}, {0,5}},	40, 	400000, 	10000,	40000}\
								};




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS PVR_TESTS_RB_InitDependentModules(void);

PUBFUNC void PVR_TESTS_InitPVR(void);

PUBFUNC void PVR_TESTS_StartRB(void);

PUBFUNC void PVR_TESTS_StartRB_UsingRBParamApi (void);


PUBFUNC void PVR_TESTS_InsertEventsIntoRB(void);

PUBFUNC void PVR_TESTS_StopRB(void);

PUBFUNC void PVR_TESTS_SetSFRB (void);

PUBFUNC void PVR_TESTS_CleanupRB(void);

PUBFUNC void PVR_TESTS_TerminatePVR(void);

PUBFUNC void PVR_TESTS_RB_TerminateDependentModules(void);

PUBFUNC int PVR_TESTS_StartRBSetup(void);

PRVFUNC XSTATUS XUshortToTwoBytes(_out_ XUCHAR  *bts, _in_  XUSHORT val);


/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestArray_ReviewBufferNormalFlow [] = {
	{ "Initialize dependent modules", PVR_TESTS_RB_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },	
	{ "Start ReviewBuffer", PVR_TESTS_StartRB },
	{ "Insert new events in RB", PVR_TESTS_InsertEventsIntoRB }, 
	{ "Stop ReviewBuffer", PVR_TESTS_StopRB },
	{ "Cleanup ReviewBuffer", PVR_TESTS_CleanupRB },
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RB_TerminateDependentModules },
	CU_TEST_INFO_NULL      
};

static CU_TestInfo TestArray_ReviewBuffer_UsingRB_Param [] = {
	{ "Initialize dependent modules", PVR_TESTS_RB_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },	
	{ "Start ReviewBuffer", PVR_TESTS_StartRB_UsingRBParamApi },	
	{ "Insert new events in RB", PVR_TESTS_InsertEventsIntoRB },
	{ "Stop ReviewBuffer", PVR_TESTS_StopRB },	
	{ "Cleanup ReviewBuffer", PVR_TESTS_CleanupRB },	
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RB_TerminateDependentModules },
	CU_TEST_INFO_NULL
};


static CU_TestInfo TestArray_ReviewBufferWithSFRB [] = {
	{ "Initialize dependent modules", PVR_TESTS_RB_InitDependentModules },
	{ "Initialize PVR", PVR_TESTS_InitPVR },	
	{ "Start ReviewBuffer", PVR_TESTS_StartRB },	
	{ "Insert new events in RB", PVR_TESTS_InsertEventsIntoRB },
	{ "Stop ReviewBuffer", PVR_TESTS_StopRB },	
	{ "Set SFRB for some events", PVR_TESTS_SetSFRB },	
	{ "Cleanup ReviewBuffer", PVR_TESTS_CleanupRB },	
	{ "Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "Terminate dependent modules", PVR_TESTS_RB_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
	//{ "Standard review buffer with SFRB on some specific event" , PVR_TESTS_StartRBSetup,XPVR_TEST_NULL, TestArray_ReviewBufferWithSFRB},
	{ "Standard review buffer operations" , PVR_TESTS_StartRBSetup,XPVR_TEST_NULL, TestArray_ReviewBufferNormalFlow},
	{ " Review buffer operations using RB_Params" , PVR_TESTS_StartRBSetup,XPVR_TEST_NULL, TestArray_ReviewBuffer_UsingRB_Param},
	
	CU_SUITE_INFO_NULL
};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

PUBFUNC void XPVR_TEST_AddSuite_RB(void)
{
	CU_register_suites(SuitesArray); 
}

/*===========================================================================*/

PUBFUNC XSTATUS PVR_TESTS_RB_InitDependentModules(void)
{

	XDEBUG_DEFINE_FUNC(PVR_TESTS_RECORD_InitDependentModules)

	












	CTLG_PARTIAL_ENTRY	ctlg_entry;
	XSTATUS	status;
	XCATHANDLE cat_handle;
    static XBOOL IsFirstInit=XTRUE;

	bIsRBRecStarted = XFALSE;
	bIsRBRecStopped = XFALSE;


	startRB = XTRUE;
	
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











	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
	return status;
	
	
}


/*===========================================================================*/

PUBFUNC int PVR_TESTS_StartRBSetup(void)
{    
	int indx; 
	XTIME current_time;
  
	extern PUBFUNC void GMS_CONN_LoadEvents( EVENT_INFO *pst_event_info, int);	
	extern XSTATUS PVR_TESTS_SetCatalogScenario ( EVENT_INFO *, int  );
 
	PVR_TESTS_SetCatalogScenario ( evt_list, NO_OF_RB_EVENTS );

	TDATE_GetCurrent(&current_time);

	for(indx=0; indx<NO_OF_RB_EVENTS;indx++)
	{
		evt_list[indx].skevt_start_time = indx * 10;
	}


	printf ( "\nMY_DEBUG=> Test StartTime %d\n", current_time.time);

	/* Modify the start time of the events */
	evt_list[0].skevt_start_time = current_time.time - START_OFFSET_OF_FIRST_EVENT;
	printf ( "\nMY_DEBUG=> Start time of event[0] is %ld\n", evt_list[0].skevt_start_time);	
	for (indx=1;indx<NO_OF_RB_EVENTS;++indx)
	{		
		evt_list[indx].skevt_start_time = current_time.time + evt_list[indx].skevt_start_time - START_OFFSET_OF_FIRST_EVENT;
		printf ( "\nMY_DEBUG=> Start time of event[%d] is %ld\n", indx, evt_list[indx].skevt_start_time);	
}

	GMS_CONN_LoadEvents(&evt_list[1], (NO_OF_RB_EVENTS-1));
	PVR_TESTS_SetRCMCurrentScenario(E_RECORD_CONN_SYNC_TUNER_ASSIGNED_DISK_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC);

		
	startRecord = XTRUE;
	return 0;
}

/*===========================================================================*/

PUBFUNC void PVR_TESTS_StartRB (void)
{
	XLOCATOR		xDec;
	XLOCATOR		xSrc;
	XSTATUS 		status = X_OK;
	XPVR_RB_CONFIG	rb_start_config;
	extern PUBFUNC void GMS_StartEventMonitoring ( void );
	
	/* Fill destination decoder locator parameter */
	/*xDec.locator_type = XLOCATOR_TYPE_DECODER;*/
	xDec.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	xDec.type.decoder.decoder_id = 1;

	/* Fill source locator parameters */
	/*xSrc.locator_type = XLOCATOR_TYPE_EVENT_DVB_SI;*/
	xSrc.type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI;
	XUshortToTwoBytes((XUCHAR *)xSrc.type.event.event_id,1);
	XUshortToTwoBytes((XUCHAR *)xSrc.type.event.service_id,1);

	/* Fill RB start configuration parameters */
	rb_start_config.buffer_size = (30 * 60 * 1000 ); /* 30 mins */
	rb_start_config.split_duration = ( 4 * 60 * 1000 ); /* 4 mins */
	rb_start_config.timer_cut_duration = ( 30 * 1000 ); /* 30 seconds */
	rb_start_config.version = E_XPVR_RB_CONFIG_TYPE_VERSION1;

	/* Start RB */
	status = XPVR_RB_StartReviewBuffer(
								&xSrc,
								&xDec,
								&rb_start_config,
								&rb_handle );

	CU_ASSERT(status == XSTATUS_OK);

}

/*===========================================================================*/
	

PUBFUNC void PVR_TESTS_StartRB_UsingRBParamApi (void)
	{















































































			
	XPVR_RB_PARAMS_HANDLE pRb_params = XPVR_RB_PARAMS_HANDLE_ILLEGAL;
	XSTATUS status = XSTATUS_OK;
	XLOCATOR		xDec;
	XLOCATOR		xSrc;

	/* Fill destination decoder locator parameter */
	/*xDec.locator_type = XLOCATOR_TYPE_DECODER;*/
	xDec.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	xDec.type.decoder.decoder_id = 1;

	/* Fill source locator parameters */
	/*xSrc.locator_type = XLOCATOR_TYPE_EVENT_DVB_SI;*/
	xSrc.type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI;
	XUshortToTwoBytes((XUCHAR *)xSrc.type.event.event_id,1);
	XUshortToTwoBytes((XUCHAR *)xSrc.type.event.service_id,1);

		
	status = XPVR_RBParamsCreate (&pRb_params);
	CU_ASSERT(status == XSTATUS_OK);

	status = XPVR_RBParamsSetSplitDuration (pRb_params,( 4 * 60 * 1000 ));/*4 mins*/
	CU_ASSERT(status == XSTATUS_OK);

	status = XPVR_RBParamsSetBufferSize (pRb_params,(30 * 60 * 1000 ));/* 30 mins */
	CU_ASSERT(status == XSTATUS_OK);

	status = XPVR_RBParamsSetTimerCutDuration (pRb_params, ( 30 * 1000 ));/* 30 seconds */
	CU_ASSERT(status == XSTATUS_OK);

	status = XPVR_RB_StartReviewBufferEx(&xSrc,&xDec,pRb_params,&rb_handle);
		
	CU_ASSERT(status == XSTATUS_OK);

	status = XPVR_RBParamsDestroy (pRb_params);

	CU_ASSERT(status == XSTATUS_OK);



	}


/*===========================================================================*/


PUBFUNC void PVR_TESTS_InsertEventsIntoRB (void)
	{
	XSTATUS status = X_OK;
	/* start event monitoring */
	GMS_StartEventMonitoring (  );
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*40);

		


 }

/*===========================================================================*/

PUBFUNC void PVR_TESTS_StopRB (void)
{
	XSTATUS status = X_OK;
	
	status = XPVR_RB_StopReviewBuffer(rb_handle);
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	CU_ASSERT(status == XSTATUS_OK);
}

/*===========================================================================*/

PUBFUNC void PVR_TESTS_SetSFRB (void)
	{
	XSTATUS status = X_OK;

	printf ( "\nMY_DEBUG=> Setting SFRB for event 3 is TRUE\n" );

	XCATALOG_SetPropBool(
					0,
					3,
					E_XCATALOG_PROP_SAVE_FROM_RB,
					XTRUE );

	CU_ASSERT(status == XSTATUS_OK);
	}

/*===========================================================================*/

PUBFUNC void PVR_TESTS_CleanupRB (void)
	{
	XSTATUS status = X_OK;
	
	status = XPVR_RB_CleanupReviewBuffer(rb_handle);
	/*
    * Currently a delay for 5 seconds added roughly.
 	* Later it should be replaced with appripriate callback
 	* notification
	*/
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*10);
	CU_ASSERT(status == XSTATUS_OK);
}


/*===========================================================================*/


PUBFUNC void PVR_TESTS_RB_TerminateDependentModules ( void )
{
	PVR_TESTS_RCM_Term();
	PVR_TESTS_MW_terminate();
	startRecord = XFALSE;
	startRB = XFALSE;
	printf(" PVR_TESTS_RB_TerminateDependentModules start record set to FALSE \n");
	
	
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

PRVFUNC XSTATUS XUshortToTwoBytes(_out_ XUCHAR  *bts, _in_  XUSHORT val)
/*!<
  \Description: Separate an unsigned short to two bytes
  \Parameters:
      \- bts : The two bytes (output parameter).
      \- val : The unsigned short (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{    
  bts[0] = (val & 0xFF00) >> 8;
  bts[1] = (val & 0x00FF);
  
  return XSTATUS_OK;
}


