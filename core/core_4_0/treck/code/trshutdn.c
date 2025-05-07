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
 * Description: BSD Sockets Interface (shutdown)
 *
 * Filename: trshutdn.c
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

int shutdown(int socketDescriptor, int howToShutdown)
{

    ttSocketEntryPtr socketEntryPtr;
    tt8Bit           protocol;
    int              errorCode;
    tt16Bit          flags;
    tt8Bit           selectFlag;

    errorCode = TM_ENOERROR;

    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
/* PARAMETER CHECK */
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        if ((howToShutdown < 0) || (howToShutdown > 2))
        {
            errorCode = TM_EINVAL;
            goto shutdownExit;
        }
/* socketEntryPtr non nil, socket is not closed yet */
        protocol = socketEntryPtr->socProtocolNumber;
        if (protocol == IP_PROTOTCP)
        {
/* If socket is not closing or already closed */
            if (    (tm_16bit_bits_not_set(socketEntryPtr->socFlags,
                                           TM_SOCF_CLOSING))
                 && (tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                          TM_SOCF_OPEN)) )
            {
                if (howToShutdown == 0) /* read-only */
                {
                     flags = TM_SOCF_NO_MORE_RECV_DATA;
                     selectFlag = TM_SELECT_READ;
                }
                else
                {
                    if (howToShutdown == 1) /* write only */
                    {
                        flags = TM_SOCF_NO_MORE_SEND_DATA;
                        selectFlag = TM_SELECT_WRITE;
                    }
                    else /* read-write */
                    {
                        flags = TM_SOCF_NO_MORE_RECV_DATA|
                                TM_SOCF_NO_MORE_SEND_DATA;
                        selectFlag = TM_SELECT_READ|TM_SELECT_WRITE;
                    }
                }
                socketEntryPtr->socFlags |= flags;
/* Let any pending recv and/or send about the shutdown */
                tfSocketNotify(socketEntryPtr,
                               (int)selectFlag,
                               0,
                               TM_ESHUTDOWN);
                if (flags & TM_SOCF_NO_MORE_RECV_DATA)
                {
/* 
 * If there is any unread data, flush receive and holding queues, and 
 * abort the connection.
 */
                    tfTcpShutRead((ttTcpVectPtr)socketEntryPtr);
                }
                if (flags & TM_SOCF_NO_MORE_SEND_DATA)
                {
/*
 * Let TCP deal with sending a FIN if needed.
 */
                    errorCode = tfTcpShutWrite((ttTcpVectPtr)socketEntryPtr);
                }
            }
            else
            {
                errorCode = TM_ESHUTDOWN;
            }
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
shutdownExit:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}

