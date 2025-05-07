
#include <string.h>
#include "type.h"
#include "socket.h"
#include "nss.h"
#include "secsock.h"

#include "SocketClass.h"
#include "SecureSocket.h"


typedef struct sockaddr SOCKADDR;
#define minof(a,b) (((a) < (b)) ? (a) : (b))


/******************************************************************************
 *
 *  Function Name  : CreateSocketSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketSec(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;
    socket_object->sec_sock_ref = NULL;

    socket_object->sec_sock_ref = SecSocket(PF_INET, SOCK_STREAM,0);

    if(NULL == socket_object->sec_sock_ref)
    {
        status = NOT_OK;
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name  : ConnectSocketSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS ConnectSocketSec(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;
    struct sockaddr_in      ConnectTo = {0};

    if(NULL != socket_object->sec_sock_ref)
    {    
        ConnectTo.sin_family        = AF_INET;
        ConnectTo.sin_len           = sizeof(sockaddr_in);
        ConnectTo.sin_addr          = inet_addr(socket_object->address.ip_addr);
        ConnectTo.sin_port          = htons(socket_object->address.port);

        if (0 == SecConnect(socket_object->sec_sock_ref, 
                    (SOCKADDR*) &ConnectTo, sizeof(ConnectTo) ))
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : RecvDataSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataSec(SOCKET_OBJECT* socket_object, MEMORY_OBJECT* mem_object, LONG *rx_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;

    if(NULL != mem_object->ptr &&  0 < mem_object->size
            && NULL != socket_object->sec_sock_ref)
    {
        *rx_bytes = SecRecv(socket_object->sec_sock_ref,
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
 *  Function Name  : SendDataSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataSec(SOCKET_OBJECT* socket_object, MEMORY_OBJECT* mem_object, ULONG *send_bytes)
{
    SOCKET_STATUS status = OK;
    ULONG  windowSpace, total_data = mem_object->size;

    if(NULL != mem_object->ptr &&  0 < mem_object->size 
            && NULL != socket_object->sec_sock_ref)
    {
        if (SecIoctlSocket(socket_object->sec_sock_ref, FIONWRITE, &windowSpace) == 0)
        {
            *send_bytes = (int) (minof(total_data, windowSpace));
            total_data = SecSend(socket_object->sec_sock_ref, (PFCCHAR)mem_object->ptr, *send_bytes, 0);
        }
    }

    if(-1 == total_data)
    {
       // perror("PERROR: ");
        *send_bytes = -1;
        status = NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : DestroySocketSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketSec(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;
    if (NULL != socket_object->sec_sock_ref)
    {
        SecCloseSocket(socket_object->sec_sock_ref);
        socket_object->sec_sock_ref = NULL;
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : IsSecSocketConnectionInProgress
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsSecSocketConnectionInProgress(SOCKET_OBJECT *socket_obj)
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
 *  Function Name : MakeSecSocketNonBlocking
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
SOCKET_STATUS MakeSecSocketNonBlocking(SOCKET_OBJECT *socket_obj)
{

    SOCKET_STATUS   status = OK;
    ULONG           nonBlocking = 1; 

    if(NULL != socket_obj->sec_sock_ref)
        status = SecIoctlSocket(socket_obj->sec_sock_ref, FIONBIO, &nonBlocking);


            return status;
}

/******************************************************************************
 *
 *  Function Name : MakeSecSocketReusable
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeSecSocketReusable(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;
    int             option = 1;


    if (NULL != socket_obj->sec_sock_ref)
    {
        status = SecSetSockOpt(socket_obj->sec_sock_ref,
                SOL_SOCKET, 
                SO_REUSEADDR,
                (PFCCHAR)&option,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetSecSocketSendBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetSecSocketSendBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;

    if (NULL != socket_obj->sec_sock_ref)
    {
        status = SecSetSockOpt(socket_obj->sec_sock_ref,
                SOL_SOCKET,  
                SO_SNDBUF,
                (const void *)&socket_obj->sock_send_recv_buf_size,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetSecSocketRecvBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetSecSocketRecvBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;

    if (NULL != socket_obj->sec_sock_ref)
    {
        status = SecSetSockOpt(socket_obj->sec_sock_ref, 
                SOL_SOCKET,
                SO_RCVBUF, 
                (const void *)&socket_obj->sock_send_recv_buf_size,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetSecSocketTcpDelayedAckTime
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetSecSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj)
{
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SetSecSocketTCPNoDelayOption
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetSecSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = NOT_OK;
    int tcp_no_delay_option_value = 1;

    if (NULL != socket_obj->sec_sock_ref)
    {
        status = SecSetSockOpt(socket_obj->sec_sock_ref, 
                IPPROTO_TCP,
                TCP_NODELAY, 
                (const void *)&tcp_no_delay_option_value,
                SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetSecSocketLingerOption
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetSecSocketLingerOption(SOCKET_OBJECT *socket_obj)
{

    struct linger linger = { 0 };
    SOCKET_STATUS   status = NOT_OK;
    linger.l_onoff = 1;
    linger.l_linger = 0;

    if (NULL != socket_obj->sec_sock_ref)
    {
        status = SecSetSockOpt(socket_obj->sec_sock_ref, 
                SOL_SOCKET,
                SO_LINGER, 
                (const char *)&linger,
                sizeof(linger));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : GetSecPeerAddress
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetSecPeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr)
{
    int status = NOT_OK;
#if 0    
    status = getpeername(socket_obj->socket_number,(struct sockaddr*) &linux_peer_addr, &addr_size);

    peer_addr->address_type = linux_peer_addr.sin_family;    
    peer_addr->port         = ntohs(linux_peer_addr.sin_port);    
    inet_ntop(AF_INET6, &linux_peer_addr.sin_addr, peer_addr->ip_addr, sizeof (peer_addr->ip_addr));
#endif

    return status;

}


/******************************************************************************
 *
 *  Function Name  : IsBothSecAddressesSame
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsBothSecAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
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
 *  Function Name  : IsSecSocketClosedByPeer
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsSecSocketClosedByPeer(SOCKET_OBJECT* socket_obj)
{
    BOOLEAN status = FALSE;
    PFDSET fd_read;
    struct timeval f_select_timeout = {0, 0}; /* secs, usecs */
    int result=0;

#ifdef NSS_NEW_INTERFACE /* iOFS not used */
    socket_obj->socket_number = SecGetSockNum(socket_obj->sec_sock_ref);
#endif

    FD_ZERO(&fd_read);
    //FD_SET(socket_obj->socket_number, &fd_read);
    SecFD_SET(socket_obj->sec_sock_ref, fd_read);

    /* int* SecSelect(int fd, PFDSET fread, PFDSET fwrite, PFDSET fexception, PCTIMEVAL timeout)*/
    result = SecSelect(socket_obj->socket_number+1,fd_read,NULL,NULL,&f_select_timeout);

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
 *  Function Name  : GetSecSocketConnectionStatus
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetSecSocketConnectionStatus(SOCKET_OBJECT *socket_obj)
{
    int StateValue = -1;
    int option_len = 0;
    int ReturnValue = -1;

    SOCKET_CONNECTION_STATUS ConnectionStatus = ERROR_IN_CONNECTION;

    option_len = sizeof(StateValue);  

    ReturnValue = SecGetSockOpt(socket_obj->sec_sock_ref,
            SOL_SOCKET,
            SO_ERROR,
            (PFCCHAR)(&StateValue),
            &option_len);

    if (-1 != ReturnValue)
    {
        switch(StateValue)
        {
            case E_NOERROR:
            case E_ISCONN:
                {
                    ConnectionStatus = CONNECTED;
                    break;
                }
            case E_INPROGRESS:
//            case EALREADY:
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

    return ConnectionStatus;
}

/******************************************************************************
 *
 *  Function Name  : GetSecSocketError
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_ERROR_VALUE GetSecSocketError(SOCKET_OBJECT *socket_obj)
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
        case E_NOTCONN:             /* socket not connected */
        case E_TIMEDOUT:            /* timeout on retry   */
        case E_NETUNREACH:          /* network unreachable - keep alive failed */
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



/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorSec
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorSec(SOCKET_OBJECT* socket_object)
{
    socket_object->last_error = SecGetLastError();
    return socket_object->last_error;
}

void SetSecureSocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type)
{
    return;
}
BOOLEAN IsSecureSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    return TRUE;
}

BOOLEAN IsSecureSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj)
{
    return TRUE;
}


/******************************************************************************
 *
 *  Function Name : InitSecureSocket
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS InitSecureSocket(SOCKET_OBJECT *socket_obj)
{
    socket_obj->CreateSocket                    =   CreateSocketSec;
    socket_obj->ConnectSocket                   =   ConnectSocketSec;
    socket_obj->RecvData                        =   RecvDataSec;
    socket_obj->SendData                        =   SendDataSec;
    socket_obj->DestroySocket                   =   DestroySocketSec;
    socket_obj->GetLastSocketError              =   GetLastSocketErrorSec;
    socket_obj->IsSocketConnectionInProgress    =   IsSecSocketConnectionInProgress;
    socket_obj->MakeSocketNonBlocking           =   MakeSecSocketNonBlocking;
    socket_obj->MakeSocketReusable              =   MakeSecSocketReusable;
    socket_obj->SetSocketSendBufferSize         =   SetSecSocketSendBufferSize;
    socket_obj->SetSocketRecvBufferSize         =   SetSecSocketRecvBufferSize;
    socket_obj->SetSocketTcpDelayedAckTime      =   SetSecSocketTcpDelayedAckTime;
    socket_obj->SetSocketTCPNoDelayOption       =   SetSecSocketTCPNoDelayOption;
    socket_obj->SetSocketLingerOption           =   SetSecSocketLingerOption;
    socket_obj->IsBothAddressesSame             =   IsBothSecAddressesSame;
    socket_obj->GetPeerAddress                  =   GetSecPeerAddress;
    socket_obj->IsSocketClosedByPeer            =   IsSecSocketClosedByPeer;
    socket_obj->GetSocketError                  =   GetSecSocketError;
    socket_obj->GetSocketConnectionStatus       =   GetSecSocketConnectionStatus;

    socket_obj->SetThisSocketInFDSet            =   SetSecureSocketInFDSet;
    socket_obj->IsThisSocketReadable            =   IsSecureSocketReadable;
    socket_obj->IsThisSocketWritable            =   IsSecureSocketWritable;

    return  (socket_obj->CreateSocket(socket_obj));

}


