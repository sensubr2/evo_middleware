/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: DeviceMan.c $    $Revision: 18 $
  VSS last change:    $Author: Dkharito $    $Date: 6/03/04 6:20p $    $Modtime: 6/03/04 6:19p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xporting.h"
#include "xtvfsapi.h"
#include "xdebug_ng.h"

/* project include files */
#include "deviceman.h"
#include "deviceman_common.h"
#include "deviceman_task.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE(__FILE__, XDEV)


#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */
#define DEVICEMANTASK_TASK_NAME                "DEVICEMANTASK"
#define DEVICEMANTASK_TASK_STACK_SIZE          4096
#define DEVICEMANTASK_TASK_MAX_MSGS_IN_QUEUE   64
#define DEVICEMANTASK_TASK_MSG_SIZE            sizeof(XMSG)


#ifdef _OS_COMP_TASK_DEF_H_
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
   	 #define DEVICEMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_84
#else
    #define DEVICEMAN_TASK_PRIORITY E_XTV_DEVICEMAN_TASK_PRIORITY
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
    #define DEVICEMAN_TASK_PRIORITY E_XTV_DEVICEMAN_TASK_PRIORITY
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#else
#if defined  XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define DEVICEMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_75
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
    #define DEVICEMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_83
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#endif/*_OS_COMP_TASK_DEF_H_*/
#define FLUSH_STACK	   8192  /* 8kb */

static DEVICEMANTASK *deviceman_task_ref=XNULL; /*a kludge way to get the object reference when the task is starting!*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void DEVICEMANTASK_MessageLoop(_in_out_ DEVICEMANTASK *this);
PRVFUNC void DEVICEMANTASK_StartTask( _in_ void* data);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMANTASK_Init(_in_out_ DEVICEMANTASK *this)
{
	XDEBUG_DEFINE_FUNC(DEVICEMANTASK_Init)
    
    int     task_state = X_NDS_OS_STATUS_OK;
    static XBOOL initialized = XFALSE;

    XDEBUG_LOW_REPORT_0(0u, " ");
    if ( !initialized )
    {
        initialized = XTRUE;

        deviceman_task_ref=this;

        /* Init the task's variables */
        this->task_handle     = ILLEGAL_TASK_HANDLE;
        this->task_is_running = XFALSE;
   
		XDEBUG_EXTBEFORE_5(0u, "X_NDS_OS_CreateProcess, process name = %s, Task priority = %d, \
							   Stack size = %d, Max messages in queue = %d, Message size = %d",
							   DEVICEMANTASK_TASK_NAME, DEVICEMAN_TASK_PRIORITY, DEVICEMANTASK_TASK_STACK_SIZE,
							   DEVICEMANTASK_TASK_MAX_MSGS_IN_QUEUE, DEVICEMANTASK_TASK_MSG_SIZE);
        task_state = X_NDS_OS_CreateProcess(DEVICEMANTASK_TASK_NAME,
                                            DEVICEMANTASK_StartTask,
                                            DEVICEMAN_TASK_PRIORITY,
                                            DEVICEMANTASK_TASK_STACK_SIZE,
                                            DEVICEMANTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            DEVICEMANTASK_TASK_MSG_SIZE,
                                            &(this->task_handle));
		XDEBUG_EXTAFTER_2(0u, "X_NDS_OS_CreateProcess, status = %d, task handle = %d", task_state, this->task_handle);

        if(task_state != X_NDS_OS_STATUS_OK)
        {
			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ());
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

            XDEBUG_ASSERT_ZERO("THE DEVICEMAN TASK IS NOT CREATED!!!");

			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ());
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");
            return DEVICEMAN_ERROR;
        }
            
    }
    
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMANTASK_Shut(_in_out_ DEVICEMANTASK *this)
{
	XDEBUG_DEFINE_FUNC(DEVICEMANTASK_Shut)

	XDEBUG_LOW_REPORT_0(0u, " ");

	/* free resources! => don't have any resources to free yet :)*/

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMANTASK_SendMessage(_in_ DEVICEMANTASK *this, _in_ XMSG* msg)
{
    XDEBUG_DEFINE_FUNC(DEVICEMANTASK_SendMessage)

    int os_state = X_NDS_OS_STATUS_OK;

    XDEBUG_HIGH_REPORT_0(0u, " ");
    if ( this->task_is_running )
    {
        os_state = X_NDS_OS_Send_MessageEx(this->task_handle, msg, sizeof(XMSG));
        if(os_state != X_NDS_OS_STATUS_OK)
        {
            XDEBUG_ERROR_2(0u, "X_NDS_OS_Send_MessageEx is failed! task_handle=0x%X ,status=%d", this->task_handle, os_state);
            return DEVICEMAN_ERROR;
        }
    }
    else
    {
        XDEBUG_ERROR_1(0u, "X_NDS_OS_Send_MessageEx was no called because the task is not initialized yet! task_handle=0x%X(don't count on the value:))", this->task_handle);
        return DEVICEMAN_NOT_INITIALIZED;
    }

    return DEVICEMAN_OK;
}

PUBFUNC XSTATUS DEVICEMANTASK_IsReady(_in_ DEVICEMANTASK *this)
{
    XDEBUG_DEFINE_FUNC(DEVICEMANTASK_IsReady)

    XDEBUG_LOW_REPORT_0(0u, " ");
    return this->task_is_running; 
}

/*TODO: consider adding a waiting function for the client/s that wait till the task is created*/

/*===========================================================================*/
PRVFUNC void DEVICEMANTASK_MessageLoop(_in_out_ DEVICEMANTASK *this)
{
    XDEBUG_DEFINE_FUNC(DEVICEMANTASK_MessageLoop)

    int os_state=X_NDS_OS_STATUS_OK;
	XSTATUS stat=DEVICEMAN_OK;
    XMSG    msg;

    XDEBUG_LOW_REPORT_0(0u, " ");
    while ( XTRUE )
	{
        /* Get a message from the queue */
        os_state = X_NDS_OS_Get_MessageEx(this->task_handle, (void *)&msg, sizeof(XMSG));
        if(os_state == X_NDS_OS_STATUS_OK)
        {
            /* Dispatch the message */
            stat = DEVICEMAN_ReceiveMessage(&msg);
            if(stat != DEVICEMAN_OK)
            {
                XDEBUG_ERROR_2(0u, "DEVICEMAN_ReceiveMessage we didn't succeed to process the message! task_handle=0x%X ,status=%d", this->task_handle, os_state);
            }
        }
        else
        {
            XDEBUG_ERROR_2(0u, "X_NDS_OS_Get_MessageEx is failed! task_handle=0x%X ,status=%d", this->task_handle, os_state);
        }
    }
}

/*===========================================================================*/
PRVFUNC void DEVICEMANTASK_StartTask( _in_ void* data)
{
    XDEBUG_DEFINE_FUNC(DEVICEMANTASK_StartTask)

    DEVICEMANTASK *this=deviceman_task_ref;

    XDEBUG_LOW_REPORT_0(0u, " ");
    XDEBUG_ASSERT( this );
    
    if(this)
    {
        /* Wait till the message queue is ready */
        XDEBUG_LOW_REPORT_1(0u, "Wait until the Deviceman task is created! task_handle=0x%X ", this->task_handle);
        while (this->task_handle == ILLEGAL_TASK_HANDLE)
        {
		    X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	    }
        XDEBUG_LOW_REPORT_1(0u, "The Deviceman task is runnning:)! task_handle=0x%X ", this->task_handle);

        this->task_is_running = XTRUE; 

        /*Dispatch the messages to the DEVICEMAN*/
        DEVICEMANTASK_MessageLoop(this);
    }
}

