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
#include <poll.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

/*Local include files*/
#include "ip_udp_adpt.h"
#include "rnc_mt.h"
#include "msg_src.h"
#include "rnc_err.h"
#include "rnc_utils.h"

#define RNC_POLL_EVENTS        (short)( ((uint16_t)POLLIN) | ((uint16_t)POLLPRI) )
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static RNC_MSG_STAT RNC_UDPLSTNR_ADPT_Wait4Msg(RNC_UDPLSTNR_ADPT *this);
static void RNC_UDPLSTNR_ADPT_NewMessageArrivedCb(int fd, const void *data);
static void udp_RemoveSocketFromPollCb(void *data, size_t len);

static uint8_t    rnc_udp_adpt_msg_buf[ RNC_DEF_MAX_UDP_MESSAGE_SIZE ];
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
RNC_MSG_STAT RNC_UDPLSTNR_ADPT_Init(RNC_UDPLSTNR_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data)
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    struct              sockaddr_in s_address_in;
    int                 res;
    socklen_t           size;
    DIAG_DECLARE_FUNCTION("RNC_UDPLSTNR_ADPT_Init");

    memset( this, 0, sizeof(RNC_UDPLSTNR_ADPT) );
    this->state = E_RNC_UDPLSTNR_ADPT_STATE_IDLE;
    this->cb = cb;
    this->user_data = prv_data;
    this->socket_fd = -1; /*TODO: verify this is the default value*/
    this->message_buffer = &rnc_udp_adpt_msg_buf[ 0 ];

    /*Create socket*/
    this->socket_fd = socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    E_AB_SET((this->socket_fd != -1), stat, RNC_MSG_STATUS_FAILURE); /*we are not supporting retries*/
    
    RNC_UTILS_GetExtIntPorts( &this->external_port, &this->internal_port );
    /*config the address*/
    s_address_in.sin_family = (sa_family_t)AF_INET; /*UDP*/
    s_address_in.sin_port = htons(this->internal_port); /* random port, if 0 */
    s_address_in.sin_addr.s_addr = INADDR_ANY; /*inet_addr("127.0.0.0");*/ /*hardcoded ip*/ /*TODO:need to set the right port and IP!*/
    size = (socklen_t)sizeof(s_address_in);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("bind: socket=%d, address=%s:%d",
                                    this->socket_fd,
                                    inet_ntoa(s_address_in.sin_addr),
                                    ntohs(s_address_in.sin_port)));
    /*Binding*/
    /*lint -save -e918 -e64*/
    res = bind( this->socket_fd, (const struct sockaddr*)&s_address_in, size );
    /*lint -save +e918 +e64*/
    if( -1 == res )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("bind(port:%d) return: \"%s\"(%d)", this->internal_port,strerror(errno), errno));
        stat = RNC_MSG_STATUS_FAILURE;
        E_GO;
    }

    res = getsockname( this->socket_fd, (struct sockaddr*)&s_address_in, &size );
    E_AB_SET((-1!=res), stat, RNC_MSG_STATUS_FAILURE); 
    this->internal_port = ntohs( s_address_in.sin_port );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("internal port:%d", this->internal_port));

E_EXIT:
    LOG_F_ENDED(stat);
    return stat;
}

RNC_MSG_STAT RNC_UDPLSTNR_ADPT_Term(RNC_UDPLSTNR_ADPT *this)
{
    unsigned char buffer[16];
    unsigned char *p = buffer;
    DIAG_DECLARE_FUNCTION("RNC_UDPLSTNR_ADPT_Term");

    /*remove the socked from RNC_MT*/
    *((RNC_UDPLSTNR_ADPT**)p) = this;
    p += sizeof(int);
    *((short*)p) = RNC_POLL_EVENTS;

    /*close the connection if needed*/
    (void)RNC_MT_CallByVal( udp_RemoveSocketFromPollCb, (const void*)buffer, sizeof(int)+sizeof(short) );

    return RNC_MSG_STATUS_OK;
}

static void udp_RemoveSocketFromPollCb(void *data, size_t len)
{
    short           events;
    unsigned char*  p = (unsigned char*)data;
    RNC_UDPLSTNR_ADPT *this = *((RNC_UDPLSTNR_ADPT**)p);
    DIAG_DECLARE_FUNCTION("udp_RemoveSocketFromPollCb");
    

    RNC_DIAG_ASSERT( (sizeof(int)+sizeof(short)) == len );

    p += sizeof(int);
    events = *((short*)p);

    if( this->socket_fd != -1 )
    {
        RNC_MT_PollRemove( this->socket_fd, events );
        this->state = E_RNC_UDPLSTNR_ADPT_STATE_IDLE;

        close( this->socket_fd );
        this->socket_fd = -1;
    }

    this->state = E_RNC_UDPLSTNR_ADPT_STATE_UNDEF;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("OK!"));

    return;
}

/*===========================================================================*/
void RNC_UDPLSTNR_ADPT_StatusUpdate(RNC_UDPLSTNR_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val)
{
    bool        is_network_connected_old;
    uint16_t    port;
    DIAG_DECLARE_FUNCTION("RNC_UDPLSTNR_ADPT_StatusUpdate");
    
    E_AB_CND(NULL!=this);
    E_AB_CND( (E_RNC_ADPTR_NFY_TYPE_UNDEF < type)&&(type < E_RNC_ADPTR_NFY_TYPE_LAST ) );

    switch( type )
    {
    case E_RNC_ADPTR_NFY_TYPE_NETWORK:
        is_network_connected_old = this->is_network_connected;
        this->is_network_connected = (val) ? true : false;
        if( ( this->is_network_connected == true )&&
            ( is_network_connected_old == false ) )
        {
            if(this->state == E_RNC_UDPLSTNR_ADPT_STATE_IDLE)
            {
                (void)RNC_UDPLSTNR_ADPT_Wait4Msg(this);
            }
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_EXTERNAL_PORT:
        /*lint -save -e923*/
		/* For fixing Warning Type - [-Wpointer-to-int-cast] */
          #ifdef  ENABLE_LP64_SUPPORT
           port = (uint16_t)((uintptr_t)val);
		  	#else
        port = (uint16_t)((uint32_t)val);
		#endif /* ENABLE_LP64_SUPPORT */
        /*lint -save +e923*/
        this->external_port = port;
        DIAG_LOG_INFO(g_rnc_diag_handle,("New external udp port %d", this->external_port));
        break;
    default:
        break;
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static RNC_MSG_STAT RNC_UDPLSTNR_ADPT_Wait4Msg(RNC_UDPLSTNR_ADPT *this)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_UDPLSTNR_ADPT_Wait4Msg");

    E_AB_SET((this->internal_port != 0), status, RNC_MSG_STATUS_FAILURE); /*we are not supporting retries*/
    /*Wait for messages*/

    status = RNC_MT_PollAdd(this->socket_fd,
                            RNC_POLL_EVENTS,
                            RNC_UDPLSTNR_ADPT_NewMessageArrivedCb,
                            (void *)this); E_AB(status);
    
E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        /*close the connection*/
        close(this->socket_fd);
        this->socket_fd = -1;
        this->state = E_RNC_UDPLSTNR_ADPT_STATE_IDLE;
    }
    else
    {
        this->state = E_RNC_UDPLSTNR_ADPT_STATE_WAIT;
    }
    LOG_F_ENDED(status);
    return status;
}

static void RNC_UDPLSTNR_ADPT_NewMessageArrivedCb(int fd, const void *data)
{
    RNC_UDPLSTNR_ADPT    *this = (RNC_UDPLSTNR_ADPT*)data;
    struct sockaddr_in    target_sock_address;
    socklen_t            target_sock_address_size = (socklen_t)sizeof(target_sock_address);
    ssize_t                num_bytes_copied = 0;
    DIAG_DECLARE_FUNCTION("RNC_UDPLSTNR_ADPT_NewMessageArrivedCb");
    
    E_AB_CND(this->socket_fd == fd);
    
    memset(&target_sock_address,0,sizeof(target_sock_address));
    
    /*lint -save -e960 -e918 -e64*/
    num_bytes_copied = recvfrom(fd,
                                this->message_buffer,
                                RNC_DEF_MAX_UDP_MESSAGE_SIZE,
                                0,
                                (struct sockaddr*)&target_sock_address,
                                &target_sock_address_size);
    /*lint -save +e960 +e918 +e64*/
    DIAG_LOG_INFO(g_rnc_diag_handle, ("recvfrom -- socket:%d, num_bytes_copied:%d, target %s:%d",
                                    fd,
                                    num_bytes_copied,
                                    inet_ntoa(target_sock_address.sin_addr),
                                    ntohs(target_sock_address.sin_port)));
    E_CND(num_bytes_copied != (-1));
    /*The message must be small then what allocated - in release we will igore this message*/
    if( num_bytes_copied )
    {
        /*keep further processing the message*/
        this->cb(this->message_buffer,num_bytes_copied,this->user_data, UNKNOWN_F_ID);
    }
    
E_EXIT:   
    return;
}

