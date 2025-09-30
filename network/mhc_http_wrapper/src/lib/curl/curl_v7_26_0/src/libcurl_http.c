/*
    Copyright (c) NDS Limited 2012

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

/* This file is aimed to contain function implementation used for extra dev in libcurl */

#include <unistd.h>
#include <curl_http/libcurl_http.h>
#include <system_common.h>
#include <systemtime.h>
#include <urldata.h>
#include <sendf.h>
#include <share.h>
#include <transfer.h>
#include "curl_memory.h"
#include "memdebug.h"
#include "upset/time_int.h"
#include <systemutil_thread.h>

/************************** Defines ************************************************/


/************************* Vars ************************************************/


/**************** Static functions declarations ********************************/
static struct curl_slist *slist_get_last(struct curl_slist *list);

static struct curl_slist *slist_get_penultimate(struct curl_slist *list);

/**************** Externs ******************************************************/
extern void freecookie(struct Cookie *co);
extern SYSTEMUTIL_CTX_Context gHTTP_SUCtx;

/**************** Functions implementation *************************************/
/*
 *  0 : ok
 * -1 : error
 */
int Curl_http_Init_Curl_http_session_ext(struct Curl_http_session_ext * curl_sess_ext)
{
   int ret = -1;

   if(NULL != curl_sess_ext)
   {
      (void)memset(curl_sess_ext,0,sizeof(struct Curl_http_session_ext));

      if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&curl_sess_ext->is_fwrite_triggered_mutex,
                                                      NULL,
                                                      gHTTP_SUCtx)))
      {
         ret = 0;
      }
   }

   return ret;
}

/*
 *  0 : ok
 * -1 : error
 */
int Curl_http_Term_Curl_http_session_ext(struct Curl_http_session_ext * curl_sess_ext)
{
   int ret = -1;

   (void)curl_sess_ext;

   if(NULL != curl_sess_ext)
   {
      if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexDestroy(&curl_sess_ext->is_fwrite_triggered_mutex)))
      {
         ret = 0;
      }

      if (curl_sess_ext->authentication_response) {
         Curl_safefree(curl_sess_ext->authentication_response);
      }
   }

   return ret;
}

/*****************************************************************************
 *
 * Curl_cookie_cleanup_cookies()
 *
 * Free the cookies of a "cookie object". Argument must be non NULL (no ckeck)
 *
 ****************************************************************************/
void Curl_cookie_cleanup_cookies(struct CookieInfo *c)
{
   struct Cookie *co;
   struct Cookie *next;

   (void)c;

   co = c->cookies;

   while(co) {
      next = co->next;
      freecookie(co);
      co = next;
   }
}

/*****************************************************************************
 *
 * Curl_cookie_cleanup_expired_cookies()
 *
 * Free the expired cookies of a "cookie object".
 *
 ****************************************************************************/
void Curl_cookie_cleanup_expired_cookies(struct CookieInfo *c)
{
   struct Cookie *co;
   struct Cookie *next;
   time_t now = time(NULL);

   if (c && c->cookies)
   {
      co = c->cookies;

      while(co->next)
      {
         /* During this loop co->next won't be NULL */
         next = co->next;
         if (next->expires && (next->expires < now))
         {
            /* Free the cookie */
            co->next = next->next;

            freecookie(next);
            c->numcookies--;
         }
         else
         {
            co = co->next;
         }
      }

      /* The first cookie was not considered in the loop so check it now. */
      co = c->cookies;
      if (co->expires && (co->expires < now))
      {
         c->cookies = co->next;

         freecookie(co);
         c->numcookies--;
      }
   }
}

void Curl_clean_cookie_info(struct CookieInfo *c)
{
   if(c)
   {
      if(c->filename)
      {
         free(c->filename);
      }
      /* Free the cookies */
      Curl_cookie_cleanup_cookies(c);
      free(c); /* free the base struct as well */
   }
}

CURLcode Curl_http_set_sockopt_tcpkeepalive(struct SessionHandle *data,
                                            curl_socket_t sockfd)
{
   /* Set TCP keepalive */
   if (data->curl_sess_ext.tcpkeepalive)
   {
      int optval = 1;
      socklen_t optlen = (socklen_t)sizeof(optval);

      if(setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, &optval, optlen) < 0) {
         sclose(sockfd);
         return CURLE_INTERFACE_FAILED;
      }
      infof(data, "TCP keepalive activated on socket\n");
   }

   return CURLE_OK;
}

void Curl_http_set_curlmaxbytestoread(int rc,
                                      int rc_cmp,
                                      curl_socket_t sockfd,
                                      int * max_bytes_to_read)
{
   /* The 'WAITCONN_TIMEOUT == rc' comes from the waitconnect(), and not from
      connect(). We can be sure of this since connect() cannot return 1. */
   if(((rc == rc_cmp) || (rc == 0)) && (*max_bytes_to_read == -1))
   {
      socklen_t opt_len = (socklen_t)sizeof(*max_bytes_to_read);
      if(getsockopt(sockfd, SOL_SOCKET, SO_RCVBUF,(void *)(max_bytes_to_read), &opt_len) < 0)
      {
         *max_bytes_to_read = -1;
      }
      else
      {
         *max_bytes_to_read /= 2;
      }
   }
}

void Curl_http_update_cainfo_list(struct Curl_addrinfo  *ca,
                                  struct Curl_addrinfo **cafirst_g,
                                  struct Curl_addrinfo **calast_g)
{
   struct Curl_addrinfo *cafirst = *cafirst_g;
   struct Curl_addrinfo *calast = *calast_g;

#ifdef ENABLE_IPV6
    if(ca->ai_family == AF_INET6)
    {
        if(!calast)
        {
            calast = ca;
        }

        if(cafirst)
        {
            ca->ai_next = cafirst;
        }
        cafirst = ca;

    }else /*if(ca->ai_family == PF_INET)*/
#endif
    {
        /* if the return list is empty, this becomes the first element */
        if(!cafirst)
        {
            cafirst = ca;
        }

        /* add this element last in the return list */
        if(calast)
        {
            calast->ai_next = ca;
        }
        calast = ca;
    }

    *cafirst_g = cafirst;
    *calast_g = calast;
}

void Curl_http_allocate_dl_upl_buffers(struct SessionHandle * data,
                                       CURLcode             * res)
{
   /* Allocate download and upload buffers. Normally they are inside the data->state
   structure, which does not allow to change their size (config file) */
   data->state.buffer = (char *) malloc((size_t)(CURL_BUFSIZE+1U));
   if(!data->state.buffer)
   {
     *res = CURLE_OUT_OF_MEMORY;
   }
   else {
     data->state.uploadbuffer = (char *) malloc((size_t)(CURL_BUFSIZE+1U));
     if(!data->state.uploadbuffer)
     {
       *res = CURLE_OUT_OF_MEMORY;
     }
     else {
       data->state.headerbuff=(char*)malloc((size_t)HEADERSIZE);
       if(!data->state.headerbuff)
       {
         *res = CURLE_OUT_OF_MEMORY;
       }
     }
   }
}

void Curl_http_parse_time(int     mdaynum,
                          int     monnum,
                          int     hournum,
                          int     minnum,
                          int     secnum,
                          int     yearnum,
                          time_t *output)
{
   SYSTEMTIME_TIMEDATE           l_systemtime;
   SYSTEMTIME_CLOCK_CALENDAR     l_calend;

   (void)memset(&l_calend,
                0,
                sizeof(l_calend) );
   (void)memset(&l_systemtime,
                0,
                sizeof(l_systemtime) );

   l_calend.year = (uint16_t)yearnum;
   l_calend.month = (uint8_t)monnum;
   l_calend.month++;
   l_calend.day = (uint8_t)mdaynum;
   l_calend.hour = (uint8_t)hournum;
   l_calend.minute = (uint8_t)minnum;
   l_calend.second = (uint8_t)secnum;

   (void)SYSTEMTIME_ConvertClockCalendarToTimeDate( &l_calend,
                                                    &l_systemtime);
   *output = (time_t)l_systemtime;
}

void Curl_http_patch_expired_cookies(struct SessionHandle *data)
{
   /* EPA patch for expired cookies introduced in libcurl 7.15.2 and kept here. */
#if !defined(CURL_DISABLE_HTTP) && !defined(CURL_DISABLE_COOKIES)
   (void)Curl_share_lock(data, CURL_LOCK_DATA_COOKIE, CURL_LOCK_ACCESS_SINGLE);
   if( !data->share || (data->cookies != data->share->cookies) ) {
      Curl_cookie_cleanup_expired_cookies(data->cookies);
   }
   (void)Curl_share_unlock(data, CURL_LOCK_DATA_COOKIE);
#endif
}

/* Removes last node from non empty linked list and returns 0; returns -1 if list is empty */
int curl_slist_remove_last(struct curl_slist *list)
{
  struct curl_slist     *pen, *last;

  pen  = slist_get_penultimate(list);
  last = slist_get_last(list);
  if (NULL == pen) {
    /* Either the list is empty or it contains one node only */
    if (NULL == last)
    {
      /* empty list, return an error */
      return -1;
    }
  }
  else
  {
    pen->next = NULL;
  }

  if (last->data) {
    free(last->data);
  }
  free(last);

  return 0;
}

#if !defined(NO_NDS_SPECIFIC) && defined(NO_VARIADIC_MACROS)
void Curl_nullf(struct SessionHandle * session, const char *fmt, ...) { (void)session; }
#endif

/*
 * Get and Set custom vars.
 */
/* Get the security mode */
CURLcode curl_http_get_security_mode(CURL * handle,
                                     uint32_t *security_mode)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *security_mode = hdl->curl_sess_ext.security_mode;
       ret = CURLE_OK;
    }

    return ret;
}

/* Set the security mode */
CURLcode curl_http_set_security_mode(CURL * handle,
                                     uint32_t security_mode)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       hdl->curl_sess_ext.security_mode = security_mode;
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_get_flag_isSACSessionValid(CURL * handle,
                                              bool * isSACSessionVlid)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       *isSACSessionVlid = hdl->curl_sess_ext.isSacSessionValid;
       ret = CURLE_OK;
    }

    return ret;
}

CURLcode curl_http_set_flag_isSACSessionValid(CURL * handle,
                                              bool isSACSessionVlid)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;
    CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

    if(hdl != NULL)
    {
       hdl->curl_sess_ext.isSacSessionValid = isSACSessionVlid;
       ret = CURLE_OK;
    }

    return ret;
}

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_url_path(CURL  * handle,
                                char ** url_path)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      *url_path = hdl->curl_sess_ext.path;
      ret = CURLE_OK
   }

   return ret;
}
#endif

CURLcode curl_http_set_url_path(CURL * handle,
                                char * url_path)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      hdl->curl_sess_ext.path = url_path;
      ret = CURLE_OK;
   }

   return ret;
}

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_dl_buffer(CURL  * handle,
                                 char ** dl_buffer)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      *dl_buffer = hdl->curl_sess_ext.dl_buffer;
      ret = CURLE_OK;
   }

   return ret;
}
#endif

CURLcode curl_http_set_dl_buffer(CURL * handle,
                                 char * dl_buffer)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      hdl->curl_sess_ext.dl_buffer = dl_buffer;
      ret = CURLE_OK;
   }

   return ret;
}

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_dl_buffersize(CURL  * handle,
                                     long * dl_buffersize)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      *dl_buffersize = hdl->curl_sess_ext.dl_buffer_size;
      ret = CURLE_OK;
   }

   return ret;
}
#endif

CURLcode curl_http_set_dl_buffersize(CURL * handle,
                                     long dl_buffersize)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      hdl->curl_sess_ext.dl_buffer_size = dl_buffersize;
      ret = CURLE_OK;
   }

   return ret;
}

CURLcode curl_http_set_body_buffer(CURL * handle,
                                 char * body_buffer)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_OK;

   hdl->curl_sess_ext.body_buffer = body_buffer;

   return ret;
}

CURLcode curl_http_get_body_buffer(CURL * handle,
                                 char ** body_buffer)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if((NULL != hdl) && (NULL != body_buffer))
   {
      *body_buffer = hdl->curl_sess_ext.body_buffer;
      ret = CURLE_OK;
   }

   return ret;
}

CURLcode curl_http_set_body_buffer_size(CURL * handle,
                                     size_t body_buffer_size)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_OK;

   hdl->curl_sess_ext.body_buffer_size = body_buffer_size;

   return ret;
}

CURLcode curl_http_get_body_buffer_size(CURL * handle,
                                     size_t *body_buffer_size)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if((NULL != hdl) && (NULL != body_buffer_size))
   {
      *body_buffer_size = hdl->curl_sess_ext.body_buffer_size;
      ret = CURLE_OK;
   }

   return ret;
}

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_tcpkeepalive(CURL  * handle,
                                    bool  * tcpkeepalive)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      *tcpkeepalive = hdl->curl_sess_ext.tcpkeepalive;
      ret = CURLE_OK;
   }

   return ret;
}
#endif

CURLcode curl_http_set_tcpkeepalive(CURL * handle,
                                    bool tcpkeepalive)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if(hdl != NULL)
   {
      hdl->curl_sess_ext.tcpkeepalive = tcpkeepalive;
      ret = CURLE_OK;
   }

   return ret;
}

#ifndef HTTP_CURL_SGW
/*
 * Get Max file size internal.
 */
CURLcode curl_http_get_maxfilesize_clientvalue(CURL * handle,
                                               curl_off_t * maxfilesize_clientvalue)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      *maxfilesize_clientvalue = hdl->curl_sess_ext.max_filesize_clientvalue;
      ret = CURLE_OK;
   }

   return ret;
}
#endif

CURLcode curl_http_set_maxfilesize_clientvalue(CURL * handle,
                                               curl_off_t maxfilesize_clientvalue)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      hdl->curl_sess_ext.max_filesize_clientvalue = maxfilesize_clientvalue;
      ret = CURLE_OK;
   }

   return ret;
}

/* If a list of default headers has been set, returns it, otherwise NULL */
CURLcode curl_http_get_default_headers_info(CURL  * handle,
                                            char ** private_data_dflt_hdr_info)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      /* Note that both Curl_open and curl_easy_reset set this field to 0 */
      *private_data_dflt_hdr_info = hdl->curl_sess_ext.private_data_dflt_hdr_info;
      ret = CURLE_OK;
   }

   return ret;
}

CURLcode curl_http_set_default_headers_info(CURL * handle,
                                            char * private_data_dflt_hdr_info)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      hdl->curl_sess_ext.private_data_dflt_hdr_info = private_data_dflt_hdr_info;
      ret = CURLE_OK;
   }

   return ret;
}

/*
 * This var is mutext protected as it  can be accessed from client thread and from http thread in case of async use.
 */
CURLcode curl_http_get_is_fwrite_triggered_flag(CURL  * handle,
                                                int   * is_fwrite_triggered)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      /* Note that both Curl_open and curl_easy_reset set this field to 0 */
      (void)SYSTEMUTIL_THR_MutexLock(&(hdl->curl_sess_ext.is_fwrite_triggered_mutex));
      *is_fwrite_triggered = hdl->curl_sess_ext.is_fwrite_triggered;
      (void)SYSTEMUTIL_THR_MutexUnlock(&(hdl->curl_sess_ext.is_fwrite_triggered_mutex));

      ret = CURLE_OK;
   }

   return ret;
}

CURLcode curl_http_set_is_fwrite_triggered_flag(CURL * handle,
                                                int    is_fwrite_triggered)
{
   struct SessionHandle *hdl = (struct SessionHandle *) handle;
   CURLcode ret = CURLE_BAD_FUNCTION_ARGUMENT;

   if (hdl != NULL)
   {
      (void)SYSTEMUTIL_THR_MutexLock(&(hdl->curl_sess_ext.is_fwrite_triggered_mutex));
      hdl->curl_sess_ext.is_fwrite_triggered = is_fwrite_triggered;
      (void)SYSTEMUTIL_THR_MutexUnlock(&(hdl->curl_sess_ext.is_fwrite_triggered_mutex));

      ret = CURLE_OK;
   }

   return ret;
}

/****************************** Static functions implementation *************************/
/* returns last node in linked list */
static struct curl_slist *slist_get_last(struct curl_slist *list)
{
  struct curl_slist     *item;

  /* if caller passed us a NULL, return now */
  if (!list)
  {
    return NULL;
  }

  /* loop through to find the last item */
  item = list;
  while (item->next) {
    item = item->next;
  }
  return item;
}

/* returns penultimate node in linked list */
static struct curl_slist *slist_get_penultimate(struct curl_slist *list)
{
  struct curl_slist     *item, *item2;

  /* if caller passed us a NULL, return now */
  if (!list)
  {
    return NULL;
  }

  /* loop through to find the last item */
  item  = NULL;
  item2 = list;
  while (item2->next) {
    item  = item2;
    item2 = item2->next;
  }
  return item;
}
