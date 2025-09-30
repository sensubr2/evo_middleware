/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : MHCore HTTP Wrapper Component
* File Name        : http_wrapper_ofs.h
* Author           : Aravind HT
* Originated       :
*
* Description      : Header file for the MHCore HTTP wrapper of OFS
*
******************************************************************************/
#ifndef __HTTP_WRAPPER_OFS_H__
#define __HTTP_WRAPPER_OFS_H__

/* ULive01150493 */
/* ULive01493140 */
/* URL length can be configured from project defines.mk and the
   default length will be 1KB if not defined in the defines.mk */
#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#define HTTP_WRAPPER_MAX_OFS_URL_LEN    (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)    /* Maximum URL length including NULL */
#else
#define HTTP_WRAPPER_MAX_OFS_URL_LEN    (1024)    /* Default Maximum URL length including NULL */
#endif

#define HTTP_WRAPPER_MAX_OFS_CLIENTS    (6)    /* This includes global surrogate client */
#define HTTP_WRAPPER_MAX_OFS_REQUESTS    (32)

#define HTTP_WRAPPER_INVALID_OFS_OBJ_TAG    (0)

#define HTTP_WRAPPER_INVALID_OFS_CLIENT    (255)
#define HTTP_WRAPPER_INVALID_OFS_CB    (255)

#define HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE    (1024*16)    /* Default chunk-size for chunk-encoded HTTP */

#define HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT    (0xFFFFFF00UL)
#define HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT    (0xFFFFFF11UL)


/*
 *  Enumeration defining the client Types that Register with OFS via HTTP_Wrapper Component.
 */
typedef enum http_wrapper_client_type
{
    HTTP_WRAPPER_CLIENT_TYPE_INVALID = 0,      /*  Invalid Client       */
    HTTP_WRAPPER_CLIENT_TYPE_SURROGATE,        /*  Surrogate Client, internal to HTTP-Wrapper        */
    HTTP_WRAPPER_CLIENT_TYPE_NON_SURROGATE     /*  Non Surrogate Client, Actual clients that are registered through HTTP_API_ASYNC_CreateQueue() e.g. CMDC-C  */
}HTTP_WRAPPER_CLIENT_TYPE;


/* CQ01145315 */
typedef enum http_wrapper_req_state
{
    HTTP_WRAPPER_REQ_STATE_INVALID,
    HTTP_WRAPPER_REQ_STATE_INITED,          /* 1 - start in this state */
    HTTP_WRAPPER_REQ_STATE_PERFORMED,       /* 2 - request has been sent to OFS/HTTP-C */
    HTTP_WRAPPER_REQ_STATE_ERR_RESP_RECVD,  /* 4 - */
    HTTP_WRAPPER_REQ_STATE_CANCELLED        /* 5 - client cancelled the request */
}HTTP_WRAPPER_REQ_STATE;


/* request object struct */
typedef struct http_wrapper_ofs_request
{
    MEMORY_TAG dataMemTag;    /* Given back to client as request session handle */
                              /* This tag points to memory allocated for HTTP_WRAPPER_OFS_REQUEST_DATA */
    OBJ_TAG ofsObjTag;        /* OFS OBJECT TAG associated with this request */

}HTTP_WRAPPER_OFS_REQUEST;


typedef struct http_wrapper_ofs_client
{
    HTTP_API_ASYNC_Handle_t *queueHandle;                       /* Pointer to CB datastruct in CB Pool */
    HTTP_WRAPPER_OFS_REQUEST request[HTTP_WRAPPER_MAX_OFS_REQUESTS];    /* Array for requests */

}HTTP_WRAPPER_OFS_CLIENT;


typedef struct http_wrapper_ofs_cb_data
{
    OFSFNCLBK cb;             /* Points to a callback and is initied during moduleinit */
    HTTP_WRAPPER_OFS_CLIENT *clnt;    /* Pointer to client for which this callback is associated */

}HTTP_WRAPPER_OFS_CB_DATA;


typedef struct http_wrapper_ofs_request_data
{
    HTTP_WRAPPER_OFS_CLIENT *clnt;      /* Client struct to which this request belongs */
    HTTP_API_ASYNC_NotificationCB_t httpAsyncCb;   /* Async callback associated with this request */
    HTTP_API_WriteCallback_t httpWriteCb;          /* Write callback associate with this request */
    void *userData;                     /* Data that client wants to associate with this request */
    /* ULive01493140 */
    UBYTE *url;                         /* Request object data URI which will be allocated when actual url is passed. */
    UBYTE *respBuf;                     /* Buffer allocated by client when it gets a callback to read, */
                                        /* a chunk/entire object. Buffer is allocated using HTTP_API_Setopt, */
                                        /* While data is read into buffer using HTTP_API_Async_Perform */
    ULONG bufSize;                      /* Size of the buffer allocated by the client */
    HTTP_WRAPPER_REQ_STATE state;       /* CQ01145315 . maintains the session state */
    UBYTE *errorRespRcvdBuf;            /* points to the error response incase server returned error */
    ULONG errorRespBufLen;              /* Length of the error response */
    HTTP_API_Slist_t *httpHeaders;      /* list of HTTP headers that client wish to override */
}HTTP_WRAPPER_OFS_REQUEST_DATA;


/* Global HTTP Wrapper OFS sessions info */
typedef struct http_wrapper_ofs_sessions_info
{
    SYSTEMUTIL_THR_Mutex_t mutex;    /* Single Mutex to make this thread safe */
    BOOLEAN isModuleInitialized;
    HTTP_API_ASYNC_Handle_t *commonClient;
    HTTP_WRAPPER_OFS_CLIENT client[HTTP_WRAPPER_MAX_OFS_CLIENTS];
}HTTP_WRAPPER_OFS_SESSIONS_INFO;

typedef struct http_wrapper_ofs_req_hdl_map
{
    USHORT handleToClnts;
    MEMORY_TAG  dataMemTag;
}HTTP_WRAPPER_OFS_REQ_HDL_MAP;


/**
 * Below are the individual callback functions which are nothing
 * but wrappers for HTTP_WRAPPER_CommonOfsCB(), one common implementation.
 * Each one of these callbacks can be associated to a client.
 */
void HTTP_WRAPPER_OfsCB1(ULONG event, void *payload, UBYTE payloadSize);
void HTTP_WRAPPER_OfsCB2(ULONG event, void *payload, UBYTE payloadSize);
void HTTP_WRAPPER_OfsCB3(ULONG event, void *payload, UBYTE payloadSize);
void HTTP_WRAPPER_OfsCB4(ULONG event, void *payload, UBYTE payloadSize);
void HTTP_WRAPPER_OfsCB5(ULONG event, void *payload, UBYTE payloadSize);
void HTTP_WRAPPER_OfsCB6(ULONG event, void *payload, UBYTE payloadSize);

#endif /* __HTTP_WRAPPER_OFS_H__ */

