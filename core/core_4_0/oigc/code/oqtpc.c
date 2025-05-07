/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :Core 4.0
*  Task/Module Name    :Oig Client
*  File Name           :oqtpc.c
*  Author              :Prathima K
*  Originated          :
*
*  Description         :OQTP Client Interface Implementation
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifdef OQTP_USED
/*Ansi includes*/
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apioig.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "oqtpc.h"
#include "cmi_cmm.h"
#include "coredbg.h"
#include "rtc.h"
#include "oqtpint.h"
#include "oqtpport.h"

/*Data types*/

USHORT request_identifier = 1;

extern OQTP_SESSION_DETAILS oqtp_session_details[MAX_NUM_CONCURRENT_OQTP_REQUESTS];
extern USHORT f_concurrent_oqtp_requests;

/*Prototypes*/
static void GetOigRequestIdentifier(USHORT *request_id);

STATUS StoreOqtpRequestSessionDetail(USHORT *request_id,
                     UBYTE *response, ULONG *response_len,
                     void *request_tag, void *url_tag,
                     BOOLEAN synch,
                     OqtpResponseCBFuncPtr oqtpCBFuncPtr, STATUS *response_status);

/* External Fuction Prototype*/
extern int tfUnRegisterSocketCB(int sockDescr,int flags);

/*******************************************************************
 *
 *  Function Name : OQTPSendRequest
 *  Description   : sends the OIG request to OIG server
 *  Parameters    :
                i/p - request: request string(payload)
                i/p - request_len: request length
                i/p - response: pointing to response buffer
                      allocated by application
                i/p - response_len: buffer size
                0/p - request_id: unique request identifier
                i/p - server: url and port number of server to which request
                      to be sent
                i/p - synch - synchronous or asynchronous
                i/p - OigCBFuncPtr - call back function to be called
                        once the response is received from OIG server
 *  Changes       : Puts the request in the priority queue
 *  Returns       : status - OK- if successfull
 *                           NOT_OK- if failure
 *******************************************************************/
STATUS OQTPSendRequest(UBYTE * request, USHORT request_len,
                        UBYTE * response, ULONG *response_len,
                        USHORT * request_id, OIG_SERVER_CONFIG_INFO *server,
                        BOOLEAN synch, OqtpResponseCBFuncPtr oqtpCBFuncPtr)
{
    STATUS status = NOT_OK;
    STATUS resp_status;
    int url_len;
    MEMORY_TAG request_tag;
    MEMORY_TAG url_tag;
    UBYTE *p_request;
    UBYTE *p_url;
    USHORT timeout = 0;
    OQTP_PL_SEND_REQUEST_DATA payload;
    USHORT oqtp_req_id = 0;

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OQTPSendRequest", "request_len: %d protocol: %d response_len: %d\n ", \
                                                 request_len, server->protocol_type, *response_len));

    if(OqtpGetIPStatus() == OK)
    {
        if(f_concurrent_oqtp_requests < MAX_NUM_CONCURRENT_OQTP_REQUESTS)
        {
            url_len = strlen((char *)server->url);

            if(OqtpMemoryRequest (&request_tag, request_len) == OK)
            {
                if(OqtpMemoryLock(request_tag, (void **)&p_request) == OK)
                {
                    if(OqtpMemoryRequest(&url_tag, url_len+1) == OK)
                    {
                        if(OqtpMemoryLock(url_tag, (void **)&p_url) == OK)
                        {
                            memcpy((void *)p_request, (void *)request, (size_t)request_len);
                            memcpy((void *)p_url, (void *)server->url, url_len+1);

                            OqtpMemoryUnLock(request_tag);

                            OqtpMemoryUnLock(url_tag);

                            /*Get Unique request identifier */
                            GetOigRequestIdentifier(request_id);

                            /*store the oqtp request details */
                            if(StoreOqtpRequestSessionDetail(request_id, response, response_len,
                                                             request_tag, url_tag,
                                                              synch, oqtpCBFuncPtr,
                                                              &resp_status) == OK)
                            {
                                GetOqtpReqIdByClientReqId(*request_id, &oqtp_req_id);
                                payload.request_tag = request_tag;
                                /* core internal oqtp request identifier */
                                payload.request_id  = oqtp_req_id;
                                payload.request_len = request_len;
                                payload.response_buffer = response;
                                payload.response_len    = *response_len;
                                payload.url_tag = url_tag;
                                payload.server.protocol_type    = server->protocol_type;
                                payload.server.server_info  = server->server_info;

                                /*  post an even to oig task, to check if the request can be served*/
                                status = OqtpMessageQueuePost(OQTP_EV_SEND_OIG_REQUEST,&payload, sizeof(payload));

                                if((status == OK) && (synch == TRUE))
                                {
                                    timeout = (server->server_info.oqtp_config.timeout * server->server_info.oqtp_config.retries);
                                    if(OK != OqtpPendOnSemaphore(timeout))
                                    {
                                        status = OIG_RECV_TIMEDOUT;
                                    }
                                    else
                                    {
                                        status = resp_status;
                                    }
                                }
                            }
                        }
                        else
                        {
                            OqtpMemoryUnLock(request_tag);
                            OqtpMemoryRelease(&request_tag);
                            OqtpMemoryRelease(&url_tag);
                        }
                    }
                    else
                    {
                        OqtpMemoryUnLock(request_tag);
                        OqtpMemoryRelease(&request_tag);
                    }
                }
                else
                {
                    OqtpMemoryRelease(&request_tag);
                }
            }
            else
            {
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OQTPSendRequest", "ERR!!! - Memory Request Failed \n"));
            }
        }
        else
        {
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OQTPSendRequest", "ERR!!! - Request not allowed \n"));
        }
    }
    else
    {
        status = OIG_NETWORK_CONNECTIVITY_LOST;
    }
    return status;
}

 /*******************************************************************************
 *
 *  Function Name : OQTPCancelRequest
 *  Description   : cancels the request being made
 *  Parameters    : i/p -request_id-  identifies the oqtp request
 *  Changes       : None
 *  Returns       : OK - cancel request is success
 *                  NOT_OK - cancel request failed
 ******************************************************************************/
STATUS OQTPCancelRequest(USHORT request_id)
{
    STATUS status  = NOT_OK;
    OQTP_PL_SYNC_RETURN return_payload;
    ULONG return_event;

    if (OqtpMessageQueuePostSync(OQTP_EV_CANCEL_REQUEST, &request_id, sizeof(request_id),
         &return_event, &return_payload, sizeof(return_payload)) == OK )
    {
        status = return_payload.status;
    }

    return status;

}

 /*******************************************************************************
 *
 *  Function Name : StoreOqtpRequestSessionDetail
 *  Description   : stores oqtp request session data
 *  Parameters    :
                   request_id: request_identifier
                   request_tag: request memory_tag
                   response: pointing to response buffer
                              allocated by application
                   response_len: buffer size
                   synch - synchronous or asynchronous
                   OigCBFuncPtr - call back function to be called
                     once the response is received from OIG server

 *  Changes       :
 *  Returns       : OK - if registered successfully
 *                  NOT_OK - Not able to register
 ******************************************************************************/
STATUS StoreOqtpRequestSessionDetail(USHORT *request_id,
                                     UBYTE *response, ULONG *response_len,
                                     void *request_tag, void *url_tag,
                                     BOOLEAN synch,
                                     OqtpResponseCBFuncPtr oqtpCBFuncPtr, STATUS *resp_status)
{
    STATUS status = NOT_OK;
    USHORT i = 0;

    /* if  request id is 0 or CB function ptr is NULL, then return an error message */
    if((request_id == NULL) || (*request_id == 0) || (oqtpCBFuncPtr == NULL))
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StoreOqtpRequestSessionDetail", "ERR!!! - Invalid Arguments"));
    }
    else
    {
        for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
        {
            if(oqtp_session_details[i].state == OQTP_SESSION_UNUSED)
            {
                oqtp_session_details[i].state = OQTP_SESSION_USED;
                oqtp_session_details[i].request_id = *request_id;
                oqtp_session_details[i].response = response;
                oqtp_session_details[i].request_tag = request_tag;
                oqtp_session_details[i].url_tag = url_tag;
                oqtp_session_details[i].synch = synch;

                GetOqtpRequestIdentifier(&oqtp_session_details[i].oqtp_req_id);

                if(synch == FALSE)
                {
                    oqtp_session_details[i].oqtpCBFuncPtr = oqtpCBFuncPtr;
                }
                else
                {
                    oqtp_session_details[i].synchronous_resp.response_status = resp_status;
                    oqtp_session_details[i].synchronous_resp.response_len = response_len;
                }

                status = OK;
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StoreOqtpRequestSessionDetail", "OQTP Request Information Registered SuccessFully"));

                break;
            }
        }
    }
    return status;
}

 /*******************************************************************************
 *
 *  Function Name : GetOigRequestIdentifier
 *  Description   :This function returns unique request identifier
 *  Parameters    :Output - request_id
 *  Changes       :increments the request_identifier
 *  Returns       :Returns unique request identifier
 *
 ******************************************************************************/
static void GetOigRequestIdentifier(USHORT *request_id)
{
    /* Request message identifier used to
        track and match request/responses,
        value should be 0 - 32767 */
    if(request_identifier > 32767)
    {
        request_identifier = 1;
    }
    *request_id = request_identifier++;
}

#endif

