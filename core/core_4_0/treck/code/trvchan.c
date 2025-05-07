/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Virtual channel API functions
 *
 * Filename: trvchan.c
 * Author: Odile
 * Date Created: 06/14/01
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:26  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 */ 
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#ifdef TM_LOCK_NEEDED
#include "trglobal.h"
#endif /* TM_LOCK_NEEDED */

/*
 * tfInterfaceSetVirtualChannel function description
 * Allows the user to set an ATM virtual channel for a given multi home
 * on an interface.
 *
 * Parameters
 * Parameter        Description
 * interfaceHandle  The interface handle as returned by tfAddInterface
 * virtualChannel   ATM virtual channel set by the user.
 * mhomeIndex       Multi home index on the interface.
 *
 * Returns
 * TM_ENOERROR      Success
 * TM_EINVAL        Invalid interface handle, or multi home index.
 */
int
tfInterfaceSetVirtualChannel( ttUserInterface interfaceHandle,
                              ttUser32Bit     virtualChannel,
                              int             mhomeIndex )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check on parameters */
    if (    ( tfValidInterface(devEntryPtr) == TM_ENOERROR )
         && ( mhomeIndex < TM_MAX_IPS_PER_IF) )
    {
        errorCode = TM_ENOERROR;
/* Lock device driver */
        tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
#ifdef TM_SINGLE_INTERFACE_HOME
        devEntryPtr->devVChan = virtualChannel;
#else /* !TM_SINGLE_INTERFACE_HOME */
        devEntryPtr->devVChanArray[mhomeIndex] = virtualChannel;
#endif /* TM_SINGLE_INTERFACE_HOME */
/* UnLock device driver */
        tm_call_unlock(&(devEntryPtr->devDriverLockEntry));
    }
    else
    {
        errorCode = TM_EINVAL; /* bad parameter */
    }
    return errorCode;
}

/*
 * tfInterfaceGetVirtualChannel Function Description
 * tfInterfaceGetVirtualChannel is called by the user, in the send path,
 * from the driver send routine, to get the ATM virtual channel associated
 * with the interface and multi home the data is sent from.
 * Note: this function should only be called from the device driver
 * send function, as we will check the packet currently being sent
 * in the device send queue to retrieve the associated multi-home.
 * Because of this, we also assume that the device driver is locked.
 * Parameters
 * Parameter         Description
 * interfaceHandle   The interface handle as returned by tfAddInterface,
 *                   and passed to the device driver send function.
 * virtualChannelPtr Pointer to a 32-bit variable where the virtual
 *                   channel will be stored, if the call is successful.
 * Returns
 * TM_ENOERROR       Success
 * TM_EINVAL         Invalid interface handle, or interface handle does not
 *                   match the interface handle of the packet currently
 *                   being sent.
 * TM_ENOENT         Empty send queue
 */

int
tfInterfaceGetVirtualChannel ( ttUserInterface      interfaceHandle,
                               ttUser32Bit TM_FAR * virtualChannelPtr )
{
#ifdef TM_SINGLE_INTERFACE_HOME
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    if (virtualChannelPtr != (tt32BitPtr)0)
    {
        errorCode = TM_ENOERROR;
        *virtualChannelPtr = devEntryPtr->devVChan;
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return errorCode;
#else /* !TM_SINGLE_INTERFACE_MHOME */
    ttDeviceEntryPtr devEntryPtr;
    ttPacketPtr      packetPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Packet currently being sent */
    packetPtr = devEntryPtr->devSendQueueCurPtr;
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        if (    (packetPtr->pktDeviceEntryPtr == devEntryPtr)
             && (virtualChannelPtr != (tt32BitPtr)0) )
        {
            *virtualChannelPtr =
                        devEntryPtr->devVChanArray[packetPtr->pktMhomeIndex];
            errorCode = TM_ENOERROR;
        }
        else
        {
            errorCode = TM_EINVAL;
        }
    }
    else
    {
        errorCode = TM_ENOENT;
    }
    return errorCode;
#endif /* TM_SINGLE_INTERFACE_MHOME */
}
