/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: common socket interface for DHCP and BOOTP
 *
 * Filename: trbtdhcp.c
 * Author: Odile
 * Date Created: 06/24/98
 *
 * Modification History
 * Date: $Date:   Oct 22 2002 09:48:48  $
 * Author:
 * Version:  $Revision:   1.6  $
 * Description:
 *
 */
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "ucos.h"
#include "trsocket.h"
/* HDI includes */
#include "hditype.h"

#ifdef CDI
#include "nwtype.h"
#include "nwapi.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#include "apiofs.h"
#include "ip_util.h"
#endif

/* intermodule includes */
#include "coredbg.h"

/* intramodule includes */
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#include "trdebug.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT            
#include "coresal.h" 
#endif


/*
 * Local variables
 */
#ifdef TRECK_DHCP_CLIENT_CDI
#define BOOTP_BROADCAST_FLAG 0x8000
#endif

/*
 * Maximum amount of time (in seconds) to wait before retransmitting a
 * DHCP Discover or Request.
 */
#define TM_BOOT_MAX_DELAY 64

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define IFNAMSIZ 16
struct	ifreq {
	char	ifr_name[IFNAMSIZ];		/* if name, e.g. "en0" */
	union {
		struct	sockaddr ifru_addr;
		struct	sockaddr ifru_dstaddr;
		struct	sockaddr ifru_broadaddr;
		short	ifru_flags[2];
		unsigned long	ifru_metric;
		unsigned long	ifru_mtu;
		int	ifru_phys;
		int	ifru_media;
		char *	ifru_data;
		int	ifru_cap[2];
	} ifr_ifru;
#define	ifr_addr	ifr_ifru.ifru_addr	/* address */
#define	ifr_dstaddr	ifr_ifru.ifru_dstaddr	/* other end of p-to-p link */
#define	ifr_broadaddr	ifr_ifru.ifru_broadaddr	/* broadcast address */
#define	ifr_flags	ifr_ifru.ifru_flags[0]	/* flags (low 16 bits) */
#define	ifr_flagshigh	ifr_ifru.ifru_flags[1]	/* flags (high 16 bits) */
#define	ifr_metric	ifr_ifru.ifru_metric	/* metric */
#define	ifr_mtu		ifr_ifru.ifru_mtu	/* mtu */
#define ifr_phys	ifr_ifru.ifru_phys	/* physical wire */
#define ifr_media	ifr_ifru.ifru_media	/* physical media */
#define	ifr_data	ifr_ifru.ifru_data	/* for use by interface */
#define	ifr_reqcap	ifr_ifru.ifru_cap[0]	/* requested capabilities */
#define	ifr_curcap	ifr_ifru.ifru_cap[1]	/* current capabilities */
};
#endif

/*
 * Local functions
 */

static void TM_CODE_FAR tfBtRecvCB(int  socketDescriptor,
                                   int  socketCBFlags);

static ttBtEntryPtr tfBtMatchByXid ( ttBtEntryPtrPtr btEntryPtrPtr,
                                     int             max,
                                     tt32Bit         xid );

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
int tfGetNwTypeFromIFName (tt8Bit *ifName, tt32Bit *nwDevType);
#endif

/*
 * tfBtOpenSocket function description:
 *
 * 1. Open a UDP socket and bind it to the UDP BOOTP client port
 * 2. register a receive call back function tfBtRecvCB() which will be
 *    called every time a BOOTP or DHCP packet is received for the
 *    BOOTP or DHCP client.
 *
 * NO Parameter
 *
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EADDRINUSE    A UDP socket is already bound to the UDP port
 * TM_EMFILE        No more sockets
 */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
 int tfBtOpenSocket (tt8Bit *ifName)
 #else
int tfBtOpenSocket (void)
#endif
{
    int                 socketDescriptor;
#ifdef TRECK_DHCP_CLIENT_CDI
    struct sal_sockaddr_in address;
    int broadcast = 1;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    struct ifreq ifr;
    tt32Bit nwDevType;
    int reuse = 1;
#endif    
#else
    struct sockaddr_in  address;
#endif

    int                 errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockInPtr = &address;
    
#ifdef TRECK_DHCP_CLIENT_CDI
    socketDescriptor = sal_socket(AF_INET, SOCK_DGRAM, IP_PROTOUDP);    

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    /* Enable SO_BINDTODEVICE to bind the socket to corresponding interface */
    memset(&ifr, 0, sizeof(ifr));

    snprintf(ifr.ifr_name, strlen(ifName) +1, ifName);
    
    if(sal_setsockopt(socketDescriptor, SAL_SOL_SOCKET, SAL_SO_BINDTODEVICE ,(void *)&ifr, sizeof(ifr))<0)
    {            
        errorCode = TM_SOCKET_ERROR;
#ifdef TM_ERROR_CHECKING
        /* Should not happen */
        tfKernelWarning("tfBtOpenSocket", "setsockopt to broadcast failed");
#endif /* TM_ERROR_CHECKING */
        goto openBootSocketExit;
    }       

  /* Set the socket to allow reuse to avoid bind errno 48 (address in use) in case of multi-interface support where
       2 sockets (1 per interface) will use the same address*/
    if((sal_setsockopt(socketDescriptor,
                       SAL_SOL_SOCKET,
                       SAL_SO_REUSEADDR,
                       &reuse,
                       sizeof(reuse))) == -1)
    {
        errorCode = TM_SOCKET_ERROR;
#ifdef TM_ERROR_CHECKING
        /* Should not happen */
        tfKernelWarning("tfBtOpenSocket", "setsockopt to broadcast failed");
#endif /* TM_ERROR_CHECKING */
        goto openBootSocketExit;
    }

#endif
    /* Set the socket to allow broadcasting */
    if((sal_setsockopt(socketDescriptor,
                       SAL_SOL_SOCKET,
                       SAL_SO_BROADCAST,
                       &broadcast,
                       sizeof(broadcast))) == -1)
    {
        errorCode = TM_SOCKET_ERROR;
#ifdef TM_ERROR_CHECKING
        /* Should not happen */
        tfKernelWarning("tfBtOpenSocket", "setsockopt to broadcast failed");
#endif /* TM_ERROR_CHECKING */
        goto openBootSocketExit;
    }    
#else
    socketDescriptor = socket(PF_INET, SOCK_DGRAM, IP_PROTOUDP);
#endif


    if (socketDescriptor == TM_SOCKET_ERROR)
    {
        errorCode = socketDescriptor;
        goto openBootSocketExit;
    }
/*
 * bind to the port
 */
    address.sin_family = PF_INET;
    address.sin_port = TM_BOOTPC_PORT; /* network byte order */
    tm_ip_copy(TM_IP_ZERO, address.sin_addr);

#ifdef TRECK_DHCP_CLIENT_CDI
    errorCode = sal_bind(socketDescriptor,
                         &address,
                         sizeof(struct sal_sockaddr_in));
#else
    errorCode = bind(socketDescriptor ,
                     tempSockAddr.sockPtr,
                     sizeof(struct sockaddr_in));
#endif

    if (errorCode == TM_SOCKET_ERROR)
    {
        goto openBootSocketExit;
    }
/*
 * NOTE: We keep the TTL at its default value for a socket to allow
 * usage of relay agent
 */
#ifdef TRECK_DHCP_CLIENT_CDI
    errorCode = sal_register_socket_cb(socketDescriptor,
                                       tfBtRecvCB,
                                       TM_CB_RECV);

#else
    errorCode = tfRegisterSocketCB(socketDescriptor,
                                   tfBtRecvCB,
                                   TM_CB_RECV);
#endif

    if (errorCode == TM_SOCKET_ERROR)
    {
        goto openBootSocketExit;
    }
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    errorCode = tfGetNwTypeFromIFName(ifName, &nwDevType); 
    if (errorCode == TM_ENOERROR )
    {
        tm_context(tvBootSocketDescriptor[nwDevType]) = socketDescriptor;
    }
#else
    tm_context(tvBootSocketDescriptor) = socketDescriptor;
#endif
    
openBootSocketExit:
    if (errorCode == TM_SOCKET_ERROR)
    {
        errorCode = tfGetSocketError(socketDescriptor);
        if (socketDescriptor != TM_SOCKET_ERROR)
        {
            (void)tfClose(socketDescriptor);
        }
        goto openBootSocketExit;
    }
    return errorCode;
}

/*
 * tfBtAlloc function description:
 * Called by tfBtInit() below, or by tfDhcpCommonSet() when the user
 * wants to set DHCP parameters.
 * . Allocate a boot entry structure associated with the device if it has
 *   not been allocated yet.
 * . Initialize the boot entry structure with the correct type and
 *    index.
 *
 * Parameters       meaning
 * devEntryPtr      Pointer to interface being configured.
 * index            multihome index for a config interface, or free user table
 *                  index if called from tfDhcpUserStart()
 * type             TM_BT_CONF, or TM_BT_USER.
 *
 * Return value     meaning
 * Non null         btEntryPtr
 * zero             failure.
 */
ttBtEntryPtr tfBtAlloc ( ttDeviceEntryPtr        devEntryPtr,
                         int                     indx,
                         tt8Bit                  type )
{
    ttBtEntryPtr     btEntryPtr;
    tt32Bit          xid;
    tt16Bit          typeIndex;

/* Note: indx has already been checked to be in the allocated range */
    btEntryPtr = tfBtMap(devEntryPtr, indx, type);
    if (btEntryPtr == (ttBtEntryPtr)0)
    {
/*
 * Once allocated this will never be freed, and will stay part of the device
 * entry. It is allocated here, as opposed to being part of the device
 * structure, so as not to make a device entry unnecessaryly bigger for
 * static configurations.
 */
        btEntryPtr = (ttBtEntryPtr)tm_kernel_malloc(
                                                (unsigned)sizeof(ttBtEntry));
        if (btEntryPtr == (ttBtEntryPtr)0)
        {
            goto btAllocExit;
        }
        tm_bzero(btEntryPtr, sizeof(ttBtEntry));
        btEntryPtr->btDevEntryPtr = devEntryPtr;
        btEntryPtr->btType = type;
        btEntryPtr->btIndex = (tt8Bit)indx;
/*
 * Initialize XID to a random number. Make sure that no two btEntryPtr have
 * the same XID, use type, and indx to differentiate.
 */
        xid = (tt32Bit)tfGetRandom();
        typeIndex = (tt16Bit)((tt16Bit)((tt16Bit)type << 8) + (tt16Bit)indx);
        xid = (xid & TM_UL(0xFFFF0000)) + (tt32Bit)typeIndex;
        btEntryPtr->btXid = xid;
        if (type == TM_BT_CONF)
        {
            devEntryPtr->devBtConfEntryTablePtr[indx] = btEntryPtr;
        }
        else
        {
            devEntryPtr->devBtUserEntryTablePtr[indx] = btEntryPtr;
        }
    }
    else
    {
        if (    (btEntryPtr->btDhcpState == TM_DHCPS_INIT)
             || (btEntryPtr->btDhcpState == TM_DHCPS_INITREBOOT) )
        {
            if (btEntryPtr->btDhcpState == TM_DHCPS_INIT)
            {
/* Discard previously discovered values */
                tm_bzero(&btEntryPtr->btUserEntry, sizeof(ttUserBtEntry));
            }
            else
            {
/* BOOTP 'secs' field */
                btEntryPtr->btSeconds = TM_16BIT_ZERO;
            }
/*
 * Number of retries for BOOTP requests, DHCP Discover, or DHCP requests in
 * rebooting or requesting state.
 */
            btEntryPtr->btRetries = TM_8BIT_ZERO;
        }
    }
btAllocExit:
    return btEntryPtr;
}

/*
 * tfBtInit function description:
 * Called by tfBootpConfig() (respectively tfDhcpConfig()) when the user
 * issues tfConfigInterface() with a TM_DEV_IP_BOOTP flag (respectively
 * TM_DEV_IP_DHCP), or by tfDhcpUserStart().
 * 1. Open a UDP socket and bind it to the UDP BOOTP client port if it has
 *    not been opened yet.
 * 2. Allocate a boot entry structure associated with the device if it has
 *    not been allocated yet.
 * 3. Initialize the boot entry structure with the correct type and
 *    index.
 * 4. Initialize the call back function.
 *
 * Parameters       meaning
 * devEntryPtr      Pointer to interface being configured.
 * index            multihome index for a config interface, or free user table
 *                  index if called from tfUserDhcpAddress()
 *
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EADDRINUSE    A UDP socket is already bound to the UDP port
 * TM_EMFILE        No more sockets
 * TM_ENOBUFS       not enough memory to allocate the boot structure.
 */
int tfBtInit ( ttDeviceEntryPtr        devEntryPtr,
               ttUserDhcpNotifyFuncPtr dhcpNotifyFuncPtr,
               int                     indx,
               tt8Bit                  type )
{
    ttBtEntryPtr     btEntryPtr;
    int              errorCode;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    tt32Bit  nwDevType;
#endif

    errorCode = TM_ENOERROR;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    errorCode = tfGetNwTypeFromIFName(devEntryPtr->devNameArray, &nwDevType); 
    if ((errorCode == TM_ENOERROR ) && (tm_context(tvBootSocketDescriptor[nwDevType]) == TM_SOCKET_ERROR))
    {
        errorCode = tfBtOpenSocket(devEntryPtr->devNameArray);
    }
#else
    if (tm_context(tvBootSocketDescriptor) == TM_SOCKET_ERROR)
    {
        errorCode = tfBtOpenSocket();
    }
#endif
    if (errorCode == TM_ENOERROR)
    {
        btEntryPtr = tfBtAlloc(devEntryPtr, indx, type);
        if (btEntryPtr != (ttBtEntryPtr)0)
        {
            btEntryPtr->btDhcpNotifyFuncPtr = dhcpNotifyFuncPtr;
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }
    return errorCode;
}

/*
 * tfBtRecvCB() Function Description
 * BOOTPC UDP client socket receive call back function.
 * Called by the UDP/IP stack to signal reception of a packet.
 * 1. Call tfZeroCopyRecvFrom to retrieve incoming packet.
 * 2. Use packet device entry pointer to locate interface packet is for.
 * 3. Discard any truncated header, non reply packets, and packets whose
 *    BOOTP header physical address do not match ours.
 * 4. call the device BOOT/DHCP receive call back function registered by
 *    the BOOTP/DHCP client to give the packet to the appropriate protocol.
 *
 * Parameters:
 * socketDescriptor socketDescritor of the BOOT socket opened in
 *                  tfBtOpenSocket()
 * socketCBFlags    event flag (TM_CB_RECV always, since it is the only
 *                  flag we have registered for)
 *
 * No return value
 */
static void TM_CODE_FAR tfBtRecvCB ( int  socketDescriptor,
                                     int  socketCBFlags )
{
    ttDeviceEntryPtr    devEntryPtr;
    ttBtEntryPtr        btEntryPtr;
    ttPacketPtr         packetPtr;
    ttCharPtr           bufferPtr;
/* point to BOOTP/DHCP header */
    ttBootHeaderPtr     bootHdrPtr;
    tt8BitPtr           etherPtrSrc;
    tt8BitPtr           etherPtrDest;
    int                 bufferLen;
    int                 addressLength;
    tt8Bit              needFreePacket;

#ifdef TRECK_DHCP_CLIENT_CDI
    struct sockaddr bt_server_address;
    unsigned char bt_response_pkt_buffer[1500];
    extern ttUserInterface ether_if_handle;
    unsigned char *temp ;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;
#endif
#endif

    socketCBFlags = socketCBFlags;
    addressLength = sizeof(struct sockaddr);
    needFreePacket = TM_8BIT_ZERO;
    devEntryPtr = (ttDeviceEntryPtr)0; /* for compiler */

#ifdef TRECK_DHCP_CLIENT_CDI
    bufferLen = sal_recvfrom(socketDescriptor,
                             (SAL_PFCHAR)bt_response_pkt_buffer,
                             1500,
                             0,
                             (struct sal_sockaddr TM_FAR *)&bt_server_address,
                             &addressLength);

    if (bufferLen == TM_SOCKET_ERROR)
    {
#ifdef TM_ERROR_CHECKING
/* Should not happen */
        tfKernelError("tfBtRecvCB", "No BOOT packet");
#endif /* TM_ERROR_CHECKING */
        goto btRecvExit;
    }
    temp = &((struct sockaddr_in *)&bt_server_address)->sin_addr;

    TRECK_MSG((CORE_SEVERITY_EXIT,
               INS_FILE_LINE,
               "tfBtRecvCB",
               "{{      Received [%u] bytes from ip [%u.%u.%u.%u]  on port [%d]  @ time [%u]      }}",
               bufferLen, temp[0],temp[1],temp[2],temp[3],
               ntohs(((struct sockaddr_in *)&bt_server_address)->sin_port), OSTimeGet()));


    packetPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                  (ttPktLen)bufferLen,
                                  TM_16BIT_ZERO);

    memcpy(packetPtr->pktLinkDataPtr, bt_response_pkt_buffer, bufferLen);


#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    /*To support multiple interfaces, we loop around for each interface and when a match for HW address is found, we exit the loop*/
    for (nw_dev_type = ETHERNET_DEV; nw_dev_type < MAX_NUM_COEXISTING_INTERFACES ; nw_dev_type++)
    {
    packetPtr->pktDeviceEntryPtr = (ttDeviceEntryPtr)GetEthernetIfHandle(nw_dev_type);
#else
    /* If we want to use DHCP for multiple interfaces,
       then we may have a problem */
    packetPtr->pktDeviceEntryPtr = (ttDeviceEntryPtr)GetEthernetIfHandle();
#endif
    packetPtr->pktChainDataLength = bufferLen;
    packetPtr->pktLinkDataLength = bufferLen;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    if(NULL == packetPtr->pktDeviceEntryPtr)
    {
#ifdef TM_ERROR_CHECKING
        /* Should not happen */
        tfKernelWarning("tfBtRecvCB", "Unable to retrieve device entry");
#endif /* TM_ERROR_CHECKING */    
        if (nw_dev_type+1 == MAX_NUM_COEXISTING_INTERFACES)
        {
	    devEntryPtr = packetPtr->pktDeviceEntryPtr;    /*added to handle stray calls in which tm_ether_match fails */ 	
            goto btRecvExit;            
        }
        else
        {
            continue; /*continue to the next interface for which the callback may have been called for*/
        }
    }
#else /* !ENABLE_EWC_SUPPORT*/
    if(NULL == packetPtr->pktDeviceEntryPtr)
    {

#ifdef TM_ERROR_CHECKING
        /* Should not happen */
        tfKernelWarning("tfBtRecvCB", "Unable to retrieve device entry");
#endif /* TM_ERROR_CHECKING */

        goto btRecvExit;
    }
#endif /*ENABLE_EWC_SUPPORT*/
#else

    bufferLen = tfZeroCopyRecvFrom(socketDescriptor,
                                   (ttUserMessage TM_FAR *)&packetPtr,
                                   (char TM_FAR * TM_FAR *)&bufferPtr,
                                   (int)TM_MAX_BOOT_PACKET,
                                   MSG_DONTWAIT,
                                   (struct sockaddr TM_FAR *)0,
                                   &addressLength);
#endif


    if (bufferLen == TM_SOCKET_ERROR)
    {
#ifdef TM_ERROR_CHECKING
/* Should not happen */
        tfKernelError("tfBtRecvCB", "No BOOT packet");
#endif /* TM_ERROR_CHECKING */
        goto btRecvExit;
    }
/* We did get a buffer */
    needFreePacket = TM_8BIT_YES;
/*
 * RFC says to silently discard BOOTP header smaller than
 * TM_BOOTP_HEADER_SIZE, but Linux DHCP server sends DHCP offer
 * with a 272 bytes size ( smaller than the 300 bytes TM_BOOTP_HEADER_SIZE).
 * So instead of checking for a minimum length of TM_BOOTP_HEADER_SIZE (300
 * bytes), we will check for a minimum length of 244 bytes (the BOOTP
 * header with just a minimum of 8 bytes of option (4bytes for the magic
 * field, 4 bytes for the DHCP message type and end tag)).
 */
    if ( bufferLen < TM_BOOTP_MIN_HEADER_SIZE )
    {
        goto btRecvExit; /* return */
    }
    bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
    devEntryPtr = packetPtr->pktDeviceEntryPtr;
#ifdef TM_ERROR_CHECKING
    if (devEntryPtr == (ttDeviceEntryPtr)0)
    {
        tfKernelError("tfBtRecvCB", "No device entry");
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        if (nw_dev_type+1 == MAX_NUM_COEXISTING_INTERFACES)
        {
            goto btRecvExit;            
        }
        else
        {
            continue; /*continue to the next interface for which the callback may have been called for*/
        }
#else
        goto btRecvExit;
#endif
    }
#endif /* TM_ERROR_CHECKING */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Check that packet is for us */
    etherPtrSrc = &devEntryPtr->devPhysAddrArr[0];
    etherPtrDest = &bootHdrPtr->bootChaddr[0];
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    if (   (bootHdrPtr->bootOp != TM_BOOTREPLY)
/* Silently discard non reply BOOTP headers */
        || (!tm_ether_match(etherPtrSrc, etherPtrDest)) )
        /* Silently discard BOOTP header whose physical addresses do not match */
    {
        goto btRecvExit;
    }
#else
    if (bootHdrPtr->bootOp != TM_BOOTREPLY)
    {
    /* Silently discard non reply BOOTP headers */
        goto btRecvExit;
    }

    if(tm_ether_match(etherPtrSrc, etherPtrDest)) 
    {
        break; /* Address matched for this interface, so exit the for loop*/
    }
    else if (nw_dev_type+1 == MAX_NUM_COEXISTING_INTERFACES)
    {
    /* Silently discard BOOTP header whose physical addresses do not match */ 
        goto btRecvExit;
    }
    else
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry)); /*We need to unlock the devLockentry here so that if iterating the next interface, it can acquire the lock*/
        continue; /*continue to the next interface for which the callback may have been called for*/
    }
    }//End of for loop for multiple interface check
#endif    
/* Map from Xid to btEntryPtr */
    btEntryPtr = tfBtMatchByXid( devEntryPtr->devBtConfEntryTablePtr,
                                 TM_MAX_IPS_PER_IF,
                                 bootHdrPtr->bootXid );
    if (btEntryPtr == (ttBtEntryPtr)0)
    {
        if (devEntryPtr->devBtUserEntryTablePtr != (ttBtEntryPtrPtr)0)
        {
            btEntryPtr = tfBtMatchByXid( devEntryPtr->devBtUserEntryTablePtr,
                                         devEntryPtr->devBtUserMaxEntries,
                                         bootHdrPtr->bootXid );
        }
    }
    if (btEntryPtr == (ttBtEntryPtr)0)
    {
/* No match. Packet is for another client on the local network. */
        goto btRecvExit;
    }
    if (devEntryPtr->devBootRecvFuncPtr != (ttDevBootRecvFuncPtr)0)
    {
        (*(devEntryPtr->devBootRecvFuncPtr))(packetPtr, btEntryPtr);
    }
    else
    {
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfBtRecvCB", "No Device BOOT recv Function");
#endif /* TM_ERROR_CHECKING */
    }
btRecvExit:
    if ( devEntryPtr != (ttDeviceEntryPtr)0 )
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    if (needFreePacket != TM_8BIT_ZERO)
    {
/* Recv CB function called with socket unlocked */
        tfFreePacket((ttPacketPtr)packetPtr, TM_SOCKET_UNLOCKED);
    }
    return;
}

/*
 * tfBtGetFillHeader function description:
 * Called by BOOTP or DHCP when any requests are being sent on the network.
 * Allocate a BOOT/DHCP header packet, and fill in the BOOTP/DHCP header
 * fields (non including the options field). Some of the fields will be
 * overwritten later by DHCP depending on the DHCP state.
 * Assume Ethernet link layer for the time being. (We could check link layer
 * by looking it up in devEntryPtr, but there is no need to do so now).
 * If a retryTimerFuncPtr is passed, arrange for that function to be
 * called later (exponential backoff time out).
 *
 * Parameters           meaning
 * devEntryPtr          pointer to device
 * bootHeaderSize       Size of BOOTP/DHCP header.
 * retryTimerFuncPtr    Retry timer to be called in exponential backoff time.
 *
 * Return value
 * packetPtr        pointer to BOOTP/DHCP packet, null if failed.
 */
ttPacketPtr tfBtGetFillHeader (ttBtEntryPtr     btEntryPtr,
                               int              bootHeaderSize,
                               ttTmCBFuncPtr    retryTimerFuncPtr)
{
    ttPacketPtr          packetPtr;
    ttBootHeaderPtr      bootHdrPtr;
    ttDeviceEntryPtr     devEntryPtr;
    tt8BitPtr            etherPtrSrc;
    tt8BitPtr            etherPtrDest;
    tt32Bit              timerInterval;
    int                  retries;
    tt16Bit              delay;

    packetPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                  (ttPktLen)bootHeaderSize,
                                  TM_16BIT_ZERO);

    memset(packetPtr->pktLinkDataPtr, 0, bootHeaderSize);

    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        devEntryPtr = btEntryPtr->btDevEntryPtr;
/* Only needed for broadcast */
        packetPtr->pktDeviceEntryPtr = devEntryPtr;
        if (btEntryPtr->btType == TM_BT_CONF)
        {
/*
 * Automatic configuration, i.e. user called tfOpenInterface or
 * tfConfigInterface. In that case btIndex contains the multi home
 * index.
 */
/* Used to fill in source address (for broadcasts) */
            packetPtr->pktMhomeIndex = btEntryPtr->btIndex;
        }
        else
        {
/*
 * User configuration, i.e. tfDhcpUserStart() was called.
 * Indicate that source IP address has to be zero.
 * DHCP will reset this flag, in RENEWING, REBINDING states.
 */
            packetPtr->pktFlags2 |= TM_PF2_ZERO_SRC_IP_ADDRESS;
        }
/* Indicates a zero copy buffer */
        packetPtr->pktUserFlags = TM_PKTF_USER_OWNS;
/* Indicate that pktDeviceEntryPtr is filled (for broadcast) */
        packetPtr->pktFlags |= TM_OUTPUT_DEVICE_FLAG;
/* Point to BOOTP/DHCP header */
        bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;

/* Fill in the BOOTP/DHCP header to be sent to the BOOTP server */

/*
 * RFC 951:
 *   'op' is set to '1', BOOTREQUEST.  'htype' is set to the hardware
 *   address type as assigned in the ARP section of the "Assigned
 *   Numbers" RFC.
 */
        bootHdrPtr->bootOp = TM_BOOTREQUEST;
        bootHdrPtr->bootHtype = TM_ARP_ETHER;
/*
 * RFC 951:  'chaddr' is filled in with the client's hardware address.
 */
        etherPtrSrc = &devEntryPtr->devPhysAddrArr[0];
        etherPtrDest = &bootHdrPtr->bootChaddr[0];
        tm_ether_copy(etherPtrSrc, etherPtrDest);
/*
 * RFC 951:
 *  'hlen' is set to the length of the hardware address,
 *   e.g. '6' for 10mb ethernet. Hops is set to zero by clients.
 */
        bootHdrPtr->bootHlen = TM_ETHER_ADDRESS_LENGTH;
        bootHdrPtr->bootHops = 0;
/*
 * RFC 951:
 * 'xid' is set to a 'random' transaction id. We do use a random number
 * but also, put an identifier in the entry to enable us to map to a
 * multihome index (for automatic configurations), or user DHCP request,
 * when a reply comes back.
 */
        bootHdrPtr->bootXid = btEntryPtr->btXid;
/*
 * RFC 951;
 *   'secs' is set to the
 *   number of seconds that have elapsed since the client has started
 *   booting (RFC 1542: i.e since starting sending the first BOOTP request).
 *   This will let the servers know how long a client has
 *   been trying.  As the number gets larger, certain servers may feel
 *   more 'sympathetic' towards a client they don't normally service.
 */
        retries = (int)btEntryPtr->btRetries;
        if (    (btEntryPtr->btDhcpState <= TM_DHCPS_SELECTING)
             && (retries >= 1) )
        {
/*
 *  If retransmitting BOOTP request, or DHCP discover, update the 'secs'
 *  field
 */
            delay = \
                (tt16Bit)(devEntryPtr->devBtInitTimeoutIntv << (retries - 1));
            btEntryPtr->btSeconds = (tt16Bit) (   btEntryPtr->btSeconds
                                                + delay );
        }
        delay = (tt16Bit)btEntryPtr->btSeconds;
        tm_htons(delay, bootHdrPtr->bootSecs);
/*
 * RFC 1542: flags field is now a broadcast bit field.
 * Since we can handle receiving non broadcast packets on a non configured
 * interface, we set it to zero as recommended by RFC 1542.
 */
#ifdef TRECK_DHCP_CLIENT_CDI
        /* Setting the broadcast field in the bootp header, so that
           the Linux IP stack allows this packet up the stack.
           */
        bootHdrPtr->bootFlags = htons(BOOTP_BROADCAST_FLAG);
#else
        bootHdrPtr->bootFlags = TM_16BIT_ZERO;
#endif

/*
 * RFC 951: 'ciaddr' is set to the client's IP address if known, else 0.
 * RFC1542: Safest implementation is to use 0 for 'ciaddr' for BOOTP.
 * RFC2132: for DHCP value depends on the DHCP state (done in tfdhcp.c).
 */
        tm_ip_copy(TM_IP_ZERO, bootHdrPtr->bootCiaddr);
/* 'yiaddr' to be filled in by server */
        tm_ip_copy(TM_IP_ZERO, bootHdrPtr->bootYiaddr);
/* Zero the siaddr field */
        tm_ip_copy(TM_IP_ZERO, bootHdrPtr->bootSiaddr);
/*
 * RFC 1542:
 *  A BOOTP client MUST set the 'giaddr' field to zero (0.0.0.0) in all
 *  BOOTREQUEST messages it generates.
 * RFC 2131:
 *  Same for DHCP.
 */
        tm_ip_copy(TM_IP_ZERO, bootHdrPtr->bootGiaddr);

/*
 * RFC 951:
 *    If the client wishes to restrict booting to a particular server
 *    name, it may place a null-terminated string in 'sname'.  The name
 *    used should be any of the allowable names or nicknames of the
 *    desired host.
 *    We use the default null.
 */
        bootHdrPtr->bootSname[0] = (tt8Bit)'\0';
/*
 * RFC 951:
 *    The client has several options for filling the 'file' name field.
 *    If left null, the meaning is 'I want to boot the default file for
 *    my machine'.  A null file name can also mean 'I am only interested
 *    in finding out client/server/gateway IP addresses, I dont care
 *    about file names'.
 *    The field can also be a 'generic' name such as 'unix' or
 *    'gateway'; this means 'boot the named program configured for my
 *    machine'.  Finally the field can be a fully directory qualified
 *    path name.
 */
        bootHdrPtr->bootFile[0] = (tt8Bit)'\0';
/*
 * RFC 2132: Optional vendor field (bootVend, or bootOptions):
 * When used with BOOTP/DHCP, the first four octets of the vendor information
 * field have been assigned to the "magic cookie" (as suggested in RFC
 * 951). This field identifies the mode in which the succeeding data is
 * to be interpreted.  The value of the magic cookie is the 4 octet
 * dotted decimal 99.130.83.99 (or hexadecimal number 63.82.53.63) in
 * network byte order.
 */
        bootHdrPtr->bootOptions.optMagic = TM_BOOT_MAGIC;
        if (bootHeaderSize == TM_DHCP_HEADER_SIZE)
        {
/* DHCP header */
            bootHeaderSize = TM_DHCP_OPTIONS_SIZE - sizeof(tt32Bit);
        }
        else
        {
/* BOOTP header */
            bootHeaderSize = TM_BOOTVEND_SIZE - sizeof(tt32Bit);
        }
        tm_bzero( &bootHdrPtr->bootOptions.optFields[0],
                  bootHeaderSize);
        if (retryTimerFuncPtr != (ttTmCBFuncPtr)0)
        {
/*
 * allocate a timer to retry (up to TM_BOOTRETRIES):
 *   RFC951:
 *    If no reply is received for a certain length of time, the client
 *     should retransmit the request.  The time interval must be chosen
 *     carefully so as not to flood the network.  Consider the case of a
 *     cable containing 100 machines that are just coming up after a
 *     power failure.  Simply retransmitting the request every four
 *     seconds will inundate the net.
 *
 *     As a possible strategy, you might consider backing off
 *     exponentially, similar to the way ethernet backs off on a
 *     collision.  So for example if the first packet is at time 0:00,
 *     the second would be at :04, then :08, then :16, then :32, then
 *     :64.  You should also randomize each time; this would be done
 *     similar to the ethernet specification by starting with a mask and
 *     'and'ing that with with a random number to get the first backoff.
 *     On each succeeding backoff, the mask is increased in length by one
 *     bit.  This doubles the average delay on each backoff.
 *
 *     After the 'average' backoff reaches about 60 seconds, it should be
 *     increased no further, but still randomized.
 */
            if ( retries < devEntryPtr->devBtMaxRetries )
            {
/* Delay for next retransmission */
                delay =
                    (tt16Bit)(devEntryPtr->devBtInitTimeoutIntv << retries);
/* Limit maximum retransmission delay to 64 seconds */
                if (delay > TM_BOOT_MAX_DELAY)
                {
                    delay = TM_BOOT_MAX_DELAY;
                }
                btEntryPtr->btRetries++;
/* time to wait in milliseconds */
                timerInterval = (tt32Bit)delay*TM_UL(1000);
/* add random value between 0 and 1023 milliseconds */
                tm_kernel_set_critical;
                timerInterval = timerInterval + (tvTime & 0x3FF);
                tm_kernel_release_critical;
                btEntryPtr->btRetryTimerPtr = tfTimerAdd(retryTimerFuncPtr,
                                                 (ttVoidPtr)btEntryPtr,
                                                 timerInterval,
                                                 0);
            } /* if retries */
        } /* if retryTimerFuncPtr */
    } /* if packetPtr */

    return packetPtr;
}


/*
 * tfBtFinishConfig function description
 * 1. If errorCode is non zero
 *    . finish configuring the local route, using configuration
 *      information collected from server reply. Store errorCode from
 *      local route configuration.
 *    . Add default gateway if one was provided.
 * 2. Notify user of tfConfigInterface completion, passing errorCode.
 *
 * Parameters       meaning
 * devEntryPtr      pointer to device
 * errorCode        TM_ENOERROR, or TM_ETIMEDOUT
 *
 * Return value     meaning
 * TM_ENOERROR      no error
 * TM_ETIMEDOUT     configuration timed out
 * other            from tfDeviceStart()
 */
int tfBtFinishConfig ( ttBtEntryPtr btEntryPtr, int errorCode )
{
    ttDeviceEntryPtr        devEntryPtr;
    ttDevNotifyFuncPtr      notifyFuncPtr;
    ttUserDhcpNotifyFuncPtr dhcpNotifyFuncPtr;
    ttRteHostGwayUnion      gwayUnion;
    int                     indx;
    tt8Bit                  notify;

/*
 * finish configuring the local route
 */
    devEntryPtr = btEntryPtr->btDevEntryPtr;
    indx = (int)btEntryPtr->btIndex;
/* Used for a tfConfigInterface() result */
    notifyFuncPtr = devEntryPtr->devNotifyFuncPtr;
    notify = TM_8BIT_ZERO;
/* Used for a tfDhcpUserStart() result */
    dhcpNotifyFuncPtr = btEntryPtr->btDhcpNotifyFuncPtr;
    if (btEntryPtr->btType == TM_BT_CONF)
    {
        if (errorCode == TM_ENOERROR)
        {
            tm_ip_copy( btEntryPtr->btYiaddr, tm_ip_dev_addr( devEntryPtr,
                                                              indx ) );
            tm_ip_copy( btEntryPtr->btNetMask, tm_ip_dev_mask( devEntryPtr,
                                                               indx ) );
            errorCode = tfDeviceStart( devEntryPtr,
                                       (unsigned char)indx );
/*
 * default route use first ROUTER tag field for default gateway.
 * Don't care about error. Nobody to report it to.
 */
            if (    (errorCode == TM_ENOERROR)
                 && (tm_ip_not_zero(btEntryPtr->btDefRouter)) )
            {
                tm_bzero(&gwayUnion, sizeof(ttRteHostGwayUnion));
                tm_ip_copy(btEntryPtr->btDefRouter, gwayUnion.GSGateway);
                (void)tfRtLockAdd(devEntryPtr, TM_IP_ZERO, TM_IP_ZERO,
                          &gwayUnion, (tt8Bit)0, 1, TM_RTE_INF,
                          TM_RTE_STATIC|TM_RTE_INDIRECT,
                          (tt8Bit)1);
            }
        }

/*
 * If an error code was passed in occurred in tfDeviceStart, reset
 * the device flags.
 */
        if (errorCode != TM_ENOERROR)
        {
            devEntryPtr->devFlag &= ~(  TM_DEV_IP_BOOTP
                                       | TM_DEV_IP_DHCP
                                       | TM_DEV_CONNECTING
                                       | TM_DEV_CONNECTED );
        }
        if (notifyFuncPtr == TM_DEV_NOTIFY_FUNC_NULL_PTR)
        {
            devEntryPtr->devErrorCode = errorCode;
        }
        else
        {
            notify = TM_8BIT_YES;
        }
    }
    else
    {
        if (dhcpNotifyFuncPtr != TM_DHCP_NOTIFY_FUNC_NULL_PTR)
        {
            notify = TM_8BIT_YES;
        }
    }
    if (notify != TM_8BIT_ZERO)
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry));
        if (btEntryPtr->btType == TM_BT_CONF)
        {
/*
 * REVNOTE: Will add indx to let the user know about which multi home
 * indx
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(notifyFuncPtr)
#endif/* TM_LINT */
            (*(notifyFuncPtr))((ttUserInterface)devEntryPtr, errorCode);
#ifdef TM_LINT
LINT_NULL_PTR_END(notifyFuncPtr)
#endif/* TM_LINT */
        }
        else
        {
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(dhcpNotifyFuncPtr)
#endif/* TM_LINT */
            (*(dhcpNotifyFuncPtr))( (ttUserInterface)devEntryPtr,
                                    errorCode,
                                    indx);
#ifdef TM_LINT
LINT_NULL_PTR_END(notifyFuncPtr)
#endif/* TM_LINT */
        }
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    }

    return errorCode;
}

/*
 * tfBtSendPacket function description:
 * called by BOOTP or DHCP when a packet need to be sent out.
 * 1. Initialize sendto destination structure
 * 2. Unlock the device
 * 3. Call tfZeroCopySendTo()
 * 4. Relock the device
 * Parameters       meaning
 * devEntryPtr      pointer to device
 * packetPtr        pointer to packet to send out
 * dhcpState        state of the DHCP client
 * destIpAddress    destination IP address of packet
 */
int tfBtSendPacket ( ttPacketPtr packetPtr,
                                     ttIpAddress destIpAddress,
                                     tt8Bit dhcpState)
{
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr     devEntryPtr;
#endif /* TM_LOCK_NEEDED */
    int                  errorCode;
auto struct  sockaddr_in toAddress;
    int                  toAddressLength;
    ttSockAddrPtrUnion   tempSockAddr;
#if defined(TRECK_DHCP_CLIENT_CDI) && defined(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT)
    tt32Bit  nwDevType;
#endif

    tempSockAddr.sockInPtr = &toAddress;
    toAddressLength = sizeof(struct sockaddr);
    toAddress.sin_family = PF_INET;
/* Destination port is:    TM_BOOTPS_PORT (BOOTP UDP server port) */
    toAddress.sin_port = TM_BOOTPS_PORT; /* network byte order */
    tm_ip_copy(destIpAddress, toAddress.sin_addr);

#ifdef TM_LOCK_NEEDED
    devEntryPtr = packetPtr->pktDeviceEntryPtr;
#endif /* TM_LOCK_NEEDED */
    tm_call_unlock(&(devEntryPtr->devLockEntry));

#ifdef TRECK_DHCP_CLIENT_CDI

/* if its broadcast and if DHCP client is either in requesting(discover) or selecting(using an ip of our choice), use packet    */
/* socket. During these two states, we use src ip as 0 to do the broad cast, this cant be done using normal udp sockets */
/* or even raw sockets. udp sockets pick the ip from the kernel routing table and it cant be hard coded to 0.0.0.0. In case*/
/* of Raw sockets, though we can hard code the ip, this is only possible for non-zero ip's. If the we try 0.0.0.0, then this    */
/* too takes and entry from the routing table. In case of systems having multiple interfaces, if an other entry is present  */
/* in the routing table that is valid (non-zero), then Raw sockets use it. Check "man 7 raw" and "man 7 packet" for more.*/

      TRECK_MSG((CORE_SEVERITY_EXIT,
                         INS_FILE_LINE,
                         "tfBtSendPacket ",
                         "DHCP state   ===>>>{{{  %d   }}}<<<===    send time [%u]",
                         dhcpState,
                         OSTimeGet()));

    /* Here we use packet socket to send a DHCP packet only when it is in either DHCP select phase or
       DHCP request.*/
   /* CQ885140: Enabled packet socket support for all CDI projects using Treck DHCP
      if some issues are encountered in any kernel the below flag can be defined to
      disable packet socket support and use default UDP sockets */
#ifndef CORE_IP_DISABLE_PACKET_SOCKET_SUPPORT_FOR_DHCP

    if((destIpAddress == TM_IP_LIMITED_BROADCAST) &&
        ((dhcpState == TM_DHCPS_SELECTING) || (dhcpState == TM_DHCPS_REQUESTING) ) )
    {

        TRECK_MSG((CORE_SEVERITY_EXIT,
                           INS_FILE_LINE,
                           "tfBtSendPacket ",
                           "{{ DHCP DISCOVER/SELECT REQUEST }}"));

        /* this is the error code that will be set if we dont get an interface name */
        errorCode = TM_SOCKET_ERROR;

        if(NWS_OK == NWSendPacketSockDHCPBCast((NW_CHAR_T *)packetPtr->pktLinkDataPtr,
                                               packetPtr->pktChainDataLength,
                                               (NW_CHAR_T *)devEntryPtr->devNameArray))
        {
            TRECK_MSG((CORE_SEVERITY_EXIT,
                               INS_FILE_LINE,
                               "tfBtSendPacket ",
                               "NWSendPacketSockDHCPBCast() returned OK - interface name = %s",
                               devEntryPtr->devNameArray));

            errorCode = TM_ENOERROR;
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_EXIT,
                               INS_FILE_LINE,
                               "tfBtSendPacket ",
                               "NWSendPacketSockDHCPBCast() returned NOT_OK!!! :: ERROR:: interface_name = %s",
                               devEntryPtr->devNameArray));
        }
    }
    else
#endif /* CORE_IP_DISABLE_PACKET_SOCKET_SUPPORT_FOR_DHCP */
    {

        /* DHCP renew is unicast so no probs there. DHCP rebind is a broadcast,
            but done with our source ip, this can be done using normal udp socket.*/

        TRECK_MSG((CORE_SEVERITY_EXIT,
                           INS_FILE_LINE,
                           "tfBtSendPacket ",
                           "{{ DHCP RENEW/REBIND }}"));
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        errorCode = tfGetNwTypeFromIFName(devEntryPtr->devNameArray, &nwDevType); 
        if(errorCode == TM_ENOERROR)
        {
            errorCode = sal_sendto(tm_context(tvBootSocketDescriptor[nwDevType]),
                                          (SAL_PFCCHAR)packetPtr->pktLinkDataPtr,
                                          packetPtr->pktChainDataLength,
                                          0,
                                          (SAL_PCSOCKADDR)tempSockAddr.sockPtr,
                                          toAddressLength);
         }
#else
        errorCode = sal_sendto(tm_context(tvBootSocketDescriptor),
                                          (SAL_PFCCHAR)packetPtr->pktLinkDataPtr,
                                          packetPtr->pktChainDataLength,
                                          0,
                                          (SAL_PCSOCKADDR)tempSockAddr.sockPtr,
                                          toAddressLength);
#endif

    }

#else
    errorCode = tfZeroCopySendTo(tm_context(tvBootSocketDescriptor),
                                               (ttUserMessage)packetPtr,
                                               (int)(packetPtr->pktChainDataLength),
                                               MSG_DONTWAIT,
                                               tempSockAddr.sockPtr,
                                               toAddressLength);
#endif

    if (errorCode != TM_SOCKET_ERROR)
    {
        errorCode = TM_ENOERROR;
    }
    else
    {
#if defined(TRECK_DHCP_CLIENT_CDI) && defined(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT)
    errorCode = tfGetSocketError(tm_context(tvBootSocketDescriptor[nwDevType]));
#else
        errorCode = tfGetSocketError(tm_context(tvBootSocketDescriptor));
#endif
    }
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    return errorCode;
}

/*
 * tfBtRemoveRetryTimer function description:
 * Remove retry timer for either BOOTP or DHCP, reset the retries count
 *
 * Parameters   meaning
 * btEntryPtr   pointer to device boot structure
 *
 * No return value
 */
void tfBtRemoveRetryTimer (ttBtEntryPtr btEntryPtr)
{
    if (btEntryPtr->btRetryTimerPtr != TM_TMR_NULL_PTR)
    {
        tm_timer_remove(btEntryPtr->btRetryTimerPtr);
        btEntryPtr->btRetryTimerPtr = TM_TMR_NULL_PTR;
    }
    btEntryPtr->btRetries = TM_8BIT_ZERO;
}

/*
 * Map from device entry, index, type to btEntry pointer
 */
ttBtEntryPtr tfBtMap ( ttDeviceEntryPtr devEntryPtr,
                       int              indx,
                       tt8Bit           type )
{
    ttBtEntryPtrPtr btEntryPtrPtr;
    ttBtEntryPtr    btEntryPtr;

    if (type == TM_BT_CONF)
    {
        btEntryPtr = devEntryPtr->devBtConfEntryTablePtr[indx];
    }
    else
    {
        btEntryPtrPtr = devEntryPtr->devBtUserEntryTablePtr;
        if (btEntryPtrPtr != (ttBtEntryPtrPtr)0)
        {
            btEntryPtr = btEntryPtrPtr[indx];
        }
        else
        {
            btEntryPtr = (ttBtEntryPtr)0;
        }
    }
    return btEntryPtr;
}

static ttBtEntryPtr tfBtMatchByXid ( ttBtEntryPtrPtr btEntryPtrPtr,
                                     int             max,
                                     tt32Bit         xid )
{
    ttBtEntryPtr    btEntryPtr;
    ttBtEntryPtr    resultBtEntryPtr;
    int             i;

    resultBtEntryPtr = (ttBtEntryPtr)0;
    for (i = 0; i < max; i++)
    {
        btEntryPtr = btEntryPtrPtr[i];
        if (btEntryPtr != (ttBtEntryPtr)0)
        {
            if (btEntryPtr->btXid == xid)
            {
                resultBtEntryPtr = btEntryPtr;
                break;
            }
        }
    }
    return resultBtEntryPtr;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
int tfGetNwTypeFromIFName (tt8Bit *ifName, tt32Bit *nwDevType)
{
    int errorCode = TM_ENOERROR;

    if(strcmp((char *)ifName, "eth0") == 0)
    {
        *nwDevType = ETHERNET_DEV;
    }
    else if(strcmp((char *)ifName, "wlan0") == 0)
    {
        *nwDevType = WIFI_DEV;
    }
    else
    {
        errorCode = TM_EINVAL;
    }

    return errorCode;
}
#endif

