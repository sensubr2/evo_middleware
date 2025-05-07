/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: tfFlushRecvQ API 
 * Filename: trflushr.c
 * Author: Odile
 * Date Created: 02/19/02
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:18  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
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
 * User call to flush the socket receive queue. 
 */
int tfFlushRecvQ(int socketDescriptor)
{
    ttSocketEntryPtr    socketEntryPtr;
    ttPacketPtr         packetPtr;

/* Parameter check */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);

    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/* Remove queue of packets from the receive queue */
        packetPtr = socketEntryPtr->socReceiveQueueNextPtr;
        socketEntryPtr->socReceiveQueueNextPtr = TM_PACKET_NULL_PTR;
        socketEntryPtr->socReceiveQueueLastPtr = TM_PACKET_NULL_PTR;
        socketEntryPtr->socRecvQueueBytes = 0;
/* Free all the packets in the receive queue */
        tfFreeChainPacket(packetPtr, TM_SOCKET_LOCKED);
    }
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          TM_ENOERROR, TM_ENOERROR);
}
