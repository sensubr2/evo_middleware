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
#include "msg_box_db.h"
#include "msg_box_clients.h"
#define BG_TRACE false
#include "rnc_mt.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "msg_src.h"
#include "rnc_msg_common.h"

static bool is_enable = false;
static int  interface_status = 0;

typedef enum RNC_MSG_FUNC_tag
{
    FUNC_RNC_MSG_SERVER_RegisterEventListener,
    FUNC_RNC_MSG_SERVER_UnregisterEventListener,
    FUNC_RNC_MSG_SERVER_GetBodySize,
    FUNC_RNC_MSG_SERVER_CopyBodyToBuf,
    FUNC_RNC_MSG_SERVER_GetMessageId,
    FUNC_RNC_MSG_SERVER_RetrieveOldestMessage,
    FUNC_RNC_MSG_SERVER_FreeHandle,
    FUNC_RNC_MSG_SERVER_GetNumMessagesBy,
    FUNC_RNC_MSG_SERVER_GetMessageReadStatus,
    FUNC_RNC_MSG_SERVER_SetMessageReadStatus,
    FUNC_RNC_MSG_SERVER_RetrieveMessagesBy,
    FUNC_RNC_MSG_SERVER_GetMessageInitiation,
    FUNC_RNC_MSG_SERVER_RegisterForwarder,
    FUNC_RNC_MSG_SERVER_UnregisterForwarder,
    FUNC_RNC_MSG_SERVER_AddForwardedMessage,
    FUNC_RNC_MSG_SERVER_CreateTMSMessage,
    FUNC_RNC_MSG_SERVER_FreeTMSMessage,
    FUNC_RNC_MSG_Last
}RNC_MSG_FUNC;

typedef struct RNC_MSG_SERVER_DATA_tag
{
    RNC_MSG_FUNC    func;

    uint32_t        stam;
} RNC_MSG_SERVER_DATA;

typedef struct RNC_MSG_SERVER_RegisterEventListener_DATA_tag
{
    RNC_MSG_FUNC                func;

    uint32_t                    function_id;
    RNC_MSG_EVENT_LISTENER_CB   cb;
    uint32_t                    prv_data;
    RNC_MSG_EVENT_LISTENER_H*   p_listener_h;
} RNC_MSG_SERVER_RegisterEventListener_DATA;

typedef struct RNC_MSG_SERVER_UnregisterEventListener_DATA_tag
{
    RNC_MSG_FUNC                func;

    RNC_MSG_EVENT_LISTENER_H    listener_h;
} RNC_MSG_SERVER_UnregisterEventListener_DATA;

typedef struct RNC_MSG_SERVER_RegisterForwarder_DATA_tag
{
    RNC_MSG_FUNC                func;

    RNC_FORWARDER_CB            cb;
    RNC_MSG_FORWARDER_H*        p_listener_h;
} RNC_MSG_SERVER_RegisterForwarder_DATA;

typedef struct RNC_MSG_SERVER_UnregisterForwarder_DATA_tag
{
    RNC_MSG_FUNC            func;

    RNC_MSG_FORWARDER_H     listener_h;
} RNC_MSG_SERVER_UnregisterForwarder_DATA;

typedef struct RNC_MSG_SERVER_AddForwardedMsg_DATA_tag
{
    RNC_MSG_FUNC    func;

    char            *msg;
} RNC_MSG_SERVER_AddForwardedMsg_DATA;

typedef struct RNC_MSG_SERVER_CreateTMSMsg_DATA_tag
{
    RNC_MSG_FUNC            func;

    uint32_t                destinationDeviceId;
    TMS_MSG_TARGET_ID       function_id;
    int                     payload_size;
    uint8_t*                p_payload;
    char**                  pp_message;
} RNC_MSG_SERVER_CreateTMSMsg_DATA;

typedef struct RNC_MSG_SERVER_FreeTMSMsg_DATA_tag
{
    RNC_MSG_FUNC        func;

    char*               p_message;
} RNC_MSG_SERVER_FreeTMSMsg_DATA;

typedef struct RNC_MSG_SERVER_GetBodySize_DATA_tag
{
    RNC_MSG_FUNC    func;

    RNC_MSG_H       msg_h;
    uint32_t*       p_body_size;
} RNC_MSG_SERVER_GetBodySize_DATA;

typedef struct RNC_MSG_SERVER_CopyBodyToBuf_DATA_tag
{
    RNC_MSG_FUNC    func;

    RNC_MSG_H       msg_h;
    int*            p_size;
    uint8_t*        p_buffer;
} RNC_MSG_SERVER_CopyBodyToBuf_DATA;

typedef struct RNC_MSG_SERVER_GetMessageId_DATA_tag
{
    RNC_MSG_FUNC    func;

    RNC_MSG_H       msg_h;
    uint32_t*       p_msg_id;
} RNC_MSG_SERVER_GetMessageId_DATA;

typedef struct RNC_MSG_SERVER_RetrieveOldestMessage_DATA_tag
{
    RNC_MSG_FUNC    func;

    uint32_t        function_id;
    RNC_MSG_H*      p_msg_h;
} RNC_MSG_SERVER_RetrieveOldestMessage_DATA;

typedef struct RNC_MSG_SERVER_FreeHandle_DATA_tag
{
    RNC_MSG_FUNC    func;

    RNC_MSG_H       msg_h;
} RNC_MSG_SERVER_FreeHandle_DATA;

typedef struct RNC_MSG_SERVER_GetNumMessagesBy_DATA_tag
{
    RNC_MSG_FUNC    func;

    uint32_t        function_id;
    uint32_t        *p_nb_msg;
} RNC_MSG_SERVER_GetNumMessagesBy_DATA;

typedef struct RNC_MSG_SERVER_MessageReadStatus_DATA_tag
{
    RNC_MSG_FUNC        func;

    RNC_MSG_H           msg_h;
    bool                read_status;
} RNC_MSG_SERVER_MessageReadStatus_DATA;

typedef struct RNC_MSG_SERVER_RetrieveMessagesBy_DATA_tag
{
    RNC_MSG_FUNC        func;

    uint32_t            function_id;
    uint32_t            *p_msg_list;
    uint32_t            *p_msg_nb;
    uint32_t            from;
} RNC_MSG_SERVER_RetrieveMessagesBy_DATA;

typedef struct RNC_MSG_SERVER_MessageInitiation_DATA_tag
{
    RNC_MSG_FUNC            func;

    RNC_MSG_H               msg_h;
    SYSTEMTIME_TIMEDATE     initiation;
} RNC_MSG_SERVER_MessageInitiation_DATA;

static SYSTEM_STATUS RNC_MSG_ServerCB( void *data );

/* ==============================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_Control (bool activate)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_Control");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Local client %s(%d)",( true == activate )?"Init":"Terminate",interface_status));
    if( true == activate )
    {
        interface_status++;
        if( 1 == interface_status )
        {
            is_enable = ( 0u != RNC_UTILS_RncEnable() );
        }
    }
    else
    {
        interface_status--;
        if( 0 > interface_status )
        {
            status = RNC_MSG_STATUS_FAILURE;
            interface_status = 0;
        }
    }
    if( IS_OK(status) )
    {
        status = ( is_enable && (!RNC_UTILS_IsZombie()) ) ? RNC_MSG_STATUS_OK : RNC_MSG_STATUS_NOT_SUPPORTED;
    }

    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_RegisterEventListener (uint32_t function_id,
                                                RNC_MSG_EVENT_LISTENER_CB cb,
                                                uint32_t prv_data,
                                                const RNC_MSG_EVENT_LISTENER_H *listener_h)
{
    RNC_MSG_STAT                                status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_RegisterEventListener_DATA   data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RegisterEventListener");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_RegisterEventListener;
    data.function_id = function_id;
    data.cb = cb;
    data.prv_data = prv_data;
    data.p_listener_h = (RNC_MSG_EVENT_LISTENER_H*)listener_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
    RNC_MSG_STAT                                status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_UnregisterEventListener_DATA data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_UnregisterEventListener");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_UnregisterEventListener;
    data.listener_h = listener_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetBodySize (RNC_MSG_H msg_h, const uint32_t *body_size)
{
    RNC_MSG_STAT                    status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_GetBodySize_DATA data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetBodySize");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    E_SET( ( RNC_MSG_H_ILLEGAL != msg_h ), status, RNC_MSG_STATUS_INVALID_HANDLE );
    data.func = FUNC_RNC_MSG_SERVER_GetBodySize;
    data.msg_h = msg_h;
    data.p_body_size = (uint32_t*)body_size;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_CopyBodyToBuf (RNC_MSG_H msg_h, const int *size, const uint8_t *buffer)
{
    RNC_MSG_STAT                        status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_CopyBodyToBuf_DATA   data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_CopyBodyToBuf");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    E_SET( ( RNC_MSG_H_ILLEGAL != msg_h ), status, RNC_MSG_STATUS_INVALID_HANDLE );
    data.func = FUNC_RNC_MSG_SERVER_CopyBodyToBuf;
    data.msg_h = msg_h;
    data.p_size = (int*)size;
    data.p_buffer = (uint8_t*)buffer;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetMessageId(RNC_MSG_H msg_h, const uint32_t *msg_id)
{
    RNC_MSG_STAT                        status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_GetMessageId_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetMessageId");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    E_SET( ( RNC_MSG_H_ILLEGAL != msg_h ), status, RNC_MSG_STATUS_INVALID_HANDLE );
    data.func = FUNC_RNC_MSG_SERVER_GetMessageId;
    data.msg_h = msg_h;
    data.p_msg_id = (uint32_t*)msg_id;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_RetrieveOldestMessage (TMS_MSG_TARGET_ID function_id, const RNC_MSG_H *msg_h)
{
    RNC_MSG_STAT                                status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_RetrieveOldestMessage_DATA   data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RetrieveOldestMessage");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_RetrieveOldestMessage;
    data.function_id = function_id;
    data.p_msg_h = (RNC_MSG_H*)msg_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_FreeHandle(RNC_MSG_H msg_h)
{
    RNC_MSG_STAT                    status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_FreeHandle_DATA  data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_FreeHandle");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    E_SET_WARN( ( RNC_MSG_H_ILLEGAL != msg_h ), status, RNC_MSG_STATUS_INVALID_HANDLE );
    data.func = FUNC_RNC_MSG_SERVER_FreeHandle;
    data.msg_h = msg_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED_IW(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs)
{
    RNC_MSG_STAT                              status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_GetNumMessagesBy_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetNumMessagesBy");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_GetNumMessagesBy;
    data.function_id = function_id;
    data.p_nb_msg = num_msgs;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetMessageReadStatus(RNC_MSG_H msg_h, bool *p_read_status)
{
    RNC_MSG_STAT                              status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_MessageReadStatus_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetMessageReadStatus");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_GetMessageReadStatus;
    data.msg_h = msg_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );
    if( IS_OK(status) )
    {
        *p_read_status = data.read_status;
    }

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status)
{
    RNC_MSG_STAT                                  status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_MessageReadStatus_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_SetMessageReadStatus");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_SetMessageReadStatus;
    data.msg_h = msg_h;
    data.read_status = read_status;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id,
                                            RNC_MSG_H *msg_list,
                                            uint32_t *num_msgs,
                                            uint32_t from)
{
    RNC_MSG_STAT                              status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_RetrieveMessagesBy_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RetrieveMessagesBy");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_RetrieveMessagesBy;
    data.function_id = function_id;
    data.p_msg_list = msg_list;
    data.p_msg_nb = num_msgs;
    data.from = from;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetMessageInitiation(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date)
{
    RNC_MSG_STAT                              status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_MessageInitiation_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetMessageInitiation");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_GetMessageInitiation;
    data.msg_h = msg_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );
    if( IS_OK(status) )
    {
        *date = data.initiation;
    }

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_RegisterForwarder(RNC_FORWARDER_CB cb,
                                            RNC_MSG_FORWARDER_H *listener_h)
{
    RNC_MSG_STAT                            status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_RegisterForwarder_DATA   data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RegisterForwarder");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()) && RNC_UTILS_GetForwarderEnable(), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_RegisterForwarder;
    data.cb = cb;
    data.p_listener_h = (RNC_MSG_EVENT_LISTENER_H*)listener_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);

    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h)
{
    RNC_MSG_STAT                            status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_UnregisterForwarder_DATA data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_UnregisterForwarder");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()) && RNC_UTILS_GetForwarderEnable(), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_UnregisterForwarder;
    data.listener_h = listener_h;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);

    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_AddForwardedMessage(char* msg)
{
    RNC_MSG_STAT                        status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_AddForwardedMsg_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_AddForwardedMessage");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()) && RNC_UTILS_GetForwardRecipientEnable(), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
#if PRINT_FORWARD_MSGS
    RNC_UTILS_DumpBuffer( "forwarded XML message", (uint8_t*)msg, (uint32_t)strlen(msg) );
#endif
    data.func = FUNC_RNC_MSG_SERVER_AddForwardedMessage;
    data.msg = msg;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);

    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_CreateTMSMessage(uint32_t destinationDeviceId, TMS_MSG_TARGET_ID function_id, int size, uint8_t *payload, char **message)
{
    RNC_MSG_STAT                        status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_CreateTMSMsg_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_CreateTMSMessage");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_CreateTMSMessage;
    data.destinationDeviceId = destinationDeviceId;
    data.function_id = function_id;
    data.payload_size = size;
    data.p_payload = payload;
    data.pp_message = message;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);

    return status;
}

RNC_MSG_STAT RNC_MSG_SERVER_FreeTMSMessage(char *message)
{
    RNC_MSG_STAT                    status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_FreeTMSMsg_DATA    data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_FreeTMSMessage");

    E_SET( is_enable && (!RNC_UTILS_IsZombie()), status, RNC_MSG_STATUS_NOT_SUPPORTED );
    E_SET( ( 0 < interface_status ), status, RNC_MSG_STATUS_FAILURE );
    data.func = FUNC_RNC_MSG_SERVER_FreeTMSMessage;
    data.p_message = message;
    status = RNC_MT_Deasnychronize( RNC_MSG_ServerCB, &data );

E_EXIT:
    LOG_F_ENDED(status);

    return status;
}

static SYSTEM_STATUS RNC_MSG_ServerCB( void *data )
{
    RNC_MSG_STAT            status = RNC_MSG_STATUS_OK;
    RNC_MSG_SERVER_DATA*    pD = (RNC_MSG_SERVER_DATA*)data;
    DIAG_DECLARE_FUNCTION("RNC_MSG_ServerCB");

    switch( pD->func )
    {
    case FUNC_RNC_MSG_SERVER_RegisterEventListener:
        {
            RNC_MSG_SERVER_RegisterEventListener_DATA*  p = (RNC_MSG_SERVER_RegisterEventListener_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_RegisterEventListener"));
            status = RNC_MSGBOX_CLIENTS_Register( p->function_id, p->cb, p->prv_data, p->p_listener_h );
        }
        break;
    case FUNC_RNC_MSG_SERVER_UnregisterEventListener:
        {
            RNC_MSG_SERVER_UnregisterEventListener_DATA*  p = (RNC_MSG_SERVER_UnregisterEventListener_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_UnregisterEventListener"));
            status = RNC_MSGBOX_CLIENTS_Unregister( p->listener_h );
        }
        break;
    case FUNC_RNC_MSG_SERVER_GetBodySize:
        {
            RNC_MSG_SERVER_GetBodySize_DATA*  p = (RNC_MSG_SERVER_GetBodySize_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_GetBodySize"));
            status = RNC_MSGBOX_DB_GetImp()->getBodySize( p->msg_h, p->p_body_size );
        }
        break;
    case FUNC_RNC_MSG_SERVER_CopyBodyToBuf:
        {
            RNC_MSG_SERVER_CopyBodyToBuf_DATA*  p = (RNC_MSG_SERVER_CopyBodyToBuf_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_CopyBodyToBuf"));
            status = RNC_MSGBOX_DB_GetImp()->copyBodyToBuf( p->msg_h, p->p_size, p->p_buffer );
        }
        break;
    case FUNC_RNC_MSG_SERVER_GetMessageId:
        {
            RNC_MSG_SERVER_GetMessageId_DATA*  p = (RNC_MSG_SERVER_GetMessageId_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_GetMessageId"));
            status = RNC_MSGBOX_DB_GetImp()->getMessageId( p->msg_h, p->p_msg_id );
        }
        break;
    case FUNC_RNC_MSG_SERVER_RetrieveOldestMessage:
        {
            RNC_MSG_SERVER_RetrieveOldestMessage_DATA*  p = (RNC_MSG_SERVER_RetrieveOldestMessage_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_RetrieveOldestMessage"));
            status = RNC_MSGBOX_DB_GetImp()->retriveOldestMessage( p->function_id, p->p_msg_h );
        }
        break;
    case FUNC_RNC_MSG_SERVER_FreeHandle:
        {
            RNC_MSG_SERVER_FreeHandle_DATA*  p = (RNC_MSG_SERVER_FreeHandle_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call RNC_MSG_SERVER_FreeHandle"));
            status = RNC_MSGBOX_DB_GetImp()->freeHandle( p->msg_h );
        }
        break;

    case FUNC_RNC_MSG_SERVER_GetNumMessagesBy:
        {
            RNC_MSG_SERVER_GetNumMessagesBy_DATA*    p = (RNC_MSG_SERVER_GetNumMessagesBy_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_GetNumMessagesBy"));
            status = RNC_MSGBOX_DB_GetImp()->getNumMessagesBy( p->function_id, p->p_nb_msg );
        }
        break;

    case FUNC_RNC_MSG_SERVER_GetMessageReadStatus:
        {
            RNC_MSG_SERVER_MessageReadStatus_DATA*    p = (RNC_MSG_SERVER_MessageReadStatus_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_GetMessageReadStatus"));
            status = RNC_MSGBOX_DB_GetImp()->getMessageReadStatus( p->msg_h, &p->read_status );
        }
        break;

    case FUNC_RNC_MSG_SERVER_SetMessageReadStatus:
        {
            RNC_MSG_SERVER_MessageReadStatus_DATA*    p = (RNC_MSG_SERVER_MessageReadStatus_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_SetMessageReadStatus"));
            status = RNC_MSGBOX_DB_GetImp()->setMessageReadStatus( p->msg_h, p->read_status );
        }
        break;

    case FUNC_RNC_MSG_SERVER_RetrieveMessagesBy:
        {
            RNC_MSG_SERVER_RetrieveMessagesBy_DATA*    p = (RNC_MSG_SERVER_RetrieveMessagesBy_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_RetrieveMessagesBy"));
            status = RNC_MSGBOX_DB_GetImp()->retrieveMessagesBy( p->function_id, p->p_msg_list, p->p_msg_nb, p->from );
        }
        break;

    case FUNC_RNC_MSG_SERVER_GetMessageInitiation:
        {
            RNC_MSG_SERVER_MessageInitiation_DATA*    p = (RNC_MSG_SERVER_MessageInitiation_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_GetMessageInitiation"));
            status = RNC_MSGBOX_DB_GetImp()->getMessageInitiation( p->msg_h, &p->initiation );
        }
        break;
    case FUNC_RNC_MSG_SERVER_RegisterForwarder:
        {
            RNC_MSG_SERVER_RegisterForwarder_DATA*    p = (RNC_MSG_SERVER_RegisterForwarder_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_RegisterForwarder"));
            status = RNC_MSGBOX_RegisterForwarder( p->cb, p->p_listener_h );
        }
        break;
    case FUNC_RNC_MSG_SERVER_UnregisterForwarder:
        {
            RNC_MSG_SERVER_UnregisterForwarder_DATA*    p = (RNC_MSG_SERVER_UnregisterForwarder_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_UnregisterForwarder"));
            status = RNC_MSGBOX_UnregisterForwarder( p->listener_h );
        }
        break;
    case FUNC_RNC_MSG_SERVER_AddForwardedMessage:
        {
            RNC_MSG_SERVER_AddForwardedMsg_DATA*    p = (RNC_MSG_SERVER_AddForwardedMsg_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_AddForwardedMessage"));
            RNC_MSGSRC_AddForwardedMsg( p->msg );
        }
        break;
    case FUNC_RNC_MSG_SERVER_CreateTMSMessage:
        {
            RNC_MSG_SERVER_CreateTMSMsg_DATA*    p = (RNC_MSG_SERVER_CreateTMSMsg_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_CreateTMSMessage"));
            status = RNC_MSGSRC_CreateTMSMessage( p->destinationDeviceId, p->function_id, p->payload_size, p->p_payload, p->pp_message );
        }
        break;
    case FUNC_RNC_MSG_SERVER_FreeTMSMessage:
        {
            RNC_MSG_SERVER_FreeTMSMsg_DATA*    p = (RNC_MSG_SERVER_FreeTMSMsg_DATA*)data;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Call FUNC_RNC_MSG_SERVER_FreeTMSMessage"));
            /* Only if local client... */
            RNC_UTILS_CheckFreeSetNull( (void**)&p->p_message );
        }
        break;

    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Call undefined function! %u", pD->func));
        status = RNC_MSG_STATUS_FAILURE;
        break;
    }
    return status;
}

