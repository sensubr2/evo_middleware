
#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"

#include "http_header.h"
#include "httprequest.h"
#include "httphdr_stream.h"

#ifdef ENABLE_IPV6_SUPPORT
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#endif


/****************************************************************************
*
*  Function Name:  HttpHeader_Init
*  Description   :    initialises the hdr stream to create http request &
*                         keeps the cache data in HTTP_HEADER structure..
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HttpHeader_Init(HTTP_HEADER *self,const HTTP_URL *p_url,const char *p_cache,ULONG size)
{
    STATUS status = OK;
    self->p_url = p_url;
    status = HttpHdrStream_Init(&self->stream);
    if(OK == status)
    {
        HttpHdrCache_Init(&self->cache,p_cache,size,&self->stream);
    }
    return status;
}

static STATUS HttpHeader_AddVerb(HTTP_HEADER *self,const char *verb)
{
    return HttpHdrStream_Print(&self->stream,"%s %s HTTP/1.1\r\n",verb,self->p_url->uri);
}

/*ULive01731077: HTTP client not using cache control for streaming data*/
#ifdef CORE_CONFIG_HTTPC_HDR_CACHE_CONTROL_REQUIRED
static STATUS HttpHeader_AddCacheControl(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    return HttpHdrStream_Print(&self->stream,"cache-control: %s\r\n","no-cache");
}
#endif

/****************************************************************************
*
*  Function Name:  HttpHeader_AddHost
*  Description   :    if "host" filed is present in cache, use that else form it and use.
*  Parameters    :
*  Returns       :    Ok if added successfully , else NOT_OK.
*
*****************************************************************************/
static STATUS HttpHeader_AddHost(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    char    host[300];
    STATUS  status = NOT_OK;
    #ifdef ENABLE_IPV6_SUPPORT
      struct in6_addr dest_address;
    #endif

    if(Inputs->ReadHeaderFromCache)
        status = HttpHdrCache_WriteField(&self->cache,"host");

    if(status == NOT_OK)
    {
        #ifdef ENABLE_IPV6_SUPPORT
        if ( inet_pton(AF_INET6,(const char*)self->p_url->net_loc.host_id,(void *)&dest_address) > 0)
        {
            if(self->p_url->net_loc.port != TCP_HTTP_PORT && self->p_url->net_loc.port != 0)
                sprintf(host,"host: [%s]:%d\r\n",self->p_url->net_loc.host_id,self->p_url->net_loc.port);
            else
                sprintf(host,"host: [%s]\r\n",self->p_url->net_loc.host_id);
        }
        else
        #endif
        {
        if(self->p_url->net_loc.port != TCP_HTTP_PORT && self->p_url->net_loc.port != 0)
            sprintf(host,"host: %s:%d\r\n",self->p_url->net_loc.host_id,self->p_url->net_loc.port);
        else
            sprintf(host,"host: %s\r\n",self->p_url->net_loc.host_id);
        }
        status = HttpHdrStream_Print(&self->stream,host);
    }
    return status;
}

static STATUS HttpHeader_AddConnection(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    return HttpHdrStream_Print(&self->stream,"connection: %s\r\n","keep-alive");
}

static STATUS HttpHeader_AddAcceptAll(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    return HttpHdrStream_Print(&self->stream,"accept: %s\r\n","*/*");
}

static STATUS HttpHeader_AddRange(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    HttpHdrCache_WriteField(&self->cache,"range");
    return OK;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_AddContentType
*  Description   :    if "content-type" filed is present in cache, use that else form it and use.
*  Parameters    :
*  Returns       :    Ok if added successfully , else NOT_OK.
*
*****************************************************************************/

static STATUS HttpHeader_AddContentType(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    STATUS status   = NOT_OK;

    status = HttpHdrCache_WriteField(&self->cache,"content-type");

    if(status == NOT_OK)
       status = HttpHdrStream_Print(&self->stream,"content-type: %s\r\n","application/x-www-form-urlencoded");

    return OK;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_AddDate
*  Description   :    if "if-modified-since" filed is present in cache, use that else form it and use.
*  Parameters    :
*  Returns       :    Ok if added successfully , else NOT_OK.
*
*****************************************************************************/

static STATUS HttpHeader_AddDate(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    STATUS status   = NOT_OK;

    if(Inputs->ReadHeaderFromCache)
        status = HttpHdrCache_WriteField(&self->cache,"if-modified-since");

    if(status == NOT_OK && IsFieldValid((char *)Inputs->Date))
        status = HttpHdrStream_Print(&self->stream,"if-modified-since: %s\r\n",Inputs->Date);

    return OK;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_AddAgent
*  Description   :    if "user-agent" filed is present in cache, use that else form it and use.
*  Parameters    :
*  Returns       :    Ok if added successfully , else NOT_OK.
*
*****************************************************************************/

static STATUS HttpHeader_AddAgent(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{

    STATUS status        = NOT_OK;

    if (Inputs->ReadHeaderFromCache)
        status = HttpHdrCache_WriteField(&self->cache,"user-agent");

    if(status == NOT_OK && IsFieldValid((char *)Inputs->UserAgent))
        status = HttpHdrStream_Print(&self->stream,"user-agent: %s\r\n",Inputs->UserAgent);

    return status;
}


static STATUS HttpHeader_AddCookie(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{

    STATUS status        = OK;

#ifdef HTTP_SGW_USED
    if (IsFieldValid((char *)Inputs->cookie))
        status = HttpHdrStream_Print(&self->stream,"cookie: %s\r\n",Inputs->cookie);
#endif

    return status;
}

static STATUS HttpHeader_AddAuthentication(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{

#ifdef HTTP_SGW_USED

    STATUS status   = NOT_OK;

    if (IsFieldValid((char *)Inputs->attr.auth_type))
        status = HttpHdrStream_Print(&self->stream,"authorization: %s ",Inputs->attr.auth_type);

    if (status == OK && IsFieldValid((char *)Inputs->attr.username))
        status = HttpHdrStream_Print(&self->stream,"username=\"%s\", ",Inputs->attr.username);

    if (status == OK && IsFieldValid((char *)Inputs->attr.realm))
        status = HttpHdrStream_Print(&self->stream,"realm=\"%s\", ",Inputs->attr.realm);

    if (status == OK && IsFieldValid((char *)Inputs->attr.nonce))
        status = HttpHdrStream_Print(&self->stream,"nonce=\"%s\", ",Inputs->attr.nonce);

    if (status == OK && IsFieldValid((char *)self->p_url->uri))
        status = HttpHdrStream_Print(&self->stream,"uri=\"%s\", ",self->p_url->uri);

    if (status == OK && IsFieldValid((char *)Inputs->attr.response))
        status = HttpHdrStream_Print(&self->stream,"response=\"%s\", " ,Inputs->attr.response);

    if (status == OK && IsFieldValid((char *)Inputs->attr.algorithm))
        status = HttpHdrStream_Print(&self->stream,"algorithm=\"%s\", ",Inputs->attr.algorithm);

    if (status == OK && IsFieldValid((char *)Inputs->attr.opaque))
        status = HttpHdrStream_Print(&self->stream,"opaque=\"%s\"",Inputs->attr.opaque);

    if (status == OK)
        status = HttpHdrStream_Print(&self->stream,"\r\n");

#endif

    return OK;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_AddContentLength
*  Description   :    if "content-length" filed is present in cache, use that else form it and use.
*  Parameters    :
*  Returns       :    Ok if added successfully , else NOT_OK.
*
*****************************************************************************/

static STATUS HttpHeader_AddContentLength(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{

    STATUS status        = NOT_OK;
    char ContentLength[40];

    if (Inputs->ReadHeaderFromCache)
        status = HttpHdrCache_WriteField(&self->cache,"content-length");


    if(status == NOT_OK && (Inputs->ContentLength > 0))
    {
        sprintf(ContentLength,"content-length: %lu\r\n",Inputs->ContentLength);
        status = HttpHdrStream_Print(&self->stream,ContentLength);
    }

    return status;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_AddClientProprietaryEntry
*  Description   :    if any client proprietary entry is present then it will be added to the http request.
*  Parameters    :
*  Returns       :    OK always.
*
*****************************************************************************/
static STATUS HttpHeader_AddClientProprietaryEntry(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    if(IsHeaderTypeClientProprietary(Inputs->http_header_type_bitmask))
    {
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                    "HttpHeader_AddClientProprietaryEntry",
                    "Inputs->prop_hdr_size = [%d]",Inputs->prop_hdr_size));
        return  HttpHdrStream_Put(&(self->stream),Inputs->p_prop_hdr,Inputs->prop_hdr_size);
    }
    return OK;
}

static STATUS HttpHeader_AddEndOfHeader(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    return HttpHdrStream_Puts(&self->stream,"\r\n");
}



/****************************************************************************
*
*  Function Name:  HttpHeader_FormatGet
*  Description   :    form http "GET" type request here.
*  Parameters    :
*  Returns       :     Ok if formed successfully , else NOT_OK.
*
*****************************************************************************/
STATUS HttpHeader_FormatGet(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    STATUS status = OK;

    status = HttpHeader_AddVerb(self,"GET");
/*ULive01731077: HTTP client not using cache control for streaming data*/
#ifdef CORE_CONFIG_HTTPC_HDR_CACHE_CONTROL_REQUIRED
    if(OK == status)
        status = HttpHeader_AddCacheControl(self,Inputs);
#endif

    if(OK == status)
        status = HttpHeader_AddHost(self,Inputs);

#ifndef ENABLE_NWFILE_PLAYBACK
    if(OK == status)
        status = HttpHeader_AddAcceptAll(self,Inputs);
#endif

    if(OK == status)
        status = HttpHeader_AddRange(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddConnection(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddDate(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddAgent(self,Inputs);
   /*Here status of HttpHeader_AddAgent() not required to handle */
    status = HttpHeader_AddAuthentication(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddCookie(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddClientProprietaryEntry(self,Inputs);
    if(OK == status)
        status =  HttpHeader_AddEndOfHeader(self,Inputs);
    return status;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_FormatHead
*  Description   :    Forms Http "HEAD" type request here.
*  Parameters    :
*  Returns       :     Ok if formed successfully , else NOT_OK.
*
*****************************************************************************/
STATUS HttpHeader_FormatHead(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    STATUS status = OK;

    status = HttpHeader_AddVerb(self,"HEAD");

#ifdef CORE_CONFIG_HTTPC_HDR_CACHE_CONTROL_REQUIRED
    if(OK == status)
        status = HttpHeader_AddCacheControl(self,Inputs);
#endif

    if(OK == status)
        status = HttpHeader_AddAcceptAll(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddHost(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddConnection(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddDate(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddAgent(self,Inputs);
    /*Here status of HttpHeader_AddAgent() not required to handle */
    status = HttpHeader_AddAuthentication(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddClientProprietaryEntry(self,Inputs);
    if(OK == status)
        status =  HttpHeader_AddEndOfHeader(self,Inputs);
    return status;
}

/****************************************************************************
*
*  Function Name:  HttpHeader_FormatPost
*  Description   :    form http "POST" type request here.
*  Parameters    :
*  Returns       :     Ok if formed successfully , else NOT_OK.
*
*****************************************************************************/

STATUS HttpHeader_FormatPost(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs)
{
    STATUS status = OK;

    status = HttpHeader_AddVerb(self,"POST");

#ifdef CORE_CONFIG_HTTPC_HDR_CACHE_CONTROL_REQUIRED
    if(OK == status)
        status = HttpHeader_AddCacheControl(self,Inputs);
#endif

    if(OK == status)
        status = HttpHeader_AddAcceptAll(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddHost(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddConnection(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddContentType(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddContentLength(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddAgent(self,Inputs);
    /*Here status of HttpHeader_AddAgent() not required to handle */
    status = HttpHeader_AddAuthentication(self,Inputs);
    if(OK == status)
        status = HttpHeader_AddClientProprietaryEntry(self,Inputs);
    if(OK == status)
        status =  HttpHeader_AddEndOfHeader(self,Inputs);
    return status;
}


BOOLEAN IsFieldValid(char *field)
{
    return (BOOLEAN)(strcmp(field,"\0"));
}

void HttpHeader_Free(HTTP_HEADER *self)
{
    HttpHdrStream_Free(&(self->stream));
}


