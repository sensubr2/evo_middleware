/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Loopback Link Layer & Driver
 *
 * Filename: trloop.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:52  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/*
 * Include
 */

/* ANSI includes */
#include <string.h>

/* General includes */
#include "ucos.h"

/*API includes*/
#include "apitype.h"
#include "apiofs.h"


/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


#define TM_NULL_LINK_LAYER_MTU 1500


ttUserLinkLayer tfInitNullLinkLayer(void);
int tfNullLinkClose(void TM_FAR * interfaceId);
int tfNullLinkSend(ttPacketPtr packetPtr);
int tfNullLinkRecv(void TM_FAR *interfaceId, void TM_FAR *bufferHandle);
int tfNullLinkIoctl(int operation);
int tfNullLinkError(int type);
    
int tfLoopbackDrvSend( ttUserInterface  interfaceHandle,
                       char     TM_FAR  *dataPtr,
                       int              dataLength,
                       int              flag );

int tfLoopbackDrvRecv( ttUserInterface    interfaceHandle,
                       ttCharPtr TM_FAR  *dataPtrPtr,
                       ttIntPtr           dataSizePtr,
                       ttUserBufferPtr    packetPtrPtr );



int tfUseLoopBack (void)
{
    int             errorCode;
    ttUserInterface interfaceHandle;
   
    errorCode = TM_ENOERROR;
    tm_context(tvNullLinkLayerHandle) = tfInitNullLinkLayer();
/* Add the Interface */
    interfaceHandle = tfAddInterface("LOOPBACK",
                                     tm_context(tvNullLinkLayerHandle),
                                     (ttDevOpenCloseFuncPtr)0,
                                     (ttDevOpenCloseFuncPtr)0,
                                     tfLoopbackDrvSend,
/*
 * Dummy tfLoopbackDrvRecv(). Not called since tfRecvInterface() is
 * not called for a loop back device.
 */
                                     tfLoopbackDrvRecv,
                                     (ttDevFreeRecvFuncPtr)0,
                                     (ttDevIoctlFuncPtr)0,
                                     (ttDevGetPhysAddrFuncPtr)0,
                                     &errorCode);
    if (errorCode == TM_ENOERROR)
    {
        tm_context(tvLoopbackDevPtr) = (ttDeviceEntryPtr)interfaceHandle;
/* Config the Interface */    
        tm_ip_copy( tm_const_htonl(TM_UL(0x7F000001)),
                    tm_context(tvLoopbackDevPtr)->devPt2PtPeerIpAddr );
        errorCode = tfConfigInterface(interfaceHandle,
                                      tm_const_htonl(TM_UL(0x7F000001)),
                                      TM_UL(0xFFFFFFFF),
                                      TM_DEV_SCATTER_SEND_ENB,
                                      1501,
                                      0);
       if (errorCode == TM_ENOERROR)
       {
/*
 * Add a reject route to network 127.0.0.0 to reject all outgoing packets to
 * network 127.0.0.0 (except to 127.0.0.1 which is a host route configured
 * above).
 */
            errorCode = tfAddStaticRoute(
                                (ttUserInterface)tm_context(tvLoopbackDevPtr),
                                (ttIpAddress)tm_const_htonl(TM_UL(0x7F000000)),
                                (ttIpAddress)tm_const_htonl(TM_UL(0xFF000000)),
                                (ttIpAddress)tm_const_htonl(TM_UL(0x7F000001)),
                                1 );

#ifdef TM_ERROR_CHECKING 
            if (errorCode != TM_ENOERROR)
            {
                tfKernelError("tfInitLoopBack",
                               "Could not add router reject Loop back entry");
            }
#endif /* TM_ERROR_CHECKING */
        }
#ifdef TM_ERROR_CHECKING 
        else
        {
            tfKernelError("tfInitLoopBack",
                          "Could not configure Loop back interface");
        }
#endif /* TM_ERROR_CHECKING */
    }
#ifdef TM_ERROR_CHECKING 
    else
    {
        tfKernelError("tfInitLoopBack", "Could not add Loop back interface");
    }
#endif /* TM_ERROR_CHECKING */
    return errorCode;
}

ttUserLinkLayer tfUseNullLinkLayer ( void )
{
#ifdef TM_SINGLE_INTERFACE_HOME
    if (tm_context(tvNullLinkLayerHandle) == TM_LINK_NULL_PTR)
    {
        tm_context(tvNullLinkLayerHandle) = tfInitNullLinkLayer();
    }
#endif /* TM_SINGLE_INTERFACE_HOME */

    return tm_context(tvNullLinkLayerHandle);
}

/* 
 * Used to initialize the link layer in the link layer list
 */

ttUserLinkLayer tfInitNullLinkLayer ( void )
{
    ttLinkLayerEntryPtr linkLayerEntryPtr;

/* Search for Loopback Protocol in Link Layer List */
/* Lock the Link Layer list */
    tm_call_lock_wait(&tm_context(tvLinkLayerListLock));
    linkLayerEntryPtr = tm_context(tvLinkLayerListPtr);
/* Check for duplicate */
    while (linkLayerEntryPtr != TM_LINK_NULL_PTR)
    {
        if (tm_strcmp((char TM_FAR *)(linkLayerEntryPtr->lnkNameArray),
                     "LOOPBACK") == TM_STRCMP_EQUAL)
        {
            goto initNullLinkUnlock; /* entry already in */
        }
        linkLayerEntryPtr = linkLayerEntryPtr->lnkNextPtr;
    }
/* if none exists then malloc an entry */
    linkLayerEntryPtr = (ttLinkLayerEntryPtr)
                         tm_kernel_malloc((unsigned)sizeof(ttLinkLayerEntry));
    if (linkLayerEntryPtr == TM_LINK_NULL_PTR)
    {
/* if the malloc fails then return a null pointer */
        goto initNullLinkUnlock;
    }

/*
 * NOTE: Need to make a global for the MTU
 */
    linkLayerEntryPtr->lnkMtu = TM_NULL_LINK_LAYER_MTU;
    linkLayerEntryPtr->lnkOpenFuncPtr = tfLinkOpen;
    linkLayerEntryPtr->lnkCloseFuncPtr = tfNullLinkClose;
    linkLayerEntryPtr->lnkSendFuncPtr = tfNullLinkSend;
    linkLayerEntryPtr->lnkRecvFuncPtr = tfNullLinkRecv;
    linkLayerEntryPtr->lnkIoctlFuncPtr = tfNullLinkIoctl;
    linkLayerEntryPtr->lnkErrorFuncPtr = tfNullLinkError;
    linkLayerEntryPtr->lnkResolveFuncPtr = TM_LL_RESOLVE_FUNC_NULL_PTR;
    linkLayerEntryPtr->lnkMcastFuncPtr = TM_LL_MCAST_FUNC_NULL_PTR;
    linkLayerEntryPtr->lnkSendRequestFuncPtr = (ttLnkSendRequestFuncPtr)0;
    linkLayerEntryPtr->lnkNotifyFuncPtr = TM_LL_NOTIFY_FUNC_NULL_PTR;
    linkLayerEntryPtr->lnkPostFuncPtr = tfDeviceSendOnePacket;
    linkLayerEntryPtr->lnkHeaderLength =0;
    linkLayerEntryPtr->lnkLinkLayerProtocol = (tt8Bit)TM_LINK_LAYER_NULL;
    linkLayerEntryPtr->lnkPhysAddrLen = 0;
    tm_strcpy((char TM_FAR *)(linkLayerEntryPtr->lnkNameArray), "NULL");

/* Stuff it into the table */
    linkLayerEntryPtr->lnkNextPtr = tm_context(tvLinkLayerListPtr);
    tm_context(tvLinkLayerListPtr) = linkLayerEntryPtr;

initNullLinkUnlock:
    tm_call_unlock(&tm_context(tvLinkLayerListLock));
    return((ttUserLinkLayer)linkLayerEntryPtr);    
/* return the link layer pointer */
}
    
/*
 * Close an Loopback Link Layer
 * Does nothing
 */
int tfNullLinkClose ( void TM_FAR *interfaceId )
{
    interfaceId = interfaceId;
    /* Loopback does not need a close */
    return TM_LL_OKAY;
}

/*
 * Send an IP Packet
 */
int tfNullLinkSend ( ttPacketPtr packetPtr )
{
    int retCode;
    
    
    packetPtr = packetPtr;
    retCode = TM_LL_OKAY;
    
    return (retCode);
}

/* 
 * Process an incoming packet
 * We convert from the exposed USER API functions to the
 * Internal form since this is called from the device code
 */
int tfNullLinkRecv ( void TM_FAR *interfaceId, void TM_FAR *bufferHandle )
{
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
/* link layer recv routine */
    ((ttDeviceEntryPtr)interfaceId)->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
    ((ttPacketPtr)bufferHandle)->pktDeviceEntryPtr = 
                                            (ttDeviceEntryPtr)interfaceId;
    tfIpIncomingPacket((ttPacketPtr)bufferHandle);
    return (TM_ENOERROR);
}

int tfNullLinkIoctl ( int operation )
{
    operation = operation;
    return TM_LL_OKAY;
}

int tfNullLinkError ( int type )
{
    type = type;
    return TM_LL_OKAY;
}

int tfLoopbackDrvSend ( ttUserInterface  interfaceHandle,
                        char     TM_FAR  *dataPtr,
                        int              dataLength,
                        int              flag )
{
    ttDeviceEntryPtr devEntryPtr;
    ttPacketPtr      packetPtr;
    int              errorCode;

    errorCode = TM_ENOERROR;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;

/* 
 * Check if there is an existing packet that we are writing into.
 * In scattered send case, we concatenate onto the end of an existing packet
 * buffer when we do the copy. 
 */
#ifdef TM_INDRV_INLINE_SEND_RECV
/* Single packet queue */
    packetPtr = devEntryPtr->devReceiveQueuePtr;
#else /* TM_INDRV_INLINE_SEND_RECV */
/* Multiple packet queue. Check packet at the end of the queue. */
    packetPtr = devEntryPtr->devRcvLastQueuePtr;
#endif /* TM_INDRV_INLINE_SEND_RECV */
/* copy into a single buffer */
    if (    (packetPtr == TM_PACKET_NULL_PTR)
#ifndef TM_INDRV_INLINE_SEND_RECV
         || tm_16bit_bits_not_set( packetPtr->pktUserFlags, 
                                   TM_PKTF_USER_DEV_WRITE )
#endif /* TM_INDRV_INLINE_SEND_RECV */
       )
    {
/* 
 * Either there is no packet currently in the queue, or packet at the
 * end of the queue is ready to be received. 
 */
        packetPtr = tfGetSharedBuffer( 0,
                                       (ttPktLen)TM_NULL_LINK_LAYER_MTU,
                                       TM_16BIT_ZERO );
        if (packetPtr == TM_PACKET_NULL_PTR)
        {
#ifdef TM_SNMP_MIB
            devEntryPtr->devOutDiscards++;
#endif /* TM_SNMP_MIB */
            errorCode = TM_ENOBUFS;
            goto loopbackSendFinish;
        }
/* Queue packet */
#ifndef TM_INDRV_INLINE_SEND_RECV
/* Packet is being written into */
        packetPtr->pktUserFlags |= TM_PKTF_USER_DEV_WRITE;
        packetPtr->pktRecvNextPtr = (ttPacketPtr)0;
        if (devEntryPtr->devReceiveQueuePtr == TM_PACKET_NULL_PTR)
        {
/* Empty queue. */
            devEntryPtr->devReceiveQueuePtr = packetPtr;
            devEntryPtr->devRcvLastQueuePtr = packetPtr;
        }
        else
        {
/* Non Empty queue. Queue at the end of the queue */
            devEntryPtr->devRcvLastQueuePtr->pktRecvNextPtr = packetPtr;
            devEntryPtr->devRcvLastQueuePtr = packetPtr;
        }
#else /* TM_INDRV_INLINE_SEND_RECV */
/* Single packet queue */
        devEntryPtr->devReceiveQueuePtr = packetPtr;
#endif /* TM_INDRV_INLINE_SEND_RECV */
        devEntryPtr->devReceiveDataPtr = packetPtr->pktLinkDataPtr;
        devEntryPtr->devReceiveDataLength = 0;
    }
    tm_bcopy(dataPtr, 
             devEntryPtr->devReceiveDataPtr, 
             tm_packed_byte_count(dataLength));
    devEntryPtr->devReceiveDataPtr += tm_packed_byte_count(dataLength);
    devEntryPtr->devReceiveDataLength = (tt16Bit)
                                       (   devEntryPtr->devReceiveDataLength
                                         + (tt16Bit)dataLength );
    if (flag != TM_USER_BUFFER_MORE)
    {
/* The final segment so send it up */
/*
 * We can inline the tfRecvInterface() function keeping only what we need
 * (if TM_INDRV_INLINE_SEND_RECV is defined), otherwise the user need
 * to call tfRecvInterface().
 */
#ifdef TM_INDRV_INLINE_SEND_RECV
        dataLength = (int)devEntryPtr->devReceiveDataLength;
        packetPtr->pktLinkDataLength = (ttPktLen)dataLength;
        packetPtr->pktChainDataLength = (ttPktLen)dataLength;
#ifdef TM_SNMP_MIB
/* We bypass tfRecvInterface */
        devEntryPtr->devInOctets += (tt32Bit)dataLength;
#endif /* TM_SNMP_MIB */
        devEntryPtr->devReceiveQueuePtr = TM_PACKET_NULL_PTR;
/* Unlock the device send/receive */
        tm_unlock(&(devEntryPtr->devDriverLockEntry));
        errorCode = (*(devEntryPtr->devLinkLayerProtocolPtr->lnkRecvFuncPtr))(
                                               (void TM_FAR *)interfaceHandle,
                                               (void TM_FAR *)packetPtr);
        tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
/* End of in line tfRecvInterface */
#else /* !TM_INDRV_INLINE_SEND_RECV */
        packetPtr->pktLinkDataLength = devEntryPtr->devReceiveDataLength;
        packetPtr->pktUserFlags = TM_PKTF_USER_DEV_OWNS;
/* Notify the Treck stack that we've received a packet */
        tfNotifyInterfaceTask(interfaceHandle, 1, 0, 0UL, 0UL);
#endif /* TM_INDRV_INLINE_SEND_RECV */
        tfSendCompleteInterface( interfaceHandle,
                                 TM_DEV_SEND_COMPLETE_DRIVER );
    }
loopbackSendFinish:
    return errorCode;    
}

/*
 * Loopback Driver Receive function.
 * Never called if TM_INDRV_INLINE_SEND_RECV is defined.
 * Otherwise called from the loop back driver send routine.
 */
int tfLoopbackDrvRecv ( ttUserInterface    interfaceHandle,
                        ttCharPtr TM_FAR  *dataPtrPtr,
                        ttIntPtr           dataSizePtr,
                        ttUserBufferPtr    packetPtrPtr )
{
#ifdef TM_INDRV_INLINE_SEND_RECV
    interfaceHandle = interfaceHandle;
    dataPtrPtr = dataPtrPtr;
    dataSizePtr = dataSizePtr;
    packetPtrPtr = packetPtrPtr;
    return TM_ENOERROR;
#else /* !TM_INDRV_INLINE_SEND_RECV */
    ttDeviceEntryPtr devEntryPtr;
    ttPacketPtr      packetPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check at head of the queue */
    packetPtr = devEntryPtr->devReceiveQueuePtr;
    if (    (packetPtr != TM_PACKET_NULL_PTR) 
         && tm_16bit_bits_not_set(packetPtr->pktFlags,
                                  TM_PKTF_USER_DEV_WRITE) )
/* Packet in the queue, and ready to be received */
    {
/* unlink this packet from the head of the queue of received packets */
        devEntryPtr->devReceiveQueuePtr = 
                devEntryPtr->devReceiveQueuePtr->pktRecvNextPtr;
        if (devEntryPtr->devReceiveQueuePtr == (ttPacketPtr)0)
        {
/* Empty queue */
            devEntryPtr->devRcvLastQueuePtr = (ttPacketPtr)0;
        }
        packetPtr->pktRecvNextPtr = (ttPacketPtr)0;
        *dataSizePtr = (int)packetPtr->pktLinkDataLength;
        *dataPtrPtr = (ttCharPtr)packetPtr->pktLinkDataPtr;
        errorCode = TM_ENOERROR;
    }
    else
    {
        packetPtr = (ttPacketPtr)0;
        errorCode = TM_ENOBUFS;
    }
    *packetPtrPtr = packetPtr;
    return errorCode;
#endif /* TM_INDRV_INLINE_SEND_RECV */
}
