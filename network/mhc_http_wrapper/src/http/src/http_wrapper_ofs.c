/*******************************************************************************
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
********************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : MHCore HTTP Wrapper Component
* File Name        : http_wrapper_ofs.c
* Author           : Aravind HT
* Originated       :
*
* Description      : Interface/Wrapper for the MH Core HTTP(OFS) module to be
*                    primarily used by CMC components.
*
*
*******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "diag_log.h"

/* Intramodule includes */
#include "http_api.h"
#include "http_api_async.h"
#include "http_wrapper_ofs.h"


/**
 * #define macros and enum declarations
*/
#define ishex(in) ((in >= 'a' && in <= 'f') || \
                   (in >= 'A' && in <= 'F') || \
                   (in >= '0' && in <= '9'))

#ifdef ENABLE_HTTP_WRAPPER_DEBUGS

#define HTTP_WRAPPER_DIAG_SEG_NAME    "HTTP_Wrapper"
DIAG_LOG_uiSegmentId_t HttpWrapperDiagSegId = 0U;

#define HTTP_WRAP_FN_ENTRY(msg)  DIAG_DECLARE_FUNCTION(msg); \
                                 DIAG_LOG_FN_ENTRY(HttpWrapperDiagSegId)

#define HTTP_WRAP_FN_EXIT(msg)   DIAG_LOG_FN_EXIT(HttpWrapperDiagSegId, msg)
#define HTTP_WRAP_LOG_ERROR(msg) DIAG_LOG_ERROR(HttpWrapperDiagSegId, msg)
#define HTTP_WRAP_LOG_INFO(msg)  DIAG_LOG_INFO(HttpWrapperDiagSegId, msg)
#define HTTP_WRAP_LOG_PRINT(msg) DIAG_LOG_WARN(HttpWrapperDiagSegId, msg)

#else

#define HTTP_WRAP_FN_ENTRY(msg)
#define HTTP_WRAP_FN_EXIT(msg)
#define HTTP_WRAP_LOG_ERROR(msg)
#define HTTP_WRAP_LOG_INFO(msg)
#define HTTP_WRAP_LOG_PRINT(msg)

#endif

#define HTTP_WRAP_UNUSED_ARG(x) (x = x)
#define HTTP_WRAPPER_REQ_HDL_INVALID    (0)


/**
 * Static variables declaration
 */
static HTTP_WRAPPER_OFS_SESSIONS_INFO gHttpWrapperOfsSessionsInfo =
                                { SYSTEMUTIL_THR_MUTEX_INITIALIZER,
                                  FALSE,
                                  NULL,
                                  { {0}, {0}, {0}, {0}, {0}, {0} }
                                };

/* Pool of call backs and their respective clients */
static HTTP_WRAPPER_OFS_CB_DATA gHttpWrapperOfsCbPool[HTTP_WRAPPER_MAX_OFS_CLIENTS];

/* Request Handle Map */
static HTTP_WRAPPER_OFS_REQ_HDL_MAP gHttpWrapperReqHdlMapArray[(HTTP_WRAPPER_MAX_OFS_CLIENTS * HTTP_WRAPPER_MAX_OFS_REQUESTS)];
static uint16_t gCurrentReqHdlIndx = 0U;


/**
 * Static function prototypes
 */
static void initHttpWrapperDiags(void);

static SYSTEM_STATUS GetFreeClient(HTTP_WRAPPER_OFS_CLIENT **clnt,
                                   uint8_t *indx);

static SYSTEM_STATUS GetFreeCB(HTTP_WRAPPER_OFS_CB_DATA **cbData,
                               uint8_t *indx);

static SYSTEM_STATUS GetClientByClntHandle(HTTP_API_ASYNC_Handle_t *clntHdl,
                                           HTTP_WRAPPER_OFS_CLIENT **clnt);

static SYSTEM_STATUS GetRequestNodeByClntAndRequest(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                                    MEMORY_TAG dataMemTag,
                                                    HTTP_WRAPPER_OFS_REQUEST **req);

static SYSTEM_STATUS GetRequestNodeByClntAndObjTag(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                                   OBJ_TAG objTag,
                                                   HTTP_WRAPPER_OFS_REQUEST **req);

static SYSTEM_STATUS MoveRequestNode(HTTP_WRAPPER_OFS_CLIENT *fromClnt,
                                     HTTP_WRAPPER_OFS_CLIENT *toClnt,
                                     MEMORY_TAG dataMemTag);

static SYSTEM_STATUS AllocateRequestNode(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                         MEMORY_TAG *dataMemTag,
                                         HTTP_WRAPPER_OFS_REQUEST **req);

static SYSTEM_STATUS ReleaseRequestNode(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                        HTTP_WRAPPER_OFS_REQUEST *req);

static SYSTEM_STATUS GetOfsObjectLen(OBJ_TAG objTag,
                                     uint32_t *len);

static void SessionDestroy(MEMORY_TAG dataMemTag);

static void ProcessObjectAcquisitionError(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                          void *payload,
                                          UBYTE payloadSize);

static void ProcessObjectResponseRecieved(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                          void *payload,
                                          UBYTE payloadSize);

static void ProcessChunkAcquired(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                 void *payload,
                                 UBYTE payloadSize);

/* CQ01145315 */
static void ProcessErrorResponseRecieved(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                         void *payload,
                                         UBYTE payloadSize);

static HTTP_API_ASYNC_Handle_t *CreateClientQueue(HTTP_WRAPPER_CLIENT_TYPE clientType,
	                                              uint32_t priority,
                                                  uint32_t *maxDlNb);

static SYSTEM_STATUS ReadData(HTTP_API_Handle_t *httpHandle, MEMORY_TAG dataMemTag);

static void HTTP_WRAPPER_CommonOfsCB(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                     ULONG event,
                                     void *payload,
                                     UBYTE payloadSize);

static SYSTEM_STATUS ConvertOfsStatusToHttpStatus(STATUS ofsStatus);

static SYSTEM_STATUS AllocateRequestNodeData(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                             HTTP_WRAPPER_OFS_REQUEST *requestNode);

static SYSTEM_STATUS ReleaseRequestNodeData(HTTP_WRAPPER_OFS_REQUEST *requestNode);

static HTTP_API_Slist_t *SlistGetLastNode(HTTP_API_Slist_t *list);

static STATUS SetOfsSessionProperties(OBJ_TAG ofsObjTag,
                                      HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData);

/* HTTP Wrapper Request Handle Management */
static SYSTEM_STATUS CreateHttpReqHdl(MEMORY_TAG tag,
                                      HTTP_API_Handle_t **hdl);

static SYSTEM_STATUS GetDataTagByReqHdl(HTTP_API_Handle_t *hdl,
                                        MEMORY_TAG *tag);

static SYSTEM_STATUS GetReqHdlByDataTag(MEMORY_TAG tag,
                                        HTTP_API_Handle_t **hdl);

static SYSTEM_STATUS DeleteHttpReqHdl(HTTP_API_Handle_t *hdl);


/*******************************************************************************
 *
 *  Function Name : CreateHttpReqHdl
 *  Description   : Create a unique HTTP Session Hdl. Map the given TAG to this handle.
 *
 *  Parameters    :  IN: MEMORY_TAG - tag to be stored
 *                   OUT: HTTP_API_Handle_t * - Handle to be returned
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_NOT_OK - incase of failure
 *                  SYSTEM_STATUS_OK - success
 *
 ******************************************************************************/
static SYSTEM_STATUS CreateHttpReqHdl(MEMORY_TAG tag,
                                      HTTP_API_Handle_t **hdl)
{
    uint32_t indxLoop = 0U;
    SYSTEM_STATUS retStatus = SYSTEM_STATUS_NOT_OK;

    /* Find a free slot */
    for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
    {
        /** Note:
         * 1.There is a possibility of a bug here when gCurrentReqHdlIndx wraps
         * around and if an earlier handle given in the previous cycle is still
         * present and we stumble on it.
         * 2.For efficiency, we could have also made sure of the uniquness of
         * gCurrentReqHdlIndx in this loop itself by also comparing with the valid
         * handles already present, but if we failed to get a free slot, we would
         * have unnecessarily incremented gCurrentReqHdlIndx. It would also
         * result in slightly complicated code.
         */
        if(HTTP_WRAPPER_REQ_HDL_INVALID == gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts)
        {
            if(HTTP_WRAPPER_REQ_HDL_INVALID == ++gCurrentReqHdlIndx)
            {
                ++gCurrentReqHdlIndx;
            }

            gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts = gCurrentReqHdlIndx;
            gHttpWrapperReqHdlMapArray[indxLoop].dataMemTag = tag;

            *hdl = (HTTP_API_Handle_t *)((char *)0 + gCurrentReqHdlIndx);

            retStatus = SYSTEM_STATUS_OK;
            break;
        }
    }

    return retStatus;
}


/*******************************************************************************
 *
 *  Function Name : GetDataTagByReqHdl
 *  Description   : Given request HDL get data memory tag.
 *
 *  Parameters    : IN: req HDL
 *                  OUT: tag
 *
 *   Returns      : SYSTEM_STATUS_NOT_OK - incase of failure
 *                  SYSTEM_STATUS_OK - success
 *
 ******************************************************************************/
static SYSTEM_STATUS GetDataTagByReqHdl(HTTP_API_Handle_t *hdl,
                                        MEMORY_TAG *tag)
{
    uint32_t indxLoop = 0U;
    SYSTEM_STATUS retStatus = SYSTEM_STATUS_NOT_OK;
    uint16_t ipHdlToClnt = ((char *)hdl - (char *)0);   /* Converting from ptr to int */

    /* Find the matching entry*/
    for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
    {
        if((gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts == ipHdlToClnt) &&
           (NULL != gHttpWrapperReqHdlMapArray[indxLoop].dataMemTag))
        {
            *tag = gHttpWrapperReqHdlMapArray[indxLoop].dataMemTag;
            retStatus = SYSTEM_STATUS_OK;
            break;
        }
    }

    return retStatus;
}


/*******************************************************************************
 *
 *  Function Name : GetReqHdlByDataTag
 *  Description   : Given CMI tag get request HDL.
 *
 *  Parameters    : IN: tag
 *                  OUT: request HDL
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK - incase of failure
 *                  SYSTEM_STATUS_OK - success
 *
 ******************************************************************************/
static SYSTEM_STATUS GetReqHdlByDataTag(MEMORY_TAG tag,
                                        HTTP_API_Handle_t **hdl)
{
    uint32_t indxLoop = 0U;
    SYSTEM_STATUS retStatus = SYSTEM_STATUS_NOT_OK;

    /* Find the matching entry*/
    for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
    {

        if((gHttpWrapperReqHdlMapArray[indxLoop].dataMemTag == tag) &&
           (HTTP_WRAPPER_REQ_HDL_INVALID != gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts))
        {
            *hdl = (HTTP_API_Handle_t *)((char *)0 + (gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts));
            retStatus = SYSTEM_STATUS_OK;
            break;
        }
    }

    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : DeleteHttpReqHdl
 *  Description   : Delete request hdl.
 *
 *  Parameters    : IN: request HD
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK - incase of failure
 *                  SYSTEM_STATUS_OK - success
 *
 ******************************************************************************/
static SYSTEM_STATUS DeleteHttpReqHdl(HTTP_API_Handle_t *hdl)
{
    uint32_t indxLoop = 0U;
    SYSTEM_STATUS retStatus = SYSTEM_STATUS_NOT_OK;
    uint16_t ipHdlToClnt = ((char *)hdl - (char *)0);   /* Converting from ptr to int */

    /* Find the matching entry*/
    for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
    {
        if(gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts == ipHdlToClnt)
        {
            gHttpWrapperReqHdlMapArray[indxLoop].dataMemTag = NULL;
            gHttpWrapperReqHdlMapArray[indxLoop].handleToClnts = HTTP_WRAPPER_REQ_HDL_INVALID;
            retStatus = SYSTEM_STATUS_OK;
            break;
        }
    }

    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : initHttpWrapperDiags
 *  Description   : This function initializes the Diag component and registers
 *                  HTTP Wrapper as one component. Needs to be called when serial
 *                  debugs are required.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void initHttpWrapperDiags(void)
{
    /* Initialize Diag only if logging enabled */
#ifdef ENABLE_HTTP_WRAPPER_DEBUGS
    if(DIAG_LOG_STATUS_SUCCESS == DIAG_LOG_Init())
    {
        /** Fail to print terminal debug prints(a.k.a register with Diag component)
         * shoudln't affect component's operation. So not considering return value.
         */
        (void)DIAG_LOG_RegisterTraceSegment(HTTP_WRAPPER_DIAG_SEG_NAME,
                                            (uint32_t)strlen(HTTP_WRAPPER_DIAG_SEG_NAME),
                                             NULL,
                                            &HttpWrapperDiagSegId);
    }
#endif

    return;
}


/*******************************************************************************
 *
 *  Function Name : GetFreeClient
 *                  Note: This needs to be called holding global mutex
 *                  i.e. gHttpWrapperOfsSessionsInfo.mutex
 *
 *  Description   : Gets a free client and returns the pointer and index for it.
 *
 *  Parameters    : OUT : HTTP_WRAPPER_OFS_CLIENT **clnt
 *                  OUT : uint8_t *indx
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK - when free client datastruct is available.
 *                  SYSTEM_STATUS_NOT_OK - when there are no free clients.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetFreeClient(HTTP_WRAPPER_OFS_CLIENT **clnt,
                                   uint8_t *indx)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    /* NULL check not done, as this is local */
    *indx = HTTP_WRAPPER_INVALID_OFS_CLIENT;
    *clnt = NULL;

    /* First check whether this module has been initialized */
    if(TRUE == gHttpWrapperOfsSessionsInfo.isModuleInitialized)
    {
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_CLIENTS; indxLoop++)
        {
            /**
             * If there is no callback datastruct associated with a client,
             * then that client is free.
             */
            if(NULL == gHttpWrapperOfsSessionsInfo.client[indxLoop].queueHandle)
            {
                *clnt = &(gHttpWrapperOfsSessionsInfo.client[indxLoop]);
                *indx = indxLoop;

                lStatus = SYSTEM_STATUS_OK;
                break;
            }
        }
    }

    return lStatus;
}


/*******************************************************************************
 *
 *  Function Name : GetFreeCB
 *  Description   : Gets a free callback and returns the pointer and index for
 *                  the callback datastruct. This callback will be associated
 *                  with the client in future. Atpresent one client will be
 *                  associated with atmost one callback. This callback will be
 *                  used to identify the client at later stages.
 *
 *                  Note: This needs to be called holding global mutex
 *                  i.e. gHttpWrapperOfsSessionsInfo.mutex
 *
 *  Parameters    : OUT : HTTP_WRAPPER_OFS_CB_DATA **cbData
 *                  OUT : uint8_t *indx
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK - when free callback is available.
 *                  SYSTEM_STATUS_NOT_OK - when there are no free callbacks.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetFreeCB(HTTP_WRAPPER_OFS_CB_DATA **cbData,
                               uint8_t *indx)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    /* NULL check not done, as this is local */
    *indx = HTTP_WRAPPER_INVALID_OFS_CB;
    *cbData = NULL;

    /* First check whether this module has been initialized */
    if(TRUE == gHttpWrapperOfsSessionsInfo.isModuleInitialized)
    {
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_CLIENTS; indxLoop++)
        {
            if(NULL == gHttpWrapperOfsCbPool[indxLoop].clnt)
            {
                *cbData = &(gHttpWrapperOfsCbPool[indxLoop]);
                *indx = indxLoop;

                lStatus = SYSTEM_STATUS_OK;
                break;
            }
        }
    }

    return lStatus;
}


/*******************************************************************************
 *
 *  Function Name : GetClientByClntHandle
 *  Description   : Given a client handle(pointer to the callback datastruct),
 *                  this function gives back the pointer to the client struct
 *                  Note: This needs to be called holding global mutex
 *                  i.e. gHttpWrapperOfsSessionsInfo.mutex
 *
 *  Parameters    : IN : HTTP_API_ASYNC_Handle_t *clntHdl
 *                  OUT : HTTP_WRAPPER_OFS_CLIENT **clnt
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK - when client is identified.
 *                  SYSTEM_STATUS_NOT_OK - when invalid client handle passed.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetClientByClntHandle(HTTP_API_ASYNC_Handle_t *clntHdl,
                                           HTTP_WRAPPER_OFS_CLIENT **clnt)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    *clnt = NULL;

    for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_CLIENTS; indxLoop++)
    {
        if(clntHdl == gHttpWrapperOfsSessionsInfo.client[indxLoop].queueHandle)
        {
            *clnt = &(gHttpWrapperOfsSessionsInfo.client[indxLoop]);

            lStatus = SYSTEM_STATUS_OK;
            break;
        }
    }

    return lStatus;
}


/*******************************************************************************
 *  Function Name : GetRequestNodeByClntAndRequest
 *  Description   : Given a client and the request session handle(Memorytag to
 *                  the request) this returns back the pointer to the request
 *                  datastruct.
 *
 *                  Note: This needs to be called holding global mutex
 *                  i.e. gHttpWrapperOfsSessionsInfo.mutex
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : MEMORY_TAG dataMemTag
 *                  OUT : HTTP_WRAPPER_OFS_REQUEST **req
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK - request handle belongs to given client.
 *                  SYSTEM_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetRequestNodeByClntAndRequest(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                                    MEMORY_TAG dataMemTag,
                                                    HTTP_WRAPPER_OFS_REQUEST **req)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    *req = NULL;

    if((NULL != clnt) && (NULL != dataMemTag))
    {
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
        {
            if(dataMemTag == clnt->request[indxLoop].dataMemTag)
            {
                *req = &(clnt->request[indxLoop]);

                lStatus = SYSTEM_STATUS_OK;
                break;
            }
        }
    }

    return lStatus;
}


/*******************************************************************************
 *
 *  Function Name : GetRequestNodeByClntAndObjTag
 *  Description   : Given a client and the request OFS-Object-Tag this returns
 *                  back the pointer to the request.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : MEMORY_TAG dataMemTag
 *                  OUT : HTTP_WRAPPER_OFS_REQUEST **req
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK - request ofs-obj-tag belongs to given client.
 *                  SYSTEM_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetRequestNodeByClntAndObjTag(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                                   OBJ_TAG objTag,
                                                   HTTP_WRAPPER_OFS_REQUEST **req)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    *req = NULL;

    if((NULL != clnt) && (HTTP_WRAPPER_INVALID_OFS_OBJ_TAG != objTag))
    {
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
        {
            if(objTag == clnt->request[indxLoop].ofsObjTag)
            {
                *req = (HTTP_WRAPPER_OFS_REQUEST *)(&(clnt->request[indxLoop]));

                lStatus = SYSTEM_STATUS_OK;
                break;
            }
        }
    }

    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : MoveRequestNode
 *  Description   : Moves particular request node from one client to the other.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *fromClnt
 *                  IN : HTTP_WRAPPER_OFS_CLIENT *toClnt
 *                  IN : MEMORY_TAG dataMemTag
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK - If the request is succesfully moved.
 *                  SYSTEM_STATUS_INVALID_PARAMETER - when invalid params passed.
 *                  SYSTEM_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS MoveRequestNode(HTTP_WRAPPER_OFS_CLIENT *fromClnt,
                                     HTTP_WRAPPER_OFS_CLIENT *toClnt,
                                     MEMORY_TAG dataMemTag)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    HTTP_WRAPPER_OFS_REQUEST *lRequestFromClnt = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestDataToClnt = NULL;
    uint8_t indxLoop = 0U;

    HTTP_WRAP_FN_ENTRY("MoveRequestNode");

    do
    {
        if((NULL == fromClnt) || (NULL == toClnt) || (NULL == dataMemTag))
        {
            HTTP_WRAP_LOG_ERROR(("NULL parameters passed as inputs"));
            lStatus = SYSTEM_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Get the pointer to request node in question */
        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndRequest(fromClnt,
                                                              dataMemTag,
                                                              &lRequestFromClnt))
        {
            HTTP_WRAP_LOG_ERROR(("Unable to get request node, fromClnt = 0x%X, dataMemTag = 0x%X",
                                 fromClnt, dataMemTag));
            break;
        }

        /* find a free slot in the toClnt */
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
        {
            if((NULL == toClnt->request[indxLoop].dataMemTag) &&
               (HTTP_WRAPPER_INVALID_OFS_OBJ_TAG == toClnt->request[indxLoop].ofsObjTag))
            {
                /* Update the toClnt info first */
                toClnt->request[indxLoop].dataMemTag = lRequestFromClnt->dataMemTag;
                toClnt->request[indxLoop].ofsObjTag = lRequestFromClnt->ofsObjTag;

                if(OK == CMIMemoryLock(toClnt->request[indxLoop].dataMemTag,
                                       (void **)&lRequestDataToClnt))
                {
                    lRequestDataToClnt->clnt = toClnt;

                    /* Now reset the request in fromClnt */
                    lRequestFromClnt->dataMemTag = NULL;
                    lRequestFromClnt->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;

                    CMIMemoryUnlock(toClnt->request[indxLoop].dataMemTag);
                    lRequestDataToClnt = NULL;

                    lStatus = SYSTEM_STATUS_OK;
                }
                else
                {
                    HTTP_WRAP_LOG_ERROR(("CMI memory lock failed, memTag = 0x%X",
                                            toClnt->request[indxLoop].dataMemTag));
                }

                break; /* beak out of the for() loop */
            }
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    HTTP_WRAP_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : AllocateRequestNode
 *  Description   : Given a client this function does the following,
 *                  1)find a free request slot
 *                  2)allocates CMI memory for holding request details
 *                  3)CMI Memory tag is passed as sessionHandle to the client,
 *                    and this uniquely identifes the request.
 *
 *                  Note: This needs to be called holding global mutex
 *                  i.e. gHttpWrapperOfsSessionsInfo.mutex
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : BOOLEAN  clntKnown
 *                  OUT : HTTP_WRAPPER_OFS_REQUEST **req
 *                  OUT : MEMORY_TAG *dataMemTag
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS lStatus
 *
 ******************************************************************************/
static SYSTEM_STATUS AllocateRequestNode(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                         MEMORY_TAG *dataMemTag,
                                         HTTP_WRAPPER_OFS_REQUEST **req)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    HTTP_WRAP_FN_ENTRY("AllocateRequestNode");

    *req = NULL;

    if(NULL != clnt)
    {
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
        {
            /* Check if a free MemTag is available */
            if((NULL == clnt->request[indxLoop].dataMemTag) &&
               (HTTP_WRAPPER_INVALID_OFS_OBJ_TAG == clnt->request[indxLoop].ofsObjTag))
            {
                lStatus = AllocateRequestNodeData(clnt, &(clnt->request[indxLoop]));
                if(SYSTEM_STATUS_OK == lStatus)
                {
                    *dataMemTag = clnt->request[indxLoop].dataMemTag;
                    *req = &(clnt->request[indxLoop]);
                }
                break; /* Do not try further, break out of for */
            }
        }
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : ReleaseRequestNode
 *  Description   : Given a client and the pointer to a request node which was
 *                  allocated to client, this releases the corresponding Memory
 *                  allocated to hold the request data and does a close on OFS
 *                  request. The request node so released will now become avaialable
 *                  for future requests.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : HTTP_WRAPPER_OFS_REQUEST *req
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS lStatus
 *
 ******************************************************************************/
static SYSTEM_STATUS ReleaseRequestNode(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                        HTTP_WRAPPER_OFS_REQUEST *req)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    uint8_t indxLoop = 0U;

    HTTP_WRAP_FN_ENTRY("ReleaseRequestNode");

    if(NULL != clnt && NULL != req)
    {
        for(indxLoop = 0U; indxLoop < HTTP_WRAPPER_MAX_OFS_REQUESTS; indxLoop++)
        {
            if(req->dataMemTag == clnt->request[indxLoop].dataMemTag)
            {
                HTTP_WRAP_LOG_INFO(("Freeing the http request node for sessionHndl = 0x%X",
                                        (uint32_t)req->dataMemTag));

                (void)ReleaseRequestNodeData(req);

                lStatus = SYSTEM_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        HTTP_WRAP_LOG_ERROR(("NULL parameters passed for session destroy"));
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return (lStatus);
}


/******************************************************************************
 *
 *  Function Name : GetOfsObjectLen
 *  Description   : If its a chunk, this will return HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE
 *                  If its an entire response, then will return the appropriate size by
 *                  querying the OFS
 *
 *  Parameters    : OBJ_TAG objTag
 *                  uint32_t *len
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static SYSTEM_STATUS GetOfsObjectLen(OBJ_TAG objTag,
                                     uint32_t *len)
{
    SYSTEM_STATUS lSystemStatus = SYSTEM_STATUS_NOT_OK;
    STATUS lStatus = NOT_OK;
    OFS_OBJ_PROPERTY lObjProp;
    uint8_t lVal[20] = {0};
    uint32_t lValLen = 0U;

    HTTP_WRAP_FN_ENTRY("GetOfsObjectLen");

    *len = 0U;

    /* Lets see if there is content length in the header */
    memset(&lObjProp, 0, sizeof(OFS_OBJ_PROPERTY));
    lObjProp.type = OFS_HTTP_HEADER_ENTRY;
    lObjProp.property.one_header_entry.entry = (UBYTE *)"Content-Length";
    lObjProp.property.one_header_entry.entry_length = (ULONG)strlen("Content-Length");

    memset(lVal, 0, 20);
    lValLen = 20;
    lObjProp.property.one_header_entry.value = lVal;
    lObjProp.property.one_header_entry.value_length = (ULONG *)&lValLen;

    /* This call depending on whether Chunked Encoding is used, may return differently */
    lStatus = APIOfsGetObjectProperty(objTag, &lObjProp);

    do
    {
        /**
         * We did not find "Content-Length" in the HTTP header, this implies chunk encoding.
         * To be sure, we need to see if "Transfer-Encoding" was used as per HTTP 1.1.
         */
        if(ERR_OFS_HEADER_ENTRY_NOT_FOUND == lStatus)
        {
            HTTP_WRAP_LOG_INFO(("APIOfsGetObjectProperty - Content-Length header not found"));
        
            memset(&lObjProp, 0, sizeof(OFS_OBJ_PROPERTY));
            lObjProp.type = OFS_HTTP_HEADER_ENTRY;
            lObjProp.property.one_header_entry.entry = (UBYTE *)"Transfer-Encoding";
            lObjProp.property.one_header_entry.entry_length = (ULONG)strlen("Transfer-Encoding");

            memset(lVal, 0, 20);
            lValLen = 20;
            lObjProp.property.one_header_entry.value = lVal;
            lObjProp.property.one_header_entry.value_length = (ULONG *)&lValLen;

            lStatus = APIOfsGetObjectProperty(objTag, &lObjProp);

            /**
             * We have "Transfer-Ecoding :chunked" in the http header.
             * Lets ask for a buffer of size HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE.
             */
            if((OK == lStatus) &&
               (0 == strncmp((char *)lObjProp.property.one_header_entry.value,
                             "chunked",
                             (ULONG)(*(lObjProp.property.one_header_entry.value_length)))))
            {
                lSystemStatus = SYSTEM_STATUS_OK;
                *len = HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE;

                HTTP_WRAP_LOG_INFO(("Chunked Encoding is used, passing default chunk size = %u bytes",
                                        HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE));
            }
            else
            {
                HTTP_WRAP_LOG_INFO(("Neither content-length nor transfer-encoding:chunked header present"));
                lSystemStatus = SYSTEM_STATUS_OK;
                *len = HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE;
            }
        }
        else if(OK == lStatus) /* Content-Lenght is there, no chunk encoding */
        {
            *len = strtoul((char *)lVal, NULL, 10);

            HTTP_WRAP_LOG_INFO(("Content-Length header found, size received = %u bytes", *len));
            lSystemStatus = SYSTEM_STATUS_OK;
        }
        else /* Some other problem */
        {
            lSystemStatus = SYSTEM_STATUS_NOT_OK;
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    HTTP_WRAP_FN_EXIT(lSystemStatus);
    return (lSystemStatus);
}


/******************************************************************************
 *
 *  Function Name : SessionDestroy
 *  Description   : Destroys a given HTTP request session for a client
 *
 *  Parameters    : IN : MEMORY_TAG dataMemTag
 *                  handle is nothing but memory-tag (HTTP_WRAPPER_OFS_REQUEST_DATA)
 *                  of the request data.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SessionDestroy(MEMORY_TAG dataMemTag)
{
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;

    HTTP_WRAP_FN_ENTRY("SessionDestroy");

    do
    {
        if(OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", dataMemTag));
            break;
        }

        /* Get the client for this request */
        lClnt = lRequestData->clnt;

        CMIMemoryUnlock(dataMemTag);
        lRequestData = NULL;

        GetRequestNodeByClntAndRequest(lClnt, dataMemTag, &lRequest);

        /* Clean up the allocation */
        ReleaseRequestNode(lClnt, lRequest);

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : ConvertOfsStatusToHttpStatus
 *  Description   : Given the OFS error status, this function maps to corresponding
 *                  HTTP API status. Refer HTTP_API_E_ defines in http_api.h.
 *
 *  Parameters    : ofsStatus - status returned by OFS module
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS - HTTP API status
 *
 ******************************************************************************/
static SYSTEM_STATUS ConvertOfsStatusToHttpStatus(STATUS ofsStatus)
{
    SYSTEM_STATUS httpStatus = HTTP_API_E_INTERNAL_ERROR;

    HTTP_WRAP_FN_ENTRY("ConvertOfsStatusToHttpStatus");

    switch(ofsStatus)
    {
        case OK:
           httpStatus = HTTP_API_E_OK;
        break;

        case ERR_OFS_INSUFFICIENT_MEMORY:
           httpStatus = HTTP_API_E_OUT_OF_MEMORY;
        break;

        case ERR_OFS_SOCKET_CONNECTION_ERROR:
        case ERR_OFS_IP_NETWORK_DOWN:
           httpStatus = HTTP_API_E_COULDNT_CONNECT;
        break;

        case ERR_OFS_DNS_NAME_RESOLVE_ERROR:
           httpStatus = HTTP_API_E_COULDNT_RESOLVE_HOST;
        break;

        case ERR_OFS_OBJECT_REDIRECTED:
            httpStatus = HTTP_API_E_TOO_MANY_REDIRECTS;
        break;

        case ERR_OFS_BAD_REQUEST:
        case ERR_OFS_INVALID_REQ:
           httpStatus = HTTP_API_E_URL_MALFORMAT;
        break;

        case ERR_OFS_SERVER_ERROR:
        case ERR_OFS_CONTENT_NOT_FOUND:
        case ERR_OFS_CONTENT_GONE:
           httpStatus = HTTP_API_E_HTTP_RETURNED_ERROR;
        break;

        case ERR_OFS_UNAUTHORISED_REQUEST:
        case ERR_OFS_ACCESS_FORBIDDEN:
           httpStatus = HTTP_API_E_LOGIN_DENIED;
        break;

        case ERR_OFS_NO_HTTP_CONTENT_TYPE:
           httpStatus = HTTP_API_E_UNSUPPORTED_PROTOCOL;
        break;

        case ERR_OFS_INVALID_CLIENT_ID:
        case ERR_OFS_NO_INTERNAL_RESOURCE:
        default:
           httpStatus = HTTP_API_E_INTERNAL_ERROR;
        break;
    }

    HTTP_WRAP_LOG_INFO(("ofsStatus = %d, HTTP Status = 0x%X", ofsStatus, httpStatus));
    HTTP_WRAP_FN_EXIT(httpStatus);
    return httpStatus;
}


/******************************************************************************
 *
 *  Function Name : ProcessObjectAcquisitionError
 *  Description   : Notifies the client about object acquistion error from OFS
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : void *payload
 *                  IN : UBYTE payload_size
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessObjectAcquisitionError(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                          void *payload,
                                          UBYTE payloadSize)
{
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    PL_OFS_OBJECT_NOT_ACQUIRED *pl = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
    HTTP_API_ASYNC_NotificationCB_t lAsyncCB = NULL;
    SYSTEM_STATUS status = HTTP_API_E_INTERNAL_ERROR;
    void *lUsrData = NULL;
    HTTP_API_ASYNC_Handle_t *httpSessionHandle = HTTP_WRAPPER_REQ_HDL_INVALID;

    HTTP_WRAP_FN_ENTRY("ProcessObjectAcquisitionError");
    HTTP_WRAP_UNUSED_ARG(payloadSize);

   do
    {
        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndObjTag(clnt, pl->object_tag, &lRequest))
        {
            HTTP_WRAP_LOG_ERROR(("request node not found, clnt = 0x%X, OFS ObjTag = 0x%X",
                                  clnt, pl->object_tag));
            break;
        }

        if(OK != CMIMemoryLock(lRequest->dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", lRequest->dataMemTag));
            break;
        }

        /* Incase of cancel state, we need to notify cancel-event to client */
        if((HTTP_WRAPPER_REQ_STATE_PERFORMED != lRequestData->state) &&
           (HTTP_WRAPPER_REQ_STATE_CANCELLED != lRequestData->state))
        {
            HTTP_WRAP_LOG_INFO(("Not processing EV_OFS_OBJECT_NOT_ACQUIRED as request is in state %d", lRequestData->state));
            break;
        }

        /* Take a copy of what you need from this and then unlock */
        lAsyncCB = lRequestData->httpAsyncCb;
        lUsrData = lRequestData->userData;
        status = ConvertOfsStatusToHttpStatus(pl->status);

        if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(lRequest->dataMemTag,
                                                  &httpSessionHandle))
        {
            HTTP_WRAP_LOG_ERROR(("failed to get the httpSessionHandle for dataMemTag - 0x%x", lRequest->dataMemTag));
            break;
        }

        /** If at all cancel was called for this HTTP Session, no matter what
         * event we are getting from OFS, we notify the client as Session cancelled.
         * This is because, 
         * 1. actual CANCEL event from OFS may not be given in some cases,
         * in this case, CANCEL event will never be given to client.
         * 2. CANCEL event if given may be behind this current event anyway in 
         * which case, doing it this way removes unnecessary delay
         */
        if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
        {
             lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
             lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

             HTTP_WRAP_LOG_INFO(("cancel notification being given, invoking client AsyncCB"));
             if(NULL != lAsyncCB)
             {
                 lAsyncCB(httpSessionHandle,
                          HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                          HTTP_API_E_OK,
                          lUsrData);
             }
        }
        else
        {
            lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

            HTTP_WRAP_LOG_INFO(("Error in acquiring HTTP object, invoking client AsyncCB"));
            if(NULL != lAsyncCB)
            {
                lAsyncCB(httpSessionHandle,
                         HTTP_API_ASYNC_EVENT_ERROR,
                         status,
                         lUsrData);
            }
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    if(NULL != lRequestData)
    {
        CMIMemoryUnlock(lRequest->dataMemTag);
        lRequestData = NULL;
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : ProcessObjectResponseRecieved
 *  Description   : Object Response has been received, now we need to inform
 *                  the client to allocate the memory.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : void *payload
 *                  IN : UBYTE payload_size
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessObjectResponseRecieved(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                          void *payload,
                                          UBYTE payloadSize)
{
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    PL_OFS_OBJ_RESPONSE_RECEIVED *pl = (PL_OFS_OBJ_RESPONSE_RECEIVED *)payload;
    HTTP_API_WriteCallback_t lWrCB = NULL;
    HTTP_API_ASYNC_NotificationCB_t lAsyncCB = NULL;
    HTTP_API_Handle_t *httpSessionHandle = HTTP_WRAPPER_REQ_HDL_INVALID;
    void *lUsrData = NULL;

    HTTP_WRAP_FN_ENTRY("ProcessObjectResponseRecieved");
    HTTP_WRAP_UNUSED_ARG(payloadSize);

    do
    {
        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndObjTag(clnt, pl->object_tag, &lRequest))
        {
            HTTP_WRAP_LOG_ERROR(("request node not found, OFS objTag = 0x%X", pl->object_tag));
            break;
        }

        if(OK != CMIMemoryLock(lRequest->dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed on tag = 0x%X", lRequest->dataMemTag));
            break;
        }

        /* Incase of cancel state, we need to notify cancel-event to client */
        if((HTTP_WRAPPER_REQ_STATE_PERFORMED != lRequestData->state) &&
           (HTTP_WRAPPER_REQ_STATE_CANCELLED != lRequestData->state))
        {
            HTTP_WRAP_LOG_INFO(("Not processing EV_OFS_OBJ_RESPONSE_RECEIVED as request is in state %d", lRequestData->state));
            break;
        }

        /* Take a copy of what you need from this and then unlock */
        lWrCB = lRequestData->httpWriteCb;
        lAsyncCB = lRequestData->httpAsyncCb;
        lUsrData = lRequestData->userData;

        if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(lRequest->dataMemTag,
                                                  &httpSessionHandle))
        {
            HTTP_WRAP_LOG_ERROR(("failed to get the httpSessionHandle for dataMemTag - 0x%x", lRequest->dataMemTag));
            break;
        }

        /** If at all cancel was called for this HTTP Session, no matter what
         * event we are getting from OFS, we notify the client as Session cancelled.
         * This is because, 
         * 1. actual CANCEL event from OFS may not be given in some cases,
         * in this case, CANCEL event will never be given to client.
         * 2. CANCEL event if given may be behind this current event anyway in 
         * which case, doing it this way removes unnecessary delay
         */
        if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
        {
             lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
             lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

             HTTP_WRAP_LOG_INFO(("cancel notification being given, invoking client AsyncCB"));
             if(NULL != lAsyncCB)
             {
                 lAsyncCB(httpSessionHandle,
                          HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                          HTTP_API_E_OK,
                          lUsrData);
             }
        }
        else
        {
            /**
             * We don't give the object size here. Client needs to query OFS about object
             * size, allocate the memory and then will read the data to buffer from his context.
             * At present, we pass object length as -1, and object buffer as NULL.
             */
            if(NULL != lWrCB)
            {
                HTTP_WRAP_LOG_INFO(("calling client write callback with object length as -1"));
                lWrCB(NULL,
                      0U,
                      (size_t)-1,
                      httpSessionHandle);
            }
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    if(lRequestData != NULL)
    {
       CMIMemoryUnlock(lRequest->dataMemTag);
       lRequestData = NULL;
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : ProcessChunkAcquired
 *  Description   : Object response has been received. This call sees if the
 *                  HTTP needs more memory and in that case it will ask client
 *                  to allocate it and then read. If the final Chunk has been
 *                  acquired, then this will appropriately notify the client
 *                  that the entire reponse has been received.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : void *payload
 *                  IN : UBYTE payload_size
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessChunkAcquired(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                 void *payload,
                                 UBYTE payloadSize)
{
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    PL_OFS_CHUNK_ACQUIRED *pl = (PL_OFS_CHUNK_ACQUIRED *)payload;
    HTTP_API_ASYNC_NotificationCB_t lAsyncCB = NULL;
    HTTP_API_WriteCallback_t lWrCB = NULL;
    void *lUsrData = NULL;
    HTTP_API_Handle_t *httpSessionHandle = HTTP_WRAPPER_REQ_HDL_INVALID;

    HTTP_WRAP_FN_ENTRY("ProcessChunkAcquired");
    HTTP_WRAP_UNUSED_ARG(payloadSize);

    do
    {
        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndObjTag(clnt, pl->object_tag, &lRequest))
        {
            HTTP_WRAP_LOG_ERROR(("request node not found, OFS objTag = 0x%X", pl->object_tag));
            break;
        }

        if(OK != CMIMemoryLock(lRequest->dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed, tag = 0x%X", lRequest->dataMemTag));
            break;
        }

        /* Incase of cancel state, we need to notify cancel-event to client */
        if((HTTP_WRAPPER_REQ_STATE_PERFORMED != lRequestData->state) &&
           (HTTP_WRAPPER_REQ_STATE_CANCELLED != lRequestData->state))
        {
            HTTP_WRAP_LOG_INFO(("Not processing EV_OFS_CHUNK_ACQUIRED as request is in state %d", lRequestData->state));
            break;
        }

        /* Take a copy of what you need from this and then unlock */
        lAsyncCB = lRequestData->httpAsyncCb;
        lWrCB = lRequestData->httpWriteCb;
        lUsrData = lRequestData->userData;

        if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(lRequest->dataMemTag,
                                                  &httpSessionHandle))
        {
            HTTP_WRAP_LOG_ERROR(("failed to get the httpSessionHandle for dataMemTag - 0x%x", lRequest->dataMemTag));
            break;
        }

        /** If at all cancel was called for this HTTP Session, no matter what
         * event we are getting from OFS, we notify the client as Session cancelled.
         * This is because, 
         * 1. actual CANCEL event from OFS may not be given in some cases,
         * in this case, CANCEL event will never be given to client.
         * 2. CANCEL event if given may be behind this current event anyway in 
         * which case, doing it this way removes unnecessary delay
         */
        if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
        {
             lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
             lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

             HTTP_WRAP_LOG_INFO(("cancel notification being given, invoking client AsyncCB"));
             if(NULL != lAsyncCB)
             {
                 lAsyncCB(httpSessionHandle,
                          HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                          HTTP_API_E_OK,
                          lUsrData);
             }
        }
        else
        {
            if(OFS_CHUNK_ARRIVED == pl->flag)
            {
                HTTP_WRAP_LOG_INFO(("Chunk arrived notifcation recvd, invoking client writeCB"));

                /**
                 * Incase we get a chunk and need to read it, ask the client to allocate
                 * HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE memory. At the moment client queries the size,
                 * using HTTP_API_GetInfo() for both chunked and non-chunked cases.
                 */
                if(NULL != lWrCB)
                {
                    lWrCB(NULL,
                          HTTP_WRAPPER_DEFAULT_OFS_CHUNK_SIZE,
                          (size_t)-1,
                          httpSessionHandle);
                }
            }
            else if(OFS_FINAL_CHUNK_ARRIVED == pl->flag)
            {
                HTTP_WRAP_LOG_INFO(("Final chunk arrived notification received, invoking client AsyncCB"));
                lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

                /* Incase of final-chunk notify client that download is successful */
                if(NULL != lAsyncCB)
                {
                    lAsyncCB(httpSessionHandle,
                              HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                              HTTP_API_E_OK,
                              lUsrData);
                }
            }
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    if(lRequestData != NULL)
    {
       CMIMemoryUnlock(lRequest->dataMemTag);
       lRequestData = NULL;
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *  CQ01145315
 *  Function Name : ProcessErrorResponseRecieved
 *  Description   : This function is called when OFS object acquistion succeeds
 *                  but server has responded with some error response. As OFS
 *                  doesn't support quering error repsonse later, wrapper holds
 *                  response pointer, and whenever client requests it, it copies
 *                  the data from the stored pointer.
 *                  1)Give writeCallback to client with -1 as object size.
 *                  2)Client subsequently queries for object length, Wrapper responds
 *                    with actual error response size which is stored.
 *                  3)Client allocates the memory with queried size, and calls
 *                    read-data (through buffer size option setting through
 *                    HTTP_API_SetOpt). Wrapper at this moment should copy the
 *                    stored response.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : void *payload
 *                  IN : UBYTE payload_size
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ProcessErrorResponseRecieved(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                         void *payload,
                                         UBYTE payloadSize)
{
    PL_OFS_ERROR_RESPONSE_ACQUIRED *errorPl = (PL_OFS_ERROR_RESPONSE_ACQUIRED *)payload;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_API_ASYNC_NotificationCB_t lAsyncCB = NULL;
    HTTP_API_WriteCallback_t lWrCB = NULL;
    void *lUsrData = NULL;
    HTTP_API_Handle_t *httpSessionHandle = HTTP_WRAPPER_REQ_HDL_INVALID;

    HTTP_WRAP_FN_ENTRY("ProcessErrorResponseRecieved");
    HTTP_WRAP_UNUSED_ARG(payloadSize);

    do
    {
        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndObjTag(clnt, errorPl->object_tag, &lRequest))
        {
            HTTP_WRAP_LOG_ERROR(("request node not found for OFS tag = 0x%X", errorPl->object_tag));
            break;
        }

        if(OK != CMIMemoryLock(lRequest->dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed on tag = 0x%X", lRequest->dataMemTag));
            break;
        }

        /* Incase of cancel state, we need to notify cancel-event to client */
        if((HTTP_WRAPPER_REQ_STATE_PERFORMED != lRequestData->state) &&
           (HTTP_WRAPPER_REQ_STATE_CANCELLED != lRequestData->state))
        {
            HTTP_WRAP_LOG_INFO(("Not processing EV_OFS_ERROR_RESPONSE_ACQUIRED as request is in state %d", lRequestData->state));
            break;
        }

        /* Take a copy of what you need from this and then unlock */
        lAsyncCB = lRequestData->httpAsyncCb;
        lWrCB = lRequestData->httpWriteCb;
        lUsrData = lRequestData->userData;

        if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(lRequest->dataMemTag,
                                                  &httpSessionHandle))
        {
            HTTP_WRAP_LOG_ERROR(("failed to get the httpSessionHandle for dataMemTag - 0x%x", lRequest->dataMemTag));
            break;
        }

        /** If at all cancel was called for this HTTP Session, no matter what
         * event we are getting from OFS, we notify the client as Session cancelled.
         * This is because, 
         * 1. actual CANCEL event from OFS may not be given in some cases,
         * in this case, CANCEL event will never be given to client.
         * 2. CANCEL event if given may be behind this current event anyway in 
         * which case, doing it this way removes unnecessary delay
         */
        if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
        {
             lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
             lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

             HTTP_WRAP_LOG_INFO(("cancel notification being given, invoking client AsyncCB"));
             if(NULL != lAsyncCB)
             {
                 lAsyncCB(httpSessionHandle,
                          HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                          HTTP_API_E_OK,
                          lUsrData);
             }
        }
        else
        {
            lRequestData->errorRespBufLen= errorPl->object_size;
            lRequestData->errorRespRcvdBuf = errorPl->obj_ptr;
            lRequestData->state = HTTP_WRAPPER_REQ_STATE_ERR_RESP_RECVD;

            /**
             * We don't give the object size here. Client needs to query OFS about object
             * size, allocate the memory and then will read the data to buffer from his context.
             * At present, we pass object length as -1, and object buffer as NULL.
             */
            if(NULL != lWrCB)
            {
                HTTP_WRAP_LOG_INFO(("calling client write callback with object length as -1"));
                lWrCB(NULL,
                      0U,
                      (size_t)-1,
                      httpSessionHandle);
            }
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    if(lRequestData != NULL)
    {
        CMIMemoryUnlock(lRequest->dataMemTag);
        lRequestData = NULL;
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : ProcessRequestAckedNoReply
 *  Description   : This function processes OFS event EV_OFS_REQUEST_ACK_NO_REPLY.
 *                  This event is received when request is processed succesfully
 *                  by server, but no data to return in response.
 *
 *                  Wrapper notifies HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED event
 *                  through async notification callback.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : void *payload
 *                  IN : UBYTE payload_size
 *
 *  Changes       : None
 *  Returns       : None
 *  Note          : Wrapper doesnt notify download failed status on receiving this
 *                  event. It is client responsbility to handle scenarios where
 *                  it expects some data from server in response, and server returned
 *                  no data. In this case client shouldnt depend on failed notification
 *                  from Wrapper component.
 ******************************************************************************/
static void ProcessRequestAckedNoReply(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                       void *payload,
                                       UBYTE payloadSize)
{
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    PL_OFS_REQUEST_ACK_NO_REPLY *pl = (PL_OFS_REQUEST_ACK_NO_REPLY *)payload;
    HTTP_API_ASYNC_NotificationCB_t lAsyncCB = NULL;
    void *lUsrData = NULL;
    HTTP_API_ASYNC_Handle_t *httpSessionHandle = HTTP_WRAPPER_REQ_HDL_INVALID;

    HTTP_WRAP_FN_ENTRY("ProcessRequestAckedNoReply");
    HTTP_WRAP_UNUSED_ARG(payloadSize);

   do
    {
        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndObjTag(clnt, pl->object_tag, &lRequest))
        {
            HTTP_WRAP_LOG_ERROR(("request node not found, clnt = 0x%X, OFS ObjTag = 0x%X",
                                  clnt, pl->object_tag));
            break;
        }

        if(OK != CMIMemoryLock(lRequest->dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", lRequest->dataMemTag));
            break;
        }

        /* Incase of cancel state, we need to notify cancel-event to client */
        if((HTTP_WRAPPER_REQ_STATE_PERFORMED != lRequestData->state) &&
           (HTTP_WRAPPER_REQ_STATE_CANCELLED != lRequestData->state))
        {
            HTTP_WRAP_LOG_INFO(("Not processing EV_OFS_REQUEST_ACK_NO_REPLY as request is in state %d", lRequestData->state));
            break;
        }

        /* Take a copy of what you need from this and then unlock */
        lAsyncCB = lRequestData->httpAsyncCb;
        lUsrData = lRequestData->userData;

        if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(lRequest->dataMemTag,
                                                  &httpSessionHandle))
        {
            HTTP_WRAP_LOG_ERROR(("failed to get the httpSessionHandle for dataMemTag - 0x%x", lRequest->dataMemTag));
            break;
        }

        /** If at all cancel was called for this HTTP Session, no matter what
         * event we are getting from OFS, we notify the client as Session cancelled.
         * This is because, 
         * 1. actual CANCEL event from OFS may not be given in some cases,
         * in this case, CANCEL event will never be given to client.
         * 2. CANCEL event if given may be behind this current event anyway in 
         * which case, doing it this way removes unnecessary delay
         */
        if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
        {
             lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
             lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

             HTTP_WRAP_LOG_INFO(("cancel notification being given, invoking client AsyncCB"));
             if(NULL != lAsyncCB)
             {
                 lAsyncCB(httpSessionHandle,
                          HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                          HTTP_API_E_OK,
                          lUsrData);
             }
        }
        else
        {
            lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;
            HTTP_WRAP_LOG_INFO(("Server acked the request with no data, invoking client AsyncCB"));

            if(NULL != lAsyncCB)
            {
                lAsyncCB(httpSessionHandle,
                         HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                         HTTP_API_E_OK,
                         lUsrData);
            }
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    if(NULL != lRequestData)
    {
       CMIMemoryUnlock(lRequest->dataMemTag);
       lRequestData = NULL;
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


static void ProcessObjectCloseEvent(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                    void *payload,
                                    UBYTE payloadSize)
{
    PL_OFS_OBJECT_CLOSE_SUCCESS *payld = (PL_OFS_OBJECT_CLOSE_SUCCESS *)payload;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_API_ASYNC_NotificationCB_t lAsyncCB = NULL;
    void *lUsrData = NULL;
    HTTP_API_ASYNC_Handle_t *httpSessionHandle = HTTP_WRAPPER_REQ_HDL_INVALID;

    HTTP_WRAP_FN_ENTRY("ProcessRequestAckedNoReply");
    HTTP_WRAP_UNUSED_ARG(payloadSize);

    do
     {
         if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndObjTag(clnt, payld->object_tag, &lRequest))
         {
             HTTP_WRAP_LOG_ERROR(("request node not found, clnt = 0x%X, OFS ObjTag = 0x%X",
                                   clnt, payld->object_tag));
             break;
         }

         if(OK != CMIMemoryLock(lRequest->dataMemTag, (void **)&lRequestData))
         {
             HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", lRequest->dataMemTag));
             break;
         }

         /* Take a copy of what you need from this and then unlock */
         lAsyncCB = lRequestData->httpAsyncCb;
         lUsrData = lRequestData->userData;

         if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(lRequest->dataMemTag,
                                                   &httpSessionHandle))
         {
             HTTP_WRAP_LOG_ERROR(("failed to get the httpSessionHandle for dataMemTag - 0x%x\n", lRequest->dataMemTag));
             break;
         }

         if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
         {
             lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
             lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

             HTTP_WRAP_LOG_INFO(("cancel notification being given, invoking client AsyncCB"));
             if(NULL != lAsyncCB)
             {
                 lAsyncCB(httpSessionHandle,
                          HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                          HTTP_API_E_OK,
                          lUsrData);
             }
         }
         else
         {
            /* no need to notify client, just update request state */
            lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;
         }

     /*lint -save -e717 */
     }while(FALSE);
     /*lint -restore */

     if(NULL != lRequestData)
     {
        CMIMemoryUnlock(lRequest->dataMemTag);
        lRequestData = NULL;
     }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : CreateClientQueue
 *  Description   : This call registers the client with HTTP-Wrapper module by
 *                  by associating a free callback (from the pool of callbacks).
 *                  This call also registers the client with OFS module.
 *
 *                  Should be called by holding the global Mutex
 *
 *  Parameters    : IN : clientType, tells if the client is Surrogate or Non_Surrogate Client.
 *                         IN : uint32_t priority
 *                         IN : uint32_t *maxDlNb
 *                  priority and maxDlNb are dummy parameters and are not supported now.
 *
 *  Changes       :
 *  Returns       : HTTP_API_ASYNC_Handle_t *lQueueHandle
 *                  returns pointer to the callback datastruct (but casted
 *                  to HTTP_API_ASYNC_Handle_t *) that was associated with the
 *                  client, and this is used for client identification.
 *
 ******************************************************************************/
static HTTP_API_ASYNC_Handle_t *CreateClientQueue(HTTP_WRAPPER_CLIENT_TYPE clientType,
                                                  uint32_t priority,
                                                  uint32_t *maxDlNb)
{
    HTTP_API_ASYNC_Handle_t *lQueueHandle = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lCmcfOfsClnt = NULL;
    HTTP_WRAPPER_OFS_CB_DATA *lCmcfOfsCbData = NULL;
    uint8_t lClntIndx = HTTP_WRAPPER_INVALID_OFS_CLIENT;
    uint8_t lCbIndx = HTTP_WRAPPER_INVALID_OFS_CB;
    uint8_t lIndx = 0U;
    OFS_CLIENT_PROPERTY lClientProp;

    HTTP_WRAP_FN_ENTRY("CreateClientQueue");
    HTTP_WRAP_UNUSED_ARG(priority);
    HTTP_WRAP_UNUSED_ARG(maxDlNb);

    do
    {
        if(SYSTEM_STATUS_OK != GetFreeClient(&lCmcfOfsClnt, &lClntIndx))
        {
            HTTP_WRAP_LOG_ERROR(("No free client data struct available"));
            break;
        }

        if(SYSTEM_STATUS_OK != GetFreeCB(&lCmcfOfsCbData, &lCbIndx))
        {
            HTTP_WRAP_LOG_ERROR(("No free callback available in callback pool"));
            break;
        }

        /* No need to register surrogate client with OFS as it doesn't interact with it. 
                  Surrogate client just lends request sessions from its pool during HTTP_API_SessionCreate() 
                  and transfers the ownership of request to actual client during HTTP_API_ASYNC_Perform(). 
                  Hence while interacting with OFS always actual client comes into picture */
		
        if ( HTTP_WRAPPER_CLIENT_TYPE_SURROGATE != clientType)
        {
            /** Refer CR 898856
             * registers the client with OFS/HTTP-C component. This call doesn't configure
             * any return path which is needed for HTTP communication. It is assumed that
             * EPG-E configures the primary return path before we actually communicate.
             */        
          if(OK != APIOfsRegisterClient(lCmcfOfsCbData->cb))
          {
            HTTP_WRAP_LOG_ERROR(("Not able to register the client with OFS, APIOfsRegisterClient failed"));
            break;
          }

          /* SGW Authentication */
          memset((void *)&lClientProp, 0x0, sizeof(OFS_CLIENT_PROPERTY));
          lClientProp.type = OFS_CLIENT_PROPERTY_TYPE_SGW;
          lClientProp.property.sgw.do_sgw_processing = TRUE;

          if(OK != APIOfsSetClientProperty(&lClientProp, lCmcfOfsCbData->cb))
          {
              /** In failure HTTP-Wrapper should deregister client registered with OFS
               * using APIOfsRegisterClient(). Atpresent there is no such API from OFS.
               */
            HTTP_WRAP_LOG_ERROR(("SGW Authentication client property setting failed"));
            break;
          }
        }

        /* Associate free client and free callback now */
        lCmcfOfsClnt->queueHandle = lQueueHandle = lCmcfOfsCbData;
        lCmcfOfsCbData->clnt = lCmcfOfsClnt;

        /* Register the client with callback */
        lCmcfOfsCbData->cb(HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT,
                           (void *)lCmcfOfsClnt,
                           sizeof(HTTP_WRAPPER_OFS_CLIENT *));

        for(lIndx = 0U; lIndx < HTTP_WRAPPER_MAX_OFS_REQUESTS; lIndx++)
        {
           lCmcfOfsClnt->request[lIndx].ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
           lCmcfOfsClnt->request[lIndx].dataMemTag = NULL;
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    HTTP_WRAP_FN_EXIT(lQueueHandle);
    return (lQueueHandle);
}


/******************************************************************************
 *
 *  Function Name : ReadData
 *  Description   : After write callback given to client indicating response has
 *                  arrived, client allocates the memory for response and gives
 *                  it to OFS for reading entire response or chunked response.
 *
 *
 *  Parameters    : IN : CMI_TAG dataMemTag
 *                              IN : HTTP_API_Handle_t *httpHandle
 *  Changes       :
 *  Returns       : HTTP_API_E_OK - if succeeded in reading the response
 *                  HTTP_API_E_INTERNAL_ERROR - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS ReadData(HTTP_API_Handle_t *httpHandle,
                              MEMORY_TAG dataMemTag)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;

    HTTP_WRAP_FN_ENTRY("ReadData");

    do
    {
        if(OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData))
        {
            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed, memTag = 0x%X", dataMemTag));
            break;
        }

        lClnt = lRequestData->clnt;

        if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndRequest(lClnt,
                                                              (MEMORY_TAG)dataMemTag,
                                                              &lRequest))
        {
            HTTP_WRAP_LOG_ERROR(("requestNode not found, clnt = 0x%X, dataMemTag = 0x%X",
                                    lClnt, dataMemTag));
            break;
        }

        /* CQ01145315 */
        if(HTTP_WRAPPER_REQ_STATE_ERR_RESP_RECVD == lRequestData->state)
        {
            if((NULL != lRequestData->errorRespRcvdBuf) &&
               (0U != lRequestData->errorRespBufLen))
            {
                memcpy(lRequestData->respBuf, lRequestData->errorRespRcvdBuf, lRequestData->errorRespBufLen);
                lRequestData->bufSize = lRequestData->errorRespBufLen;

                if(NULL != lRequestData->httpAsyncCb)
                {
                    lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;

                    lRequestData->httpAsyncCb((HTTP_API_ASYNC_Handle_t *)httpHandle,
                                              HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                                              HTTP_API_E_HTTP_RETURNED_ERROR,
                                              lRequestData->userData);

                    lStatus = SYSTEM_STATUS_OK;
                }
            }
        }
        /* For any other request state, we dont allow this */
        else if(HTTP_WRAPPER_REQ_STATE_PERFORMED == lRequestData->state)
        {
            /* buffer is there, so read the response from OFS */
            if(OK != APIOfsReadObject(lRequest->ofsObjTag,
                                      lRequestData->respBuf,
                                      lRequestData->bufSize))
            {
                HTTP_WRAP_LOG_ERROR(("APIOfsReadObject failed for OFS objTag = 0x%X",
                                        lRequest->ofsObjTag));

                lRequestData->respBuf = NULL;
                lRequestData->bufSize = 0U;
            }
            else
            {
                lStatus = SYSTEM_STATUS_OK;
            }
        }
        else
        {
            HTTP_WRAP_LOG_ERROR(("ReadData not possible for OFS objTag = 0x%X as Request State = %d",
                                  lRequest->ofsObjTag,lRequestData->state));
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    /* Unlock only if locked */
    if(NULL != lRequestData)
    {
        CMIMemoryUnlock(dataMemTag);
        lRequestData = NULL;
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return (lStatus);
}


/******************************************************************************
 *
 *  Function Name : SlistGetLastNode
 *  Description   : This function returns the last node of the linked list
 *
 *  Parameters    : list - linked list of strings
 *
 *  Changes       :
 *  Returns       : HTTP_API_Slist_t * - pointer to the last node
 *
 ******************************************************************************/
static HTTP_API_Slist_t *SlistGetLastNode(HTTP_API_Slist_t *list)
{
    if(NULL != list)
    {
        /* loop through to find the last item */
        while(NULL != list->next)
        {
            list = list->next;
        }
    }

    return list;
}


/******************************************************************************
 *
 *  Function Name : SetOfsSessionProperties
 *  Description   : This function sets some object properties with OFS
 *                  on per request basis.
 *
 *  Parameters    : ofsObjTag - OFS object tag
 *                  lRequestData - request session details
 *
 *  Changes       :
 *  Returns       : OK - if all session properties are set succesfully
 *                  !OK - Otherwise
 *
 ******************************************************************************/
static STATUS SetOfsSessionProperties(OBJ_TAG ofsObjTag,
                                      HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData)
{
    OFS_OBJ_PROPERTY lObjProp;
    STATUS ofsStatus = NOT_OK;
    HTTP_API_Slist_t *lNode = NULL;
    uint8_t *deLimiterPtr = NULL;
    uint8_t *headerPtr = NULL;
    uint32_t headerLen = 0U;
    uint8_t *valuePtr = NULL;
    uint32_t valueLen = 0U;

    HTTP_WRAP_FN_ENTRY("SetOfsSessionProperties");

    do
    {
        /* Setting client provides memory property */
        memset((void *)&lObjProp, 0x0, sizeof(OFS_OBJ_PROPERTY));
        lObjProp.type = OFS_OBJECT_EXTRA_INFO;
        lObjProp.property.obj_extra_info.client_provides_memory = TRUE;
        lObjProp.property.obj_extra_info.obj_acq_priority = 1;

        ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
        if(OK != ofsStatus)
        {
            HTTP_WRAP_LOG_ERROR(("Client provides memory OFS setting failed"));
            break;
        }

        /**
         * Tell OFS to cache the header, this is needed because client need to supply
         * the memory to OFS and to know how much that is, OFS must have already
         * cached the header.
         */
        memset((void *)&lObjProp, 0x0, sizeof(OFS_OBJ_PROPERTY));
        lObjProp.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
        if(OK != ofsStatus)
        {
            HTTP_WRAP_LOG_ERROR(("Response header required OFS setting failed"));
            break;
        }

        /* CQ01145315 */
        memset((void *)&lObjProp, 0x0, sizeof(OFS_OBJ_PROPERTY));
        lObjProp.type = OFS_HTTP_ERROR_RESPONSE_REQUIRED;
        ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
        if(OK != ofsStatus)
        {
            HTTP_WRAP_LOG_ERROR(("Error response required OFS setting failed"));
            break;
        }

        memset((void *)&lObjProp, 0x0, sizeof(OFS_OBJ_PROPERTY));
        lObjProp.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
        if(OK != ofsStatus)
        {
            HTTP_WRAP_LOG_ERROR(("close notification required OFS setting failed"));
            break;
        }

        /* recursively over-ride the HTTP request headers if-any */
        for(lNode = lRequestData->httpHeaders; lNode != NULL; lNode = lNode->next)
        {
            /** There is bug in OFS if client over-rides the standard http header
             * through this option. This is a temporary fix in HTTP-Wrapper untill
             * OFS changes are available.
             */
#if 0
            lObjProp.type = OFS_HTTP_HEADER_ENTRY_EX;
            lObjProp.property.one_header_entry.entry = (UBYTE *)lNode->data;
            lObjProp.property.one_header_entry.entry_length = strlen(lNode->data);

            ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
            if(OK != ofsStatus)
            {
                HTTP_WRAP_LOG_ERROR(("OFS object setting for http header override failed"));
                break;
            }
#else
            /** lNode->data is of the form 'headerString:<space>valueString'. If we
             * can get the pointer to ':' delimiter character, then we can easily
             * find out headerStringLen, ptr to valueString, and length of it.
             */
            deLimiterPtr = (uint8_t *)strchr((const char *)(lNode->data), (int)':');
            if(NULL != deLimiterPtr)
            {
                headerPtr = (uint8_t *)(lNode->data);
                headerLen = ((char *)deLimiterPtr - lNode->data);
                valuePtr = deLimiterPtr + 2U; /* skip :<space> characters */
                valueLen = strlen((const char *)valuePtr);

                memset((void *)&lObjProp, 0x0, sizeof(OFS_OBJ_PROPERTY));
                lObjProp.type = OFS_HTTP_HEADER_ENTRY;
                lObjProp.property.one_header_entry.entry = headerPtr;
                lObjProp.property.one_header_entry.entry_length = headerLen;
                lObjProp.property.one_header_entry.value = valuePtr;
                lObjProp.property.one_header_entry.value_length = (ULONG *)(&valueLen);

                ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
                if(OK != ofsStatus)
                {
                    HTTP_WRAP_LOG_ERROR(("OFS object setting for http header override failed"));
                    break;
                }
            }
#endif
        }

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        /*In case of co-existing network interfaces, set the preference of network interface to which mhc_wrapper CMDC traffic [service list, SI, PDL] 
        should be bound to.
        [For Viasat, pref1 = Wifi, pref2 = Ethernet]*/
        
	memset((void *)&lObjProp, 0x0, sizeof(OFS_OBJ_PROPERTY));
        lObjProp.type = OFS_SOCKET_BINDING_PREFERENCE;
        lObjProp.property.ofs_http_interface_preference.nw_pref[0] = WIFI_DEV;
        lObjProp.property.ofs_http_interface_preference.nw_pref[1] = ETHERNET_DEV;

        ofsStatus = APIOfsSetObjectPropertyAsync(ofsObjTag, &lObjProp);
        if(OK != ofsStatus)
        {
            HTTP_WRAP_LOG_ERROR(("Failed to set Binding Preference Object Property, Status: %d", ofsStatus));
            break;
        }
#endif		
    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    HTTP_WRAP_FN_EXIT(ofsStatus);
    return ofsStatus;
}


/******************************************************************************
 *
 *  Function Name : HTTP_WRAPPER_CommonOfsCB
 *  Description   : A common implementation which will be called by all OFS
 *                  registered callbacks. Based on the client, this will then do
 *                  a look up for the client registered request specific callbacks
 *                  (Write, Async-notification callbacks) and calls the appropriate
 *                  one. Although this is one single common implementation of the
 *                  wrapper, different clients can still request and register a
 *                  dedicated callback from a pool of wrappers.
 *                  Note: this function, generally runs in OFS Context.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : ULONG event
 *                  IN : void *payload
 *                  IN : UBYTE payload_size
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void HTTP_WRAPPER_CommonOfsCB(const HTTP_WRAPPER_OFS_CLIENT *clnt,
                                     ULONG event,
                                     void *payload,
                                     UBYTE payloadSize)
{
    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_CommonOfsCB");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(gHttpWrapperOfsSessionsInfo.mutex)))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock Failed"));
    }
    else
    {
        switch(event)
        {
            case EV_OFS_OBJ_HEADER_ACQUIRED:
            {
                /* don't do anything, just wait for EV_OFS_OBJ_RESPONSE_RECEIVED evnt */
                HTTP_WRAP_LOG_INFO(("OBJ_HEADER_ACQUIRED event recvd, wait for OBJ_RESPONSE_RECEIVED event"));
                break;
            }

            case EV_OFS_OBJ_RESPONSE_RECEIVED:
            {
                /* Get the length of object from OFS */
                /* Let the client know of the mem required here */
                HTTP_WRAP_LOG_INFO(("OBJ_RESPONSE_RECEIVED event recvd, processing event"));
                ProcessObjectResponseRecieved(clnt, payload, payloadSize);
                break;
            }

            case EV_OFS_CHUNK_ACQUIRED:
            {
                /* Chunked not supported at the moment */
                /* if the payload says final chunk, it means full resp completed */
                HTTP_WRAP_LOG_INFO(("OFS_CHUNK_ACQUIRED event recvd, processing event"));
                ProcessChunkAcquired(clnt, payload, payloadSize);
                break;
            }

            /* Unable to acquire OFS object */
            case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
                HTTP_WRAP_LOG_INFO(("OBJECT_NOT_ACQUIRED event recvd, processing event"));
                ProcessObjectAcquisitionError(clnt, payload, payloadSize);
                break;
            }

            case EV_OFS_OBJECT_ACQUIRED:
            {
                /**
                 * We would have got FINAL-CHUNK-ACQUIRED before this event,
                 * (as part of CHUNK_ACQUIRED event) so not doing anything.
                 */
                HTTP_WRAP_LOG_INFO(("OFS_OBJECT_ACQUIRED event recvd, ignoring event"));
                break;
            }

            /* CQ01145315 */
            /* Server returned error with error payload (400 <= httpStatusCode< 600) */
            case EV_OFS_ERROR_RESPONSE_ACQUIRED:
            {
                HTTP_WRAP_LOG_INFO(("OFS_ERROR_RESPONSE_ACQUIRED event recvd, processing event"));
                ProcessErrorResponseRecieved(clnt, payload, payloadSize);
                break;
            }

            case EV_OFS_REQUEST_ACK_NO_REPLY:
            {
                HTTP_WRAP_LOG_INFO(("EV_OFS_REQUEST_ACK_NO_REPLY event recvd, processing event"));
                ProcessRequestAckedNoReply(clnt, payload, payloadSize);
                break;
            }

            case EV_OFS_OBJECT_CLOSE_SUCCESS:
            {
                HTTP_WRAP_LOG_INFO(("EV_OFS_OBJECT_CLOSE_SUCCESS event recvd, processing event"));
                ProcessObjectCloseEvent(clnt, payload, payloadSize);
            }

            default:
            {
                HTTP_WRAP_LOG_ERROR(("Not processing/handling the event = 0x%lX", event));
                break;
            }
        }

        SYSTEMUTIL_THR_MutexUnlock(&(gHttpWrapperOfsSessionsInfo.mutex));
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : HTTP_WRAPPER_OfsCB1
 *  Description   : A callback implementation, basically a wrapper for the HTTP_WRAPPER_CommonOfsCB.
 *                  The call back pool will contain 'N' such call backs.
 *                  When ever a new client which uses this module has to register itself with
 *                  the OFS, it requests a call back wrapper (HTTP_WRAPPER_OfsCBn) from this pool and
 *                  uses that for the purpose. In the end, all these wrappers end up calling the
 *                  common implementation of HTTP_WRAPPER_CommonOfsCB. This way, although there is only
 *                  impelmentation of the call back, many clients can register themselves with
 *                  OFS using different wrapper functions.
 *
 *                  When a client registers a call back for use, the statict variable within
 *                  this call back points to that client. And when this callback ultimately
 *                  gets called from OFS, this static variable can be used to easily
 *                  identify the client to which this has been assigned.
 *
 *                  When a client unregisters itself, this will again be set back to NULL
 *
 *  Parameters    : IN  : ULONG event
 *                  IN  : void *payload
 *                  IN  : UBYTE payload_size
 *
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HTTP_WRAPPER_OfsCB1(ULONG event, void *payload, UBYTE payloadSize)
{
    static HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_OfsCB1");
    HTTP_WRAP_LOG_INFO(("received event = 0x%lX, client = 0x%X", event, (uint32_t)lClnt));

    /* If this callback is being registered for a client */
    if((HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT == event) && (NULL != payload))
    {
        lClnt = (HTTP_WRAPPER_OFS_CLIENT *)payload;
    }
    else if(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT == event)
    {
        lClnt = NULL;
    }
    else
    {
        if(NULL != lClnt)
        {
            HTTP_WRAPPER_CommonOfsCB(lClnt, event, payload, payloadSize);
        }
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


void HTTP_WRAPPER_OfsCB2(ULONG event, void *payload, UBYTE payloadSize)
{
    static HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_OfsCB2");
    HTTP_WRAP_LOG_INFO(("received event = 0x%lX, client = 0x%X", event, (uint32_t)lClnt));

    /* If this callback is being registered for a client */
    if((HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT == event) && (NULL != payload))
    {
        lClnt = (HTTP_WRAPPER_OFS_CLIENT *)payload;
    }
    else if(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT == event)
    {
        lClnt = NULL;
    }
    else
    {
        if(NULL != lClnt)
        {
            HTTP_WRAPPER_CommonOfsCB(lClnt, event, payload, payloadSize);
        }
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


void HTTP_WRAPPER_OfsCB3(ULONG event, void *payload, UBYTE payloadSize)
{
    static HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_OfsCB3");
    HTTP_WRAP_LOG_INFO(("received event = 0x%lX, client = 0x%X", event, (uint32_t)lClnt));

    /* If this call back is being registered for a client */
    if((HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT == event) && (NULL != payload))
    {
        lClnt = (HTTP_WRAPPER_OFS_CLIENT *)payload;
    }
    else if(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT == event)
    {
        lClnt = NULL;
    }
    else
    {
        if(NULL != lClnt)
        {
            HTTP_WRAPPER_CommonOfsCB(lClnt, event, payload, payloadSize);
        }
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


void HTTP_WRAPPER_OfsCB4(ULONG event, void *payload, UBYTE payloadSize)
{
    static HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_OfsCB4");
    HTTP_WRAP_LOG_INFO(("received event = 0x%lX, client = 0x%X", event, (uint32_t)lClnt));

    /* If this call back is being registered for a client */
    if((HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT == event) && (NULL != payload))
    {
        lClnt = (HTTP_WRAPPER_OFS_CLIENT *)payload;
    }
    else if(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT == event)
    {
        lClnt = NULL;
    }
    else
    {
        if(NULL != lClnt)
        {
            HTTP_WRAPPER_CommonOfsCB(lClnt, event, payload, payloadSize);
        }
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


void HTTP_WRAPPER_OfsCB5(ULONG event, void *payload, UBYTE payloadSize)
{
    static HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_OfsCB5");
    HTTP_WRAP_LOG_INFO(("received event = 0x%lX, client = 0x%X", event, (uint32_t)lClnt));

    /* If this call back is being registered for a client */
    if((HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT == event) && (NULL != payload))
    {
        lClnt = (HTTP_WRAPPER_OFS_CLIENT *)payload;
    }
    else if(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT == event)
    {
        lClnt = NULL;
    }
    else
    {
        if(NULL != lClnt)
        {
            HTTP_WRAPPER_CommonOfsCB(lClnt, event, payload, payloadSize);
        }
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


void HTTP_WRAPPER_OfsCB6(ULONG event, void *payload, UBYTE payloadSize)
{
    static HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_WRAPPER_OfsCB6");
    HTTP_WRAP_LOG_INFO(("received event = 0x%lX, client = 0x%X", event, (uint32_t)lClnt));

    /* If this call back is being registered for a client */
    if((HTTP_WRAPPER_REGISTER_OFS_CB_CLIENT == event) && (NULL != payload))
    {
        lClnt = (HTTP_WRAPPER_OFS_CLIENT *)payload;
    }
    else if(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT == event)
    {
        lClnt = NULL;
    }
    else
    {
        if(NULL != lClnt)
        {
            HTTP_WRAPPER_CommonOfsCB(lClnt, event, payload, payloadSize);
        }
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : AllocateRequestNodeData
 *  Description   : Given a request node, this allocates the corresponding Memory
 *                  allocated to hold the request node data.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_CLIENT *clnt
 *                  IN : HTTP_WRAPPER_OFS_REQUEST *requestNode
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_NOT_OK - if allocation fails
 *                  SYSTEM_STATUS_OK - if allocation succeeds
 *
 ******************************************************************************/
static SYSTEM_STATUS AllocateRequestNodeData(HTTP_WRAPPER_OFS_CLIENT *clnt,
                                             HTTP_WRAPPER_OFS_REQUEST *requestNode)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;

    HTTP_WRAP_FN_ENTRY("AllocateRequestNodeData");

    if(OK == CMIMemoryRequest(&(requestNode->dataMemTag),
                              NO_DISCARD,
                              sizeof(HTTP_WRAPPER_OFS_REQUEST_DATA)))
    {
        if(OK == CMIMemoryLock(requestNode->dataMemTag,
                               (void **)&lRequestData))
        {
            /* initialize the request-data params */
            lRequestData->clnt = clnt;
            lRequestData->bufSize = 0U;
            lRequestData->httpAsyncCb = NULL;
            lRequestData->httpWriteCb = NULL;
            lRequestData->respBuf = NULL;
            lRequestData->userData = NULL;
            lRequestData->url = NULL;

            /* CQ01145315 */
            lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;
            lRequestData->errorRespRcvdBuf = NULL;
            lRequestData->errorRespBufLen = 0U;
            lRequestData->httpHeaders = NULL;

            CMIMemoryUnlock(requestNode->dataMemTag);
            lRequestData = NULL;
            lStatus = SYSTEM_STATUS_OK;
        }
        else
        {
            CMIMemoryRelease(&(requestNode->dataMemTag));
            requestNode->dataMemTag = NULL;

            HTTP_WRAP_LOG_ERROR(("CMI memory lock failed on memTag = 0x%X",
                                    requestNode->dataMemTag));
        }
    }
    else
    {
        HTTP_WRAP_LOG_ERROR(("CMI memory request failed for size = %u bytes",
                              sizeof(HTTP_WRAPPER_OFS_REQUEST_DATA)));
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return (lStatus);
}


/******************************************************************************
 *
 *  Function Name : ReleaseRequestNodeData
 *  Description   : Given a request node, this releases the corresponding Memory
 *                  allocated to hold the request node data.
 *
 *  Parameters    : IN : HTTP_WRAPPER_OFS_REQUEST *requestNode
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_NOT_OK - if release fails
 *                  SYSTEM_STATUS_OK - if release succeeds
 *
 ******************************************************************************/
static SYSTEM_STATUS ReleaseRequestNodeData(HTTP_WRAPPER_OFS_REQUEST *requestNode)
{
    SYSTEM_STATUS lStatus = SYSTEM_STATUS_NOT_OK;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_API_Handle_t *hdl = NULL;

    HTTP_WRAP_FN_ENTRY("ReleaseRequestNodeData");

    if(NULL != requestNode->dataMemTag)
    {
        if(OK == CMIMemoryLock(requestNode->dataMemTag,(void **)&lRequestData))
        {
            if(NULL != lRequestData->url)
            {
                APIPseudoFree(lRequestData->url);
                lRequestData->url = NULL;
            }

            /**
             * In CANCEL state we might have already closed the OFS Obj Tag.
             * So not closing the tag one more time.
             */
            if( (HTTP_WRAPPER_REQ_STATE_CANCELLED != lRequestData->state) &&
               (HTTP_WRAPPER_INVALID_OFS_OBJ_TAG != requestNode->ofsObjTag) )
            {
                APIOfsObjectClose(requestNode->ofsObjTag);
                requestNode->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
            }

            (void)CMIMemoryUnlock(requestNode->dataMemTag);
            lRequestData = NULL;
        }

        if(SYSTEM_STATUS_OK != GetReqHdlByDataTag(requestNode->dataMemTag, &hdl))
        {
            HTTP_WRAP_LOG_ERROR(("GetReqHdlByDataTag Failed"));
        }
        else if(SYSTEM_STATUS_OK != DeleteHttpReqHdl(hdl))
        {
            HTTP_WRAP_LOG_ERROR(("DeleteHttpReqHdl Failed"));
        }
        else
        {
            /* Releasing this without unlocking is not a problem */
            CMIMemoryRelease(&(requestNode->dataMemTag));
            requestNode->dataMemTag = NULL;
            lStatus = SYSTEM_STATUS_OK;
        }
    }
    else
    {
        HTTP_WRAP_LOG_ERROR(("NULL request data tag"));
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return (lStatus);
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Init
 *  Description   : One time call to initialize OFS HTTP Wrapper module. Any of
 *                  the clients who wants to register with OFS-HTTP module can
 *                  call this.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_OK - when initialization succeeds.
 *                  HTTP_API_E_FAILED_INIT - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_Init(void)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_FAILED_INIT;
    HTTP_API_ASYNC_Handle_t *lClntHdl = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    uint8_t lIndx = 0U;

    HTTP_WRAP_FN_ENTRY("HTTP_API_Init");

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&(gHttpWrapperOfsSessionsInfo.mutex)))
    {
        if(FALSE == gHttpWrapperOfsSessionsInfo.isModuleInitialized)
        {
            do
            {
                /* Initialize all global session info */
                for(lIndx = 0U; lIndx < HTTP_WRAPPER_MAX_OFS_CLIENTS; lIndx++)
                {
                    gHttpWrapperOfsSessionsInfo.client[lIndx].queueHandle = NULL;
                }

                /* Initialize global callback pool */
                gHttpWrapperOfsCbPool[0].cb = HTTP_WRAPPER_OfsCB1;
                gHttpWrapperOfsCbPool[0].clnt = NULL;

                gHttpWrapperOfsCbPool[1].cb = HTTP_WRAPPER_OfsCB2;
                gHttpWrapperOfsCbPool[1].clnt = NULL;

                gHttpWrapperOfsCbPool[2].cb = HTTP_WRAPPER_OfsCB3;
                gHttpWrapperOfsCbPool[2].clnt = NULL;

                gHttpWrapperOfsCbPool[3].cb = HTTP_WRAPPER_OfsCB4;
                gHttpWrapperOfsCbPool[3].clnt = NULL;

                gHttpWrapperOfsCbPool[4].cb = HTTP_WRAPPER_OfsCB5;
                gHttpWrapperOfsCbPool[4].clnt = NULL;

                gHttpWrapperOfsCbPool[5].cb = HTTP_WRAPPER_OfsCB6;
                gHttpWrapperOfsCbPool[5].clnt = NULL;

                gHttpWrapperOfsSessionsInfo.isModuleInitialized = TRUE;

                initHttpWrapperDiags();

                /* Initialize the common client */
                if(NULL == (lClntHdl = CreateClientQueue(HTTP_WRAPPER_CLIENT_TYPE_SURROGATE, 0, NULL)))
                {
                    HTTP_WRAP_LOG_ERROR(("OFS HTTP Wrapper common client init failed"));
                    break;
                }

                if(SYSTEM_STATUS_OK != GetClientByClntHandle(lClntHdl, &lClnt))
                {
                    HTTP_WRAP_LOG_ERROR(("Unable to find common client structure node"));
                    break;
                }

                gHttpWrapperOfsSessionsInfo.commonClient = (HTTP_API_ASYNC_Handle_t *)lClnt;

                lStatus = HTTP_API_E_OK;
                HTTP_WRAP_LOG_INFO(("OFS HTTP Wrapper is successfully initialized"));

            /*lint -save -e717 */
            }while(FALSE);
            /*lint -restore */

        }
        else
        {
            HTTP_WRAP_LOG_INFO(("OFS HTTP Wrapper initialization done already"));
            lStatus = HTTP_API_E_OK;
        }

        SYSTEMUTIL_THR_MutexUnlock(&(gHttpWrapperOfsSessionsInfo.mutex));
    }
    /*else
    {
        no debug print as diag itself not initialized at this point of time.
    }*/

    HTTP_WRAP_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_SessionCreate
 *  Description   : Create a HTTP request session. This function inturn calls
 *                  AllocateRequestNode() to allocate a request node. As there
 *                  is no mechanism of knowing which client is making this request,
 *                  a free session from global surrogate client will be allocated.
 *                  Later during HTTP_API_ASYNC_Perform(), this session will be
 *                  associated with actual client.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : HTTP_API_Handle_t *lRequestHdl
 *                  returns pointer to Memory-tag (HTTP_WRAPPER_OFS_REQUEST_DATA)
 *                  which is used to store request details.
 *
 ******************************************************************************/
HTTP_API_Handle_t *HTTP_API_SessionCreate(void)
{
    MEMORY_TAG dataMemTag = NULL;
    HTTP_API_Handle_t *lRequestHdl = NULL;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_API_SessionCreate");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(gHttpWrapperOfsSessionsInfo.mutex)))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock Failed"));
    }
    else
    {
        do
        {
            if(FALSE == gHttpWrapperOfsSessionsInfo.isModuleInitialized)
            {
                HTTP_WRAP_LOG_ERROR(("OFS HTTP Wrapper module is not initialized"));
                break;
            }

            /**
             * Lets assign this request node temporarily to common-client.
             * This request node will be associated to actual client once
             * HTTP_API_ASYNC_Perform() call is made (done after all setopts).
             */
            if(SYSTEM_STATUS_OK != AllocateRequestNode(gHttpWrapperOfsSessionsInfo.commonClient,
                                                       &dataMemTag,
                                                       &lRequest))
            {
                HTTP_WRAP_LOG_ERROR(("Not able to allocate HTTP request node"));
                break;
            }

            if(SYSTEM_STATUS_OK != CreateHttpReqHdl(dataMemTag, &lRequestHdl))
            {
                /* TODO: Free the request node create using AllocateRequestNode() */
                HTTP_WRAP_LOG_ERROR(("Not able to allocate HTTP request node"));
                break;
            }

        /*lint -save -e717 */
        }while(FALSE);
        /*lint -restore */

        SYSTEMUTIL_THR_MutexUnlock(&(gHttpWrapperOfsSessionsInfo.mutex));
    }

    HTTP_WRAP_FN_EXIT(lRequestHdl);
    return lRequestHdl;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Setopt
 *  Description   : For a successfully created request session, this function
 *                  sets various attributes. Only few parameter setting is
 *                  possible as of now.
 *
 *  Parameters    : IN : HTTP_API_ASYNC_Handle_t *clntHdl
 *                  IN : HTTP_API_Option_t option - attribute to set
 *                  ... : variable argument list, values of attribute
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_OK - attribute set succesfully
 *                  HTTP_API_E_INTERNAL_ERROR - if an error occured
 *                  HTTP_API_E_BAD_FUNCTION_ARGUMENT - invalid params passed
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t *handle,
                              HTTP_API_Option_t option,
                              ...)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_INTERNAL_ERROR;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_API_WriteCallback_t wrCb = NULL;
    MEMORY_TAG dataMemTag = NULL;
    uint8_t *lChar_p = NULL;
    uint32_t lInt32 = 0U;
    uint32_t lLenUrl = 0U;
    va_list arg;

    HTTP_WRAP_FN_ENTRY("HTTP_API_Setopt");
    HTTP_WRAP_LOG_INFO(("HTTP sessionHdl = 0x%X, option = %u", (uint32_t)handle, option));

    if(HTTP_WRAPPER_REQ_HDL_INVALID == handle)
    {
        lStatus = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
        HTTP_WRAP_LOG_ERROR(("INVALID http sessionHandle passed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(gHttpWrapperOfsSessionsInfo.mutex)))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock Failed"));
    }
    else
    {
        do
        {
            if(SYSTEM_STATUS_OK != GetDataTagByReqHdl(handle, &dataMemTag))
            {
                lStatus = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
                HTTP_WRAP_LOG_ERROR(("Invalid http sessionHandle = 0x%X passed", handle));
                break;
            }

            if(OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData))
            {
                HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", (uint32_t)dataMemTag));
                break;
            }

            if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
            {
                HTTP_WRAP_LOG_ERROR(("Cannot SetOpt Request - 0x%x is being Cancelled ", handle));
                break;
            }

            va_start(arg, option);

            /* set the property based on the option passed */
            switch(option)
            {
                case HTTP_API_OPT_URL:
                {
                    lChar_p = va_arg(arg, uint8_t *);

                    if((NULL != lChar_p) &&
                       (HTTP_WRAPPER_MAX_OFS_URL_LEN > strlen((char *)lChar_p)))
                    {
                        /* Allocating for first time. */
                        lLenUrl = (uint32_t)(strlen((char *)lChar_p) + 1U);
                        if(NULL == lRequestData->url)
                        {
                            lRequestData->url = (UBYTE *)APIPseudoMalloc(lLenUrl);
                        }
                        else if(lLenUrl != (strlen((char *)lRequestData->url) + 1U))
                        {
                            /* Reallocate only if current url length differs from upcoming url length. */
                            lRequestData->url = (UBYTE *)APIPseudoRealloc(lRequestData->url, lLenUrl);
                        }

                        if(NULL != lRequestData->url)
                        {
                            memset(lRequestData->url, 0x0, lLenUrl);
                            strcpy((char *)lRequestData->url, (char *)lChar_p);
                            lStatus = HTTP_API_E_OK;

                            HTTP_WRAP_LOG_INFO(("URL set to %s", lRequestData->url));
                        }
                        else
                        {
                            HTTP_WRAP_LOG_ERROR(("Failed to allocate memory for URL"));
                        }
                    }
                    break;
                }

                /* callback function to be called for writing */
                case HTTP_API_OPT_WRITEFUNCTION:
                {
                    wrCb = va_arg(arg, HTTP_API_WriteCallback_t);

                    if(NULL != wrCb)
                    {
                        lRequestData->httpWriteCb = wrCb;
                        lStatus = HTTP_API_E_OK;

                        HTTP_WRAP_LOG_INFO(("write callback updated"));
                    }
                    break;
                }

                /**
                 * client is providing the memory for HTTP response (instead of using OFS memory),
                 * this call makes OFS know the size of buffer, and address of the buffer.
                 * OFS now copies the response from socket buffers to client provided buffer.
                 */
                case HTTP_API_OPT_BUFFERSIZE:
                {
                    lChar_p = va_arg(arg, uint8_t *);
                    lInt32  = va_arg(arg, uint32_t);

                    if((NULL != lChar_p) && (0U != lInt32))
                    {
                        lRequestData->bufSize = lInt32;
                        lRequestData->respBuf = lChar_p;

                        HTTP_WRAP_LOG_INFO(("Buffer size set to %lu bytes", lRequestData->bufSize));

                        /* Unlock here because below ReadData will try to lock again */
                        CMIMemoryUnlock(dataMemTag);
                        lRequestData = NULL;

                        lStatus = ReadData(handle, dataMemTag);
                        lStatus = ((SYSTEM_STATUS_OK == lStatus) ? HTTP_API_E_OK : HTTP_API_E_INTERNAL_ERROR);
                    }
                    break;
                }

                case HTTP_API_OPT_HTTPHEADER:
                {
                    lChar_p = va_arg(arg, uint8_t *);

                    lRequestData->httpHeaders = (HTTP_API_Slist_t *)lChar_p;
                    HTTP_WRAP_LOG_INFO(("HTTP header list= 0x%X", lChar_p));
                    lStatus = HTTP_API_E_OK;
                }
                break;

                /* Not handling these cases */
                case HTTP_API_OPT_TIMEOUT:
                case HTTP_API_OPT_HTTP_VERSION:
                case HTTP_API_OPT_WRITEDATA:
                default:
                {
                    HTTP_WRAP_LOG_INFO(("Not handling (Ignoring) option = %u", option));
                    lStatus = HTTP_API_E_OK;
                    break;
                }

            }

            va_end(arg);

        /*lint -save -e717 */
        }while(FALSE);
        /*lint -restore */

        /* Unlock only if locked */
        if(NULL != lRequestData)
        {
            CMIMemoryUnlock(dataMemTag);
            lRequestData = NULL;
        }

        SYSTEMUTIL_THR_MutexUnlock(&(gHttpWrapperOfsSessionsInfo.mutex));
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_SessionDestroy
 *  Description   : Destroys a given HTTP request session for a client
 *
 *  Parameters    : IN : HTTP_API_Handle_t *handle
 *                  handle is nothing but memory-tag (HTTP_WRAPPER_OFS_REQUEST_DATA)
 *                  of the request data.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HTTP_API_SessionDestroy(HTTP_API_Handle_t *handle)
{
    MEMORY_TAG dataMemTag = NULL;
    HTTP_WRAP_FN_ENTRY("HTTP_API_SessionDestroy");
    HTTP_WRAP_LOG_INFO(("Destroying HTTP sessionHndl = 0x%X", (uint32_t)handle));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(gHttpWrapperOfsSessionsInfo.mutex)))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock Failed"));
    }
    else
    {
        if(HTTP_WRAPPER_REQ_HDL_INVALID != handle)
        {
            if(SYSTEM_STATUS_OK == GetDataTagByReqHdl(handle, &dataMemTag))
            {
                SessionDestroy(dataMemTag);
            }
            else
            {
                HTTP_WRAP_LOG_ERROR(("dataMemTag Not Found, not Destroying the session"));
            }
        }

        SYSTEMUTIL_THR_MutexUnlock(&(gHttpWrapperOfsSessionsInfo.mutex));
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_ASYNC_Init
 *  Description   : It does nothing. In-order to have uniformity with FUSION-
 *                  HTTP client this function is added.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_OK - always returns this.
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_ASYNC_Init(void)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_ASYNC_Init");
    HTTP_WRAP_LOG_INFO(("No functionality in evolution platform. So returning HTTP_API_E_OK"));

    HTTP_WRAP_FN_EXIT(HTTP_API_E_OK);
    return HTTP_API_E_OK;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_ASYNC_CreateQueue
 *  Description   : This call registers the client with HTTP-Wrapper module by
 *                  by associating a free callback (from the pool of callbacks).
 *                  This call also registers the client with OFS module.
 *
 *  Parameters    : IN : uint32_t priority
 *                  IN : uint32_t *maxDlNb
 *                  These are dummy parameters and are not supported now.
 *
 *  Changes       :
 *  Returns       : HTTP_API_ASYNC_Handle_t *lQueueHandle
 *                  returns pointer to the callback datastruct (but casted
 *                  to HTTP_API_ASYNC_Handle_t *) that was associated with the
 *                  client, and this is used for client identification.
 *
 ******************************************************************************/
HTTP_API_ASYNC_Handle_t *HTTP_API_ASYNC_CreateQueue(uint32_t priority,
                                                    uint32_t *maxDlNb)
{
    HTTP_API_ASYNC_Handle_t *lHandle = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_API_ASYNC_CreateQueue");

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&(gHttpWrapperOfsSessionsInfo.mutex)))
    {
        lHandle = CreateClientQueue(HTTP_WRAPPER_CLIENT_TYPE_NON_SURROGATE, priority, maxDlNb);

        SYSTEMUTIL_THR_MutexUnlock(&(gHttpWrapperOfsSessionsInfo.mutex));
    }
    else
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }

    HTTP_WRAP_FN_EXIT(lHandle);
    return (lHandle);
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_ASYNC_Perform
 *  Description   : A free session would have been created with the common client.
 *                  Now to actually execute the HTTP request, this is the call made.
 *                  This call sees if the request is with the common client or not
 *                  and if so, it moves it to the appropriate client now.
 *
 *                  This call also registers Async notification function that needs to be
 *                  called for this request along with the queueHandle which identifies
 *                  the registered client for which this request is being executed
 *                  Session Handle is the mem tag for the request data.
 *
 *  Parameters    : IN : HTTP_API_ASYNC_Handle_t *queueHandle
 *                  IN : HTTP_API_Handle_t *sessionHandle
 *                  IN : HTTP_API_ASYNC_NotificationCB_t httpAsyncCB
 *                  IN : void *userData
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS lStatus
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_ASYNC_Perform(HTTP_API_ASYNC_Handle_t *queueHandle,
                                     HTTP_API_Handle_t *sessionHandle,
                                     HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                                     void *userData)
{
    MEMORY_TAG dataMemTag = NULL;
    SYSTEM_STATUS httpStatus = HTTP_API_E_INTERNAL_ERROR;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lTempClnt = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    HTTP_API_WriteCallback_t lTempWrCB = NULL;
    uint32_t lLenUrl = 0U;
    STATUS ofsStatus = OK;

    HTTP_WRAP_FN_ENTRY("HTTP_API_ASYNC_Perform");

    if((NULL == queueHandle) ||
       (HTTP_WRAPPER_REQ_HDL_INVALID == sessionHandle) ||
       (NULL == httpAsyncCB))
    {
        httpStatus = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
        HTTP_WRAP_LOG_ERROR(("NULL params are passed as inputs"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&gHttpWrapperOfsSessionsInfo.mutex))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock Failed"));
    }
    else
    {
        do
        {
            if(SYSTEM_STATUS_OK != GetDataTagByReqHdl(sessionHandle, &dataMemTag))
            {
                HTTP_WRAP_LOG_ERROR(("GetDataTagByReqHdl() failed for sessionHandle = 0x%X", (uint32_t)sessionHandle));
                break;
            }

            /**
             * Step 1: See if basic options needed by HTTP client were set
             * and also check the client to which this request belongs.
             */
            if(OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData))
            {
                HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", (uint32_t)dataMemTag));
                break;
            }

            HTTP_WRAP_LOG_INFO(("clntQueueHndl = 0x%X, sessionHndl = 0x%X", (uint32_t)queueHandle,
                                                                            (uint32_t)sessionHandle));

            /** we are not allowing client to call perform immediately after cancel
             * download without waiting for cancel-download-succeed event. This is to
             * avoid multiple APIOfsObjClose() one during cancel and another during perform.
             */
            if(HTTP_WRAPPER_REQ_STATE_PERFORMED == lRequestData->state ||
               HTTP_WRAPPER_REQ_STATE_ERR_RESP_RECVD == lRequestData->state ||
               HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
            {
                HTTP_WRAP_LOG_ERROR(("Cannot perform request as req state = %d", lRequestData->state));
                break;
            }

            lTempClnt = lRequestData->clnt;
            lTempWrCB = lRequestData->httpWriteCb;
            lLenUrl = (lRequestData->url != NULL) ? strlen((char *)lRequestData->url) : 0U;

            /* unlocking here as MoveRequestNode() tries to lock again */
            CMIMemoryUnlock(dataMemTag);
            lRequestData = NULL;

            /* check if all the necessary HTTP options are set */
            if((NULL == lTempClnt) || (NULL == lTempWrCB) || (0U == lLenUrl))
            {
                HTTP_WRAP_LOG_ERROR(("Necessary HTTP options are not set using HTTP_API_Setopt"));
                break;
            }

            /* Step 2: See if this sessionHndl belongs to common client, if it is move to correct client */
            if(lTempClnt == gHttpWrapperOfsSessionsInfo.commonClient)
            {
                if(SYSTEM_STATUS_OK != GetClientByClntHandle(queueHandle, &lClnt))
                {
                    HTTP_WRAP_LOG_ERROR(("Invalid client queue handle 0x%X", (uint32_t)queueHandle));
                    break;
                }

                if(SYSTEM_STATUS_OK != MoveRequestNode(lTempClnt, lClnt, dataMemTag))
                {
                    HTTP_WRAP_LOG_ERROR(("Unable to move request node from common client"));
                    break;
                }
            }
            else
            {
                lClnt = lTempClnt;
            }

            /**
             * Step 3: Request has been moved to the appropriate client
             * by now. So proceeding with making OFS Request now.
             */
            if((OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData)))
            {
                HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", (uint32_t)dataMemTag));
                break;
            }

            if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndRequest(lClnt,
                                                                  dataMemTag,
                                                                  &lRequest))
            {
                HTTP_WRAP_LOG_ERROR(("Unable to get the request node, clnt = 0x%X, sessionHandle = 0x%X",
                                            (uint32_t)lClnt, (uint32_t)sessionHandle));
                break;
            }

            /** If we are in INITED State and objTag is still valid, we need to remove it.
             * Can be a scenario, where client did a perform using old HTTP session
             * handle after a succesful download without destroying session.
             */
            if(HTTP_WRAPPER_INVALID_OFS_OBJ_TAG != lRequest->ofsObjTag)
            {
                APIOfsObjectClose(lRequest->ofsObjTag);
                lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;

                lRequestData->state = HTTP_WRAPPER_REQ_STATE_INITED;
            }

            /* Send the request to OFS */
            lRequestData->httpAsyncCb = httpAsyncCB;
            lRequestData->userData = userData;

            ofsStatus = APIOfsCreateObjectTag(&(lRequest->ofsObjTag),
                                              (OFSFNCLBK)(((HTTP_WRAPPER_OFS_CB_DATA *)(lClnt->queueHandle))->cb));
            if(OK != ofsStatus)
            {
                HTTP_WRAP_LOG_ERROR(("APIOfsCreateObjectTag failed"));
                break;
            }

            HTTP_WRAP_LOG_INFO(("OFS Tag for sessionHandle = 0x%X is ofsObjTag = 0x%lX",
                                (uint32_t)lRequest->dataMemTag,
                                lRequest->ofsObjTag));

            ofsStatus = SetOfsSessionProperties(lRequest->ofsObjTag, lRequestData);
            if(OK != ofsStatus)
            {
                HTTP_WRAP_LOG_ERROR(("Setting of OFS Object properties failed"));
                break;
            }

            /* Go ahead and do an open */
            ofsStatus = APIOfsObjectOpenEx(lRequestData->url,
                                           (UBYTE *)"r",
                                           0U,
                                           lRequest->ofsObjTag,
                                           (OFSFNCLBK)(((HTTP_WRAPPER_OFS_CB_DATA *)(lClnt->queueHandle))->cb));
            if(OK != ofsStatus)
            {
                HTTP_WRAP_LOG_ERROR(("APIOfsObjectOpenEx failed for OFS Obj = 0x%lX", lRequest->ofsObjTag));
                break;
            }

            lRequestData->state = HTTP_WRAPPER_REQ_STATE_PERFORMED;
            ofsStatus = OK;
            httpStatus = HTTP_API_E_OK;

        /*lint -save -e717 */
        }while(FALSE);
        /*lint -restore */

        /* Only Unlock if successfully locked */
        if(NULL != lRequestData)
        {
            CMIMemoryUnlock(dataMemTag);
            lRequestData = NULL;
        }

        if(OK != ofsStatus)
        {
            httpStatus = ConvertOfsStatusToHttpStatus(ofsStatus);
        }

        SYSTEMUTIL_THR_MutexUnlock(&gHttpWrapperOfsSessionsInfo.mutex);
    }
    
    HTTP_WRAP_FN_EXIT(httpStatus);
    return httpStatus;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_ASYNC_CancelDownload
 *  Description   : For a given session for which HTTP_API_ASYNC_Perform() has
 *                  been succesfully called, there would be a valid OBJ_TAG
 *                  associated with it. Upon calling this function it calls
 *                  APIOfsObjectClose for that request.
 *                  NOTE : This does nothing to the session apart from closing.
 *                  Its the responsibility of the client to call session destroy.
 *
 *  Parameters    : HTTP_API_ASYNC_Handle_t *queueHandle
 *                  HTTP_API_Handle_t *sessionHandle
 *
 *  Changes       : None
 *  Returns       : SYSTEM_STATUS lStatus
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_ASYNC_CancelDownload(HTTP_API_ASYNC_Handle_t *queueHandle,
                                            HTTP_API_Handle_t *sessionHandle)
{
    MEMORY_TAG dataMemTag = NULL;
    SYSTEM_STATUS lStatus = HTTP_API_E_INTERNAL_ERROR;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_API_ASYNC_CancelDownload");
    HTTP_WRAP_LOG_INFO(("Canceling the request, clientQueueHndl = 0x%X, sessionHndl = 0x%X",
                            (uint32_t)queueHandle, (uint32_t)sessionHandle));

    if((HTTP_WRAPPER_REQ_HDL_INVALID == sessionHandle) ||
       (NULL == queueHandle))
    {
        HTTP_WRAP_LOG_ERROR(("NULL params passed as inputs"));
        lStatus = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&gHttpWrapperOfsSessionsInfo.mutex))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock Failed"));
    }
    else
    {
        do
        {
            if(SYSTEM_STATUS_OK != GetDataTagByReqHdl(sessionHandle, &dataMemTag))
            {
                HTTP_WRAP_LOG_ERROR(("GetDataTagByReqHdl() failed for sessionHandle = 0x%X", (uint32_t)sessionHandle));
                break;
            }

            if(OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData))
            {
                HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", dataMemTag));
                break;
            }

            if(HTTP_WRAPPER_REQ_STATE_INITED == lRequestData->state ||
               HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
            {
                HTTP_WRAP_LOG_ERROR(("not honoring the cancel request, req state = %d", lRequestData->state));
                break;
            }

            /* Get the client for this Request */
            lClnt = lRequestData->clnt;

            /* Get the pointer to the request from a pointer to the memory tag for request data */
            if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndRequest(lClnt,
                                                                  dataMemTag,
                                                                  &lRequest))
            {
                HTTP_WRAP_LOG_ERROR(("Unable to get request node, client = 0x%X, sessionHndl = 0x%X", lClnt, sessionHandle));
                break;
            }

            /* If there is no OFS OBJ_TAG for this request, nothing to cancel */
            if(HTTP_WRAPPER_INVALID_OFS_OBJ_TAG != lRequest->ofsObjTag)
            {
                lRequestData->state = HTTP_WRAPPER_REQ_STATE_CANCELLED;
                APIOfsObjectClose(lRequest->ofsObjTag);

                /** When cancel is called we are expecting some event from OFS.
                 * We are not re-setting the ofsObjTag here. We will be resetting
                 * lRequest->ofsObjTag during OFS callback. ofsObjTag is needed
                 * during OFS callback to get reference of the request. If we re-set
                 * here request instance willn't be found, and no cancel event
                 * will be given to clients.
                 */
                //lRequest->ofsObjTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;
                lStatus = HTTP_API_E_OK;
            }

        /*lint -save -e717 */
        }while(FALSE);
        /*lint -restore */

        if(NULL != lRequestData)
        {
            CMIMemoryUnlock(dataMemTag);
            lRequestData = NULL;
        }

        SYSTEMUTIL_THR_MutexUnlock(&gHttpWrapperOfsSessionsInfo.mutex);
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_ASYNC_DestroyQueue
 *  Description   : Unregisters a previously registered client.
 *                  Does the clean up for all the sessions associated with this
 *                  client and unregisters the callback that was registered.
 *
 *  Parameters    : HTTP_API_ASYNC_Handle_t *queueHandle
 *
 *  Changes       : None
 *  Returns       : SYSTEM_STATUS lStatus
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_ASYNC_DestroyQueue(HTTP_API_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_INTERNAL_ERROR;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    uint8_t lIndx = 0U;

    HTTP_WRAP_FN_ENTRY("HTTP_API_ASYNC_DestroyQueue");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&gHttpWrapperOfsSessionsInfo.mutex) )
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }
    else
    {
        do
        {
            if(FALSE == gHttpWrapperOfsSessionsInfo.isModuleInitialized)
            {
                HTTP_WRAP_LOG_ERROR(("OFS HTTP Wrapper module is not initialized"));
                break;
            }

            /* Get the client */
            if(SYSTEM_STATUS_OK != GetClientByClntHandle(queueHandle, &lClnt))
            {
                HTTP_WRAP_LOG_ERROR(("Invalid client queue handle 0x%X passed", queueHandle));
                break;
            }

            if(NULL != lClnt)
            {
                /* Release all sessions related to this client */
                for(lIndx = 0U; lIndx < HTTP_WRAPPER_MAX_OFS_REQUESTS; lIndx++)
                {
                    if(NULL != lClnt->request[lIndx].dataMemTag)
                    {
                        SessionDestroy(lClnt->request[lIndx].dataMemTag);
                    }
                }

                /* Now release the callback */
                for(lIndx = 0U; lIndx < HTTP_WRAPPER_MAX_OFS_CLIENTS; lIndx++)
                {
                    if(lClnt == gHttpWrapperOfsCbPool[lIndx].clnt)
                    {
                        /* Tell the call back to unregister from this client */
                        (gHttpWrapperOfsCbPool[lIndx].cb)(HTTP_WRAPPER_UNREGISTER_OFS_CB_CLIENT,
                                                          lClnt,
                                                          sizeof(HTTP_WRAPPER_OFS_CLIENT *));

                        /* Reset in the callback pool */
                        gHttpWrapperOfsCbPool[lIndx].clnt = NULL;
                        break;
                    }
                }

                /* This client slot is now free for future HTTP_API_ASYNC_CreateQueue */
                lClnt->queueHandle = NULL;
                lStatus = HTTP_API_E_OK;
            }

        /*lint -save -e717 */
        }while(FALSE);
        /*lint -restore */

        SYSTEMUTIL_THR_MutexUnlock(&gHttpWrapperOfsSessionsInfo.mutex);
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return (lStatus);
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_ASYNC_Term
 *  Description   : This is the opposite for HTTP_API_ASYNC_Init.
 *                  Not supported at this moment.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_OK - always
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_ASYNC_Term(void)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_ASYNC_Term");
    HTTP_WRAP_LOG_INFO(("HTTP_API_ASYNC_Term() - not supported as of now!!"));

    HTTP_WRAP_FN_EXIT(HTTP_API_E_OK);
    return HTTP_API_E_OK;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Perform
 *  Description   : After the write callback is given and the client allocates
 *                  the memory, this API is called from the client context to
 *                  perform the reading of the chunk.
 *
 *  Parameters    : IN : HTTP_API_Handle_t *handle
 *  Changes       :
 *  Returns       : HTTP_API_E_INTERNAL_ERROR - always
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_Perform(HTTP_API_Handle_t *handle)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_Perform");
    HTTP_WRAP_UNUSED_ARG(handle);

    HTTP_WRAP_LOG_ERROR(("HTTP_API_Perform() - not supported as of now!!"));

    HTTP_WRAP_FN_EXIT(HTTP_API_E_INTERNAL_ERROR);
    return HTTP_API_E_INTERNAL_ERROR;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Term
 *  Description   : Used to do the opposite of HTTP_API_Init().
 *                  This is not supported at present.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_OK - always
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_Term(void)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_Term");
    HTTP_WRAP_LOG_INFO(("HTTP_API_Term() - not supported as of now!!"));

    HTTP_WRAP_FN_EXIT(HTTP_API_E_OK);
    return HTTP_API_E_OK;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Reset
 *  Description   : This is to reset all the session details that were set.
 *                  Does not release the session object.
 *                  Does noting to the OFS session.
 *
 *
 *  Parameters    : HTTP_API_Handle_t *handle
 *  Changes       :
 *  Returns       : void
 *  !!!!!!!!!!!!!! This function needs to be revisited after state changes
 *  currently no client is using it, so not a problem as of now !!!!!!!!!!!!!!!! 
 ******************************************************************************/
void HTTP_API_Reset(HTTP_API_Handle_t *handle)
{
    MEMORY_TAG dataMemTag = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_API_Reset");

    if(HTTP_WRAPPER_REQ_HDL_INVALID == handle)
    {
        HTTP_WRAP_LOG_ERROR(("NULL HTTP session handle passed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&gHttpWrapperOfsSessionsInfo.mutex))
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }
    else
    {
        do
        {
            if(SYSTEM_STATUS_OK != GetDataTagByReqHdl(handle, &dataMemTag))
            {
                HTTP_WRAP_LOG_ERROR(("GetDataTagByReqHdl() failed for sessionHandle = 0x%X", (uint32_t)handle));
                break;
            }

            if((OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData)))
            {
                HTTP_WRAP_LOG_ERROR(("CMI memory lock failed for memTag = 0x%X", dataMemTag));
                break;
            }

            /* Reset everything related to this sessio info */
            lRequestData->bufSize = 0U;
            lRequestData->respBuf = NULL;
            lRequestData->httpWriteCb = NULL;

            if(NULL != lRequestData->url)
            {
                APIPseudoFree((void *)lRequestData->url);
                lRequestData->url = NULL;
            }

            /**
             * Note: we do not do anyting regarding OFS_OBJ_TAG of this session,
             * as it would only get initialized once all the above options are
             * given and HTTP_API_ASYNC_Perform() is done.
             */
        /*lint -save -e717 */
        }while(FALSE);
       /*lint -restore */

        /* Unlock only if locked */
        if(NULL != lRequestData)
        {
            CMIMemoryUnlock(dataMemTag);
            lRequestData = NULL;
        }

        SYSTEMUTIL_THR_MutexUnlock(&gHttpWrapperOfsSessionsInfo.mutex);
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_GetInfo
 *  Description   : Returns the requested HTTP Info.
 *
 *
 *  Parameters    : HTTP_API_Handle_t *handle
 *                  HTTP_API_Info_t info
 *                  ... based on "info", variable num of args are passed.
 *
 *
 *  Returns       : SYSTEM_STATUS lStatus
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t *handle,
                                        HTTP_API_Info_t info,
                                        ...)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_INTERNAL_ERROR;
    uint32_t *lUint = NULL;
    va_list arg;
    MEMORY_TAG dataMemTag = NULL;
    HTTP_WRAPPER_OFS_CLIENT *lClnt = NULL;
    HTTP_WRAPPER_OFS_REQUEST_DATA *lRequestData = NULL;
    HTTP_WRAPPER_OFS_REQUEST *lRequest = NULL;
    ULONG errorRespBufLen = 0;
    HTTP_WRAPPER_REQ_STATE state = HTTP_WRAPPER_REQ_STATE_INVALID;
    OBJ_TAG objTag = HTTP_WRAPPER_INVALID_OFS_OBJ_TAG;

    HTTP_WRAP_FN_ENTRY("HTTP_API_GetInfo");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&gHttpWrapperOfsSessionsInfo.mutex) )
    {
        HTTP_WRAP_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }
    else
    {
        do
        {
            if(SYSTEM_STATUS_OK != GetDataTagByReqHdl(handle, &dataMemTag))
            {
                HTTP_WRAP_LOG_ERROR(("GetDataTagByReqHdl() failed for sessionHandle = 0x%X", (uint32_t)handle));
                break;
            }

            if(OK != CMIMemoryLock(dataMemTag, (void **)&lRequestData))
            {
                HTTP_WRAP_LOG_ERROR(("CMI memory lock failed, memTag = 0x%X", handle));
                break;
            }

            HTTP_WRAP_LOG_INFO(("Requested info for sessionHndl = 0x%X, option = %u", (uint32_t)handle, info));

            lClnt = lRequestData->clnt;

            /** We should not allow get info when we are in the process of cancelling
             * If request has already been cancelled and in any other state,
             * it will fail naturallyin the below flow.
             */
            if(HTTP_WRAPPER_REQ_STATE_CANCELLED == lRequestData->state)
            {
                HTTP_WRAP_LOG_ERROR(("Cannot SetOpt Request - 0x%x is being Cancelled", handle));
                break;
            }

            if(SYSTEM_STATUS_OK != GetRequestNodeByClntAndRequest(lClnt,
                                                                  dataMemTag,
                                                                  &lRequest))
            {
                HTTP_WRAP_LOG_ERROR(("Unable to get request node, clnt = 0x%X, sessionHndl = 0x%X",
                                        (uint32_t)lClnt, (uint32_t)handle));
                break;
            }

            lStatus = HTTP_API_E_OK;

        /*lint -save -e717 */
        }while(FALSE);
        /*lint -restore */

        /*  Unlock the Wrapper Mutex here as the below OFS related calls  can be blocking for more than 2 seconds, leading to a dead lock */
        if(NULL != lRequest)
        {
            objTag = lRequest->ofsObjTag;
        }

        if(NULL != lRequestData)
        {
            state = lRequestData->state;
            errorRespBufLen = lRequestData->errorRespBufLen;

            CMIMemoryUnlock(dataMemTag);
            lRequestData = NULL;
        }

        SYSTEMUTIL_THR_MutexUnlock(&gHttpWrapperOfsSessionsInfo.mutex);

        if((HTTP_API_E_OK == lStatus) && (NULL != lRequest))
        {
            lStatus = HTTP_API_E_INTERNAL_ERROR;

            va_start(arg, info);

            switch(info)
            {
                /* length of the buffer that needs to be allocated for this chunk/object */
                case HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD:
                {
                    lUint = va_arg(arg, uint32_t *);

                    /* CQ01145315 */
                    if(HTTP_WRAPPER_REQ_STATE_ERR_RESP_RECVD == state)
                    {
                        *lUint = errorRespBufLen;
                        HTTP_WRAP_LOG_INFO(("Length of error object = %u bytes, OFS obj = 0x%X", *lUint, objTag));
                        lStatus = HTTP_API_E_OK;
                    }
                    else
                    {
                        if(SYSTEM_STATUS_OK == GetOfsObjectLen(objTag, lUint))
                        {
                            lStatus = HTTP_API_E_OK;
                            HTTP_WRAP_LOG_INFO(("objectLen = %u bytes, OFS obj = 0x%X", *lUint, objTag));
                        }
                    }

                    break;
                }

                /* Get the HTTP Response Code */
                case HTTP_API_INFO_RESPONSE_CODE:
                {
                    OFS_OBJ_PROPERTY lObjProp;
                    STATUS OfsStatus;

                    lUint = va_arg(arg, uint32_t *);

                    memset(&lObjProp, 0, sizeof(OFS_OBJ_PROPERTY));
                    lObjProp.type = OFS_HTTP_RESPONSE_CODE;

                    OfsStatus = APIOfsGetObjectProperty(objTag, &lObjProp);
                    if(OK == OfsStatus)
                    {
                        *lUint = lObjProp.property.response_code.response_code;
                        lStatus = HTTP_API_E_OK;
                        HTTP_WRAP_LOG_INFO(("HTTP response-code = %u, OFS obj = 0x%X", *lUint, objTag));
                    }

                    break;
                }

                default:
                {
                    lStatus = HTTP_API_E_OK;
                    HTTP_WRAP_LOG_INFO(("Option = %u is not supported as of now!!", info));
                    break;
                }

            }

            va_end(arg);
        }
    }

    HTTP_WRAP_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Escape
 *  Description   : Escape special chars that cannot be sent in a URL
 *
 *
 *  Parameters    : const char *url - String to be escaped
 *                  int length - length of the string passed
 *
 *
 *  Changes       : ULive01298857
 *  Returns       : char *lEscStr - Escaped string
 *  Note: returned string needs to be freed by calling HTTP_API_Free().
 ******************************************************************************/
char *HTTP_API_Escape(const char *url, int length)
{
    uint32_t lStrLen = 0U;
    uint32_t lEscStrLen = 0U;
    uint32_t lAllocLen = 0U;
    char *lEscStr = NULL;
    uint8_t lChar = 0U;    /* we need to treat the characters unsigned */

    HTTP_WRAP_FN_ENTRY("HTTP_API_Escape");

    /* If caller doesn't pass length, do strlen */
    lStrLen = (length ? (uint32_t)length : strlen(url));

    /** Allocate memory for escaped string. Will be making full use
     * of the buffer when each character in given string is escaped.
     */
    lAllocLen = (3 * lStrLen) + 1U;
    lEscStr = (char *)APIPseudoMalloc(lAllocLen);

    if(NULL != lEscStr)
    {
        memset((void *)lEscStr, 0x0, lAllocLen);

        while(lStrLen != 0U)
        {
            lChar = (uint8_t)(*url);

            /* null value inbetween string?? */
            if(0x0 == lChar)
            {
                break;
            }

            /* don't escape following chars, RFC3986 section-2.3 */
            if((lChar >= 'a' && lChar <= 'z') ||
               (lChar >= 'A' && lChar <= 'Z') ||
               (lChar >= '0' && lChar <= '9') ||
               (lChar == '~') || (lChar == '.') ||
               (lChar == '_') || (lChar == '-'))
            {
                lEscStr[lEscStrLen] = lChar;
                lEscStrLen++;
            }
            else
            {
                /* copy only 4bytes (NULL + 3byte escaped char */
                snprintf(&(lEscStr[lEscStrLen]), 4, "%%%02X", lChar);
                lEscStrLen += 3;
            }

            /* pointer management */
            url++;
            lStrLen--;
        }

        lEscStr[lEscStrLen] = '\0'; /* terminate it */
    }
    else
    {
        HTTP_WRAP_LOG_ERROR(("Memory allocation failed, length = %u", lAllocLen));
    }

    HTTP_WRAP_FN_EXIT(lEscStr);
    return lEscStr;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Unescape
 *  Description   : Unescape the escaped special chars from the string.
 *
 *  Parameters    : const char *url - string to unescape
 *                  int length - length of the string passed
 *  Changes       :
 *  Returns       : char *lStr - unescaped string
 *  Note: returned string needs to be freed by calling HTTP_API_Free().
 *
 ******************************************************************************/
char *HTTP_API_Unescape(const char *url, int length)
{
    uint32_t lLoopVar = 0U;
    uint32_t hex = 0U;
    uint32_t lEscStrLen = 0U;
    uint32_t lAllocLen = 0U;
    uint32_t lStrIndx = 0U;
    char *lStr = NULL;
    uint8_t in = 0U;

    HTTP_WRAP_FN_ENTRY("HTTP_API_Unescape");

    /* If caller doesn't pass length, do strlen */
    lEscStrLen = (length ? (uint32_t)length : strlen(url));

    /** Allocate memory for un-escaped string. Will be making full use
     * of the buffer when each character in given string is un-escaped.
     */
    lAllocLen = lEscStrLen + 1U;
    lStr = (char *)APIPseudoMalloc(lAllocLen);

    if(NULL != lStr)
    {
        memset((void *)lStr, 0x0, lAllocLen);

        for(lLoopVar = 0U; lLoopVar < lEscStrLen; lLoopVar++)
        {
            in = (uint8_t)*url;

            /* this is for two hexadecimal digits following a '%' */
            if(('%' == in) && ishex(url[1]) && ishex(url[2]))
            {
                uint8_t hexstr[3];

                hexstr[0] = (uint8_t)url[1];
                hexstr[1] = (uint8_t)url[2];
                hexstr[2] = 0;

                hex = (uint32_t)strtol((char *)hexstr, NULL, 16);

                in = (uint8_t)hex; /* this long is never bigger than 255 anyway */
                url += 2;
                lLoopVar += 2;
            }

            lStr[lStrIndx++] = in;
            url++;
        }

        lStr[lStrIndx] = 0; /* terminate it */
    }
    else
    {
        HTTP_WRAP_LOG_ERROR(("Memory allocation failed, length = %u", lAllocLen));
    }

    HTTP_WRAP_FN_EXIT(lStr);
    return lStr;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Free
 *  Description   : Free the memory allocated using APIPseudoMalloc().
 *
 *  Parameters    : char *ptr
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HTTP_API_Free(char *ptr)
{
    if(NULL != ptr)
    {
        APIPseudoFree(ptr);
        ptr = NULL;
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_GetDate
 *  Description   : Not supported at present
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : lTime
 *
 ******************************************************************************/
time_t HTTP_API_GetDate(const char *dateString, const time_t *tnow)
{
    time_t lTime = 0;

    HTTP_WRAP_FN_ENTRY("HTTP_API_GetDate");
    HTTP_WRAP_UNUSED_ARG(dateString);
    HTTP_WRAP_UNUSED_ARG(tnow);

    HTTP_WRAP_LOG_ERROR(("This functionality NOT SUPPORTED as of now!!"));

    HTTP_WRAP_FN_EXIT(lTime);
    return lTime;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_Strerror
 *  Description   : Not supported at present
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : NULL - always
 *
 ******************************************************************************/
const char *HTTP_API_Strerror(SYSTEM_STATUS errorNum)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_Strerror");
    HTTP_WRAP_UNUSED_ARG(errorNum);

    HTTP_WRAP_LOG_ERROR(("This functionality NOT SUPPORTED as of now!!"));

    HTTP_WRAP_FN_EXIT(NULL);
    return NULL;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_SlistAppend
 *  Description   : This function appends a specified string to a linked list
 *                  of strings. Existing list should be passed as the first
 *                  argument while the new list is returned from this function.
 *
 *  Parameters    : list - list to which new string gets appended
 *                  string - string to be appended
 *
 *  Changes       :
 *  Returns       : pointer - new list pointer after append has taken place
 *                  NULL - in-case of error
 *
 *  Note          : 1)this function duplicates the string passed, and stores it
 *                  internally. 2)It is the responsibility of caller to free the
 *                  list using HTTP_API_SlistFreeAll() after usage.
 ******************************************************************************/
HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list,
                                       const char *string)
{
    HTTP_API_Slist_t *lNewNode = NULL;
    HTTP_API_Slist_t *lLastNode = NULL;
    uint32_t lStrLen = 0U;
    uint8_t *lStrPtr = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_API_SlistAppend");

    do
    {
        /* sanity check */
        lStrLen = ((NULL != string) ? strlen(string) : 0U);
        if(0U == lStrLen)
        {
            HTTP_WRAP_LOG_ERROR(("Invalid string argument passed"));
            break;
        }

        /* Allocate the memory for string and copy it locally */
        lStrPtr = (uint8_t *)APIPseudoMalloc(lStrLen + 1U);
        if(NULL == lStrPtr)
        {
            HTTP_WRAP_LOG_ERROR(("Memory allocation failed while allocating string memory"));
            break;
        }

        memset((void *)lStrPtr, 0x0, (lStrLen + 1U));
        memcpy(lStrPtr, string, lStrLen);

        /* Allocate the memory for list node */
        lNewNode = (HTTP_API_Slist_t *)APIPseudoMalloc(sizeof(HTTP_API_Slist_t));
        if(NULL == lNewNode)
        {
            APIPseudoFree((void *)lStrPtr);
            HTTP_WRAP_LOG_ERROR(("Memory allocation failed while allocating for Slist node"));
            break;
        }

        lNewNode->data = (char *)lStrPtr;
        lNewNode->next = NULL;

        /* append the node to last of linked-list */
        if(NULL != list)
        {
            lLastNode = SlistGetLastNode(list);
            lLastNode->next = lNewNode;
        }
        else
        {
            /* if it is first node */
            list = lNewNode;
        }

    /*lint -save -e717 */
    }while(FALSE);
    /*lint -restore */

    HTTP_WRAP_FN_EXIT(list);
    return list;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_SlistFreeAll
 *  Description   : This function free(s)/deletes the linked list created using
 *                  HTTP_API_SlistAppend() function.
 *
 *  Parameters    : list - linked list to free
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{
    HTTP_API_Slist_t *lNextNode = NULL;
    HTTP_API_Slist_t *lCurrentNode = NULL;

    HTTP_WRAP_FN_ENTRY("HTTP_API_SlistFreeAll");

    if(NULL != list)
    {
        lCurrentNode = list;

        /* iterate through the loop */
        do
        {
            lNextNode = lCurrentNode->next;

            /* free the string data */
            if(NULL != lCurrentNode->data)
            {
                APIPseudoFree((void *)lCurrentNode->data);
                lCurrentNode->data = NULL;
            }

            /* free the node */
            APIPseudoFree((void *)lCurrentNode);
            lCurrentNode = lNextNode;

        }while(NULL != lNextNode);
    }
    else
    {
        HTTP_WRAP_LOG_INFO(("No linked list to delete"));
    }

    HTTP_WRAP_FN_EXIT(0);
    return;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_DefaultHeadersSet
 *  Description   : Not supported at present
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_INTERNAL_ERROR - always
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_DefaultHeadersSet(HTTP_API_Handle_t *handle)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_DefaultHeadersSet");
    HTTP_WRAP_UNUSED_ARG(handle);

    HTTP_WRAP_LOG_PRINT(("This functionality NOT SUPPORTED as of now!!"));

    HTTP_WRAP_FN_EXIT(HTTP_API_E_INTERNAL_ERROR);
    return HTTP_API_E_INTERNAL_ERROR;
}


/******************************************************************************
 *
 *  Function Name : HTTP_API_DefaultHeadersUnset
 *  Description   : Not supported at present
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : HTTP_API_E_INTERNAL_ERROR - always
 *
 ******************************************************************************/
SYSTEM_STATUS HTTP_API_DefaultHeadersUnset(HTTP_API_Handle_t *handle)
{
    HTTP_WRAP_FN_ENTRY("HTTP_API_DefaultHeadersUnset");
    HTTP_WRAP_UNUSED_ARG(handle);

    HTTP_WRAP_LOG_PRINT(("This functionality NOT SUPPORTED as of now!!"));

    HTTP_WRAP_FN_EXIT(HTTP_API_E_INTERNAL_ERROR);
    return HTTP_API_E_INTERNAL_ERROR;
}

