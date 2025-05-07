/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:
 * Implements Link Quality Monitoring for PPP. Refer to RFC-1989.
 *
 * Filename: trlqm.c
 * Author: Ed Remmell
 * Date Created:
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:20  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 */ 

/*
 * Include
 */
#include "trsocket.h" /* For TM_PPP_LQM */
#include "trmacro.h" /* For LINT_UNUSED_HEADER */

#ifdef TM_PPP_LQM

#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/* constant declarations and enumerations */
#define TM_PPP_VECT_NULL_PTR    (ttPppVectPtr)0
#define TM_LQM_VECT_NULL_PTR    (ttLqmVectPtr)0

/* PPP header size */
#define TM_PPP_HEADER_SIZE      4
/* PPP Control Protocol header size  */
#define TM_PPP_CP_SIZE          4

/* Link-Quality-Report packet size */
#define TM_LQM_LQR_SIZE         48

/* LCP & IPCP Codes */
#define TM_PPP_ECHO_REQUEST     9

/* type definitions */
typedef ttPppVectPtr TM_FAR * ttPppVectPtrPtr;

/*
 * Control Protocol Packet Type
 */
typedef struct tsPppCpPacketType
{
    tt8Bit  cpCode;
    tt8Bit  cpIdentifier;
    tt16Bit cpLength;
} ttPppCpPacketType;

typedef ttPppCpPacketType TM_FAR *ttPppCpPacketTypePtr;

/* local function prototypes */
static int tfLqmInit(
    ttPppVectPtr        pppVectPtr,
    tt32Bit             lqrReTxPeriodMsec);

static ttLqmVectPtr tfLqmVectAlloc(
    ttPppVectPtr        pppVectPtr);

static int tfLqmSendLqr(
    ttPppVectPtr        pppVectPtr,
    tt8Bit              reTxStatus);

static void tfLqmLqrTimer(
    ttVoidPtr   timerArg);

static void tfLqmLqrReTxTimer(
    ttVoidPtr   timerArg);  

static void tfLqmTimerStart(
    ttPppVectPtr        pppVectPtr,
    ttTimerPtrPtr       timerPtrPtr,
    ttTmCBFuncPtr       timeoutFuncPtr,
    tt32Bit             timerPeriodMsec);

static void tfLqmTimerStop(
    ttPppVectPtr        pppVectPtr,
    ttTimerPtrPtr       timerPtrPtr);

static int tfLqmUserInterfaceToPppVect(
    ttUserInterface     interfaceHandle,
    ttPppVectPtrPtr     pppVectPtrPtr);

static void tfLqmMonitorLinkQuality(
    ttPppVectPtr        pppVectPtr,
    int                 reasonCode);

/* local variable definitions */

/* static const tables */

/* macro definitions */
#define devEntryPtr (pppVectPtr->pppsDeviceEntryPtr)

/* macros to start/restart and stop the LQR timer */
#define tm_lqm_start_lqr_timer(pppVectPtr) \
    tfLqmTimerStart( \
        (pppVectPtr), \
        &((pppVectPtr)->pppsLqmVectPtr->lqrTimerPtr), \
        tfLqmLqrTimer, \
        (pppVectPtr)->pppsLqmVectPtr->lqrTimerPeriodMsec);
#define tm_lqm_stop_lqr_timer(pppVectPtr) \
    tfLqmTimerStop( \
        (pppVectPtr), &(pppVectPtr->pppsLqmVectPtr->lqrTimerPtr));

/* macros to start/restart and stop the retransmission timer */
#define tm_lqm_start_retx_timer(pppVectPtr) \
    tfLqmTimerStart( \
        (pppVectPtr), \
        &((pppVectPtr)->pppsLqmVectPtr->lqrReTxTimerPtr), \
        tfLqmLqrReTxTimer, \
        (pppVectPtr)->pppsLqmVectPtr->lqrReTxPeriodMsec);
#define tm_lqm_stop_retx_timer(pppVectPtr) \
    tfLqmTimerStop( \
        (pppVectPtr), &((pppVectPtr)->pppsLqmVectPtr->lqrReTxTimerPtr)); \
    (pppVectPtr)->pppsLqmVectPtr->lqrReTxCount = 0;

/* **** WARNING ****
   tfLqmIncomingPacket locks the PPP device first, and then the LQM
   monitorFunc lock next. So, to avoid deadlock, locking must always be 
   done in this order. */

/****************************************************************************
* FUNCTION: tfLqmInit
*
* PURPOSE: 
*   tfLqmInit allocates and initializes the LQM state vector.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   lqrReTxPeriodMsec:
*       Configures how long (in milliseconds) we wait for the LQR response
*       to a LQR we sent (initiated by our LQR timer) before timing out and
*       retransmitting the LQR. This should be chosen to be at least twice
*       the smooth round trip time on the link. Setting this parameter to 0
*       disables the use of a retransmission timer (not recommended).
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_ENOBUFS:
*       Failed initializing PPP LQM.
*
* NOTES:
*
****************************************************************************/
static int tfLqmInit(
    ttPppVectPtr        pppVectPtr,
    tt32Bit             lqrReTxPeriodMsec)
{
    ttLqmVectPtr     lqmVectPtr;

    tm_assert(tfLqmInit, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(tfLqmInit, &(devEntryPtr->devLockEntry));

/* Call tfLqmVectAlloc to allocate the LQM state vector. */
    lqmVectPtr = tfLqmVectAlloc(pppVectPtr);

/* If allocation failed, then return TM_ENOBUFS. */
    if (lqmVectPtr == TM_LQM_VECT_NULL_PTR)
    {
        return(TM_ENOBUFS);
    }

/* Call tm_bzero to set the LQM state vector to all 0's. */
    tm_bzero(lqmVectPtr, sizeof(ttLqmVect));
        
/* Set lqrReTxPeriodMsec in the LQM state vector to the parameter value. */
    lqmVectPtr->lqrReTxPeriodMsec = lqrReTxPeriodMsec;

    return TM_ENOERROR; /* success */
}

/****************************************************************************
* FUNCTION: tfLqmVectAlloc
*
* PURPOSE: 
*   tfLqmVectAlloc allocates the LQM state vector, and then stores a pointer
*   to the LQM state vector in the PPP state vector.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*
* RETURNS:
*   NULL:
*       Failed allocating the LQM state vector.
*   != NULL:
*       Pointer to the successfully allocated LQM state vector.
*
* NOTES:
*
****************************************************************************/
static ttLqmVectPtr tfLqmVectAlloc(
    ttPppVectPtr    pppVectPtr)
{
    tm_assert(tfLqmVectAlloc, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(tfLqmVectAlloc, &(devEntryPtr->devLockEntry));

    if (pppVectPtr->pppsLqmVectPtr == TM_LQM_VECT_NULL_PTR)
    {
/* Allocate the LQM state vector. */
        pppVectPtr->pppsLqmVectPtr = 
            (ttLqmVectPtr)tm_kernel_malloc((unsigned)sizeof(ttLqmVect));
    }

/* Return the pointer to the newly allocated LQM state vector. */
    return pppVectPtr->pppsLqmVectPtr;
}

/****************************************************************************
* FUNCTION: tfLqmSendLqr
*
* PURPOSE: 
*   Send a Link-Quality-Report message.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   reTxStatus:
*       Indicates if this is a retransmission. reTxStatus should be set 
*       to 0, except when tfLqmSendLqr is called by the retransmission 
*       timer in which case reTxStatus should be set to 1.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_ENETDOWN:
*       The PPP interface is not open/connected.
*   TM_EOPNOTSUPP:
*       Could not send Link-Quality-Report message because LQM is disabled
*       on the link (i.e. the peer does not support LQM).
*   TM_ENOBUFS:
*       Could not allocate a buffer for the LQR packet.
*
* NOTES:
*
****************************************************************************/
static int tfLqmSendLqr(
    ttPppVectPtr        pppVectPtr,
    tt8Bit              reTxStatus)
{
    ttPacketPtr                 lqrPacketPtr;
    ttPppLqrPacketTypePtr       linkQualityReportPtr;
    int                         errorCode;
    tt8Bit                      expectingRxLqrStatus;

    tm_assert(tfLqmSendLqr, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(tfLqmSendLqr, &(devEntryPtr->devLockEntry));

/* initialize */
    expectingRxLqrStatus = TM_8BIT_ZERO;

/* If PPP interface is not open/connected, then return TM_ENETDOWN. */
    if (!tfPppIsOpen(pppVectPtr))
    {
        return TM_ENETDOWN;
    }

/* If LQM is disabled, then return TM_EOPNOTSUPP. */
    if (!tfLqmIsEnabled(pppVectPtr))
    {
        return TM_EOPNOTSUPP;
    }

    lqrPacketPtr = tfGetSharedBuffer(
        TM_PPP_HEADER_SIZE, (ttPktLen)TM_LQM_LQR_SIZE, TM_16BIT_ZERO);
    if (lqrPacketPtr == TM_PACKET_NULL_PTR)
    {
        return TM_ENOBUFS;
    }

    linkQualityReportPtr = 
        (ttPppLqrPacketTypePtr) (lqrPacketPtr->pktLinkDataPtr);

/* If we are using a LQR timer and it is running, then stop the LQR
   timer. */
    tm_lqm_stop_lqr_timer(pppVectPtr);

    if (reTxStatus == TM_8BIT_ZERO)
    {
/* If we are using a retransmission timer, it is running, and this is not 
   a retransmission, then stop the retransmission timer. */
        tm_lqm_stop_retx_timer(pppVectPtr);
    }

    linkQualityReportPtr->magicNumber = (tt32Bit)
        htonl(pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMagicNumber);

    if ((pppVectPtr->pppsLqmVectPtr->txSaveInLqrs != (tt32Bit) 0)
        && (pppVectPtr->pppsLqmVectPtr->txSaveInLqrs
            == devEntryPtr->devLqmInLqrs))
    {
/* If we haven't received any LQRs since we sent the last LQR, then start 
   doing LQR retransmissions */
        expectingRxLqrStatus = TM_8BIT_YES;
    }

    pppVectPtr->pppsLqmVectPtr->txSaveInLqrs = devEntryPtr->devLqmInLqrs;

/* Store the SNMP MIB counts in the LQR: */

/* [RFC1989].R2.3:20 - Increment the counts PeerOutLQRs, PeerOutPackets and
   PeerOutOctets in the LQR packet to include the expected values for this
   LQR. */
    devEntryPtr->devLqmOutLqrs++;

/* [RFC1989].R2.6:120 - The PeerOutLQRs field is a 32-bit counter that is 
   copied from OutLQRs on transmission. */
    linkQualityReportPtr->peerOutLqrs = 
        (tt32Bit) htonl(devEntryPtr->devLqmOutLqrs);
        
/* [RFC1989].R2.6:130 - The PeerOutPackets field is a 32-bit counter that is
   copied from the current MIB ifOutUniPackets and ifOutNUniPackets on 
   transmission. */
    linkQualityReportPtr->peerOutPackets = (tt32Bit)
        htonl(devEntryPtr->devOutUcastPkts + 1
              + devEntryPtr->devOutMulticastPkts 
              + devEntryPtr->devOutBroadcastPkts);

/* [RFC1989].R2.6:140 - The PeerOutOctets field is a 32-bit counter that is 
   copied from the current MIB ifOutOctets on transmission. */
/* 3 is added to account for 1 flag octet and a 2-byte FCS */
    linkQualityReportPtr->peerOutOctets = 
        (tt32Bit) htonl(
            devEntryPtr->devLqmOutOctets 
            + TM_LQM_LQR_SIZE + TM_PPP_HEADER_SIZE + 3);

    if (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr)
    {
/* use the last received LQR to populate the LastOut... fields */

/* [RFC1989].R2.6:40 - The LastOutLQRs field is a 32-bit counter that is 
   copied from the most recently received PeerOutLQRs on transmission. */
        linkQualityReportPtr->lastOutLqrs = (tt32Bit) 
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutLqrs);

/* [RFC1989].R2.6:50 - The LastOutPackets field is a 32-bit counter that is 
   copied from the most recently received PeerOutPackets on transmission. */
        linkQualityReportPtr->lastOutPackets = (tt32Bit) 
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutPackets);

/* [RFC1989].R2.6:60 - The LastOutOctets field is a 32-bit counter that is 
   copied from the most recently received PeerOutOctets on transmission. */
        linkQualityReportPtr->lastOutOctets = (tt32Bit)
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutOctets);

/* [RFC1989].R2.6:70 - The PeerInLQRs field is a 32-bit counter that is 
   copied from the most recently received SaveInLQRs on transmission. */
        linkQualityReportPtr->peerInLqrs = (tt32Bit)
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInLqrs);

/* [RFC1989].R2.6:80 - The PeerInPackets field is a 32-bit counter that is 
   copied from the most recently received SaveInPackets on transmission. */
        linkQualityReportPtr->peerInPackets = (tt32Bit)
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInPackets);

/* [RFC1989].R2.6:90 - The PeerInDiscards field is a 32-bit counter that is 
   copied from the most recently received SaveInDiscards on transmission. */
        linkQualityReportPtr->peerInDiscards = (tt32Bit)
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInDiscards);

/* [RFC1989].R2.6:100 - The PeerInErrors field is a 32-bit counter that is 
   copied from the most recently received SaveInErrors on transmission. */
        linkQualityReportPtr->peerInErrors = (tt32Bit)
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInErrors);

/* [RFC1989].R2.6:110 - The PeerInOctets field is a 32-bit counter that is 
   copied from the most recently received SaveInOctets on transmission. */
        linkQualityReportPtr->peerInOctets = (tt32Bit)
            htonl(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInOctets);
    }
    else
    {
/* [RFC1989].R2.6:30 - Whenever the PeerInLQRs field is discovered to be
   zero, the LastOut... fields are indeterminate, and the PeerIn... fields
   contain the initial values for the peer. */
        linkQualityReportPtr->lastOutLqrs = (tt32Bit) 0;
        linkQualityReportPtr->lastOutPackets = (tt32Bit) 0;
        linkQualityReportPtr->lastOutOctets = (tt32Bit) 0;
        
/* [RFC1989].R2.6:70 - The PeerInLQRs field is a 32-bit counter that is 
   copied from the most recently received SaveInLQRs on transmission. */
/* [RFC1989].R2.6:150 - The SaveInLQRs field is a 32-bit counter that is 
   copied from InLQRs on reception. */
        linkQualityReportPtr->peerInLqrs = (tt32Bit)
            htonl(devEntryPtr->devLqmInLqrs);

/* [RFC1989].R2.6:80 - The PeerInPackets field is a 32-bit counter that is 
   copied from the most recently received SaveInPackets on transmission. */
/* [RFC1989].R2.6:160 - The SaveInPackets field is a 32-bit counter that is
   copied from the current MIB ifInUniPackets and ifInNUniPackets on
   reception. */
        linkQualityReportPtr->peerInPackets = (tt32Bit)
            htonl(devEntryPtr->devInUcastPkts 
                  + devEntryPtr->devInMulticastPkts 
                  + devEntryPtr->devInBroadcastPkts);

/* [RFC1989].R2.6:90 - The PeerInDiscards field is a 32-bit counter that is 
   copied from the most recently received SaveInDiscards on transmission. */
/* [RFC1989].R2.6:170 - The SaveInDiscards field is a 32-bit counter that is
   copied from the current MIB ifInDiscards on reception. */
        linkQualityReportPtr->peerInDiscards = (tt32Bit)
            htonl(devEntryPtr->devInDiscards);

/* [RFC1989].R2.6:100 - The PeerInErrors field is a 32-bit counter that is 
   copied from the most recently received SaveInErrors on transmission. */
/* [RFC1989].R2.6:180 - The SaveInErrors field is a 32-bit counter that is
   copied from the current MIB ifInErrors on reception. */
        linkQualityReportPtr->peerInErrors = (tt32Bit)
            htonl(devEntryPtr->devInErrors);

/* [RFC1989].R2.6:110 - The PeerInOctets field is a 32-bit counter that is 
   copied from the most recently received SaveInOctets on transmission. */
/* [RFC1989].R2.6:190 - The SaveInOctets field is a 32-bit counter that is
   copied from the current InGoodOctets on reception. */
        linkQualityReportPtr->peerInOctets = (tt32Bit)
            htonl(devEntryPtr->devLqmInGoodOctets);
    }

/* Send the LQR packet. */
    errorCode = tfPppDeviceSend(
        pppVectPtr, lqrPacketPtr, TM_PPP_LQR_PROTOCOL);

    if (errorCode == TM_ENOERROR)
    {
        if (pppVectPtr->pppsLqmVectPtr->lqrTimerPeriodMsec != (tt32Bit) 0)
        {
/* Requirement [RFC1989].R2.7:60 - If we are using a LQR timer, then 
   start the LQR timer. */
            tm_lqm_start_lqr_timer(pppVectPtr);
        }

        if ((pppVectPtr->pppsLqmVectPtr->peerLqrTimerPeriodMsec == (tt32Bit) 0)
            || (expectingRxLqrStatus != TM_8BIT_ZERO))
        {
/* If the peer is not using a LQR timer, then we expect the peer to send a
   LQR in response to our LQR. If the peer is using a LQR timer but we've
   previously sent a LQR and haven't yet received a LQR, then we expect
   the peer to send a LQR. */
            pppVectPtr->pppsLqmVectPtr->rcvLqrPendingStatus = TM_8BIT_YES;

            if ((pppVectPtr->pppsLqmVectPtr->lqrReTxPeriodMsec != (tt32Bit) 0)
                && (pppVectPtr->pppsLqmVectPtr->lqrReTxPeriodMsec
                    <= (pppVectPtr->pppsLqmVectPtr->lqrTimerPeriodMsec / 2))
                && (reTxStatus == TM_8BIT_ZERO))
            {
/* If the retransmission timer period is not 0, is not more than half the 
   LQR timer period, and this is not a retransmission, then start the 
   retransmission timer. */
                tm_lqm_start_retx_timer(pppVectPtr);
            }
        }
    }

    return errorCode;
}

/****************************************************************************
* FUNCTION: tfLqmLqrTimer
*
* PURPOSE: 
*   This is the LQR timer, which behaves as specified by requirements
*   [RFC1989].R2.7:30 and [RFC1989].R2.7:60. This timer paces the sending
*   of LQRs. When this timer times out, it sends a LQR and then restarts
*   itself. The period of this timer is specified by the user when they call
*   they call tfPppSetOption with optionName set to TM_LCP_QUALITY_PROTOCOL.
*
* PARAMETERS:
*   timerArg:
*       pointer to the PPP state vector
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
static void tfLqmLqrTimer(
    ttVoidPtr   timerArg)
{
#define pppVectPtr      ((ttPppVectPtr) timerArg)

    int                 ret;

    tm_assert(tfLqmLqrTimer, (pppVectPtr != TM_PPP_VECT_NULL_PTR));

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    if (pppVectPtr->pppsLqmVectPtr->rcvLqrPendingStatus != TM_8BIT_ZERO)
    {
        pppVectPtr->pppsLqmVectPtr->rcvLqrPendingStatus = TM_8BIT_ZERO;

/* If we haven't received a LQR since the last time we sent a LQR, then
   call the user's link quality monitor function with reason set to 
   TM_LQM_MONITOR_TIMEOUT, countDeltasPtr set to NULL and countsPtr set to 
   NULL. */
        tfLqmMonitorLinkQuality(pppVectPtr, TM_LQM_MONITOR_TIMEOUT);
    }

/* Stop the retransmission timer, if it is running. */
    tm_lqm_stop_retx_timer(pppVectPtr);

/* Requirement [RFC1989].R2.7:30 - send a LQR. */
    ret = tfLqmSendLqr(pppVectPtr, TM_8BIT_ZERO);
    if (ret != TM_ENOERROR)
    {
        /* Send was not successful. Either the PPP interface is not
           open/connected, or LQM is disabled on the link. In either
           case, we want to stop this timer to make sure that we don't
           attempt to send anymore LQRs. */
        tm_lqm_stop_lqr_timer(pppVectPtr);
    }

/* Restart the LQR timer. We don't need to do anything, just let it
   continue to run. */

    tm_call_unlock(&(devEntryPtr->devLockEntry));

    return;
#undef pppVectPtr
}

/****************************************************************************
* FUNCTION: tfLqmLqrReTxTimer
*
* PURPOSE: 
*   This timer performs retransmission of Link-Quality-Report messages per
*   requirement [RFC1989].R2.9:40. This timer is only used when the LQR
*   timer is used. The LQR timer initiates sending a LQR, and then starts
*   this timer to wait to receive the expected response (another LQR) from
*   the peer. When a LQR is received from the peer, this timer is stopped.
*   If this timer times out, the LQR is resent because the peer response was
*   not received. The period of this timer is configured by the user in the
*   call to tfUsePppLqm. This timer will not be run if the user-specified
*   retransmission timer period is more than half of the LQR timer period,
*   or if the period is 0.
*
* PARAMETERS:
*   timerArg:
*       pointer to the PPP state vector
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
static void tfLqmLqrReTxTimer(
    ttVoidPtr   timerArg)
{
#define pppVectPtr      ((ttPppVectPtr) timerArg)

    int                 ret;

    tm_assert(tfLqmLqrReTxTimer, (pppVectPtr != TM_PPP_VECT_NULL_PTR));

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    pppVectPtr->pppsLqmVectPtr->rcvLqrPendingStatus = TM_8BIT_ZERO;

/* Call the user's link quality monitor function with reason set to 
   TM_LQM_MONITOR_TIMEOUT, countDeltasPtr set to NULL and countsPtr set to 
   NULL. */
    tfLqmMonitorLinkQuality(pppVectPtr, TM_LQM_MONITOR_TIMEOUT);

/* If the number of retransmissions exceeds the max allowed: */
    if (pppVectPtr->pppsLqmVectPtr->lqrReTxCount > TM_LQM_RETX_MAX_RETRIES)
    {
/* Stop this timer. */
        tm_lqm_stop_retx_timer(pppVectPtr);
    }
    else
    {
/* Else we haven't exceeded max allowed retransmissions: */
/* Increment the number of retransmissions. */
        pppVectPtr->pppsLqmVectPtr->lqrReTxCount++;

/* Send a LQR. */
        ret = tfLqmSendLqr(pppVectPtr, TM_8BIT_YES);
        if (ret != TM_ENOERROR)
        {
            /* Send was not successful. Either the PPP interface is not
               open/connected, or LQM is disabled on the link. In either
               case, we want to stop this timer to make sure that we don't
               attempt to send anymore LQRs. */
            tm_lqm_stop_retx_timer(pppVectPtr);
            tm_lqm_stop_lqr_timer(pppVectPtr);
        }

/* This timer was already restarted by tfLqmSendLqr */
    }

    tm_call_unlock(&(devEntryPtr->devLockEntry));

    return;
#undef pppVectPtr
}

/****************************************************************************
* FUNCTION: tfLqmEnable
*
* PURPOSE: 
*   This function is called by PPP to enable LQM on the link. This function
*   is called by PPP when the link opens and the use of LQM has been
*   successfully negotiated on the link.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   negotiatedLqrTimerHsec:
*       This is the value of the LQR timer (in hundredths of a second) that
*       was negotiated for us to use. If negotiatedLqrTimerHsec is zero,
*       then we do not use the LQR timer. If negotiatedLqrTimerHsec is
*       non-zero, then it specifies the period of the LQR timer in
*       hundredths of a second. The LQR timer paces our sending of
*       Link-Quality-Report messages.
*   peerLqrTimerHsec:
*       This is the value of the LQR timer (in hundredths of a second) that
*       was negotiated for the peer to use. If peerLqrTimerHsec is zero,
*       then the peer does not use a LQR timer, instead the peer responds to
*       our Link-Quality-Report message by sending a Link-Quality-Report
*       message in response. If peerLqrTimerHsec is non-zero, then it
*       specifies the period of the peer's LQR timer in hundredths of a
*       second.
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfLqmEnable(
    ttPppVectPtr        pppVectPtr,
    tt32Bit             negotiatedLqrTimerHsec,
    tt32Bit             peerLqrTimerHsec)
{
    tm_assert(tfLqmEnable, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(tfLqmEnable, &(devEntryPtr->devLockEntry));

    if (pppVectPtr->pppsLqmVectPtr == TM_LQM_VECT_NULL_PTR)
    {
        return; /* nothing to do */
    }

    if (pppVectPtr->pppsLqmVectPtr->enabledStatus == TM_8BIT_ZERO)
    {
/* If the LQR timer is running, then stop it. */
        tm_lqm_stop_lqr_timer(pppVectPtr);

        pppVectPtr->pppsLqmVectPtr->negotiatedLqrTimerPeriodMsec =
            (negotiatedLqrTimerHsec * 10);
        pppVectPtr->pppsLqmVectPtr->lqrTimerPeriodMsec =
            pppVectPtr->pppsLqmVectPtr->negotiatedLqrTimerPeriodMsec;
        pppVectPtr->pppsLqmVectPtr->peerLqrTimerPeriodMsec = 
            (peerLqrTimerHsec * 10);

/* perform other initialization */
        pppVectPtr->pppsLqmVectPtr->rcvLqrPendingStatus = TM_8BIT_ZERO;
        pppVectPtr->pppsLqmVectPtr->failureCount = (tt16Bit) 0;
        pppVectPtr->pppsLqmVectPtr->sampleCount = (tt16Bit) 0;
        pppVectPtr->pppsLqmVectPtr->txSaveInLqrs = (tt32Bit) 0;

/* LQM is currently disabled, so enable it */
        pppVectPtr->pppsLqmVectPtr->enabledStatus = TM_8BIT_YES;

        if (negotiatedLqrTimerHsec != (tt32Bit) 0)
        {
/* If negotiatedLqrTimerHsec is not 0, then start the LQR timer using the 
   period specified by negotiatedLqrTimerHsec. */
            tm_lqm_start_lqr_timer(pppVectPtr);
        }

/* Initialize SNMP MIB counters */
/* [RFC1989].R2.2:40 -
   OutLQRs MUST be set to zero when the LCP enters the establishment phase. */
        devEntryPtr->devLqmOutLqrs = 0;

/* [RFC1989].R2.2:60 -
   InLQRs MUST be set to zero when the LCP enters the Establishment phase. */
        devEntryPtr->devLqmInLqrs = 0;

/* [RFC1989].R2.2:90 -
   InGoodOctets MAY be set to any initial value when the LCP enters the 
   Establishment phase. */
        devEntryPtr->devLqmInGoodOctets = 0;

/* Notify the user that LQM is enabled on the link. */
        tfPppUserNotify(devEntryPtr, TM_LL_LQM_UP);

        if (negotiatedLqrTimerHsec != (tt32Bit) 0)
        {
/* If we are using a LQR timer, then start sending LQRs */
            (void)tfLqmSendLqr(pppVectPtr, TM_8BIT_ZERO);
        }
    }

    return;
}

/****************************************************************************
* FUNCTION: tfLqmDisable
*
* PURPOSE: 
*   This function is called by PPP to disable LQM on the link. This function
*   is called by PPP when the link closes, and also when the link is open
*   and a protocol reject is received for a LQR that we sent.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
void tfLqmDisable(
    ttPppVectPtr    pppVectPtr)
{
    tm_assert(tfLqmDisable, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(tfLqmDisable, &(devEntryPtr->devLockEntry));

    if (pppVectPtr->pppsLqmVectPtr == TM_LQM_VECT_NULL_PTR)
    {
        return; /* nothing to do */
    }

    if (pppVectPtr->pppsLqmVectPtr->enabledStatus)
    {
/* LQM is currently enabled, so disable it */
        pppVectPtr->pppsLqmVectPtr->enabledStatus = TM_8BIT_ZERO;

/* If the LQR timer is running, then stop it. */
        tm_lqm_stop_lqr_timer(pppVectPtr);

/* If the retransmission timer is running, then stop it. */
        tm_lqm_stop_retx_timer(pppVectPtr);

        if (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr)
        {
/* free the buffer allocated to hold the LQR counters */
            tm_kernel_free(pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr);
            pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr = (ttLqrCountsPtr) 0;
        }
    }
    
/* Notify the user that LQM is disabled on the link. */
    tfPppUserNotify(devEntryPtr, TM_LL_LQM_DISABLED);

    return;
}

/****************************************************************************
* FUNCTION: tfLqmIsEnabled
*
* PURPOSE: 
*   This function is called by PPP and by LQM to check if LQM is enabled on
*   the link.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*
* RETURNS:
*   1:
*       LQM is enabled on the link.
*   0:
*       LQM is disabled on the link.
*
* NOTES:
*
****************************************************************************/
int tfLqmIsEnabled(
    ttPppVectPtr    pppVectPtr)
{
    tm_assert(tfLqmIsEnabled, (pppVectPtr != TM_PPP_VECT_NULL_PTR));

    if (pppVectPtr->pppsLqmVectPtr == TM_LQM_VECT_NULL_PTR)
    {
        return 0; /* LQM disabled because hasn't been initialized */
    }

    return (int) pppVectPtr->pppsLqmVectPtr->enabledStatus;
}

/****************************************************************************
* FUNCTION: tfLqmIncomingPacket
*
* PURPOSE: 
*   This function is called by PPP whenever a Link-Quality-Report packet is
*   received.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   packetPtr:
*       Pointer to the received quality protocol packet.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_ENOBUFS:
*       Failed allocating buffer to hold LQR counts.
*   TM_EMSGSIZE:
*       The Link-Quality-Report packet is not long enough.
*
* NOTES:
*
****************************************************************************/
int tfLqmIncomingPacket(
    ttPppVectPtr    pppVectPtr,
    ttPacketPtr     packetPtr)
{
    ttUser32Bit                 saveInLqrs;
    ttUser32Bit                 saveInPackets;
    ttUser32Bit                 saveInDiscards;
    ttUser32Bit                 saveInErrors;
    ttUser32Bit                 saveInOctets;
    ttPppLqrPacketTypePtr       linkQualityReportPtr;
    int                         errorCode;
    tt8Bit                      peerInLqrsChangedStatus;
    tt8Bit                      deltaCountsValidStatus;

    tm_assert(tfLqmIncomingPacket, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(tfLqmIncomingPacket, &(devEntryPtr->devLockEntry));
    
/* initialize */
    errorCode = TM_ENOERROR;
    peerInLqrsChangedStatus = TM_8BIT_ZERO;
    deltaCountsValidStatus = TM_8BIT_ZERO;

/* validate the length of the LQR */
    if (packetPtr->pktChainDataLength < TM_LQM_LQR_SIZE)
    {
/* this LQR is not long enough */
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfLqmIncomingPacket", "LQR is not long enough");
#endif /* TM_ERROR_CHECKING */

        errorCode = TM_EMSGSIZE;
        goto ExitLqmIncomingPacket;
    }

    linkQualityReportPtr = (ttPppLqrPacketTypePtr) packetPtr->pktLinkDataPtr;

    if ((pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMagicNumber != 0)
        &&
        ((tt32Bit) ntohl(linkQualityReportPtr->magicNumber)
         == pppVectPtr->pppsLcpState.lcpsLocalGotOptions.lcpMagicNumber))
    {
/* If the received magic number indicates that the link is looped back,
   then call tfDeviceClose to drop the link. */
        (void)tfDeviceClose(devEntryPtr);
 
        tfPppUserNotify(
            pppVectPtr->pppsDeviceEntryPtr, TM_LL_CLOSE_COMPLETE);

/* LQM is now disabled on the link, so return */
        goto ExitLqmIncomingPacket;
    }

/* Special processing for SaveInLQRs: */
/* [RFC1989].R2.6:150 - The SaveInLQRs field is a 32-bit counter that is 
   copied from InLQRs on reception. */
    saveInLqrs = (ttUser32Bit) devEntryPtr->devLqmInLqrs;

/* Special processing for SaveInPackets: */
/* [RFC1989].R2.6:160 - The SaveInPackets field is a 32-bit counter that is
   copied from the current MIB ifInUniPackets and ifInNUniPackets on
   reception. */
    saveInPackets = (ttUser32Bit)
        (devEntryPtr->devInUcastPkts + devEntryPtr->devInMulticastPkts 
         + devEntryPtr->devInBroadcastPkts);

/* Special processing for SaveInDiscards: */
/* [RFC1989].R2.6:170 - The SaveInDiscards field is a 32-bit counter that is
   copied from the current MIB ifInDiscards on reception. */
    saveInDiscards = (ttUser32Bit) devEntryPtr->devInDiscards;

/* Special processing for SaveInErrors: */
/* [RFC1989].R2.6:180 - The SaveInErrors field is a 32-bit counter that is
   copied from the current MIB ifInErrors on reception. */
    saveInErrors = (ttUser32Bit) devEntryPtr->devInErrors;

/* Special processing for SaveInOctets: */
/* [RFC1989].R2.6:190 - The SaveInOctets field is a 32-bit counter that is
   copied from the current InGoodOctets on reception. */
    saveInOctets = (ttUser32Bit) devEntryPtr->devLqmInGoodOctets;

    pppVectPtr->pppsLqmVectPtr->rcvLqrPendingStatus = TM_8BIT_ZERO;

/* Stop the retransmission timer, if it is running. */
    tm_lqm_stop_retx_timer(pppVectPtr);

/* allocate the buffer used to hold the LQR counters, if it hasn't already
   been allocated. */
    if (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr == (ttLqrCountsPtr) 0)
    {
        pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr = 
            (ttLqrCountsPtr) tm_kernel_malloc((unsigned) sizeof(ttLqrCounts));
        if (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr == (ttLqrCountsPtr) 0)
        {
            errorCode = TM_ENOBUFS;
            goto ExitLqmIncomingPacket;
        }
    }
    else
    {
/* Else pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr is not NULL: */
        deltaCountsValidStatus = TM_8BIT_YES;

/* a.  [RFC1989].R2.7:50 - save off the last received value of PeerInLQRs. */
        if ((tt32Bit) (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInLqrs)
            != (tt32Bit) ntohl(linkQualityReportPtr->peerInLqrs))
        {
            peerInLqrsChangedStatus = TM_8BIT_YES;
        }

/* b.  Individually parse each counter in the received LQR: */
/* i.  Compute the 32-bit modulo difference between this counter and the 
   previously received value of this counter (i.e. 
   pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr points to the previously
   received counts). */
/* ii. Store that difference in the appropriate member of 
   pppVectPtr->pppsLqmVectPtr->lqrCountDeltas */
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaLastOutLqrs = 
            (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->lastOutLqrs)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->lastOutLqrs)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaLastOutPackets =
            (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->lastOutPackets)
            - (tt32Bit) 
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->lastOutPackets)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaLastOutOctets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->lastOutOctets)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->lastOutOctets)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerInLqrs =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerInLqrs)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInLqrs)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerInPackets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerInPackets)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInPackets)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerInDiscards =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerInDiscards)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInDiscards)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerInErrors =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerInErrors)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInErrors)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerInOctets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerInOctets)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInOctets)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerOutLqrs =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerOutLqrs)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutLqrs)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerOutPackets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerOutPackets)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutPackets)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaPeerOutOctets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) ntohl(linkQualityReportPtr->peerOutOctets)
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutOctets)));

        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaSaveInLqrs =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) saveInLqrs
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInLqrs)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaSaveInPackets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) saveInPackets
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInPackets)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaSaveInDiscards =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) saveInDiscards
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInDiscards)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaSaveInErrors =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) saveInErrors
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInErrors)));
        pppVectPtr->pppsLqmVectPtr->lqrCountDeltas.deltaSaveInOctets =
        (unsigned long) ((tt32Bit) 0xffffffff & (
            (tt32Bit) saveInOctets
            - (tt32Bit)
            (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInOctets)));
    }
        
/* Individually parse each counter in the received LQR: */
/* a.  Overwrite the previously received value of this counter with the new 
   value (i.e. pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr points to the 
   previously received counts). */
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->lastOutLqrs = 
        (ttUser32Bit) ntohl(linkQualityReportPtr->lastOutLqrs);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->lastOutPackets =
        (ttUser32Bit) ntohl(linkQualityReportPtr->lastOutPackets);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->lastOutOctets =
        (ttUser32Bit) ntohl(linkQualityReportPtr->lastOutOctets);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInLqrs =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerInLqrs);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInPackets =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerInPackets);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInDiscards =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerInDiscards);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInErrors =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerInErrors);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInOctets =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerInOctets);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutLqrs =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerOutLqrs);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutPackets =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerOutPackets);
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerOutOctets =
        (ttUser32Bit) ntohl(linkQualityReportPtr->peerOutOctets);
    
/* [RFC1989].R2.4:20 -
   The receive task maintains the MIB counters ifInUniPackets, ifInDiscards,
   ifInErrors and IfInOctets, and the internal counters InLQRs and
   InGoodOctets, which are used to measure the amount of data which is
   received by the inbound link. When the receive task processes a
   Link-Quality-Report packet, it inserts the values of these counters into
   the corresponding SaveIn... fields of the packet. */

/* Special processing for SaveInLQRs: */
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInLqrs = saveInLqrs;
/* Special processing for SaveInPackets: */
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInPackets = saveInPackets;
/* Special processing for SaveInDiscards: */
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInDiscards
        = saveInDiscards;
/* Special processing for SaveInErrors: */
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInErrors = saveInErrors;
/* Special processing for SaveInOctets: */
    pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->saveInOctets = saveInOctets;

    if (pppVectPtr->pppsLqmVectPtr->lqrTimerPeriodMsec != (tt32Bit) 0)
    {
/* If we are using a LQR timer: */
        if (peerInLqrsChangedStatus == TM_8BIT_ZERO)
        {
/* [RFC1989].R2.7:50 - if the last received value of PeerInLQRs is unchanged
   in the current LQR, then send a LQR. */
            (void)tfLqmSendLqr(pppVectPtr, TM_8BIT_ZERO);
        }
    }
    else
    {
/* Else we are not using a LQR timer: */
/* [RFC1989].R2.5:30 - send a LQR. */
        (void)tfLqmSendLqr(pppVectPtr, TM_8BIT_ZERO);
    }
    
    if (((tt32Bit) (pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr->peerInLqrs)
        != (tt32Bit) 0) && (deltaCountsValidStatus != TM_8BIT_ZERO))
    {
/* [RFC1989].R2.6:30 - Whenever the PeerInLQRs field is discovered to be
   zero, the LastOut... fields are indeterminate, and the PeerIn... fields
   contain the initial values for the peer. Therefore, since the delta
   counts are not reliable in this case, we don't call the user's link
   quality monitoring function. */
/* Call the user's link quality monitoring function. */
        tfLqmMonitorLinkQuality(pppVectPtr, TM_LQM_MONITOR_LQR);
    }

 ExitLqmIncomingPacket:
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    return errorCode;
}

/****************************************************************************
* FUNCTION: tfUsePppLqm
*
* PURPOSE: 
*   tfUsePppLqm is used to initialize PPP Link Quality Monitoring (LQM), and
*   must be called before tfOpenInterface for each distinct PPP interface
*   that the user wants to monitor link quality on.
*
*   After calling tfUsePppLqm but before calling tfOpenInterface, the user
*   should call tfPppSetOption to set the TM_LCP_QUALITY_PROTOCOL
*   configuration option; otherwise, LQM won't be used on the link (unless
*   the peer negotiates it).
*
*   After doing all of this, it is still possible that LQM is not being used
*   on the link because the peer doesn't support it. To determine if LQM is
*   being used on the link, install a PPP notification function (refer to
*   tfUseAsyncPpp). When your PPP notification function is called with the
*   flag TM_LL_LQM_UP, this indicates that LQM has been enabled on the link.
*   When your PPP notification function is called with the flag 
*   TM_LL_LQM_DISABLED, this indicates that LQM has been disabled on the
*   link.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface handle as returned by tfAddInterface.
*   lqrReTxPeriodMsec:
*       Configures how long (in milliseconds) we wait for the LQR response
*       to a LQR we sent (initiated by our LQR timer) before timing out and
*       retransmitting the LQR. This should be chosen to be at least twice
*       the smooth round trip time on the link. Setting this parameter to 0
*       disables the use of a retransmission timer (not recommended).
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid.
*   TM_EOPNOTSUPP:
*       Failed initializing PPP LQM.
*
* NOTES:
*
****************************************************************************/
int tfUsePppLqm(
    ttUserInterface interfaceHandle,
    ttUser32Bit     lqrReTxPeriodMsec)
{
    int                 ret;
    ttPppVectPtr        pppVectPtr;

/* If interfaceHandle is NULL, or does not point to a PPP interface, 
   then return TM_EINVAL. */
    ret = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (ret != TM_ENOERROR)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    ret = tfLqmInit(pppVectPtr, (tt32Bit) lqrReTxPeriodMsec);
    if (ret != TM_ENOERROR)
    {
        ret = TM_EOPNOTSUPP;
    }

    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfFreePppLqm
*
* PURPOSE: 
*   tfFreePppLqm does the reverse of tfUsePppLqm, i.e. it disables LQM on
*   the link, deallocates any memory allocated by LQM and removes any
*   associated timers.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface handle as returned by tfAddInterface.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid.
*
* NOTES:
*
****************************************************************************/
int     tfFreePppLqm(
    ttUserInterface     interfaceHandle)
{
    int                 ret;
    ttPppVectPtr        pppVectPtr;

/* If interfaceHandle is NULL, or does not point to a PPP interface, 
   then return TM_EINVAL. */
    ret = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (ret != TM_ENOERROR)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

/* Call tfLqmDisable to disable LQM on the link. */
    tfLqmDisable(pppVectPtr);

/* Deallocate the LQM state vector. */
    if (pppVectPtr->pppsLqmVectPtr != TM_LQM_VECT_NULL_PTR)
    {
        tm_kernel_free(pppVectPtr->pppsLqmVectPtr);
        pppVectPtr->pppsLqmVectPtr = TM_LQM_VECT_NULL_PTR;
    }

    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return TM_ENOERROR;
}

/****************************************************************************
* FUNCTION: tfLqmUserInterfaceToPppVect
*
* PURPOSE:
*   Helper function, part of the internal API. Attempts to convert a
*   ttUserInterface into a ttPppVectPtr.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface handle as returned by tfAddInterface.
*   pppVectPtrPtr:
*       Pointer to where the PPP state vector pointer is stored.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid, or was not a PPP interface, or
*       the pppVectPtr is NULL.
*   TM_ENOBUFS:
*       Could not allocate PPP state vector.
*
* NOTES:
*
****************************************************************************/
static int tfLqmUserInterfaceToPppVect(
    ttUserInterface interfaceHandle,
    ttPppVectPtrPtr pppVectPtrPtr)
{
    ttDeviceEntryPtr    myDevEntryPtr;

    myDevEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    if (tfValidInterface(myDevEntryPtr) != TM_ENOERROR)
    {
        return TM_EINVAL;
    }
    if (myDevEntryPtr->devLinkLayerProtocol != TM_LINK_LAYER_PPP)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(myDevEntryPtr->devLockEntry));

/* Get a pointer to the PPP state vector from the PPP interface. */
    *pppVectPtrPtr = (ttPppVectPtr)(myDevEntryPtr->devStateVectorPtr);
    if ((*pppVectPtrPtr) == TM_PPP_VECT_NULL_PTR)
    {
        /* If it hasn't been allocated yet, then we need to create a PPP
           State Vector here */
        (*pppVectPtrPtr) = tfPppVectAlloc(myDevEntryPtr);
        if ((*pppVectPtrPtr) == TM_PPP_VECT_NULL_PTR)
        {
            tm_call_unlock(&(myDevEntryPtr->devLockEntry));
            return TM_ENOBUFS;
        }
    }

    tm_call_unlock(&(myDevEntryPtr->devLockEntry));
    return TM_ENOERROR;
}

/****************************************************************************
* FUNCTION: tfLqmRegisterMonitor
*
* PURPOSE:
*   tfLqmRegisterMonitor enables the user to specify a policy for
*   determining link quality, specifically by registering a user-defined
*   link quality monitoring function. tfLqmRegisterMonitor should be called
*   after the call to tfUsePppLqm for each distinct PPP interface that the
*   user wants to monitor link quality on. It is highly recommended that you
*   use a LQR timer to pace the sending of LQRs, otherwise if the link is
*   very bad incoming, your link quality monitoring function won't be called
*   frequently enough to allow you recover the link in a timely fashion,
*   since without a LQR timer it is only called when a LQR is received.
*
*   The user-defined link quality monitoring function (specified by
*   monitorFuncPtr) must return 0 if link quality is good, and a weighted
*   non-zero value if link quality is bad (i.e. a value of 2 is twice as bad
*   as a value of 1, etc.). When the accumulated value of bad counts
*   returned by your link quality monitoring function exceeds
*   hysteresisMaxFailures within the last hysteresisSamples times of calling
*   your function, you will be notified via the PPP callback flag
*   TM_LL_LQM_LINK_BAD (if you registered a link notification function,
*   refer to tfUseAsyncPpp) that the link is bad so that you can attempt
*   recovery. The link quality monitoring function will be called when one
*   of the following events happens:
*
*   1.  A timeout occurs while waiting to receive a solicited
*       Link-Quality-Report message from the peer. The peer negotiated for
*       us to use a non-zero LQM reporting period, which means that we are
*       using the LQR timer to pace our sending of Link-Quality-Report
*       messages. This timer expired, and we haven't yet received a
*       Link-Quality-Report message from the peer for a Link-Quality-Report
*       message we sent earlier (i.e. reasonCode set to
*       TM_LQM_MONITOR_TIMEOUT).
*   2.  A Link-Quality-Report message is received from the peer (i.e.
*       reasonCode set to TM_LQM_MONITOR_LQR).
*
*   The peer may not support LQM, in which case the link quality monitoring
*   function will never be called indicating that LQM is not being used on
*   the link.
*
*   The function prototype for the link quality monitoring function
*   (specified by monitorFuncPtr) is defined as follows:
*
*   ttUser8Bit myLinkQualityMonitor(
*       ttUserInterface interfaceHandle,
*       int reasonCode,
*       unsigned long timeElapsedMsec,
*       ttLqrCountDeltasPtr countDeltasPtr,
*       ttConstLqrCountsPtr countsPtr,
*       ttUser32Bit outLqrs,
*       ttUser32Bit outPackets,
*       ttUser32Bit outOctets);
*
*   reasonCode can take on the values TM_LQM_MONITOR_LQR or 
*   TM_LQM_MONITOR_TIMEOUT, depending on whether the reason for the
*   callback is that a Link-Quality-Report message was received
*   (TM_LQM_MONITOR_LQR), or that the timeout occurred before the
*   solicited/expected Link-Quality-Report message was received
*   (TM_LQM_MONITOR_TIMEOUT). timeElapsedMsec is the time elapsed (in
*   milliseconds) since the last time the link quality monitoring function
*   was called, outLqrs is the count of LQRs sent, outPackets is the count
*   of packets sent, and outOctets is the count of bytes sent (NOTE: since
*   these are unsigned 32-bit counters, they may wrap back around to 0).
*
*   When reasonCode is set to TM_LQM_MONITOR_LQR:
*
*   1.  countDeltasPtr points to the absolute counts of packets and bytes
*       sent and received (as reported by the peer in the received
*       Link-Quality-Report message) since the last time the link quality
*       monitoring function was called.
*   2.  countsPtr points to the relative counts of packets and bytes sent
*       and received (as reported by the peer in the received
*       Link-Quality-Report message). You must not change any of these
*       counts, since they are used internally.
*   3.  countsPtr->lastOutLQRs may be compared with countsPtr->peerInLQRs
*       to determine how many outbound LQRs have been lost.
*   4.  countsPtr->lastOutLQRs may be compared with outLQRs to determine
*       how many outbound LQRs are still in the pipeline.
*   5.  countDeltasPtr->peerInPackets may be compared with
*       countDeltasPtr->lastOutPackets to determine the number of lost
*       packets over the outgoing link.
*   6.  countDeltasPtr->peerInOctets may be compared with
*       countDeltasPtr->lastOutOctets to determine the number of lost
*       octets over the outgoing link.
*   7.  countDeltasPtr->saveInPackets may be compared with 
*       countDeltasPtr->peerOutPackets to determine the number of lost
*       packets over the incoming link.
*   8.  countDeltasPtr->saveInOctets may be compared with 
*       countDeltasPtr->PeerOutOctets to determine the number of lost
*       octets over the incoming link.
*   9.  countDeltasPtr->peerInDiscards and countDeltasPtr->peerInErrors
*       may be used to determine whether packet loss is due to congestion
*       in the peer rather than physical link failure.
*
*   When reasonCode is set to TM_LQM_MONITOR_TIMEOUT, countDeltasPtr and
*   countsPtr are NULL.
*
*   If link quality is good, your link quality monitoring function should
*   return 0, otherwise it should return 1, unless you want to reduce the
*   hysteresis and speed up the process of link failure in which case it
*   should return a value greater than 1.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface to use this link quality monitoring routine with.
*   monitorFuncPtr:
*       The function to call to monitor link quality.
*   hysteresisMaxFailures:
*       Set to 0 if we aren't using any hysteresis, otherwise this is the
*       maximum number of bad link quality counts we are allowed to get
*       back from calls to the user's link quality monitoring function
*       within the specified sampling period (i.e. hysteresisSamples)
*       before we will notify the user that the link is bad.
*   hysteresisSamples:
*       Set to 0 if we aren't using any hysteresis, otherwise this is the
*       sampling period (specified as the number of calls to the user's
*       link quality monitoring function) used to determine if the link is
*       bad.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid, or monitorFuncPtr was NULL.
*   TM_EOPNOTSUPP:
*       You must call tfUsePppLqm first to initialize PPP LQM.
*
* NOTES:
*
****************************************************************************/
int tfLqmRegisterMonitor(
    ttUserInterface         interfaceHandle,
    ttLqmMonitorFuncPtr     monitorFuncPtr,
    ttUser16Bit             hysteresisMaxFailures,
    ttUser16Bit             hysteresisSamples)
{
    int                 ret;
    ttPppVectPtr        pppVectPtr;

/* If interfaceHandle is NULL, or does not point to a PPP interface, 
   then return TM_EINVAL. */
    ret = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (ret != TM_ENOERROR)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

/* If monitorFuncPtr is NULL, then return TM_EINVAL. */
    if (monitorFuncPtr == (ttLqmMonitorFuncPtr) 0)
    {
        ret = TM_EINVAL;
        goto ExitLqmRegisterMonitor;
    }
    
/* If the pointer to the LQM state vector is NULL, then return 
   TM_EOPNOTSUPP. */
    if (pppVectPtr->pppsLqmVectPtr == TM_LQM_VECT_NULL_PTR)
    {
        ret = TM_EOPNOTSUPP;
        goto ExitLqmRegisterMonitor;
    }
    
/* Store monitorFuncPtr, hysteresisMaxFailures and hysteresisSamples in 
   the LQM state vector. */
    pppVectPtr->pppsLqmVectPtr->monitorFuncPtr = monitorFuncPtr;
    pppVectPtr->pppsLqmVectPtr->hysteresisMaxFailures = hysteresisMaxFailures;
    pppVectPtr->pppsLqmVectPtr->hysteresisSamples = hysteresisSamples;

/* Save the current value of the millisecond tick count (i.e. global 
   variable tvTime) in the LQM state vector (i.e. lastTickCount). This will 
   be used to compute elapsedTimeMsec to pass to the user's link quality 
   monitoring function. */
    tm_kernel_set_critical;
    pppVectPtr->pppsLqmVectPtr->lastTickCount = tvTime;
    tm_kernel_release_critical;

 ExitLqmRegisterMonitor:
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfLqmMonitorLinkQuality
*
* PURPOSE:
*   Call the user-defined link quality monitoring function, if one was
*   registered.
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   reasonCode:
*       reasonCode can take on the values TM_LQM_MONITOR_LQR or 
*       TM_LQM_MONITOR_TIMEOUT, depending on whether the reason for the
*       callback is that a Link-Quality-Report message was received
*       (TM_LQM_MONITOR_LQR), or that the timeout occurred before the
*       solicited/expected Link-Quality-Report message was received
*       (TM_LQM_MONITOR_TIMEOUT).
*
* RETURNS:
*   Nothing.
*
* NOTES:
*   The user-defined link quality monitoring function is called with the
*   device locked, therefore no LQM public API functions may be called
*   from the monitoring function.
*
****************************************************************************/
static void tfLqmMonitorLinkQuality(
    ttPppVectPtr        pppVectPtr,
    int                 reasonCode)
{
    ttLqmMonitorFuncPtr monitorFuncPtr;
    ttLqrCountDeltasPtr countDeltasPtr;
    ttConstLqrCountsPtr countsPtr;
    ttUser32Bit         outLqrs;
    ttUser32Bit         outPackets;
    ttUser32Bit         outOctets;
    unsigned long       timeElapsedMsec;
    ttUser8Bit          linkQuality;

    tm_assert(tfLqmMonitorLinkQuality, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert_is_locked(
        tfLqmMonitorLinkQuality, &(devEntryPtr->devLockEntry));

    if (pppVectPtr->pppsLqmVectPtr->monitorFuncPtr)
    {
        monitorFuncPtr = pppVectPtr->pppsLqmVectPtr->monitorFuncPtr;

        if (reasonCode == TM_LQM_MONITOR_TIMEOUT)
        {
            countDeltasPtr = (ttLqrCountDeltasPtr) 0;
            countsPtr = (ttConstLqrCountsPtr) 0;
        }
        else
        {
            countDeltasPtr = (ttLqrCountDeltasPtr)
                &(pppVectPtr->pppsLqmVectPtr->lqrCountDeltas);
            countsPtr = (ttConstLqrCountsPtr)
                pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr;
        }
        
/* Set timeElapsedMsec to the 32-bit modulo difference of the current
   time (i.e. global variable tvTime) minus the last time that the user's 
   link quality monitoring function was called 
   (i.e. pppVectPtr->pppsLqmVectPtr->lastTickCount). */
        tm_kernel_set_critical;
        timeElapsedMsec = (unsigned long)
            ((tt32Bit) tvTime 
             - (tt32Bit) pppVectPtr->pppsLqmVectPtr->lastTickCount);
        pppVectPtr->pppsLqmVectPtr->lastTickCount = tvTime;
        tm_kernel_release_critical;

        outLqrs = (ttUser32Bit) devEntryPtr->devLqmOutLqrs;
        outPackets = (ttUser32Bit) (
            devEntryPtr->devOutUcastPkts 
            + devEntryPtr->devOutMulticastPkts 
            + devEntryPtr->devOutBroadcastPkts);
        outOctets = (ttUser32Bit) devEntryPtr->devLqmOutOctets;

/* If this is being called because we received a LQR, but we can't compute
   the delta counts because there was no prior LQR received, then we don't
   call the user's link quality monitoring function this time. */
        if ((pppVectPtr->pppsLqmVectPtr->lastRcvdLqrPtr != (ttLqrCountsPtr) 0)
            || (reasonCode == TM_LQM_MONITOR_TIMEOUT))
        {
/* Call the user's link quality monitoring function */
            linkQuality =
                (*monitorFuncPtr)(
                    (ttUserInterface)devEntryPtr,
                    reasonCode,
                    timeElapsedMsec,
                    countDeltasPtr,
                    countsPtr,
                    outLqrs, outPackets, outOctets);
    
/* Compute the cumulative bad link quality counts returned by the user's
   link quality monitoring function within the last hysteresisSamples calls
   to the user's link quality monitoring function. */
            if (pppVectPtr->pppsLqmVectPtr->sampleCount
                >= pppVectPtr->pppsLqmVectPtr->hysteresisSamples)
            {
                pppVectPtr->pppsLqmVectPtr->sampleCount = 0;
                pppVectPtr->pppsLqmVectPtr->failureCount = 0;
            }

            pppVectPtr->pppsLqmVectPtr->failureCount = (tt16Bit)
                (pppVectPtr->pppsLqmVectPtr->failureCount + linkQuality);
            pppVectPtr->pppsLqmVectPtr->sampleCount++;

            if (pppVectPtr->pppsLqmVectPtr->failureCount 
                > pppVectPtr->pppsLqmVectPtr->hysteresisMaxFailures)
            {
                pppVectPtr->pppsLqmVectPtr->sampleCount = 0;
                pppVectPtr->pppsLqmVectPtr->failureCount = 0;

/* If there have been more than hysteresisMaxFailures bad link quality counts
   within the last hysteresisSamples calls to the user's link quality 
   monitoring function, then notify the user (via the PPP callback flag 
   TM_LL_LQM_LINK_BAD) that the link is bad so that they can attempt 
   recovery. */
                tfPppUserNotify(devEntryPtr, TM_LL_LQM_LINK_BAD);
            }
        }
    }

    return;
}

/****************************************************************************
* FUNCTION: tfLqmSendLinkQualityReport
*
* PURPOSE: 
*   The PPP LQM specification (RFC-1989) allows the Link-Quality-Report
*   message to be sent more frequently than the negotiated reporting period,
*   and tfLqmSendLinkQualityReport gives you direct control over when
*   Link-Quality-Report messages are sent. You may want to use
*   tfLqmSendLinkQualityReport if your link quality monitoring function is
*   not being called frequently enough, and you want to get feedback on what
*   the current link quality is.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface to send the Link-Quality-Report message on.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid.
*   TM_ENETDOWN:
*       The PPP interface is not open/connected.
*   TM_EOPNOTSUPP:
*       Could not send Link-Quality-Report message because LQM is disabled
*       on the link (i.e. the peer does not support LQM).
*   TM_ENOBUFS:
*       Could not allocate a buffer for the LQR packet.
*
* NOTES:
*
****************************************************************************/
int tfLqmSendLinkQualityReport(
    ttUserInterface interfaceHandle)
{
    int                 ret;
    ttPppVectPtr        pppVectPtr;

/* If interfaceHandle is NULL, or does not point to a PPP interface, 
   then return TM_EINVAL. */
    ret = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (ret != TM_ENOERROR)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    
    ret = tfLqmSendLqr(pppVectPtr, TM_8BIT_ZERO);

    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfPppSendEchoRequest
*
* PURPOSE: 
*   ttPppSendEchoRequest sends a LCP Echo-Request message, and then later
*   will call the user-defined function (specified by echoReplyFuncPtr) to
*   process received LCP Echo-Reply messages. For each Echo-Request message
*   sent, there should be one Echo-Reply message received containing the
*   same data that was in the Echo-Request (possibly truncated, depending
*   on what was negotiated for TM_LCP_MAX_RECV_UNIT). If you do not want to
*   process received LCP Echo-Reply messages, set echoReplyFuncPtr to
*   TM_PPP_ECHO_REPLY_FUNC_NULL_PTR.
*
*   It is important to note that the user is responsible for matching
*   Echo-Request messages with their associated Echo-Reply messages. No
*   attempt is made in this function to keep track of Echo-Request messages
*   that have been sent for later matching them up with received Echo-Reply
*   messages. However, the echoRequestId parameter is provided to assist the
*   user in performing this matching. The correct usage of this parameter is
*   described in RFC-1661 as follows:
*       "On transmission, the Identifier field MUST be changed whenever the
*       content of the Data field changes, and whenever a valid reply has
*       been received for a previous request. For retransmissions, the
*       Identifier MAY remain unchanged. On reception, the Identifier field
*       of the Echo-Request is copied into the Identifier field of the
*       Echo-Reply packet."
*   The user is responsible for incrementing echoRequestId as appropriate
*   to ensure that the above RFC requirements on the use of the Identifier
*   field are met.
*
*   Since poor link quality can result in no Echo-Reply message being
*   received after an Echo-Request message was sent, ttPppSendEchoRequest
*   can be used to implement some level of link quality monitoring. This
*   is especially useful when PPP LQM is not supported by the peer on the
*   link.
*
*   The function prototype for the function called to process received LCP
*   Echo-Reply messages (specified by echoReplyFuncPtr) is defined as
*   follows:
*
*   int myHandleEchoReply(
*       ttUserInterface interfaceHandle,
*       ttUser8Bit echoRequestId,
*       const char* dataPtr,
*       int dataLen);
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface to send the Echo-Request message on.
*   echoRequestId:
*       A unique ID for the Echo-Request message. This can be used to
*       match Echo-Request messages with their associated Echo-Reply
*       messages.
*   dataPtr:
*       Pointer to the data to send in the Echo-Request message.
*   dataLen:
*       Length of the data (in bytes) to send in the Echo-Request message.
*   echoReplyFuncPtr:
*       Function pointer pointing to a user-defined routine that handles
*       a received LCP Echo-Reply message.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid.
*   TM_ENETDOWN:
*       The PPP interface is not open/connected.
*   TM_EMSGSIZE:
*       The length of the Echo-Request message exceeds the MRU used on the
*       link.
*   TM_ENOBUFS:
*       Could not allocate a buffer for the Echo-Request packet.
*
* NOTES:
*
****************************************************************************/
int tfPppSendEchoRequest(
    ttUserInterface         interfaceHandle,
    ttUser8Bit              echoRequestId,
    const char TM_FAR *     dataPtr,
    int                     dataLen,
    ttEchoReplyFuncPtr      echoReplyFuncPtr)
{
    ttPppVectPtr                pppVectPtr;
    ttPacketPtr                 echoRequestPacketPtr;
    ttPppCpPacketTypePtr        echoRequestPtr;
    ttLcpOptionsPtr             optionPtr;
    tt8BitPtr                   packetDataPtr;
    tt32Bit                     temp32;
    int                         ret;

/* If interfaceHandle is NULL, or does not point to a PPP interface, 
   then return TM_EINVAL. */
    ret = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (ret != TM_ENOERROR)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

/* If PPP interface is not open/connected, then return TM_ENETDOWN. */
    if (!tfPppIsOpen(pppVectPtr))
    {
        ret = TM_ENETDOWN;
        goto ExitPppSendEchoRequest;
    }

    if (devEntryPtr->devMtu
        < (tt16Bit) (TM_PPP_CP_SIZE
                     + sizeof(optionPtr->lcpMagicNumber)
                     + (tt16Bit)dataLen))
    {
        ret = TM_EMSGSIZE;
        goto ExitPppSendEchoRequest;
    }

    echoRequestPacketPtr = tfGetSharedBuffer(
        TM_PPP_HEADER_SIZE, 
        (ttPktLen) (  (ttPktLen)TM_PPP_CP_SIZE 
                    + (ttPktLen)sizeof(optionPtr->lcpMagicNumber) 
                    + (ttPktLen)dataLen),
        TM_16BIT_ZERO);
    if (echoRequestPacketPtr == TM_PACKET_NULL_PTR)
    {
        ret = TM_ENOBUFS;
        goto ExitPppSendEchoRequest;
    }

/* If the user specified a function to handle received Echo-Reply 
   packets: */
/* Store the function pointer in the PPP state vector */
    pppVectPtr->pppsEchoReplyFuncPtr = echoReplyFuncPtr;
    
/* Build the Echo-Request packet using the user-specified parameters. */
    echoRequestPtr = 
        (ttPppCpPacketTypePtr)(echoRequestPacketPtr->pktLinkDataPtr);

/* Populate the LCP header in the packet */
    echoRequestPtr->cpCode = (tt8Bit) TM_PPP_ECHO_REQUEST;
    echoRequestPtr->cpIdentifier = (tt8Bit) echoRequestId;
    echoRequestPtr->cpLength = (tt16Bit)
        htons(TM_PPP_CP_SIZE 
              + sizeof(optionPtr->lcpMagicNumber) 
              + (tt16Bit)dataLen);

/* Populate the magic number in the packet */
    packetDataPtr = ((tt8BitPtr) echoRequestPtr) + TM_PPP_CP_SIZE;
    optionPtr = &(pppVectPtr->pppsLcpState.lcpsLocalGotOptions);
    temp32 = htonl(optionPtr->lcpMagicNumber);
    tm_bcopy(&temp32, packetDataPtr, sizeof(optionPtr->lcpMagicNumber));

/* Populate the user-specified test data in the packet */
    packetDataPtr += sizeof(optionPtr->lcpMagicNumber);
    if (dataLen != 0)
    {
        tm_bcopy(dataPtr, packetDataPtr, dataLen);
    }

/* Send the Echo-Request packet. */
    ret = tfPppDeviceSend(
        pppVectPtr, echoRequestPacketPtr, TM_PPP_LCP_PROTOCOL);

 ExitPppSendEchoRequest:
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfLqmSetLqrTimerPeriod
*
* PURPOSE: 
*   tfLqmSetLqrTimerPeriod can be called to increase the frequency of
*   sending LQRs (i.e. decrease the LQR timer period) when using a LQR
*   timer. This function should be called to send LQRs faster when the link
*   is good outgoing, but very bad incoming, since in that case incoming
*   LQRs will be frequently lost. The LQR timer period cannot be increased
*   to be longer than the negotiated period.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface handle as returned by tfAddInterface.
*   lqrTimerPeriodMsec:
*       Configures how long (in milliseconds) we wait before sending a LQR.
*       This period cannot be longer than the negotiated period for the LQR
*       timer, and cannot be 0.
*
* RETURNS:
*   TM_ENOERROR:
*       Success.
*   TM_EINVAL:
*       The interface handle is invalid, or lqrTimerPeriod is invalid (i.e.
*       was 0, or was longer than the negotiated period).
*   TM_EOPNOTSUPP:
*       No LQR timer is being used locally, or LQM is disabled on the link.
*
* NOTES:
*
****************************************************************************/
int tfLqmSetLqrTimerPeriod(
    ttUserInterface interfaceHandle,
    ttUser32Bit     lqrTimerPeriodMsec)
{
    int                 ret;
    ttPppVectPtr        pppVectPtr;

/* If interfaceHandle is NULL, or does not point to a PPP interface, 
   then return TM_EINVAL. */
    ret = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (ret != TM_ENOERROR)
    {
        return TM_EINVAL;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

/* If lqrTimerPeriod is 0, then return TM_EINVAL. */
    if (lqrTimerPeriodMsec == 0)
    {
        ret = TM_EINVAL;
        goto ExitLqmSetLqrTimerPeriod;
    }

/* If LQM is disabled on the link, then return TM_EOPNOTSUPP. */
    if (!tfLqmIsEnabled(pppVectPtr))
    {
        ret = TM_EOPNOTSUPP;
        goto ExitLqmSetLqrTimerPeriod;
    }

/* If no LQR timer is being used locally, then return TM_EOPNOTSUPP. */
    if (pppVectPtr->pppsLqmVectPtr->negotiatedLqrTimerPeriodMsec
        == (tt32Bit) 0)
    {
        ret = TM_EOPNOTSUPP;
        goto ExitLqmSetLqrTimerPeriod;
    }

    tm_assert(
        tfLqmSetLqrTimerPeriod,
        (pppVectPtr->pppsLqmVectPtr->lqrTimerPeriodMsec != (tt32Bit) 0));

/* If lqrTimerPeriod is greater than 
   pppVectPtr->pppsLqmVectPtr->negotiatedLqrTimerPeriodMsec, then return 
   TM_EINVAL. */
    if (lqrTimerPeriodMsec
        > pppVectPtr->pppsLqmVectPtr->negotiatedLqrTimerPeriodMsec)
    {
        ret = TM_EINVAL;
        goto ExitLqmSetLqrTimerPeriod;
    }

/* Stop the LQR timer. */
    tm_lqm_stop_lqr_timer(pppVectPtr);

/* Store the new LQR timer period in the LQM state vector */
    pppVectPtr->pppsLqmVectPtr->lqrTimerPeriodMsec = lqrTimerPeriodMsec;

/* Start the LQR timer, using the new LQR timer period. */
    tm_lqm_start_lqr_timer(pppVectPtr);

 ExitLqmSetLqrTimerPeriod:
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfLqmGetLocalLqrTimerPeriod
*
* PURPOSE: 
*   tfLqmGetLocalLqrTimerPeriod returns the negotiated period of our LQR
*   timer, or 0 if we aren't using a LQR timer.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface handle as returned by tfAddInterface.
*
* RETURNS:
*   0:
*       Either LQM is disabled on the link, or we do not use a LQR timer.
*   != 0:
*       The negotiated period (in hundredths of a second) of our LQR timer.
*       This will not be the same as the current LQR timer period if you
*       have called tfLqmSetLqrTimerPeriod.to change the LQR timer period.
*
* NOTES:
*
****************************************************************************/
ttUser32Bit tfLqmGetLocalLqrTimerPeriod(
    ttUserInterface interfaceHandle)
{
    ttUser32Bit         ret;
    int                 errorCode;
    ttPppVectPtr        pppVectPtr;

/* initialize */
    ret = (ttUser32Bit) 0;

    errorCode = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (errorCode != TM_ENOERROR)
    {
        return ret;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    
/* If LQM is disabled on the link, then return 0 */
    if (!tfLqmIsEnabled(pppVectPtr))
    {
        goto ExitLqmGetLocalLqrTimerPeriod;
    }
    
/* get the negotiated value of our local LQR timer */
    ret = (ttUser32Bit)
        pppVectPtr->pppsLqmVectPtr->negotiatedLqrTimerPeriodMsec;

 ExitLqmGetLocalLqrTimerPeriod:
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfLqmGetPeerLqrTimerPeriod
*
* PURPOSE: 
*   tfLqmGetPeerLqrTimerPeriod returns the negotiated period of the peer's
*   LQR timer, or 0 if the peer isn't using a LQR timer.
*
* PARAMETERS:
*   interfaceHandle:
*       The PPP interface handle as returned by tfAddInterface.
*
* RETURNS:
*   0:
*       Either LQM is disabled on the link, or the peer does not use a LQR
*       timer.
*   != 0:
*       The negotiated period (in hundredths of a second) of the peer's LQR
*       timer.
*
* NOTES:
*
****************************************************************************/
ttUser32Bit tfLqmGetPeerLqrTimerPeriod(
    ttUserInterface interfaceHandle)
{
    ttUser32Bit         ret;
    int                 errorCode;
    ttPppVectPtr        pppVectPtr;

/* initialize */
    ret = (ttUser32Bit) 0;

    errorCode = tfLqmUserInterfaceToPppVect(interfaceHandle, &pppVectPtr);
    if (errorCode != TM_ENOERROR)
    {
        return ret;
    }

    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    
/* If LQM is disabled on the link, then return 0 */
    if (!tfLqmIsEnabled(pppVectPtr))
    {
        goto ExitLqmGetPeerLqrTimerPeriod;
    }
    
/* get the negotiated value of the peer's LQR timer */
    ret = (ttUser32Bit) pppVectPtr->pppsLqmVectPtr->peerLqrTimerPeriodMsec;

 ExitLqmGetPeerLqrTimerPeriod:
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return ret;
}

/****************************************************************************
* FUNCTION: tfLqmTimerStart
*
* PURPOSE: 
*   starts or restarts a timer
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   timerPtrPtr:
*       Pointer to the LQM state vector member where the pointer to 
*       the timer is stored.
*   timeoutFuncPtr:
*       Pointer to the function which handles a timeout on this timer.
*   timerPeriodMsec:
*       Timer period (in milliseconds).
*
* RETURNS:
*   Nothing.
*
* NOTES:
*   Assumes that the PPP device is already locked by this task.
*
****************************************************************************/
static void tfLqmTimerStart(
    ttPppVectPtr        pppVectPtr,
    ttTimerPtrPtr       timerPtrPtr,
    ttTmCBFuncPtr       timeoutFuncPtr,
    tt32Bit             timerPeriodMsec)
{
    tm_assert(tfLqmTimerStart, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert(tfLqmTimerStart, (timerPtrPtr != ((ttTimerPtrPtr) 0)));
    tm_assert(tfLqmTimerStart, (timeoutFuncPtr != ((ttTmCBFuncPtr) 0)));
    tm_assert_is_locked(tfLqmTimerStart, &(devEntryPtr->devLockEntry));

    if ((*timerPtrPtr) != TM_TMR_NULL_PTR)
    {
/* This timer was already started before. Remove it and re-add it. */
        tm_timer_remove(*timerPtrPtr);
        *timerPtrPtr = TM_TMR_NULL_PTR;
    }
    
    if (timerPeriodMsec)
    {
        *timerPtrPtr = tfTimerAdd(
            timeoutFuncPtr,
            (ttVoidPtr) pppVectPtr,
            timerPeriodMsec,
            0);
    }
    
    return;
}

/****************************************************************************
* FUNCTION: tfLqmTimerStop
*
* PURPOSE: 
*   stops a timer
*
* PARAMETERS:
*   pppVectPtr:
*       Pointer to the PPP state vector.
*   timerPtrPtr:
*       Pointer to the LQM state vector member where the pointer to 
*       the timer is stored.
*
* RETURNS:
*   Nothing.
*
* NOTES:
*   Assumes that the PPP device is already locked by this task.
*
****************************************************************************/
static void tfLqmTimerStop(
    ttPppVectPtr        pppVectPtr,
    ttTimerPtrPtr       timerPtrPtr)
{
    tm_assert(tfLqmTimerStop, (pppVectPtr != TM_PPP_VECT_NULL_PTR));
    tm_assert(tfLqmTimerStop, (timerPtrPtr != ((ttTimerPtrPtr) 0)));
    tm_assert_is_locked(tfLqmTimerStop, &(devEntryPtr->devLockEntry));

    if ((*timerPtrPtr) != TM_TMR_NULL_PTR)
    {
/* This timer is running. Remove it. */
        tm_timer_remove(*timerPtrPtr);
        *timerPtrPtr = TM_TMR_NULL_PTR;
    }
    
    return;
}

#else /* !TM_PPP_LQM */

LINT_UNUSED_HEADER

/* To allow link for builds when TM_PPP_LQM is not defined */
int tvLqmDummy = 0;
#endif /* TM_PPP_LQM */
