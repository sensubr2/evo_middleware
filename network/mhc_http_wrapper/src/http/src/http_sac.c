/*
 * Copyright (c) NDS Limited 2005-2011
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/*
 * Internal API for SAC.
 */
#include <http_dbg.h>
#include <http_sac.h>
#include <http_sac_ca_drm.h>
#include <http_sac_accessors.h>
#include <http_libcurl.h>

/* Global vars */
/* List of SAC Handles */
SYSTEMUTIL_DLIST_List_t gHttpSacHandleList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

SYSTEM_STATUS HTTP_SAC_Init(void)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Init"));

    (void)l_status;

    /* Create SAC Handle List */
    if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&gHttpSacHandleList,
                                                                gHTTP_SUCtx,
                                                                SYSTEMUTIL_DLIST_COUNT_T_MAX))))
    {
        DBG_PRINT_E(("SYSTEMUTIL_DLIST_Create failed, status = %#x", l_status));
    }
    else
    {
        /* Misra */
        ret_status = HTTP_API_E_OK;
    }

    DBG_RETURN(("HTTP_SAC_Init"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Term(void)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Term"));

    /* Destroy SAC Handle List */
    if(!SYSTEM_STATUS_IS_OK((ret_status = SYSTEMUTIL_DLIST_Destroy(gHttpSacHandleList))))
    {
        DBG_PRINT_E(("SYSTEMUTIL_DLIST_Destroy failed, status = %#x", ret_status));
    }

    DBG_RETURN(("HTTP_SAC_Term"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_SYNC_TransferPreProcessing(HTTP_API_Handle_t *sessionHandle)
{
    SYSTEM_STATUS ret_status           = HTTP_API_E_OK;
    SYSTEM_STATUS l_status             = HTTP_API_E_OK;
    HTTP_SAC_Handle_t * sac_handle     = NULL;
    SAC_SESSION_TYPE l_sac_session_type = SAC_SESSION_TYPE_UNKNOWN;
    bool l_useSAC                      = false;
    char * l_auth_uri = NULL;

    DBG_ENTER(("HTTP_SAC_SYNC_TransferPreProcessing"));

    (void)l_status;

    if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_useSAC(sessionHandle,
                                                     &l_useSAC))))
    {
        DBG_PRINT_E(("HTTP_SAC_useSAC failed, status = %#x", l_status));
    }
    else if(l_useSAC == true)
    {
        DBG_PRINT_I(("Secured : SAC will be used"));

        if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_getSacSessionType(sessionHandle,
                                                                       &l_sac_session_type))))
        {
         DBG_PRINT_E(("HTTP_SAC_getSacSessionType failed, status = %#x", ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_getAuthUri(sessionHandle,
                                                                     &l_auth_uri))))
        {
         DBG_PRINT_E(("HTTP_SAC_getAuthUri failed, status = %#x", ret_status));
        }
        /* Create SAC Handle */
        else if (!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Create_SAC_Handle(NULL,
                                                                         sessionHandle,
                                                                         l_auth_uri,
                                                                         l_sac_session_type,
                                                                         &sac_handle))))
        {
            DBG_PRINT_E(("HTTP_SAC_Create_SAC_Handle failed, status = %#x", ret_status));
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_CA_DRM_Init(&(sac_handle->http_sac_info)))))
            {
                DBG_PRINT_E(("HTTP_SAC_CA_DRM_Init failed, status = %#x", ret_status));
            }
            else
            {
                /* Make a backup of the client data */
                if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Backup(sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Backup failed, status = %#x. Continue anyway.", ret_status));
                }
                /* If there are data to upload, do it here */
                else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Prepare_Upload_Data(sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Prepare_Upload_Data failed, status = %#x", ret_status));
                }
                /* Handle request content */
                else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Handle_Req_Content(sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Handle_Req_Content failed, status = %#x", ret_status));
                }
                /* Update some user defined fields */
                else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Request_Prepare(sac_handle,
                                                                                    HTTP_SAC_Internal_sync_header_callback,
                                                                                    HTTP_SAC_Internal_sync_write_callback))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Request_Prepare failed, status = %#x", ret_status));
                }
                else
                {
                    /* WP2585 */
                    /* Set SAC receive buffer as body buffer */
                    char *body_buffer = NULL;
                    size_t body_buffer_size = 0U;

                    l_status = HTTP_Get_Body_Buffer(sac_handle->handle, &body_buffer);
                    if(SYSTEM_STATUS_IS_OK(l_status))
                    {
                        if(NULL != body_buffer)
                        {
                            l_status = HTTP_Get_Body_Buffer_Size(sac_handle->handle, &body_buffer_size);
                            if(SYSTEM_STATUS_IS_OK(l_status))
                            {
                                sac_handle->rcv_buffer = (uint8_t*)body_buffer;
                                sac_handle->rcv_buffer_size = body_buffer_size;
                                sac_handle->rcv_buffer_offset = 0U;
#ifdef HTTP_BODY_BUFFER_DBG
                                DBG_PRINT_I(("[BODY_BUFFER] BODY BUFFER is set to %p\n", body_buffer));
#endif
                            }
                        }
                    }
                }

                if(!SYSTEM_STATUS_IS_OK(ret_status))
                {
                    /* Restore users original callbacks for further performs on the same session handle */
                    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Reset(sac_handle))))
                    {
                        DBG_PRINT_E(("HTTP_SAC_Reset failed, status = %#x", l_status));
                    }
                }
            }
            if(!SYSTEM_STATUS_IS_OK(ret_status))
            {
                /* Destroy sac handle */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Destroy_SAC_Handle(sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Destroy_SAC_Handle failed, status = %#x", l_status));
                }
            }
        }
    }
    else
    {
        l_status = HTTP_API_E_OK; /* For quality */
        DBG_PRINT_I(("Non-secured : SAC won't be used"));
    }

    DBG_RETURN(("HTTP_SAC_SYNC_TransferPreProcessing"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_SYNC_TransferPostProcessing(HTTP_API_Handle_t *sessionHandle)
{
   SYSTEM_STATUS ret_status = HTTP_API_E_OK;
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   bool is_SAC = true;
   HTTP_SAC_Handle_t * sac_handle = NULL;
   bool isSessionValid_int = false;
   SYSTEMUTIL_DLIST_ListNode_t l_cursor_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   HTTP_SAC_Multipart_Data_t *l_data = NULL;

   DBG_ENTER(("HTTP_SAC_SYNC_TransferPostProcessing"));

   (void)l_status;

   /* Find associated SAC Handle*/
   if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_FindSessionInList(sessionHandle,
                                                                    &sac_handle))))
   {
      DBG_PRINT_E(("HTTP_SAC_FindSessionInList failed, status = %#x", ret_status));
   }
   else if(NULL == sac_handle)
   {
      DBG_PRINT_I(("No security : SAC will NOT be used"));
   }
   else
   {
      /* Check that SAC session is valid */
      if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_CheckSessionValidity(sessionHandle,
                                                                          is_SAC,
                                                                          &isSessionValid_int))))
      {
         DBG_PRINT_E(("HTTP_SAC_CheckSessionValidity failed, status = %#x", ret_status));
      }

      if(true == isSessionValid_int)
      {
         if(0 == sac_handle->multipart_hdl.is_multipart)
         {
            /* Handle response content */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Handle_Resp_Content(sac_handle->http_sac_info,
                                                                             sac_handle->headersOut,
                                                                             &sac_handle->rcv_buffer,
                                                                             &sac_handle->rcv_buffer_offset,
                                                                             1U))))
            {
               DBG_PRINT_E(("HTTP_SAC_Handle_Resp_Content failed, status = %#x", l_status));
               ret_status = l_status;
            }
            /* Call client callbacks */
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Response_Send(sac_handle->client_header_write_cb,
                                                                            sac_handle->client_header_write_cb_data,
                                                                            sac_handle->client_data_write_cb,
                                                                            sac_handle->client_data_write_cb_data,
                                                                            sac_handle->headersOut,
                                                                            &sac_handle->rcv_buffer,
                                                                            &sac_handle->rcv_buffer_offset,
                                                                            1U))))
            {
               DBG_PRINT_E(("HTTP_SAC_Response_Send failed, status = %#x", l_status));
               ret_status = l_status;
            }
            else
            {
               /* Misra */
            }
         }
         /* This is multipart */
         else
         {
            /* There should remains only one part buffer to process */
            l_cursor_node = SYSTEMUTIL_DLIST_First(sac_handle->multipart_hdl.body_part_list);
            if(l_cursor_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
               DBG_PRINT_W(("SYSTEMUTIL_DLIST_First failed (the node may have been deleted earlier)"));
            }
            else if(NULL == (l_data = SYSTEMUTIL_DLIST_NodeGet(l_cursor_node)))
            {
               DBG_PRINT_E(("SYSTEMUTIL_DLIST_NodeGet failed"));
               ret_status = HTTP_API_E_INTERNAL_ERROR;
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_HandleSyncPartProcessing(sac_handle,
                                                                                       l_data))))
            {
               DBG_PRINT_E(("HTTP_SAC_HandleSyncProcessing failed (status : %#x)",l_status));
               ret_status = HTTP_API_E_INTERNAL_ERROR;
            }
            else
            {
               /* Misra */
            }
         }
      }
      /* Restore users original callbacks for further performs on the same session handle */
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(sac_handle))))
      {
         DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed, status = %#x", l_status));
         ret_status = l_status;
      }
   }

   DBG_RETURN(("HTTP_SAC_SYNC_TransferPostProcessing"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_ProcessEncryption(HTTP_API_Handle_t *sessionHandle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    SYSTEM_STATUS l_status   = HTTP_API_E_OK;
    HTTP_SAC_Handle_t * sac_handle = NULL;

    DBG_ENTER(("HTTP_SAC_ProcessEncryption"));

    (void)l_status;

    /* Find SAC Handle */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_FindSessionInList(sessionHandle,
                                                                   &sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_FindSessionInList failed, status = %#x", l_status));
    }
    else if(NULL == sac_handle)
    {
        DBG_PRINT_E(("SAC Handle should exist and does not"));
    }
    else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_CA_DRM_Init(&sac_handle->http_sac_info))))
    {
        DBG_PRINT_E(("HTTP_SAC_CA_DRM_Init failed, status = %#x", ret_status));
    }
    else
    {
        /* Encrypt */
        /* Handle request content */
        ret_status = HTTP_SAC_Handle_Req_Content(sac_handle);
    }

   DBG_RETURN(("HTTP_SAC_ProcessEncryption"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_ProcessDecryption(HTTP_API_Handle_t *sessionHandle,
                                                  HTTP_SAC_Multipart_Data_t * multipart_data)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_SAC_Handle_t * sac_handle = NULL;

    DBG_ENTER(("HTTP_SAC_ProcessDecryption"));

    (void)l_status;

    /* Find SAC Handle */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_FindSessionInList(sessionHandle,
                                                              &sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_FindSessionInList failed, status = %#x", l_status));
    }
    else if(NULL == sac_handle)
    {
        DBG_PRINT_E(("SAC Handle should exist and does not"));
    }
    else
    {
        ret_status = HTTP_API_E_OK;

        /* Decrypt */
        if(0 == sac_handle->multipart_hdl.is_multipart)
        {
            /* Handle response content */
            if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Handle_Resp_Content(sac_handle->http_sac_info,
                                                                            sac_handle->headersOut,
                                                                            &sac_handle->rcv_buffer,
                                                                            &sac_handle->rcv_buffer_offset,
                                                                            1U))))
            {
                DBG_PRINT_E(("HTTP_SAC_Handle_Resp_Content failed, status = %#x", ret_status));
            }
        }
        else if(1 == sac_handle->multipart_hdl.is_multipart)
        {
            /* Prepare data to decrypt*/
            if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Internal_PreparePart(multipart_data,
                                                                             sac_handle->multipart_hdl.boundary,
                                                                             sac_handle->headersOut->data))))
            {
                DBG_PRINT_E(("HTTP_SAC_Internal_PreparePart failed, status = %#x", ret_status));
            }
            /* Handle response content */
            else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Handle_Resp_Content(sac_handle->http_sac_info,
                                                                                 multipart_data->HeaderList,
                                                                                 multipart_data->data_array,
                                                                                 multipart_data->data_len_array,
                                                                                 (uint32_t)multipart_data->nb_buffer_parts))))
            {
                DBG_PRINT_E(("HTTP_SAC_Handle_Resp_Content failed, status = %#x", ret_status));
            }
            else
            {
                /* Misra */
            }
        }
        else
        {
            /* Misra */
        }
    }

    DBG_RETURN(("HTTP_SAC_ProcessDecryption"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_CheckSessionValidity(HTTP_API_Handle_t *sessionHandle,
                                            bool isSAC,
                                            bool * isSessionValid)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_CheckSessionValidity"));

    /* SunilSas: As of now there is nothing to do for SAC2 session.
            But for future purpose we kept the function as it is. */
    *isSessionValid = true;

    DBG_RETURN(("HTTP_SAC_CheckSessionValidity"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Prepare_SAC_Handle(HTTP_ASYNC_Handle_t * queueHandle,
                                          HTTP_API_Handle_t *sessionHandle,
                                          bool *isSAC,
                                          HTTP_SAC_Handle_t ** sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SAC_SESSION_TYPE l_sac_session_type = SAC_SESSION_TYPE_UNKNOWN;
    char *l_auth_uri = NULL;

    DBG_ENTER(("HTTP_SAC_Prepare_SAC_Handle"));

    if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_useSAC(sessionHandle,
                                                     isSAC))))
    {
        DBG_PRINT_E(("HTTP_SAC_useSAC failed, status = %#x", ret_status));
    }
    else if(*isSAC == true)
    {
        DBG_PRINT_I(("Secured : SAC will be used"));

        if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_getSacSessionType(sessionHandle,
                                                                       &l_sac_session_type))))
        {
            DBG_PRINT_E(("HTTP_SAC_getSacSessionType failed, status = %#x", ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_getAuthUri(sessionHandle,
                                                                     &l_auth_uri))))
        {
            DBG_PRINT_E(("HTTP_SAC_getAuthUri failed, status = %#x", ret_status));
        }
        /* Create SAC Handle */
        else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Create_SAC_Handle(queueHandle,
                                                                            sessionHandle,
                                                                            l_auth_uri,
                                                                            l_sac_session_type,
                                                                            sac_handle))))
        {
            DBG_PRINT_E(("HTTP_SAC_Create_SAC_Handle failed, status = %#x", ret_status));
        }
        else
        {
            /* Make a backup of the client data */
            ret_status = HTTP_SAC_Backup(*sac_handle);
        }

        if(!SYSTEM_STATUS_IS_OK(ret_status))
        {
            /* Clean Destroy */
            (void)HTTP_SAC_Clean_Destroy(*sac_handle);
        }
    }
    else
    {
        ret_status = HTTP_API_E_OK; /* For quality */
        DBG_PRINT_I(("Non-secured : SAC won't be used"));
    }

    DBG_RETURN(("HTTP_SAC_Prepare_SAC_Handle"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Prepare_SAC_Request(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Prepare_SAC_Request"));

    (void)l_status;

    /* Update some user defined fields */
    if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_Request_Prepare(sac_handle,
                                                                  HTTP_SAC_Internal_async_header_callback,
                                                                  HTTP_SAC_Internal_async_write_callback))))
    {
        DBG_PRINT_E(("HTTP_SAC_Request_Prepare failed, status = %#x", ret_status));

        /* Something went wrong : reset user defined params and destroy SAC */
        /* Clean destroy */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Reset(sac_handle))))
        {
            DBG_PRINT_E(("HTTP_SAC_Reset failed, status = %#x", l_status));
        }
    }

    DBG_RETURN(("HTTP_SAC_Prepare_SAC_Request"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Prepare_Client_Response(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Prepare_Client_Response"));

    /* Call client callbacks */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Response_Send(sac_handle->client_header_write_cb,
                                                          sac_handle->client_header_write_cb_data,
                                                          sac_handle->client_data_write_cb,
                                                          sac_handle->client_data_write_cb_data,
                                                          sac_handle->headersOut,
                                                          &sac_handle->rcv_buffer,
                                                          &sac_handle->rcv_buffer_offset,
                                                          1U))))
    {
        DBG_PRINT_E(("HTTP_SAC_Response_Send failed, status = %#x", l_status));
        ret_status = l_status;
    }

    /* Reset client params and destroy SAC */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
        ret_status = l_status;
    }

    DBG_RETURN(("HTTP_SAC_Prepare_Client_Response"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Clean_Destroy(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Clean_Destroy"));

    /* Restore users original callbacks for further performs on the same session handle */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Reset(sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_Reset failed, status = %#x", l_status));
        ret_status = l_status;
    }

    /* Destroy sac handle */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Destroy_SAC_Handle(sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_Destroy_SAC_Handle failed, status = %#x", l_status));
        ret_status = l_status;
    }

    DBG_RETURN(("HTTP_SAC_Clean_Destroy"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_DestroyPart(HTTP_SAC_Handle_t * sac_handle,
                                   HTTP_SAC_Multipart_Data_t * multipart_data)
{
    (void)sac_handle;

    return HTTP_SAC_Internal_DestroyNodeFromData(multipart_data,
                                        sac_handle->multipart_hdl.body_part_list);
}

SYSTEM_STATUS HTTP_SAC_TriggerDecrypt(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_cursor_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_SAC_Multipart_Data_t *l_data = NULL;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    HTTP_ASYNC_Handle_t * queueHandle = sac_handle->queueHandle;

    DBG_ENTER(("HTTP_SAC_TriggerDecrypt"));

    (void)l_status;
    (void)sac_handle;

   if(NULL != sac_handle)
   {
      /* There should remains only one part buffer to process */
      l_cursor_node = SYSTEMUTIL_DLIST_First(sac_handle->multipart_hdl.body_part_list);
      if(l_cursor_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
      {
         DBG_PRINT_W(("SYSTEMUTIL_DLIST_First failed "));
      }
      else if(NULL == (l_data = SYSTEMUTIL_DLIST_NodeGet(l_cursor_node)))
      {
         DBG_PRINT_E(("SYSTEMUTIL_DLIST_NodeGet failed"));
      }
      else
      {
         /* Make an itc call with all these infos to the encoding thread */
         (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
         l_msg.sessionHandle = sac_handle->handle;
         l_msg.multipart_data = (void *)l_data;
         if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_encoding,
                                                                     (uint32_t)HTTP_ASYNC_ITC_EVENT_DECRYPTING,
                                                                     &l_msg,
                                                                     l_msg_size))))
         {
            DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
         }
         else
         {
            DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_DECRYPTING in itc_encoding"));
            l_data->is_decrypting = true;
            ret_status = HTTP_API_E_OK;
         }
      }
   }

   DBG_RETURN(("HTTP_SAC_TriggerDecrypt"), ret_status);
}
