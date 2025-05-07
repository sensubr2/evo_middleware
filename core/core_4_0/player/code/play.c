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
*  Project Name        :  VOD
*  Task/Module Name    :  PLAYER
*  File Name           :  play.c
*  Author              :  Felix J
*  Originated          :  August 14, 2007
*
*  Description         :  This is the generic part of the player,
*                         which acts independent of the player type.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "stdio.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apisvm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "xt_t048.h"
#include "play.h"
#include "plevent.h"
#include "ca_core.h"
#include "coredbg.h"
#include "svmevent.h"
#include "diagerror.h"
#include "cmi_cmm.h"
#include "rtc.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "subevent.h"
#include "netutils.h"

#ifdef ENABLE_HTTP_PLAYER
#include "shimip.h"

#ifdef ENABLE_MPEG_DASH
#include "avcu_api.h"
#ifdef ENABLE_DRM_SUPPORT
#include "avcu_cdm_api.h"
#endif /*ENABLE_DRM_SUPPORT*/
#endif /*ENABLE_MPEG_DASH*/

#include "httpplyr.h"
#endif

/* Intramodule includes */
#include "v_cable.h"
#if defined(IP_VOD_PLAYER_USED) || defined(IP_VOD_MS_PLAYER_USED)
#include "v_ip.h"
#endif
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
#include "player_ofsinterface.h"
#include "player_selectVODservers.h"
#endif
#include "coresock.h"

/* Player event queue */
OS_EVENT *PLAYER_EV_QUEUE;

/* Internal data structures */
/* Player list */
static PLAYER_LIST f_player_list[MAX_PLAYERS];

/* Number of Players */
static SHORT f_num_player = 0;

/* Handle count */
static LONG f_last_handle = -1;
static NU_IP_STATUS f_player_ip_status  = NU_IP_STATUS_UNKNOWN;
static BOOLEAN f_player_IpCheck = TRUE;

STATUS PlayerPostGenericMessageToPlayerTask(PLAYER_CLASS *player_object,
                                            PLAYER_SESSION_CLASS *session_object,
                                            ULONG event, STATUS ret_status);
STATUS RemoveSessionDetailsFromList(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object);
STATUS GetPlayerObjectFromType(PLAYER_TYPE type, PLAYER_CLASS **object);

static void InitPlayer(void);
static STATUS AddPlayerToList(ULONG handle, PLAYER_CLASS *object);
static STATUS AddSessionDetailsToList(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      ULONG xconnection);
static STATUS GetPlayerObjectFromList(ULONG player_handle, PLAYER_CLASS **object);
static STATUS RemovePlayerFromList(ULONG player_handle);
static void PlayerSetCheckIpStatusFlag(BOOLEAN flag);

static STATUS VerifySessionHandle(ULONG player_handle, ULONG session_handle);
static STATUS GetSessionHandle(PLAYER_CLASS *player_object, ULONG *session_handle);
static STATUS PlayerFindSessionByXConnection(ULONG xconnection,
                                             PLAYER_CLASS **player_object,
                                             PLAYER_SESSION_CLASS **session_object);

static STATUS PlayerFindSessionByStreamOperation(PLAYER_STREAM_OPERATION stream_op,
                                                 PLAYER_CLASS **player_object,
                                                 PLAYER_SESSION_CLASS **session_object);
static STATUS DestroyPlayer(ULONG player_handle);
static STATUS PlayerIpStatusNotifyCB(NU_INTERFACE_TYPE interface_type,
                                     NU_IP_STATUS ip_status);





/* external functions */
/* CQ899404 */
extern STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address);





/*******************************************************************************
 *  Function Name : InitPlayer
 *  Description   : Initialises the player module & internal data structures..
 *
 *  Parameters    : Input : void
 *
 *  Changes       :
 *  Returns       : OK - success
 *                  ILLEGAL_PARAMETER - NULL pointer passed.
 *                  NOT_OK - Session not found.
 ******************************************************************************/
static void InitPlayer(void)
{
    SHORT i = 0, j = 0;

    /*Initialize player list*/
    for(i = 0;i < MAX_PLAYERS;i++)
    {
        f_player_list[i].player_handle = (ULONG)ILLEGAL_HANDLE;
        for(j = 0; j < MAX_PLAYER_SESSIONS; j++)
        {
            f_player_list[i].session_list[j].session_object = NULL;
        }
    }
}

static STATUS AddPlayerToList(ULONG handle, PLAYER_CLASS *object)
{
    STATUS status = OK;
    SHORT i = 0, empty_slot = -1;

    if (f_num_player < MAX_PLAYERS)
    {
        for (i = 0;i < MAX_PLAYERS;i++)
        {
            /* Check for duplicate handles */
            if (f_player_list[i].player_handle == handle)
            {
                status = ILLEGAL_PARAMETER;
                break;
            }
            else if ((empty_slot == -1) && (f_player_list[i].player_handle == (ULONG)ILLEGAL_HANDLE))
            {
                empty_slot = i; /* Record first empty slot */
            }
        }

        /* If there is no duplicate and an empty slot is found, populate list */
        if ( status == OK  && empty_slot != -1)
        {
            f_player_list[empty_slot].player_handle = handle;
            f_player_list[empty_slot].player_object = object;
            f_num_player++;
        }
    }
    else
    {
        status = FEATURE_NOT_SUPPORTED;
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddPlayerToList", "Empty player list slot - %d status = %d NumActivePlayers = %d",
                                                                       empty_slot, status,
                                                                       f_num_player));

    return status;
}

static STATUS AddSessionDetailsToList(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      ULONG xconnection)
{
    STATUS status = NOT_OK;
    UBYTE i = 0, j;

    for(; i < MAX_PLAYERS; i++)
    {
        if((f_player_list[i].player_handle != ((ULONG)ILLEGAL_HANDLE)) &&
           (f_player_list[i].player_object == player_object))
        {
            for(j = 0; j < MAX_PLAYER_SESSIONS; j++)
            {
                if(NULL == f_player_list[i].session_list[j].session_object)
                {
                    f_player_list[i].session_list[j].session_object = session_object;
                    status = OK;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSessionDetailsToList", "Added session - 0x%X",
                                                                                               session_object));
                    break;
                }
            }
            break;
        }
    }

    return status;
}


static STATUS GetPlayerObjectFromList(ULONG player_handle, PLAYER_CLASS **object)
{
    STATUS status = NOT_OK;
    SHORT i = 0;

    if(player_handle != ((ULONG)ILLEGAL_HANDLE))
    {
        for (; i < MAX_PLAYERS; i++)
    {
        if (f_player_list[i].player_handle == player_handle)
        {
            *object = f_player_list[i].player_object;
            status = OK;

            break;
        }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayerObjectFromList"," ERROR!! Handle mismatch %d %d",
                                                            f_player_list[i].player_handle, player_handle));
            }
        }
    }

    return status;
}

static STATUS PlayerFindSessionByXConnection(ULONG xconnection,
                                             PLAYER_CLASS **player_object,
                                             PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    UBYTE i = 0, j = 0;

    if((player_object != NULL) && (session_object != NULL))
    {
        for(; i < MAX_PLAYERS; i++)
        {
            if(f_player_list[i].player_handle != ((ULONG)ILLEGAL_HANDLE))
            {
                for(j = 0; j < MAX_PLAYER_SESSIONS; j++)
                {
                    if((f_player_list[i].session_list[j].session_object)&&(TRUE == f_player_list[i].session_list[j].session_object->in_use) &&
                       (xconnection == f_player_list[i].session_list[j].session_object->xconn) )
                    {
                        *session_object = f_player_list[i].session_list[j].session_object;
                        *player_object = f_player_list[i].player_object;

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerFindSessionByXConnection"," Session 0x%X for xconn %d",
                                                        session_object,
                                                        xconnection));
                        status = OK;
                        break;
                    }
                }
                break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerFindSessionByXConnection ", "ERROR !! NULL parameter"));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerFindSessionByXConnection","status = %d", status));

    return status;
}
/*******************************************************************************
*  Function Name : PlayerRegisterCallback
*  Description   : Register client's the callback function for generic msg notification
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PL_CLIENT_CALLBACK_FUNC nCallback
*
*  Changes       :
*  Returns       : STATUS
*****************************************************************************/

STATUS PlayerRegisterCallback(PLAYER_CLASS *player_object,
                                 PL_CLIENT_CALLBACK_FUNC nCallbackfn)
{
    // This callback function is used by the implementing agents(httpplyr.c) to pass the
    // media related events to the agents registerd with unified player
    player_object->cbFunc = nCallbackfn;
	return OK;	
}

/*******************************************************************************
*  Function Name : PlayerUnRegisterCallback
*  Description   : Register client's the callback function for generic msg notification
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*
*  Changes       :
*  Returns       : STATUS
*****************************************************************************/

STATUS PlayerUnRegisterCallback(PLAYER_CLASS *player_object)
{
    player_object->cbFunc = NULL;
	return OK;	
}

/********************************************************************************
 *
 *  Function Name : PlayerFindSessionByStreamOperation
 *  Description   : Finds the player object & session object based on stream
 *                  operation
 *
 *  Parameters    : Input: PLAYER_STREAM_OPERATION stream_op,
 *                  Output:PLAYER_CLASS **player_object,
 *                         PLAYER_SESSION_CLASS **session_object
 *  Returns       : STATUS - OK/NOT_OK
 *
 ********************************************************************************/
static STATUS PlayerFindSessionByStreamOperation(PLAYER_STREAM_OPERATION stream_op,
                                                 PLAYER_CLASS **player_object,
                                                 PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    UBYTE i = 0, j;

    if((player_object != NULL) && (session_object != NULL))
    {
        for(; i < MAX_PLAYERS; i++)
        {
            if(f_player_list[i].player_handle != ((ULONG)ILLEGAL_HANDLE))
            {
                for(j = 0; j < MAX_PLAYER_SESSIONS; j++)
                {

                    if((f_player_list[i].session_list[j].session_object) &&

                       (TRUE == f_player_list[i].session_list[j].session_object->in_use) &&

                       (stream_op == f_player_list[i].session_list[j].session_object->stream_operation) )

                    {
                        *session_object = f_player_list[i].session_list[j].session_object;
                        *player_object = f_player_list[i].player_object;
                        status = OK;

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," PLAYERGetSessionDetailsByStreamOperation()" ," SUCCESS !! "));

                        break;
                    }
                }
                break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," PLAYERGetSessionDetailsByStreamOperation()" ,"ERROR !! NULL parameter"));

    }

    return status;
}

STATUS RemoveSessionDetailsFromList(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    UBYTE i = 0, j;

    for(; i < MAX_PLAYERS; i++)
    {
        if((f_player_list[i].player_handle != ((ULONG)ILLEGAL_HANDLE)) &&
           (f_player_list[i].player_object == player_object))
        {
            for(j = 0; j < MAX_PLAYER_SESSIONS; j++)
            {
                if(session_object == f_player_list[i].session_list[j].session_object)
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveSessionDetailsFromList", "Removed session - 0x%X",
                                                                                                    session_object));

                    f_player_list[i].session_list[j].session_object = NULL;

                    status = OK;

                    break;
                }
            }
            break;
        }
    }

    return status;

}

static STATUS RemovePlayerFromList(ULONG player_handle)
{
    STATUS status = ILLEGAL_PARAMETER;
    SHORT i = 0;

    for (i = 0; i < f_num_player; i++)
    {
        if (f_player_list[i].player_handle == player_handle)
        {
            f_player_list[i].player_handle = (ULONG)ILLEGAL_HANDLE;
            f_player_list[i].player_object = NULL;

            status = OK;
            break;
        }
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RemovePlayerFromList", "Status = %d", status));

    return status;
}

static void PlayerSetCheckIpStatusFlag(BOOLEAN flag)
{
    f_player_IpCheck = flag;
}

STATUS GetPlayerObjectFromType(PLAYER_TYPE type, PLAYER_CLASS **object)
{
    STATUS status = ILLEGAL_FEATURE;

    if(object != NULL)
    {
        PlayerSetCheckIpStatusFlag(TRUE);
        switch(type)
        {
            case VOD_IP_PLAYER:
#if defined (IP_VOD_PLAYER_USED) || defined (IP_VOD_MS_PLAYER_USED)
                *object = (PLAYER_CLASS *)&g_vod_ip_player;
                status = OK;
#endif

                break;

            case VOD_CABLE_PLAYER:
#ifdef CABLE_VOD_PLAYER_USED
                *object = (PLAYER_CLASS *)&g_vod_cable_player;
                status = OK;
#endif
                break;

            case HTTP_LO_PLAYER:
                PlayerSetCheckIpStatusFlag(FALSE);
            case HTTP_PLAYER:
#ifdef ENABLE_HTTP_PLAYER
                *object = (PLAYER_CLASS *)&g_http_player;
                status = OK;
#endif
                break;
            default:
                status = ILLEGAL_PARAMETER;
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayerObjectFromType", "ERROR !! NULL Parameter "));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetPlayerObjectFromType", "Type = %d Object = 0x%X status = %d",
                                                                               type, object, status));

    return status;
}

static STATUS VerifySessionHandle(ULONG player_handle, ULONG session_handle)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;

    if(OK == GetPlayerObjectFromList(player_handle, &player_object))
    {
        /* session_handle = session_index + 1 */
        if(OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object))
        {
            if(TRUE == session_object->in_use)
            {
                status = OK;
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VerifySessionHandle", "ERROR !! Session Object not in use "));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VerifySessionHandle", "ERROR !! Invalid Session Handle "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VerifySessionHandle", "ERROR !! Invalid Player Handle "));
    }

    return status;
}

static STATUS GetSessionHandle(PLAYER_CLASS *player_object, ULONG *session_handle)
{
    STATUS status = NOT_OK;
    PLAYER_SESSION_CLASS *session_object = NULL;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSessionHandle", "Player Object = 0x%X Session Handle = 0x%X Session_object = 0x%X",
                                                                            player_object, session_handle, &session_object));

    if(player_object != NULL)
    {
        /* Check whether MAX SESSIONS exceeded */
        if(player_object->player_sessions_in_use < player_object->player_max_number_sessions)
        {
            status = player_object->PlayerAcquireSessionObject(player_object, session_handle, &session_object);
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSessionHandle", "ERROR !!! MAX SESSIONS exceeded"));
        }
    }

    return status;
}

STATUS PlayerGetError(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, USHORT *player_error)
{
    STATUS status = ILLEGAL_PARAMETER;

    if(player_error != NULL)
    {
        *player_error = session_object->player_error;
        status = OK;
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSessionHandle", "ERROR !! NULL parameters"));
    }

    return status;
}

STATUS PlayerGetType(PLAYER_CLASS *player_object, PLAYER_TYPE *type)
{
    STATUS status = NOT_OK;

    if(player_object != NULL)
    {
       *type = player_object->player_type;
       status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PlayerGetSpeed
 *  Description   : .
 *
 *  Parameters    : Input : ULONG player_object
 *                          ULONG session_object
 *                  Output:
 *                          SHORT *speed_num
 *                          USHORT *speed_den
 *  Changes       :
 *  Returns       : OK - success
 *                  ILLEGAL_PARAMETER - NULL pointer passed.
 *                  NOT_OK - Session not found.
 ******************************************************************************/
STATUS PlayerGetSpeed(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, SHORT *speed_num, USHORT *speed_den)
{
    STATUS status = ILLEGAL_PARAMETER;

    if (speed_num != NULL && speed_den != NULL)
    {
        *speed_num = session_object->speed_numerator;
        *speed_den = 1;
        status = OK;
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerGetSpeed", "ERROR !! NULL parameters"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PlayerGetStreamStatus
 *  Description   :
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *
 *
 *  Changes       :
 *  Returns       : OK - success
 *                  ILLEGAL_PARAMETER - NULL pointer passed.
 *
 ******************************************************************************/

STATUS PlayerGetStreamStatus(PLAYER_CLASS *player_object,
                             PLAYER_SESSION_CLASS *session_object,
                             PLAYER_STREAM_STATUS *stream_status)
{
    STATUS status = ILLEGAL_PARAMETER;

    if(stream_status != NULL)
    {
        *stream_status = session_object->stream_status;
        status = OK;
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerGetStreamStatus", "ERROR !! NULL parameters"));
    }

    return status;
}

static STATUS CreatePlayer(PLAYER_TYPE player_type, ULONG *handle)
{
    STATUS status = NOT_OK;
    PLAYER_CLASS *player_object = NULL;
    if (handle != NULL)
    {
        if (f_num_player < MAX_PLAYERS)
        {
            *handle = ++f_last_handle;
            status = GetPlayerObjectFromType(player_type, &player_object);

            if(OK == status)
            {
                status = player_object->CreatePlayer(player_object, *handle);
                if(OK == status)
                {
                    status = AddPlayerToList(*handle, player_object);
                }
            }
        }
        else
        {
            status = FEATURE_NOT_SUPPORTED;
        }
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreatePlayer", "Type = %d Handle = 0x%X Status = %d",
                                                                    player_type, *handle, status));

    return status;
}


static STATUS DestroyPlayer(ULONG player_handle)
{
    STATUS status = NOT_OK;
    PLAYER_CLASS *player_object = NULL;

    status = GetPlayerObjectFromList(player_handle, &player_object);

    if (OK == status)
    {
        status = player_object->DestroyPlayer(player_object);

        if (OK == status)
        {
            /* Remove player entry from the list */
            status = RemovePlayerFromList(player_handle);

            /* Reduce player count */
            f_num_player--;
        }
    }
    else
    {
         status = ILLEGAL_PARAMETER;
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DestroyPlayer", "NumPlayers = %d status = %d", f_num_player, status));

    return status;
}

/*******************************************************************************
 *  Function Name : PlayerGetInterfaceStatus
 *  Description   : Gets the Ethernet Interface status.
 *
 *  Parameters    : Input: None
 *  Returns       : ret_status - OK - If interface is ready to be used.
 *                               IP_CARRIER_NOT_PRESENT - if ethernet is not detected.
 *                               IP_CONNECTIVITY_LOST - if IP is not acquired /lost.
 ******************************************************************************/
STATUS PlayerGetInterfaceStatus(void)
{
    STATUS status = OK;

    if (f_player_IpCheck)
    {
        /* CQ1751697 - Handled NU_IP_STATUS_UNKNOWN status */
        if((NU_IP_EV_CARRIER_LOST == f_player_ip_status) ||
           (NU_IP_STATUS_ERROR == f_player_ip_status) ||
           (NU_IP_STATUS_UNKNOWN == f_player_ip_status))
        {
            status = IP_CARRIER_NOT_PRESENT;
        }
        else if((NU_IP_EV_IPADDR_OK != f_player_ip_status)&&
                (NU_IP_EV_IPADDR_ACQUIRED != f_player_ip_status)&&
                (NU_IP_EV_IPADDR_NEW_IP != f_player_ip_status)&&
                (NU_IP_EV_IPADDR_NEW_STATIC_IP != f_player_ip_status)&&
                (NU_IP_EV_IPADDR_RENEWED != f_player_ip_status))
        {
            status = IP_CONNECTIVITY_LOST;
        }
    }
    return status;

}

/*******************************************************************************
 *  Function Name : PlayerPostGenericMessageToPlayerTask
 *  Description   : Frames the Generic Msg using the i/p event & posts the same to
 *                  player.
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object
 *                         PLAYER_SESSION_CLASS *session_object
 *                         ULONG event - event to be posted
 *                         STATUS ret_status
 *                  Output: ret_status - OK/NOT_OK
 *  Returns       : None
 ******************************************************************************/
STATUS PlayerPostGenericMessageToPlayerTask(PLAYER_CLASS *player_object,
                                            PLAYER_SESSION_CLASS *session_object,
                                            ULONG event,
                                            STATUS ret_status)
{
    PL_PLAYER_GENERIC_MESSAGE os_msg = {0};
    MEMORY_TAG gen_msg_cmm_tag = NULL;
    PLAYER_GENERIC_MSG_PAYLOAD *gen_msg = NULL;
    STATUS status = NOT_OK;

    os_msg.player_handle  = player_object->player_handle;
    os_msg.session_handle = session_object->session_handle;

    /* Request memory for the generic_payload in PL_PLAYER_GENERIC_MESSAGE */
    status = CMIMemoryRequest(&gen_msg_cmm_tag,
                              NO_DISCARD,
                              sizeof(PLAYER_GENERIC_MSG_PAYLOAD));

    if(OK == status)
    {
        status = CMIMemoryLock(gen_msg_cmm_tag, (void *)&gen_msg);

        if((gen_msg != NULL) && (OK == status))
        {
            gen_msg->event = event;
            gen_msg->event_payload_size = 0;
            gen_msg->extended_error_code = 0;
            gen_msg->status = ret_status;
            gen_msg->player_error_code = 0;
            gen_msg->event_payload = NULL;
        }
        else
        {
            status = NOT_OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerPostGenericMessageToPlayerTask", "ERROR!! Memory Lock failure"));
        }
    }

    if(OK == status)
    {
        /* This memory is freed in the player task */
        os_msg.generic_payload = gen_msg_cmm_tag;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerPostGenericMessageToPlayerTask", "Posting Generic Msg with Event = %d to PLAYER ",
                                                                                                gen_msg->event));

        if(gen_msg != NULL)
        {
            CMIMemoryUnlock(gen_msg_cmm_tag);
        }

        status = (STATUS)OSQEasyPost((void *)&os_msg,
                    sizeof(PL_PLAYER_GENERIC_MESSAGE),
                    PLAYER_EV_QUEUE,
                    OSGetTaskID(),
                    PLAYER_TASK,
                    PLAYER_EV_GENERIC_MESSAGE);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerPostGenericMessageToPlayerTask", "ERROR!! Memory Allocation failure"));
    }

    return status;
}

/* FELIXJ - CORE_ReadyToPlay() is moved here, because the same function callback
   notification might be required by all players.

   We should have a common function which is called by all PLAYERs implemented in play.c
   (Eg. PLAYERNotifyVerifier(player_object, session_object, ... params required by CA_SetPlayPosition)),
   which in turn calls CA_SetPlayPosition, and whenever CORE_ReadyToPlay() from Verifier is called,
   it should in turn map the xconnection to player_object, session_object and call the
   function pointer registered for that PLAYER & Session.
*/
/*******************************************************************************
 *  Function Name : PlayerNotifyPositionToVerifier
 *  Description   : Notifies the position & speed to verifier by calling
 *                  CA_SetPlayPosition.
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object
 *                         PLAYER_SESSION_CLASS *session_object
 *                         ULONG xconnection,
                           ULONG position,
                           int speed
 *                  Output: status - OK/NOT_OK
 *  Returns       : None
 ******************************************************************************/
USHORT PlayerNotifyPositionToVerifier(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      ULONG xconnection,
                                      ULONG position,
                                      int speed)
{
    STATUS status = NOT_OK;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerNotifyPositionToVerifier"," Xconn= %d Position = %d Speed = %d",xconnection,position,speed));

    status = CA_SetPlayPosition(xconnection, position, speed);

    if(status != OK)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerNotifyPositionToVerifier"," ERROR !!! Unable to update xconnection in LIST"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CORE_ReadyToPlay
 *  Description   : Called by the verifier to notify player,that CW is ready.
 *
 *  Parameters    : Input: ULONG xconnection,
 *                  Output: None
 *  Returns       : None
 ******************************************************************************/
void CORE_ReadyToPlay(ULONG xconnection)
{
    STATUS status = NOT_OK;
    PLAYER_CLASS *player_object;
    PLAYER_SESSION_CLASS *session_object;

    status = PlayerFindSessionByXConnection(xconnection, &player_object, &session_object);

    if(OK == status)
    {
        if(player_object->PlayerReadyToPlay)
            (void)player_object->PlayerReadyToPlay(player_object, session_object, xconnection);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_ReadyToPlay", "ERROR !!! Unable to FindSessionDetails.. so, not calling PLAYER fn."));

    }
}

/********************************************************************************
 *
 *  Function Name : PLAYER_FindSessionByXConnection
 *  Description   : Finds the player object & session object based on xconnection
 *
 *  Parameters    : Input: ULONG xconnection,
 *                  Output:PLAYER_CLASS **player_object,
 *                         PLAYER_SESSION_CLASS **session_object
 *  Returns       : STATUS - OK/NOT_OK
 *
 ********************************************************************************/
STATUS PLAYER_FindSessionByXConnection(ULONG xconnection,
                                      PLAYER_CLASS **player_object,
                                      PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;

    status = PlayerFindSessionByXConnection(xconnection,
                                            player_object,
                                            session_object);

    return status;
}

/********************************************************************************
 *
 *  Function Name : PLAYER_FindSessionByStreamOperation
 *  Description   : Finds the player object & session object based on stream operation
 *
 *  Parameters    : Input: PLAYER_STREAM_OPERATION stream_op,
 *                  Output:PLAYER_CLASS **player_object,
 *                         PLAYER_SESSION_CLASS **session_object
 *  Returns       : STATUS - OK/NOT_OK
 *
 ********************************************************************************/
STATUS PLAYER_FindSessionByStreamOperation(PLAYER_STREAM_OPERATION stream_op,
                                           PLAYER_CLASS **player_object,
                                           PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;

    status = PlayerFindSessionByStreamOperation(stream_op,
                                                player_object,
                                                session_object);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PLAYER_GetParameter
 *  Description   : Gets the player parameter from player object & session object
 *                  based on requested param type.
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object
 *                         PLAYER_SESSION_CLASS *session_object
 *                         PLAYER_PRIV_PARAMETER_TYPE player_param_type
 *                  Output: void *payload
 *  Returns       : STATUS - OK/NOT_OK
 ********************************************************************************/
STATUS PLAYER_GetParameter(PLAYER_CLASS *player_object,
                           PLAYER_SESSION_CLASS *session_object,
                           PLAYER_PRIV_PARAMETER_TYPE player_param_type,
                                         void *payload)
{
    STATUS status = NOT_OK;

    if((NULL != player_object) && (NULL != session_object))
    {
        status = player_object->PlayerGetParameter(player_object, session_object,
                                            player_param_type, payload);
    }

    return status;
}
/*******************************************************************************
 *  Function Name : PLAYER_PostGenericMsgPlayerTask
 *  Description   : calls PlayerPostGenericMessageToPlayerTask which frames the
 *                  Generic Msg using the i/p event & posts the same to player.
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object
 *                         PLAYER_SESSION_CLASS *session_object
 *                         ULONG event - event to be posted
 *                         STATUS ret_status
 *  Returns       : ret_status - OK/NOT_OK
 ******************************************************************************/
STATUS PLAYER_PostGenericMsgPlayerTask(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                       ULONG event,
                                       STATUS ret_status)
{
    STATUS status = NOT_OK;

    if((NULL != player_object) && (NULL != session_object))
    {
        status = PlayerPostGenericMessageToPlayerTask(player_object,
                                                      session_object,
                                                      event, ret_status);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLAYER_PostGenericMsgPlayerTask"," ERROR!! - Invalid parameter"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PlayerReportLastErrorToDiag
 *  Description   : Reports the player errors for error diagnostic record.
 *
 *  Parameters    : Input: USHORT error
 *
 *  Returns       :
 ******************************************************************************/
void PlayerReportLastErrorToDiag(USHORT error)
{
    USHORT base_error = 0;

    /* This fnction is now split into 3 different function,
     just because it was too big */

    /* To Get BASE ERROR for the given error,
        Once we get BASE ERROR we will be calling required function accordingly. */

    base_error = (error) & (0xF00);

    PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "PlayerReportLastErrorToDiag()", \
                        "error = 0x%x, base_error = 0x%x",error,base_error));


    switch(base_error)
    {
        case IP_PLAYER_SRV_REP_ERROR:
            ReportVODServerErrorToDiag(error);
            break;
        case IP_PLAYER_SRM_ERROR:
            ReportSRMServerErrorToDiag(error);
            break;
        case IP_PLAYER_HTTP_ERROR:
            ReportHTTPServerErrorToDiag(error);
            break;
        case IP_PLAYER_PAS_ERROR:
            ReportPASErrorToDiag(error);
            break;
        default:
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "PlayerReportLastErrorToDiag()", \
                        " Unable to get BASE ERROR code from the given error"));

    }

}

/*******************************************************************************
 *  Function Name : ReportVODServerErrorToDiag
 *  Description   : Reports the VOD Server errors to diagnostic error record.
 *
 *  Parameters    : Input: USHORT error
 *
 *  Returns       :
 ******************************************************************************/
void ReportVODServerErrorToDiag(USHORT error)
{
    NDS_TIME error_time = {0};
    DIAG_ERROR_INFO error_info = {0};
    DIAG_ERROR_TYPE error_type = UNKNOWN_ERROR_TYPE;

    switch(error)
    {
        case IP_PLAYER_SRV_REP_UNKNOWN:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_UNSPECIFIED;
            break;
        case IP_PLAYER_SOCKET_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_SESSION_FAILURE;
            break;
        case IP_PLAYER_SRV_REP_TIMEOUT:
        case IP_PLAYER_SRV_REP_CONNECT_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_UNREACHABLE;
            break;
        case IP_PLAYER_SRV_PLAYOUT_STALLED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PLAYOUT_STALLED;
            break;

       /* general VOD Server error codes which comes as response to the request made */

        case IP_PLAYER_SRV_PARAM_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PARAM_ERROR;
            break;

        case IP_PLAYER_SRV_INVALID_SESSION:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_SESSION_FAILURE;
            break;

        case IP_PLAYER_SRV_INVALID_REQUEST:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INVALID_REQUEST;
            break;

        case IP_PLAYER_SRV_INVALID_RANGE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INVALID_RANGE;
            break;

        case IP_PLAYER_SRV_NOT_SUPPORTED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_NOT_SUPPORTED;
            break;

        case IP_PLAYER_SRV_PRECONDITION_FAILURE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PRECONDITION_FAILURE;
            break;
            /* CQ 775921 Wenzhou VOD core implementation :-
                    corresponding to new RTSP error codes (Huawei VOD server)*/
        case IP_PLAYER_SRV_PLAYOUT_CANCELLED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PLAYOUT_CANCELLED;
            break;


        case IP_PLAYER_SRV_PLAYOUT_STARTED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PLAYOUT_STARTED;
            break;

        case IP_PLAYER_SRV_COMPULSORY_QUIT:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_COMPULSARY_QUIT;
            break;


        case IP_PLAYER_SRV_LOCATE_AT_CURRENT_LIVE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_LOCATE_AT_CURRENT_LIVE;
            break;

        case IP_PLAYER_SRV_SERVICE_NOT_SUBSCRIBED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_SERVICE_NOT_SUBSCRIBED;
            break;


        case IP_PLAYER_SRV_SESSION_EXPIRED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_SESSION_EXPIRED;
            break;

        case IP_PLAYER_SRV_BAD_FILE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_BAD_FILE;
            break;


        case IP_PLAYER_SRV_MISSING_FILE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_MISSING_FILE;
            break;

        case IP_PLAYER_SRV_INSUFFICIENT_MDS_BANDWIDTH:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INSUFFICIENT_MDS_BANDWIDTH;
            break;

        case IP_PLAYER_SRV_SERVER_RESOURCE_NOT_AVAILABLE :
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_RESOURCE_NOT_AVAILABLE;
            break;

        case IP_PLAYER_SRV_SERVER_UNKNOWN_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_UNKNOWN_ERROR;
            break;

        case IP_PLAYER_SRV_UNAUTHORIZED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_UNAUTHORIZED;
            break;

        case IP_PLAYER_SRV_PLAYOUT_RESUMED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PLAYOUT_RESUMED;
            break;

        case IP_PLAYER_SRV_TICKET_EXPIRED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_TICKET_EXPIRED;
            break;

        case IP_PLAYER_SRV_DOWNSTREAM_FAILURE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_DOWNSTREAM_FAILURE;
            break;

        case IP_PLAYER_SRV_CLIENT_SESSION_TERMINATED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_CLIENT_SESSION_TERMINATED;
            break;

        case IP_PLAYER_SRV_SERVER_ISSUE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_ISSUE;
            break;

        case IP_PLAYER_SRV_SERVER_INTERNAL_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INTERNAL_ERROR;
            break;

        case IP_PLAYER_SRV_NO_BANDWIDTH_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_NO_BANDWIDTH_ERROR;
            break;

        case IP_PLAYER_SRV_INVALID_ASSET_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INVALID_ASSET_ERROR;
            break;

        case IP_PLAYER_SRV_PROXY_UNKNOWN_ERROR:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PROXY_UNKNOWN_ERROR;
            break;

        case IP_PLAYER_SRV_NAME_RESOLUTION_FAILED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_NAME_RESOLUTION_FAILED;
            break;

        case IP_PLAYER_SRV_PAYMENT_REQUIRED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PAYMENT_REQUIRED;
            break;

/* ULive01712034 */
        case IP_PLAYER_SRV_PARAM_NOT_UNDERSTOOD:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_PARAM_NOT_UNDERSTOOD;
            break;

        case IP_PLAYER_SRV_INVALID_CLIENT_SESSION:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INVALID_CLIENT_SESSION;
            break;

        case IP_PLAYER_SRV_INVALID_METHOD:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_INVALID_METHOD;
            break;

        case IP_PLAYER_SRV_HEADER_INVALID_RANGE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_HEADER_INVALID_RANGE;
            break;

        case IP_PLAYER_SRV_VERSION_NOT_SUPPORTED:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_VERSION_NOT_SUPPORTED;
            break;

        case IP_PLAYER_SRM_SERVICE_UNAVAILABLE:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_SERVICE_UNAVAILABLE;
            break;

        default:
            error_type = VOD_SERVER_COMM;
            error_info.error_code = VOD_SERVER_UNSPECIFIED;
            break;

    }

    if(GetUtcNdsCurrentTime(&error_time) == OK)
    {
        error_info.error_time = error_time;
        (void)StoreDiagErrorInfo((DIAG_ERROR_TYPE)error_type, &error_info, 1);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportVODServerErrorToDiag()", \
                   " GetUtcNdsCurrentTime() != OK"));
    }

}

/*******************************************************************************
 *  Function Name : ReportSRMServerErrorToDiag
 *  Description   : Reports the SRM Server errors to diagnostic error record.
 *
 *  Parameters    : Input: USHORT error
 *
 *  Returns       :
 ******************************************************************************/
void ReportSRMServerErrorToDiag(USHORT error)
{
    NDS_TIME error_time = {0};
    DIAG_ERROR_INFO error_info = {0};
    DIAG_ERROR_TYPE error_type = UNKNOWN_ERROR_TYPE;


    switch(error)
    {
        case IP_PLAYER_SRM_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_UNSPECIFIED;
            break;

        case IP_PLAYER_SRM_AUHORISATION_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_AUTHENTICATION_FAILURE;
            break;

        case IP_PLAYER_SRM_NO_BANDWIDTH_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_BANDWIDTH_LIMIT_EXCEEDED;
            break;

        case IP_PLAYER_SRM_INVALID_ASSET_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_INVALID_ASSET_ID;
            break;

        case IP_PLAYER_SRM_INVALID_SGP_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_INVALID_GRP_ID;
            break;

        case IP_PLAYER_SRM_NOT_AVAILABLE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_UNREACHABLE;
            break;

        case IP_PLAYER_SRM_REQUEST_TIMED_OUT:
            error_type = SRM_COMM;
            error_info.error_code = SRM_UNREACHABLE;
            break;

        /* general SRM error codes which comes as response to the request made */

        case IP_PLAYER_SRM_PARAM_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_PARAM_ERROR;
            break;

        case IP_PLAYER_SRM_INVALID_SESSION:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_FAILURE;
            break;

        case IP_PLAYER_SRM_INVALID_REQUEST:
            error_type = SRM_COMM;
            error_info.error_code = SRM_INVALID_REQUEST;
            break;

        case IP_PLAYER_SRM_NOT_SUPPORTED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_NOT_SUPPORTED;
            break;

        case IP_PLAYER_SRM_PRECONDITION_FAILURE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_PRECONDITION_FAILURE;
            break;

        case IP_PLAYER_SRM_PAYMENT_REQUIRED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_PAYMENT_REQUIRED;
            break;

        /*announce error codes - */
        case IP_PLAYER_SRM_TICKET_EXPIRED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_TICKET_EXPIRED;
            break;
        case IP_PLAYER_SRM_PLAYOUT_RESUMED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_PLAYOUT_RESUMED;
            break;

        case IP_PLAYER_SRM_SESSION_TERMINATED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_TERMINATED;
            break;

        case IP_PLAYER_SRM_SESSION_TERMINATED_HEART_BEAT_MISSED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_TERMINATED_HEART_BEAT_MISSED;
            break;

        case IP_PLAYER_SRM_SESSION_TERMINATED_ASSET_DELETED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_TERMINATED_ASSET_DELETED;
            break;

        case IP_PLAYER_SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE;
            break;

        case IP_PLAYER_SRM_CLIENT_SESSION_TERMINATED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_CLIENT_SESSION_TERMINATED;
            break;

        case IP_PLAYER_SRM_DATA_READ_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_DATA_READ_ERROR;
            break;

        case IP_PLAYER_SRM_SERVER_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SERVER_ERROR;
            break;

        case IP_PLAYER_SRM_SERVER_INTERNAL_ERROR:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SERVER_INTERNAL_ERROR;
            break;

        case IP_PLAYER_SRM_BANDWIDTH_LIMIT_EXCEEDED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_BANDWIDTH_LIMIT_EXCEEDED;
            break;

        case IP_PLAYER_SRM_SESSION_IN_PROGRESS:
            error_type = SRM_COMM;
            error_info.error_code = SRM_SESSION_IN_PROGRESS;
            break;

        case IP_PLAYER_SRM_DOWNSTREAM_FAILURE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_DOWNSTREAM_FAILURE;
            break;

        case IP_PLAYER_SRM_STREAM_MARKER_MISMATCH:
            error_type = SRM_COMM;
            error_info.error_code = SRM_STREAM_MARKER_MISMATCH;
            break;

        case IP_PLAYER_SRM_ENCRYPTION_ENGINE_FAILURE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_ENCRYPTION_ENGINE_FAILURE;
            break;

        case IP_PLAYER_SRM_STREAM_BANDWIDTH_EXCEEDS:
            error_type = SRM_COMM;
            error_info.error_code = SRM_STREAM_BANDWIDTH_EXCEEDS;
            break;

        case IP_PLAYER_SRM_DOWNSTREAM_DESTINATION_UNREACHABLE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_DOWNSTREAM_DESTINATION_UNREACHABLE;
            break;

        case IP_PLAYER_SRM_COMPONENT_ENCRYPTION_FAILURE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_COMPONENT_ENCRYPTION_FAILURE;
            break;

        case IP_PLAYER_SRM_ECMG_SESSION_FAILURE:
            error_type = SRM_COMM;
            error_info.error_code = SRM_ECMG_SESSION_FAILURE;
            break;

/* ULive01712034 */
        case IP_PLAYER_SRM_ASSET_NOT_FOUND:
            error_type = SRM_COMM;
            error_info.error_code = SRM_ASSET_NOT_FOUND;
            break;

        case IP_PLAYER_SRM_PARAM_NOT_UNDERSTOOD:
            error_type = SRM_COMM;
            error_info.error_code = SRM_PARAM_NOT_UNDERSTOOD;
            break;

        case IP_PLAYER_SRM_INVALID_CLIENT_SESSION:
            error_type = SRM_COMM;
            error_info.error_code = SRM_INVALID_CLIENT_SESSION;
            break;

        case IP_PLAYER_SRM_INVALID_METHOD:
            error_type = SRM_COMM;
            error_info.error_code = SRM_INVALID_METHOD;
            break;

        case IP_PLAYER_SRM_UNSUPPORTED_TRANSPORT:
            error_type = SRM_COMM;
            error_info.error_code = SRM_UNSUPPORTED_TRANSPORT;
            break;

        case IP_PLAYER_SRM_VERSION_NOT_SUPPORTED:
            error_type = SRM_COMM;
            error_info.error_code = SRM_VERSION_NOT_SUPPORTED;
            break;

		case IP_PLAYER_SRM_SERVICE_UNAVAILABLE:
			error_type = SRM_COMM;
			error_info.error_code = SRM_SERVICE_UNAVAILABLE;
			break;

        default:
            error_type = SRM_COMM;
            error_info.error_code = SRM_UNSPECIFIED;
            break;
    }

    if(GetUtcNdsCurrentTime(&error_time) == OK)
    {
        error_info.error_time = error_time;
        (void)StoreDiagErrorInfo((DIAG_ERROR_TYPE)error_type, &error_info, 1);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportSRMServerErrorToDiag()", \
                   " GetUtcNdsCurrentTime() != OK"));
    }


}

/*******************************************************************************
 *  Function Name : ReportHTTPServerErrorToDiag
 *  Description   : Reports the HTTP errors to diagnostic error record.
 *
 *  Parameters    : Input: USHORT error
 *
 *  Returns       :
 ******************************************************************************/
void ReportHTTPServerErrorToDiag(USHORT error)
{
    NDS_TIME error_time = {0};
    DIAG_ERROR_INFO error_info = {0};
    DIAG_ERROR_TYPE error_type = UNKNOWN_ERROR_TYPE;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportHTTPServerErrorToDiag()", \
                         "error = 0x%x",error));

    switch(error)
    {

        /* HTTP Player Related error code which comes as response to the request made */

        case IP_PLAYER_HTTP_ERROR_UNKNOWN:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_ERROR_UNKNOWN;
            break;

        case IP_PLAYER_HTTP_REQUEST_TIMED_OUT:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_REQUEST_TIMED_OUT;
            break;

        case IP_PLAYER_HTTP_BAD_SYNTAX:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_BAD_SYNTAX;
            break;

        case IP_PLAYER_HTTP_PROTO_NOT_SUPPORTED:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_PROTOCOL_NOT_SUPPORTED;
            break;

        case IP_PLAYER_HTTP_CONNECTION_FAILED:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_CONNECTION_FAILED;
            break;

        case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_CONTENT_NOT_FOUND;
            break;

        case IP_PLAYER_HTTP_INVALID_URL:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_INVALID_URL;
            break;

        case IP_PLAYER_HTTP_OBJECT_REDIRECTED:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_OBJECT_REDIRECTED;
            break;

        case IP_PLAYER_HTTP_INTERNAL_ERROR:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_INTERNAL_ERROR;
            break;

        case IP_PLAYER_HTTP_SERVER_ERROR:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_SERVER_ERROR;
            break;

        case IP_PLAYER_HTTP_NETWORK_DOWN:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_NETWORK_DOWN;
            break;

        case IP_PLAYER_HTTP_CONNECTION_REFUSED:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_CONNECTION_REFUSED;
            break;

        case IP_PLAYER_HTTP_ACCESS_FORBIDDEN:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_ACCESS_FORBIDDEN;
            break;

        case IP_PLAYER_HTTP_NAME_LOOKUP_FAILED:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_NAME_LOOKUP_FAILED;
            break;

        case IP_PLAYER_HTTP_CONTENT_GONE:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_CONTENT_GONE;
            break;

        default:
            error_type = HTTP_GENERAL;
            error_info.error_code = HTTP_ERROR_UNKNOWN;
            break;

    }
    if(GetUtcNdsCurrentTime(&error_time) == OK)
    {
        error_info.error_time = error_time;
        (void)StoreDiagErrorInfo((DIAG_ERROR_TYPE)error_type, &error_info, 1);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportHTTPServerErrorToDiag()", \
                     " GetUtcNdsCurrentTime() != OK"));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportHTTPServerErrorToDiag()", \
                         "error_type = 0x%x,error_code = 0x%x",error_type,error_info.error_code));


}


/* ULive01725143 */
void ReportPASErrorToDiag(USHORT error)
{
    NDS_TIME error_time = {0};
    DIAG_ERROR_INFO error_info = {0};
    DIAG_ERROR_TYPE error_type = UNKNOWN_ERROR_TYPE;

    switch(error)
    {
        case IP_PLAYER_FAILED_TO_GET_METADATA:
            error_type = XTVS_COMM;
            error_info.error_code = XTVS_GET_METADATA_FAILED;
            break;

        case IP_PLAYER_PAS_INFO_UNAVAILABLE:
            error_type = XTVS_COMM;
            error_info.error_code = XTVS_PAS_INFO_UNAVAILABLE;
            break;

        case IP_PLAYER_PAS_NAME_RESOLUTION_FAILED:
            error_type = XTVS_COMM;
            error_info.error_code = XTVS_PAS_NAME_RESOLUTION_FAILED;
            break;

        default:
            error_type = XTVS_COMM;
            error_info.error_code = XTVS_BASE;
            break;
    }


    if(GetUtcNdsCurrentTime(&error_time) == OK)
    {
        error_info.error_time = error_time;
        (void)StoreDiagErrorInfo((DIAG_ERROR_TYPE)error_type, &error_info, 1);
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportPASErrorToDiag()", \
                     " GetUtcNdsCurrentTime() != OK"));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReportPASErrorToDiag()", \
                         "error_type = 0x%x,error_code = 0x%x",error_type,error_info.error_code));
}


BOOLEAN IsPASError(USHORT player_error_code)
{
    BOOLEAN is_pas_error = FALSE;
    USHORT base_error = 0;

    base_error = (player_error_code) & (0xF00);;

    if(base_error == IP_PLAYER_PAS_ERROR)
    {
        is_pas_error = TRUE;
    }

    return is_pas_error;
}


/*******************************************************************************
 *
 *  Function Name : PlayerTask
 *  Description   : Task which handles all player messages.
 *
 *  Parameters    : Input: void *pdata
 *  Returns       : None
 *
 ******************************************************************************/
void PlayerTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    void *payload;
    ULONG task_event;
    ULONG player_handle;
    ULONG session_handle;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    ULONG cb_handle;
    STATUS status = NOT_OK;
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
    GENERIC_PAYLOAD *pload = NULL;
#endif
    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);

    InitPlayer();
    OSSemPost(task_sync_sem);
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
    InitPlayerXML();
#endif
    /* register with Netutils here to get all the IP status notifications
        Currently using ETH_0 as default but later will have to be modified
        to get from the currently being used interface */
    status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0 , PlayerIpStatusNotifyCB, &cb_handle);
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerTask", "NUGetIPInterfaceStatus status = %d ",status));


    for (;;)
    {
        msg = OSQPend(PLAYER_EV_QUEUE, 0, &err);

        task_event = msg->msg_ev;
        payload = msg->msg_pl;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerTask", "Event recvd = 0x%X Msg = 0x%X MB = 0x%X count = %d",
                                                                      task_event,
                                                                      msg,
                                                                      msg->mailbox,
                                                                      msg->mb_count));

        switch(task_event)
        {
            case PLAYER_EV_CREATE_PLAYER:
            {
                PL_PLAYER_CREATE_PLAYER_RESPONSE return_payload;
                ULONG handle = 0;
                STATUS handler_status = CreatePlayer(((PL_PLAYER_CREATE_PLAYER *)payload)->player_type, &handle);

                if (msg->mailbox)
                {
                    return_payload.player_handle = handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_CREATE_PLAYER_RESPONSE,
                                   msg->mb_count);
                }
            }
            break;

            case PLAYER_EV_GET_SESSION_HANDLE:
            {
                PL_PLAYER_GET_SESSION_HANDLE_RESPONSE return_payload;
                STATUS handler_status = NOT_OK;

                session_handle = ILLEGAL_HANDLE;

                player_handle = ((PL_PLAYER_GET_SESSION_HANDLE *)payload)->player_handle;

                if (GetPlayerObjectFromList(player_handle, &player_object) == OK)
                {
                    handler_status = GetSessionHandle(player_object, &session_handle);

                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerTask", "ERROR!! - Unable to get Player Object"));
                }

                if (msg->mailbox)
                {
                    int rv;
                    return_payload.session_handle = session_handle;
                    return_payload.status = handler_status;
                    rv = OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                        PLAYER_EV_GET_SESSION_HANDLE_RESPONSE,
                                   msg->mb_count);
                }
            }
            break;

            case PLAYER_EV_GENERIC_MESSAGE:
            {
                player_handle = ((PL_PLAYER_GENERIC_MESSAGE *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GENERIC_MESSAGE *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGenericMessageHandler != NULL))
                {
                    if(((PL_PLAYER_GENERIC_MESSAGE *)payload)->generic_payload != NULL)
                    {
                        void *generic_payload_ptr = NULL;
                        if(CMIMemoryLock(((PL_PLAYER_GENERIC_MESSAGE *)payload)->generic_payload, &generic_payload_ptr) == OK)
                        {
                            player_object->PlayerGenericMessageHandler(player_object,
                                                                       session_object,
                                                                       generic_payload_ptr);
                            CMIMemoryUnlock(((PL_PLAYER_GENERIC_MESSAGE *)payload)->generic_payload);
                        }
                        CMIMemoryRelease((MEMORY_TAG *)&(((PL_PLAYER_GENERIC_MESSAGE *)payload)->generic_payload));
                    }
                }
                else
                {
                    if(((PL_PLAYER_GENERIC_MESSAGE *)payload)->generic_payload != NULL)
                    {
                        CMIMemoryRelease((MEMORY_TAG *)&(((PL_PLAYER_GENERIC_MESSAGE *)payload)->generic_payload));
                    }

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerTask", "ERROR !!! -PLAYER_EV_GENERIC_MESSAGE not processed"));
                }
                break;
            }

            case PLAYER_EV_GET_PARAMETER:
            {
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_PARAMETER *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_PARAMETER *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetParameter != NULL))
                {

                    handler_status = player_object->PlayerGetParameter(player_object,
                                                                       session_object,
                                                                       ((PL_PLAYER_GET_PARAMETER *)payload)->param_type,
                                                                       ((PL_PLAYER_GET_PARAMETER *)payload)->parameter);
                }
                if (msg->mailbox)
                {
                    PL_PLAYER_GET_PARAMETER_RESPONSE return_payload;

                    return_payload.player_handle = player_handle;
                    return_payload.session_handle = session_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_PARAMETER_RESPONSE,
                                   msg->mb_count);
                }

                break;
            }
            case PLAYER_EV_SESSION_CREATE:
            {
                player_handle = ((PL_PLAYER_SESSION_CREATE *)payload)->player_handle;
                session_handle = ((PL_PLAYER_SESSION_CREATE *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerSessionCreate != NULL))
                {
                    if(player_object->PlayerSessionCreate(player_object,
                                                          session_object,
                                                          ((PL_PLAYER_SESSION_CREATE *)payload)->info) != OK)
                    {
                        /* Destroy session */
                        player_object->PlayerReleaseSessionObject(player_object, session_object);
                    }
                    else
                    {
                        AddSessionDetailsToList(player_object, session_object, (ULONG)INVALID_VOD_XCONN);
                    }
                }
                break;
             }

             case PLAYER_EV_SET_SESSION_PARAMS:
                {
                    STATUS handler_status = NOT_OK;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerTask", "-PLAYER_EV_SET_SESSION_PARAMS "));

                    player_handle = ((PL_PLAYER_SET_SESSION_PARAMETER *)payload)->player_handle;
                    session_handle = ((PL_PLAYER_SET_SESSION_PARAMETER *)payload)->session_handle;

                    if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                        (OK == VerifySessionHandle(player_handle, session_handle)) &&
                        (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                        (player_object->PlayerSetSessionParams != NULL))
                    {

                        handler_status = player_object->PlayerSetSessionParams(player_object,session_object,
                                                                           ((PL_PLAYER_SET_SESSION_PARAMETER *)payload)->param_type,
                                                                           ((PL_PLAYER_SET_SESSION_PARAMETER *)payload)->parameter);
                    }
                    if (msg->mailbox)
                    {
                        PL_PLAYER_SET_SESSION_PARAMETER_RESPONSE return_payload;
                        return_payload.player_handle = player_handle;
                        return_payload.session_handle = session_handle;
                        return_payload.status = handler_status;
                        OSSyncResponse(&return_payload,
                                       sizeof(return_payload),
                                       msg->mailbox,
                                       PLAYER_TASK,
                                       0,
                                       PLAYER_EV_SET_SESSION_PARAMS_RESPONSE,
                                       msg->mb_count);
                    }
                }
                break;

            case PLAYER_EV_SESSION_CREATE_AND_START:
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerTask", "-PLAYER_EV_SESSION_CREATE_AND_START "));
                player_handle = ((PL_PLAYER_SESSION_CREATE_AND_START*)payload)->player_handle;
                session_handle = ((PL_PLAYER_SESSION_CREATE_AND_START *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerSessionCreateAndStart  != NULL))
                {
                             PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayerTask", "-PlayerSessionCreateAndStart != NULL "));
                    if(player_object->PlayerSessionCreateAndStart(player_object,session_object) != OK)
                    {
                        /* Destroy session */
                        player_object->PlayerReleaseSessionObject(player_object, session_object);
                    }
                    else
                    {
                        AddSessionDetailsToList(player_object, session_object, (ULONG)INVALID_VOD_XCONN);
                    }
                }
                break;
            }

            case PLAYER_EV_START_PLAY:
            {
                player_handle = ((PL_PLAYER_START_PLAY *)payload)->player_handle;
                session_handle = ((PL_PLAYER_START_PLAY *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerStartPlay != NULL))
                {
                    player_object->PlayerStartPlay(player_object,
                                                   session_object,
                                                   ((PL_PLAYER_START_PLAY *)payload)->ev_ref,
                                                   ((PL_PLAYER_START_PLAY *)payload)->start_pos,
                                                   ((PL_PLAYER_START_PLAY *)payload)->stop_pos,
                                                   ((PL_PLAYER_START_PLAY *)payload)->content_url,
                                                   ((PL_PLAYER_START_PLAY *)payload)->content_url_length,
                                                   ((PL_PLAYER_START_PLAY *)payload)->speed_num,
                                                   ((PL_PLAYER_START_PLAY *)payload)->speed_den,
                                                   ((PL_PLAYER_START_PLAY *)payload)->play_params);
                    }
                break;
            }

            case PLAYER_EV_SET_POSITION:
            {
                player_handle = ((PL_PLAYER_SET_POSITION *)payload)->player_handle;
                session_handle = ((PL_PLAYER_SET_POSITION *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerSetPosition != NULL))
                {
                    player_object->PlayerSetPosition(player_object,
                                                     session_object,
                                                     ((PL_PLAYER_SET_POSITION *)payload)->offset,
                                                     ((PL_PLAYER_SET_POSITION *)payload)->whence,
                                                     0,
                                                     0);
                }
                break;
            }

            case PLAYER_EV_SET_SPEED:
            {
                player_handle = ((PL_PLAYER_SET_SPEED *)payload)->player_handle;
                session_handle = ((PL_PLAYER_SET_SPEED *)payload)->session_handle;
                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerSetSpeed != NULL))
                {
                    player_object->PlayerSetSpeed(player_object,
                                                  session_object,
                                                  ((PL_PLAYER_SET_SPEED *)payload)->speed_numerator,
                                                  ((PL_PLAYER_SET_SPEED *)payload)->speed_denominator,
                                                  ((PL_PLAYER_SET_SPEED *)payload)->position);
                }
                break;
            }

            case PLAYER_EV_GET_POSITION:
            {
                PL_PLAYER_GET_POSITION_RESPONSE return_payload;
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_POSITION *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_POSITION *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetPosition != NULL))
                {
                    /* CQ 793222 Position will be in milliseconds for VOD and current time in EPOCH (seconds since Jan 1st 1970)
                       for TSTV playback */
                    handler_status = player_object->PlayerGetPosition(player_object, session_object, &(return_payload.position));
                }

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_DESTROY_PLAYER *)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_POSITION_RESPONSE,
                                   msg->mb_count);
                }
                break;
            }
            case PLAYER_EV_GET_ERROR:
            {
                PL_PLAYER_GET_ERROR_RESPONSE return_payload;
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_ERROR *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_ERROR *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetError != NULL))
                {
                    handler_status = player_object->PlayerGetError(player_object, session_object, &(return_payload.player_error));
                }

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_GET_ERROR *)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_ERROR_RESPONSE,
                                   msg->mb_count);
                }
                break;
            }

            case PLAYER_EV_GET_SPEED:
            {
                PL_PLAYER_GET_SPEED_RESPONSE return_payload;
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_SPEED *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_SPEED *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetSpeed != NULL))
                {
                    handler_status = player_object->PlayerGetSpeed(player_object, session_object, &(return_payload.speed_num), &(return_payload.speed_den));
                }

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_GET_SPEED *)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_SPEED_RESPONSE,
                                   msg->mb_count);
                }
                break;
            }

            case PLAYER_EV_GET_STREAM_STATUS:
            {
                PL_PLAYER_GET_STREAM_STATUS_RESPONSE return_payload;
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_STREAM_STATUS *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_STREAM_STATUS *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetStreamStatus != NULL))
                {
                    handler_status = player_object->PlayerGetStreamStatus(player_object, session_object, &(return_payload.stream_status));
                }

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_GET_STREAM_STATUS *)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_STREAM_STATUS_RESPONSE,
                                   msg->mb_count);
                }
                break;
            }

            case PLAYER_EV_GET_XCONN:
            {
                PL_PLAYER_GET_XCONN_RESPONSE return_payload;
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_XCONN *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_XCONN *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetStreamStatus != NULL))
                {
                    return_payload.xconn = session_object->xconn;
                    handler_status = OK;
                }

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_GET_XCONN *)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_XCONN_RESPONSE,
                                   msg->mb_count);
                }
                break;
            }

            case PLAYER_EV_STOP_PLAY:
            {
                player_handle = ((PL_PLAYER_STOP_PLAY *)payload)->player_handle;
                session_handle = ((PL_PLAYER_STOP_PLAY *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerStopPlay != NULL))
                {
                    player_object->PlayerStopPlay(player_object, session_object);
                }
                break;
            }

            case PLAYER_EV_SESSION_DESTROY:
            {
                player_handle = ((PL_PLAYER_SESSION_DESTROY *)payload)->player_handle;
                session_handle = ((PL_PLAYER_SESSION_DESTROY *)payload)->session_handle;

                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerSessionDestroy != NULL))
                {
                    player_object->PlayerSessionDestroy(player_object, session_object);
                    if(player_object->player_type != HTTP_PLAYER)
                    {
                    RemoveSessionDetailsFromList(player_object, session_object);
                    }
                }
                break;
            }

            case PLAYER_EV_DESTROY_PLAYER:
            {
                PL_PLAYER_DESTROY_PLAYER_RESPONSE return_payload;

                STATUS handler_status = NOT_OK;

                handler_status = DestroyPlayer(((PL_PLAYER_DESTROY_PLAYER *)payload)->player_handle);

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_DESTROY_PLAYER*)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_DESTROY_PLAYER_RESPONSE,
                                   msg->mb_count);
                }

                break;
            }
            case PLAYER_EV_REGISTER_EVENT_CALLBACK:
            {
                player_handle = ((PL_PLAYER_REGISTER_CLIENT *)payload)->player_handle;
                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (player_object->PlayerRegisterCallback != NULL))
                {
                    PlayerRegisterCallback(player_object,((PL_PLAYER_REGISTER_CLIENT *)payload)->register_client);

                }
                break;
        	}
           case PLAYER_EV_UNREGISTER_EVENT_CALLBACK:
           {
                player_handle = ((PL_PLAYER_REGISTER_CLIENT *)payload)->player_handle;
                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (player_object->PlayerUnRegisterCallback != NULL))
                {
                    PlayerUnRegisterCallback(player_object);
                }
                break;
            }
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
            case PLAYER_EV_OBJECT_HEADER_ACQUIRED:
            case PLAYER_EV_OBJECT_ACQUIRED:
            case PLAYER_EV_OBJECT_NOT_ACQUIRED:
            {
               pload = (GENERIC_PAYLOAD *)payload;

               pload->player_event_handler((void*)pload);

               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "PlayerTask",
                            " Got PLAYER event [0x%x]",task_event ));
               break;

            }

#endif
            case PLAYER_EV_GET_PLAY_STATUS_INFO:
            {
                PL_PLAYER_GET_PLAY_STATUS_INFO_RESPONSE return_payload = {0};
                STATUS handler_status = NOT_OK;

                player_handle = ((PL_PLAYER_GET_PLAY_STATUS_INFO *)payload)->player_handle;
                session_handle = ((PL_PLAYER_GET_PLAY_STATUS_INFO *)payload)->session_handle;
                if ((OK == GetPlayerObjectFromList(player_handle, &player_object)) &&
                    (OK == VerifySessionHandle(player_handle, session_handle)) &&
                    (OK == player_object->PlayerGetSessionObject(player_object, session_handle, &session_object)) &&
                    (player_object->PlayerGetPlayStatusInfo != NULL))
                {
                    handler_status = player_object->PlayerGetPlayStatusInfo(player_object, session_object, &(return_payload.play_status_metadata));
                }

                if (msg->mailbox)
                {
                    return_payload.player_handle = ((PL_PLAYER_GET_STREAM_STATUS *)payload)->player_handle;
                    return_payload.status = handler_status;
                    OSSyncResponse(&return_payload,
                                   sizeof(return_payload),
                                   msg->mailbox,
                                   PLAYER_TASK,
                                   0,
                                   PLAYER_EV_GET_PLAY_STATUS_INFO_RESPONSE,
                                   msg->mb_count);
                }
                break;
            }

            default:
                break;
        }

        OSFreeMsgBuffer(msg);
    }
}

/*******************************************************************************
 *
 *  Function Name : PlayerIpStatusNotifyCB
 *  Description   : Player Callback function which is registered with netutils
 *                  to get the IP status notifications whenever there is a change
 *
 *
 *  Parameters    : NU_INTERFACE_TYPE interface_type - Interface type registered.
 *                  NU_IP_STATUS ip_status - current ip status of the interface
 *
 *  Changes       : f_player_ip_status
 *  Returns       : OK
 *
 *
 ******************************************************************************/

static STATUS PlayerIpStatusNotifyCB(NU_INTERFACE_TYPE interface_type,
                                     NU_IP_STATUS ip_status)
{

    interface_type = interface_type;

    /* Note: !!!!! Do not add any more code in this function as this is called
              by Netutils in the caller's context . If anything else to be done
              Post and event to Player Task    */

    f_player_ip_status = ip_status;


    return OK;

}


/*******************************************************************************
 *
 *  Function Name : Util_IsTimedOut
 *  Description   : A utility function to determine if the time out has
 *                  expired. Slightly expanded to handle the wrap around
 *                  every 11 minutes. Fails for timeout > 20 mins.
 *
 *  Parameters    : start_ticks - the OS tick count when the timeout started
 *                  total_ticks - the length of the timeout in OS ticks
 *
 *  Changes       : Nothing
 *  Returns       : TRUE - the timeout has expired
 *                  FALSE - keep waiting
 *
 ******************************************************************************/
BOOLEAN Util_IsTimedOut(ULONG start_ticks, ULONG total_ticks)
{
    ULONG curr_ticks;       /* Time stamp after receiving of char . */
    ULONG ticks_elapsed;    /* Number of ticks waited so far */

    /*
     * Now check the timeout stuff. The slightly convoluted logic is
     * to handle the case where the OSTimeGet ticks has overflowed.
     * With a 10ms tick, this occurs after 655 seconds = 11 mins !!!
     */
    curr_ticks = OSTimeGet();

    if ( curr_ticks >= start_ticks )
    {
        ticks_elapsed = curr_ticks - start_ticks;
    }
    else
    {
        ticks_elapsed = ( (ULONG)(-1) - start_ticks + curr_ticks );
    }

    if ( ticks_elapsed > total_ticks )
        return TRUE;
    else
        return FALSE;
}

/*******************************************************************************
 *  Function Name : PlayerSubtitleControl
 *  Description   : Controls the subtitle during playback
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object
 *                         PLAYER_SESSION_CLASS *session_object
 *                         PLAYER_SUBTITLE_CONTROL sub_control
 *                  Output: None
 *  Returns       : None
 ******************************************************************************/
void PlayerSubtitleControl(PLAYER_CLASS *player_object,
                           PLAYER_SESSION_CLASS *session_object,
                           PLAYER_SUBTITLE_CONTROL sub_control)
{

   PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "PlayerSubtitleControl",
              "Subtitle Control value is %x", sub_control));

   switch(sub_control)
   {
       case PLAYER_SUBTITLE_ENABLE:
       case PLAYER_SUBTITLE_RESUME:
           ResumeSubtitles();
           break;
       case PLAYER_SUBTITLE_DISABLE:
       case PLAYER_SUBTITLE_SUSPEND:
           SuspendSubtitles();
           break;
       default:
           break;

   }
}

/*******************************************************************************
 *  Function Name : UpdatePlayerInfotoAMS
 *  Description   : Function to pass details of VOD stream status.
 *
 *  Parameters    : Input:
 *                         PLAYER_STREAM_STATUS mode,ULONG xconn
 *                  Output: None
 *  Returns       : None
 ******************************************************************************/
void UpdatePlayerInfotoAMS(PLAYER_STREAM_STATUS  mode, ULONG   xconn )
{
     ULONG  asset_program_id = 0;   /* Get this from PLAYER_PARAMETER after merging from IP ZAPPER VOD. */
     ULONG  content_type = 0; /* trailer/feature – This is currently present only in core 4_0*/

    AMSMGR_GenerateVODStreamStatus((USHORT)mode, asset_program_id, content_type, xconn);
}


#ifdef ENABLE_HTTP_PLAYER
/*******************************************************************************
 *
 *  Function Name : ConvertSHIMErrCodetoPlayerErrCode
 *  Description   : Converts SHIM Error codes to HTTP Player related error code
 *                  to pass to EPGE.
 *
 *  Parameters    : SHIM_MS_STATUS status
 *                  USHORT *player_error
 *  Changes       : USHORT *player_error
 *  Returns       : Nil
 *
 ******************************************************************************/
void ConvertSHIMErrCodetoPlayerErrCode(SHIM_MS_STATUS status,
                                       USHORT *player_error)
{

   PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "ConvertSHIMErrCodetoPlayerErrCode()",
               " START - Error From SHIM = %d" , status));

   if ( NULL != player_error )
   {
        switch (status)
        {
          case SHIM_MS_STATUS_OK:
               *player_error = IP_PLAYER_HTTP_OK;
               break;

          case SHIM_MS_STATUS_NETWORK_TIMED_OUT:
               *player_error = IP_PLAYER_HTTP_REQUEST_TIMED_OUT;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
               *player_error = IP_PLAYER_HTTP_BAD_SYNTAX;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
               *player_error = IP_PLAYER_HTTP_PROTO_NOT_SUPPORTED;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
               *player_error = IP_PLAYER_HTTP_CONNECTION_FAILED;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
               *player_error = IP_PLAYER_HTTP_CONTENT_NOT_FOUND ;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
               *player_error = IP_PLAYER_HTTP_INVALID_URL;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
               *player_error = IP_PLAYER_HTTP_OBJECT_REDIRECTED;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_INTERNAL:
               *player_error = IP_PLAYER_HTTP_INTERNAL_ERROR;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
               *player_error = IP_PLAYER_HTTP_SERVER_ERROR;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
               *player_error = IP_PLAYER_HTTP_NETWORK_DOWN;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
               *player_error = IP_PLAYER_HTTP_CONNECTION_REFUSED;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
               *player_error = IP_PLAYER_HTTP_ACCESS_FORBIDDEN;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
               *player_error = IP_PLAYER_HTTP_NAME_LOOKUP_FAILED;
               break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
               *player_error = IP_PLAYER_HTTP_CONTENT_GONE;
               break;

          case SHIM_MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM:
          case SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR:
          case SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR:
              *player_error = IP_PLAYER_DRM_CONTENT_DECRYPTION_FAILED;
              break;

          case SHIM_MS_STATUS_AVCU_CONTENT_READ_DISK_ERROR:
                *player_error = IP_PLAYER_DISK_ERROR;
                break;

          case SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_CONTEXT:
          case SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE:
          case SHIM_MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
                *player_error = IP_PLAYER_INTERNAL_API_FAILURE;
                break;

          case SHIM_MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
          case SHIM_MS_STATUS_NOT_ALLOWED:
          case SHIM_MS_STATUS_OS_ERROR:
          case SHIM_MS_STATUS_UNSUPPORTED_SPEED:
          case SHIM_MS_STATUS_POSITION_OUT_OF_BOUNDS:
          case SHIM_MS_STATUS_SET_SPEED_POSITION_ERROR:
          case SHIM_MS_STATUS_TRICK_MODE_ERROR:
          case SHIM_MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
          case SHIM_MS_STATUS_DECODERS_ERROR:
          case SHIM_MS_STATUS_ES_FILTER_ERROR:
          case SHIM_MS_STATUS_DEMUX_INPUT_ERROR:
          case SHIM_MS_STATUS_DEMUX_OUTPUT_ERROR:
          case SHIM_MS_STATUS_DEMUX_REMUX_ERROR:
          case SHIM_MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
          case SHIM_MS_STATUS_FILE_ERROR:
          case SHIM_MS_STATUS_FILE_READ_ERROR:
          case SHIM_MS_STATUS_FILE_WRITE_ERROR:
          case SHIM_MS_STATUS_NO_SPACE_ON_DISK:
          case SHIM_MS_STATUS_BUFFER_ERROR:
          case SHIM_MS_STATUS_NETWORK_ERROR:
          case SHIM_MS_STATUS_NETWORK_RESET:
          case SHIM_MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
          case SHIM_MS_STATUS_NETWORK_IP_USER_ABORT:
          case SHIM_MS_STATUS_NETWORK_IP_ERR_NO_DATA:
          case SHIM_MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
          case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
          case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
          case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
          case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
          case SHIM_MS_STATUS_RESOLVE_DEVICE_ERROR:
          case SHIM_MS_STATUS_MDI_ERROR:
          case SHIM_MS_STATUS_CA_RANGE_ERROR:
          case SHIM_MS_STATUS_ERROR:
          case SHIM_MS_STATUS_INVALID_ITEM:
          case SHIM_MS_STATUS_NO_MEMORY:
          case SHIM_MS_STATUS_NO_PECM:
          case SHIM_MS_STATUS_NOT_IMPLEMENTED:
          case SHIM_MS_STATUS_FATAL_ERROR:
          case SHIM_MS_STATUS_LAST:
               *player_error = IP_PLAYER_HTTP_ERROR_UNKNOWN;
               break;

        default:
               *player_error =  IP_PLAYER_HTTP_ERROR_UNKNOWN;
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertSHIMErrCodetoPlayerErrCode()", "Unknown error code from SHIM"));

        }
            PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "ConvertSHIMErrCodetoPlayerErrCode()",
                        "Error From SHIM = %d , Player error = %x" ,
                         status,
                        *player_error));
    }
    else
    {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertSHIMErrCodetoPlayerErrCode()", "Player error"));
    }
}

#endif /* ENABLE_HTTP_PLAYER */

/* CQ899404 */
/*******************************************************************************
 *
 *  Function Name : GetStbMacAddress
 *  Description   : Returns the MAC address of the STB as a plain hex string or in IEE 802 format
 *                       Example of Plain hex string is D8D385BB4018,
 *                       IEE 802 format is D8:D3:85:BB:40:18
 *
 *  Parameters    : INPUT:     MAC_ADDRESS_FORMAT format
 *                         OUTPUT:  UBYTE *stb_mac_address, contains MAC address and
 *                                        it should be long enough to hold MAC address mentioned above
 *  Changes       :
 *  Returns       : OK - Success
 *                  NOT_OK - Failure to retrieve MAC address.
 *
 ******************************************************************************/
STATUS GetStbMacAddress(UBYTE *stb_mac_address, MAC_ADDRESS_FORMAT format)
{
    STATUS status = OK;
    UBYTE mac_address[MAC_ADDR_SIZE+1] = {0};
    UBYTE count_mac = 0;

    if(OK == GetEthernetMacAddress(mac_address))
    {
        switch(format)
        {
            case PLAIN_TEXT_FORMAT:
                for(; count_mac < MAC_ADDR_SIZE; count_mac++)
                {
                    sprintf((char *)&stb_mac_address[count_mac*2],
                                  (const char*)"%02x",mac_address[count_mac]);
                }

                break;

            case IEEE_802_FORMAT:
                sprintf((char*)stb_mac_address,
                        "%02x:%02x:%02x:%02x:%02x:%02x",
                        mac_address[0],
                        mac_address[1],
                        mac_address[2],
                        mac_address[3],
                        mac_address[4],
                        mac_address[5]);
                break;

            default:
                status = NOT_OK;
                break;

        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/* ULive01284910 */
/*******************************************************************************
 *
 *  Function Name : IsSameSpeedInSameState
 *  Description   : Checks if input speed is same as maintained in player, when stream state is
 *                       either STREAM_PLAY/PAUSED/REWIND/FF
 *
 *  Parameters    : INPUT: PLAYER_CLASS *player_object
 *                                 PLAYER_SESSION_CLASS *session_object
 *                     SHORT speed_numerator
 *
 *  Changes       : None
 *  Returns       : TRUE - if same speed
 *                          FALSE - if different speed
 *
 ******************************************************************************/
BOOLEAN IsSameSpeedInSameState(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, SHORT speed_numerator)
{
    SHORT speed_num ;
    USHORT speed_denom ;
    PLAYER_STREAM_STATUS stream_status;
    BOOLEAN same_speed_in_same_state = FALSE ;

    stream_status = session_object->stream_status;
    PlayerGetSpeed(player_object,session_object,&speed_num,&speed_denom);

    if( ((stream_status == STREAM_PLAY) ||
        (stream_status == STREAM_PAUSED)||
        (stream_status == STREAM_REWIND)||
        (stream_status == STREAM_FF)) && (speed_num == speed_numerator) )
    {
        same_speed_in_same_state = TRUE ;
    }

    return same_speed_in_same_state ;
}

/* ULive01284910 */
/*******************************************************************************
 *
 *  Function Name : PostSetSpeedSuccess
 *  Description   : Post set speed success event to APP_TASK
 *
 *  Parameters    : INPUT: PLAYER_CLASS *player_object
 *                                 PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void PostSetSpeedSuccess(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    PL_PLAYER_SET_SPEED_SUCCESS pl_success;

    pl_success.player_handle = player_object->player_handle;
    pl_success.session_handle = session_object->session_handle;
    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_SUCCESS);
}

#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
void InitPlayerXML(void)
{
    PLAYER_XML_CreateContext();

}
#endif

