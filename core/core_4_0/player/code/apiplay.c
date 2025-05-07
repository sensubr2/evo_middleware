/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : VOD
*  Task/Module Name    : Player
*  File Name           : apiplay.c
*  Author              : J Harish Prabhu
*  Originated          : Sep 14, 2005
*
*  Description         : Player API implementation.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdifront.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiusrio.h"
#include "hdisys.h"
#include "hdiipstr.h"
#ifdef CDI
#include "hdishim_av.h"
#include "shimip.h"
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coretask.h"
#include "play.h"
#include "plevent.h"
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "v_ip.h"
/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

/* Double the OS sync post timeout for player task, to avoid missing the msg when player is used in multiprocess */
#define PLAYER_TASK_OS_SYNC_POST_TIMEOUT   200 /* OS_SYNC_POST_TIMEOUT */

/*******************************************************************************
 *
 *  Function Name : APICreatePlayer
 *  Description   : Creates a player of given type
 *
 *  Parameters    : Input : PLAYER_TYPE type
 *                    Output : ULONG *handle
 *
 *  Changes       :
 *  Returns       :     OK on success
 *                        ILLEGAL_PARAMETER - handle Parameter is NULL
 *                        IP_NOT_SUPPORTED - IP Player is not supported
 *                        FEATURE_NOT_SUPPORTED - Player of given type not supported
 *                        or max.no.of players of given type
 *                        reached.
 *                      IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                      IP_CONNECTIVITY_LOST - IP not acquired / lost .
 *
 ******************************************************************************/
STATUS APICreatePlayer(PLAYER_TYPE type,
                       ULONG *handle)
{
    STATUS status = ILLEGAL_PARAMETER;

    if (handle != NULL)
    {
        PL_PLAYER_CREATE_PLAYER payload;
        PL_PLAYER_CREATE_PLAYER_RESPONSE ret_pl;
        ULONG ret_ev;

        payload.player_type = type;

        /* Send event to Player task asking it to create a player */
        if ((status = OSQEasyPostSyncTimeout(&payload,
                                 sizeof(payload),
                                 PLAYER_EV_QUEUE,
                                 OSGetTaskID(),
                                 PLAYER_TASK,
                                 PLAYER_EV_CREATE_PLAYER,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl), PLAYER_TASK_OS_SYNC_POST_TIMEOUT)) != OS_NO_ERR)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "APICreatePlayer",
                        " ERROR - Status of sync post - %d",
                        status));
            /* OS ERROR should not be exposed to client */
            status = NOT_OK;
        }
        else if ((status = ret_pl.status) == OK)
        {
            *handle = ret_pl.player_handle;
        }
    }

    if ((OK == status) && (NULL != handle))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APICreatePlayer",
                    "SUCESS - Status = %d,  *handle = %d",
                    status,
                    *handle));
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APICreatePlayer",
                    "ERROR - Status = %d", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIDestroyPlayer
 *  Description   : Destroys a player
 *
 *  Parameters    : Input : ULONG handle
 *
 *  Changes       :
 *  Returns       : OK on success
 *                    ILLEGAL_PARAMETER -Invalid parameter was passed.
 *                    SESSION_OPEN_ERROR - One or more sessions are open
 *
 ******************************************************************************/
STATUS APIDestroyPlayer(ULONG handle)
{
    STATUS status = NOT_OK;
    PL_PLAYER_DESTROY_PLAYER payload;
    PL_PLAYER_DESTROY_PLAYER_RESPONSE ret_pl;
    ULONG ret_ev;

    payload.player_handle = handle;

    /* Send event to Player task asking it to destroy player */
    if ((status = OSQEasyPostSyncTimeout(&payload,
                             sizeof(payload),
                             PLAYER_EV_QUEUE,
                             OSGetTaskID(),
                             PLAYER_TASK,
                             PLAYER_EV_DESTROY_PLAYER,
                             &ret_ev,
                             (void *)&ret_pl,
                             sizeof(ret_pl), PLAYER_TASK_OS_SYNC_POST_TIMEOUT)) != OS_NO_ERR)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APIDestroyPlayer",
                    " ERROR - Status of sync post - %d",
                    status));
        /* OS ERROR should not be exposed to client */
        status = NOT_OK;
    }
    else
    {
        status = ret_pl.status;
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIDestroyPlayer","Handle = %d Status = %d", handle, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICreatePlayerSession
 *
 *  Description   : Creates a player session of a given type and returns a handle
 *                  This is an asynchronous function.
 *                  The event EV_PLAYER_SESSION_CREATE_SUCCESS is returned on success.
 *                  The event EV_PLAYER_SESSION_CREATE_FAILURE is returned on failure.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  const SESSION_CREATE_INFO *session_create_info
 *                  Output : ULONG *session_handle
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *                  IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                  IP_CONNECTIVITY_LOST - IP not acquired / lost .
 *
 ******************************************************************************/
STATUS APICreatePlayerSession(ULONG player_handle,
                              const SESSION_CREATE_INFO *session_create_info,
                              ULONG *session_handle)
{
    STATUS status = OK;
    PL_PLAYER_SESSION_CREATE payload;
    PL_PLAYER_GET_SESSION_HANDLE pload;
    PL_PLAYER_GET_SESSION_HANDLE_RESPONSE ret_pl;
    ULONG ret_ev;

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {
    /* Check if parameters are non-NULL */
        if (session_create_info != NULL && session_handle!= NULL)
        {
            /* Obtain a session handle by posting a synchronous event */
            pload.player_handle = player_handle;


            status = OSQEasyPostSync(&pload,
                                     sizeof(pload),
                                     PLAYER_EV_QUEUE,
                                     OSGetTaskID(),
                                     PLAYER_TASK,
                                     PLAYER_EV_GET_SESSION_HANDLE,
                                     &ret_ev,
                                     (void *)&ret_pl,
                                     sizeof(ret_pl));

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICreatePlayerSession","Status of sync post - %d, session handle = %d ", status, ret_pl.session_handle));

            if (status == OS_NO_ERR)
            {
                if ((status = ret_pl.status) == OK)
                {
                    /* Get the session handle from the response payload */
                    *session_handle = ret_pl.session_handle;
                }
            }

            /* If we succeeded in obtaining session handle,
               post session creation request */
            if (OK == status)
            {
                payload.player_handle = player_handle;
                payload.session_handle = *session_handle;
                memcpy(&(payload.info), session_create_info, sizeof(SESSION_CREATE_INFO));

                status = OSQEasyPost(&payload, sizeof(payload), PLAYER_EV_QUEUE, OSGetTaskID(), PLAYER_TASK, PLAYER_EV_SESSION_CREATE);
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICreatePlayerSession","Status = %d ", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIStartPlayerSession
 *
 ******************************************************************************/
/*!
 *  \brief          This API is used to set up and start player session.
 *                  The event EV_PLAYER_SESSION_CREATE_SUCCESS is returned on success.
 *                  The event EV_PLAYER_SESSION_CREATE_FAILURE is returned on failure.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                    session handle
 *
 *  \return              STATUS
 *                          OK                        Play successful.
 *                          ILLEGAL_PARAMETER         An invalid parameter was passed.
 *                          IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                          IP_CONNECTIVITY_LOST - IP not acquired / lost .
 ******************************************************************************/

STATUS APIStartPlayerSession(ULONG player_handle,
                              ULONG session_handle)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_CREATE_AND_START payload;

    payload.player_handle = player_handle;
    payload.session_handle = session_handle;

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {
        if (OSQEasyPost(&payload,
                        sizeof(payload),
                        PLAYER_EV_QUEUE,
                        OSGetTaskID(),
                        PLAYER_TASK,
                        PLAYER_EV_SESSION_CREATE_AND_START) == OS_NO_ERR)
        {
            status = OK;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"APIStartPlayerSession","IP Status error = %d ", status));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIStartPlayerSession","Status = %d ", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICreatePlayerSessionEx
 *
 ******************************************************************************/
/*!
 *  \brief          Returns a session handle from Player.The session handle
 *                  obtained is used in conjunction with APISetPlayerSessionParameter()
 *                  to set the session parameters and also used in APIStartSession()
 *                  to start a session.This is  synchronous function.
 *
 *  \param[in]      player_handle                      Player handle
 *  \param[out]     *session_handle                     session handle
 *
 *  \return         STATUS
 *                        OK                      Valid Session handle returned.
 *                        ILLEGAL_PARAMETER       An invalid parameter was passed.
 *                        NOT_OK                  Error during session handle creation
 ******************************************************************************/

 STATUS APICreatePlayerSessionEx(ULONG player_handle,
                                  ULONG *session_handle)
{
    STATUS status = ILLEGAL_PARAMETER;
    PL_PLAYER_GET_SESSION_HANDLE pload;
    PL_PLAYER_GET_SESSION_HANDLE_RESPONSE ret_pl;
    ULONG ret_ev;



  /* Check if parameters are non-NULL */
    if (session_handle!= NULL)
    {
        /* Obtain a session handle by posting a synchronous event */
        pload.player_handle = player_handle;


        if ((status = OSQEasyPostSyncTimeout(&pload,
                                 sizeof(pload),
                                 PLAYER_EV_QUEUE,
                                 OSGetTaskID(),
                                 PLAYER_TASK,
                                 PLAYER_EV_GET_SESSION_HANDLE,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl),PLAYER_TASK_OS_SYNC_POST_TIMEOUT)) != OS_NO_ERR)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "APICreatePlayerSessionEx",
                        " ERROR - Status of sync post - %d",
                        status));
            /* OS ERROR should not be exposed to client */
            status = NOT_OK;
        }
        else if ((status = ret_pl.status) == OK)
        {
            /* Get the session handle from the response payload */
            *session_handle = ret_pl.session_handle;
        }
    }

    if ((OK == status) && (NULL != session_handle))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APICreatePlayerSessionEx",
                    "SUCESS - Status = %d,  *session_handle = %d",
                    status,
                    *session_handle));
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APICreatePlayerSessionEx",
                    "ERROR - Status = %d", status));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APISetPlayerSessionParameter
 *
 ******************************************************************************/
/*!
 *  \brief            This is a generic function used to set a session parameter
 *                    or a player parameter before a session is started.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                     session handle
 *  \param[in]         parameter_type                     Type of parameter.
 *  \param[in]         *parameter                         The actual parameter value.
 *
 *  \return              STATUS
 *                          OK                      Play successful.
 *                          ILLEGAL_PARAMETER       An invalid parameter was passed.
 *
 ******************************************************************************/
 STATUS APISetPlayerSessionParameter(ULONG player_handle,
                                     ULONG session_handle,
                                     PLAYER_PARAMETER_TYPE parameter_type,
                                     PLAYER_PARAMETER *parameter)
{
    STATUS status = ILLEGAL_PARAMETER;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetPlayerSessionParameter","parameter_type =%d",parameter_type));

    if (parameter != NULL)
    {
        PL_PLAYER_SET_SESSION_PARAMETER payload = {0};
        PL_PLAYER_SET_SESSION_PARAMETER_RESPONSE ret_pl = {0};
        ULONG ret_ev;

        payload.player_handle = player_handle;
        payload.session_handle = session_handle;
        payload.parameter = parameter;
        payload.param_type = parameter_type;
       /* 
       * Problem : In this function we post an event with payload (payload is carrying the pointer 
       * which will be accessed by player task)and waiting with timeout for the response, in case
       * within the timeout if player task is not able to respond then OSQEasyPostSync times out 
       * becuase of that, this function exits and frees the pointer, after that when player task 
       * process the event and accessing the invalid pointer which results in memory corruption.
       * Solution : Changing the function not to timeout until the response comes playertask by 
       * changing the usage of function from OSQEasyPostSync to OSQEasyPostSyncTimeout(OS_NO_TIMEOUT)
       * Note : OSQEasyPostSync times out after 100 ticks (1 second)
       */
      
       status = OSQEasyPostSyncTimeout(&payload,
                                        sizeof(payload),
                                        PLAYER_EV_QUEUE,
                                        OSGetTaskID(),
                                        PLAYER_TASK,
                                        PLAYER_EV_SET_SESSION_PARAMS,
                                        &ret_ev,
                                        (void *)&ret_pl,
                                        sizeof(ret_pl),
                                        OS_NO_TIMEOUT);
        if (status == OS_NO_ERR)
        {
            status = ret_pl.status;
        }
        else
        {
            status = NOT_OK;
        }

    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetPlayerSessionParameter", "Handle = %d parameter_type = %d Status = %d",
                                                player_handle, parameter_type,status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetPlayerParameter
 *  Description   : Used to query a player property or a session property
 *
 *  Parameters    : Input  : PLAYER_TYPE type
 *                  Output : ULONG *handle
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER - handle Parameter is NULL
 *                  IP_NOT_SUPPORTED - IP Player is not supported
 *                  FEATURE_NOT_SUPPORTED - Player of given type not supported
 *                                          or max. no. of players of given type
 *                                          reached.
 *
 ******************************************************************************/
STATUS APIGetPlayerSessionParameter(ULONG player_handle,
                                    ULONG session_handle,
                                    PLAYER_PARAMETER_TYPE parameter_type,
                                    PLAYER_PARAMETER *parameter)
{
    STATUS status = NOT_OK;

    if (parameter != NULL)
    {
        PL_PLAYER_GET_PARAMETER payload = {0};
        PL_PLAYER_GET_PARAMETER_RESPONSE ret_pl = {0};
        ULONG ret_ev = 0;

        status = OK;

        payload.player_handle = player_handle;
        payload.session_handle = session_handle;
        payload.parameter = parameter;
        payload.param_type = parameter_type;

        switch(parameter_type)
        {
            case PLAYER_PARAM_TYPE_PLAYER_TYPE:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_PLAYER_TYPE;
                break;

            case PLAYER_PARAM_TYPE_VOD_SERVER_URL:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL;
                break;

            /* CQ 775921 */
            case PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL_EX;
                break;

            case PLAYER_PARAM_TYPE_TUNING_INFO:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_TUNING_INFO;
                break;

            case PLAYER_PARAM_TYPE_VOD_EVENT_REF:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF;
                break;

            case PLAYER_PARAM_TYPE_DELIVERY_INFO:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_DELIVERY_INFO;
                break;

            /* CQ 793222 */
            /* To query the TSTV window start and end time in EPOCH secs */
            case PLAYER_PARAM_TYPE_TSTV_WINDOW:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_TSTV_WINDOW;
                break;

            /* To query the Asset flags set by application */
            case PLAYER_PARAM_TYPE_ASSET_FLAGS:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_FLAGS;
                break;

            case PLAYER_PARAM_TYPE_CONTENT_DURATION:
                payload.param_type = PLAYER_PRIV_PARAM_TYPE_CONTENT_DURATION;
                break;

            default:
                  PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPlayerSessionParameter","Invalid Parameter!!"));
                return NOT_OK;
            break;
        }
       /* 
       * Problem : In this function we post an event with payload (payload is carrying the pointer 
       * which will be accessed by player task)and waiting with timeout for the response, in case
       * within the timeout if player task is not able to respond then OSQEasyPostSync times out 
       * becuase of that, this function exits and frees the pointer, after that when player task 
       * process the event and accessing the invalid pointer which results in memory corruption.
       * Solution : Changing the function not to timeout until the response comes playertask by 
       * changing the usage of function from OSQEasyPostSync to OSQEasyPostSyncTimeout(OS_NO_TIMEOUT)
       * Note : OSQEasyPostSync times out after 100 ticks (1 second)
       */

        status = OSQEasyPostSyncTimeout(&payload,
                                         sizeof(payload),
                                         PLAYER_EV_QUEUE,
                                         OSGetTaskID(),
                                         PLAYER_TASK,
                                         PLAYER_EV_GET_PARAMETER,
                                         &ret_ev,
                                         (void *)&ret_pl,
                                         sizeof(ret_pl),
                                         OS_NO_TIMEOUT);
        if (status == OS_NO_ERR)
        {
            status = ret_pl.status;
        }
        else
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPlayerSessionParameter",
                                      "Handle = %d parameter_type = %d Status = %d",
                                                                player_handle,
                                                                parameter_type,
                                                                status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIDestroyPlayerSession
 *
 *  Description   : Destroys a player session of a given type.
 *                  This is an asynchronous function.
 *                  The event EV_PLAYER_SESSION_DESTROY_SUCCESS is returned on success.
 *                  The event EV_PLAYER_SESSION_DESTROY_FAILURE is returned on failure.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  const SESSION_CREATE_INFO *session_create_info
 *                  Output : ULONG *session_handle
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 *
 ******************************************************************************/
STATUS APIDestroyPlayerSession(ULONG player_handle,
                               ULONG session_handle)
{
    STATUS status = OK;
    PL_PLAYER_SESSION_DESTROY payload;

    payload.player_handle = player_handle;
    payload.session_handle = session_handle;

    status = OSQEasyPost(&payload, sizeof(payload), PLAYER_EV_QUEUE, OSGetTaskID(), PLAYER_TASK, PLAYER_EV_SESSION_DESTROY);

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIDestroyPlayerSession", "Event post status = %d ", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIStartPlay
 *
 *  Description   : Starts play from a start_position to a stop_position at a given speed.
 *                  This is an asynchronous function.
 *                  The event EV_PLAYER_PLAY_SUCCESS is returned on success.
 *                  The event EV_PLAYER_PLAY_FAILURE is returned on failure.
 *
 *                  Note : For VOD over IP using BB Client,  stop_position should be set
 *                         as END_POSITION always.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input : const SESSION_CREATE_INFO *session_create_info
 *                  Output : ULONG *session_handle
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *                  IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                  IP_CONNECTIVITY_LOST - IP not acquired / lost .
 *
 ******************************************************************************/
STATUS APIStartPlay(ULONG player_handle,
                    ULONG session_handle,
                    GENERIC_EVENT_REF ev_ref,
                    UBYTE *contentLocation,
                    USHORT contentLocation_len,
                    ULONG start_position,
                    ULONG stop_position,
                    SHORT speed_num,
                    USHORT speed_den,
                    PLAY_PARAMS *play_params)
{
    STATUS status = OK;
    PL_PLAYER_START_PLAY payload;
    UBYTE *content_loc_ptr;

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {
        if (stop_position == END_POSITION && start_position != CURRENT_POSITION)
        {
            memset(&payload, 0, sizeof(payload));
            payload.player_handle = player_handle;
            payload.session_handle = session_handle;
            payload.ev_ref = ev_ref;
            payload.start_pos = start_position;
            payload.stop_pos = stop_position;
            payload.speed_num = speed_num;
            payload.speed_den = speed_den;

            if (play_params != NULL)
            {
                memcpy(&payload.play_params, play_params, sizeof(*play_params));
            }
           /*
           We dont have content url in case of aster VOD, there is no point in
           copying some dummy data or trying to allocate memory with zero size.
           In this case we have contentLocation_len = 0;
           */
            if((contentLocation != NULL) && (contentLocation_len != 0))
            {
                status = CMIMemoryRequest(&(payload.content_url), NO_DISCARD, contentLocation_len);

                if(OK == status)
                {
                    if(CMIMemoryLock(payload.content_url, (void *)&content_loc_ptr) == OK)
                    {
                        memcpy((void *)content_loc_ptr, (void *)contentLocation, contentLocation_len);

                        CMIMemoryUnlock(payload.content_url);

                        payload.content_url_length = contentLocation_len;
                    }
                    else
                    {
                         PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIStartPlay", "CMIMemoryLock Failed!!!! "));
                         CMIMemoryRelease(&(payload.content_url));
                    }
                }
                else
                {
                    status = IP_PLAYER_MEMORY_ERROR;
                }
            }
            else
            {
                payload.content_url = NULL;
                status = OK;
            }


            if(status == OK)
            {
                if((status = OSQEasyPost(&payload, sizeof(payload), PLAYER_EV_QUEUE, OSGetTaskID(), PLAYER_TASK, PLAYER_EV_START_PLAY)) != OK)
                {
                         PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIStartPlay", "OSQEasyPost Failed!!!! with status = %d ",status));
                         CMIMemoryRelease(&(payload.content_url));
                }
            }
        }
        else
        {
            status = FEATURE_NOT_SUPPORTED;
        }
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIStartPlay", "Status = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIStopPlay
 *
 *  Description   : Stops playing given stream.
 *                  This is an asynchronous function.
 *                  The event EV_PLAYER_STOP_SUCCESS is returned on success.
 *                  The event EV_PLAYER_STOP_FAILURE is returned on failure.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 *
 ******************************************************************************/
STATUS APIStopPlay(ULONG player_handle,
                   ULONG session_handle)
{
    STATUS status = OK;
    PL_PLAYER_STOP_PLAY payload;

    payload.player_handle = player_handle;
    payload.session_handle = session_handle;

    status = OSQEasyPost(&payload, sizeof(payload), PLAYER_EV_QUEUE, OSGetTaskID(), PLAYER_TASK, PLAYER_EV_STOP_PLAY);

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIStopPlay","Status = %d", status));

    return status;
}

/*****************************************************************************
 *
 *  Function Name : APIGetPosition
 *
 *  Description   : Gets the position in milliseconds from start of stream for VOD
 *                  If it is a TSTV asset then it will be the current time in EPOCH i.e seconds since Jan 1st 1970
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Output : ULONG *position
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 ******************************************************************************/
STATUS APIGetPosition(ULONG player_handle,
                      ULONG session_handle,
                      ULONG *position)
{
    STATUS status = NOT_OK;

    /* CQ 793222 */

    if (position != NULL)
    {
        PL_PLAYER_GET_POSITION get_position_payload;
        PL_PLAYER_GET_POSITION_RESPONSE get_position_response_payload;
        ULONG ret_ev = 0;

        get_position_payload.player_handle = player_handle;
        get_position_payload.session_handle = session_handle;

        memset((void *)&get_position_response_payload,
               0, sizeof(get_position_response_payload));

        /* Timeout has been made 0 - */
        status = OSQEasyPostSyncTimeout(&get_position_payload,
                                        sizeof(get_position_payload),
                                        PLAYER_EV_QUEUE,
                                        OSGetTaskID(),
                                        PLAYER_TASK,
                                        PLAYER_EV_GET_POSITION,
                                        &ret_ev,
                                        (void *)&get_position_response_payload,
                                        sizeof(get_position_response_payload),
                                        0);

        if(OK == status)
        {
             *position = get_position_response_payload.position;
              status = get_position_response_payload.status;

              PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetPosition", "SUCCESS!!! Status = %d Position = %d",
                                                                             status, *position));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetPosition", "ERROR!!! Status = %d ", status));
            status = NOT_OK;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPosition","ERROR!! Null parameter"));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APISetPosition
 *
 *  Description   : Performs a seek to a given position in the stream
 *                  This is an asynchronous function.
 *                  The event EV_PLAYER_SET_POSITION_SUCCESS is returned on success.
 *                  The event EV_PLAYER_SET_POSITION_FAILURE is returned on failure.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Input : ULONG offset
 *                  Input : UBYTE whence
 *
 *                  Note : For VOD over IP using BB SDK, whence field should always be SEEK_SET.
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *                  IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                  IP_CONNECTIVITY_LOST - IP not acquired / lost
 *
 ******************************************************************************/
STATUS APISetPosition(ULONG player_handle,
                      ULONG session_handle,
                      ULONG offset,
                      UBYTE whence)
{
    STATUS status = OK;
    PL_PLAYER_SET_POSITION payload;

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {
        /* Only absolute position jumps currently supported */
        if (whence == PLAYER_SEEK_SET)
        {
            payload.player_handle = player_handle;
            payload.session_handle = session_handle;
            payload.offset = offset;
            payload.whence = whence;

            status = OSQEasyPost(&payload,
                                  sizeof(payload),
                                  PLAYER_EV_QUEUE,
                                  OSGetTaskID(),
                                  PLAYER_TASK,
                                  PLAYER_EV_SET_POSITION);
        }
        else
        {
            status = FEATURE_NOT_SUPPORTED;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"APISetPosition","IP connectivity error Status = %d",status));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetPosition","Position = %d Status = %d", offset, status));

    return status;
}

/*****************************************************************************
 *
 *  Function Name : APIGetSpeed
 *
 *  Description   : Gets the current speed of the stream.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Output : SHORT *speed_num
 *                  Output : USHORT *speed_den
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 ******************************************************************************/
STATUS APIGetSpeed(ULONG player_handle,
                   ULONG session_handle,
                   SHORT *speed_num,
                   USHORT *speed_den)
{
    STATUS status = NOT_OK;

    if ((speed_num != NULL) && (speed_den != NULL))
    {
        PL_PLAYER_GET_SPEED get_speed_payload;
        PL_PLAYER_GET_SPEED_RESPONSE get_speed_response_payload;
        ULONG ret_ev;

        get_speed_payload.player_handle = player_handle;
        get_speed_payload.session_handle = session_handle;

        status = OSQEasyPostSync(&get_speed_payload,
                                 sizeof(get_speed_payload),
                                 PLAYER_EV_QUEUE,
                                 OSGetTaskID(),
                                 PLAYER_TASK,
                                 PLAYER_EV_GET_SPEED,
                                 &ret_ev,
                                 (void *)&get_speed_response_payload,
                                 sizeof(get_speed_response_payload));

        if(OK == status)
        {
            *speed_num = get_speed_response_payload.speed_num;
            *speed_den = get_speed_response_payload.speed_den;
            status = get_speed_response_payload.status;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetSpeed", "status = %d SpeedNum = %d SpeedDen = %d",
                                                                                 status, *speed_num, *speed_den));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetSpeed", "Status of OSQEasyPostSync - %d", status));
            status = NOT_OK;
        }

    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetSpeed","ERROR!! Null parameter"));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APISetSpeed
 *
 *  Description   : Changes the speed of the stream
 *                  i.e. performs pause, resume, fast-forward,rewind
 *                  This is an asynchronous function.
 *                  The event EV_PLAYER_SET_SPEED_SUCCESS is returned on success.
 *                  The event EV_PLAYER_SET_SPEED_FAILURE is returned on failure.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Input : SHORT speed_numerator
 *                  Input : USHORT speed_denominator
 *                  Input : ULONG position
 *
 *                  Note : For VOD over IP using BB SDK, position field should always be
 *                         CURRENT_POSITION.
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *                  IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                  IP_CONNECTIVITY_LOST - IP not acquired / lost
 *
 ******************************************************************************/
STATUS APISetSpeed(ULONG player_handle,
                   ULONG session_handle,
                   SHORT speed_numerator,
                   USHORT speed_denominator,
                   ULONG position)
{
    STATUS status = OK;
    PL_PLAYER_SET_SPEED payload;

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {
         if (speed_denominator == 1)
         {
             payload.player_handle = player_handle;
             payload.session_handle = session_handle;
             payload.speed_numerator = speed_numerator;
             payload.speed_denominator = speed_denominator;
             payload.position = position;
             status = OSQEasyPost(&payload,
                                  sizeof(payload),
                                  PLAYER_EV_QUEUE,
                                  OSGetTaskID(),
                                  PLAYER_TASK,
                                  PLAYER_EV_SET_SPEED);
         }
         else
         {
             status = FEATURE_NOT_SUPPORTED;
         }
     }
     else
     {
         PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"APISetSpeed","IP connectivity error Status = %d",status));
     }

     PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetSpeed","SpeedNum = %d SpeedDen = %d Status = %d", speed_numerator, speed_denominator, status));

     return status;
}

/*****************************************************************************
 *
 *  Function Name : APIGetPlayerError
 *
 *  Description   : Gets the latest session error related to a given player session.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Output : USHORT *player_error
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 ******************************************************************************/
STATUS APIGetPlayerError(ULONG player_handle,
                         ULONG session_handle,
                         USHORT *player_error)
{
    STATUS status = OK;

    if (player_error != NULL)
    {
        PL_PLAYER_GET_ERROR get_error_payload;
        PL_PLAYER_GET_ERROR_RESPONSE get_error_response_payload;
        ULONG ret_ev;

        get_error_payload.player_handle = player_handle;
        get_error_payload.session_handle = session_handle;

        status = OSQEasyPostSync(&get_error_payload,
                                 sizeof(get_error_payload),
                                 PLAYER_EV_QUEUE,
                                 OSGetTaskID(),
                                 PLAYER_TASK,
                                 PLAYER_EV_GET_ERROR,
                                 &ret_ev,
                                 (void *)&get_error_response_payload,
                                 sizeof(get_error_response_payload));

        if(OK == status)
        {
            *player_error = get_error_response_payload.player_error;

        }
        else
        {
            status = NOT_OK;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPlayerError","Status = %d Error = %d", status, *player_error));
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPlayerError","ERROR!! Null parameter"));
    }

    return status;
}

/*****************************************************************************
 *
 *  Function Name : APIGetPlayerStreamStatus
 *
 *  Description   : Gets the current stream status of a session.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Output : USHORT *stream_status
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 ******************************************************************************/
STATUS APIGetPlayerStreamStatus(ULONG player_handle,
                                ULONG session_handle,
                                PLAYER_STREAM_STATUS *stream_status)
{
    STATUS status = OK;

    if(stream_status != NULL)
    {
        PL_PLAYER_GET_STREAM_STATUS get_stream_status_payload;
        PL_PLAYER_GET_STREAM_STATUS_RESPONSE get_stream_status_response_payload;
        ULONG ret_ev;

        get_stream_status_payload.player_handle = player_handle;
        get_stream_status_payload.session_handle = session_handle;

        status = OSQEasyPostSync(&get_stream_status_payload,
                                 sizeof(get_stream_status_payload),
                                 PLAYER_EV_QUEUE,
                                 OSGetTaskID(),
                                 PLAYER_TASK,
                                 PLAYER_EV_GET_STREAM_STATUS,
                                 &ret_ev,
                                 (void *)&get_stream_status_response_payload,
                                 sizeof(get_stream_status_response_payload));

        if(OK == status)
        {
            *stream_status = get_stream_status_response_payload.stream_status;
            status = get_stream_status_response_payload.status;
        }
        else
        {
            status = NOT_OK;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetPlayerStreamStatus", "Status = %d StreamStatus = %d",
                                                                                    status, *stream_status));
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPlayerStreamStatus","NULL parameter passed"));
    }

    return status;
}

/*****************************************************************************
  *
  *  Function Name : APIGetXconn
  *
  *  Description   : Gets the xconnection from session handle and player handle
  *
  *  Parameters    : Input : ULONG player_handle
  *                  Input :  ULONG session_handle
  *                  Output : ULONG *xconn
  *
  *  Changes       :
  *  Returns       : OK on success
  *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
  *
  ******************************************************************************/
 STATUS APIGetXconn(ULONG player_handle,
                       ULONG session_handle,
                       ULONG *xconn)
 {
     STATUS status = NOT_OK;

     /* CQ 793222 */

     if (xconn != NULL)
     {
         PL_PLAYER_GET_XCONN get_xconn_payload;
         PL_PLAYER_GET_XCONN_RESPONSE get_xconn_response_payload;
         ULONG ret_ev = 0;

         get_xconn_payload.player_handle = player_handle;
         get_xconn_payload.session_handle = session_handle;

         memset((void *)&get_xconn_response_payload,
                0, sizeof(get_xconn_response_payload));

         /* Timeout has been made 0 - */
         status = OSQEasyPostSyncTimeout(&get_xconn_payload,
                                         sizeof(get_xconn_payload),
                                         PLAYER_EV_QUEUE,
                                         OSGetTaskID(),
                                         PLAYER_TASK,
                                         PLAYER_EV_GET_XCONN,
                                         &ret_ev,
                                         (void *)&get_xconn_response_payload,
                                         sizeof(get_xconn_response_payload),
                                         0);

         if(OK == status)
         {
              *xconn = get_xconn_response_payload.xconn;
               status = get_xconn_response_payload.status;

               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetXconn", "SUCCESS!!! Status = %d xconn = %d",
                                                                              status, *xconn));
         }
         else
         {
             PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetXconn", "ERROR!!! Status = %d ", status));
             status = NOT_OK;
         }
     }
     else
     {
         status = ILLEGAL_PARAMETER;

         PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetXconn","ERROR!! Null parameter"));
     }

     return status;
 }

 /******************************************************************************/
/*!
 *  brief          This function is used to register a callback
 *                  function to get notified on generic events from the player.
 *  param[in]      player_handle               Player handle
 *  param[in]      plClientEventCb             client callback function for
 *                                                event notification
 *  return         STATUS
 *                    OK                         registration successful.
 *                    FEATURE_NOT_SUPPORTED 	 Feature is not supported.
 *                    ILLEGAL_PARAMETER          An invalid parameter was passed.
 *                    apiplay_general_error_codes
 *
 ******************************************************************************/

STATUS APIRegisterClient (ULONG player_handle,
						  PL_CLIENT_CALLBACK_FUNC pl_client_eventCb)
{
     STATUS status = OK;
     PL_PLAYER_REGISTER_CLIENT payload;
     status = PlayerGetInterfaceStatus();
     if(OK == status)
     {
         if (pl_client_eventCb != NULL)
         {
             payload.player_handle = player_handle;
             payload.register_client = pl_client_eventCb;
             status = OSQEasyPost(&payload,
                                  sizeof(payload),
                                  PLAYER_EV_QUEUE,
                                  OSGetTaskID(),
                                  PLAYER_TASK,
                                  PLAYER_EV_REGISTER_EVENT_CALLBACK);
         }
         else
         {
             status = ILLEGAL_PARAMETER;
         }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"APIRegisterClient","ClientRegistration error Status = %d",status));
    }
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIRegisterClient","Status = %d", status));
     return status;

}

 /******************************************************************************/
/*!
 *  brief               This function is used to unregister a event callback
 *                       function which is has been registerd for generic events
 *                       with the player.
 *  param[in]           player_handle               Player handle
 *  return              STATUS
 *                        OK                         Play successful.
 *                        FEATURE_NOT_SUPPORTED      Feature is not supported.
 *                        ILLEGAL_PARAMETER          An invalid parameter was passed.
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost
 *                        apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIUnRegisterClient (ULONG player_handle)
 {
     STATUS status = OK;
     PL_PLAYER_UNREGISTER_CLIENT payload;
     status = PlayerGetInterfaceStatus();
     if(OK == status)
     {
         payload.player_handle = player_handle;
         status = OSQEasyPost(&payload,
                              sizeof(payload),
                              PLAYER_EV_QUEUE,
                              OSGetTaskID(),
                              PLAYER_TASK,
                              PLAYER_EV_UNREGISTER_EVENT_CALLBACK);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"APIUnRegisterClient","ClientRegistration error Status = %d",status));
    }
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIUnRegisterClient","Status = %d", status));
    return status;
 }

 /******************************************************************************/
/*!
 *  brief               This function is used to play the pcm data through PCM player
 *  param[in]           pcm_play_data               PCM data
 *  return              STATUS
 *                        OK                         Play successful.
 *                        FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 ******************************************************************************/
STATUS APIStartPCMPlay(PCM_DATA pcm_data)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_PCM_PLAYER_SUPPORT
    PCM_Data pcmData;

    pcmData.channels = pcm_data.channels;
    pcmData.length = pcm_data.length;
    pcmData.pcmBuffer = pcm_data.pcm_buffer;
    pcmData.sampleRate = pcm_data.sample_rate;
    pcmData.sampleSize = pcm_data.sample_size;

    status = HDISHIM_PcmPlayerStartStop(TRUE,&pcmData);
#endif
    return status;
}

 /******************************************************************************/
/*!
 *  brief               This function is used to stop the pcm data being played
 *  param[in]           None
 *  return              STATUS
 *                        OK                         Play successful.
 *                        FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 ******************************************************************************/
STATUS APIStopPCMPlay(void)
 {
    STATUS status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_PCM_PLAYER_SUPPORT
    status = HDISHIM_PcmPlayerStartStop(FALSE,NULL);
#endif

    return status;
 }

/*****************************************************************************
 *
 *  Function Name : APIGetPlayerStreamStatus
 *
 *  Description   : Gets the current stream status of a session.
 *
 *  Parameters    : Input : ULONG player_handle
 *                  Input :  ULONG session_handle
 *                  Output : USHORT *stream_status
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  ILLEGAL_PARAMETER -Invalid parameter was passed.
 *
 ******************************************************************************/
STATUS APIGetPlayStatusInfo (ULONG player_handle,
                                     ULONG session_handle,
                                     PLAY_STATUS_INFO *play_info)
{
    STATUS status = OK;

    if(play_info != NULL)
    {
        PL_PLAYER_GET_PLAY_STATUS_INFO get_play_status_info_payload = {0};
        PL_PLAYER_GET_PLAY_STATUS_INFO_RESPONSE get_play_status_info_response_payload = {0};
        ULONG ret_ev;

        get_play_status_info_payload.player_handle = player_handle;
        get_play_status_info_payload.session_handle = session_handle;

        status = OSQEasyPostSync(&get_play_status_info_payload,
                                 sizeof(get_play_status_info_payload),
                                 PLAYER_EV_QUEUE,
                                 OSGetTaskID(),
                                 PLAYER_TASK,
                                 PLAYER_EV_GET_PLAY_STATUS_INFO,
                                 &ret_ev,
                                 (void *)&get_play_status_info_response_payload,
                                 sizeof(get_play_status_info_response_payload));
        if(OK == status)
        {
#ifdef SAFEC_LIB_SUPPORT
            memzero_s(play_info, sizeof(PLAY_STATUS_INFO));
            memcpy_s(play_info,sizeof(PLAY_STATUS_INFO),&(get_play_status_info_response_payload.play_status_metadata),sizeof(PLAY_STATUS_INFO));
#else
            memset(play_info, 0, sizeof(PLAY_STATUS_INFO));
            memcpy(play_info,&(get_play_status_info_response_payload.play_status_metadata),sizeof(PLAY_STATUS_INFO));
#endif
            status = get_play_status_info_response_payload.status;
        }
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetPlayStatusInfo", "Status = %d",status));
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetPlayStatusInfo","NULL parameter passed"));
    }

    return status;
}

