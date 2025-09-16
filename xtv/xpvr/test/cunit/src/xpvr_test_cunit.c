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
#include "live.h"
#include "live_pbag.h"
/* xutils include files */
#include "fsm.h"
#include "alarm.h"
/* test utilities include files */
#include "CUnit.h"
#include "xpvr_test_common.h"
#include "xpvr_test_description.h"
#include "xpvr_test_xconn_db.h"
#include "xpvr_test_mw_simulation.h"
#include "xpvr_test_basic_tests.h"
#include "xpvr_test_live_tests.h"
#include "xpvr_test_play_tests.h"
#include "xpvr_test_record_tests.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(PVR_TESTS) /* xpvr tests xdebug variable */
XDEBUG_DEFINE_VAR(XUTL)      /* xutils xdebug variable - defined here because 
								only specific files of xutils are compiled */
XDEBUG_DEFINE_VAR(STUB)      /* xtv_stubs xdebug variable - defined here because
								not all of xtv_stubs is included */

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif



 
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Holds the current running scenario - updated in each test before starting live etc. */
 static SCENARIO_CODE current_scenario = E_SCENARIO_CODE_NULL;
 static RCM_SCENARIO_CODE rcm_current_scenario = E_SCENARIO_CODE_NULL;

 /*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XPVR_TEST_AddSuite_Init(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static SCENARIO_FLAGS scenario_ctlg[] = {
	/* live scenarios */
	{ E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED},/*E_LIVE_FIRST*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_LIVE_CONN_SYNC_RUN_SYNC*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_LIVE_CONN_ASYNC_RUN_SYNC*/
	{ E_RETURN_PENDING_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},	/*E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_PANEL_CONFIG_SYNC_FREE_SYNC*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},/*E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED},/*E_LIVE_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED},/*E_LIVE_CONN_ASYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED*/
	{ E_RETURN_IP_ERR_ASYNC,E_RETURN_UNDEFINED,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED},/*E_LIVE_CONN_ASYNC_IP_ERROR_STOP_SYNC_FREE_SYNC*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_OK_SYNC},/*E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_SYNC*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_OK_ASYNC},/*E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_ASYNC*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_ERR_SYNC},/*E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_ERR_SYNC*/
	{ E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED}, 	/*E_LIVE_LAST*/

	/* play scenarios */
	{ E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED }, 	/*E_PLAY_FIRST*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_PLAY_CONN_SYNC_RUN_SYNC*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_PLAY_CONN_ASYNC_RUN_SYNC*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_PLAY_CONN_SYNC_RUN_ASYNC*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED },		/*E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED },		/*E_PLAY_CONN_SYNC_RUN_SYNC_STOP_ASYNC_FREE_SYNC*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED },		/*E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_ASYNC*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED },		/*E_PLAY_CONN_SYNC_RUN_SYNC_EOF_STOP*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED},		/*E_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED*/
	{ E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED,E_RETURN_UNDEFINED }, 	/*E_PLAY_LAST*/

	/*Transcode scenarios*/
	{ E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED,E_RETURN_OK_ASYNC,E_RETURN_UNDEFINED},		/*E_TRANSCODE_CONN_ALL_ASYNC*/
	{ E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED,E_RETURN_OK_SYNC,E_RETURN_UNDEFINED},		/*E_TRANSCODE_CONN_ALL_SYNC*/
	
};
static RCM_SCENARIO_FLAGS rcm_scenario_ctlg[] = {

	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE},/*tuner assigned for live tuning*/
	{E_RETURN_OK_SYNC,XTRUE,XFALSE,XFALSE,XFALSE,XFALSE},/*tuner is in pending state for live watching request*/
	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XTRUE,XFALSE,XFALSE},/*tuner and disc both are assigned for recording*/
	{E_RETURN_OK_SYNC,XFALSE,XTRUE,XTRUE,XFALSE,XFALSE},/*tuner conflict scenario*/
	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE},/*Disk full scenario*/
	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE},/*Live tuner last - never used*/
	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XFALSE,XTRUE,XTRUE},/*Transcode all assigned*/
	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XFALSE,XFALSE,XTRUE},/*Transcode Decoder pending*/
	{E_RETURN_OK_SYNC,XFALSE,XFALSE,XFALSE,XTRUE,XFALSE},/*Transcode Disk pending*/
};

static CU_TestInfo TestArray_LiveInit [] = {
	{ "[1] Initialise Dependent modules", PVR_TESTS_InitDependentModules},
	{ "[2] Initialise PVR", PVR_TESTS_InitPVR },	
	{ "[3] Set the current mode to PVR", PVR_TESTS_LIVE_SetPVRMode },	
	{ "[4] Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[5] Terminate dependent modules", PVR_TESTS_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
	{ XPVR_INIT_TERM_1, XPVR_TEST_NULL, XPVR_TEST_NULL, TestArray_LiveInit},
	CU_SUITE_INFO_NULL
};


extern XPROGRAM_ID	g_prog_id;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

void main(void)
{	
	printf("Start XPVR unit-test\n-------------------\n");

	/* initialize the CUnit test registry */
	CU_initialize_registry();// == CUE_SUCCESS);

	/* register tests suites */
	XPVR_TEST_AddSuite_Init(); 
	XPVR_TEST_AddSuite_RB();

	XPVR_TEST_AddSuite_Live();
	XPVR_TEST_AddSuite_Play();
	XPVR_TEST_AddSuite_Record();

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT	
	XPVR_TEST_AddSuite_Transcode();
#endif

	/* Run all tests using the automated interface */ 
	CU_set_output_filename("./XPVR"); //ConfigureOutput(); 
	CU_list_tests_to_file();
	CU_automated_run_tests();
	printf("\n*** %d/%d TEST(S) FAILED ***\n\n", CU_get_number_of_tests_failed(), CU_get_number_of_tests_run());

	XPVR_TEST_Cleanup_Record();
	/* End - Cleanup */
 	CU_cleanup_registry();
}


/*===========================================================================*/					
PUBFUNC XSTATUS PVR_TESTS_GetRCMCurrentScenarioFlags(RCM_SCENARIO_FLAGS *sFlags)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_GetRCMCurrentScenarioFlags)
	XSTATUS status;
	if ( rcm_current_scenario < E_RCM_SCENARIO_CODE_NULL && rcm_current_scenario >= E_LIVE_CONN_SYNC_TUNER_ASSIGNED) 
	{
		*sFlags = rcm_scenario_ctlg[rcm_current_scenario];
		printf(" PVR_TESTS_GetRCMCurrentScenarioFlags %d for prog_id %d ",rcm_current_scenario,g_prog_id);
		status = XSTATUS_OK;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "Unknown scenario code %%d", rcm_current_scenario);
		CU_ASSERT(0);
		sFlags = XNULL;
		status = XSTATUS_ERROR;
	}
	return status;
}


/*===========================================================================*/					
PUBFUNC XSTATUS PVR_TESTS_GetCurrentScenarioFlags(SCENARIO_FLAGS *sFlags)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_GetCurrentScenarioFlags)
	XSTATUS status;

	printf(" PVR_TESTS_GetCurrentScenarioFlags  current scenario is %d  \n ",current_scenario);

	
	if ( current_scenario < E_SCENARIO_CODE_NULL && current_scenario >= E_LIVE_FIRST) 
	{
		*sFlags = scenario_ctlg[current_scenario];
		status = XSTATUS_OK;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "Unknown scenario code %%d", current_scenario);
		CU_ASSERT(0);
		sFlags = XNULL;
		status = XSTATUS_ERROR;
	}
	return status;
}

/*===========================================================================*/					


PUBFUNC XSTATUS PVR_TESTS_GetScenarioFlags(SCENARIO_FLAGS *sFlags,SCENARIO_CODE scenario_index)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_GetScenarioFlags)
	XSTATUS status;

	printf(" PVR_TESTS_GetScenarioFlags  scenario index %d  \n ",scenario_index);
	
	if ( scenario_index < E_SCENARIO_CODE_NULL && scenario_index >= E_LIVE_CONN_SYNC_RUN_SYNC) 
	{
		*sFlags = scenario_ctlg[scenario_index];
		status = XSTATUS_OK;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "Unknown scenario code %%d", scenario_index);
		CU_ASSERT(0);
		sFlags = XNULL;
		status = XSTATUS_ERROR;
	}
	return status;
}

/*===========================================================================*/					
					


PUBFUNC XSTATUS PVR_TESTS_GetRCMScenarioFlags(RCM_SCENARIO_FLAGS *sFlags,RCM_SCENARIO_CODE scenario_index)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_GetRCMScenarioFlags)
	XSTATUS status;
	if ( scenario_index < E_RCM_SCENARIO_CODE_NULL && scenario_index >= E_LIVE_CONN_SYNC_TUNER_ASSIGNED) 
	{
		*sFlags = rcm_scenario_ctlg[scenario_index];
		status = XSTATUS_OK;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "Unknown scenario code %%d", scenario_index);
		CU_ASSERT(0);
		sFlags = XNULL;
		status = XSTATUS_ERROR;
	}
	return status;
}



/*===========================================================================*/					

PUBFUNC SCENARIO_CODE PVR_TESTS_GetCurrentScenario(void)
{

	printf(" PVR_TESTS_GetCurrent scenario %d  \n ",current_scenario);

	return current_scenario;
}
/*===========================================================================*/					

PUBFUNC RCM_SCENARIO_CODE PVR_TESTS_GetRCMCurrentScenario(void)
{

	
	return rcm_current_scenario;
}

/*===========================================================================*/					

XSTATUS PVR_TESTS_SetCurrentScenario(SCENARIO_CODE new_scenario)
{	
	XSTATUS stat;



		current_scenario=new_scenario;

	printf(" PVR_TESTS_SetCurrent scenario %d \n",new_scenario);
	
		stat = XSTATUS_OK;
	




	return stat;
}

/*===========================================================================*/					


/*===========================================================================*/					


XSTATUS PVR_TESTS_SetRCMCurrentScenario(RCM_SCENARIO_CODE new_scenario)
{	
	XSTATUS stat;


	printf(" PVR_TESTS_SetRCMCurrentScenario %d for prog_id %d new_scenario %d ",rcm_current_scenario,g_prog_id,new_scenario);

	if (new_scenario < E_RCM_SCENARIO_CODE_NULL && new_scenario >=  E_LIVE_CONN_SYNC_TUNER_ASSIGNED)
	{
		rcm_current_scenario=new_scenario;
		stat = XSTATUS_OK;
	}
	else
	{
		stat=XSTATUS_ERROR;
	}
	return stat;
}






/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void XPVR_TEST_AddSuite_Init(void)
{
	CU_register_suites(SuitesArray); 
}

