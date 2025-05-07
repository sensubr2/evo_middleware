
#ifndef _TRECK_SOCKET_H_
#define _TRECK_SOCKET_H_



/******************************************************************************
 *
 *  Function Name  : DoDnsResolutionTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketTreck(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : ConnectSocketTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS ConnectSocketTreck(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : RecvDataTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataTreck(SOCKET_OBJECT* socket_object, 
                    MEMORY_OBJECT* mem_object, LONG *rx_bytes);


/******************************************************************************
 *
 *  Function Name  : SendDataTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataTreck(SOCKET_OBJECT* socket_object, 
           MEMORY_OBJECT* mem_object, ULONG *send_bytes);

/******************************************************************************
 *
 *  Function Name  : DestroySocketTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketTreck(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : PrintSocketDetailsTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS PrintSocketDetailsTreck(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorTreck
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorTreck(SOCKET_OBJECT* socket_object);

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
BOOLEAN IsTreckSocketConnectionInProgress(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS MakeTreckSocketNonBlocking(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS MakeTreckSocketReusable(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetTreckSocketSendBufferSize(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetTreckSocketRecvBufferSize(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetTreckSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetTreckSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetTreckSocketLingerOption(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetV6PeerAddress
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetV6PeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr);

/******************************************************************************
 *
 *  Function Name  : IsBothTreckAddressesSame
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsBothTreckAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);

/******************************************************************************
 *
 *  Function Name  : IsTreckSocketClosedByPeer
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
 BOOLEAN IsTreckSocketClosedByPeer(SOCKET_OBJECT* socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetTreckSocketConnectionStatus
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetTreckSocketConnectionStatus(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetV6SocketError
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_ERROR_VALUE GetTreckSocketError(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorTreck
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorTreck(SOCKET_OBJECT* socket_object);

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
SOCKET_STATUS InitTreckSocket(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS GetTreckPeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr);
void SetTreckSocketInFDSet(SOCKET_GROUP_OBJECT *sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type);
BOOLEAN IsTreckSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN IsTreckSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);


#endif


