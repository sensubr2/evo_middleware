/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

  ===========================================================================
  VSS file:    $Workfile: XMWInit.c $    $Revision: 45 $
  VSS last change:    $Author: Bbabai $    $Date: 9/07/04 5:12p $    $Modtime: 9/07/04 5:12p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "opentvx.h"
#include "xtvtypes.h"
#include "xdebug.h"
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL 
  #include "core11_functions.h"
#endif

#include "plog.h"

/* platform-specific configurations */

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
  #define XMWINIT_CONFIG_USE_TRACE_FUNCTION
#if defined FOXTEL_7401_IQ2_2SR || defined FOXTEL_7401_IQ2_4SR || defined FOXTEL_7407_IQ1_5
#define COM_INIT com_init();
#else
#define COM_INIT COM_init();
#endif
  #define XMWINIT_CONFIG_XTV_SERVICE_TASK
#endif

#ifdef XTVSER_CONFIG_PROJECT_PDL
// TBD - can try to remove
  #define XMWINIT_CONFIG_NOT_USE_FATAL_ERROR
#endif

#ifdef XTVSER_CONFIG_PROJECT_SKYIT
  #define XMWINIT_CONFIG_DIRECT_PRINT
  #define TSL_NOTIFY_ENABLED
#endif


/* project include files */
#include "xtvser_common.h"
#include "xmwinit.h"
#include "xt_t048.h"
#include "xinit_common.h"
#include "alarm.h"
#include "bridge.h"
#ifdef XTVSER_CONFIG_XPUSH_ON 
#include "xpushoglue.h"
#endif
#include "epg_bridge.h" /*NA@NDS added in order to support messages from master to slave via the control task*/
#include "bdomoglue.h"
#include "xutils.h"
#include "rcm.h"
#include "ocp.h"
#include "tdate.h"
#include "pscser_common.h"  /* psc_main needs this include to compile */
#include "xinit_int.h"
#include "bgtask.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XTV_STEP_ALARM_SET				(XTV_STEP_XMW_STEP_RANGE_START+0xF)

/* Internal messages */
#define XTV_PROJECT_MSG_CLASS 		XTVSER_MSG_CLASS

#define XMWINIT_NOTIFY_TIME_ARRIVED		(XNOTIFY_TYPE_XTV_PROJECT_RANGE_START + 1) /* time is available in the STB */
#define XMWINIT_NOTIFY_CHECK_SVL_READY	(XNOTIFY_TYPE_XTV_PROJECT_RANGE_START + 2) /* check if SVL is ready */
#define XMWINIT_NOTIFY_XTV_SHUTDOWN	    (XNOTIFY_TYPE_XTV_PROJECT_RANGE_START + 3) /* should start XTV Shutdown */

/* for xdebug purpose */
#define _FILE_NAME_ "xmwinit_gen.c"

extern PUBFUNC XSTATUS PSC_GetFatalError (void);
extern char    *XTV_VER_VersionName(void);
#if defined XTV_TOOLS_UTILS_VERSION || defined XTV_BUILD_ROOT_VERSION
extern char    *MAKE_SYSTEM_VER_VersionName(void);
#endif //XTV_TOOLS_UTILS_VERSION || XTV_BUILD_ROOT_VERSION
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE("xmwinit.c", XINIT)

/* timer for polling until SVL is ready */
static ALARM_REL svl_notify;

#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK
static  void*		init_psc_sem=NULL;
#endif //XMWINIT_CONFIG_XTV_SERVICE_TASK

/* epg_counter for xinit internal debug use only!*/
/* the real epg_counter is maintained in xsetup */
static XBOOL epg_active = XFALSE;
/* counter number of epg_crash */
static int epg_crash_counter=0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
//extern void OCP_MessageHandler(_in_ optv_message *msg);
/*!<
  \Description: Handle a pvp Message.
  \Parameters:
      \- msg : The Message
  \Returns: None
\*===========================================================================*/

PRVFUNC void XTVServicesMWTimed (void);
#ifdef TSL_NOTIFY_ENABLED
void XTVServicesMWTuned (void);
#else
PRVFUNC void XTVServicesMWTuned (void);
#endif

PRVFUNC XSTATUS PollTODReady(_in_out_ ALARM_REL *pTimer);
PRVFUNC XSTATUS PollSVLReady(_in_out_ ALARM_REL *timer);

PRVFUNC void XTVServicesMWTimeArrived(void);

PRVFUNC XSTATUS XMWINIT_ReceiveMessage(XMSG * msg);

PRVFUNC void XMWINIT_MessageDebug(XMSG *msg, XBOOL IsSend);

extern void X_NDS_OS_AddExceptionHook(void);
extern void XChannelInit(void);
extern XSTATUS EMA_IsSvlExist (XBOOL *is_exist);

// CQ54660: added by Roee Friedman for Foxtel at 28.5.2008
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
extern void X_NDS_OS_Watchdog_Task(void *v);
extern void X_NDS_OS_Watchdog_Low(void *v);
int wdtid, lowtid, inttid;
#endif
// only for Foxtel, CQ 54660
#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK
/* */
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void X48_Notify_Application_Starting (_in_ const MW_APPLICATION_DESC *pMW_appl_desc)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_Application_Starting)

	secure_attb *app_attrib = XNULL;
	XSTATUS status;	

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
	E_APP_TYPE app_type = E_APP_TYPE_UNKNOWN;
	XBOOL isReady;
	
	XDEBUG_EAPIENTER_0(0u, "pMW_appl_desc: [-]");

	isReady = app_is_ready();
	status = BRIDGE_GetCurrentAppType(&app_type);
	XDEBUG_LOW_REPORT_2(0u, "Application type: %d (status: %d)\n", 
		app_type, status);
#endif

	UNUSED_ARG(status);
	/* re-initialize the XTV MW O-Native bridge */
	XChannelInit();							/* Bridge function initialization */
	FUNCTION_TABLE_SET(ONC_lib);			/* Table registration */
	
	status = BRIDGE_AppInit (app_attrib, XFALSE);
	XDEBUG_ASSERT(status == XSTATUS_OK);
	XDEBUG_EAPIEXIT_0(0u, "void");
}


/*===========================================================================*/
PUBFUNC void X48_Notify_Application_Stopped (_in_ const MW_APPLICATION_DESC *pMW_appl_desc)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_Application_Stopped)

	secure_attb *app_attrib = XNULL;
	XSTATUS status;	
	XUCHAR epg_name[] = "EPG_0";
	XCLIENT_ID client_id = 0;
	XBOOL term_play_fsm = XFALSE;
	XULONG xsetup_epg_crash_counter=0;

	XDEBUG_EAPIENTER_0(0u, "pMW_appl_desc: [-]");

	XDEBUG_LOW_REPORT_2(0u, "epg_active =%d. going to %s EPG crash recovery code\n", 
		epg_active, (epg_active==XTRUE)?"activate":"ignore");

	if (epg_active == XTRUE)
	{
		/* for internal xinit debug only we keep this counter. */
		epg_crash_counter++;
		status = XINIT_DebugDisplay();
	
		status = XCLIENT_FindByName(epg_name, &client_id);
		XDEBUG_LOW_REPORT_2(0u, "EPG client ID: %d, status: %d",
			client_id, status);

		XDEBUG_LOW_REPORT_0(0u, "Calling RCM_CloseAllOpenConflicts\n");
		//status = XRCM_CloseAllOpenConflicts(client_id);
		status = RCM_CloseAllOpenConflicts(client_id);
		XDEBUG_LOW_REPORT_1(0u, "status: %d\n", status);
		XDEBUG_LOW_REPORT_0(0u, "Calling RCM_ReleaseAllConflictsParams\n");
		status = RCM_ReleaseAllConflictsParams();
		XDEBUG_LOW_REPORT_1(0u, "status: %d\n", status);
		XDEBUG_LOW_REPORT_0(0u, "Calling Play_Term to close all Playback (including RB playback)\n");
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
		status = Play_Term(term_play_fsm);
#else
		status = PPlay_Term(term_play_fsm);
#endif
		XDEBUG_LOW_REPORT_1(0u, "status: %d\n", status);
		XDEBUG_LOW_REPORT_0(0u, "Calling XPVR_RB_StopReviewBuffer(XPVR_RB_HANDLE_ILLEGAL)\n");
		status = XPVR_RB_StopReviewBuffer(XPVR_RB_HANDLE_ILLEGAL);
		XDEBUG_LOW_REPORT_1(0u, "status: %d\n", status);
		XDEBUG_LOW_REPORT_0(0u, "Calling CATALOG_FinishProcessAllClient\n");
		status = CATALOG_FinishProcessAllClient(client_id);
		XDEBUG_LOW_REPORT_1(0u, "status: %d\n", status);
		XDEBUG_LOW_REPORT_0(0u, "Calling XCLIENT_Close\n");
		status = XCLIENT_Close(client_id); /* EPG already does that, which closed the catalog handles */
		XDEBUG_LOW_REPORT_1(0u, "status: %d\n", status);
		
		XSETUP_GetEPG_CRASH_COUNTER(&xsetup_epg_crash_counter);
		XDEBUG_LOW_REPORT_1(0u, "xsetup_epg_crash_counter BEFORE this EPG crash: %d\n", xsetup_epg_crash_counter);
		
		XSETUP_IncrementEPG_CRASH_COUNTER();

		XSETUP_GetEPG_CRASH_COUNTER(&xsetup_epg_crash_counter);
		XDEBUG_LOW_REPORT_1(0u, "xsetup_epg_crash_counter AFTER this EPG crash: %d\n", xsetup_epg_crash_counter);

	}
	
	UNUSED_ARG(status);
	status = BRIDGE_AppExit (app_attrib, XFALSE);
	XDEBUG_ASSERT(status == XSTATUS_OK);
#ifdef XTVSER_CONFIG_XPUSH_ON
	XPUSHOGLUE_AppExit();
#endif
    BDOMOGLUE_cleanup();
	XDEBUG_EAPIEXIT_0(0u, "void");
}
/*===========================================================================*/
PUBFUNC void XINIT_SetEPGActive(_in_ XBOOL epg_state)
{
	XDEBUG_DEFINE_FUNC(XINIT_SetEPGActive)

	XDEBUG_LOW_REPORT_2(0u, "current epg_active =%d, new epg_active state =%d\n", epg_active, epg_state);
	epg_active = epg_state;
}
/*===========================================================================*/
PUBFUNC void X48_Notify_Record_Permitted (void)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_Record_Permitted)

	XSTATUS status;

	UNUSED_ARG(status);

	XDEBUG_EAPIENTER_0(0u, "void");

	status = XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_RECORD_PERMITTED, XNULL);
	XDEBUG_ASSERT(status == XSTATUS_OK);
	XDEBUG_EAPIEXIT_0(0u, "void");
}


#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK
/*---------------------------------------------------*/
/* XTVServicesIsInitSemRequest: Request PSC init semaphore if such exists. */
/* --------------------------------------------------*/
void XTVServicesIsInitSemRequest(void)
{
	XSTATUS status;

	if ((status = X_NDS_OS_RequestSemaphore(init_psc_sem)) != NDS_OS_STATUS_OK)
	{
		XPSC_Printf("\nXTVServicesIsInitSemRequest: Error %d returned from X_NDS_OS_RequestSemaphore!\n", status);
	}
}

/*---------------------------------------------------
 XTVServicesIsInitSemRelease: Release PSC init semaphore if such exists.
 * --------------------------------------------------*/
void XTVServicesIsInitSemRelease(void)
{
	XSTATUS status;

	if ((status = X_NDS_OS_ReleaseSemaphore(init_psc_sem)) != NDS_OS_STATUS_OK)
	{
		XPSC_Printf("\nXTVServicesIsInitSemRelease: Error %d returned from X_NDS_OS_ReleaseSemaphore!\n", status);
	}
}

/*---------------------------------------------------------------------------*/
#endif //XMWINIT_CONFIG_XTV_SERVICE_TASK

PUBFUNC void XTVServicesMWRun(void)
/*!<
  \Description: XTVServices initialization and run - called by OpenTV during box init
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVServicesMWRun)

	XSTATUS status = X_OK;
	static ALARM_REL    tod_poll; /* TOD polling timer */

	XDEBUG_EAPIENTER_0(0u, "void");

// CQ 54660 - added by Roee Friedman at 28.0.2008
#ifdef BANNER_BUILD
	XDEBUG_Start();
	OcpTraceInit();
	return;
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)		/* debug code needs to be generated */
	X_NDS_OS_ADD_EXCEPTION_HOOK(); 
#endif
	

    PMON_Init();     /*PMON initialised */
 
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	{
		XULONG watchdog_handle;
		if ( X_NDS_OS_CreateProcess("Watchdog", X_NDS_OS_Watchdog_Task,100,1024,10,sizeof(int),&watchdog_handle) != X_NDS_OS_STATUS_OK) {
			XDEBUG_ERROR_0(0u, "Couldn't start the watchdog task!");
		}
		if ( X_NDS_OS_CreateProcess("LOWEST", X_NDS_OS_Watchdog_Low,X_NDS_OS_PRIORITY_99,1024,10,sizeof(int),&watchdog_handle) != X_NDS_OS_STATUS_OK) {
			XDEBUG_ERROR_0(0u, "Couldn't start the watchdog low priority task!");
		}
		wdtid  = taskNameToId("Watchdog");
		lowtid = taskNameToId("LOWEST");
		inttid = taskNameToId("vxInterruptTask");
	}
#endif
///////

#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK

/************enable use of trace function*****************/
#ifdef XMWINIT_CONFIG_USE_TRACE_FUNCTION
	COM_INIT
#endif // XMWINIT_CONFIG_USE_TRACE_FUNCTION
	
	XDEBUG_Init();
#ifndef SEM_DEBUG
	status = X_NDS_OS_CreateSemaphore(&init_psc_sem, 0);
#else
	status = X_NDS_OS_CreateSemaphore(&init_psc_sem, 0, "XMWINIT::semHndl");
#endif
	if (status != NDS_OS_STATUS_OK)
	{
		XPSC_Printf_Level1("\nXTVServicesMWRun: Error %d returned from X_NDS_OS_CreateSemaphore!\n",
			status);
	}

	XTVServiceTaskCreation();
#endif //XMWINIT_CONFIG_XTV_SERVICE_TASK

	status = XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_MW_READY, XNULL);
	XDEBUG_ASSERT(status == XSTATUS_OK);

	if (status == X_OK)
	{
		/* set TOD polling timer */
		tod_poll.milli        = 2000;
		tod_poll.repeat       = XTRUE;
		tod_poll.timer_proc   = PollTODReady;
		tod_poll.userdata     = 0;

		status = ALARM_SetREL(&tod_poll);
	}
	// not in pdl only
#if !defined XMWINIT_CONFIG_NOT_USE_FATAL_ERROR
	if(status != X_OK)
	{
		XUTIL_SetFatalErrorInfo(status, (XUCHAR *)"ALARM_SetREL failed");
	}
	XUTIL_SetInitStep(XTV_STEP_ALARM_SET);
#endif // XMWINIT_CONFIG_NOT_USE_FATAL_ERROR
	
#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK
	XTVServicesIsInitSemRelease();
#endif // XMWINIT_CONFIG_XTV_SERVICE_TASK

	// CQ54660 - added by Roee Friedman at 28.05.2008
#if defined(XTVSER_CONFIG_WATCHDOG_ON)
	X_NDS_OS_SetDeadLockState(DEADLOCK_HANDLING_ENABLED);
#endif
	
	
#ifdef PSC_MSG_DEBUG_ON
#ifdef XMWINIT_CONFIG_DIRECT_PRINT // only in SKIT
	o_printf("[%s]\n",XTV_VER_VersionName());
#if defined XTV_TOOLS_UTILS_VERSION || defined XTV_BUILD_ROOT_VERSION
	o_printf("[%s]\n",MAKE_SYSTEM_VER_VersionName());
#endif // XTV_TOOLS_UTILS_VERSION || defined XTV_BUILD_ROOT_VERSION
#endif // XMWINIT_CONFIG_DIRECT_PRINT 
#endif /* PSC_MSG_DEBUG_ON */
	
	XDEBUG_EAPIEXIT_0(0u, "void");
}

/*---------------------------------------------------------------------------*/
#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK 
//NOTE: currently called via XTVServicesMWInit to avoid changes in OpenTv
void XTVServicesMWAppInit(const secure_attb *app_attrib)
#else // SKIT, slyplus, pdl
PUBFUNC void XTVServicesMWInit(const secure_attb * app_attrib)
#endif //XMWINIT_CONFIG_XTV_SERVICE_TASK 
/*!<
  \Description: called by OpenTV whenever an application initializes
    
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifndef BANNER_BUILD
	
	MW_APPLICATION_DESC    mwAppDesc;
	
#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK
	
	/* re-initialize the XTV MW O-Native bridge */
	XChannelInit();                     /* Bridge function initialization */
	FUNCTION_TABLE_SET(ONC_lib);         /* Table registration */
	
#endif //XMWINIT_CONFIG_XTV_SERVICE_TASK
	
    mwAppDesc.app_id = 0;
    X48_Notify_Application_Starting(&mwAppDesc);
	
#endif /* BANNER_BUILD */

}


/*---------------------------------------------------------------------------*/
PUBFUNC void XTVServicesMWAppExit(const secure_attb * app_attrib)
/*!<
  \Description: called by OpenTV whenever an application exits
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifndef BANNER_BUILD
    MW_APPLICATION_DESC    mwAppDesc;
	
    mwAppDesc.app_id = 0;
    X48_Notify_Application_Stopped(&mwAppDesc);
#endif /* BANNER_BUILD */

}


/*---------------------------------------------------------------------------*/
PUBFUNC int XTVServicesMWHook(XMSG * msg)
/*!<
  \Description: called by OpenTV to pass messages
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XTVServicesMWHook)

	XBOOL 	msg_used  = XFALSE;
    XSTATUS	status    = X_OK;
	
    UNUSED_ARG(status);

#ifndef XMWINIT_CONFIG_XTV_SERVICE_TASK /* SKIT, slyplus, pdl */
	//XDEBUG_MSG_0( 0u, XDEBUG_Get_Msg_Name(msg->type));
#endif /* XMWINIT_CONFIG_XTV_SERVICE_TASK */

	XMWINIT_MessageDebug(msg, XFALSE);
	
	XDEBUG_HIGH_REPORT_4(0u, "Message received: class=%d, type=%d, info.l[o]=%08x, info.l[1]=%08x\n", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);

	if (msg->msg_class==XTVSER_MSG_CLASS) 
	{       
		if ( ((msg->type >= E_XNOTIFY_TYPE_EXTERNAL_FIRST) &&
			 (msg->type <= E_XNOTIFY_TYPE_EXTERNAL_LAST))||/*NA@NDS added in order to support messages from master to slave via the control task*/
			 ((msg -> XTYPE >= E_XNOTIFY_TYPE_SKY_EPG_RANGE_START) && 
			 (msg -> XTYPE <= E_XNOTIFY_TYPE_SKY_EPG_RANGE_END)) )

		{
			status = BRIDGE_ReceiveMessage (msg);
			return X_OK;
		}

		if ( (msg->type >= XNOTIFY_TYPE_PSC_RANGE_START) && 
			 (msg->type <= XNOTIFY_TYPE_PSC_RANGE_END) ) 
		{
			status = XTV_ReceiveMessage (msg, &msg_used);
			return X_OK;
		}
		
		if ( (msg->type >= XNOTIFY_TYPE_RCM_RANGE_START) && 
			 (msg->type <= XNOTIFY_TYPE_RCM_RANGE_END) ) 
		{
			status = RCM_ReceiveMessage (msg);
			return X_OK;
		}

		if ( (msg->type >= XNOTIFY_TYPE_XUTILS_RANGE_START) && 
			 (msg->type <= XNOTIFY_TYPE_XUTILS_RANGE_END) ) 
		{
			status = XUTIL_ReceiveMessage (msg, &msg_used);
			return X_OK;
		}
#ifdef XTVSER_FEATURE_PDL
		if ( (msg->type >= XNOTIFY_TYPE_IMPEXP_RANGE_START) && 
			 (msg->type <= XNOTIFY_TYPE_IMPEXP_RANGE_END) ) 
		{
			status = IMPEXP_ReceiveMessage (msg, &msg_used);
			return X_OK;
		}
#endif /* XTVSER_FEATURE_PDL */
		if ( (msg->type >= XNOTIFY_TYPE_XTV_PROJECT_RANGE_START) && 
			 (msg->type <= XNOTIFY_TYPE_XTV_PROJECT_RANGE_END) ) 
				{
			status = XMWINIT_ReceiveMessage (msg);
			return X_OK;
		}
	}
	
#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK
	EMA_ReceiveMessage(msg);
	EMH_ReceiveMessage(msg);
	XWL_MessageHandler(msg);
#else
	OCP_MessageHandler((optv_message *)msg);
#endif	/* XMWINIT_CONFIG_XTV_SERVICE_TASK  */
#ifdef XTVSER_CONFIG_PLATFORM_PC
	OCP_TSL_MessageHandler ((optv_message *)msg, 0);
#endif

	return X_OK;
}


/*---------------------------------------------------------------------------*/
PUBFUNC void XTVServicesCAHook(XMSG * msg)
/*!<
  \Description: hook for CA messages
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XMSG psc_msg; /* use internal variable to avoid changing original message */

	/* Sara changed to set msg type and class and call general send message instead of XCA function */
	psc_msg.msg_class = XTVSER_MSG_CLASS;
	psc_msg.type = E_PSC_NOTIFY_INTERNAL_CA;
	psc_msg.info.l[0] = msg -> info.l[0];
	psc_msg.info.l[1] = msg -> info.l[1];
	XTVServicesMWSendMsg(&psc_msg);

	return;
}


/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XTVServicesMWSendMsg (XMSG *msg)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVServicesMWSendMsg)

	XSTATUS stat = X_OK;

#ifndef XMWINIT_CONFIG_XTV_SERVICE_TASK
	int ret_val;
	//XDEBUG_MSG_0( 0u, XDEBUG_Get_Msg_Name(msg->type));
#endif

	XMWINIT_MessageDebug(msg, XTRUE);

#ifdef XMWINIT_CONFIG_XTV_SERVICE_TASK

	stat = XTVServicesSendMessage((optv_message*)msg);

	return stat;

#else /* SKIT, slyplus, pdl */
	ret_val = ctl_post_message ((optv_message *)msg);
	if (ret_val == BAD)
	{
		stat = X_ERROR;
		XDEBUG_ERROR_0(0u, "Send Message Failed!!!\n");
		XDEBUG_ASSERT (stat == XSTATUS_OK);
	}
	
	return (stat);

#endif /* XMWINIT_CONFIG_XTV_SERVICE_TASK */

}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC(XINIT_DebugDisplay)

	XDEBUG_LOW_REPORT_1(0u, "Internal EPG counter in xinit: epg_crash_counter ++: %d\n", epg_crash_counter);

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XTVServicesMWTimed (void)
/*!<
  \Description: function that is called when time becomes available in the STB
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XMSG            msg;

    msg.msg_class=XTV_PROJECT_MSG_CLASS;
    msg.type= XMWINIT_NOTIFY_TIME_ARRIVED;
    XTVServicesMWSendMsg(&msg);
}


/*---------------------------------------------------------------------------*/
PRVFUNC void XTVServicesMWTimeArrived(void)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_TIME_AVAILABLE, XNULL);

	/* Start SVL polling timer */
	svl_notify.milli		= 1000;
	svl_notify.repeat		= XFALSE;
	svl_notify.timer_proc	= PollSVLReady;
	svl_notify.userdata		= 0;

	ALARM_SetREL(&svl_notify);
}


/*---------------------------------------------------------------------------*/
#ifdef TSL_NOTIFY_ENABLED
void XTVServicesMWTuned (void)
#else
PRVFUNC void XTVServicesMWTuned (void)
#endif
/*!<
  \Description: function that is called when tune info (tsl+svl) becomes available in the STB
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_SI_INFO_AVAILABLE, XNULL);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PollTODReady(_in_out_ ALARM_REL *pTimer)
/*!<
  \Description:
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XTIME  date_time;
    XSTATUS     status;

    status = TDATE_GetCurrent(&date_time);

    if (status == X_OK) 
	{
        ALARM_ClearREL(pTimer);
        XTVServicesMWTimed () ;
    }

    return (X_OK);
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PollSVLReady(_in_out_ ALARM_REL *timer)
/*!<
  \Description: Timer notify function that checks whether SVL is available.
  \Parameters:
    \- timer - the timer that triggered this function.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XMSG            msg;

	ALARM_ClearREL(timer);

    msg.msg_class=XTV_PROJECT_MSG_CLASS;
    msg.type= XMWINIT_NOTIFY_CHECK_SVL_READY;
    XTVServicesMWSendMsg(&msg);

	return (X_OK);
}


/*---------------------------------------------------------------------------*/
void UIMS_MessageHandler(_in_ optv_message *msg)
/*!<
  \Description: function to handle user interface
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifdef TEST_APP
	TESTAPP_UimsMessageHandler(msg);
#elif defined EP2TESTAPP
	EP2TESTAPP_UimsMessageHandler(msg);
#endif
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XMWINIT_ReceiveMessage(XMSG *msg)
/*!<
  \Description: 
  \Parameters: 
      \- msg : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
    
    XDEBUG_DEFINE_FUNC(XMWINIT_ReceiveMessage)
    
	XBOOL	svl_ready	= XFALSE;
	XSTATUS status = X_OK;

	switch (msg->type)
	{
		case XMWINIT_NOTIFY_TIME_ARRIVED:
			XTVServicesMWTimeArrived();
			break;

		case XMWINIT_NOTIFY_CHECK_SVL_READY:
			/* Check whether svl exists */
			status = EMA_IsSvlExist(&svl_ready);
			if ((status == X_OK) && (svl_ready == XTRUE)) 
			{
              			XDEBUG_LOW_REPORT_0(0u, "SVL is ready\n");
				XTVServicesMWTuned();
				X48_Notify_Record_Permitted();
			} 
			else 
			{
				/* if svl is not yet ready, then reset timer */
				ALARM_SetREL(&svl_notify);
			}
			break;
		case XMWINIT_NOTIFY_XTV_SHUTDOWN:
			XINIT_XTV_Shutdown();
			break;
		default :
			break;
	}

	return X_OK;
}



/*---------------------------------------------------------------------------*/
PRVFUNC void XMWINIT_MessageDebug(XMSG *msg, XBOOL IsSend)
/*!<
  \Description: Trace the number of user class messages that had been send and receive.
  \Parameters: 
      \- msg : The message
      \- IsSend :True if send the message and false is we receive it.
  \Returns: None
\*---------------------------------------------------------------------------*/
{
#ifdef PSC_MSG_DEBUG_ON
	XDEBUG_DEFINE_FUNC(XMWINIT_MessageDebug)

	static XLONG queued_msgs_counter=0; /* Counter for all queued messages */
	static XLONG queued_msgs_by_type [(XNOTIFY_TYPE_PSC_RANGE_END - XNOTIFY_TYPE_PSC_RANGE_START) + 1]; /* Counters for PSC queued messages by type */
	int i;


	/* Count only msgs of XTVSER class */
	if (msg->msg_class != XTVSER_MSG_CLASS)
		return;

	if (IsSend == XTRUE)
	{
		queued_msgs_counter++;

		if ( (msg->type >= XNOTIFY_TYPE_PSC_RANGE_START) && (msg->type < XNOTIFY_TYPE_PSC_RANGE_END) ) 
		{
			queued_msgs_by_type[(msg->type)-XNOTIFY_TYPE_PSC_RANGE_START]++;
		}
		/* Print warnings when there are too many queued messages. */
		if (queued_msgs_counter > 100) 
		{
			XDEBUG_LOW_REPORT_1(0u, "\n!!!! PSC QUEUED MESSAGES: %d\n",queued_msgs_counter);
			for (i=0; i<(XNOTIFY_TYPE_PSC_RANGE_END - XNOTIFY_TYPE_PSC_RANGE_START); i++) 
			{
				if (queued_msgs_by_type[i] > 5) 
				{
					XDEBUG_WARNING_2(0u, "!!!! msgs of type %d: %d\n",XNOTIFY_TYPE_PSC_RANGE_START+i,queued_msgs_by_type[i]);
				}
			}
		}
	}
	else
	{
		queued_msgs_counter--;
		if  ( (msg->type >= XNOTIFY_TYPE_PSC_RANGE_START) && (msg->type < XNOTIFY_TYPE_PSC_RANGE_END) ) 
		{
			queued_msgs_by_type[(msg->type)-XNOTIFY_TYPE_PSC_RANGE_START]--;
		}
	}

#endif
}

/*===========================================================================*/
PUBFUNC void X48_XTVServicesMWShutdown(void *reserved)
{
	XDEBUG_DEFINE_FUNC(X48_XTVServicesMWShutdown)
	
	XMSG  msg;
	
	XDEBUG_EAPIENTER_0(0u, "[-]");

	/* send the bgtask a SHUTDOWN message */
	
	msg.XCLASS	= BGTASK_MSG_CLASS_XUTILS;
	//msg.XTYPE	= E_XUTILS_MSG_TYPE_XTV_SHUTDOWN;
	msg.XTYPE	= XMWINIT_NOTIFY_XTV_SHUTDOWN;
	
#ifdef XTVSER_CONFIG_BGTASK_ON
	BGTASK_SendMessage(&msg);
#endif

	XDEBUG_EAPIEXIT_0(0u, "void");
}
