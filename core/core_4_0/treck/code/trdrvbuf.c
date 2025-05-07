/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Get a User Driver Buffer
 *
 * Filename: trdrvbuf.c
 * Author: Odile
 * Date Created: 10/22/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:04  $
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
 * tfGetDriverBuffer() Function Description
 * This function allocates a Treck buffer to be used by a user device driver.
 *
 * Parameter       Description
 * userBufferPtr   Pointer to the user buffer handle to be filled in by
 *                 this routine.
 * length          Length of the data that the user need to copy
 * alignment       Buffer pointer will be aligned on a multiple of this value
 * Returns
 * Value        Meaning
 * dataPtr      Pointer to the allocated buffer
 */
char TM_FAR * tfGetDriverBuffer ( ttUserBufferPtr userBufferPtr,
                                  int             length,
                                  int             alignment )
{
    ttPacketPtr     packetPtr;
    char TM_FAR   * dataPtr;

#ifdef TM_ERROR_CHECKING
/* Parameter check */
    if (alignment < 0)
    {
        alignment = 0;
    }
#endif /* TM_ERROR_CHECKING */
/*
 * Allocate enough room ahead of the packet to expand backwards, in case
 * we need to forward the packet through another interface.
 * Allocate datalength plus enough room to adjust for alignment ahead
 * of the buffer.
 */
    packetPtr = tfGetSharedBuffer(TM_LL_MAX_SIZE + alignment,
                                  (ttPktLen)length,
                                  TM_16BIT_ZERO);
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        packetPtr->pktUserFlags = TM_PKTF_USER_DEV_OWNS;
        if (alignment > 0)
        {
            if (((tt32Bit)packetPtr->pktLinkDataPtr) & (tt32Bit)(alignment - 1) )
            {
/* Align the data area (according to alignment) */
                packetPtr->pktLinkDataPtr = (tt8Bit TM_FAR *)
                                 (    (tt32Bit)packetPtr->pktLinkDataPtr
                                   & ~(tt32Bit)(alignment - 1) );
            }
        }
        dataPtr = (char TM_FAR *)packetPtr->pktLinkDataPtr;
        *userBufferPtr = (ttUserBuffer)packetPtr;
    }
    else
    {
        *userBufferPtr = (ttUserBuffer)0;
        dataPtr = (char TM_FAR *)0;
    }
    return dataPtr;
}
