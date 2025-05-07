/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    VOD over IP
*  Task/Module Name    :    System
*  File Name           :    nds_sock.c
*  Author              :    J Harish Prabhu
*  Originated          :    22 Jul 2005
*
*  Description         :    Socket interface to VOD Client.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  
*
******************************************************************************/
#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apievent.h"
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "nds_sock.h"
#include "coredbg.h"

/* Intramodule includes */
#include "trsystem.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trglobal.h"
#include "trdebug.h"

extern int closesocket(int socket);

/* NDS Socket API Wrapper Implementation */

/******************************************************************************
 *  Function Name :  NDSSocketCreate
 *
 *  Description   :  This function creates a socket and returns a reference no.
 *                   for the socket for use in subsequent function calls          
 *
 *  Input Params  :  family - The protocol family to be used for this socket.
 *                   type - The type of socket.
 *                   protocol - Transport layer protocol to be used.
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ******************************************************************************/

LONG NDSSocketCreate (LONG family, LONG type, LONG protocol)
{
    
    LONG ret = NDS_ENOERROR;
    
    ret = socket((int)family, (int) type, (int) protocol);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketCreate", 
		       "Family - %d Type = %u Proto = %u Ret = %u", 
		       family, type, protocol, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketClose
 *
 *  Description   :  This function is used to close a socket.
 *
 *  Input Params  :  socket - socket descriptor
 *                           
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketClose (LONG socket)
{
    LONG ret = NDS_ENOERROR;
    
    ret = closesocket((int)socket);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketClose", 
		       "Socket - 0x%X Ret = %d", 
		        socket, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketBind
 *
 *  Description   :  Assigns an address to an unnamed socket
 *                 
 *  Input Params  :  socket - socket descriptor
 *                   localAddressPtr - Local address to bind to
 *                   localAddressLength - Address of local address data struc.
 *                 
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketBind (LONG socket, 
               const struct nds_sock_addr *localAddressPtr, 
               LONG localAddressLength)
{
    LONG ret = NDS_ENOERROR;

    ret = bind((int)socket, (PCSOCKADDR)localAddressPtr,(int) localAddressLength);
    
    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketBind", 
		       "Socket - 0x%X ret = %d", 
		        socket, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketConnect
 *
 *  Description   :  Connects to a remote socket. For datagram sockets
 *                   (of type NDS_SOCK_DGRAM),NDSSocketConnect specifies 
 *                   the peer with which the socket is to be associated.
 *                   For stream sockets (of type NDS_SOCK_STREAM),
 *                   NDSSocketConnect attempts to connect to another socket 
 *                   specified by a pointer to an address structure that 
 *                   contains the IP address and port number ofthe other socket. 
 *
 *  Input Params  :  socket - socket descriptor
 *                   remotelAddressPtr - Address of remote address to connect to 
 *                   remoteAddressLength - Length of remote address structure. 
 *                 
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketConnect (LONG socket, const struct nds_sock_addr * remoteAddressPtr, 
                                    LONG remoteAddressLength)
{
    LONG ret = NDS_ENOERROR;
    
    ret = connect((int)socket, (PCSOCKADDR)remoteAddressPtr, (int)remoteAddressLength);
    
    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketConnect", 
		       "Socket - 0x%X sa_len = %d sa_family = %d sa_data = %s len = %d ret = %d", 
		       socket, remoteAddressPtr->sa_len, remoteAddressPtr->sa_family, 
		       remoteAddressPtr->sa_data, remoteAddressLength, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketSend
 *
 *  Description   :  This function allows a user to send data over a connected 
 *                   socket. 
 *                   This socket must be connected.
 *                   NDSSocketSend can be used for either UDP or TCP data.
 *
 *  Input Params  :  socket - socket descriptor
 *                   buffer  - Buffer of data to be sent
 *                   buflen - Buffer length
 *                   flags   - Flags may be OR of any of the following: 
 *                   NDS_MSG_DONTWAIT - Don't wait for data to be sent. 
 *                                      Return immediately
 *                   NDS_MSG_OOB - Send Out of band data. 
 *                   NDS_MSG_DONTROUTE - Only diagnostic programs use this.
 *                 
 *  Output Params : none
 *
 *  Returns       : 0 on success
 *                  -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketSend(LONG socket, BYTE *buffer, LONG buflen, LONG  flags)
{
    LONG ret = NDS_ENOERROR;
    
    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketSend", 
		       "Socket - 0x%X buffer = 0x%X BufLen = %u flags = 0x%X ret = %d", 
		        socket, buffer, buflen, flags, ret));

    ret = send((int)socket, (PFCCHAR)buffer,(int)buflen,(int)flags);

    return ret;
}

/******************************************************************************
 *  Function Name : NDSSocketSendTo
 *
 *  Description   : This function allows a user to send data over a conectionless 
 *                  socket. 
 *                  This socket need not be connected.
 *                  NDSSocketSendTo can be used for UDP data.
 *
 *  Input Params  : socket - socket descriptor
 *                  buffer  - Buffer of data to be sent
 *                  buflen - Buffer length
 *                  flags   - Flags may be OR of any of the following: 
 *                            NDS_MSG_DONTWAIT - Don't wait for data to be sent. 
 *                                               Return immediately
 *                            NDS_MSG_OOB - Send Out of band data. 
 *                            NDS_MSG_DONTROUTE - Only diagnostic programs use this.
 *                  to  - Socket address to send data to.
 *                  to_len - Length of the socket data structure.                
 *                 
 *  Output Params : none
 *
 *  Returns       : 0 on success
 *                  -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketSendTo(LONG socket, BYTE *buffer, LONG buflen, LONG  flags, const struct nds_sock_addr *to, LONG to_len)
{
    LONG ret = NDS_ENOERROR;

    ret = sendto((int)socket, (PFCHAR)buffer, (int)buflen, (int)flags, (PCSOCKADDR)to, (int)to_len);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketSendTo", 
		       "Socket - 0x%X BufLen = %u flags = 0x%X ret = %d", 
		        socket, buflen, flags, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketRecv
 *
 *  Description   :  This function allows the user to receive data only on a 
 *                   connected socket. 
 *                   NDSSocketRecv can be used for either TCP or UDP. 
 *                
 *  Input Params  :  socket - socket descriptor
 *                   buflen - Buffer length
 *                   flags   - Flags may be OR of any of the following: 
 *
 *                   NDS_MSG_DONTWAIT - Don't wait for data to be sent.
 *                                      Return immediately
 *                   NDS_MSG_OOB - Send Out of band data. 
 *                   NDS_MSG_PEEK  - Peek at the data present in the socket. 
 *                                   The message is not consumed. So a subsequent
 *                                   NDSSocketRecv operation will yield the data.
 *                 
 *  Output Params : buffer  - Buffer where data is received 
 *
 *  Returns       : 0 on success
 *                  -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketRecv(LONG socket, BYTE *buffer, LONG buflen, LONG  flags)
{
    LONG ret = NDS_ENOERROR;
    
    ret = recv((int)socket,(PFCHAR)buffer,(int)buflen,(int)flags);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketRecv", 
		       "Socket - 0x%X buffer = 0x%X BufLen = %u flags = 0x%X ret = %d", 
		       socket, buffer, buflen, flags, ret));

    return ret;
}

/**********************************************************************************
 *  Function Name : NDSSocketRecvFrom
 *
 *  Description   : This function can be used for receiving data on an 
 *                  unconnected socket.So, this API can be used only on an UDP socket. 
 *                
 *  Input Params  : socket - socket descriptor
 *                           buflen - Buffer length
 *                  flags   - Flags may be OR of any of the following: 
 *                            NDS_MSG_DONTWAIT - Don't wait for data to be sent. Return 
                                                 immediately
 *                            NDS_MSG_PEEK  - Peek at the data present in the socket. 
 *                                            The message is not consumed. So a subsequent NDSSocketRecvFrom 
 *                                            operation will yield the data.
 *                  from - The socket address from which data is received.
 *                                 
 *  Output Params : buffer  - Buffer where data is received 
 *
 *  Input/Output Params : 
 *                    fromlen - Initially, length of socket address buffer.
 *                    On return, stores the actual length of socket address data 
 *                    written to socket address structure. 
 *
 *  Returns       : 0 on success
 *                  -1 on failure
 *
 **********************************************************************************/
LONG NDSSocketRecvFrom(LONG socket,  BYTE *buffer, LONG buflen, LONG flags, 
                       struct nds_sock_addr *from, LONG *fromlen)

{
    LONG ret = NDS_ENOERROR;
    int flen = 0;
    flen = (int)*fromlen;

    ret = recvfrom((int)socket,(PFCHAR)buffer,(int)buflen,(int)flags,(PSOCKADDR)from,&flen);
    *fromlen = flen;

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketRecvFrom", 
		       "Socket - 0x%X BufLen = %u flags = 0x%X FLen = %u ret = %d",
		       socket, buflen, flags, flen, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketGetError
 *
 *  Description   :  This function is used to get the error value 
 *                   when a socket fails (NDS_SOCKET_ERROR).
 *                                
 *  Input Params  :  socket - socket descriptor
 *                                                          
 *  Output Params :  none
 *
 *  Returns       :  Last error value associated with the socket  
 *
 ******************************************************************************/
LONG NDSSocketGetError (LONG socket)
{
    LONG ret = NDS_ENOERROR;
    
    ret = GetSocketError((int)socket);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketGetError", 
		       "Socket - 0x%X ret = %d", 
		       socket, ret));

    return ret;
}

/************************************************************************************
 *  Function Name :  NDSSocketSelect
 *
 *  Description   :  The NDSSocketSelect function examines three sets of socket 
 *                   descriptors if any of the descriptors are ready for reading,
 *                   ready for writing or have an exceptional condition pending, resp.
 *                   Out of band data is the only exceptional condition.
 *                   On return, the NDSSocketSelect function replaces the sets of 
 *                   socket descriptors with subsets of socket descriptors that are ready
 *                   for the requested operation. The socket descriptor sets are stored 
 *                   as bit fields in arrays of integers (LONGs).
 *                   A timeout parameter is also specified to indicate how long to wait 
 *                   for an event before exiting. The resolution of the timer is equal 
 *                   to the system tick length.
 *                
 *  Input Params  :  num_socket - Maximum socket descriptor to be tested, plus one.
 *                                Socket descriptors from 0 to num_sockets - 1 are examined.

 *                   timeOutPtr - The pointer to a structure containing a length of time to 
 *                                wait for an event before exiting.
 *                                 
 *  Output Params : none
 *
 *  Input/Output Params : 
 *                  readSocketsPtr - Pointer to a mask of sockets to check for read condition.
 *                                   On return, the socket mask is updated to reflect the sockets 
 *                                   for which the read condition is true.
 *                  writeSocketsPtr - Pointers to a mask of sockets to check for write condition.
 *                                    On return, it is updated to reflect the sockets for which 
 *                                    the write condition is true.
 *                  exceptionsSocketsPtr - Pointer to a mask of sockets to check for exception 
 *                                    condition.(Out of Band data).On return, it is updated 
 *                                    to reflect the sockets for which the exception condition
 *                                    is true.
 *
 *  Returns       :   0 on success
 *                    -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketSelect (LONG num_sockets, nds_fd_set *readSocketsPtr, nds_fd_set *writeSocketsPtr,  
                      nds_fd_set *exceptionsSocketsPtr, struct nds_timeval *timeOutPtr)
{
    LONG ret = NDS_ENOERROR;
    
    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketSelect", 
		       "num_socket - 0x%X readSocketsPtr = 0x%X tPtr = 0x%X tvsec = %d tvusec = %d ret = %d", 
		       num_sockets, readSocketsPtr, timeOutPtr, timeOutPtr->tv_sec, timeOutPtr->tv_usec, ret));

    ret =  select(  (int) num_sockets, 
           (fd_set TM_FAR *)         readSocketsPtr,
           (fd_set TM_FAR *)         writeSocketsPtr,
           (fd_set TM_FAR *)         exceptionsSocketsPtr,
           (struct timeval TM_FAR *) timeOutPtr);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketSelect", 
		       "Out of select num_socket - %d readSocketsPtr = 0x%X  ret = %d", 
		       socket, readSocketsPtr, ret));
           
    return ret;
}

/*********************************************************************************
 *  Function Name :  NDSSocketRegisterCB
 *
 *  Description   :  This function registers a call back function for the socket 
 *                   specified by the socket descriptor in the parameter list
 *                   so that the call back function may be called whenever one or 
 *                   more of the events specified in the eventFlags parameter occur.
 *                                
 *  Input Params  :  socket - socket descriptor
 *                   socketCBFuncPtr - Callback function to be called
 *                   eventFlags - Events on which the Callback function 
 *                                will be called.
 *                   Refer GTT-236 for complete list.
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ********************************************************************************/
LONG NDSSocketRegisterCB (LONG socket, NDSUserSocketCBFuncPtr socketCBFuncPtr, 
                          LONG eventFlags)
{
    LONG ret = NDS_ENOERROR;
    
    ret =  tfRegisterSocketCB((int)socket,(ttUserSocketCBFuncPtr)socketCBFuncPtr, (int)eventFlags);
    
    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketRegisterCB", 
		       "Socket - 0x%X eventFlags = 0x%X ret = %d", 
		       socket, eventFlags, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketRegisterCBParam
 *
 *  Description   :  This function registers a call back function for the socket 
 *                   specified by the socket descriptor in the parameter list so 
 *                   that the call back function may be called whenever one or more 
 *                   of the events specified in the eventFlags parameter occur.
 *                   This function also takes input parameters to the callback function 
 *                   as parameters.
 *
 *  Input Params  :  socket - socket descriptor
 *                   socketCBParamFuncPtr - Callback function to be called
 *                   socketUserPtr - Parameter to invoke callback function with.
 *                   eventFlags - Events on which the Callback function will be called.
 *                                Refer GTT-236 for complete list.
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketRegisterCBParam (LONG socket, NDSUserSocketCBParamFuncPtr socketCBParamFuncPtr, 
                               void *socketUserPtr, LONG eventFlags)
{
    LONG ret = NDS_ENOERROR;
    
    ret = tfRegisterSocketCBParam((int)socket, (ttUserSocketCBParamFuncPtr)socketCBParamFuncPtr, 
                                   (void TM_FAR*) socketUserPtr, (int)eventFlags);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketRegisterCBParam", 
		       "Socket - 0x%X eventFlags = 0x%X ret = %d", 
		       socket, eventFlags, ret));

    return ret;
}

/******************************************************************************
 *  Function Name :  NDSSocketSetOpt
 *
 *  Description   : This function is used to set options associated with a socket.  
 *                  The level at which the option resides, the name of the option 
 *                  and the option values should be specified as input. To manipulate  
 *                  options at socket level, the proto_level should be SOL_SOCKET.  
 *                  To manuipulate options at any other level, proto_level is the 
 *                  protocol number of the protocol that controls the option. 
 *                  The parameters option_val and option_len identify a buffer which 
 *                  contains option values. A variety of proto_level and option_names
 *                  are supported according to BSD interface. 
 *
 *  Input Params  :  socket - socket descriptor
 *                   proto_level - Could be anything among SOL_SOCKET, IPPROTO_IP, IPPROTO_TCP etc.
 *                   option_name - Eg. For SOL_SOCKET, this could be SO_RCVBUF
 *                   option_val - pointer to buffer which contains information to set.
 *                   option_len - Length of option_val.
 *
 *  Output Params : none
 *
 *  Returns       :   0 on success
 *                    -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketSetOpt(LONG socket, LONG proto_level, LONG option_name, const BYTE *option_val, 
                                                                       LONG option_len)
{
    LONG ret_val;
    
    /* Problem with SO_REUSEADDR - FIXME */
    if((option_name != SO_RCVBUF) && (option_name != SO_LINGER))
        return 0;


    if(option_name == SO_RCVBUF)
    {
        if(*((ULONG*)(option_val)) > (512 * 1024))
        {
            return -1;
        }
    }

    ret_val = setsockopt((int)socket, (int)proto_level, (int)option_name, (PFCCHAR)option_val, (int)option_len);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketSetOpt", 
		       "Socket - 0x%X PLev = %d option_name = %d option_len = %d ret = %d", 
		       socket, proto_level, option_name, option_len, ret_val));    

    return(ret_val);
}

/******************************************************************************
 *  Function Name :  NDSSocketGetOpt
 *
 *  Description   : This function is useed to retrieve options associated with a socket.  
 *                  The level at which the option resides and the name of the option 
 *                  should be specified as input.To manipulate options at socket level 
 *                  the proto_level should be SOL_SOCKET. To manuipulate options at any 
 *                  other level, proto_level is the protocol number of the protocol that 
 *                  controls the option. The parameters option_val and option_len identify 
 *                  a buffer in which the requested information will be stored. A variety of 
 *                  proto_level and option_names are supported according to BSD interface.                  
 *
 *  Input Params  :  socket - socket descriptor
 *                   proto_level - Could be anything among SOL_SOCKET, IPPROTO_IP, IPPROTO_TCP etc.
 *                   option_name - Eg. For SOL_SOCKET, this could be SO_RCVBUF
 *                   option_val - pointer to buffer which contains requested information.
 *                   option_len - Length of option_val.
 *
 *  Output Params : none
 *
 *  Returns       :   0 on success
 *                    -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketGetOpt(LONG socket, LONG proto_level, LONG option_name, BYTE *option_val, 
                                                                      LONG *option_len)
{
    LONG ret_val;
    
    ret_val = getsockopt((int)socket, (int)proto_level, (int)option_name, (PFCHAR)option_val, (int *)option_len);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketGetOpt", 
		       "Socket - 0x%X PLev = %d option_name = %d option_len = %d ret = %d", 
		       socket, proto_level, option_name, *option_len, ret_val));    
    
    return (ret_val);
}

/****************************************************************************
 *
 *  Function Name : ioctlsocket
 *  Description   : Set blocking options/
 *                  Get number of bytes available for read
 *                  Determine space available in buffer for non blocking write
 *
 *  Input Params  : socket  -   The socket number returned by socket()
 *                  command -   Command to be performed
 *                  argp    -   Turns blocking on and off for FIONBIO
 *                              Returns number of bytes for FIONREAD/FIONWRITE
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : 0 - success, -1 error
 *
 ******************************************************************************/
LONG NDSSocketIoctl(LONG socket, LONG command, ULONG *argp)
{
    LONG ret_val;

    ret_val = ioctlsocket(socket, command, argp);

    return (ret_val);
}

/******************************************************************************
 *  Function Name :  NDSSocketGetName
 *
 *  Description   :  This function is used to get the name of the socket specified  
 *                   by the socket descriptor. This fills up the socket address structure  
 *                   and returns back.
 *
 *  Input Params  :  socket - socket descriptor
 *                   myaddress - Pointer to the sock_addr structure where address
 *                               information will be stored.
 *                   address_len - Length of the myaddress structure.
 *
 *  Output Params :  none
 *
 *  Returns       :  0 on success
 *                   -1 on failure
 *
 ******************************************************************************/
LONG NDSSocketGetName(LONG socket, struct nds_sock_addr *myaddress, LONG *address_len)  
{
    LONG ret_val;

    ret_val = getsockname((int)socket, (PSOCKADDR)myaddress, (int *)address_len);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketGetName", 
		       "Socket - 0x%X ret = %d", 
		       socket, ret_val));    
    
    return (ret_val);
}

/******************************************************************************
 *  Function Name : IpGetPeerName
 *
 *  Description   : Gets the peer Ip address and port
 *
 *  Input Params  : socket - The socket number returned by socket()
 *                  peer_addr - Pointer to store address info in
 *  Output Params : none
 *  Returns       : 0 - success, -1 error
 ******************************************************************************/
LONG NDSSocketGetPeerName(LONG socket, struct nds_sockaddr_in *nds_peer_addr)
{
	LONG ret_val;
	struct sockaddr_in peer_addr;
	
	peer_addr.sin_len = nds_peer_addr->sin_len;
	peer_addr.sin_family = nds_peer_addr->sin_family;
	peer_addr.sin_port = nds_peer_addr->sin_port;
	peer_addr.sin_addr = (dword) nds_peer_addr->sin_addr.s_addr;
	memcpy(peer_addr.sin_zero, nds_peer_addr->sin_zero, NDS_SIN_ZERO_SIZE);
	
	ret_val = IpGetPeerName(socket, &peer_addr);

	TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "NDSSocketGetPeerName", 
		       "Socket - 0x%X ret = %d", 
		       socket, ret_val));    

	return(ret_val);
}

/* Miscellaneous functions */
ULONG nds_htonl(ULONG inval)
{
    ULONG outval;
    
    outval = ntohl(inval);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "nds_htonl", 
		       "nds_htonl ip = 0x%X op = 0x%X", 
		       inval, outval));

    return(outval);
}

USHORT nds_htons(USHORT inval)
{
    USHORT outval;

    outval = ntohs(inval);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "nds_htons", 
		       "nds_htons ip = 0x%X op = 0x%X", 
		       inval, outval));

    return(outval);
}

ULONG nds_ntohl(ULONG inval)
{
    ULONG outval;
    
    outval = ntohl(inval);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "nds_ntohl", 
		       "nds_ntohl ip = 0x%X op = 0x%X", 
		       inval, outval));

    return(outval);
}

USHORT nds_ntohs(USHORT inval)
{
    USHORT outval;

    outval = ntohs(inval);

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "nds_ntohs", 
		       "nds_ntohs ip = 0x%X op = 0x%X", 
		       inval, outval));

    return(outval);
}

ULONG nds_inet_addr(BYTE *str)
{
    ULONG outval;

    outval = inet_addr((PFCHAR)str);
    
    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "nds_inet_addr", 
		       "nds_inet_addr ip = %s op = 0x%X", 
		       str, outval));

    return(outval);
}

BYTE *nds_inet_ntoa(struct nds_in_addr address)
{
    BYTE *ipaddr;
    struct in_addr addr;

    addr.s_addr = address.s_addr;
    
    ipaddr = (BYTE *)inet_ntoa(addr); 

    TRECK_MSG((CORE_SEVERITY_NONE, 
		       INS_FILE_LINE,
		       "nds_inet_ntoa", 
		       "nds_inet_ntoa op = %s", 
		       ipaddr));    

    return(ipaddr);
}

void nds_fdSet(LONG socket, PNDSFDSET fd)
{
   fdSet((int)socket, (PFDSET)fd);
}

void nds_fdClr(LONG socket, PNDSFDSET fd)
{
    fdClr((int)socket, (PFDSET)fd);
}

int nds_fdIsset(LONG socket, PNDSFDSET fd)
{
    return(fdIsset((int)socket, (PFDSET)fd));
}

void nds_fdZero(PNDSFDSET fd)
{
    fdZero((PFDSET)fd);
}

/******************************************************************************
 *  Function Name :  NDSJoinMcastGroup
 *
 *  Description   :  This function is used to add a UDP socket to a multicast 
 *                     group by specifying the multicast address of the group to join.
 *
 *                     NOTE : This function sets the socket as a non-blocking
 *                     before adding it to the multicast group
 *        
 *  Input Params  :  socket - socket descriptor
 *                     mcast_addr - Multicast address                
 *
 *  Output Params : none
 *
 *  Returns       :   0 on success
 *                     -1 on failure
 *
 ******************************************************************************/
LONG NDSJoinMcastGroup (LONG socket, struct nds_in_addr mcast_addr)
{
    LONG status = -1;
    struct ip_mreq multicast_options;
    int non_blocking = 1;
    
    if (socket != -1)
    {
        /* Set socket as non-blocking */
        if ( (status = ioctlsocket(socket, FIONBIO, (unsigned long *)&non_blocking)) != -1)
        {
            multicast_options.imr_multiaddr.s_addr = mcast_addr.s_addr;
            multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);
            
            /*Join the multicast group */
            status = setsockopt(socket, IP_PROTOIP, IPO_ADD_MEMBERSHIP, \
                (PFCCHAR)&multicast_options, sizeof(multicast_options));
            
        }
    }
    return status;
}
/******************************************************************************
 *  Function Name :  NDSLeaveMcastGroup
 *
 *  Description   :   This function is used to remove a multicast address 
 *                      from the Ethernet interface.
 *
 *  Input Params  :  socket - socket descriptor
 *                     mcast_addr - Multicast address                
 *
 *  Output Params : none
 *
 *  Returns       :   0 on success
 *                     -1 on failure
 *                    
 *
 ******************************************************************************/
LONG NDSLeaveMcastGroup (LONG socket, struct nds_in_addr mcast_addr)
{
    LONG status = -1;
    struct ip_mreq multicast_options;

    if(socket != -1)
    {
        multicast_options.imr_multiaddr.s_addr =  mcast_addr.s_addr;
        multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);

        /* Leave the multicast group */
        status = setsockopt(socket, IP_PROTOIP, IPO_DROP_MEMBERSHIP, \
            (PFCCHAR)&multicast_options, sizeof(struct ip_mreq));
    }
    return status;    
}

#else /* IP_VOD_PLAYER_USED */

static char dummy=0;

#endif /* !IP_VOD_PLAYER_USED */
