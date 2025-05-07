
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
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#include <net/if.h>
#endif

#include "LinuxSocketGrpObject.h"
#include "IPV4Socket.h"

void IpClearLastError(void)
{
    //ip_task_errno[OSGetTaskID()] = TM_ENOERROR;
}

#if 0

int IpGetLastError(void)
{
    int errorCode;

    /* Map the Treck error code to those in socket.h */
    errorCode = getIPerror(ip_task_errno[OSGetTaskID()]);
    if ((errorCode != E_INPROGRESS) &&
            (errorCode != E_NOERROR))
    {
        DEBUG_ERROR("IpGetLastError : task, error = ", EBS_INT2, OSGetTaskID(), errorCode);
    }

    return (errorCode);
}

#endif


/******************************************************************************
 *
 *  Function Name  : CreateSocketIPV4
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketIPV4(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;

    socket_object->socket_number = socket(AF_INET, SOCK_STREAM, 0);

    if(BAD_SOCKET == socket_object->socket_number)
    {
        status = NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : ConnectSocketIPV4
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS ConnectSocketIPV4(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS           status    = NOT_OK;
    struct sockaddr_in      ConnectTo = {0};

    ConnectTo.sin_family        = AF_INET;
    ConnectTo.sin_addr.s_addr   = inet_addr(socket_object->address.ip_addr);
    ConnectTo.sin_port          = htons(socket_object->address.port);

    if ((status = connect(socket_object->socket_number,
                    (struct sockaddr *) &ConnectTo, 
                    sizeof(ConnectTo))) != 0)
    { 
        status = NOT_OK;
    }     

    return status;
}

/******************************************************************************
 *
 *  Function Name  : RecvDataIPV4
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataIPV4(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object,
        LONG *rx_bytes)
{
    SOCKET_STATUS   status = OK;
    int             flags = 0;      /*TBD*/

    if((*rx_bytes = recv(socket_object->socket_number,
                    mem_object->ptr,
                    mem_object->size,
                    flags)) < 0)                   
    {

        socket_object->last_error = errno;

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RecvDataIPV4",
                    "recv : rx_bytes = [%d] last_error : [%d] ",
                    *rx_bytes,
                    socket_object->last_error));

        status = NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : SendDataIPV4
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataIPV4(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object,
        ULONG *send_bytes)
{
    SOCKET_STATUS   status = OK;
    int             flags = 0;

    if ((*send_bytes = send(socket_object->socket_number,
                    mem_object->ptr,
                    mem_object->size,
                    flags)) < 0)
    {
        socket_object->last_error = errno;

        status = NOT_OK;

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendDataIPV4",
                    " send failed .. last_error : [%d] ",
                    socket_object->last_error));
    }


    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendDataIPV4",
                "send : send_bytes = [%d]",*send_bytes));

    return status;
}

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketIPV4(SOCKET_OBJECT* socket_object)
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
 *  Function Name : IsV4SocketConnectionInProgress
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsV4SocketConnectionInProgress(SOCKET_OBJECT *socket_obj)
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
 *  Function Name  : GetLastSocketErrorIPV4
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorIPV4(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK; 

    socket_object->last_error = errno;

    return status;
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
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeV4SocketNonBlocking(SOCKET_OBJECT *socket_obj)
{

    SOCKET_STATUS   status;
    ULONG           nonBlocking = 1; 

    ioctl(socket_obj->socket_number, FIONBIO, &nonBlocking);
    status = OK;

    return status;
}

/******************************************************************************
 *
 *  Function Name : MakeV4SocketReusable
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeV4SocketReusable(SOCKET_OBJECT *socket_obj)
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

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/******************************************************************************
 *
 *  Function Name : BindV4SocketToInterface
 *
 *  Description   : Binds the socket to the interfac ethat is passed as input
 *
 *  Input Params  : socket_obj , nw_type
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS BindV4SocketToInterface(SOCKET_OBJECT *socket_obj, NW_DEV_TYPE nw_type)
{
    SOCKET_STATUS   status = NOT_OK;
    struct ifreq ifr;
    UBYTE interface_name[MAX_IFACE_NAME_LENGTH] = {0};

    memset(&ifr, 0, sizeof(ifr));

    if (GetIfaceNameByDevType(interface_name, nw_type) == OK)
    {
        snprintf(ifr.ifr_name, strlen(interface_name) +1, interface_name); 

        if (BAD_SOCKET != socket_obj->socket_number)
        {
            status = setsockopt(socket_obj->socket_number, 
                    SOL_SOCKET,
                    SO_BINDTODEVICE, 
                    (void *)&ifr, 
                    sizeof(ifr));
            
        }
    }
    return status;
}
#endif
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
SOCKET_STATUS SetV4SocketSendBufferSize(SOCKET_OBJECT *socket_obj)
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
SOCKET_STATUS SetV4SocketRecvBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;

    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, SOL_SOCKET, SO_RCVBUF, 
                (const void *) &socket_obj->sock_send_recv_buf_size, SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetV4SocketTcpDelayedAckTime
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV4SocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj)
{

    SOCKET_STATUS   status = OK;

#if 0
    if (BAD_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                IPPROTO_TCP, TCP_NODELAY, 
                (const void *) &tcp_dly_ack_time, SIZE_OF_INT);
    }
#endif

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetV4SocketTCPNoDelayOption
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV4SocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj)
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
 *  Function Name : SetV4SocketLingerOption
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV4SocketLingerOption(SOCKET_OBJECT *socket_obj)
{

    struct linger   linger = { 0 };
    SOCKET_STATUS   status = NOT_OK;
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

SOCKET_STATUS GetV4PeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr)
{
    int status = NOT_OK;
    struct sockaddr_in linux_peer_addr;  
    socklen_t addr_size = sizeof(struct sockaddr_in);

    status = getpeername(socket_obj->socket_number,&linux_peer_addr, &addr_size);

    peer_addr->address_type = linux_peer_addr.sin_family;    
    peer_addr->port         = ntohs(linux_peer_addr.sin_port);    

    inet_ntop(AF_INET, &linux_peer_addr.sin_addr, peer_addr->ip_addr, sizeof (peer_addr->ip_addr));

    return status;

}


/******************************************************************************
 *
 *  Function Name : ValidateAddressPort
 *  Description   : Check if the address and the port which is passed is same
 *                        as that of the address and port of the session which is
 *                        in idle state
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : peer_addr           pointer to socket address info
 *                  address             pointer to socket address info
 *
 *  Output Params : HttpSession      address to store HTTP_SESSION pointer
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
BOOLEAN IsBothV4AddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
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
 *  Function Name : IsV4SocketClosedByPeer
 *
 *  Description   : Checking whether Socket is closed by the peer server or not
 *                :
 *  Input Params  : SOCKET_OBJECT
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsV4SocketClosedByPeer(SOCKET_OBJECT* socket_obj)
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
                    "IsV4SocketClosedByPeer",
                    "select failed.. so close this conn SOCKET ERROR!! select() result = %d",
                    result));
        status = TRUE;
    }
    else if(FD_ISSET(socket_obj->socket_number, &fd_read))
    {

        HTTPC_EXT_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "IsV4SocketClosedByPeer",
                    "Readfd is set.. so close this conn @ socket %d",
                    socket_obj->socket_number));
        status = TRUE;
    }
    else
    {
        HTTPC_EXT_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "IsV4SocketClosedByPeer",
                    "Readfd is not set.. so use this conn @ socket %d",
                    socket_obj->socket_number));
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name : GetV4SocketConnectionStatus
 *
 *  Description   : 
 *
 *  Input Params  : SOCKET_OBJECT *socket_obj
 *
 *  Output Params : none
 *  Returns       : SOCKET_CONNECTION_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetV4SocketConnectionStatus(SOCKET_OBJECT *socket_obj)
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
 *  Function Name : GetHTTPResultBySocketError
 *  Description   :  maps the socket error to HTT Result 
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : last_err - last error
 *
 *  Output Params : NONE
 *
 *  Changes       :
 *  Returns       : HTT_RESULT
 *
 ******************************************************************************/
SOCKET_ERROR_VALUE GetV4SocketError(SOCKET_OBJECT *socket_obj)
{
    SOCKET_ERROR_VALUE  SocketError = UNSPECIFIED_ERROR;

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetV4SocketError",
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
        /* CQ:1913444, cq that created the issue CQ:1755469 */
#ifndef STBS
        case EPFNOSUPPORT:
#endif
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
        /* CQ:1913444, cq that created the issue CQ:1755469 */
#ifndef STBS
        case ESOCKTNOSUPPORT:
#endif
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


void SetIPV4SocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type)
{   
    SetLinuxSocketInFDSet(sock_group_obj,socket_obj,fd_type);   
}

BOOLEAN IsIPV4SocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    return IsLinuxSocketReadable(sock_group_obj,socket_obj);
}


BOOLEAN IsIPV4SocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    return IsLinuxSocketWritable(sock_group_obj,socket_obj);   
}


/******************************************************************************
 *
 *  Function Name : InitV4Socket
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS InitV4Socket(SOCKET_OBJECT *socket_obj)
{
    socket_obj->CreateSocket                    =   CreateSocketIPV4;
    socket_obj->ConnectSocket                   =   ConnectSocketIPV4;
    socket_obj->RecvData                        =   RecvDataIPV4;
    socket_obj->SendData                        =   SendDataIPV4;
    socket_obj->DestroySocket                   =   DestroySocketIPV4;
    socket_obj->GetLastSocketError              =   GetLastSocketErrorIPV4;
    socket_obj->IsSocketConnectionInProgress    =   IsV4SocketConnectionInProgress;
    socket_obj->MakeSocketNonBlocking           =   MakeV4SocketNonBlocking;
    socket_obj->MakeSocketReusable              =   MakeV4SocketReusable;
    socket_obj->SetSocketSendBufferSize         =   SetV4SocketSendBufferSize;
    socket_obj->SetSocketRecvBufferSize         =   SetV4SocketRecvBufferSize;
    socket_obj->SetSocketTcpDelayedAckTime      =   SetV4SocketTcpDelayedAckTime;
    socket_obj->SetSocketTCPNoDelayOption       =   SetV4SocketTCPNoDelayOption;
    socket_obj->SetSocketLingerOption           =   SetV4SocketLingerOption;
    socket_obj->IsBothAddressesSame             =   IsBothV4AddressesSame;
    socket_obj->GetPeerAddress                  =   GetV4PeerAddress;
    socket_obj->IsSocketClosedByPeer            =   IsV4SocketClosedByPeer;
    socket_obj->GetSocketError                  =   GetV4SocketError;
    socket_obj->GetSocketConnectionStatus       =   GetV4SocketConnectionStatus;

    socket_obj->SetThisSocketInFDSet            =   SetIPV4SocketInFDSet;
    socket_obj->IsThisSocketReadable            =   IsIPV4SocketReadable;
    socket_obj->IsThisSocketWritable            =   IsIPV4SocketWritable;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    socket_obj->BindSocketToInterface         =   BindV4SocketToInterface;
#endif

    return  (socket_obj->CreateSocket(socket_obj));

}


#else

#include "type.h"

#endif
