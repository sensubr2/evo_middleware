#ifndef _ARA_STUBS_H_
#define _ARA_STUBS_H_

#include "errno.h"


#ifndef _POSIX
typedef int socklen_t;
#endif


#if 0
typedef struct fd_set {
        u_int   fd_count;               /* how many are SET? */
        SOCKET  fd_array[FD_SETSIZE];   /* an array of SOCKETs */
} fd_set;
#endif


#define socket socket_stubs
#define send send_stubs
#define recv recv_stubs
#define htons htons_stubs

#define inet_pton inet_pton_stubs
#define connect connect_stubs
#define socket socket_stubs
#define close close_stubs
#define setsockopt setsockopt_stubs
#define accept accept_stubs
#define bind bind_stubs
#define listen listen_stubs
#define select Select_stubs
#define FD_ISSET(__X__,__Y__) 1  

#ifdef _POSIX
#define MSG_WAITALL    0
#define	TCP_KEEPCNT 	0
#define	TCP_KEEPIDLE	1
#define	TCP_KEEPINTVL   2
#endif



typedef enum stubs_err
{
	SOCKET_INDEX 		= 0,
	BIND_INDEX		= 1,
	ACCEPT_INDEX 		= 2,
	SETSOCKOPT_INDEX	= 3,
	CLOSE_INDEX 		= 4,
	INET_PTONS_INDEX 	= 5,
	HTONS_INDEX 		= 6,
	RECV_INDEX 		= 7,
	SEND_INDEX 		= 8,
	CONNECT_INDEX = 9,
	LISTEN_INDEX = 10,
	SELECT_INDEX = 10
} STUBS_ERROR;


int socket_stubs	(int socket_family, int socket_type, int protocol);
int send_stubs(int sockfd, const void *buf, int len, int flags);
int recv_stubs(int sockfd, void *buf, int len, int flags);
unsigned short htons_stubs ( unsigned short hostshort);
int inet_pton_stubs(int af, const char *src, void *dst);
int connect_stubs(int sockfd, const struct sockaddr *addr, int addrlen);
int close_stubs(int fd);

int setsockopt_stubs(int socket, int level, int option_name, const void *option_value, socklen_t option_len);

int accept_stubs(int sockfd, struct sockaddr *addr, socklen_t *addrlen);

int bind_stubs(int sockfd, const struct sockaddr *addr,
         socklen_t addrlen);

void Set_Stubs_error(int Index,int errNo );
int listen_stubs(int sockfd, int backlog);

int Select_stubs(int nfds, void *readfds, void *writefds,void *exceptfds, struct timeval *timeout);

int reset_stubsBuffer();


#if 0
typedef struct in_addr {
        union {
                struct { unsigned char s_b1,s_b2,s_b3,s_b4; } S_un_b;
                struct { unsigned short s_w1,s_w2; } S_un_w;
                unsigned long S_addr;
        } S_un;
struct sockaddr_in {
        short   sin_family;
        short sin_port;
        struct  in_addr sin_addr;
        char    sin_zero[8];
};

struct sockaddr {
        short sa_family;              /* address family */
        char  sa_data[14];            /* up to 14 bytes of direct address */
};

struct timeval {
        long    tv_sec;         /* seconds */
        long    tv_usec;        /* and microseconds */
};

/*
 * Types
 */
#define SOCK_STREAM     1               /* stream socket */
#define SOCK_DGRAM      2               /* datagram socket */
#define SOCK_RAW        3               /* raw-protocol interface */
#define SOCK_RDM        4               /* reliably-delivered message */
#define SOCK_SEQPACKET  5               /* sequenced packet stream */
/*
 * Constants and structures defined by the internet system,
 * Per RFC 790, September 1981, taken from the BSD file netinet/in.h.
 */

/*
 * Protocols
 */
#define IPPROTO_IP              0               /* dummy for IP */
#define IPPROTO_ICMP            1               /* control message protocol */
#define IPPROTO_IGMP            2               /* group management protocol */
#define IPPROTO_GGP             3               /* gateway^2 (deprecated) */
#define IPPROTO_TCP             6               /* tcp */
#define IPPROTO_PUP             12              /* pup */
#define IPPROTO_UDP             17              /* user datagram protocol */
#define IPPROTO_IDP             22              /* xns idp */
#define IPPROTO_ND              77              /* UNOFFICIAL net disk proto */

#define IPPROTO_RAW             255             /* raw IP packet */
#define IPPROTO_MAX             256

/*
 * Address families.
 */
#define AF_UNSPEC       0               /* unspecified */
#define AF_UNIX         1               /* local to host (pipes, portals) */
#define AF_INET         2               /* internetwork: UDP, TCP, etc. */
#define AF_IMPLINK      3               /* arpanet imp addresses */
#define AF_PUP          4               /* pup protocols: e.g. BSP */
#define AF_CHAOS        5               /* mit CHAOS protocols */
#define AF_IPX          6               /* IPX and SPX */
#define AF_NS           6               /* XEROX NS protocols */
#define AF_ISO          7               /* ISO protocols */
#define AF_OSI          AF_ISO          /* OSI is ISO */
#define AF_ECMA         8               /* european computer manufacturers */
#define AF_DATAKIT      9               /* datakit protocols */
#define AF_CCITT        10              /* CCITT protocols, X.25 etc */
#define AF_SNA          11              /* IBM SNA */
#define AF_DECnet       12              /* DECnet */
#define AF_DLI          13              /* Direct data link interface */
#define AF_LAT          14              /* LAT */
#define AF_HYLINK       15              /* NSC Hyperchannel */
#define AF_APPLETALK    16              /* AppleTalk */
#define AF_NETBIOS      17              /* NetBios-style addresses */
#define AF_VOICEVIEW    18              /* VoiceView */
#define AF_FIREFOX      19              /* FireFox */
#define AF_UNKNOWN1     20              /* Somebody is using this! */
#define AF_BAN          21              /* Banyan */

#define AF_MAX          22

#define SOL_SOCKET      0xffff          /* options for socket level */
/*
 * Additional options.
 */
#define SO_SNDBUF       0x1001          /* send buffer size */
#define SO_RCVBUF       0x1002          /* receive buffer size */
#define SO_SNDLOWAT     0x1003          /* send low-water mark */
#define SO_RCVLOWAT     0x1004          /* receive low-water mark */
#define SO_SNDTIMEO     0x1005          /* send timeout */
#define SO_RCVTIMEO     0x1006          /* receive timeout */
#define SO_ERROR        0x1007          /* get error status and clear */
#define SO_TYPE         0x1008          /* get socket type */


#define EWOULDBLOCK      		100     
#define EINPROGRESS       		101   
#define EALREADY        		102
#define ENOTSOCK         		103      
#define EDESTADDRREQ     		104   
#define EMSGSIZE        		105   
#define EPROTOTYPE       		106   
#define ENOPROTOOPT      		107   
#define EPROTONOSUPPORT  		108      
#define ESOCKTNOSUPPORT  		109      
#define EOPNOTSUPP              110
#define EPFNOSUPPORT            111
#define EAFNOSUPPORT            112
#define EADDRINUSE              113
#define EADDRNOTAVAIL           114
#define ENETDOWN                115
#define ENETUNREACH             116
#define ENETRESET               117
#define ECONNABORTED            118
#define ECONNRESET              119
#define ENOBUFS                 120
#define EISCONN                 121
#define ENOTCONN                122
#define ESHUTDOWN               123
#define ETOOMANYREFS            124
#define ETIMEDOUT               125
#define ECONNREFUSED            126
#define ELOOP                   127
#define ENAMETOOLONG            128
#define EHOSTDOWN               129
#define EHOSTUNREACH            130
#define ENOTEMPTY               131
#define EPROCLIM                132
#define EUSERS                  133
#define EDQUOT                  134
#define ESTALE                  135
#define EREMOTE                 136

int errno;


int socket	(int socket_family, int socket_type, int protocol);
int send(int sockfd, const void *buf, int len, int flags);
int recv(int sockfd, void *buf, int len, int flags);
unsigned int  socket ( int af, int type, int protocol);
unsigned short htons ( unsigned short hostshort);
int inet_pton(int af, const char *src, void *dst);
int connect(int sockfd, const struct sockaddr *addr, int addrlen);
int close(int fd);
#endif
#endif
