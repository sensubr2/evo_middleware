/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: tfNotifyInterfaceTask
 *
 * Filename: trntfyif.c
 * Author: Odile
 * Date Created: 02/25/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:48  $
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
 * tfNotifyInterfaceTask() function description
 * Function Called by a driver routine (but not the ISR routine) to notify
 * the stack of incoming packets, when bug in the chip causes it to fail
 * to interrupt for a packet. The NE2000 (DP8390 chip) driver uses this
 * function for incoming packets.
 * VERY IMPORTANT: SHOULD NOT BE CALLLED FROM AN ISR. From an ISR, the
 *                 notification function is tfNotifyInterfaceIsr()
 * Notify the user with the number of packets received,
 * and the number of packets that have been transmitted by the chip, if
 * the chip failed to interrupt for these events.
 * . If number of packets received is non zero:
 *   Will cause:
 *    tfCheckReceiveInterface to return 0 (polling check method),
 *   or
 *    tfWaitReceiveInterface (task pending check method) to return.
 * . If number of packets transmitted by the chip is non zero:
 *    Will cause:
 *     tfCheckSentInterface to return 0 (polling check method),
 *    or
 *     tfWaitSentInterface (task pending check method) to return.
 *    But only if number of bytes that have been transmitted reaches a
 *    configurable threshold tvNotifySendCompLowWater.
 * Parmaeters:
 * interfaceHandle           Interface handle as returned by tfAddInterface()
 * numberRecvPackets         Count of Number of packets received in the ISR.
 *                           A zero value indicates that the ISR did not
 *                           get any recv packet notification
 * numberSendCompletePackets Total number of send complete packets. A zero
 *                           value indicates that the ISR did not get any
 *                           send complete notification.
 * totalNumberBytesSent      Total number of bytes sent in the send complete
 *                           packets.
 * Return
 * No return
 */
void tfNotifyInterfaceTask ( ttUserInterface interfaceHandle,
                             int             numberRecvPackets,
                             int             numberSendCompletePackets,
                             ttUser32Bit     numberBytesSent,
                             ttUser32Bit     flag )
{
    ttDeviceEntryPtr devEntryPtr;
    ttEventEntryPtr  recvEventEntryPtr;
    ttEventEntryPtr  sentEventEntryPtr;
    tt32Bit          devBytesNotified;
    tt32Bit          devPacketsNotified;
    tt16Bit          savRecvEventCount;
    tt16Bit          savSentEventCount;

    flag = flag; /* Unused parameter */
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    recvEventEntryPtr = &(devEntryPtr->devRecvEvent);
    sentEventEntryPtr = &(devEntryPtr->devSentEvent);
/*
 * Save counts of recv events. This tells us whether the recv task
 * has backed up work.
 */
    savRecvEventCount = recvEventEntryPtr->eventCount;
/*
 * Save count of sent events. This tells us wheter the send complete
 * task has backed up work.
 */
    savSentEventCount = sentEventEntryPtr->eventCount;
    if (numberRecvPackets != 0)
    {
        tm_kernel_set_critical;
        recvEventEntryPtr->eventCount = (tt16Bit)(
                                             recvEventEntryPtr->eventCount
                                           + (tt16Bit)numberRecvPackets );
        tm_kernel_release_critical;
    }
    devPacketsNotified = 0;
    if (numberSendCompletePackets != 0)
    {
        tm_kernel_set_critical;
        devBytesNotified = devEntryPtr->devBytesNotified + numberBytesSent;
        devPacketsNotified =   devEntryPtr->devPacketsNotified
                             + (tt32Bit)numberSendCompletePackets;
        if (devBytesNotified > tvNotifySendCompLowWater)
        {
            sentEventEntryPtr->eventCount = (tt16Bit)(
                                             sentEventEntryPtr->eventCount
                                           + (tt16Bit)devPacketsNotified );
            devEntryPtr->devBytesNotified = 0;
            devEntryPtr->devPacketsNotified = 0;
        }
        else
        {
            devEntryPtr->devPacketsNotified = devPacketsNotified;
            devEntryPtr->devBytesNotified = devBytesNotified;
/* Postpone notification until we reach the threshold */
            devPacketsNotified = 0;
        }
        tm_kernel_release_critical;
    }
/*
 * Try and post only if we are notified of a received packet, and the recv
 * task could potentially be pending.
 */
    if (    (savRecvEventCount == (tt16Bit)0)
         && (numberRecvPackets != 0) )
    {
/*
 * Only really posting if TM_TASK_RECV is defined, and either
 * TM_TRECK_PREEMPTIVE_KERNEL, or TM_TRECK_NONPREMPTIVE_KERNEL is defined
 */
        tm_kernel_post_recv_event(&(recvEventEntryPtr->eventUnion));
    }
/*
 * Try and post only if we are notified of a sent packet (and we reached
 * the threshold), and the send complete task could potentially be pending.
 */
    if (    (devPacketsNotified != 0)
         && (savSentEventCount == (tt16Bit)0) )
    {
/*
 * Only really posting if TM_TASK_SEND is defined, and either
 * TM_TRECK_PREEMPTIVE_KERNEL, or TM_TRECK_NONPREMPTIVE_KERNEL is defined
 */
        tm_kernel_post_sent_event(&(sentEventEntryPtr->eventUnion));
    }
}
