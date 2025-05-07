
#ifdef CDI

/* ANSI includes */


#include <stdio.h>
#include <string.h>

#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/tcp.h>


#ifndef STBS /*CQ1279810*/
#include <sys/ioctl.h>
#else
#include "ip_stbs_ext.h"
#endif


#include "LinuxSocketGrpObject.h"
#include "IPV6Socket.h"


typedef struct sockaddr SOCKADDR;

/******************************************************************************
 *
 *  Function Name  : DoDnsResolutionIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketIPV6(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;

    socket_object->socket_number = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);

    if(BAD_SOCKET == socket_object->socket_number)
    {
        status = NOT_OK;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name  : ConnectSocketIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS ConnectSocketIPV6(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;
    struct sockaddr_in6 ConnectTo = {0};

    ConnectTo.sin6_family   = AF_INET6;
    ConnectTo.sin6_port     = htons(socket_object->address.port);


    if (0 < inet_pton(AF_INET6,socket_object->address.ip_addr,
                &(ConnectTo.sin6_addr)))
    {
        if (0 == connect(socket_object->socket_number ,
                        (struct sockaddr *)&ConnectTo,
                        sizeof(ConnectTo)))
        {
            status = OK;
        }
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name  : RecvDataIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataIPV6(SOCKET_OBJECT* socket_object,
        MEMORY_OBJECT* mem_object,
        LONG *rx_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;

    if((*rx_bytes = recv(socket_object->socket_number,
                    mem_object->ptr,
                    mem_object->size,
                    flags)) < 0)
    {
        socket_object->last_error = errno;

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RecvDataIPV6",
                    "recv : rx_bytes = [%d] last_error : [%d] ",
                    *rx_bytes,
                    socket_object->last_error));

        status = NOT_OK;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name  : SendDataIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataIPV6(SOCKET_OBJECT* socket_object,
        MEMORY_OBJECT* mem_object,
        ULONG *send_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;


    if((*send_bytes = send(socket_object->socket_number,
                    mem_object->ptr,
                    mem_object->size,
                    flags)) < 0 )

    {
        socket_object->last_error = errno;

        status = NOT_OK;
		
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendDataIPV6",
                    " send failed .. last_error : [%d] ",
                    socket_object->last_error));

    }


    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendDataIPV6",
                "send : send_bytes = [%d]",*send_bytes));
    return status;
}


/******************************************************************************
 *
 *  Function Name  : DestroySocketIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketIPV6(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;

    if (BAD_SOCKET != socket_object->socket_number)
    {
        close(socket_object->socket_number);
        socket_object->socket_number = BAD_SOCKET;
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorIPV6(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;
    socket_object->last_error = errno;
    return status;
}



/******************************************************************************
 *
 *  Function Name : IsV6SocketConnectionInProgress
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsV6SocketConnectionInProgress(SOCKET_OBJECT *socket_obj)
{
    BOOLEAN ret_value = FALSE;

    if ((socket_obj->last_error == EINPROGRESS) ||
            (socket_obj->last_error == EISCONN) ||
            (socket_obj->last_error == EINTR))
    {
        ret_value = TRUE;
    }

    return ret_value;
}

/******************************************************************************
 *
 *  Function Name : MakeV6SocketNonBlocking
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
SOCKET_STATUS MakeV6SocketNonBlocking(SOCKET_OBJECT *socket_obj)
{

    SOCKET_STATUS   status;
    ULONG           nonBlocking = 1; 

    ioctl(socket_obj->socket_number, FIONBIO, &nonBlocking);
    status = OK;

    return status;
}

/******************************************************************************
 *
 *  Function Name : MakeV6SocketReusable
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeV6SocketReusable(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;
    int                option = 1;


    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET,
                SO_REUSEADDR, 
                (const void *)&option,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetV4SocketSendBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV6SocketSendBufferSize(SOCKET_OBJECT *socket_obj)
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
 *  Function Name : SetV4SocketRecvBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV6SocketRecvBufferSize(SOCKET_OBJECT *socket_obj)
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
 *  Function Name : SetV6SocketTcpDelayedAckTime
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV6SocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = OK;
	
    return status;
}

/******************************************************************************
 *
 *  Function Name : SetV6SocketTCPNoDelayOption
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV6SocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;
    int tcp_no_delay_option_value = 1;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                IPPROTO_TCP,
                TCP_NODELAY, 
                (const void *) &tcp_no_delay_option_value,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetV6SocketLingerOption
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV6SocketLingerOption(SOCKET_OBJECT *socket_obj)
{

    struct linger   linger = { 0 };
    SOCKET_STATUS    status = NOT_OK;

    linger.l_onoff = 1;
    linger.l_linger = 0;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET,
                SO_LINGER, 
                (const void *) &linger,
                sizeof(linger));
    }

    return status;
}



SOCKET_STATUS GetV6PeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr)
{
    int status = NOT_OK;
    
    struct sockaddr_in6 linux_peer_addr;  
    
    socklen_t addr_size = sizeof(linux_peer_addr);

    status = getpeername(socket_obj->socket_number,&linux_peer_addr, &addr_size);

    peer_addr->address_type = linux_peer_addr.sin6_family;    
    peer_addr->port         = ntohs(linux_peer_addr.sin6_port);    

    inet_ntop(AF_INET6,&linux_peer_addr.sin6_addr, peer_addr->ip_addr, sizeof(peer_addr->ip_addr));

    return status;

}

/******************************************************************************
 *
 *  Function Name  : IsBothV6AddressesSame
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsBothV6AddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
{
    BOOLEAN status = FALSE;

    if (AF_INET6 == peer_addr->address_type)
    {
        status = ( (peer_addr->port == address->port ) && ( 0 == (strcmp(peer_addr->ip_addr,address->ip_addr))));
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name  : IsV6SocketClosedByPeer
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsV6SocketClosedByPeer(SOCKET_OBJECT* socket_obj)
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
 *  Function Name : GetV6SocketConnectionStatus
 *
 *  Description   : 
 *
 *  Input Params  : SOCKET_OBJECT *socket_obj
 *
 *  Output Params : none
 *  Returns       : SOCKET_CONNECTION_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetV6SocketConnectionStatus(SOCKET_OBJECT *socket_obj)
{
    int StateValue = -1;
    socklen_t option_len = 0;
    int ReturnValue = -1;

    SOCKET_CONNECTION_STATUS ConnectionStatus = ERROR_IN_CONNECTION;

    option_len = sizeof(StateValue);  

    ReturnValue = getsockopt(socket_obj->socket_number,
            SOL_SOCKET,
            SO_ERROR,
            (void *)(&StateValue),
            &option_len);

    if (-1 != ReturnValue)
    {
        switch(StateValue)
        {

            case 0:         //Success
            case EISCONN:
                {
                    ConnectionStatus = CONNECTED;
                    break;
                }
            case EINPROGRESS:
            case EALREADY:
                {
                    ConnectionStatus = CONNECTION_IN_PROGRESS;
                    break;
                }

            case EINTR:
            case ENETUNREACH:   
            case ECONNREFUSED:  
            case ENETDOWN:      
            case ENOTCONN:      
            default:
                {
                    ConnectionStatus = CONNECTION_REFUSED;
                    break;
                }

        }

    }

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetV4SocketConnectionStatus",
                "Exiting : ConnectionStatus = [%d] StateValue = [%d]",
                ConnectionStatus,StateValue));

    return ConnectionStatus;

}

/******************************************************************************
 *
 *  Function Name  : GetV6SocketError
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_ERROR_VALUE GetV6SocketError(SOCKET_OBJECT *socket_obj)
{
    SOCKET_ERROR_VALUE  SocketError = UNSPECIFIED_ERROR;

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetV6SocketError",
                "last_error  = [%d]",socket_obj->last_error));

    switch (socket_obj->last_error)
    {
        case EBADF:
        case EFAULT:
        case ENOTSOCK:
        case EISCONN:
        case ECONNREFUSED:
        case EADDRINUSE:
        case EAFNOSUPPORT:
        case EPFNOSUPPORT:
        case EADDRNOTAVAIL:
        case ENETDOWN:
        case ENOTCONN:
        case ETIMEDOUT:
        case ENETUNREACH:
        case ECONNRESET:
        case EHOSTUNREACH:
        case ENETRESET:
        case ECONNABORTED:
            SocketError = CONNECTION_ERROR;
            break;

        case EMFILE:
        case ESOCKTNOSUPPORT:
        case ENOMEM:
        case ENOBUFS:
            SocketError = INTERNAL_ERROR;
            break;

        default:
            SocketError = UNSPECIFIED_ERROR;
            break;
    }

    return SocketError;

}

void SetIPV6SocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type)
{   
    SetLinuxSocketInFDSet(sock_group_obj,socket_obj,fd_type);   
}

BOOLEAN IsIPV6SocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    return IsLinuxSocketReadable(sock_group_obj,socket_obj);
}

BOOLEAN IsIPV6SocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    return IsLinuxSocketWritable(sock_group_obj,socket_obj);   
}


/******************************************************************************
 *
 *  Function Name : InitV6Socket
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS InitV6Socket(SOCKET_OBJECT *socket_obj)
{
    socket_obj->CreateSocket                    =   CreateSocketIPV6;
    socket_obj->ConnectSocket                   =   ConnectSocketIPV6;
    socket_obj->RecvData                        =   RecvDataIPV6;
    socket_obj->SendData                        =   SendDataIPV6;
    socket_obj->DestroySocket                   =   DestroySocketIPV6;
    socket_obj->GetLastSocketError              =   GetLastSocketErrorIPV6;
    socket_obj->IsSocketConnectionInProgress    =   IsV6SocketConnectionInProgress;
    socket_obj->MakeSocketNonBlocking           =   MakeV6SocketNonBlocking;
    socket_obj->MakeSocketReusable              =   MakeV6SocketReusable;
    socket_obj->SetSocketSendBufferSize         =   SetV6SocketSendBufferSize;
    socket_obj->SetSocketRecvBufferSize         =   SetV6SocketRecvBufferSize;
    socket_obj->SetSocketTcpDelayedAckTime      =   SetV6SocketTcpDelayedAckTime;
    socket_obj->SetSocketTCPNoDelayOption       =   SetV6SocketTCPNoDelayOption;
    socket_obj->SetSocketLingerOption           =   SetV6SocketLingerOption;
    socket_obj->IsBothAddressesSame             =   IsBothV6AddressesSame;
    socket_obj->GetPeerAddress                  =   GetV6PeerAddress;
    socket_obj->IsSocketClosedByPeer            =   IsV6SocketClosedByPeer;
    socket_obj->GetSocketError                  =   GetV6SocketError;
    socket_obj->GetSocketConnectionStatus       =   GetV6SocketConnectionStatus;

    socket_obj->SetThisSocketInFDSet            =   SetIPV6SocketInFDSet;
    socket_obj->IsThisSocketReadable            =   IsIPV6SocketReadable;
    socket_obj->IsThisSocketWritable            =   IsIPV6SocketWritable;

    return  (socket_obj->CreateSocket(socket_obj));

}

#else

#include "type.h"

#endif

