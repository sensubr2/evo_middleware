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
#include "xpvr_test_basic_tests.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

#define XINIT_TAG_XPVR		2 // Part of the input to pvr_entermode

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XBOOL IsFirstInit = XTRUE;

static XBOOL IsTerminating = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS PVR_TESTS_InitOtherComp(void);

PRVFUNC void XInitEnterModeCallback	(_in_	XSYSTEM_MODE_BITMASK 	required_mode,
					 _in_	XSTATUS			mode_status,
					 _in_	XULONG 			compTag);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XBOOL PVR_TESTS_IsTerminating (void)
{
	return IsTerminating;
}

PRVFUNC void XInitEnterModeCallback	(_in_	XSYSTEM_MODE_BITMASK 	required_mode,
					 _in_	XSTATUS			mode_status,
					 _in_	XULONG 			compTag)
{
	/* This callback is called by an XTV component, which implements the EnterMode function asynchronously
		The required_mode indicates the mode parameter that was paased to the EnterMode function.
		The mode-status indicates the completetion status of the mode's initialization, inside the component.
		The compTag identify the XTV component that called this callback. */

	/* currently do nothing... */
	return;
}
/*===========================================================================*/		
PUBFUNC void PVR_TESTS_InitLiveXPVR(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_InitLiveXPVR)
	XSTATUS stat;

	stat = PVR_TESTS_InitOtherComp();
	CU_ASSERT(stat == XSTATUS_OK);
    	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XPVR);
	CU_ASSERT(stat == XSTATUS_OK);
    	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XPVR);
	CU_ASSERT(stat == XSTATUS_OK);
   
	// TBD
	//return;
}

/*===========================================================================*/					
PUBFUNC void PVR_TESTS_InitFullXPVR(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_InitFullXPVR)
	XSTATUS stat;
	

	
	stat = PVR_TESTS_InitOtherComp();
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_Init();
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XPVR);
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XPVR);
	CU_ASSERT(stat == XSTATUS_OK);
    	stat = PVR_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XPVR);
	CU_ASSERT(stat == XSTATUS_OK);
    	stat = PVR_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XPVR);
	CU_ASSERT(stat == XSTATUS_OK);
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);

	//stat = LIVE_Init();
	//CU_ASSERT(stat == XSTATUS_OK);
	//printf("\nXPVR_TEST_InitLIVE- exiting\n");
	//stat = PSC_RCM_Init();
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat = Pbag_Init();
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat=PANEL_Init(SYSTEM_MODE_FULL_PVR);
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat = DTUNE_Init ();
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat = Record_Init ();
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat = Play_Init ();
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat = VODPlay_Init ();
	//CU_ASSERT(stat == XSTATUS_OK);
	///*stat = ImportTracker_Init ();
	//stat = ImportListener_Init ();
	//stat = PPC_Init();*/
	//stat = RB_Init ();
	//CU_ASSERT(stat == XSTATUS_OK);
	//stat = PSC_RCM_Run ();
	//CU_ASSERT(stat == XSTATUS_OK);
	//printf("\nPVR_TESTS_InitXPVR- exiting\n");

}

/*===========================================================================*/					
PUBFUNC void PVR_TESTS_TermXPVR(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_TermXPVR)
	XSTATUS stat;
	XCATHANDLE	db;
	
	XCATALOG_Lock (0);

	IsTerminating = XTRUE;

 /*   stat = Play_SetIsPlaybackDisabled(XTRUE);
    stat = Record_SetIsRecordDisabled(XTRUE);*/

	stat = PVR_Term();
	CU_ASSERT(stat == XSTATUS_OK);
	stat = Pbag_Term ();
	CU_ASSERT(stat == XSTATUS_OK);
			/* Close DB */
	CATALOG_GetHandle(&db);
	stat = SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(&db);
	stat = XCATALOG_Close(db);
	PVR_TESTS_CAT_SetHandle(XCATHANDLE_ILLEGAL);
	stat = PSC_RCM_Term ();
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PANEL_Shut();
	CU_ASSERT(stat == XSTATUS_OK);

	ALARM_Term();

	XCATALOG_Unlock (0);

	//stat = X_NDS_OS_Term();
	//stat = Play_SetIsPlaybackDisabled(XFALSE);
 //   stat = Record_SetIsRecordDisabled(XFALSE);
	IsTerminating = XFALSE;
	
}

/*===========================================================================*/					
PUBFUNC void PVR_TESTS_BasicInit(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_BasicInit);

	PVR_TESTS_InitFullXPVR();
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_InitOtherComp(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_InitOtherComp)

	XSTATUS	status;
	XCATHANDLE cat_handle;

	

	XDEBUG_Init();
	XDEBUG_Start();
	if (IsFirstInit == XTRUE)
	{	
			PVR_TESTS_MW_init();
			IsFirstInit = XFALSE;
	}
	else 
	{
		XDEBUG_LOW_REPORT_0( 0u, "\nPVR_TESTS not running MW_Init\n");
	}
	status = ALARM_Init();
	CU_ASSERT(status == XSTATUS_OK);
	SQLITE_XCATALOG_SIM_Init();
	XCATALOG_Open(&cat_handle, "XPVR_CAT_HANDLE");
	PVR_TESTS_CAT_SetHandle(cat_handle);	
	PVR_TESTS_InitXconnDb();

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
	return status;
}


