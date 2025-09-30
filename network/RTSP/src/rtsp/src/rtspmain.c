/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           :  RTSPmain.c
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : The RTSP Wrapper for core 4.0.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "ucos.h"

/* Internal Includes */
#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspos.h"
#include "rtspmain.h"
#include "rtspeng.h"

#define  MH_CORE
//#define RTSP_MOCKED




uint16_t  RtspGetWindowUpdate (uint32_t session_handle) ;
void RtspStartMainTimer(void) ;
int32_t RTSPInitialise(void) ;
void RTSPSocketCallback(int32_t socketDescriptor, int32_t eventFlags );

void *RtspClientTask (void* data);
static uint16_t ProcessMsgQData(void *msg);
static uint16_t RTSPEventHandler( void* payload);
static void RtspReportStatus(uint32_t session_handle,uint32_t event,uint16_t status, void * parameter);
void RtspReleaseSemaphore(uint32_t session_handle);
static uint16_t GetSessionTableIndexFromSessionHandle(uint32_t session_handle);
static void RegisterRtspDespatcher(uint32_t session_handle,uint32_t event);
static  void RtspDespatcher(uint32_t session_handle, uint32_t  event);
static void UnregisterRtspDespatcher(uint32_t session_handle);


#ifdef MH_CORE
extern OS_EVENT *task_sync_sem;
#endif

typedef struct _rtsp_session_handle_table
{
    uint32_t  session_handle;
    uint32_t despatcher_event;
    RTSP_RESPONSE_CB resp_cb_func;
    sem_t *rtsp_sem_tag;
    uint8_t is_synch;
    uint16_t status;
} RTSP_SESSION_TABLE;

RTSP_SESSION_TABLE rtsp_session_table[MAX_NO_OF_SESSIONS];

uint32_t RTSP_MESSAGE_QUEUE_TAG;
uint32_t RTSP_TASK_TAG;

/*******************************************************************************
 *
 *  Function Name : RTSPInitialise
 *  Description   : The RTSP initialisation function. This will create the task, message queues
 *                        and semaphores.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : int32_t   0 if success
 *
 ******************************************************************************/

int32_t RTSPInitialise()
{
    uint32_t i=0;
    pthread_t thread;
    pthread_attr_t attr;
    const char *name_mq="RTSP_Message_queue";
    mode_t mode=0;
    struct mq_attr mqattr;
    const char *name_sem="RTSP_Sem";
    
    RTSP_DEBUG_TRACE(("\n RTSP Initialise \n"));
    RTSP_DEBUG_TRACE(("\n RTSP version : %s \n",Rtsp_GetVersion()));
    
    if((RTSP_MESSAGE_QUEUE_TAG=RTSPMessageQueueCreate(name_mq, O_RDWR|O_CREAT,mode, mqattr))>=0)
        {
            if(RTSPThreadCreate(&thread,&attr,RtspClientTask,NULL )==(uint16_t)RTSP_ERR_OK)
                {
                    RtspInitialise();
                    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
                        {
                            rtsp_session_table[i].session_handle=0;
                            rtsp_session_table[i].despatcher_event=0;
                            rtsp_session_table[i].resp_cb_func=NULL;
                            rtsp_session_table[i].rtsp_sem_tag=RTSPSemaphoreCreate(name_sem,O_RDWR|O_CREAT,mode,0);
                            rtsp_session_table[i].status=(uint16_t)RTSP_ERR_OK;
                            rtsp_session_table[i].is_synch=_FALSE;
                        }
                    RTSP_DEBUG_TRACE(("\n RTSP Initialise exit status =%d \n",RTSP_ERR_OK));
                    return RTSP_ERR_OK;
                }
            else
                {
                    RTSP_DEBUG_ERROR(("\n RTSP Initialise exit status =%d \n",RTSP_ERR_OS_ERR));
                    return RTSP_ERR_OS_ERR;
                }
        }
    else
        {
            RTSP_DEBUG_ERROR(("\n RTSP Initialise exit status =%d \n",RTSP_ERR_OS_ERR));
            return RTSP_ERR_OS_ERR;
        }

}

/*******************************************************************************
 *
 *  Function Name : RtspClientTask
 *  Description   : The RTSP Task
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Never
 *
 ******************************************************************************/


void *RtspClientTask(void* data)
{

    uint8_t err;
    int32_t  status;
    uint32_t message_size=0;
    static uint8_t message[RTSP_MAX_MESSAGE_SIZE] = {0};

    /* task synchronisaiton stuff - need to be done by all tasks */
    RTSP_DEBUG_TRACE(("\n RTSP TASK STARTED \n"));

#ifdef MH_CORE
    OSSemPend(task_sync_sem, 0, &err);
    OSSemPost(task_sync_sem);
#endif

    /* This will kick off the timer required for RTSP client. */
    RtspStartMainTimer();


    for( ; ; )  /* Never exits from this loop */
    {
        status = RTSPMessageQueuePend(RTSP_MESSAGE_QUEUE_TAG, (char *)message, message_size, 0);

        if(!status)
        {
            status = ProcessMsgQData((void *)message);
        }
        memset((void *)message, 0, RTSP_MAX_MESSAGE_SIZE);
    }
}

/*******************************************************************************
 *
 *  Function Name : ProcessMsgQData
 *  Description   : This function processes the messages from the message queue.
 *
 *  Parameters    : OSMsg *msg
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/

static uint16_t ProcessMsgQData(void *msg)
{
    uint16_t status = (uint16_t)RTSP_ERR_OK;

    status = RTSPEventHandler(msg);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTSP_Mocker
 *  Description   : This function handles the RTSP events fo mocking.
 *
 *  Parameters    :  void* payload : The payload from application.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/
#ifdef RTSP_MOCKED

static uint16_t RTSP_Mocker( void* payload)
{

    RTSP_PAYLOAD *pl = (RTSP_PAYLOAD *)payload;
    uint32_t pos=0;
    switch(pl->event)
        {
            case EV_RTSP_CREATE_SESSION:
            RtspReportStatus(pl->pld.create_session.session_handle,EV_RTSP_CREATE_SESSION,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_STOP_SESSION:
            RtspDestroySession(pl->pld.stop_session.session_handle, _TRUE);
            RtspReportStatus(pl->pld.create_session.session_handle,EV_RTSP_DESTROY_SESSION,RTSP_ERR_OK, NULL);
            if(!(RtspIsSynch(pl->pld.destroy_session.session_handle)))
                {
                    ResetSessionTable(pl->pld.destroy_session.session_handle);
                }
            break;

            case EV_RTSP_PLAY_EX:
            RtspReportStatus(pl->pld.play_ex.session_handle,EV_RTSP_PLAY_EX,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_START_PLAY:
            RtspReportStatus(pl->pld.start_play.session_handle,EV_RTSP_START_PLAY,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_PAUSE:
            RtspReportStatus(pl->pld.pause.session_handle,EV_RTSP_PAUSE,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_RESUME_PLAY:
            RtspReportStatus(pl->pld.play_ex.session_handle,EV_RTSP_RESUME_PLAY,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_SET_SCALE:
            RtspReportStatus(pl->pld.play_ex.session_handle,EV_RTSP_SET_SCALE,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_SET_SPEED:
            RtspReportStatus(pl->pld.play_ex.session_handle,EV_RTSP_SET_SPEED,RTSP_ERR_OK, NULL);
            break;

            case EV_RTSP_SET_POSITION:
            RtspReportStatus(pl->pld.play_ex.session_handle,EV_RTSP_SET_POSITION,RTSP_ERR_OK,&pos );
            break;


        }
    return (uint16_t)RTSP_ERR_OK;

}
#endif

/*******************************************************************************
 *
 *  Function Name : ProcessMsgQData
 *  Description   : This function handles the RTSP events.
 *
 *  Parameters    : uint32_t  event : RTSP event
 *                         void* payload : The payload from application.
 *  Changes       :
 *  Returns       : uint16_t 0 if ok.
 *
 ******************************************************************************/


static uint16_t RTSPEventHandler( void* payload)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    RTSP_PAYLOAD *pl = (RTSP_PAYLOAD *)payload;

    RTSP_DEBUG_TRACE(("\n RTSP Controller event handler : event = %d\n",pl->event));
#ifdef RTSP_MOCKED
    RTSP_Mocker(payload);
    return RTSP_ERR_OK;
#endif
    switch(pl->event)
        {
            case EV_RTSP_CREATE_SESSION:
            RegisterRtspDespatcher(pl->pld.create_session.session_handle,EV_RTSP_CREATE_SESSION);
            RtspDespatcher(pl->pld.create_session.session_handle,EV_RTSP_CREATE_SESSION);
            RtspConfigureSession(pl->pld.create_session.session_handle);
            break;

            case EV_RTSP_DESTROY_SESSION:
            status = RtspDestroySession(pl->pld.destroy_session.session_handle, _TRUE);
            RtspReportStatus(pl->pld.destroy_session.session_handle, EV_RTSP_DESTROY_SESSION,status, NULL);
            UnregisterRtspDespatcher(pl->pld.destroy_session.session_handle);
            if(!(RtspIsSynch(pl->pld.destroy_session.session_handle)))
                {
                    ResetSessionTable(pl->pld.destroy_session.session_handle);
                }
            break;

            case EV_RTSP_PLAY_EX:
            status = RtspPlayEx(pl->pld.play_ex.session_handle,pl->pld.play_ex.play);
            break;

            case EV_RTSP_START_PLAY:
            status = RtspStartPlay(pl->pld.start_play.session_handle);
            break;

            case EV_RTSP_GET_SDP:
            status = RtspGetSDPInfo( pl->pld.start_session.session_handle);
            break;

            case EV_RTSP_START_SESSION:
            status = RtspStartSession(pl->pld.start_session.session_handle);
            break;

            case EV_RTSP_STOP_SESSION:
            status = RtspStopSession(pl->pld.stop_session.session_handle);
            break;

            case EV_RTSP_PAUSE:
            status = RtspPause(pl->pld.pause.session_handle);
            break;

            case EV_RTSP_SET_SCALE:
                if(pl->pld.set_scale.scale_num > 0)
                    {
                        status = RtspFastForward(pl->pld.set_scale.session_handle,pl->pld.set_scale.scale_num,pl->pld.set_scale.scale_denom);
                    }
                else
                    {
                        status = RtspFastBackward(pl->pld.set_scale.session_handle,pl->pld.set_scale.scale_num,pl->pld.set_scale.scale_denom);
                    }
            break;

            case EV_RTSP_RESUME_PLAY:
            status = RtspResumePlay(pl->pld.resume_play.session_handle);
            break;

            case EV_RTSP_SET_SPEED:
            status= RtspSetSpeed( pl->pld.set_speed.session_handle,pl->pld.set_speed.speed_num,pl->pld.set_speed.speed_denom);
            break;

            case EV_RTSP_SET_POSITION:
            if(pl->pld.set_position.abs_flag == _TRUE)
                {
                    RtspSetPosition(pl->pld.set_position.session_handle,(pl->pld.set_position.position+pl->pld.set_position.offset));
                }
            else
                {
                    if(pl->pld.set_position.position == POS_BEGINNING)
                        {
                            RtspSetPosition(pl->pld.set_position.session_handle,pl->pld.set_position.offset);
                        }
                    if(pl->pld.set_position.position == POS_BEGINNING)
                        {
                            uint32_t  duration;
                            RtspGetContentDuration(pl->pld.set_position.session_handle,&duration);
                            RtspSetPosition(pl->pld.set_position.session_handle,(duration-pl->pld.set_position.offset));
                        }
                    if(pl->pld.set_position.position == POS_CURRENT)
                        {
                            RegisterRtspDespatcher(pl->pld.create_session.session_handle,EV_RTSP_SET_POSITION);
                            RegisterRtspDespatcher(pl->pld.create_session.session_handle,EV_RTSP_SET_POSITION);
                        }
                }
            break;

            case  EV_RTSP_POSITION_UPDATE:
            status = RtspGetPositionUpdate(pl->pld.position_update.session_handle) ;
            break;

            case EV_RTSP_WINDOW_UPDATE:
            status = RtspGetWindowUpdate(pl->pld.window_update.session_handle);
            break;

            case EV_RTSP_GETPARAMETER:
            /*status = rtsp_getparameter(pl->get_parameter.session_handle,pl->get_parameter.param_type,pl->get_parameter.value);*/
            break;

            case EV_RTSP_SERVER_MESSAGE:
            status = RtspHandleServerMessage(pl->pld.server_message.socket);
            break;

            case EV_RTSP_TIMER:
            status = RtspTimerExpired(pl->pld.timer_exp.timer_id);
            break;

            case EV_RTSP_CLIENT_AUTHORISATION:
            status = RtspClientAutherisationInit(pl->pld.client_auth.session_handle);
            break;

            case EV_RTSP_NAT_TRAVERSAL:
            status = RtspNATTraversalInit(pl->pld.nat_trav.session_handle);
            break;

            default :
            break;
        }
    RTSP_DEBUG_TRACE(("\n RTSP Controller event handler : status = %d\n",status));
    return status;

}




/*******************************************************************************
 *
 *  Function Name : RegisterRtspDespatcher
 *  Description   : This function will register an event to despatcher.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *                         uint32_t  event : Event to register.
 *  Changes
 *  Returns       : none
 *
 ******************************************************************************/

static void RegisterRtspDespatcher(uint32_t session_handle, uint32_t  event)
{
    uint16_t session_table_index = 0;   /* CQ 01129700*/
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        rtsp_session_table[session_table_index].despatcher_event=event;
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspDespatcher
 *  Description   : This function Despatch various RTSP Events as required.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *                         uint32_t  event : Despatch event.
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void RtspDespatcher(uint32_t session_handle,uint32_t event)
{

    RTSP_PAYLOAD payload;
    uint32_t position;

    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        switch(rtsp_session_table[session_table_index].despatcher_event )
        {
            case EV_RTSP_CREATE_SESSION:

            switch(event)
                {
                    case EV_RTSP_CREATE_SESSION:
                    event=0;
                    break;

                    case EV_RTSP_CONFIGURE_SESSION:
                    if(RtspIsClientAuthorisationRequired(session_handle))
                        {
                            event=EV_RTSP_CLIENT_AUTHORISATION;
                        }
                    else
                        {
                            event=EV_RTSP_START_SESSION;
                        }
                    break;

                    case EV_RTSP_CLIENT_AUTHORISATION:
                    event=EV_RTSP_START_SESSION;
                    break;

                    /*case EV_RTSP_GET_SDP:
                    event=EV_RTSP_START_SESSION;
                    break;*/

                    case EV_RTSP_START_SESSION:
                    event=EV_RTSP_NAT_TRAVERSAL;
                    break;
                }

            payload.pld.create_session.session_handle=session_handle;
            break;

            case EV_RTSP_STOP_SESSION:

            switch(event)
                {
                    case EV_RTSP_STOP_SESSION:
                    event=EV_RTSP_DESTROY_SESSION;
                    break;

                    case EV_RTSP_DESTROY_SESSION:
                    event=0;
                    break;

                }
            payload.pld.destroy_session.session_handle=session_handle;
            break;

            case EV_RTSP_SET_POSITION:

                switch(event)
                    {
                        case EV_RTSP_SET_POSITION:
                        event=EV_RTSP_POSITION_UPDATE;
                        payload.pld.position_update.session_handle=session_handle;
                        break;

                        case EV_RTSP_POSITION_UPDATE:
                        event=EV_RTSP_SET_POSITION;
                        payload.pld.set_position.session_handle=session_handle;
                        RtspGetStreamPosition(session_handle,&position);
                        payload.pld.set_position.position=position;
                        payload.pld.set_position.abs_flag=_TRUE;
                        payload.pld.set_position.offset=0;
                        UnregisterRtspDespatcher(session_handle);
                        break;

                    }


        }

        if(event)
        {
            payload.event=event;
            RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
        }
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }

}

/*******************************************************************************
 *
 *  Function Name : UnregisterRtspDespatcher
 *  Description   : This function will unregister the despatcher.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void UnregisterRtspDespatcher(uint32_t session_handle)
{

    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        rtsp_session_table[session_table_index].despatcher_event=0;
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }
}

/*******************************************************************************
 *
 *  Function Name : RegisterResponseCallback
 *  Description   : This function will register the response callback function for Generic RTSP client.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *                  RTSP_RESPONSE_CB function_ptr : The function to be registered.
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

uint16_t RegisterResponseCallback(uint32_t session_handle,RTSP_RESPONSE_CB function_ptr)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

   if(session_table_index < MAX_NO_OF_SESSIONS)
   {
        status=RtspRegisterResponseCallback(session_handle,  &RtspResponseCallbackFunction);
        if(status==(uint16_t)RTSP_ERR_OK)
        {
            rtsp_session_table[session_table_index].resp_cb_func=function_ptr;
        }
    }
    else
    {
        status = (uint16_t)RTSP_ERR_INVALID_SESSION ;
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspResponseCallbackFunction
 *  Description   : This function will be called by the Generic client to notify response.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *                        uint32_t event : The response is for this event.
 *                        uint16_t status 0 if ok.
 *                        void * parameter
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void RtspResponseCallbackFunction(uint32_t session_handle,uint32_t event,uint16_t status, void * parameter)
{
    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    switch(event)
        {
            /* CQ: 769887*/
            case EV_RTSP_GETPARAMETER:
                 RtspReportStatus(session_handle,event,status, parameter);
                 break;

            case EV_RTSP_GET_SDP:
            if(status==(uint16_t)RTSP_ERR_OK)
                {
                    RtspDespatcher(session_handle,event);
                }
            else
                {
                    RtspReportStatus(session_handle,EV_RTSP_CREATE_SESSION,status, parameter);
                    UnregisterRtspDespatcher(session_handle);
                    if(!(RtspIsSynch(session_handle)))
                        {
                            RtspDestroySession(session_handle, _TRUE);
                            ResetSessionTable(session_handle);
                        }
                }
            break;

            case EV_RTSP_CONFIGURE_SESSION:
            if(status==RTSP_ERR_OK)
                {
                    RtspDespatcher(session_handle,event);
                }
            else
                {
                    RtspReportStatus(session_handle,EV_RTSP_CREATE_SESSION,status, parameter);
                    UnregisterRtspDespatcher(session_handle);
                    if(!(RtspIsSynch(session_handle)))
                        {
                            RtspDestroySession(session_handle, _TRUE);
                            ResetSessionTable(session_handle);
                        }
                }
            break;

            case EV_RTSP_CLIENT_AUTHORISATION:
            if(status==(uint16_t)RTSP_ERR_OK)
                {
                    RtspDespatcher(session_handle,event);
                }
            else
                {
                    RtspReportStatus(session_handle,EV_RTSP_CREATE_SESSION,status, parameter);
                    UnregisterRtspDespatcher(session_handle);
                    if(!(RtspIsSynch(session_handle)))
                        {
                            RtspDestroySession(session_handle, _TRUE);
                            ResetSessionTable(session_handle);
                        }
                }
            break;

            case EV_RTSP_NAT_TRAVERSAL:
            RtspReportStatus(session_handle,EV_RTSP_CREATE_SESSION,status, parameter);
            UnregisterRtspDespatcher(session_handle);
            if(status!=(uint16_t)RTSP_ERR_OK)
                {
                    if(!(RtspIsSynch(session_handle)))
                            {
                                RtspDestroySession(session_handle, _TRUE);
                                ResetSessionTable(session_handle);
                            }
                }
            break;
            case EV_RTSP_STOP_SESSION:
                    RegisterRtspDespatcher(session_handle, event);
                    RtspDespatcher(session_handle, event);
            break;

            case EV_RTSP_START_SESSION:
            if(RtspIsNATTraversalRequired(session_handle)&& status == (uint16_t)RTSP_ERR_OK)
                {
                    RtspDespatcher(session_handle, event);
                }
            else
                {
            RtspReportStatus(session_handle,EV_RTSP_CREATE_SESSION,status, parameter);
                    UnregisterRtspDespatcher(session_handle);
                    if(status!=(uint16_t)RTSP_ERR_OK)
                        {
                            if(!(RtspIsSynch(session_handle)))
                                    {
                                        RtspDestroySession(session_handle, _TRUE);
                                        ResetSessionTable(session_handle);
                                    }
                        }
                }
            break;

            case EV_RTSP_POSITION_UPDATE:
            {
                session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

                if(session_table_index < MAX_NO_OF_SESSIONS)
                {
                    if(rtsp_session_table[session_table_index].despatcher_event==EV_RTSP_SET_POSITION)
                    {
                        if(status==(uint16_t)RTSP_ERR_OK || status==(uint16_t)RTSP_ERR_INVALID_RANGE)
                            {
                                RtspDespatcher(session_handle,event);
                            }
                        else
                            {
                                RtspReportStatus(session_handle,rtsp_session_table[session_table_index].despatcher_event,status, parameter);
                                UnregisterRtspDespatcher(session_handle);
                            }
                    }
                    else
                    {
                        RtspReportStatus(session_handle,event,status, parameter);
                    }
                }
                else
                {
                    RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
                }
            }
            break;

            case EV_RTSP_WINDOW_UPDATE:
            RtspReportStatus(session_handle,event,status, parameter);
            break;

            case EV_RTSP_END_OF_STREAM:
            case EV_RTSP_BEGIN_OF_STREAM:
            {
                session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

                if(session_table_index < MAX_NO_OF_SESSIONS)
                {
                    if(rtsp_session_table[session_table_index].resp_cb_func)
                    {
                        RTSP_DEBUG_TRACE(("\nRTSP Callback EOS"));
                        rtsp_session_table[session_table_index].resp_cb_func(session_handle, event,status,NULL);
                    }
                }
                else
                {
                    RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
                }
            }
            break;

            /* CQ01258545 when SCTV RestartTV seachange VOD Server playback meets the LIVE point*/
            case EV_RTSP_REACHED_LIVE:
            {
                session_table_index = GetSessionTableIndexFromSessionHandle(session_handle);

                if(session_table_index < MAX_NO_OF_SESSIONS)
                {
                    if(rtsp_session_table[session_table_index].resp_cb_func)
                    {
                        RTSP_DEBUG_TRACE(("\nRTSP Callback Reached Live"));
                        rtsp_session_table[session_table_index].resp_cb_func(session_handle, event,status,NULL);
                    }
                }
                else
                {
                    RTSP_DEBUG_ERROR(("\n in case EV_RTSP_REACHED_LIVE: Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));
                }
            }
            break;

            case EV_RTSP_FAST_BACKWARD:
            case EV_RTSP_FAST_FORWARD:
            event=EV_RTSP_SET_SCALE;
            RtspReportStatus(session_handle,event,status, parameter);
            break;

            case EV_RTSP_PAUSE:
            case EV_RTSP_PLAY_EX:
            case EV_RTSP_START_PLAY:
            case EV_RTSP_RESUME_PLAY:
            case EV_RTSP_SET_SPEED:
            case EV_RTSP_SET_POSITION:
            RtspReportStatus(session_handle,event,status, parameter);
            break;
            case EV_RTSP_ERR_SRM_AUTHORIZATION_FAIL:
            {
                session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

                if(session_table_index < MAX_NO_OF_SESSIONS)
                {
                    if(rtsp_session_table[session_table_index].resp_cb_func)
                    {
                        rtsp_session_table[session_table_index].resp_cb_func(session_handle, event,status,NULL);
                        RtspDestroySession(session_handle, _TRUE);
                        ResetSessionTable(session_handle);
                    }
                }
                else
                {
                    RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
                }
            }
            break;
/* announce error code handling */
            case EV_RTSP_DOWNSTREAM_FAILURE:
            case EV_RTSP_STREAM_MARKER_MISMATCH:
            case EV_RTSP_ENCRYPTION_ENGINE_FAILURE:
            case EV_RTSP_STREAM_BANDWIDTH_EXCEEDS:
            case EV_RTSP_DOWNSTREAM_DESTINATION_UNREACHABLE:
            case EV_COMPONENT_ENCRYPTION_FAILURE:
            case EV_RTSP_ECMG_SESSION_FAILURE:
            case EV_RTSP_TICKET_EXPIRED:
            case EV_RTSP_SESSION_TERMINATED:
            case EV_RTSP_SESSION_TERMINATED_HEART_BEAT_MISSED:
            case EV_RTSP_SESSION_TERMINATED_ASSET_DELETED:
            case EV_RTSP_SESSION_TERMINATED_RESOURCE_UNAVAILABLE:
            case EV_RTSP_CLIENT_SESSION_TERMINATED:
            case EV_RTSP_DATA_READ_ERROR:
            case EV_RTSP_PLAYOUT_STALLED:  /* 4400 ERROR READING content */
            case EV_RTSP_PLAYOUT_RESUMED:
            case EV_RTSP_SERVER_ISSUE:
            case EV_RTSP_SERVER_INTERNAL_ISSUE:
            case EV_RTSP_BANDWIDTH_LIMIT_EXCEEDED:
            case EV_RTSP_SESSION_IN_PROGRESS:
            case EV_RTSP_PLAYOUT_CANCELLED:
            case EV_RTSP_PLAYOUT_STARTED:
            case EV_RTSP_COMPULSORY_QUIT:
            case EV_RTSP_LOCATE_AT_CURRENT_LIVE:
            case EV_RTSP_SERVICE_NOT_SUBSCRIBED:
            case EV_RTSP_SESSION_EXPIRED:
            case EV_RTSP_BAD_FILE:
            case EV_RTSP_MISSING_FILE:
            case EV_RTSP_INSUFFICIENT_MDS_BANDWIDTH:
            case EV_RTSP_SERVER_RESOURCE_NOT_AVAILABLE:
            case EV_RTSP_SERVER_UNKNOWN_ERROR:

                RtspReportStatus(session_handle,event,status, parameter);
                break;

            default:
                RTSP_DEBUG_TRACE(("\n RtspResponseCallbackFunction Error: Event %d Not Handled",event));
                break;
        }

}

/*******************************************************************************
 *
 *  Function Name : IsSessionHandleValid
 *  Description   : This function will check if a handle is valid.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/

bool IsSessionHandleValid(uint32_t session_handle)
{

    uint32_t i;
    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
    {
        if(rtsp_session_table[i].session_handle==session_handle)
        {
            break;
        }
    }
    if(i==MAX_NO_OF_SESSIONS)
    {
        return _FALSE;
    }
    else
    {
        return _TRUE;
    }

}

/*******************************************************************************
 *
 *  Function Name : SetSessionTable
 *  Description   : This function will allocate a sesion table for a session.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void SetSessionTable(uint32_t session_handle)
{

    uint32_t i;
    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
    {
        if(rtsp_session_table[i].session_handle==0)
        {
            break;
        }
    }
    if(i < MAX_NO_OF_SESSIONS)
    {
        rtsp_session_table[i].session_handle=session_handle;
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",i,session_handle));      
    }

}

/*******************************************************************************
 *
 *  Function Name : GetSessionTableIndexFromSessionHandle
 *  Description   : This function will get the session table index from the session handle.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : uint16_t : table index.
 *
 ******************************************************************************/

static uint16_t GetSessionTableIndexFromSessionHandle(uint32_t session_handle)
{

    uint16_t i;
    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
        {
            if(rtsp_session_table[i].session_handle==session_handle)
                {
                    break;
                }
        }
    return i;

}

/*******************************************************************************
 *
 *  Function Name : ResetSessionTable
 *  Description   : This function will free a sesion table for a session.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void ResetSessionTable(uint32_t session_handle)
{
    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    /* CQ587507: store the session table index in an variable and reference it, this will avoid possible
               memory violation */
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;
    /* CQ587507: check for index validity */
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
         RTSP_DEBUG_TRACE(("\nResetSessionTable: session_handle is %u\n", session_handle));
        /* CQ587507: store the session table index in an variable and reference it, this will avoid possible
                   memory violation */
        
        rtsp_session_table[session_table_index].despatcher_event =0;
        rtsp_session_table[session_table_index].is_synch=0;
        rtsp_session_table[session_table_index].status=(uint16_t)RTSP_ERR_OK;
        rtsp_session_table[session_table_index].resp_cb_func=NULL;
        rtsp_session_table[session_table_index].session_handle=0;
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspWaitOnSemaphore
 *  Description   : This function will request for a semaphore.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void RtspWaitOnSemaphore(uint32_t session_handle)
{

    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        rtsp_session_table[session_table_index].is_synch=_TRUE;
        RTSPSemaphoreWait( rtsp_session_table[session_table_index].rtsp_sem_tag);
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspReleaseSemaphore
 *  Description   : This function will release a semaphore.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void RtspReleaseSemaphore(uint32_t session_handle)
{

    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        RTSPSemaphoreRelease(rtsp_session_table[session_table_index].rtsp_sem_tag);
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspGetStatus
 *  Description   : This function will get the current status of a session.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
uint16_t RtspGetStatus(uint32_t session_handle)
{

    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        return rtsp_session_table[session_table_index].status;
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));
        return (uint16_t)RTSP_ERR_INVALID_SESSION ;
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspSetSynch
 *  Description   : This function will toggele the synchronous / asynchronous mode.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *                         uint8_t synch : 0 for asynch , 1 for synch
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void RtspSetSynch(uint32_t session_handle,uint8_t synch)
{
    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        if(synch)
        {
            rtsp_session_table[session_table_index].is_synch=_TRUE;
        }
        else
        {
            rtsp_session_table[session_table_index].is_synch = _FALSE;
        }
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));      
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspIsSynch
 *  Description   : This function will check the session is in  synchronous or asynchronous mode.
 *
 *  Parameters    : uint32_t session_handle : session reference
 *
 *  Changes       :
 *  Returns       :  uint8_t synch : 0 for asynch , 1 for synch
 *
 ******************************************************************************/
uint8_t RtspIsSynch(uint32_t session_handle)
{

    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {
        return rtsp_session_table[session_table_index].is_synch;
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));
        return FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : TCPSocketCallback
 *  Description   : This function will be called by ipstack for notifying message Reception.
 *
 *  Parameters    : int32_t socket : socketDescriptor
 *                         int32_t eventFlags
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void RTSPSocketCallback(int32_t socketDescriptor, int32_t eventFlags )
{

    RTSP_PAYLOAD pl;
    RTSP_DEBUG_TRACE(("RTSP callback called : socket = %d\n",socketDescriptor));
    pl.event=EV_RTSP_SERVER_MESSAGE;
    pl.pld.server_message.socket=socketDescriptor;
    RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG,(const char  *) &pl, sizeof(RTSP_PAYLOAD),0);

}

/*******************************************************************************
 *
 *  Function Name : RtspReportStatus
 *  Description   : This function will be called to notify API result to the user.
 *
 *  Parameters    : uint32_t session_handle
 *                         uint16_t status
 *                         void * parameter
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void RtspReportStatus(uint32_t session_handle,uint32_t event,uint16_t status, void * parameter)
{
    /* CQ1118249 */
    uint16_t session_table_index = 0;             /* CQ 01129700*/ 
    
    session_table_index = GetSessionTableIndexFromSessionHandle(session_handle) ;

    /* GET HD PVR was crashing due to GetSessionTableIndexFromSessionHandle returning MAX_NO_OF_SESSIONS, 
            hence check session handle validity before calling GetSessionTableIndexFromSessionHandle*/
    if(session_table_index < MAX_NO_OF_SESSIONS)
    {       
        RTSP_DEBUG_TRACE(("\nRtspReportStatus : session_handle = %d event = %d status = %d session_index = %u\n",session_handle, event,status,session_table_index ));
        
        if(rtsp_session_table[session_table_index].resp_cb_func)
        {
            rtsp_session_table[session_table_index].resp_cb_func(session_handle, event,status,parameter);
        }
        if(rtsp_session_table[session_table_index].is_synch)
        {
            rtsp_session_table[session_table_index].status=status;
            RtspReleaseSemaphore(session_handle);
        }
    }
    else
    {
        RTSP_DEBUG_ERROR(("\n Session handle not found in session table [%d:%d] \n",session_table_index,session_handle));
    }

}


