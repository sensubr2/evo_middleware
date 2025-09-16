/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

  ===========================================================================
  VSS file:    $Workfile: XMWInit.c $    $Revision: 38 $
  VSS last change:    $Author: Skroner $    $Date: 10/29/04 8:40p $    $Modtime: 10/29/04 6:49p $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"

/* project include files */
#include "xinit.h"
#include "xt_t048.h"
#include "pscser_common.h"  /* psc_main needs this include to compile */
#include "deviceman.h"		/* deviceman external api file */
#include "rcm.h"			/* rcm external api file */
#include "xsetup.h"			/* xsetup external api file */
#include "xclient.h"
#include "xporting.h"
#include "xdebug.h"
#include "xkwords.h"
#include "xinit_common.h"
#include "xdb.h"
#include "xtvtypes.h"
#include "xutils.h"
#include "xdevman_xtv.h"
#include "xclient.h"
#include "xinit_int.h"
#include "xmwinit.h"
#include "xinit_bg_task.h"
#include "xtv_event_profiling.h"


#ifdef XTVSER_CONFIG_XDAT_ON
#include "xdat.h"
#endif
#include "meta_def.h"

#ifndef XTVSER_CONFIG_PLATFORM_UEC1
void           CoreDebug(const char* msg_str, ...);
#endif

#ifdef ENABLE_XTV_EVENT_PROFILING
extern EVENT_PROFILE PSC_EventProfile;
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PSC_MSG_DEBUG_ON PSC_DEBUG_ON
#define XMW_MSG_CLASS PSC_MSG_CLASS

typedef enum XMW_INIT_MSGS_
{
   //    XMW_NOTIFY_FIRST = (E_PSCGLUE_NOTIFY_END + 100),
    XMW_NOTIFY_FIRST = (800),
    XMW_NOTIFY_TIME_ARRIVED,
	XMW_NOTIFY_CHECK_SVL_READY,
	XMW_NOTIFY_LAST
} XMW_INIT_MESSAGES;

/*
	these message are sent when the core makes
	a callback (In the core context) to perform
	operations in the PSC task context.
*/
/*
typedef enum XINIT_SERIALIZE_MSGS_ {
	XINIT_SERIALIZE_FIRST = XMW_NOTIFY_LAST + 200,
	XINIT_SERIALIZE_XMW_RECORD_PERMITTED,
	XINIT_SERIALIZE_XMW_TIME_AVAILABLE,
	XINIT_SERIALIZE_XTV_DISK_AVAILABLE,
	XINIT_SERIALIZE_XTV_DISK_UNAVAILABLE,
	XINIT_SERIALIZE_XTV_CLIENT_ENTERED_MODE,
	XINIT_SERIALIZE_XTV_CLIENT_STOPPED_DEVICE,
	XINIT_SERIALIZE_LAST
}XINIT_SERIALIZE_MSGS;
*/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	#define XMWINIT_PSC_TASK_STACK_SIZE		(16384*3)
#else
	#define XMWINIT_PSC_TASK_STACK_SIZE		16384
#endif

#define XMWINIT_PSC_TASK_QUEUE_SIZE		250
#define	XMWINIT_PSC_TASK_PRIORITY		X_NDS_OS_PRIORITY_78

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xmwinit.c", XINIT)

#if defined XTV_BUILD_ROOT_VERSION
extern char*            MAKE_SYSTEM_VER_VersionName(void);
#endif // XTV_BUILD_ROOT_VERSION

/*
  semaphore declared in NdsCore sync'ing the initlization between all
  the tasks in the system.
*/
extern	void*			task_sync_sem;

static	unsigned long	XTVServicesProcessHandle;

#ifdef PSC_MSG_DEBUG_ON
static XULONG           queued_msgs_counter = 0;   /* Counter for all queued messages */

//  static XULONG queued_msgs_by_type [E_PSCGLUE_NOTIFY_END - E_PSCGLUE_NOTIFY_START]; /* Counters for PSC queued messages by type */
static XULONG           queued_msgs_by_type[XNOTIFY_TYPE_PSC_RANGE_END - XNOTIFY_TYPE_PSC_RANGE_START + 1];              /* Counters for PSC queued messages by type */
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSTATUS                 XTVServicesMWSendMsg(XMSG* msg);
XSTATUS                 XmwInitMessageLoop(XMSG* msg);
int                     XTVServicesMWHook(XMSG*    msg);

/*static void XMW_HANDLER_TIME_Available(void);*/
/*static void XMW_HANDLER_Record_Permitted(void);*/
PRVFUNC XSTATUS         XMWINIT_ReceiveMessage(XMSG* msg);
PRVFUNC void StartPvrOnInternalDisk(void);

#ifndef CDI
PRVFUNC void StartHighInit(void);
#endif

/*void XmwInitChangeContext (XINIT_SERIALIZE_MSGS function_id);*/
void                    TaskXTVServices(void* data);
extern  int XmallocInit(void);
extern  XSTATUS XUTIL_Init(void);
extern XSTATUS          XPUSHSEQ_Init(void);
extern XSTATUS          XPUSHSEQ_StartTask(void);
extern XSTATUS          XPUSHSEQ_TimeArrived(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* stubs : */
void X48_Notify_Application_Starting(const MW_APPLICATION_DESC*    pMW_appl_desc)
{
}

#if 0

/*---------------------------------------------------------------------------*/
void XTVServicesMWRun(void)
/*!<
  \Description: XTVServices initialization and run - called by TaskXTVServices upon
				I
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XTVServicesMWRun)

	XSTATUS status = X_OK;
	int          metaMessageLevel = META_MESSAGE_NONE;
	XDEVMAN_POWER_SAVE_MODE ePowerSaveMode;
	XBOOL bDevicesReady = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE internalDeviceHandle = XDEVMAN_ILLEGAL_HANDLE; 
	XDEVMAN_LOGICAL_DEVICE_HANDLE flashDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE xdbDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;

#ifndef CDI
	/* KTAL: on CDI platform this init is in the driver's init */
	/*
	 uncomment to format disk
	 XTVFS_Format ("A:");*/
   if(status == X_OK)
	{
      if(status == XSTATUS_OK)
		{
			status = XTVFS_Init();			/* Initialize FileSystem */
         if(status != XSTATUS_OK)
			{
            XDEBUG_ERROR_1(0u,
                           "NDS : XINIT_MWXTVServicesEnterRunStage : XTVFS_Init failed, error = %d !!!!!\n",
                           status);
            XUTIL_SetFatalErrorInfo(XSTATUS_DISK_FAIL, (XSTRING) "XTVFS Init failed");
			}
		}

      if(status == XSTATUS_OK)
		{
			/* Initialize Metadata */
         status = MetaInit(metaMessageLevel);
         if(status != XSTATUS_OK)
			{
            XDEBUG_ERROR_2(0u,
                           "NDS : XINIT_MWXTVServicesEnterRunStage : MetaInit failed, metaMessageLevel = %d, metaStatus = %d !!!!!\n",
                        metaMessageLevel,
                           status);

				/* At present, no error value exist in 37 for MetaData init failure. Hence setting a generic error */
            XUTIL_SetFatalErrorInfo(XSTATUS_ERROR, (XSTRING) "MDI Init failed");
			}
		}

      /*		status = XTVMA_Init();*/
	}
#endif /* CDI */

	status = ALARM_Init();
	XDEBUG_ASSERT(status == XSTATUS_OK);

	/* device man calls Xdevman, which is dependent on Xmalloc */
	status = XmallocInit();
	XDEBUG_ASSERT(status == XSTATUS_OK);

	status =  XDEVMAN_Init();
	XDEBUG_ASSERT(status == XSTATUS_OK);

	/* Register to Xdevman as a user */
	status = XINIT_XTV_RegisterDevmanUser();
	XDEBUG_ASSERT(status == XSTATUS_OK);

	/* Set power-save-mode for all connected devices */
   if((XBOOL) XTVSER_DEFAULT_DISK_POWER_SAVE_MODE == XTRUE)
   {
		ePowerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_ON;
	}
   else
   {
		ePowerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_OFF;
	}

	status = XINIT_XTV_SetDevicesPowerSaveMode(ePowerSaveMode);
	XDEBUG_ASSERT(status == XSTATUS_OK);

	/* Hold the disks during init process */
	status = XINIT_XTV_SetDevicesNeed(XDEVMAN_DEVICE_NEED_SHARE);
	XDEBUG_ASSERT(status == XSTATUS_OK);

   /* Has to be after DEVICEMAN_Init() because it depend on it to be ready
      For debug to disk feature */
	XDEBUG_Start();
	
	bDevicesReady = XInitWaitForNeededDevices(&internalDeviceHandle, &flashDeviceHandle);
	XDEBUG_ASSERT(bDevicesReady);

	status = XDB_Init();  /* NEW DB */
	XDEBUG_ASSERT(status == XSTATUS_OK);

	/* In SHREK2 - XDB uses Flash for primary db. In other project - XDB uses internal disk */
   if(flashDeviceHandle != XDEVMAN_ILLEGAL_HANDLE)
   {
		xdbDeviceHandle = flashDeviceHandle;
      XDEBUG_LOW_REPORT_1(0u,
                          "XDB uses Flash as primary device. device-handle=0x%x",
                          flashDeviceHandle);
	}
   else
   {
		xdbDeviceHandle = internalDeviceHandle;
      XDEBUG_LOW_REPORT_1(0u,
                          "XDB uses internal-disk as primary device. device-handle=0x%x",
                          internalDeviceHandle);
	}

	status = XDB_UseDevice(xdbDeviceHandle, XDB_DEVICE_PRIMARY);
	XDEBUG_ASSERT(status == XSTATUS_OK);
	status = XDB_UseDevice(internalDeviceHandle, XDB_DEVICE_BACKUP);
	XDEBUG_ASSERT(status == XSTATUS_OK);
	status = XDB_UseDevice(internalDeviceHandle, XDB_DEVICE_ROLLBACK);
	XDEBUG_ASSERT(status == XSTATUS_OK);
	status = XDB_UseDevice(internalDeviceHandle, XDB_DEVICE_TEMP);
	XDEBUG_ASSERT(status == XSTATUS_OK);

    status = XCLIENT_Init();
	XDEBUG_ASSERT(status == XSTATUS_OK);

	status = XSETUP_Init();  /* NEW DB */
	XDEBUG_ASSERT(status == XSTATUS_OK);

   if(status == X_OK)
   {
	   status = XUTIL_Init();  /* Initialize XUTIL */
   }

#ifdef XTVSER_CONFIG_PSC_ON

    status = RCM_Init();
	XDEBUG_ASSERT(status == XSTATUS_OK);

#ifndef XTVSER_CONFIG_PLATFORM_UEC1
   CoreDebug("xmwinit  RCM_Init returned status = %d", status);
#endif
        status = XINIT_XTV_Init();                       /* PSC Initialization */
		XDEBUG_ASSERT(status == XSTATUS_OK);
#ifndef XTVSER_CONFIG_PLATFORM_UEC1
   CoreDebug("xmwinit  XINIT_XTV_Init returned status = %d", status);
#endif

		status = XINIT_XTV_Run();                        /* PSC Run */
		XDEBUG_ASSERT(status == XSTATUS_OK);
#ifndef XTVSER_CONFIG_PLATFORM_UEC1
   CoreDebug("xmwinit  XINIT_XTV_Run returned status = %d", status);
#endif
		status = RCM_Run();
		XDEBUG_ASSERT(status == XSTATUS_OK);

   if(status == X_OK && g_IsTimeArrived == 1)
   {
		    RCM_MW_Tuned();
   }
		else
   {
			g_RcmAlreadyRun = 1;

   }

#ifndef XTVSER_CONFIG_PLATFORM_UEC1
   CoreDebug("xmwinit  RCM_Run returned status = %d", status);
#endif

#endif

#ifdef XTVSER_FEATURE_PDL
   status = IMPEXP_Init();
	XDEBUG_ASSERT(status == XSTATUS_OK);
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
	status = XPUSHSEQ_Init();
	XDEBUG_ASSERT(status == XSTATUS_OK);

	status = XPUSHSEQ_StartTask();
	XDEBUG_ASSERT(status == XSTATUS_OK);

#endif

#ifdef XTVSER_CONFIG_RPC_ON
	XRemoteMsg_Init(1);     /* Harmonizer should to be initialized before XRemoteMsg */
	XRPC_Init();   			/* XRPC Initialization */
	XRPC_MODULES_Init();

#elif defined XTVSER_CONFIG_MPSC_ACTIVE
	MPSC_Init();

#elif defined XTVSER_CONFIG_HARMONIZER_ON

	HARMONIZER_Init(0);   		/* Harmonizer Initialization */
#endif

    /*Customize all modules in XTV version changed */
   status = XSETUP_SetXTVVersionID(XTV_VERSION_NUMBER);
   if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "XSETUP_SetXTVVersionID return - &d\n", status);
	}

	/* release the disks at the end of init process */
	status = XINIT_XTV_SetDevicesNeed(XDEVMAN_DEVICE_NEED_NONE);
	XDEBUG_ASSERT(status == XSTATUS_OK);

#ifdef XTVSER_CONFIG_POWER_SAVE_MODE_ON
	/* KTAL: this command sets the timer to shut down the device power.
		start it only if power save mode feature is on */
	/* after init of all components enable the device manager power control of devices */
	status = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
	XDEBUG_ASSERT(status == XSTATUS_OK);
#endif /* XTVSER_CONFIG_POWER_SAVE_MODE_ON */

#ifdef XTVSER_CONFIG_XDAT_ON
        XDAT_ENGINE_Run(E_XDAT_TEST_XDAT_REGULAR_TESTS);
	XDAT_LOG_PrintResults();
#endif /* XTVSER_CONFIG_XDAT_ON */
}
#endif

/*---------------------------------------------------------------------------*/
int XTVServicesMWHook(XMSG*    msg)
/*!<
  \Description: called by OpenTV to pass messages
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XBOOL msg_used;
    XSTATUS status = X_OK;

#ifdef PSC_MSG_DEBUG_ON
   /* Count only msgs of PSC class */
   if(msg->msg_class == PSC_MSG_CLASS)
   {
		queued_msgs_counter--;

      if((msg->type >= XNOTIFY_TYPE_PSC_RANGE_START) && (msg->type < XNOTIFY_TYPE_PSC_RANGE_END))
      {
            queued_msgs_by_type[(msg->type) - XNOTIFY_TYPE_PSC_RANGE_START]--;
		}
	}
#endif

   /*
	if (msg->msg_class == XMW_MSG_CLASS) {

		if ((msg->type > XINIT_SERIALIZE_FIRST) && (msg->type < XINIT_SERIALIZE_LAST))
			XmwInitMessageLoop(msg);
		else {
				switch (msg->type) {
					default :
					break;
				}
		}
	}
*/
   if(msg->msg_class == XTVSER_MSG_CLASS)
	{
      if((msg->type >= XNOTIFY_TYPE_PSC_RANGE_START) && (msg->type <= XNOTIFY_TYPE_PSC_RANGE_END))
		{
         status = XTV_ReceiveMessage(msg, &msg_used);
			return X_OK;
		}

      if((msg->type >= XNOTIFY_TYPE_RCM_RANGE_START) && (msg->type <= XNOTIFY_TYPE_RCM_RANGE_END))
		{
         status = RCM_ReceiveMessage(msg);
			return X_OK;
		}

      if((msg->type >= XNOTIFY_TYPE_XUTILS_RANGE_START)
      && (msg->type <= XNOTIFY_TYPE_XUTILS_RANGE_END))
		{
         status = XUTIL_ReceiveMessage(msg, &msg_used);
			return X_OK;
		}

      if((msg->type >= XNOTIFY_TYPE_XTV_PROJECT_RANGE_START)
      && (msg->type <= XNOTIFY_TYPE_XTV_PROJECT_RANGE_END))
				{
         status = XMWINIT_ReceiveMessage(msg);
			return X_OK;
		}
	}

#ifdef XTVSER_FEATURE_PDL
   if((msg->type >= XNOTIFY_TYPE_IMPEXP_RANGE_START)
   && (msg->type <= XNOTIFY_TYPE_IMPEXP_RANGE_END))
  {
      status = IMPEXP_ReceiveMessage(msg);
   return X_OK;
  }
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
		if ( (msg->type >= XNOTIFY_TYPE_eHDDMGR_RANGE_START )
			 && (msg->type <= XNOTIFY_TYPE_eHDDMGR_RANGE_END))
		{
			status = eHDDMGR_ProcessMsg(msg->type,&msg->info);
			return X_OK;
		}
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/

	return X_OK;
}

/*---------------------------------------------------------------------------*/
void X48_Notify_CA_Message(XULONG   event_id,
                           XULONG   event_payload_handle)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XMSG psc_msg; /* use internal variable to avoid changing original message */

	psc_msg.msg_class = PSC_MSG_CLASS;
	psc_msg.type = E_PSC_NOTIFY_INTERNAL_CA;
	psc_msg.info.l[0] = event_id;
	psc_msg.info.l[1] = event_payload_handle;

	XTVServicesMWSendMsg(&psc_msg);

	return;
}

void X48_Notify_Application_Stopped(_in_ const MW_APPLICATION_DESC*  pMW_appl_desc)
{
   XDEBUG_DEFINE_FUNC(X48_Notify_Application_Stopped) XDEBUG_WARNING_0(0u, "NOT IMPLEMENTED!");

		return;
}

/*---------------------------------------------------------------------------*/
XSTATUS XTVServicesMWSendMsg(XMSG*    msg)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVServicesMWSendMsg)

	int stat;

   stat = X_NDS_OS_Send_MessageEx(XTVServicesProcessHandle, (void*) msg, sizeof(*msg));

#ifdef PSC_MSG_DEBUG_ON
   /* Count when inserting msg of PSC class */
   if(X_OK == stat)
   {
      if(msg->msg_class == PSC_MSG_CLASS)
      {
			queued_msgs_counter++;
         if((msg->type >= XNOTIFY_TYPE_PSC_RANGE_START) && (msg->type < XNOTIFY_TYPE_PSC_RANGE_END))
         {
                queued_msgs_by_type[(msg->type) - XNOTIFY_TYPE_PSC_RANGE_START]++;
			}
        }
	}
   else
   {
      XDEBUG_ERROR_1(0u, "failed sending message (0x%x)\n", stat);
   }

	/* Print warnings when there are too many queued messages. */
   if(queued_msgs_counter > (XMWINIT_PSC_TASK_QUEUE_SIZE / 2))
   {
      XDEBUG_WARNING_1(0u, "too many messages in the queue!(%d)\n", queued_msgs_counter);
	}

#endif

	return stat;
}

/*---------------------------------------------------------------------------*/
void TaskXTVServices(void* data)
/*!<
  \Description: Main Entry point for XTV Task
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TaskXTVServices)

	int os_stat;
	XMSG Message;
	XULONG event=0;

   X_NDS_OS_RequestSemaphore(task_sync_sem);

#ifndef CDI
	StartHighInit();
#endif /* CDI */

#ifndef XTVSER_FEATURE_FAST_BOOT
	/* if fast-boot is not supported (backward-environment), PVR-mode must be initialized here, on the internal disk,
	because all other tasks with lower priorities (e.g. MSP), relies on the fact that PVR-mode will be initialized before they start. */
	StartPvrOnInternalDisk();
#endif

	/*XTVServicesMWRun ();*/
   X_NDS_OS_ReleaseSemaphore(task_sync_sem);

   /* Forever task loop */
   do
   {
      os_stat = X_NDS_OS_Get_MessageEx(XTVServicesProcessHandle,
                                       (void*) &Message,
                                       sizeof(Message));
	  event = Message.type;
	  /*For event profiling. Will save the start time before processing for a message starts.*/
	  EVENT_PROFILE_SET_IN_TIME(PSC_EventProfile, event);

      if(0 == os_stat)
      {
		  XTVServicesMWHook(&Message);
      }
	  else
      {
		  XDEBUG_WARNING_0(0u, "TaskXTVServices::X_NDS_OS_Get_MessageEx Failed ! \n");

      }
	  /*For event profiling. Will save the end time after a message is processed.*/
	  EVENT_PROFILE_SET_OUT_TIME(PSC_EventProfile);

   } while(1);
}

XSTATUS X48_XTVServicesMWInit(void)
{
	XDEBUG_DEFINE_FUNC(X48_XTVServicesMWInit)

	XSTATUS status = XSTATUS_OK;

   if(status == XSTATUS_OK)
	{
      X_NDS_OS_CreateProcess("PSC",
							TaskXTVServices,
							XMWINIT_PSC_TASK_PRIORITY,
							XMWINIT_PSC_TASK_STACK_SIZE,
							XMWINIT_PSC_TASK_QUEUE_SIZE,
                             sizeof(XMSG),
                             &XTVServicesProcessHandle);
	}

	return XSTATUS_OK;
}

/*****************************************************************************\
  Serialization Interface - this would move to a different file
\*****************************************************************************/

/*****************************************************************************\


  ===========================================================================
  \Implementation details: this part of the module, (should be made a full blown module)
       is responsible for switching the context of the callbacks received
       from NdsCore. it's doing so by posting a message from the caller
       context to XtvServices task. the message is Received by the XtvServices
       task and the appropriate action (usually call a PSC entry point) is
       performed.
       this is done for the following reasons:

       1. It has been recommended by the NdsCore maintainer -
        as the right strategy.
       2. It's eliminating race conditions (for example
        X48_Notify_Record_Permitted is called before the Xtv task
        has started running, since the XTV Task is Initializing the PSC,
        X48_Notify_Record_Permitted crashes when calling the PSC directly,
        the solution is to serialize the call via XTV's task message loop.
        this could be done since Ndscore guarantees that
        X48_XTVServicesMWInit will be called before any other callback.
       3.  The PSC entry points called by XMWInit.c is not guaranteed
        to be reentrant. (i.e. not all the functions are protected by
        semaphores)
       4. OpenTV seems to call most of the PSC functions called here
        from a single task, since OpenTV is well tested with the PSC
        and will continue to be so - we might gain from using the same
        multitasking strategy.

       There Two Types of functions here:
       1. callback functions -
        these are called in ndscore context, prefixed by X48_
        all of these are implemented by posting a message to switch
        context, with one exception: X48_XTVServicesMWInit which
        is the entry point responsible for creating the XTV Services
        task and message queue. (it's quite obvious why it is an
        exception)

       2. Message Handlers -
        these are called in XTV Service's task context, prefixed by
        XMW_HANDLER_

  ===========================================================================

\*****************************************************************************/
#ifdef UNUSED
PRVFUNC void XTVServicesMWTuned(void)
/*!<
  \Description: function that is called when tune info (tsl+svl) becomes available in the STB
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_SI_INFO_AVAILABLE, XNULL);
}
#endif

/*---------------------------------------------------------------------------*/
/*void XmwInitChangeContext (XINIT_SERIALIZE_MSGS function_id)*/
/*!<
  \Description: utility function to make a function call in XTV Services's task Context.
  \Parameters:
      \- XINIT_SERIALIZE_MSGS : function id to call.
  \Returns:
\*---------------------------------------------------------------------------*/
/*
{
    XMSG            msg;

    msg.msg_class=XMW_MSG_CLASS;
    msg.type= function_id;
    XTVServicesMWSendMsg(&msg);
}
*/
/*---------------------------------------------------------------------------*/
/*XSTATUS XmwInitMessageLoop( XMSG * msg)*/
/*!<
  \Description: message loop dedicated to the serialization operation
  \Parameters:
      \- XMSG : a message carrying information what function should be called
  \Returns:
\*---------------------------------------------------------------------------*/
/*
{
	XSTATUS status = X_OK;

	switch (msg->type) {
			case XINIT_SERIALIZE_XMW_RECORD_PERMITTED:
				XTVServicesMWTuned();
				XMW_HANDLER_Record_Permitted();
				break;
			case XINIT_SERIALIZE_XMW_TIME_AVAILABLE:
				XMW_HANDLER_TIME_Available();
				break;
			case XINIT_SERIALIZE_XTV_DISK_AVAILABLE:
				status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_DISK_AVAILABLE, (void*)(&(msg->info)));
				break;
			case XINIT_SERIALIZE_XTV_DISK_UNAVAILABLE:
				status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_DISK_UNAVAILABLE, (void*)(&(msg->info)));
				break;
			case XINIT_SERIALIZE_XTV_CLIENT_ENTERED_MODE:
				status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_CLIENT_ENTERED_MODE, (void*)(&(msg->info)));
				break;
			case XINIT_SERIALIZE_XTV_CLIENT_STOPPED_DEVICE:
				status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_CLIENT_STOPPED_DEVICE, (void*)(&(msg->info)));
				break;
			default :
				break;
			}

	return status;
}
*/
/*****************************************************************************\
  Callbacks
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void X48_Notify_Record_Permitted(void)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XMESSAGE_INFO dummy_info; /* no info*/
	XInitChangeToBgContext(XTV_INIT_XMW_RECORD_PERMITTED, dummy_info);

    /*XmwInitChangeContext(XINIT_SERIALIZE_XMW_RECORD_PERMITTED);*/
}

/*---------------------------------------------------------------------------*/
XSTATUS X48_TIME_Notify_Available(_in_ const XTIME*    timeToNotify)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = XSTATUS_OK;
	XMESSAGE_INFO dummy_info; /* no info*/

	stat = XInitChangeToBgContext(XTV_INIT_XMW_TIME_AVAILABLE, dummy_info);

	/*XmwInitChangeContext(XINIT_SERIALIZE_XMW_TIME_AVAILABLE);*/
	return stat;
}

/*****************************************************************************\
  Handlers
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
/*static void XMW_HANDLER_TIME_Available(void)*/
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
/*
{
	XDEBUG_DEFINE_FUNC(XMW_HANDLER_TIME_Available)

      XTIME  date_time;
      XSTATUS     status;
     status = TDATE_GetCurrent(&date_time);
     if (status == X_OK) {

     XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_TIME_AVAILABLE , NULL);
*/
/*if (g_RcmAlreadyRun == 1)
		RCM_MW_Tuned();
	else
		g_IsTimeArrived = 1;*/
/*
	} else
		XDEBUG_WARNING_1(0u, "sk@nds:TDATE_GetCurrent failed staus = %d ! \n",status);
}
*/
/*---------------------------------------------------------------------------*/
/*static void XMW_HANDLER_Record_Permitted(void)*/
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
/*
{
	XDEBUG_DEFINE_FUNC(XMW_HANDLER_Record_Permitted)
*/
/*XINIT_RecordingAvailable();
	XINIT_TuneInfoArrived();*/
/*
	XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_RECORD_PERMITTED,NULL);


#ifdef XTVSER_CONFIG_XPUSH_ON
	//XPUSHSEQ_TimeArrived();

#endif */
/*XTVSER_CONFIG_XPUSH_ON*/
/*
}
*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XMWINIT_ReceiveMessage(XMSG*    msg)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
       return X_OK;
}

/*===========================================================================*/
/*XSTATUS XtvToXInitChangeContext (XTV_INIT_MSGS msg_id, XMESSAGE_INFO msg_info)*/
/*!<
  \Description: Switch the context from some XTV-component's context (that called xinit) to Xinit's task
  (XTV-services task). this will be done by sending a message to the XTV-services task.
    NOTE: In NDSCore the XTV services run in a task that is created by
    project-specific code - so the message is sent by the code that created the task
  \Parameters:
      \- msg_id : describes the event that should be handled after the context-switch.
	  \- msg_info: additional data on the event (to be sent with the message).
  \Returns:
\*===========================================================================*/

/*
{
	XDEBUG_DEFINE_FUNC_INFO_N("XtvToXInitChangeContext")

	XSTATUS			stat = X_OK;
	XMSG            msg;

	switch (msg_id) {
		case XTV_INIT_DISK_AVAILABLE:
			msg.type=XINIT_SERIALIZE_XTV_DISK_AVAILABLE;
			break;
		case XTV_INIT_REMOVE_DISK:
			msg.type = XINIT_SERIALIZE_XTV_DISK_UNAVAILABLE;
			break;
		case XTV_INIT_CLIENT_ENTERED_MODE:
			msg.type = XINIT_SERIALIZE_XTV_CLIENT_ENTERED_MODE;
			break;
		case XTV_INIT_CLIENT_STOPPED_DEVICE:
			msg.type = XINIT_SERIALIZE_XTV_CLIENT_STOPPED_DEVICE;
			break;
		default:
			XDEBUG_ERR1_0 ("Unknown message id. ignoring.");
			stat = XSTATUS_ERROR;
			break;
	}

	if (stat == X_OK) {
		msg.msg_class=XMW_MSG_CLASS;
		msg.info = msg_info;
		stat = XTVServicesMWSendMsg(&msg);
		if (stat == X_OK) {
			XDEBUG_TRACE1_1("Sent message id %d to XTV-Services task", msg.type);
		}
	}

	return stat;
}
*/
PRVFUNC void StartPvrOnInternalDisk(void)
{
	XDEBUG_DEFINE_FUNC(StartPvrOnInternalDisk)

    XSTATUS	stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phConnectedDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nConnectedDevicesNum = 0;
	XMESSAGE_INFO msg_info;
	int i;

   stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
                                      phConnectedDevices,
                                      &nConnectedDevicesNum);
   if(stat == X_OK)
   {
      for(i = 0; i < nConnectedDevicesNum; i++)
      {
			stat = XDEVMAN_GetDeviceInfo(phConnectedDevices[i], &deviceInfo);

         if(stat == X_OK)
         {
            if((deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
            && (deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR))
            {
					/* a PVR disk is ready */
					msg_info.l[0] = phConnectedDevices[i];
               stat = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_DISK_AVAILABLE,
                                              (void*) (&(msg_info)));
					break;
				}
			}
		}
	}
}

#ifndef CDI
PRVFUNC void StartHighInit(void)
{
	XDEBUG_DEFINE_FUNC(StartHighInit)

    XSTATUS	stat = X_OK;
	XMESSAGE_INFO msg_info; /* empty info */

   stat = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_HIGH_INIT, (void*) (&(msg_info)));
}
#endif

