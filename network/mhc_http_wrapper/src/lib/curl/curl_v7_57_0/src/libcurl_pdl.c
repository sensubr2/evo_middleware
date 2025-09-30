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
#include <curl_http/libcurl_pdl.h>
#include <system_common.h>
#include <urldata.h>
#include <sendf.h>
#include <share.h>
#include <transfer.h>
#include <url.h>
#include <http_dbg.h>
#if defined(HTTP_CURL_SGW)
/* CURLDIGESTALGO_NDS define moved to new header file digest.h*/
#include <curl_http/curl_http.h>
#include "vauth/digest.h"
#endif

/* The last 3 #include files should be in this order */
#include "curl_printf.h"
#include "curl_memory.h"
#include "memdebug.h"

/************************** Defines ************************************************/
#if defined(HTTP_CURL_SGW)
/* Made the RESPONSE LENGTH in sync with the value present in MW_Http_Client and also with
the value present in older version of curl  */
#define RESPONSE_LENGTH  35
#endif

/************************* Vars ************************************************/
#if defined(HTTP_CURL_SGW)
int32_t gHTTP_PDL_AuthType = HTTP_PDL_AUTH_TYPE_UNDEFINED;
#endif

/* Not required for Evolution code base */
#if 0
/**************** Static functions declarations ********************************/
#if defined(HTTP_CURL_SGW)
static CURLcode char_to_byte(char c,
                             uint8_t *b);
static CURLcode translate_nonce(char *nonce,
                                uint8_t *translated_nonce);
static void translate_response(uint8_t *response,
                               char *translated_response,
                               uint32_t response_length);
#endif
#endif

/**************** Externs ******************************************************/

/**************** Functions implementation *************************************/
CURLcode Curl_http_process_pdl(struct Curl_easy *data,
                               struct SingleRequest *k,
                               struct connectdata * conn)
{
   (void)k;
   (void)conn;

   if(data->set.http_fail_on_error && (k->httpcode >= 400) &&
#ifndef HTTP_CURL_SGW
      ((k->httpcode != 401) || !conn->bits.user_passwd) &&
#endif
      ((k->httpcode != 407) || !conn->bits.proxy_user_passwd) ) {

     if(data->state.resume_from &&
        (data->set.httpreq==HTTPREQ_GET) &&
        (k->httpcode == 416)) {
#if 0
       /* "Requested Range Not Satisfiable", just proceed and
          pretend this is no error */
#endif
       /*
         NDS:  FUSION_HTTP is supposed to return error for all the 4XX codes. This change makes the error to be returned and the writeCB not to be called.
               LIBCURL pretended 416 was not an error because the server is allowed to send data in the body and ignoring the error made the write CB to be called.
               This could be considered as RFC break because data is allowed in the body when 416 is sent.
       */
       failf (data, "The requested URL returned error: %d",
              k->httpcode);
       return CURLE_HTTP_RETURNED_ERROR;
     }
#ifdef HTTP_CURL_SGW
     else if ((k->httpcode == 401) &&
             (data->state.pdlauthstage != http_code_401_overflow))
     {
         /* Initiate the retry if needed */
         infof(data, "Initiate retry with url %s\n", data->req.newurl);
     }
     else if ((k->httpcode == 403) &&
             (data->set.httpauth & CURLAUTH_NDS_DIGEST) &&
             (data->state.pdlauthstage != http_code_403_overflow))
     {
         /* Initiate the retry if needed */
         Curl_safefree(data->req.newurl);
         data->req.newurl = strdup(data->change.url);
         infof(data, "Initiate retry with url %s\n", data->req.newurl);
     }
#endif /* #ifdef HTTP_CURL_SGW */
     else {
       /* serious error, go home! */
       failf (data, "The requested URL returned error: %d",
              k->httpcode);
       return CURLE_HTTP_RETURNED_ERROR;
     }
   }

   return CURLE_OK;
}

#if defined(HTTP_CURL_SGW)
void Curl_http_process_pdlauthstage(struct Curl_easy *data, struct connectdata *conn)
{
    CURL_DBG_DECLARE(("Curl_http_process_pdlauthstage"));

    /*
    * Update pdlauthstage
    */
    if (data->state.digest.algo == CURLDIGESTALGO_NDS)
    {
        /* First of all, reset pdlauthstage if this is the end of 401 or 403 series
        * It is used by Curl_http_should_fail */
        if (data->state.digest.algo == CURLDIGESTALGO_NDS
            &&
            ((data->req.httpcode != 403
                  && http_code_403_invalid_cookie <= data->state.pdlauthstage
                  && data->state.pdlauthstage <= http_code_403_overflow)
                  ||
                  (data->req.httpcode != 401
                        && http_code_401_1 <= data->state.pdlauthstage
                        && data->state.pdlauthstage <= http_code_401_overflow)
            )
        )
        {
            data->state.pdlauthstage = http_code_no_matter;
            CURL_DBG_PRINT_I(("pdlauthstage reset to http_code_no_matter"));
        }

        /* 401 - Unauthorized */
        /* Exception to the handling of codes >= 400. In the case of PDL authentication,
         401 codes can be retried in certain conditions :
         - we retry up to 2 times and give up at the 3rd 401
        */
        if (data->req.httpcode == 401 && data->state.digest.algo == CURLDIGESTALGO_NDS)
        {
             if (data->state.pdlauthstage == http_code_no_matter)          data->state.pdlauthstage = http_code_401_1;
             else if (data->state.pdlauthstage <  http_code_401_overflow)  ++(data->state.pdlauthstage);

             infof(data,"401: authstage = %s\n",str_pdlauthstage(data->state.pdlauthstage));
        }

        /* 403 - Forbidden */
        /* Exception to the handling of codes >= 400. In the case of PDL authentication,
          403 codes can be retried in certain conditions :
          - if we are authentified and have sent a request with a cookie : we try again
            without the cookie
          - if it comes after a request without a cookie, we retry up to 2 times and
            give up at the 3rd 403 (which is actually the 4th if we have already received
            one after sending a request with a cookie)
        */
        if (data->req.httpcode == 403)
        {
            assert(data->state.pdlauthstage == http_code_no_matter ||
                (http_code_403_invalid_cookie <= data->state.pdlauthstage && data->state.pdlauthstage < http_code_403_overflow));

            if (data->state.pdlauthstage == http_code_no_matter)
            {
                if (NULL!=data->set.str[STRING_COOKIE])
                {
                    infof(data, "PDL Cookie: = \"%s\"\n", data->set.str[STRING_COOKIE]);
                    data->state.pdlauthstage = http_code_403_invalid_cookie;
                    /* Keep the previous behaviour
                    * even if I don't understand why HTTP can automatically free a buffer
                    * allocated by the HTTP client.
                    */
                    Curl_safefree(data->set.str[STRING_COOKIE]);
                    data->set.str[STRING_COOKIE] = NULL;
                }
                else
                {
                    if(data->cookies) {
                        struct Cookie *co=NULL;

                        Curl_share_lock(data, CURL_LOCK_DATA_COOKIE, CURL_LOCK_ACCESS_SINGLE);
                        co = Curl_cookie_getlist(data->cookies,
                            conn->allocptr.cookiehost?
                            conn->allocptr.cookiehost:conn->host.name,
                            data->curl_sess_ext.path?data->curl_sess_ext.path: data->state.path,
                            (conn->handler->protocol&CURLPROTO_HTTPS)?
                            TRUE:FALSE);
                        Curl_share_unlock(data, CURL_LOCK_DATA_COOKIE);
                        if(co) {
                            struct Cookie *store=co;
                            int count=0;
                            char *cookie_header = NULL;
                            /* now loop through all cookies that matched */
                            while(co) {
                                if(co->value) {
                                    size_t cookie_hdr_len = (strlen(co->name) + strlen(co->value) + strlen(co->domain) + strlen(co->path) + strlen("=;Path=;Domain=;Max-Age=012")); /* 28 "=" + ";Domain=" + "Path=;" + ";Max-Age=0" + "\r\n\0" */
                                    char *new_buffer = realloc(cookie_header, cookie_hdr_len);

                                    if(NULL == new_buffer)
                                        break;
                                    cookie_header = new_buffer;

                                    snprintf(cookie_header,
                                            cookie_hdr_len,
                                            "%s=%s;Path=%s;Domain=%s;Max-Age=0\r\n",
                                            co->name,
                                            co->value,
                                            co->path,
                                            co->domain);
                                    infof(data, "Invalid cookie to delete: \"%s\"\n", cookie_header);

                                    Curl_share_lock(data, CURL_LOCK_DATA_COOKIE,
                                                CURL_LOCK_ACCESS_SINGLE);
                                    Curl_cookie_add(data,
                                                   data->cookies, TRUE, cookie_header,
                                                   /* If there is a custom-set Host: name, use it
                                                      here, or else use real peer host name. */
                                                   conn->allocptr.cookiehost?
                                                   conn->allocptr.cookiehost:conn->host.name,
                                                   /* NDS: if we're using the SAC,
                                                    * the cookies shall be retrieved using the original path. */
                                                   data->curl_sess_ext.path?data->curl_sess_ext.path: data->state.path
                                                   );
                                    Curl_share_unlock(data, CURL_LOCK_DATA_COOKIE);
                                    count++;
                                }
                                co = co->next; /* next cookie please */
                            }
                            if (NULL != cookie_header)
                            {
                                free(cookie_header);
                                cookie_header = NULL;
                            }
                            Curl_cookie_freelist(store); /* free the cookie list */
                            infof(data, "%u cookie%s ha%s been removed.\n",
                               count, ((count>1)?"s":""), ((count>1)?"ve":"s"));
                            data->state.pdlauthstage = http_code_403_invalid_cookie;
                        }
                        else
                        {
                            /* No cookie has been used for the serveur */
                            data->state.pdlauthstage = http_code_403_1;
                        }
                    }
                    else
                    {
                        /* No cookie cache */
                        data->state.pdlauthstage = http_code_403_1;
                    }
                }
            }
            else if (data->state.pdlauthstage <  http_code_403_overflow)
                ++(data->state.pdlauthstage);

            infof(data,"403: authstage = %s\n",str_pdlauthstage(data->state.pdlauthstage));
        }
    }
}

void Curl_http_update_pdlauthstage(struct Curl_easy *data,
                                   uint32_t              http_code_pdl)
{
   data->state.pdlauthstage = (enum PDLAuthStage)http_code_pdl;
}

const char * str_pdlauthstage(uint32_t stage)
{
  switch ((enum PDLAuthStage)stage) {
#define CASE(s) case s: return #s
  CASE(http_code_no_matter);
  CASE(http_code_401_1);
  CASE(http_code_401_2);
  CASE(http_code_401_overflow);
  CASE(http_code_403_invalid_cookie);
  CASE(http_code_403_1);
  CASE(http_code_403_2);
  CASE(http_code_403_overflow);
#undef CASE
  default: return "unknown";
  };
}

/* Fill "Authorization:" header for NDS digest */
CURLcode Curl_output_NDS_digest (struct connectdata *conn,
                                unsigned char *request,
                                unsigned char *uripath)
{

  char **allocuserpwd;
  struct auth *authp;

  struct Curl_easy *data = conn->data;
  struct digestdata *d;

  char *response = NULL;
  char *username = NULL;

  CURLcode ret = CURLE_OK;
  uint16_t status= 0;

  d = &data->state.digest;
  allocuserpwd = &conn->allocptr.userpwd;
  authp = &data->state.authhost;

  if(!d->nonce) {
    authp->done = FALSE;
    return CURLE_OK;
  }
  authp->done = TRUE;

  response = (char *) calloc(RESPONSE_LENGTH, 1);

  if (!response) {
    ret = CURLE_OUT_OF_MEMORY;
  }
  else {
    username = (char *) calloc(RESPONSE_LENGTH, 1);
    if (!username) {
      ret = CURLE_OUT_OF_MEMORY;
    }
    else {
        /* get username and response from verifer based upon nonce */
      status = NDS_Authenticate(d->nonce, username, response);

      if (status)
      {
        ret =  CURLE_BAD_PASSWORD_ENTERED;
      }
    }
  }

  if (CURLE_OK == ret) {

    Curl_safefree(*allocuserpwd);

  /*
  	Authorization: Digest
  	username=<usernameValue>,
  	realm=<realmId>,
  	nonce=<nonceValue>,
  	uri=<aresourceURI>,
  	response=<responseValue>,
  	algorithm=<algId>,
  	opaque=<opaqueValue>
  */

    *allocuserpwd =
        aprintf( "Authorization: Digest "
                 "username=\"%s\", "
                 "realm=\"%s\", "
                 "nonce=\"%s\", "
                 "uri=\"%s\", "
                 "response=\"%s\", "
                 "algorithm=\"NDS\", "
                 "opaque=\"%s\""
                 "\r\n",
                 username,
                 d->realm,
                 d->nonce,
                 uripath, /* this is the PATH part of the URL */
                 response,
                 d->opaque);
      infof(data, "Authorization header : #%s#", *allocuserpwd);

    if(!*allocuserpwd)
      ret = CURLE_OUT_OF_MEMORY;
  }

  Curl_safefree (username);
  Curl_safefree (response);


  return ret;

}

/* Not required for Evolution code base */
#if 0
/* Fill "Authorization:" header for NDS digest */
CURLcode Curl_output_NDS_digest(struct connectdata *conn,
                                unsigned char *request,
                                unsigned char *uripath)
{
   char **allocuserpwd;
   struct auth *authp;

   struct Curl_easy *data = conn->data;
   struct digestdata *d;

   uint8_t *response = NULL;
   char *username = NULL;
   long response_length = RESPONSE_LENGTH;
   /* nonce is char string, we must translate it to bytes before passing it to VGC */
   uint8_t *translated_nonce    = NULL;
   char    *translated_response = NULL;

   VGC_RP_HANDLE vgcHdl;
   VGC_RP_STATUS vgcStatus;
   VGC_RP_APP_ID appId;

   CURLcode ret = CURLE_OK;
   int vgcHdlCreated = 0;

   d = &data->state.digest;
   allocuserpwd = &conn->allocptr.userpwd;
   authp = &data->state.authhost;

   /* We must have a nonce and its length must be twice as the challenge's length, so it must be even */
   if(!d->nonce) {
      authp->done = FALSE;
      return CURLE_OK;
   }
   if(strlen(d->nonce) % 2 != 0) {
      failf(data, "Nonce length must be even");
      authp->done = FALSE;
      /* There is no libcurl error for this case. It will be translated in HTTP_API_E_INTERNAL_ERROR */
      return CURLE_BAD_PASSWORD_ENTERED;
   }

   /* It seems this field is never tested afterwards */
   authp->done = TRUE;


   /* Get username and digest response from VGC */

   /* Initialize VGC_RP interface */
   vgcStatus = VGC_RP_Init();
   if (vgcStatus != VGC_RP_STATUS_OK) {
      failf(data, "VGC handle creation failed, status = %#x", vgcStatus);
      /* There is no libcurl error for this case. It will be translated in HTTP_API_E_INTERNAL_ERROR */
      return CURLE_BAD_PASSWORD_ENTERED;
   }


   /* Create VGC handle */
   vgcStatus = VGC_RP_BackChannel_CreateObject(&vgcHdl);
   if (vgcStatus != VGC_RP_STATUS_OK) {
      failf(data, "VGC handle creation failed, status = %#x", vgcStatus);
      /* There is no libcurl error for this case. It will be translated in
    HTTP_API_E_INTERNAL_ERROR */
      ret = CURLE_BAD_PASSWORD_ENTERED;
   } else {
      vgcHdlCreated = 1;
      /* Allocate buffers, to save space on stack */
      response = (uint8_t *) calloc(RESPONSE_LENGTH, 1U);
      if (!response)
         ret = CURLE_OUT_OF_MEMORY;
      else {
         if (gHTTP_PDL_AuthType != HTTP_PDL_AUTH_TYPE_SKIT) {
            username = (char *) calloc(VGC_RP_MAX_PEER_NAME_LENGTH + 4U, 1U); /* + 4 to add "@PDL" */
         }
         else {
            username = (char *) calloc(VGC_RP_MAX_PEER_NAME_LENGTH, 1U);
         }
         if (!username) {
            ret = CURLE_OUT_OF_MEMORY;
         } else {
            /* Set dummy information in application ID, it should not be used by headend */
            appId.application = appId.provider = appId.instance = appId.terminal = 0xFFFFFFFF;
            vgcStatus = VGC_RP_BackChannel_SetApplicationId(vgcHdl, &appId);
            if (vgcStatus != VGC_RP_STATUS_OK) {
               failf(data, "Setting application id failed, status = %#x", vgcStatus);
               /* There is no libcurl error for this case. It will be translated in
          HTTP_API_E_INTERNAL_ERROR */
               ret = CURLE_BAD_PASSWORD_ENTERED;
            } else {
               /* Translate nonce from char string format to byte format, by combining
             characters in pairs */
               translated_nonce = (uint8_t *) malloc(strlen(d->nonce) / 2);
               if (!translated_nonce) {
                  ret = CURLE_OUT_OF_MEMORY;
               } else {
                  ret = translate_nonce(d->nonce, translated_nonce);
                  if (CURLE_OK != ret) {
                     failf(data, "Nonce format incorrect, contains characters other than 0-9, A-F and a-f");
                  } else {
                     if (d->realm != NULL) {
                        vgcStatus = VGC_RP_BackChannel_SetDigestInfo(vgcHdl, VGC_RP_REALM_DIGEST_TYPE, (uint8_t *)(d->realm), (uint32_t)(strlen(d->realm)+1U));
                     }
                     else
                     {
                        vgcStatus = VGC_RP_BackChannel_SetDigestInfo(vgcHdl, VGC_RP_REALM_DIGEST_TYPE, NULL, 0);
                     }
                     if (vgcStatus != VGC_RP_STATUS_OK) {
                        failf(data, "VGC_RP_BackChannel_SetDigestInfo failed, status = %#x", vgcStatus);
                        /* There is no libcurl error for this case. It will be translated in
                                      HTTP_API_E_INTERNAL_ERROR */
                        ret = CURLE_BAD_PASSWORD_ENTERED;
                     }
                     /* Process challenge = nonce, get username and digest response */
                     vgcStatus = VGC_RP_BackChannel_NetworkResponseToChallenge (
                           vgcHdl,
                           translated_nonce,
                           (uint32_t  )  (strlen(d->nonce) / 2),
                           (uint8_t  *)  response,
                           (uint32_t *) &response_length,
                           (uint8_t  *)  username);
                     if (vgcStatus != VGC_RP_STATUS_OK || response_length > RESPONSE_LENGTH) {
                        failf(data, "VGC nonce processing failed, status = %#x", vgcStatus);
                        /* There is no libcurl error for this case. It will be translated in
                HTTP_API_E_INTERNAL_ERROR */
                        ret = CURLE_BAD_PASSWORD_ENTERED;
                     }
                     else {
                        if (gHTTP_PDL_AuthType != HTTP_PDL_AUTH_TYPE_SKIT) {
                           /* Add "@PDL" to username (For BSKYB and other projects, not for SKIT) */
                           if(username != NULL)
                           {
                              (void)strncat(username, "@PDL", VGC_RP_MAX_PEER_NAME_LENGTH + 4U - strlen(username));
                           }
                        }

                        /* Convert response to char string */
                        translated_response = (char *) malloc(1 + response_length * 2);
                        if (!translated_response) {
                           ret = CURLE_OUT_OF_MEMORY;
                        } else {
                           translate_response(response, translated_response, response_length);
                           translated_response[response_length * 2] = '\0';

                           ret = CURLE_OK;
                        }
                     }
                  }
               }
            }
         }
      }
   }

   if (CURLE_OK == ret) {

      Curl_safefree(*allocuserpwd);

      /*
   Authorization: Digest
   username=<usernameValue>,
   realm=<realmId>,
   nonce=<nonceValue>,
   uri=<aresourceURI>,
   response=<responseValue>,
   algorithm=<algId>,
   opaque=<opaqueValue>
       */
      *allocuserpwd =
            curl_maprintf( "Authorization: Digest "
                  "username=\"%s\", "
                  "realm=\"%s\", "
                  "nonce=\"%s\", "
                  "uri=\"%s\", "
                  "response=\"%s\", "
                  "algorithm=\"NDS\", "
                  "opaque=\"%s\""
                  "\r\n",
                  username,
                  d->realm,
                  d->nonce,
                  uripath, /* this is the PATH part of the URL */
                  translated_response,
                  d->opaque);
      infof(data, "Authorization header : #%s#", *allocuserpwd);
      if(!*allocuserpwd)
         ret = CURLE_OUT_OF_MEMORY;
      else
      {
        /* store the authentication response into the Curl structure */
        Curl_safefree(conn->data->curl_sess_ext.authentication_response);

        if ((conn->data->curl_sess_ext.authentication_response = (char*) malloc(strlen(*allocuserpwd)+1U)) != NULL)
        {
            /* Make sure we don't copy the final CRLF */
            char* cr_position;
            size_t length;
            cr_position = strchr( *allocuserpwd, '\r' );
            if ( cr_position )
            {
                length = cr_position - *allocuserpwd;
            }
            else
            {
                length = strlen( *allocuserpwd );
            }

            /* Copy everything BUT the final CRLF if it's there */
            strncpy( conn->data->curl_sess_ext.authentication_response,
                *allocuserpwd,
                length );
        }
        else
        {
            failf(data, "Unable to malloc %d bytes", strlen(*allocuserpwd)+1U);
            /* don't return an error */
        }
      }
   }

   /* Cleanup */
   Curl_safefree (translated_response);
   Curl_safefree (translated_nonce);
   Curl_safefree (username);
   Curl_safefree (response);
   if (vgcHdlCreated) {
      vgcStatus = VGC_RP_BackChannel_DestroyObject(vgcHdl);
      if (vgcStatus != VGC_RP_STATUS_OK) {
         failf(data, "VGC handle destruction failed, status = %#x", vgcStatus);
         if (CURLE_OK != ret)
            ret = CURLE_BAD_PASSWORD_ENTERED;
      }
   }
   (void) VGC_RP_Term();

   return ret;
}
#endif /* 0 */
#endif /* defined(HTTP_CURL_SGW) */

/* Not required for Evolution curl code base */
#if 0
/****************************** Static functions implementation *************************/
#if defined(HTTP_CURL_SGW)
/* Translate a char from 0-9, a-f and A-F to the corresponding hexadecimal value */
static CURLcode char_to_byte(char c,
                             uint8_t *b)
{
   if (c >= '0' && c <= '9')
      *b = (uint8_t) (c - '0');

   else if (c >= 'A' && c <= 'F')
      *b = (uint8_t) (c + 10 - 'A');

   else if (c >= 'a' && c <= 'f')
      *b = (uint8_t) (c + 10 - 'a');

   else
      /* There is no libcurl error for this case. It will be translated in HTTP_API_E_INTERNAL_ERROR */
      return CURLE_BAD_PASSWORD_ENTERED;

   return CURLE_OK;
}

static CURLcode translate_nonce(char *nonce,
                                uint8_t *translated_nonce)
{
   CURLcode ret = CURLE_OK;
   uint8_t translated_chars[2];
   int loop_count = 0;
   int translated_nonce_len = strlen(nonce) / 2;

   while (loop_count < translated_nonce_len)
   {
      /* Translate two chars from 0-9, a-f and A-F to the corresponding hexadecimal values */
      ret = char_to_byte( nonce[2 * loop_count], &translated_chars[0]);
      if (ret != CURLE_OK)
         break;

      ret = char_to_byte( nonce[2 * loop_count + 1], &translated_chars[1]);
      if (ret != CURLE_OK)
         break;

      /* Combine the two chars in one byte ; e.g. "2A" gives 2 * 16 + 10 = 42 = 0x2A */
      translated_nonce[loop_count] = (uint8_t) (translated_chars[0] * 16 + translated_chars[1]);

      loop_count++;
   }

   return ret;
}

static void translate_response(uint8_t *response,
                               char *translated_response,
                               uint32_t response_length)
{
   int loop_count = 0;
   uint8_t byte;
   char offset;

   /* Translate byte (0-255) to two chars.
     Example : 138 = 16 * 8 + 10 is translated to "8A" */
   for (loop_count = 0; loop_count < response_length; loop_count++)
   {
      /* Get first char of the pair */
      byte = response[loop_count] / 16;
      if (byte < 10)
         offset = '0';
      else
         offset = 'A' - 10;
      translated_response[2 * loop_count] = (char) byte + offset;

      /* Get second char of the pair */
      byte = response[loop_count] % 16;
      if (byte < 10)
         offset = '0';
      else
         offset = 'A' - 10;
      translated_response[2 * loop_count + 1] = (char) byte + offset;
   }

}

#endif
#endif
