#ifndef __IPV4_SOCKET_H
#define __IPV4_SOCKET_H

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apixdbg.h"



#include "SocketClass.h"
#include "coredbg.h"

void IpClearLastError(void);


BOOLEAN IsV4SocketConnectionInProgress(SOCKET_OBJECT *socket_obj);
BOOLEAN IsBothV4AddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);
BOOLEAN IsV4SocketClosedByPeer(SOCKET_OBJECT* socket_obj);


SOCKET_CONNECTION_STATUS GetV4SocketConnectionStatus(SOCKET_OBJECT *socket_obj);


SOCKET_ERROR_VALUE GetV4SocketError(SOCKET_OBJECT *socket_obj);

SOCKET_STATUS InitV4Socket(SOCKET_OBJECT *socket_obj);

SOCKET_STATUS MakeV4SocketNonBlocking(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS GetV4PeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
SOCKET_STATUS BindV4SocketToInterface(SOCKET_OBJECT *socket_obj, NW_DEV_TYPE nw_type);
#endif

SOCKET_STATUS CreateSocketIPV4(SOCKET_OBJECT* socket_object);
SOCKET_STATUS ConnectSocketIPV4(SOCKET_OBJECT* socket_object);
SOCKET_STATUS RecvDataIPV4(SOCKET_OBJECT* socket_object, MEMORY_OBJECT* mem_object, LONG *rx_bytes);
SOCKET_STATUS SendDataIPV4(SOCKET_OBJECT* socket_object, MEMORY_OBJECT* mem_object, ULONG *send_bytes);
SOCKET_STATUS DestroySocketIPV4(SOCKET_OBJECT* socket_object);
SOCKET_STATUS PrintSocketDetailsIPV4(SOCKET_OBJECT* socket_object);
SOCKET_STATUS GetLastSocketErrorIPV4(SOCKET_OBJECT* socket_object);
USHORT ProcSocketIfaceErrIPV4 (SOCKET_OBJECT* socket_object);
SOCKET_STATUS MakeV4SocketReusable(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetV4SocketSendBufferSize(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetV4SocketRecvBufferSize(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetV4SocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetV4SocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj);
SOCKET_STATUS SetV4SocketLingerOption(SOCKET_OBJECT *socket_obj);

void SetIPV4SocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type);
BOOLEAN IsIPV4SocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN IsIPV4SocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);


#endif
