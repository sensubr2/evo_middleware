#include <strophe.h>

#include "xcl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>                 // For posix strcasecmp
#include "rnc_mt.h"
#include "rnc_utils.h"
#include "rnc_err.h"

/*
 *
 * NOTE: This library is not threadsafe!!!!
 *
 * */

/*
 * Struct to hold a register message callback information
 * */
typedef struct
{
    XCL_MessageListner_CB callback;
    char *to;
    char *from;
    char *nodeId;
    char *xmlns;
    uint32_t userdata;
    XCL_MessageType messageType;
} XCL_MessageCallbackData;

#define XCL_MAX_MESSAGE_HANDLES 2
#define XCL_INTERNAL_WHITESPACE_PING_TIMEOUT_SEC   180        /* 3 minutes as defined in CHLIN-ICD-2888-TMS */
#define XCL_INTERNAL_MESSAGELOOP_TIMEOUT_MSEC       50

/* Struct to hold the information about the xmpp context
 * */
typedef struct
{
    xmpp_ctx_t  *pCtx;
    pthread_t     messagePollThread;
    RNC_MT_DELAYED_CALL_H mtMessageLoopDeallyCallHandle;
} XCL_CTX;

struct _XCL_Conn
{
    xmpp_conn_t *xmppConn;
    /* Store the message handlers data in central place */
    XCL_MessageCallbackData messageHandlersData[ XCL_MAX_MESSAGE_HANDLES ];
    size_t messageHandlersNum;

    XCL_ConnectionStatusChange_CB connectionStatusChange_CB;
    uint32_t    connectionStatusChange_userData;
    RNC_MT_DELAYED_CALL_H whitespacePingDelayCallHandle;
} ;

/* A static variable to hold the xmpp context
 * NOTE: For now there is only support for one context only via a global context object.
 * */
static XCL_CTX g_Ctx;
static int     g_InitRefCount = 0;

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
static XCL_ONLINE_USER_LIST_RESPONSE_CB NotifyOnlineUserListCallback = NULL;
#endif /*ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/

/* Local static function declaration */
static int  XCL_Internal_MessageHandler( xmpp_conn_t * const conn, xmpp_stanza_t * const stanza, void * const userdata );
static void XCL_Internal_MessageLoopThread( void *data, size_t dateLen );
static void XCL_Internal_ConnectionStatusChangeHandler( xmpp_conn_t * const conn, const xmpp_conn_event_t event, const int error, xmpp_stream_error_t * const stream_error, void * const userdata );

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
static int XCL_Internal_CommandResponseHandler(xmpp_conn_t * const conn,
                                                                xmpp_stanza_t * const stanza,
                                                                void * const userdata);

static SYSTEM_STATUS XCL_SubmitOnlineUserListForm(xmpp_stanza_t * const stanza_in);

static void XCL_ParseOnlineUserListResponse(xmpp_stanza_t * const stanza);
#endif /*ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/

/**********************************************************************
 * libstrophe memory allocation and logger implementation for FUSION OS */
#if IS_DIAG_OUTPUT
static void* _malloc( const size_t size, void * const userdata, const char* file, int line)
{
    return dbg_RNC_UTILS_Alloc( size, line, (char*)file );
}
static void* _realloc(void *p, const size_t size, void * const userdata, const char *file, int line)
{
    return dbg_RNC_UTILS_ReAlloc( p, size, line ,(char*)file );
}

#else
static void* _malloc( const size_t size, void * const userdata)
{
    return __CtxAlloc( size );
}
static void* _realloc(void *p, const size_t size, void * const userdata )
{
    return __CtxReAlloc( p, size );
}
#endif
static void _free( void *p, void * const userdata )
{
    __voidCtxFree( p );
}

static xmpp_mem_t rnc_xmpp_mem_ctx = {
    _malloc,
    _free,
    _realloc,
    NULL
};

static void rnc_xmpp_log_handler(void * const userdata, const xmpp_log_level_t level, const char * const area,    const char * const msg)
{
    DIAG_DECLARE_FUNCTION("rnc_xmpp_log_handler");
    DIAG_LOG_ERROR(g_rnc_diag_handle, ("All traces to be output via macroes \"../rnc/src/xcl/libstrophe/src/common.h\" and not via this function ..."));
#if 0
    switch ( level )
    {
        case XMPP_LEVEL_WARN:
            DIAG_LOG_WARN(g_rnc_diag_handle, ("%s > %s", area, msg ));
            break;
        case XMPP_LEVEL_ERROR:
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("%s > %s", area, msg ));
            break;
        case XMPP_LEVEL_INFO:
        case XMPP_LEVEL_DEBUG:
        default:
            DIAG_LOG_INFO(g_rnc_diag_handle, ("%s > %s", area, msg ));
            break;
    }
#endif
}

static xmpp_log_t rnc_xmpp_log =
{
    rnc_xmpp_log_handler,
    NULL
};
/*****************************************************************************************************/

SYSTEM_STATUS XCL_init( void )
{
    DIAG_DECLARE_FUNCTION("XCL_init");
    SYSTEM_STATUS ret_stat = XCL_STATUS_ERR;
    SYSTEM_STATUS int_stat;

    if ( 0 == g_InitRefCount )
    {
        xmpp_initialize();

        g_Ctx.pCtx = xmpp_ctx_new( &rnc_xmpp_mem_ctx, &rnc_xmpp_log );
        E_SET( (NULL != g_Ctx.pCtx ), ret_stat, XCL_STATUS_ERR_XMPP_CREATE_CONTEXT );



        /*
         * NOTE: for now running the message loop within the RNC main thread via
         * delay callback.
         **/
        int_stat = RNC_MT_CallByRef( XCL_Internal_MessageLoopThread, &g_Ctx );
        EXIT_WITH_ASSERTION_IF_STAT_NOT_OK( int_stat );
    }

    ++g_InitRefCount;

    ret_stat = XCL_STATUS_OK;

E_EXIT:

    return ( ret_stat );
}


SYSTEM_STATUS XCL_term( void )
{
    DIAG_DECLARE_FUNCTION("XCL_term");
    if ( 0 < g_InitRefCount )
    {

        --g_InitRefCount;

        if ( 0 == g_InitRefCount )
        {

            RNC_MT_DelayedCallCancel( &g_Ctx.mtMessageLoopDeallyCallHandle, true );


            if ( NULL != g_Ctx.pCtx )
            {
                xmpp_stop( g_Ctx.pCtx );
                xmpp_ctx_free(g_Ctx.pCtx);
                g_Ctx.pCtx = NULL;
            }

            /* shutdown lib */
            xmpp_shutdown();
        }
    }
    return ( XCL_STATUS_OK );
}

XCL_CONN_HANDLE XCL_CreateConn( void )
{
    DIAG_DECLARE_FUNCTION("XCL_CreateConn");
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;
    XCL_Conn *conn = NULL;



    conn = RNC_UTILS_Alloc( sizeof( XCL_Conn )  );
    E_SET( (NULL != (conn) ), ret_stat, XCL_STATUS_ERR_MEMORY );
    memset( conn, 0, sizeof( XCL_Conn ) );

E_EXIT:
    return ( conn );
}

SYSTEM_STATUS XCL_ReleaseConn( XCL_CONN_HANDLE conn )
{
    DIAG_DECLARE_FUNCTION("XCL_ReleaseConn");
    size_t i;
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;
    E_SET( (NULL != (conn) ), ret_stat, XCL_STATUS_ERR_INVALID_HANDLE );


    if ( NULL != conn->xmppConn )
    {
        for( i=0; i<  conn->messageHandlersNum; i++ )
        {
            XCL_MessageCallbackData *callbackDataPtr = NULL;
            RNC_MT_DelayedCallCancel( &conn->whitespacePingDelayCallHandle, true );
            callbackDataPtr = &(conn->messageHandlersData[ i ]);
            RNC_UTILS_CheckFreeSetNull( (void**) (&callbackDataPtr->to) );
            RNC_UTILS_CheckFreeSetNull( (void**) (&callbackDataPtr->from) );
            RNC_UTILS_CheckFreeSetNull( (void**) (&callbackDataPtr->nodeId) );
            RNC_UTILS_CheckFreeSetNull( (void**) (&callbackDataPtr->xmlns) );
        }

        xmpp_conn_release( conn->xmppConn );
    }

    RNC_UTILS_CheckFreeSetNull( (void**) &conn );
E_EXIT:
    return ( ret_stat );
}


void XCL_RegisterConnectionStatusChangeListner(  XCL_CONN_HANDLE conn, XCL_ConnectionStatusChange_CB conn_cb, uint32_t userdata )
{
    DIAG_DECLARE_FUNCTION("XCL_RegisterConnectionStatusChangeListner");
    E_CND( (NULL != (conn) ) );
    conn->connectionStatusChange_CB = conn_cb;
    conn->connectionStatusChange_userData = userdata;
E_EXIT:
    return;
}

SYSTEM_STATUS XCL_login( XCL_CONN_HANDLE conn, const char *jid,const char* password, const char * resource, const char *server, int port, bool ssl_required )
{
    DIAG_DECLARE_FUNCTION("XCL_login");
    int   len     = 0;
    char *fullJid = NULL;
    int ret;
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;

    E_SET( (NULL != (g_Ctx.pCtx) ), ret_stat, XCL_STATUS_NOT_INITIALIZED );
    E_SET( (NULL != (conn) ), ret_stat, XCL_STATUS_ERR_INVALID_HANDLE );

    if ( NULL != conn->xmppConn  )
    {
        xmpp_conn_release( conn->xmppConn);
    }
    conn->xmppConn = xmpp_conn_new(g_Ctx.pCtx);
    E_SET( (NULL != conn->xmppConn ), ret_stat, XCL_STATUS_ERR );

    DIAG_LOG_INFO( g_rnc_diag_handle, ("ssl %s required", ssl_required ? "" : "not") );
    xmpp_conn_set_ssl_required( conn->xmppConn, ssl_required );
    if( !ssl_required )
    {
        xmpp_conn_disable_tls( conn->xmppConn );
    }
    /* Generic xmpp message handler.
     * The xmpp_handler_add can't handle multiple handler with the same
     * function, so add a generic handler and this handler will search for
     * required registered handler.
     * */
    xmpp_handler_add( conn->xmppConn, XCL_Internal_MessageHandler, NULL,"message", NULL, conn );

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
    xmpp_handler_add( conn->xmppConn, XCL_Internal_CommandResponseHandler, "http://jabber.org/protocol/commands","iq", NULL, conn );
#endif /*ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/

    // Build full Jid include (bare jid + resource)
    len = strlen(jid) + strlen(resource) + 2 /* 2 - For the '/' resource separator and NULL termination */;
    fullJid = (char*) RNC_UTILS_Alloc(len);
    snprintf( fullJid, len, "%s/%s", jid, resource );

    xmpp_conn_set_jid( conn->xmppConn, fullJid );
    xmpp_conn_set_pass(conn->xmppConn, password);

    _free( fullJid, NULL );

    /* Initialize the login process */
    ret = xmpp_connect_client( conn->xmppConn, server, port, XCL_Internal_ConnectionStatusChangeHandler, conn );
    E_SET( (0 == ret ), ret_stat, XCL_STATUS_ERR );

E_EXIT:

    return ( ret_stat );
}

SYSTEM_STATUS XCL_logout( XCL_CONN_HANDLE conn )
{
    DIAG_DECLARE_FUNCTION("XCL_logout");

     DIAG_LOG_INFO( g_rnc_diag_handle, ("Start") );

    if ( ( NULL != g_Ctx.pCtx ) && ( NULL != conn->xmppConn ) )
    {
        xmpp_disconnect(  conn->xmppConn );
    }

    return ( XCL_STATUS_OK );
}




SYSTEM_STATUS XCL_RegisterMessageCallback( XCL_CONN_HANDLE conn, XCL_MessageListner_CB message_listner_cb, XCL_MessageFilter *filter, uint32_t userdata )
{
    DIAG_DECLARE_FUNCTION("XCL_RegisterMessageCallback");

    XCL_MessageCallbackData *callbackDataPtr = NULL;
    size_t len =0;
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;

    E_SET( (NULL != (g_Ctx.pCtx) ), ret_stat, XCL_STATUS_NOT_INITIALIZED );
    E_SET( (NULL != (conn) ), ret_stat, XCL_STATUS_ERR_INVALID_HANDLE );
    E_SET( ( XCL_MAX_MESSAGE_HANDLES > conn->messageHandlersNum ), ret_stat, XCL_STATUS_MAX_HANDLERS_LIMIT );


    callbackDataPtr = &(conn->messageHandlersData[ conn->messageHandlersNum ]);

    callbackDataPtr->callback      = message_listner_cb;
    callbackDataPtr->messageType = filter->messageType;
    callbackDataPtr->userdata      = userdata;

    if ( NULL != filter->to  )
    {
        len = strlen( filter->to ) + 1;
        callbackDataPtr->to = RNC_UTILS_Alloc( len );
        strncpy( callbackDataPtr->to, filter->to, len );
    }
    else
    {
        callbackDataPtr->to = NULL;
    }

    if( NULL != filter->from )
    {
        len = strlen( filter->from ) + 1 /* +1 - for NULL */;
        callbackDataPtr->from = RNC_UTILS_Alloc( len );
        strncpy( callbackDataPtr->from, filter->from, len );
    }
    else
    {
         callbackDataPtr->from = NULL;
    }

    if ( NULL != filter->ns )
    {
        len = strlen( filter->ns ) + 1 /* +1 - for NULL */;
        callbackDataPtr->xmlns = RNC_UTILS_Alloc( len );
        strncpy( callbackDataPtr->xmlns, filter->ns, len );
    }
    else
    {
        callbackDataPtr->xmlns = NULL;
    }

    if ( NULL != filter->nodeId )
    {
        len = strlen( filter->nodeId ) + 1 /* +1 - for NULL */;
        callbackDataPtr->nodeId = RNC_UTILS_Alloc( len );
        strncpy( callbackDataPtr->nodeId, filter->nodeId, len );
    }
    else
    {
        callbackDataPtr->nodeId = NULL;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ( "register handle, %d, %s,%s,%s,%s", callbackDataPtr->messageType,
                                                                             ( ( callbackDataPtr->to )     == NULL ? "" : callbackDataPtr->to     ),
                                                                               ( ( callbackDataPtr->from )   == NULL ? "" : callbackDataPtr->from   ),
                                                                           ( ( callbackDataPtr->xmlns )  == NULL ? "" : callbackDataPtr->xmlns  ),
                                                                           ( ( callbackDataPtr->nodeId ) == NULL ? "" : callbackDataPtr->nodeId ) ) );

    (conn->messageHandlersNum)++;

E_EXIT:

    return ( ret_stat );
}

/*****************************************************************************************************
 * Local static function
 *
 */

static void XCL_Internal_WhitespacePing( void *data, size_t dataLen )
{
    XCL_Conn *conn = (XCL_Conn*)data;
    DIAG_DECLARE_FUNCTION("XCL_Internal_WhitespacePing");

     DIAG_LOG_INFO( g_rnc_diag_handle, ("Whitespace Ping") );
    xmpp_send_raw_string( conn->xmppConn, " " );
    RNC_MT_DelayedCallByRef( XCL_Internal_WhitespacePing, conn,
                            RNC_UTILS_GetXclPingTimeOut( XCL_INTERNAL_WHITESPACE_PING_TIMEOUT_SEC ) * MSEC,
                            &(conn->whitespacePingDelayCallHandle) );

}
static void XCL_Internal_MessageLoopThread( void *data, size_t dateLen )
{
    DIAG_DECLARE_FUNCTION("XCL_Internal_MessageLoopThread");

    XCL_CTX *ctx = (XCL_CTX*) data;

    if( ( NULL == ctx ) || ( NULL == ctx->pCtx ) )
    {
        DIAG_LOG_WARN(g_rnc_diag_handle,("Stop XMPP message loop! ctx:0x%08X ctx->pCtx:0x%08X",
                                            (uint32_t)ctx,
                                            ( NULL != ctx ) ? (uint32_t)ctx->pCtx : 0xDeadBeef ));
        return;
    }
    xmpp_run_once( ctx->pCtx, 1 );

    /* Scheduler the next call for the message loop */
    RNC_MT_DelayedCallByRef( XCL_Internal_MessageLoopThread, &g_Ctx, XCL_INTERNAL_MESSAGELOOP_TIMEOUT_MSEC, &g_Ctx.mtMessageLoopDeallyCallHandle );
}

static void XCL_Internal_ConnectionStatusChangeHandler(xmpp_conn_t * const conn, const xmpp_conn_event_t event, const int error, xmpp_stream_error_t * const stream_error, void * const userdata)
{

    DIAG_DECLARE_FUNCTION("XCL_Internal_ConnectionStatusChangeHandler");
    XCL_Conn *connCtx = (XCL_Conn*)userdata;
    XCL_ConnectionStatus connectionStatus = XCL_Connection_UNDEF;

    switch ( event )
    {
    case XMPP_CONN_CONNECT:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp connected"));
        connectionStatus = XCL_Connection_Connected;
        RNC_MT_DelayedCallByRef( XCL_Internal_WhitespacePing, connCtx,
                                RNC_UTILS_GetXclPingTimeOut( XCL_INTERNAL_WHITESPACE_PING_TIMEOUT_SEC ) * MSEC,
                                &connCtx->whitespacePingDelayCallHandle );
        xmpp_send_raw_string( connCtx-> xmppConn, "<presence/>" );
        break;
    case XMPP_CONN_DISCONNECT:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp disconnected"));
        RNC_MT_DelayedCallCancel( &connCtx->whitespacePingDelayCallHandle, false );
        connectionStatus = XCL_Connection_Disconnected;
        break;

    default:
        RNC_DIAG_ASSERT( false );
        /* without break! */
    case XMPP_CONN_FAIL:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp connection failed"));
        RNC_MT_DelayedCallCancel( &connCtx->whitespacePingDelayCallHandle, false );
        connectionStatus = XCL_Connection_ConnectionFailed;
        break;
    }

    if ( NULL != connCtx->connectionStatusChange_CB )
    {
        connCtx->connectionStatusChange_CB( connectionStatus, connCtx->connectionStatusChange_userData );
    }

}


/**************************************************************************************************************************
 * XCL_Internal_MessageHandler - Generic handler for message handling
 *                      Should be called on every message and if a registerd handler match the message call the callback.
 *
 * */
static int XCL_Internal_MessageHandler(xmpp_conn_t * const conn, xmpp_stanza_t * const stanza, void * const userdata)
{
    DIAG_DECLARE_FUNCTION("XCL_Internal_MessageHandler");
    XCL_MessageCallbackData * callbackOpt = NULL;
    XCL_Conn *connCtx = (XCL_Conn*)userdata;
    char *next_match = NULL;
    /* the from validation - is without the resource part */
    char *from = strtok_r( xmpp_stanza_get_attribute( stanza, "from" ), "/", &next_match);
    char *to   = xmpp_stanza_get_attribute( stanza, "to" );
    char *searchNamespace = NULL;

    size_t i;
    char *nodeId = NULL;
    xmpp_stanza_t *actualStanza = NULL;
    XCL_Message msg;
     DIAG_LOG_INFO( g_rnc_diag_handle, ("Receive Message") );


    /* Cancel whitespace ping - as the connCtxection is active - and retrigger with a new timeout */
    RNC_MT_DelayedCallCancel( &(connCtx->whitespacePingDelayCallHandle), false );
    RNC_MT_DelayedCallByRef( XCL_Internal_WhitespacePing, connCtx,
                            RNC_UTILS_GetXclPingTimeOut( XCL_INTERNAL_WHITESPACE_PING_TIMEOUT_SEC ) * MSEC,
                            &(connCtx->whitespacePingDelayCallHandle) );

    /* Pass over all the handler and check if there is handler needed to be
     * validate */
    for ( i = 0; i < connCtx->messageHandlersNum; i++ )
    {
        callbackOpt = &(connCtx->messageHandlersData[ i ]);

        searchNamespace = callbackOpt->xmlns;
        /* For pubsub message the actual message present on the inner xml nodes and the
         *  first child of the message is pubsub message - so check first for this message namesapce
         *  */
        if ( XCL_MessageType_PubSub == callbackOpt->messageType )
        {
            searchNamespace = "http://jabber.org/protocol/pubsub#event";
        }
        if ( NULL != callbackOpt->from )
        {
            DIAG_LOG_INFO( g_rnc_diag_handle, ("filter \"from\": \"%s\" match \"%s\"?", from, callbackOpt->from ));
        }
        if ( NULL != callbackOpt->to )
        {
            DIAG_LOG_INFO( g_rnc_diag_handle, ("filter \"to\": \"%s\" match \"%s\"?", to, callbackOpt->to ));
        }
        /* check if match the to/from filter */
        if ( ( ( NULL != callbackOpt->to   ) && ( ( NULL == to )   || ( 0 == RNC_UTILS_WildcardMatch( to,   callbackOpt->to, 0, 0 ) ) ) ) ||
             ( ( NULL != callbackOpt->from ) && ( ( NULL == from ) || ( 0 == RNC_UTILS_WildcardMatch( from, callbackOpt->from, 0, 0 ) ) ) ) )
        {
            DIAG_LOG_INFO( g_rnc_diag_handle, ("not match"));
            continue;
        }

        if ( NULL == searchNamespace )
        {
            actualStanza = stanza;
        }
        else
        {
            actualStanza = xmpp_stanza_get_child_by_ns( stanza, searchNamespace );
        }

        if ( NULL != actualStanza )
        {
            if ( XCL_MessageType_PubSub == callbackOpt->messageType )
            {
                xmpp_stanza_t *tempStanza = NULL;
                /*
                 *
                 * <message from='pubsub.shakespeare.lit' to='bernardo@denmark.lit' id='bar'>
                 *   <event xmlns='http://jabber.org/protocol/pubsub#event'>
                 *       <items node='princely_musings'>
                 *             <item id='ae890ac52d0df67ed7cfdf51b644e901'>
                 *                     [ ... ENTRY ... ]
                 *             </item>
                 *             <item id='ae890ac52d0df67ed7cfdf51b644e901'>
                 *                     [ ... ENTRY ... ]
                 *             </item>
                 *             <item id='ae890ac52d0df67ed7cfdf51b644e901'>
                 *                     [ ... ENTRY ... ]
                 *             </item>
                 *             <item id='ae890ac52d0df67ed7cfdf51b644e901'>
                 *                     [ ... ENTRY ... ]
                 *             </item>
                 *       </items>
                 *   </event>
                 *</message>
                 * */
                /* Get the items */
                tempStanza = xmpp_stanza_get_child_by_name( actualStanza, "items" );
                if( NULL != tempStanza )
                {
                    /* Validate Node ID if needed */
                    nodeId = xmpp_stanza_get_attribute( tempStanza, "node" );
                    if ( ( NULL == callbackOpt->nodeId  ) || ( ( NULL != nodeId ) && ( 0 == strcmp( nodeId, callbackOpt->nodeId  ) ) ) )
                    {
                        /* Search for required payload */
                        for ( tempStanza = xmpp_stanza_get_children( tempStanza ) ; tempStanza != NULL; tempStanza = xmpp_stanza_get_next( tempStanza ) )
                        {
                            /* search for inner message - if required a specific namesapce - otherwise return payload as is */
                            if ( NULL != callbackOpt->xmlns )
                            {
                                actualStanza = xmpp_stanza_get_child_by_ns( tempStanza, callbackOpt->xmlns );
                            }
                            else
                            {
                                actualStanza = tempStanza;
                            }

                            if ( NULL != actualStanza )
                            {
                                if ( 0 == xmpp_stanza_to_text( actualStanza, &msg.payload, &msg.len ) )
                                {
                                    DIAG_LOG_INFO(g_rnc_diag_handle, ("pubsub mesage \"%s\"",msg.payload));
                                    callbackOpt->callback( &msg, callbackOpt->userdata );
                                    _free( msg.payload, NULL );
                                }
                                else
                                {
                                    DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error occurd while converting the message to text"));
                                }
                            }
                        }
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(g_rnc_diag_handle, ("xmpp_stanza_get_child_by_name() return NULL"));
                }
            }
            else
            {
                if ( XMPP_EOK == xmpp_stanza_to_text( actualStanza, &msg.payload, &msg.len ) )
                {
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("regular mesage \"%s\"",msg.payload));
                    callbackOpt->callback( &msg, callbackOpt->userdata );
                    _free( msg.payload, NULL );
                }
                else
                {
                    DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error occurd while converting the message to text"));
                }
            }
        }
        else
        {
            DIAG_LOG_WARN( g_rnc_diag_handle, ("No have actual stanza. (NULL == actualStanza)"));
        }
    }


    /* NOTE: Must return 1 to verify that the handle will be call again. */
    return 1;
}


/***************************************************************************************************************************
 *
 */
SYSTEM_STATUS XCL_SendMessage(XCL_CONN_HANDLE conn, const char *toJid, const char *toResource, const char* payload)
{
    DIAG_DECLARE_FUNCTION("XCL_SendMessage");
    xmpp_stanza_t*  stanza1 = NULL;
    xmpp_stanza_t*  text = NULL;
    SYSTEM_STATUS   ret_stat = XCL_STATUS_OK;
    char*           fullJid = NULL;
    int             len = 0;

    E_SET( (NULL != (g_Ctx.pCtx) ), ret_stat, XCL_STATUS_NOT_INITIALIZED );
    E_SET( (NULL != (conn) ), ret_stat, XCL_STATUS_ERR_INVALID_HANDLE );

    DIAG_LOG_INFO( g_rnc_diag_handle, ("to %s/%s", toJid, toResource));
    // Build full Jid include (bare jid + toResource)
    len = strlen(toJid) + strlen(toResource) + 2 /* 2 - For the '/' toResource separator and NULL termination */;
    fullJid = (char*) RNC_UTILS_Alloc(len);
    E_SET( (NULL != fullJid ), ret_stat, XCL_STATUS_ERR_MEMORY );

    snprintf( fullJid, len, "%s/%s", toJid, toResource );

    stanza1 = xmpp_stanza_new(g_Ctx.pCtx);
    E_SET( (NULL != stanza1 ), ret_stat, XCL_STATUS_ERR_MEMORY );
    xmpp_stanza_set_name(stanza1,"message");
    xmpp_stanza_set_attribute(stanza1,"to", fullJid);

    text = xmpp_stanza_new(g_Ctx.pCtx);
    E_SET( (NULL != text ), ret_stat, XCL_STATUS_ERR_MEMORY );
    xmpp_stanza_set_text(text, payload);
    xmpp_stanza_add_child(stanza1, text );

    xmpp_send (conn->xmppConn, stanza1);

E_EXIT:
    if( NULL != stanza1 )
    {
        xmpp_stanza_release( stanza1 );
    }
    if( NULL != text )
    {
        xmpp_stanza_release( text );
    }
    RNC_UTILS_CheckFreeSetNull( (void**)&fullJid );
    return ( ret_stat );
}

SYSTEM_STATUS XCL_CreatePubsubNode(XCL_CONN_HANDLE conn, const char *toJid, const char* nodeName)
{
    char *fromJid = NULL;
    SYSTEM_STATUS   ret_stat = XCL_STATUS_OK;
    xmpp_stanza_t *iq, *pubsub, *create;

    DIAG_DECLARE_FUNCTION("XCL_CreatePubsubNode");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_CreatePubsubNode: toJid:%s, nodeName:%s", toJid, nodeName));

    iq = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(iq, "iq");

    xmpp_stanza_set_id(iq,"create1");

    fromJid = xmpp_conn_get_jid(conn->xmppConn);
    xmpp_stanza_set_attribute(iq, "from", fromJid);

    xmpp_stanza_set_attribute(iq, "to", toJid);

    xmpp_stanza_set_type(iq, "set");

    pubsub = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(pubsub, "pubsub");
    xmpp_stanza_set_ns(pubsub,"http://jabber.org/protocol/pubsub");

    create = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(create, "create");
    xmpp_stanza_set_attribute(create, "node", nodeName);

    xmpp_stanza_add_child(pubsub, create);
    xmpp_stanza_add_child(iq, pubsub);

    xmpp_send(conn->xmppConn, iq);
    xmpp_stanza_release(iq);
    xmpp_stanza_release(pubsub);
    xmpp_stanza_release(create);

    return ret_stat;
}

SYSTEM_STATUS XCL_SubscribePubsubNode(XCL_CONN_HANDLE conn, const char *toJid, const char* nodeName)
{
    char *fromJid = NULL;
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;
    xmpp_stanza_t *iq, *pubsub, *subscribe;

    DIAG_DECLARE_FUNCTION("XCL_SubscribePubsubNode");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_SubscribePubsubNode: toJid:%s, nodeName:%s", toJid, nodeName));

    iq = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(iq, "iq");

    xmpp_stanza_set_id(iq,"sub1");

    xmpp_stanza_set_attribute(iq, "to", toJid);

    xmpp_stanza_set_type(iq, "set");

    pubsub = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(pubsub, "pubsub");
    xmpp_stanza_set_ns(pubsub,"http://jabber.org/protocol/pubsub");

    subscribe = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(subscribe, "subscribe");
    xmpp_stanza_set_attribute(subscribe, "node", nodeName);

    fromJid = xmpp_conn_get_jid(conn->xmppConn);
    xmpp_stanza_set_attribute(subscribe, "jid", fromJid);

    xmpp_stanza_add_child(pubsub, subscribe);
    xmpp_stanza_add_child(iq, pubsub);

    xmpp_send(conn->xmppConn, iq);
    xmpp_stanza_release(iq);
    xmpp_stanza_release(pubsub);
    xmpp_stanza_release(subscribe);
    return ret_stat;
}

SYSTEM_STATUS XCL_PublishPubsubNode(XCL_CONN_HANDLE conn, const char *toJid, const char* nodeName, const char *ns_name, const char *ns_URL, const char *stanzaName, const char *stanzaText)
{
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;
    xmpp_stanza_t *iq, *pubsub, *publish, *item, *custom_text, *ns;

    DIAG_DECLARE_FUNCTION("XCL_PublishPubsubNode");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_PublishPubsubNode: toJid:%s, nodeName:%s [%s] [%s]", toJid, nodeName,stanzaName,stanzaText));

    iq = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(iq, "iq");
    xmpp_stanza_set_type(iq, "set");

    xmpp_stanza_set_attribute(iq, "to", toJid);

    xmpp_stanza_set_id(iq,"publish1");

    pubsub = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(pubsub, "pubsub");
    xmpp_stanza_set_ns(pubsub,"http://jabber.org/protocol/pubsub");

    publish = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(publish, "publish");
    xmpp_stanza_set_attribute(publish, "node", nodeName);

    item = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(item, "item");
    xmpp_stanza_set_id(item, stanzaName);

    ns = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(ns, ns_name);
    xmpp_stanza_set_attribute(ns, "xmlns:ns", ns_URL);

    custom_text = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_text(custom_text, stanzaText);

    xmpp_stanza_add_child(ns, custom_text);
    xmpp_stanza_add_child(item, ns);
    xmpp_stanza_add_child(publish, item);
    xmpp_stanza_add_child(pubsub, publish);
    xmpp_stanza_add_child(iq, pubsub);

    xmpp_send(conn->xmppConn, iq);
    xmpp_stanza_release(iq);
    xmpp_stanza_release(pubsub);
    xmpp_stanza_release(publish);
    xmpp_stanza_release(item);
    xmpp_stanza_release(ns);
    xmpp_stanza_release(custom_text);

    return ret_stat;
}

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
SYSTEM_STATUS XCL_RequestOnlineUserList(XCL_CONN_HANDLE conn, const char *toJid)
{
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;
    char *fromJid = NULL;

    xmpp_stanza_t *iq, *command;

    DIAG_DECLARE_FUNCTION("XCL_RequestOnlineUserList");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_RequestOnlineUserList: toJid:%s, ", toJid));

    iq = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(iq, "iq");

    xmpp_stanza_set_id(iq,"get-online-users-list-1");

    fromJid = xmpp_conn_get_jid(conn->xmppConn);
    xmpp_stanza_set_attribute(iq, "from", fromJid);

    xmpp_stanza_set_attribute(iq, "to", toJid);

    xmpp_stanza_set_type(iq, "set");

    xmpp_stanza_set_attribute(iq, "xml:lang", "en");

    command = xmpp_stanza_new(g_Ctx.pCtx);
    xmpp_stanza_set_name(command, "command");
    xmpp_stanza_set_ns(command,"http://jabber.org/protocol/commands");

    xmpp_stanza_set_attribute(command, "action", "execute");
    xmpp_stanza_set_attribute(command, "node", "http://jabber.org/protocol/admin#get-online-users-list");
    xmpp_stanza_add_child(iq, command);

    xmpp_send(conn->xmppConn, iq);
    xmpp_stanza_release(iq);
    xmpp_stanza_release(command);

    return ret_stat;
}

SYSTEM_STATUS XCL_RegisterOnlineUserListResponseListener(XCL_ONLINE_USER_LIST_RESPONSE_CB callback)
{
    DIAG_DECLARE_FUNCTION("XCL_RegisterOnlineUserListResponseListener");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_RegisterOnlineUserListResponseListener: ::callback[0x%x]",callback));

    NotifyOnlineUserListCallback = callback;

    return XCL_STATUS_OK;
}

static int XCL_Internal_CommandResponseHandler(xmpp_conn_t * const conn,
                                                                xmpp_stanza_t * const stanza,
                                                                void * const userdata)

{
    xmpp_stanza_t *temp_stanza;
    char *command_status = NULL;

    DIAG_DECLARE_FUNCTION("XCL_Internal_CommandResponseHandler");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_Internal_CommandResponseHandler: Response Received"));

    temp_stanza = xmpp_stanza_get_children(stanza);

    if(temp_stanza != NULL)
    {
        command_status = xmpp_stanza_get_attribute(temp_stanza, "status");
        DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_Internal_CommandResponseHandler: status[%s]\n",command_status));
        if(( 0 == strcmp( command_status, "executing")))
        {
            XCL_SubmitOnlineUserListForm(stanza);
        }
        else if(( 0 == strcmp( command_status, "completed")))
        {
            XCL_ParseOnlineUserListResponse(stanza);
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("XCL_Internal_CommandResponseHandler::Error"));
        }
    }
    return 1;
}

static SYSTEM_STATUS XCL_SubmitOnlineUserListForm(xmpp_stanza_t * const stanza_in)
{
    SYSTEM_STATUS ret_stat = XCL_STATUS_OK;
    XCL_CONN_HANDLE conn = NULL;
    char *fromJid = xmpp_stanza_get_attribute( stanza_in, "to" );;
    char *to   = xmpp_stanza_get_attribute( stanza_in, "from" );
    char *session_id = NULL;
    xmpp_stanza_t *iq, *command,*x,*field_1,*field_2,*value_1,*value_2,*temp_stanza,*text_value_1,*text_value_2;

    DIAG_DECLARE_FUNCTION("XCL_SubmitOnlineUserListForm");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_SubmitOnlineUserListForm:"));

    temp_stanza = xmpp_stanza_get_children(stanza_in);
    conn = RNC_XMPP_ADPT_GetXCLConnectionHandle();

    if((temp_stanza != NULL) && (conn != NULL))
    {
        session_id = xmpp_stanza_get_attribute( temp_stanza, "sessionid");
        DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_SubmitOnlineUserListForm:[%s]",session_id));

        iq = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(iq, "iq");
        xmpp_stanza_set_id(iq,"get-online-users-list-2");
        xmpp_stanza_set_attribute(iq, "from", fromJid);
        xmpp_stanza_set_attribute(iq, "to", to);
        xmpp_stanza_set_type(iq, "set");
        xmpp_stanza_set_attribute(iq, "xml:lang", "en");

        command = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(command, "command");
        xmpp_stanza_set_ns(command,"http://jabber.org/protocol/commands");
        xmpp_stanza_set_attribute(command, "node", "http://jabber.org/protocol/admin#get-online-users-list");
        xmpp_stanza_set_attribute(command, "sessionid", session_id);

        x = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(x, "x");
        xmpp_stanza_set_ns(x,"jabber:x:data");
        xmpp_stanza_set_type(x, "submit");

        field_1 = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(field_1, "field");
        xmpp_stanza_set_type(field_1, "hidden");
        xmpp_stanza_set_attribute(field_1, "var", "FORM_TYPE");

        value_1 = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(value_1, "value");

        text_value_1 = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_text(text_value_1, "http://jabber.org/protocol/admin");


        field_2 = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(field_2, "field");
        xmpp_stanza_set_attribute(field_2, "var", "max_items");

        value_2 = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_name(value_2, "value");

        text_value_2 = xmpp_stanza_new(g_Ctx.pCtx);
        xmpp_stanza_set_text(text_value_2, "25");

        xmpp_stanza_add_child(value_1, text_value_1);
        xmpp_stanza_add_child(field_1, value_1);
        xmpp_stanza_add_child(value_2, text_value_2);
        xmpp_stanza_add_child(field_2, value_2);
        xmpp_stanza_add_child(x, field_1);
        xmpp_stanza_add_child(x, field_2);
        xmpp_stanza_add_child(command, x);
        xmpp_stanza_add_child(iq, command);

        xmpp_send(conn->xmppConn, iq);

        xmpp_stanza_release(iq);
        xmpp_stanza_release(command);
        xmpp_stanza_release(x);
        xmpp_stanza_release(field_1);
        xmpp_stanza_release(value_1);
        xmpp_stanza_release(text_value_1);
        xmpp_stanza_release(field_2);
        xmpp_stanza_release(value_2);
        xmpp_stanza_release(text_value_2);
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("XCL_Internal_CommandResponseHandler::Error"));
    }
    return ret_stat;
}

static void XCL_ParseOnlineUserListResponse(xmpp_stanza_t * const stanza)
{
    XCL_ONLINE_USER_LIST online_user_list = {0};
    size_t index = 0;
    xmpp_stanza_t *filed,*value, *temp;

    DIAG_DECLARE_FUNCTION("XCL_ParseOnlineUserListResponse");
    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_ParseOnlineUserListResponse:"));

    temp = xmpp_stanza_get_children(stanza);
    while (temp != NULL)
    {
        if(( 0 == strcmp(xmpp_stanza_get_name(temp), "field")))
        {
            DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_ParseOnlineUserListResponse::field GOT"));
            break;
        }
        else
        {
            temp = xmpp_stanza_get_children(temp);
        }
    }

    if ((temp != NULL) && ((filed = xmpp_stanza_get_next(temp)) != NULL))
    {
        value = xmpp_stanza_get_children(filed);
        while (value!= NULL)
        {
            online_user_list.login_id[index] = xmpp_stanza_get_text(value);
            if(online_user_list.login_id[index] != NULL)
            {
                DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_ParseOnlineUserListResponse::index[%d], ID[%s]\n", index, online_user_list.login_id[index]));
                index++;
                online_user_list.size = index;
            }
            value = xmpp_stanza_get_next(value);
        }

        DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_ParseOnlineUserListResponse:::%d\n",online_user_list.size));

        if(NotifyOnlineUserListCallback != NULL)
        {
           NotifyOnlineUserListCallback(&online_user_list);
        }

        for(index = 0; index < online_user_list.size; index++)
        {
            xmpp_free(g_Ctx.pCtx, online_user_list.login_id[index]);
        }
    }

    DIAG_LOG_INFO( g_rnc_diag_handle, ("XCL_ParseOnlineUserListResponse:: Completed"));
}
#endif /*ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/


