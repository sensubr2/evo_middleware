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
#include <curl_http/libcurl_dl_buffer.h>
#include <system_common.h>
#include <systemtime.h>
#include <urldata.h>
#include <sendf.h>
#include <share.h>
#include <transfer.h>
#include "curl_memory.h"
#include <http_dbg.h>

/************************************* Infos ****************************************/
/*
 * struct SingleRequest *k = &data->req;
 * k->str is a backup of k->buf.
 * k->str is set to k->buf after the read of received data and before the client writecb notification.
 * Just after the writecb notification, k->buf is updated with the number of bytes read or reset to dl_buffer pointer.
 */

/************************** Defines ************************************************/


/************************* Vars ************************************************/


/**************** Static functions declarations ********************************/


/**************** Externs ******************************************************/
extern CURLcode pausewrite(struct SessionHandle *data,
                           int type, /* what type of data */
                           const char *ptr,
                           size_t len);

/**************** Functions implementation *************************************/
void Curl_http_dl_buffer_chunk_process(struct SessionHandle * data,
                                       struct SingleRequest * k,
                                       struct connectdata   * conn,
                                       char                 * datap,
                                       size_t                 piece,
                                       CURLcode             * result)
{
   CURL_DBG_ENTER(("Curl_http_dl_buffer_chunk_process"));
   (void)data;
   (void)datap;

   if (NULL != data->curl_sess_ext.dl_buffer)
   {
      /* NDS: the client set a buffer */
      if (datap != k->str)
      {
         /* NDS: There is data that needs to be removed from buffer */
         (void)memmove(k->str,
                       datap,
                       piece);
         k->buf += piece;
         k->str = k->buf;

         *result = CURLE_OK;
      }
      else
      {
         if((piece + (k->str - data->curl_sess_ext.dl_buffer)) == data->curl_sess_ext.dl_buffer_size)
         {
            /* NDS: Client buffer is full now */
            *result = Curl_client_write(conn,
                                        CLIENTWRITE_BODY,
                                        data->curl_sess_ext.dl_buffer,
                                        (size_t)data->curl_sess_ext.dl_buffer_size);
            k->buf = data->curl_sess_ext.dl_buffer;
            k->str += piece;
         }
         else
         {
            /* NDS: update pointers but do not notify because the buffer is not full */
            k->buf += piece;
            k->str += piece;

            *result = CURLE_OK;
         }
      }
   }
   else
   {
      *result = Curl_client_write(conn,
                                  CLIENTWRITE_BODY,
                                  datap,
                                  piece);
      if(NULL != data->curl_sess_ext.dl_buffer)
      {
         k->buf = data->curl_sess_ext.dl_buffer;
      }
   }

   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_chunk_process"));
}

void Curl_http_dl_buffer_chunk_writecb_notif(struct SessionHandle * data,
                                             struct SingleRequest * k,
                                             struct connectdata   * conn,
                                             CURLcode             * result)
{
   CURL_DBG_ENTER(("Curl_http_dl_buffer_chunk_writecb_notif"));

   (void)data;

   if ((NULL != data->curl_sess_ext.dl_buffer)
         && (data->curl_sess_ext.dl_buffer != k->buf)) /* NDS: This is last chunk and may be need to be notified */
   {
      *result = Curl_client_write(conn,
                                  CLIENTWRITE_BODY,
                                  data->curl_sess_ext.dl_buffer,
                                  k->buf - data->curl_sess_ext.dl_buffer);
      k->buf = data->curl_sess_ext.dl_buffer;
   }

   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_chunk_writecb_notif"));
}

void Curl_http_dl_buffer_get_buffersize(struct SessionHandle * data,
                                        struct SingleRequest * k,
                                        int                  * buffersize)
{
   ptrdiff_t len = 0;
   int llen = 0;

   CURL_DBG_ENTER(("Curl_http_dl_buffer_get_buffersize"));

   (void)data;
   (void)k;

   if((data->curl_sess_ext.dl_buffer_size > 0) && (data->curl_sess_ext.dl_buffer != NULL) && (k != NULL))
   {
      int curl_so_rcvbuf = (curl_max_bytes_to_read != -1) ? curl_max_bytes_to_read : _32kB;
      len = (k->buf - data->curl_sess_ext.dl_buffer);
      llen = (int)(data->curl_sess_ext.dl_buffer_size - (long)(len));
      *buffersize = MIN(llen, curl_so_rcvbuf);
   }
   else
   {
      *buffersize =   (int)(data->set.buffer_size ?
            data->set.buffer_size : (int)CURL_BUFSIZE);
   }

   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_get_buffersize"));
}

void Curl_http_dl_buffer_calculate_values(struct SessionHandle * data,
                                          struct SingleRequest * k,
                                          size_t * buffersize,
                                          size_t * bytestoread)
{
   ptrdiff_t len = 0;
   long llen = 0;
   size_t ulen = 0U;

   CURL_DBG_ENTER(("Curl_http_dl_buffer_calculate_values"));

   (void)data;
   (void)k;

   *buffersize = (!k->header && data->curl_sess_ext.dl_buffer)? (size_t)(data->curl_sess_ext.dl_buffer_size) :
         (size_t)(data->set.buffer_size? (size_t)data->set.buffer_size : (size_t)CURL_BUFSIZE); /* NDS: Calculate buffer size */
   len = (k->buf - data->curl_sess_ext.dl_buffer);
   llen = (data->curl_sess_ext.dl_buffer_size - (long)(len));
   ulen = (size_t)llen;
   *bytestoread = (!k->header && data->curl_sess_ext.dl_buffer)? ulen : *buffersize; /* NDS: Calculate bytes to read */

   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_calculate_values"));
}

void Curl_http_dl_buffer_processing(struct SessionHandle * data,
                                    struct SingleRequest * k,
                                    ssize_t                nread)
{
   CURL_DBG_ENTER(("Curl_http_dl_buffer_processing"));

   (void)data;

   if((false == k->header)
         && (NULL != data->curl_sess_ext.dl_buffer))
   {
      /* NDS: Header parsing is finished and the client set a buffer. Copy excess data read and update pointers */
      (void)memcpy(data->curl_sess_ext.dl_buffer,
                   k->str,
                   (size_t)nread);

      k->buf = data->curl_sess_ext.dl_buffer;
      k->str = k->buf;

      k->badheader = HEADER_NORMAL; /* taken care of now. U test should be added to check this. */
   }

   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_processing"));
}

void Curl_http_dl_buffer_writecb_notif(struct SessionHandle * data,
                                       struct SingleRequest * k,
                                       struct connectdata   * conn,
                                       ssize_t                nread,
                                       CURLcode             * result)
{
   size_t ulen = 0U;
   ptrdiff_t len = 0;

   CURL_DBG_ENTER(("Curl_http_dl_buffer_writecb_notif"));

   CURL_DBG_PRINT_I(("k->str : %p, k->buf : %p, data->curl_sess_ext.dl_buffer : %p, nread = %d",k->str,k->buf,data->curl_sess_ext.dl_buffer,nread));

   (void)data;

   if(NULL != data->curl_sess_ext.dl_buffer)
   {
      if (  (nread + (k->str - data->curl_sess_ext.dl_buffer)) == data->curl_sess_ext.dl_buffer_size )
      {
         /* NDS: client buffer is full so notify */
         *result = Curl_client_write(conn,
                                     CLIENTWRITE_BODY,
                                     data->curl_sess_ext.dl_buffer,
                                     (size_t)data->curl_sess_ext.dl_buffer_size);
         k->buf = data->curl_sess_ext.dl_buffer;
      }
      else if (k->bytecount == k->size)
      {
         /* NDS: The download is finished so notify remaining bytes */
         len = (k->str - data->curl_sess_ext.dl_buffer);
         ulen = (size_t)len;
         ulen += (size_t)nread;
         *result = Curl_client_write(conn,
                                     CLIENTWRITE_BODY,
                                     data->curl_sess_ext.dl_buffer,
                                     ulen);
         k->buf = data->curl_sess_ext.dl_buffer;

      }
      else
      {
         /* NDS: update pointer so next read will read there */
         k->buf += nread;
      }
   }
   else
   {
      *result = Curl_client_write(conn,
                                  CLIENTWRITE_BODY,
                                  k->str,
                                  (size_t)nread);
      if (data->curl_sess_ext.dl_buffer)
      {
         k->buf = data->curl_sess_ext.dl_buffer;
      }
   }

   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_writecb_notif"));

}

void Curl_http_dl_buffer_writecb_notif2(struct SessionHandle * data,
                                        struct connectdata   * conn)
{
   CURL_DBG_ENTER(("Curl_http_dl_buffer_writecb_notif2"));

   /* Begin: NDS.melghazz */
   if( (data->curl_sess_ext.dl_buffer != NULL)
         && (!data->req.header))
   {
      ptrdiff_t len = (data->req.buf - data->curl_sess_ext.dl_buffer);

      CURL_DBG_PRINT_I(("data->req.str : %p, data->req.buf : %p, data->curl_sess_ext.dl_buffer : %p",data->req.str,data->req.buf,data->curl_sess_ext.dl_buffer));
      if(len > 0)
      {
         size_t ulen = (size_t)len;
         (void)Curl_client_write(conn,
                                 CLIENTWRITE_BODY,
                                 data->curl_sess_ext.dl_buffer,
                                 ulen);
         data->req.buf = data->curl_sess_ext.dl_buffer;
      }
   }
   /* End: NDS.melghazz */
   CURL_DBG_VOID_RETURN(("Curl_http_dl_buffer_writecb_notif2"));
}

CURLcode Curl_http_dl_buffer_writecb_notif3(struct SessionHandle * data,
                                            struct connectdata   * conn)
{
   CURLcode ret = CURLE_OK;
   int fwrite_triggered = 0;
   size_t wrote = 0U;
   size_t ulen = 0U;
   ptrdiff_t len = 0;
   struct SingleRequest *k = &data->req;

   CURL_DBG_ENTER(("Curl_http_dl_buffer_writecb_notif3"));

   (void)conn;

   if((false == k->header)
         && (NULL != data->curl_sess_ext.dl_buffer))
   {
      /* Get the write cb trigger value */
      (void)curl_http_get_is_fwrite_triggered_flag((CURL  *)data,
                                                   &fwrite_triggered);
      if(1 == fwrite_triggered)
      {
         /* Reset the flag value */
         (void)curl_http_set_is_fwrite_triggered_flag((CURL *)data,
                                                      0);

         if(NULL != data->set.fwrite_func)
         {
            /* Call the write callback unconditionnaly */
            CURL_DBG_PRINT_I(("Call to write callback triggered"));
            CURL_DBG_PRINT_I(("k->str : %p, k->buf : %p, data->curl_sess_ext.dl_buffer : %p",k->str,k->buf,data->curl_sess_ext.dl_buffer));

            len = (k->buf - data->curl_sess_ext.dl_buffer);
            ulen = (size_t)len;
            wrote = data->set.fwrite_func(data->curl_sess_ext.dl_buffer,
                                          1U,
                                          ulen,
                                          data->set.out);
            k->buf = data->curl_sess_ext.dl_buffer;

            /* Deal with return value */
            if(CURL_WRITEFUNC_PAUSE == (int32_t)wrote)
            {
               ret = pausewrite(data,
                                CLIENTWRITE_BODY,
                                data->curl_sess_ext.dl_buffer,
                                ulen);
               goto end;
            }

            if(wrote != ulen)
            {
               ret = CURLE_WRITE_ERROR;
               goto end;
            }
         }
      }
   }

   end:
   CURL_DBG_RETURN(("Curl_http_dl_buffer_writecb_notif3"),ret);
}

/****************************** Static functions implementation *************************/

