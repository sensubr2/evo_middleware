/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 20002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Generic Device Send and Incoming routines
 *
 * Filename: trdevice.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   May 20 2003 11:03:54  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */


/*
 * Include
 */

/* ANSI includes */
#include <string.h>

/* HDI includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

extern void SetExtendedError(UBYTE, UBYTE);

/* Define unreferenced macro compile option for PC-LINT */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_DATA_WAITING)
LINT_UNREF_MACRO(TM_DATA_UNAVAILABLE)
#endif/* TM_LINT */

/* #define TM_STRCMP_EQUAL   0 */ /* Defined in trsocket.h */
/* #define TM_STRCMP_LESS   -1 */ /* Defined in trsocket.h */
/* #define TM_STRCMP_GREATER 1 */ /* Defined in trsocket.h */
#define TM_DATA_WAITING     1
#define TM_DATA_UNAVAILABLE 0

/*
 * Local macros
 */

#ifdef TM_TMS320_C3_C5
/*
 * If first time through, must deal with ethernet header
 * copy enet header + data
 */
#define tm_pack_data_length( dataLength, lnkPacketPtr, oldPacketPtr, devPtr ) \
{                                                                     \
    if ( (lnkPacketPtr == oldPacketPtr) &&                            \
         (tm_ll_is_enet(devPtr)) )                                    \
    {                                                                 \
        dataLength -= TM_ETHER_HEADER_SIZE;                           \
        dataLength  =   tm_packed_byte_count(dataLength)              \
                      + TM_ETHER_HEADER_SIZE;                         \
    }                                                                 \
    else                                                              \
    {                                                                 \
        dataLength = tm_packed_byte_count(dataLength);                \
    }                                                                 \
}
#else /* !TM_TMS320_C3_C5 */
/* Do nothing macro */
#define tm_pack_data_length( dataLength, lnkPacketPtr, oldPacketPtr, devPtr ) 
#endif /* TM_TMS320_C3_C5 */

/*
 * Local functions
 */
static int tfCheckSetNetmask(ttDeviceEntryPtr devEntryPtr,
                             unsigned char    mHomeIndex);

/* 
 * Free a Turbo Treck device buffer, or user owned device driver buffer 
 * Called from tfRecvInterface(), when an 
 * error occurs, to release the device driver buffers.
 */
static void tfFreeDrvRecvBuffer( ttDeviceEntryPtr devEntryPtr,
                                 ttPacketPtr      packetPtr,
                                 char    TM_FAR * dataPtr );
#ifdef TM_USE_DRV_ONE_SCAT_SEND

static void tfSendCompletePacketsInterfaceUnlock( 
                                    ttDeviceEntryPtr devEntryPtr,
                                    int              sendCompltPacketCount );
#endif
/*
 * Add an Interface
 */
ttUserInterface tfAddInterface (
                const char TM_FAR     * namePtr,
                ttUserLinkLayer         linkLayerHandle,
                ttDevOpenCloseFuncPtr   drvOpenFuncPtr,
                ttDevOpenCloseFuncPtr   drvCloseFuncPtr,
                ttDevSendFuncPtr        drvSendFuncPtr,
                ttDevRecvFuncPtr        drvRecvFuncPtr,
                ttDevFreeRecvFuncPtr    drvFreeRecvFuncPtr,
                ttDevIoctlFuncPtr       drvIoctlFuncPtr,
                ttDevGetPhysAddrFuncPtr drvGetPhysAddrFuncPtr,
                int  TM_FAR           * drvAddErrorPtr)
{
/* check the parameters */
    const char TM_FAR * charPtr;
    ttDeviceEntryPtr    listdevEntryPtr;
    ttDeviceEntryPtr    devEntryPtr;
    unsigned int        allocSize;
    int                 len;
    int                 errorCode;
    int                 maxUserDhcpEntries;
    tt8Bit              linkLayerProtocol;
    
    devEntryPtr = TM_DEV_NULL_PTR;
    if (    (namePtr == (char TM_FAR *)0)
         || (drvAddErrorPtr == (int TM_FAR *)0) )
    {
        errorCode = TM_EINVAL;
        goto addInterfaceFinish;
    }
/*
 * Check that linkLayerHandle point to a valid link layer entry
 */
    errorCode = tfValidLinkLayer((ttLinkLayerEntryPtr)linkLayerHandle);
    if (errorCode != TM_ENOERROR)
    {
        goto addInterfaceFinish;
    }
    linkLayerProtocol = 
            ((ttLinkLayerEntryPtr)linkLayerHandle)->lnkLinkLayerProtocol;
/*
 * Check that send, recv function pointers are non null. Also check
 * that GetPhysAddr function pointer is non null for an Ethernet
 * interface.
 */
    if (    (    ( drvGetPhysAddrFuncPtr == (ttDevGetPhysAddrFuncPtr)0 )
              && ( linkLayerProtocol == TM_LINK_LAYER_ETHERNET ) ) 
         || (    (drvSendFuncPtr == (ttDevSendFuncPtr)0)
#ifdef TM_USE_DRV_ONE_SCAT_SEND
              && ((linkLayerProtocol) & TM_LINK_PT2PT_MASK)
#endif /* TM_USE_DRV_ONE_SCAT_SEND */
            )
         || (    (drvRecvFuncPtr == (ttDevRecvFuncPtr)0 )
#ifdef TM_USE_DRV_SCAT_RECV
              && ((linkLayerProtocol) & TM_LINK_PT2PT_MASK)
#endif /* TM_USE_DRV_SCAT_RECV */
            )
       )
    {
        errorCode = TM_EINVAL;
        goto addInterfaceFinish;
    }
/*
 * Check that namePtr length is no bigger than TM_MAX_DEVICE_NAME, and is
 * zero terminated
 */
    len = 0;
    charPtr = namePtr;
    while ((*charPtr++ != (char)0) && (len < TM_MAX_DEVICE_NAME))
    {
        len++;
    }
    if ( (len == 0) || (len >= TM_MAX_DEVICE_NAME) )
    {
        errorCode = TM_EINVAL;
        goto addInterfaceFinish;
    }
/* Lock the device list */
    tm_call_lock_wait(&tm_context(tvDeviceListLock));
    listdevEntryPtr = tm_context(tvDeviceList);
/* Check for duplicate */
#ifdef TM_SINGLE_INTERFACE_HOME
    if (listdevEntryPtr != TM_DEV_NULL_PTR)
    {
        errorCode = TM_EALREADY;
        goto addInterfaceUnlock;
    }
#else /* TM_SINGLE_INTERFACE_HOME */
    while (listdevEntryPtr != TM_DEV_NULL_PTR)
    {
        if (    tm_strcmp( (char TM_FAR *)(listdevEntryPtr->devNameArray),
                          namePtr)
             == TM_STRCMP_EQUAL )
        {
            errorCode = TM_EALREADY;
            goto addInterfaceUnlock;
        }
        listdevEntryPtr = listdevEntryPtr->devNextDeviceEntry;
    }
#endif /* TM_SINGLE_INTERFACE_HOME */
/* If interface does not exist then malloc an entry */
    maxUserDhcpEntries = (int)tm_context(tvMaxUserDhcpEntries);
    if (maxUserDhcpEntries > 0)
    {
        allocSize = (unsigned int)sizeof(ttDeviceEntry)
                    + ((unsigned int)sizeof(ttBtEntryPtr))
                    * ((unsigned int)maxUserDhcpEntries );
    }
    else
    {
        allocSize = (unsigned int)sizeof(ttDeviceEntry);
    }
    devEntryPtr = (ttDeviceEntryPtr)tm_kernel_malloc(allocSize);
    if (devEntryPtr == TM_DEV_NULL_PTR)
    {
/* if the malloc fails then return an error */
        errorCode = TM_ENOBUFS;
        goto addInterfaceUnlock;
    }
    tm_bzero((ttVoidPtr)devEntryPtr, allocSize);
/* Fill in the device entry */
    tm_strcpy((char TM_FAR *)(devEntryPtr->devNameArray), namePtr);
/* Initialize link layer fields */
    devEntryPtr->devLinkLayerProtocolPtr =
                                (ttLinkLayerEntryPtr)linkLayerHandle;
    devEntryPtr->devLinkLayerProtocol = linkLayerProtocol;
    devEntryPtr->devLinkHeaderLength =
                ((ttLinkLayerEntryPtr)linkLayerHandle)->lnkHeaderLength;
    devEntryPtr->devOpenFuncPtr = drvOpenFuncPtr;
    devEntryPtr->devCloseFuncPtr = drvCloseFuncPtr;
    devEntryPtr->devSendFuncPtr = drvSendFuncPtr;
    devEntryPtr->devRecvFuncPtr = drvRecvFuncPtr;
    devEntryPtr->devFreeRecvFuncPtr = drvFreeRecvFuncPtr;
    devEntryPtr->devIoctlFuncPtr = drvIoctlFuncPtr;
    devEntryPtr->devGetPhysAddrFuncPtr = drvGetPhysAddrFuncPtr;
    devEntryPtr->devMtu = ((ttLinkLayerEntryPtr)linkLayerHandle)->lnkMtu;
    devEntryPtr->devBootFuncPtr = (ttDevBootFuncPtr)0;
    devEntryPtr->devBootRecvFuncPtr = (ttDevBootRecvFuncPtr)0;
    devEntryPtr->devNotifyFuncPtr = (ttDevNotifyFuncPtr)0;

/* Initialize DHCP/BOOTP options */
    devEntryPtr->devBtInitTimeoutIntv = TM_BOOT_INIT_TIMEOUT;
    devEntryPtr->devBtMaxRetries = TM_BOOT_RETRIES;

/* Initialize dialer fields (disabled) */
    devEntryPtr->devDialerEntryPtr = TM_DIALER_ENTRY_NULL_PTR;

    if ( maxUserDhcpEntries > 0 )
    {
/* Maximum user DHCP entries is non zero */
        devEntryPtr->devBtUserEntryTablePtr = (ttBtEntryPtrPtr)
                                        (   (ttCharPtr)devEntryPtr
                                          + (unsigned)sizeof(ttDeviceEntry) );
        devEntryPtr->devBtUserMaxEntries = (tt8Bit)maxUserDhcpEntries;
    }

/* 
 * Enforce this amount of data to be contiguous at the beginning of a 
 * device driver scattered recv buffer.
 */
    devEntryPtr->devRecvContiguousHdrLength = TM_DEV_DEF_RECV_CONT_HDR_LENGTH;

/* Put it into the device list */
    devEntryPtr->devNextDeviceEntry = tm_context(tvDeviceList);
    tm_context(tvDeviceList) = devEntryPtr;
/* Increase number of added interfaces */
    tm_context(tvAddedInterfaces)++;
/* Interface number (used for SNMP) */
    devEntryPtr->devIndex = ((int)tm_context(tvAddedInterfaces) & 0xFF);
/*
 * Create the receive event. Only created if TM_TASK_RECV is defined and if
 * either TM_TRECK_PREMPTIVE_KERNEL, or TM_TRECK_NON_PREEMPTIVE_KERNEL is
 * defined.
 */
    tm_kernel_create_recv_event((&(devEntryPtr->devRecvEvent.eventUnion)));
/*
 * Create the sent event. Only created if TM_TASK_SENT is defined and if
 * either TM_TRECK_PREMPTIVE_KERNEL, or TM_TRECK_NON_PREEMPTIVE_KERNEL is
 * defined.
 */
    tm_kernel_create_sent_event((&(devEntryPtr->devSentEvent.eventUnion)));
/*
 * Create the Transmit event. Only created if TM_TASK_XMIT is defined and if
 * either TM_TRECK_PREMPTIVE_KERNEL, or TM_TRECK_NON_PREEMPTIVE_KERNEL is
 * defined.
 */
    tm_kernel_create_xmit_event((&(devEntryPtr->devXmitEvent.eventUnion)));
addInterfaceUnlock:
/* unlock the device list */
    tm_call_unlock(&tm_context(tvDeviceListLock));
addInterfaceFinish:
/* return the device pointer */
    if (drvAddErrorPtr != (int TM_FAR *)0)
    {
        *drvAddErrorPtr = errorCode;
    }
    return (ttUserInterface)devEntryPtr;
}

#ifdef ENABLE_DYNAMIC_RETURNPATH
void tfUpdateInterface (
                ttUserInterface         userInterface,
                const char TM_FAR     * namePtr,
                int  TM_FAR           * drvAddErrorPtr)
{
/* check the parameters */
    const char TM_FAR * charPtr;
    ttDeviceEntryPtr    listdevEntryPtr;
    ttDeviceEntryPtr    devEntryPtr;
    int                 len;
    int                 errorCode;
    
    devEntryPtr = userInterface;
    if (    (namePtr == (char TM_FAR *)0)
         || (drvAddErrorPtr == (int TM_FAR *)0) )
    {
        errorCode = TM_EINVAL;
        goto addInterfaceFinish;
    }
/*
 * Check that namePtr length is no bigger than TM_MAX_DEVICE_NAME, and is
 * zero terminated
 */
    len = 0;
    charPtr = namePtr;
    while ((*charPtr++ != (char)0) && (len < TM_MAX_DEVICE_NAME))
    {
        len++;
    }
    if ( (len == 0) || (len >= TM_MAX_DEVICE_NAME) )
    {
        errorCode = TM_EINVAL;
        goto addInterfaceFinish;
    }
/* Lock the device list */
    tm_call_lock_wait(&tm_context(tvDeviceListLock));
    listdevEntryPtr = tm_context(tvDeviceList);
/* Check for duplicate */
#ifdef TM_SINGLE_INTERFACE_HOME
    if (listdevEntryPtr == TM_DEV_NULL_PTR)
    {
        errorCode = TM_EINVAL;
        goto addInterfaceUnlock;
    }
#else /* TM_SINGLE_INTERFACE_HOME */
    while (listdevEntryPtr != TM_DEV_NULL_PTR)
    {
        if (listdevEntryPtr == devEntryPtr)
        {
            errorCode = TM_ENOERROR;
            tm_strcpy((char TM_FAR *)(devEntryPtr->devNameArray), namePtr);
            goto addInterfaceUnlock;
        }
        listdevEntryPtr = listdevEntryPtr->devNextDeviceEntry;
    }
#endif /* TM_SINGLE_INTERFACE_HOME */
    errorCode = TM_EINVAL;
addInterfaceUnlock:
/* unlock the device list */
    tm_call_unlock(&tm_context(tvDeviceListLock));
addInterfaceFinish:
/* return the device pointer */
    if (drvAddErrorPtr != (int TM_FAR *)0)
    {
        *drvAddErrorPtr = errorCode;
    }
    return (ttUserInterface)devEntryPtr;
}       
#endif /* ENABLE_DYNAMIC_RETURNPATH */

/*
 * Configure an interface with an IP address. Can be used for additional
 * IP Addresses on an Interface (Multihoming).
 * For first IP address configuration (first multi-home), use
 * tfOpenInterface instead.
 */
int tfConfigInterface ( ttUserInterface interfaceHandle,
                        ttUserIpAddress ipAddress,
                        ttUserIpAddress netMask,
                        int             flags,
                        int             buffersPerFrameCount,
                        unsigned char   mHomeIndex )
{
    ttDeviceEntryPtr    devEntryPtr;
    int                 errorCode;
    tt16Bit             devFlag;
#ifdef TM_MOBILE_IP4
/* Pointer to Mobile IPv4 state vector */
    ttMobileVectPtr     mipVectPtr;
#endif /* TM_MOBILE_IP4 */

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
#ifdef TM_USE_DRV_ONE_SCAT_SEND
/* Double check that one send function is non null */
    if (     (devEntryPtr->devSendFuncPtr == (ttDevSendFuncPtr)0)
         &&  (    devEntryPtr->devOneScatSendFuncPtr 
               == (ttDevOneScatSendFuncPtr)0) )
    {
        errorCode = TM_EPERM;
        goto configInterfaceFinish;
    }
#endif /* TM_USE_DRV_ONE_SCAT_SEND */
#ifdef TM_USE_DRV_SCAT_RECV
/* Double check that one recv function is non null */
    if (     (devEntryPtr->devRecvFuncPtr == (ttDevRecvFuncPtr)0)
         &&  (    devEntryPtr->devScatRecvFuncPtr 
               == (ttDevScatRecvFuncPtr)0) )
    {
        errorCode = TM_EPERM;
        goto configInterfaceFinish;
    }
#endif /* TM_USE_DRV_SCAT_RECV */
    errorCode = TM_EADDRNOTAVAIL; /* assume failure */

/*
 * Parameter check: check that Ip address is not limited broadcast.
 */
    if (tm_ip_match(ipAddress, TM_IP_LIMITED_BROADCAST))
    {
/* Reject configuration of limited broadcast address */
        goto configInterfaceFinish;
    }
/* Reject class D and E addresses */
    if (tm_ip_is_class_d_e(ipAddress))
    {
        goto configInterfaceFinish;
    }
/*
 * Parameters check: check that mhome is within range allowed, that
 * interface is valid, and that flag is within range allowed
 */
    errorCode = TM_EINVAL; /* assume failure */
    if (    ((int)mHomeIndex >= TM_MAX_IPS_PER_IF)
         || (tfValidInterface(devEntryPtr) != TM_ENOERROR)
         || (tm_16bit_one_bit_set(flags, ~TM_DEV_USER_ALLOWED)) )
    {
        goto configInterfaceFinish;
    }
/*
 * Parameter check: If scatter send is enabled at the device level,
 * then
 * 1. buffers per frame count should be bigger than 1.
 * 2. If user has turned on the interface xmit queue, then
 *    buffersPerFrameCount should be less or equal to the maximum xmit
 *    queue size.
 */
    if ( flags & TM_DEV_SCATTER_SEND_ENB )
    {
        if (buffersPerFrameCount < 1)
        {
            goto configInterfaceFinish;
        }
        if (tm_iface_xmit_queue_option(interfaceHandle))
        {
            if (   buffersPerFrameCount
                 > (int)devEntryPtr->devXmitEntryPtr->xmitSlots )
            {
                goto configInterfaceFinish;
            }
        }
    }
    else
    {
/*
 * If scatter send is disabled at the device level, then buffers per frame
 * count should be 1.
 */
        if (buffersPerFrameCount != 1)
        {
            goto configInterfaceFinish;
        }
    }
/* lock the entry */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

#ifdef TM_MOBILE_IP4
/* 
 * If Mobile IPv4 is enabled and the user is configuring the first 
 * multihome entry, check if the address is zero.  If it is,
 * configure the device with the home address of this node.
 */
    if ( tm_mobile_ip4_enb(devEntryPtr) )
    {
        mipVectPtr = devEntryPtr->devMobileIp4VectPtr;

/* Save the user's settings in the Mobile IP vector */
        tm_ip_copy( ipAddress, mipVectPtr->mipOrigDevAddr );
        tm_ip_copy( netMask, mipVectPtr->mipOrigDevNetmask );

        if ( (mHomeIndex == 0) &&
             tm_ip_match(ipAddress, TM_IP_ZERO) &&
             tm_ip_not_match(mipVectPtr->mipHomeAddr, TM_IP_ZERO) &&
             ( (flags & 
                (TM_DEV_IP_BOOTP|TM_DEV_IP_DHCP|TM_DEV_IP_USER_BOOT)) == 0) )
        {
            tm_ip_copy(mipVectPtr->mipHomeAddr, ipAddress);
            tm_ip_copy(TM_IP_HOST_MASK, netMask);
        }
    }
#endif /* TM_MOBILE_IP4 */
    
/* Enforce 0 IP address, and non pt2pt link layer for BOOTP or DHCP */
    if ( (flags & (TM_DEV_IP_BOOTP|TM_DEV_IP_DHCP)) != 0 )
    {
        if (    (tm_ip_not_zero(ipAddress))
             || (tm_ll_is_pt2pt(devEntryPtr)) )
        {
            goto configInterfaceUnlock;
        }
    }
    else
    {
        if (tm_ll_is_pt2pt(devEntryPtr))
        {
            if (tm_ip_not_zero(ipAddress))
            {
                if ( tm_ip_match(ipAddress, devEntryPtr->devPt2PtPeerIpAddr) )
                {
/* Cannot allow same IP address for our interface and for peer */
                    goto configInterfaceUnlock;
                }
            }
        }
        else
        {
/*
 * Disallow 0 IP address for non PPP/SLIP configurations, unless user
 * wants to get BOOTP like configuration from network.
 */
            if (    tm_ip_zero(ipAddress)
                 && ( (flags & TM_DEV_IP_USER_BOOT) == 0 ) )
            {
                goto configInterfaceUnlock;
            }
        }
    }
/*
 * If this interface/mHomeIndex index already configured, return with no error
 */
    if ( tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) & TM_DEV_IP_CONFIG )
    {
        errorCode = TM_ENOERROR;
        goto configInterfaceUnlock;
    }
    errorCode = devEntryPtr->devErrorCode;
    if (errorCode != TM_ENOERROR)
    {
        devEntryPtr->devErrorCode = TM_ENOERROR;
        goto configInterfaceUnlock;
    }
    devFlag = devEntryPtr->devFlag;
    if ( !(devFlag & TM_DEV_OPENED) )
/* If device not already opened */
    {
        if (mHomeIndex == TM_8BIT_ZERO)
        {
/* Initialize the extra scattered buffers count */
            devEntryPtr->devScatterExtraCount = buffersPerFrameCount - 1;
/*
 * Lock the device driver lock before calling device open/GetPhysAddr.
 * Also protect devFlag (checked in tfIoctlInterface(), tfRecvInterface()).
 */
            tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
            if (devEntryPtr->devOpenFuncPtr != (ttDevOpenCloseFuncPtr)0)
            {
/*
 * Open the Device itself, if not already opened.
 * Open the device will initialize driver and install ISR
 */
                errorCode = (*(devEntryPtr->devOpenFuncPtr))(interfaceHandle);
            }
            if (errorCode == TM_ENOERROR)
            {
                if ( devEntryPtr->devGetPhysAddrFuncPtr !=
                                            (ttDevGetPhysAddrFuncPtr)0 )
                {
                    devEntryPtr->devPhysAddrLength = devEntryPtr->
                                     devLinkLayerProtocolPtr->lnkPhysAddrLen;
                    (void)(*(devEntryPtr->devGetPhysAddrFuncPtr))(interfaceHandle,
                                (char TM_FAR *)(devEntryPtr->devPhysAddrArr));
/*
* Seed the random number generator with the last 4 bytes of the ethernet
* address (word #2, and word #3).
*/
                    /* RMAC - this was causing a TM_EADDRINUSE error if an old
                       TCP connection was still in the TM_TCPS_TIME_WAIT state. 
                    tfRandSeed(  (tt16Bit)
                           (   ((devEntryPtr->devPhysAddrArr[2] & 0xff) << 8)
                             | (devEntryPtr->devPhysAddrArr[3] & 0xff) )
                               , (tt16Bit)
                           (   ((devEntryPtr->devPhysAddrArr[4] & 0xff) << 8)
                             | (devEntryPtr->devPhysAddrArr[5] & 0xff) ) );
                    */
                }
                devEntryPtr->devFlag |= TM_DEV_OPENED;
            }
/* UnLock the device driver lock */
            tm_call_unlock(&(devEntryPtr->devDriverLockEntry));
        }
        else
        {
/* Enforce usage of multi home index zero for first configuration */
            errorCode = TM_EINVAL;
        }
    }
    else
    {
/* Device opened. Check whether connection is in progress */
        if (devFlag & TM_DEV_CONNECTING)
        {
            SetExtendedError(FAULT_INTERFACE, ERR_ALREADY_CONNECTED);
            errorCode = TM_EALREADY;
        }
    }
    if (errorCode != TM_ENOERROR)
    {
        goto configInterfaceUnlock;
    }
    tm_ip_copy((ttIpAddress)ipAddress,
               tm_ip_dev_addr(devEntryPtr, mHomeIndex));
    tm_ip_copy((ttIpAddress)netMask,
               tm_ip_dev_mask(devEntryPtr, mHomeIndex));
    errorCode = tfCheckSetNetmask(devEntryPtr, mHomeIndex);
    if (errorCode != TM_ENOERROR)
    {
        goto configInterfaceUnlock;
    }
/* OR with user flags. */
    devEntryPtr->devFlag |= (tt16Bit)flags;
/* Start the Link Layer for this device. Device entry is locked */
    if (    ( !(devFlag & TM_DEV_CONNECTED) )
         || ( devFlag & (TM_DEV_IP_BOOTP | TM_DEV_IP_DHCP) )
         || ( ( !(tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) & 
                                                           TM_DEV_IP_CONFIG ) 
            && (flags & (TM_DEV_IP_BOOTP | TM_DEV_IP_DHCP) ) ) ) )
    {
/*
 * Not connected and not connecting, or using BOOTP/DHCP
 * on additional mhome.
 */
        devEntryPtr->devFlag |= TM_DEV_CONNECTING;
/* 
 * If the dialer is enabled, rather than calling the link layer open function,
 * call the dialer.  When the dialer has completed, it will call the LL open
 * routine.
 */
        if (    (devEntryPtr->devDialerEntryPtr != TM_DIALER_ENTRY_NULL_PTR)
             && (devEntryPtr->devDialerEntryPtr->dialOpenFuncPtr !=
                                                      (ttLnkOpenFuncPtr) 0) )
        {
            errorCode = (*(devEntryPtr->devDialerEntryPtr->
                         dialOpenFuncPtr))( ((void TM_FAR *) interfaceHandle),
                                             mHomeIndex );
        }

        else
        {
/*
 * For PPP this call will attempt to make the connection, and when
 * the connection is made, IP address/netmask will be inserted in the
 * routing table, but only if TM_DEV_IP_USER_BOOT flag is not set.
 * For Ethernet, if TM_DEV_IP_DHCP or TM_DEV_IP_BOOTP flag
 * is set it will attempt to send BOOTP or DHCP requests. When BOOTP/DHCP
 * replies are received, received IP address/netmask will be inserted in
 * the routing table, otherwise (non DHCP/BOOTP configuration), and if
 * TM_DEV_IP_USER_BOOT is not set Ethernet link open function will insert
 * in routing table.
 */

            errorCode = (*(devEntryPtr->devLinkLayerProtocolPtr->
                          lnkOpenFuncPtr))( ((void TM_FAR *)interfaceHandle),
                                            mHomeIndex );
        }
        if (    (errorCode != TM_ENOERROR)
             && (errorCode != TM_EINPROGRESS)
             && (errorCode != TM_EALREADY) )
        {
/* Reset connecting, BOOTP, DHCP, USER BOOT flags */
            devEntryPtr->devFlag &= ~(TM_DEV_CONNECTING | TM_DEV_BOOT_FLAGS);
        }
#ifdef TM_SNMP_MIB
        else
        {
            tm_kernel_set_critical;
            devEntryPtr->devLastChange = tvTime/10;
            tm_kernel_release_critical;
        }
#endif /* TM_SNMP_MIB */
     }
     else
     {
/* Already connected. Just insert in routing table. (mhome configuration) */
        errorCode = tfDeviceStart(devEntryPtr, mHomeIndex);
     }
configInterfaceUnlock:
/* unlock the entry */
    tm_call_unlock(&(devEntryPtr->devLockEntry));
configInterfaceFinish:
    if(errorCode == TM_EPERM || errorCode == TM_EINVAL)
    {
        SetExtendedError(FAULT_INTERFACE, ERR_INTERNAL);
    }
    else if(errorCode == TM_EADDRNOTAVAIL)
    {
        SetExtendedError(FAULT_INTERFACE, ERR_INVALID_ADDRESS);
    }    
    return(errorCode);
}

/*
 * Start an Interface
 */     
int tfDeviceStart ( ttDeviceEntryPtr devEntryPtr,
                    unsigned char    mHomeIndex)
{
    ttIpAddress         destIpAddress;
    ttIpAddress         ipAddress;
    int                 errorCode;
    int                 is_pt2pt;
    tt8Bit              configDestination;
#ifdef TM_MOBILE_IP4
    ttMobileVectPtr     mipVectPtr;
#endif /* TM_MOBILE_IP4 */

    errorCode = TM_ENOERROR;
    if ( !( devEntryPtr->devFlag & TM_DEV_IP_USER_BOOT ) )
/*
 * If user requested a USER BOOT, then do not allow the stack to execute
 * tfDeviceStart(). In that case, tfDeviceStart() can only be executed
 * when called from tfFinishConfigInterface(), itself called by the user.
 */
    {
/* Copy parameter stored in devEntryPtr */
        tm_ip_copy(tm_ip_dev_addr(devEntryPtr, mHomeIndex), ipAddress);
        is_pt2pt = tm_ll_is_pt2pt(devEntryPtr);
        configDestination = TM_8BIT_YES;
        if ( is_pt2pt )
        {
            tm_ip_copy(tfDeviceDestIpAddress(devEntryPtr), destIpAddress);
            if (mHomeIndex != TM_8BIT_ZERO)
            {
                configDestination = TM_8BIT_ZERO;
            }
        }
        else
        {
            tm_ip_copy(ipAddress, destIpAddress);
        }
/*
 * Check on ipAddress and netMask parameters
 */
        if (    (tm_ip_zero(ipAddress))
             || (tfCheckSetNetmask(devEntryPtr, mHomeIndex) != TM_ENOERROR) )
        {
            errorCode = TM_EADDRNOTAVAIL;
        }
        else
        {
            /* RMAC - this was causing a TM_EADDRINUSE error if an old
               TCP connection was still in the TM_TCPS_TIME_WAIT state. 
            tfRandSeed( (tt16Bit) ((ipAddress >> 16) & 0x0ffff),
                        (tt16Bit) (ipAddress & 0x0ffff) );
            */
            if (configDestination != TM_8BIT_ZERO)
            {
/* deviceEntry is locked */
                errorCode = tfRtAddLocal(devEntryPtr,
                                     destIpAddress, /* key */
                                     tm_ip_dev_mask(devEntryPtr, mHomeIndex),
                                     ipAddress,
                                     mHomeIndex);
            }
        }
        if (errorCode == TM_ENOERROR)
        {
/* Ip address has been configured successfully */
            tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) = TM_DEV_IP_CONFIG;
#ifndef TM_SINGLE_INTERFACE_HOME
/* Keep track of maximum configured interface */
            if (((tt16Bit) mHomeIndex) >= devEntryPtr->devMhomeUsedEntries)
            {
                devEntryPtr->devMhomeUsedEntries = (tt16Bit)
                                                   ((int)mHomeIndex + 1);
            }
            if (devEntryPtr != tm_context(tvLoopbackDevPtr))
#endif /* TM_SINGLE_INTERFACE_HOME */
            {
                tm_context(tvActiveInterfaces)++;
#ifdef TM_IGMP
                tfIgmpDevInit(devEntryPtr, mHomeIndex);
#endif /* TM_IGMP */
            }
            if (devEntryPtr->devFlag & TM_DEV_CONNECTING)
            {
#ifdef TM_SNMP_MIB
                tm_kernel_set_critical;
                devEntryPtr->devLastChange = tvTime/10;
                tm_kernel_release_critical;
#endif /* TM_SNMP_MIB */
/* Connection has been made */
                devEntryPtr->devFlag |= TM_DEV_CONNECTED;
/* Reset CONNECTING, BOOTP, DHCP, USER_BOOT flags */
                devEntryPtr->devFlag &=
                                     ~(TM_DEV_CONNECTING | TM_DEV_BOOT_FLAGS);
            }
/*
 * Add static route through loop back interface for our own IP address
 * for pt2pt networks, as well as null link-layer. Ignore errors.
 */
#ifndef TM_SINGLE_INTERFACE_HOME
            if (is_pt2pt 
                || (tm_ll_is_null(devEntryPtr)
                    && (tm_ip_not_match(
                        tm_ip_dev_mask(devEntryPtr, mHomeIndex),
                        TM_IP_HOST_MASK))))
            {
                (void)tfAddStaticRoute(
                                (ttUserInterface)tm_context(tvLoopbackDevPtr),
                                ipAddress,
                                TM_IP_HOST_MASK,
                                (ttIpAddress)tm_const_htonl(TM_UL(0x7F000001)),
                                1 );
            }
            else
#endif /* !TM_SINGLE_INTERFACE_HOME */
            {
                if ( tm_ll_is_lan(devEntryPtr) )
                {
                    (void)(*(devEntryPtr->devLinkLayerProtocolPtr->
                                lnkSendRequestFuncPtr))(
                                                       (ttVoidPtr)devEntryPtr,
                                                       mHomeIndex,
                                                       ipAddress );
/* Relock, because device unlocked in tfArpSendRequest */
                    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
                }
            }
        }
        else
        {
#ifdef TM_SNMP_MIB
            tm_kernel_set_critical;
            devEntryPtr->devLastChange = tvTime/10;
            tm_kernel_release_critical;
#endif /* TM_SNMP_MIB */
/* Could not add to routing table, PPP should close the connection */
            devEntryPtr->devFlag &= ~TM_DEV_CONNECTING;
        }
    }

#ifdef TM_MOBILE_IP4
/* If Mobile IPv4 is enabled and not already open, open it now */
    if (tm_mobile_ip4_enb(devEntryPtr))
    {
        mipVectPtr = devEntryPtr->devMobileIp4VectPtr;

        if ( !(mipVectPtr->mipStatusFlags & TM_MIP_ST_OPEN) )
        {     
            (*(mipVectPtr->mipConfigFuncPtr))
                    ( (ttUserInterface)devEntryPtr,
                      TM_MIP_OPEN );
        }            
    }
#endif /* TM_MOBILE_IP4 */

    return errorCode;
}

int tfUnConfigInterface ( ttUserInterface interfaceHandle,
                          tt8Bit          mHomeIndex )
{
    int              errorCode;
    ttDeviceEntryPtr devEntryPtr;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
#ifdef TM_SINGLE_INTERFACE_HOME
    if ( tfValidInterface(devEntryPtr) != TM_ENOERROR )
#else /* TM_SINGLE_INTERFACE_HOME */
    if ( ( (((tt16Bit) mHomeIndex) >= devEntryPtr->devMhomeUsedEntries) &&
           tm_16bit_bits_not_set(devEntryPtr->devFlag, TM_DEV_CONNECTING) )
         || (tfValidInterface(devEntryPtr) != TM_ENOERROR) )
#endif /* TM_SINGLE_INTERFACE_HOME */
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        errorCode = tfRemoveInterface(devEntryPtr, mHomeIndex);
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return errorCode;
}

int tfRemoveInterface (ttDeviceEntryPtr devEntryPtr,
                       tt8Bit           mHomeIndex )
{
    ttIpAddress destIpAddress;
    ttIpAddress ipAddress;
    ttIpAddress netMask;
    int         errorCode;
#ifndef TM_SINGLE_INTERFACE_HOME
    int         maxMhomeEntries;
    int         i;
#endif /* ! TM_SINGLE_INTERFACE_HOME */

    errorCode = TM_ENOERROR;

    if (devEntryPtr->devBootFuncPtr != (ttDevBootFuncPtr)0)
    {
        (void)(*(devEntryPtr->devBootFuncPtr))( devEntryPtr,
                                                TM_LL_CLOSE_STARTED,
                                                mHomeIndex );
    }
    if (tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) & TM_DEV_IP_CONFIG)
    {
/* If device/mHomeIndex index already configured, delete from routing table */
        tm_ip_copy(tm_ip_dev_addr(devEntryPtr, mHomeIndex), ipAddress);
        tm_ip_copy(tm_ip_dev_mask(devEntryPtr, mHomeIndex), netMask);
        if ( (tm_ll_is_pt2pt(devEntryPtr)) )
        {
            if (mHomeIndex == 0)
            {
                tm_ip_copy(tfDeviceDestIpAddress(devEntryPtr), destIpAddress);
                errorCode = tfDelRoute( destIpAddress,
                                        netMask,
                                        TM_RTE_LOCAL );
            }
        }
        else
        {
#ifndef TM_SINGLE_INTERFACE_HOME
/* Bug ID 667:
   the user could have configured multiple IP addresses on the interface each
   on the same subnet. In that case, we only want to delete the local route
   entry for the last of these IP addresses that they remove from the
   interface. */
            maxMhomeEntries = (int) devEntryPtr->devMhomeUsedEntries;
            for ( i = 0; i < maxMhomeEntries; i++ )
            {
/* make sure we don't check the IP address we are removing */
                if ((i != mHomeIndex) &&
                    ( tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devEntryPtr, i),
                                           TM_DEV_IP_CONFIG) ) )
                {
                    if ((netMask == tm_ip_dev_mask(devEntryPtr, i))
                        && tm_ip_net_match(ipAddress,
                                           tm_ip_dev_addr(devEntryPtr, i),
                                           netMask))
                    {
/* we found a subnet match on a different IP address on the same interface */
                        break; /* out of the loop */
                    }
                }
            }

/* if we exited the loop because we checked all of the other IP addresses
   configured on the interface and failed to find a subnet match, then
   remove the local route entry. */
            if (i >= maxMhomeEntries)
            {
#endif /* ! TM_SINGLE_INTERFACE_HOME */
                errorCode = tfDelRoute( ipAddress,
                                        netMask,
                                        TM_RTE_LOCAL );
#ifndef TM_SINGLE_INTERFACE_HOME
            }
#endif /* ! TM_SINGLE_INTERFACE_HOME */
        }

/* Remove static routes via loop back for our own IP address. Ignore errors.*/
        (void)tfDelRoute( ipAddress,
                          TM_IP_HOST_MASK,
                          TM_RTE_STATIC );

/* Reset configuration flag */
        tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) = 0;
/* Reinitialize virtual channel to 0 */
        tm_ip_dev_vchan(devEntryPtr, mHomeIndex) = 0;

/* Clear IP address/netmask from this entry */
        tm_ip_copy(TM_IP_ZERO, tm_ip_dev_addr(devEntryPtr, mHomeIndex));
        tm_ip_copy(TM_IP_ZERO, tm_ip_dev_mask(devEntryPtr, mHomeIndex));

#ifndef TM_SINGLE_INTERFACE_HOME
        if ((int)mHomeIndex + 1 == (int)devEntryPtr->devMhomeUsedEntries)
        {
            devEntryPtr->devMhomeUsedEntries = (tt16Bit) mHomeIndex;
        }
        if (devEntryPtr != tm_context(tvLoopbackDevPtr))
#endif /* TM_SINGLE_INTERFACE_HOME */
        {
            tm_context(tvActiveInterfaces)--;
        }
    }
    else
    {
        errorCode = TM_ENOENT;
    }
    return errorCode;
}

int tfCloseInterface(ttUserInterface interfaceHandle)
{
    ttDeviceEntryPtr    devEntryPtr;
    int                 errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check parameter */
    errorCode = tfValidInterface(devEntryPtr);
    if ( errorCode == TM_ENOERROR )
    {
/* Stop the Link Layer for this device */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        errorCode = tfDeviceClose(devEntryPtr);
        if(errorCode != TM_ENOERROR)
        {
            SetExtendedError(FAULT_DISCONNECTING, ERR_DEVICE_CLOSE);
        }
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    else
    {
        SetExtendedError(FAULT_DISCONNECTING, ERR_ALREADY_DISCONNECTED);
    }

    return (errorCode);
}

/*
 * Receive a packet from the Interface
 */
int tfRecvInterface(ttUserInterface interfaceHandle)
{
    int              errorCode;
    int              retCode;
    int              dataSize;
    char    TM_FAR * dataPtr;
    ttPacketPtr      packetPtr;
    ttPacketPtr      newPacketPtr;
    ttDeviceEntryPtr devEntryPtr;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = TM_ENOERROR;
    retCode = TM_ENOERROR;
/* Initialize the dataPtr to avoid warning */
    dataPtr = (char TM_FAR *)0;
    dataSize = 0; /* In case the user forgets to set it */
    packetPtr = (ttPacketPtr)0; /* In case the user forgets to set it */
/* Call the drivers receive routine */
/* Lock the send/receive to provide single threaded access to the recv */
    tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
    if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
    {
        retCode = (*(devEntryPtr->devRecvFuncPtr))
                        ( interfaceHandle, &dataPtr, (int TM_FAR *)&dataSize,
                          (ttUserBufferPtr)&packetPtr );
    }
    else
    {
        retCode = TM_ENXIO;
    }
/* Unlock the send/receive */
    tm_unlock(&(devEntryPtr->devDriverLockEntry));
    if (retCode != TM_ENOERROR)
    {
        goto recvInterfaceFinish;
    }
#ifdef TM_ERROR_CHECKING
/* Check on user device values */
    if (    ( dataPtr == (char TM_FAR *)0 )
         || ( dataSize == 0 )
         || (    (packetPtr != (ttPacketPtr)0)
/* Corrupted packet */
              && (!(packetPtr->pktUserFlags & TM_PKTF_USER_DEV_OWNS)) ) )
    {
        errorCode = TM_ENOBUFS;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
        devEntryPtr->devInErrors++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
        goto recvInterfaceFinish;
    }
#endif /* TM_ERROR_CHECKING */
#ifdef TM_SNMP_MIB
    devEntryPtr->devInOctets += (tt32Bit)dataSize;
#endif /* TM_SNMP_MIB */
#ifdef TM_USE_INDRT
    tm_kernel_set_critical;
    if (devEntryPtr->devRecvIsrCount != 0)
    {
        devEntryPtr->devRecvIsrCount--;
        if (devEntryPtr->devIndrtPosRecvIsr != 0)
/* There is an INDRT packet queued to the recv task */
        {
            devEntryPtr->devIndrtPosRecvIsr--;
            if (devEntryPtr->devIndrtPosRecvIsr == 0)
/*
 * We are receiving the INDRT packet. Just set and error, so that
 * packet can be freed, and exit
 */
            {
                errorCode = TM_EPERM;
                tm_kernel_release_critical;
                goto recvInterfaceFinish;
            }
        }
    }
    tm_kernel_release_critical;
#endif /* TM_USE_INDRT */
/*
 * Copy small packets to free large ethernet buffers, if user set this
 * option. Note that the user cannot set this option (with
 * tfInterfaceSetOptions) on a point to point device. It is checked in the
 * tfInterfaceSetOptions() function, so we do not have to check on that
 * here for each received packet.
 */
    if ( ((tt16Bit) dataSize) <= devEntryPtr->devRecvCopyThreshHold )
    {
/*
 * Allocate a new packet to copy the data into.  TM_ETHER_IP_ALIGN specifies
 * the number of bytes that is necessary to align the IP header on a long word
 * boundary (usually two bytes).  This is needed because the Ethernet header 
 * will be long word  aligned, but since the Ethernet header is 12 bytes long, 
 * the IP header will be misaligned.  
 */
        newPacketPtr = tfGetSharedBuffer(TM_ETHER_IP_ALIGN,
                                         (ttPktLen)dataSize,
                                         TM_16BIT_ZERO);
        if (newPacketPtr != TM_PACKET_NULL_PTR)
        {
            tm_bcopy(dataPtr,
                     newPacketPtr->pktLinkDataPtr,
                     tm_packed_byte_count(dataSize));
            tfFreeDrvRecvBuffer(devEntryPtr, packetPtr, dataPtr);
            packetPtr = newPacketPtr;
            dataPtr = (char TM_FAR *)newPacketPtr->pktLinkDataPtr;
        }
    }
/* Check to see if we are using the users buffer or our own */
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
/* User owned buffer; create a packet/shared data area Zero Size*/
        newPacketPtr = tfGetSharedBuffer( 0,
                                          (ttPktLen)0,
                                          TM_BUF_USER_DEVICE_DATA );
        if ( newPacketPtr == TM_PACKET_NULL_PTR)
        {
            errorCode = TM_ENOBUFS;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
            devEntryPtr->devInDiscards++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
            goto recvInterfaceFinish;
        }
        else
        {
            packetPtr = newPacketPtr;
            packetPtr->pktSharedDataPtr->dataDeviceEntryPtr = devEntryPtr;
            packetPtr->pktSharedDataPtr->dataDeviceUserDataPtr = dataPtr;
            packetPtr->pktSharedDataPtr->dataBufFirstPtr = (tt8BitPtr)dataPtr;
            packetPtr->pktSharedDataPtr->dataBufLastPtr = 
                ((tt8BitPtr)dataPtr) + tm_packed_byte_count((unsigned)dataSize);
        }
    }
    else
    {
/* A Treck driver buffer */
        packetPtr->pktUserFlags = 0; /* User no longer owns the packet */
    }
/* In case the user has moved the beginning on us */
    packetPtr->pktLinkDataPtr = (tt8BitPtr)dataPtr;
    packetPtr->pktLinkDataLength = (ttPktLen)dataSize;
    packetPtr->pktChainDataLength = (ttPktLen)dataSize;
/* Call the drivers link layer recv routine */
    retCode = (*(devEntryPtr->devLinkLayerProtocolPtr->lnkRecvFuncPtr))(
                                               (void TM_FAR *)interfaceHandle,
                                               (void TM_FAR *)packetPtr );

recvInterfaceFinish:
    if (errorCode != TM_ENOERROR)
/*
 * User set zero values for datasize, or dataPtr, or we could not
 * allocate a shared buffer to point to the user data
 */
    {
        if (dataPtr != (char TM_FAR *)0)
        {
            tfFreeDrvRecvBuffer(devEntryPtr, packetPtr, dataPtr);
        }
        retCode = errorCode;
    }
    return retCode;
}


int tfDeviceClose (ttDeviceEntryPtr devEntryPtr)
{
    ttDevXmitEntryPtr   devXmitPtr;
    ttPacketPtr         chainPacketPtr;
    int                 errorCode;
#ifndef TM_SINGLE_INTERFACE_HOME
    int                 i;
    int                 maxIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
#ifdef TM_MOBILE_IP4
    ttMobileVectPtr     mipVectPtr;
#endif /* TM_MOBILE_IP4 */

    errorCode = TM_ENOERROR;
/* If device is opened, or if we attempted to open it */
    if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED ) )
    {
#ifdef TM_SINGLE_INTERFACE_HOME
        (void)tfRemoveInterface(devEntryPtr, 0);
#else /* TM_SINGLE_INTERFACE_HOME */
        maxIndex = ((int)devEntryPtr->devMhomeUsedEntries) - 1;
        for ( i = maxIndex; i >= 0; i-- )
        {
/* Remove from routing table, if interface is configured  */
            (void)tfRemoveInterface(devEntryPtr, (tt8Bit)i);
        }
#endif /* TM_SINGLE_INTERFACE_HOME */

#ifdef TM_IGMP
/* Remove any multicast/IGMP entries associated with this device */
        (void)tfIgmpDevClose(devEntryPtr);
#endif /* TM_IGMP */

#ifdef TM_MOBILE_IP4
/* Close Mobile IPv4 on this device */
        if (tm_mobile_ip4_enb(devEntryPtr))
        {
            mipVectPtr = devEntryPtr->devMobileIp4VectPtr;

            (*(mipVectPtr->mipConfigFuncPtr))
                    ( (ttUserInterface)devEntryPtr,
                      TM_MIP_CLOSE );
        }
#endif /* TM_MOBILE_IP4 */

/* Close link layer */
        errorCode = (*(devEntryPtr->devLinkLayerProtocolPtr->
                                lnkCloseFuncPtr))((void TM_FAR *)devEntryPtr);
        if (errorCode == TM_ENOERROR)
        {
/*
 * Lock the device driver lock before calling device close. Also protect
 * devFlag (checked in tfIoctlInterface(), tfRecvInterface()).
 */
            tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
            if ( devEntryPtr->devCloseFuncPtr != (ttDevOpenCloseFuncPtr)0 )
            {
                errorCode = (*(devEntryPtr->devCloseFuncPtr))(
                                                (ttUserInterface)devEntryPtr);
            }
/* Reset opened/connecting/connected flags + user flags */
            devEntryPtr->devFlag &= ~(   TM_DEV_OPENED | TM_DEV_CONNECTING
                                       | TM_DEV_CONNECTED
                                       | TM_DEV_IP_BOOTP | TM_DEV_IP_DHCP
                                       | TM_DEV_USER_ALLOWED );
#ifdef TM_SNMP_MIB
            tm_kernel_set_critical;
            devEntryPtr->devLastChange = tvTime/10;
            tm_kernel_release_critical;
#endif /* TM_SNMP_MIB */
/* We will free queued send packets after unlocking. */
            chainPacketPtr = devEntryPtr->devSendQueuePtr;
            devEntryPtr->devSendQueueLastPtr = TM_PACKET_NULL_PTR;
            devEntryPtr->devSendQueuePtr = TM_PACKET_NULL_PTR;
            devEntryPtr->devXmitTaskPacketPtr = TM_PACKET_NULL_PTR;
            devXmitPtr = devEntryPtr->devXmitEntryPtr;
            if (devXmitPtr != (ttDevXmitEntryPtr)0)
/* Re-initialize ring of transmit buffers */
            {
/* Read index in ring of buffers */
                devXmitPtr->xmitReadIndex = 0;
/* Write index in ring of buffers */
                devXmitPtr->xmitWriteIndex = 0;
/* No transmission error */
                devXmitPtr->xmitErrorFlag = TM_8BIT_ZERO;
/* No bytes queued or transmitted */
                devXmitPtr->xmitBytes = 0;
/* Ring of buffers initially empty */
                devXmitPtr->xmitFlag = TM_RING_EMPTY;
            }
/* Unlock device driver. Check if we need to call tfSendCompleteInterface() */
            tfDeviceUnlockSendComplete(devEntryPtr);
            tfFreeChainPacket(chainPacketPtr, TM_SOCKET_UNLOCKED);
        }
    }
    return errorCode;
}

/*
 * Prepare to Send a ttpacket to a device.
 * 1. Call the link layer send routine first to encapsulate the packet.
 *    Check for error return.
 * 2. If data is scattered, and device cannot support scattered data
 *    copy scattered data to one contiguous buffer. Free original scattered
 *    data. If cannot allocate a new buffer, error is set to TM_ENOBUFS.
 * 3. Lock the device driver lock, check on device being opened, otherwise
 *    error is set to TM_ENXIO.
 * 4. Queue the packet to the send queue.
 * 5. If user has enabled transmit task, initialize the task transmit packet
 *    pointer if not already set, then increase the transmit event count,
 *    unlock the device driver lock and post on the transmit task semaphore.
 * 6. otherwise, transmit task not enabled, call the postlink send functin,
 *    which will call the device driver send. For PPP the postlink send
 *    function is tfPppStuffPacket(), for SLIP it is tfSlipStuffPacket(), for
 *    all other link layers it is the common routine tfDeviceSendOnePacket()
 * 7. Unlock the device driver lock if not already done so in step 5.
 * 8. If an error occured, free the packet.
 * 9. Return error code.
 */
int tfDeviceSend ( ttPacketPtr packetPtr )
{
    tt8BitPtr           dataPtr;
    ttPacketPtr         lnkPacketPtr;
    ttPacketPtr         oldPacketPtr;
    ttDeviceEntryPtr    devEntryPtr;
    ttLinkLayerEntryPtr devLinkLayerProtocolPtr;
    ttSharedDataPtr     oldSharedDataPtr;
    ttSharedDataPtr     sharedDataPtr;
    tt32Bit             dataLength;
    ttPktLen            headerSize;
    ttPktLen            packedHeaderSize;
#ifdef TM_ERROR_CHECKING
    tt32Bit             errorCheckDataSize;
#endif /* TM_ERROR_CHECKING */
    int                 errorCode;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
    tt16Bit             pktFlags;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
    tt16Bit             savXmitEventCount;
    tt8Bit              needUnlock;
    tt8Bit              needFreePacket;
    tt8Bit              needCopyPacket;
#ifdef TM_TMS320_C3_C5
    int                 destOffset;
#endif /* TM_TMS30_C3_C5 */


    devEntryPtr = packetPtr->pktDeviceEntryPtr;
    devLinkLayerProtocolPtr = devEntryPtr->devLinkLayerProtocolPtr;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
/* Save pktFlags field for SNMP MIB variables update */
    pktFlags = packetPtr->pktFlags;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
/* Need to free the packet, if an error occurs before we send it */
    needFreePacket = TM_8BIT_YES;
#ifdef TM_BYPASS_ETHER_LL
    if (tm_ll_is_lan(devEntryPtr))
    {
        errorCode = TM_ENOERROR;
    }
    else
#endif /* TM_BYPASS_ETHER_LL */
    {
/* An error at the link layer would cause us to free this packet */
        errorCode = (*(devLinkLayerProtocolPtr->lnkSendFuncPtr))(packetPtr);
    }
    if (errorCode == TM_ENOERROR)
    {
/*
 * Check to see if we are contiguous, or that driver for non Pt2Pt link
 * layer supports scattered data (i.e TCP, or tfSocketScatteredSend())
 * with as many links as packet contains. All Pt2Pt devices have device
 * drivers that support scattered data.
 */
        if (    (    packetPtr->pktLinkDataLength
                  == packetPtr->pktChainDataLength )
             || (    ( tm_16bit_one_bit_set( devEntryPtr->devFlag,
                                             TM_DEV_SCATTER_SEND_ENB) )
                  && (    packetPtr->pktLinkExtraCount
                       <= devEntryPtr->devScatterExtraCount ) )
             || ( tm_ll_is_pt2pt(devEntryPtr) ) )
        {
/* Either data is not scattered, or device can send the scattered data */
            packetPtr->pktChainNextPtr = TM_PACKET_NULL_PTR;
        }
        else
        {
/* Data is scattered, and exceeds device scatter count */
#ifdef TM_ERROR_CHECKING 
            if ( packetPtr->pktLinkExtraCount == 0 )
            {
                tfKernelError("tfDeviceSend",
                "corrupted packet: 0 pktLinkExtraCount with scattered data!");
            }
#endif /* TM_ERROR_CHECKING */
/* Device cannot handle scattered data so we must copy */
/* save the oldPacketPtr so that we can free it */
            oldPacketPtr = packetPtr;
            needCopyPacket = TM_8BIT_YES;
            if (oldPacketPtr->pktLinkExtraCount == 1)
            {
                packetPtr = oldPacketPtr->pktLinkNextPtr;
                if ( tm_16bit_one_bit_set( packetPtr->pktFlags2, 
                                           TM_PF2_NO_UNACK_DATA ) )
                {
/* Try and copy the TCP header at the beginning of the data packet */
                    headerSize = oldPacketPtr->pktLinkDataLength;
                    packedHeaderSize = headerSize;
/* For DSP pack the header size */
                    tm_pack_data_length( packedHeaderSize,
                                         oldPacketPtr,
                                         oldPacketPtr,
                                         devEntryPtr );
                    if (    (unsigned)(packedHeaderSize)
                         <= ( (unsigned) 
                              (  packetPtr->pktLinkDataPtr 
                               - packetPtr->pktSharedDataPtr->dataBufFirstPtr)))
/* if there is room for it */
                    {
                        oldPacketPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
                        packetPtr->pktDeviceEntryPtr = 
                                            oldPacketPtr->pktDeviceEntryPtr;
                        packetPtr->pktMhomeIndex = 
                                                oldPacketPtr->pktMhomeIndex;
                        packetPtr->pktLinkDataLength += headerSize;
                        packetPtr->pktChainDataLength = 
                                                packetPtr->pktLinkDataLength;
/* For DSP, update pointer, and bcopy using packed header size */
                        packetPtr->pktLinkDataPtr -= packedHeaderSize;
                        tm_bcopy( oldPacketPtr->pktLinkDataPtr,
                                  packetPtr->pktLinkDataPtr,
                                  packedHeaderSize );
                        needCopyPacket = TM_8BIT_ZERO;
                    }
                }
            }
            if (needCopyPacket != TM_8BIT_ZERO)
            {
                packetPtr = tfGetSharedBuffer(0,
                                              oldPacketPtr->pktChainDataLength,
                                              TM_16BIT_ZERO);
                if (packetPtr == TM_PACKET_NULL_PTR)
                {
                    errorCode = TM_ENOBUFS;
/* 
 * Packet will be freed at the end of the else statement (scattered data 
 * exceeds the device scattered data count). No need to free at the end
 * of this routine.
 */
                    needFreePacket = TM_8BIT_ZERO;
                }
                else
                {
                    packetPtr->pktDeviceEntryPtr = 
                                                oldPacketPtr->pktDeviceEntryPtr;
                    packetPtr->pktMhomeIndex = oldPacketPtr->pktMhomeIndex;
/*
 * Copy dataSocketEntryPtr, dataFlags, and dataUserDataLength
 * for flow control with driver, and reset them in original packet.
 * This way the send queue will be updated only when we free the newly
 * allocated packet, not when we free the original packet in this
 * routine (tfSocketScatteredSend() only).
 */
                    oldSharedDataPtr = oldPacketPtr->pktSharedDataPtr;
                    if (oldSharedDataPtr->dataFlags & TM_BUF_USER_SEND)
                    {
                        sharedDataPtr = packetPtr->pktSharedDataPtr;
                        sharedDataPtr->dataFlags |= TM_BUF_USER_SEND;
                        sharedDataPtr->dataSocketEntryPtr =
                                        oldSharedDataPtr->dataSocketEntryPtr;
                        sharedDataPtr->dataUserDataLength =
                                        oldSharedDataPtr->dataUserDataLength;
                        oldSharedDataPtr->dataFlags &= ~TM_BUF_USER_SEND;
                        oldSharedDataPtr->dataSocketEntryPtr =
                                                         (ttSocketEntryPtr)0;
                    }
/* Copy the data */
                    dataPtr = packetPtr->pktLinkDataPtr;
                    lnkPacketPtr = oldPacketPtr;
#ifdef TM_ERROR_CHECKING
                    errorCheckDataSize = TM_UL(0);
#endif /* TM_ERROR_CHECKING */
#ifdef TM_TMS320_C3_C5
                    destOffset = 0;
#endif /* TM_TMS320_C3_C5 */
                    do
                    {
                        dataLength = lnkPacketPtr->pktLinkDataLength;
#ifdef TM_ERROR_CHECKING
                        errorCheckDataSize += dataLength;
                        if (errorCheckDataSize > packetPtr->pktLinkDataLength)
/* Data is corrupted */
                        {
/* Newly allocated buffer will be freed at the end of this routine */
                            errorCode = TM_EFAULT;
                            tfKernelError("tfDeviceSend",
                                          "Copy of data is too long");
                            break;
                        }   
#endif /* TM_ERROR_CHECKING */
#ifdef TM_TMS320_C3_C5
/* Special DSP case to copy data into contiguous buffer: */
                        if (destOffset > 0)
                        {
/* The last buffer we copied was odd sized, so we have to copy into the
   destination buffer offset by a number of bytes. */
                            tfMemCopyOffset(
                                (int *) lnkPacketPtr->pktLinkDataPtr, 0,
                                (int *) dataPtr, destOffset,
                                dataLength );
                            dataPtr += tm_packed_byte_count(dataLength +
                                                            destOffset);
                            destOffset = (destOffset +
                                dataLength) % TM_DSP_BYTES_PER_WORD;
                        }
                        else   
                        {
                            destOffset = dataLength % TM_DSP_BYTES_PER_WORD;

/* This macro handles the special case of Ethernet headers.  Only needed for
   the first buffer, and so is not included in the case above. */
                            tm_pack_data_length( dataLength,
                                                 lnkPacketPtr,
                                                 oldPacketPtr,
                                                 devEntryPtr );

/* Everything is aligned and even, so we can use a normal bcopy. */
                            tm_bcopy( lnkPacketPtr->pktLinkDataPtr,
                                      dataPtr,
                                      dataLength );
                            
                            dataPtr += (unsigned)dataLength;
                        }

                        if (destOffset > 0)
                        {
                            dataPtr--;
                        }
#else /* !TM_TMS320_C3_C5 */
/* The normal (non-DSP) case for copying data into a contiguous buffer */
                        tm_bcopy( lnkPacketPtr->pktLinkDataPtr,
                                  dataPtr,
                                  dataLength );
                            
                        dataPtr += (unsigned)dataLength;
#endif /* TM_TMS320_C3_C5 */
                        
                        lnkPacketPtr = lnkPacketPtr->pktLinkNextPtr;
                    }
                    while (lnkPacketPtr != TM_PACKET_NULL_PTR);
                }
            }
/* Free user passed packet. */
            tfFreePacket(oldPacketPtr, TM_SOCKET_UNLOCKED);
        }
    }
/* Lock the send to provide single threaded access to the send */
    tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
    needUnlock = TM_8BIT_YES;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
    if ( tm_16bit_bits_not_set( pktFlags,
                                  TM_LL_BROADCAST_FLAG
                                | TM_LL_MULTICAST_FLAG ) )
    {
        devEntryPtr->devOutUcastPkts++;
    }
    else
    {
        if ( tm_16bit_one_bit_set( pktFlags,
                                   TM_LL_BROADCAST_FLAG ) )
        {
            devEntryPtr->devOutBroadcastPkts++;
        }
        else
        {
            devEntryPtr->devOutMulticastPkts++;
        }
    }
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
    if (errorCode == TM_ENOERROR)
    {
        if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
        {
/*
 * We are going to queue the packet to the send queue, and give the packet to
 * the driver send routine.
 */
            needFreePacket = TM_8BIT_ZERO;
#ifdef TM_SNMP_MIB
            devEntryPtr->devOutQLen++;
#endif /* TM_SNMP_MIB */
            if (    devEntryPtr->devSendQueueLastPtr
                 == TM_PACKET_NULL_PTR )
            {
/* No entries in the queue so make this packet the first and last entry */
                devEntryPtr->devSendQueueLastPtr = packetPtr;
                devEntryPtr->devSendQueuePtr = packetPtr;
            }
            else
            {
/* Other packets so chain to the end of the list */
/* Queue our packet to the end of the chain */
                devEntryPtr->devSendQueueLastPtr->pktChainNextPtr =
                                                                packetPtr;
/* point to last queued packet */
                devEntryPtr->devSendQueueLastPtr = packetPtr;
            }
/*
 * Check to see if we have a Transmit task interface to the driver.
 * Option need to have been enabled successfully by the user.
 */
            if ( tm_16bit_one_bit_set( devEntryPtr->devFlag,
                                       TM_DEV_XMIT_TASK) )
            {
                if (devEntryPtr->devXmitTaskPacketPtr == (ttPacketPtr)0)
/* Empty transmit queue */
                {
                    devEntryPtr->devXmitTaskPacketPtr = packetPtr;
                }
/*
 * Use critical sections because tfCheckXmitInterface(), and
 * tfWaitXmitInterface use critical sections to protect this field instead
 * of the device driver lock entry.
 */
                tm_kernel_set_critical;
                savXmitEventCount = devEntryPtr->devXmitEvent.eventCount;
                devEntryPtr->devXmitEvent.eventCount++;
                tm_kernel_release_critical;
/*
 * Try and post only if the transmit task could potentially be pending.
 */
                if (savXmitEventCount == (tt16Bit)0)
                {
/* Unlock the device driver lock before posting */
                    tm_unlock(&(devEntryPtr->devDriverLockEntry));
/*
 * Only really posting if TM_TASK_XMIT is defined, and either
 * TM_TRECK_PREEMPTIVE_KERNEL, or TM_TRECK_NONPREMPTIVE_KERNEL is defined
 */
                    tm_kernel_post_xmit_event(
                                     &(devEntryPtr->devXmitEvent.eventUnion));
/* No need to unlock the device driver lock at the end of this routine */
                    needUnlock = TM_8BIT_ZERO;
                }
            }
            else
            {
/*
 * Call the post link layer routine, i.e either:
 * tfPppStuffPacket() for a PPP link layer, or
 * tfSlipStuffPacket() for a SLIP link layer, or
 * tfDeviceSendOnePacket() for any other link layer.
 * For each packet link for Ethernet, or for each send buffer for PPP, or
 * SLIP, then the post link layer routines call either the device
 * driver send function directly, if no device transmit queue is used,
 * or it calls tfDeviceSendBuffer() otherwise.
 * tfDeviceSendBuffer() calls the driver send function for the current
 * buffer only if the transmit queue is empty, otherwise it queues the
 * buffer to the device transmit queue.
 * If no device transmit queue is used, the post link layer function will
 * return the device driver error, if any, only if returned when the
 * last packet buffer was sent.
 * If a device transmit queue is used,
 * then the post link layer function will return the error as returned
 * from tfDeviceSendBuffer(), i.e TM_ENOBUFS, if no part of the packet
 * could be sent or queued, or TM_EIO if only part of the packet
 * (including at least the first piece, and the last piece) could be sent
 * or queued.
 */
                devEntryPtr->devSendQueueCurPtr = packetPtr;
#ifdef TM_USE_DRV_ONE_SCAT_SEND
                if (devEntryPtr->devOneScatSendFuncPtr 
                                != (ttDevOneScatSendFuncPtr)0)
                {
/* 
 * Bypass tfDeviceSendOnePacket, and call the device driver send function
 * only once with the scattered send buffer. Only supported on non Pt2Pt
 * interfaces, and when no transmit queue is used.
 */
                    errorCode = (*(devEntryPtr->devOneScatSendFuncPtr))(
                                        (ttUserInterface)devEntryPtr, 
                                        (ttUserPacketPtr)packetPtr );
                }
                else
#endif /* TM_USE_DRV_ONE_SCAT_SEND */
                {
                    errorCode = (*(devLinkLayerProtocolPtr->lnkPostFuncPtr))(
                                                                   packetPtr);
                }
                if (errorCode != TM_ENOERROR)
                {
/*
 * If no device transmit queue was used, and device driver send failed on
 * TM_USER_BUFFER_LAST, or, if a transmit queue was used, and we could not
 * queue any part of the packet to the device transmit queue (because it
 * was full) (errorCode == TM_ENOBUFS), then tfDeviceSendFailed() will
 * remove the packet from the send queue, and indicate that we need
 * to free the packet, by setting needFreePacket.
 * In all cases, tfDeviceSendFailed() will upate the SNMP MIB variables
 * errors.
 */
                    errorCode = tfDeviceSendFailed( devEntryPtr,
                                                    packetPtr,
                                                    errorCode,
                                                    &needFreePacket);
                }
            }
        }
        else
        {
/* Device is closed. Can no longer send */
            errorCode = TM_ENXIO;
#ifdef TM_SNMP_MIB
            devEntryPtr->devOutDiscards++;
#endif /* TM_SNMP_MIB */
        }
    }
#ifdef TM_SNMP_MIB
    else
    {
/* An error occured */
        devEntryPtr->devOutDiscards++;
    }
#endif /* TM_SNMP_MIB */
    if (needUnlock != TM_8BIT_ZERO)
    {
/* Unlock the send */
/* 
 * Unlock device driver. Check if we need to call tfSendCompleteInterface() 
 * or tfSendCompletePacketsInterfaceUnlock().
 */
        if (    (devEntryPtr->devSendCompltCount == 0)
#ifdef TM_USE_DRV_ONE_SCAT_SEND
             && (devEntryPtr->devSendCompltPacketCount == 0)
#endif /* TM_USE_DRV_ONE_SCAT_SEND */
           )
        {
            tm_unlock(&(devEntryPtr->devDriverLockEntry));
        }
        else
        {
/* Unlock device driver, call tfSendCompleteInterface() */
            tfDeviceUnlockSendComplete(devEntryPtr);
        }
    }
#ifdef TM_LINT
LINT_BOOLEAN_BEGIN
#endif/* TM_LINT */
    if (needFreePacket != TM_8BIT_ZERO)
#ifdef TM_LINT
LINT_BOOLEAN_END
#endif/* TM_LINT */
/*
 * 1. Error occured before we could call the device send function or
 * kick the transmit task, i.e:
 * link layer send function returned an error, or device is closed, or we
 * could not allocate a buffer to copy the data when scattered data could
 * not be sent, or data was corrupted in packet.
 * 2. Device driver send function returned an error.
 */
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    return errorCode;
}

/*
 * Send one packet to the device. This is the link post send function
 * used by Ethernet, Loop back, or Transparent link layer. Packet has
 * already been queued by tfDeviceSend().
 * Function called from tfDeviceSend() if no Treck transmit task is used,
 * or from tfXmitInterface() if a Treck transmit task is used.
 */
int tfDeviceSendOnePacket (ttPacketPtr packetPtr)
{
    ttPacketPtr         oldPacketPtr;
    ttDevSendFuncPtr    devSendFuncPtr;
    ttDeviceEntryPtr    devEntryPtr;
#ifdef TM_ERROR_CHECKING
    tt32Bit             errorCheckDataSize;
#endif /* TM_ERROR_CHECKING */
    int                 errorCode;

    devEntryPtr = packetPtr->pktDeviceEntryPtr;
    devSendFuncPtr = devEntryPtr->devSendFuncPtr;
#ifdef TM_ERROR_CHECKING
    errorCheckDataSize = packetPtr->pktChainDataLength;
#endif /* TM_ERROR_CHECKING */                     
    if (packetPtr->pktLinkDataLength != packetPtr->pktChainDataLength)
    {
        while ( packetPtr->pktLinkNextPtr != TM_PACKET_NULL_PTR )
        {
#ifdef TM_ERROR_CHECKING
            if ( errorCheckDataSize < packetPtr->pktLinkDataLength )
            {
                tfKernelError("tfDeviceSend", "Send Too Much Scattered Data");
            }
            errorCheckDataSize -= packetPtr->pktLinkDataLength;
#endif /* TM_ERROR_CHECKING */                     
            oldPacketPtr = packetPtr->pktLinkNextPtr;
            (void)(*(devSendFuncPtr))( 
                (ttUserInterface)devEntryPtr,
                (char TM_FAR *)(packetPtr->pktLinkDataPtr),
                (int)(packetPtr->pktLinkDataLength),
                TM_USER_BUFFER_MORE);
            packetPtr = oldPacketPtr;
        }
    }
/*
 * If a device transmit queue is used, (*(devSendFuncPtr)) will really be
 * tfDeviceSendBuffer(). tfDeviceSendBuffer() will return TM_EIO
 * if the buffer could not be either sent to the driver or stored in
 * the interface transmit queue, because the transmit
 * queue was full, and could not be emptied. Note that in that case
 * no part of the packet could have been given to the driver, and the entire
 * packet has been removed from the send queue by (*devSendFuncPtr)() (i.e
 * tfDeviceSendBuffer()).
 */
    errorCode = (*(devSendFuncPtr))(
                                   (ttUserInterface)devEntryPtr,
                                   (char TM_FAR *)(packetPtr->pktLinkDataPtr),
                                   (int)(packetPtr->pktLinkDataLength),
                                   TM_USER_BUFFER_LAST);
#ifdef TM_SNMP_MIB
    if (errorCode == TM_ENOERROR)
    {
        devEntryPtr->devOutOctets += packetPtr->pktChainDataLength;
    }
/*
 * In case of an error interface SNMP MIB out variables updated in
 * tfDeviceSendFailed(), itself called from either tfXmitInterface() or
 * tfDeviceSend() when this function returns an error.
 */
#endif /* TM_SNMP_MIB */
    return errorCode;
}

/*
 * This routine is used to call any other driver functions
 * (i.e. refresh receive pools)
 */
int tfIoctlInterface(ttUserInterface interfaceHandle, int flag,
                     void TM_FAR * optionPtr, int optionLen)
{
    ttDeviceEntryPtr devEntryPtr;
    int              retCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Lock the driver to provide single threaded access to the driver */
    tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
    if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
    {
        retCode = TM_ENOENT; /* Assume failure */
        if (flag & TM_DEV_IOCTL_EMPTY_XMIT_FLAG)
        {
            flag &= ~TM_DEV_IOCTL_EMPTY_XMIT_FLAG;
            if (devEntryPtr->devEmptyXmitFuncPtr != (ttDevEmptyXmitFuncPtr)0)
            {
                retCode = (*(devEntryPtr->devEmptyXmitFuncPtr))(
                                                            interfaceHandle);
            }
        }
        if (flag & TM_DEV_IOCTL_REFILL_POOL_FLAG)
        {
            flag &= ~TM_DEV_IOCTL_REFILL_POOL_FLAG;
            if (devEntryPtr->devRefillPoolFuncPtr != (ttDevRefillPoolFuncPtr)0)
            {
                retCode = (*(devEntryPtr->devRefillPoolFuncPtr))(
                                                            interfaceHandle);
            }
        }
        if (flag != 0)
        {
            if ( devEntryPtr->devIoctlFuncPtr != (ttDevIoctlFuncPtr)0 )
            {
                retCode = (*(devEntryPtr->devIoctlFuncPtr))(
                            interfaceHandle, flag, optionPtr, optionLen);
            }
        }
    }
    else
    {
        retCode = TM_ENXIO;
    }
/* Unlock device driver. Check if we need to call tfSendCompleteInterface() */
    tfDeviceUnlockSendComplete(devEntryPtr);
    return(retCode);
}

/*
 * tfValidInterface function description:
 *  Check that the Interface handle passed by the user is valid, i.e
 *  is in our list of interfaces.
 *
 * Parameter
 * checkDevEntryPtr Interface hande passed by the user
 * Return
 * 0                success 
 * TM_EINVAL        bad parameter
 */
int tfValidInterface (ttDeviceEntryPtr checkDevEntryPtr )
{
    int              errorCode;
    ttDeviceEntryPtr devEntryPtr;

    errorCode = TM_EINVAL;
/* Lock the device list */
    tm_call_lock_wait(&tm_context(tvDeviceListLock));
    devEntryPtr = tm_context(tvDeviceList);
#ifdef TM_SINGLE_INTERFACE_HOME
    if (    (devEntryPtr != TM_DEV_NULL_PTR)
         && (devEntryPtr == checkDevEntryPtr) )
    {
        errorCode = TM_ENOERROR;
    }
#else /* TM_SINGLE_INTERFACE_HOME */
    while (devEntryPtr != TM_DEV_NULL_PTR)
    {
        if (devEntryPtr == checkDevEntryPtr)
        {
            errorCode = TM_ENOERROR;
            break;
        }
        devEntryPtr = devEntryPtr->devNextDeviceEntry;
    }
#endif /* TM_SINGLE_INTERFACE_HOME */
    tm_call_unlock(&tm_context(tvDeviceListLock));
    return errorCode;
}

/*
 * tfValidConfigInterface function description:
 * Check that the Interface handle passed by the user is valid, i.e
 * is in our list of interfaces, and that the interface is configured
 * for the passed multihome index.
 *
 * Parameter
 * checkDevEntryPtr Interface hande passed by the user
 * Return
 * 0                success 
 * TM_EINVAL        bad parameter
 * TM_ENETDOWN      not configured
 */
int tfValidConfigInterface ( ttDeviceEntryPtr checkDevEntryPtr,
                             tt8Bit           mHomeIndex )
{
    int              errorCode;

    errorCode = tfValidInterface(checkDevEntryPtr);
    if (errorCode == TM_ENOERROR)
    {
        tm_call_lock_wait(&(checkDevEntryPtr->devLockEntry));
/* Check mHomeIndex parameter */
#ifdef TM_SINGLE_INTERFACE_HOME
        mHomeIndex = mHomeIndex;
        if ( !(   tm_ip_dev_conf_flag(checkDevEntryPtr, mHomeIndex)
                & TM_DEV_IP_CONFIG ) )
#else /* TM_SINGLE_INTERFACE_HOME */
        if ( (((tt16Bit) mHomeIndex) >= checkDevEntryPtr->devMhomeUsedEntries)
             || (!(   tm_ip_dev_conf_flag(checkDevEntryPtr, mHomeIndex)
                    & TM_DEV_IP_CONFIG )) )
#endif /* TM_SINGLE_INTERFACE_HOME */
        {
            errorCode = TM_ENETDOWN;
        }
        tm_call_unlock(&(checkDevEntryPtr->devLockEntry));
    }
    return errorCode;
}

/*
 * tfValidLinkLayer function description:
 *  Check that the link layer passed by the user is valid, i.e
 *  is in our list of link layers.
 *
 * Parameter
 * linkLayerHandle  Link layer handle passed by the user
 * Return
 * 0                success 
 * TM_EINVAL        bad parameter
 */
int tfValidLinkLayer (ttLinkLayerEntryPtr linkLayerHandle)
{
    ttLinkLayerEntryPtr linkLayerEntryPtr;
    int                 errorCode;

    errorCode = TM_EINVAL;
    tm_call_lock_wait(&tm_context(tvLinkLayerListLock));
    linkLayerEntryPtr = tm_context(tvLinkLayerListPtr);
    while (linkLayerEntryPtr != TM_LINK_NULL_PTR)
    {
        if ((ttLinkLayerEntryPtr)linkLayerHandle == linkLayerEntryPtr)
        {
            errorCode = TM_ENOERROR;
            break;
        }
        linkLayerEntryPtr = linkLayerEntryPtr->lnkNextPtr;
    }
    tm_call_unlock(&tm_context(tvLinkLayerListLock));
    return errorCode;
}

/*
 * tfCheckSetNetmask function description
 * 1. FOR LAN:
 *    . Check that Network mask is set or valid for LAN. If not set or not
 *      valid we will silently use class mask. (We will not accept a netmask
 *      of all ones, and netmask should have at least their first 8 bits set.)
 *    . Compute the  directed broadcast address, and store it in device.
 *    . If ipAddress matches the directed broadcast address, retur error.
 * 2. FOR Pt2Pt
 *    . netMask should be all 1's, but we allow the user to set their own
 *      netMask (if different from 0).
 * 3. Store netmask (possibly modified) in device.
 *
 *    return errorCode.
 */
static int tfCheckSetNetmask( ttDeviceEntryPtr devEntryPtr,
                              unsigned char    mHomeIndex)
{
    ttIpAddress     netMask;
    ttIpAddress     ipAddress;
    ttIpAddress     dBcastIpAddress;
    int             errorCode;

#ifdef TM_SINGLE_INTERFACE_HOME
    mHomeIndex = mHomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
    errorCode = TM_ENOERROR;
    tm_ip_copy(tm_ip_dev_mask(devEntryPtr, mHomeIndex), netMask);
    tm_ip_copy(tm_ip_dev_addr(devEntryPtr, mHomeIndex), ipAddress);
    if ( tm_ll_is_lan(devEntryPtr) )
    {
        if ( tm_ip_not_zero(ipAddress) )
        {
            if ( tm_ip_lan_netmask_invalid(netMask) )
            {
                netMask = tm_ip_class_net_mask(ipAddress);
            }
            tm_ip_copy( tm_ip_bld_d_broadcast( ((ttIpAddress)ipAddress),
                                               ((ttIpAddress)netMask)),
                        dBcastIpAddress);
            if (tm_ip_match(ipAddress, dBcastIpAddress))
            {
/* Reject configuration of directed broadcast address */
                errorCode = TM_EADDRNOTAVAIL;
            }
            else
            {
/* Store directed broadcast address */
                tm_ip_copy( dBcastIpAddress,
                            tm_ip_dev_dbroad_addr(devEntryPtr, mHomeIndex));
            }
        }
    }
    else
/* PPP, SLIP, or loopback network mask is all ones */
    {
/* Allow the user to use a netmask different from all ones, if they wish to */
        if (tm_ip_zero(netMask))
        {
/* Unless the user did not specify a netMask */
            tm_ip_copy(TM_IP_HOST_MASK, netMask);
        }
    }
/* Update netmask */
    if (errorCode == TM_ENOERROR)
    {
        tm_ip_copy( (ttIpAddress)netMask,
                    tm_ip_dev_mask(devEntryPtr,mHomeIndex));
    }
    return errorCode;
}

ttIpAddress tfDeviceDestIpAddress(ttDeviceEntryPtr devEntryPtr)
{
    ttIpAddress destIpAddress;

/* Remote IP address for PT2PT connection is in slot 0. */
    tm_ip_copy(devEntryPtr->devPt2PtPeerIpAddr, destIpAddress);
    if (tm_ip_zero(destIpAddress))
    {
/* If we don't know Pt2Pt other side's IP address, add one to our own */
        tm_ip_copy( tm_ip_dev_addr(devEntryPtr, 0),
                    destIpAddress );
/*
 * Following broken in several statements so that they do not exceed
 * line size limit on some compilers.
 */
/* Host order */
        tm_ip_copy( ntohl(destIpAddress),
                    destIpAddress );
/* Add 1 to in in host order */
        tm_ip_copy( (destIpAddress + 1),
                    destIpAddress );
/* Back to network order */
        tm_ip_copy( htonl(destIpAddress),
                    destIpAddress );
    }
    return destIpAddress;
}

/*
 * Free a buffer either owned by the user (device driver buffer), or by
 * the Treck stack.
 * Called from tfRecvInterface().
 * Never called with the device driver lock on.
 */
static void tfFreeDrvRecvBuffer ( ttDeviceEntryPtr devEntryPtr,
                                  ttPacketPtr      packetPtr,
                                  char    TM_FAR * dataPtr )
{
    if (    (packetPtr == (ttPacketPtr)0)
         && (devEntryPtr->devFreeRecvFuncPtr != (ttDevFreeRecvFuncPtr)0) )
    {
/*
 * User owns the buffer. Free user buffer. Make the user device driver
 * free function re-entrant by setting the device driver lock
 */
        tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
        (void)(*(devEntryPtr->devFreeRecvFuncPtr))(devEntryPtr, dataPtr);
        tm_unlock(&(devEntryPtr->devDriverLockEntry));
    }
    else
/* Treck owns the buffer (if any) */
    {
/* tfFreeDriverBuffer checks on zero pointer, and user ownership */
        (void)tfFreeDriverBuffer(packetPtr);
    }
}

/*
 * Configure an interface with an IP address / IP netmask.
 * Can only be used for first IP address configuration on the interface.
 * For additional multi-home IP addresses, use tfConfigInterface().
 */
int tfOpenInterface ( ttUserInterface interfaceHandle,
                      ttUserIpAddress ipAddress,
                      ttUserIpAddress netMask,
                      int             flags,
                      int             buffersPerFrameCount )
{
    return tfConfigInterface(interfaceHandle,
                             ipAddress,
                             netMask,
                             flags,
                             buffersPerFrameCount,
                             (unsigned char)0);
}


/* 
 * The send is completed (data is no longer being used by the driver).
 * Remove, and free the first packet in the device send queue.
 * Also, if the user is using either a transmit task, or a device driver
 * transmit ring, do some consitency checks, to make sure that we are not
 * freeing a packet that has not been transmitted yet.
 * VERY IMPORTANT:
 * . flag should be set to TM_DEV_SEND_COMPLETE_DRIVER if
 *   tfSendCompleteInterface is called from any device driver routine (
 *   in line send complete mechanism).
 * . flag should be set to TM_DEV_SEND_COMPLETE_APP if
 *   tfSendCompleteInterface is called from either a send task, or the main
 *   loop (tfWaitSentInterface(), or tfCheckSentInterface() mechanism).
 */
void tfSendCompleteInterface(ttUserInterface interfaceHandle,
                             int             devDriverLockFlag)
{
    ttPacketPtr       packetPtr;
    ttPacketPtr       nextPacketPtr;
    ttDeviceEntryPtr  devEntryPtr;
#ifdef TM_USE_INDRT
    tt8Bit            processSendComplete;
#endif /* TM_USE_INDRT */

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    packetPtr = TM_PACKET_NULL_PTR;
#ifdef TM_USE_INDRT
    processSendComplete = TM_8BIT_YES;
    if (devEntryPtr->devIndrtSendFuncPtr != (ttDevSendFuncPtr)0)
/* Device has been configured for INDRT, i.e tfUseIndrt() has been called. */
    {
        if (devDriverLockFlag & TM_DEV_SEND_COMPLETE_INDRT)
/* Called from INDRT (ISR) */
        {
/* Cannot process tfSendCompleteInterface at ISR level */
            processSendComplete = TM_8BIT_ZERO;
            if (devEntryPtr->devOutstandingSends != 0)
            {
                devEntryPtr->devOutstandingSends--;
#ifdef TM_ERROR_CHECKING
                if (devEntryPtr->devIndrtPosSends == 0)
                {
                    tfKernelError("tfSendCompleteInterface",
                                  "No INDRT packet when there should be one!");
                }
#endif /* TM_ERROR_CHECKING */
                devEntryPtr->devIndrtPosSends--;
                if (devEntryPtr->devIndrtPosSends != 0)
                {
/*
 * Call from INDRT for a non INDRT packet, make sure tfSendCompleteInterface()
 * is called later.
 */
                    devEntryPtr->devSendCompltCount++;
                }
/*
 * ELSE, INDRT packet, do nothing since INDRT packets are not really
 * queued to the device send queue.
 */
            }
#ifdef TM_ERROR_CHECKING
            else
            {
                tfKernelWarning("tfSendCompleteInterface", 
                                "Too many calls\n");
            }
#endif /* TM_ERROR_CHECKING */
        }
        else
        {
/* Not called from INDRT. Assume we can process the send complete here. */
            if (     devDriverLockFlag 
                 != (TM_DEV_SEND_COMPLETE_APP | TM_DEV_SEND_COMPLETE_DELAYED) )
/* 
 * We have not been through this routine before, and have not updated the 
 * INDRT variables yet.
 */
            {
                tm_kernel_set_critical;
                if (devEntryPtr->devOutstandingSends != 0)
                {
                    devEntryPtr->devOutstandingSends--;
                    if (devEntryPtr->devIndrtPosSends != 0)
                    {
                        devEntryPtr->devIndrtPosSends--;
                        if (devEntryPtr->devIndrtPosSends == 0)
                        {
/*
 * Bypass tfSendCompleteInterface for an INDRT packet, since INDRT
 * packets are not really queued to the send quue 
 */
                            processSendComplete = TM_8BIT_ZERO;
                        }
                    }
                    if (processSendComplete != TM_8BIT_ZERO)
/*
 * If we can process tfSendCompleteInterface(), and devSendCompltCount need
 * to be increased, do it here rather than below, since we need to
 * increase it in a critical section when INDRT is used.
 */
                    {
                        if (    (devDriverLockFlag != TM_DEV_SEND_COMPLETE_APP)
                             && (   devEntryPtr->devFreeRecvFuncPtr 
                                  != (ttDevFreeRecvFuncPtr)0) )
                        {
/* Increase devSendCompltCount in critical section, instead of below */
                            devEntryPtr->devSendCompltCount++;
/* No need to increase devSendCompltCount below anymore */
                            processSendComplete = TM_8BIT_ZERO;
                        }
                    }
                }
                else
                {
#ifdef TM_ERROR_CHECKING
                    tfKernelWarning("tfSendCompleteInterface", 
                                  "Spurious transmit done interrupt\n");
#endif /* TM_ERROR_CHECKING */
                    processSendComplete = TM_8BIT_ZERO;
                }
                tm_kernel_release_critical;
            }
            else
            {
/* 
 * We have been through this routine before, and have already updated the 
 * INDRT variables. Remove the SEND_COMPLETE_DELAYED flag. If set, it tells
 * us that the INDRT variables do not need to be updated, because they
 * had been updated before.
 */
                devDriverLockFlag = TM_DEV_SEND_COMPLETE_APP;
            }
        }
    }
    else
    {
/* 
 * Remove the SEND_COMPLETE_DELAYED flag. Only needed if INDRT had been 
 * configured for INDRT.
 */
        devDriverLockFlag &= ~TM_DEV_SEND_COMPLETE_DELAYED;
    }
    if (processSendComplete != TM_8BIT_ZERO)
#endif /* TM_USE_INDRT */
    {
        if (    (devDriverLockFlag == TM_DEV_SEND_COMPLETE_APP)
             || (devEntryPtr->devFreeRecvFuncPtr == (ttDevFreeRecvFuncPtr)0) )
        {
            if (devDriverLockFlag == TM_DEV_SEND_COMPLETE_APP)
/*
 * If tfSendCompleteInterface is called from an application (i.e. send
 * complete task), and not from the driver, then the device driver is not
 * locked and we need to lock it.
 */
            {
                tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
            }
            if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
            {
                packetPtr = devEntryPtr->devSendQueuePtr;
                if (packetPtr != TM_PACKET_NULL_PTR)
                {
#ifdef TM_ERROR_CHECKING
/*
 * We are checking that we are not freeing a packet that has not
 * been transmitted yet, i.e user calling tfSendCompleteInterface() too
 * many times, or calling tfSendCompleteInterface() for a packet that
 * it could not transmit.
 * We do a consistency check on the transmit task queue
 * if a transmit task is used. We cannot allow the user to free a
 * packet that has not been transmitted yet.
 */
/* Transmit task used, and transmit task queue non empty */
                    if (    (    devEntryPtr->devXmitTaskPacketPtr
                              != TM_PACKET_NULL_PTR )
/* and Trying to free the packet at the head of the transmit task queue */
                         && ( packetPtr == devEntryPtr->devXmitTaskPacketPtr) )
                    {
                        packetPtr = TM_PACKET_NULL_PTR;
                        tfKernelError("tfSendCompleteInterface",
                          "freeing a packet that has not been transmitted yet\n");
                    }
                    else
#endif /* TM_ERROR_CHECKING */
                    {
#ifdef TM_SNMP_MIB
                        devEntryPtr->devOutQLen--;
#endif /* TM_SNMP_MIB */
/* Next packet in the device send queue */
                        nextPacketPtr = packetPtr->pktChainNextPtr;
/* If we have no more packets in the queue, then null the last packetPtr */
                        if (nextPacketPtr == TM_PACKET_NULL_PTR)
                        {
                            devEntryPtr->devSendQueueLastPtr = 
                                                            TM_PACKET_NULL_PTR;
                        }
/* Remove current packet from the device send queue */
                        devEntryPtr->devSendQueuePtr = nextPacketPtr;
/*
 * Need to zero this field, just in case the send queue head pointer jumps
 * ahead of the transmit packet pointer. Could happen if user calls
 * tfSendCompleteInterface too many times.
 */
                        packetPtr->pktChainNextPtr = (ttPacketPtr)0;
/* Free the packet later with the lock off. */
                    }
                }
                if (    (devEntryPtr->devEmptyXmitFuncPtr !=
                         (ttDevEmptyXmitFuncPtr)0)
                     && (!(devEntryPtr->devFlag & TM_DEV_XMITING)) )
/*
 * If there is a transmit queue, and we are not in the process of
 * transmitting, empty the ring of transmit buffers
 */
                {
                    (void)(*(devEntryPtr->devEmptyXmitFuncPtr))(interfaceHandle);
                }
            }
            if (devDriverLockFlag == TM_DEV_SEND_COMPLETE_APP)
            {
/* Unlock the device driver lock */
                tm_unlock(&(devEntryPtr->devDriverLockEntry));
            }
            tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        }
        else
        {
            devEntryPtr->devSendCompltCount++;
        }
    }
}

#ifdef TM_USE_DRV_ONE_SCAT_SEND
/* 
 * The send is completed (data is no longer being used by the driver).
 * Remove, and free the given packet in the device send queue.
 * VERY IMPORTANT:
 * . flag should be set to TM_DEV_SEND_COMPLETE_DRIVER if
 *    tfSendCompletePacketInterface is called from any device driver routine 
 *    (in line send complete mechanism).
 * . flag should be set to TM_DEV_SEND_COMPLETE_APP if
 *    tfSendCompletePacketInterface is called from either a send task, or the 
 *    main loop (tfWaitSentInterface(), or tfCheckSentInterface() mechanism).
 */
void tfSendCompletePacketInterface(ttUserInterface interfaceHandle,
                                   ttUserPacketPtr packetUPtr,
                                   int             devDriverLockFlag)
{
    ttPacketPtr       packetPtr;
    ttPacketPtr       sendQPacketPtr;
    ttPacketPtr       nxtQPacketPtr;
    ttPacketPtr       prevQPacketPtr;
    ttDeviceEntryPtr  devEntryPtr;
    tt8Bit            found;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    packetPtr = (ttPacketPtr)packetUPtr;
    found = TM_8BIT_ZERO;
/* 
 * Function called from application, or from device driver but not with
 * a device driver recv buffer
 */
    if (    (devDriverLockFlag == TM_DEV_SEND_COMPLETE_APP)
         || (devEntryPtr->devFreeRecvFuncPtr == (ttDevFreeRecvFuncPtr)0) )
    {
        if (devDriverLockFlag == TM_DEV_SEND_COMPLETE_APP)
/*
 * If tfSendCompleteInterface is called from an application (i.e. send
 * complete task), and not from the driver, then the device driver is not
 * locked and we need to lock it.
 */
        {
            tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
        }
        if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
        {
            sendQPacketPtr = devEntryPtr->devSendQueuePtr;
            prevQPacketPtr = TM_PACKET_NULL_PTR;
            while (sendQPacketPtr != TM_PACKET_NULL_PTR)
            {
/* Next packet in the device send queue */
                nxtQPacketPtr = sendQPacketPtr->pktChainNextPtr;
                if (sendQPacketPtr == packetPtr)
                {
#ifdef TM_SNMP_MIB
                    devEntryPtr->devOutQLen--;
#endif /* TM_SNMP_MIB */
/* update last packetPtr, if pointed at the packet we are removing */
                    if (devEntryPtr->devSendQueueLastPtr == packetPtr)
                    {
                        devEntryPtr->devSendQueueLastPtr = prevQPacketPtr;
                    }
/* Remove current packet from the device send queue */
                    if (prevQPacketPtr == TM_PACKET_NULL_PTR)
                    {
                        devEntryPtr->devSendQueuePtr = nxtQPacketPtr;
                    }
                    else
                    {
                        prevQPacketPtr->pktChainNextPtr = nxtQPacketPtr;
                    }
                    packetPtr->pktChainNextPtr = (ttPacketPtr)0;
/* Free the packet later with the lock off. */
                    found = TM_8BIT_YES;
                    break;
                }
                prevQPacketPtr = sendQPacketPtr;
                sendQPacketPtr = nxtQPacketPtr;
            }
            if (    (devEntryPtr->devEmptyXmitFuncPtr !=
                     (ttDevEmptyXmitFuncPtr)0)
                 && (!(devEntryPtr->devFlag & TM_DEV_XMITING)) )
/*
 * If there is a transmit queue, and we are not in the process of
 * transmitting, empty the ring of transmit buffers
 */
            {
                (void)(*(devEntryPtr->devEmptyXmitFuncPtr))(interfaceHandle);
            }
        }
        if (devDriverLockFlag == TM_DEV_SEND_COMPLETE_APP)
        {
/* Unlock the device driver lock */
            tm_unlock(&(devEntryPtr->devDriverLockEntry));
        }
        if (found)
        {
            tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        }
    }
    else
    {
/* 
 * tfSendCompletePacketInterface() is called from the driver, and
 * the buffer is a device driver buffer (ping echo reply for example, with
 * a device driver using its own buffers).
 * We cannot free the packet here, othwerwise a deadlock could occur.
 * Postpone freeing the packet.
 */
        packetPtr->pktUserFlags |= TM_PKTF_USER_DEV_SEND_CMPLT;
        devEntryPtr->devSendCompltPacketCount++;
    }
}

/*
 * tfSendCompletePacketsInterfaceUnlock function description
 * Called from tfDeviceUnlockSendComplete (from either tfIoctlInterface(),
 * tfDeviceClose(), or tfDeviceSend()) with the device driver lock on, 
 * when send complete on one of more packets have been postponed. Remove, and
 * free all the packets with the TM_PTKF_USER_DEV_SEND_CMPLT flag set, up
 * to packetCount. Unlock the device driver lock.
 */
static void tfSendCompletePacketsInterfaceUnlock( ttDeviceEntryPtr devEntryPtr,
                                                  int              packetCount )
{
    ttPacketPtr       packetPtr;
    ttPacketPtr       sendQPacketPtr;
    ttPacketPtr       nxtQPacketPtr;
    ttPacketPtr       prevQPacketPtr;

    packetPtr = TM_PACKET_NULL_PTR; /* packet to free */
    if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
    {
        sendQPacketPtr = devEntryPtr->devSendQueuePtr;
        prevQPacketPtr = TM_PACKET_NULL_PTR;
        while ((sendQPacketPtr != TM_PACKET_NULL_PTR) && (packetCount != 0))
        {
/* Next packet in the device send queue */
            nxtQPacketPtr = sendQPacketPtr->pktChainNextPtr;
            if (sendQPacketPtr->pktUserFlags & TM_PKTF_USER_DEV_SEND_CMPLT)
            {
#ifdef TM_SNMP_MIB
                devEntryPtr->devOutQLen--;
#endif /* TM_SNMP_MIB */
/* update last packetPtr, if pointed at the packet we are removing */
                if (devEntryPtr->devSendQueueLastPtr == sendQPacketPtr)
                {
                    devEntryPtr->devSendQueueLastPtr = prevQPacketPtr;
                }
/* Remove current packet from the device send queue */
                if (prevQPacketPtr == TM_PACKET_NULL_PTR)
                {
                    devEntryPtr->devSendQueuePtr = nxtQPacketPtr;
                }
                else
                {
                    prevQPacketPtr->pktChainNextPtr = nxtQPacketPtr;
                }
/* Free the packet later with the lock off, chain in all the packets to free. */
                sendQPacketPtr->pktChainNextPtr = packetPtr;
                packetPtr = sendQPacketPtr;
                packetCount--;
            }
            else
            {
/* 
 * Update prevQPacketPtr, if we did not remove the current packet from the 
 * queue.
 */
                prevQPacketPtr = sendQPacketPtr;
            }
            sendQPacketPtr = nxtQPacketPtr;
        }
        if (    (devEntryPtr->devEmptyXmitFuncPtr !=
                 (ttDevEmptyXmitFuncPtr)0)

                 && (!(devEntryPtr->devFlag & TM_DEV_XMITING)) )
/*
 * If there is a transmit queue, and we are not in the process of
 * transmitting, empty the ring of transmit buffers
 */
        {
            (void)(*(devEntryPtr->devEmptyXmitFuncPtr))(
                                               (ttUserInterface)devEntryPtr);
        }
    }
/* Unlock the device driver lock */
    tm_unlock(&(devEntryPtr->devDriverLockEntry));
    tfFreeChainPacket(packetPtr, TM_SOCKET_UNLOCKED);
}
#endif /* TM_USE_DRV_ONE_SCAT_SEND */

/*
 * Check to see if data has been sent and is waiting to be
 * freed.
 * When tfCheckSentInterface returns 0, the user
 * can then call tfSendCompleteInterface() so that the stack
 * can free the buffer holding the data that has been sent.
 * Returns TM_ENOERROR    if there is data sent, and ready to be freed.
 *         TM_EWOULDBLOCK if There is no data sent
 */
int tfCheckSentInterface(ttUserInterface interfaceHandle)
{
    return tfCheckEventInterface(
                        &((ttDeviceEntryPtr)interfaceHandle)->devSentEvent);
}

/*
 * tfNotifyInterfaceIsr() function description
 * Function Called by driver ISR routine.
 * Deprecates tfNotifyReceiveInterfaceIsr() and tfNotifySentInterfaceIsr()
 * VERY IMPORTANT: should be only called once per ISR.
 *               Replaces both tfNotifyRecvInterfaceIsr(),
 *               and tfNotifySentInterfaceIsr() which are now both deprecated.
 * Notify the user with the number of packets received in one ISR,
 * and the number of packets that have been transmitted by the chip.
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
void tfNotifyInterfaceIsr ( ttUserInterface interfaceHandle,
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
#ifdef TM_USE_INDRT
    int              indrtSend;
#endif /* TM_USE_INDRT */

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
#ifdef TM_USE_INDRT
    if (    (numberSendCompletePackets != 0)
         && (devEntryPtr->devIndrtSendFuncPtr != (ttDevSendFuncPtr)0) )
    {
        indrtSend = tfIndrtSentIsr(interfaceHandle, numberSendCompletePackets);
        if (indrtSend)
        {
            numberSendCompletePackets--;
        }
    }
#endif /* TM_USE_INDRT */
    flag = flag; /* Unused parameter */
    recvEventEntryPtr = &(devEntryPtr->devRecvEvent);
    sentEventEntryPtr = &(devEntryPtr->devSentEvent);
/*
 * Save numbers of recv event counts. This tells us whether the recv task
 * has backed up work.
 */
    savRecvEventCount = recvEventEntryPtr->eventCount;
/*
 * Save numbers of sent event counts. This tells us wheter the send complete
 * task has backed up work.
 */
    savSentEventCount = sentEventEntryPtr->eventCount;
    if (numberRecvPackets != 0)
    {
        recvEventEntryPtr->eventCount = (tt16Bit)(
                                             recvEventEntryPtr->eventCount
                                           + (tt16Bit)numberRecvPackets );
    }
    devPacketsNotified = 0;
    if (numberSendCompletePackets != 0)
    {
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
    }
/*
 * Since the OS could re-enable the interrupt when we post from the ISR,
 * we postpone posting to the tasks up to the end of this routine, so that
 * all our variable updates are protected from another ISR call.
 */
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
        tm_kernel_isr_post_recv_event(&(recvEventEntryPtr->eventUnion));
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
        tm_kernel_isr_post_sent_event(&(sentEventEntryPtr->eventUnion));
    }
}

/*
 * Check to see if data is waiting to be received
 * When tfCheckReceiveInterface returns 0, the user
 * can then call tfRecvInterface() so
 * that the stack can retrieve the data ready to be received.
 * Returns TM_ENOERROR    if there is data to be received,
 *         TM_EWOULDBLOCK if There is no data to be received
 */
int tfCheckReceiveInterface(ttUserInterface interfaceHandle)
{
    return tfCheckEventInterface(
                        &((ttDeviceEntryPtr)interfaceHandle)->devRecvEvent);
}

/*
 * Common routine called by either tfCheckSentInterface() or
 * tfCheckRecvInterface(), or tfCheckXmitInterface().
 */
int tfCheckEventInterface(ttEventEntryPtr eventEntryPtr)
{
    int    status;

    tm_kernel_set_critical;
    if (eventEntryPtr->eventCount != (tt16Bit)0)
    {
        eventEntryPtr->eventCount--;
        tm_kernel_release_critical;
        status = TM_ENOERROR;
    }
    else
    {
        tm_kernel_release_critical;
        status = TM_EWOULDBLOCK;
    }
    return status;
}

/*
 * Wait for incoming data, if there is none, then wait
 * When tfWaitReceiveInterface() returns, the user can then call
 * tfRecvInterface() so that the stack can retrieve the data ready to be
 * received.
 * VERY IMPORTANT:
 * Can only be used when there is a separate receive task, and TM_TASK_RECV
 * is defined in trsystem.h.
 */
#ifdef TM_RECV_PEND_ISR_POST_NEEDED
int tfWaitReceiveInterface(ttUserInterface interfaceHandle)
{
    return tfWaitEventInterface(
                        &(((ttDeviceEntryPtr)interfaceHandle)->devRecvEvent));
}
#endif /* TM_RECV_PEND_ISR_POST_NEEDED */

/*
 * Wait for data to be transmitted, if no data has been transmitted, then wait
 * When tfWaitSentInterface returns, the user can then call
 * tfSendCompleteInterface() so that the stack can free the buffer
 * holding the data that has been sent.
 * VERY IMPORTANT:
 * Can only be used when there is a separate send complete task, and
 * TM_TASK_SEND is defined in trsystem.h
 */
#ifdef TM_SENT_PEND_ISR_POST_NEEDED
int tfWaitSentInterface(ttUserInterface interfaceHandle)
{
    return tfWaitEventInterface(
                        &(((ttDeviceEntryPtr)interfaceHandle)->devSentEvent));
}
#endif /* TM_SENT_PEND_ISR_POST_NEEDED */


#ifdef TM_PEND_EVENT_NEEDED
/*
 * Common routine called by tfWaitReceiveInterface(), or tfWaitSentInterface()
 * or tfWaitXmitInterface().
 * While event count is 0, pend on the event.
 */
int tfWaitEventInterface(ttEventEntryPtr eventEntryPtr)
{
    tm_kernel_set_critical;
    while (eventEntryPtr->eventCount == 0)
    {
        tm_kernel_release_critical;
        tm_kernel_pend_event(&eventEntryPtr->eventUnion);
        tm_kernel_set_critical;
    }
    eventEntryPtr->eventCount--;
    tm_kernel_release_critical;
    return TM_ENOERROR;
}
#endif /* TM_PEND_EVENT_NEEDED */


/*
 * tfDeviceSendFailed() function description.
 * Function called from tfDeviceSend() if no Treck transmit task is used,
 * or from tfXmitInterface() if a Treck transmit task is used,
 * when the link post send function returns an error.
 * If a device transmit queue is used, and the returned errorCode from
 * tfDeviceSendBuffer() is TM_ENOBUFS, then the device transmit
 * queue logic dropped a whole packet, and the Treck stack will
 * remove the packet from the send queue, and free it in this routine.
 * If a device transmit queue is used, and returns TM_EIO, the device
 * transmit queue interface guarantees that at least the first buffer was
 * sent, and the last buffer in the packet was sent or queued, and the
 * Treck stack will NOT remove the packet from the send queue in this routine.
 * If no device transmit queue is used, then the last buffer
 * in the packet was not sent by the driver, and the Treck
 * stack will remove the packet from the send queue, and free it in this
 * routine.
 * . If no device transmit queue is used (i.e device driver returned an error
 *   on the last buffer of the packet), or if the errorCode is TM_ENOBUFS
 *   (i.e the device transmit queue logic dropped a whole packet),
 *   dequeue and free the last packet queued to the device send queue.
 * . In all cases, update the interface SNMP MIB out error variables.
 * Parameters
 * devEntryPtr      Pointer to device entry (as returned by tfAddInterface())
 * packetPtr        pointer to packet that did not get sent by the driver
 * errorCode        error returned by either tfDeviceSendBuffer() or the
 *                  device driver send function
 * Return
 * TM_EIO           Part of the packet got sent.
 * TM_ENOBUFS       Packet did not get sent at all.
 */
int tfDeviceSendFailed ( ttDeviceEntryPtr devEntryPtr,
                         ttPacketPtr      packetPtr,
                         int              errorCode,
                         tt8BitPtr        needFreePacketPtr )
{
    ttPacketPtr queuePacketPtr;
#ifdef TM_ERROR_CHECKING
    int         kernelError;
#endif /* TM_ERROR_CHECKING */

/*
 * If device xmit queue is used, it returns TM_EIO for a partial copy
 * of the packet, or TM_ENOBUFS if it did not call the driver send routine
 * with any part of the packet. So if a device transmit queue is used
 * and the error code is not TM_ENOBUFS (i.e it is TM_EIO), then the
 * packet should not be dequeued, and freed here, but rather when
 * tfSendCompleteInterface() is called when the last part of the
 * buffer is sent.
 */
    if (    ( errorCode == TM_ENOBUFS)
         || ( devEntryPtr->devXmitEntryPtr == (ttDevXmitEntryPtr)0) )
/*
 * Either we did not use the device xmit queue, and the device driver
 * returned an error on the last part of the packet, or we did not send any
 * part of a packet when using the device xmit queue
 */
    {
/*
 * Because of the device driver lock, we know that the packet that we
 * failed to send, should be at the end of the send queue, unless the
 * tfSendCompleteInterface() was called inside the device driver function
 * for the failed packet (device driver copies the packet and calls
 * tfSendCompleteInterface from the driver send function for the current
 * packet).
 */
        if (packetPtr == devEntryPtr->devSendQueueLastPtr)
/* Our packet still at the end of the send queue */
        {
#ifdef TM_ERROR_CHECKING
            kernelError = TM_8BIT_ZERO;
#endif /* TM_ERROR_CHECKING */
/* Look for Previous to last packet in the send queue */
            queuePacketPtr = devEntryPtr->devSendQueuePtr;
            if (queuePacketPtr == packetPtr)
            {
/* We were the only packet in the queue */
                devEntryPtr->devSendQueuePtr = TM_PACKET_NULL_PTR;
                devEntryPtr->devSendQueueLastPtr = TM_PACKET_NULL_PTR;
            }
            else
            {
#ifdef TM_ERROR_CHECKING
/*
 * Because sendQueueLastPtr is non null, then sendQueuePtr should also
 * be non null.
 */
                if (queuePacketPtr == (ttPacketPtr)0)
                {
                    tfKernelError("tfDeviceSendFailed",
                                  "Corrupted sendQueuePtr\n");
                    kernelError = TM_8BIT_YES;
                }
                else
#endif /* TM_ERROR_CHECKING */
                {
                    while (    (queuePacketPtr != (ttPacketPtr)0)
                            && (queuePacketPtr->pktChainNextPtr != packetPtr) )
                    {
                        queuePacketPtr = queuePacketPtr->pktChainNextPtr;
                    }
/* Make the previous to last packet in the queue, the last in the queue */
#ifdef TM_ERROR_CHECKING
/*
 * Because sendQueueLast is non null, there should be a packet in the
 * send queue pointing to it
 */
                    if (queuePacketPtr == (ttPacketPtr)0)
                    {
                        tfKernelError("tfDeviceSendFailed",
                                      "corrupted send Queue Chain\n");
                        kernelError = TM_8BIT_YES;
                    }
                    else
#endif /* TM_ERROR_CHECKING */
                    {
/* Make the previous packet in the send queue the last packet */
                        queuePacketPtr->pktChainNextPtr = TM_PACKET_NULL_PTR;
                        devEntryPtr->devSendQueueLastPtr = queuePacketPtr;
                    }
                }
            }
            packetPtr->pktChainNextPtr = TM_PACKET_NULL_PTR;
#ifdef TM_SNMP_MIB
            devEntryPtr->devOutQLen--;
#endif /* TM_SNMP_MIB */
#ifdef TM_ERROR_CHECKING
            if ( kernelError == TM_8BIT_ZERO )
#endif /* TM_ERROR_CHECKING */
            {
/* Indicate that the packet needs to be freed-up. */
                *needFreePacketPtr = TM_8BIT_YES;
            }
        }
        if ( devEntryPtr->devXmitEntryPtr == (ttDevXmitEntryPtr)0 )
        {
/*
 * If the device driver send function failed, when no device transmit queue
 * is used, return TM_EIO
 */
            errorCode = TM_EIO;
        }
    }
/* Update SNMP MIB interface out errors */
#ifdef TM_SNMP_MIB
    if (errorCode == TM_ENOBUFS)
    {
        devEntryPtr->devOutDiscards++;
    }
    else
    {
        devEntryPtr->devOutErrors++;
    }
#endif /* TM_SNMP_MIB */
    return errorCode;
}

/*
 * Called from the driver open function to query for the maximum number
 * of scattered buffers in one send.
 * Returns:
 * > 0              Maximum number of buffers in a send
 * TM_DEV_ERROR     Invalid interface handle
 */
int tfInterfaceScatterCount( ttUserInterface interfaceHandle )
{
  ttDeviceEntryPtr devEntryPtr;
  int              retCode;

  retCode = TM_DEV_ERROR; /* assume failure */
  devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
  if ( tfValidInterface(devEntryPtr) == TM_ENOERROR )
  {
      retCode = devEntryPtr->devScatterExtraCount + 1;
  }
  return retCode;
}

/*
 * Common code to open a non point to point Link Layer device
 * Either insert new configuration in routing table or query
 * a DHCP/BOOTP server.
 */
int tfLinkOpen(void TM_FAR *interfaceId, unsigned char multiHomeIndex)
{
    ttDeviceEntryPtr    devEntryPtr;
    int                 errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceId;
    if ( tm_16bit_bits_not_set( devEntryPtr->devFlag,
                                TM_DEV_IP_DHCP|TM_DEV_IP_BOOTP ) )
    {
/* Static configuration: Add it to our local routing table */
        errorCode = tfDeviceStart(devEntryPtr, multiHomeIndex);
    }
    else
    {
/* DHCP/BOOTP configuration: call BOOTP/DHCP configuration */
        if (devEntryPtr->devBootFuncPtr != (ttDevBootFuncPtr)0)
        {
            errorCode = (*(devEntryPtr->devBootFuncPtr))( interfaceId,
                                                          TM_LL_OPEN_STARTED,
                                                          multiHomeIndex );
        }
        else
        {
            errorCode = TM_EPERM;
        }
    }
    return errorCode;
}

/*
 * Free a user device driver buffer (allocated with either tfGetEthernetBuffer
 * of tfGetDriverBuffer)
 */
int tfFreeDriverBuffer (ttUserBuffer userBuffer)
{
    int retCode;

/* PARAMETER CHECK */
    if (    (userBuffer != (ttUserBuffer)0)
         && ( (   ((ttPacketPtr)userBuffer)->pktUserFlags
                & TM_PKTF_USER_DEV_OWNS ) ) )
    {
        ((ttPacketPtr)userBuffer)->pktUserFlags &= ~TM_PKTF_USER_DEV_OWNS;
/* Parameter is non null, and user device owns the packet */
        tfFreePacket((ttPacketPtr)userBuffer, TM_SOCKET_UNLOCKED);
        retCode = TM_ENOERROR;
    }
    else
    {
/* Parameter is null, or user did not own the packet */
        retCode = TM_DEV_ERROR;
    }
    return retCode;
}

/* Unlock device driver. Check if we need to call tfSendCompleteInterface() */
void tfDeviceUnlockSendComplete ( ttDeviceEntryPtr devEntryPtr )
{
    int sendCompltCount;
#ifdef TM_USE_DRV_ONE_SCAT_SEND
    int sendCompltPacketCount;
#endif /* TM_USE_DRV_ONE_SCAT_SEND */

#ifdef TM_USE_INDRT
/* 
 * If using INDRT, need to be critical, as devSendCompltCount could be
 * increased elsewhere in INDRT context, i.e. ISR level.
 */
    tm_kernel_set_critical;
#endif /* TM_USE_INDRT */
    sendCompltCount = devEntryPtr->devSendCompltCount;
    devEntryPtr->devSendCompltCount = 0;
#ifdef TM_USE_DRV_ONE_SCAT_SEND
    sendCompltPacketCount = devEntryPtr->devSendCompltPacketCount;
    devEntryPtr->devSendCompltPacketCount = 0;
#endif /* TM_USE_DRV_ONE_SCAT_SEND */
#ifdef TM_USE_INDRT
    tm_kernel_release_critical;
#endif /* TM_USE_INDRT */
#ifdef TM_USE_DRV_ONE_SCAT_SEND
    if (sendCompltPacketCount != 0)
    {
        tfSendCompletePacketsInterfaceUnlock( devEntryPtr,
                                              sendCompltPacketCount );
    }
    else
    {
        tm_unlock(&(devEntryPtr->devDriverLockEntry));
    }
#else /* !TM_USE_DRV_ONE_SCAT_SEND */
    tm_unlock(&(devEntryPtr->devDriverLockEntry));
#endif /* !TM_USE_DRV_ONE_SCAT_SEND */
    while (sendCompltCount != 0)
    {
        tfSendCompleteInterface( (ttUserInterface)devEntryPtr,
                                   TM_DEV_SEND_COMPLETE_APP
#ifdef TM_USE_INDRT
                                 | TM_DEV_SEND_COMPLETE_DELAYED 
#endif /* TM_USE_INDRT */
                                 );
        sendCompltCount--;
    }
}
