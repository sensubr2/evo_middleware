/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 *
 * Description: BSD Sockets Interface (tfGetZeroCopyBuffer)
 *
 * Filename: trgzbuf.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
 * Author:
 * Version:  $Revision:   1.3  $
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
 * Get a Zero Copy Buffer
 */
ttUserMessage tfGetZeroCopyBuffer( int size,
                                   char TM_FAR * TM_FAR * dataPtrPtr)
{
    ttPacketPtr packetPtr;

    packetPtr = TM_PACKET_NULL_PTR;
    if (dataPtrPtr == (char TM_FAR * TM_FAR *)0)
    {
        goto zeroCopyExit;
    }
    if (size == 0)
    {
        *dataPtrPtr=(char TM_FAR *)0;
        goto zeroCopyExit;
    }
    packetPtr=tfGetSharedBuffer(TM_MAX_SEND_TCP_HEADERS_SIZE, (ttPktLen)size,
                                TM_16BIT_ZERO);
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
/* User owns the packet and is allowed to free it */
        packetPtr->pktUserFlags = TM_PKTF_USER_OWNS;
        *dataPtrPtr=(char TM_FAR *)packetPtr->pktLinkDataPtr;
    }
    else
    {
        *dataPtrPtr=(char TM_FAR *)0;
    }
zeroCopyExit:
    return((ttUserMessage)packetPtr);
}
