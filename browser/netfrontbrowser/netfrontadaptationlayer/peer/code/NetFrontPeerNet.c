/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontPeerNet.c
 * \brief      TCP and UDP connection
 *
 * \copydoc    PeerNet
 * \addtogroup PeerNet
 * \ingroup    Peer
 *
 * \brief      TCP and UDP connection
 *
 *
 *    Asynchronous TCP and UDP Sockets utility (Open / close, read /write)
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/

#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "xtv1_037.h"
#include "apitype.h"
#include "apiinit.h"

#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "appevent.h"
#include "apisienq.h"
#include "appmgr.h"
#include "coresock.h"

#include "NetFrontP.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "netappdef.h"
#include "netfrontdebug.h"
#include "netfrontpeernet.h"
#include "nfpeerhandler.h"
#include "netfronttimer.h"


#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_NETWORK_DBG(params);
#else
    #define NF_DBG(params)
#endif

/* Invalid descriptor, denotes the unused items in socket array */
#define INVALID_DESCRIPTOR      (-1)
#define MAX_SOCKET_CONNECTIONS  (8)

/* localhost ip 127.0.0.1 is represented in 32 bit hex 0x7f000001 unsigned value */
#define LOCALHOST_IP        (0x7f000001U)

/* Flags holding state of socket connection. See "status_flag" of SOCK_CONNECTION structure */
#define NONE_FLAG           (0x00000000)
#define CONNECTED_FLAG      (0x00000001)
#define READ_FLAG           (0x00000002)
#define WRITE_FLAG          (0x00000004)
#define ERROR_FLAG          (0x00000008)
#define REMOTE_CLOSE_FLAG   (0x00000010)
#define RESET_FLAG          (0x00000020)


#ifdef DRIVER_TYPE_HDI
#ifndef NF_SOCKET_RECV_BUFFER_SIZE
#define NF_SOCKET_RECV_BUFFER_SIZE (400 * 1024)
#endif
#endif /* DRIVER_TYPE_HDI */

/* Flag used for registering socket callback with SAL */

#define REGISTERED_SOCKET_CB_FLAGS      (SAL_CB_CONNECT_COMPLT | SAL_CB_REMOTE_CLOSE | \
                                         SAL_CB_RESET | SAL_CB_SOCKET_ERROR)

/* Structure holding socket information in array "f_connections" */
typedef struct _SOCK_CONNECTION
{
    LONG    desc;
    USHORT  status_flag;
    BOOLEAN is_localhost;
}SOCK_CONNECTION;

/* Socket info (state) array */
static SOCK_CONNECTION f_connections[MAX_SOCKET_CONNECTIONS] = {{0}};

/* Socket Callback registered with SAL */
static void NetFrontSocketCallback(int desc, int flags);

#ifdef PERFORMANCE_TEST
static ULONG f_total_open;
static ULONG f_total_connect;
static ULONG f_total_write;
static ULONG f_total_read;
extern ULONG start;

#define PERFORMANCE_LOG_START(x)    do{ \
                                        ULONG t1 = 0, t2 = 0; \
                                        APIGetOSTime(&t1);\

#define PERFORMANCE_LOG_END(x, y)       if (start > 0) \
                                        { \
                                            APIGetOSTime(&t2); \
                                            y += (t2-t1); \
                                            NF_PRF_DBG((x" - %ld. Total=%ld", \
                                                (t2-t1), y)); \
                                        } \
                                      }while(0);
#else
#define PERFORMANCE_LOG_START(x)
#define PERFORMANCE_LOG_END(x, y)
#endif /* PERFORMANCE_TEST */

#ifdef NF_DEBUG_HTTP_COMMAND
#define NF_HTTP_PRINT_COMMAND(type, buffer, length) {\
                                                        if (length > 0)\
                                                        {\
                                                            int i = 0;\
                                                            printf(type " Command Content - Length [%d]\n", length);\
                                                            for (i = 0; i < length; i++)\
                                                            {\
                                                                printf("%c", buffer[i]);\
                                                            }\
                                                            printf("\n\n");\
                                                        }\
                                                    }
#else
#define NF_HTTP_PRINT_COMMAND(type, buffer, length)
#endif /* NF_DEBUG_HTTP_COMMAND */

/******************************************************************************\
\******************************************************************************/
/*
 *  slimNetInitializePeer()
 */
/*!
 *    This function initializes the communication function of SLIM Peer.
 *    This function should be called when initializing the Browser Application, before using the
 *    communication function. It is not called from the Browser Engine.
 *
 * \brief    Initializes communication function
 *
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             Succeeded
 * \retval   SLIM_E_GENERIC
 *             Failed
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimNetInitializePeer(void)
{
    LONG status = SLIM_E_OK;

#ifdef FEATURE_IP_SUPPORT

    USHORT idx  = 0;

    NF_DBG(("slimNetInitializePeer: entered"));

    /* Initialize with default values */
    for(idx = 0; idx < MAX_SOCKET_CONNECTIONS; idx++)
    {
        f_connections[idx].desc         = INVALID_DESCRIPTOR;
        f_connections[idx].status_flag  = NONE_FLAG;
    }

    NF_DBG(("slimNetInitializePeer: exiting with status = %d", status));

#endif
    return (slim_int)status;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  slimNetFinalizePeer()
 */
/*!
 *    This function finalizes the communication function of SLIM Peer and returns SLIM_E_OK.
 *    This function is called when finalizing the Browser Application.
 *    It is not called from the Browser Engine.
 *
 * \brief    Finalizes communication function
 *
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimNetFinalizePeer(void)
{
    LONG    status  = SLIM_E_OK;

#ifdef FEATURE_IP_SUPPORT

    USHORT  idx     = 0;
    NF_DBG(("slimNetFinalizePeer: entered"));

    /* Reset to default values */
    for(idx = 0; idx < MAX_SOCKET_CONNECTIONS; idx++)
    {
        f_connections[idx].desc         = INVALID_DESCRIPTOR;
        f_connections[idx].status_flag  = NONE_FLAG;
    }

    NF_DBG(("slimNetFinalizePeer: exiting with status = %d", status));

#endif
    return (slim_int)status;
}

/* TCP */

/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPOpenPeer()
 */
/*!
 *    This function allocates the endpoint (slot) to communicate via TCP protocol and returns its descriptor.
 *    The descriptor will be the argument of the function when reading/writing data after that.
 *
 * \brief    Generates TCP protocol endpoint
 *
 * \param[in]   in_domain
 *                    Internet protocol version
 *                    - \ref SLIM_IP_ADDR_TYPE_V4 IPv4
 *                    - \ref SLIM_IP_ADDR_TYPE_V6 IPv6
 *
 * \return    slim_int
 *
 * \retval   –1
 *             error
 * \retval   otherwise
 *             Descriptor representing communication endpoint
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimTCPOpenPeer(slim_int in_domain)
{
    LONG    desc    = SLIM_E_GENERIC;

#ifdef FEATURE_IP_SUPPORT

    USHORT  idx     = 0;
    NF_DBG(("slimTCPOpenPeer: entered"));

    PERFORMANCE_LOG_START("slimTCPOpenPeer");

    /* find an empty slot to store the socket connection request info */
    for(idx = 0; idx < MAX_SOCKET_CONNECTIONS; idx++)
    {
        if (f_connections[idx].desc == INVALID_DESCRIPTOR)
        {
            break;
        }
    }

    NF_DBG(("slimTCPOpenPeer: got free slot number = %d out of max possible index = %d",    \
        idx, (MAX_SOCKET_CONNECTIONS-1)));

    if(idx < MAX_SOCKET_CONNECTIONS)
    {
        /* Open socket and return descriptor */
        if(in_domain == SLIM_IP_ADDR_TYPE_V4)
        {
            desc = sal_socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
        }
        else if(in_domain == SLIM_IP_ADDR_TYPE_V6)
        {
            desc = sal_socket(PF_INET6, SOCK_STREAM, IPPROTO_TCP);
        }

        /* store the descriptor in array */
        f_connections[idx].desc = desc;

        NF_DBG(("slimTCPOpenPeer: got socket desc = 0x%x for index = %d", desc, idx));

        /* re-using the variable for return value */
        desc = (LONG)idx;
    }
    else
    {
        NF_ERROR_DBG(("slimTCPOpenPeer: all slots full, max connections already in use"));
    }

    PERFORMANCE_LOG_END("slimTCPOpenPeer", f_total_open);

    NF_DBG(("slimTCPOpenPeer: exiting with return value(index) = %d", desc));

#endif
    return (slim_int)desc;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPClosePeer()
 */
/*!
 *    This function terminates a TCP communication channel and releases the communication endpoint.
 *    If the terminal supports the Linger time option and this function is enabled, and if there is data held in
 *    the send buffer, then it returns without releasing the communication endpoint. In this case, it tries to
 *    send data until the remaining Linger time period is 0.
 *
 * \brief    Terminates TCP communication channel
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void slimTCPClosePeer(slim_int in_desc)
{
    NF_DBG(("slimTCPClosePeer: entered with input index = %d", in_desc));

#ifdef FEATURE_IP_SUPPORT

    /* check for valid input index */
    if((in_desc >= 0) && (in_desc < MAX_SOCKET_CONNECTIONS))
    {
        NF_DBG(("slimTCPClosePeer: calling tfUnRegisterSocketCB and sal_closesocket for socket desc = 0x%x",    \
            f_connections[in_desc].desc));

        /* un-register the callbacks */
        tfUnRegisterSocketCB(f_connections[in_desc].desc, REGISTERED_SOCKET_CB_FLAGS);
        /* close the socket */
        sal_closesocket(f_connections[in_desc].desc);

        /* re-set the socket descriptor and state */
        f_connections[in_desc].desc         = INVALID_DESCRIPTOR;
        f_connections[in_desc].status_flag  = NONE_FLAG;
        f_connections[in_desc].is_localhost = FALSE;
    }
    else
    {
        NF_ERROR_DBG(("slimTCPClosePeer: invalid input, out of range"));
    }
#endif

    NF_DBG(("slimTCPClosePeer: exiting"));
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPIsConnectedPeer()
 */
/*!
 *    This function returns whether TCP connection via \ref slimTCPConnectPeer() was established.
 *    If a return value is 0, the Browser Engine calls this function repeatedly until the connection is completed
 *    or some error occurs.
 *    By receiving \ref SLIM_E_IOSLEEP, the Browser Engine determines that it can sleep until an event
 *    notification is given. Sleep state is canceled via an event notice.
 *
 * \brief    Checks whether TCP connection was established
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 *
 * \return    slim_int
 *
 * \retval   1
 *             Established
 * \retval   0
 *             Not established
 * \retval   SLIM_E_IOSLEEP
 *             Not established (Sleep possible/cancel sleep via event notice)
 * \retval   SLIM_E_GENERIC
 *             Error
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimTCPIsConnectedPeer(slim_int in_desc)
{
    LONG is_connected = 0;
    NF_DBG(("slimTCPIsConnectedPeer: entering with input index = %d", in_desc));

#ifdef FEATURE_IP_SUPPORT
    if( NFPEER_IsNetworkConnected() == FALSE  && f_connections[in_desc].is_localhost == FALSE)
    {
       NF_DBG(("slimTCPIsConnectedPeer: NETWORK is lost"));
       is_connected = SLIM_E_GENERIC;
    }
    /* check for valid input */
	else if((in_desc >= 0) && (in_desc < MAX_SOCKET_CONNECTIONS))
    {
        NF_DBG(("slimTCPIsConnectedPeer: socket desc = 0x%x and status flag = %d",  \
            f_connections[in_desc].desc, f_connections[in_desc].status_flag));

        /* If waiting for socket callback, let Netfront engine sleep */
        if(f_connections[in_desc].status_flag == NONE_FLAG)
        {
            is_connected = SLIM_E_IOSLEEP;
        }
        else
        {
            /* If connected */
            if(f_connections[in_desc].status_flag & CONNECTED_FLAG)
            {
                is_connected = 1;
            }

            /* If there is error in connection */
            if(f_connections[in_desc].status_flag & ERROR_FLAG)
            {
                is_connected = SLIM_E_GENERIC;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("slimTCPIsConnectedPeer: invalid input, out of range"));
    }
#endif

    NF_DBG(("slimTCPIsConnectedPeer: exiting with return value = %d", is_connected));
    return is_connected;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPCanReadWritePeer()
 */
/*!
 *    This function returns whether the call next to \ref slimTCPReadPeer() or \ref slimTCPWritePeer() can
 *    execute immediately.
 *    Even if the next call to \ref slimTCPReadPeer() returns 0 showing the end of stream, it returns
 *    \ref SLIM_STREAM_READ as “reading possible”.
 *    If in_rw is \ref SLIM_STREAM_READWRITE, when reading is possible but writing is impossible, this function
 *    returns \ref SLIM_STREAM_READ. In the reverse case, it returns \ref SLIM_STREAM_WRITE.
 *
 * \brief    Checks whether reading/writing data is possible
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 * \param[in]   in_rw
 *                    Flag for determination
 *                    \ref SLIM_STREAM_READ Determines whether reading is possible (\ref slimTCPReadPeer())
 *                    \ref SLIM_STREAM_WRITE Determines whether writing is possible (\ref slimTCPWritePeer())
 *                    \ref SLIM_STREAM_READWRITE Determines whether reading and writing are possible
 *
 * \return    slim_int
 *
 * \retval   SLIM_STREAM_READ
 *             Reading is possible
 * \retval   SLIM_STREAM_WRITE
 *             Writing is possible
 * \retval   SLIM_STREAM_READWRITE
 *             Both reading and writing are possible
 * \retval   0
 *             Neither reading nor writing is possible
 * \retval   -1
 *             General error
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimTCPCanReadWritePeer(slim_int in_desc, slim_int in_rw)
{
    sal_fd_set fds, wfds;
    sal_timeval tvsmall;
    int selected, n;
    LONG ret_val = SLIM_FLAG_NONE;

    NF_DBG(("slimTCPCanReadWritePeer: entering with input index = %d and flag = 0x%x",
             in_desc, in_rw));

#ifdef FEATURE_IP_SUPPORT

    if((in_desc >= 0) && (in_desc < MAX_SOCKET_CONNECTIONS))
    {
        tvsmall.tv_sec = 0;
        tvsmall.tv_usec = 100000;

        FD_ZERO(&fds);
        FD_SET((SOCKET)f_connections[in_desc].desc, &fds);
        n = f_connections[in_desc].desc + 1;

        switch (in_rw)
        {
            case SLIM_STREAM_READ:
                selected = sal_select(n, &fds, NULL, NULL, &tvsmall);
                if (selected != 1)
                {
                    ret_val = selected;
                }
                else
                {

                    ret_val = SLIM_STREAM_READ;
                }

            case SLIM_STREAM_WRITE:
                selected = sal_select(n, NULL, &fds, NULL, &tvsmall);
                if (selected != 1)
                {
                    ret_val = selected;
                }
                else
                {
                    ret_val = SLIM_STREAM_WRITE;
                }

            default:
                FD_ZERO(&wfds);
                FD_SET((SOCKET)f_connections[in_desc].desc, &wfds);
                selected = sal_select(n, &fds, &wfds, NULL, &tvsmall);
                if (selected <= 0)
                {
                    ret_val = selected;
                }
                else if (selected == 2)
                {
                    ret_val = SLIM_STREAM_READWRITE;
                }
                else if (FD_ISSET((SOCKET)f_connections[in_desc].desc, &fds))
                {
                    ret_val = SLIM_STREAM_READ;
                }
                else
                {
                    ret_val = SLIM_STREAM_WRITE;
                }

        } /* End of switch */
    }
    else
    {
        NF_ERROR_DBG(("slimTCPCanReadWritePeer: invalid input, out of range"));
    }
#endif

    return ret_val;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPConnectPeer()
 */
/*!
 *    This function establishes a connection with the specified IP address.\n
 *    When a connection cannot be established immediately, and notification of the connection
 *    establishment is given as a separate event, it returns \ref SLIM_E_IOSLEEP. If it does not give notification
 *    of a result even though a connection is established and checking is only possible via polling, it returns
 *    \ref SLIM_E_WOULDBLOCK.
 *    By receiving \ref SLIM_E_IOSLEEP, the Browser Engine determines that it can sleep until an event
 *    notification is given. For this reason, if this function returns \ref SLIM_E_IOSLEEP, it should definitely give
 *    an event notification when a connection has been established. In the case of \ref SLIM_E_WOULDBLOCK,
 *    sleeping is not regarded as possible and since it executes polling, power-saving functions are not
 *    available.
 *    Either a return value \ref SLIM_E_IOSLEEP or \ref SLIM_E_WOULDBLOCK should be implemented in
 *    accordance with the protocol stack of the target system. Also, the method of event notification in the
 *    case of returning \ref SLIM_E_IOSLEEP depends on the implementation of the target system.
 *
 * \brief    Establishes connection with specified IP address
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 * \param[in]   in_addr
 *                    IP address of host to connect
 * \param[in]   in_port
 *                    Port number to connect
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             Succeeded
 * \retval   SLIM_E_GENERIC
 *             Failed
 * \retval   SLIM_E_IOSLEEP
 *             Cannot establish connection immediately
 *             Notifies via event when connection is established
 * \retval   SLIM_E_WOULDBLOCK
 *             Cannot establish connection immediately.
 *             Checks via polling whether connection is established
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int slimTCPConnectPeer(slim_int in_desc, slim_ip_addr *in_addr, slim_int in_port)
{
    LONG            status          = SLIM_E_GENERIC;
#ifdef FEATURE_IP_SUPPORT
    ULONG           non_blocking    = 0;
    sal_sockaddr_in addr            = {0};
    ULONG           ip              = 0;
    LONG            ret             = ERROR;
    LONG            desc            = 0;
    LONG            tcp_dly_ack_time = 0;
    LONG            tcp_no_delay_option_value = 1;

#ifdef DRIVER_TYPE_HDI
    LONG            sock_recv_buf_size = NF_SOCKET_RECV_BUFFER_SIZE;
#endif /* DRIVER_TYPE_HDI */
#endif /* FEATURE_IP_SUPPORT */

    NF_DBG(("slimTCPConnectPeer: entering with input index = %d", in_desc));

#ifdef FEATURE_IP_SUPPORT
    PERFORMANCE_LOG_START("slimTCPConnectPeer");

    /* check for valid input */
    if((in_desc >= 0) && (in_desc < MAX_SOCKET_CONNECTIONS) && (in_addr != NULL))
    {
        desc = f_connections[in_desc].desc;
        /* register socket callback for ALL supported notifications */
        status = tfRegisterSocketCB(desc, NetFrontSocketCallback, REGISTERED_SOCKET_CB_FLAGS);

        NF_DBG(("slimTCPConnectPeer: tfRegisterSocketCB for desc = 0x%x returned status = %d",
                desc, status));

        if(status == E_NOERROR)
        {
            /* Set address, port and family. Currently only IPV4 is supported */
            memcpy(&ip, in_addr->fAddr, sizeof(unsigned long));

            addr.sin_family = AF_INET;
            addr.sin_port   =htons((USHORT) in_port);
            addr.sin_addr   = ip;

            /* Covert to network byte order before compare */
            if(htonl((ULONG)LOCALHOST_IP) == ip)
            {
                NF_DBG(("slimTCPConnectPeer: target domain is localhost(ip=0x%x)",ip));
                f_connections[in_desc].is_localhost = TRUE;
            }
            /* set non-blocking option */
            non_blocking = 1;
            sal_ioctlsocket(desc, SAL_FIONBIO, (unsigned long *)&non_blocking);
            sal_setsockopt(desc, IP_PROTOTCP, TM_TCP_DELAY_ACK, (const char *)&tcp_dly_ack_time, sizeof(int));
            sal_setsockopt(desc, IP_PROTOTCP, TCP_NODELAY, (const char *)&tcp_no_delay_option_value, sizeof(int));

#ifdef DRIVER_TYPE_HDI
            /* Configure the socket recv buffer only for HDI */
            sal_setsockopt(desc, SOL_SOCKET, SO_SNDBUF, (const char *)&sock_recv_buf_size, sizeof(sock_recv_buf_size));
            sal_setsockopt(desc, SOL_SOCKET, SO_RCVBUF, (const char *)&sock_recv_buf_size, sizeof(sock_recv_buf_size));
#endif /* DRIVER_TYPE_HDI */

            /* connect */
            ret = sal_connect((int)desc, (PCSOCKADDR)&addr, sizeof(struct sockaddr_in));

            NF_DBG(("slimTCPConnectPeer: sal_connect for desc = 0x%x, address = 0x%x, port = %d "
                      "returned status = %d", desc, ip, addr.sin_port, ret));
        }
        else
        {
            NF_ERROR_DBG(("slimTCPConnectPeer: tfRegisterSocketCB FAILED !!!"));

            /* if registration fails, set netfront specific status */
            status = SLIM_E_GENERIC;
        }
    }
    else
    {
        NF_ERROR_DBG(("slimTCPConnectPeer: invalid input, out of range"));
    }

    if(ret == E_NOERROR) /* for blocking socket, return status will be E_NOERROR */
    {
        status = SLIM_E_OK;
    }
    else if(IpGetLastError() == E_INPROGRESS) /* for non-blocking socket connection, check for E_INPROGRESS */
    {
        status = SLIM_E_IOSLEEP;
    }

    PERFORMANCE_LOG_END("slimTCPConnectPeer", f_total_connect);
#endif /* FEATURE_IP_SUPPORT */

    NF_DBG(("slimTCPConnectPeer: exiting with return status = %d", status));

    return (slim_int)status;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPReadPeer()
 */
/*!
 *    This function executes reading by TCP protocol.\n
 *    It reads the data of \e in_len bytes from \e in_desc and writes it to \e out_buf.\n
 *    When a connection cannot be established immediately, and notification that reading is enabled is given
 *    as a separate event, it returns \ref SLIM_E_IOSLEEP. If it does not give notification of a result even though
 *    reading is enabled and checking is only possible via polling, it returns SLIM_E_WOULDBLOCK.
 *    By receiving \ref SLIM_E_IOSLEEP, the Browser Engine determines that it can sleep until an event
 *    notification is given. For this reason, if this function returns \ref SLIM_E_IOSLEEP, it should definitely give
 *    notification of an event when reading is enabled. In the case of \ref SLIM_E_WOULDBLOCK, sleeping is not
 *    regarded as possible and since it executes polling, power-saving functions are not available.
 *    Either a return value \ref SLIM_E_IOSLEEP or \ref SLIM_E_WOULDBLOCK should be implemented in
 *    accordance with the protocol stack of the target system. Also, the method of event notification in the
 *    case of returning \ref SLIM_E_IOSLEEP depends on the implementation of the target system.
 *    If this function returns \ref SLIM_E_IOSLEEP or \ref SLIM_E_WOULDBLOCK, the address of \e out_buf is not
 *    necessarily the same at next call.
 *
 * \brief    Reads using TCP protocol
 *
 * \param[in]    in_desc
 *                    Descriptor representing communication endpoint
 * \param[out]   out_buf
 *                    Pointer to writing buffer
 * \param[in]    in_len
 *                    Length to be read (bytes)
 *
 * \return    slim_int
 *
 * \retval   >0
 *             Succeeded (number of bytes actually read)
 * \retval   0
 *             FIN reception
 * \retval   SLIM_E_GENERIC
 *             Failed
 * \retval   SLIM_E_IOSLEEP
 *             Cannot read immediately\n
 *             Notifies via event when reading is enabled
 * \retval   SLIM_E_WOULDBLOCK
 *             Cannot read immediately\n
 *             Checks via polling whether reading has been enabled
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimTCPReadPeer(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
    LONG received = SLIM_E_GENERIC;

    NF_PARAM_DBG(("slimTCPReadPeer: entering with input index = %d, length = %d",
                   in_desc, in_len));

    PERFORMANCE_LOG_START("slimTCPReadPeer");

#ifdef FEATURE_IP_SUPPORT
    /* check for valid input */
    if((in_desc >= 0) && (in_desc < MAX_SOCKET_CONNECTIONS) && (out_buf != NULL))
    {
        received = sal_recv(f_connections[in_desc].desc, (SAL_PFCHAR)out_buf, in_len, 0);
        if(received == -1)
        {
            if (f_connections[in_desc].status_flag  & ERROR_FLAG)
            {
                NF_ERROR_DBG(("slimTCPReadPeer: socket error occured"));
                received = SLIM_E_GENERIC;
            }
            else if( NFPEER_IsNetworkConnected() == FALSE )
            {
               NF_DBG(("slimTCPReadPeer:NW LOST"));
               received = SLIM_E_GENERIC;
            }
            else
            {
                received = SLIM_E_WOULDBLOCK;
            }
        }
        NF_HTTP_PRINT_COMMAND("Read", out_buf, received)

        NF_DBG(("slimTCPReadPeer: sal_recv for socket desc = 0x%x, returned = %d",
                f_connections[in_desc].desc, received));
    }
    else
    {
        NF_ERROR_DBG(("slimTCPReadPeer: invalid input, out of range"));
    }
#endif

    PERFORMANCE_LOG_END("slimTCPReadPeer", f_total_read);

    NF_DBG(("slimTCPReadPeer: exiting with return value = %d", received));

    return (slim_int)received;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimTCPWritePeer()
 */
/*!
 *    This function executes writing by TCP protocol. \n
 *    It reads the data of \e in_len bytes from \e in_buf and writes it to \e in_desc. \n
 *    When a connection cannot be established immediately, and notification that writing is enabled is given
 *    as a separate event, it returns \ref SLIM_E_IOSLEEP. If it does not give notification of a result even though
 *    writing is enabled and checking is only possible via polling, it returns \ref SLIM_E_WOULDBLOCK. \n
 *    By receiving \ref SLIM_E_IOSLEEP, the Browser Engine determines that it can sleep until an event
 *    notification is given. For this reason, if this function returns \ref SLIM_E_IOSLEEP, it should definitely give
 *    notification of an event when writing is enabled. In the case of \ref SLIM_E_WOULDBLOCK, sleeping is not
 *    regarded as possible and since it executes polling, power-saving functions are not available.
 *    Either a return value \ref SLIM_E_IOSLEEP or \ref SLIM_E_WOULDBLOCK should be implemented in
 *    accordance with the protocol stack of the target system. Also, the method of event notification in the
 *    case of returning \ref SLIM_E_IOSLEEP depends on the implementation of the target system.
 *    If this function returns \ref SLIM_E_IOSLEEP or \ref SLIM_E_WOULDBLOCK, the address of \e in_buf is not
 *    necessarily the same at next call. \n
 *    If this function is called between the time after FIN is received until \ref slimTCPClosePeer() is called,
 *    then it can continue to write as-is. Or, it can view this as an error and return \ref SLIM_E_GENERIC.
 *    If this function is called between the time after RST is received until \ref slimTCPClosePeer() is called,
 *    then it cannot continue to write and returns \ref SLIM_E_GENERIC.
 *    If this function is called after releasing the communication endpoint with \ref slimTCPClosePeer(), then
 *    it returns \ref SLIM_E_GENERIC.
 *
 * \brief    Writes using TCP protocol
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 * \param[in]   in_buf
 *                    Pointer to reading buffer
 * \param[in]   in_len
 *                    Length to be written (bytes)
 *
 * \return    slim_int
 *
 * \retval   >0
 *             Succeeded (number of bytes actually written).
 * \retval   0
 *             Specified argument is not correct (for example, when number less than 0 is specified for \e in_len).
 * \retval   SLIM_E_GENERIC
 *             Failed \n
 *             Specified argument is correct but failed
 * \retval   SLIM_E_IOSLEEP
 *             Cannot write immediately \n
 *             Notifies via event when writing is enabled
 * \retval   SLIM_E_WOULDBLOCK
 *             Cannot write immediately \n
 *             Checks via polling whether writing has been enabled
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimTCPWritePeer(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
    LONG sent = SLIM_E_GENERIC;

    NF_PARAM_DBG(("slimTCPWritePeer: entering with input index = %d, length = %d",
                  in_desc, in_len));

    PERFORMANCE_LOG_START("slimTCPWritePeer");

#ifdef FEATURE_IP_SUPPORT
    /* check for valid input */
    if((in_desc >= 0) && (in_desc < MAX_SOCKET_CONNECTIONS) && (in_buf != NULL))
    {
        NF_HTTP_PRINT_COMMAND("Write", in_buf, in_len)
        sent = sal_send(f_connections[in_desc].desc, (SAL_PFCCHAR)in_buf, in_len, 0);
        if (sent == -1)
        {
            /* Check if socket error has happened */
            if (f_connections[in_desc].status_flag  & ERROR_FLAG)
            {
                NF_ERROR_DBG(("slimTCPWritePeer: socket error occured"));
                sent = SLIM_E_GENERIC;
            }
            else if( NFPEER_IsNetworkConnected() == FALSE )
            {
               NF_DBG(("slimTCPWritePeer:NW LOST"));
               sent = SLIM_E_GENERIC;
            }
            else
            {
                sent = SLIM_E_WOULDBLOCK;
            }
        }
        NF_DBG(("slimTCPWritePeer: sal_send for socket desc = 0x%x, returned = %d",
                 f_connections[in_desc].desc, sent));
    }
    else
    {
        NF_ERROR_DBG(("slimTCPWritePeer: invalid input, out of range"));
    }
#endif

    PERFORMANCE_LOG_END("slimTCPWritePeer", f_total_write);

    NF_DBG(("slimTCPWritePeer: exiting with return value = %d", sent));

    return (slim_int)sent;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimUDPOpenPeer()
 */
/*!
 *    This function prepares for communicating via UDP protocol and returns its descriptor. \n
 *    The descriptor will be the argument of the function when reading/writing data after that.
 *
 * \brief    Prepares for UDP protocol communication
 *
 * \param[in]   in_domain
 *                    Internet protocol version
 *                    - \ref SLIM_IP_ADDR_TYPE_V4 IPv4
 *                    - \ref SLIM_IP_ADDR_TYPE_V6 IPv6
 *
 * \return    slim_int
 *
 * \retval   -1
 *             error
 * \retval   otherwise
 *             Descriptor representing communication endpoint
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimUDPOpenPeer(slim_int in_domain)
{
    NF_DBG(("slimUDPOpenPeer: called. NOT SUPPORTED !!!"));
    return SLIM_E_OK;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimUDPCanReadWritePeer()
 */
/*!
 *    This function determines whether reading/writing is actually possible for \e in_desc. \n
 *    If \e in_rw is \ref SLIM_STREAM_READWRITE, when reading is possible but writing is impossible, this function
 *    returns \ref SLIM_STREAM_READ. In the reverse case, it returns \ref SLIM_STREAM_WRITE.
 *
 * \brief    Determines whether reading/writing data is possible
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 * \param[in]   in_rw
 *                    Flag for determination
 *                    - SLIM_STREAM_READ Determines whether reading is possible
 *                    - SLIM_STREAM_WRITE Determines whether writing is possible
 *                    - SLIM_STREAM_READWRITE Determines whether reading and writing are possible
 *
 * \return    slim_int
 *
 * \retval   SLIM_STREAM_READ
 *             Reading is possible
 * \retval   SLIM_STREAM_WRITE
 *             Writing is possible
 * \retval   SLIM_STREAM_READWRITE
 *             Both reading and writing are possible
 * \retval   0
 *             Neither reading nor writing is possible
 * \retval   -1
 *             General error
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimUDPCanReadWritePeer(slim_int in_desc, slim_int in_rw)
{
    NF_DBG(("slimUDPCanReadWritePeer: called"));
    return slimTCPCanReadWritePeer(in_desc, in_rw);
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimUDPClosePeer()
 */
/*!
 *    This function ends the communication via UDP and releases the communication endpoint.
 *
 * \brief    Ends UDP protocol communication
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimUDPClosePeer(slim_int in_desc)
{
    NF_DBG(("slimUDPClosePeer: called. NOT SUPPORTED !!!"));
    return SLIM_E_GENERIC;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimUDPSendToPeer()
 */
/*!
 *    Full description for this function
 *    You may use a multiline description here
 *
 * \brief    Sends to specified IP address via UDP
 *
 * \param[in]   in_desc
 *                    Descriptor representing communication endpoint
 * \param[in]   in_buf
 *                    Pointer to reading buffer
 * \param[in]   in_len
 *                    Length to be read (bytes)
 * \param[in]   in_addr
 *                    IP address of host to communicate with
 * \param[in]   in_port
 *                    Port number of host to communicate with
 *
 * \return    slim_int
 *
 * \retval   >=0
 *             Succeeded (number of bytes actually sent)
 * \retval   SLIM_E_GENERIC
 *             Failed
 * \retval   SLIM_E_IOSLEEP
 *             Cannot send immediately \n
 *             Notifies via event when sending is enabled
 * \retval   SLIM_E_WOULDBLOCK
 *             Cannot send immediately \n
 *             Whether sending has been enabled is checked via polling
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimUDPSendToPeer( slim_int in_desc,
                   void *in_buf,
                   slim_int in_len,
                   slim_ip_addr *in_addr,
                   slim_int in_port )
{
    NF_DBG(("slimUDPSendToPeer: called. NOT SUPPORTED !!!"));
    return SLIM_E_OK;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimUDPRecvFromPeer()
 */
/*!
 *    This function receives a UDP from a host and writes the data of in_len bytes to out_buf. \n
 *    When a connection cannot be established immediately, and notification that receiving is enabled is
 *    given as a separate event, it returns \ref SLIM_E_IOSLEEP. If it does not give notification of a result even
 *    though receiving is enabled and checking is only possible via polling, it returns \ref SLIM_E_WOULDBLOCK.\n
 *    By receiving \ref SLIM_E_IOSLEEP, the Browser Engine determines that it can sleep until an event
 *    notification is given. For this reason, if this function returns \ref SLIM_E_IOSLEEP, it should definitely give
 *    notification of an event when receiving is enabled. In the case of \ref SLIM_E_WOULDBLOCK, sleeping is
 *    not regarded as possible and since it executes polling, power-saving functions are not available.\n
 *    Either a return value \ref SLIM_E_IOSLEEP or \ref SLIM_E_WOULDBLOCK should be implemented in
 *    accordance with the protocol stack of the target system. Also, the method of event notification in the
 *    case of returning \ref SLIM_E_IOSLEEP depends on the implementation of the target system.
 *
 * \brief    Receives UDP from host
 *
 * \param[in]    in_desc
 *                    Descriptor representing communication endpoint
 * \param[out]   out_buf
 *                    Pointer to writing buffer
 * \param[in]    in_len
 *                    Length to be written (bytes)
 * \param[out]   out_addr
 *                    IP address of sender host
 * \param[out]   out_port
 *                    Port number of sender host
 *
 * \return    slim_int
 *
 * \retval   >=0
 *             Succeeded (number of bytes actually read)
 * \retval   SLIM_E_GENERIC
 *             Failed
 * \retval   SLIM_E_IOSLEEP
 *             Cannot receive immediately \n
 *             Notifies via event when receiving is enabled
 * \retval   SLIM_E_WOULDBLOCK
 *             Cannot receive immediately \n
 *             Whether receiving has been enabled is checked via polling
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int slimUDPRecvFromPeer( slim_int in_desc,
                     void *out_buf,
                     slim_int in_len,
                     slim_ip_addr *out_addr,
                     slim_int *out_port )
{
    NF_DBG(("slimUDPRecvFromPeer: called. NOT SUPPORTED !!!"));
    return 0;
}

STATUS NetfrontPeerNet_Handler(ULONG event, void* payload)
{
    USHORT              idx     = 0;
    PL_SOCKET_EVENT*    sock_pl = NULL;
    LONG                desc    = INVALID_DESCRIPTOR;
    LONG                flags   = 0;

    if(payload != NULL)
    {
        sock_pl = (PL_SOCKET_EVENT*)payload;
        desc    = sock_pl->desc;
        flags   = sock_pl->flags;

        /* Find the socket in the array */
        for(idx = 0; idx < MAX_SOCKET_CONNECTIONS; idx++)
        {
            if(f_connections[idx].desc == desc)
            {
                break;
            }
        }
    }

    NF_DBG(("NetfrontPeerNet_Handler: invoked for socket desc = 0x%x, flags = 0x%x, index found = %d",
             desc, flags, idx));

    if((desc != INVALID_DESCRIPTOR) && (idx < MAX_SOCKET_CONNECTIONS))
    {
        /* check for flags and update the socket status accordingly */
        if(flags & SAL_CB_CONNECT_COMPLT)
        {
            /* When connected, upate the connection complete flag */
            f_connections[idx].status_flag |= CONNECTED_FLAG;
        }
        if(flags & SAL_CB_SOCKET_ERROR)
        {
            f_connections[idx].status_flag |= ERROR_FLAG;
        }
        if(flags & SAL_CB_REMOTE_CLOSE)
        {
            f_connections[idx].status_flag |= REMOTE_CLOSE_FLAG;
        }
        if(flags & SAL_CB_RESET)
        {
            f_connections[idx].status_flag |= RESET_FLAG;
        }
    }

    /* Allow NF Engine to progress */
    NetFrontEng_EngineProgress();
    return OK;
}


static void NetFrontSocketCallback(int desc, int flags)
{
    PL_SOCKET_EVENT payload = {0};
    payload.desc = desc;
    payload.flags = flags;

    /* Post Self Event */
    APISendSelfEvent(AP_EV_MISC_SOCKET_EVENT, (void*) &payload, sizeof(PL_SOCKET_EVENT));
}


#ifdef PERFORMANCE_TEST
void printNetTotal(void)
{
    if(start > 0)
    {
        NF_PRF_DBG(("slimTCPWritePeer Total = %ld", f_total_write));
        NF_PRF_DBG(("slimTCPReadPeer Total = %ld", f_total_read));
        NF_PRF_DBG(("slimTCPConnect Total = %ld\n", f_total_connect));
        NF_PRF_DBG(("slimTCPOpenPeer Total = %ld\n", f_total_open));

        f_total_write = 0;
        f_total_read = 0;
        f_total_connect = 0;
        f_total_open = 0;
    }
}
#endif


