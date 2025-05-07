/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: BSD Sockets Interface (socket)
 *
 * Filename: trsock.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * Allocate a new Socket Index
 * It is not bound to a port number yet
 */
int socket (int family, int type, int protocol)
{
    int              errorCode;
    int              index;
    ttIpPort         assignedPort;
    tt16Bit          flag;
    ttSocketEntryPtr socketEntryPtr;
    
    errorCode=TM_ENOERROR;
    index = TM_SOCKET_ERROR;
    socketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
/* Check the parameters */
/* We only support Internet Protocols */
    if (    (family != PF_INET)
/* Support only for raw, datagram and stream sockets */
         || (    (type != SOCK_STREAM)
              && (type != SOCK_DGRAM)
              && (type != SOCK_RAW) )
/* If it is TCP is must be STREAM */
         || ( (protocol == IP_PROTOTCP) && (type != SOCK_STREAM) )
/* If it is UDP then it must be DATAGRAM */
         || ( (protocol == IP_PROTOUDP) && (type != SOCK_DGRAM) )
/* If it is IGMP is must be raw. */
#ifdef TM_IGMP
         || ( (protocol == IP_PROTOIGMP) && (type != SOCK_RAW) )
#endif /* TM_IGMP */
/* If it is ICMP is must be raw */
        || ( (protocol == IP_PROTOICMP) && (type != SOCK_RAW) ) )
    {
        errorCode = TM_EPROTONOSUPPORT;
        goto socketFinish;
    }
/* If the caller did not specify a protocol to use */
    if (protocol == TM_SOC_PROTO_DEFAULT)
    {
/* For stream it is TCP */
        if (type == SOCK_STREAM)
        {
            protocol = IP_PROTOTCP;
        }
        else
        {
/* For datagram it is UDP */
            if (type == SOCK_DGRAM)
            {
                protocol = IP_PROTOUDP;
            }
            else
            {
/* For RAW it is ICMP */
                if (type == SOCK_RAW)
                {
                    protocol = IP_PROTOICMP;
                }
                else
                {
                    errorCode = TM_EPROTONOSUPPORT;
                    goto socketFinish;
                }
            }
        }
    }
/* lets allocate a socket entry, and initialize protocol number 
 * owner count initialized to 1 in tfSocketAllocate() because we own
 * the socket
 */
    socketEntryPtr = tfSocketAllocate((tt8Bit)protocol, &errorCode);
 
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
/*
 * The allocate failed either because there is no more buffers, or
 * we are exceeding the maximum number of sockets.
 */
        goto socketFinish;
    }
    index = tfSocketArrayInsert(socketEntryPtr);
    if (index == TM_SOC_NO_INDEX)
    {
        errorCode = TM_EMFILE;
    }
    else
    {
/*
 * Get a random port number and insert it into the tree. 
 */
        if (protocol == IP_PROTOTCP)
        {
/* socket opened in connection less state */
            flag = TM_SOC_TREE_CL_FLAG;
        }
        else
        {
/* non TCP socket */
            flag = TM_16BIT_ZERO;
        }
        assignedPort = tfRandPortInsert(socketEntryPtr, flag);
        if (assignedPort == (ttIpPort)0)
/* No room in the tree */
        {
            tfSocketArrayDelete(socketEntryPtr);
            errorCode = TM_EMFILE;
            index = TM_SOC_NO_INDEX;
        }
    }
socketFinish:
/* If there is an error, record the socket error for TM_SOCKET_ERROR */
    return tfSocketReturn(socketEntryPtr, TM_SOCKET_ERROR, errorCode, index);
}
