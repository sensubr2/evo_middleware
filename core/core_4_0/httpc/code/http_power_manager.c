/* General includes */
#include <ctype.h>
#include <string.h>
#include "type.h"
/* API includes */
/* ANSI includes */

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apixdbg.h"


#include "SocketClass.h"
#include "http_socket.h"


/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */

#include "mem_obj.h"
#include "http_resp_export.h"

#include "http_session_internal.h"

#include "apitype.h"
#include "apixdbg.h"
#include "http_session_export.h"
#include "http_defines.h"
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif
#include "http_power_manager.h"
#include "httpcint.h"
#include "httpresponseprocessor_export.h"


/*! \brief  Constant table mapping the close socket function pointer,
  based on the session state */
const HTTP_CLOSE_SOCKET_FNPTR closeSocketsSessionStateAction[] =
{
    /* Maintain the order as per the enum SESSION_STATE */

    CloseSocketsDisconnectedState,      /* DISCONNECTED state */
    CloseSocketsDefaultAction,          /* SENDING_REQUEST */
    CloseSocketsDefaultAction,          /* AWAITING_RESPONSE */
    CloseSocketsDefaultAction,          /* OBJECT_LENGTH_KNOWN */
    CloseSocketsDefaultAction,          /* READING_OBJECT */
    CloseSocketsDefaultAction,          /* READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY */
    CloseSocketsDefaultAction,          /* READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY */
    CloseSocketsDefaultAction,          /* OBJECT_LENGTH_ACQUIRED */
    CloseSocktesIdleState               /* IDLE */
};


/****************************************************************************
 *
 *  Function Name : CloseSocketsSendingRequestState
 *  Description   : Http socket session closure in SENDING_REQUEST state.
 *                      As of now, even for the states AWAITING_RESPONSE, OBJECT_LENGTH_KNOWN,
 *                      READING_OBJECT, READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY and
 *                      READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY, the same function handles the
 *                      socket closure.
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

static void CloseSocketsDefaultAction(HTTP_SESSION *HttpSession)
{
    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "-> CloseSocketsSendingRequestState",
                "Entry"));

    SendResult(HttpSession, HTT_IP_NETWORK_DOWN);
    CloseCurrentSession(HttpSession);

    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "<- CloseSocketsSendingRequestState",
                "Exit"));
}

/****************************************************************************
 *
 *  Function Name : CloseSocktesIdleState
 *  Description   : Http socket session closure in IDLE state.
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

static void CloseSocktesIdleState(HTTP_SESSION *HttpSession)
{
    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "-> CloseSocktesIdleState",
                "Entry"));

    CloseCurrentSession(HttpSession);

    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "<- CloseSocktesIdleState",
                "Exit"));
}


/****************************************************************************
 *
 *  Function Name : CloseSocketsDisconnectedState
 *  Description   : Http socket session closure in DISCONNECTED state
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

static void CloseSocketsDisconnectedState(HTTP_SESSION *HttpSession)
{
    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "-> CloseSocketsDisconnectedState",
                "Entry"));

    /* Nothing needs to be done in DISCONNECTED state */
    HttpSession = HttpSession; /* lint */

    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "<- CloseSocketsDisconnectedState",
                "Exit"));
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : HttpPowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *
 *  Parameters    : power_state
 *
 *  Changes       : None
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
STATUS HttpPowerMgrCB(POWER_STATES power_state)
{
    STATUS status = OK;

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "-> HttpPowerMgrCB",
                "Entry"));

    if ((STANDBY_TO_SHUTDOWN == power_state) || (STANDBY_TO_SUSPEND == power_state))
    {
        ULONG return_event = 0;
        HTTP_PL_SYNC_RETURN return_payload;

        status = OSQEasyPostSyncTimeout(NULL,
                0,
                HTT_EV_QUEUE,
                OSGetTaskID(),
                HTT_TASK,
                HTTP_EV_CLOSE_SOCKETS,
                &return_event,
                &return_payload,
                sizeof(HTTP_PL_SYNC_RETURN),
                OS_NO_TIMEOUT);

        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "HttpPowerMgrCB",
                    "status = %d", status));

        if(OK == status)
        {
            status = return_payload.status;
        }
    }

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "<- HttpPowerMgrCB",
                "Exit ret_val = %d", status));

    return status;
}
#endif

STRATEGY_RET_STATUS CloseAllClientsSocketsIfSessionStateIsValid(HTTP_SESSION *HttpSession, void *args)
{
    if(VALID_SOCKET_SESSION_STATE(HttpSession->state))
    {
        (closeSocketsSessionStateAction[HttpSession->state])(HttpSession);
    }

    return CONTINUE;
}

/****************************************************************************
 *
 *  Function Name : CloseAllClientsSockets
 *  Description   : Http socket session closure in SENDING_REQUEST state.
 *                      As of now, even for the states AWAITING_RESPONSE, OBJECT_LENGTH_KNOWN,
 *                      READING_OBJECT, READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY and
 *                      READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY, the same function handles the
 *                      socket closure.
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *  Output Params : none
 *  Changes       :
 *  Returns       : return OK once the sockets are closed.
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
STATUS CloseAllClientsSockets(void)
{

    IterateThroughSocketSessionsTo(CloseAllClientsSocketsIfSessionStateIsValid, NULL);

    return OK;
}

/******************************************************************************
 *
 *  Function Name : CloseAllSocketsOfClient
 *
 *  Description   : All open sockets for this client are closed and a failure
 *                  response is sent to OFS depending on the session state.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : none
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
void CloseAllSocketsOfClient(HTTP_PL_CLOSE_COMM_LINK *payload)
{
    IterateThroughSocketSessionsTo(CloseSocketAndNotifyClientStrategy, (void *)payload);
}

 STRATEGY_RET_STATUS CloseSocketAndNotifyClientStrategy(HTTP_SESSION *current_session,
        void *comm_link_payload)
{
    CloseSessionAndNotifyClient(current_session, (HTTP_PL_CLOSE_COMM_LINK *)comm_link_payload);
    return CONTINUE;
}

/****************************************************************************
 *
 *  Function Name : ActionHttpCloseSockets
 *  Description   : Handles the event HTTP_EV_CLOSE_SOCKETS.
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
void ActionHttpCloseSockets(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{

    HTTP_PL_SYNC_RETURN sync_return;

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "-> ActionHttpPassiveStandby",
                "Entry"));

    sync_return.status = CloseAllClientsSockets();

    OSSyncResponse(&sync_return, sizeof(sync_return), mailbox, HTT_TASK, 0, HTTP_EV_SYNC_RETURN, mailbox_count);

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "<- ActionHttpPassiveStandby",
                "Exit sync_return.status=%d", sync_return.status));

}



/*******************************************************************************
 *
 *  Function Name : RegisterHttpCbWithPowerMgr
 *  Description   : This fuction registers Http callback with power manager for standby notification
 *
 *  Input Params  : None
 *  Output Params : None
 *  Returns       : None
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
void RegisterHttpCbWithPowerMgr(void)
{
#ifdef POWER_MGR_SUPPORT
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "-> isterHttpCbWithPowerMgr",
                "Entry"));
    /* Register with Power manger for standby notification */
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_HTTP, HttpPowerMgrCB))
    {
        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "RegisterHttpCbWithPowerMgr",
                    "PowerManager_CoreInternalRegisterCallback registration failed !!! "));
    }
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "<- isterHttpCbWithPowerMgr",
                "Exit"));
#endif
}

