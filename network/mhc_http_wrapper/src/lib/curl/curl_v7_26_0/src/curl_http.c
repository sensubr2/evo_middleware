/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */


/* Description : Curl functions accessing private curl session */


#include <stdint.h>
#include <string.h>


#include "urldata.h"
#include <curl/curl.h>

#include <curl_http/curl_http.h>

#include "sendf.h"
#include "memdebug.h"



/* If a list of custom headers has been set, returns it, otherwise NULL */
struct curl_slist * curl_http_custom_headers_get(CURL * handle)
{
      struct SessionHandle *hdl = (struct SessionHandle *) handle;

      /* Note that both Curl_open and curl_easy_reset set this field to 0 */
      return (struct curl_slist *) (hdl->set.headers);
}

/* Get the mutex protecting the HTTP handle from UserDefined structure. */
void * curl_http_mutex_get(CURL * handle)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;

    return (void *) (hdl->set.handle_mutex);
}

/* Check if the request is a POST */
CURLcode curl_http_request_is_post(CURL * handle,
                                   uint32_t *isPost)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       if ((hdl->set.httpreq == HTTPREQ_POST)
               || (hdl->set.postfields))
       {
           *isPost = (uint32_t)1;
       }
       else
       {
           *isPost = (uint32_t)0;
       }

       ret = CURLE_OK;
    }

    return ret;
}


/* If POSTFIELD has been set, returns its value, otherwise NULL */
CURLcode curl_http_postfield_get(CURL * handle,
                                 char **postfield)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       /* Note that both Curl_open and curl_easy_reset set this field to 0 */
       *postfield = hdl->set.postfields;

       ret = CURLE_OK;
    }

    return ret;
}

/* If POSTFIELD has been set, returns its value, otherwise NULL */
CURLcode curl_http_get_port(CURL * handle,
                            uint16_t * port)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       *port = (uint16_t)hdl->set.use_port;
       ret = CURLE_OK;
    }

    return ret;
}

/* Figure out how much data there is to post */
CURLcode curl_http_post_size_get(CURL * handle,
                                 ssize_t * postSize)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       /* These lines have been found in curl/src/http.c around line 2179, in "case HTTPREQ_POST" */
       /* Warning, libcurl considers postfieldsize as a curl_off_t, here we use ssize_t */
       *postSize = (ssize_t) hdl->set.postfieldsize;
     
       if ((hdl->set.postfieldsize == -1) && (hdl->set.postfields))
       {
       /*
        * hdl->set.postfields is defined as a char.
        * It should normally be null-terminated...
        */
           *postSize = (ssize_t) strlen(hdl->set.postfields);
       }
       ret = CURLE_OK;
    }
    return ret;
}

/* Get progress cb pointer */
CURLcode curl_http_get_progresscb(CURL * handle,
                                  curl_progress_callback * progress_cb)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       *progress_cb = hdl->set.fprogress;
       ret = CURLE_OK;
    }

    return ret;
}

/* Get progress cb data pointer */
#ifdef  ENABLE_LP64_SUPPORT
CURLcode curl_http_get_progresscb_data(CURL * handle, uintptr_t * progress_cb_data)
#else
CURLcode curl_http_get_progresscb_data(CURL * handle, uint32_t * progress_cb_data)
#endif
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
#ifdef ENABLE_LP64_SUPPORT
          *progress_cb_data = (uintptr_t)(hdl->set.progress_client);
       #else
          *progress_cb_data = (uint32_t)(hdl->set.progress_client);
#endif /* ENABLE_LP64_SUPPORT */`
       ret = CURLE_OK;
    }

    return ret;
}

/* Get write cb pointer */
CURLcode curl_http_get_writecb(CURL * handle,
                               curl_write_callback * write_cb)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       *write_cb = hdl->set.fwrite_func;
       ret = CURLE_OK;
    }

    return ret;
}

/* Get read cb pointer */
CURLcode curl_http_get_readcb(CURL * handle,
                              curl_read_callback * read_cb)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       *read_cb = hdl->set.fread_func;
       ret = CURLE_OK;
    }

    return ret;
}

/* Get write cb data pointer */
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef  ENABLE_LP64_SUPPORT
CURLcode curl_http_get_writecb_data(CURL * handle,
                                    uintptr_t * write_cb_data)
#else
CURLcode curl_http_get_writecb_data(CURL * handle,
                                    uint32_t * write_cb_data)
#endif
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       #ifdef ENABLE_LP64_SUPPORT
          *write_cb_data = (uintptr_t)(hdl->set.out);
       #else
          *write_cb_data = (uint32_t)(hdl->set.out);
       #endif /* ENABLE_LP64_SUPPORT */
       ret = CURLE_OK;
    }

    return ret;
}

/* Get read cb data pointer */
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef  ENABLE_LP64_SUPPORT
CURLcode curl_http_get_readcb_data(CURL * handle,
                                   uintptr_t * read_cb_data)
#else
CURLcode curl_http_get_readcb_data(CURL * handle,
                                   uint32_t * read_cb_data)
#endif
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {   
       #ifdef ENABLE_LP64_SUPPORT
       *read_cb_data = (uintptr_t)(hdl->set.in);
        #else
           *read_cb_data = (uint32_t)(hdl->set.in);
       #endif /* ENABLE_LP64_SUPPORT */
       ret = CURLE_OK;
    }

    return ret;
}

/* Get header cb pointer */
CURLcode curl_http_get_headercb(CURL * handle,
                                curl_write_callback * header_cb)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       *header_cb = hdl->set.fwrite_header;
       ret = CURLE_OK;
    }

    return ret;
}

/* Get write cb data pointer */
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef  ENABLE_LP64_SUPPORT
CURLcode curl_http_get_headercb_data(CURL * handle,
                                   uintptr_t * header_cb_data)
#else
CURLcode curl_http_get_headercb_data(CURL * handle,
                                     uint32_t * header_cb_data)
#endif
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      #ifdef ENABLE_LP64_SUPPORT
         *header_cb_data = (uintptr_t)(hdl->set.writeheader);
      #else
      *header_cb_data = (uint32_t)(hdl->set.writeheader);
      #endif /* ENABLE_LP64_SUPPORT */
      ret = CURLE_OK;
   }

   return ret;
}

CURLcode curl_http_get_infilesize(CURL * handle,
                                  long * infilesize)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *infilesize = (long)(hdl->set.infilesize);
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_get_UploadFlag(CURL * handle,
                                  bool * upload_flag)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *upload_flag = hdl->set.upload;
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_get_NobodyFlag(CURL * handle,
                                  bool * nobody_flag)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *nobody_flag = hdl->set.opt_no_body;
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_get_DeleteFlag(CURL * handle,
                                  bool * delete_flag)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;
    int l_ret = -1;

    if(hdl != NULL)
    {
       *delete_flag = false;

       if(NULL != hdl->set.str[STRING_CUSTOMREQUEST])
       {
           l_ret = strncmp(hdl->set.str[STRING_CUSTOMREQUEST],"DELETE",strlen("DELETE"));
           if(0 == l_ret)
           {
               *delete_flag = true;
           }
       }

       ret = CURLE_OK;
    }

    return ret;
}

/* Get uri */
CURLcode curl_http_get_uri(CURL * handle,
                           char ** uri)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *uri = hdl->set.str[STRING_SET_URL];
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_get_NoProgressFlag(CURL * handle,
                                      bool * noprogress)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *noprogress = hdl->set.hide_progress;
       ret = CURLE_OK;
    }

    return ret;
}

/* Get headers */
CURLcode curl_http_get_headers(CURL * handle,
                               struct curl_slist ** headers)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if (hdl != NULL)
    {
       *headers = hdl->set.headers;
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_get_method(CURL * handle,
                              uint32_t * method)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *method = (uint32_t)(hdl->set.httpreq);
       ret = CURLE_OK;
    }

    return ret;
}

#if 0 /* Exclude from code as it is not used for now */
/* Get maxfilesize */
CURLcode curl_http_get_maxfilesize(CURL * handle,
                                   curl_off_t * maxfilesize)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      *maxfilesize = hdl->set.max_filesize;
      ret = CURLE_OK;
   }

   return ret;
}
#endif
#ifndef HTTP_CURL_SGW
int curl_http_parse_range(char * range,
                          curl_off_t * maxfilesize)
{
    int ret = -1;
    int rc = -1;
    curl_off_t start = 0;
    curl_off_t end = 0;

    (void)range;

    rc = sscanf(range,
                ""CURL_FORMAT_OFF_T"-"CURL_FORMAT_OFF_T"",
                &start,
                &end);
    if(2 == rc)
    {
        if(start <= end)
        {
            *maxfilesize = (end - start);
            if(0 != *maxfilesize)
            {
                *maxfilesize = (*maxfilesize) + 1;
            }
            ret = 0;
        }
    }

    return ret;
}
#endif

CURLcode NDS_curl_rtsp_reply(struct connectdata *conn, bool is_announce)
{
   CURLcode result=CURLE_OK;
   Curl_send_buffer *req_buffer;
   struct RTSP *rtsp;
   struct SessionHandle *data = conn->data;

   const char *p_session_id = NULL;
   const char *p_uagent = NULL;

   if(NULL == data)
   {
      return CURLE_OUT_OF_MEMORY;
   }

   /* Increment the CSeq */
   data->state.rtsp_next_client_CSeq++;

   if(!data->state.proto.rtsp)
   {
      /* Only allocate this struct if we don't already have it! */

      rtsp = calloc(1U, sizeof(struct RTSP));
      if(!rtsp)
      {
         return CURLE_OUT_OF_MEMORY;
      }
      data->state.proto.rtsp = rtsp;
   }
   else
   {
      rtsp = data->state.proto.rtsp;
   }

   rtsp->AnnounceReceived = is_announce;

   /* Initialize a dynamic send buffer */
   req_buffer = Curl_add_buffer_init();

   result = Curl_add_bufferf(req_buffer,
                        "RTSP/1.0 200 OK\r\n" /* Request Stream-URI RTSP/1.0 */
                        "CSeq: %ld\r\n" /* CSeq */
                        "Session: %s\r\n",
                        rtsp->CSeq_recv,
                        data->set.str[STRING_RTSP_SESSION_ID]);
     if(result)
     {
       return result;
     }

     /*
      * Rather than do a normal alloc line, keep the session_id unformatted
      * to make comparison easier
      */
     if(p_session_id)
     {
       result = Curl_add_bufferf(req_buffer, "Session: %s\r\n", p_session_id);
       if(result)
       {
         return result;
       }
     }

     /*
      * Shared HTTP-like options
      */
     if(Curl_checkheaders(data, "User-Agent:") && conn->allocptr.uagent)
     {
        Curl_safefree(conn->allocptr.uagent);
        conn->allocptr.uagent = NULL;
     }
     else if(!Curl_checkheaders(data, "User-Agent:") &&
           data->set.str[STRING_USERAGENT]) {
        p_uagent = conn->allocptr.uagent;
     }
     else
     {
        /* Misra */
     }
     result = Curl_add_bufferf(req_buffer,
                               "%s" /* user-agent */,
                               p_uagent ? p_uagent : "");
     if(result)
     {
       return result;
     }

      /* RTSP never allows chunked transfer */
     data->req.forbidchunk = TRUE;
     /* Finish the request buffer */
     result = Curl_add_buffer(req_buffer, "\r\n", 2U);
     if(result)
     {
       return result;
     }

      /* issue the request */
     result = Curl_add_buffer_send(req_buffer,
                                   conn,
                                   &data->info.request_size,
                                   0U,
                                   FIRSTSOCKET);
     if(result) {
       failf(data, "Failed sending RTSP request");
       return result;
     }

     /*Curl_setup_transfer(conn, FIRSTSOCKET, -1, TRUE, &http->readbytecount,
                         putsize?FIRSTSOCKET:-1,
                         putsize?&http->writebytecount:NULL);*/

     return result;
}

