/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: GHS INDRT interface module
 *
 * Filename: trindrt.c
 * Author: Odile
 * Date Created: 10/23/01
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
#include "trsocket.h"
#include "trmacro.h" /* For LINT_UNUSED_HEADER */
#ifdef TM_USE_INDRT
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


#define INDRT1 1

/*
 * INDRT types.
 */

typedef unsigned char           uint8_t;
typedef unsigned short          uint16_t;
typedef unsigned int            uint32_t;
typedef struct indrt_ether      INDRT_EtherLink;

#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/*TM_LINT*/
struct indrt_ether
{
#if !INDRT1
    struct indrt_packet Packet;
#endif
    uint32_t            HostIP;         /* Host IP address              */
    uint16_t            HostPort;       /* Host UDP port number         */
    uint8_t             HostHw[6];      /* Host Ethernet hardware addr  */
    uint32_t            MyIP;           /* Host IP address              */
    uint8_t             MyHw[6];        /* Host Ethernet hardware addr  */
};
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/*TM_LINT*/

/*
 * Local types.
 */
typedef struct tsIndrt
{
    ttDeviceEntryPtr indrtDevPtr;
    ttPacketPtr      indrtSendPacketPtr;
    tt8BitPtr        indrtSendDataPtr;
    int              indrtSendDataLen;
    int              indrtSent; /* Count packets sent */
    int              indrtSendDelays; /* Count times resources short */
    int              indrtSendErrors; /* Count times driver send failed */
    INDRT_EtherLink  indrtHdrInfo;
} ttIndrt;
typedef ttIndrt TM_FAR * ttIndrtPtr;

/*
 * INDRT prototypes.
 */
extern void     DriverPacketSent(void);
extern void     DriverPacketReceived(uint8_t * dataPtr, int dataLength);
extern int      INDRT_ParseEthernetPacket( uint8_t *        pktPtr,
                                           INDRT_EtherLink *etherPtr,
                                           uint8_t **       dataPtrPtr,
                                           int *            lenPtr);

extern uint8_t * INDRT_BuildEthernetPacket( uint8_t*        bufPtr,
                                            INDRT_EtherLink*etherPtr,
                                            uint8_t*        dataPtr,
                                            int             len);

extern int INDRT_EthernetFrameLength(int len);

/*
 * Local functions.
 */
void DeviceWrite(uint8_t* dataPtr, uint32_t len);

int tfIndrtWrapperSend ( ttUserInterface   interfaceHandle,
                         char TM_FAR     * dataPtr,
                         int               length,
                         int               flag );

/*
 * INDRT interface Functions
 */

/* 
 * tfUseIndrt Function description
 * Called by User. Protected with interface's device lock.
 * . Indicates that INDRT should be used.
 * . User need to designate an INDRT device. 
 * . If user passes a zero interfaceHandle, uses last added interface,
 * . Allocate structure to store all INDRT related variables.
 * . Allocate send packet for INDRT
 * . Add a wrapper function around the device driver send function, so
 *   that INDRT send variables can be updated.
 *  
 * Returns
 * TM_ENOERROR on success
 * TM_EALREADY tfUseIndrt() has already been called on one interface
 * TM_EPERM    tfUseIndrt() has to be called between tfAddInterface(),
 *             and tfOpenInterface(), or tfConfigInterface().
 * TM_ENODEV   if no valid interface 
 * TM_ENOBUF   if no memory to allocate indrt structure, or send packet
 */
int tfUseIndrt(ttUserInterface interfaceHandle)
{
    ttDeviceEntryPtr devEntryPtr;
    ttUserBuffer     bufferPtr;
    ttCharPtr        dataPtr;
    ttIndrtPtr       indrtPtr;
    int              errorCode;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check interfaceHandle is valid. Default to last added interface */
    if (devEntryPtr == (ttDeviceEntryPtr)0)
    {
        tm_call_lock_wait(&tm_context(tvDeviceListLock));
        devEntryPtr = tm_context(tvDeviceList);
        tm_call_unlock(&tm_context(tvDeviceListLock));
    }
    errorCode = tfValidInterface((ttDeviceEntryPtr)interfaceHandle);
    if (errorCode== TM_ENOERROR)
    {
/*
 * Allocate ttIndrt structure.  Initialize tvIndrtPtr to point to
 * new structure
 */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        if (tvIndrtPtr == (ttVoidPtr)0)
        {
/*
 * Lock device driver lock. OK to keep the device lock, since we never lock
 * the device lock after locking the device driver lock
 */            
            tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
            if (    tm_16bit_one_bit_set( devEntryPtr->devFlag,
                                          TM_DEV_OPENED)
                 || tm_ll_is_pt2pt(devEntryPtr) )
            {
/* 
 * tfUseIndrt() only allowed between tfAddInterface and tfConfigInterface(),
 * tfOpenInterface(), and only allowed on a non point to point interface.
 */
                errorCode = TM_EPERM;
            }
            else
            {
                errorCode = TM_ENOBUFS; /* assume failure */
                indrtPtr = (ttIndrtPtr)tm_kernel_malloc(sizeof(ttIndrt));
                if (indrtPtr != (ttIndrtPtr)0)
                {
/*  
 * Allocate send packet.  
 * Initialize indrtSendPacketPtr 
 */
                    dataPtr = tfGetEthernetBuffer(&bufferPtr);
                    if (dataPtr != (ttCharPtr)0)
                    {
                        errorCode = TM_ENOERROR;
                        indrtPtr->indrtSendPacketPtr = (ttPacketPtr)bufferPtr;
/* Add INDRT wrapper around device driver send function */
                        if (    devEntryPtr->devSavedSendFuncPtr
                             != (ttDevSendFuncPtr)0 )
                        {
/* User uses a transmit queue. Make INDRT bypass the transmit queue. */
                            devEntryPtr->devIndrtSendFuncPtr =
                                            devEntryPtr->devSavedSendFuncPtr;
                            devEntryPtr->devSavedSendFuncPtr = 
                                                            tfIndrtWrapperSend;
                        }
                        else
                        {
                            devEntryPtr->devIndrtSendFuncPtr =
                                            devEntryPtr->devSendFuncPtr;
                            devEntryPtr->devSendFuncPtr = tfIndrtWrapperSend;
                        }
                        indrtPtr->indrtDevPtr = devEntryPtr;
                        tm_kernel_set_critical;
                        tvIndrtPtr = (ttVoidPtr)indrtPtr;
                        tm_kernel_release_critical;
                    }
                    else
                    {
                        tm_kernel_free(indrtPtr);
                    }
                }
            }
            tm_call_unlock(&(devEntryPtr->devDriverLockEntry));
        }
        else
        {
            errorCode = TM_EALREADY;
        }
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return errorCode;
}

/*
 * DeviceWrite function description.
 * Function called by INDRT, when INDRT needs to send a packet.
 * . Cannot send if stack is in the process of transmitting a packet
 * . Increase devOutstandingSends, && devOutstandingSendsIsr counts
 * . Save devOutstandingSends into devIndrtPos
 * . Save devOutstandingSendsIsr into devIndrtPosIsr
 * . If the driver fails to send the packet, save the INDRT buffer
 *   pointer and data length, so that packet can be retransmitted later,
 *   when a send complete ISR occurs.
 * Parameters
 * Value    Meaning
 * dataPtr  Pointer to data.
 * len      Length of data to send.
 */
void DeviceWrite(uint8_t* dataPtr, uint32_t len)
{
    tt8BitPtr        framePtr;
    ttDeviceEntryPtr devEntryPtr;
    ttIndrtPtr       indrtPtr;
    int              frameSize;
    int              errorCode;
    
    if (tvIndrtPtr != (ttVoidPtr)0)
    {
        indrtPtr = (ttIndrtPtr)tvIndrtPtr;
#ifdef TM_ERROR_CHECKING
        if (indrtPtr->indrtSendDataPtr != (tt8BitPtr)0)
        {
            tfKernelError("DeviceWrite", "INDRT call before XMIT Done ISR");
        }
#endif /* TM_ERROR_CHECKING */
/* INDRT computes frame length including the Ethernet header */
        frameSize = INDRT_EthernetFrameLength((ttS32Bit)len);
        framePtr = (tt8BitPtr)indrtPtr->indrtSendPacketPtr->pktLinkDataPtr;
        devEntryPtr = indrtPtr->indrtDevPtr;
/* Check device driver transmit status. */
        if (devEntryPtr->devTransmitting != 0)
/* Stack transmitting? Try again later*/
        {
            indrtPtr->indrtSendDelays++; /* Count times resources short */
/* Save INDRT dataPtr, and length */
            indrtPtr->indrtSendDataPtr = dataPtr;
            indrtPtr->indrtSendDataLen = (int)len;
        }
        else
        {

            indrtPtr->indrtSent++; /* Count packets sent */
/* INDRT build Ethernet header and copy data into framePtr */
            (void)INDRT_BuildEthernetPacket( framePtr,
                                       &indrtPtr->indrtHdrInfo, 
                                       dataPtr,
                                       (ttS32Bit)len);
/* How many packets sent without a transmit done interrupt */
            devEntryPtr->devOutstandingSendsIsr++;
/* How many calls to tfSendCompleteInterface */
            devEntryPtr->devOutstandingSends++;
/* Position of the INDRT packet in that send queue */
            devEntryPtr->devIndrtPosSendsIsr = devEntryPtr->devOutstandingSendsIsr;
            devEntryPtr->devIndrtPosSends = devEntryPtr->devOutstandingSends;
            indrtPtr->indrtSendDataPtr = (tt8BitPtr)0;
            indrtPtr->indrtSendDataLen = 0;
/*
 * Do not use the INDRT wrapper, call driver send function directly.
 */
            errorCode = (*(devEntryPtr->devIndrtSendFuncPtr))(
                               (ttUserInterface)devEntryPtr,
                               (char TM_FAR *)framePtr,
                               frameSize,
                               TM_USER_BUFFER_LAST | TM_USER_BUFFER_INDRT);
            if (errorCode != TM_ENOERROR)
            {
                indrtPtr->indrtSendErrors++; /* Count times driver send failed */
/* How many packets sent without a transmit done interrupt */
                devEntryPtr->devOutstandingSendsIsr--;
/* How many calls to tfSendCompleteInterface */
                devEntryPtr->devOutstandingSends--;
/* Position of the INDRT packet in that send queue */
                devEntryPtr->devIndrtPosSendsIsr = 0;
                devEntryPtr->devIndrtPosSends = 0;
/* Retry later */
                indrtPtr->indrtSendDataPtr = dataPtr;
                indrtPtr->indrtSendDataLen = (int)len;
            }
        }
    }
}

/*
 * tfIndrtSentIsr function description
 * Called from device driver transmit done interrupt ISR
 * with the number of packets transmitted, either directly if the
 * user does not call tfNotifyInterfaceIsr() for transmit done packets,
 * or called from tfNotifyInterfaceIsr() otherwise.
 * 1. If there is an outstanding INDRT packet, try and send it now
 *    by calling DeviceWrite().
 * 2. Otherwise just update the send queue counters. If the send queue
 *    counter indicates that the INDRT packet has been transmitted, let
 *    INDRT know about it by calling DriverPacketSent().
 * Parameters
 * Value            Meaning
 * devEntryPtr      Pointer to INDRT interface
 * sentPacketCount  Number of packets that the transmit done interrupt signal.
 * Return
 * 1                The notification included an INDRT packet.
 * 0                Notification did not include an INDRT packet.
 */
int tfIndrtSentIsr(ttUserInterface interfaceHandle, int sentPacketCount)
{
    ttDeviceEntryPtr devEntryPtr;
    tt8BitPtr        dataPtr;
    ttIndrtPtr       indrtPtr;
    int              dataLen;
    int              indrtPacket;
    
    indrtPacket = 0;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    indrtPtr = (ttIndrtPtr)tvIndrtPtr;
    if ((indrtPtr != (ttIndrtPtr)0) && (devEntryPtr == indrtPtr->indrtDevPtr))
    {
        if (indrtPtr->indrtSendDataPtr != (tt8BitPtr)0)
/* If INDRT could not send previously try here */
        {
#ifdef TM_ERROR_CHECKING
           if (devEntryPtr->devOutstandingSendsIsr < sentPacketCount)
           {
               tfKernelError("tfIndrtSentIsr", "Too many send complete ISRs\n");
           }
#endif /* TM_ERROR_CHECKING */
           devEntryPtr->devOutstandingSendsIsr -= sentPacketCount;
           dataPtr = indrtPtr->indrtSendDataPtr;
           dataLen = indrtPtr->indrtSendDataLen;
           indrtPtr->indrtSendDataPtr = (tt8BitPtr)0;
           indrtPtr->indrtSendDataLen = 0;
           DeviceWrite(dataPtr, (uint32_t)dataLen);
        }    
        else
        {
            while (    sentPacketCount != 0 
                    && devEntryPtr->devOutstandingSendsIsr != 0)
            {
                sentPacketCount--;
                devEntryPtr->devOutstandingSendsIsr--;
                if (devEntryPtr->devIndrtPosSendsIsr != 0)
                {
/* decrease devIndrtPosSendsIsr  */
                    devEntryPtr->devIndrtPosSendsIsr--;
                    if (devEntryPtr->devIndrtPosSendsIsr == 0)
                    {
/* if devIndrtPos is zero then signal to Indrt that packet has been sent. */
                        DriverPacketSent();
                        indrtPacket++;
                    }
                }
            }
        }
    }
    return indrtPacket;
}
    

/*
 * tfIndrtRecvIsr function description:
 * Function called from recv ISR to check whether a received packet
 * is an INDRT packet, and to pass it to INDRT in that case.
 * Parameters:
 * interfaceHandle Interface handle.
 * bufDataPtr      Pointer to received data
 * bufLength       length of data
 * Return
 * 1        packet was an INDRT packet and was processed by INDRT.
 * 0        packet was not an INDRT packet.
 */
int tfIndrtRecvIsr ( ttUserInterface interfaceHandle,
                     char  TM_FAR *  bufDataPtr,
                     int             stackBuffer )
{
    ttDeviceEntryPtr    devEntryPtr;
    ttIndrtPtr          indrtPtr;
    int                 indrtPacket;
    uint8_t          *  dataPtr;
    int                 dataLength;

    indrtPacket = 0; /* assume current packet is not INDRT */
    indrtPtr = (ttIndrtPtr)tvIndrtPtr;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Call INDRT function that parses raw packets */
    if ((indrtPtr != (ttIndrtPtr)0) && (devEntryPtr == indrtPtr->indrtDevPtr))
    {
/* Number of packets received from the ISR, but not processed yet */
        if (stackBuffer != 0)
        {
            devEntryPtr->devRecvIsrCount++;
        }
/*
 * INDRT parse Ethernet packet function:
 * Returns 0 if it is not an INDRT packet 
 * Returns 1 otherwise. If it recognizes the packet it will move
 * the *dataPtr to *bufDataPtr+42,
 */
        indrtPacket = INDRT_ParseEthernetPacket( (uint8_t *)bufDataPtr,
                                                 &indrtPtr->indrtHdrInfo,
                                                 &dataPtr,
                                                 &dataLength);
/* if INDRT function recognized this packet as an INDRT packet */
        if (indrtPacket)
        {
/*
 * Remember where the INDRT packet is in the queue of packets to be
 * processed
 */
            if (stackBuffer != 0)
            {
                devEntryPtr->devIndrtPosRecvIsr = devEntryPtr->devRecvIsrCount;
            }
/* call INDRT, pass dataPtr and dataLength */
            DriverPacketReceived(dataPtr, dataLength);
        }
    }
/* Tell caller whether this packet has been processed by INDRT */
    return indrtPacket;
}

/*
 * tfIndrtWrapperSend function description
 * Called from Turbo Treck stack, when device driver send function need
 * to be called.
 * Update INDRT send variables, so that we know INDRT packet position
 * in the send queue.
 * Call driver send function.
 * Parameters:
 * interfaceHandle  Interface handle.
 * dataPtr          Pointer to data to send
 * dataLength       Length of data
 * flag             TM_USER_BUFFER_MORE, or TM_USER_BUFFER_LAST
 * Return
 * TM_ENOERROR      device driver send function success
 * !=0              error as returned by device driver send
 */
int tfIndrtWrapperSend ( ttUserInterface   interfaceHandle,
                         char TM_FAR     * dataPtr,
                         int               dataLength,
                         int               flag )
{
    ttDeviceEntryPtr  devEntryPtr;
    int               errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Need critical section, since fields can be modified during ISR */
    tm_kernel_set_critical;
/* Prevent the INDRT from transmitting, while sending a packet */
    if (devEntryPtr->devTransmitting == 0)
    {
        devEntryPtr->devTransmitting = 1;
    }
    if (flag == TM_USER_BUFFER_LAST)
/* Last buffer, and not INDRT buffer */
    {
/* How many packets sent without tfSendCompleteInterface() call. */
        devEntryPtr->devOutstandingSends++;
/* How many packets sent without a transmit done interrupt. */
        devEntryPtr->devOutstandingSendsIsr++;
    }
    tm_kernel_release_critical;
/* Call the device driver send function */
    errorCode = (*(devEntryPtr->devIndrtSendFuncPtr))(interfaceHandle,
                                                      dataPtr,
                                                      dataLength,
                                                      flag);
/* Give access to the device driver send to the INDRT */
    if (flag == TM_USER_BUFFER_LAST)
/* Last buffer and not INDRT */
    {
        tm_kernel_set_critical;
        if (errorCode != TM_ENOERROR)
/* Send failed. Packet will be dequeued upon return */
        {
/* How many packets sent without tfSendCompleteInterface() call. */
            devEntryPtr->devOutstandingSends--;
/* How many packets sent without a transmit done interrupt. */
            devEntryPtr->devOutstandingSendsIsr--;
        }
        devEntryPtr->devTransmitting = 0;
        tm_kernel_release_critical;
    }
    return errorCode;
}

#else /* !TM_USE_INDRT */
#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/*TM_LINT*/
/* To allow link for builds when TM_USE_RAW_SOCKET is not defined */
int tvIndrtDummy = 0;
#endif /* TM_USE_INDRT */
