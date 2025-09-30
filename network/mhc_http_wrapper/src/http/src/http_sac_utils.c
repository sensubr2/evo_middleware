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

#include <http_sac.h>
#include <http_sac_multipart.h>
#include <string.h>
#include <http_dbg.h>
#include <http_mem.h>
#include <http_sac_accessors.h>
#include <http_sac_ca_drm.h>
#include <http_libcurl.h>

static bool HTTP_SAC_isSecuredTokenPresent (char *uri);
static void HTTP_SAC_SaveUriPath(const HTTP_API_Handle_t *handle, const char *uri);
static char *StrTok(char **Src, const char *Del);

/*******************************************************************************
 *  Function Name : StrTok
 *  Description   : Used to tokenize the given string based on the delimiter passed
 *
 *  Parameters    : char **         : Input string
 *                  const char *    : Delimiter
 *
 *  Changes       : none
 *  Returns       : char *
 ******************************************************************************/
static char *StrTok(char **Src, const char *Del)
{
    char *TmpPtr;
    char *RetPtr;

    if (*Src != NULL)
    {
        RetPtr = *Src;
        TmpPtr = strstr( *Src, Del );
        if( TmpPtr != NULL )
        {
            *TmpPtr = '\0';
            *Src = TmpPtr + strlen( Del );
        }
        else
        {
            *Src = NULL;
            RetPtr = NULL;
        }
        return RetPtr;
    }

    return NULL;
}

/********************** Manage SAC *************************************/
SYSTEM_STATUS HTTP_SAC_Prepare_Upload_Data(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_ReadCallback_t read_func = NULL;
    size_t cb_ret = 0U;
    bool isPut = false;
    uint8_t * l_buffer = NULL;

    DBG_ENTER(("HTTP_SAC_Prepare_Upload_Data"));

    (void)l_status;

    /* Check if the request is a PUT */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_GetFlag_Upload(sac_handle->handle,
                                                           &isPut))))
    {
        DBG_PRINT_E(("HTTP_SAC_GetFlag_Upload failed (status : %#x)",l_status));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        /* Call the client read callback to get all the data to upload (limitation to 500kB = 512000 Bytes) */
        if(TRUE == isPut)
        {
            read_func = sac_handle->client_data_read_cb;
            if(NULL != read_func)
            {
                /* Prepare the big buffer */
                sac_handle->snd_buffer_size = 0U;
                sac_handle->snd_buffer_size_used = 0U;

                do
                {
                    sac_handle->snd_buffer_size_used += cb_ret;

                    if(HTTP_BIG_BUFFER_MAX_SIZE == sac_handle->snd_buffer_size)
                    {
                      DBG_PRINT_I(("Content to upload reached size limit : %u",HTTP_BIG_BUFFER_MAX_SIZE));
                      cb_ret = read_func((char *)(sac_handle->snd_buffer + sac_handle->snd_buffer_size_used),
                                         1U,
                                         0U,
                                         sac_handle->client_data_read_cb_data);
                      break;
                    }
                    else if(sac_handle->snd_buffer_size_used >= sac_handle->snd_buffer_size)
                    {
                        sac_handle->snd_buffer_size += HTTP_BIG_BUFFER_STEP_SIZE;
                        l_buffer = prvHTTP_MEMMAN_Realloc(sac_handle->snd_buffer, sac_handle->snd_buffer_size);

                        if(NULL == l_buffer)
                        {
                            DBG_PRINT_E(("Impossible to reallocate new buffer for input file!!"));
                            ret_status = HTTP_API_E_OUT_OF_MEMORY;
                            break;
                        }
                        else
                        {
                            DBG_PRINT_I(("New buffer of %u bytes reallocated for input file", sac_handle->snd_buffer_size));
                            sac_handle->snd_buffer = l_buffer;
                        }
                    }
                    else
                    {
                        l_status = HTTP_API_E_OK; /* For quality */
                    }

                    cb_ret = read_func((char *)(sac_handle->snd_buffer + sac_handle->snd_buffer_size_used),
                                      1U,
                                      (size_t)(sac_handle->snd_buffer_size - sac_handle->snd_buffer_size_used),
                                      sac_handle->client_data_read_cb_data);
                }
                while((0U != cb_ret)
                      && ((size_t)HTTP_API_READFUNC_ABORT != cb_ret)
                      && (HTTP_BIG_BUFFER_MAX_SIZE >= sac_handle->snd_buffer_size));


                sac_handle->snd_buffer_size_to_cpy = sac_handle->snd_buffer_size_used;

                if((size_t)HTTP_API_READFUNC_ABORT == cb_ret)
                {
                    DBG_PRINT_E(("Aborted by user through the read callback"));
                    ret_status = HTTP_API_E_ABORTED_BY_CALLBACK;
                }
                else if(0U != cb_ret)
                {
                   DBG_PRINT_E(("Not all the data were loaded."));
                   ret_status = HTTP_API_E_PARTIAL_FILE;
                }
                else
                {
                    l_status = HTTP_API_E_OK; /* For quality */
                    DBG_PRINT_I(("All the data have been loaded successfully."));
                }
            }
        }
    }

    DBG_RETURN(("HTTP_SAC_Prepare_Upload_Data"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Request_Prepare(HTTP_SAC_Handle_t * sac_handle,
                                       HTTP_API_WriteCallback_t HTTP_SAC_Internal_header_callback,
                                       HTTP_API_WriteCallback_t HTTP_SAC_Internal_write_callback)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;

    DBG_ENTER(("HTTP_SAC_Request_Prepare"));

    if((NULL == sac_handle) || (sac_handle->handle == NULL))
    {
        DBG_PRINT_E(("Invalid parameters"));
    }
    else if(NULL == (sac_handle->headersIn = HTTP_API_SlistAppend(sac_handle->headersIn,
                                                            "Expect: ")))
    {
        DBG_PRINT_E(("HTTP_API_SlistAppend failed, status = %u", CURLE_OK));
    }
    else if(NULL == (sac_handle->headersIn = HTTP_API_SlistAppend(sac_handle->headersIn,
                                                            "Transfer-Encoding: ")))
    {
        DBG_PRINT_E(("HTTP_API_SlistAppend failed, status = %u", CURLE_OK));
    }
    else
    {
        /* NOTE that the following curl_easy_setopt() can not fail if (sac_handle->handle != NULL) */

        /* Set the crypted postfield and postfieldsize into the libcurl. This calls cannot fail so ignore status. */
        if(NULL != sac_handle->client_postfields)
        {
            /* Even if this option is called with a NULL argument, it sets the method to POST */
            (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_POSTFIELDS, sac_handle->postfields);

            (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_POSTFIELDSIZE, sac_handle->postfieldsize);
        }

        if(1 == sac_handle->client_upload)
        {
            (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_READFUNCTION, HTTP_SAC_Internal_read_callback);

            (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_INFILE, (void *)sac_handle);

            /* Set the infile size to -1 (the init value) as the buffer mode will be used for upload */
            (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_INFILESIZE, sac_handle->snd_buffer_size_used);
        }

        /* Change the callbacks pointer from client callback to internal callback */
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_NOPROGRESS, 0);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_PROGRESSFUNCTION, HTTP_SAC_Internal_progress_callback);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_PROGRESSDATA, (void *)sac_handle);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_HEADERFUNCTION, HTTP_SAC_Internal_header_callback);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_WRITEHEADER, (void *)sac_handle);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_WRITEFUNCTION, HTTP_SAC_Internal_write_callback);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_WRITEDATA, (void *)sac_handle);

        /* Set port to 0 as the information is already contained in the uri*/
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_PORT, 0U);

        /* Set http headers */
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_HTTPHEADER, sac_handle->headersIn);

        ret_status = HTTP_API_E_OK;
    }

    DBG_RETURN(("HTTP_SAC_Request_Prepare"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Response_Send(HTTP_API_WriteCallback_t headerCb,
                                     uint32_t * headerCbData,
                                     HTTP_API_WriteCallback_t writeCb,
                                     uint32_t * writeCbData,
                                     HTTP_API_Slist_t * slist,
                                     uint8_t ** data,
                                     uint32_t * datalen,
                                     uint32_t nb_part)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Slist_t * header_cursor = NULL;
    uint32_t count = 0U;
    HTTP_API_Slist_t * client_headers_list = NULL;

    DBG_ENTER(("HTTP_SAC_Response_Send"));

    (void)data;
    (void)datalen;
    (void)l_status;

    /* Before notifying the client with headers, first extract NDS-Original-Content */
    l_status = HTTP_SAC_Extract_True_Content_Headers(slist,
                                                    &client_headers_list);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DBG_PRINT_W(("HTTP_SAC_Extract_True_Content_Headers failed, status = %#x", l_status));

        header_cursor = slist;
    }
    else
    {
        header_cursor = client_headers_list;
    }

    /* Call client header cb */
    if(NULL != headerCb)
    {
        while (NULL != header_cursor )
        {
            (void)headerCb((char *)header_cursor->data,
                        strlen(header_cursor->data),
                        (size_t)1U,
                        (void *)headerCbData);

            header_cursor = header_cursor->next;
        }
    }

   /* Call client write cb */
    if(NULL != writeCb)
    {
        for(count = 0U; count < nb_part ; count ++)
        {
            (void)writeCb((char *)data[count],
                       (size_t)datalen[count],
                       (size_t)1U,
                       writeCbData);
        }
    }

    if(NULL != client_headers_list)
    {
        HTTP_API_SlistFreeAll(client_headers_list);
        client_headers_list = NULL;
    }

    DBG_RETURN(("HTTP_SAC_Response_Send"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Backup(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    bool isPut = false;
    bool isHead = false;
    bool isDelete = false;

    DBG_ENTER(("HTTP_SAC_Backup"));

    if((NULL != sac_handle) &&
         (NULL != sac_handle->handle))
    {
        ret_status = HTTP_API_E_OK;

        /* If the session handle is not NULL, none of the below accessors can fail */

        /* Get the original uri */
#if 0  /* 7.15.2 and 7.21.3 are used according the defines CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH and HTTP_CURL_SGW */
      /* CAREFUL HERE : first part is aimed for 7.15.2 and second for 7.21.3 */
#if defined (CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH) || defined (HTTP_CURL_SGW)
      (void)HTTP_SAC_GetUri(sac_handle->handle,
                            (char **)&sac_handle->client_uri);
#else
#endif
      (void)HTTP_SAC_CopyUri(sac_handle->handle,
                             (char **)&sac_handle->client_uri);
#else  /* In all case : 7.21.3 is used */
        (void)HTTP_SAC_CopyUri(sac_handle->handle,
                             (char **)&sac_handle->client_uri);
#endif

        /* Save the callback pointers */
        (void)HTTP_SAC_GetProgressCb(sac_handle->handle,
                                   (HTTP_API_ProgressCallback_t *)&sac_handle->client_progress_cb);

        (void)HTTP_SAC_GetHeaderCb(sac_handle->handle,
                                 (HTTP_API_WriteCallback_t *)&sac_handle->client_header_write_cb);

        (void)HTTP_SAC_GetWriteCb(sac_handle->handle,
                                (HTTP_API_WriteCallback_t *)&sac_handle->client_data_write_cb);

        (void)HTTP_SAC_GetReadCb(sac_handle->handle,
                               (HTTP_API_ReadCallback_t *)&sac_handle->client_data_read_cb);

        (void)HTTP_SAC_GetProgressCbData(sac_handle->handle,
                                       (uint32_t *)((void *)&sac_handle->client_progress_cb_data));

        (void)HTTP_SAC_GetHeaderCbData(sac_handle->handle,
                                     (uint32_t *)((void *)&sac_handle->client_header_write_cb_data));

        (void)HTTP_SAC_GetWriteCbData(sac_handle->handle,
                                    (uint32_t *)((void *)&sac_handle->client_data_write_cb_data));

        (void)HTTP_SAC_GetReadCbData(sac_handle->handle,
                                   (uint32_t *)((void *)&sac_handle->client_data_read_cb_data));

        (void)HTTP_SAC_GetInfileSize(sac_handle->handle,
                                   (long *)&sac_handle->client_data_infile_size);

        (void)HTTP_SAC_GetFlag_Upload(sac_handle->handle,
                                    &isPut);
        if(true == isPut)
        {
            sac_handle->client_upload = 1;
        }
        else
        {
            sac_handle->client_upload = 0;
        }

        (void)HTTP_SAC_GetFlag_NoBody(sac_handle->handle,
                                    &isHead);
        if(true == isHead)
        {
            sac_handle->client_nobody = 1;
        }
        else
        {
            sac_handle->client_nobody = 0;
        }

        (void)HTTP_SAC_GetFlag_Delete(sac_handle->handle,
                                    &isDelete);
        if(true == isDelete)
        {
            sac_handle->client_delete = 1;
        }
        else
        {
            sac_handle->client_delete = 0;
        }

        (void)HTTP_SAC_PostfieldGet(sac_handle->handle,
                                  (char **)&sac_handle->client_postfields);

        (void)HTTP_SAC_PostSizeGet(sac_handle->handle,
                                 (size_t *)&sac_handle->client_postfieldsize);

        (void)HTTP_SAC_GetFlag_NoProgress(sac_handle->handle,
                                        (bool *)&sac_handle->client_no_progress);

        (void)HTTP_SAC_GetPort(sac_handle->handle,
                             &sac_handle->client_port);

        (void)HTTP_SAC_GetHttpHeaders(sac_handle->handle,
                                    &sac_handle->client_headers);
    }

    DBG_RETURN(("HTTP_SAC_Backup"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Reset(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Reset"));
    DBG_PRINT_PARAMS(("sac_handle : %#x",sac_handle));

    (void)sac_handle;

    if((NULL == sac_handle) || (NULL == sac_handle->handle))
    {
        DBG_PRINT_E(("Invalid parameters"));
        ret_status = HTTP_API_E_INTERNAL_ERROR;

        goto error;
    }

    /* Reset url */
    if(NULL != sac_handle->client_uri)
    {
        if (CURLE_OK != curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_URL, sac_handle->client_uri))
        {
            DBG_PRINT_E(("curl_easy_setopt failed, status = %u", CURLE_OK));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    /* Reset DELETE options */
    if(1 == sac_handle->client_delete)
    {
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_CUSTOMREQUEST, "DELETE" );
    }

    /* Reset PUT options */
    if(1 == sac_handle->client_upload)
    {
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_UPLOAD, sac_handle->client_upload);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_READFUNCTION, sac_handle->client_data_read_cb);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_INFILE, sac_handle->client_data_read_cb_data);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_INFILESIZE, sac_handle->client_data_infile_size);
    }

    /* Reset POST options */
    if(NULL != sac_handle->client_postfields)
    {
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_POSTFIELDS, sac_handle->client_postfields);

        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_POSTFIELDSIZE, sac_handle->client_postfieldsize);
    }

    /* Reset HEAD options */
    if(1 == sac_handle->client_nobody)
    {
        (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_NOBODY, sac_handle->client_nobody);
    }

    /* Restore users original callbacks for further performs on the same session handle */
    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_PROGRESSFUNCTION, sac_handle->client_progress_cb);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_PROGRESSDATA, sac_handle->client_progress_cb_data);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_HEADERFUNCTION, sac_handle->client_header_write_cb);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_WRITEHEADER, sac_handle->client_header_write_cb_data);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_WRITEFUNCTION, sac_handle->client_data_write_cb);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_WRITEDATA, sac_handle->client_data_write_cb_data);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_NOPROGRESS, sac_handle->client_no_progress);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_PORT, sac_handle->client_port);

    (void)curl_easy_setopt((CURL *)sac_handle->handle, CURLOPT_HTTPHEADER, sac_handle->client_headers);

    error:
        DBG_RETURN(("HTTP_SAC_Reset"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Create_SAC_Handle(HTTP_ASYNC_Handle_t * queueHandle,
                                                   HTTP_API_Handle_t   * sessionHandle,
                                                   char * auth_uri,
                                                   SAC_SESSION_TYPE      sac_session_type,
                                                   HTTP_SAC_Handle_t **  sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_SAC_Handle_t * sac_handle_int = NULL;
    size_t auth_uri_len = 0U;

    DBG_ENTER(("HTTP_SAC_Create_SAC_Handle"));

    (void)l_status;

    if(NULL == (sac_handle_int = prvHTTP_MEMMAN_Calloc(1U,sizeof(HTTP_SAC_Handle_t))))
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else
    {
        /* Set auth uri length */
        if(NULL != auth_uri)
        {
            auth_uri_len = (strlen(auth_uri) + 1U);
        }

        /* Fill the sac handle */
        sac_handle_int->queueHandle = queueHandle;
        sac_handle_int->handle      = sessionHandle;
        sac_handle_int->magic       = HTTP_SAC_VALID_MAGIC;

        /* Client params init */
        sac_handle_int->client_data_infile_size = -1;

        /* setting the sac session type */
        sac_handle_int->http_sac_info.sac_session_config.sac_type = sac_session_type;

        /* Should never be used in async mode */
        (void)sem_init(&sac_handle_int->vgc_sem,
                         0,
                         0U);

        /* init mutex */
        (void)SYSTEMUTIL_THR_MutexInit(&sac_handle_int->sac_mutex,
                                 NULL,
                                 gHTTP_SUCtx);

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&sac_handle_int->multipart_hdl.body_part_list,
                                                              gHTTP_SUCtx,
                                                              HTTP_SAC_MAX_MULTIPART_BODY_PART))))
        {
            DBG_PRINT_E(("SYSTEMUTIL_DLIST_Create failed, status = %#x", l_status));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
        /* Insert into list the sac_handle now because the CB set in HTTP_SAC_CA_DRM_Init may need it. */
        else if(!SYSTEM_STATUS_IS_OK((ret_status = HTTP_SAC_InsertIntoList(sac_handle_int))))
        {
            DBG_PRINT_E(("HTTP_SAC_InsertIntoList failed, status = %#x", ret_status));
        }
        /* No Need to Init the VGC here, we need to do it from encoding thread, as it is a sync call */
        else
        {
            /* Misra */
        }

        if(!SYSTEM_STATUS_IS_OK(ret_status))
        {
            /* Remove SAC from dlist */
            (void)HTTP_SAC_RemoveAndDestroyFromList(sac_handle_int);

            (void)SYSTEMUTIL_DLIST_Destroy(sac_handle_int->multipart_hdl.body_part_list);

            (void)SYSTEMUTIL_THR_MutexDestroy(&sac_handle_int->sac_mutex);

            (void)sem_destroy(&sac_handle_int->vgc_sem);

            /* Destroy the SAC */
            (void)prvHTTP_MEMMAN_Free(sac_handle_int);
            sac_handle_int = NULL;
        }
    }

    *sac_handle = sac_handle_int;

    DBG_PRINT_I(("sac_handle : %p (pointer)",*sac_handle));

    DBG_RETURN(("HTTP_SAC_Create_SAC_Handle"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Destroy_SAC_Handle(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SAC_Destroy_SAC_Handle"));
    DBG_PRINT_PARAMS(("sac_handle : %p (pointer)",sac_handle));

    if(NULL != sac_handle)
    {
        /* Destroy vgc object */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CA_DRM_Term(sac_handle->http_sac_info))))
        {
            DBG_PRINT_E(("HTTP_SAC_CA_DRM_Term failed, status = %#x", l_status));
            ret_status = l_status;
        }

        /* Remove node from list and destroy it */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_RemoveAndDestroyFromList(sac_handle))))
        {
            DBG_PRINT_E(("HTTP_SAC_RemoveAndDestroyFromList failed, status = %#x", l_status));
            ret_status = l_status;
        }

        /* Free the sac handle */
        if(NULL != sac_handle->rcv_buffer)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->rcv_buffer);
            sac_handle->rcv_buffer = NULL;
        }

        if(NULL != sac_handle->snd_buffer)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->snd_buffer);
            sac_handle->snd_buffer = NULL;
        }

        if(NULL != sac_handle->headersIn)
        {
            (void)HTTP_API_SlistFreeAll(sac_handle->headersIn);
            sac_handle->headersIn = NULL;
        }

        if(NULL != sac_handle->headersOut)
        {
            (void)HTTP_API_SlistFreeAll(sac_handle->headersOut);
            sac_handle->headersOut = NULL;
        }

        if(NULL != sac_handle->original_uri)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->original_uri);
            sac_handle->original_uri = NULL;
        }

        if(NULL != sac_handle->postfields)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->postfields);
            sac_handle->postfields = NULL;
        }

#if 0  /* For libcurl 7.21.3 used for fupv and libcurl 7.15.2 used for fupd */
#if !defined (CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH) && !defined (HTTP_CURL_SGW)
      if(NULL != sac_handle->client_uri)
      {
         (void)prvHTTP_MEMMAN_Free(sac_handle->client_uri);
         sac_handle->client_uri = NULL;
      }
#endif
#else  /* For libcurl 7.21.3 used for both fupd and fupv */
        if(NULL != sac_handle->client_uri)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->client_uri);
            sac_handle->client_uri = NULL;
        }
#endif

        if(NULL != sac_handle->auth_uri)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->auth_uri);
            sac_handle->auth_uri = NULL;
        }

        /* Unset properly the SAC Handle content */
        sac_handle->handle = NULL;
        sac_handle->rcv_buffer_offset = 0U;
        sac_handle->rcv_buffer_size = 0U;
        sac_handle->snd_buffer_offset = 0U;
        sac_handle->snd_buffer_size = 0U;
        sac_handle->snd_buffer_size_to_cpy = 0U;
        sac_handle->snd_buffer_size_used = 0U;
        memset(&sac_handle->http_sac_info,0,sizeof(HTTP_SAC_SESSION_INFO));
        sac_handle->postfieldsize = 0;


        sac_handle->client_progress_cb = NULL;
        sac_handle->client_header_write_cb = NULL;
        sac_handle->client_data_write_cb = NULL;
        sac_handle->client_data_read_cb = NULL;
        sac_handle->client_progress_cb_data = NULL;
        sac_handle->client_header_write_cb_data = NULL;
        sac_handle->client_data_write_cb_data = NULL;
        sac_handle->client_data_read_cb_data = NULL;
        sac_handle->client_upload = 0;
        sac_handle->client_nobody = 0;
        sac_handle->client_delete = 0;
        sac_handle->client_postfieldsize = 0;
        sac_handle->client_no_progress = 0;
        sac_handle->client_port = 0U;
        sac_handle->client_uri = NULL;
        sac_handle->client_postfields = NULL;
        sac_handle->client_headers = NULL;

        sac_handle->client_data_infile_size = -1;

        sac_handle->magic = HTTP_SAC_INVALID_MAGIC;

        (void)SYSTEMUTIL_THR_MutexDestroy(&sac_handle->sac_mutex);

        (void)SYSTEMUTIL_DLIST_Destroy(sac_handle->multipart_hdl.body_part_list);
        sac_handle->multipart_hdl.body_part_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

        (void)sem_destroy(&sac_handle->vgc_sem);

        (void)prvHTTP_MEMMAN_Free(sac_handle);
        sac_handle = NULL;
    }

    DBG_RETURN(("HTTP_SAC_Destroy_SAC_Handle"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_getSacSessionType(HTTP_API_Handle_t * sessionHandle,
                                                  SAC_SESSION_TYPE  *sac_session_type)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SAC_SESSION_TYPE l_sac_session_type = SAC_SESSION_TYPE_UNKNOWN;
    HTTP_API_SECURITY_MODE_t l_security_mode = HTTP_API_SECURITY_MODE_NONE;
    HTTP_API_SECURITY_MODE_t l_token = HTTP_API_SECURITY_MODE_NONE;
    char * l_uri = NULL;

    DBG_DECLARE(("HTTP_SAC_getSacSessionType"));

    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_GetSecurityMode(sessionHandle,
                                                        (uint32_t *)&l_security_mode))))
    {
        DBG_PRINT_E(("HTTP_GetSecurityMode failed, status = %#x", l_status));
        ret_status = l_status;
    }
    else
    {
        DBG_PRINT_I(("l_security_mode : %d ",l_security_mode));

        switch (l_security_mode)
        {
            case HTTP_API_SECURITY_MODE_DRM_SCHEME:
            {
                l_sac_session_type = SAC_SESSION_TYPE_2_0;
                break;
            }

            case HTTP_API_SECURITY_MODE_URI_DRIVEN_SCHEME:
            {
                (void)HTTP_SAC_GetUri(sessionHandle,&l_uri); /* Cannot fail */

                /* Get token from uri*/
                l_token = HTTP_SAC_GetTokenFromUri(l_uri);

                switch (l_token)
                {
                    case HTTP_API_SECURITY_MODE_DRM_SCHEME:
                    {
                        l_sac_session_type = SAC_SESSION_TYPE_2_0;
                        break;
                    }

                    default:
                    {
                        DBG_PRINT_E(("HTTP_API_SECURITY_MODE_URI_DRIVEN_SCHEME is not coherent with the URI token = %u", (uint32_t)l_token));
                        ret_status = HTTP_API_E_INTERNAL_ERROR;
                    }
                }
                break;
            }

            default:
            {
                DBG_PRINT_E(("Security mode %u not supported", (uint32_t)l_security_mode));
                ret_status = HTTP_API_E_INTERNAL_ERROR;
            }
        }
    }

    *sac_session_type = l_sac_session_type;
    return ret_status;
}

SYSTEM_STATUS HTTP_SAC_getAuthUri(HTTP_API_Handle_t * sessionHandle,
                                  char ** auth_uri)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    char * l_auth_uri = NULL;
    size_t l_auth_uri_len = 0U;
    char * l_uri = NULL;
    char * ptr1 = NULL;
    char * ptr2 = NULL;

    DBG_DECLARE(("HTTP_SAC_getAuthUri"));

    /* Get the client uri */
    (void)HTTP_SAC_GetUri(sessionHandle,&l_uri); /* Cannot fail */

    /* Extract the auth uri from the client uri */
    ptr1 = strstr(l_uri,gHTTP_AuthSrvUriToken);
    if(NULL != ptr1)
    {
        /* Move start pointer to the byte following '=' */
        ptr1 = strchr(ptr1,'=');  /* Cannot be NULL at this point */
        if(NULL != ptr1)
        {
            ptr1++;
        }

        /* Look for '\0' or '&' or '#' */
        if(NULL != ptr1)
        {
            if(NULL == (ptr2 = strchr(ptr1,(int)'&')))
            {
                if(NULL == (ptr2 = strchr(ptr1,(int)'#')))
                {
                    ptr2 = strchr(ptr1,(int)'\0');
                }
            }
        }

        /* The end pointer was found */
        if(NULL != ptr2)
        {
            if(NULL != ptr1)
            {
                l_auth_uri_len = ptr2 - ptr1;
                if(l_auth_uri_len > 0U)
                {
                    l_auth_uri_len++; /* Copy also the '\0' */
                    l_auth_uri = prvHTTP_MEMMAN_Calloc(1U,l_auth_uri_len);
                    if(NULL == l_auth_uri)
                    {
                        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
                        ret_status = HTTP_API_E_OUT_OF_MEMORY;
                    }
                    else
                    {
                        (void)snprintf(l_auth_uri,l_auth_uri_len,"%s",ptr1);
                    }
                }
            }
        }
        else
        {
            DBG_PRINT_E(("Client uri seems to be badbly formatted."));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    *auth_uri = l_auth_uri;
    return ret_status;
}

SYSTEM_STATUS HTTP_SAC_useSAC(HTTP_API_Handle_t * sessionHandle,
                              bool *useSAC)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    HTTP_API_SECURITY_MODE_t l_security_mode = HTTP_API_SECURITY_MODE_NONE;
    bool l_useSAC = true;
    char * l_uri = NULL;

    DBG_DECLARE(("HTTP_SAC_useSAC"));

    if(NULL != sessionHandle)
    {
        ret_status = HTTP_API_E_OK;

        (void)HTTP_GetSecurityMode(sessionHandle,
                                 (uint32_t *)&l_security_mode);

        switch (l_security_mode)
        {
            case HTTP_API_SECURITY_MODE_CLEAR_SCHEME:
                l_useSAC = false;
                break;

            case HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME:
                l_useSAC = false;
                break;

            case HTTP_API_SECURITY_MODE_URI_DRIVEN_SCHEME:
            {
                (void)HTTP_SAC_GetUri(sessionHandle,&l_uri); /* Cannot fail */

                if (HTTP_SAC_isSecuredTokenPresent(l_uri) == false)
                {
                    l_useSAC = false;
                }
                break;
            }

            default:
                break;
        }
    }

    DBG_PRINT_E(("sessionHandle:%d l_security_mode: %d l_useSAC: %d",
            sessionHandle, l_security_mode, l_useSAC));

    *useSAC = l_useSAC;
    return ret_status;
}

static bool HTTP_SAC_isSecuredTokenPresent (char *uri)
{
    bool result = false;
    bool l_1 = (NULL != strstr(uri,gHTTP_SecurityToken2));
    bool l_2 = (NULL != strstr(uri,gHTTP_SecurityToken3));

    (void)uri;

    result = (l_1 || l_2);

    return result;
}

HTTP_API_SECURITY_MODE_t HTTP_SAC_GetTokenFromUri(char *uri)
{
    HTTP_API_SECURITY_MODE_t l_token = HTTP_API_SECURITY_MODE_NONE;

    (void)uri;

    if(NULL != strstr(uri,gHTTP_SecurityToken1))
    {
        l_token = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;
    }

    if(NULL != strstr(uri,gHTTP_SecurityToken2))
    {
        l_token = HTTP_API_SECURITY_MODE_DRM_SCHEME;
    }

    if(NULL != strstr(uri,gHTTP_SecurityToken3))
    {
        l_token = HTTP_API_SECURITY_MODE_CA_SCHEME;
    }

    if(NULL != strstr(uri,gHTTP_SecurityToken4))
    {
        l_token = HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME;
    }

    return l_token;
}

SYSTEM_STATUS HTTP_SAC_HandleSyncPartProcessing(HTTP_SAC_Handle_t * sac_handle,
                                                           HTTP_SAC_Multipart_Data_t * multipart_data)
{
   SYSTEM_STATUS ret_status = HTTP_API_E_OK;
   SYSTEM_STATUS l_status;
   bool is_SAC = false;
   bool isSessionValid = false;
   HTTP_API_WriteCallback_t headerCb = NULL;

   DBG_ENTER(("HTTP_SAC_HandleSyncPartProcessing"));

   (void)sac_handle;

   /* Check if SAC session is valid */
   if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CheckSessionValidity(sac_handle->handle,
                                                                     is_SAC,
                                                                     &isSessionValid))))
   {
      DBG_PRINT_E(("HTTP_SAC_CheckSessionValidity failed, status = %#x", l_status));
      ret_status = l_status;
   }
   else if(false == isSessionValid)
   {
      DBG_PRINT_E(("SAC Session is not valid"));
   }
   /* Parse Part buffer to get part headers in a slist*/
   /* Save a pointer to the data field */
   else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Internal_PreparePart(multipart_data,
                                                                          sac_handle->multipart_hdl.boundary,
                                                                          sac_handle->headersOut->data))))
   {
      DBG_PRINT_E(("HTTP_SAC_PreparePart failed, status = %#x", l_status));
      ret_status = l_status;
   }
   /* Decrypt Data */
   else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Handle_Resp_Content(sac_handle->http_sac_info,
                                                                          multipart_data->HeaderList,
                                                                          multipart_data->data_array,
                                                                          multipart_data->data_len_array,
                                                                         (uint32_t)multipart_data->nb_buffer_parts))))
   {
      DBG_PRINT_E(("HTTP_SAC_Handle_Resp_Content failed, status = %#x", l_status));
      ret_status = l_status;
   }
   else
   {
      /* WP2585 [Begin] */
      char *body_buffer = NULL;
      size_t body_buffer_size = 0U;
      /* WP2585 [End] */

      if(false == sac_handle->dontSentdHeaders)
      {
         headerCb = sac_handle->client_header_write_cb;
      }

      /* WP2585 [Begin] */
      l_status = HTTP_Get_Body_Buffer(sac_handle->handle, &body_buffer);
      if(SYSTEM_STATUS_IS_OK(l_status))
      {
         if(NULL != body_buffer)
         {
            if(sac_handle->rcv_buffer == (uint8_t*)body_buffer)
            {
               l_status = HTTP_Get_Body_Buffer_Size(sac_handle->handle, &body_buffer_size);
               if(SYSTEM_STATUS_IS_OK(l_status))
               {
                  uint32_t count = 0;
                  uint32_t parts_len = 0;

#ifdef HTTP_BODY_BUFFER_DBG
                  DBG_PRINT_I(("[BODY_BUFFER] MULTI_PART data will be put together in body buffer\n"));
#endif

                  for(count = 0; count < (uint32_t)multipart_data->nb_buffer_parts; count++)
                  {
                     parts_len += multipart_data->data_len_array[count];
                  }

                  /* Copy multipart data to body buffer */
                  if(parts_len <= sac_handle->rcv_buffer_size)
                  {

                     int l_offset = 0;
                     for(count = 0; count < (uint32_t)multipart_data->nb_buffer_parts; count++)
                     {
                        (void)memcpy(sac_handle->rcv_buffer + l_offset, multipart_data->data_array[count], multipart_data->data_len_array[count]);
                        l_offset += multipart_data->data_len_array[count];
                     }

                     /* Call API client callbacks */
                     if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Response_Send(headerCb,
                                                                                sac_handle->client_header_write_cb_data,
                                                                                sac_handle->client_data_write_cb,
                                                                                sac_handle->client_data_write_cb_data,
                                                                                sac_handle->headersOut,
                                                                                &sac_handle->rcv_buffer,
                                                                                &parts_len,
                                                                                1U))))
                     {
                        DBG_PRINT_E(("HTTP_SAC_Response_Send failed, status = %#x", l_status));
                        ret_status = l_status;
                     }
                  }
                  else
                  {
                     /* Error should be notified to HTTP client */
                     ret_status = HTTP_API_E_FILESIZE_EXCEEDED;
                     DBG_PRINT_E(("Received file size is bigger than body buffer size\n"));
                  }
               }
               else
               {
                  ret_status = HTTP_API_E_INTERNAL_ERROR;
                  DBG_PRINT_E(("[BODY_BUFFER] Failure to get BODY_BUFFER_SIZE\n"));
               }

            }
            else
            {
               ret_status = HTTP_API_E_INTERNAL_ERROR;
               DBG_PRINT_E(("[BODY_BUFFER] SAC buffer is not set to body_buffer\n"));
            }
         }
         else
         {
            /* Call API client callbacks */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Response_Send(headerCb,
                                                                       sac_handle->client_header_write_cb_data,
                                                                       sac_handle->client_data_write_cb,
                                                                       sac_handle->client_data_write_cb_data,
                                                                       sac_handle->headersOut,
                                                                       multipart_data->data_array,
                                                                       multipart_data->data_len_array,
                                                                       (uint32_t)multipart_data->nb_buffer_parts))))
            {
               DBG_PRINT_E(("HTTP_SAC_Response_Send failed, status = %#x", l_status));
               ret_status = l_status;
            }
         }
      }
      else
      {
         ret_status = HTTP_API_E_INTERNAL_ERROR;
         DBG_PRINT_E(("Failure to get BODY_BUFFER\n"));
      }
      /* WP2585 [End] */

      sac_handle->dontSentdHeaders = true;
   }

   /* Destroy the multipart data */
   if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Internal_DestroyNodeFromData(multipart_data,
                                                                             sac_handle->multipart_hdl.body_part_list))))
   {
      DBG_PRINT_E(("HTTP_SAC_Internal_DestroyNodeFromData failed, status = %#x", l_status));
      ret_status = l_status;
   }

   DBG_RETURN(("HTTP_SAC_HandleSyncPartProcessing"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_HandleAsyncPartProcessing(HTTP_SAC_Handle_t * sac_handle,
                                                 HTTP_SAC_Multipart_Data_t * multipart_data)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status;
    bool is_SAC = false;
    bool isSessionValid = false;
    HTTP_API_WriteCallback_t headerCb = NULL;

    DBG_ENTER(("HTTP_SAC_HandleAsyncPartProcessing"));

    (void)sac_handle;
    (void)multipart_data;

    /* Check if SAC session is valid */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CheckSessionValidity(sac_handle->handle,
                                                                 is_SAC,
                                                                 &isSessionValid))))
    {
        DBG_PRINT_E(("HTTP_SAC_CheckSessionValidity failed, status = %#x", l_status));
        ret_status = l_status;
    }
    else if(false == isSessionValid)
    {
        DBG_PRINT_E(("SAC session is not valid"));
    }
    else
    {
        if(false == sac_handle->dontSentdHeaders)
        {
            headerCb = sac_handle->client_header_write_cb;
        }

        /* Call API client callbacks */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Response_Send(headerCb,
                                                                 sac_handle->client_header_write_cb_data,
                                                                 sac_handle->client_data_write_cb,
                                                                 sac_handle->client_data_write_cb_data,
                                                                 sac_handle->headersOut,
                                                                 multipart_data->data_array,
                                                                 multipart_data->data_len_array,
                                                                 (uint32_t)(multipart_data->nb_buffer_parts)))))
        {
            DBG_PRINT_E(("HTTP_SAC_Response_Send failed, status = %#x", l_status));
            ret_status = l_status;
        }
        sac_handle->dontSentdHeaders = true;
    }

    DBG_RETURN(("HTTP_SAC_HandleAsyncPartProcessing"), ret_status);
}

static void HTTP_SAC_SaveUriPath(const HTTP_API_Handle_t *handle, const char *uri)
{
    char *l_path = NULL;

    DBG_ENTER(("HTTP_SAC_SaveUriPath"));

    l_path = HTTP_SAC_GetPath(uri);

    if (l_path != NULL)
    {
        DBG_PRINT_I(("Save path: %s", l_path));
    }

    (void)HTTP_Set_UrlPath((HTTP_API_Handle_t *)handle,
                          (char *)l_path); /* Even if NULL, we can set it and save a non testable branch */

    DBG_VOID_RETURN(("HTTP_SAC_SaveUriPath"));
}

SYSTEM_STATUS HTTP_SAC_Handle_Req_Content(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_Method_t method = HTTPREQ_NONE;
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;
    SAC_ENCRYPTION_INFO sac_encryption_info = {0};
    uint8_t *security_item = NULL;
    uint32_t *security_item_token = NULL;
    HTTP_API_Slist_t * header_ptr = NULL;
    uint32_t count = 0U;

    uint8_t * security_items_in[HTTP_SAC_MAX_NUM_ITEMS_REQ] = {NULL};
    uint32_t security_items_in_len[HTTP_SAC_MAX_NUM_ITEMS_REQ] = {0U};
    uint32_t security_items_in_num = 0U;
    uint32_t idx = 0U;

    DBG_ENTER(("HTTP_SAC_Handle_Req_Content"));

    (void)vg_status;

    if(NULL == sac_handle)
    {
        DBG_PRINT_E(("sac_handle is NULL"));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_PrepareUri(sac_handle->handle,
                                                            (char **)&sac_handle->original_uri))))
    {
        DBG_PRINT_E(("HTTP_SAC_PrepareUri failed, status = %#x", l_status));
        ret_status = l_status;
    }
    /* Determine if the processing to be done */
    else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_GetMethod(sac_handle->handle,
                                                               &method))))
    {
        DBG_PRINT_E(("HTTP_SAC_GetMethod failed, status = %#x", l_status));
        ret_status = l_status;
    }
    else if(NULL == (sac_encryption_info.encryption_info.p_sac2_encrypt_info = prvHTTP_MEMMAN_Malloc(sizeof(SAC2_ENCRYPTION_INFO))))
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed for SAC encryption info"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else if(NULL == (sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_session_config =
                                                            prvHTTP_MEMMAN_Malloc(sizeof(SAC2_SESSION_CONFIG))))
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed for SAC session config info"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else if(NULL == (sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info =
                                                            prvHTTP_MEMMAN_Malloc(sizeof(SAC2_PACKET_INFO))))
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed for SAC packet info"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else
    {
        /* Memset the SAC2_SESSION_CONFIG */
        (void)memset(sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_session_config, 0, sizeof(SAC2_SESSION_CONFIG));

        /* Memset the SAC2_PACKET_INFO */
        (void)memset(sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info, 0, sizeof(SAC2_PACKET_INFO));

        /* Setting the SAC session type to encrypt information */
        sac_encryption_info.session_type = sac_handle->http_sac_info.sac_session_config.sac_type;

        /* Setting the Target URL to Session Config */
        sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_session_config->target_url = (uint8_t *)sac_handle->original_uri;

#ifdef HTTP_MEMMAN_USE_MACRO
        /* Setting the Malloc call back to Session Config */
        sac_encryption_info.encryption_info.p_sac2_encrypt_info->malloc_cb = (SAC_MALLOC_CB)HTTP_MEMMAN_Malloc;

        /* Setting the Free call back to Session Config */
        sac_encryption_info.encryption_info.p_sac2_encrypt_info->free_cb= (SAC_FREE_CB)HTTP_MEMMAN_Free;
#else /* HTTP_MEMMAN_USE_MACRO */
        /* Setting the Malloc call back to Session Config */
        sac_encryption_info.encryption_info.p_sac2_encrypt_info->malloc_cb = (SAC_MALLOC_CB)prvHTTP_MEMMAN_Malloc;

        /* Setting the Free call back to Session Config */
        sac_encryption_info.encryption_info.p_sac2_encrypt_info->free_cb= (SAC_FREE_CB)prvHTTP_MEMMAN_Free;
#endif /* HTTP_MEMMAN_USE_MACRO */

        /* Save path for cookie retrieving */
        HTTP_SAC_SaveUriPath(sac_handle->handle, sac_handle->client_uri);

        DBG_PRINT_I(("Method requested : %u", method));

        switch(method)
        {
            case HTTPREQ_POST:
            {
                /* Get the post data */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CopyPostfields(sac_handle->handle,
                                                                        (char **)&sac_handle->postfields,
                                                                        (size_t *)(&sac_handle->postfieldsize)))))
                {
                    DBG_PRINT_E(("HTTP_SAC_CopyPostfields failed, status = %#x", l_status));
                    ret_status = l_status;
                }
                else if(NULL != sac_handle->postfields)
                {
                    security_items_in[security_items_in_num]     = ((uint8_t *)((void *)sac_handle->postfields));
                    security_items_in_len[security_items_in_num] = (uint32_t)(sac_handle->postfieldsize);
                    idx = security_items_in_num;
                    security_items_in_num++;

                    /* There are data to encrypt */
                    sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->data_items =
                                                                            security_items_in;

                    /* Data length for encryption */
                    sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->data_item_len =
                                                                            (ULONG *)security_items_in_len;

                    /* Number of data items for encryption */
                    sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->num_data_items =
                                                                            security_items_in_num;

                    /* Get the http body length */
                    for(count=0; count < security_items_in_num; count++)
                    {
                        sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->http_body_len +=
                                                                            security_items_in_len[count];
                    }
                }
                break;
            }

            case HTTPREQ_PUT:
            {
                if(0U != (uint32_t)(sac_handle->snd_buffer_size_used))
                {
                    security_items_in[security_items_in_num] = ((uint8_t *)((void *)sac_handle->snd_buffer));
                    security_items_in_len[security_items_in_num] = (uint32_t)(sac_handle->snd_buffer_size_used);
                    idx = security_items_in_num;
                    security_items_in_num++;

                    /* There are data to encrypt */
                    sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->data_items =
                                                                    security_items_in;

                    /* Data length for encryption */
                    sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->data_item_len =
                                                                    (ULONG *)security_items_in_len;

                    /* Number of data items for encryption */
                    sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->num_data_items =
                                                                    security_items_in_num;

                    /* Get the http body length */
                    for(count=0; count < security_items_in_num; count++)
                    {
                        sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->http_body_len +=
                                                                    security_items_in_len[count];
                    }
                }
                else
                {
                    l_status = HTTP_API_E_INTERNAL_ERROR;
                }
                break;
            }

            default:
            {
                /* No data to encrypt So no need to take of any action*/
                break;
            }
        }
        /* Encrypt and sign the data */
        if(SYSTEM_STATUS_IS_OK(l_status))
        {
            if (CA_VGDRM_STATUS_OK != (vg_status = CA_DRM_EncryptPacket( sac_handle->http_sac_info.sac_session_handle,
                                                                      &sac_encryption_info)))
            {
                DBG_PRINT_E(("CA_DRM_EncryptPacket failed, status = %#x", vg_status));
                ret_status = HTTP_API_E_INTERNAL_ERROR;
            }
            else
            {
                DBG_PRINT_I(("Call to CA_DRM_EncryptPacket was Success"));

                switch(method)
                {
                    case HTTPREQ_POST:
                        /* Update the postfield size as it has been reduced by VGC */
                        if(sac_handle->postfieldsize >= (long)security_items_in_len[idx])
                        {
                            sac_handle->postfieldsize = (long)security_items_in_len[idx];
                        }
                        break;

                    case HTTPREQ_PUT:
                        /* Update the upload buffer size as it has been reduced by VGC */
                        if(sac_handle->snd_buffer_size_used >= security_items_in_len[idx])
                        {
                            sac_handle->snd_buffer_size_used = security_items_in_len[idx];
                        }
                        break;

                    default:
                        /* Nothing to Update */
                        break;

                }
            }
        }

        if(SYSTEM_STATUS_IS_OK(ret_status))
        {
            security_item = sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info;
            security_item_token = (uint32_t *)StrTok((char **)&security_item,"\r\n");

            /* Add headers to the http slist */
            while(security_item_token != NULL)
            {
                if(NULL == (sac_handle->headersIn = HTTP_API_SlistAppend(sac_handle->headersIn,
                                                                       (const char *)security_item_token)))
                {
                    DBG_PRINT_E(("HTTP_API_SlistAppend failed during addition of headers to the http slist"));
                    ret_status = HTTP_API_E_INTERNAL_ERROR;
                    break;
                }
                else
                {
                    security_item_token = (uint32_t *)StrTok((char **)&security_item,"\r\n");
                }
            }

            /* Add client headers to the http slist */
            header_ptr = sac_handle->client_headers;
            while(NULL != header_ptr)
            {
                /* A copy of the header is made through this API */
                if(NULL == (sac_handle->headersIn = HTTP_API_SlistAppend(sac_handle->headersIn,
                                                                        (const char *)header_ptr->data)))
                {
                    DBG_PRINT_E(("HTTP_API_SlistAppend failed while copy is made"));
                    ret_status = HTTP_API_E_INTERNAL_ERROR;
                    break;
                }
                header_ptr = header_ptr->next;
            }
        }
    }

    if((NULL != sac_handle) && (NULL != sac_handle->original_uri))
    {
        prvHTTP_MEMMAN_Free(sac_handle->original_uri);
        sac_handle->original_uri = NULL;
    }

    /* Free SAC2 Encryption info */
    if(NULL != sac_encryption_info.encryption_info.p_sac2_encrypt_info)
    {
        /* Free SAC2 Encryption Packet info */
        if(NULL != sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info)
        {
            /* Free all header buffers */
            if(NULL != sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info)
            {
                (void)prvHTTP_MEMMAN_Free(sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info);
                sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info = NULL;
            }

            (void)prvHTTP_MEMMAN_Free(sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info);
            sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_packet_info = NULL;
        }

        /* Free SAC2 Session config */
        if(NULL != sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_session_config)
        {
            (void)prvHTTP_MEMMAN_Free(sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_session_config);
            sac_encryption_info.encryption_info.p_sac2_encrypt_info->p_sac2_session_config = NULL;
        }

        (void)prvHTTP_MEMMAN_Free(sac_encryption_info.encryption_info.p_sac2_encrypt_info);
        sac_encryption_info.encryption_info.p_sac2_encrypt_info = NULL;
    }

    DBG_RETURN(("HTTP_SAC_Handle_Req_Content"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_Handle_Resp_Content(HTTP_SAC_SESSION_INFO http_sac_handle,
                                                     HTTP_API_Slist_t * slist,
                                                     uint8_t ** data,
                                                     uint32_t * data_len,
                                                     uint32_t nb_part)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;
    HTTP_API_Slist_t * header_cursor = NULL;
    int32_t header_len = 0;
    SAC_DECRYPTION_INFO *sac_decryption_info = NULL;
    uint8_t *header_data = NULL;
    uint8_t *header_data_backup = NULL;

#if defined DEBUG || defined RELEASE_DBG /* For debugging purposes */
    uint32_t i = 0U;
#endif /* defined DEBUG || defined RELEASE_DBG */

    DBG_ENTER(("HTTP_SAC_Handle_Resp_Content"));

    (void)vg_status;

#if defined DEBUG || defined RELEASE_DBG
    DBG_PRINT_I(("nb_part : %d",nb_part));

    for(i = 0U; i < nb_part; i++)
    {
        DBG_PRINT_I(("data[%d] : %#x",i,data[i]));
        DBG_PRINT_I(("data_len[%d] : %d",i,data_len[i]));
    }
#endif /* defined DEBUG || defined RELEASE_DBG */

#if 0 /* For debugging purposes */
   for(i = 0U; i < nb_part; i++)
   {
      int u = 0;
      unsigned char * ptr = data[i];
      printf("data[%d] (%u): \n",i,data_len[i]);
      for(u = 0; u < data_len[i]; u++)
      {
         printf("%02x ",*ptr);
         ptr += sizeof(char);
      }
      printf("\r\n");
   }
#endif /* 0 */

    header_cursor = slist;

    /* Calculating the size of http header item */
    while (NULL != header_cursor)
    {
        header_len += (uint32_t)strlen(header_cursor->data);  /* header includes \r\n */

        /* Traversing to next header */
        header_cursor = header_cursor->next;
    }

    if(NULL == (sac_decryption_info = prvHTTP_MEMMAN_Malloc(sizeof(SAC_DECRYPTION_INFO))))
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else if(NULL == (sac_decryption_info->decryption_info.p_sac2_decrypt_info = prvHTTP_MEMMAN_Malloc(sizeof(SAC2_DECRYPTION_INFO))))
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else if(NULL == (header_data = prvHTTP_MEMMAN_Malloc(header_len + 1U)))  /* for NULL terminated string */
    {
        DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else
    {
        /* memset the SAC2_DECRYPTION_INFO */
        memset(sac_decryption_info->decryption_info.p_sac2_decrypt_info, 0, sizeof(SAC2_DECRYPTION_INFO));

        /* Getting the first node of header */
        header_cursor = slist;

        /* Taking the backup of header_data pointer */
        header_data_backup = header_data;

        /* Fill the array */
        while (NULL != header_cursor)
        {
            /* Copying the header data to */
            memcpy(header_data_backup, header_cursor->data, strlen(header_cursor->data));

            /* traversing to the location for copying the next header item */
            header_data_backup += (uint32_t)strlen(header_cursor->data);  /* header includes \r\n */

            /* Traversing to next header */
            header_cursor = header_cursor->next;
        }

        header_data[header_len] = '\0'; /* NULL terminated header string */

        /* Setting the SAC session type */
        sac_decryption_info->session_type = http_sac_handle.sac_session_config.sac_type;

        /* Setting the http header info length */
        sac_decryption_info->decryption_info.p_sac2_decrypt_info->sac2_packet_info.http_header_len = header_len;

        /* Setting the http header info */
        sac_decryption_info->decryption_info.p_sac2_decrypt_info->sac2_packet_info.http_headers_info = header_data;

        /* Setting the data items */
        sac_decryption_info->decryption_info.p_sac2_decrypt_info->sac2_packet_info.data_items = data;

        /* Setting the data items length */
        sac_decryption_info->decryption_info.p_sac2_decrypt_info->sac2_packet_info.data_item_len = (ULONG *)data_len;

        /* Setting the number of data of items */
        sac_decryption_info->decryption_info.p_sac2_decrypt_info->sac2_packet_info.num_data_items = nb_part;

        /* Setting the http status */
        /* As the status is the part of header, we need to hardcode the status to -1 */
        sac_decryption_info->decryption_info.p_sac2_decrypt_info->sac2_packet_info.http_status = -1;

        /* Decryption of data*/
        if (CA_VGDRM_STATUS_OK != (vg_status = CA_DRM_DecryptPacket(http_sac_handle.sac_session_handle, sac_decryption_info)))
        {
          DBG_PRINT_E(("CA_DRM_DecryptPacket failed, status = %#x", vg_status));
          ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
          DBG_PRINT_I(("Call to CA_DRM_DecryptPacket was Success"));
        }
    }

    /* Free SAC Decryption info */
    if(NULL != sac_decryption_info)
    {
        /* Free SAC2 Decryption packet info */
        if(NULL != sac_decryption_info->decryption_info.p_sac2_decrypt_info)
        {
            (void)prvHTTP_MEMMAN_Free(sac_decryption_info->decryption_info.p_sac2_decrypt_info);
            sac_decryption_info->decryption_info.p_sac2_decrypt_info = NULL;
        }

        (void)prvHTTP_MEMMAN_Free(sac_decryption_info);
        sac_decryption_info = NULL;
    }

    /* Free the header info */
    if(NULL != header_data)
    {
        (void)prvHTTP_MEMMAN_Free(header_data);
        header_data = NULL;
    }

    DBG_RETURN(("HTTP_SAC_Handle_Resp_Content"), ret_status);
}

/* Prepare uri */
SYSTEM_STATUS HTTP_SAC_PrepareUri(HTTP_API_Handle_t *handle,
                                  char ** uri)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status;
    char * uri_int = NULL;
    uint32_t uri_int_len = 0U;
    char * uri_ref = NULL;
    char * port_start = NULL;
    char * port_end = NULL;
    bool port_found = false;
    char * path = NULL;
    char * query = NULL;
    char * fragment = NULL;
    char ** token_startptr_array = NULL;
    char ** token_endptr_array = NULL;
    bool * token_keep_array = NULL;
    uint32_t token_array_len = 0U;
    uint32_t tokenToKeep = 0U;
    int i = 0;
    char port_str[PORT_STRING_MAX_LEN];
    uint16_t port = 0U;
    size_t length_to_copy = 0U;

    DBG_ENTER(("HTTP_SAC_PrepareUri"));

    /* Get the original uri */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_GetUri(handle,
                                                   &uri_ref))))
    {
        DBG_PRINT_E(("HTTP_SAC_GetUri failed, status = %#x", l_status));
        ret_status = l_status;
    }
    else if(NULL == uri_ref)
    {
        DBG_PRINT_E(("No uri was set"));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        DBG_PRINT_I(("uri before modification : %s", uri_ref));

        uri_int_len = (uint32_t)strlen(uri_ref) + PORT_STRING_MAX_LEN;

        /* Allocate a buffer to copy the original uri */
        if((NULL == (uri_int = prvHTTP_MEMMAN_Malloc(uri_int_len))))
        {
            DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
            ret_status = HTTP_API_E_OUT_OF_MEMORY;
        }
        else
        {
            (void)memset((uint8_t *)uri_int,0,(size_t)uri_int_len);

            /* Check if user has set the port option */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_GetPort(handle,
                                                              &port))))
            {
                DBG_PRINT_E(("HTTP_SAC_GetPort failed, status = %#x", l_status));
                ret_status = l_status;
            }
            else
            {
                /* Get port delimiters */
                (void)HTTP_SAC_GetPortBoundariesFromUri(uri_ref,
                                                        &port_start,
                                                        &port_end,
                                                        &port_found);

                /* Get fragment string */
                path = HTTP_SAC_GetPath(uri_ref);
                if(NULL != path)
                {
                   DBG_PRINT_I(("path : %s", path));
                }

                /* Get query string */
                query = HTTP_SAC_GetQuery(uri_ref);
                if(NULL != query)
                {
                    DBG_PRINT_I(("query : %s", query));
                }

                /* Get fragment string */
                fragment = HTTP_SAC_GetFragment(uri_ref);
                if(NULL != fragment)
                {
                    DBG_PRINT_I(("fragment : %s", fragment));
                }

                if(NULL != query)
                {
                    /* Get tokens pointers */
                    (void)HTTP_SAC_GetTokens(query,
                                            &token_startptr_array,
                                            &token_endptr_array,
                                            &token_keep_array,
                                            &token_array_len);

                    /*  Skip the security token */
                    (void)HTTP_SAC_DisableToken(gHTTP_SecurityToken,
                                               token_startptr_array,
                                               token_endptr_array,
                                               token_keep_array,
                                               token_array_len);

                    /* Skip the auth uri token*/
                    (void)HTTP_SAC_DisableToken(gHTTP_AuthSrvUriToken,
                                               token_startptr_array,
                                               token_endptr_array,
                                               token_keep_array,
                                               token_array_len);
                }

                DBG_PRINT_I(("port_found : %d", port_found));
                DBG_PRINT_I(("port : %u", port));

                /* Copy the first part : http://IP   */
                if(true == port_found)
                {
                    length_to_copy = port_start - uri_ref;

                    (void)strncat(uri_int,uri_ref,length_to_copy);

                    if(0U != port)
                    {
                        /* Create port string */
                        (void)snprintf(port_str,PORT_STRING_MAX_LEN,":%u",port);

                        length_to_copy = strlen(port_str);
                        (void)strncat(uri_int,port_str,length_to_copy);
                    }
                    else
                    {
                        length_to_copy = port_end - port_start;
                        (void)strncat(uri_int,port_start,length_to_copy);
                    }
                }
                else
                {
                    if(NULL != path)
                    {
                        length_to_copy = path  - uri_ref;
                    }
                    else if(NULL != query)
                    {
                        length_to_copy = query - uri_ref;
                    }
                    else if(NULL != fragment)
                    {
                        length_to_copy = fragment  - uri_ref;
                    }
                    else
                    {
                        length_to_copy = strlen(uri_ref);
                    }

                    (void)strncat(uri_int,uri_ref,length_to_copy);

                    if(0U != port)
                    {
                        /* Create port string */
                        (void)snprintf(port_str,PORT_STRING_MAX_LEN,":%u",port);

                        length_to_copy = strlen(port_str);
                        (void)strncat(uri_int,port_str,length_to_copy);
                    }
                }

                /********* process path *************/
                if(NULL != path)
                {
                    if((NULL == query) &&
                        (NULL == fragment))
                    {
                        length_to_copy = strlen(path);
                    }
                    else if((NULL == query) &&
                        (NULL != fragment))
                    {
                        length_to_copy = fragment - path;
                    }
                    else if(NULL != query)
                    {
                        length_to_copy = query - path;
                    }
                    else
                    {
                        /* Misra */
                    }

                   (void)strncat(uri_int,path,length_to_copy);
                }

                /********* process query modification *************/
                /* Handle query part */
                if(NULL != query)
                {
                    if((NULL != token_startptr_array) &&
                         (NULL != token_endptr_array) &&
                         (NULL != token_keep_array))
                    {
                        /* Is there some tokens to keep ?*/
                        (void)HTTP_SAC_TokensToKeep(token_keep_array,
                                                  token_array_len,
                                                  &tokenToKeep);

                        if(0U < tokenToKeep)
                        {
                            (void)strncat(uri_int,"?",1U);
                            for(i = 0; i < (int)token_array_len; i++)
                            {
                                if(true == token_keep_array[i])
                                {
                                    DBG_PRINT_I(("token_startptr_array[%d] : %s", i,token_startptr_array[i]));
                                    DBG_PRINT_I(("token_endptr_array[%d] : %s", i,token_endptr_array[i]));

                                    length_to_copy = token_endptr_array[i] - token_startptr_array[i];
                                    length_to_copy++;
                                    (void)strncat(uri_int,token_startptr_array[i],length_to_copy);
                                    tokenToKeep--;

                                    if(0U == tokenToKeep)
                                    {
                                        break;
                                    }
                                    else
                                    {
                                        (void)strncat(uri_int,"&",1U);
                                    }
                                }
                            }
                        }
                    }
                }

                /********* process fragment *************/
                /* Handle fragment part */
                if(NULL != fragment)
                {
                    length_to_copy = strlen(fragment);
                    (void)strncat(uri_int,fragment,length_to_copy);
                }

                /* Destroy arrays */
                (void)HTTP_SAC_DestroyTokens(&token_startptr_array,
                                         &token_endptr_array,
                                         &token_keep_array);
            }
        }
    }

    if(NULL != uri_int)
    {
        DBG_PRINT_I(("uri after modification : %s", uri_int));
    }

    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        if(NULL != uri_int)
        {
            (void)prvHTTP_MEMMAN_Free(uri_int);
            uri_int = NULL;
        }
    }

    *uri = uri_int;

    DBG_RETURN(("HTTP_SAC_PrepareUri"), ret_status);
}

/* Look for Port boundaries in a uri */
SYSTEM_STATUS HTTP_SAC_GetPortBoundariesFromUri(char * uri,
                                                char ** start,
                                                char ** end,
                                                bool * found)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    char * ptr1 = NULL;
    char * ptr2 = NULL;
    char * ptr3 = NULL;
    char * limit = NULL;
    ptrdiff_t len = 0;
    bool should_continue = false;

    (void)uri;

    *start = NULL;
    *end = NULL;
    *found = false;

    ptr1 = strstr(uri,"://");
    if(NULL != ptr1)
    {
        ptr1 = ptr1 + strlen("://");
        ptr2 = strchr(ptr1,'/');
        if(NULL != ptr2)
        {
            /* Find the limit */
            limit = strchr(uri,'?');
            if(NULL != limit)
            {
                len = limit - ptr2;
                if(0 > len)
                {
                    ptr2 = limit;
                }
            }
            should_continue = true;
        }
        else if(NULL != (ptr2 = strchr(uri,'?')))
        {
            should_continue = true;
        }
        else if(NULL != (ptr2 = strchr(uri,'#')))
        {
            should_continue = true;
        }
        else
        {
            ptr2 = uri + strlen(uri);
            should_continue = true;
        }

        if(true == should_continue)
        {
            /* Look for ':' */
            ptr3 = strchr(ptr1,(int)':');
            if(NULL != ptr3)
            {
                /* Check that ':' is not in the path */
                len = ptr2 - ptr3;
                if(0 < len)
                {
                    /* The port was found in the uri */
                    *start = ptr3;
                    *end = ptr2;
                    *found = true;
                }
            }
        }
    }

    return ret_status;
}

char *HTTP_SAC_GetPath(const char * uri)
{
    char *ptr = NULL;
    char *tmp = NULL;
    ptrdiff_t len = 0;

    if(NULL == uri)
    {
        return NULL;
    }

    ptr = (char *)strstr(uri,"://");

    if(NULL != ptr)
    {
        ptr = ptr + strlen("://");
        ptr = strchr(ptr,'/');
        tmp = strchr((char*)uri,'?');
        if((NULL != tmp)
            && (NULL != ptr))
        {
            len = tmp - ptr;
            if(0 > len)
            {
                ptr = NULL;
            }
        }
    }
    return ptr;
}

char *HTTP_SAC_GetQuery(const char * uri)
{
    char *ptr = (char *)strchr(uri,'?');
    return ptr;
}

char *HTTP_SAC_GetFragment(const char * uri)
{
    char *ptr = (char *)strchr(uri,'#');
    return ptr;
}

SYSTEM_STATUS HTTP_SAC_GetTokens(char * query,
                                 char *** token_startptr_array,
                                 char *** token_endptr_array,
                                 bool ** token_keep_array,
                                 uint32_t * token_array_len)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    char * ptr1 = NULL;
    char * ptr2 = NULL;
    char ** l_token_startptr_array = NULL;
    char ** l_token_endptr_array = NULL;
    bool * l_token_keep_array = NULL;
    uint32_t l_token_array_len = 0U;
    int done = 0;
    uint32_t count = 0U;

    count++;
    ptr1 = query;
    ptr1++;
    while(done != 1)
    {
        ptr2 = strchr(ptr1,'&');
        if(NULL == ptr2)
        {
            ptr2 = strchr(ptr1,'#');
            if(NULL == ptr2)
            {
                ptr2 = strchr(ptr1,'\0');  /* Cannot be NULL */
            }
            done = 1;
        }

        if(1 != done)
        {
            count++;
        }

        ptr1 = ptr2;
        if(NULL != ptr1)
        {
            ptr1++;
            ptr1++;
        }
    }

    /* alloc needed arrays */
    l_token_startptr_array = prvHTTP_MEMMAN_Calloc(1U,(size_t)(count * sizeof(char*)));
    if(NULL == l_token_startptr_array)
    {
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else if(NULL == (l_token_endptr_array = prvHTTP_MEMMAN_Calloc(1U,(size_t)(count * sizeof(char*)))))
    {
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else if(NULL == (l_token_keep_array = prvHTTP_MEMMAN_Calloc(1U,(size_t)(count * sizeof(bool)))))
    {
        ret_status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else
    {
        /* Fill the arrays and enlarge them when needed */
        ptr1 = query;
        ptr1++;
        done = 0;
        while(done != 1)
        {
            ptr2 = strchr(ptr1,'&');
            if(NULL == ptr2)
            {
                ptr2 = strchr(ptr1,'#');
                if(NULL == ptr2)
                {
                    ptr2 = strchr(ptr1,'\0');  /* Cannot be NULL */
                }

                done = 1;
            }

            if(NULL != ptr2)
            {
                ptr2--;
            }

            if(l_token_array_len < count)
            {
                l_token_endptr_array[l_token_array_len] = ptr2;

                l_token_startptr_array[l_token_array_len] = ptr1;

                l_token_keep_array[l_token_array_len] = true;
            }
            else
            {
                ret_status = HTTP_API_E_INTERNAL_ERROR;
                break;
            }

            l_token_array_len++;

            ptr1 = ptr2;
            if(NULL != ptr1)
            {
                ptr1++;
                ptr1++;
            }
        }
    }

    *token_startptr_array = l_token_startptr_array;
    *token_endptr_array = l_token_endptr_array;
    *token_keep_array = l_token_keep_array;
    *token_array_len = l_token_array_len;

    return ret_status;
}

SYSTEM_STATUS HTTP_SAC_DestroyTokens(char *** token_startptr_array,
                                     char *** token_endptr_array,
                                     bool ** token_keep_array)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;

    if(NULL != *token_startptr_array)
    {
        (void)prvHTTP_MEMMAN_Free(*token_startptr_array);
        *token_startptr_array = NULL;
    }

    if(NULL != *token_endptr_array)
    {
        (void)prvHTTP_MEMMAN_Free(*token_endptr_array);
        *token_endptr_array = NULL;
    }

    if(NULL != *token_keep_array)
    {
        (void)prvHTTP_MEMMAN_Free(*token_keep_array);
        *token_keep_array = NULL;
    }

    return ret_status;
}

SYSTEM_STATUS HTTP_SAC_DisableToken(char * token,
                                    char ** token_startptr_array,
                                    char ** token_endptr_array,
                                    bool * token_keep_array,
                                    uint32_t token_array_len)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    int i = 0;
    int l_size = 0;
    char * ptr = NULL;

    DBG_ENTER(("HTTP_SAC_DisableToken"));
    DBG_PRINT_PARAMS(("token : %s", token));
    DBG_PRINT_PARAMS(("token_array_len : %u", token_array_len));

    (void)token;
    (void)token_startptr_array;
    (void)token_endptr_array;

    for(i = 0; i < (int)token_array_len ; i++)
    {
        if(NULL != (ptr = strstr(token_startptr_array[i],token)))
        {
            l_size = token_endptr_array[i] - ptr;
            if(0 <= (int)l_size)
            {
                token_keep_array[i] = false;
                break;
            }
        }
    }

    DBG_RETURN(("HTTP_SAC_DisableToken"), ret_status);
}

SYSTEM_STATUS HTTP_SAC_TokensToKeep(bool * token_keep_array,
                                    uint32_t token_array_len,
                                    uint32_t * tokenToKeep)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    uint32_t l_tokenToKeep = 0U;
    int i = 0;

    (void)token_keep_array;

    if(NULL != token_keep_array)
    {
        for(i = 0; i < (int)token_array_len ; i++)
        {
            if(true == token_keep_array[i])
            {
                l_tokenToKeep++;
            }
        }
    }

    *tokenToKeep = l_tokenToKeep;

    return ret_status;
}

SYSTEM_STATUS HTTP_SAC_CopyPostfields(HTTP_API_Handle_t *handle,
                                      char ** postfields_original,
                                      size_t * postfields_original_len)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    uint32_t isPost = 0U;
    char * post_data = NULL;
    char * postfields_original_int = NULL;
    size_t postfields_original_len_int = 0U;

    DBG_ENTER(("HTTP_SAC_CopyPostfields"));

    if(NULL != handle)
    {
        /* check if there is a postfield to save */
        /* Accessors cannot fail if session handle is not NULL */
        (void)HTTP_SAC_RequestIsPost(handle,
                                   &isPost);
        if(0U != isPost)
        {
            /* Get the post data */
            (void)HTTP_SAC_PostfieldGet(handle,
                                     (char **)&post_data);

            (void)HTTP_SAC_PostSizeGet(handle,
                                    (size_t *)&postfields_original_len_int);

            if (postfields_original_len_int != 0U)
            {
                if((NULL == (postfields_original_int = prvHTTP_MEMMAN_Malloc(postfields_original_len_int))))
                {
                    DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
                    ret_status = HTTP_API_E_OUT_OF_MEMORY;
                }
                else
                {
                    (void)memset((uint8_t *)postfields_original_int,0,(size_t)postfields_original_len_int);

                    if (NULL != post_data)
                    {
                        (void)memcpy(postfields_original_int,post_data,postfields_original_len_int);
                    }
                    else
                    {
                        DBG_PRINT_E(("POST FIELDS is NULL\n"));
                        ret_status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
                    }
                }

                if(!SYSTEM_STATUS_IS_OK(ret_status))
                {
                    if(NULL != postfields_original_int)
                    {
                        (void)prvHTTP_MEMMAN_Free(postfields_original_int);
                        postfields_original_int = NULL;
                    }
                }
            }
        }
    }

    *postfields_original = postfields_original_int;
    *postfields_original_len = postfields_original_len_int;

    DBG_RETURN(("HTTP_SAC_CopyPostfields"), ret_status);
}

#if 0 /* Both 7.15.2 and 7.21.3 can be used acording to the defines CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH and HTTP_CURL_SGW */
#if !defined (CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH) && !defined (HTTP_CURL_SGW)
SYSTEM_STATUS HTTP_SAC_CopyUri(HTTP_API_Handle_t *handle,
                               char ** uri)
{
   SYSTEM_STATUS ret_status = HTTP_API_E_OK;
   SYSTEM_STATUS l_status;
   char * uri_ref = NULL;
   char * uri_int = NULL;
   size_t uri_int_len = 0U;

   DBG_ENTER(("HTTP_SAC_CopyUri"));

   if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_GetUri(handle,
                                                       &uri_ref))))
   {
      DBG_PRINT_E(("HTTP_SAC_GetUri failed, status = %#x", l_status));
      ret_status = l_status;
   }
   else
   {
      uri_int_len = strlen(uri_ref) + 1U;  /* \0 */
      if((NULL == (uri_int = prvHTTP_MEMMAN_Malloc(uri_int_len))))
      {
         DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
         ret_status = HTTP_API_E_OUT_OF_MEMORY;
      }
      else
      {
         (void)memset((uint8_t *)uri_int,0,(size_t)uri_int_len);
         (void)strncpy(uri_int,uri_ref,uri_int_len);
      }

      if(!SYSTEM_STATUS_IS_OK(ret_status))
      {
         if(NULL != uri_int)
         {
            (void)prvHTTP_MEMMAN_Free(uri_int);
            uri_int = NULL;
         }
      }
   }

   *uri = uri_int;

   DBG_RETURN(("HTTP_SAC_CopyUri"), ret_status);
}
#endif
#else /* In all case 7.21.3 is used */
SYSTEM_STATUS HTTP_SAC_CopyUri(HTTP_API_Handle_t *handle,
                               char ** uri)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status;
    char * uri_ref = NULL;
    char * uri_int = NULL;
    size_t uri_int_len = 0U;

    DBG_ENTER(("HTTP_SAC_CopyUri"));

    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_GetUri(handle,
                                                   &uri_ref))))
    {
        DBG_PRINT_E(("HTTP_SAC_GetUri failed, status = %#x", l_status));
        ret_status = l_status;
    }
    else
    {
        uri_int_len = strlen(uri_ref) + 1U;  /* \0 */
        if((NULL == (uri_int = prvHTTP_MEMMAN_Malloc(uri_int_len))))
        {
            DBG_PRINT_E(("prvHTTP_MEMMAN_Malloc failed"));
            ret_status = HTTP_API_E_OUT_OF_MEMORY;
        }
        else
        {
            (void)memset((uint8_t *)uri_int,0,(size_t)uri_int_len);
            (void)strncpy(uri_int,uri_ref,uri_int_len);
        }

        if(!SYSTEM_STATUS_IS_OK(ret_status))
        {
            if(NULL != uri_int)
            {
                (void)prvHTTP_MEMMAN_Free(uri_int);
                uri_int = NULL;
            }
        }
    }

    *uri = uri_int;

    DBG_RETURN(("HTTP_SAC_CopyUri"), ret_status);
}
#endif

/* Get multipart flag */
void HTTP_SAC_IsMultipart(HTTP_SAC_Handle_t * sac_handle,
                          bool * isMultipart)
{
    (void)sac_handle;

    *isMultipart = false;

    if(NULL != sac_handle)
    {
        if(true == sac_handle->multipart_hdl.is_multipart)
        {
            *isMultipart = true;
        }
    }
}

/**************************************************************/

/************* Internal callbacks for SAC *****************/
size_t HTTP_SAC_Internal_sync_write_callback(char *buffer,
                                             size_t size,
                                             size_t nitems,
                                             void *outstream)
{
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   size_t ret = 0U;
   HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)outstream;
   SYSTEMUTIL_DLIST_ListNode_t l_cursor_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   HTTP_SAC_Multipart_Data_t *l_data = NULL;
   size_t l_packetSize = 0U;
   size_t l_bufferSize = 0U;
   uint8_t *l_buffer = NULL;
   uint32_t offset = 0U;
   char *body_buffer = NULL;
   size_t body_buffer_size =  0U;

   DBG_ENTER(("HTTP_SAC_Internal_sync_write_callback"));

   (void)buffer;
   (void)l_status;

   l_packetSize = size * nitems;

   l_status = HTTP_Get_Body_Buffer(sac_handle->handle, &body_buffer);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      if(NULL != body_buffer)
      {
         (void)HTTP_Get_Body_Buffer_Size(sac_handle->handle, &body_buffer_size);
      }
   }

#if 0 /* For debugging purposes */
   int u = 0;
   unsigned char * ptr = (unsigned char *)buffer;
   printf("writeCB buffer (%u): \r\n",l_packetSize);
   for(u = 0; u < l_packetSize; u++)
   {
      printf("%02x ",*ptr);
      ptr += sizeof(char);
   }
   printf("\r\n");
#endif

   if(NULL != sac_handle)
   {
      DBG_PRINT_I(("sac_handle->multipart_hdl.is_multipart : %d",sac_handle->multipart_hdl.is_multipart));

      if(false == sac_handle->multipart_hdl.is_multipart)
      {
         /* Copy the content of the buffer to the big internal receive buffer */
         /* check if size doesn't exceed buffer size*/
         offset = sac_handle->rcv_buffer_offset + l_packetSize;
         if((NULL == body_buffer) && (HTTP_BIG_BUFFER_MAX_SIZE < offset)) /* When body buffer is not used received data should not exceed 500 kB */
         {
            DBG_PRINT_E(("Body Content with size superior to 500kB !!"));
            ret = 0xFFFFFFFFU;
         }
         else
         {
            ret = l_packetSize;

            if(offset > sac_handle->rcv_buffer_size)
            {
               if(NULL != body_buffer)
               {
                  /* WP2585 */
                  /* abort download and notify error to client */
                  DBG_PRINT_E(("Received file size is greater than body buffer size(body_buffer_size=%u, offset=%u)\n", sac_handle->rcv_buffer_size, offset));
                  ret = 0xFFFFFFFFU;
               }
               else
               {
                  l_bufferSize = (size_t)sac_handle->rcv_buffer_offset + l_packetSize;
                  l_buffer = prvHTTP_MEMMAN_Realloc(sac_handle->rcv_buffer, l_bufferSize);

                  if(NULL == l_buffer)
                  {
                     DBG_PRINT_E(("Impossible to reallocate new buffer for input file!!"));
                     ret = 0xFFFFFFFFU;
                  }
                  else
                  {
                     DBG_PRINT_I(("New buffer of %u bytes reallocated for input file", l_bufferSize));

                     (void)memcpy(l_buffer + sac_handle->rcv_buffer_offset , buffer, l_packetSize );

                     sac_handle->rcv_buffer = l_buffer;
                     sac_handle->rcv_buffer_size = l_bufferSize;
                     sac_handle->rcv_buffer_offset += l_packetSize;
                  }
               }
            }
            else
            {
               /* Copy the received data to the buffer */
               (void)memcpy(sac_handle->rcv_buffer + sac_handle->rcv_buffer_offset,
                            buffer,
                            l_packetSize);

               /* Update of the number of bytes received */
               sac_handle->rcv_buffer_offset += l_packetSize;
            }
         }
      }
      else if(true == sac_handle->multipart_hdl.is_multipart)
      {
         ret = nitems * size;

         if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Internal_GetParts(buffer,
                                                                        l_packetSize,
                                                                        &sac_handle->multipart_hdl))))
         {
            DBG_PRINT_E(("HTTP_SAC_Internal_GetParts failed (status : %#x)",l_status));
            ret = 0xFFFFFFFFU;
         }
         else
         {
            l_cursor_node = SYSTEMUTIL_DLIST_First(sac_handle->multipart_hdl.body_part_list);
            if(l_cursor_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
               DBG_PRINT_E(("SYSTEMUTIL_DLIST_First failed "));
               ret = 0xFFFFFFFFU;
            }

            /* loop threw all the node list */
            while( l_cursor_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {

               if(NULL == (l_data = SYSTEMUTIL_DLIST_NodeGet(l_cursor_node)))
               {
                  DBG_PRINT_E(("SYSTEMUTIL_DLIST_NodeGet failed"));
               }
               else if(false == l_data->is_complete)
               {
                  /* Nothing */
               }
               else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_HandleSyncPartProcessing(sac_handle,
                                                                                          l_data))))
               {
                  DBG_PRINT_E(("HTTP_SAC_HandleSyncProcessing failed (status : %#x)",l_status));

                  /* Trigger a failure*/
                  ret = 0xFFFFFFFFU;
               }
               else
               {
                  /* Misra */
               }

               /* go to next node */
               l_cursor_node = SYSTEMUTIL_DLIST_Next(sac_handle->multipart_hdl.body_part_list, l_cursor_node);
            }
         }
      }
      else
      {
         /* Trigger a failure*/
         ret = 0xFFFFFFFFU;
      }
   }

   DBG_RETURN(("HTTP_SAC_Internal_sync_write_callback"), ret);
}

size_t HTTP_SAC_Internal_async_write_callback(char *buffer,
                                              size_t size,
                                              size_t nitems,
                                              void *outstream)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    size_t ret = 0U;
    HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)outstream;
    size_t l_packetSize = 0U;
    size_t l_bufferSize = 0U;
    uint8_t *l_buffer = NULL;
    uint32_t offset = 0U;
    HTTP_ASYNC_Handle_t * queueHandle = NULL;

    DBG_ENTER(("HTTP_SAC_Internal_async_write_callback"));

    (void)l_status;
    (void)queueHandle;
    (void)buffer;

    if(NULL != sac_handle)
    {
        l_packetSize = size * nitems;

        if(false == sac_handle->multipart_hdl.is_multipart)
        {
            /* Copy the content of the buffer to the big internal receive buffer */
            /* check if size doesn't exceed buffer size*/
            offset = sac_handle->rcv_buffer_offset + l_packetSize;
            if(HTTP_BIG_BUFFER_MAX_SIZE < offset)
            {
                DBG_PRINT_E(("Body Content with size superior to 500kB !!"));
                ret = 0xFFFFFFFFU;
            }
            else
            {
                ret = l_packetSize;

                if(offset >= sac_handle->rcv_buffer_size)
                {
                    l_bufferSize = (size_t)sac_handle->rcv_buffer_offset + l_packetSize;
                    l_buffer = prvHTTP_MEMMAN_Realloc(sac_handle->rcv_buffer, l_bufferSize);

                    if(NULL == l_buffer)
                    {
                        DBG_PRINT_E(("Impossible to reallocate new buffer for input file!!"));
                        ret = 0xFFFFFFFFU;
                    }
                    else
                    {
                        DBG_PRINT_I(("New buffer of %u bytes reallocated for input file", l_bufferSize));

                        (void)memcpy(l_buffer + sac_handle->rcv_buffer_offset , buffer, l_packetSize );

                        sac_handle->rcv_buffer = l_buffer;
                        sac_handle->rcv_buffer_size = l_bufferSize;
                        sac_handle->rcv_buffer_offset += l_packetSize;
                    }
                }
                else
                {
                    /* Copy the received data to the buffer */
                    (void)memcpy(sac_handle->rcv_buffer + sac_handle->rcv_buffer_offset,
                                buffer,
                                l_packetSize);

                    /* Update of the number of bytes received */
                    sac_handle->rcv_buffer_offset += l_packetSize;
                }
            }
        }
        else if(true == sac_handle->multipart_hdl.is_multipart)
        {
            ret = nitems * size;
            queueHandle = (HTTP_ASYNC_Handle_t *)sac_handle->queueHandle;

            /* Parse multipart data */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Internal_GetParts(buffer,
                                                                        l_packetSize,
                                                                        &sac_handle->multipart_hdl))))
            {
                DBG_PRINT_E(("HTTP_SAC_Internal_GetParts failed (status : %#x)",l_status));
                ret = 0xFFFFFFFFU;
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Process(sac_handle->multipart_hdl.body_part_list,
                                                                           sac_handle,
                                                                           (SYSTEMUTIL_DLIST_ProcessFunc_t)HTTP_SAC_Async_SU_Process))))
            {
                DBG_PRINT_E(("SYSTEMUTIL_DLIST_Process failed (status : %#x)",l_status));

                /* Trigger a failure*/
                ret = 0xFFFFFFFFU;
            }
            else
            {
                /* Misra */
            }
        }
        else
        {
            /* Trigger a failure*/
            ret = 0xFFFFFFFFU;
        }
    }

    DBG_RETURN(("HTTP_SAC_Internal_async_write_callback"), ret);
}

int HTTP_SAC_Internal_progress_callback(void *clientp,
                                        double dltotal,
                                        double dlnow,
                                        double ultotal,
                                        double ulnow)
{
    int ret = 0;
    HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)clientp;
    HTTP_API_ProgressCallback_t progress_cb;

    DBG_ENTER(("HTTP_SAC_Internal_progress_callback"));

    if(NULL != sac_handle)
    {
        /* No need to check the SAC session validity, as we doesnot have any interface
           from DRM/CASM to get the SAC session validity */
        /* Check sac session validity */
        if(NULL != sac_handle->client_progress_cb)
        {
            /* Call the client progress callback */
            progress_cb = (HTTP_API_ProgressCallback_t )(sac_handle->client_progress_cb);

            if(NULL != progress_cb)
            {
                ret = progress_cb(sac_handle->client_progress_cb_data,
                                 dltotal,
                                 dlnow,
                                 ultotal,
                                 ulnow);
            }
        }
    }

    DBG_RETURN(("HTTP_SAC_Internal_progress_callback"), ret);
}

size_t HTTP_SAC_Internal_sync_header_callback(char *buffer,
                                              size_t size,
                                              size_t nitems,
                                              void *outstream)
{
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   size_t ret = 0U;
   HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)outstream;
   bool isMultipart = false;

   DBG_ENTER(("HTTP_SAC_Internal_sync_header_callback"));
   DBG_PRINT_PARAMS(("header received : %s",buffer));

   (void)buffer;
   (void)l_status;

   ret = size * nitems;

   if(NULL != sac_handle)
   {
      if(false == sac_handle->shouldNextHeaderBeSkipped)
      {
         if(NULL == strstr(buffer,"HTTP/1.1 100 Continue"))
         {
            /* Append buffer to the header out list */
            if(NULL == (sac_handle->headersOut = HTTP_API_SlistAppend(sac_handle->headersOut,
                                                                      buffer)))
            {
               DBG_PRINT_E(("HTTP_API_SlistAppend failed"));
            }
         }
         else
         {
            sac_handle->shouldNextHeaderBeSkipped = true;
         }
      }
      else
      {
         sac_handle->shouldNextHeaderBeSkipped = false;
      }

      /* Is there a multipart header to retrieved ? */
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Internal_FindMultipartActivation(&sac_handle->multipart_hdl,
                                                                                    sac_handle->headersOut))))
      {
         DBG_PRINT_E(("HTTP_SAC_Internal_FindMultipartActivation failed, status : %#x",l_status));
      }

      (void)HTTP_SAC_IsMultipart(sac_handle,
                                 &isMultipart);
   }

   DBG_RETURN(("HTTP_SAC_Internal_sync_header_callback"), ret);
}

size_t HTTP_SAC_Internal_async_header_callback(char *buffer,
                                               size_t size,
                                               size_t nitems,
                                               void *outstream)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    size_t ret = 0U;
    HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)outstream;
    downloadElem_t * l_elem = NULL;

    DBG_ENTER(("HTTP_SAC_Internal_async_header_callback"));
    DBG_PRINT_PARAMS(("header received : %s",buffer));

    (void)buffer;
    (void)l_status;

    ret = size * nitems;

    if(NULL != sac_handle)
    {
        if(false == sac_handle->shouldNextHeaderBeSkipped)
        {
            if(NULL == strstr(buffer,"HTTP/1.1 100 Continue"))
            {
                /* Append buffer to the header out list */
                if(NULL == (sac_handle->headersOut = HTTP_API_SlistAppend(sac_handle->headersOut,
                                                                          buffer)))
                {
                    DBG_PRINT_E(("HTTP_API_SlistAppend failed"));
                }
            }
            else
            {
                sac_handle->shouldNextHeaderBeSkipped = true;
            }
        }
        else
        {
             sac_handle->shouldNextHeaderBeSkipped = false;
        }

        /* Is there a multipart header to retrieved ? */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Internal_FindMultipartActivation(&sac_handle->multipart_hdl,
                                                                                sac_handle->headersOut))))
        {
            DBG_PRINT_E(("HTTP_SAC_Internal_FindMultipartActivation failed, status : %#x",l_status));
        }

        /* If multipart header was found */
        /* Set the multipart flag in DownloadElem*/
        l_elem = HTTP_ASYNC_FindElem(sac_handle->queueHandle,
                                   sac_handle->handle);
        if(NULL != l_elem)
        {
            (void)HTTP_SAC_IsMultipart(sac_handle,
                                    &l_elem->isMultipart);
        }
    }

    DBG_RETURN(("HTTP_SAC_Internal_async_header_callback"), ret);
}

size_t HTTP_SAC_Internal_read_callback(char *buffer,
                                       size_t size,
                                       size_t nitems,
                                       void *instream)
    {
    HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)instream;
    uint8_t * buffer_src = NULL;
    uint32_t buffer_len_src = 0U;
    uint32_t buffer_len_to_cpy_src = 0U;
    uint32_t buffer_offset_src = 0U;
    size_t size_got = 0U;
    size_t size_to_return = 0U;
    uint8_t * start_ptr = NULL;
    uint32_t size_to_cpy = 0U;

    DBG_ENTER(("HTTP_SAC_Internal_read_callback"));

    (void)buffer;

    DBG_PRINT_I(("Input params : buffer(%p), size(%u), nitems(%u), instream(%p)",buffer,size,nitems,instream));

    (void)buffer_len_src;

    /* Simplify vars */
    size_got = nitems * size;
    buffer_src = sac_handle->snd_buffer;
    buffer_len_src = sac_handle->snd_buffer_size_used;
    buffer_len_to_cpy_src = sac_handle->snd_buffer_size_to_cpy;
    buffer_offset_src = sac_handle->snd_buffer_offset;

    DBG_PRINT_I(("Output params : buffer(%p), buffer length(%u), buffer offset(%u), remaining(%u)",buffer_src,buffer_len_src,buffer_offset_src,buffer_len_to_cpy_src));

    /* Params for memcpy */
    start_ptr = (buffer_src + buffer_offset_src);
    if(buffer_len_to_cpy_src > size_got)
    {
        size_to_cpy = size_got;
    }
    else
    {
        size_to_cpy = buffer_len_to_cpy_src;
    }

    /* Copy the data to the http libcurl buffer to send */
    (void)memcpy(buffer,start_ptr,(size_t)size_to_cpy);

    /* Update the size to return */
    size_to_return = size_to_cpy;

    /* Update the user data*/
    sac_handle->snd_buffer_size_to_cpy -= size_to_cpy;
    sac_handle->snd_buffer_offset += size_to_cpy;

    /* We have to free the big buffer if it is not needed anymore */
    if(0U == size_to_return)
    {
        if(NULL != sac_handle->snd_buffer)
        {
            (void)prvHTTP_MEMMAN_Free(sac_handle->snd_buffer);
            sac_handle->snd_buffer = NULL;
        }

        sac_handle->snd_buffer_offset = 0U;
        sac_handle->snd_buffer_size = 0U;
        sac_handle->snd_buffer_size_to_cpy = 0U;
        sac_handle->snd_buffer_size_used = 0U;
    }

    DBG_PRINT_I(("size_to_return : %u\n",size_to_return));

    DBG_RETURN(("HTTP_SAC_Internal_read_callback"), size_to_return);
}
/****************************************************************************/

/********* Manage SAC handle dlist ****************************/
SYSTEM_STATUS HTTP_SAC_InsertIntoList(HTTP_SAC_Handle_t * sac_handle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    DBG_DECLARE(("HTTP_SAC_InsertIntoList"));

    l_status = SYSTEMUTIL_DLIST_NodeCreate(&l_node,
                                      gHTTP_SUCtx,
                                      sac_handle);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DBG_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed: status = %#x",l_status));
    }
    else
    {
        l_status = SYSTEMUTIL_DLIST_Append(gHttpSacHandleList,
                                             l_node);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            DBG_PRINT_E(("SYSTEMUTIL_DLIST_Append failed:: status = %#x",l_status));
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        }
    }

    return l_status;
}

SYSTEM_STATUS HTTP_SAC_RemoveAndDestroyFromList(HTTP_SAC_Handle_t * sac_handle_ref)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    DBG_DECLARE(("HTTP_SAC_RemoveAndDestroyFromList"));

    (void)sac_handle_ref;

    l_node = SYSTEMUTIL_DLIST_Find(gHttpSacHandleList,
                                  sac_handle_ref,
                                  HTTP_SAC_SU_Find_Session_Handle);

    if (NULL == l_node)
    {
        DBG_PRINT_E(("SYSTEMUTIL_DLIST_Find failed"));
        l_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        l_status = SYSTEMUTIL_DLIST_Remove(gHttpSacHandleList,
                                         l_node);

        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        }
    }

    return l_status;
}

SYSTEM_STATUS HTTP_SAC_FindSessionInList(HTTP_API_Handle_t *handle,
                                         HTTP_SAC_Handle_t ** sac_handle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_SAC_Handle_t * sac_handle_int = NULL;
    HTTP_SAC_Handle_t sac_handle_ref;

    DBG_DECLARE(("HTTP_SAC_FindSessionInList"));

    (void)memset((HTTP_SAC_Handle_t *)&sac_handle_ref,0,sizeof(HTTP_SAC_Handle_t));
    sac_handle_ref.handle = handle;

    l_node = SYSTEMUTIL_DLIST_Find(gHttpSacHandleList,
                                  &sac_handle_ref,
                                  HTTP_SAC_SU_Find_Session_Handle);

    if(NULL != l_node)
    {
        if(NULL == (sac_handle_int = SYSTEMUTIL_DLIST_NodeGet(l_node)))
        {
             DBG_PRINT_E(("SYSTEMUTIL_DLIST_NodeGet failed: status = %#x",l_status));
             l_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    *sac_handle = sac_handle_int;

    return l_status;
}

int32_t HTTP_SAC_SU_Find_Session_Handle(const void *data,
                                        const void *key)
{
    int32_t l_ret = -1;
    HTTP_SAC_Handle_t * sac_handle_data = (HTTP_SAC_Handle_t *)data;
    HTTP_SAC_Handle_t * sac_handle_key = (HTTP_SAC_Handle_t *)key;

    /* comparison of the two objects sessionhandle*/
    if(sac_handle_data->handle == sac_handle_key->handle)
    {
        l_ret = 0;
    }

    return l_ret;
}

void HTTP_SAC_Is_Decrypting(HTTP_SAC_Handle_t * sac_handle,
                            bool * isDecrypting)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_SAC_Multipart_Data_t multipart_data_ref;

    DBG_DECLARE(("HTTP_SAC_Is_Decrypting"));

    (void)sac_handle;

    *isDecrypting = false;

    (void)memset((HTTP_SAC_Multipart_Data_t *)&multipart_data_ref,0,sizeof(HTTP_SAC_Multipart_Data_t));
    multipart_data_ref.is_decrypting = true;

    l_node = SYSTEMUTIL_DLIST_Find(sac_handle->multipart_hdl.body_part_list,
                                  &multipart_data_ref,
                                  HTTP_SAC_SU_MatchIsDecrypting);
    if(NULL != l_node)
    {
        DBG_PRINT_I(("Multipart data being decrypted was found"));
        *isDecrypting = true;
    }
}

void HTTP_SAC_Async_SU_Process(SYSTEMUTIL_DLIST_List_t list,
                               SYSTEMUTIL_DLIST_ListNode_t lnode,
                               void *context)
{
    HTTP_SAC_Handle_t * sac_handle = (HTTP_SAC_Handle_t *)context;
    HTTP_SAC_Multipart_Data_t * multipart_data = NULL;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    HTTP_ASYNC_Handle_t * queueHandle = sac_handle->queueHandle;

    DBG_ENTER(("HTTP_SAC_Async_SU_Process"));

    (void)list;

    /* Part buffer has been filled and is ready to be processed,
    * Parse part headers and call vgc api to decrypt,
    * Then call API client callbacks.
    * */
    if(NULL == (multipart_data = SYSTEMUTIL_DLIST_NodeGet(lnode)))
    {
        DBG_PRINT_E(("SYSTEMUTIL_DLIST_NodeGet failed"));
    }
    else if(false == multipart_data->is_complete)
    {
        /* Nothing */
    }
    else if(true == multipart_data->is_decrypting)
    {
        /* Nothing */
    }
    else
    {
        /* Make an itc call with all these infos to the encoding thread */
        (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        l_msg.sessionHandle = sac_handle->handle;
        l_msg.multipart_data = (void *)multipart_data;
            if(SYSTEM_STATUS_IS_OK((SYSTEMITC_API_PostEvent(&queueHandle->itc_encoding,
                                                      (uint32_t)HTTP_ASYNC_ITC_EVENT_DECRYPTING,
                                                      &l_msg,
                                                      l_msg_size))))
            {
                DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_DECRYPTING in itc_encoding"));
                multipart_data->is_decrypting = true;

                (void)curl_easy_pause(sac_handle->handle, CURLPAUSE_RECV); /* It cannot fail when pausing */
            }
        }
}

SYSTEM_STATUS HTTP_SAC_Extract_True_Content_Headers(HTTP_API_Slist_t * received_slist,
                                                    HTTP_API_Slist_t ** to_client_list)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    HTTP_API_Slist_t * to_client_list_int = NULL;
    HTTP_API_Slist_t * header_cursor = NULL;
    bool add_to_client_list = true;
    char * header = NULL;
    bool is_multipart = false;
    bool has_NDS_Original_CL_Hdr = false;
    bool has_NDS_Original_CT_Hdr = false;

    DBG_ENTER(("HTTP_SAC_Extract_True_Content_Headers"));

    (void)received_slist;

    header_cursor = received_slist;

    /* First look for multipart header and NDS-Original headers */
    /* Workaround :
    * In case HE does not send NDS-Original-Content-XXX headers
    * and Content-XXX headers are present, notifies Content-XXX, even if they are not valid.
    * In that case this is the responsibility of the HE to ensure coherence.
    */
    while (NULL != header_cursor )
    {
        /* Check for NDS-Original-Content*/
        if(NULL != strstr(header_cursor->data,NDS_CUSTOM_CONTENT_LENGTH_HEADER))
        {
            has_NDS_Original_CL_Hdr = true;
        }
        /* Check for NDS-Original-Type*/
        else if(NULL != strstr(header_cursor->data,NDS_CUSTOM_CONTENT_TYPE_HEADER))
        {
            has_NDS_Original_CT_Hdr = true;
        }
        /* Check for Multipart header*/
        else if(NULL != strstr(header_cursor->data,NDS_CUSTOM_MULTIPART_HEADER))
        {
            is_multipart = true;
        }
        else
        {
            /* misra */
        }

    header_cursor = header_cursor->next;
    }

    header_cursor = received_slist;

    /* Call client header cb */
    while (NULL != header_cursor )
    {
        /* Check for NDS-Original-Content*/
        if(NULL != strstr(header_cursor->data,NDS_CUSTOM_CONTENT_LENGTH_HEADER))
        {
            header = header_cursor->data + strlen(NDS_CUSTOM_OVERHEAD_HEADER);
        }
        else if(NULL != strstr(header_cursor->data,NDS_CUSTOM_CONTENT_TYPE_HEADER))
        {
            header = header_cursor->data + strlen(NDS_CUSTOM_OVERHEAD_HEADER);
        }
        else if(NULL != strstr(header_cursor->data,CONTENT_LENGTH_HEADER))
        {
            if((true == is_multipart)
               ||
               (((false == is_multipart)) && (true == has_NDS_Original_CL_Hdr)))
            {
                add_to_client_list = false;
            }
            else
            {
                header = header_cursor->data;
            }
        }
        else if(NULL != strstr(header_cursor->data,CONTENT_TYPE_HEADER))
        {
            if((true == is_multipart)
               ||
               (((false == is_multipart)) && (true == has_NDS_Original_CT_Hdr)))
            {
                add_to_client_list = false;
            }
            else
            {
                header = header_cursor->data;
            }
        }
        else
        {
            header = header_cursor->data;
        }


        if(true == add_to_client_list)
        {
            to_client_list_int = HTTP_API_SlistAppend(to_client_list_int,
                                                   header);
            if(NULL == to_client_list_int)
            {
                ret_status = HTTP_API_E_INTERNAL_ERROR;
                break;
            }
        }

        header_cursor = header_cursor->next;
        add_to_client_list = true;
    }

    *to_client_list = to_client_list_int;

    return ret_status;
}
