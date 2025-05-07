


#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <Winsock2.h>
//#include <ws2tcpip.h>
#include <stdio.h>
//#include <windows.h>

#include "SocketClass.h"


#define NOT_OK 1
#define OK 0



/******************************************************************************
 *
 *  Function Name  : CreateSocketWin
 *  Description    : 
 *  Parameters     : 
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketWin(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;
    socket_object->socket_number = INVALID_SOCKET;



    {

        socket_object->socket_number = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if(INVALID_SOCKET == socket_object->socket_number)
        {
            status = NOT_OK;
        }
    }


    return status;
}

SOCKET_STATUS SetWinSocketRecvBufferSize(SOCKET_OBJECT *socket_obj);
/******************************************************************************
 *
 *  Function Name  : ConnectSocketWin
 *  Description    : 
 *  Parameters     : 
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
int connect_win_hack(char *addr_to_connect, int socket, unsigned short port);

SOCKET_STATUS ConnectSocketWin(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;
    //  struct sockaddr_in clientService;
    connect_win_hack(socket_object->address.ip_addr,socket_object->socket_number,socket_object->address.port);

#if 0
    if(INVALID_SOCKET != socket_object->socket_number)
    {
        clientService.sin_family = AF_INET;
        clientService.sin_addr.s_addr = inet_addr(socket_object->address[0].ip_addr);
        clientService.sin_port = htons(socket_object->address[0].port);
        if (0 == connect( socket_object->socket_number, (struct sockaddr *) &clientService, 
                    sizeof(clientService)))
        {
            status = OK;
        }
    }
#endif

    return status;
}

/******************************************************************************
 *
 *  Function Name  : RecvDataIPV4
 *  Description    : 
 *  Parameters     : 
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataWin(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *rx_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;      /*TBD*/

    if(NULL != mem_object->ptr &&  0 < mem_object->size
            && INVALID_SOCKET != socket_object->socket_number)
    {
        *rx_bytes = recv(socket_object->socket_number,
                (char *)mem_object->ptr,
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
 *  Function Name  : SendDataIPV4
 *  Description    : 
 *  Parameters     : 
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataWin(SOCKET_OBJECT* socket_object, 
        MEMORY_OBJECT* mem_object, ULONG *send_bytes)
{
    SOCKET_STATUS status = OK;
    int flags = 0;

    if(NULL != mem_object->ptr &&  0 < mem_object->size 
            && INVALID_SOCKET != socket_object->socket_number)
    {
        *send_bytes = send(socket_object->socket_number,
                (char *)mem_object->ptr,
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
 *  Function Name  : GetLastSocketErrorIPV6
 *  Description    : 
 *  Parameters     : 
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketWin(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = NOT_OK;
    if (INVALID_SOCKET != socket_object->socket_number)
    {
        closesocket(socket_object->socket_number);
        socket_object->socket_number = INVALID_SOCKET;
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorWin
 *  Description    : 
 *  Parameters     : 
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorWin(SOCKET_OBJECT* socket_object)
{
    SOCKET_STATUS status = OK;
    socket_object->last_error = WSAGetLastError();

    return status;
}
/******************************************************************************
 *
 *  Function Name : IsWinSocketConnectionInProgress
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsWinSocketConnectionInProgress(SOCKET_OBJECT *socket_obj)
{
    BOOLEAN ret_value = FALSE;

    if ((socket_obj->last_error == WSAEINPROGRESS) ||
            (socket_obj->last_error == WSAEISCONN) ||
            (socket_obj->last_error == WSAEINTR))
    {
        ret_value = TRUE;
    }

    return ret_value;
}


/******************************************************************************
 *
 *  Function Name : MakeWinSocketNonBlocking
 *
 *  Description   : Checking whether Socket is closed by the server or not
 *                :
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeWinSocketNonBlocking(SOCKET_OBJECT *socket_obj)
{

    SOCKET_STATUS   status;
    ULONG           nonBlocking = 1; 

    ioctlsocket(socket_obj->socket_number, FIONBIO, &nonBlocking);
    status = OK;

    return status;
}

/******************************************************************************
 *
 *  Function Name : MakeWinSocketReusable
 *
 *  Description    : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS MakeWinSocketReusable(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = 1;
    const int option = 1;

    if (INVALID_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, SOL_SOCKET, SO_REUSEADDR, (const char *)&option, sizeof(option));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetWinSocketSendBufferSize
 *
 *  Description    : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetWinSocketSendBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS status = 1;
    int   sock_send_buf_size = SOCKET_SK_BUFF_SIZE;

    if (INVALID_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET, SO_SNDBUF, 
                (const char *) &sock_send_buf_size, SIZE_OF_INT);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetWinSocketRecvBufferSize
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetWinSocketRecvBufferSize(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = 1;
    const int       sock_recv_buf_size = SOCKET_SK_BUFF_SIZE;

    if (INVALID_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET, SO_RCVBUF, 
                (const char *) &sock_recv_buf_size, sizeof(sock_recv_buf_size));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetWinSocketTcpDelayedAckTime
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetWinSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj)
{
    BYTE tcp_dly_ack_time = 0;
    SOCKET_STATUS status = NOT_OK;

#if 0
    if (INVALID_SOCKET != socket_obj->socket_number)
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
 *  Function Name : SetWinSocketTCPNoDelayOption
 *
 *  Description    : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetWinSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj)
{
    SOCKET_STATUS   status = 1;
    int tcp_no_delay_option_value = 1;

    if (INVALID_SOCKET != socket_obj->socket_number)
    {

        status = setsockopt(socket_obj->socket_number, 
                IPPROTO_TCP, TCP_NODELAY, 
                (const char *) &tcp_no_delay_option_value, sizeof(int));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SetWinSocketLingerOption
 *
 *  Description    : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetWinSocketLingerOption(SOCKET_OBJECT *socket_obj)
{

    struct linger linger = { 0 };
    SOCKET_STATUS status = NOT_OK;
    linger.l_onoff = 1;
    linger.l_linger = 0;

    if (INVALID_SOCKET != socket_obj->socket_number)
    {
        status = setsockopt(socket_obj->socket_number, 
                SOL_SOCKET, SO_LINGER, 
                (const char *) &linger, sizeof(linger));
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name : GetWinPeerAddress
 *
 *  Description   : 
 *
 *  Input Params  : sock_num
 *
 *  Output Params : none
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetWinPeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr)
{
    int status = NOT_OK;
#if 0
    struct sockaddr_in linux_peer_addr;  
    int addr_size = sizeof(struct sockaddr_in);

    status = getpeername(socket_obj->socket_number,(sockaddr *)&linux_peer_addr, &addr_size);

    peer_addr->address_type = linux_peer_addr.sin_family;    
    peer_addr->port         = ntohs(linux_peer_addr.sin_port);    
    InetNtop (AF_INET, &linux_peer_addr.sin_addr, peer_addr->ip_addr, sizeof (peer_addr->ip_addr));
#endif
    return status;

}


/******************************************************************************
 *
 *  Function Name : IsBothWinAddressesSame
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
BOOLEAN IsBothWinAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address)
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
 *  Function Name : IsWinSocketClosedByPeer
 *
 *  Description   : Checking whether Socket is closed by the peer server or not
 *                :
 *  Input Params  : SOCKET_OBJECT
 *
 *  Output Params : none
 *  Returns       : BOOLEAN (TRUE/FALSE)
 ******************************************************************************/
BOOLEAN IsWinSocketClosedByPeer(SOCKET_OBJECT* socket_obj)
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

        status = TRUE;
    }
    else if(FD_ISSET(socket_obj->socket_number, &fd_read))
    {


        status = TRUE;
    }

    return status;
}


/******************************************************************************
 *
 *  Function Name : GetWinSocketConnectionStatus
 *
 *  Description   : 
 *
 *  Input Params  : SOCKET_OBJECT *socket_obj
 *
 *  Output Params : none
 *  Returns       : SOCKET_CONNECTION_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetWinSocketConnectionStatus(SOCKET_OBJECT *socket_obj)
{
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
            case WSAEISCONN:
                {
                    ConnectionStatus = CONNECTED;
                    break;
                }
            case WSAEINPROGRESS:
            case WSAEALREADY:
                {
                    ConnectionStatus = CONNECTION_IN_PROGRESS;
                    break;
                }

            case WSAEINTR:
            case WSAENETUNREACH:   
            case WSAECONNREFUSED:  
            case WSAENETDOWN:      
            case WSAENOTCONN:      
            case WSAESHUTDOWN:    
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
SOCKET_ERROR_VALUE GetWinSocketError(SOCKET_OBJECT *socket_obj)
{
    SOCKET_ERROR_VALUE  SocketError = INTERNAL_ERROR;   

    socket_obj->GetLastSocketError(socket_obj);

    switch (socket_obj->last_error)
    {
        case WSAEBADF:
        case WSAEFAULT:
        case WSAENOTSOCK:
        case WSAEISCONN:
        case WSAECONNREFUSED:
        case WSAEADDRINUSE:
        case WSAEAFNOSUPPORT:
        case WSAEADDRNOTAVAIL:
        case WSAENETDOWN:
        case WSAENOTCONN:    
        case WSAETIMEDOUT:   
        case WSAENETUNREACH:        
            SocketError = CONNECTION_ERROR;
            break;

        case WSAEMFILE:               

        case WSAESOCKTNOSUPPORT:         
            SocketError = INTERNAL_ERROR;
            break;

        default:
            break;
    }

    return SocketError;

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
SOCKET_STATUS InitWinSocket(SOCKET_OBJECT *socket_obj)
{   
    socket_obj->CreateSocket            =   CreateSocketWin;
    socket_obj->ConnectSocket           =   ConnectSocketWin;
    socket_obj->RecvData                =   RecvDataWin;
    socket_obj->SendData                =   SendDataWin;
    socket_obj->DestroySocket           =   DestroySocketWin;
    socket_obj->GetLastSocketError      =   GetLastSocketErrorWin;
    socket_obj->IsSocketConnectionInProgress    =   IsWinSocketConnectionInProgress;
    socket_obj->MakeSocketNonBlocking           =   MakeWinSocketNonBlocking;
    socket_obj->MakeSocketReusable              =   MakeWinSocketReusable;
    socket_obj->SetSocketSendBufferSize         =   SetWinSocketSendBufferSize;
    socket_obj->SetSocketRecvBufferSize         =   SetWinSocketRecvBufferSize;
    socket_obj->SetSocketTcpDelayedAckTime      =   SetWinSocketTcpDelayedAckTime;
    socket_obj->SetSocketTCPNoDelayOption       =   SetWinSocketTCPNoDelayOption;
    socket_obj->SetSocketLingerOption           =   SetWinSocketLingerOption;
    socket_obj->IsBothAddressesSame             =   IsBothWinAddressesSame;
    socket_obj->GetPeerAddress                  =   GetWinPeerAddress;
    socket_obj->IsSocketClosedByPeer            =   IsWinSocketClosedByPeer;
    socket_obj->GetSocketError                  =   GetWinSocketError;
    socket_obj->GetSocketConnectionStatus       =   GetWinSocketConnectionStatus;

    return  (socket_obj->CreateSocket(socket_obj));      

}

