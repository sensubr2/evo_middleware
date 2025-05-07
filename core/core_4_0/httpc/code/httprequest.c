#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"

#include "httprequest.h"
#include "http_sgw.h"
#include "httpsm.h"


/***********************************
  Constant declarations
 ************************************/
INLINE BOOLEAN IsHttpSecureUsed(HTTP_SESSION *HttpSession);


/****************************************************************************
*
*  Function Name:  GetDate   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void GetDate(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs)
{

#ifdef HTTP_IGNORE_LAST_MODIFIED
    HttpSession->Request.last_modified= 0; 
#endif
    if (HttpSession->Request.last_modified != 0)
    {            
        ConvertTimeStampToHttpDate(HttpSession->Request.last_modified, (UBYTE *)Inputs->Date);
    }   
}
/****************************************************************************
*
*  Function Name:  GetUserAgent   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void GetUserAgent(HTTP_CONNECTION *htt_conn , HTTP_HEADER_INPUTS *Inputs)
{
    char      *pAgentStr;
    MEMORY_TAG user_agent_tag = NULL;

    if(htt_conn->user_agent_tag)
        user_agent_tag = htt_conn->user_agent_tag;        
    else
        OfsGetAppConfiguredUserAgent(&user_agent_tag);

    if(user_agent_tag && (CMIMemoryLock(user_agent_tag, (void**)&pAgentStr) == OK))
    {        
        memcpy(Inputs->UserAgent,pAgentStr,strlen(pAgentStr));
        (void)CMIMemoryUnlock(user_agent_tag);
    }
}

/****************************************************************************
*
*  Function Name:  IsHeaderTypeFull   
*  Description   :    check whether header type is full or not.
*                         Header type full means,cache data has complete header and we need not to 
*                         create any extra entry in the header
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
BOOLEAN IsHeaderTypeFull(HTTP_HEADER_TYPE header_type_bitmask)
{
    return ((header_type_bitmask & HTTP_HEADER_TYPE_FULL)? TRUE : FALSE);
}
/****************************************************************************
*
*  Function Name:  IsHeaderTypeStandard   
*  Description   :    check whether header type is standard or not.
*                         standard header means all standard header supported by Http spec.  
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
BOOLEAN IsHeaderTypeStandard(HTTP_HEADER_TYPE header_type_bitmask)
{
    return ((header_type_bitmask & HTTP_HEADER_TYPE_ENTRY_STD_HTTP)? TRUE : FALSE);
}
/****************************************************************************
*
*  Function Name:  IsHeaderTypeClientProprietary   
*  Description   :    check whether header type is client proprietary or not.
*                         client specific header is called client proprietary header (which are not part of Http spec).  
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/

BOOLEAN IsHeaderTypeClientProprietary(HTTP_HEADER_TYPE header_type_bitmask)
{
    return((header_type_bitmask & HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP)? TRUE : FALSE);
}

/****************************************************************************
*
*  Function Name:  Add_PostPayload   
*  Description   :    Payload to be accompained with POST request.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void Add_PostPayload(HTTP_SESSION *HttpSession)
{
    char *pStr;     
    HTTP_HEADER *RequestHeader = &(HttpSession->Request.RequestHeader);

    if (HttpSession->Request.postData_size > 0 && HttpSession->Request.postData_tag)
    {    
        if(CMIMemoryLock(HttpSession->Request.postData_tag, (void**)&pStr) == OK)
        {                  
            HttpHdrStream_Put(&(RequestHeader->stream),pStr,HttpSession->Request.postData_size);            
            CMIMemoryUnlock(HttpSession->Request.postData_tag);
        }
    }    
}
/****************************************************************************
*
*  Function Name:  FormFinalRequest   
*  Description   :    form the final request from stream object.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void FormFinalRequest(HTTP_SESSION *HttpSession)
{
    HttpSession->Request.RequestHeader.stream.p_start_replica_for_free = HttpSession->Request.RequestHeader.stream.p_start;
    HttpSession->state      = SENDING_REQUEST;
    RequestPollTimer();      
}

/****************************************************************************
*
*  Function Name:  GetCachedData   
*  Description   :    get header entry from cache.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS GetCachedData(HTTP_SESSION *HttpSession,
                        HTTP_HEADER_INPUTS  *Inputs)
{
    HTTP_HEADER_TYPE header_type_bitmask = HttpSession->acq_params.header_type_bitmask;
    STATUS           status = OK;

    if(IsHeaderTypeFull(header_type_bitmask)||IsHeaderTypeStandard(header_type_bitmask))
    {
        Inputs->cache_hdr_tag  = HttpSession->acq_params.http_std_or_full_hdr_tag;
        Inputs->cache_hdr_size = HttpSession->acq_params.http_std_or_full_hdr_size;        
        
        status = CMIMemoryLock(Inputs->cache_hdr_tag, (void **)&Inputs->p_cache_hdr);
    }
    
    return status;
}

/****************************************************************************
*
*  Function Name:  GetClientProprietaryData   
*  Description   :    get cleint propretary header entry.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS GetClientProprietaryData(HTTP_SESSION *HttpSession,
                                    HTTP_HEADER_INPUTS  *Inputs)
{
    HTTP_HEADER_TYPE header_type_bitmask = HttpSession->acq_params.header_type_bitmask;   
    STATUS           status = OK;

    if(IsHeaderTypeClientProprietary(header_type_bitmask))
    {             
        Inputs->prop_hdr_tag  = HttpSession->acq_params.http_client_proprietary_hdr_tag;
        Inputs->prop_hdr_size = HttpSession->acq_params.http_client_proprietary_hdr_size;

        status = CMIMemoryLock(Inputs->prop_hdr_tag, (void **)&Inputs->p_prop_hdr);
    }   
    
    return status;
}



/****************************************************************************
*
*  Function Name:  FillRequiredDataForHeaderCreation   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void FillRequiredDataForHeaderCreation(HTTP_SESSION      *HttpSession,
                                                HTTP_CONNECTION     *htt_conn,
                                                HTTP_HEADER_INPUTS  *Inputs)
{  

    if(IsHeaderTypeStandard(HttpSession->acq_params.header_type_bitmask))
        Inputs->ReadHeaderFromCache = TRUE;        

    Inputs->http_header_type_bitmask = HttpSession->acq_params.header_type_bitmask;   
    Inputs->ContentLength            = HttpSession->Request.postData_size;

    GetUserAgent(htt_conn,Inputs);
    GetDate(HttpSession,Inputs);
    GetAuthenticationDetails(HttpSession,Inputs);
    GetCookie(HttpSession,Inputs);

}

/****************************************************************************
*
*  Function Name:  FormHeaderFromCache   
*  Description   :   form request header from cache data. 
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS FormHeaderFromCache(HTTP_HEADER   *RequestHeader,
                                    char          *p_cache_hdr,
                                    ULONG         size_in_cache)

{
    return HttpHdrStream_Put(&(RequestHeader->stream),p_cache_hdr,size_in_cache);    
}


/****************************************************************************
*
*  Function Name:  FormHeaderFromScratch   
*  Description   :    form request header from scratch. 
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS FormHeaderFromScratch(HTTP_SESSION     *HttpSession,
                                    HTTP_CONNECTION  *htt_conn)
{   
    HTTP_HEADER_INPUTS  Inputs;        
    HTTP_REQUEST_OBJECT *Request = &(HttpSession->Request);    
    HTTP_HEADER         *RequestHeader = &(Request->RequestHeader);
    STATUS              status = OK;

    memset(&Inputs,0x0,sizeof(HTTP_HEADER_INPUTS));

    FillRequiredDataForHeaderCreation(HttpSession,htt_conn,&Inputs);

    do
    {
        if(OK != (status = GetClientProprietaryData(HttpSession,&Inputs)))
            break;
            
        if(IsMethod_GET(Request))
        {
            if(OK != (status = HttpHeader_FormatGet(RequestHeader,&Inputs)))
                break;
        }
        else if(IsMethod_HEAD(Request))
        {
            if(OK != (status = HttpHeader_FormatHead(RequestHeader,&Inputs)))   
                break;
        }
        
        else if(IsMethod_POST(Request))
        {
            if(OK != (status = HttpHeader_FormatPost(RequestHeader,&Inputs)))
                 break;
        }
        
        if(Inputs.p_prop_hdr != NULL)
        {    
            CMIMemoryUnlock(Inputs.prop_hdr_tag);
        }
        
    }while(FALSE);

    return status;
    
}


/****************************************************************************
*
*  Function Name:  FormHeader   
*  Description   :    form request header either from cache or from scratch. 
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS FormHeader(HTTP_SESSION       *HttpSession,
                    HTTP_HEADER_INPUTS  *Inputs,
                    HTTP_CONNECTION     *htt_conn)
{
    HTTP_HEADER *RequestHeader = &(HttpSession->Request.RequestHeader);

    if(IsHeaderTypeFull(HttpSession->acq_params.header_type_bitmask))
    {
        return FormHeaderFromCache(RequestHeader,Inputs->p_cache_hdr,Inputs->cache_hdr_size);
    }
    else
    {
        return FormHeaderFromScratch(HttpSession,htt_conn);
    }    
}
/****************************************************************************
*
*  Function Name:  CreateHttpRequest   
*  Description   :    cretaes the http request that will be sent to the server.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS CreateHttpRequest(HTTP_SESSION *HttpSession,
                               const HTTP_URL *p_url,
                               HTTP_CONNECTION *htt_conn)
                              
{
    STATUS                status = OK;
    HTTP_HEADER_INPUTS    Inputs;    

    HTTP_HEADER *RequestHeader = &(HttpSession->Request.RequestHeader);
    
    memset(&Inputs,0x0,sizeof(HTTP_HEADER_INPUTS));
    
    memset(RequestHeader,0x0,sizeof(HTTP_HEADER));

    do
    {
        if(OK != (status = GetCachedData(HttpSession,&Inputs)))
            break;

        if(OK != (status = HttpHeader_Init(RequestHeader,p_url,Inputs.p_cache_hdr,Inputs.cache_hdr_size)))
            break;

        if(OK != (status = FormHeader(HttpSession,&Inputs,htt_conn)))
            break;

        Add_PostPayload(HttpSession);  

        FormFinalRequest(HttpSession);  

        if (Inputs.p_cache_hdr != NULL)
        {
            CMIMemoryUnlock(Inputs.cache_hdr_tag);
            Inputs.p_cache_hdr = NULL;
        }

        InitResponseHeaderToDefault(&(HttpSession->parsed_response));

    }while(FALSE);
    
    return (status);
}



/****************************************************************************
*
*  Function Name:  FormAndSendUnAuthorizedAccessRequest   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS FormAndSendUnAuthorizedAccessRequest(HTTP_SESSION *HttpSession)
{
    UBYTE *URL;
    HTTP_CONNECTION *htt_conn_entry = NULL;
    STATUS status = MEMORY_ERROR;
    HTTP_URL URLObject ;

    if (CMIMemoryLock(HttpSession->Request.URL_tag, (void**)&URL) == OK)
    {
        if((htt_conn_entry = GetHttpConnectionByClientId(HttpSession->acq_params.notify_cb)) != NULL)
        {

            HttpUrl_Init(&URLObject,
                         (const char*)URL,
                         IsHttpSecureUsed(HttpSession),
                         htt_conn_entry->server_info.server_type);

            /* initiate an HTTP request */
            status = CreateHttpRequest(HttpSession,
                                       &URLObject,
                                       htt_conn_entry);

            HttpUrl_UnInit(&URLObject);

        }

        CMIMemoryUnlock(HttpSession->Request.URL_tag);
    }
    return status;
}

