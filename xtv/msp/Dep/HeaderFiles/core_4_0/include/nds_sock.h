/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core - VOD Client Interface
*  Task/Module Name    :  Socket interface
*  File Name           :  nds_sock.h
*  Author              :  J Harish Prabhu
*  Originated          :  June 10, 2005
*
*  Description         :  Socket interface to VOD Client provided
*                         by MediaHighway Core
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:41:34  $
*
******************************************************************************/
/* Newly Added  from CORE 3.1 */

#ifndef NDS_SOCK_H
#define NDS_SOCK_H

/*******************************************************
 *    Data structure/type definitions                       *
 *******************************************************/

/* General socket address structure */
struct nds_sock_addr
{
    UBYTE    sa_len;    /* Socket address length */
    UBYTE    sa_family; /* Family to which the socket belongs */
    BYTE     sa_data [14]; /* Socket address data */
};

/* 32 bit host address */
struct nds_in_addr
{
    ULONG     s_addr;
};

/* Socket address structure for Internet family */

#define NDS_SIN_ZERO_SIZE 8

struct nds_sockaddr_in
{
    UBYTE         		sin_len;    /* length of struct sockaddr_in */
    UBYTE          		sin_family; /* AF_INET */
    USHORT         		sin_port;   /* 16bit Port Number in network byte order */
    struct nds_in_addr   sin_addr;   /* 32bit netid/hostid in network byte order */
    BYTE                   	sin_zero[NDS_SIN_ZERO_SIZE];/* unused */
};

/* Family type */
#define NDS_PF_INET         2 /* INET family */

/* Socket types */
#define NDS_SOCK_STREAM     1              /* stream socket */
#define NDS_SOCK_DGRAM      2              /* datagram socket */

/* Protocol types */
#define NDS_IPPROTO_TCP     6
#define NDS_IPPROTO_UDP     17

/* Maximum port number supported */
#define NDS_SOC_NO_INDEX    32768

/* Wild port number */
#define NDS_WILD_PORT       0xFFFF

/* Flags */
#define NDS_MSG_OOB         0x0001  /* process out-of-band data */
#define NDS_MSG_PEEK        0x0002  /* peek at incoming message */
#define NDS_MSG_DONTROUTE   0x0004  /* send without using routing tables */
#define NDS_MSG_DONTWAIT    0x0080  /* this message should be nonblocking */
#define NDS_MSG_EOF         0x0100  /* data completes connection */

/* NDSSocketIoctl functions */
#define NDS_FIONBIO         1L
#define NDS_FIONREAD        2L
#define NDS_FIONWRITE       3L              
#define NDS_SIOCATMARK      4L

/* Pointer to user-defined callback function */
typedef LONG (*NDSUserSocketCBFuncPtr) (LONG socket, LONG eventFlags);

/* Pointer to user-defined call-back function with parameters */
typedef LONG (*NDSUserSocketCBParamFuncPtr) (LONG socket, void *socketUserPtr, LONG eventFlags);

/* Timeout structure for NDSSocketSelect API */
struct nds_timeval
{
    LONG tv_sec;
    LONG tv_usec;
};

#ifndef NBBY
#define NBBY 8 /* Number of bits in a byte */
#endif /* !NBBY */

typedef signed long nds_fd_mask;
#define N_FDBITS (sizeof(nds_fd_mask) * NBBY)    /* bits per mask */

#ifndef howmany
#define howmany(x, y)   (((x) + ((y) - 1)) / (y))
#endif

#define CFG_NUDPPORTS   4          
#define CFG_NTCPPORTS  10          

/* Maximum number of select requests for IP Stack implementaion 1 */
#define IPSTACK1_FD_SETSIZE (CFG_NTCPPORTS+CFG_NUDPPORTS)  

/* Max number of select requests for IP Stack Implementation 2 */
#define IPSTACK2_FD_SETSIZE  64 


/**********************************************************
 The fd_set structure has been modified to cater for two
 different TCP/IP STACK implementations.
 The structure members MUST NOT be accessed directly.
 Use the FD_SET, FD_CLR, FD_ISSET and FD_ZERO macros.
***********************************************************/
typedef struct _nds_fd_set
{
    /*** start of fd_set struct members for IP Stack 1 ***/
    int num_sockets;
    int sockets[IPSTACK1_FD_SETSIZE];
    /*** end of fd_set struct members for IP Stack 1 ***/

    /*** start of fd_set struct members for IP Stack 2 ***/
    nds_fd_mask fds_bits[howmany(IPSTACK2_FD_SETSIZE, N_FDBITS)];
    /*** end of fd_set struct members for IP Stack 2 ***/
}nds_fd_set;

typedef struct nds_fd_set *PNDSFDSET;

typedef struct nds_linger 
{
    int l_onoff;        /* option on/off */
    int l_linger;       /* linger time */
} NDS_LINGER;
typedef struct linger * NDS_PLINGER;


/* Structure used for joining or leaving a group multicast IP address */
typedef struct nds_ip_mreq
{
    struct nds_in_addr imr_multiaddr; /* IPv4 Class D multicast address */
    struct nds_in_addr imr_interface; /* IPv4 address of local interface */
} NDS_IP_MREQ;

typedef struct ip_mreq *NDS_PIPMREQ;

extern void nds_fdSet(LONG socket, PNDSFDSET fd);
extern void nds_fdClr(LONG socket, PNDSFDSET fd);
extern int  nds_fdIsset(LONG socket, PNDSFDSET fd);
extern void nds_fdZero(PNDSFDSET fd);

#define NDS_FD_SET(socket, fd)   nds_fdSet(socket, (PNDSFDSET)(fd))
#define NDS_FD_CLR(socket, fd)   nds_fdClr(socket, (PNDSFDSET)(fd))
#define NDS_FD_ISSET(socket, fd) nds_fdIsset(socket, (PNDSFDSET)(fd))
#define NDS_FD_ZERO(fd)          nds_fdZero((PNDSFDSET)(fd))

/*
 * Socket Call-back function flags
 */
#define NDS_CB_CONNECT_COMPLT            0x0001
#define NDS_CB_RECV                      0x0004
#define NDS_CB_RECV_OOB                  0x0008
#define NDS_CB_SEND_COMPLT               0x0010
#define NDS_CB_REMOTE_CLOSE              0x0020
#define NDS_CB_SOCKET_ERROR              0x0040
#define NDS_CB_RESET                     0x0080
#define NDS_CB_CLOSE_COMPLT              0x0100
#define NDS_CB_WRITE_READY               0x0200

/* 
 * I/O errors 
 */

/* Operation not permitted */
#define NDS_EPERM           50
/* No such file or directory */
#define NDS_ENOENT          51
/* Input/output error */
#define NDS_EIO             52
/* Device not configured */
#define NDS_ENXIO           53
/* Bad file descriptor */
#define NDS_EBADF           54
/* Cannot allocate memory */
#define NDS_ENOMEM          26  /* E_NOPKTS */
/* Permission denied */
#define NDS_EACCES          55
/* Bad address */
#define NDS_EFAULT          14
/* Operation not supported by device */
#define NDS_ENODEV          56
/* Invalid argument */
#define NDS_EINVAL          19
/* Too many open files */
#define NDS_EMFILE          23
/* No space left on device */
#define NDS_ENOSPC          (NDS_EPERM)

/*
 * Network errors.
 */
/* Operation now in progress */
#define NDS_EINPROGRESS     18

/* Operation would block */
#define NDS_EWOULDBLOCK     (NDS_EINPROGRESS)

/* Resource temporarily unavailable */
#define NDS_EAGAIN          (NDS_EWOULDBLOCK)

/* Operation already in progress*/
#define NDS_EALREADY        (NDS_EINPROGRESS)

/* Socket operation on non-socket */
#define NDS_ENOTSOCK        30
/* Destination address required */
#define NDS_EDESTADDREQ     12
/* Message too long */
#define NDS_EMSGSIZE        33 /* E_OUTPUTFULL */
/* Protocol wrong type for socket */
#define NDS_EPROTOTYPE      32 /* E_OPNOTSUPPORT */
/* Protocol not available */
#define NDS_ENOPROTOOPT     27
/* Protocol not supported */
#define NDS_EPROTONOSUPPORT (NDS_ENOPROTOOPT)
/* Socket type not supported */
#define NDS_ESOCKTNOSUPPORT 41    /* E_TNOSUPPORT */
/* Operation not supported */
#define NDS_EOPNOTSUPP      32 /* E_OPNOTSUPPORT */
/* Address family not supported by protocol family */
#define NDS_EAFNOSUPPORT    3
/* Protocol family not supported */
#define NDS_EPFNOSUPPORT    (NDS_EAFNOSUPPORT)
/* Address already in use */
#define NDS_EADDRINUSE      2
/* Can't assign requested address */
#define NDS_EADDRNOTAVAIL   1

/* Network is down */
#define NDS_ENETDOWN        24
/* Network is unreachable */
#define NDS_ENETUNREACH     25
/* Socket is not connected */
#define NDS_ENOTCONN        28
/* Software caused connection abort */
#define NDS_ECONNABORTED    (NDS_ENOTCONN)
/* Connection reset by peer */
#define NDS_ECONNRESET      (NDS_ENOTCONN)
/* No buffer space available */
#define NDS_ENOBUFS         26    /* E_NOPKTS */
/* Socket is already connected */
#define NDS_EISCONN         20 

/* Network dropped connection on reset */
#define NDS_ENETRESET       (NDS_ENOTCONN)
/* Can't send after socket shutdown */
#define NDS_ESHUTDOWN       39
/* Operation timed out */
#define NDS_ETIMEDOUT       40
/* Connection refused */
#define NDS_ECONNREFUSED    11
/* No route to host */
#define NDS_EHOSTUNREACH    25  /* E_NETUNREACH */

/* Cilent has already opened maximum allowed TCP sockets */
#define NDS_MAX_TCP_SOCKETS_ERROR            501

/* Cilent has already opened maximum allowed UDP sockets */
#define NDS_MAX_UDP_SOCKETS_ERROR            502

/* Protocol Levels */
#define NDS_SOL_SOCKET         0x7fff
#define NDS_IP_PROTOIP         0
#define NDS_IP_PROTOTCP        6

/*
 * SOL_SOCKET Option Names 
 */
#define NDS_SO_REUSEADDR           0x0004  /* allow local address reuse */
#define NDS_SO_SNDBUF              0x1001  /* send buffer size */
#define NDS_SO_RCVBUF              0x1002  /* receive buffer size */
#define NDS_SO_SNDLOWAT            0x1003  /* send low-water mark */
#define NDS_SO_RCVLOWAT            0x1004  /* receive low-water mark */
#define NDS_SO_UNPACKEDDATA        0x4000  /* DSP only: user data is unpacked */
#define NDS_SO_KEEPALIVE           0x0008  /* keep connections alive */
#define NDS_SO_DONTROUTE           0x0010  /* just use interface addresses */
#define NDS_SO_LINGER              0x0080  /* linger on close if data present */

/*
 * IP_PROTOIP Option Names 
 */
#define NDS_IPO_TTL                0x0001
#define NDS_IPO_TOS                0x0002
#define NDS_IPO_SRCADDR            0x0004
#define NDS_IPO_MULTICAST_TTL      0x0008
#define NDS_IPO_MULTICAST_IF       0x0010
#define NDS_IPO_ADD_MEMBERSHIP     0x0020
#define NDS_IPO_DROP_MEMBERSHIP    0x0040

/*
 * IP_PROTOTCP Option Names 
 */

/*
 * Turn ON/OFF disabling Nagle Algorithm (default OFF, Nagle algoritm
 * enabled: delay sending non full-size segments when it does not empty
 * the queue.)
 */
#define NDS_TCP_NODELAY            0x0001

/* 0x0002 is reserved */
/*
 * Turn ON/OFF non usage of push bit when send queue is emptied.
 * (Default OFF: Push bit set when send queue is emptied)
 */
#define NDS_TCP_NOPUSH             0x0004

/*
 * Make urgent pointer point to last byte of urgent data (RFC1122)
 * (Default on)
 */
#define NDS_TCP_STDURG             0x0008

/*
 * Set amount of time before a connection is broken once TCP starts
 * retransmission, or probing a zero window. 0 means use default value,
 * -1 means retransmit forever. If a positive value is specified, it may be
 * rounded up to the implementation's next retransmission time.
 * (Note set both a value and a flag.)
 */
#define NDS_TCP_MAXRT              0x0010

/* 0x0020 is reserved */
#define NDS_TCP_MAXSEG             0x4000 /* Set Maximum TCP segment */

/* Set keep alive timeout (default 7200 seconds) */
#define NDS_TCP_KEEPALIVE          0x4001

/* socket call failed */
#define NDS_SOCKET_ERROR       -1

/* No error */
#define NDS_ENOERROR           0


/*******************************************************
 *    NDS Socket API                                       *
 *******************************************************/

/* Creating a socket */
LONG NDSSocketCreate (LONG family, LONG type, LONG protocol);

/* Closing a created socket */
LONG NDSSocketClose (LONG socket);

/* Bind an address to an unnamed socket */
LONG NDSSocketBind (LONG socket, 
               const struct nds_sock_addr *localAddressPtr, 
               LONG localAddressLength);

/* Socket connect */
LONG NDSSocketConnect (LONG socket, 
                  const struct nds_sock_addr *remoteAddressPtr, 
                  LONG remoteAddressLength);

/* Send data over connect socket */
LONG NDSSocketSend(LONG socket, BYTE *buffer, LONG buflen, LONG  flags);

/* Send data over an unconnected socket */
LONG NDSSocketSendTo(LONG socket, BYTE *buffer, LONG buflen, LONG  flags, const struct nds_sock_addr *to, LONG to_len);

/* Receive data on a connected socket */
LONG NDSSocketRecv(LONG socket, BYTE *buffer, LONG buflen, LONG  flags);

/* Receive data on an unconnected socket */
LONG NDSSocketRecvFrom(LONG socket,  BYTE *buffer, 
                  LONG buflen, LONG flags, 
                  struct nds_sock_addr *from,LONG *fromlen);

/* Wait for an event on a socket or a group of sockets */
LONG NDSSocketSelect (LONG num_sockets, nds_fd_set *readSocketsPtr,  nds_fd_set *writeSocketsPtr,  nds_fd_set *exceptionsSocketsPtr, struct nds_timeval *timeOutPtr);

/* Get the error code value when a socket fails */
LONG NDSSocketGetError (LONG socket);

/* Register a call-back function associated with a socket */
LONG NDSSocketRegisterCB (LONG socket, 
                          NDSUserSocketCBFuncPtr  socketCBFuncPtr, 
                          LONG eventFlags);

/* Register a call-back function with parameters */
LONG NDSSocketRegisterCBParam (LONG socket, NDSUserSocketCBParamFuncPtr
                                            socketCBParamFuncPtr, void *socketUserPtr, LONG eventFlags);

/* Set socket options */
LONG NDSSocketSetOpt(LONG socket, LONG proto_level, LONG option_name, const BYTE *option_val, 
                                                                      LONG option_len);

/* Retrieve options associated with a socket */
LONG NDSSocketGetOpt(LONG socket, LONG proto_level, LONG option_name, BYTE *option_val, 
                                                                      LONG *option_len);

LONG NDSSocketGetName(LONG socket, struct nds_sock_addr *myaddress, LONG *address_len);

LONG NDSSocketIoctl(LONG socket, LONG command, ULONG *argp);

LONG NDSSocketGetPeerName(LONG socket, struct nds_sockaddr_in *peer_addr);

	
/* Converts ULONG from host order to network order */
ULONG nds_htonl(ULONG val);

/* Converts USHORT from host order to network order */
USHORT nds_htons(USHORT val);

/* Converts ULONG from network order to host order */
ULONG nds_ntohl(ULONG val);

/* Converts USHORT from network order to host order */
USHORT nds_ntohs(USHORT val);

/* Converts IP address in dotted decimal notation to 
   ULONG */
ULONG nds_inet_addr(BYTE *str);

/* Converts IP address in ULONG to dotted decimal notation */
BYTE* nds_inet_ntoa(struct nds_in_addr address);

/* Join a Multicast group.( NOTE : The socket is set as non-blocking by this function ) */
LONG NDSJoinMcastGroup (LONG socket, struct nds_in_addr mcast_addr);

/* Leave a Multicast group */
LONG NDSLeaveMcastGroup (LONG socket, struct nds_in_addr mcast_addr);

#endif /* #ifndef NDS_SOCK_H */



