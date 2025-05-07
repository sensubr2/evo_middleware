/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Treck init function
 * Filename: trinit.c
 * Author: Odile
 * Date Created: 11/17/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trinit.c
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         : Treck init function

*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.4  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:03:54  $
*
******************************************************************************
 */ 

/* ANSI includes */
#include <string.h>

/* General includes */
#include "ucos.h"

/* HDI includes */
#include "type.h"

/* To force declaration of global variables */
#define TM_GLOBAL

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#include "trdnscl.h"

void tfInitTreckMultipleContext (void)
{
    int     i;
/*
 * Simple heap variables
 */
    tvSimpleHeapIndex = 0;
    tvSimpleHeapFreeListPtr = (tt32BitPtr) 0;
#ifdef TM_USE_SHEAP
    tvSimpleHeapTotalSize = (tt32Bit)TM_SHEAP_SIZE;
#endif /* TM_USE_SHEAP */
/*
 * Initialize the Simple Heap lock
 */
#ifdef TM_LOCK_NEEDED
    tm_bzero(&tvSimpleHeapLock, sizeof(tvSimpleHeapLock));
#endif /* TM_LOCK_NEEDED */
/*
 * Create the Treck simple heap. Only happens if TM_USE_SHEAP is defined.
 */
    tvSimpleHeapPtr = tm_sheap_create();

/*
 * Timer initialization
 */
/* Timer tick length in milliseconds. */
    tvTimerTickLength = TM_TICK_LENGTH;

/* Low Water Mark for notifying device send completes. Accessed in ISR. */
    tvNotifySendCompLowWater = TM_NOTIFY_SEND_LOW_WATER;

/*
 * Buffer Initialization. (For recycled lists, buffer pools.)
 */
    tfBufferInit();
/*
 * tfMallocInit not called yet. (For user mallocs)
 */
#ifdef TM_USE_SHEAP
    tvMallocInitialized = TM_8BIT_ZERO;
#endif /* TM_USE_SHEAP */
/*
 * Timer global variables.
 */
/* tvTime not initialized on purpose (to save value across reboots) */

/*
 * Pend/Post enabled global variable
 */
    tvPendPostEnabled = TM_DEF_PEND_POST_STATUS;
/*
 * Lock enabled global variable
 */
    tvLockEnabled = TM_DEF_LOCK_STATUS;
/*
 * Lock initialization (in line)
 */
    tvCountSemListPtr = TM_LOC_NULL_PTR;
/*
 * Ethernet Initialization (in line)
 */
    for (i = 0; (unsigned)i < sizeof(ttEnetAddress); i++)
    {
        tvEtherBroadcast.enuAddress[i] = 0xFF;
    }
/*
 * PPP variables
 */

/* CHAP empty string (used for user return value) */
    tvChapEmptyString[0] = '\0';
    
/*
 * No current context yet.
 */
#ifdef TM_MULTIPLE_CONTEXT
    tvCurrentContext = (ttVoidPtr)0;
#endif /* TM_MULTIPLE_CONTEXT */
#ifdef TM_USE_INDRT
/* GHS INDRT debugger: pointer to INDRT specific structure */
    tvIndrtPtr = (ttVoidPtr)0;
#endif /* TM_USE_INDRT */

/* Initialize device driver ISR parameters table */
    tm_bzero(&tvDeviceIsrPara[0], sizeof(tvDeviceIsrPara));
/*
 * Initialize the Kernel Interface
 */
    tfKernelInitialize();
}

/*
 * First initialization routine. Initialize global variables settable
 * by the user.
 */
void tfGlobalVarsInit (void)
{
/* maximum number of timers we execute in a single call to tfTimerExecute,
   a value of 0 means there is no limit */
    tm_context(tvTimerMaxExecute) = 0;

/* Number of times to try an ARP request */
    tm_context(tvArpRequestTries) = TM_ARP_REQUEST_TRIES;
    tm_context(tvArpRetryTime) = TM_ARP_RETRY_TIME;
    tm_context(tvArpQuietTime) = TM_ARP_QUIET_TIME;
#ifdef TM_USE_AUTO_IP
    tm_ip_copy(TM_IP_LOCAL_FIRST, tm_context(tvAutoIpAddress));
#endif /* TM_USE_AUTO_IP */
    
/*
 * Socket global variables.
 */
/* Maximum number of sockets.*/
    tm_context(tvMaxNumberSockets) = TM_SOC_INDEX_MAX;
/* Number of open sockets */
    tm_context(tvNumberOpenSockets) = (tt32Bit)00;
/* Default receive queue size in bytes */
    tm_context(tvDefRecvQueueBytes) = TM_SOC_RECV_Q_BYTES;
/* Default send queue size in bytes */
    tm_context(tvDefSendQueueBytes) = TM_SOC_SEND_Q_BYTES;
/* Default socket options */
    tm_context(tvSocDefOptions) = TM_SOC_DEF_OPTIONS;
/*
 * Threshold in bytes below which we try and append to previous send buffer
 * for TCP
 */
    tm_context(tvDefSendAppendThreshold) = TM_SOC_SEND_APPEND_THRESHOLD;
/*
 * Fraction use of the buffer below which we try and copy to a smaller
 * recv buffer for UDP
 */
     tm_context(tvDefRecvAppendFraction) = TM_SOC_RECV_APPEND_FRACTION;
/*
 * Fraction use of the buffer below which we try and copy to a smaller
 * recv buffer for UDP
 */
    tm_context(tvDefRecvCopyFraction) = TM_SOC_RECV_COPY_FRACTION;
/*
 * Default out of band data queue size (beyond the default send queue size in
 * bytes).
 */
    tm_context(tvDefSendOobQueueBytes) = TM_SOC_SEND_OOB_Q_BYTES;
/* Default Linger time when closing a TCP socket */
    tm_context(tvDefLingerTime) = TM_SOC_LINGER_TIME;
/*
 * Arp global variables.
 */
/* Maximum number of ARP entries */
    tm_context(tvArpMaxEntries) = TM_ARP_MAX_ENTRIES;
/* Default ARP TIMEOUT for an ARP entry 600 seconds (10 minutes) */
    tm_context(tvArpTimeout) = TM_ARP_TIMEOUT; /* in milliseconds */
/* ARP aging timer resolution 60 seconds (1 minute) */
    tm_context(tvArpResolution) = TM_ARP_RESOLUTION; /* in milliseconds */
/* ARP smart cache option that allows us to store all ARP */
    tm_context(tvArpSmart) = TM_ARP_DEF_SMART; /* Default on */
/*
 * Router global variables.
 */
/* default router id 0.0.0.0 */
    tm_ip_copy(TM_IP_ROUTER_ID, tm_context(tvRouterId));
/* 0, or 1. Default is RIP disabled (0)*/
    tm_context(tvRipOn) = TM_RIP_DEF;
/* default is sending RIP 2 broadcasts */
    tm_context(tvRipSendMode) = TM_RIP_DEF_SEND_MODE;
/* default is receiving RIP 2 packets only */
    tm_context(tvRipRecvMode) = TM_RIP_DEF_RECV_MODE;
/* Maximum number of dynamic routing entries */
    tm_context(tvRtMaxEntries) = TM_RT_MAX_ENTRIES;
/*
 * Aging route timer resolution (to age RIP, REDIRECT, ROUTER ADV entries.. )
 * Default value is 30 seconds.
 */
/* in milliseconds */
    tm_context(tvRtTimerResolution) = TM_RT_TIMER_RESOLUTION;
/*
 * Route entry timeout value for RIP, REDIRECT.
 * Default value is 180 seconds (3 minutes).
 */
    tm_context(tvRtTimeout) = TM_RT_TIMEOUT; /* in milliseconds */

#ifdef TM_PMTU_DISC
/*
 * Path MTU host routing entry timeout value when the path mtu estimate
 * is decreased.
 */
/* In milliseconds */
    tm_context(tvRtDecreasedMtuTimeout) = TM_RT_DECREASED_MTU_TIMEOUT;
/*
 * Path MTU host routing entry timeout value when attempting a
 * larger MTU.
 */
/* in milliseconds */
    tm_context(tvRtLargerMtuTimeout) = TM_RT_LARGER_MTU_TIMEOUT;
#endif /* TM_PMTU_DISC */

/*
 * User DHCP global variable. Can only be changed prior to calling
 * tfStartTreck().
 */
    tm_context(tvMaxUserDhcpEntries) = TM_MAX_USER_DHCP_ENTRIES;

/*
 * IP global variables.
 */
/* Default is no forwarding of IP packets */
    tm_context(tvIpForward) = TM_IP_DEF_FORWARD;
/*
 * Default is forwarding of directed broadcast of IP packets
 * (if tvIpForward is set)
 */
    tm_context(tvIpDbcastForward) =  TM_IP_DEF_DBCAST_FORWARD;
#ifdef TM_IP_MCAST_FORWARD
/* forward multicast IP packets (always 0): no forwarding of multicast */
    tm_context(tvIpMcastForward) = TM_IP_DEF_MCAST_FOWARD;
#endif /* TM_IP_MCAST_FORWARD */
/* Default is no fragmentation allowed */
    tm_context(tvIpFragment) = TM_IP_DEF_FRAGMENT;
/* Default IP time to live (64) */
    tm_context(tvIpDefTtl) = TM_IP_DEF_TTL;
/* Default IP TOS */
    tm_context(tvIpDefTos) = TM_IP_DEF_TOS;
/* No Ip forward call back function */
    tm_context(tvIpForwCBFuncPtr) = (ttUserIpForwCBFuncPtr)0;
#ifdef TM_IP_FRAGMENT
/*
 * IP Reassembly
 */
/* default reassembly timer resolution is 1 second */
    tm_context(tvFragResolution) = TM_IP_DEF_FRAG_RES; /* in milliseconds */
/* Default reassembly timeout value in seconds. Default is 64. */
    tm_context(tvFragTtl) = TM_IP_DEF_FRAG_TTL;
/* Maximum size of an IP datagram waiting to be reassembled */
    tm_context(tvFragEntryMaxSize) = TM_IP_FRAG_ENTRY_MAX_SIZE;
/* Maximum number of IP datagrams waiting to be reassembled */
    tm_context(tvFragMaxQSize) = TM_IP_FRAG_Q_SIZE;
#endif /* TM_IP_FRAGMENT */
/*
 * ICMP global variables
 */
/* Default is no ICMP address mask agent */
    tm_context(tvIcmpAddrMaskAgent) = TM_ICMP_DEF_ADDRMAGENT;
/*
 * UDP global variables
 */
/* UDP checksum turned on by default */
    tm_context(tvUdpChecksumOn) = TM_UDP_DEF_CHECKSUM;
/*
 * TCP global variables
 */
/* Default MSS to use when peer does not send an MSS */
    tm_context(tvTcpDefMss) = TM_TCP_DEF_MSS;
/* default 250 (per millisecond) */
    tm_context(tvTcpIssIncr) = TM_TCP_ISS_INCR;
    tm_context(tvTcpResolution) = TM_TCP_RESOLUTION; /* default 500 ms */
/* User can change tvTcpDefOptions for all connections or via a set socket
 * option for a given connection. Default is:
 * window scale option on, selective ACK option on, Time stamp option on,
 * plus congestion avoidance slow start on, RFC1122 URG pointer mode.
 */
    tm_context(tvTcpDefOptions) = TM_TCP_DEF_OPTIONS;
/*
 * Note: user can set tvTcpDelayAckTime for all connections here,
 * or use socket option to set it for individual connections.
 * Default is 200 ms. Setting it to 0 disables delay ACK, and causes an ACK
 * to be sent for every received packet.
 */
    tm_context(tvTcpDelayAckTime) = TM_TCP_DELAY_ACK_TIME; /* default 200 ms */
/* Tcp connection time, default 75 seconds */
    tm_context(tvTcpConnTime) = TM_TCP_CONN_TIME;
/* Default Tcp retransmission time (default milliseconds) */
    tm_context(tvTcpDefRtoTime) = TM_TCP_DEF_RTO_TIME;
/* min Tcp retransmission time (in milliseconds) */
    tm_context(tvTcpMinRtoTime) = TM_TCP_MIN_RTO_TIME;
/* max Tcp retransmission time (in milliseconds) */
    tm_context(tvTcpMaxRtoTime) = TM_TCP_MAX_RTO_TIME;
/* Max retransmission count (default 12) */
    tm_context(tvTcpMaxReXmitCnt) = TM_TCP_MAX_REXMIT_CNT;
/* min Tcp zero window probe time (in milliseconds) */
    tm_context(tvTcpMinProbeWndTime) = TM_TCP_MIN_PROBEWINDOW_TIME;
/* max Tcp zero window probe time (in milliseconds) */
    tm_context(tvTcpMaxProbeWndTime) = TM_TCP_MAX_PROBEWINDOW_TIME;
/* Amount of time to stay in FIN WAIT 2 when socket has been closed
 * (10 minutes) in seconds.
 */
    tm_context(tvTcpFinWt2Time) = TM_TCP_FINWAIT2_TIME;
/*
 * 2*Maximum segment life time (2*30 seconds) (TIME WAIT time) in
 * milliseconds
 */
    tm_context(tvTcp2MSLTime) = TM_TCP_2MSL_TIME;
/* Keep alive timer (2 hours) in seconds */
    tm_context(tvTcpKeepAliveTime) = TM_TCP_KEEPALIVE_TIME;
/* Keep alive Probe Interval/Idle update time (75s) in seconds. */
    tm_context(tvTcpIdleIntvTime) = TM_TCP_IDLE_INTV;
/* Keep alive Max Probe count (8) */
    tm_context(tvTcpKeepAliveProbeCnt) = TM_TCP_KEEPALIVE_PROBECNT;

/*
 * SLIP variables
 */
    tm_context(tvSlipMtu) = TM_SLIP_MTU;

    tm_context(tvGlobalsSet) = TM_GLOBAL_MAGIC_NUMBER;

/* Initialize default trailer size (usually zero) */
    tm_context(tvPktSendTrailerSize) = (ttPktLen) TM_DEF_SEND_TRAILER_SIZE;

}

/*
 * Second initialization routine. Initializes non user settable global
 * variables and call every local initialization routine. User can change
 * user settable global variables between the 2 initialization calls.
 */
void tfInit (void)
{
    int i;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    int numIfIndx = 0;
#endif

/* support for debug, error and trace logging to circular buffer */
#if (defined(TM_DEBUG_LOGGING) || defined(TM_TRACE_LOGGING) || \
     defined(TM_ERROR_LOGGING))
    tm_context(tvLogCtrlBlkPtr) = 
        tfLogAllocBuf(TM_DEF_MAX_LOG_MSG_LEN, TM_DEF_NUM_LOG_MSGS);
#endif

/*
 * Timer initialization.
 */
    tfTimerInitialize(); /* Should be first */

/*
 * Socket initialization
 */
    tfRandSeed(0xa5f0, 0xf0a5);

/*
 * Initialize the socket array.
 */
    tfSocketInit(tm_context(tvMaxNumberSockets));
/*
 * Initialize the socket tree.
 */
#ifdef TM_LOCK_NEEDED
    tm_bzero(&tm_context(tvSocketRootLock), sizeof(ttLockEntry));
/* Number of open sockets lock */
    tm_bzero((ttVoidPtr)&tm_context(tvSocketOpenLock), sizeof(ttLockEntry));
#endif
    tm_context(tvSocketTableRootPtr) = TM_SOCKET_ENTRY_NULL_PTR;
/*
 * Link Layer Initialization
 * The link layer is done here because the User installs the link layers
 */
    tm_context(tvLinkLayerListPtr) = TM_LINK_NULL_PTR;
#ifdef TM_LOCK_NEEDED
    tm_bzero(&tm_context(tvLinkLayerListLock), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
    
/*
 * Router initialization 
 */
    tfRtInit(); /* Before device initialization */
/* 
 * Proxy ARP initialization
 */
    tm_context(tvProxyHeadPtr) = (ttProxyEntryPtr)0;
#ifdef TM_LOCK_NEEDED
    tm_bzero(&tm_context(tvProxyLockEntry), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
/*
 * Collision Detection initialization
 */
#ifdef TM_USE_AUTO_IP

/*
 * Arp collision detection global variables.
 */
    tm_context(tvArpChkInCBFunc) = (ttArpChkIn)0;
#ifdef TM_LOCK_NEEDED
    tm_bzero(&tm_context(tvArpChkListLock), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
    tm_context(tvArpChkList) = (ttArpChkEntryPtr)0;
    tm_context(tvArpChkActiveEntries) = 0;

#endif /* TM_USE_AUTO_IP */
/*
 * Device initialization (after tfRtInit())
 */
    tm_context(tvLoopbackDevPtr) = TM_DEV_NULL_PTR;
    tm_context(tvNullLinkLayerHandle) = TM_LINK_NULL_PTR;
    tm_context(tvAddedInterfaces) = TM_UL(0); /* number of added interfaces */
    tm_context(tvActiveInterfaces) = 0; /* number of active interfaces */
    tm_context(tvDeviceList) = TM_DEV_NULL_PTR;
#ifdef TM_LOCK_NEEDED
/* Device List Lock */
    tm_bzero(&tm_context(tvDeviceListLock), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
/*
 * IP initialization:
 * IP forward single routing cache, non socket IP send single routing cache,
 * IP send single routing cache lock
 */
/* Zero (non socket) IP Send and IP Forward single routing cache */
    tm_bzero((ttVoidPtr)&tm_context(tvRtIpSendCache), sizeof(ttRtCacheEntry));
    tm_bzero((ttVoidPtr)&tm_context(tvRtIpForwCache), sizeof(ttRtCacheEntry));
#ifdef TM_LOCK_NEEDED
/* Zero IP Send routing cache lock */
    tm_bzero( (ttVoidPtr)&tm_context(tvRtIpSendCacheLock),
              sizeof(ttLockEntry) );
    tm_bzero( (ttVoidPtr)&tm_context(tvRtIpForwCacheLock),
              sizeof(ttLockEntry) );
#endif /* TM_LOCK_NEEDED */
/* tvIpId not initialized on purpose (to save value across reboots) */

/*
 * IP reassembly initialization
 */
#ifdef TM_IP_FRAGMENT
/*
 * We initialize tvIpFragListPtr, tvIpFragTimerPtr as null pointers.
 * We zero the lock for the queue of fragments.
 */
    tm_context(tvIpFHPtr) = (ttIpFHEntryPtr)0;
#ifdef TM_LOCK_NEEDED
    tm_bzero((ttVoidPtr)&tm_context(tvIpFHLock), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
    tm_context(tvIpFHTimerPtr) = TM_TMR_NULL_PTR;
/* Actual number of IP datagrams waiting to be reassembled */
    tm_context(tvFragQSize) = TM_8BIT_ZERO;
#endif /* TM_IP_FRAGMENT */

/*
 * ICMP Initialization
 */
    tm_context(tvIcmpSeqno) = 0; /* should be random number */
/*
 * IGMP initialization
 */
#ifdef TM_IGMP
    tfIgmpInit();
#endif /* TM_IGMP */
/*
 * Raw socket initialization
 */
    tm_context(tvRawSocketPtr) = TM_SOCKET_ENTRY_NULL_PTR;
    tm_bzero((ttVoidPtr)&tm_context(tvRawCacheLock), sizeof(ttLockEntry));
/*
 * UDP initialization
 */
    tm_context(tvUdpSocketPtr) = TM_SOCKET_ENTRY_NULL_PTR;
    tm_bzero((ttVoidPtr)&tm_context(tvUdpCacheLock), sizeof(ttLockEntry));
/*
 * RIP initialization
 */
    tm_context(tvRipSocketDescriptor) = TM_SOCKET_ERROR;
/*
 * BOOTP/DHCP initialization
 */
 #ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    for(numIfIndx =0; numIfIndx< 2; numIfIndx++)
    {
        tm_context(tvBootSocketDescriptor[numIfIndx]) = TM_SOCKET_ERROR;        
    }
 #else
    tm_context(tvBootSocketDescriptor) = TM_SOCKET_ERROR;
 #endif
    tm_context(tvBootRelayAgentDescriptor) = TM_SOCKET_ERROR;
/*
 * TCP initialization
 */
    tfTcpInit();
/*
 * FTPD initialization
 */
    tm_context(tvFtpdExecuting) = 0; /* Server not executing */
/* No ftp server listening socket yet */
    tm_context(tvFtpdListenDesc) = TM_SOCKET_ERROR;
/* Pointer to queue head: RunQ, and List of FTPD open connection entries */
    tm_context(tvFtpdConQHeadPtr) = &tm_context(tvFtpdConQHead);
/* Initialize Run Q, and List of open connections so they be both empty */
    for (i = 0; i < 2; i++)
    {
        tm_context(tvFtpdConQHeadPtr)->servNextQEntryPtr(i) =
                                                tm_context(tvFtpdConQHeadPtr);
        tm_context(tvFtpdConQHeadPtr)->servPrevQEntryPtr(i) =
                                                tm_context(tvFtpdConQHeadPtr);
    }
/* Initialize the execute lock */
#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
    tm_bzero( (ttVoidPtr)&tm_context(tvFtpdExecuteLockEntry),
              sizeof(ttLockEntry) );
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */
/* End of FTPD initialization */

/*
 * TELNETD initialization
 */
    tm_context(tvTeldExecuting) = 0; /* Server not executing */
/* No Telnet server listening socket yet */
    tm_context(tvTeldListenDesc) = TM_SOCKET_ERROR;
/* Pointer to queue head: RunQ, and List of TELNETD open connection entries */
    tm_context(tvTeldConQHeadPtr) = &tm_context(tvTeldConQHead);
/* Initialize Run Q, and List of open connections so they be both empty */
    for (i = 0; i < 2; i++)
    {
        tm_context(tvTeldConQHeadPtr)->servNextQEntryPtr(i) =
                                                tm_context(tvTeldConQHeadPtr);
        tm_context(tvTeldConQHeadPtr)->servPrevQEntryPtr(i) =
                                                tm_context(tvTeldConQHeadPtr);
    }
/* Initialize the execute lock */
#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
    tm_bzero( (ttVoidPtr)&tm_context(tvTeldExecuteLockEntry),
              sizeof(ttLockEntry) );
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */
/* End of TELNETD initialization */


#ifdef TM_SNMP_MIB
/*
 * Initialization of SNMP Agent Mib variables
 */
    tm_zero_struct(tm_context(tvIcmpData));
    tm_zero_struct(tm_context(tvUdpData));
    tm_zero_struct(tm_context(tvTcpData));
    tm_zero_struct(tm_context(tvIpData));
/* Van Jacobson's Algorithm */
    tm_context(tvTcpData).tcpRtoAlgorithm = (ttS32Bit)4;
    tm_context(tvTcpData).tcpRtoMin = (ttS32Bit)tm_context(tvTcpMinRtoTime);
    tm_context(tvTcpData).tcpRtoMax = (ttS32Bit)tm_context(tvTcpMaxRtoTime);
    tm_context(tvTcpData).tcpMaxConn =
                                    (ttS32Bit)tm_context(tvMaxNumberSockets);
#endif /* TM_SNMP_MIB */
#ifdef TM_LOCK_NEEDED
/* tfVSScanF() lock */
    tm_bzero((ttVoidPtr)&tm_context(tvScanfLockEntry), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
/* 
 * Initialize DNS socket descriptor to TM_SOCKET_ERROR (-1) to indicate that 
 * the user hasn't called tfDnsInit() yet.
 */
    tm_context(tvDnsSocket) = TM_SOCKET_ERROR;

/* Initialize IP tunnel handling function (initially disabled) */
    tm_context(tvIpDecapFuncPtr) = (ttIpHandlerFuncPtr) 0;

/* IPsec global variable initialize */
#ifdef TM_USE_IPSEC
    tm_context(tvIpsecPtr) = (ttVoidPtr)0;
#endif

#ifdef TM_USE_IKE
    tm_context(tvIkePtr) = (ttVoidPtr)0;
#endif

/* SNMP Agent global variable initialize */
#ifdef TM_SNMP_MIB
    tm_context(tvSnmpdPtr) = (ttVoidPtr)0;
#endif /* TM_SNMP_MIB */
#ifdef TM_SNMP_CACHE
/* 
 * Initialize SNMP agent caches for ARP table, routing table, 
 * TCP vector table, and UDP socket table.
 */
    tm_bzero(
        (ttVoidPtr)&tm_context(tvSnmpdCaches)[0],
        sizeof(tm_context(tvSnmpdCaches)));
#endif /* TM_SNMP_CACHE */
/*
 * Loopback initialization. Has to be after SNMP agent caches initialization,
 * since tfUseLoopBack() inserts entries in the routing table.
 */
#ifndef TM_SINGLE_INTERFACE_HOME
    (void)tfUseLoopBack();
#endif /* TM_SINGLE_INTERFACE_HOME */

	dnsInit();
}

/*
 * Setup Treck Protocol Stack
 */
int tfStartTreck()
{
    int             errorCode;
    tt32Bit         networkLong;
    
    errorCode = TM_ENOERROR;
#ifdef TM_MULTIPLE_CONTEXT
    if (tvCurrentContext == (ttContextPtr)0)
    {
/* User forgot to create and set the current context */
        errorCode = TM_EFAULT;
    }
    else
#else /* !TM_MULTIPLE_CONTEXT */
/*
 * If user configured multiple contexts, this should be called
 * directly by the user once, before the user creates a context,
 * and calls tfStartTreck() for a context.
 */
    tfInitTreckMultipleContext();
#endif /* TM_MULTIPLE_CONTEXT */
    {
        if (tm_context(tvGlobalsSet) != TM_GLOBAL_MAGIC_NUMBER)
        {
            tfGlobalVarsInit();
        }
        tm_context(tvGlobalsSet) = 0;
/* Check for correct byte order */
        networkLong = TM_NET_ENDIAN_LONG;
#if (defined(TM_TMS320_C3))
        if (    ((*((tt8BitPtr)&networkLong) >> 24) & 0xff)
             == TM_NET_ENDIAN_FIRST )
#elif (defined(TM_TMS320_C5))                              
        if (    ((*((tt8BitPtr)&networkLong) >> 8) & 0xff)
             == TM_NET_ENDIAN_FIRST )
#else /* !TM_TMS320_C3_C5 */
        if ( *((tt8BitPtr)&networkLong) == TM_NET_ENDIAN_FIRST )
#endif /* TM_TMS320_C3_C5 */
        {
            if (tvTimerTickLength != 0)
            {
/* tvTimerTickLength is non zero, OK to initialize the Treck stack */
                tfInit();
            }
            else
            {
/* Zero tick length not permitted */
                errorCode = TM_EPERM;
#ifdef TM_ERROR_CHECKING
                tfKernelWarning( "tfStartTreck",
"Please call tfInitTreckOption with a non zero TM_OPTION_TICK_LENGTH value");
#endif /* TM_ERROR_CHECKING */
            }
        }
        else
        {
            errorCode = TM_EFAULT;
#ifdef TM_ERROR_CHECKING
#ifdef TM_LITTLE_ENDIAN
            tfKernelError( "tfStartTreck",
"Please re-compile the code with TM_LITTLE_ENDIAN removed from trsystem.h");
#else /* !TM_LITTLE_ENDIAN */
            tfKernelError( "tfStartTreck",
"Please re-compile the code with TM_LITTLE_ENDIAN defined in trsystem.h");
#endif /* !TM_LITTLE_ENDIAN */
#endif /* TM_ERROR_CHECKING */
        }
    }
    return (errorCode);
}

#ifdef TM_MULTIPLE_CONTEXT

ttUserContext tfCreateTreckContext (void)
{
    ttContextPtr contextPtr;

    contextPtr = tm_kernel_malloc(sizeof(ttContext));
    return (ttUserContext)contextPtr;
}

void tfSetCurrentContext (ttUserContext contextHandle)
{
    tvCurrentContext = (ttContextPtr)contextHandle;
}

ttUserContext tfGetCurrentContext (void)
{
    return (ttUserContext)tvCurrentContext;
}

#endif /* TM_MULTIPLE_CONTEXT */
