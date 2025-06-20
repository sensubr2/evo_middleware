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

/*System include files*/
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#include "expat.h"

/*Local include files*/
#include "ip_xmpp_adpt.h"
#include "rnc_mt.h"
#include "msg_src.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "xcl.h"
#include "src_adpt_common.h"
#include "upnp_mgr.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "asn1_enc_plugin.h"
#ifdef USE_EVO_MW_ADAPTOR
#include "appeng_tms.h"
#endif

/* @ character which is used to extract the broadcaster name(domain name) from Jabber ID
  * Changes done for evolution
  */
#define IP_XMPP_ADPT_AT_CHAR           '@'

/* The below string is used to extract the broadcaster name(domain name) from Jabber ID
  * Changes done for evolution
  */
#define IP_XMPP_ADPT_DOT_COM_STRING    ".com"

/* This string will be used when local TMS is used
*/
#define IP_XMPP_ADPT_LOCALHOST_STRING  "localhost"

/* This string is used to create JID for pubsub */
#define RNC_PUBSUB_JID_STR       "pubsub."
#define RNC_PUBSUB_JID_STR_LEN   7

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#define IPC_DEFAULT_COMMUNICATION_TIMEOUT   100 /* HTTP query communication timeout */
#define IPC_DEFAULT_STD_ID                  "CISCO_IPC"
#endif

typedef struct XMPP_INIT_PARAMS_tag
{
    RNC_XMPP_ADPT*          this;
    RNC_MSG_SRC_RECIEVER_CB cb;
    uint32_t                prv_data;
} XMPP_INIT_PARAMS;

static RNC_SEM_t    g_terminate_sem;
static XMPP_INIT_PARAMS        data;

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
static void xmpp_ConnectionStatusListner(XCL_ConnectionStatus conn_status, void* userdata);
static void xmpp_MessageListner(XCL_Message *message, uintptr_t userdata);
#else
static void xmpp_ConnectionStatusListner(XCL_ConnectionStatus conn_status, uint32_t userdata);
static void xmpp_MessageListner(XCL_Message *message, uint32_t userdata);
#endif /* ENABLE_LP64_SUPPORT */
static void xmpp_logout(void *data, size_t len);
static void xmpp_term(void *data, size_t len);
static void xmpp_login(void *data, size_t len);
static void xmpp_retryCb(void *data, size_t dataLen);
static void parseXML(RNC_XMPP_ADPT * this, const char * xml_string, size_t len);
static void xml_start(void *userData, const char *name, const char **atts);
static void xml_end(void *userData, const char *name);
static void xml_dataHandler(void *userData, const XML_Char *s, int len);
static void xmpp_init(void *data, size_t dataLen);
#ifdef  ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
static RNC_MSG_STAT init_ip_configuration(RNC_XMPP_ADPT* this);
static void xmpp_createnode(RNC_XMPP_ADPT *this, const char *nodeName);
#endif
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
static void xmpp_subscribenode(RNC_XMPP_ADPT *this, const char *nodeName);
static void xmpp_publishnode(RNC_XMPP_ADPT *this, const char *nodeName, const char *nsName, const char *nsURL, const char *payloadTitle, const char *messagePayload);
static RNC_MSG_STAT xmpp_setpubsub_jid(RNC_XMPP_CONFIG* conf, char* ip_address);
#endif
static void HeartbeatCb(void* userData, size_t dataLen);
static RNC_MSG_STAT XmppAdptSetTimer(RNC_XMPP_ADPT *this,uint32_t time_milli);
static RNC_MSG_STAT init_configuration(RNC_XMPP_ADPT* this);
static void free_configuration(RNC_XMPP_ADPT* this);
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/

RNC_MSG_STAT RNC_XMPP_ADPT_HandleIPUpdate(void)
{
    RNC_MSG_STAT stat = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_HandleIPUpdate");

    stat = RNC_XMPP_ADPT_Term(data.this, true);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_Term::stat[%d]",stat));

    stat |= RNC_XMPP_ADPT_Init(data.this, data.cb, data.prv_data);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_Init::stat[%d]",stat));

   RNC_CFG_GetAndSetXMPPConfiguration();
   DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_CFG_GetAndSetXMPPConfiguration::Done"));

   return stat;
}
#ifdef UPDATE_PANORAMA_SERVERS_PORT
void xmpp_adptr_logout(void)
{
    DIAG_DECLARE_FUNCTION("xmpp_adptr_logout");
    RNC_XMPP_ADPT   *xmpp_ptr=NULL;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp_adptr_logout: Entry"));


    xmpp_ptr = (RNC_XMPP_ADPT*)(data.this);

    if(xmpp_ptr != NULL)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp_adptr_logout:  state : %d !!\n",xmpp_ptr->state));
        if(RNC_XMPP_STATE_Connected == xmpp_ptr->state)
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp_adptr_logout: currently in RMC_XMPP_CONNECTED... logging out ....."));
            XCL_logout(xmpp_ptr->conn_handle);
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp_adptr_logout: Exit"));
}
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
RNC_MSG_STAT RNC_XMPP_ADPT_RequestOnlineUserList(void)
{
    char ip_address_string[IPV4_ADDRESS_STRING_LENGTH] = {0};
    RNC_MSG_STAT stat = RNC_MSG_STATUS_FAILURE;
    SYSTEM_STATUS xcl_stat = XCL_STATUS_ERR;

    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_RequestOnlineUserList");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_RequestOnlineUserList :: Entry"));

    if((RNC_XMPP_STATE_Connected == data.this->state ) &&
        (UPNP_MGR_GetIPv4AddressAsString(ip_address_string) != SYSTEM_STATUS_NOT_OK ))
    {
        xcl_stat = XCL_RequestOnlineUserList(data.this->conn_handle, ip_address_string);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_RequestOnlineUserList :: XCL_RequestOnlineUserList::stat[%d]",xcl_stat));
        if(xcl_stat == XCL_STATUS_OK)
        {
            stat = RNC_MSG_STATUS_OK;
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_RequestOnlineUserList :: stat[%d]",stat));
    return stat;
}

RNC_MSG_STAT RNC_XMPP_ADPT_RegisterOnlineUserListResponseListener(XCL_ONLINE_USER_LIST_RESPONSE_CB callback)
{
    RNC_MSG_STAT stat = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_RegisterOnlineUserListResponseListener");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_RegisterOnlineUserListResponseListener::callback[0x%x]",callback));

    XCL_RegisterOnlineUserListResponseListener(callback);

    return stat;
}

XCL_CONN_HANDLE RNC_XMPP_ADPT_GetXCLConnectionHandle(void)
{
	return data.this->conn_handle;
}
#endif /*ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/

RNC_MSG_STAT RNC_XMPP_ADPT_Init(RNC_XMPP_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data)
{
    RNC_MSG_STAT                   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    data.this               = this;
    data.cb                 = cb;
    data.prv_data           = prv_data;

    if( RNC_XMPP_STATE_None == this->state )
    {
#ifdef ENABLE_LP64_SUPPORT
        xmpp_init( &data, sizeof(XMPP_INIT_PARAMS) );
#else
        xmpp_init( &data, sizeof(XMPP_INIT_PARAMS*) );
#endif /*ENABLE_LP64_SUPPORT*/
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("delayed for 1 second"));
        stat = RNC_MT_DelayedCallByRef( xmpp_init, (const void*)&data, 1000, &this->timer_handle );
    }
    return stat;
}

static void xmpp_init(void *data, size_t dataLen)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    RNC_ADPTR_NFY       nfy;
    XMPP_INIT_PARAMS*   p = (XMPP_INIT_PARAMS*)data;
    DIAG_DECLARE_FUNCTION("xmpp_init");

    if( RNC_XMPP_STATE_None == p->this->state )
    {
        memset( p->this, 0u, sizeof(RNC_XMPP_ADPT) );
        p->this->conn_handle = XCL_CONN_HANDLE_INVALID;
        p->this->cb = p->cb;
        p->this->user_data = p->prv_data;
        p->this->state = RNC_XMPP_STATE_Idle;
        p->this->timer_handle = 0u;
        /*  */
        XCL_init();

        p->this->conn_handle = XCL_CreateConn();
        /* TODO: Error handling??? */

        /* For fixing Warning Type - [-Wpointer-to-int-cast] */
        #ifdef  ENABLE_LP64_SUPPORT
          XCL_RegisterConnectionStatusChangeListner( p->this->conn_handle, xmpp_ConnectionStatusListner, (uintptr_t)p->this );
        #else
          XCL_RegisterConnectionStatusChangeListner( p->this->conn_handle, xmpp_ConnectionStatusListner, (uint32_t)p->this );
        #endif /* ENABLE_LP64_SUPPORT */
        status = init_configuration( p->this ); E(status);
#ifdef  ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        status |= init_ip_configuration( p->this ); E(status);
#endif

        if( RNC_MSGSRC_IsTimeAvaileble() )
        /* If not the first registration is made on obtaining E_RNC_ADPTR_NFY_TYPE_TIME_AVAILABLE notification. */
        {
            nfy.type = E_RNC_ADPTR_NFY_TYPE_RE_REGISTRATION;
            nfy.val = 0;
            (void)RNC_MSGSRC_NotifyAll( nfy );
            p->this->state = RNC_XMPP_STATE_Registering;
        }

        DIAG_LOG_INFO(g_rnc_diag_handle, ("OK"));
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("delayed for 1 second"));
        status = RNC_MT_DelayedCallByRef( xmpp_init, (const void*)&data, 1000, &p->this->timer_handle );
    }

E_EXIT:
    return;
}

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

SYSTEM_STATUS RNC_Update_ServerIPAddress(char *server_ip_address)
{
    SYSTEM_STATUS                   stat = RNC_CFG_STATUS_OK;
    RNC_MSG_STAT                    rnc_stat = RNC_MSG_STATUS_OK;
    RNC_CFG_XMPP_CONFIGURATION      l_xmpp_configuration = {0U};
    uint32_t                        ipAddrLen = 0, totalStrLen = 0;
    char                            url_string[URI_MAX_LEN] = {0,};

    DIAG_DECLARE_FUNCTION("RNC_Update_ServerIPAddress");

    /* First freeup the resources of the earlier XMPP session and then initiate the XMPP login */
    E_AB_CND(NULL!=data.this);
    if(RNC_XMPP_ADPT_GetState() > RNC_XMPP_STATE_Idle)
    {
        E_AB_CND(NULL!=data.cb);
        rnc_stat = RNC_XMPP_ADPT_Term(data.this, true);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_Term::rnc_stat[%d]",rnc_stat));

        rnc_stat |= RNC_XMPP_ADPT_Init(data.this, data.cb, data.prv_data);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_Init::rnc_stat[%d]",rnc_stat));
    }

    stat = RNC_CFG_GetXMPPConfiguration(&l_xmpp_configuration);E_AB(stat);
    ipAddrLen = strlen(server_ip_address) + 1;
    totalStrLen = ipAddrLen + 12; /* connection manager addr will be in format xmpp:IP:PORT_NO  */
    l_xmpp_configuration.connectionManagerAddress = RNC_UTILS_Alloc(totalStrLen);
    E_AB_CND(NULL != l_xmpp_configuration.connectionManagerAddress);
    snprintf( l_xmpp_configuration.connectionManagerAddress, totalStrLen, "xmpp:%s:5222", server_ip_address);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("pConnectionManagerAddress [%s]", l_xmpp_configuration.connectionManagerAddress));

    stat = RNC_CFG_SetXMPPConfiguration( &l_xmpp_configuration ); E(stat);
    E_AB_CND(NULL != l_xmpp_configuration.connectionManagerAddress);

    /* Copy the ip details in the pubsub id as well as in the connection manager address */
    E_AB_CND(NULL!=data.this->conf);
    stat = xmpp_setpubsub_jid(data.this->conf, server_ip_address);E_AB(stat);

    (void)snprintf((char*)url_string, URI_MAX_LEN, "http://%s:%d",(char*)server_ip_address, RNC_UTILS_GetGWServerPortno());
    DIAG_LOG_INFO(g_rnc_diag_handle, (" URL [%s]", url_string));
    RNC_CFG_SetOnDemandServerURLChar(url_string);
    RNC_CFG_SetCpeIdStr(IPC_DEFAULT_STD_ID);
    RNC_CFG_SetODSCommunicationTimeOut(RNC_UTILS_GetConnectionTimeOut(IPC_DEFAULT_COMMUNICATION_TIMEOUT));
E_EXIT:
    RNC_UTILS_CheckFreeSetNull(&(l_xmpp_configuration.broadcaster));
    RNC_UTILS_CheckFreeSetNull(&(l_xmpp_configuration.pubsubNodes));
    RNC_UTILS_CheckFreeSetNull(&(l_xmpp_configuration.connectionManagerAddress));

    return stat;

}
#endif

RNC_MSG_STAT RNC_XMPP_ADPT_Term(RNC_XMPP_ADPT *this, bool synchronous_term_needs)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_Term");

    this->synchronous_term = synchronous_term_needs;
    RNC_MT_DelayedCallCancel( &this->timer_handle, true );

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. Synchronous term needs? -- %s", this->synchronous_term ? "YES":"NO"));

    if( this->synchronous_term )
    {
        stat = RNC_UTILS_CreateSem( &g_terminate_sem ); E(stat);
    }

    (void)RNC_MT_CallByVal( xmpp_logout, (const void*)&this, sizeof(RNC_XMPP_ADPT*) );

    if( this->synchronous_term )
    {
        (void)RNC_UTILS_LockSem( &g_terminate_sem );

        (void)RNC_MT_CallByVal( xmpp_term, (const void*)&this, sizeof(RNC_XMPP_ADPT*) );
        (void)RNC_UTILS_LockSem( &g_terminate_sem );
        (void)RNC_UTILS_DestroySem( &g_terminate_sem );
    }

E_EXIT:
    LOG_F_ENDED(stat);
    return stat;
}

void RNC_XMPP_ADPT_StatusUpdate(RNC_XMPP_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val)
{
    uint32_t                    actualLength = 0;
    SYSTEM_STATUS               status = RNC_MSG_STATUS_OK;
    RNC_CFG_XMPP_CONFIGURATION  *pXmppConfiguration = (RNC_CFG_XMPP_CONFIGURATION*)val;
    bool                        is_stat_update = false;
    char                        *temp_address = NULL;
    char                         *temp = NULL, *saveptr=NULL, *error=NULL;
    char                        *at_char_str = NULL;
    char                        *dot_com_str = NULL;
    size_t                      broadcaster_str_len = 0;

    RNC_ADPTR_NFY               nfy;
    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_StatusUpdate");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start %d", type));
    E_AB_CND(NULL!=this);
    E_AB_CND( (E_RNC_ADPTR_NFY_TYPE_UNDEF < type)&&(type < E_RNC_ADPTR_NFY_TYPE_LAST ) );
    E_CND(RNC_XMPP_STATE_None!=this->state);

    switch( type )
    {
    case E_RNC_ADPTR_NFY_TYPE_TIME_AVAILABLE:
        DIAG_LOG_INFO( g_rnc_diag_handle,("E_RNC_ADPTR_NFY_TYPE_TIME_AVAILABLE"));
        is_stat_update = true;
        break;

    case E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION:
        {
            size_t len;
            uint32_t port;
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
            char     ip_address_string[IPV4_ADDRESS_STRING_LENGTH] = {0};
            uint16_t noofargs_count = 0, nodestrlen = 0;
            char     *dupstr = NULL;
            char     *strdelim = ",", *strparse = NULL;
            errno_t  err_status = EINVAL;
#endif

            E_AB_CND(NULL!=pXmppConfiguration);
            E_CND(NULL!=this->conf);

            this->conf->connectionManagerPort = 5222;            /* Set first the default port, can be override later by the address string */
            this->connectionManagerRetries = pXmppConfiguration->connectionManagerRetries;
            this->conf->connectionManagerTimeout = pXmppConfiguration->connectionManagerTimeout;

            DIAG_LOG_INFO( g_rnc_diag_handle, ("retries: %d",pXmppConfiguration->connectionManagerRetries) );
            DIAG_LOG_INFO( g_rnc_diag_handle, ("timeout: %d",pXmppConfiguration->connectionManagerTimeout) );
            /* Parse Connection Manager address */
            actualLength = strlen( pXmppConfiguration->connectionManagerAddress );
            E_SET(( 0 < actualLength ), status, RNC_MSG_STATUS_FAILURE);

            DIAG_LOG_INFO( g_rnc_diag_handle, ("Connection Manager: %s",pXmppConfiguration->connectionManagerAddress) );
            temp_address =  RNC_UTILS_Alloc( actualLength + 1 );
            E_AB_CND( NULL != temp_address );
            memcpy( temp_address, pXmppConfiguration->connectionManagerAddress, actualLength + 1 );

            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pConnectionManagerAddress );

            /* Validate the minimum address size ( 4 (xmpp) + 1(:) + 1 (at least one charater as the domain name) */
            if( 0 != strncmp( "xmpp:", temp_address, 5 ) )
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("========================================================================="));
                DIAG_LOG_ERROR(g_rnc_diag_handle, (" The address format is as follow: xmpp:<address>[:port]"));
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("    Where <address> could be:"));
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("        1. Domain name ( For example: yyy.fff.com )"));
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("        2. IPV4 ( ddd.ddd.ddd.ddd )"));
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("        3. IPV6 ( [xx:xx:...:xx] ) (The square parentheses indicate IPV6)"));
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("========================================================================="));
                E_GO_ERR;
            }

            if ( '[' == temp_address[ 5 ] )
            {
                /* IPV6 */
                temp = strtok_r( temp_address + 6, "]", &saveptr );
            }
            else
            {
                /* Domain Name or IPV4 */
                temp = strtok_r( temp_address + 5, ":", &saveptr );
            }

#ifdef  ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
            if(!strcmp(temp, IP_XMPP_ADPT_LOCALHOST_STRING))
            {
               /* Ignore the hardcoded address given in the config file. Check if localhost is given, replace with the STB IP */
               if(UPNP_MGR_GetIPv4AddressAsString(ip_address_string) != SYSTEM_STATUS_NOT_OK)
               {
                   actualLength = strlen(ip_address_string);
                   this->conf->pConnectionManagerAddress = RNC_UTILS_Alloc( actualLength + 1 );
                   E_AB_CND(NULL != this->conf->pConnectionManagerAddress);
                   memcpy( this->conf->pConnectionManagerAddress, ip_address_string, (size_t)actualLength );
                   this->conf->pConnectionManagerAddress[ actualLength ] = '\0';
                   DIAG_LOG_INFO(g_rnc_diag_handle, ("conf->pConnectionManagerAddress %s", this->conf->pConnectionManagerAddress));
               }
            }
            else
#endif
            {
               E_AB_CND( NULL != temp );

               len = strlen( temp );
               this->conf->pConnectionManagerAddress = RNC_UTILS_Alloc( len + 1 );
               strncpy( this->conf->pConnectionManagerAddress, temp, len + 1 );
            }
            temp = strtok_r( NULL, ":", &saveptr );
            if ( ( NULL != temp ) && ( '\0' != *temp ) )
            {
                port = (uint32_t)strtol( temp, &error, 10 );
                /* Set the port only if it was valid string - otherwise stay with the default */
                if ( '\0' == *error )
                {
                    this->conf->connectionManagerPort = port;
                }
            }

            /* Set the broadcaster name */
            actualLength = strlen( pXmppConfiguration->broadcaster );
            E_SET(( 0 < actualLength ), status, RNC_MSG_STATUS_FAILURE);
            DIAG_LOG_INFO( g_rnc_diag_handle, ("Broadcaster: %s",pXmppConfiguration->broadcaster) );
            this->pBroadcaster = RNC_UTILS_ReAlloc( (void*)this->pBroadcaster, actualLength + 1 );
            E_AB_CND(NULL != this->pBroadcaster);
            memcpy( this->pBroadcaster, pXmppConfiguration->broadcaster, actualLength + 1 );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
            /* Parse the pubsub nodes here
               Pubsub nodes are stored in a string array in the config file, parse and copy it in string array here */
            this->conf->maxNoOfNodesSupported = pXmppConfiguration->maxNoOfNodesSupported;
            noofargs_count = 0;
            nodestrlen = strlen(pXmppConfiguration->pubsubNodes) + 1;
            dupstr = RNC_UTILS_Alloc( nodestrlen );
            E_SET(( NULL != dupstr ), status, RNC_MSG_STATUS_FAILURE);
            memset(dupstr, 0x00, nodestrlen);
            strncpy(dupstr, pXmppConfiguration->pubsubNodes, nodestrlen);
            strparse = strtok(dupstr, strdelim);
            while((strparse != NULL) && (noofargs_count < this->conf->maxNoOfNodesSupported))
            {
               nodestrlen = strlen(strparse) + 1;
               RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPubsubNodes[noofargs_count] );
               this->conf->pPubsubNodes[noofargs_count] = RNC_UTILS_Alloc( nodestrlen );
               E_SET(( NULL != this->conf->pPubsubNodes[noofargs_count] ), status, RNC_MSG_STATUS_FAILURE);
               err_status = strncpy_s((char *)this->conf->pPubsubNodes[noofargs_count], nodestrlen, strparse, nodestrlen - 1);
               E_AB_CND( EOK == err_status );
               DIAG_LOG_INFO( g_rnc_diag_handle, ("Pubsub Nodes[%d]: %s",noofargs_count, this->conf->pPubsubNodes[noofargs_count]) );
               noofargs_count++;
               strparse = strtok(NULL, strdelim);
            }
            this->conf->connectionManagerNoOfPubsubNodes = noofargs_count;
            DIAG_LOG_INFO( g_rnc_diag_handle, ("No Of Pubsub Nodes: %d",this->conf->connectionManagerNoOfPubsubNodes) );
            RNC_UTILS_CheckFreeSetNull( (void**)&dupstr );
#endif

            /* Indicate status changed */
            is_stat_update = true;
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_XMPP_PASSWORD:
        actualLength = strlen( (const char*)val );
        this->conf->pPassword = RNC_UTILS_ReAlloc( (void*)this->conf->pPassword, actualLength + 1 );
        E_AB_CND(NULL != this->conf->pPassword);
        memcpy( this->conf->pPassword, val, (size_t)actualLength );
        this->conf->pPassword[ actualLength ] = '\0';
        is_stat_update = true;
        break;
    case E_RNC_ADPTR_NFY_TYPE_XMPP_JID:
        actualLength = strlen( val );
        E_SET(( 0 < actualLength ), status, RNC_MSG_STATUS_FAILURE);

        temp_address =  RNC_UTILS_Alloc( actualLength + 1 );
        E_AB_CND( NULL != temp_address );
        memcpy( temp_address, val, actualLength + 1 );
        temp_address[actualLength] = '\0';                /* Ensure NULL terminate string - for Klocwork  */
        temp = strtok_r( temp_address, "/", &saveptr );
        E_AB_CND( NULL != temp );
        actualLength = strlen( temp );
        E_SET(( 0 < actualLength ), status, RNC_MSG_STATUS_FAILURE);
        this->conf->pMyJid = RNC_UTILS_ReAlloc( (void*)this->conf->pMyJid, actualLength + 1 );
        E_AB_CND(NULL != this->conf->pMyJid);
        memcpy( this->conf->pMyJid, temp, actualLength + 1 );

        /* Getting broadcaster from Jabber ID itself */
        at_char_str = strchr(this->conf->pMyJid, IP_XMPP_ADPT_AT_CHAR);
        if (NULL != at_char_str)
        {
            dot_com_str = strstr(this->conf->pMyJid, IP_XMPP_ADPT_DOT_COM_STRING);
            if (NULL != dot_com_str)
            {
                broadcaster_str_len = (size_t)(dot_com_str - (at_char_str+1));
                this->pBroadcaster = RNC_UTILS_ReAlloc( (void*)this->pBroadcaster, broadcaster_str_len + 1);
                E_AB_CND(NULL != this->pBroadcaster);

                memset(this->pBroadcaster, 0x00, broadcaster_str_len+1);
                memcpy(this->pBroadcaster, at_char_str+1, broadcaster_str_len);
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Broadcaster:%s", this->pBroadcaster));
            }
            else
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("Couldn't able to find '.com' string"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Couldn't able to find '@' char"));
        }

        temp = strtok_r( NULL, "/", &saveptr );
        E_AB_CND( NULL != temp );
        actualLength = strlen( temp );
        E_SET(( 0 < actualLength ), status, RNC_MSG_STATUS_FAILURE);
        this->conf->pMyResource = RNC_UTILS_ReAlloc( (void*)this->conf->pMyResource, actualLength + 1 );
        E_AB_CND(NULL != this->conf->pMyResource);
        memcpy( this->conf->pMyResource, temp, actualLength + 1 );

        is_stat_update = true;
        break;
    default:
        break;
    }

    if( is_stat_update )
    {
        if( ( RNC_XMPP_STATE_Idle == this->state ) &&
#ifndef ENABLE_RNC_CLIENT_LOGIN_WITHOUT_TIME
            RNC_MSGSRC_IsTimeAvaileble() &&
#endif /* ENABLE_RNC_CLIENT_LOGIN_WITHOUT_TIME */
            ( NULL != this->conf->pConnectionManagerAddress ) &&
            ( NULL != this->pBroadcaster ) )
        {
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPassword );
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyJid );
            nfy.type = E_RNC_ADPTR_NFY_TYPE_RE_REGISTRATION;
            nfy.val = 0;
            (void)RNC_MSGSRC_NotifyAll( nfy );
            this->state = RNC_XMPP_STATE_Registering;
        }
        else if( ( RNC_XMPP_STATE_Registering == this->state ) &&
            ( NULL != this->conf->pConnectionManagerAddress ) &&
            ( NULL != this->pBroadcaster ) &&
            ( NULL != this->conf->pPassword ) &&
            ( NULL != this->conf->pMyJid ) &&
            ( NULL != this->conf->pMyResource ) )
        {
            this->state = RNC_XMPP_STATE_Registered;
            (void)RNC_MT_CallByVal( xmpp_login, (const void*)&this, sizeof(RNC_XMPP_ADPT*) );
        }
    }

E_EXIT:
    RNC_UTILS_CheckFreeSetNull( (void**)&temp_address );
    if( !IS_OK(status) )
    {
        switch( type )
        {
        case E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION:
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pConnectionManagerAddress );
            RNC_UTILS_CheckFreeSetNull( (void**)&this->pBroadcaster );
            break;
        case E_RNC_ADPTR_NFY_TYPE_XMPP_PASSWORD:
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPassword );
            break;
        case E_RNC_ADPTR_NFY_TYPE_XMPP_JID:
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyJid );
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyResource );
            break;
        default:
            break;
        }
    }
    LOG_F_ENDED( status );
    return;
}

/* ============== Private functions implementations =========================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
static void xmpp_MessageListner(XCL_Message *message, uintptr_t userdata)
#else
static void xmpp_MessageListner(XCL_Message *message, uint32_t userdata)
#endif /* ENABLE_LP64_SUPPORT */

{
    RNC_XMPP_ADPT       *this = (RNC_XMPP_ADPT*)userdata;
    DIAG_DECLARE_FUNCTION("xmpp_MessageListner");

    E_AB_CND(NULL!=this);
    if( message->len <= 64 )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("XMPP_Message[%u] %s", message->len, message->payload));
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("XMPP_Message[%u] p:0x%08X", message->len, message->payload));
    }

    parseXML( this, (const char*)message->payload, (uint32_t)message->len );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
static void xmpp_ConnectionStatusListner(XCL_ConnectionStatus conn_status, void* userdata)
#else
static void xmpp_ConnectionStatusListner(XCL_ConnectionStatus conn_status, uint32_t userdata)
#endif /* ENABLE_LP64_SUPPORT */
{
    RNC_XMPP_ADPT       *this = (RNC_XMPP_ADPT*)userdata;
    RNC_ADPTR_NFY        nfy;
    XCL_MessageFilter    filter = { .ns =IP_XMPP_TMS_NS,
                                    .to=NULL,
                                    .from=NULL,
                                    .nodeId=NULL,
                                    .messageType = XCL_MessageType_Simple };
    static char          from[JID_MAX_LEN+1];
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    uint16_t             noofnodes = 0;
#endif
    DIAG_DECLARE_FUNCTION("xmpp_ConnectionStatusListner");

    E_AB_CND(NULL!=this);
    switch( conn_status )
    {
    case XCL_Connection_Connected:          /* The server connection established */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("XCL_Connection_Connected"));

        filter.to  = NULL;              /* There is no validatation for the 'to' field*/
        filter.from = from;                  /* Filter by message from */

        /* Regsiter for PubSub messages */
        filter.messageType = XCL_MessageType_PubSub;
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
        /* Register for the callback with the IP filter */
        snprintf( from, JID_MAX_LEN, "%s", this->conf->pPubsubJid );
#else
        snprintf( from, JID_MAX_LEN, "pubsub.%s.com", this->pBroadcaster );
#endif
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Register pubsub callback. Filter from:\"%s\", to:\"%s\"", filter.from, filter.to));
        /* For fixing Warning Type - [-Wpointer-to-int-cast] */
        #ifdef  ENABLE_LP64_SUPPORT
          XCL_RegisterMessageCallback( this->conn_handle, xmpp_MessageListner, &filter, (uintptr_t)this );
        #else
          XCL_RegisterMessageCallback( this->conn_handle, xmpp_MessageListner, &filter, (uint32_t)this );
        #endif /* ENABLE_LP64_SUPPORT */

        /* Register for Unique Message */
        filter.messageType = XCL_MessageType_Simple;
        snprintf( from, JID_MAX_LEN, "tms*@*");    /*Not considering the broadcaster. This change is done in order to receive messages from any broadcaster. In case broadcaster is needed, end to end implementation has to be done*/

        DIAG_LOG_INFO(g_rnc_diag_handle, ("Register simple callback. Filter from:\"%s\", to:\"%s\"", filter.from, filter.to));
       /* For fixing Warning Type - [-Wpointer-to-int-cast] */
       #ifdef  ENABLE_LP64_SUPPORT
          XCL_RegisterMessageCallback( this->conn_handle, xmpp_MessageListner, &filter, (uintptr_t)this );
       #else
          XCL_RegisterMessageCallback( this->conn_handle, xmpp_MessageListner, &filter, (uint32_t)this );
       #endif /* ENABLE_LP64_SUPPORT */
        /* As required after connected succefully - get messages via http */
        nfy.type = E_RNC_ADPTR_NFY_TYPE_PLS_GET_MSGS;
        nfy.val = 0;
        (void)RNC_MSGSRC_NotifyAll( nfy );
        this->state = RNC_XMPP_STATE_Connected;
        this->currNumOfRetries = 0;
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        /* Create the pubsub nodes here which are read from the config file.  */
        for(noofnodes = 0 ; noofnodes < this->conf->connectionManagerNoOfPubsubNodes; noofnodes++)
        {
            RNC_XMPP_ADPT_Createnode(this->conf->pPubsubNodes[noofnodes]);
        }
#endif
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        /* Subscribe for the events for the given pubsub nodes here which were read from the config file.  */
        for(noofnodes = 0 ; noofnodes < this->conf->connectionManagerNoOfPubsubNodes; noofnodes++)
        {
            RNC_XMPP_ADPT_Subscribenode(this->conf->pPubsubNodes[noofnodes]);
        }
#endif
#ifdef USE_EVO_MW_ADAPTOR
        APPENGINE_TMS_XmppConnectionStatusUpdate(TRUE);
#endif
        break;

    case XCL_Connection_Disconnected:       /* The active connection with the server was dropped either by communication or stream error */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("XCL_Connection_Disconnected"));

        if ( RNC_XMPP_STATE_Connecting == this->state )
        {
            this->state = RNC_XMPP_STATE_Disconnected;
            if( this->currNumOfRetries < this->connectionManagerRetries )
            {
                (void)RNC_MT_DelayedCallByRef( xmpp_retryCb,
                                            (void*)this,
                                            this->conf->connectionManagerTimeout * MSEC,
                                            &this->timer_handle );
            }
            else
            {
                RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPassword );
                RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyJid );
                nfy.type = E_RNC_ADPTR_NFY_TYPE_RE_REGISTRATION;
                nfy.val = 0;
                (void)RNC_MSGSRC_NotifyAll( nfy );
                this->state = RNC_XMPP_STATE_Registering;
                this->currNumOfRetries = 0;
            }
        }
        else if ( RNC_XMPP_STATE_Connected == this->state )
        {
            this->state = RNC_XMPP_STATE_Disconnected;
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPassword );
            RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyJid );
            this->state = RNC_XMPP_STATE_Idle;
            nfy.type = E_RNC_ADPTR_NFY_TYPE_RE_REGISTRATION;
            nfy.val = 0;
            (void)RNC_MSGSRC_NotifyAll( nfy );
            this->state = RNC_XMPP_STATE_Registering;
        }
        else if ( RNC_XMPP_STATE_Terminating == this->state )
        {
            if( this->synchronous_term )
            {
                (void)RNC_UTILS_UnlockSem( &g_terminate_sem );
            }
            else
            {
                (void)RNC_MT_CallByVal( xmpp_term, (const void*)&this, sizeof(RNC_XMPP_ADPT*) );
            }
        }
#ifdef USE_EVO_MW_ADAPTOR
        APPENGINE_TMS_XmppConnectionStatusUpdate(FALSE);
#endif
        break;
    case XCL_Connection_ConnectionFailed:   /* The connection attempting to the server failed */
    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("conn_status:%u[0x08X]", conn_status, conn_status));
        break;
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void xmpp_logout(void *data, size_t len)
{
    RNC_XMPP_ADPT *this = (*(RNC_XMPP_ADPT**)data);
    DIAG_DECLARE_FUNCTION("xmpp_logout");
    E_AB_CND(NULL!=this);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    if ( RNC_XMPP_STATE_Connected == this->state )
    {
        this->state = RNC_XMPP_STATE_Terminating;
        XCL_logout( this->conn_handle );
    }
    else
    {
        this->state = RNC_XMPP_STATE_Terminating;
        if( this->synchronous_term )
        {
            (void)RNC_UTILS_UnlockSem( &g_terminate_sem );
        }
        else
        {
            (void)RNC_MT_CallByVal( xmpp_term, (const void*)&this, sizeof(RNC_XMPP_ADPT*) );
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void xmpp_term(void *data, size_t len)
{
    RNC_XMPP_ADPT *this = (*(RNC_XMPP_ADPT**)data);
    DIAG_DECLARE_FUNCTION("xmpp_term");
    E_AB_CND(NULL!=this);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    XCL_ReleaseConn( this->conn_handle );
    XCL_term();
    free_configuration( this );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->pBroadcaster );
    this->state = RNC_XMPP_STATE_None;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("End Of Terminate"));

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( this->synchronous_term )
    {
        (void)RNC_UTILS_UnlockSem( &g_terminate_sem );
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_UTILS_UnlockSem:: Done"));
     }
    return;
}

static void HeartbeatCb(void* userData, size_t dataLen)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    RNC_XMPP_ADPT   *this =  (RNC_XMPP_ADPT*)userData;
    uint32_t timer = 0;
    DIAG_DECLARE_FUNCTION("HeartbeatCb");
    if(this != NULL)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC-XMPP state: %d",this->state));
        if(this->state == RNC_XMPP_STATE_Connecting)
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("Timing out in connecting state , Retrigerring the time for 5 mins \n"));
            XCL_logout( this->conn_handle );
            timer = RNC_UTILS_GetXMPPTimer();
            status = XmppAdptSetTimer(this, (timer*MSEC));
         }
      }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Timer re-trigger status %d",status));
    RNC_DIAG_ASSERT_STAT_IS_OK(status);
}
static RNC_MSG_STAT XmppAdptSetTimer(RNC_XMPP_ADPT *this,uint32_t time_milli)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_SetTimer");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Configuring Timer for monitoring xmpp connection "));

    if ( time_milli <=0 )
    {
        status = RNC_MSG_STATUS_FAILURE;
        return status;
    }

    /*First cancel the previous timer if exist*/
    RNC_MT_DelayedCallCancel( &this->timer_handle, false );

    status = RNC_MT_DelayedCallByRef(HeartbeatCb, (void*)this, time_milli, &this->timer_handle);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Timer trigger status %d",status));

    RNC_DIAG_ASSERT_STAT_IS_OK(status);
    return status;
}

static void xmpp_login(void *data, size_t len)
{
    RNC_XMPP_ADPT   *this = (*(RNC_XMPP_ADPT**)data);
    uint32_t timer = 0;

    DIAG_DECLARE_FUNCTION("xmpp_login");

#ifndef ENABLE_XCL_SSL_SUPPORT
    uint32_t xmpp_port_offset = 0;
    xmpp_port_offset = RNC_UTILS_GetXMPPPortOffset();
    DIAG_LOG_INFO(g_rnc_diag_handle, ("xmpp_login :: xmpp_port_offset :: Value :: %d", xmpp_port_offset));
#endif

    E_AB_CND(NULL!=this);
    E_CND(RNC_XMPP_STATE_Connecting!=this->state);
    E_CND(RNC_XMPP_STATE_Connected!=this->state);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("jid:\"%s\"", this->conf->pMyJid));

    DIAG_LOG_INFO(g_rnc_diag_handle, ("resource:%s", this->conf->pMyResource));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ConnectionManagerAddress:%s", this->conf->pConnectionManagerAddress));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("connectionManagerPort:%u", this->conf->connectionManagerPort));

#ifdef UPDATE_PANORAMA_SERVERS_PORT
    if(EVO_PAN_IsReportingDisabled()== TRUE)
    {
        uint16_t port = 0;

        port = this->conf->connectionManagerPort + 2;

        DIAG_LOG_INFO(g_rnc_diag_handle, ("Modified XMPP Port: \t%d\n",port));
                XCL_login( this->conn_handle,
                            this->conf->pMyJid, /*"bob@ant.il.nds.com"*/
                            this->conf->pPassword, /* password */
                            this->conf->pMyResource, /* "resource" */
                            this->conf->pConnectionManagerAddress/*"ant.il.nds.com"*/,
#ifdef ENABLE_XCL_SSL_SUPPORT
                            port, true );
#else
                            port+xmpp_port_offset, false );
#endif
    }
    else
#endif
    {
        XCL_login( this->conn_handle,
                    this->conf->pMyJid, /*"bob@ant.il.nds.com"*/
                    this->conf->pPassword, /* password */
                    this->conf->pMyResource, /* "resource" */
                    this->conf->pConnectionManagerAddress/*"ant.il.nds.com"*/,
#ifdef ENABLE_XCL_SSL_SUPPORT
                    this->conf->connectionManagerPort, true );
#else
                    this->conf->connectionManagerPort+xmpp_port_offset, false );
#endif
    }

    this->state = RNC_XMPP_STATE_Connecting;
    timer = RNC_UTILS_GetXMPPTimer();
    XmppAdptSetTimer(this,(timer*MSEC));

E_EXIT:
    return;
}

static void xmpp_retryCb(void *data, size_t dataLen)
{
    RNC_XMPP_ADPT       *this = (RNC_XMPP_ADPT*)data;
    DIAG_DECLARE_FUNCTION("xmpp_retryCb");

    E_AB_CND(NULL!=this);

    this->currNumOfRetries++;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Retry connect to XMPP server."));
    xmpp_login( (void*)&this, sizeof(RNC_XMPP_ADPT*) );

E_AB_EXIT_LABEL /* special macro for "no warn" */
     return;
}

static void parseXML(RNC_XMPP_ADPT * this, const char * xml_string, size_t len)
{
    enum XML_Error                err;
    XML_Memory_Handling_Suite    mhs;
    XML_Parser                    parser;
    DIAG_DECLARE_FUNCTION("parseXML");

    mhs.malloc_fcn = __CtxAlloc;
    mhs.realloc_fcn = __CtxReAlloc;
    mhs.free_fcn = __voidCtxFree;
    parser = XML_ParserCreate_MM( NULL, &mhs, ":" );
    E_AB_CND( NULL != parser );
    XML_SetUserData( parser, this );
    XML_SetElementHandler( parser, xml_start, xml_end );
    XML_SetCharacterDataHandler( parser, xml_dataHandler );
    (void)XML_Parse( parser, xml_string, len, 1 );
    err = (enum XML_Error)XML_GetErrorCode( parser );
    XML_ParserFree( parser );
    if( XML_ERROR_NONE != err )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error parsing xml [%d] \"%s\"", err, XML_ErrorString(err)));
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}


/*lint -save -e818*/
static void xml_start(void *userData, const char *name, const char **atts)
{
    RNC_XMPP_ADPT    *this = (RNC_XMPP_ADPT*)userData;
    DIAG_DECLARE_FUNCTION("xml_start");

    /* Currently we suuport only tms messages - namespace validation was done while register the handler - so assume valida message */
    this->in_message_body_parsing = !strcasecmp(name,IP_XMPP_TMS_NS":tms");
    if ( this->in_message_body_parsing )
    {
        /* Ensure start from NULL pointer */
        this->message_body_parsing_buffer = NULL;
        this->message_body_parsing_buffer_len = 0;
    }
}
/*lint -save +e818*/

static void xml_end(void *userData, const char *name)
{
    RNC_XMPP_ADPT * this = (RNC_XMPP_ADPT*)userData;
    DIAG_DECLARE_FUNCTION("xml_end");
    char                *res = NULL;
    int                 reslen;

    if ( this->in_message_body_parsing )
    {
        reslen = RNC_UTILS_Base64_Decode( (const char*)this->message_body_parsing_buffer, this->message_body_parsing_buffer_len, &res );
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Decoded new message, len:%d", reslen));
        E_CND(0<reslen);
        E_AB_CND(NULL!=this->cb);
        (void)this->cb( (uint8_t*)res, (uint32_t)reslen, this->user_data, UNKNOWN_F_ID );
    }

E_EXIT:
    this->in_message_body_parsing = false;
    RNC_UTILS_CheckFreeSetNull( (void**)&res );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->message_body_parsing_buffer );
    return;
}

static void xml_dataHandler(void *userData, const XML_Char *s, int len)
{
    RNC_XMPP_ADPT    *this = (RNC_XMPP_ADPT*)userData;
    DIAG_DECLARE_FUNCTION("xml_dataHandler");

    if ( this->in_message_body_parsing && ( *s != '\n' ) && ( *s != '\r' ) )
    {
        this->message_body_parsing_buffer = RNC_UTILS_ReAlloc( this->message_body_parsing_buffer, this->message_body_parsing_buffer_len + len );
        E_AB_CND(NULL != this->message_body_parsing_buffer);
        memcpy( this->message_body_parsing_buffer + this->message_body_parsing_buffer_len, s, len );
        this->message_body_parsing_buffer_len += len;
    }


E_AB_EXIT_LABEL /* special macro for "no warn" */

    /* In case of error - ignore current message */
    if ( NULL == this->message_body_parsing_buffer )
    {
         this->in_message_body_parsing = false;
    }
    return;
}

static RNC_MSG_STAT init_configuration(RNC_XMPP_ADPT* this)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("init_configuration");

    E_SET(NULL!=this, status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL==this->conf, status, RNC_MSG_STATUS_FAILURE);
    this->conf = RNC_UTILS_Alloc( sizeof(RNC_XMPP_CONFIG) );
    E_SET(NULL!=this->conf, status, RNC_MSG_STATUS_FAILURE);

E_EXIT:
    if( !IS_OK(status) )
    {
        free_configuration( this );
    }
    return status;
}

#ifdef  ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
static RNC_MSG_STAT init_ip_configuration(RNC_XMPP_ADPT* this)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    char         ip_address_string[IPV4_ADDRESS_STRING_LENGTH] = {0};
    char         from[JID_MAX_LEN+1];
    int          actualLength = 0;

    DIAG_DECLARE_FUNCTION("init_configuration");

    E_SET(NULL!=this, status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL!=this->conf, status, RNC_MSG_STATUS_FAILURE);
    /* In case of XMPP we need the local box IP, read and set the IP as well as the pubsub details here */
    if(UPNP_MGR_GetIPv4AddressAsString(ip_address_string) != SYSTEM_STATUS_NOT_OK)
    {
       /* Copy the ip details in the pubsub id as well as in the connection manager address */
       status = xmpp_setpubsub_jid(this->conf, ip_address_string);E_AB(status);
    }
    else
    {
       DIAG_LOG_INFO(g_rnc_diag_handle, ("Register pubsub callback. Getting IP Failed"));
       this->conf->pPubsubJid = NULL;
       status = RNC_MSG_STATUS_FAILURE;
    }
    E_EXIT:
       return status;

}

RNC_MSG_STAT RNC_XMPP_ADPT_Createnode(const char *nodeName)
{
    RNC_MSG_STAT   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_Createnode");

    E_AB_CND(NULL!=data.this);
    E_AB_CND(NULL!=nodeName);
    DIAG_LOG_INFO(g_rnc_diag_handle, (" In RNC_XMPP_ADPT_Createnode [%d]",data.this->state));

    if( RNC_XMPP_STATE_Connected == data.this->state )
	{
        xmpp_createnode(data.this, nodeName);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Its not in Connected state[%d]",data.this->state));
        stat = RNC_MSG_STATUS_FAILURE;
    }

E_EXIT:
    return stat;
}

static void xmpp_createnode(RNC_XMPP_ADPT *this, const char *nodeName)
{
    DIAG_DECLARE_FUNCTION("xmpp_createnode");

    E_AB_CND(NULL!=this);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("jid:\"%s\"", this->conf->pPubsubJid));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("nodeName:%s", nodeName));
    XCL_CreatePubsubNode( this->conn_handle,
                this->conf->pPubsubJid, /*"bob@ant.il.nds.com"*/
                nodeName );

E_EXIT:
    return;
}
#endif

#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
static bool xmpp_checknode(const char *nodeName)
{
    uint16_t   noofnodes = 0;
    bool       nodefound = false;
    DIAG_DECLARE_FUNCTION("xmpp_checknode");

    E_AB_CND(NULL!=data.this);
    E_AB_CND(NULL!=data.this->conf);
    E_AB_CND(NULL!=data.this->conf->pPubsubNodes);
    E_AB_CND(NULL!=nodeName);

    /* Check whether node is present or not */
    for(noofnodes = 0 ; noofnodes < data.this->conf->connectionManagerNoOfPubsubNodes; noofnodes++)
    {
        if(!strcmp(data.this->conf->pPubsubNodes[noofnodes], nodeName))
        {
            nodefound = true;
            DIAG_LOG_INFO(g_rnc_diag_handle, (" In xmpp_checknode For Loop breaking"));
            break;
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, (" In xmpp_checknode Node[%s] is missing",nodeName));
        }
    }
E_EXIT:
    return nodefound;
}


RNC_MSG_STAT RNC_XMPP_ADPT_Subscribenode(const char *nodeName)
{
    RNC_MSG_STAT      stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_Subscribenode");

    E_AB_CND(NULL!=data.this);
    E_AB_CND(NULL!=nodeName);
    DIAG_LOG_INFO(g_rnc_diag_handle, (" In RNC_XMPP_ADPT_Subscribenode [%d]",data.this->state));

    if( (RNC_XMPP_STATE_Connected == data.this->state) && (xmpp_checknode(nodeName) == true))
    {
        xmpp_subscribenode(data.this, nodeName);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Its not in Connected state[%d] Or Node is not in subscribed list",data.this->state));
        stat = RNC_MSG_STATUS_FAILURE;
    }

E_EXIT:
    return stat;
}

static void xmpp_subscribenode(RNC_XMPP_ADPT *this, const char *nodeName)
{
    DIAG_DECLARE_FUNCTION("xmpp_subscribenode");

    E_AB_CND(NULL!=this);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("jid:\"%s\"", this->conf->pPubsubJid));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("nodeName:%s", nodeName));
    XCL_SubscribePubsubNode( this->conn_handle,
                this->conf->pPubsubJid, /*"bob@ant.il.nds.com"*/
                nodeName );

E_EXIT:
    return;
}

RNC_MSG_STAT RNC_XMPP_ADPT_PublishnodeWithASNEncoding(const char *nodeName, const char *nsName,
              const char *nsURL, const char *payloadTitle, const char *messagePayload, unsigned long messageID)
{
    RNC_MSG_STAT         stat = RNC_MSG_STATUS_OK;
    RNC_ASN1_ENC_PLUGIN  asn1_enc_plugin;
    char                 *base64_encoded_str = NULL;
    int                  strLen = 0;

    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_PublishnodeWithASNEncoding");

    E_AB_CND(NULL!=data.this);
    E_AB_CND(NULL!=nodeName);
    E_AB_CND(NULL!=nsName);
    E_AB_CND(NULL!=nsURL);
    E_AB_CND(NULL!=payloadTitle);
    E_AB_CND(NULL!=messagePayload);
    DIAG_LOG_INFO(g_rnc_diag_handle, (" In RNC_XMPP_ADPT_PublishnodeWithASNEncoding [%d]",data.this->state));

    if(( RNC_XMPP_STATE_Connected == data.this->state) && (xmpp_checknode(nodeName) == true))
    {
        /* Encode with ASN first and again with Base64 to handle special and NULL char */
        stat = RNC_ASN1_PLUGIN_Encode( &asn1_enc_plugin, messageID, 0, \
                   (uint8_t*)messagePayload, (uint32_t)strlen(messagePayload) ); E_AB(stat);
        strLen = RNC_UTILS_Base64_Encode(asn1_enc_plugin.buffer, asn1_enc_plugin.encodedSize, &base64_encoded_str);E_CND(0<strLen);
        xmpp_publishnode(data.this, nodeName, nsName, nsURL, payloadTitle, base64_encoded_str);
        /* base64_encoded_str is allocated by RNC_UTILS_Base64_Encode, Free up it here.  */
        RNC_UTILS_CheckFreeSetNull( (void**)&base64_encoded_str );
        RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Its not in Connected state[%d] Or Node is not in subscribed list",data.this->state));
        stat = RNC_MSG_STATUS_FAILURE;
    }

E_EXIT:
    return stat;
}


RNC_MSG_STAT RNC_XMPP_ADPT_Publishnode(const char *nodeName, const char *nsName, const char *nsURL, const char *payloadTitle, const char *messagePayload)
{
    RNC_MSG_STAT     stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_Publishnode");

    E_AB_CND(NULL!=data.this);
    E_AB_CND(NULL!=nodeName);
    E_AB_CND(NULL!=nsName);
    E_AB_CND(NULL!=nsURL);
    E_AB_CND(NULL!=payloadTitle);
    E_AB_CND(NULL!=messagePayload);
    DIAG_LOG_INFO(g_rnc_diag_handle, (" In RNC_XMPP_ADPT_Publishnode [%d]",data.this->state));

    if(( RNC_XMPP_STATE_Connected == data.this->state) && (xmpp_checknode(nodeName) == true))
    {
        xmpp_publishnode(data.this, nodeName, nsName, nsURL, payloadTitle, messagePayload);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Its not in Connected state[%d] Or Node is not in subscribed list",data.this->state));
        stat = RNC_MSG_STATUS_FAILURE;
    }

E_EXIT:
    return stat;
}

static void xmpp_publishnode(RNC_XMPP_ADPT *this, const char *nodeName, const char *nsName, const char *nsURL, const char *payloadTitle, const char *messagePayload)
{
    DIAG_DECLARE_FUNCTION("xmpp_publishnode");

    E_AB_CND(NULL!=this);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("jid:\"%s\"", this->conf->pPubsubJid));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("nodeName:%s", nodeName));
    XCL_PublishPubsubNode( this->conn_handle,
                this->conf->pPubsubJid, /*"bob@ant.il.nds.com"*/
                nodeName,
                nsName,
                nsURL,
                payloadTitle,
                messagePayload);

E_EXIT:
    return;
}

static RNC_MSG_STAT xmpp_setpubsub_jid(RNC_XMPP_CONFIG* conf, char* ip_address)
{
    uint16_t     ipAddrLen = 0, totalStrLen = 0;
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("xmpp_setpubsub_jid");

    ipAddrLen = strlen(ip_address) + 1;
    totalStrLen = ipAddrLen + RNC_PUBSUB_JID_STR_LEN; /**/
    conf->pPubsubJid = RNC_UTILS_Alloc(totalStrLen);
    E_AB_CND(NULL != conf->pPubsubJid);
    snprintf(conf->pPubsubJid, totalStrLen, "%s%s", RNC_PUBSUB_JID_STR, ip_address);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("conf->ppubsubJid %s", conf->pPubsubJid));
    status = RNC_MSG_STATUS_OK;
E_EXIT:
    return status;
}

RNC_XMPP_STATE RNC_XMPP_ADPT_GetState(void)
{
    RNC_XMPP_STATE xmppstate = RNC_XMPP_STATE_None;

    DIAG_DECLARE_FUNCTION("RNC_XMPP_ADPT_GetState");

    E_AB_CND(NULL!=data.this);
    xmppstate = data.this->state;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_XMPP_ADPT_GetState %d", xmppstate));

E_EXIT:
    return xmppstate;
}

#endif
/*===========================================================================*/
static void free_configuration(RNC_XMPP_ADPT* this)
{
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    uint16_t noofnodes = 0;
#endif
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pConnectionManagerAddress );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPassword );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyJid );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pMyResource );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pToJid );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pToResource );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPubsubJid );
    for(noofnodes = 0; noofnodes < this->conf->connectionManagerNoOfPubsubNodes; noofnodes++)
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&this->conf->pPubsubNodes[noofnodes] );
    }
#endif
    RNC_UTILS_CheckFreeSetNull( (void**)&this->conf );
}
