/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "msg_box_clients.h"
#include "msg_box_db.h"
#include "rnc_mt.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"

/** @brief The maximum number of messages supported.*/
#define RNC_MSGBOX_ILLEGAL_INDEX (-1)

#define RNC_MSGBOX_CLIENTS_Index2Handle(i) ((RNC_MSG_EVENT_LISTENER_H)(i))
#define RNC_MSGBOX_CLIENTS_Handle2Index(h) ((int)(h))

/** @brief TMC message table structure kept in MSGBOX. */
typedef struct RNC_MSGBOX_CLIENT_TAG
{
    uint32_t function_id;
    RNC_MSG_EVENT_LISTENER_CB cb;
    uint32_t prv_data;
}RNC_MSGBOX_CLIENT;

static RNC_MSGBOX_CLIENT client_list[RNC_MSGBOX_MAX_CLIENTS];

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void RNC_MSGBOX_CLIENTS_Dump (void);
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/

RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Init(void)
{
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_CLIENTS_Init");
    
    memset(client_list,0,sizeof(client_list));

    return RNC_MSG_STATUS_OK;
}

RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Term(void)
{
    RNC_MSGBOX_CLIENTS_Dump();
    
    /*TODO: do we need to free all clients or this is the clients responsibility?*/
    return RNC_MSG_STATUS_OK;
}

RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Register (uint32_t function_id,
                      RNC_MSG_EVENT_LISTENER_CB cb,
                      uint32_t prv_data,
                      RNC_MSG_EVENT_LISTENER_H *listener_h)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_LIST_FULL;
    int i;
    
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_CLIENTS_Register");

    *listener_h = RNC_MSG_EVENT_LISTENER_H_ILLEGAL;
    
    /*Find a free slot*/
    for(i=0;i<RNC_MSGBOX_MAX_CLIENTS;i++)
    {
        if(client_list[i].cb == RNC_MSG_EVENT_LISTENER_CB_NULL)
        {
            *listener_h = RNC_MSGBOX_CLIENTS_Index2Handle(i);
            DIAG_LOG_INFO(g_rnc_diag_handle, ("A new client was registered idx:%d, handle:%d, function_id:0x%04X(%d)!",
                              i,*listener_h,function_id,function_id));
            client_list[i].function_id = function_id;
            client_list[i].cb = cb;
            client_list[i].prv_data = prv_data;

            /* TBD is it OK? the client did not get the ID yet */
            RNC_MSGBOX_DB_GetImp()->notifyClientRegistered(function_id);
            status = RNC_MSG_STATUS_OK;

            break;
        }
    }
    
    /* TBD assert? */
    if( RNC_MSG_STATUS_OK != status )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("List of clients is full!  function_id:0x%04X(%d)!",
                                           function_id, function_id));
        status = RNC_MSG_STATUS_LIST_FULL;
    }

    RNC_MSGBOX_CLIENTS_Dump();
    
    return status;
}

RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Unregister (RNC_MSG_EVENT_LISTENER_H listener_h)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    RNC_MSGBOX_CLIENT    *pClient = NULL;
    int                    nClient = 0;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_CLIENTS_Unregister");

    E_SET(RNC_MSG_EVENT_LISTENER_H_ILLEGAL!=listener_h, status, RNC_MSG_STATUS_INVALID_HANDLE);
    nClient = RNC_MSGBOX_CLIENTS_Handle2Index(listener_h);
    E_SET(((nClient>=0)&&(nClient<RNC_MSGBOX_MAX_CLIENTS)), status, RNC_MSG_STATUS_INVALID_HANDLE);
    pClient = &client_list[ nClient ];
    E_SET(pClient->cb != RNC_MSG_EVENT_LISTENER_CB_NULL, status, RNC_MSG_STATUS_INVALID_HANDLE);
    /*Clean the client information*/
    pClient->function_id = 0u;
    pClient->cb = RNC_MSG_EVENT_LISTENER_CB_NULL;
    pClient->prv_data = 0u;
    
E_EXIT:
    RNC_MSGBOX_CLIENTS_Dump();
    return status;
}

RNC_MSG_STAT RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID (TMS_MSG_TARGET_ID function_id,
                                                          RNC_MSG_EVENT_TYPE event_type,
                                                          RNC_MSG_EVENT_PAYLOAD *event_payload,
                                                          RNC_MSG_H msg_h)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    int i;
    
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID");

    for(i=0;i<RNC_MSGBOX_MAX_CLIENTS;i++)
    {
        if(function_id == client_list[i].function_id)
        {
            if ( RNC_MSG_EVENT_LISTENER_CB_NULL != client_list[i].cb )
            {
                DIAG_LOG_INFO( g_rnc_diag_handle, ( "clientID=0x%08X functionID=0x%04X event %d msgH=0x%08X",
                                                    i,
                                                    function_id,
                                                    event_type,
                                                    msg_h));
                client_list[i].cb(function_id, msg_h, event_type, event_payload, client_list[i].prv_data);
            }
            status = RNC_MSG_STATUS_OK;
            break;
        }
    }

    return status;
}

static void RNC_MSGBOX_CLIENTS_Dump (void)
{
#if IS_DIAG_OUTPUT
    int i;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_CLIENTS_Dump");
    
    /*Clients dump*/
    DIAG_LOG_INFO(g_rnc_diag_handle, ("============  Client Table =========="));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("  Id|   Function id        CB          User data"));
    for( i = 0; i < RNC_MSGBOX_MAX_CLIENTS; i++ )
    {
        if( RNC_MSG_EVENT_LISTENER_CB_NULL != client_list[i].cb )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("%4d|  %5d[0x%04X]    0x%08x     0x%08x",
                                            i,
                                            client_list[i].function_id,
                                            client_list[i].function_id,
                                            client_list[i].cb,
                                            client_list[i].prv_data));
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("====================================="));
#endif
}

