
#ifndef HTTPC_SOCKET_CLASS_HEADER_INC
#define HTTPC_SOCKET_CLASS_HEADER_INC


#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
#include "apiofs.h"
#endif


#define BAD_SOCKET    -1
#define INVALID_DNS_HANDLE (0xFFFFFFFF)
#define SIZE_OF_INT sizeof(int)

#ifdef CORE_IP_HTTP_FILE_SOCKET_BUFFER_SIZE
#define SOCKET_SK_BUFF_SIZE CORE_IP_HTTP_FILE_SOCKET_BUFFER_SIZE
#else
#define SOCKET_SK_BUFF_SIZE (1024 * 1024)
#endif

#ifdef ENABLE_IPV6_SUPPORT
#define MAX_IP_ADDR_SIZE                    (129)
#else
#define MAX_IP_ADDR_SIZE                    (16)
#endif

#ifndef MAX_HTTP_DNS_ADDRESSES_SUPPORTED
#define MAX_HTTP_DNS_ADDRESSES_SUPPORTED 3
#endif


typedef struct _socket_object       SOCKET_OBJECT;
typedef struct _socket_group_object SOCKET_GROUP_OBJECT;
typedef struct _addr_object         ADDR_OBJECT;


typedef int SOCKET_STATUS;


typedef enum _fd_type
{
    READ_FD,
    WRITE_FD,
    EXCEPTION_FD,
    ALL_FD
}FD_TYPE;


typedef enum socket_connection_status
{
    CONNECTION_IN_PROGRESS,
    CONNECTED,
    CONNECTION_REFUSED,
    ERROR_IN_CONNECTION
    
}SOCKET_CONNECTION_STATUS;

typedef enum socket_error_value
{
    CONNECTION_ERROR,
    INTERNAL_ERROR,
    UNSPECIFIED_ERROR

}SOCKET_ERROR_VALUE;


typedef SOCKET_STATUS (*FP_CREATESOCKET)(SOCKET_OBJECT* socket_object);
typedef SOCKET_STATUS (*FP_CONNECTSOCKET)(SOCKET_OBJECT* socket_object);
typedef SOCKET_STATUS (*FP_RECVDATA)(SOCKET_OBJECT* socket_object,
                                 MEMORY_OBJECT* mem_object, LONG *recv_bytes);
typedef SOCKET_STATUS (*FP_SENDDATA)(SOCKET_OBJECT* socket_object, 
                                 MEMORY_OBJECT* mem_object, ULONG *send_bytes);

typedef SOCKET_STATUS (*FP_DESTROYSOCKET)(SOCKET_OBJECT* socket_object);
typedef SOCKET_STATUS (*FP_PRINTSOCKETDETAILS)(SOCKET_OBJECT* socket_object);
typedef SOCKET_STATUS (*FP_GETLASTSOCKETERROR)(SOCKET_OBJECT* socket_object);
typedef SOCKET_STATUS (*FP_MAKESOCKETNONBLOCKING)(SOCKET_OBJECT* socket_object);
typedef BOOLEAN (*FP_ISSOCKCONNINPROGRESS)(SOCKET_OBJECT* socket_object);
typedef USHORT (*FP_PROCESSSOCKETERROR) (SOCKET_OBJECT* socket_object);

typedef SOCKET_STATUS (*FP_MAKESOCKETREUSABLE) (SOCKET_OBJECT *socket_obj);
typedef SOCKET_STATUS (*FP_SETSOCKETSENDBUFFERSIZE) (SOCKET_OBJECT *socket_obj);
typedef SOCKET_STATUS (*FP_SETSOCKETRECVBUFFERSIZE) (SOCKET_OBJECT *socket_obj);
typedef SOCKET_STATUS (*FP_SETSOCKETTCPDELAYEDACKTIME) (SOCKET_OBJECT *socket_obj);
typedef SOCKET_STATUS (*FP_SETSOCKETTCPNODELAYOPTION) (SOCKET_OBJECT *socket_obj);
typedef SOCKET_STATUS (*FP_SETSOCKETLINGEROPTION) (SOCKET_OBJECT *socket_obj)   ;

typedef BOOLEAN (*FP_ISBOTHADDRESSSAME)(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);

typedef SOCKET_STATUS (*FP_GETPEERADDRESS)(SOCKET_OBJECT *socket_obj,ADDR_OBJECT *peer_addr);
typedef BOOLEAN (*FP_ISSOCKETCLOSEDBYPEER)(SOCKET_OBJECT* socket_obj);

typedef SOCKET_ERROR_VALUE (*FP_GETSOCKETERROR)(SOCKET_OBJECT *socket_obj);
typedef SOCKET_CONNECTION_STATUS (*FP_GETSOCKETCONNECTIONSTATUS)(SOCKET_OBJECT *socket_obj);



typedef void    (*FP_SET_THIS_SOCKET_IN_FDSET)(SOCKET_GROUP_OBJECT *sock_grp_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type);
typedef BOOLEAN (*FP_IS_ANY_SOCKET_READY_FOR_IO)(SOCKET_GROUP_OBJECT* sock_group_obj);
typedef BOOLEAN (*FP_IS_THIS_SOCKET_READABLE)(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
typedef BOOLEAN (*FP_IS_THIS_SOCKET_WRITABLE)(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
typedef SOCKET_STATUS (*FP_BINDSOCKETTOINTERFACE) (SOCKET_OBJECT *socket_obj, NW_DEV_TYPE nw_type);
#endif



struct _socket_group_object
{
    FP_IS_ANY_SOCKET_READY_FOR_IO   IsAnySocketReadyForIO;
};

typedef enum __address_type__
{
    INVALID_ADDRESS_FAMILY = 0,
    IP_V4,
    IP_V6
}ADDR_FAMILY;

struct _addr_object
{
   char            ip_addr[MAX_IP_ADDR_SIZE]; /* To avoid conversion in multiple contexts, ip address is stored only as a string */
   ULONG           port;    
   ADDR_FAMILY  address_type; 
};


typedef enum socket_type
{
    INVALID_SOCKET_TYPE = 0,
    LinuxIPV4,
    LinuxIPV6,
    TreckIPV4,
    TreckIPV6,
    SecureIPV4,
    SecureIPV6
}SOCKET_TYPE;




struct _socket_object
{
    FP_CREATESOCKET                 CreateSocket;
    FP_CONNECTSOCKET                ConnectSocket;
    FP_RECVDATA                     RecvData;
    FP_SENDDATA                     SendData;
    FP_DESTROYSOCKET                DestroySocket;
    FP_ISSOCKCONNINPROGRESS         IsSocketConnectionInProgress;
    FP_GETLASTSOCKETERROR           GetLastSocketError;
    FP_GETSOCKETCONNECTIONSTATUS    GetSocketConnectionStatus;     
    FP_MAKESOCKETNONBLOCKING        MakeSocketNonBlocking;
    FP_MAKESOCKETREUSABLE           MakeSocketReusable;
    FP_SETSOCKETSENDBUFFERSIZE      SetSocketSendBufferSize;
    FP_SETSOCKETRECVBUFFERSIZE      SetSocketRecvBufferSize;
    FP_SETSOCKETTCPDELAYEDACKTIME   SetSocketTcpDelayedAckTime;
    FP_SETSOCKETTCPNODELAYOPTION    SetSocketTCPNoDelayOption;
    FP_SETSOCKETLINGEROPTION        SetSocketLingerOption;
    FP_ISBOTHADDRESSSAME            IsBothAddressesSame;
    FP_GETPEERADDRESS               GetPeerAddress;
    FP_ISSOCKETCLOSEDBYPEER         IsSocketClosedByPeer;
    FP_GETSOCKETERROR               GetSocketError;


    FP_SET_THIS_SOCKET_IN_FDSET     SetThisSocketInFDSet;
    FP_IS_THIS_SOCKET_READABLE      IsThisSocketReadable;
    FP_IS_THIS_SOCKET_WRITABLE      IsThisSocketWritable;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
    FP_BINDSOCKETTOINTERFACE      BindSocketToInterface;
#endif    
    
    int                             socket_number;
    int                             *sec_sock_ref;
    int                             last_error;
    ADDR_OBJECT                     address;
    SOCKET_TYPE                     socket_type;
    int                             sock_send_recv_buf_size;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
    NW_DEV_TYPE      sock_bound_to_interface;
#endif
};

SOCKET_STATUS InitV6Socket(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS InitTreckSocket(SOCKET_OBJECT *socket_obj);


#endif

