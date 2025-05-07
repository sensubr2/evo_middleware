/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

/* ANSI includes */
#include "type.h"

#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"


/* Component Includes */
#include "coredbg.h"
#include "svm_remote_device.h"
#include "svm_client.h"

#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_session.h"
#include "hnsm_srv_cm.h"
#include "hnsm_srv_avt.h"
#include "hnsm_log.h"


#define IS_CONNECTION_COMPLETE_ALLOWED(state)   (state == E_HNSMS_SESSION_STATE_STOPPED)

/*
*  ! static function
*/
/*
static void HNSMS_SendActionResultsForSimpleAsynchActions(_HNSM_IN_ const HNSMS_Session *session,
                                                          _HNSM_IN_ HNSM_XML_ActionType action_type,
                                                          _HNSM_IN_ ULONG key,
                                                          _HNSM_IN_ LONG error_code,
                                                          _HNSM_IN_ BYTE *error_text);

static HNSM_INT_STATUS HNSMS_FindAsyncData(_HNSM_IN_ const HNSMS_Session *pSession,
                                           _HNSM_IN_ HNSM_XML_ActionType action_type,
                                           _HNSM_IN_ ULONG key,
                                           _HNSM_OUT_ HNSMS_SRV_AsyncActionData **ppActionData,
                                           _HNSM_OUT_ HNSMS_LIST_NODE **ppNode);

static void HNSMS_SrvSendErrResult (_HNSM_IN_ const HNSMS_Session *p_session,
                                    _HNSM_IN_ const HNSMS_SRV_AsyncActionData* p_query_data,
                                    _HNSM_IN_ HNSMS_LIST_NODE *pNode,
                                    _HNSM_OUT_ LONG error_code,
                                    _HNSM_OUT_ BYTE *error_text);

static void HNSMS_FailPendingActionRequests(_HNSM_IN_ const HNSMS_Session *pSession);
*/

/*Extern declarations*/
extern STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext);

/****************************************************************************
*
*  Function Name:  HNSMS_GetNewUniqueConnectionID
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static LONG HNSMS_GetNewUniqueConnectionID(void)
{
    static LONG f_unique_connection_id = 0u;

    f_unique_connection_id++;

    if (f_unique_connection_id > 0xffffff)
    {
        f_unique_connection_id = 1u;
    }
    return f_unique_connection_id;
}

/****************************************************************************
*
*  Function Name:  HNSMS_IsSessionAllowedOnClient
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static BOOLEAN HNSMS_IsSessionAllowedOnClient(_HNSM_IN_ UBYTE * client_id)
{
    HNSMS_ClientDeviceUdnInfo* p_client_udn_info = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_IsSessionAllowedOnClient"));

    if(NULL == (p_client_udn_info = HNSMS_GetclientDeviceByUdn(client_id)))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
            "Client UDN info doesnot exist for UDN [%s]; This is a new client",
            client_id));
        return TRUE;
    }
    else
    {
        if(p_client_udn_info->num_of_active_sessions > HNSMS_MAX_NUM_SESSIONS_PER_CLIENT)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                        "Max number of sessions supported on this IPCLIENT [%d]; EXCEEDED",
                        HNSMS_MAX_NUM_SESSIONS_PER_CLIENT));

            return FALSE;
        }
        else
        {
            return TRUE;
        }
    }

}

/****************************************************************************
*
*  Function Name:  HNSMS_PrepareForConnection
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_CM_PrepareForConnection(_HNSM_IN_   const HNSM_XML_Action *action_request,
                                _HNSM_OUT_  HNSM_XML_Results *action_response,
                                _HNSM_OUT_  LONG *error_code,
                                _HNSM_OUT_  BYTE **error_text)
{
    HNSMS_Session   *HnsmSession = NULL;
    STATUS status = NOT_OK;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    ULONG client_id;
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE_ID client_dev_id;
    SVM_REMOTE_DEVICE new_remote_device = { "0", "0.0.0.0" };
    LONG Connection_ID;

    HNSM_DECLARE_FUNCTION(("HNSMS_CM_PrepareForConnection"));

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 1", "Received PrepareForConnection request from IPC"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Prepareforconenction request received for client udn[%s]",
                    action_request->params.cm_prepare.PeerConnectionManager));

    do
    {
        if(FALSE == HNSMS_IsSessionAllowedOnClient((UBYTE*)action_request->params.cm_prepare.PeerConnectionManager))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                           "Session Not Allowed on this client client udn[%s]",
                           action_request->params.cm_prepare.PeerConnectionManager));

            /*TODO: Check what error code you want to put; put internal error as of now*/
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
            break;
        }

        if (NULL == (HnsmSession = HNSMS_AllocateNewSession()))
        {
           HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Allocate Session Failed client udn[%s]",
                          action_request->params.cm_prepare.PeerConnectionManager));
           HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_CM_708_CONNECTION_TABLE_OVERFLOW, error_code, error_text);
           break;
        }

        Connection_ID = HNSMS_GetNewUniqueConnectionID();

        if(HNSM_INT_STATUS_NOT_OK == HNSMS_SessionInitialize(HnsmSession, Connection_ID))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SessionInitialize failed Connection_ID %d",
                           Connection_ID));
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_CM_708_CONNECTION_TABLE_OVERFLOW, error_code, error_text);
            break;
        }

        /*This sesison is for live streaming to IPC*/
        HNSMS_SetSessionInfo(HnsmSession, E_HNSMS_SESSION_INFO_VERTICAL_DEV);

        if (HNSMS_UDN_ID_ILLEGAL == (HnsmSession->udn_id = HNSMS_GetUdnId((UBYTE*)action_request->params.cm_prepare.PeerConnectionManager)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Get Udn Failed client udn[%s]",
                           action_request->params.cm_prepare.PeerConnectionManager));
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_CM_710_MGW_MAX_CONNECTIONS_REACHED, error_code, error_text);
            break;
        }

        /* set time out timer */
        HNSMS_UtilTimeOut_setAlarm(HnsmSession, HNSMS_SESSION_STOP_TIMEOUT);

        /* fill the response object */
        action_response->params.cm_prepare_res.ConnectionID   = HnsmSession->ConnectionID;
        action_response->params.cm_prepare_res.AVTransportID  = HnsmSession->AVTransportID;
        action_response->params.cm_prepare_res.RcsID          = -1;

        if (OK != (status = SVM_ClientGetFreeSlot(SVM_CLIENT_INFO_TYPE_VERTICAL_DEVICE_INFO, &client_id)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_ClientGetFreeSlot failed ConnectionID %d status %d",
                            HnsmSession->ConnectionID,
                            status ));
            break;
        }

        HnsmSession->client_id = client_id;

        strcpy(new_remote_device.dev_name,(char *)action_request->params.cm_prepare.PeerConnectionManager);
        if (OK != (status = SVM_AddRemoteDevice(&new_remote_device, &client_dev_id)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SVM_AddRemoteDevice failed ConnectionID %d status %d",
                            HnsmSession->ConnectionID,
                            status));
            break;
        }

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        client_params.params.remote_device_id = client_dev_id;
        if (OK != (status = SVM_ClientSetInfo(client_id, &client_params)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_ClientSetInfo failed ConnectionID %d status %d client_id %d",
                            HnsmSession->ConnectionID,
                            status,
                            client_id));
            break;
        }

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_CM_ID;
        client_params.params.cm_id = HnsmSession->ConnectionID;
        if (OK != (status = SVM_ClientSetInfo(client_id, &client_params)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_ClientSetInfo failed ConnectionID %d status %d client_id %d",
                            HnsmSession->ConnectionID,
                            status,
                            client_id));
            break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "PREPARE FOR CONNECTION SUCCESFULL udn_id %d ConnectionId: %d"
                        " AVTransportID:%d context_id %d",
                        HnsmSession->udn_id,
                        action_response->params.cm_prepare_res.ConnectionID,
                        action_response->params.cm_prepare_res.AVTransportID,
                        HnsmSession->context_id));

        HNSMS_UpdateSessionState(HnsmSession, E_HNSMS_SESSION_STATE_PREPARED);
        hnsm_status = HNSM_INT_STATUS_OK;

    }while(0);

    if ((HNSM_INT_STATUS_NOT_OK == hnsm_status) && (*error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "problem in prepareforconnection processing"));
        if (*error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Setting E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR Error Code"));
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, error_code, error_text);
        }
        if(HnsmSession)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Freeing up the session"));
            HNSMS_SessionFree(HnsmSession);
        }
    }

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_ProcessPendingRequestsForClient
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_ProcessPendingRequestsForClient(ULONG client_udn_id)
{
    HNSMS_Session *pSession = NULL;
    LONG error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    BYTE *error_text = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_ProcessPendingRequestsForClient"));

    if(NULL == (pSession = HNSMS_SessionGetPendingSessionByClientUDNID(client_udn_id)))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
            "There is no pending streaming request for this client UDN ID:[%d]",
            client_udn_id));
    }
    else
    {
        HNSMS_Process_AVT_Play(pSession, &error_code, &error_text);
    }

}

/****************************************************************************
*
*  Function Name:  HNSMS_CM_ConnectionComplete
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_CM_ConnectionComplete(_HNSM_IN_ const LONG ConnectionID,
                   _HNSM_OUT_ LONG *error_code,
                   _HNSM_OUT_ BYTE **error_text)
{
    HNSMS_Session *session = NULL;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_CM_ConnectionComplete"));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "ConnectionId: %d", ConnectionID));

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 10", "Received Connection Complete request from IPC ConnectionID %u", ConnectionID));

    do
    {
        session = HNSMS_SessionGetByConnectionID(ConnectionID);
        if (session ==NULL)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_CM_706_INVALID_CONNECTION_REFERENCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session not exist %d", ConnectionID));
            break;
        }

        if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT ||
            session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_718_INVALID_INSTANCE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Timeout Happened ConnectionID %d", ConnectionID));
            break;
        }

        if (!IS_CONNECTION_COMPLETE_ALLOWED(session->hnsms_session_state))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_AVT_701_TRANSITION_NOT_AVAILABLE, error_code, error_text);
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Session state is invalid  Current state [%d]", session->hnsms_session_state));
            break;
        }

        status = HNSMS_ConnectionComplete(session);

    }while(0);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return status %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

HNSM_INT_STATUS HNSMS_ConnectionComplete(HNSMS_Session *session)
{
    ULONG client_udn_id = HNSMS_UDN_ID_ILLEGAL;
    HNSM_DECLARE_FUNCTION(("HNSMS_ConnectionComplete"));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "connection ID [%d]", session->ConnectionID ));

    /*Capture thr client UDN id for whcih session is freeed*/
    client_udn_id = session->udn_id;

    /*Free all the resources and then session */
    HNSMS_SessionFree(session);

    HNSMS_ProcessPendingRequestsForClient(client_udn_id);

    return HNSM_INT_STATUS_OK;
}


#if 0 //commented as not in use, & PC lint is giving warning
/****************************************************************************
*
*  Function Name:  HNSMS_FailPendingActionRequests
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
  static void HNSMS_FailPendingActionRequests(_HNSM_IN_ const HNSMS_Session *pSession)
   {
      HNSMS_LIST_NODE *pCurrentNode = NULL;
      HNSMS_LIST_NODE *pNextNode = NULL;/* we need the next node since HNSMS_SrvSendErrResult is deleting the current node*/
      HNSMS_SRV_AsyncActionData *pTempActionData = NULL;
      LONG error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
      BYTE *error_text = NULL;
      bool is_connection_complete_found = false;

      HNSM_DECLARE_FUNCTION(("HNSMS_SrvFailPendingActionRequests"));

      HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, &error_code, &error_text);

      pCurrentNode = HNSMS_LIST_GetHead (pSession->qAsync_action_list);

      while(IS_HNSM_PARAM_NOT_NULL(pCurrentNode))
      {
          pTempActionData = (HNSMS_SRV_AsyncActionData*)(pCurrentNode->data);
          pNextNode = HNSMS_LIST_GetNext (pCurrentNode);
          /* we do not want to send an error on the connection complete. if there is
                     a connection complete in the queue we want to send it the last */
          if (pTempActionData->action_type == HNSM_XML_ActionType_CM_ConnectionComplete)
          {
              is_connection_complete_found = true ;
          }
          else
          {
              HNSMS_SrvSendErrResult (pSession, pTempActionData, pCurrentNode, error_code,error_text);
          }
          pCurrentNode = pNextNode;
      } /* while */

      /*now send the connection complete response (if found)*/
      if (is_connection_complete_found)
      {
           HNSMS_SendActionResultsForSimpleAsynchActions(pSession, HNSM_XML_ActionType_CM_ConnectionComplete,
           pSession->player_session_handle, SSM_UPNP_SOAP_E_ACTION_SUCCESS,NULL);
      }

 }

/****************************************************************************
*
*  Function Name:  HNSMS_SendActionResultsForSimpleAsynchActions
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_SendActionResultsForSimpleAsynchActions(_HNSM_IN_ const HNSMS_Session *session,
                                                                           _HNSM_IN_ HNSM_XML_ActionType action_type,
                                                                           _HNSM_IN_ ULONG key,
                                                                           _HNSM_IN_ LONG error_code,
                                                                           _HNSM_IN_ BYTE *error_text)
{
    HNSM_XML_Results action_response;
    HNSMS_SRV_AsyncActionData* queryData = NULL;
    HNSMS_LIST_NODE *pNode = NULL;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_SrvSendActionResultsForSimpleAsynchActions"));

    /*We need to find the node in the qAsync_action_list for this asynch action,
     retrieve its parameters and call the SSM_UPNP to send the xml results doc we create.*/
    if (HNSM_INT_STATUS_OK == (status = HNSMS_FindAsyncData(session,action_type ,key ,&queryData,&pNode)) )
    {
        action_response.action_type = queryData->action_type;

        /* generate the response */
        if (HNSM_INT_STATUS_OK == (status = HNSM_XML_ActionRes_GenerateNode(queryData->action_result,
            &action_response) ))
        {


            status = SSM_UPNP_Device_ServiceActionResults(HNSMS_GetServiceHandle(E_UPNP_SERVICE_TYPE_AVT),
                                                  (char *)HNSM_XML_ActionType2Str(queryData->action_type),
                                                  queryData->action_request,
                                                  queryData->action_result,
                                                  (int32_t *)((error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS) ? NULL : &error_code),
                                                  (char **)((error_text == NULL) ? NULL : &error_text),
                                                  (void *)queryData->cookie);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SSM_UPNP_Device_ServiceActionResults %d ", status));
        }
    }

    if (IS_HNSM_PARAM_NOT_NULL(pNode))
    {
        status = HNSMS_LIST_FreeNode(session->qAsync_action_list, pNode);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SSM_UPNP_Device_ServiceActionResults %d ", status));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"EXIT  %d ", status));

}

/****************************************************************************
*
*  Function Name:  HNSMS_FindAsyncData
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
  static HNSM_INT_STATUS HNSMS_FindAsyncData(_HNSM_IN_ const HNSMS_Session *pSession,
         _HNSM_IN_ HNSM_XML_ActionType action_type,
         _HNSM_IN_ ULONG key,
         _HNSM_OUT_ HNSMS_SRV_AsyncActionData **ppActionData,
         _HNSM_OUT_ HNSMS_LIST_NODE **ppNode)
 {
      HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
      HNSMS_LIST_NODE *pTempNode = NULL;
      HNSMS_SRV_AsyncActionData *pTempActionData = NULL;

      HNSM_DECLARE_FUNCTION(("HNSMS_SrvFindAsyncData"));

      pTempNode = HNSMS_LIST_GetHead (pSession->qAsync_action_list);
      while (IS_HNSM_PARAM_NOT_NULL(pTempNode))
      {
          pTempActionData = (HNSMS_SRV_AsyncActionData*)(pTempNode->data);
          switch (action_type)
          {
              case HNSM_XML_ActionTypeUndef:
              case HNSM_XML_ActionType_CM_PrepareForConnection:
              case HNSM_XML_ActionType_AVT_SetSpeed:
              case HNSM_XML_ActionType_AVT_SetPosition:
              case HNSM_XML_ActionType_AVT_Play:
              case HNSM_XML_ActionType_AVT_Seek:
              case HNSM_XML_ActionType_AVT_Stop:
              case HNSM_XML_ActionType_AVT_SetDisplayTarget:
              case HNSM_XML_ActionType_AVT_SetKeepAlive:
              case HNSM_XML_ActionType_AVT_SetAVTransportURI:
              case HNSM_XML_ActionTypeLast:
                  break;
              case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
                  if(pTempActionData->key.create_id == key)
                  {
                      status = HNSM_INT_STATUS_OK;
                      break;
                  }
                  break;
              case HNSM_XML_ActionType_AVT_GetPosition:
              case HNSM_XML_ActionType_AVT_GetSpeed:
              case HNSM_XML_ActionType_AVT_GetDurationInfo:
                  if(pTempActionData->key.query_id == key)
                  {
                      status = HNSM_INT_STATUS_OK;
                      break;
                  }
                  break;
              case HNSM_XML_ActionType_CM_ConnectionComplete:
                  if(pTempActionData->key.complete_id == key)
                  {
                      status = HNSM_INT_STATUS_OK;
                      break;
                  }
                  break;
              default:
                  break;
          } /* switch */

          /* if found node, break from while, without overiding pTempNode  */
          if (status == HNSM_INT_STATUS_OK)
          {
                  break;
          }
          pTempNode = HNSMS_LIST_GetNext (pTempNode);
      } /* while */

      if (IS_HNSM_STATUS_OK(status))
      {
          *ppActionData = pTempActionData;
          *ppNode = pTempNode;
      }
      else
      {
          *ppActionData = NULL;
          *ppNode = NULL;
          HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Ended: CMID: 0x%d, stat:%d , actionType:%d, key: %d",
                                                                              pSession->ConnectionID,
                                                                              status,
                                                                              action_type,
                                                                              key));
      }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_FindAsyncData %d ", status));
    return status;
}



/****************************************************************************
*
*  Function Name:  HNSMS_SrvSendErrResult
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_SrvSendErrResult (_HNSM_IN_ const HNSMS_Session *p_session,
                                    _HNSM_IN_ const HNSMS_SRV_AsyncActionData* p_query_data,
                                    _HNSM_IN_ HNSMS_LIST_NODE *pNode,
                                    _HNSM_OUT_ LONG error_code,
                                    _HNSM_OUT_ BYTE *error_text)
{
   HNSM_XML_Results action_response;
   HNSM_INT_STATUS status;

   HNSM_DECLARE_FUNCTION(("HNSMS_SrvSendErrResult"));

    /* generate the response */
    action_response.action_type = p_query_data->action_type;

    status = SSM_UPNP_Device_ServiceActionResults(HNSMS_GetServiceHandle(E_UPNP_SERVICE_TYPE_AVT),
                                               (char *)HNSM_XML_ActionType2Str(action_response.action_type),
                                               p_query_data->action_request,
                                               p_query_data->action_result,
                                               (int32_t *)&error_code,
                                               (char **)&error_text,
                                               p_query_data->cookie);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SSM_UPNP_Device_ServiceActionResults status %d ", status));

    status = HNSMS_LIST_FreeNode(p_session->qAsync_action_list, pNode);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSMS_LIST_FreeNode %d ", status));
}
#endif


