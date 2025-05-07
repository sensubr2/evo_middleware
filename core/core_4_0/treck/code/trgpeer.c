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
 * Description: BSD Sockets Interface (getpeername)
 *
 * Filename: trgpeer.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:56  $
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
 * Get the remote IP and Port if assigned
 */
int getpeername(int socketDescriptor, struct sockaddr TM_FAR *fromAddressPtr, 
                int TM_FAR *addressLengthPtr)
{
    int                        errorCode;
    ttSocketEntryPtr           socketEntryPtr;
    ttSockAddrPtrUnion         internetAddressPtr;

/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_EBADF;
        goto getpeernameFinish;
    }
    if (    (fromAddressPtr == (const struct sockaddr TM_FAR *)0)
         || (addressLengthPtr == (int TM_FAR *)0)
         || (*addressLengthPtr < (int)(sizeof(struct sockaddr_in))) )
    {
        errorCode = TM_EINVAL;
        goto getpeernameFinish;
    }
/* Check to see that is connected */
    if (!(socketEntryPtr->socFlags & TM_SOCF_CONNECTED))
    {
        errorCode = TM_ENOTCONN;
        goto getpeernameFinish;
    }

    errorCode = TM_ENOERROR;

    internetAddressPtr.sockPtr = fromAddressPtr;
    internetAddressPtr.sockInPtr->sin_len = sizeof(struct sockaddr_in);
    internetAddressPtr.sockInPtr->sin_family = AF_INET;

/* Load up the saddr */
    tm_ip_copy(socketEntryPtr->socPeerIpAddress,
               internetAddressPtr.sockInPtr->sin_addr);
    internetAddressPtr.sockInPtr->sin_port = (unsigned short)(socketEntryPtr->
                                                           socPeerLayer4Port);

getpeernameFinish:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}
