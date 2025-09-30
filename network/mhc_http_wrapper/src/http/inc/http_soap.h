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

#include <http_api_soap.h>
#include <http_api_int.h>
#include <http_dbg.h>
#include <http_common.h>
#include <memman_api.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>
#include <systemutil_xml.h>
//#include <systemutil_mempool.h>


#define HTTP_SOAP_CONTENT_TYPE  "CONTENT-TYPE: text/xml; charset=\"utf-8\""

#define HTTP_SOAP_HANDLE_NULL_VALUE ((HTTP_SOAP_Handle_t *) (NULL))

#define MAGIC_VALID  0xAAAAAAAA
#define MAGIC_INVALID  0xBBBBBBBB


/* global variable declaration */
/****************************************************************************/

/* SYSTEMUTIL ctx to allocate/free/ print messages */
extern SYSTEMUTIL_CTX_Context gHTTP_SOAP_context;

/* Memory pool for this component */
extern MEMMAN_API_MemoryPoolHandle * gHTTP_Soap_MemPool;


/* Structure containing request handle and related information */
typedef struct HTTP_SOAP_requestInfo
{
  uint32_t                        magic;              /* Check if the structure has been freed or not */
  HTTP_API_Handle_t *             handle;             /* Session handle */
  HTTP_API_Slist_t  *             headers;            /* HTTP headers for SOAP action */
  HTTP_API_SOAP_NotificationCB_t  soap_response_cb;   /* The client callback */
  size_t  				                outBufferSize;      /* size of the output buffer*/
  size_t  			                  byteReceived;	      /* number of bytes received by the sender*/
  SYSTEMUTIL_THR_Mutex_t *        reqInfo_mutex;      /* Mutex to protect the structure */
  SYSTEMUTIL_CTX_Context          client_ctx;         /* The context of the client */
  char *                          url;                /* url of the destination*/
  uint8_t *                       outBuffer;          /* output buffer given by the client*/
  uint8_t *                       inBuffer;           /* input buffer given by the client*/
  void *                          userdata;           /* user data to pass to the callback */
  bool                            stopping_download;  /* bool to stop the download if there is a problem*/
} HTTP_SOAP_RequestInfo_t ;

/****************************************************************************/

/* memory functions declaration*/
/****************************************************************************/
#define prvHTTP_SOAP_MEMMAN_Malloc(size) \
    MEMMAN_API_AllocStaticP(gHTTP_Soap_MemPool, (uint32_t)size)

#define prvHTTP_SOAP_MEMMAN_Free(ptr) \
    (void)MEMMAN_API_FreeStaticP(gHTTP_Soap_MemPool, ptr)

#define prvHTTP_SOAP_MEMMAN_Realloc(ptr, size) \
    MEMMAN_API_ReallocStaticP(gHTTP_Soap_MemPool, ptr, (uint32_t)size)

/****************************************************************************/

/* functions declaration*/
/****************************************************************************/


/****************************************************************************
*	Function :	HTTP_SOAP_setOptions
*
*	Parameters : [in]    reqInfo
*	Description :	configuration of the settings for the http soap session
*	Return :	SYSTEM_STATUS
****************************************************************************/

SYSTEM_STATUS HTTP_SOAP_setOptions(HTTP_SOAP_RequestInfo_t *reqInfo);

/****************************************************************************
*	Function :	HTTP_SOAP_CreateContext
*
*	Parameters :    void
*	Description :	creation of a ctx for http soap
*	Return :	SYSTEM_STATUS
****************************************************************************/

SYSTEM_STATUS HTTP_SOAP_CreateContext(void);

/****************************************************************************
*	Function :	HTTP_SOAP_DestroyContext
*
*	Parameters :    void
*	Description :	destroys the context for http soap
*	Return :	SYSTEM_STATUS
****************************************************************************/

SYSTEM_STATUS HTTP_SOAP_DestroyContext(void);



/****************************************************************************
*	Function :	HTTP_SOAP_CreateEnvelope
*
*	Parameters :    envelope_xml_doc
*	Description :	create an envelope xml document
*	Return :	int
****************************************************************************/

int HTTP_SOAP_CreateEnvelope(SYSTEMUTIL_XML_Document_t * envelope_xml_doc);


/****************************************************************************
*  Function :  HTTP_SOAP_AppendToEnvelope
*
*  Parameters :    envelope_xml_doc, action_xml_doc
*  Description :  Append a clone of the first child of the document action_xml_doc
*  to the deeper child of the document envelope_xml_doc.
*  Return : int
****************************************************************************/

int HTTP_SOAP_AppendToEnvelope(SYSTEMUTIL_XML_Document_t envelope_xml_doc,
                               SYSTEMUTIL_XML_Document_t action_xml_doc);


/****************************************************************************
*  Function :  HTTP_SOAP_CreateSoapactionHeader
*
*  Parameters :    action_xml_doc, actionName,soapactionHeader
*  Description :  Create the SOAPACTION header to be used for the request
*  Return : int
****************************************************************************/

int HTTP_SOAP_CreateSoapactionHeader(SYSTEMUTIL_XML_Document_t action_xml_doc,
                                     char ** soapactionHeader);


/****************************************************************************
*  Function :  HTTP_SOAP_Async_CB
*
*  Parameters :   sessionHandle, event, status, userData
*  Description :  Process the received data and give them to client by calling its callback.
*  Return : void
****************************************************************************/
void HTTP_SOAP_Async_CB(HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_Event_t event,
                        SYSTEM_STATUS status,
                        void *userData);


/****************************************************************************
*  Function :  HTTP_SOAP_CreateXmlDoc
*
*  Parameters :    response_buffer,response_xml_doc, client_ctx
*  Description :  Create an Xml doc from a buffer in a context
*  Return : int
****************************************************************************/

int HTTP_SOAP_CreateXmlDoc(const uint8_t * response_buffer,
                           SYSTEMUTIL_XML_Document_t * response_xml_doc,
                           SYSTEMUTIL_CTX_Context  client_ctx);


/****************************************************************************
*  Function :  HTTP_SOAP_RemoveEnvelope
*
*  Parameters :    response_xml_doc,client_ctx, actionName
*  Description :  Create an Xml doc from a buffer in a context
*  Return : int
****************************************************************************/

int HTTP_SOAP_RemoveEnvelope(SYSTEMUTIL_XML_Document_t response_xml_doc,
                             SYSTEMUTIL_CTX_Context  client_ctx);


/****************************************************************************
*	Function :	HTTP_SOAP_DestroyVariables
*
*	Parameters :    void
*	Description :	creation of a ctx for http soap
*	Return :	SYSTEM_STATUS
****************************************************************************/
SYSTEM_STATUS HTTP_SOAP_DestroyVariables(void);


/****************************************************************************
*	Function :	HTTP_SOAP_CreateHandle
*
*	Parameters :  action_url, client_ctx, envelope, soap_response_cb, userdata
*	Description :	Create HTTP_SOAP_Handle_t structure and fill it
*	Return :	HTTP_SOAP_Handle_t *reqInfo
****************************************************************************/
HTTP_SOAP_RequestInfo_t *HTTP_SOAP_CreateHandle(const char * action_url,
                                                const char * soapActionHeader,
                                                SYSTEMUTIL_XML_Document_t envelope,
                                                SYSTEMUTIL_CTX_Context  client_ctx,
                                                HTTP_API_SOAP_NotificationCB_t soap_response_cb,
                                                void * userdata);


/****************************************************************************
*	Function :	HTTP_SOAP_CleanHandle
*
*	Parameters :  HTTP_SOAP_Handle_t *reqInfo
*	Description :	Clean up HTTP_SOAP_Handle_t structure
*	Return :	void
****************************************************************************/
void HTTP_SOAP_CleanHandle(HTTP_SOAP_RequestInfo_t *reqInfo);
