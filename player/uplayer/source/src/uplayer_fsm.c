
/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/
#include <stdio.h>

/* project include files */
#include "tv_core.h"
#include "uplayer.h"
#include "uplayer_internal.h"
#include "xdebug_ng.h"

/* Debug definitions */
XDEBUG_DEFINE_FILE(__FILE__, UPLAYER)


/******************************************************************************\
  \Definitions
\******************************************************************************/

#define ELEMENTS_OF(array)  (sizeof array / sizeof array [0])

#define PRVFUNC static /* private function */

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Variables
\******************************************************************************/


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

PRVFUNC STATUS PLAYER_HandleStarting (void* param);
PRVFUNC STATUS PLAYER_HandleRunning (void *param);
PRVFUNC STATUS PLAYER_HandleErrorInStart (void *param);
PRVFUNC STATUS PLAYER_HandleWarningInStart (void *param);
PRVFUNC STATUS PLAYER_HandleResumeFromSuspendedStart (void *param);
PRVFUNC STATUS PLAYER_HandleErrorInPlay (void *param);
PRVFUNC STATUS PLAYER_HandleWarningInPlay (void *param);
PRVFUNC STATUS PLAYER_HandleResmeFromRunningSuspended (void *param);
PRVFUNC STATUS PLAYER_HandleStopFromRunning (void *param);
PRVFUNC STATUS PLAYER_HandleStopFromStarting (void *param);
PRVFUNC STATUS PLAYER_HandleStopError (void *param);
PRVFUNC STATUS PLAYER_HandleStopError (void *param);
PRVFUNC STATUS PLAYER_HandleStopped (void *param);

static void PLAYER_NotifyStateTransition(PLAYER_SESSION_INSTANCE *session_param,LONG param1);
static STATUS PLAYER_NotifyPlayerError(PLAYER_SESSION_INSTANCE *session_param);


/******************************************************************************\
  \Type definitions
\******************************************************************************/



static FSM_ENTRY uplayer_states[] = {

	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_START, PLAYER_SESSION_STATE_STARTING, PLAYER_HandleStarting, "state[NONE]", "Input[START]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[STARTED]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[ERROR]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[SUSPENDED]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[PLAY_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_RESUME_LOP, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[STOP]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_STOP, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[STOP]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_NONE, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_NONE, NULL,  "state[NONE]", "Input[STOPPED]"},

	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_START, PLAYER_SESSION_STATE_STARTING, NULL, "state[STARTING]", "Input[START]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_RUNNING, PLAYER_HandleRunning, "state[STARTING]","Input[STARTED"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_FATAL, PLAYER_HandleErrorInStart, "state[STARTING]","Input[START_ERROR]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_HandleWarningInStart, "state[STARTING]","Input[START_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_STARTING, NULL, "state[STARTING]","Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_STARTING, NULL, "state[STARTING]","Input[PLAY_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_RESUME_LOP, PLAYER_SESSION_STATE_STARTING, NULL, "state[STARTING]","Input[RESUME_LOP]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_STOP,PLAYER_SESSION_STATE_STOPPING,  PLAYER_HandleStopFromRunning,"state[STARTING]","Input[INPUT_STOP]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_STARTING, NULL,"state[STARTING]","Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_STARTING, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_NONE, PLAYER_HandleStopped,"state[STARTING]","Input[STOPPED]"},


	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_START, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[START]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[STARTED]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_FATAL, PLAYER_HandleErrorInStart,"state[SUSPENDED]","Input[START_ERROR]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[START_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[SUSPENDED]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_RESUME_LOP,PLAYER_SESSION_STATE_STARTING, PLAYER_HandleResumeFromSuspendedStart,"state[SUSPENDED]","Input[START]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_STOP, PLAYER_SESSION_STATE_STOPPING, PLAYER_HandleStopFromRunning,"state[SUSPENDED]","Input[STOP]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_START_SUSPENDED, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_START_SUSPENDED, NULL,"state[SUSPENDED]","Input[STOPPED]"},

	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_START, PLAYER_SESSION_STATE_RUNNING, NULL, "state[RUNNING]","Input[START]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_RUNNING, NULL, "state[RUNNING]","Input[STARTED]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_RUNNING, NULL, "state[RUNNING]","Input[START_ERROR]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_RUNNING, NULL, "state[RUNNING]","Input[START_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_FATAL, PLAYER_HandleErrorInPlay, "state[RUNNING]","Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_HandleWarningInPlay,"state[RUNNING]","Input[PLAY_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_RESUME_LOP, NULL, "state[RUNNING]","Input[RESUME_LOP]" },
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_STOP, PLAYER_SESSION_STATE_STOPPING, PLAYER_HandleStopFromRunning, "State[RUNNING]", "Input[STOP]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_RUNNING, NULL, "state[RUNNING]","Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_RUNNING, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_RUNNING, NULL, "state[RUNNING]","Input[STOPPED]"},

	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_START, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[START]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[STARTED]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[START_ERROR]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[TART_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_FATAL, PLAYER_HandleErrorInPlay, "state[RUN_SUSPENDED]","Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[PLAY_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_RESUME_LOP, PLAYER_SESSION_STATE_RUNNING, PLAYER_HandleResmeFromRunningSuspended, "state[RUN_SUSPENDED]","Input[RESUME_LOP]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_STOP, PLAYER_SESSION_STATE_STOPPING, PLAYER_HandleStopFromRunning, "state[RUN_SUSPENDED]","Input[STOP]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_RUN_SUSPENDED, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_RUN_SUSPENDED, NULL, "state[RUN_SUSPENDED]","Input[STOPPED]"},

	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_START, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[START]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[STARTED]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[START_ERROR]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[START_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[PLAY_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_RESUME_LOP, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[RESUME_LOP]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_STOP, PLAYER_SESSION_STATE_STOPPING, NULL, "state[STOPPING]", "Input[STOP]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_FATAL, PLAYER_HandleStopError, "state[STOPPING]", "Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_STOPPING, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_NONE, PLAYER_HandleStopped, "state[STOPPING]", "Input[STOPPED]"},

	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_START, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[START]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_STARTED, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[STARTED]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_START_ERROR, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[START_ERROR]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_START_SUSPENDED, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[START_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_PLAY_ERROR, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[PLAY_ERROR]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_PLAY_SUSPENDED, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[PLAY_SUSPENDED]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_RESUME_LOP, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[RESUME_LOP]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_STOP, PLAYER_SESSION_STATE_FATAL,PLAYER_HandleStopFromRunning, "state[FATAL]", "Input[STOP]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_STOP_ERROR, PLAYER_SESSION_STATE_FATAL,NULL, "state[FATAL]", "Input[STOP_ERROR]"},
	{ PLAYER_SESSION_STATE_FATAL, PLAYER_INPUT_STOPPED, PLAYER_SESSION_STATE_NONE, PLAYER_HandleStopped, "state[FATAL]", "Input[STOPPED]"},


};




/******************************************************************************\
  \Functions bodies
\******************************************************************************/
STATUS PLAYER_HandleFSMInput (
					_in_ PLAYER_SESSION_INSTANCE	 *session,
					_in_ PLAYER_INPUT				player_input )
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleFSMInput")

	LONG index;
	STATUS  player_status = PLAYER_STATUS_OK;


	if(player_input!=PLAYER_INPUT_LAST)
	{
		index = (((LONG)session->state)*PLAYER_INPUT_LAST) + (LONG)player_input;
		if(index<(PLAYER_SESSION_STATE_LAST*PLAYER_INPUT_LAST))
		{
			session->state = uplayer_states[index].new_state;

			if(uplayer_states[index].action !=NULL)
			{
				player_status = uplayer_states[index].action(session);
			}
		}

	}
	return player_status;

}

/*============================================================================*/

static void PLAYER_NotifyStateTransition(PLAYER_SESSION_INSTANCE *session_param,LONG param1)
{
    switch(param1)
    {
        case PLAYER_ERROR_REASON_DRM_PROVISIONING_FETCH_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_FETCH_ERROR:
        case PLAYER_ERROR_REASON_DRM_PROVISIONING_UPDATE_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_UPDATE_ERROR:
        case PLAYER_ERROR_REASON_DRM_DECRYPTION_ERROR:
        case PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND:
	case PLAYER_ERROR_REASON_DRM_SERVICE_CERT_ERROR:
        case PLAYER_ERROR_REASON_CONNECTION_ERROR:
        case PLAYER_ERROR_REASON_DISK_ERROR:
        case PLAYER_ERROR_REASON_INTERNAL_API_FAILURE:
                /* The error reason needs to be propogated to Application to display the appropriate info */
                session_param->error_reason = &param1;
                PLAYER_HandleStateTransition (session_param, PLAYER_SESSION_STATE_FATAL);
        break;

        default:
                session_param->error_reason = NULL;
                PLAYER_HandleStateTransition (session_param, param1);
        break;
    }
}

/*============================================================================*/
STATUS PLAYER_Notify (
                _in_ PLAYER_SESSION_HANDLE pHandle,
                _in_ LONG	 unique_id,
                _in_ PLAYER_EVENT_ENUM	player_event,
                _in_ LONG param1,
                _in_ LONG param2 )
{
    XDEBUG_DEFINE_FUNC("PLAYER_Notify")

    PLAYER_SESSION_INSTANCE *session_param=NULL;
    PLAYER_Lock();

    XDEBUG_LOW_REPORT_5 (
        0u,
        "pHandle:%d unique_id:%d player_event:%d param1:%d param2:%d",
        pHandle,
        unique_id,
        player_event,
        param1,
        param2 );

    switch (player_event)
    {
        case PLAYER_EVENT_STATE_CHANGED:
        {
            PLAYER_GetSession(
                    (PLAYER_SESSION_HANDLE) unique_id,
                    &session_param );
            if ( session_param != NULL )
            {
                session_param->param1 = unique_id;
                session_param->param2 = param2;

                PLAYER_NotifyStateTransition(session_param,param1);
            }
        }
        break;

        case PLAYER_EVENT_NOTIFY_PROGRESS:
        {
            PLAYER_GetSession(
                    (PLAYER_SESSION_HANDLE) unique_id,
                    &session_param );
            if ( session_param != NULL )
            {
                session_param ->param1 = unique_id;
                if(param1 == PLAYER_SPEED)
                {
                    PLAYER_NotifyClients(
                            session_param,
                                PLAYER_NOTIFY_SESSION_SPEED,
                                param2,
                                0);

                }
                else if(param1 == PLAYER_USER_OFFSET)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_OFFSET_REACHED,
                            param2,
                            0);
                }
                else if (param1 == PLAYER_COMPONENT_STATUS_CHANGED)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_COMPONENT_STATE_CHANGED,
                            param2,
                            0);
                }
                else if (param1 == PLAYER_STREAM_STATE_CHANGE)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_STREAM_STATE_CHANGE,
                            param2,
                            0);
                }
                else if (param1 == PLAYER_VIDEO_PROFILE_CHANGED)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_VIDEO_PROFILE_CHANGE,
                            param2,
                            0);
                }
                else if (param1 == PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE,
                            param2,
                            0);
                }
                else if (param1 == PLAYER_AD_STARTED)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_AD_STARTED,
                            param2,
                            0);
                }
                else if (param1 == PLAYER_ABR_ASSET_INFO)
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_ABR_ASSET_INFO,
                            param2,
                            0);
                }
                else if (PLAYER_DEPTH_REACHED == param1)
                {
                    PLAYER_NotifyClients(
                        session_param,
                        PLAYER_NOTIFY_SESSION_BUFFER_DEPTH_EXPIRED,
                        param2,
                        0);
                }
                else if(PLAYER_CONFIGURED == param1)
                {
                    PLAYER_NotifyClients(
                            session_param,
                                PLAYER_NOTIFY_SESSION_CONFIGURED,
                                param2,
                                0);
                }
                else
                {
                    PLAYER_NotifyClients(
                            session_param,
                            PLAYER_NOTIFY_SESSION_POSITION,
                            param1,
                            param2);
                }
            }
        }
        break;
        case PLAYER_EVENT_NOTIFY_WARNING:
        {
            PLAYER_GetSession(
                    (PLAYER_SESSION_HANDLE) unique_id,
                    &session_param );
            if ( session_param != NULL )
            {
                session_param ->param1 = unique_id;
                if((PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND == param1) ||
                   (PLAYER_ERROR_REASON_IP_NETWORK_DOWN == param1))
                {
                    PLAYER_NotifyClients(
                        session_param,
                        PLAYER_NOTIFY_SESSION_WARNING,
                        param1,
                        param2);
                }
                else
                {
                    PLAYER_NotifyClients(
                        session_param,
                        PLAYER_NOTIFY_SESSION_WARNING,
                        param1,
                        0 );
                }
            }

        }
        break;
        default:
        break;
    }
    PLAYER_Release();
    return PLAYER_STATUS_OK;
}

/*============================================================================*/
STATUS PLAYER_HandleStateTransition (PLAYER_SESSION_INSTANCE *session, ULONG param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleStateTransition")

	LONG index;
	PLAYER_INPUT input;

	XDEBUG_LOW_REPORT_2 (0u, "session :%d param:%d", session, param );
	PLAYER_ConvertStatetoInput(session->state,(PLAYER_SESSION_STATE_ENUM) param,&input);

	if(input!=PLAYER_INPUT_LAST)
	{
		index = (((LONG)session->state)*PLAYER_INPUT_LAST) + (LONG)input;
		if(index<(PLAYER_SESSION_STATE_LAST*PLAYER_INPUT_LAST))
		{
			session->state = uplayer_states[index].new_state;

			if(uplayer_states[index].action !=NULL)
			{
				uplayer_states[index].action(session);
			}
		}

	}
	return PLAYER_STATUS_OK;
}

/*============================================================================*/

void PLAYER_ConvertStatetoInput (
					PLAYER_SESSION_STATE_ENUM	current_state,
					PLAYER_SESSION_STATE_ENUM 	new_state,
					PLAYER_INPUT 				*player_input )
{
	XDEBUG_DEFINE_FUNC("PLAYER_ConvertStatetoInput")

	*player_input = PLAYER_INPUT_LAST;

	if(current_state==PLAYER_SESSION_STATE_STARTING)
	{
		if(new_state==PLAYER_SESSION_STATE_RUNNING)
		{
			*player_input=PLAYER_INPUT_STARTED;
		}
		else if (new_state == PLAYER_SESSION_STATE_START_SUSPENDED )
		{
			*player_input = PLAYER_INPUT_START_SUSPENDED;
		}
		else if (new_state == PLAYER_SESSION_STATE_FATAL)
		{
			*player_input = PLAYER_INPUT_START_ERROR;
		}
        else if(new_state == PLAYER_SESSION_STATE_NONE)
        {
            *player_input = PLAYER_INPUT_STOPPED;
        }
        else if(new_state == PLAYER_SESSION_STATE_STOPPING)
        {
            *player_input = PLAYER_INPUT_STOP;
        }
	}
	else if(current_state==PLAYER_SESSION_STATE_START_SUSPENDED)
	{
		if(new_state==PLAYER_SESSION_STATE_STARTING)
		{
			*player_input = PLAYER_INPUT_RESUME_LOP;
		}
	}
	else if(current_state==PLAYER_SESSION_STATE_RUNNING)
	{
		if(new_state==PLAYER_SESSION_STATE_RUN_SUSPENDED)
		{
			*player_input = PLAYER_INPUT_PLAY_SUSPENDED;
		}
		else if (new_state == PLAYER_SESSION_STATE_STOPPING)
		{
			*player_input = PLAYER_INPUT_STOP;
		}
		else if (new_state == PLAYER_SESSION_STATE_FATAL )
		{
			*player_input = PLAYER_INPUT_PLAY_ERROR;
		}
	}
	else if(current_state==PLAYER_SESSION_STATE_RUN_SUSPENDED)
	{
		if(new_state == PLAYER_SESSION_STATE_RUNNING)
		{
			*player_input = PLAYER_INPUT_RESUME_LOP;
		}
		else if (new_state == PLAYER_SESSION_STATE_FATAL )
		{
			*player_input = PLAYER_INPUT_PLAY_ERROR;
		}
	}
	else if(current_state==PLAYER_SESSION_STATE_STOPPING)
	{
		if(new_state==PLAYER_SESSION_STATE_NONE)
		{
			*player_input = PLAYER_INPUT_STOPPED;
		}
	}
	else if(current_state==PLAYER_SESSION_STATE_FATAL)
	{
		if(new_state==PLAYER_SESSION_STATE_NONE)
		{
			*player_input = PLAYER_INPUT_STOPPED;
		}
	}
	else if (current_state == PLAYER_SESSION_STATE_NONE)
	{
		if (new_state == PLAYER_SESSION_STATE_STARTING)
		{
			*player_input = PLAYER_INPUT_START;
		}
	}

	XDEBUG_LOW_REPORT_3 (0u, "Current_State:%d New_State:%d Player_Input:%d", current_state, new_state, *player_input );

}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleStarting (void* param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleStarting")

	STATUS stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	stat = PLAYER_NotifyClients(session, PLAYER_NOTIFY_SESSION_STARTING, 0, 0);

	PLAYER_Release();
	return stat;
}

/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleRunning (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleRunning")

	STATUS stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_STARTED, 0, 0);

	PLAYER_Release();
	return stat;
}
/*============================================================================*/

static STATUS PLAYER_NotifyPlayerError(PLAYER_SESSION_INSTANCE *session_param)
{
    STATUS stat;
    ULONG error_reason;

    if(NULL != session_param->error_reason)
    {
        error_reason = *((ULONG*)session_param->error_reason);

        switch(error_reason)
        {
            case PLAYER_ERROR_REASON_DRM_PROVISIONING_FETCH_ERROR:
            case PLAYER_ERROR_REASON_DRM_LICENSE_FETCH_ERROR:
            case PLAYER_ERROR_REASON_DRM_PROVISIONING_UPDATE_ERROR:
            case PLAYER_ERROR_REASON_DRM_LICENSE_UPDATE_ERROR:
            case PLAYER_ERROR_REASON_DRM_DECRYPTION_ERROR:
            case PLAYER_ERROR_REASON_DRM_SERVICE_CERT_ERROR:
            case PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND:
            case PLAYER_ERROR_REASON_CONNECTION_ERROR:
            case PLAYER_ERROR_REASON_DISK_ERROR:
            case PLAYER_ERROR_REASON_INTERNAL_API_FAILURE:
                stat = PLAYER_NotifyClients(session_param, PLAYER_NOTIFY_SESSION_START_ERROR, session_param->param2, error_reason);
            break;

            default:
            break;
        }
     }
     else
     {
        stat = PLAYER_NotifyClients (session_param, PLAYER_NOTIFY_SESSION_PLAY_ERROR, session_param->param2, 0);
     }

    return stat;
}

/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleErrorInStart (void *param)
{
    XDEBUG_DEFINE_FUNC("PLAYER_HandleErrorInStart")

    STATUS stat;
    PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

    PLAYER_Lock();
    stat = PLAYER_NotifyPlayerError(session);
    PLAYER_Release();
    return stat;
}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleWarningInStart (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleWarningInStart")

	STATUS stat;

	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_START_SUSPENDED, session->param2, 0);

	PLAYER_Release();
	return stat;
}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleResumeFromSuspendedStart (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleResumeFromSuspendedStart")

	STATUS stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_START_RESUMED, 0, 0);

	PLAYER_Release();
	return stat;
}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleErrorInPlay (void *param)
{
    XDEBUG_DEFINE_FUNC("PLAYER_HandleErrorInPlay")

    STATUS stat;
    PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

    PLAYER_Lock();

    XDEBUG_LOW_REPORT_1 ( 0u, "posting SESSION_PLAY_ERROR to session %d", session );

    stat = PLAYER_NotifyPlayerError(session);
    PLAYER_Release();
    return stat;

}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleWarningInPlay (void *param)
{
    XDEBUG_DEFINE_FUNC("PLAYER_HandleWarningInPlay")

    STATUS stat;
    PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

    PLAYER_Lock();

    stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_PLAY_SUSPENDED, session->param2, 0);

    PLAYER_Release();
    return stat;

}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleResmeFromRunningSuspended (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleResmeFromRunningSuspended")

	STATUS stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_PLAY_RESUMED, session->param2, 0);

	PLAYER_Release();
	return stat;
}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleStopFromRunning (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleStopFromRunning")

	STATUS					stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;
	PLAYER_PLUGIN_PARAMS	*init_param;

	PLAYER_Lock();

	/* Trigger stop */
	stat = PLAYER_GetPluginParams(session->pType, &init_param );

	if(stat==PLAYER_STATUS_OK)
	{
		stat = init_param ->fp_player_stop(session->hPlayer, (PLAYER_STOP_MODE)session->param1, session->param2);
	}

	PLAYER_Release();
	return stat;
}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleStopFromStarting (void *param)
{
	return XSTATUS_OK;
}
/*============================================================================*/

PRVFUNC STATUS PLAYER_HandleStopError (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleStopError")
	STATUS stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	XDEBUG_LOW_REPORT_1 ( 0u, "posting SESSION_PLAY_ERROR to session %d", session );

	stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_STOP_ERRROR, session->param2, 0);

	PLAYER_Release();
	return stat;
}
/*============================================================================*/
PRVFUNC STATUS PLAYER_HandleStopped (void *param)
{
	XDEBUG_DEFINE_FUNC("PLAYER_HandleStopped")

	STATUS stat;
	PLAYER_SESSION_INSTANCE *session = (PLAYER_SESSION_INSTANCE *)param;

	PLAYER_Lock();

	stat = PLAYER_NotifyClients (session, PLAYER_NOTIFY_SESSION_STOPPED, session->param2, 0);
	PLAYER_FreeSession(session->session_reference_index);
	PLAYER_Release();
	return stat;

}

