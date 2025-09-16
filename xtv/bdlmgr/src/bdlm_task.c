/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: bdlm_task.c $    $Revision: 18 $
  VSS last change:    $Author: Dkharito $    $Date: 6/03/04 6:20p $    $Modtime: 6/03/04 6:19p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 
#include "xporting.h"
#include "xtvfsapi.h"

/* project include files */
#include "bdlm_task.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM) 

#define BDLMTASK_ILLEGAL_HANDLE 0xFFFFFFFF/* This should be defined in the Xporting */
#define BDLMTASK_TASK_STACK_SIZE          16384
#define BDLMTASK_TASK_MAX_MSGS_IN_QUEUE   50 /*the purge can cause a message queue overflow*/
#define BDLMTASK_TASK_MSG_SIZE            sizeof(BDLM_XMSG)
#define BDLM_COMPONENT_NAME               "BDLM"

#define BDLMTASK_PRIORITY             X_NDS_OS_PRIORITY_103 /* mapped to be close to PSC */

static BDLMTASK *bdlm_task_ref=XNULL; /*a kludge way to get the object reference when the task is starting!*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void BDLMTASK_MessageLoop(_in_out_ BDLMTASK *this);
PRVFUNC void BDLMTASK_StartTask( _in_ void* data);
PUBFUNC XSTATUS BDLMTASK_GetProcessHandle(_in_out_ BDLMTASK *this);
PUBFUNC BDLMTASK * BDLMTASK_GetBDLMTASKRef(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS BDLMTASK_Init(_in_out_ BDLMTASK *this)
{    
    XDEBUG_DEFINE_FUNC(BDLMTASK_Init)
    int     task_state = X_NDS_OS_STATUS_OK;
    static XBOOL initialized = XFALSE;
    int i;
    
    if ( !initialized )
    {
        initialized = XTRUE;

        bdlm_task_ref=this;

        /* Init the task's variables */
        this->task_handle     = BDLMTASK_ILLEGAL_HANDLE;
        this->task_is_running = XFALSE;
        this->number_of_clients=0;
        for(i=0;i<BDLMTASK_NUMBER_OF_CLIENT;i++)
        {
            this->clients[i].process_message_cb = XNULL;
            this->clients[i].prv_data = XNULL;
        }
   
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*4);
        task_state = X_NDS_OS_CreateProcess(BDLM_COMPONENT_NAME,
                                            BDLMTASK_StartTask,
                                            BDLMTASK_PRIORITY,
                                            BDLMTASK_TASK_STACK_SIZE,
                                            BDLMTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            BDLMTASK_TASK_MSG_SIZE,
                                            &(this->task_handle));
        if(task_state != X_NDS_OS_STATUS_OK)
        {
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
            XDEBUG_ASSERT_ZERO("THE BDLM TASK IS NOT CREATED!!!");
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
            return XSTATUS_ERROR;
        }
        return XSTATUS_OK;
            
    }
    
	return XSTATUS_ERROR;
}

PUBFUNC BDLMTASK_CLIENT_HANDLE BDLMTASK_AddClient(_in_out_ BDLMTASK *this,
                                                _in_ BDLMTASK_ProcessMessage cb, 
                                                _in_ void* prv_data)
{
    XDEBUG_DEFINE_FUNC(BDLMTASK_AddClient)
    
    BDLMTASK_CLIENT_HANDLE client_handle = BDLMTASK_ILLEGAL_CLIENT_HANDLE;
    int i;
    
    XDEBUG_ASSERT( cb ); /*we have to have a callback function*/
    XDEBUG_ASSERT( this->number_of_clients < BDLMTASK_NUMBER_OF_CLIENT );
    
    for(i=0;i<BDLMTASK_NUMBER_OF_CLIENT;i++)
    {
        if(this->clients[i].process_message_cb == XNULL)
        {
            this->clients[i].process_message_cb = cb;
            this->clients[i].prv_data = prv_data;
            client_handle = (BDLMTASK_CLIENT_HANDLE)(&(this->clients[i]));
            this->number_of_clients++;
            break;
        }
    }
  
    return client_handle;
}

/*===========================================================================*/
PUBFUNC void BDLMTASK_RemoveClient(_in_out_ BDLMTASK *this,
                                    _in_ BDLMTASK_CLIENT_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(BDLMTASK_RemoveClient)
    int i;
    
    XDEBUG_ASSERT( handle );
    XDEBUG_ASSERT( this->number_of_clients );
    
    for(i=0;i<BDLMTASK_NUMBER_OF_CLIENT;i++)
    {
        if(&(this->clients[i]) == (BDLMTASK_CLIENT*)handle)
        {
            this->clients[i].process_message_cb = XNULL;
            this->clients[i].prv_data = XNULL;
            this->number_of_clients--;
            break;
        }
    }
}

/*===========================================================================*/
PUBFUNC XSTATUS BDLMTASK_Shut(_in_out_ BDLMTASK *this)
{

	/* free resources! => don't have any resources to free yet :)*/

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS BDLMTASK_GetProcessHandle(_in_out_ BDLMTASK *this)
{
	return this->task_handle;
}

/*===========================================================================*/
PUBFUNC BDLMTASK * BDLMTASK_GetBDLMTASKRef(void)
{
	return bdlm_task_ref;
}

/*===========================================================================*/
PUBFUNC XSTATUS BDLMTASK_SendMessage(_in_ BDLMTASK *this, _in_ BDLMTASK_CLIENT_HANDLE handle, _in_ BDLM_XMSG* msg)
{
    XDEBUG_DEFINE_FUNC(BDLMTASK_SendMessage)
    int os_state = X_NDS_OS_STATUS_OK;

    if ( this->task_is_running )
    {
        msg->XCLASS = (XUSHORT)(((char*)handle - (char*)(this->clients)) / sizeof(BDLMTASK_CLIENT));
        os_state = X_NDS_OS_Send_MessageEx(this->task_handle, msg, sizeof(BDLM_XMSG));
        if(os_state != X_NDS_OS_STATUS_OK)
        {
            XDEBUG_ERROR_2(0u ,"X_NDS_OS_Send_MessageEx is failed! task_handle=0x%X ,status=%d", this->task_handle, os_state);
            return XSTATUS_ERROR;
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u ,"X_NDS_OS_Send_MessageEx was no called because the task is not initialized yet! task_handle=0x%X(don't count on the value:))", this->task_handle);
        return XSTATUS_ERROR;
    }

    return XSTATUS_OK;
}

PUBFUNC XBOOL BDLMTASK_IsReady(_in_ BDLMTASK *this)
{
    return this->task_is_running; 
}


PUBFUNC XBOOL BDLMTASK_WaitUntilTaskIsReady(_in_ BDLMTASK *this)
{
    XDEBUG_DEFINE_FUNC(BDLMTASK_WaitUntilTaskIsReady)
    if(this->task_is_running == XFALSE)
    {
        XDEBUG_LOW_REPORT_1(0u ,"Wait until the BDLM message queue is created! task_handle=0x%X ", this->task_handle);
        while (this->task_handle == BDLMTASK_ILLEGAL_HANDLE)
        {
		    X_NDS_OS_Time_Delay (5);
	    }
        this->task_is_running = XTRUE; 
        XDEBUG_LOW_REPORT_1(0u ,"BDLM message queue is created! task_handle=0x%X ", this->task_handle);
    }
    return this->task_is_running;
}


/*===========================================================================*/
PRVFUNC void BDLMTASK_MessageLoop(_in_out_ BDLMTASK *this)
{
    XDEBUG_DEFINE_FUNC(BDLMTASK_MessageLoop)
    int os_state=X_NDS_OS_STATUS_OK;
	XBOOL stat=XFALSE;
    BDLM_XMSG    msg;

    while ( XTRUE )
	{
        /* Get a message from the queue */
        os_state = X_NDS_OS_Get_MessageEx(this->task_handle, (void *)&msg, sizeof(BDLM_XMSG));
        if(os_state == X_NDS_OS_STATUS_OK)
        {
            /* Dispatch the message */
            stat = this->clients[msg.XCLASS].process_message_cb(&msg,this->clients[msg.XCLASS].prv_data);
            if(stat == XFALSE)
            {
                XDEBUG_WARNING_2(0u ,"BDLM didn't succeed to process the message! task_handle=0x%X ,status=%d", this->task_handle, stat);
            }
        }
        else
        {
            XDEBUG_ERROR_2(0u ,"X_NDS_OS_Get_MessageEx is failed! task_handle=0x%X ,status=%d", this->task_handle, stat);
        }
    }
}

/*===========================================================================*/
PRVFUNC void BDLMTASK_StartTask( _in_ void* data)
{
    XDEBUG_DEFINE_FUNC(BDLMTASK_StartTask)
    BDLMTASK *this=bdlm_task_ref;

    XDEBUG_ASSERT( this );
    
    if(this)
    {              
        XDEBUG_LOW_REPORT_1(0u ,"The BDLM task is runnning:)! task_handle=0x%X ", this->task_handle);

        /* Wait till the message queue is ready */ 
        BDLMTASK_WaitUntilTaskIsReady(this); 

        /*Start handling the messages*/
        BDLMTASK_MessageLoop(this);
    }
}


