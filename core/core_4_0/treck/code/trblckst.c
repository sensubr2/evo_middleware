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
 * Description: BSD Sockets Interface (tfBlockingState)
 *
 * Filename: trblckst.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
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
 * Set the socket as blocking or nonblocking 
 */
int tfBlockingState(int socketDescriptor, int blockingState)
{
    int              errorCode;
    ttSocketEntryPtr socketEntryPtr;

    errorCode = TM_ENOERROR;

/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        if (blockingState == TM_BLOCKING_OFF)
        {
            socketEntryPtr->socFlags |= TM_SOCF_NONBLOCKING;
        }
        else
        {
            if (blockingState == TM_BLOCKING_ON)
            {
                socketEntryPtr->socFlags &= ~TM_SOCF_NONBLOCKING;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}
