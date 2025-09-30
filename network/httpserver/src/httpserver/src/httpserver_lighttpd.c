/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include <httpserver_lighttpd.h>
#include <errno.h>

const struct binding_http_methods g_httpserver_binding_http_methods_tab[] =
{
      { HTTP_METHOD_UNSET             ,  "UNSET"            },
      { HTTP_METHOD_GET               ,  "GET"              },
      { HTTP_METHOD_POST              ,  "POST"             },
      { HTTP_METHOD_HEAD              ,  "HEAD"             },
      { HTTP_METHOD_OPTIONS           ,  "OPTIONS"          },
      { HTTP_METHOD_PROPFIND          ,  "PROPFIND"         },
      { HTTP_METHOD_MKCOL             ,  "MKCOL"            },
      { HTTP_METHOD_PUT               ,  "PUT"              },
      { HTTP_METHOD_DELETE            ,  "DELETE"           },
      { HTTP_METHOD_COPY              ,  "COPY"             },
      { HTTP_METHOD_MOVE              ,  "MOVE"             },
      { HTTP_METHOD_PROPPATCH         ,  "PROPPATCH"        },
      { HTTP_METHOD_REPORT            ,  "REPORT"           },
      { HTTP_METHOD_CHECKOUT          ,  "CHECKOUT"         },
      { HTTP_METHOD_CHECKIN           ,  "CHECKIN"          },
      { HTTP_METHOD_VERSION_CONTROL   ,  "VERSION_CONTROL"  },
      { HTTP_METHOD_UNCHECKOUT        ,  "UNCHECKOUT"       },
      { HTTP_METHOD_MKACTIVITY        ,  "MKACTIVITY"       },
      { HTTP_METHOD_MERGE             ,  "MERGE"            },
      { HTTP_METHOD_LOCK              ,  "LOCK"             },
      { HTTP_METHOD_UNLOCK            ,  "UNLOCK"           },
      { HTTP_METHOD_LABEL             ,  "LABEL"            },
      { HTTP_METHOD_CONNECT           ,  "CONNECT"          },
      { HTTP_METHOD_PATCH             ,  "PATCH"            },
      { (http_method_t)0x0FFFFFFF     ,  NULL               }

};

int HTTPSERVER_getMatchingHttpMethod(int method_number,
                                     char * method_string,
                                     size_t method_string_len)
{
   int ret = -1;
   const struct binding_http_methods * bhm = NULL;

   for (bhm = &g_httpserver_binding_http_methods_tab[0]; bhm->method_string ; ++bhm)
   {
      if ((http_method_t)method_number == bhm->method_number)
      {
         (void)snprintf(method_string,method_string_len,"%s",bhm->method_string);
         ret = 0;
         break;
      }
   }
   return ret;
}

int HTTPSERVER_getHttpHeaderById(connection * lighttpd_conn,
                                 int idx,
                                 char ** header_name,
                                 size_t * header_name_len,
                                 char ** header_value,
                                 size_t * header_value_len)
{
   int ret = -1;
   buffer * header_name_buf = NULL;

   (void)lighttpd_conn;

   header_name_buf = (buffer *)((void *)Lighttpd_Custom_array_get_element_name_by_id(lighttpd_conn->request.headers,
                                                                                     idx));
   if(NULL != header_name_buf)
   {
      *header_name = header_name_buf->ptr;
      *header_name_len = header_name_buf->used;

      (void)HTTPSERVER_getHttpHeaderValue(lighttpd_conn,
                                          *header_name,
                                          header_value,
                                          header_value_len);
      ret = 0;
   }
   else
   {
      *header_name = NULL;
      *header_name_len = 0U;
      *header_value = NULL;
      *header_value_len = 0U;
   }

   return ret;
}

int HTTPSERVER_getHttpHeaderValue(connection * lighttpd_conn,
                                  char * header_name,
                                  char ** header_value,
                                  size_t * header_value_len)
{
   int ret = -1;
   data_string *ds = NULL;

   (void)header_name;
   (void)lighttpd_conn;

   if (NULL != (ds = (data_string *)((void*)array_get_element(lighttpd_conn->request.headers,
                                                              header_name))))
   {
      *header_value = ds->value->ptr;
      *header_value_len = ds->value->used;
      ret = 0;
   }

   return ret;
}

int HTTPSERVER_getPostPayloadChunksCount(connection * lighttpd_conn,
                                          size_t * chunks_count)
{
  int          ret              = -1; /* Not good */
  chunkqueue * post_payload_cq  = NULL;
  chunk *c = NULL;

  if (lighttpd_conn && chunks_count)
  {
    post_payload_cq = lighttpd_conn->request_content_queue;
    ret = 0;

    for (c = post_payload_cq->first; c; c = c->next)
    {
      (*chunks_count)++;
    }
  }

  return ret;
}

int HTTPSERVER_getCompletePostPayload(connection * lighttpd_conn,
                                      char ** payload,
                                      size_t * payload_len)
{
  chunkqueue * post_payload_cq  = NULL;
  chunk        *c               = NULL;
  int offset                    = 0;

  if (!lighttpd_conn || !payload || !payload_len)
  {
    return -1;
  }

  post_payload_cq = lighttpd_conn->request_content_queue;
  *payload_len = (size_t)chunkqueue_length(post_payload_cq);

  lighttpd_conn->complete_payload_buff = HTTPSERVER_CTX_malloc(*payload_len);
  *payload = lighttpd_conn->complete_payload_buff;

  memset(lighttpd_conn->complete_payload_buff, 0, *payload_len);
  for (c = post_payload_cq->first; c; c = c->next)
  {
    if (c->mem && c->mem->ptr && (c->mem->used > 0))
    {
      memcpy((lighttpd_conn->complete_payload_buff + offset), c->mem->ptr, c->mem->used-1);
      offset += c->mem->used - 1;
    }

  }
  return 0;
}

int HTTPSERVER_getPostPayload(connection * lighttpd_conn,
                              char ** payload,
                              size_t * payload_used_bytes,
                              size_t * payload_len)
{
   int          ret              = -1; /* Not good */
   chunkqueue * post_payload_cq  = NULL;
   buffer *     postpayload_buf  = NULL;

   if (NULL != lighttpd_conn)
   {
      post_payload_cq = lighttpd_conn->request_content_queue;
   }

   if ((NULL != post_payload_cq) &&
       (NULL != post_payload_cq->last))
   {
      postpayload_buf = post_payload_cq->last->mem;

      /* See below for the case where there is a chunk_queue (post_payload_cq!=NULL),
       * but no chunks (post_payload_cq->last==NULL) */
   }


   if (NULL != postpayload_buf)
   {
      if ((NULL != postpayload_buf->ptr) &&
            (0U != postpayload_buf->used))
      {
         ret = 0; /* All good */
      }

      if (payload)
      {
         *payload = postpayload_buf->ptr;
      }
      if (payload_used_bytes)
      {
         *payload_used_bytes = postpayload_buf->used;
      }

      /* Omit the trailing NULL.
       * The value of postpayload_buf->used includes the length of any appended NULL.
       * In payload_len, we will return the actual size of the data, excluding any appended NULL.
       */
      if (payload_len)
      {
         *payload_len = (size_t)chunkqueue_length(post_payload_cq);
      }
   }
   else
   {
      if ((post_payload_cq != NULL) && (post_payload_cq->last == NULL))
      {
         /* There is a chunk queue, but no chunks. This indicates a valid, but empty post. (MSCQ3166973) */
         /* Return 0 (i.e. all ok), but with a zero length. */
         ret = 0; /* All good */
      }

      if (payload)
      {
         *payload = NULL;
      }
      if (payload_used_bytes)
      {
         *payload_used_bytes = 0U;
      }
      if (payload_len)
      {
         *payload_len = 0U;
      }
   }
   return ret;
}

int HTTPSERVER_getQuery(connection * lighttpd_conn,
                        char ** query,
                        size_t * query_len)
{
   int ret = 0;

   (void)lighttpd_conn;

   *query = lighttpd_conn->uri.query->ptr;
   *query_len = lighttpd_conn->uri.query->used;

   return ret;
}

int HTTPSERVER_getPath(connection * lighttpd_conn,
                       char ** path,
                       size_t * path_len)
{
   int ret = 0;

   (void)lighttpd_conn;

   *path = lighttpd_conn->uri.path->ptr;
   *path_len = lighttpd_conn->uri.path->used;

   return ret;
}

int HTTPSERVER_getRawPath(connection * lighttpd_conn,
                          char ** path,
                          size_t * path_len)
{
   int ret = 0;

   (void)lighttpd_conn;

   *path = lighttpd_conn->uri.path_raw->ptr;
   *path_len = lighttpd_conn->uri.path_raw->used;

   return ret;
}

int HTTPSERVER_getDstIpAddr(connection * lighttpd_conn,
                           char * dst_ipaddr,
                           size_t dst_ipaddr_len)
{
   int ret = -1;
#ifdef HAVE_IPV6
   char ipaddr[INET6_ADDRSTRLEN] = {0};
#else
   char ipaddr[INET_ADDRSTRLEN] = {0};
#endif

   (void)lighttpd_conn;

   if(AF_INET == (int)(lighttpd_conn->dst_addr.plain.sa_family))
   {
      (void)inet_ntop(AF_INET,
                      (const void *)(&lighttpd_conn->dst_addr.ipv4.sin_addr),
                      ipaddr,
                      (socklen_t)(sizeof(ipaddr)));
      ret = 0;
   }
#ifdef HAVE_IPV6
   else if(AF_INET6 == (int)(lighttpd_conn->dst_addr.plain.sa_family))
   {
      (void)inet_ntop(AF_INET6,
                      (const void *)(&lighttpd_conn->dst_addr.ipv6.sin6_addr),
                      ipaddr,
                      (socklen_t)(sizeof(ipaddr)));
      ret = 0;
   }
   else
   {
      /* Misra */
   }
#endif

   (void)snprintf(dst_ipaddr,dst_ipaddr_len,"%s",ipaddr);

   return ret;
}

int HTTPSERVER_getUri(connection * lighttpd_conn,
                      char * uri,
                      size_t * uri_len)
{
   int ret = -1;
#ifdef ENABLE_LP64_SUPPORT
   size_t scheme_size = 0U;
   size_t authority_size = 0U;
   size_t path_size = 0U;
   size_t other_size = 4U;  /* ':''/''/' '\0' (scheme://(authority)(path)) */
   size_t uri_size = 0U;
#else
   uint32_t scheme_size = 0U;
   uint32_t authority_size = 0U;
   uint32_t path_size = 0U;
   uint32_t other_size = 4U;  /* ':''/''/' '\0' (scheme://(authority)(path)) */
   uint32_t uri_size = 0U;
#endif

   scheme_size = lighttpd_conn->uri.scheme->used;
   path_size = lighttpd_conn->uri.path->used;
   authority_size = lighttpd_conn->uri.authority->used;
   uri_size = scheme_size + authority_size + path_size + other_size;

   if(NULL == uri)
   {
      *uri_len = uri_size;
      ret = 0;
   }
   else
   {
      if(uri_size <= *uri_len)
      {
         (void)snprintf(uri,*uri_len,"%s://%s%s",
                        lighttpd_conn->uri.scheme->ptr,
                        lighttpd_conn->uri.authority->ptr,
                        lighttpd_conn->uri.path->ptr);
         ret = 0;
      }
   }

   return ret;
}
