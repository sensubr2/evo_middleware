
/* ANSI includes */
#include <string.h>
#if !defined(CDI) || defined(CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE)

#include <unistd.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apixdbg.h"
#include "coredbg.h"

#include "type.h"
#include "coresock.h"
#include "SocketClass.h"

#include "TreckSocketGrpObject.h"
#include "TreckSocket.h"

typedef struct sockaddr SOCKADDR;


/******************************************************************************
 *
 *  Function Name  : DoDnsResolutionTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketTreck(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;


    socket_object->socket_number = BAD_SOCKET;
    socket_object->socket_number = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if(BAD_SOCKET == socket_object->socket_number)
    {
        status = NOT_OK;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name  : ConnectSocketTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS ConnectSocketTreck(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;
    struct sockaddr_in clientService;


    if(BAD_SOCKET != socket_object->socket_number)
    {
        memset(&clientService, 0, sizeof(clientService));

        clientService.sin_family    = AF_INET;
        clientService.sin_len       = sizeof(sockaddr_in);
        clientService.sin_addr      = inet_addr(socket_object->address.ip_addr);
        clientService.sin_port      = htons(socket_object->address.port);

        if (0 == connect(socket_object->socket_number, 
                    (SOCKADDR*) &clientService, sizeof(clientService)))
        {
            status = OK;
        }
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name  : RecvDataTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataTreck(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, LONG *rx_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;


    if(NULL != mem_object->ptr &&  0 < mem_object->size
            && BAD_SOCKET != socket_object->socket_number)
    {
        *rx_bytes = recv(socket_object->socket_number,
                mem_object->ptr,
                mem_object->size,
                flags);
    }
    if(0 > *rx_bytes)
    {
        status = NOT_OK;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name  : SendDataTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataTreck(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *send_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;


    if(NULL != mem_object->ptr &&  0 < mem_object->size 
            && BAD_SOCKET != socket_object->socket_number)
    {
        *send_bytes = send(socket_object->socket_number,
                mem_object->ptr,
                mem_object->size,
                flags);
    }
    if(0 > *send_bytes)
    {
        status = NOT_OK;
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name  : DestroySocketTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketTreck(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;


    if (BAD_SOCKET != socket_object->socket_number)
    {
        /* CQ1920222 - TreckSocket should not call Linux close. Corrected it to closesocket */
        closesocket(socket_object->socket_number);
        socket_object->socket_number = BAD_SOCKET;
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorTreck
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorTreck(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;

    socket_object->last_error = IpGetLastError ();
    return status;
}


/******************************************************************************
 *
 *  Function Name : IsV4SocketConnectionInProgress
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsTreckSocketConnectionInProgress(SOCKET_OBJECT *socket_obj)
{
    BOOLEAN ret_value = FALSE;

    if ((socket_obj->last_error == E_INPROGRESS) ||
            (socket_obj->last_error == E_ISCONN) ||
            (socket_obj->last_error == E_INTR))
    {
        ret_value = TRUE;
    }

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : MakeV4SocketNonBlocking
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
SOCKET_STATUS MakeTreckSocketNonBlocking(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status;
    ULONG           nonBlocking = 1; 

    ioctlsocket(socket_obj->socket_number, FIONBIO, &nonBlocking);
    status = OK;

    return status;
}


/******************************************************************************
 *
 *  Function Name : MakeTreckSocketReusable
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeTreckSocketReusable(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = OK;   
    int             option = 1;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET,
                SO_REUSEADDR, 
                (PFCCHAR)&option,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetTreckSocketSendBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetTreckSocketSendBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET,
                SO_SNDBUF, 
                (const void *) &socket_obj->sock_send_recv_buf_size,
                SIZE_OF_INT);
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name : SetTreckSocketRecvBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetTreckSocketRecvBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET,
                SO_RCVBUF, 
                (const void *) &socket_obj->sock_send_recv_buf_size,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetTreckSocketTcpDelayedAckTime
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetTreckSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj)
{
    int tcp_dly_ack_time = 0;
    SOCKET_STATUS   status = NOT_OK;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                IP_PROTOTCP,
                TM_TCP_DELAY_ACK, 
                (const void *) &tcp_dly_ack_time,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetTreckSocketTCPNoDelayOption
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetTreckSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;
    int tcp_no_delay_option_value = 1;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                IP_PROTOTCP,
                TCP_NODELAY, 
                (const void *) &tcp_no_delay_option_value,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetTreckSocketLingerOption
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetTreckSocketLingerOption(SOCKET_OBJECT *socket_obj)
{

    struct linger   linger = { 0 };
    SOCKET_STATUS   status = NOT_OK;

    linger.l_onoff  = 1;
    linger.l_linger = 0;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET,
                SO_LINGER, 
                (const char *) &linger,
                sizeof(linger));
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name  : GetV6PeerAddress
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetTreckPeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr)
{
    int status = NOT_OK;
    struct sockaddr_in treck_peer_addr;
    struct in_addr IPAddr;
    
    status = IpGetPeerName(socket_obj->socket_number,(struct sockaddr*) &treck_peer_addr);

    peer_addr->address_type = treck_peer_addr.sin_family;    
    peer_addr->port         = ntohs(treck_peer_addr.sin_port);  
    IPAddr.s_addr           = treck_peer_addr.sin_addr;

    strcpy(peer_addr->ip_addr,inet_ntoa(IPAddr));    

    return status;

}


/******************************************************************************
 *
 *  Function Name  : IsBothTreckAddressesSame
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsBothTreckAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
{
    BOOLEAN status = FALSE;

    if (AF_INET == peer_addr->address_type)
    {
        status = ( (peer_addr->port == address->port ) && ( 0 == (strcmp(peer_addr->ip_addr,address->ip_addr))));
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name  : IsTreckSocketClosedByPeer
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsTreckSocketClosedByPeer(SOCKET_OBJECT* socket_obj)
{
    BOOLEAN status = FALSE;
    fd_set fd_read;
    struct timeval f_select_timeout = {0, 0}; /* secs, usecs */
    int result=0;

    FD_ZERO(&fd_read);
    FD_SET(socket_obj->socket_number, &fd_read);

    result = select(socket_obj->socket_number+1,&fd_read,NULL,NULL,&f_select_timeout);

    if (result < 0)
    {
        HTTPC_EXT_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "IsSocketConnected",
                    "select failed.. so close this conn SOCKET ERROR!! select() result = %d",
                    result));
        status = TRUE;
    }
    else if(FD_ISSET(socket_obj->socket_number, &fd_read))
    {

        HTTPC_EXT_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "IsSocketConnected",
                    "Readfd is set.. so close this conn @ socket %d",
                    socket_obj->socket_number));
        status = TRUE;
    }
    else
    {
        HTTPC_EXT_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "IsSocketConnected",
                    "Readfd is not set.. so use this conn @ socket %d",
                    socket_obj->socket_number));
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name  : GetTreckSocketConnectionStatus
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetTreckSocketConnectionStatus(SOCKET_OBJECT *socket_obj)
{
    return CONNECTED ;
#if 0    
    int StateValue = -1;
    int option_len = 0;
    int ReturnValue = -1;

    SOCKET_CONNECTION_STATUS ConnectionStatus = ERROR_IN_CONNECTION;

    option_len = sizeof(StateValue);  

    ReturnValue = getsockopt(socket_obj->socket_number,
            SOL_SOCKET,
            SO_ERROR,
            (const char *)(StateValue),
            &option_len);

    if (-1 != ReturnValue)
    {
        switch(StateValue)
        {
            case E_ISCONN:
                {
                    ConnectionStatus = CONNECTED;
                    break;
                }
            case E_INPROGRESS:
                {
                    ConnectionStatus = CONNECTION_IN_PROGRESS;
                    break;
                }

            case E_INTR:
            case E_NETUNREACH:   
            case E_CONNREFUSED:  
            case E_NETDOWN:      
            case E_NOTCONN:      
            case E_SHUTDOWN:    
            default:
                {
                    ConnectionStatus = CONNECTION_REFUSED;
                    break;
                }

        }
    }

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetTreckSocketConnectionStatus",
                "ConnectionStatus =  [%d]",ConnectionStatus));
    return ConnectionStatus;
#endif    
}


/******************************************************************************
 *
 *  Function Name  : GetV6SocketError
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_ERROR_VALUE GetTreckSocketError(SOCKET_OBJECT *socket_obj)
{
    SOCKET_ERROR_VALUE  SocketError = UNSPECIFIED_ERROR;

    socket_obj->GetLastSocketError(socket_obj);

    switch (socket_obj->last_error)
    {
        case E_BADF:
        case E_FAULT:
        case E_NOTSOCK:
        case E_ISCONN:
        case E_CONNREFUSED:
        case E_ADDRINUSE:
        case E_AFNOSUPPORT:
        case E_ACCESS:
        case E_ADDRNOTAVAIL:
        case E_PPPNOTOPEN:
        case E_NETDOWN:
        case E_NOSERVERS:
        case E_NOTCONN:    
        case E_TIMEDOUT:   
        case E_NETUNREACH:        
        case E_IFACECLOSED:         /* ip interface closed - this should not happen
                                       after network has been enabled */
            SocketError = CONNECTION_ERROR;
            break;

        case E_MFILE:               /* no socket available */
        case E_NOPKTS:              /* no buffer space */
        case E_TNOSUPPORT:          /* socket type not supported */
            SocketError = INTERNAL_ERROR;
            break;

        default:
            SocketError = UNSPECIFIED_ERROR;
            break;
    }

    return SocketError;

}



void TreckGetMaxSockFd(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{

    TRECK_SOCK_GROUP_OBJ *treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)sock_group_obj;     

    if (socket_obj->socket_number >= treck_group_obj->max_socket_fd)
    {
        treck_group_obj->max_socket_fd = socket_obj->socket_number + 1;
    }
}

void SetTreckSocketInFDSet(SOCKET_GROUP_OBJECT *sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type)
{

    TRECK_SOCK_GROUP_OBJ *treck_group_obj = NULL;

    treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)sock_group_obj;

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateTreckSocketGroupObject",
                "treck_group_obj  = [%p]",treck_group_obj));


    if(fd_type == WRITE_FD)
        FD_SET(socket_obj->socket_number, &(treck_group_obj->write_fd_set));
    else if(fd_type == READ_FD)    
        FD_SET(socket_obj->socket_number, &(treck_group_obj->read_fd_set));
    else
    {}        

    TreckGetMaxSockFd(sock_group_obj,socket_obj);

}

BOOLEAN IsTreckSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    TRECK_SOCK_GROUP_OBJ *treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)sock_group_obj;  
    return (FD_ISSET(socket_obj->socket_number, &(treck_group_obj->read_fd_set))); 
}

BOOLEAN IsTreckSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    TRECK_SOCK_GROUP_OBJ *treck_group_obj = (TRECK_SOCK_GROUP_OBJ *)sock_group_obj;    
    return (FD_ISSET(socket_obj->socket_number, &(treck_group_obj->write_fd_set)));     
}




/******************************************************************************
 *
 *  Function Name : InitTreckSocket
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS InitTreckSocket(SOCKET_OBJECT *socket_obj)
{
    socket_obj->CreateSocket                    =   CreateSocketTreck;
    socket_obj->ConnectSocket                   =   ConnectSocketTreck;
    socket_obj->RecvData                        =   RecvDataTreck;
    socket_obj->SendData                        =   SendDataTreck;
    socket_obj->DestroySocket                   =   DestroySocketTreck;
    socket_obj->GetLastSocketError              =   GetLastSocketErrorTreck;
    socket_obj->IsSocketConnectionInProgress    =   IsTreckSocketConnectionInProgress;
    socket_obj->MakeSocketNonBlocking           =   MakeTreckSocketNonBlocking;
    socket_obj->MakeSocketReusable              =   MakeTreckSocketReusable;
    socket_obj->SetSocketSendBufferSize         =   SetTreckSocketSendBufferSize;
    socket_obj->SetSocketRecvBufferSize         =   SetTreckSocketRecvBufferSize;
    socket_obj->SetSocketTcpDelayedAckTime      =   SetTreckSocketTcpDelayedAckTime;
    socket_obj->SetSocketTCPNoDelayOption       =   SetTreckSocketTCPNoDelayOption;
    socket_obj->SetSocketLingerOption           =   SetTreckSocketLingerOption;
    socket_obj->IsBothAddressesSame             =   IsBothTreckAddressesSame;
    socket_obj->GetPeerAddress                  =   GetTreckPeerAddress;
    socket_obj->IsSocketClosedByPeer            =   IsTreckSocketClosedByPeer;
    socket_obj->GetSocketError                  =   GetTreckSocketError;
    socket_obj->GetSocketConnectionStatus       =   GetTreckSocketConnectionStatus;


    socket_obj->SetThisSocketInFDSet            =   SetTreckSocketInFDSet;
    socket_obj->IsThisSocketReadable            =   IsTreckSocketReadable;
    socket_obj->IsThisSocketWritable            =   IsTreckSocketWritable;

    return  (socket_obj->CreateSocket(socket_obj));

}
#endif
