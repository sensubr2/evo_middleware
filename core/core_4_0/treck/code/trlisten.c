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
 * Description: BSD Sockets Interface (listen)
 *
 * Filename: trlisten.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:52  $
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
 * Setup the maximum amount of connections that we will allow
 */
int listen(int socketDescriptor, int backLog)
{
    ttSocketEntryPtr socketEntryPtr;
    int              errorCode;
    
/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_EBADF;
        goto listenFinish;
    }
    if (backLog < 0)
    {
        errorCode = TM_EINVAL;
        goto listenFinish;
    }
/* Make sure we are setting up listen on a TCP socket only */
    if (socketEntryPtr->socProtocolNumber != (tt8Bit)IP_PROTOTCP)
    {
        errorCode = TM_EOPNOTSUPP;
    }
    else
    {
/* Set the backlog of maximum connections waiting for accept */
        socketEntryPtr->socFlags |= TM_SOCF_LISTENING;
        errorCode = tfTcpOpen((ttTcpVectPtr)socketEntryPtr,
                              TM_TCPE_PASSIVE_OPEN);
        if (errorCode == TM_ENOERROR)
        {
            socketEntryPtr->socMaxBackLog = (tt16Bit)backLog;
        }
        else
        {
            socketEntryPtr->socFlags &= ~TM_SOCF_LISTENING;
        }
    }
listenFinish:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}

