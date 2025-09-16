/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  SEQ
*  Author              :
*  Originated          :  21/08/01  09:00:00
*
*  Description         : Control Manager
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 21 $$Author: Mfriedma $$Date: 8/17/04 12:35p $
*
******************************************************************************/

/*=========================================
SEQ is the sequncer,
the control manager which sends and gets notifications
from all tasks of XPUSH

  The initiation of xpush is build out of the following phases:
1) Initiating xpush resources (signup and suppression database, set callback
   functions, open catalog handles)
2) Receiving an indication that time exists in the system.
3) Task receives its task handle. Note that xpush supports running through its
   own task, or by bgtask (in sky like projects). It is assumed that once calling
   XPUSHSEQ_Start the function XPUSHSEQ_Init has already been called.

==========================================*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"

/* project include files */
#include "xpushcommon_common.h"
#include "xpush_benchmark.h"
#include "xporting.h"
#include "suppress.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XPSH)
XDEBUG_DEFINE_FILE(__FILE__, XPSH)


typedef struct _XPUSHSEQ{
	XBOOL	is_time_arrived;      /* indicates if time exits in the system   */
	XBOOL   is_time_arrived_process;	/*time was processed*/
	XBOOL	is_xpush_initialized; /* xpushseq has initialized its resources  */
	XBOOL   is_terminated;        /* if task is terminated by XPUSHSEQ_Term  */
#ifdef XPUSH_CONFIG_NO_PUSH_TASK
	XBOOL	is_task_exist;				/*there is a task*/
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/
} XPUSHSEQ;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define XPUSH_TASK_STACK_SIZE	16384
#ifdef MAX_XSIGNUP_BULK_DELETE_COUNT
#define XPUSH_TASK_QUEUE_SIZE	(100 + MAX_XSIGNUP_BULK_DELETE_COUNT) /* Increased from 100 for Bulk delete Series(IPDTH-4341) */
#else
#define XPUSH_TASK_QUEUE_SIZE	100 /*Increased from 40 to 100 for cq 682606 - natraj*/
#endif /* MAX_XSIGNUP_DELETE_VALUE */

#ifdef _OS_COMP_TASK_DEF_H_
#define	XPUSH_TASK_PRIORITY	E_XTV_XPUSH_TASK_PRIORITY
#else
#define	XPUSH_TASK_PRIORITY		X_NDS_OS_PRIORITY_82
#endif/*_OS_COMP_TASK_DEF_H_*/


#define XPUSH_ILLEGAL_TASK_HANDLE 0xFFFFFFFF
/*****************************************************************************\
  \Variables
\*****************************************************************************/


/* version string for WHAT.COM */
#ifdef XTVSER_CONFIG_XPUSH_ON
    #ifdef PVOD_THIRTY_MIN_TEST_MODE
        static const char *XPSH_VersionString = XTVSER_VERSION_STRING("XPUSH", XPUSH_VERSION "_30MinTestMode");
    #else
        static const char *XPSH_VersionString = XTVSER_VERSION_STRING("XPUSH", XPUSH_VERSION);
    #endif
#else
    static const char *XPSH_VersionString = XTVSER_VERSION_STRING("XPUSH", "Disabled");
#endif /* XTVSER_CONFIG_XPUSH_ON */


static XPUSHSEQ xpushseq_this = {XFALSE, XFALSE, XTRUE, XFALSE,
#ifdef XPUSH_CONFIG_NO_PUSH_TASK
                                    XFALSE
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/
                                    };

#ifndef XPUSH_CONFIG_NO_PUSH_TASK
static XULONG   xpushseq_task_handle = XPUSH_ILLEGAL_TASK_HANDLE;    /* xpush task handle       */
#endif

/*Added by NA@NDS for DVRLite support*/
static void* init_and_task_sync_sem = XNULL; // assigning this to NULL
/*End of adding*/

#ifdef XTVSER_CONFIG_MW_NDS_CORE
	extern void* task_sync_sem;
#endif /*XTVSER_CONFIG_MW_NDS_CORE*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*start function*/
PUBFUNC XSTATUS XPUSHSEQ_Start(void);
/*------------------------------------
get this object
-----------------------------------*/
PRVFUNC XPUSHSEQ* XPUSHSEQ_getThis (void);
/*-------------------------------
process messages
---------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_ProcessMsg (XMSG *msg);
/*-------------------------------
processTimer notification
---------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_ProcessTimeArrived (void);
/*-------------------------------
return XTURE if sequencer task is running. The task is running if a valid
task handle exists and resources have been fully initialized by XPUSHDEQ_Init
---------------------------------*/
PRVFUNC XBOOL XPUSHSEQ_IsRunning (void);
/*-------------------------------
Start PVR functionality
---------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_InitPVR (void);
/*-------------------------------
debug of this flags
---------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_Debug (XPUSHSEQ *this, const XUCHAR *title);

#ifndef XPUSH_CONFIG_NO_PUSH_TASK
/*-------------------------------
task get notification function
---------------------------------*/
PRVFUNC void XPUSHSEQ_Main (void *data);/*was :recievenotify*/
/*-------------------------------
wait until xpush is ready (task handle exist and XPUSHSEQ_Init was performed
---------------------------------*/
PRVFUNC void XPUSHSEQ_WaitUntilReady(void);
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC XSTATUS XPUSHSEQ_EnterMode (
	XSYSTEM_MODE_BITMASK			mode,
	XSYSTEM_MODE_ACTION 			action,
	XINIT_CHANGE_MODE_CALLBACK		cb_func,
	XULONG							compTag){
/*!<
  \Description: Init xpush
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHSEQ_EnterMode)
    static XSYSTEM_MODE_BITMASK last_mode = SYSTEM_MODE_LIVE_ONLY;
    XSTATUS status = XSTATUS_OK;

    if( (last_mode == SYSTEM_MODE_LIVE_ONLY)&&(mode == SYSTEM_MODE_FULL_PVR)&&( action == E_XMODE_ACTION_RUN) )
    {
        status = XPUSHSEQ_InitPVR();
	 last_mode = mode;
        XDEBUG_LOW_REPORT_1(0u," call XPUSHSEQ_Init status:d%\n",status);
    }
    else if( (last_mode == SYSTEM_MODE_FULL_PVR)&&(mode == SYSTEM_MODE_LIVE_ONLY)&&( action == E_XMODE_ACTION_RUN) )
    {
        status = XPUSHSEQ_Term();
	last_mode = mode;
        XDEBUG_LOW_REPORT_1(0u," call XPUSHSEQ_Term status:d%\n",status);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u," Nothing to do! \n");
    }


    return status;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XPUSHSEQ_StopDeviceActivity (
	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	XSTOP_DEVICE_REASON				reason,
	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	XULONG							compTag){
/*!<
  \Description: Init xpush
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHSEQ_StopDeviceActivity)
   XSTATUS status= X_OK;
   XDEBUG_LOW_REPORT_0(0u," called! \n");


#ifdef XTVSER_FEATURE_SAFE_REMOVAL
   /*. Dont want xpush to receive messages while other modules are stopping device activity*/

      status = XPUSHSEQ_Term();

 #endif
    return status;
}



/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XPUSHSEQ_Init (void){
/*!<
  \Description: Init xpush
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHSEQ_Init)

	XSIGNUP_OBJ* this;
	XSTATUS status = XSTATUS_OK;
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    status = XDEBUG_REGISTER(XPSH, XFALSE, NORMAL_DEBUG, XPSH_VersionString, XPUSH_UNIT_TEST);
#else
	status = XDEBUG_REGISTER(XPSH, XTRUE, NORMAL_DEBUG, XPSH_VersionString, XPUSH_UNIT_TEST);
#endif
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "XPUSHSEQ_Init: XDEBUG_REGISTER failed (status = %d)", status);
	}

	this=XSIGNUP_GetThis ();
	this->fatal_error=W_XSIGNUP_NOT_READY_YET;
	this->xsignup_ready=XFALSE;
	this->cridres_ready=XFALSE;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	if (init_and_task_sync_sem == XNULL)
	{
    status = X_NDS_OS_CreateSemaphore (&init_and_task_sync_sem, 0);

	}
#else

    status = X_NDS_OS_CreateSemaphore (&init_and_task_sync_sem, 0);
#endif

	XDEBUG_LOW_REPORT_1(0u,"  0x%X\n",status);


	if (status == X_OK)
	{
		status = XPUSHSEQ_StartTask();
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_InitPVR (void){
/*!<
  \Description: Init xpush PVR functionality
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHSEQ_InitPVR)

	XSTATUS stat=X_OK;
	XPUSHSEQ *this;

	this = XPUSHSEQ_getThis ();


	XDEBUG_LOW_REPORT_1(0u,"  1 0x%X\n",stat);

	if (stat == X_OK)
	{
		stat=XSIGNUP_Init ();
	}
	XDEBUG_LOW_REPORT_1(0u," 2 0x%x\n",stat);


#ifdef XTVSER_CONFIG_SUPPRESS_ON
	if (stat==X_OK){
		stat=SUPPRESS_Init ();
	}
#endif

	XDEBUG_LOW_REPORT_1(0u," 3 0x%x\n",stat);
	if (stat == X_OK)
	{
		this->is_xpush_initialized  = XTRUE;
		this->is_terminated	        = XFALSE;
        X_NDS_OS_ReleaseSemaphore (init_and_task_sync_sem); /*free the task*/
	}
	XDEBUG_LOW_REPORT_1(0u," 4 0x%x\n",stat);
	return stat;
}
/*===========================================*/
/*mika added as it isn't clear to me,who is doing this in the re-design*/
/*Added by nazani 9/22/2005 in order to enable to run the XPUSH module through Bgtask*/
PUBFUNC XSTATUS XPUSHSEQ_Start(void)
{
    XDEBUG_DEFINE_FUNC(XPUSHSEQ_Start)
	XSTATUS stat=X_OK;
	XPUSHSEQ*  this;

	this = XPUSHSEQ_getThis ();

#ifdef XPUSH_CONFIG_NO_PUSH_TASK
	this->is_task_exist=XTRUE;
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/
	XPUSHSEQ_Debug (this,(const XUCHAR*)"XPUSHSEQ_TimeArrived");


	XDEBUG_ASSERT (this->is_xpush_initialized == XTRUE) ;

	/*if time already exist in system, we need to call time arrived
	since maybe xpush wasn't able to handle it before*/

	if ((stat == X_OK) &&(this->is_time_arrived==XTRUE))
	{
		XDEBUG_LOW_REPORT_1(0u, "before:send time notification:x%x\n",stat);
		stat=XPUSHSEQ_TimeArrived ();
		XDEBUG_LOW_REPORT_1(0u, "after:send time notification:x%x\n",stat);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XPUSHSEQ_StartTask (void){
/*!<
  \Description: Init xpush task
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHSEQ_StartTask)

	XSTATUS stat=X_OK;
#ifndef XPUSH_CONFIG_NO_PUSH_TASK
	int nds_stat;


	/*PVR2 changed task priority*/
	if (stat==X_OK)
	{
		nds_stat = (XSTATUS) X_NDS_OS_CreateProcess ("XPSH",
                           XPUSHSEQ_Main,
                           XPUSH_TASK_PRIORITY,
                           XPUSH_TASK_STACK_SIZE, /* was 8192=(1024*8), changed to *16*/
                           XPUSH_TASK_QUEUE_SIZE,
                           sizeof(XMSG),
						   &xpushseq_task_handle);

		if (nds_stat != NDS_OS_STATUS_OK)
		{
		    XDEBUG_ERROR_1(0u, ":XPUSHSEQ_StartTask:err:%d\n",nds_stat);
			stat = X_ERROR;
		}
	}
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/
	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XPUSHSEQ_TimeArrived (void){
/*!<
  \Description:send xpush time arrived message
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHSEQ_TimeArrived)

	XSTATUS stat=X_OK;
	XMSG       msg;
	XPUSHSEQ*  this;

	this=XPUSHSEQ_getThis ();

	this->is_time_arrived = XTRUE;

	XPUSHSEQ_Debug (this,(const XUCHAR*)"XPUSHSEQ_TimeArrived");

    if (XPUSHSEQ_IsRunning() == XTRUE)
	{
		msg.XCLASS=XPUSHSEQ_NOTIFY_CLASS;
		msg.XTYPE=XPUSHSEQ_MSG_TYPE_TIME_ARRIVED;

		stat = XPUSHSEQ_Notify  (&msg);
	}
	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);
	return stat;
}

/*-----------------------------------
Term XPUSHSEQ
------------------------------------*/
PUBFUNC XSTATUS XPUSHSEQ_Term (void)
/*!<
\Description: terminate xpush component
\Parameters:
\- void :
\Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHSEQ_Term)
	XSTATUS stat=X_OK;
	XPUSHSEQ*  this;

	this = XPUSHSEQ_getThis ();
	if (this->is_terminated == XFALSE)
	{
		stat=XSIGNUP_Term ();
		this->is_terminated = XTRUE;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
                this->is_xpush_initialized  = XFALSE;
#endif
	}

        /*Termination can happen even a second time.In that case also return OK*/

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
  #ifdef XTVSER_CONFIG_SUPPRESS_ON
		if (stat==X_OK){
			stat=SUPPRESS_Term ();
		}
 #endif
#endif


	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);

	return stat;
}

/*-------------------------------------------------
receive notification
-------------------------------------------------*/
PKGFUNC XSTATUS XPUSHSEQ_ReceiveMsg (XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(XPUSHSEQ_ReceiveMsg)
    XSTATUS stat=X_OK;
	XPUSHSEQ*  this;
#ifdef XPUSH_CONFIG_NO_PUSH_TASK
    XSTATUS stat_queue=X_OK;
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/

	this = XPUSHSEQ_getThis ();
	XDEBUG_LOW_REPORT_2(0u, "%d,%d\n",msg->XCLASS,msg->XTYPE);

	/* verify that XPUSHSEQ_Term has not been called and there is time in the system */
	if ((this->is_terminated == XFALSE) &&
		/* CQ2380165 - series deletion when no system time is generated i.e when no feed -IP or SAT- is connected */
		((this->is_time_arrived == XTRUE) || (msg->XTYPE == E_XSIGNUP_MSG_TYPE_DELETE)))
	{
    stat=XPUSHSEQ_ProcessMsg(msg);
		if (stat != X_OK)
		{
			XDEBUG_ERROR_1(0u, "stat 0x%x \n", stat);
		}
#ifdef XPUSH_CONFIG_NO_PUSH_TASK
    stat_queue=XSIGNUP_Queue ();
    if(stat_queue!=X_OK)
    {
        XDEBUG_ERROR_1(0u, "XSIGNUP_Queue: error:0x%x\n",stat_queue);
    }
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/
    }

    return stat;
}

/***********************************************************************************************/
PRVFUNC XSTATUS XPUSHSEQ_ProcessMsg (XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(XPUSHSEQ_ProcessMsg)
	XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this_signup_obj;

    this_signup_obj=XSIGNUP_GetThis ();

	/*parse messages*/

	if (stat == X_OK)
	{
		if ((msg->XCLASS==XPUSHSEQ_NOTIFY_CLASS)&&
            (msg->XTYPE==XPUSHSEQ_MSG_TYPE_TIME_ARRIVED))
        {
			stat=XPUSHSEQ_ProcessTimeArrived ();
		}
		else if (XSIGNUP_IsMsg (msg) == XTRUE)
		{
			stat=XSIGNUP_ReceiveMsg (msg);
		}
		/*pvr messages*/
#ifdef XTVSER_FEATURE_XTAG
		else if((msg->XCLASS == XPUSHSEQ_NOTIFY_CLASS)&&(msg->XTYPE == E_XTAG_MSG_TYPE_CHECK_NEXT)){
			stat = XTAG_Receivemsg();
		}
#endif
		else if (XPUSHEVNFY_IsPvrMsg (msg) == XTRUE)
		{
			if (stat == X_OK)
			{
				stat=XPUSHEVNFY_PvrMsg (msg);
			}
        }/*pvr message*/
        else if (this_signup_obj->table.is_xpush_msg_func (msg) == XTRUE)
		{
            stat=this_signup_obj->table.handle_xpush_msg_func (msg);
        }
	}/* (stat == X_OK) */
	return stat;
}

/*-------------------------------
Get Task Handle
---------------------------------*/
PRVFUNC XBOOL XPUSHSEQ_IsRunning (void){

	XDEBUG_DEFINE_FUNC(XPUSHSEQ_IsRunning)
    XBOOL is_running = XFALSE;
	XPUSHSEQ *this;
	this=XPUSHSEQ_getThis ();

#ifndef XPUSH_CONFIG_NO_PUSH_TASK
	if ((this->is_xpush_initialized == XTRUE) &&(xpushseq_task_handle != XPUSH_ILLEGAL_TASK_HANDLE))
    {
       is_running = XTRUE;
    }
#else
    if ((this->is_xpush_initialized == XTRUE) && (this->is_task_exist==XTRUE))
    {
       is_running = XTRUE;
    }
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/

	return is_running;
}


/*-------------------------------
Get notify
---------------------------------*/
PUBFUNC XSTATUS XPUSHSEQ_Notify (XMSG *msg){
    XDEBUG_DEFINE_FUNC(XPUSHSEQ_Notify)
	XSTATUS stat=X_OK;

#ifndef XPUSH_CONFIG_NO_PUSH_TASK
	int nds_stat=NDS_OS_STATUS_OK;
	XPUSHSEQ *this;

	this = XPUSHSEQ_getThis ();

	if (XPUSHSEQ_IsRunning () == XFALSE)
	{
		XDEBUG_ERROR_0(0u, "task isn't running yet\n");
		XPUSHSEQ_Debug (this,(const XUCHAR*)"XPUSHSEQ_Notify");

		return X_OK;
	}

	/*XDEBUG_HIGH_REPORT_1(0u, ":XPUSHSEQ_Notify Task:%d,%d,handle:%d\n",msg->XCLASS,msg->XTYPE,thandle));*/
	nds_stat = X_NDS_OS_Send_MessageEx (xpushseq_task_handle,(void *) msg, sizeof (*msg));
	if (nds_stat != NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_2(0u, "ERROR:handle:%d,err:%d\n",xpushseq_task_handle,nds_stat);
		XDEBUG_ERROR_4(0u, "\tERROR:class:%d,type:%d,[%d,%d]\n",msg->XCLASS,msg->XTYPE,msg->info.l[0],msg->info.l[1]);

		stat=E_XPUSHSEQ_SEND_MSG_FAILED;
	}
#else
	if (stat==X_OK)
	{
    msg->XCLASS = XPUSHSEQ_NOTIFY_CLASS;
    stat=BGTASK_SendMessage(msg);
	}
#endif /* XPUSH_CONFIG_NO_PUSH_TASK */


	return stat;

}

#ifndef XPUSH_CONFIG_NO_PUSH_TASK
/*-------------------------------
Get notify
---------------------------------*/
PRVFUNC void XPUSHSEQ_Main (void *data)
{
	XDEBUG_DEFINE_FUNC(XPUSHSEQ_Main)

	XSTATUS stat     = X_OK;
	int nds_stat;
	XMSG msg;
	XPUSHSEQ *this;
#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
	XULONG	networkQuotaSize = 0;
#endif

	this = XPUSHSEQ_getThis ();

#ifdef XTVSER_CONFIG_MW_NDS_CORE
	X_NDS_OS_RequestSemaphore (task_sync_sem);

	X_NDS_OS_ReleaseSemaphore (task_sync_sem);
#endif /*XTVSER_CONFIG_MW_NDS_CORE*/

    X_NDS_OS_RequestSemaphore (init_and_task_sync_sem);
	X_NDS_OS_ReleaseSemaphore (init_and_task_sync_sem);

	/* wait until task handle is valid and XPUSHSEQ_Init has been performed */
	XPUSHSEQ_WaitUntilReady();

	/*Refer CQ 990281*/
#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
	stat = XQUOTA_GetMaxSizeInKB(XQUOTA_ID_NETWORK, &networkQuotaSize);
	if(stat == X_OK) {
		/*Delete the signups in the network quota, if the network quota size is ZERO*/
		if(networkQuotaSize == 0) {
			XDEBUG_LOW_REPORT_0(0u,"Delete the network quota signups");
			stat = XSIGNUP_DeleteNetworkQuotaSignups();
		}
		else {
			XDEBUG_ASSERT_ZERO("Incorrect Network Quota Size. XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL defined.");
		}
	}
#endif

	/* in case time arrived before task handle exists (rare case) then we shall send
	 * ourselves the appropriate message to start task work */
    if (stat==X_OK){
		XPUSHSEQ_Start ();
	}

	/*need to get messages*/
	XDEBUG_HIGH_REPORT_1(0u, "before loop:handle:%d\n",xpushseq_task_handle);
	while (XTRUE)
	{
		XDEBUG_HIGH_REPORT_1(0u, "before:handle:%d\n",xpushseq_task_handle);
		nds_stat = X_NDS_OS_Get_MessageEx  (xpushseq_task_handle, (void *)&msg, sizeof (msg));
		XDEBUG_HIGH_REPORT_2(0u, "%d,%d\n",msg.XCLASS,msg.XTYPE);

		if (nds_stat == NDS_OS_STATUS_OK)
		{
			XPUSHSEQ_ReceiveMsg (&msg);
		}
		else
		{
			XDEBUG_ERROR_1(0u, "get message failed!!! %d\n",nds_stat);
		}
		/* instead of using another timer in order to perform the work versus
		 * the CRID Resolver, invoke XSIGNUP_Queue whenever trying to get a message */
		if (XTRUE == this->is_time_arrived)
		{
			XSIGNUP_Queue();
		}
		}
	}
#endif /* XPUSH_CONFIG_NO_PUSH_TASK */

/*-----------------------------------
init SEQ
------------------------------------*/
PRVFUNC XPUSHSEQ * XPUSHSEQ_getThis (void){
	return (&xpushseq_this);
}

/*-----------------------------------
create SEQ Process
------------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_ProcessTimeArrived (void){
	XDEBUG_DEFINE_FUNC(XPUSHSEQ_ProcessTimeArrived)
	XSTATUS stat = X_OK;
	XPUSHSEQ *this;

	this = XPUSHSEQ_getThis ();

	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);

	if (this->is_time_arrived_process==XTRUE){
		XPUSHSEQ_Debug (this,(const XUCHAR*)"XPUSHSEQ_ProcessTimeArrived");
		return stat;
	}
	this->is_time_arrived_process=XTRUE;
	XPUSHSEQ_Debug (this,(const XUCHAR*)"XPUSHSEQ_ProcessTimeArrived");

#ifdef XTVSER_CONFIG_XPUSH_ON
	if (stat == X_OK)
	{
		stat = XSIGNUP_TimeArrived ();
	}
#endif /*XTVSER_CONFIG_XPUSH_ON*/
#ifdef XTVSER_CONFIG_SUPPRESS_ON
	if (stat == X_OK)
	{
		stat = SUPPRESS_TimeArrived ();
	}
#endif /*XTVSER_CONFIG_SUPPRESS_ON*/
	return stat;

}

#ifndef XPUSH_CONFIG_NO_PUSH_TASK

/*
PRVFUNC void XPUSHSEQ_WaitUntilReady(void)
	we need to wait till the message queue is ready and XPUSHSEQ_Init has been
 * successfully processed to initiate xpush resources and be able to process
 * messages */
PRVFUNC void XPUSHSEQ_WaitUntilReady(void)
{
	XPUSHSEQ *this;
	this = XPUSHSEQ_getThis ();

	while (XPUSHSEQ_IsRunning() == XFALSE)
	{
		XPUSHSEQ_Debug (this,(const XUCHAR*)"XPUSHSEQ_WaitUntilReady");
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
}
}

#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHSEQ_Debug (XPUSHSEQ *this, const XUCHAR *title){
/*!<
  \Description:
  \Parameters:
      \- this : the xpsuhseq object
      \- title : calling function title
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHSEQ_Debug)	XSTATUS stat=X_OK;
#ifdef XPUSH_CONFIG_NO_PUSH_TASK
	XDEBUG_LOW_REPORT_6(0u, "init:%d,task:%d,time:%d,time_pro:%d,term:%d<%s>\n",
					this->is_xpush_initialized,
					this->is_task_exist,
					this->is_time_arrived,
					this->is_time_arrived_process,
					this->is_terminated,
					title);
#else
	XDEBUG_LOW_REPORT_6(0u, "init:%d,task:%d,time:%d,time_pro:%d,term:%d<%s>\n",
					this->is_xpush_initialized,
					xpushseq_task_handle,
					this->is_time_arrived,
					this->is_time_arrived_process,
					this->is_terminated,
					title);
#endif /*XPUSH_CONFIG_NO_PUSH_TASK*/
	return stat;

}
/**************************************************************************/
