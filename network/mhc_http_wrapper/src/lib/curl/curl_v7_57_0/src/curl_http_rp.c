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

#include <curl_http/curl_http_rp.h>



/* Check if the request is a POST */
CURLcode curl_http_rp_request_is_post(CURL * handle, uint32_t *isPost)
{
  struct SessionHandle *hdl = (struct SessionHandle *) handle;

  if (hdl == NULL)
    {return CURLE_BAD_FUNCTION_ARGUMENT;}

  if ((hdl->set.httpreq == HTTPREQ_POST) || (hdl->set.postfields))
    {*isPost = (uint32_t)1;}
  else
    {*isPost = (uint32_t)0;}

  return CURLE_OK;
}


/* If POSTFIELD has been set, returns its value, otherwise NULL */
CURLcode curl_http_rp_postfield_get(CURL * handle, char **postfield)
{
  struct SessionHandle *hdl = (struct SessionHandle *) handle;

  if (hdl == NULL)
    {return CURLE_BAD_FUNCTION_ARGUMENT;}

  /* Note that both Curl_open and curl_easy_reset set this field to 0 */
  *postfield = hdl->set.postfields;

  return CURLE_OK;
}


/* Figure out how much data there is to post */
CURLcode curl_http_rp_post_size_get(CURL * handle, size_t * postSize)
{
  struct SessionHandle *hdl = (struct SessionHandle *) handle;

  if (hdl == NULL)
    {return CURLE_BAD_FUNCTION_ARGUMENT;}

  /* These lines have been found in curl/src/http.c around line 2179, in "case HTTPREQ_POST" */
  /* Warning, libcurl considers postfieldsize as a curl_off_t, here we use size_t */
  if (hdl->set.postfieldsize != -1)
    {*postSize = (size_t) hdl->set.postfieldsize;}
  else if (hdl->set.postfields)
    {*postSize = (size_t) strlen(hdl->set.postfields);}
  else
    {*postSize = (size_t)0;}

  return CURLE_OK;
}

/* Return multi handle to which easy handle is associated */
CURLM *curl_http_rp_get_multi(CURL * handle)
{
    struct SessionHandle *hdl = (struct SessionHandle *) handle;

    if (hdl == NULL)
    {
        return NULL;
    }
    return (CURLM *) (hdl->multi);
}
