
#ifndef IP6_SOCKET_H
#define IP6_SOCKET_H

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

#include "SocketClass.h"

SOCKET_STATUS CreateSocketIPV6(SOCKET_OBJECT* socket_object);
SOCKET_STATUS ConnectSocketIPV6(SOCKET_OBJECT* socket_object);
/******************************************************************************
 *
 *  Function Name  : RecvDataIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataIPV6(SOCKET_OBJECT* socket_object,
                               MEMORY_OBJECT* mem_object,
                               LONG *rx_bytes);

/******************************************************************************
 *
 *  Function Name  : SendDataIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataIPV6(SOCKET_OBJECT* socket_object,
                                MEMORY_OBJECT* mem_object,
                                ULONG *send_bytes);

/******************************************************************************
 *
 *  Function Name  : DestroySocketIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketIPV6(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : PrintSocketDetailsIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS PrintSocketDetailsIPV6(SOCKET_OBJECT* socket_object);


/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorIPV6
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorIPV6(SOCKET_OBJECT* socket_object);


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
BOOLEAN IsV6SocketConnectionInProgress(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS MakeV6SocketNonBlocking(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS MakeV6SocketReusable(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetV6SocketSendBufferSize(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetV6SocketRecvBufferSize(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetV6SocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetV6SocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name : SetV6SocketLingerOption
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetV6SocketLingerOption(SOCKET_OBJECT *socket_obj);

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
 *  Function Name  : IsBothV6AddressesSame
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsBothV6AddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);

/******************************************************************************
 *
 *  Function Name  : IsV6SocketClosedByPeer
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
 BOOLEAN IsV6SocketClosedByPeer(SOCKET_OBJECT* socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetV6SocketConnectionStatus
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetV6SocketConnectionStatus(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetV6SocketError
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_ERROR_VALUE GetV6SocketError(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorIPV6
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorIPV6(SOCKET_OBJECT* socket_object);

void SetIPV6SocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type);
BOOLEAN IsIPV6SocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN IsIPV6SocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);


#endif

