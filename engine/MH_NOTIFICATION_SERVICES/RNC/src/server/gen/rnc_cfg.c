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

#include "rnc_cfg.h"
#include "rnc_mt.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"
#include "msg_src.h"
#include "rnc_cfg_common.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#define RNC_CFG_EXT_PORT_LISTENERS 2
typedef struct RNC_CFG_EXT_PORT_LISTENER_TAG
{
    RNC_CFG_EXT_PORT_LISTENER_CB    cb;
    uint32_t                        prv_data;
}RNC_CFG_EXT_PORT_LISTENER;

#define RNC_CFG_NOTIFY_LISTENERS 2
typedef struct RNC_CFG_NOTIFY_LISTENER_TAG
{
    RNC_CFG_LISTENER_CB    cb;
    uint32_t            prv_data;
}RNC_CFG_NOTIFY_LISTENER;

typedef struct RNC_CFG_TAG
{
    bool                        is_enable;
    bool                        is_port_mapping_configured;
    uint16_t                    ext_port;
    RNC_CFG_EXT_PORT_LISTENER   ext_port_listeners_list[ RNC_CFG_EXT_PORT_LISTENERS ];
    RNC_CFG_NOTIFY_LISTENER     notify_listeners_list[RNC_CFG_NOTIFY_LISTENERS];
}RNC_CFG;

/*reference to RNC_CFG class (=singleton) will be allocated during the initialization*/
static RNC_CFG *this = NULL;

/*===========================================================================*/
/*         Private functions                                                 */
/*===========================================================================*/
static RNC_CFG_STAT rnc_cfg_Control (bool activate);
static RNC_CFG_STAT rnc_cfg_Create (void);
static RNC_CFG_STAT rnc_cfg_Destroy (void);
static RNC_CFG_STAT rnc_cfg_Status(SYSTEM_STATUS s);

static RNC_CFG_EXT_PORT_LISTENER_H rnc_cfg_GetClientHandle(int client_index);
static int rnc_cfg_GetClientIndex(RNC_CFG_EXT_PORT_LISTENER_H listener_h);
static RNC_CFG_STAT rnc_cfg_AddExtPortListener(RNC_CFG_EXT_PORT_LISTENER_H *listener_h,
                                              RNC_CFG_EXT_PORT_LISTENER_CB cb,
                                              uint32_t prv_data);
static RNC_CFG_STAT rnc_cfg_RemoveExtPortListener(RNC_CFG_EXT_PORT_LISTENER_H listener_h);

static RNC_CFG_LISTENER_H rnc_cfg_GetNotifyClientHandle(int notify_client_index);
static int rnc_cfg_GetNotifyClientIndex(RNC_CFG_LISTENER_H listener_h);
static RNC_CFG_STAT rnc_cfg_AddNotifyListener(RNC_CFG_LISTENER_H *listener_h,
                                              RNC_CFG_LISTENER_CB cb,
                                              uint32_t prv_data );
static RNC_CFG_STAT rnc_cfg_RemoveNotifyListener(RNC_CFG_LISTENER_H listener_h);

/*===========================================================================*/
/*         Implementation                                                    */
/*===========================================================================*/

static RNC_CFG_STAT rnc_cfg_Control (bool activate)
{
    static int interface_status = 0;
    RNC_MSG_STAT status = RNC_CFG_STATUS_OK;
    bool is_enable = true;
    DIAG_DECLARE_FUNCTION("rnc_cfg_Control");

    if(activate == true)
    {
        interface_status ++;
        if(interface_status == 1)
        {
            status = rnc_cfg_Create();
        }
        is_enable = this->is_enable;
    }
    else
    {
        E_SET((interface_status>0), status, RNC_CFG_STATUS_FAILURE);
        is_enable = this->is_enable;
        interface_status --;
        if(interface_status == 0)
        {
            status = rnc_cfg_Destroy();
        }
    }
    if( IS_OK(status) )
    {
        status = ( is_enable && (!RNC_UTILS_IsZombie()) ) ? RNC_CFG_STATUS_OK : RNC_CFG_STATUS_NOT_SUPPORTED;
    }
E_EXIT:
    return status;
}

/*=========================================================================*/
static RNC_CFG_STAT rnc_cfg_Create (void)
{
    static RNC_CFG        rnc_cfg;
    SYSTEM_STATUS         status = RNC_CFG_STATUS_OK;
    int                   i;

    DIAG_DECLARE_FUNCTION("rnc_cfg_Create");

    /*Initialized the reference*/
    this = &rnc_cfg;
    this->is_port_mapping_configured = false;
    this->ext_port = 0u;
    for( i = 0; i < RNC_CFG_EXT_PORT_LISTENERS; i++ )
    {
        this->ext_port_listeners_list[ i ].cb = RNC_CFG_EXT_PORT_LISTENER_CB_NULL;
        this->ext_port_listeners_list[ i ].prv_data = 0u;
    }

    for( i = 0; i < RNC_CFG_NOTIFY_LISTENERS; i++ )
    {
        this->notify_listeners_list[ i ].cb = RNC_CFG_LISTENER_CB_NULL;
        this->notify_listeners_list[ i ].prv_data = 0u;
    }

    this->is_enable = ( 0u != RNC_UTILS_RncEnable() );

    return status;
}

 /*=========================================================================*/
static RNC_CFG_STAT rnc_cfg_Destroy (void)
{
    this = (RNC_CFG *)NULL;

    return RNC_CFG_STATUS_OK;
}

/*=========================================================================*/
static RNC_CFG_STAT rnc_cfg_Status(SYSTEM_STATUS s)
{
    RNC_CFG_STAT stat;
    DIAG_DECLARE_FUNCTION("rnc_cfg_Status");

    if( RNC_COMP_ID != SYSTEM_STATUS_GET_COMP_ID(s) )
    {
        stat = ( IS_OK(s) ) ? RNC_CFG_STATUS_OK : RNC_CFG_STATUS_FAILURE;
    }
    else
    {
        if( RNC_CFG_IF_ID == SYSTEM_STATUS_GET_IF_ID(s) )
        {
            stat = s;
        }
        else
        {
            switch( s )
            {
            case RNC_MSG_STATUS_OK:
                stat = RNC_CFG_STATUS_OK;
                break;
            case RNC_MSG_STATUS_NOT_SUPPORTED:
                stat = RNC_CFG_STATUS_NOT_SUPPORTED;
                break;
            case RNC_MSG_STATUS_LIST_FULL:
                stat = RNC_CFG_STATUS_LIST_FULL;
                break;
            case RNC_MSG_STATUS_FAILURE:
            case RNC_MSG_STATUS_INVALID_HANDLE:
            case RNC_MSG_STATUS_BUFFER_TOO_SMALL:
            case RNC_MSG_STATUS_IPC_FAILURE:
            default:
                stat = RNC_CFG_STATUS_FAILURE;
                break;
            }
        }
    }

    LOG_BG(("convert 0x%08X to 0x%08X", s, stat));
    return (RNC_CFG_STAT)stat;
}

/*=========================================================================*/
static RNC_CFG_EXT_PORT_LISTENER_H rnc_cfg_GetClientHandle(int client_index)
{
    return (RNC_CFG_EXT_PORT_LISTENER_H)client_index;
}

/*=========================================================================*/
static int rnc_cfg_GetClientIndex(RNC_CFG_EXT_PORT_LISTENER_H listener_h)
{
    return (int)listener_h;
}

/*=========================================================================*/
static RNC_CFG_STAT rnc_cfg_AddExtPortListener(RNC_CFG_EXT_PORT_LISTENER_H *listener_h,
                                      RNC_CFG_EXT_PORT_LISTENER_CB cb,
                                      uint32_t prv_data )
{
    RNC_CFG_STAT    status = RNC_CFG_STATUS_OK;
    int                i;
    DIAG_DECLARE_FUNCTION("rnc_cfg_AddExtPortListener");

    *listener_h = RNC_CFG_EXT_PORT_LISTENER_H_ILLEGAL;

    /* Find a free slot */
    for( i = 0; i < RNC_CFG_EXT_PORT_LISTENERS; i++ )
    {
        if( RNC_CFG_EXT_PORT_LISTENER_CB_NULL == this->ext_port_listeners_list[ i ].cb )
        {
            *listener_h = rnc_cfg_GetClientHandle( i );
            break;
        }
    }

    /* If found free slot */
    E_SET(RNC_CFG_EXT_PORT_LISTENER_H_ILLEGAL!=(*listener_h), status, RNC_CFG_STATUS_LIST_FULL);

    this->ext_port_listeners_list[ i ].cb = cb;
    this->ext_port_listeners_list[ i ].prv_data = prv_data;

E_EXIT:
    return status;
}

/*=========================================================================*/
static RNC_CFG_STAT rnc_cfg_RemoveExtPortListener(RNC_CFG_EXT_PORT_LISTENER_H listener_h)
{
    RNC_MSG_STAT    status = RNC_CFG_STATUS_OK;
    int                i = rnc_cfg_GetClientIndex( listener_h );
    DIAG_DECLARE_FUNCTION("RNC_CFG_RemoveExtPortListener");

    E_AB_SET(RNC_CFG_EXT_PORT_LISTENER_CB_NULL!=this->ext_port_listeners_list[ i ].cb, status, RNC_CFG_STATUS_FAILURE);

    /*Clean the client information*/
    this->ext_port_listeners_list[ i ].cb = RNC_CFG_EXT_PORT_LISTENER_CB_NULL;
    this->ext_port_listeners_list[ i ].prv_data = 0u;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return status;
}

/*=========================================================================*/
RNC_CFG_STAT RNC_CFG_Init (void)
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_Init");

    status = rnc_cfg_Control(true); E_AB(status);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(status);
    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_Term(void)
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_Term");

    status = rnc_cfg_Control(false); E_AB(status);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(status);
    return  rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetCpeId(uint32_t cpe_id)
{
    SYSTEM_STATUS   status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetCpeId");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = RNC_MSGSRC_SetCpeId( cpe_id );E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetCpeIdStr(char* cpe_id_str)
{
    SYSTEM_STATUS   status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetCpeIdStr");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(NULL!=cpe_id_str, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = RNC_MSGSRC_SetCpeIdStr( cpe_id_str );E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetExternalPort(int* is_port_mapping_configured, uint16_t* ext_port)
{
    SYSTEM_STATUS        status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_GetExternalPort");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    if( !RNC_UTILS_GetPortMappingEnable() )
    {
        DIAG_LOG_WARN(g_rnc_diag_handle, ("Port mapping disabled."));
        status = RNC_CFG_STATUS_NOT_SUPPORTED;
        E_GO;
    }

    *is_port_mapping_configured = this->is_port_mapping_configured;
    if( true == this->is_port_mapping_configured )
    {
        *ext_port = this->ext_port;
    }

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_RegisterExternalPortChangedListener(RNC_CFG_EXT_PORT_LISTENER_CB cb,
                                                         uint32_t prv_data,
                                                         RNC_CFG_EXT_PORT_LISTENER_H *listener_h)
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_RegisterExternalPortChangedListener");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = rnc_cfg_AddExtPortListener( listener_h, cb, prv_data );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_UnregisterExternalPortChangedListener(RNC_CFG_EXT_PORT_LISTENER_H listener_h)
{
    SYSTEM_STATUS        status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_UnregisterExternalPortChangedListener");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = rnc_cfg_RemoveExtPortListener( listener_h );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
void RNC_CFG_Notify(RNC_ADPTR_NFY nfy)
{
    uint16_t            new_ext_port;
    /* For fixing Warning Type - [-Wpointer-to-int-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
    uintptr_t            data = ((uintptr_t)nfy.val);
    #else
    uint32_t            data = ((uint32_t)nfy.val);
    #endif /* ENABLE_LP64_SUPPORT */
    int                    i;
    RNC_CFG_EVENT_DATA    d;
    DIAG_DECLARE_FUNCTION("RNC_CFG_Notify");

    if( NULL == this )
    {
        return;
    }

    switch( nfy.type )
    {
    case E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_SRV_CONNECTION_FAILED:
        d.http_status_code = data;
        for( i = 0; i < RNC_CFG_NOTIFY_LISTENERS; i++ )
        {
            if( RNC_CFG_LISTENER_CB_NULL == this->notify_listeners_list[ i ].cb )
            {
                continue;
            }
            this->notify_listeners_list[ i ].cb( rnc_cfg_GetNotifyClientHandle( i ),
                                                RNC_CFG_EVENT_TYPE_ON_DEMAND_SERVER_CONNECTION_FAILED,
                                                &d,
                                                this->notify_listeners_list[ i ].prv_data );
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_EXTERNAL_PORT:
        /*lint -save -e923*/
        new_ext_port = (uint16_t)( data & 0x0000ffffu );
        /*lint -save +e923*/
        if( ( this->is_port_mapping_configured == false ) ||
            ( new_ext_port != this->ext_port) )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Set new external port %u[0x%04X]", new_ext_port, new_ext_port));
            DIAG_LOG_MIL(g_rnc_diag_handle, ("New external port %u[0x%04X]", new_ext_port, new_ext_port));
            this->ext_port = new_ext_port;
            this->is_port_mapping_configured = true;

            for( i = 0; i < RNC_CFG_EXT_PORT_LISTENERS; i++ )
            {
                if( RNC_CFG_EXT_PORT_LISTENER_CB_NULL != this->ext_port_listeners_list[ i ].cb )
                {
                    this->ext_port_listeners_list[ i ].cb( rnc_cfg_GetClientHandle( i ),
                                                this->ext_port,
                                                this->ext_port_listeners_list[ i ].prv_data );
                }
            }
        }
        else
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("But external port %d[0x%04X] not changed!!!", new_ext_port, new_ext_port));
        }
        break;
    default:
        break;
    }
/* E_EXIT: */
    ;
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetOnDemandServerURLChar(const char* url)
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetOnDemandServerURL");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    SYSTEMSTRING_Handle hUrl;

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    /* call func. */
    status = SYSTEMSTRING_Create( (const uint8_t*)url,
                                (uint8_t)strlen((const char*)url),
                                SYSTEMSTRING_ENCODING_UTF8, /* SYSTEMSTRING_ENCODING_ASCII, */
                                SYSTEMLANG_ISO639_english, /* SYSTEMLANG_ISO639_any, */
                                true,
                                &hUrl ); E(status);

    status = RNC_MSGSRC_SetOnDemandServerURL( hUrl );
    E(status);
    (void)SYSTEMSTRING_Destroy( hUrl );

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

RNC_CFG_STAT RNC_CFG_SetOnDemandServerURL(SYSTEMSTRING_Handle url)
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetOnDemandServerURL");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = RNC_MSGSRC_SetOnDemandServerURL( url );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_RegisterEventListener( RNC_CFG_LISTENER_CB cb,
                                            uint32_t prv_data,
                                            RNC_CFG_LISTENER_H *listener_h )
{
    SYSTEM_STATUS        status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_RegisterEventListener");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = rnc_cfg_AddNotifyListener( listener_h, cb, prv_data );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_UnregisterEventListener(RNC_CFG_LISTENER_H listener_h)
{
    SYSTEM_STATUS        status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_UnregisterEventListener");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = rnc_cfg_RemoveNotifyListener( listener_h );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetDeliveryChannel(int number_of_channels, RNC_CFG_DELIVERY_CHANNEL *delivery_channels)
{
    SYSTEM_STATUS       status = RNC_CFG_STATUS_OK;
    int                 i;
    bool                channelStatus[RNC_CFG_DELIVERY_CHANNEL_LAST];
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetDeliveryChannel");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);
    E_SET(RNC_CFG_DELIVERY_CHANNEL_LAST>=number_of_channels, status, RNC_CFG_STATUS_FAILURE);
    E_SET(0<=number_of_channels, status, RNC_CFG_STATUS_FAILURE);

    /* all disable!!! */
    for( i = 0; i < RNC_CFG_DELIVERY_CHANNEL_LAST; i++ )
    {
        channelStatus[i] = 0;
    }

    if( 0 < number_of_channels )
    {
        for( i = 0; i < number_of_channels; i++ )
        {
            switch( delivery_channels[ i ] )
            {
            case RNC_CFG_DELIVERY_CHANNEL_IP:
            case RNC_CFG_DELIVERY_CHANNEL_MPEG:
                channelStatus[ delivery_channels[ i ] ] = 1;
                break;
            default:
                status = RNC_CFG_STATUS_FAILURE;
                break;
            }
            E(status);
        }
    }
    if( RNC_UTILS_SetDeliveryChannel( &channelStatus[0] ) )
    {
        status = RNC_MSGSRC_UpdateDeliveryChannels();
        E(status);
    }

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetODSCommunicationTimeOut(uint32_t to)
{
    SYSTEM_STATUS   status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetODSCommunicationTimeOut");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = RNC_MSGSRC_SetCommunicationTimeOut( to );E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}


/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_Signal(RNC_CFG_SIGNAL cfgSignal)
{
    SYSTEM_STATUS       status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_Signal");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);
    E_SET(RNC_CFG_SIGNAL_LAST>=cfgSignal, status, RNC_CFG_STATUS_FAILURE);
    E_SET(0<=cfgSignal, status, RNC_CFG_STATUS_FAILURE);

    status = RNC_MSGSRC_Signal( cfgSignal ); E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}
/*===========================================================================*/
static RNC_CFG_LISTENER_H rnc_cfg_GetNotifyClientHandle(int notify_client_index)
{
    return (RNC_CFG_LISTENER_H)notify_client_index;
}

/*===========================================================================*/
static int rnc_cfg_GetNotifyClientIndex(RNC_CFG_LISTENER_H listener_h)
{
    return (int)listener_h;
}

/*===========================================================================*/
static RNC_CFG_STAT rnc_cfg_AddNotifyListener(RNC_CFG_LISTENER_H *listener_h,
                                              RNC_CFG_LISTENER_CB cb,
                                              uint32_t prv_data )
{
    RNC_CFG_STAT    status = RNC_CFG_STATUS_OK;
    int                i;
    DIAG_DECLARE_FUNCTION("rnc_cfg_AddNotifyListener");

    *listener_h = RNC_CFG_LISTENER_H_ILLEGAL;

    /* Find a free slot */
    for( i = 0; i < RNC_CFG_NOTIFY_LISTENERS; i++ )
    {
        if( RNC_CFG_LISTENER_CB_NULL == this->notify_listeners_list[ i ].cb )
        {
            *listener_h = rnc_cfg_GetNotifyClientHandle( i );
            break;
        }
    }

    /* If found free slot */
    E_SET(RNC_CFG_LISTENER_H_ILLEGAL!=(*listener_h), status, RNC_CFG_STATUS_LIST_FULL);

    this->notify_listeners_list[ i ].cb = cb;
    this->notify_listeners_list[ i ].prv_data = prv_data;

E_EXIT:
    return status;
}

/*===========================================================================*/
static RNC_CFG_STAT rnc_cfg_RemoveNotifyListener(RNC_CFG_LISTENER_H listener_h)
{
    RNC_MSG_STAT    status = RNC_CFG_STATUS_OK;
    int                i = rnc_cfg_GetNotifyClientIndex( listener_h );

    DIAG_DECLARE_FUNCTION("RNC_CFG_RemoveNotifyListener");

    E_AB_SET(RNC_CFG_LISTENER_CB_NULL!=this->notify_listeners_list[ i ].cb, status, RNC_CFG_STATUS_FAILURE);

    /*Clean the client information*/
    this->notify_listeners_list[ i ].cb = RNC_CFG_LISTENER_CB_NULL;
    this->notify_listeners_list[ i ].prv_data = 0u;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return status;
}

/*===========================================================================*/
/**  @brief Set XMPP configuration
  *
  *  @param[in] xmpp_configuration - A pointer to RNC_CFG_XMPP_CONFIGURATION struct
  *                                   that hold the xmpp configuration.
  *                                   The memory of this struct and all members
  *                                   should be handled by the caller and can
  *                                   be free immediatly after the function
  *                                   returned.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetXMPPConfiguration( RNC_CFG_XMPP_CONFIGURATION *xmpp_configuration )
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetXMPPConfiguration");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    status = RNC_MSGSRC_SetXMPPConfiguration( xmpp_configuration );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
/**  @brief Information about add/remove device from the list of connected devices.
  *  Used only in GW (configurable).
  *
  *  @param[in] add - add (true) or remove (false).
  *  @param[in] CPEID - CPE ID of device.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of RNC disabled or this func. disable.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_SetIPclientForForwarding(bool add, uint32_t CPEID)
{
    SYSTEM_STATUS    status = RNC_CFG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_CFG_SetIPclientForForwarding");

    E_SET(NULL!=this, status, RNC_CFG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie())  && RNC_UTILS_GetForwarderEnable(), status, RNC_CFG_STATUS_NOT_SUPPORTED);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("%s forwarding to CPEID:0x%08X[%u]", add?"ADD":"REMOVE",CPEID,CPEID));
    status = RNC_MSGSRC_SetIPclientForForwarding( add, CPEID );
    E(status);

E_EXIT:
    LOG_F_ENDED(status);

    return rnc_cfg_Status( status );
}

/*===========================================================================*/
/**  @brief RNC_CFG_GetAndSetXMPPConfiguration
  *         Gets XMPP configuration for evolution projects from cfg file
  *         and sets it.
  *
  *  @param[in] void
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
#define CFG_VAL_STR_LEN_MAX  256

RNC_CFG_STAT RNC_CFG_GetAndSetXMPPConfiguration(void)
{
    SYSTEM_STATUS                   stat = RNC_CFG_STATUS_OK;
    RNC_CFG_XMPP_CONFIGURATION      l_xmpp_configuration = {0U};
    SYSTEMCONFIG_HANDLE             cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char*                           section = "EVO_SETTINGS";
    uint32_t                        i = 0U;
    uint32_t                        len;
    static char                     str[CFG_VAL_STR_LEN_MAX];

    DIAG_DECLARE_FUNCTION("RNC_CFG_GetAndSetXMPPConfiguration");

    stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);

    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "CONNECTION_MANAGER_TIMEOUT",
                                         &i ); E(stat);
    l_xmpp_configuration.connectionManagerTimeout = i;

    len = CFG_VAL_STR_LEN_MAX; str[ 0 ] = 0;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "CONNECTION_MANAGER_ADDRESS",
                                        &len,
                                        str ); E_AB(stat);
    l_xmpp_configuration.connectionManagerAddress = RNC_UTILS_Alloc( len + 1 );
    E_SET(NULL!=l_xmpp_configuration.connectionManagerAddress, stat, RNC_MSG_STATUS_FAILURE);
    strncpy( l_xmpp_configuration.connectionManagerAddress, str, len + 1 );

    i = 0U;
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "RETRIES",
                                         &i ); E(stat);
    l_xmpp_configuration.connectionManagerRetries = i;

    len = CFG_VAL_STR_LEN_MAX; str[ 0 ] = 0;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "BROADCASTER",
                                        &len,
                                        str ); E_AB(stat);
    l_xmpp_configuration.broadcaster = RNC_UTILS_Alloc( len + 1 );
    E_SET(NULL!=l_xmpp_configuration.broadcaster, stat, RNC_MSG_STATUS_FAILURE);
    strncpy( l_xmpp_configuration.broadcaster, str, len + 1 );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    i = 0U;
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "MAX_NO_OF_NODES_SUPPORTED",
                                         &i ); E(stat);
    l_xmpp_configuration.maxNoOfNodesSupported = i;

    len = CFG_VAL_STR_LEN_MAX; str[ 0 ] = 0;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "PUBSUBNODES",
                                        &len,
                                        str ); E_AB(stat);
    l_xmpp_configuration.pubsubNodes = RNC_UTILS_Alloc( len + 1 );
    E_SET(NULL!=l_xmpp_configuration.pubsubNodes, stat, RNC_MSG_STATUS_FAILURE);
    strncpy( l_xmpp_configuration.pubsubNodes, str, len + 1 );
#endif

    stat = RNC_CFG_SetXMPPConfiguration( &l_xmpp_configuration ); E(stat);

E_EXIT:
    if ( SYSTEMCONFIG_HANDLE_INVALID != cfg_file_handle )
    {
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }
    RNC_UTILS_CheckFreeSetNull(&(l_xmpp_configuration.connectionManagerAddress));
    RNC_UTILS_CheckFreeSetNull(&(l_xmpp_configuration.broadcaster));
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    RNC_UTILS_CheckFreeSetNull(&(l_xmpp_configuration.pubsubNodes));
#endif

    LOG_F_ENDED(stat);

    return rnc_cfg_Status( stat );
}

/*===========================================================================*/
/**  @brief RNC_CFG_GetXMPPConfiguration
  *         Gets XMPP configuration for evolution projects from cfg file
  *
  *  @param[in] void
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetXMPPConfiguration(RNC_CFG_XMPP_CONFIGURATION *l_xmpp_configuration)
{
    SYSTEM_STATUS                   stat = RNC_CFG_STATUS_OK;
    SYSTEMCONFIG_HANDLE             cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char*                           section = "EVO_SETTINGS";
    uint32_t                        i = 0U;
    uint32_t                        len;
    static char                     str[CFG_VAL_STR_LEN_MAX];
    errno_t                         err_status = EINVAL;

    DIAG_DECLARE_FUNCTION("RNC_CFG_GetXMPPConfiguration");

    stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);

    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "CONNECTION_MANAGER_TIMEOUT",
                                         &i ); E(stat);
    l_xmpp_configuration->connectionManagerTimeout = i;

    i = 0U;
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "RETRIES",
                                         &i ); E(stat);
    l_xmpp_configuration->connectionManagerRetries = i;

    len = CFG_VAL_STR_LEN_MAX; str[ 0 ] = 0;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "BROADCASTER",
                                        &len,
                                        str ); E_AB(stat);
    l_xmpp_configuration->broadcaster = RNC_UTILS_Alloc( len + 1 );
    E_SET(NULL!=l_xmpp_configuration->broadcaster, stat, RNC_MSG_STATUS_FAILURE);
    err_status = strncpy_s( l_xmpp_configuration->broadcaster, len + 1, str, len );
    E_AB_CND( EOK == err_status );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    i = 0U;
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "MAX_NO_OF_NODES_SUPPORTED",
                                         &i ); E(stat);
    l_xmpp_configuration->maxNoOfNodesSupported = i;

    len = CFG_VAL_STR_LEN_MAX; str[ 0 ] = 0;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "PUBSUBNODES",
                                        &len,
                                        str ); E_AB(stat);
    l_xmpp_configuration->pubsubNodes = RNC_UTILS_Alloc( len + 1 );
    E_SET(NULL!=l_xmpp_configuration->pubsubNodes, stat, RNC_MSG_STATUS_FAILURE);
    err_status = strncpy_s( l_xmpp_configuration->pubsubNodes, len + 1, str, len );
    E_AB_CND( EOK == err_status );
#endif

E_EXIT:
    if ( SYSTEMCONFIG_HANDLE_INVALID != cfg_file_handle )
    {
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }
    LOG_F_ENDED(stat);

    return rnc_cfg_Status( stat );
}

/*===========================================================================*/
/**  @brief RNC_CFG_GetMQTTConfiguration
  *         Gets MQTT configuration for evolution projects from cfg file
  *         Its caller resposibiity to free the string params
  *  @param[in] MQTT Config structure
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetMQTTConfiguration(RNC_CFG_MQTT_CONFIGURATION *l_mqtt_configuration )
{
    SYSTEM_STATUS                   stat = RNC_CFG_STATUS_OK;
    SYSTEMCONFIG_HANDLE             cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char*                           section = "MQTT_CONFIGURATION";
    uint32_t                        i = 0U;
    uint32_t                        len = 0U;

    DIAG_DECLARE_FUNCTION("RNC_CFG_GetMQTTConfiguration");

    stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);
    len = CFG_VAL_STR_LEN_MAX;
    l_mqtt_configuration->broker_url = RNC_UTILS_Alloc(len);
    E_SET(NULL != l_mqtt_configuration->broker_url, stat, RNC_MSG_STATUS_FAILURE);
    memset_s((void*) l_mqtt_configuration->broker_url, (size_t)len, 0, (size_t)len);
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "BROKER_URL",
                                        &len,
                                        l_mqtt_configuration->broker_url ); E_AB(stat);
    l_mqtt_configuration->broker_url_len = len;

    l_mqtt_configuration->cert_path = RNC_UTILS_Alloc( len);
    E_SET(NULL != l_mqtt_configuration->cert_path, stat, RNC_MSG_STATUS_FAILURE);
    memset_s((void*) l_mqtt_configuration->cert_path, (size_t)len, 0, (size_t)len);
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        "MQTT_CERT_PATH",
                                        &len,
                                        l_mqtt_configuration->cert_path ); E_AB(stat);
    l_mqtt_configuration->cert_path_len = len;

    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "BROKER_PORT",
                                         &i ); E(stat);
    l_mqtt_configuration->broker_port = i;

    i = 0U;
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         section,
                                         "MQTT_TIMER",
                                         &i ); E(stat);
    l_mqtt_configuration->mqtt_timer = i;

    stat = SYSTEMCONFIG_GetBooleanValue( cfg_file_handle,
                                         section,
                                         "ENABLE_AT_BOOTUP",
                                         &l_mqtt_configuration->enable_at_bootup ); E(stat);

    E_EXIT:
    if ( SYSTEMCONFIG_HANDLE_INVALID != cfg_file_handle )
    {
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }

    LOG_F_ENDED(stat);
    return rnc_cfg_Status( stat );
}
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Get TMS filtering mode from RNC */
/*===========================================================================*/
/**  @brief RNC_CFG_GetTMSFilteringInfo
  *         Get TMS filtering mode
  *
  *  @param[in] p_tms_info - TMS info
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful.
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_GetTMSFilteringInfo(RNC_CFG_TMS_INFO *p_tms_info)
{
    SYSTEM_STATUS stat = RNC_CFG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_CFG_GetTMSFilteringInfo");
    if(p_tms_info != NULL)
    {
        p_tms_info->filtering_mode = RNC_UTILS_GetTMSFilteringMode();
        p_tms_info->filtering_pid = RNC_UTILS_GetTMSPidValue();
    }
    else
    {
        stat = RNC_CFG_STATUS_FAILURE;
    }

    LOG_F_ENDED(stat);

    return stat;
}
/* END_IRIS_DATA_TMS_PAM */