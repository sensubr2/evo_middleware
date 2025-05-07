/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999, 2000
 * Copyright Treck Incorporated 1997, 1998, 1999, 2000
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: socket sendto specifying the output interface
 * Filename: trsndtif.c
 * Author: Odile
 * Date Created: 02/09/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * tfSendToInterface function description
 * Same as sendto, but takes 2 extra parameters to let the user specify
 * the interface to send the data through.
 * Parameters
 * Parameter        Description
 * socketDescriptor The socket descriptor to use to send data
 * bufferPtr        The buffer to send
 * bufferLength     The length of the buffer to send
 * toAddressPtr     The address to send the data to
 * toAddressLength  The length of the area pointed to by toPtr
 * flags            MSG_DONTWAIT: Don't wait for data send to complete
 *                  0: wait for data send to complete
 * interfaceHandle  Interface to send the data through as returned by
 *                  tfAddInterface
 * mhomeIndex       multihome index on the configured interface
 * Returns
 * Value            Meaning
 * >=0              Number of bytes actually sent on the socket
 * -1               An error occured, error can be retrieved with
 *                  tfGetSocketError()
 * tfGetSocketError will return:
 * TM_EBADF         The socket descriptor is invalid
 * TM_ENOBUFS       There was insufficient user memory available to complete
 *                  the operation
 * TM_EMSGSIZE      The message was too long
 * TM_EPROTOTYPE    TCP protocol requires usage of send, not sendto
 * TM_EWOULDBLOCK   The socket is marked as non-blocking and
 *                  the send operation would block
 */
int tfSendToInterface ( int                           socketDescriptor,
                        char                  TM_FAR *bufferPtr,
                        int                           bufferLength,
                        int                           flags,
                  const struct sockaddr       TM_FAR *toAddressPtr,
                        int                           toAddressLength,
                        ttUserInterface               interfaceHandle,
                        unsigned char                 mhomeIndex )
{
     ttPacketPtr         packetPtr;
     int                 errorCode;
     int                 retCode;

/*
 * We first allocate a zero copy RIP buffer of length corresponding to a
 * send request
 */
    errorCode = TM_EINVAL; /* assume failure */
    retCode = TM_SOCKET_ERROR;
    if (    (tfValidInterface( (ttDeviceEntryPtr) interfaceHandle) == 
                                                                    TM_ENOERROR)
         && (bufferPtr != (char TM_FAR *)0)
         && (bufferLength > 0)
         && ((int)mhomeIndex < TM_MAX_IPS_PER_IF) )
    {
        packetPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                      (ttPktLen)bufferLength,
                                      TM_16BIT_ZERO);
        if (packetPtr != TM_PACKET_NULL_PTR)
        {
            packetPtr->pktDeviceEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
            packetPtr->pktMhomeIndex = mhomeIndex;
            packetPtr->pktFlags = TM_OUTPUT_DEVICE_FLAG;
/*
 * BUG ID 202: When sending out packets, we should use what user selected by
 * parameter mhomeIndex as source IP address.
 */
            packetPtr->pktFlags2 = TM_PF2_MHOMEINDEX_SET;
            packetPtr->pktUserFlags = TM_PKTF_USER_OWNS;
            tm_bcopy(bufferPtr, packetPtr->pktLinkDataPtr, bufferLength);
            retCode = tfZeroCopySendTo( socketDescriptor,
                                        (ttUserMessage)packetPtr,
                                        bufferLength,
                                        flags,
                                        toAddressPtr,
                                        toAddressLength);
            if (retCode != TM_SOCKET_ERROR)
            {
                errorCode = TM_ENOERROR;
            }
            else
            {
                errorCode = tfGetSocketError(socketDescriptor);
                if (errorCode == TM_EWOULDBLOCK)
                {
/* If buffer has not been freed up */
                    (void)tfFreeZeroCopyBuffer((ttUserMessage)packetPtr);
                }
            }
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    } 
    if (errorCode != TM_ENOERROR)
    {
/* Record the socket error for socketDescriptor */
        tfSocketErrorRecord(socketDescriptor, errorCode);
    }
    return retCode;
}
