/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

  ===========================================================================
  VSS file:    $Workfile: xinit_bg_task.c $    $Revision: 38 $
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
#include "xtv_event_profiling.h"


#ifdef XTVSER_CONFIG_XDAT_ON
#include "xdat.h"
#endif

#include "meta_def.h"

#ifndef XTVSER_CONFIG_PLATFORM_UEC1
void  CoreDebug(const char* msg_str, ...);
#endif

#ifdef ENABLE_XTV_EVENT_PROFILING
extern EVENT_PROFILE XINITBG_EventProfile;
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PSC_MSG_DEBUG_ON PSC_DEBUG_ON
#define XINIT_BG_MSG_CLASS PSC_MSG_CLASS

/*
	these message are sent when the core makes
	a callback (In the core context) to perform
	operations in the PSC task context.
*/
typedef enum XINIT_BG_MSGS_
{
	XINIT_BG_NOTIFY_FIRST = (1100),
	XINIT_BG_NOTIFY_RECORD_PERMITTED,
	XINIT_BG_NOTIFY_TIME_AVAILABLE,
	XINIT_BG_NOTIFY_PVR_ENABLED,
	XINIT_BG_NOTIFY_DISK_AVAILABLE,
	XINIT_BG_NOTIFY_DISK_UNAVAILABLE,
	XINIT_BG_NOTIFY_CLIENT_ENTERED_MODE,
	XINIT_BG_NOTIFY_CLIENT_STOPPED_DEVICE,
	XINIT_BG_NOTIFY_START_LOW_RECOVERY,
	XINIT_BG_NOTIFY_START_HIGH_RECOVERY,
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XINIT_BG_NOTIFY_EXTERNAL_HDD_ENABLED,
	XINIT_BG_NOTIFY_eHDDMGR_ACTIVATION,
	XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_START,
	XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_NEXT,
	XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_COMPLETED,
#endif /* XTVSER_FEATURE_HARDDISK_EXTENDER */
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	XINIT_BG_NOTIFY_RB_TRIMMING,
#endif
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
	XINIT_BG_NOTIFY_CONVERT_XSI_LOCATOR_TO_DVBSI_FOR_FUSION_REC,
#endif
	XINIT_BG_NOTIFY_LAST
} XINIT_BG_MSGS;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define XINIT_BG_TASK_STACK_SIZE		16384
#define XINIT_BG_TASK_QUEUE_SIZE		30
#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#define	XINIT_BG_TASK_PRIORITY			X_NDS_OS_PRIORITY_93
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/
// shuly - old code XDEBUG_DEFINE_GROUP_INFO(XDEBUG_ALL_GROUPS_ID, "CorePorting");
XDEBUG_DEFINE_FILE("xinit_bg_task.c", XINIT)

#if defined XTV_BUILD_ROOT_VERSION
extern char*            MAKE_SYSTEM_VER_VersionName(void);
#endif // XTV_BUILD_ROOT_VERSION

/*
  semaphore declared in NdsCore sync'ing the initlization between all
  the tasks in the system.
*/
extern	void*			task_sync_sem;

static	unsigned long	XinitBgServicesProcessHandle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSTATUS                 XinitBgServicesSendMsg(XMSG* msg);
XSTATUS                 XInitBgMessageLoop(XMSG* msg);
int                     XinitBgServicesHook(XMSG*    msg);
XSTATUS                 XinitBgServicesInit(void);
XSTATUS                 XInitChangeToBgContext(XTV_INIT_MSGS  msg_id, XMESSAGE_INFO  msg_info);

static void XMW_HANDLER_TIME_Available(void);
static void XMW_HANDLER_Record_Permitted(void);
void                    XMWChangeToBgContext(XINIT_BG_MSGS function_id);
void                    TaskXinitBgServices(void* data);
extern  int XmallocInit(void);
extern  XSTATUS XUTIL_Init(void);
extern XSTATUS          XPUSHSEQ_Init(void);
extern XSTATUS          XPUSHSEQ_StartTask(void);
extern XSTATUS          XPUSHSEQ_TimeArrived(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
int XinitBgServicesHook(XMSG*    msg)
/*!<
  \Description: called by OpenTV to pass messages
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
   if(msg->msg_class == XINIT_BG_MSG_CLASS)
   {
      if((msg->type > XINIT_BG_NOTIFY_FIRST) && (msg->type < XINIT_BG_NOTIFY_LAST))
      {
			XInitBgMessageLoop(msg);
				}
	}

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS XinitBgServicesSendMsg(XMSG*    msg)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitBgServicesSendMsg)

   XSTATUS stat = X_NDS_OS_Send_MessageEx(XinitBgServicesProcessHandle, (void*) msg, sizeof(*msg));

	return stat;
}

/*---------------------------------------------------------------------------*/
void TaskXinitBgServices(void* data)
/*!<
  \Description: Main Entry point for Xinit background Task
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TaskXinitBgServices)

	int os_stat;
	XMSG Message;
	XULONG event=0;

   /* Forever task loop */
   do
   {
      os_stat = X_NDS_OS_Get_MessageEx(XinitBgServicesProcessHandle,
                                       (void*) &Message,
                                       sizeof(Message));
	  event = Message.type;
	  /*For event profiling. Will save the start time before processing for a message starts.*/
	  EVENT_PROFILE_SET_IN_TIME(XINITBG_EventProfile, event);

      if(0 == os_stat)
      {
		  XinitBgServicesHook(&Message);
      }
	  else
      {
         XDEBUG_WARNING_0(0u, "TaskXinitBgServices::X_NDS_OS_Get_MessageEx Failed ! \n");
      }

	  /*For event profiling. Will save the end time after a message is processed.*/
	  EVENT_PROFILE_SET_OUT_TIME(XINITBG_EventProfile);
   } while(1);
}

XSTATUS XinitBgServicesInit(void)
{
	XDEBUG_DEFINE_FUNC(XinitBgServicesInit)

	XSTATUS status = XSTATUS_OK;

   if(status == XSTATUS_OK)
	{
      X_NDS_OS_CreateProcess("XINIT_BG_TASK",
							TaskXinitBgServices,
							XINIT_BG_TASK_PRIORITY,
							XINIT_BG_TASK_STACK_SIZE,
							XINIT_BG_TASK_QUEUE_SIZE,
                             sizeof(XMSG),
                             &XinitBgServicesProcessHandle);
	}

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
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

/*---------------------------------------------------------------------------*/
void XMWChangeToBgContext(XINIT_BG_MSGS  function_id)
/*!<
  \Description: utility function to make a function call in XTV Services's task Context.
  \Parameters:
      \- XINIT_SERIALIZE_MSGS : function id to call.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XMSG            msg;

   msg.msg_class = XINIT_BG_MSG_CLASS;
   msg.type = function_id;

    XinitBgServicesSendMsg(&msg);
}

/*---------------------------------------------------------------------------*/
XSTATUS XInitBgMessageLoop(XMSG*    msg)
/*!<
  \Description: message loop dedicated to the serialization operation
  \Parameters:
      \- XMSG : a message carrying information what function should be called
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TaskXinitBgServices)

	XSTATUS status = X_OK;
	XBOOL			IsValidRB=XFALSE;
	XPVR_RB_HANDLE	rb_handle;

   switch(msg->type)
   {
			case XINIT_BG_NOTIFY_RECORD_PERMITTED:
				XTVServicesMWTuned();
				XMW_HANDLER_Record_Permitted();
				break;

			case XINIT_BG_NOTIFY_TIME_AVAILABLE:
				XMW_HANDLER_TIME_Available();
				break;

			case XINIT_BG_NOTIFY_PVR_ENABLED:
         status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_PVR_ENABLED, (void*) (&(msg->info)));
				break;

			case XINIT_BG_NOTIFY_DISK_AVAILABLE:
         status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_DISK_AVAILABLE,
                                          (void*) (&(msg->info)));
				break;

			case XINIT_BG_NOTIFY_DISK_UNAVAILABLE:
         status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_DISK_UNAVAILABLE,
                                          (void*) (&(msg->info)));
				break;

			case XINIT_BG_NOTIFY_CLIENT_ENTERED_MODE:
         status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_CLIENT_ENTERED_MODE,
                                          (void*) (&(msg->info)));
				break;

			case XINIT_BG_NOTIFY_CLIENT_STOPPED_DEVICE:
         status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_CLIENT_STOPPED_DEVICE,
                                          (void*) (&(msg->info)));
				break;

			case XINIT_BG_NOTIFY_START_LOW_RECOVERY:
				status = XINIT_HandleRecoveryMsg(XTV_INIT_START_LOW_RECOVERY);
				break;

			case XINIT_BG_NOTIFY_START_HIGH_RECOVERY:
				status = XINIT_HandleRecoveryMsg(XTV_INIT_START_HIGH_RECOVERY);
				break;
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
#if 0
			case XINIT_BG_NOTIFY_RB_TRIMMING:
				rb_handle = (XULONG)msg->info.l[0];
				status = RbIsValidRb(rb_handle, &IsValidRB);
				XDEBUG_LOW_REPORT_3(0u,"<RBS> E_PSC_NOTIFY_INTERNAL_RB_TIMER. stat:%d rb_handle:%d IsValidRB:%d\n", status, rb_handle, IsValidRB );
				if(status==X_OK)
				{
					if(IsValidRB==XFALSE)
					{
						XDEBUG_WARNING_1(0u,"[rb_handle=%d] E_PSC_NOTIFY_INTERNAL_RB_TIMER arrived for illegal RB! Ignoring...", rb_handle);
					}
					else
					{
						status = RB_ReEvaluateTrimmingByRB(rb_handle);
						status = RB_DeleteReviewBufferFilesEx(rb_handle);
						status = RbSetTimer(rb_handle);
					}
				}
				break;
#endif
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER
			case XINIT_BG_NOTIFY_EXTERNAL_HDD_ENABLED:
				status = XINIT_XTV_EnterRunStage(E_XINIT_XTV_RUN_STAGE_EXTERNAL_HDD_ENABLED, (void*) (&(msg->info)));
				break;

			case XINIT_BG_NOTIFY_eHDDMGR_ACTIVATION:
				status = eHDDMGR_ProcessMsg(XTV_INIT_eHDDMGR_ACTIVATION,(void*)(&(msg->info)));
				break;
			case XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_START:
				status = XUTIL_DISK_StartCleanMsg(msg);
				break;
			case XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_NEXT:
				status =XUTIL_DISK_DeleteExternalGhostFile();
				break;
			case XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_COMPLETED:
				status = eHDDMGR_ProcessMsg(XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED,(void*)(&(msg->info)));
				break;
#endif /* XTVSER_FEATURE_HDD_EXTENDER */
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
			case XINIT_BG_NOTIFY_CONVERT_XSI_LOCATOR_TO_DVBSI_FOR_FUSION_REC:
				status = XUTIL_ConvertXSIToDVBSIForFutureFusionBookings();
				break;
#endif
      default:
				break;
			}

	return status;
}

/*****************************************************************************\
  Handlers
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void XMW_HANDLER_TIME_Available(void)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XMW_HANDLER_TIME_Available)

      XTIME  date_time;
      XSTATUS     status;

     status = TDATE_GetCurrent(&date_time);

	if(status == X_OK)
   {
      XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_TIME_AVAILABLE, NULL);

	/*if (g_RcmAlreadyRun == 1)
		RCM_MW_Tuned();
	else
		g_IsTimeArrived = 1;*/
   }
   else
   {
      XDEBUG_WARNING_1(0u, "sk@nds:TDATE_GetCurrent failed staus = %d ! \n", status);
   }
}

/*---------------------------------------------------------------------------*/
static void XMW_HANDLER_Record_Permitted(void)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XMW_HANDLER_Record_Permitted)

	XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_RECORD_PERMITTED,NULL);
}

/*===========================================================================*/
XSTATUS XInitChangeToBgContext(XTV_INIT_MSGS  msg_id,
                               XMESSAGE_INFO  msg_info)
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
{
	XDEBUG_DEFINE_FUNC(XInitChangeToBgContext)

	XSTATUS			stat = X_OK;
	XMSG            msg;

   switch(msg_id)
   {
		case XTV_INIT_XMW_RECORD_PERMITTED:
			msg.type = XINIT_BG_NOTIFY_RECORD_PERMITTED;
			break;

		case XTV_INIT_XMW_TIME_AVAILABLE:
			msg.type = XINIT_BG_NOTIFY_TIME_AVAILABLE;
			break;

		case XTV_INIT_PVR_ENABLED:
			msg.type = XINIT_BG_NOTIFY_PVR_ENABLED;
			break;

		case XTV_INIT_DISK_AVAILABLE:
         msg.type = XINIT_BG_NOTIFY_DISK_AVAILABLE;
			break;

		case XTV_INIT_REMOVE_DISK:
			msg.type = XINIT_BG_NOTIFY_DISK_UNAVAILABLE;
			break;

		case XTV_INIT_CLIENT_ENTERED_MODE:
			msg.type = XINIT_BG_NOTIFY_CLIENT_ENTERED_MODE;
			break;

		case XTV_INIT_CLIENT_STOPPED_DEVICE:
			msg.type = XINIT_BG_NOTIFY_CLIENT_STOPPED_DEVICE;
			break;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
		case XTV_INIT_EXTERNAL_HDD_ENABLED:
			msg.type = XINIT_BG_NOTIFY_EXTERNAL_HDD_ENABLED;
			break;

		case XTV_INIT_eHDDMGR_ACTIVATION:
			msg.type = XINIT_BG_NOTIFY_eHDDMGR_ACTIVATION;
			break;
		case XTV_INIT_EXTERNAL_GHOST_CLEAN_START:
			msg.type = XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_START;
			break;
		case XTV_INIT_EXTERNAL_GHOST_CLEAN_NEXT:
			msg.type = XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_NEXT;
			break;
		case XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED:
			msg.type = XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_COMPLETED;
			break;
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
		case XTV_INIT_CONVERT_XSI_LOCATOR_TO_DVBSI_FOR_FUSION_REC:
			msg.type = XINIT_BG_NOTIFY_CONVERT_XSI_LOCATOR_TO_DVBSI_FOR_FUSION_REC;
			break;
#endif
		default:
         XDEBUG_ERROR_0(0u, "Unknown message id. ignoring.");
			stat = XSTATUS_ERROR;
			break;
	}

   if(stat == X_OK)
   {
      msg.msg_class = XINIT_BG_MSG_CLASS;
		msg.info = msg_info;
		stat = XinitBgServicesSendMsg(&msg);

      if(stat == X_OK)
      {
         XDEBUG_LOW_REPORT_1(0u, "Sent message id %d to Xinit-Background task", msg.type);
		}
	}

	return stat;
}
