

#ifndef _SECURE_SOCKET_H_
#define _SECURE_SOCKET_H_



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




/******************************************************************************
 *
 *  Function Name  : CreateSocketSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS CreateSocketSec(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : ConnectSocketSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS ConnectSocketSec(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : RecvDataSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS RecvDataSec(SOCKET_OBJECT* socket_object, MEMORY_OBJECT* mem_object, LONG *rx_bytes);

/******************************************************************************
 *
 *  Function Name  : SendDataSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SendDataSec(SOCKET_OBJECT* socket_object, MEMORY_OBJECT* mem_object, ULONG *send_bytes);

/******************************************************************************
 *
 *  Function Name  : DestroySocketSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS DestroySocketSec(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : PrintSocketDetailsSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS PrintSocketDetailsSec(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorSec
 *  Description    : Uses linux dns to resolve host names for AF_INET6
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorSec(SOCKET_OBJECT* socket_object);

/******************************************************************************
 *
 *  Function Name : ProcSocketIfaceErr
 *  Description   : retrieves what kind of socket error has occurred, and
 *                  relinguishes socket if appropriate
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : HttpSession     HTTP_SESSION pointer
 *
 *  Output Params : none
 *
 *  Changes       :
 *  Returns       : HTT_RESULT
 *
 ******************************************************************************/
USHORT ProcSocketIfaceErrSec(SOCKET_OBJECT *socket_obj);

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
BOOLEAN IsSecSocketConnectionInProgress(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS MakeSecSocketNonBlocking(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS MakeSecSocketReusable(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetSecSocketSendBufferSize(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetSecSocketRecvBufferSize(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetSecSocketTcpDelayedAckTime(SOCKET_OBJECT *socket_obj);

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
SOCKET_STATUS SetSecSocketTCPNoDelayOption(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name : SetSecSocketLingerOption
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS SetSecSocketLingerOption(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetSecPeerAddress
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetSecPeerAddress(SOCKET_OBJECT *socket_obj, ADDR_OBJECT *peer_addr);

/******************************************************************************
 *
 *  Function Name  : IsBothSecAddressesSame
 *  Description   : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns       : SOCKET_STATUS
 ******************************************************************************/
BOOLEAN IsBothSecAddressesSame(ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);

/******************************************************************************
 *
 *  Function Name  : IsSecSocketClosedByPeer
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
 BOOLEAN IsSecSocketClosedByPeer(SOCKET_OBJECT* socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetSecSocketConnectionStatus
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_CONNECTION_STATUS GetSecSocketConnectionStatus(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetSecSocketError
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_ERROR_VALUE GetSecSocketError(SOCKET_OBJECT *socket_obj);

/******************************************************************************
 *
 *  Function Name  : GetLastSocketErrorSec
 *  Description    : 
 *  Parameters     : SOCKET_OBJECT* socket_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
SOCKET_STATUS GetLastSocketErrorSec(SOCKET_OBJECT* socket_object);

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
SOCKET_STATUS InitSecureSocket(SOCKET_OBJECT *socket_obj);

void SetSecureSocketInFDSet(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj, FD_TYPE fd_type);
BOOLEAN IsSecureSocketReadable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);
BOOLEAN IsSecureSocketWritable(SOCKET_GROUP_OBJECT* sock_group_obj,SOCKET_OBJECT* socket_obj);


#endif


