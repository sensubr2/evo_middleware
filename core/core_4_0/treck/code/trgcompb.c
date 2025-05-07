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
 * Description: BSD Sockets Interface (tfGetSendCompltBytes)
 *
 * Filename: trgcompb.c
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
 * Get the number of bytes sent and acked on a socket.
 */ 
int tfGetSendCompltBytes(int socketDescriptor)
{
    ttSocketEntryPtr socketEntryPtr;
    int              retCode;
    int              errorCode;

    retCode = TM_ENOERROR;

/* Parameter check */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        if (socketEntryPtr->socProtocolNumber == (tt8Bit)IP_PROTOTCP)
        {
            retCode = (int)(((ttTcpVectPtr)socketEntryPtr)->
                                                         tcpsSendCompltBytes);
            ((ttTcpVectPtr)socketEntryPtr)->tcpsSendCompltBytes = 0;
            errorCode = TM_ENOERROR;
        }
        else
        {
            errorCode = TM_EOPNOTSUPP;
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, retCode);
}
