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
 * Description: Obsolete (deprecated) routines
 *
 * Filename: trdevobs.c
 * Author: Odile
 * Date Created: 02/02/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:08  $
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
#include "trglobal.h"

/*
 * tfNotifySentInterfaceIsr() function description.
 * This function is deprecated. Users should use tfNotifyInterfaceIsr()
 * instead.
 * Called by driver ISR routine.
 * Notify the user that there have been packets transmitted.
 * Will cause:
 *  tfCheckSentInterface to return 0 (polling check method),
 * or
 *  tfWaitSentInterface (task pending check method) to return.
 * But only if number of bytes that have been transmitted reaches a
 * configurable threshold tvNotifySendCompLowWater.
 */
void tfNotifySentInterfaceIsr(ttUserInterface interfaceHandle, int bytesSent)
{
    ttEventEntryPtr  eventEntryPtr;
    ttDeviceEntryPtr devEntryPtr;
    tt32Bit          devBytesNotified;
    tt32Bit          devPacketsNotified;
    tt16Bit          savSentEventCount;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    devBytesNotified = devEntryPtr->devBytesNotified + (tt32Bit)bytesSent;
    devPacketsNotified = devEntryPtr->devPacketsNotified + 1;
    if (devBytesNotified > tvNotifySendCompLowWater)
/* If we reached the threshold */
    {
        eventEntryPtr = &(devEntryPtr->devSentEvent);
/* Save sent event count before update */
        savSentEventCount = eventEntryPtr->eventCount;
        eventEntryPtr->eventCount = (tt16Bit)(   eventEntryPtr->eventCount
                                              + (tt16Bit)devPacketsNotified );
        devEntryPtr->devBytesNotified = 0;
        devEntryPtr->devPacketsNotified = 0;
/* Only post if send complete task could potentially be pending */
        if (savSentEventCount == (tt16Bit)0)
        {
/*
 * Only really posting if TM_TASK_SEND is defined, and either
 * TM_TRECK_PREEMPTIVE_KERNEL, or TM_TRECK_NONPREMPTIVE_KERNEL is defined
 */
            tm_kernel_isr_post_sent_event(&(eventEntryPtr->eventUnion));
        }    
    }
    else
    {
        devEntryPtr->devPacketsNotified = devPacketsNotified;
        devEntryPtr->devBytesNotified = devBytesNotified;
    }    
}

/*
 * tfNotifyReceiveInterfaceIsr() function description.
 * This function is deprecated. Users should use tfNotifyInterfaceIsr()
 * instead.
 * Called by driver ISR routine.
 * Notify the user that there have been packets received.
 * Will cause:
 *  tfCheckReceiveInterface to return 0 (polling check method),
 * or
 *  tfWaitReceiveInterface (task pending check method) to return.
 */
void tfNotifyReceiveInterfaceIsr(ttUserInterface interfaceHandle)
{
    ttEventEntryPtr eventEntryPtr;
    tt16Bit         savRecvEventCount;

    eventEntryPtr = &(((ttDeviceEntryPtr)interfaceHandle)->devRecvEvent);
/* Save recv event count before update */
    savRecvEventCount = eventEntryPtr->eventCount;
    eventEntryPtr->eventCount++;
/* Only post if recv task could be pending */
    if (savRecvEventCount == (tt16Bit)0)
    {
/*
 * Only really posting if TM_TASK_RECV is defined, and either
 * TM_TRECK_PREEMPTIVE_KERNEL, or TM_TRECK_NONPREMPTIVE_KERNEL is defined
 */
        tm_kernel_isr_post_recv_event(&(eventEntryPtr->eventUnion));
    }
}
