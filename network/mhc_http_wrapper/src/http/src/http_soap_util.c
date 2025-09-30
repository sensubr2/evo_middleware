/*
    Copyright (c) NDS Limited 2010

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

#include <string.h>

#include <http_soap.h>

/****************************** Defines ******************************/

#define HTTP_SOAP_CODE_OK       200U
#define HTTP_SOAP_SERVER_ERROR  500U

#define HTTP_SOAP_HDR_LEN   256U
#define HTTP_SOAP_BUF_LEN   4096U


#define HTTP_SOAP_BODY  "Body"
#define HTTP_SOAP_DETAIL "detail"


#define HTTP_SOAP_ENVELOPE \
      "<s:Envelope " \
      "xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" " \
      "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">" \
      "<s:Body>" \
      "</s:Body>" \
      "</s:Envelope>"

/* timeout before closing the socket */
#define HTTP_SOAP_TIMEOUT   30


/************************** static functions ***************************/

static void * HTTP_SOAP_malloc(uint32_t size);

static SYSTEM_STATUS HTTP_SOAP_free( void* ptr );

static int HTTP_SOAP_Thread_PrintMsg(char *msg);

static int HTTP_SOAP_Thread_PrintError(char *msg);

static char *HTTP_SOAP_strdup(const char *str);

static uint8_t *HTTP_SOAP_CreateBody(SYSTEMUTIL_XML_Document_t envelope);

static size_t HTTP_SOAP_BodyCB(const void * buffer,
                              size_t size,
                              size_t nmemb,
                              void * stream);

static int HTTP_SOAP_ProgCB(void *clientp,
                            double dltotal,
                            double dlnow,
                            double ultotal,
                            double ulnow);

static SYSTEMUTIL_XML_Element_t HTTP_SOAP_Find_Element(SYSTEMUTIL_XML_Document_t doc, const DOMString name);


/* As per POSIX malloc() - uses Fusion heap pool for this component */
static void * HTTP_SOAP_malloc(uint32_t size)
{
    return (MEMMAN_API_AllocStaticP(gHTTP_Soap_MemPool, (uint32_t)size));
}

/* As per POSIX free() - uses Fusion heap pool for this component */
static SYSTEM_STATUS HTTP_SOAP_free( void* ptr )
{
    return MEMMAN_API_FreeStaticP(gHTTP_Soap_MemPool, ptr);
}

static int HTTP_SOAP_Thread_PrintMsg(char *msg)
{
    DBG_DECLARE(("HTTP_SOAP_Thread_PrintMsg"));

    (void)msg;

    DBG_PRINT_I((msg));
    return 0;
}

static int HTTP_SOAP_Thread_PrintError(char *msg)
{
    DBG_DECLARE(("HTTP_SOAP_Thread_PrintError"));

    (void)msg;

    DBG_PRINT_E((msg));
    return 0;
}

static char *HTTP_SOAP_strdup(const char *str)
{
    size_t l_len;
    char *l_copy;

    l_len = strlen(str) + 1U;

    if ((l_copy = (char *)prvHTTP_SOAP_MEMMAN_Malloc(l_len)) == NULL)
    {
        return (NULL);
    }

    memcpy(l_copy, str, l_len);

    return (l_copy);
}

static uint8_t *HTTP_SOAP_CreateBody(SYSTEMUTIL_XML_Document_t envelope)
{
    SYSTEMUTIL_XML_Node_t l_node_child = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    uint8_t *l_body = NULL;

    DBG_ENTER(("HTTP_SOAP_CreateBody"));

    /** Get the actionName node of the action_xml_doc which should be the first child of this doc **/
    l_node_child = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t) ((void *)envelope));
    if(NULL == l_node_child)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild failed"));
        DBG_RETURN(("HTTP_SOAP_CreateBody"), NULL);
    }

    l_body = SYSTEMUTIL_XML_NodetoString(l_node_child, gHTTP_SOAP_context);

    if(NULL == l_body)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_NodetoString failed"));
    }

    DBG_RETURN(("HTTP_SOAP_CreateBody"), l_body);
}

/* Do not lock l_reqInfo->reqInfo_mutex here: */
static size_t HTTP_SOAP_BodyCB(const void * buffer,
                              size_t size,
                              size_t nmemb,
                              void * stream)
{
    HTTP_SOAP_RequestInfo_t *l_reqInfo = (HTTP_SOAP_RequestInfo_t *) stream;
    uint8_t *l_buffer = NULL;
    size_t l_bufferSize = 0U;
    size_t l_packetSize = 0U;

    DBG_ENTER(("HTTP_SOAP_BodyCB"));

    l_packetSize = (size_t)(nmemb * size);

    if (l_reqInfo->stopping_download == true)
    {
        DBG_RETURN(("HTTP_SOAP_BodyCB"), l_packetSize);
    }

    /* check if size doesn't exceed buffer size*/
    if((l_reqInfo->byteReceived + l_packetSize) >= l_reqInfo->outBufferSize)
    {
        l_bufferSize = l_reqInfo->byteReceived + l_packetSize + 1U;  /* +1U to write '\0' */
        l_buffer = prvHTTP_SOAP_MEMMAN_Realloc(l_reqInfo->outBuffer, l_bufferSize);

        if(NULL == l_buffer)
        {
            DBG_PRINT_E(("Impossible to reallocate new buffer for input file!!"));

            l_reqInfo->byteReceived = 0xFFFFFFFFU;
            l_reqInfo->stopping_download = true;
        }
        else
        {
            DBG_PRINT_I(("New buffer of %u bytes reallocated for input file", l_bufferSize));

            memcpy(l_buffer + l_reqInfo->byteReceived , buffer, l_packetSize );
            memset(l_buffer + l_reqInfo->byteReceived + l_packetSize, 0, 1U);

            l_reqInfo->outBuffer = l_buffer;
            l_reqInfo->outBufferSize = l_bufferSize;
            l_reqInfo->byteReceived += l_packetSize;
        }
    }
    else
    {
        /* Copy the received data to the buffer */
        (void)memcpy(l_reqInfo->outBuffer + l_reqInfo->byteReceived,
                     buffer,
                     l_packetSize);

        /* Update of the number of bytes received */
        l_reqInfo->byteReceived += l_packetSize;
    }

    DBG_RETURN(("HTTP_SOAP_BodyCB"), l_packetSize);
}

/* Do not lock l_reqInfo->reqInfo_mutex here: */
static int HTTP_SOAP_ProgCB(void *clientp,
                            double dltotal,
                            double dlnow,
                            double ultotal,
                            double ulnow)
{
    int l_rc = 0;
    HTTP_SOAP_RequestInfo_t *l_reqInfo = (HTTP_SOAP_RequestInfo_t *)clientp;

    DBG_ENTER(("HTTP_SOAP_ProgCB"));

    dltotal = dltotal;
    dlnow = dlnow;
    ultotal = ultotal;
    ulnow = ulnow;

    if (l_reqInfo->stopping_download)
    {
        DBG_PRINT_E(("Stopping download"));
        l_rc = -1;
    }

    DBG_RETURN(("HTTP_SOAP_ProgCB"),l_rc);
}

/* This function looks for an element of a given LocalName.
 * It is used to find the element of name "Body" because we can not assume "s:Body"
 * and use SYSTEMUTIL_XML_Document_getElementById().
 * This is not a generic function of research as the whole XML doc is not completely covered.
 */
static SYSTEMUTIL_XML_Element_t HTTP_SOAP_Find_Element(SYSTEMUTIL_XML_Document_t doc, const DOMString name)
{
    SYSTEMUTIL_XML_Node_t l_node_child = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node_nextSibling = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    const DOMString l_local_name = NULL;
    size_t l_len = 0U;

    DBG_ENTER(("HTTP_SOAP_Find_Element"));

    if (!name)
    {
        DBG_PRINT_E(("Given string is NULL!"));
    }
    else
    {
        l_len = strlen((char *)name);
    
        l_node_child = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)((void *)doc));
    
        while (l_node_child != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            l_node_nextSibling = l_node_child;
            do
            {
                l_local_name = SYSTEMUTIL_XML_Node_getLocalName(l_node_nextSibling);
    
                if (l_local_name != NULL)
                {
                    if (strncmp((char *)name, (char *)l_local_name, l_len) == 0)
                    {
                        DBG_RETURN(("HTTP_SOAP_Find_Element"),
                                    (SYSTEMUTIL_XML_Element_t)((void *)l_node_nextSibling)); /* Found */
                    }
                }
                l_node_nextSibling = SYSTEMUTIL_XML_Node_getNextSibling(l_node_nextSibling);
            }
            while(l_node_nextSibling != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE);
    
            l_node_child = SYSTEMUTIL_XML_Node_getFirstChild(l_node_child);
        }
    }
    DBG_RETURN(("HTTP_SOAP_Find_Element"), (SYSTEMUTIL_XML_Element_t)((void *)l_node_child));
}


/************************** public functions ***************************/

SYSTEM_STATUS HTTP_SOAP_CreateContext(void)
{
    return( SYSTEMUTIL_CTX_ContextCreate(&gHTTP_SOAP_context,
                                         HTTP_SOAP_malloc,
                                         HTTP_SOAP_free,
                                         HTTP_SOAP_Thread_PrintMsg,
                                         HTTP_SOAP_Thread_PrintError));
}

SYSTEM_STATUS HTTP_SOAP_DestroyContext(void)
{
    return (SYSTEMUTIL_CTX_ContextDestroy(gHTTP_SOAP_context));
}

SYSTEM_STATUS HTTP_SOAP_setOptions(HTTP_SOAP_RequestInfo_t *reqInfo)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_ret;

    DBG_ENTER(("HTTP_SOAP_setOptions"));

    /* HTTP_API_OPT_URL */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_URL,reqInfo->url);
    if (HTTP_API_E_OK != l_ret)
    {
        DBG_PRINT_E(("- Set option HTTP_API_OPT_URL FAILURE:error  0x%x", l_ret));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto end;
    }

    /* HTTP_API_OPT_HTTPHEADER */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_HTTPHEADER,reqInfo->headers);
    if (HTTP_API_E_OK != l_ret)
    {
        DBG_PRINT_E(("- Set option HTTP_API_OPT_HTTPHEADER FAILURE:error  0x%x", l_ret));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto end;
    }

    /* If the reqInfo->handle was valid before, HTTP_API_Setopt should never fail from here on. */

    /* HTTP_API_OPT_POST */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_POST,1);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));

    /* HTTP_API_OPT_IGNORE_CONTENT_LENGTH */
    l_ret = HTTP_API_Setopt(reqInfo->handle, HTTP_API_OPT_IGNORE_CONTENT_LENGTH, 0); /* Do not ignore */
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));
    
    /* HTTP_API_OPT_POSTFIELDS */
    l_ret = HTTP_API_Setopt(reqInfo->handle, HTTP_API_OPT_POSTFIELDS, reqInfo->inBuffer);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));

    /* printf the body length*/
    DBG_PRINT_I(("- strlen of body = %u", strlen((char *)reqInfo->inBuffer)));

    /* HTTP_API_OPT_POSTFIELDS_SIZE */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_POSTFIELDSIZE, strlen((char *)reqInfo->inBuffer));
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));

    /* HTTP_API_OPT_WRITEFUNCTION */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_WRITEFUNCTION, HTTP_SOAP_BodyCB);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));
    
    /* HTTP_API_OPT_WRITEDATA */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_WRITEDATA,(void*)reqInfo);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));
    
    /* Enable progress */
    l_ret = HTTP_API_Setopt(reqInfo->handle, HTTP_API_OPT_NOPROGRESS, 0);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));

    /* HTTP_API_OPT_PROGRESSFUNCTION */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_PROGRESSFUNCTION,HTTP_SOAP_ProgCB);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));
    
    /* HTTP_API_OPT_PROGRESSDATA */
    l_ret = HTTP_API_Setopt(reqInfo->handle,HTTP_API_OPT_PROGRESSDATA,(void*)reqInfo);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));

    /* HTTP_API_OPT_TIMEOUT */
    l_ret = HTTP_API_Setopt(reqInfo->handle, HTTP_API_OPT_TIMEOUT, HTTP_SOAP_TIMEOUT); /* Do not ignore */
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));
    
    /* HTTP_API_OPT_SECURITY_MODE */
    l_ret = HTTP_API_Setopt(reqInfo->handle, HTTP_API_OPT_SECURITY_MODE, HTTP_API_SECURITY_MODE_CLEAR_SCHEME);
    HTTP_ASSERT((HTTP_API_E_OK == l_ret));

end:
    DBG_RETURN(("HTTP_SOAP_setOptions"), l_status);
}


void HTTP_SOAP_Async_CB(HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_Event_t event,
                        SYSTEM_STATUS status,
                        void *userData)
{
    HTTP_SOAP_RequestInfo_t * l_reqInfo = (HTTP_SOAP_RequestInfo_t *)userData;
    SYSTEMUTIL_XML_Document_t l_response_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    uint32_t l_http_code = 0U;
    int l_rc = 0;

    DBG_ENTER(("HTTP_SOAP_Async_CB"));

    (void)sessionHandle;

    (void)SYSTEMUTIL_THR_MutexLock(l_reqInfo->reqInfo_mutex);

    DBG_PRINT_PARAMS((" - sessionHandle = %#x", sessionHandle));
    DBG_PRINT_PARAMS((" - event = %#x", event));
    DBG_PRINT_PARAMS((" - status = %#x", status));
    DBG_PRINT_PARAMS((" - userData = %#x", userData));

    /* Check the event received in the callback */
    if(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == event)
    {
        (void)HTTP_API_GetInfo(l_reqInfo->handle, HTTP_API_INFO_RESPONSE_CODE, &l_http_code);

        if ((l_http_code != HTTP_SOAP_CODE_OK) && (l_http_code != HTTP_SOAP_SERVER_ERROR))
        {
              DBG_PRINT_E(("HTTP code (%u) was not expected!", l_http_code));
              event = HTTP_API_ASYNC_EVENT_ERROR;
        }
        else
        {
            /** Process the received data **/
            /* Create a xml doc from the received buffer */
            l_rc = HTTP_SOAP_CreateXmlDoc(l_reqInfo->outBuffer,
                                          &l_response_xml_doc,
                                          l_reqInfo->client_ctx);
            if(0 != l_rc)
            {
                DBG_PRINT_E(("HTTP_SOAP_CreateXmlDoc failed (status : %d)", l_rc));
                event = HTTP_API_ASYNC_EVENT_ERROR;
                l_response_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
            }
            else
            {
                /* Remove envelope from the doc */
                l_rc = HTTP_SOAP_RemoveEnvelope(l_response_xml_doc,
                                                l_reqInfo->client_ctx);
                if(0 != l_rc)
                {
                    DBG_PRINT_E(("HTTP_SOAP_RemoveEnvelope failed (status : %d)", l_rc));
                    event = HTTP_API_ASYNC_EVENT_ERROR;
      
                    (void)SYSTEMUTIL_XML_Document_free(l_response_xml_doc);
                    l_response_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
                }
            }
        }
    }

   /* Now call the client callback with the response xml document */
   (void)l_reqInfo->soap_response_cb((HTTP_SOAP_Handle_t *) l_reqInfo,
                                     event,
                                     l_response_xml_doc,
                                     l_reqInfo->userdata);

    l_reqInfo->magic = MAGIC_INVALID;

    (void)SYSTEMUTIL_THR_MutexUnlock(l_reqInfo->reqInfo_mutex);

    HTTP_SOAP_CleanHandle(l_reqInfo);

    DBG_VOID_RETURN(("HTTP_SOAP_Async_CB"));
}

int HTTP_SOAP_CreateEnvelope(SYSTEMUTIL_XML_Document_t * envelope_xml_doc)
{
    char * l_envelope = HTTP_SOAP_ENVELOPE;
    SYSTEM_STATUS l_ret;
    int l_rc = 0;

    DBG_ENTER(("HTTP_SOAP_CreateEnvelope"));
    
    l_ret = SYSTEMUTIL_XML_ParseBuffer((uint8_t *) l_envelope,
                                        envelope_xml_doc,
                                        gHTTP_SOAP_context);
    if(SYSTEMUTIL_STATUS_OK != l_ret)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_ParseBuffer failed (status : %x)", l_ret));
        l_rc = -1;
    }

    DBG_RETURN(("HTTP_SOAP_CreateEnvelope"), l_rc);
}

int HTTP_SOAP_AppendToEnvelope(SYSTEMUTIL_XML_Document_t envelope_xml_doc,
                               SYSTEMUTIL_XML_Document_t action_xml_doc)
{
    SYSTEM_STATUS l_ret;
    int l_rc = 0;
    SYSTEMUTIL_XML_Element_t l_node_parent = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node_content = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node_contentClone = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    DBG_ENTER(("HTTP_SOAP_AppendToEnvelope"));

    l_node_parent = HTTP_SOAP_Find_Element(envelope_xml_doc, (DOMString)HTTP_SOAP_BODY);
    if(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE == l_node_parent)
    {
        DBG_PRINT_E(("HTTP_SOAP_Find_Element failed"));
        l_rc = -1;
        return l_rc;
    }

    /** Get the actionName node of the action_xml_doc which should be the first child of this doc **/
    l_node_content = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t) ((void *)action_xml_doc));
    if(NULL == l_node_content)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild failed !!!"));
        l_rc = -1;
        return l_rc;
    }
    
    /** Clone the actionName node in the http soap context **/
    l_node_contentClone = SYSTEMUTIL_XML_Node_cloneNode(l_node_content,
                                                        true,
                                                        gHTTP_SOAP_context);
    if(NULL == l_node_contentClone)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_cloneNode failed !!!"));
        l_rc = -1;
        return l_rc;
    }
    
    /** Append actionName clone node to parent node **/
    l_ret = SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)((void *)l_node_parent),
                                             l_node_contentClone);
    if(SYSTEMUTIL_STATUS_OK != l_ret)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_appendChild failed (status : %x)", l_ret));
        l_rc = -1;
        return l_rc;
    }

    DBG_RETURN(("HTTP_SOAP_AppendToEnvelope"), l_rc);
}

int HTTP_SOAP_CreateSoapactionHeader(SYSTEMUTIL_XML_Document_t action_xml_doc,
                                     char ** soapactionHeader)
{
    int l_rc = 0;
    SYSTEMUTIL_XML_Node_t l_node_actionName = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    const DOMString l_localName = NULL;
    const DOMString l_service_type = NULL;

    DBG_ENTER(("HTTP_SOAP_CreateSoapactionHeader"));

    /* Get the actionName node which should be the first node attached to the xml doc node */
    l_node_actionName = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t) ((void *)action_xml_doc));
    if(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE == l_node_actionName)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild failed "));
        l_rc = -1;
        return l_rc;
    }

    /* Extract the actionName from the actionName node*/
    l_localName = SYSTEMUTIL_XML_Node_getLocalName(l_node_actionName);
    if(NULL == l_localName)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getLocalName failed "));
        l_rc = -1;
        return l_rc;
    }

    /* Extract the service type from the content node */
    l_service_type = SYSTEMUTIL_XML_Node_getNamespaceURI(l_node_actionName);
    if(NULL == l_service_type)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild failed "));
        l_rc = -1;
        return l_rc;
    }

    /* Allocate the soapactionHeader field */
    *soapactionHeader = prvHTTP_SOAP_MEMMAN_Malloc((size_t)(HTTP_SOAP_HDR_LEN * sizeof(char)));
    if(NULL == *soapactionHeader)
    {
        DBG_PRINT_E(("MEMMAN allocation failed !!!"));
        l_rc = -1;
        return l_rc;
    }

    (void)memset(*soapactionHeader,0,(size_t)(HTTP_SOAP_HDR_LEN * sizeof(char)));

    (void)snprintf(*soapactionHeader,
                  (size_t)(HTTP_SOAP_HDR_LEN * sizeof(char)),
                  "SOAPACTION: \"%s#%s\"",
                  l_service_type,
                  l_localName);

    DBG_PRINT_I(("soapactionHeader:  %s",*soapactionHeader));

    DBG_RETURN(("HTTP_SOAP_CreateSoapactionHeader"), l_rc);
}

int HTTP_SOAP_CreateXmlDoc(const uint8_t * response_buffer,
                           SYSTEMUTIL_XML_Document_t * response_xml_doc,
                           SYSTEMUTIL_CTX_Context  client_ctx)
{
    SYSTEM_STATUS l_ret;
    int l_rc = 0;
    
    DBG_ENTER(("HTTP_SOAP_CreateXmlDoc"));
    
    (void)response_buffer;
    
    l_ret = SYSTEMUTIL_XML_ParseBuffer(response_buffer,
                                       response_xml_doc,
                                       client_ctx);
    if(SYSTEMUTIL_STATUS_OK != l_ret)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_ParseBuffer failed (status : %x)", l_ret));
		*response_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
        l_rc = -1;
    }
    
    DBG_RETURN(("HTTP_SOAP_CreateXmlDoc"), l_rc);
}

int HTTP_SOAP_RemoveEnvelope(SYSTEMUTIL_XML_Document_t response_xml_doc,
                             SYSTEMUTIL_CTX_Context  client_ctx)
{
    SYSTEM_STATUS l_ret;
    int l_rc = 0;
    SYSTEMUTIL_XML_Node_t l_node_content = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t l_node_parent = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_nodeTmp = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_nodeEnvelope = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    DBG_ENTER(("HTTP_SOAP_RemoveEnvelope"));

    (void)client_ctx;

    /* HTTP_SOAP_DETAIL has no NameSpace so we can use SYSTEMUTIL_XML_Document_getElementById */
    l_node_parent = SYSTEMUTIL_XML_Document_getElementById(response_xml_doc, (DOMString)HTTP_SOAP_DETAIL);
    if(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE == l_node_parent)
    {
        DBG_PRINT_I(("The action was performed"));

        l_node_parent = HTTP_SOAP_Find_Element(response_xml_doc, (DOMString)HTTP_SOAP_BODY);
        if(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE == l_node_parent)
        {
            DBG_PRINT_E(("HTTP_SOAP_Find_Element failed"));
            l_rc = -1;
            return l_rc;
        }
    }
    else
    {
        DBG_PRINT_I(("The action was not performed"));
    }

    /* Get first child of this element */
    l_node_content = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)((void *)l_node_parent));
    if(NULL == l_node_content)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild failed"));
        l_rc = -1;
        return l_rc;
    }

    /* Remove content node from the xml doc */
    l_ret = SYSTEMUTIL_XML_Node_removeChild((SYSTEMUTIL_XML_Node_t)((void *)l_node_parent),
                                            l_node_content,
                                            &l_nodeTmp);
    if(SYSTEMUTIL_STATUS_OK != l_ret)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_removeChild failed (status : 0x%x)",l_ret));
        l_rc = -1;
        return l_rc;
    }

    /* Get the first child of the document */
    l_nodeEnvelope = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)((void *)response_xml_doc));
    if(NULL == l_nodeEnvelope)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild failed"));
        l_rc = -1;
        return l_rc;
    }

    /* Append the content node as the first child of the document */
    l_ret = SYSTEMUTIL_XML_Node_insertBefore((SYSTEMUTIL_XML_Node_t)((void *)response_xml_doc),
                                              l_nodeTmp,
                                              l_nodeEnvelope);
    if(SYSTEMUTIL_STATUS_OK != l_ret)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_insertBefore failed (status : 0x%x)",l_ret));
        l_rc = -1;
        return l_rc;
    }

    /* Remove the envelope node from xml doc */
    l_ret = SYSTEMUTIL_XML_Node_removeChild((SYSTEMUTIL_XML_Node_t)((void *)response_xml_doc),
                                             l_nodeEnvelope,
                                             &l_nodeTmp);
    if(SYSTEMUTIL_STATUS_OK != l_ret)
    {
        DBG_PRINT_E(("SYSTEMUTIL_XML_Node_removeChild failed (status : 0x%x)",l_ret));
        l_rc = -1;
        return l_rc;
    }
    
    /* Remove the envelope */
    (void)SYSTEMUTIL_XML_Element_free((SYSTEMUTIL_XML_Element_t) ((void *)l_nodeTmp));
    
    DBG_RETURN(("HTTP_SOAP_RemoveEnvelope"), l_rc);
}

HTTP_SOAP_RequestInfo_t *HTTP_SOAP_CreateHandle(const char * action_url,
                                                const char * soapActionHeader,
                                                SYSTEMUTIL_XML_Document_t envelope,
                                                SYSTEMUTIL_CTX_Context  client_ctx,
                                                HTTP_API_SOAP_NotificationCB_t soap_response_cb,
                                                void * userdata)
{
    HTTP_SOAP_RequestInfo_t *l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;

    DBG_ENTER(("HTTP_SOAP_CreateHandle"));

    /** Allocate and Fill the request info structure **/
    l_reqInfo = prvHTTP_SOAP_MEMMAN_Malloc(sizeof(HTTP_SOAP_RequestInfo_t));
    if(HTTP_SOAP_HANDLE_NULL_VALUE == l_reqInfo)
    {
        DBG_PRINT_E(("prvHTTP_SOAP_MEMMAN_Malloc failed"));
        return l_reqInfo;
    }

    memset(l_reqInfo,0,sizeof(HTTP_SOAP_RequestInfo_t));

    l_reqInfo->reqInfo_mutex = prvHTTP_SOAP_MEMMAN_Malloc(sizeof(SYSTEMUTIL_THR_Mutex_t));
    if(NULL == l_reqInfo->reqInfo_mutex)
    {
        DBG_PRINT_E(("prvHTTP_SOAP_MEMMAN_Malloc failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        return l_reqInfo;
    }

    (void)SYSTEMUTIL_THR_MutexInit(l_reqInfo->reqInfo_mutex,
                                   NULL,
                                   gHTTP_SOAP_context);

    l_reqInfo->magic = MAGIC_VALID;
    l_reqInfo->headers = NULL;
    l_reqInfo->outBufferSize = HTTP_SOAP_BUF_LEN;
    l_reqInfo->url = HTTP_SOAP_strdup(action_url);
    l_reqInfo->stopping_download= false;
    l_reqInfo->soap_response_cb = soap_response_cb;
    l_reqInfo->userdata = userdata;
    l_reqInfo->client_ctx = client_ctx;
    l_reqInfo->byteReceived = 0U;

    l_reqInfo->inBuffer = HTTP_SOAP_CreateBody(envelope);
    if(NULL == l_reqInfo->inBuffer)
    {
        DBG_PRINT_E(("HTTP_SOAP_CreateBody failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        return l_reqInfo;
    }

    l_reqInfo->outBuffer = prvHTTP_SOAP_MEMMAN_Malloc(l_reqInfo->outBufferSize);
    if(NULL == l_reqInfo->outBuffer)
    {
        DBG_PRINT_E(("prvHTTP_SOAP_MEMMAN_Malloc failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        return l_reqInfo;
    }

    (void)memset(l_reqInfo->outBuffer, 0, (size_t)l_reqInfo->outBufferSize);

    /** Create an HTTP session **/
    l_reqInfo->handle = HTTP_API_SessionCreate();
    if(NULL == l_reqInfo->handle)
    {
        DBG_PRINT_E(("HTTP_API_SessionCreate failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        return l_reqInfo;
    }
    
    /** Add the CONTENT-TYPE header **/
    l_reqInfo->headers = HTTP_API_SlistAppend(l_reqInfo->headers,
                                              HTTP_SOAP_CONTENT_TYPE);
    if( NULL == l_reqInfo->headers)
    {
        DBG_PRINT_E(("HTTP_API_SlistAppend failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        return l_reqInfo;
    }

    /** Add the SOAPACTION header **/
    l_reqInfo->headers = HTTP_API_SlistAppend(l_reqInfo->headers,
                                              soapActionHeader);
    if( NULL == l_reqInfo->headers)
    {
        DBG_PRINT_E(("HTTP_API_SlistAppend failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        return l_reqInfo;
    }

    DBG_RETURN(("HTTP_SOAP_SendAction"), l_reqInfo);
}

void HTTP_SOAP_CleanHandle(HTTP_SOAP_RequestInfo_t *reqInfo)
{
    DBG_ENTER(("HTTP_SOAP_CleanHandle"));

    /* Destroy allocated memory and session*/
    if(NULL != reqInfo)
    {
        if(NULL != reqInfo->headers)
        {
            (void)HTTP_API_SlistFreeAll(reqInfo->headers);
        }
        if(NULL != reqInfo->handle)
        {
            (void)HTTP_API_SessionDestroy(reqInfo->handle);
        }
        if(NULL != reqInfo->url)
        {
            (void)prvHTTP_SOAP_MEMMAN_Free(reqInfo->url);
        }
        if(NULL != reqInfo->outBuffer)
        {
            (void)prvHTTP_SOAP_MEMMAN_Free(reqInfo->outBuffer);
        }
        if(NULL != reqInfo->inBuffer)
        {
            (void)prvHTTP_SOAP_MEMMAN_Free(reqInfo->inBuffer);
        }

        (void)SYSTEMUTIL_THR_MutexDestroy(reqInfo->reqInfo_mutex);
        if(NULL != reqInfo->reqInfo_mutex)
        {
            (void)prvHTTP_SOAP_MEMMAN_Free(reqInfo->reqInfo_mutex);
        }

        memset(reqInfo, 0, sizeof(*reqInfo));
        reqInfo->magic = MAGIC_INVALID;

        (void)prvHTTP_SOAP_MEMMAN_Free(reqInfo);
    }

    DBG_VOID_RETURN(("HTTP_SOAP_CleanHandle"));
}
