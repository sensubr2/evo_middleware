/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: PING functions
 * Filename: trping.c
 * Author: Odile
 * Date Created: 09/09/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:46  $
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
#include "trglobal.h"

/* Default (in seconds) interval between sending each ping packet */
#define TM_PING_DEFAULT_INTERVAL    1
/* Default PING data length */
#define TM_PING_DEFAULT_DATALENGTH  (tt16Bit) \
                       ((tt16Bit)64 - (tt16Bit)TM_ICMP_MIN_LEN)
/* Maximum ICMP data length */
#define TM_ICMP_MAX_DATALENGTH  (tt16Bit) \
                       ((tt16Bit)0xFFFF - (tt16Bit)TM_IP_MIN_HDR_LEN)

/* Maximum PING data length */
#define TM_PING_MAX_DATALENGTH  (tt16Bit) \
                       (TM_ICMP_MAX_DATALENGTH - (tt16Bit)TM_ICMP_MIN_LEN)

/*
 * Maximum (at any given time) number of packets sent that we check
 * duplicates for.
 */
#define TM_PING_MAX_DUPS_CHK     (8 * 128) /* 1024 */

/*
 * bit number modulo TM_PING_MAX_DUPS_CHK
 * ( between 0 and TM_PING_MAX_DUPS_CHK-1 )
 */
#define tm_bit_modulo(icmpSeqNum) \
                    (tt16Bit)(icmpSeqNum % (tt16Bit)TM_PING_MAX_DUPS_CHK)
/*
 * map bit sequence number modulo TM_PING_MAX_DUPS_CHK to a byte offset in
 * array (yiels an offset value between 0 and TM_PING_MAX_DUPS_CHK/8 -1)
 */
#define tm_bit_to_byte_offset(bit1) \
                             (tt16Bit)(((tt16Bit)(bit1)) >> 3)
/* Bit mask in byte corresponding to a bit value */
#define tm_bit_mask_in_byte(bit1)    \
                (tt8Bit)(1 << (tt8Bit)(((tt16Bit)(bit1)) & 0x07))
/* Clear a bit using bit mask in byte1 */
#define tm_bit_clear(byte1, bitMask) ((tt8Bit) (byte1 & ~((tt8Bit)bitMask)))
/* Set a bit using bit mask in byte1 */
#define tm_bit_set(byte1, bitMask) ((tt8Bit)(byte1 | bitMask))
/* Test a bit using bit mask in byte1 */
#define tm_bit_test(byte1, bitMask) ((tt8Bit)(byte1 & bitMask))

/*
 * Set 8-bit value at an index in a packed buffer.
 */

#ifdef TM_TMS320_C3_C5
#ifdef TM_LINT
LINT_EXPT_U_MACRO(tm_ping_put_char_index)
LINT_SHIFT_L_MACRO(tm_ping_put_char_index)
#endif/* TM_LINT */
#define tm_ping_put_char_index(buffer,index,dataChar)  \
{ \
    (buffer)[tm_packed_byte_count(index+1)-1] &= \
        (~(0xff << ((TM_DSP_ROUND_PTR - \
        (index % TM_DSP_BYTES_PER_WORD)) << 3))); \
    (buffer)[tm_packed_byte_count(index+1)-1] |= \
        ((dataChar) << ((TM_DSP_ROUND_PTR - \
        (index % TM_DSP_BYTES_PER_WORD)) << 3)); \
}

#ifdef TM_LINT
LINT_SHIFT_L_MACRO(tm_ping_get_char_index)
#endif/* TM_LINT */
#define tm_ping_get_char_index(buffer, index) \
    ((((buffer)[tm_packed_byte_count((index)+1)-1]) >> ((TM_DSP_ROUND_PTR - \
        ((index) % TM_DSP_BYTES_PER_WORD)) << 3)) & 0xff)

#else /* !TM_TMS320_C3_C5 */
#define tm_ping_put_char_index(buffer, index, dataChar) \
    ((buffer)[index] = dataChar)

#define tm_ping_get_char_index(buffer, index) \
    (buffer)[index]
#endif /* TM_TMS320_C3_C5 */

/*
 * Ping entry structure (pointed to by pointer in socket entry)
 */
typedef struct  tsPingEntry
{       
/* pointer to send timer structure */
    ttTimerPtr                   pgsTimerPtr;
/* Pointer given by the user to ping receive function call back */
    ttPingCBFuncPtr              pgsUserCBFuncPtr;
/* IP address of host that we are pinging */
    ttIpAddress                  pgsRemoteIpAddress;
/* Statistics info for the user */
    ttPingInfo                   pgsInfo;
/* unique identifier for this ping session */
    int                          pgsSocketDesc;
/* ICMP data length (user data length + ICMP header) */
    unsigned                     pgsIcmpDataLength;
/*
 * packed array indicating if we have received a packet
 * (for detecting duplicates)
 */
    tt8Bit                       pgsRecvd[TM_PING_MAX_DUPS_CHK/8];
} ttPingEntry;

typedef ttPingEntry TM_FAR * ttPingEntryPtr;

/*
 * ICMP header for an ICMP request or reply
 */
#if (defined(TM_TMS320_C3))
typedef struct  tsIcmpPHeader
{       
    unsigned int icmChecksum : 16; /* ICMP checksum */
    unsigned int icmCode     :  8; /* ICMP code field */
    unsigned int icmType     :  8; /* ICMP type field */
    unsigned int icmSeqno    : 16; /* ICMP header request/reply sequence # */
    unsigned int icmIdent    : 16; /* ICMP header request/reply identifier */
} ttIcmpPHeader;
#elif (defined(TM_TMS320_C5))
typedef struct  tsIcmpPHeader
{       
    unsigned int icmType     :8; /* ICMP type field */
    unsigned int icmCode     :8; /* ICMP code field */
    unsigned int icmChecksum;    /* ICMP checksum */
    unsigned int icmIdent;       /* ICMP header request/reply identifier */
    unsigned int icmSeqno;       /* ICMP header request/reply sequence number */
} ttIcmpPHeader; 
#else /* !TM_TMS320_C3_C5 */
typedef struct  tsIcmpPHeader
{       
    tt8Bit  icmType; /* ICMP type field */
    tt8Bit  icmCode; /* ICMP code field */
    tt16Bit icmChecksum; /* ICMP checksum */
    tt16Bit icmIdent; /* ICMP header request/reply identifier */
    tt16Bit icmSeqno; /* ICMP header request/reply sequence number */
} ttIcmpPHeader;
#endif /* TM_TMS320_C3_C5 */

typedef ttIcmpPHeader TM_FAR * ttIcmpPHeaderPtr;

/*
 * Local functions
 */

/* Ping Recv call back function */
void tfPingRecvCB(int socketDescriptor, int flags);
/* Timer thread Ping send function */
void tfPingTimerSendPacket( ttVoidPtr  voidPtr );
/* Ping send function (common between timer thread and user) */
int  tfPingSendPacket( ttSocketEntryPtr  socketEntryPtr );


/*
 * tfPingOpenStart() function description
 * This function opens an ICMP socket, and starts sending PING echo request
 * to a remote host, and start gathering statistics on the connection to
 * the remote host, until tfPingClose() is called.  Once this function
 * returns, statistics can be retrieved at any time with
 * tfPingGetStatistics(). After tfPingClose() is called, the user can no
 * longer have access to the Ping statistics.
 * 1) Check validity of parameters (check for null remote host name pointer,
 *    negative ping interval, datalength too big, and invalid inet address).
 *    If one of the parameters is invalid, set return error code to
 *    TM_SOCKET_ERROR (with associated errorCode of TM_EINVAL). Otherwise, if
 *    pingDataLength parameter or pingInterval parameter had not been set
 *    by the user, use default values.
 * 5) Open a PING ICMP socket with a call to
 *    socket(AF_INET, SOCK_RAW, IPPROTO_ICMP ). If no error, register
 *    a receive socket call back.
 * 6) If no error get associated socket entry pointer, check it out, and
 *    lock it.
 * 7) If no error, allocate a PING entry.
 * 6) If no error occurred, initialize Ping entry fields, store ping entry
 *    pointer in socket entry pointer, call
 *    tfTimerAdd to execute tfPingTimerSendPacket (which sends a single
 *    ICMP ping packet to the remote host) every pingInterval seconds.
 *    Store timer pointer in our ping entry.
 * 8) If no error occurred, send first ICMP echo request.
 * 9) Check in and unlock socket pointer.
 * 9) If any error occured, close PING socket if any had been opened (this
 *    will free any allocated PING entry or timer), store errorCode for
 *    TM_SOCKET_ERROR socket descriptor, (if not done so already).
 * 10) return (pingSocketDesc on success, TM_SOCKET_ERROR on failure).
 *
 * Parameters
 * Parameter         Description
 * remoteHostName    hostname to gather ICMP statistics from (dotted quad
 *                   notation)
 * pingInterval      Interval in seconds at which to retry sending a Ping
 *                   packet (If 0, use default of 1 second)
 * pingDataLength    Length of Ping data. If 0, default to 56 bytes.
 * pingUserCBFuncPtr CB function when packet is received
 *
 * Returns
 * Value            Meaning
 * 0                success
 * TM_SOCKET_ERROR  failure
 *
 * Error can be retrieved with tfGetSocketError(socketDesc)
 *
 * TM_EINVAL    Error in one of the parameters
 * Other        As returned by socket() and tfRegisterSocketCB()
 */
int tfPingOpenStart ( char TM_FAR           *remoteHostName,
                      int                   pingInterval,
                      int                   pingDataLength,
                      ttPingCBFuncPtr       pingUserCBFuncPtr)
{
    ttPingEntryPtr      pingEntryPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttIpAddress         remoteIpAddr;
    int                 pingSocketDesc;
    int                 errorCode;
    int                 retCode;

/* Check on parameters */
    pingEntryPtr = (ttPingEntryPtr)0; /* assume failure */
    pingSocketDesc = TM_SOCKET_ERROR; /* assume failure */
    retCode = TM_SOCKET_ERROR; /* assume failure */
    errorCode = TM_ENOERROR; /* error Code not yet known */
    if (
/* Make sure the user specified a remote host */
            (remoteHostName == (char TM_FAR *)0)
/* Ping interval cannot be negative */
         || (pingInterval < 0)
/* Ping Data length cannot be bigger than TM_PING_MAX_DATALENGTH */
         || ((unsigned)pingDataLength > TM_PING_MAX_DATALENGTH) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
/*
 * Use default values if the user did not set pingDataLength or
 * pingInterval
 */
        if (pingDataLength == 0)
        {
            pingDataLength = TM_PING_DEFAULT_DATALENGTH;
        }
        else
        {
            if ((unsigned)pingDataLength < tm_byte_count(sizeof(tt32Bit)))
            {
                pingDataLength = tm_byte_count(sizeof(tt32Bit));
            }
        }
        if (pingInterval == 0)
        {
            pingInterval = TM_PING_DEFAULT_INTERVAL;
        }
/* Convert to 32-bit IP address */
        remoteIpAddr = inet_aton(remoteHostName);
        if (tm_ip_zero(remoteIpAddr))
        {
            errorCode = TM_EINVAL;
        }
        if (errorCode == TM_ENOERROR)
        {
/* Open an ICMP socket */
            pingSocketDesc = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
            if (pingSocketDesc != TM_SOCKET_ERROR)
            {
/* Register call back function */
                errorCode = tfRegisterSocketCB( pingSocketDesc,
                                                tfPingRecvCB,
                                                  TM_CB_RECV
                                                | TM_CB_SOCKET_ERROR );
                if (errorCode == TM_SOCKET_ERROR)
                {
/* Get errorCode so that we can store it for TM_SOCKET_ERROR */
                     errorCode = tfGetSocketError(pingSocketDesc);
                }
                else
                {
/* Map to socket entry pointer */
                    socketEntryPtr = tfSocketCheckValidLock(pingSocketDesc);
                    if (socketEntryPtr == (ttSocketEntryPtr)0)
                    {
                        errorCode = TM_EBADF;
                    }
                    else
                    {
/* Allocate a Ping entry */
                        pingEntryPtr = (ttPingEntryPtr)tm_get_raw_buffer(
                                                        sizeof(ttPingEntry));
                        if (pingEntryPtr == (ttPingEntryPtr)0)
                        {
                            errorCode = TM_ENOBUFS;
                        }
                        else
                        {
/* Initialize Ping entry, and store in socket entry pointer */
                            tm_bzero(pingEntryPtr, sizeof(ttPingEntry));
                            pingEntryPtr->pgsSocketDesc = pingSocketDesc;
                            pingEntryPtr->pgsIcmpDataLength = (unsigned)
                                ((unsigned)pingDataLength + 
                                tm_byte_count(TM_ICMP_MIN_LEN)); 
                            pingEntryPtr->pgsUserCBFuncPtr =
                                                           pingUserCBFuncPtr;
                            tm_ip_copy( remoteIpAddr,
                                        pingEntryPtr->pgsRemoteIpAddress );
                            socketEntryPtr->socApiEntryPtr = pingEntryPtr;
/*
 * Add timer
 * No possible deadlock since tfTimerAdd use a different lock than
 * tfTimerExecute
 */
                            pingEntryPtr->pgsTimerPtr =
                                tfTimerAdd( tfPingTimerSendPacket,
                                            (ttVoidPtr)pingEntryPtr,
                                            (tt32Bit)pingInterval*TM_UL(1000),
                                            TM_TIM_AUTO);
                            if ( pingEntryPtr->pgsTimerPtr == (ttTimerPtr)0 )
                            {
                                errorCode = TM_ENOBUFS;
                            }
                            else
                            {
/* Send first packet */
                                errorCode = tfPingSendPacket(socketEntryPtr);
                                if (errorCode == TM_ENOERROR)
                                {
/* Success */
                                    retCode = pingSocketDesc;
                                }
                            }
                        }
                        (void)tfSocketReturn( socketEntryPtr,
                                              pingSocketDesc, TM_ENOERROR, 0);
                    }
                }
            }
        }
    }
    if (retCode == TM_SOCKET_ERROR)
    {
/*
 * If we failed, clean up, will close the socket if it has been opened,
 * and free associated pingEntryPtr and timerPtr if any
 */
        if ( pingSocketDesc != TM_SOCKET_ERROR )
        {
            (void)tfPingClose(pingSocketDesc);
        }
        if (errorCode != TM_ENOERROR)
        {
/* Record the socket error for TM_SOCKET_ERROR */
            tfSocketErrorRecord(TM_SOCKET_ERROR, errorCode);
        }
    }
    return retCode;
}


/*
 * tfPingRecvCB function description
 * This function is called whenever a ICMP packet is ready to be received.
 * It then processes the packet, checking to see if it's for one of
 * our user (ie - the ident field matches one ident field in the linked list
 * of ping entry). If it is, then record the time we received this packet,
 * and record all information.
 *
 * Internals
 * 1) If CB if for recv, get packet with tfZeroCopyRecvFrom. Check for error.
 * 2) Get associated socket entry pointer, lock it, and check it out.
 * 3) If successfull, get ping entry pointer, and ping info pointer.
 * 4) If we got a ping entry/info, and we received a packet
 *  4.1) BSD algorithm to check for duplicates:
 *       check if packet is a duplicate, by checking whether the ICMP
 *       sequence number bit is set in the received array. If it is not a
 *       duplicate packet set the bit in the array to indicate that we have
 *       received a packet corresponding to this sequence number.
 *  4.2) Keep track of the number of duplicates, and received packets in the
 *       ping info structure.
 *  4.3) Save tvTime as received time.
 *  4.4) Compute RTT from received time and sent time (in received data).
 *  4.5) Update pgiLastRtt, pgiSumRtt, pgiMaxRtt, pgiMinRtt, pgiAvgRtt in
 *       pgsInfo accordingly.
 * 5) If we got a ping entry/info, and we did not receive a packet, store
 *    socket CB error, or error occured while either receiving a packet in
 *    the Ping info entry.
 * 6) If we got a ping entry/info, save user function call back from ping
 *    entry.
 * 7) check in and unlock socket.
 * 8) Free zero copy buffer using tfFreeSharedBuffer.
 * 9) If the user provided a user function call back, call it, passing
 *    the socket descriptor to let the user know that an incoming
 *    ICMP echo reply came, or that an error occured.
 *
 * Parameters
 * Parameter         Description
 * socketDescriptor  ICMP socket
 * flags             TM_CB_RECV
 */
void tfPingRecvCB (int pingSocketDesc, int flags)
{
    ttPingInfoPtr       pingInfoPtr;
    ttPingEntryPtr      pingEntryPtr;
    ttSocketEntryPtr    socketEntryPtr;
    ttPacketPtr         packetPtr;
    ttCharPtr           bufferPtr;
    ttIcmpPHeaderPtr    icmphPtr;
    ttPingCBFuncPtr     pingUserCBFuncPtr;
    tt32Bit             currentTime;
    tt32Bit             pingTime;
    ttS32Bit            rtTime;
    struct sockaddr_in  fromAddress;
    int                 fromAddressLength;
    int                 bufferLen;
    int                 errorCode;
    tt16Bit             icmpSeqNo;
    tt16Bit             byteOffset;
    tt8Bit              byteValue;
    tt8Bit              bitMask;
    ttSockAddrPtrUnion  tempSockAddr;

    pingUserCBFuncPtr = (ttPingCBFuncPtr)0;
    bufferPtr = (ttCharPtr)0;
    packetPtr = TM_PACKET_NULL_PTR;
    errorCode = TM_ENOERROR;
    if (flags & TM_CB_RECV)
    {
        fromAddressLength = sizeof(fromAddress);
        tempSockAddr.sockInPtr = &fromAddress;
        bufferLen = tfZeroCopyRecvFrom(pingSocketDesc,
                                   (ttUserMessage TM_FAR *)&packetPtr,
                                   (ttCharPtr     TM_FAR *)&bufferPtr,
                                   (int)TM_ICMP_MAX_DATALENGTH,
                                   MSG_DONTWAIT,
                                   tempSockAddr.sockPtr,
                                   &fromAddressLength);
        if (bufferLen == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(pingSocketDesc);
        }
    }
    socketEntryPtr = tfSocketCheckValidLock(pingSocketDesc);
    if (socketEntryPtr != (ttSocketEntryPtr)0)
    {
        pingEntryPtr = (ttPingEntryPtr)socketEntryPtr->socApiEntryPtr;
        if (pingEntryPtr != (ttPingEntryPtr)0)
        {
            pingInfoPtr = &pingEntryPtr->pgsInfo;
            if (bufferPtr != (ttCharPtr)0)
            {
                icmphPtr = (ttIcmpPHeaderPtr)bufferPtr;
                icmpSeqNo = (tt16Bit)icmphPtr->icmSeqno;
/*
 * Byte offset in the array corresponding to icmpSeqNo (modulo
 * TM_PING_MAX_DUPS_CHK)
 */
                byteOffset = tm_bit_to_byte_offset(icmpSeqNo); 
/*
 * Bit mask in the byte corresponding to icmpSeqNo (modulo
 * TM_PING_MAX_DUPS_CHK)
 */
                bitMask = tm_bit_mask_in_byte(icmpSeqNo); 
/* Byte value at byte offset in received array */
                byteValue = (tt8Bit)tm_ping_get_char_index(pingEntryPtr->pgsRecvd, 
                                                   byteOffset);

/* BSD algorithm to check for duplicates: */
                if (tm_bit_test(byteValue, bitMask)) 
                {
                    pingInfoPtr->pgiDuplicated++;
                }
                else
                {
/*
 * Set bit for packet ID being sent, to mark it as already being received
 */
                    tm_ping_put_char_index( pingEntryPtr->pgsRecvd,
                                            byteOffset,
                                            tm_bit_set(byteValue, bitMask) );
                    pingInfoPtr->pgiReceived++;
                }
                pingTime = *((tt32BitPtr)&bufferPtr[TM_ICMP_MIN_LEN]); 
                tm_kernel_set_critical;
                currentTime = tvTime;
                tm_kernel_release_critical;
                rtTime = (ttS32Bit)currentTime - (ttS32Bit)pingTime;
                pingInfoPtr->pgiLastRtt = (ttUser32Bit)rtTime;
                if (   (pingInfoPtr->pgiMinRtt > (ttUser32Bit)rtTime)
                    || (pingInfoPtr->pgiMinRtt == TM_UL(0)) )
                {
                    pingInfoPtr->pgiMinRtt = (ttUser32Bit)rtTime;
                }
                if (pingInfoPtr->pgiMaxRtt < (ttUser32Bit)rtTime)
                {
                    pingInfoPtr->pgiMaxRtt = (ttUser32Bit)rtTime;
                }
                pingInfoPtr->pgiSumRtt += (ttUser32Bit)rtTime;
                pingInfoPtr->pgiAvgRtt =     pingInfoPtr->pgiSumRtt
                                           / (   pingInfoPtr->pgiReceived
                                               + pingInfoPtr->pgiDuplicated);
            }
            else
            {
                if (pingInfoPtr->pgiRecvErrorCode == TM_ENOERROR)
                {
                    if (flags & TM_CB_SOCKET_ERROR)
                    {
                        errorCode = socketEntryPtr->socRecvError;
                    }
                    pingInfoPtr->pgiRecvErrorCode = errorCode;
                }
            }
            if (pingEntryPtr->pgsUserCBFuncPtr != (ttPingCBFuncPtr)0)
            {
                pingUserCBFuncPtr = pingEntryPtr->pgsUserCBFuncPtr;
            }
        }
        (void)tfSocketReturn(socketEntryPtr, pingSocketDesc, TM_ENOERROR, 0);
    }
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
/* Free the zero copy buffer */
        tfFreeSharedBuffer(packetPtr, TM_SOCKET_UNLOCKED);
    }
    if (pingUserCBFuncPtr != (ttPingCBFuncPtr)0)
    {
        (*pingUserCBFuncPtr)(pingSocketDesc);
    }
}


/*
 * tfPingClose Function Description
 * This function stops the ping requests for the passed socket
 * descriptor. The socket is closed, the associated ping Entry structure
 * is deallocated, and the associated timer deleted.
 *
 * Internals
 * 1) Get and lock socket entry pointer associated with pingSocketDesc.
 * 2) if successfull, save ping entry pointer and timer pointer.
 * 3) unlock the socket entry pointer.
 * 4) If there was no error getting the socket entry pointer,
 *    close the socket
 * 5) If timer pointer was non nil, call tfTimerLockedRemove to delete
 *    the timer. (Could not do it while the socket entry was locked)
 * 6) If Ping entry was non null, free the entry. Safe to do so now since
 *    the timer can no longer fire, and hence no longer access the pointer.
 *
 * Parameters
 * Parameter        Description
 * pingSocketDesc   Ping socket descriptor
 *
 * Returns
 * Value            Meaning
 * TM_SOCKET_ERROR  same as tfClose
 * 0                success
 */

int tfPingClose (int pingSocketDesc)
{
    ttSocketEntryPtr socketEntryPtr;
    ttPingEntryPtr   pingEntryPtr;
    ttTimerPtr       timerPtr;
    int              retCode;

    timerPtr = (ttTimerPtr)0;
    pingEntryPtr = (ttPingEntryPtr)0;
    retCode = TM_SOCKET_ERROR;
/*
 * Retrieve socket Entry pointer, to get access to timer and ping entry
 * pointers
 */
    socketEntryPtr = tfSocketCheckValidLock(pingSocketDesc);
    if (socketEntryPtr != (ttSocketEntryPtr)0)
    {
        pingEntryPtr = (ttPingEntryPtr)socketEntryPtr->socApiEntryPtr;
        if (pingEntryPtr != (ttPingEntryPtr)0)
        {
/* Disable timer on it to stop gathering information on it */
            if (pingEntryPtr->pgsTimerPtr != (ttTimerPtr)0)
            {
                timerPtr = pingEntryPtr->pgsTimerPtr;
            }
            socketEntryPtr->socApiEntryPtr = (ttPingEntryPtr)0;
        }
        (void)tfSocketReturn(socketEntryPtr, pingSocketDesc, TM_ENOERROR, 0);
        retCode = tfClose(pingSocketDesc);
/* Clean up */
        if (pingEntryPtr != (ttPingEntryPtr)0)
        {
/* Free Timer and PING entry */
            if (timerPtr != (ttTimerPtr)0)
            {
/*
 * remove the timer (we have unlocked our tvPingLock to prevent
 * deadlock between tvPingLock and tlTimerUpdateLockEntry)
 */
                tfTimerLockedRemove(timerPtr);
            }
            tm_free_raw_buffer((ttRawBufferPtr)pingEntryPtr);
        }
    }
    else
    {
        retCode = tfSocketReturn(socketEntryPtr, pingSocketDesc, TM_EBADF, 0);
    }
    return retCode;
}

/*
 * tfPingGetStatistics Function Description
 * This function returns a pointer to the statistics gathered since
 * previous call to tfPingOpenStart
 *
 * 1) Map socket descriptor to socket pointer, lock and check out.
 * 2) If successfull, copy data from the PingEntry to pingInfoPtr.
 * 3) check in and unlock socket pointer.
 *
 * Parameters
 * Parameter       Description
 * pingSocketDesc  Ping socket descriptor
 * pingInfoPtr     pointer to a structure that will be filled with
 *                 relevant information
 *
 * Returns
 * Value           Meaning
 * 0               success
 * TM_SOCKET_ERROR failure
 *
 * User can retrieve error code by calling tfGetSocketError(pingSocketDesc)
 * TM_EINVAL       bad pingInfoPtr, or no Ping entry
 * Other           socket error
 */
int tfPingGetStatistics ( int           pingSocketDesc,
                          ttPingInfoPtr pingInfoPtr )
{
    ttPingEntryPtr   pingEntryPtr;
    ttSocketEntryPtr socketEntryPtr;
    int              errorCode;
    int              retCode;

    retCode = TM_SOCKET_ERROR; /* assume failure */
/* Lock */
    socketEntryPtr = tfSocketCheckValidLock(pingSocketDesc);
    if (socketEntryPtr != (ttSocketEntryPtr)0)
    {
        errorCode = TM_ENOERROR; /* error Code not yet known */
        pingEntryPtr = (ttPingEntryPtr)socketEntryPtr->socApiEntryPtr;
        if (     (pingEntryPtr == (ttPingEntryPtr)0)
              || (pingInfoPtr == (ttPingInfoPtr)0) )
        {
            errorCode = TM_EINVAL;
        }
        else
        {
            tm_bcopy( &pingEntryPtr->pgsInfo, pingInfoPtr,
                      sizeof(ttPingInfo));
/* Reset error codes in socket Ping info structure */
            pingEntryPtr->pgsInfo.pgiSendErrorCode = TM_ENOERROR;
            pingEntryPtr->pgsInfo.pgiRecvErrorCode = TM_ENOERROR;
            retCode = TM_ENOERROR; /* no error */
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }
/* Unlock, save errorCode */
    return tfSocketReturn( socketEntryPtr, pingSocketDesc, errorCode,
                           retCode );
}



/*
 * Function Description
 * This function is called from the timer execute thread.
 * We lock the Ping, and then call tfPingTimerSendPacket()
 *
 * Internals
 * 1) Map from ping Entry pointer to socket Entry Pointer, and
 *    lock the socket entry.
 * 2) Call tfPingSendPacket if socket entry corresponds to ping entry.
 * 3) If tfPingSendPacket returned an error, store it in the
 *    Ping entry structure.
 * 3) unlock the socket entry
 *
 * Parameters
 * Parameter       Description
 * voidPtr         a pointer to a PING entry
 *
 * Returns
 * Value   Meaning
 * None
 */
void  tfPingTimerSendPacket ( ttVoidPtr  voidPtr )
{
    ttSocketEntryPtr    socketEntryPtr;
    ttPingInfoPtr       pingInfoPtr;
    int                 pingSocketDesc;
    int                 errorCode;

    pingSocketDesc = ((ttPingEntryPtr)voidPtr)->pgsSocketDesc;
    socketEntryPtr = tfSocketCheckValidLock(pingSocketDesc);
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_ENOERROR;
        if ( (socketEntryPtr->socApiEntryPtr == voidPtr) )
        {
            pingInfoPtr = &((ttPingEntryPtr)voidPtr)->pgsInfo;
            errorCode = tfPingSendPacket(socketEntryPtr);
            if (    (errorCode != TM_ENOERROR)
                 && (pingInfoPtr->pgiSendErrorCode == TM_ENOERROR) )
            {
                pingInfoPtr->pgiSendErrorCode = errorCode;
            }
        }
        (void)tfSocketReturn(socketEntryPtr, pingSocketDesc, TM_ENOERROR, 0);
    }
    return;
}

/*
 * Function Description
 * This function is called from either the timer execute thread or from
 * tfPingOpenStart() by the user with the socket entry checked out and
 * locked.
 * We fill an ICMP packet with the appropriate information
 * (including checksum, unique number and timestamp) and then sends it
 * to the remote host.
 *
 * Internals
 * 1) allocate zero copy buffer with tfGetZeroCopyBuffer.
 * 2) If sucessfull:
 *  2.1 BSD algorithm to check for duplicates:
 *      Increase number of transmitted packets. Compute
 *      a unique ICMP seq number modulo TM_PING_MAX_DUPS_CHK, and clear
 *      corresponding bit in TM_PING_MAX_DUPS_CHK bit received array (to
 *      be set upon receiving the echo reply so that we can keep track of
 *     duplicated echo replies).
 * 2.2 Use socket random port for ICMP identification number
 * 2.3 Fill in ICMP header fields, and add a time stamp in the data portion.
 * 2.4 unlock the Ping prior to sending the packet
 * 2.5 Compute checksum using tfPacketChecksum, and set the corresponding
 *     field in the ICMP header.
 * 2.6 Send data using tfZeroCopySendto.
 * 2.7 If error occured, retrieve errorCode
 * 2.8 re-lock the socket entry
 * 3) return errorCode
 *
 * Parameters
 * Parameter       Description
 * voidPtr         a pointer to a PING entry
 *
 * Returns
 * Value      Meaning
 * 0          Success
 * TM_ENOBUFS no buffer
 * Other      as retrieved from failed tfZeroCopySendTo()
 */
int  tfPingSendPacket ( ttSocketEntryPtr  socketEntryPtr )
{
    ttPingEntryPtr      pingEntryPtr;
    ttPingInfoPtr       pingInfoPtr;
    ttIcmpPHeaderPtr    icmphPtr;
    ttPacketPtr         packetPtr;
    tt32Bit             currentTime;
    ttPktLen            icmpDataLength;
    int                 errorCode;
    int                 retCode;
    int                 pingSocketDesc;
    tt16Bit             icmpSeqNo;
    tt16Bit             byteOffset;
auto struct  sockaddr_in addr;
    tt8Bit              byteValue;
    tt8Bit              bitMask;
    ttSockAddrPtrUnion  tempSockAddr;

    errorCode = TM_ENOERROR;
    pingEntryPtr = (ttPingEntryPtr)socketEntryPtr->socApiEntryPtr;
    pingSocketDesc = pingEntryPtr->pgsSocketDesc;
    pingInfoPtr = &pingEntryPtr->pgsInfo;
/* User data + ICMP header length */
    icmpDataLength = (ttPktLen)pingEntryPtr->pgsIcmpDataLength;
/*
 * We first allocate a zero copy ICMP buffer of length corresponding to an
 * ICMP send request (user data + ICMP header length)
 */
    packetPtr = tfGetSharedBuffer( (int)(TM_LL_MAX_SIZE + 
                                              tm_byte_count(TM_IP_MIN_HDR_LEN)),
                                   icmpDataLength,
                                   TM_16BIT_ZERO);
    if (packetPtr == (ttPacketPtr)0)
    {
        errorCode = TM_ENOBUFS;
    }
    else
    {
/* Mark packet as zero copy packet */
        packetPtr->pktUserFlags = TM_PKTF_USER_OWNS;
        icmpSeqNo = (tt16Bit)pingInfoPtr->pgiTransmitted;
        pingInfoPtr->pgiTransmitted++;
/*
 * Limit our ICMP sequence number between 0 and TM_PING_MAX_DUPS_CHK-1,
 * since we only keep track of the last TM_PING_MAX_DUPS_CHK sent PING
 * ICMP echo request at any given time.
 */
        icmpSeqNo = tm_bit_modulo(icmpSeqNo); /* modulo TM_PING_MAX_DUPS_CHK */
        {
/*
 * BSD algorithm to check for duplicates:
 * Each bit in the TM_PING_MAX_DUPS_CHK/8 bytes (or TM_PING_MAX_DUPS_CHK
 * bits) pgsRecvd array correspond to one sequence number being sent
 * (betwen 0, and TM_PING_MAX_DUPS_CHK-1). The bit position
 * in the array is given by the value of the ICMP sequence number.
 * We clear the bit corresponding to icmpSeqNo upon sending an ICMP echo
 * request, it will be set upon receiving the echo reply, so that we can
 * check for duplicates echo replies later on.
 */
/* Byte offset in the array corresponding to icmpSeqNo */
            byteOffset = tm_bit_to_byte_offset(icmpSeqNo); 
/* Bit mask in the byte corresponding to icmpSeqNo */
            bitMask = tm_bit_mask_in_byte(icmpSeqNo); 
/* Byte value at byte offset in received array */
            byteValue = (tt8Bit)tm_ping_get_char_index(pingEntryPtr->pgsRecvd,
                                               byteOffset);

/*
 * Clear bit for packet ID being sent in received array. That bit will be
 * set upon receiving the corresponding echo reply.
 */
            tm_ping_put_char_index( pingEntryPtr->pgsRecvd,
                                    byteOffset,
                                    tm_bit_clear(byteValue, bitMask) );
                                        
        }
        tm_ip_copy( pingEntryPtr->pgsRemoteIpAddress,
                    addr.sin_addr);
        icmphPtr = (ttIcmpPHeaderPtr)packetPtr->pktLinkDataPtr;
/* ICMP identification number (Port) */
        icmphPtr->icmIdent = socketEntryPtr->socOurLayer4Port;

/* Unlock */
        tm_unlock(&(socketEntryPtr->socLockEntry));
/* ICMP type ECHO request */
        icmphPtr->icmType = TM_ICMP_TYPE_ECHO_REQ;
        icmphPtr->icmCode = 0; /* ICPM code 0 */
/*
 * ICMP sequence number (modulo TM_PING_MAX_DUPS_CHK) to check for
 * duplicates
 */
        icmphPtr->icmSeqno = icmpSeqNo;
        tm_kernel_set_critical;
        currentTime = tvTime;
        tm_kernel_release_critical;
        *((tt32BitPtr)&(packetPtr->pktLinkDataPtr[TM_ICMP_MIN_LEN]))
                                                        = currentTime; 
/* Compute the ICMP checksum */
        icmphPtr->icmChecksum = 0;
        icmphPtr->icmChecksum = tfPacketChecksum( packetPtr,
                                                  icmpDataLength);
        addr.sin_family = PF_INET;
        addr.sin_port = 0; /* no ICMP port */
        tempSockAddr.sockInPtr = &addr;
        retCode = tfZeroCopySendTo( pingSocketDesc,
                                      packetPtr,
                                      (int) icmpDataLength,
                                      MSG_DONTWAIT,
                                      tempSockAddr.sockPtr,
                                      sizeof(struct sockaddr_in) );
/* relock */
        tm_lock_wait(&socketEntryPtr->socLockEntry);
        if (retCode == TM_SOCKET_ERROR)
        {
/* Map TM_SOCKET_ERROR to error code */
            errorCode = tfGetSocketError(pingSocketDesc);
        }
    }
    return errorCode;
}
