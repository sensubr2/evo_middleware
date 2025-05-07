/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Global Definitions for trinit.c.
 * Filename: trglobal.h
 * Author: Odile & Paul
 * Date Created:
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:56  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#ifndef _TRGLOBAL_H_

#define _TRGLOBAL_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Global variables for all contexts.
 */

/*
 * Pend/Post global variable.
 */
TM_EXTERN tt8Bit                tvPendPostEnabled;

/*
 * lock global variable.
 */
TM_EXTERN tt8Bit                tvLockEnabled;

/* Counting semaphores recycle list */
TM_EXTERN ttCountSemPtr         TM_GLOBAL_NEAR tvCountSemListPtr;

#ifdef TM_ERROR_CHECKING
/* Temporary buffer used by tm_assert() to build the error message */
TM_EXTERN char                  tvAssertTempBuf[256];
#endif  /* TM_ERROR_CHECKING */

/*
 * PPP global variables. Kludge to return a non null pointer to the user.
 * Will always have zero in it. So context insensitive.
 */
TM_EXTERN char                  tvChapEmptyString[1];

/* IP header Id incremented every time an IP datagram is sent. */
TM_EXTERN tt16Bit               tvIpId;

/*
 * Timer global variables
 */
TM_EXTERN  unsigned             tvTimerTickLength;
TM_EXTERN tt32Bit               tvTime;

/* Low Water Mark for notifying device send completes. Accessed in ISR. */
TM_EXTERN tt32Bit               tvNotifySendCompLowWater;

#ifdef TM_USE_INDRT
/* GHS INDRT debugger: pointer to INDRT specific structure. Accessed in ISR */
TM_EXTERN ttVoidPtr             tvIndrtPtr;
#endif /* TM_USE_INDRT */

/*
 * Simple heap variables
 */
TM_EXTERN tt32BitPtr            tvSimpleHeapPtr;
TM_EXTERN tt32BitPtr            tvSimpleHeapFreeListPtr;
TM_EXTERN tt32Bit               tvSimpleHeapIndex;
TM_EXTERN tt32Bit               tvSimpleHeapTotalSize;
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvSimpleHeapLock;
#endif /* TM_LOCK_NEEDED */


#ifdef TM_ERROR_CHECKING
TM_EXTERN tt32Bit               tvGetRawCount;
TM_EXTERN tt32Bit               tvFreeRawCount;
#endif /* TM_ERROR_CHECKING */
/*
 * Only used for dynamic memory management.
 */
#ifdef TM_USE_DYNAMIC_MEMORY
/*
 * Raw Memory Queues
 */
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvBufQ1ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvBufQ2ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvBufQ3ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvBufQ4ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvBufQ5ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvBufQ6ListPtr;

/* List of recycled packet buffers */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvPakListPtr;
/* List of recycled IP fragment heads */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvIpFListPtr;
/* List of recycled ARP resolution blocks */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvResListPtr;
/* List of proxy ARP entries */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvPrxListPtr;
/* Queue of recycled timers */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvTimListPtr;
/* Queue of recycled UDP/ICMP sockets */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvSocListPtr;
/* Queue of recycled TCP sockets/state vectors combination */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvTcpListPtr;
/* Queue of recycled routing entries / ARP entries */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvRteListPtr;
/* Queue of recycled IGMP entries */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvIgmpListPtr;
/* Recycle list of TCP SEL ACK blocks */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvSackListPtr;
/* Select pend entry recycle list */
TM_EXTERN ttRcylPtr             TM_GLOBAL_NEAR tvSelListPtr;

/*
 * Memory Queue Locks
 */
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvBufQ1LockEntry;
TM_EXTERN ttLockEntry           tvBufQ2LockEntry;
TM_EXTERN ttLockEntry           tvBufQ3LockEntry;
TM_EXTERN ttLockEntry           tvBufQ4LockEntry;
TM_EXTERN ttLockEntry           tvBufQ5LockEntry;
TM_EXTERN ttLockEntry           tvBufQ6LockEntry;

/* Recycle lists locks */
TM_EXTERN ttLockEntry           tvPakListLock; /* Packet recycle list lock */
/* IP Fragment Head recycle list lock (Not needed) */
TM_EXTERN ttLockEntry           tvIpFListLock;
/* ARP resolution recycle list lock */
TM_EXTERN ttLockEntry           tvResListLock;
/* Proxy ARP recycle list lock (Not needed) */
TM_EXTERN ttLockEntry           tvPrxListLock;
TM_EXTERN ttLockEntry           tvTimListLock; /* timer recycle list lock */
/* To lock the recycle LIFO queue of router entries */
TM_EXTERN ttLockEntry           tvRteListLock;

/* To lock the recycle LIFO queue of UDP/ICMP sockets */
TM_EXTERN ttLockEntry           tvSocListLock;
/* To lock the recycle LIFO queue of TCP socket/state vectors combination */
TM_EXTERN ttLockEntry           tvTcpListLock;
/* To lock the recycle LIFO queue of IGMP entries */
TM_EXTERN ttLockEntry           tvIgmpListLock;
/* Lock for the Sel Ack block queue */
TM_EXTERN ttLockEntry           tvSackListLock;
/* Select pend entry recycle list lock */
TM_EXTERN ttLockEntry           tvSelListLock;
#endif /* TM_LOCK_NEEDED */
#endif /* TM_USE_DYNAMIC_MEMORY */

#ifdef TM_USE_SHEAP
/* Only when using tfMalloc() */
/*
 * Whether SNMP/applications tm_malloc queues have been initialized.
 */
TM_EXTERN tt8Bit                tvMallocInitialized;
/* Raw User Memory Queues */
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ0ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ1ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ2ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ3ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ4ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ5ListPtr;
TM_EXTERN ttRawMemoryPtr        TM_GLOBAL_NEAR tvUserBufQ6ListPtr;
#ifdef TM_ERROR_CHECKING
TM_EXTERN ttS32Bit              tvMallocCount;
TM_EXTERN ttS32Bit              tvFreeCount;
#endif /* TM_ERROR_CHECKING */

#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvMallocLockEntry;
#endif /* TM_LOCK_NEEDED */
#endif /* TM_USE_SHEAP */

/*
 * Ethernet global variables
 */

TM_EXTERN ttEnetAddressUnion    tvEtherBroadcast;

/*
 * Device driver ISR parameters global variable
 */
TM_EXTERN ttDeviceIsrPara       tvDeviceIsrPara[TM_MAX_NUMBER_DEVICES];

#ifdef TM_MULTIPLE_CONTEXT

/* Current context */

/*
 * Per context variables.
 */

typedef struct tsContext
{
/* support for debug, error and trace logging to circular buffer */
#if (defined(TM_DEBUG_LOGGING) || defined(TM_TRACE_LOGGING) || \
     defined(TM_ERROR_LOGGING))
            ttLogCtrlBlkPtr      tvLogCtrlBlkPtr;
#endif

/* 
 * Globals Initialized Flag
 */
            tt32Bit               tvGlobalsSet;
/*
 * Timer variables.
 */
/* Control block for managing timer queues */
            ttTimerCtrl           tvTimerCtrl;

/*
 * ARP Resolve Queue
 */
            ttPacketPtr           tvArpResolveQueuePtr;
#ifdef TM_LOCK_NEEDED
            ttLockEntry           tvArpResolveQLock;
            ttLockEntry           tvArpResolveLockEntry;
#endif /* TM_LOCK_NEEDED */

/*
 * ARP resolution
 */

            tt32Bit               tvArpRequestTries;
            tt32Bit               tvArpRetryTime;
            tt32Bit               tvArpQuietTime;


/* 
 * ARP cache
 */

/* ARP entry timeout in milliseconds (600,000) */
            tt32Bit               tvArpTimeout;
/* ARP entries timer resolution in milliseconds (60,000) */
            tt32Bit               tvArpResolution;
/* Maximum number of ARP cache entries */
            int                   tvArpMaxEntries;
/* No socket errorCode */
            int                   tvErrorCode;
/*
 * Proxy ARP table
 */
/* Pointer to first element of proxy Arp table */
            ttProxyEntryPtr       tvProxyHeadPtr;
/* Proxy Lock */
            ttLockEntry           tvProxyLockEntry;

/*
 * Socket Array of Pointers to the Socket Entries
 */
/* Allocated out of heap from size passed into initialize */
            ttSocketEntryPtrPtr   tvSocketArray;
            tt16BitPtr            tvSocketErrorArray;
/* Maximum number of sockets */
            tt32Bit               tvMaxNumberSockets;
/* Number of open sockets */
            tt32Bit               tvNumberOpenSockets;
/* Last slot used in the socket array */
            tt32Bit               tvSocketSearchIndex;
#ifdef TM_LOCK_NEEDED
/* Socket array lock */
            ttLockEntry           tvSocketArrayLock;
#endif /* TM_LOCK_NEEDED */

/* The root of the user socket table (red-black tree, or linked list) */
            ttSocketEntryPtr      tvSocketTableRootPtr;
#ifdef TM_LOCK_NEEDED
/* Note: this one lock actually locks ALL of the red-black trees,
   connection-oriented and connectionless, for this context. */
            ttLockEntry           tvSocketRootLock;
/* To lock the number of open sockets */
            ttLockEntry           tvSocketOpenLock;
#endif /* TM_LOCK_NEEDED */

/* 
 * Default Socket Queue Sizes
 */
            tt32Bit               tvDefRecvQueueBytes; /* receive queue */
            tt32Bit               tvDefSendQueueBytes; /* send queue */
/* send OOB data queue */
            tt32Bit               tvDefSendOobQueueBytes;

/* 
 * IP global variables
 */
 
#ifdef TM_IP_FRAGMENT
/* Ip collection (reassembly) */
/* default fragmentation timer resolution is 1 second */
            tt32Bit               tvFragResolution; /* in milliseconds */
/* Maximum size in bytes of an IP datagram waiting to be reassembled */
            tt32Bit               tvFragEntryMaxSize;
#endif /* TM_IP_FRAGMENT */
            ttIpAddress           tvRouterId; /* Router Id */
            ttUserIpForwCBFuncPtr tvIpForwCBFuncPtr;
/* Single routing cache entry for forwarding IP packets */
            ttRtCacheEntry        tvRtIpForwCache;
/*
 * single routing cache entry for sending IP packets (used by non socket
 * IP Send's)
 */
            ttRtCacheEntry        tvRtIpSendCache;
/* Lock entry to access last sent packet routing cache */
#ifdef TM_LOCK_NEEDED
            ttLockEntry           tvRtIpSendCacheLock;
#endif /* TM_LOCK_NEEDED */

/* Lock entry to access last forwarded packet routing cache */
#ifdef TM_SINGLE_INTERFACE_HOME
#ifdef TM_LOCK_NEEDED
            ttLockEntry           tvRtIpForwCacheLock;
#endif /* TM_LOCK_NEEDED */
#else /* !TM_SINGLE_INTERFACE_HOME */
/*
 * Needed also when TM_LOCK_NEEDED not defined, because it is passed as
 * a parameter to tfIpSendPacket() inside tfIpForwardPacket().
 */
            ttLockEntry           tvRtIpForwCacheLock;
#endif /* TM_SINGLE_INTERFACE_HOME */

/*
 * IP Reassembly global variables.
 */
/* queue of fragment heads */
            ttIpFHEntryPtr        tvIpFHPtr;
#ifdef TM_LOCK_NEEDED
/*
 * lock for the fragment heads list, and recycle queue of fragment heads
 * Use only one lock for the 2 lists, since the recycle list is always
 * accessed when the fragment head list is accessed.
 */
            ttLockEntry           tvIpFHLock;
#endif
/* Aging timer for fragments */
            ttTimerPtr            tvIpFHTimerPtr;
 
/* 
 * Pointer to IP decapsulation routine.  Initialized to null by 
 * tfGlobalVarsInit and set by tfUseIpTunneling
 */
            ttIpHandlerFuncPtr    tvIpDecapFuncPtr;

/*
 * BOOTP/DHCP global variables
 */
/* BOOTP/DHCP client socket */
            int                   tvBootSocketDescriptor;
/* BOOTP/DHCP relay agent socket */
            int                   tvBootRelayAgentDescriptor;
/* BOOTP/DHCP Relay variables */
            ttDeviceEntryPtr      tvBootServDevEntryPtr;
            ttIpAddress           tvBootServIpAddress;

/*
 * Maximum user DHCP entries per device (on top of the TM_MAX_IPS_PER_IF
 * automatic configuration entries.)
 * (Default 0)
 */
            int                   tvMaxUserDhcpEntries;
/*
 * Router global variables
 */
/* RIP socket */
            int                   tvRipSocketDescriptor;
/*
 * Maximum number of routing entries, not including ARP cache entries
 */
            int                   tvRtMaxEntries;
#ifdef TM_ERROR_CHECKING
/* Number of routing entries out of the tree, but not in the recycle queue */
            int                    tvRteLimboCount;
#else /* !TM_ERROR_CHECKING */
            int                    tvIntFiller1;
#endif /* TM_ERROR_CHECKING */
/* Number of dynamic routing entries */
            int                    tvRtEntriesCount;

/* Number of ARP entries and cloned multicast entries */
            int                    tvRtArpEntriesCount;

/* Aging Router timer resolution */
            tt32Bit               tvRtTimerResolution;
/* Default RIP/Redirect entry timeout value */
            tt32Bit               tvRtTimeout;

#ifdef TM_PMTU_DISC
/*
 * Default Path MTU host routing entry timeout when the Path MTU estimate
 * is decreased in milliseconds. (10 minutes).
 */
            tt32Bit               tvRtDecreasedMtuTimeout;
/*
 * Default Path MTU host routing entry timeout when a larger path MTU estimate
 * is attempted in milliseconds. (2 minutes).
 */
            tt32Bit               tvRtLargerMtuTimeout;
#endif /* TM_PMTU_DISC */

/*
 * Empty Routing Table:
 * Structure containing three radix root nodes in the Patricia tree.
 * The middle one is the head of the tree. The left one is the root
 * leaf with all bits 0, and the right one is the root leaf with all
 * bits 1 (invalid route entry). (The default gateway in the Patricia
 * tree will be stored as a duplicate of the root left leaf.)
 */
            ttRtRadixHeadEntry     tvRtRadixTreeHead;
/* Point to the top radix node (middle one in tvRtRadixTreeHead) */
            ttRtRadixNodePtr       tvRtTreeHeadPtr;

#ifdef TM_LOCK_NEEDED
/* To lock the tree for read or write access */
            ttLockEntry            tvRtTreeLock;
#endif  

/* Aging route timer */
            ttTimerPtr             tvRtTimerPtr;
            ttTimerPtr             tvRtArpTimerPtr;
/*
 * IGMP global variables
 */
#ifdef TM_IGMP
/* Default IGMP V1 Router present timeout in milliseconds (400 seconds) */
            int                   tvIgmpRouterV1Timeout;
/* Default IGMP Unsolicited Report interval (10 secons) */
            int                   tvIgmpUnsolReportIntv;
/*
 * Number of Ethernet multicast entries that can be allocated per allocation.
 */
            int                   tvEnetMcastBlockEntries;
/* Maximum number of successive tvEnetMcastBlockEntries allocations */
            int                   tvEnetMcastMaxAllocations;
#endif /* TM_IGMP */

#ifdef TM_USE_AUTO_IP
/*
 * Arp collision detection global variables.
 */
            ttArpChkIn            tvArpChkInCBFunc;
#ifdef TM_LOCK_NEEDED
            ttLockEntry           tvArpChkListLock;
#endif /* TM_LOCK_NEEDED */
            ttArpChkEntryPtr      tvArpChkList;
            ttIpAddress           tvAutoIpAddress;
            int                   tvArpChkActiveEntries;
#endif /* TM_USE_AUTO_IP */

/*
 * Raw socket global variables
 */
            ttSocketEntryPtr      tvRawSocketPtr;
            ttLockEntry           tvRawCacheLock;
    
/*
 * UDP global variable
 */
            ttSocketEntryPtr      tvUdpSocketPtr;
            ttLockEntry           tvUdpCacheLock;

/*
 * TCP global variables
 */
/* TCP timer resolution in milli-seconds */
            tt32Bit               tvTcpResolution;
/* TCP delay ACK timeout in milli-seconds. Disabled is set to zero. */
            tt32Bit               tvTcpDelayAckTime;
 /* ISS increase for each elapsed second */
            tt32Bit               tvTcpIssIncr;
/* Tcp connection timeout in milli-seconds */
            tt32Bit               tvTcpConnTime;
/* Default Tcp retransmission time in milli-seconds */
            tt32Bit               tvTcpDefRtoTime;
/* min Tcp retransmission time in milli-seconds */
            tt32Bit               tvTcpMinRtoTime;
/* max Tcp retransmission time in milli-seconds */
            tt32Bit               tvTcpMaxRtoTime;
/* min Tcp zero window probe time in milli-seconds */
            tt32Bit               tvTcpMinProbeWndTime;
/* max Tcp zero window probe time in milli-seconds */
            tt32Bit               tvTcpMaxProbeWndTime;
/* Max retransmission count */
            int                   tvTcpMaxReXmitCnt;
/*
 * Amount of time to stay in FIN WAIT 2 when socket has been closed
 * (Default 10 minutes)
 */
            int                   tvTcpFinWt2Time; /* in seconds */
/* 2 * Maximum segment life time (2 * 30 seconds) (TIME WAIT time) */
            int                   tvTcp2MSLTime; /* in seconds */
/* Keep alive time (2 hours) in seconds */
            int                   tvTcpKeepAliveTime; /* in seconds */
/* Keep alive Probe Interval/Idle update time (75s) in seconds */
            int                   tvTcpIdleIntvTime; /* in seconds */
/* Keep alive Max Probe count (8) */
            int                   tvTcpKeepAliveProbeCnt;

/* One cache entry for TCP incoming packets */
            ttTcpVectPtr          tvTcpVectPtr;
#ifdef TM_LOCK_NEEDED
/* Lock for the one cache entry for TCP incoming packets */
            ttLockEntry           tvTcpCacheLock;
#endif /* TM_LOCK_NEEDED */
/*
 * One empty TCP state vector pointer (to allow usage of state functions for
 * destination with no TCP state vector)
 */
            ttTcpVectPtr          tvTcpClosedVectPtr;
/*
 * Initial sequence number (incremented by 1 every 4us) and used by
 * the TCP code to initialize the initial sequence number (corresponding
 * to the SYN) of a new connection.
 */
            ttSqn                 tvTcpIss;
/* keep track of time change */
            tt32Bit               tvTcpTimerTime;
/*
 * Device Entries
 */
            ttDeviceEntryPtr      tvDeviceList; /* The first Active Device */
#ifdef TM_LOCK_NEEDED
/* Device List Lock */
            ttLockEntry           tvDeviceListLock;
#endif /* TM_LOCK_NEEDED */
            ttDeviceEntryPtr      tvLoopbackDevPtr; /* loop back device */

            ttLinkLayerEntryPtr   tvLinkLayerListPtr;
#ifdef TM_LOCK_NEEDED
            ttLockEntry           tvLinkLayerListLock;
#endif /* TM_LOCK_NEEDED */
            ttLinkLayerEntryPtr   tvNullLinkLayerHandle; /* Null link layer */

/* Size of trailer to add to tail of outgoing packets.  Initialized to zero */
            ttPktLen              tvPktSendTrailerSize;

/*
 * FTP server global variables. Initialized in tfInit().
 */

/*
 * FTP server queue of connection entries.
 */
/* Pointer to FTP server connection queue head */
            ttServerQueuePtr      tvFtpdConQHeadPtr;
/* Head of the FTP server connection queue */
            ttServerQueue         tvFtpdConQHead;
/*
 * Lock for ftpd execution (protects #PendingConnections, RUN Q, connection
 * list, FTPD executing state (tvFtpdExecuting, tlFtpdShutdown,
 * tvFtpdListenDesc), and CB flags in each entry in RUN Q).
 */
#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
            ttLockEntry           tvFtpdExecuteLockEntry;
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */

/* FTPD listening descriptor */
            int                   tvFtpdListenDesc;

/* Indicates whether the FTPD is executing */
            int                   tvFtpdExecuting;
/*
 * FTPD variables initialized when user starts the FTPD (tfFtpdUserStart()).
 */
/* User file system flags */
            int                   tvFtpdFsFlags;
/* Ascii like binary for FTP file transfer */
            int                   tvFtpdFsTypeFlag;
/* Maximum number of open connections */
            int                   tvFtpdMaxConnections;
/* Keep track of number of open connections */
            int                   tvFtpdOpenConnections;
/* Keep track of number of pending connections */
            int                   tvFtpdPendingConnections;
/* FTPD blocking or non blocking */
            int                   tvFtpdBlockingState;
/* Indicates whether the FTPD is shutdown */
            int                   tvFtpdShutdown;

/* maximum number of timers we execute in a single call to tfTimerExecute,
   a value of 0 means there is no limit */
            int                   tvTimerMaxExecute;

/* Ftp connections Idle timeout */
            tt32Bit               tvFtpdIdleTimeout;
/* Pend counting semaphore for the FTPD */
            ttPendEntry           tvFtpdPendSem;
/*
 * SNMP AGENT MIB variables
 */
#ifdef TM_SNMP_MIB
            ttIcmpMib             tvIcmpData;
            ttUdpMib              tvUdpData;
            ttTcpMib              tvTcpData;
            ttIpMib               tvIpData;
#endif /* TM_SNMP_MIB */

/*
 * tfVSScanF() lock
 */
#ifdef TM_LOCK_NEEDED
/* Proxy Arp lock */
            ttLockEntry           tvScanfLockEntry;
#endif /* TM_LOCK_NEEDED */

/* Pointer to TELNET server connection queue head */
            ttServerQueuePtr      tvTeldConQHeadPtr;
/* Head of the TELNET server connection queue */
            ttServerQueue         tvTeldConQHead;
#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
            ttLockEntry           tvTeldExecuteLockEntry;
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */
            int                   tvTeldExecuting;
            int                   tvTeldListenDesc;
/*
 * Variables initialized when user starts the TELNETD
 */
/* Telnet options on */
            int                   tvTeldOptionsAllowed;
/* Maximum number of open connections */
            int                   tvTeldMaxConnections;
/* Keep track of number of open connections */
            int                   tvTeldOpenConnections;
/* Keep track of number of pending connections */
            int                   tvTeldPendingConnections;
/* TELNETD blocking or non blocking */
            int                   tvTeldBlockingState;
/* Indicates whether the TELNETD is shutdown */
            int                   tvTeldShutdown;
/* Telnet connections Idle timeout */
            tt32Bit               tvTeldIdleTimeout;
#ifdef TM_PEND_POST_NEEDED
/* Pend counting semaphore for the TELNETD */
            ttPendEntry           tvTeldPendSem;
#endif /* TM_PEND_POST_NEEDED */

/*
 * DNS resolver variables
 */
/* List of DNS servers in order of priority (index 0 is primary, etc) */
            ttIpAddress           tvDnsServerList[TM_DNS_MAX_SERVERS];

/* Points to the start of the DNS cache */
            ttDnsCacheEntryPtr    tvDnsCachePtr;

#ifdef TM_LOCK_NEEDED
            ttLockEntry           tvDnsLockEntry;

            ttLockEntry           tvDnsCacheLockEntry;
#endif /* TM_LOCK_NEEDED */
/* Socket used for all DNS resolver activity */
            int                   tvDnsSocket;
/* Number of entries current in the DNS cache */
            int                   tvDnsCacheEntries;
/* indicates blocking mode of resolver: TM_BLOCKING_ON or TM_BLOCKING_OFF */
            int                   tvDnsBlockingMode;
/* Maximum number of entries in the DNS cache.  Settable by user. */
            int                   tvDnsCacheSize;
/* Maximum number of query retransmissions to attempt */
            int                   tvDnsRetries;
/* Time (in seconds) to wait for a response to come back from the DNS server */
            int                   tvDnsTimeout;
/*
 * Variables used for random seed generator.
 */
            tt16Bit               tvVector1;
            tt16Bit               tvVector2;
/*
 * Threshold in bytes below which we try and append to previous send buffer
 * for TCP
 */
            tt16Bit               tvDefSendAppendThreshold;
/*
 * Fraction use of the buffer below which we try and append to previous
 * recv buffer for TCP
 */
            tt16Bit               tvDefRecvAppendFraction;
/*
 * Fraction use of the buffer below which we try and copy to a smaller
 * recv buffer for UDP
 */
            tt16Bit               tvDefRecvCopyFraction;

/* Default Linger time when closing a TCP socket */
            tt16Bit               tvDefLingerTime;

/* Default TCP options: window scale, selective ACK, time stamp options, plus
 * default congestion avoidance
 */
            tt16Bit               tvTcpDefOptions;
/* 
 * ICMP global variables
 */
            tt16Bit               tvIcmpSeqno; /* for request/reply */
/*
 * TCP global variables
 */
            tt16Bit               tvTcpDefMss; /* Default TCP MSS */
/*
 * SLIP global variables
 */
            tt16Bit               tvSlipMtu;
/*
 * DNS resolver variables
 */
/* Last request ID to be sent. */
            tt16Bit               tvDnsRequestId;

/* Default socket options */
            tt16Bit               tvSocDefOptions;

/*
 * ARP cache
 */
/* Whether to store gratuitious ARP cache mappings */
            tt8Bit                tvArpSmart;
/* 
 * IP global variables
 */
/* Forward directed broadcast IP packets (default is 1) */
            tt8Bit                tvIpDbcastForward;
#ifdef TM_IP_MCAST_FORWARD
/* forward multicast IP packets (always 0) */
            tt8Bit                tvIpMcastForward;
#else /* ! TM_IP_MCAST_FORWARD */
            tt8Bit                tvCharFiller1;
#endif /* TM_IP_MCAST_FORWARD */
/* Fragment bigger than MTU packets */
            tt8Bit                tvIpFragment;  /* default 0 */
#ifdef TM_IP_FRAGMENT
/* Ip collection (reassembly) */
/* IP Reassembly timeout in seconds. Default is 60 */
            tt8Bit                tvFragTtl;
/* Maximum allowed number of IP datagrams waiting to be  reassembled. */
            tt8Bit                tvFragMaxQSize;
/* Actual number of IP datagrams waiting to be reassembled */
            tt8Bit                tvFragQSize;
#else /* !TM_IP_FRAGMENT */
            tt8Bit                tvCharFiller2[3];
#endif /* TM_IP_FRAGMENT */
/* default IP time to live */
            tt8Bit                tvIpDefTtl;
/* Default IP TOS */
            tt8Bit                tvIpDefTos;

/* Host(do not forward) or Router (forward) */
            tt8Bit                tvIpForward; /* 0 means host, 1 router */
/* 1 means multicast router */
            tt8Bit                tvIpMcastForward;
/*
 * BOOTP/DHCP variables.
 */
            tt8Bit                tvBootServMhomeIndex;
/*
 * RIP variables
 */
/* Rip enabled/disabled */
            tt8Bit                tvRipOn;
/*
 * tvRipSendMode has 4 possible values that determine the RIP packets being
 * sent: TM_RIP_NONE (no RIP packets are being sent),
 * TM_RIP_1 (only RIP 1 packets are being sent), TM_RIP_1_COMPAT
 * (default, sending only RIP 2 packets, broadcasting them ),
 * TM_RIP_2 (sending only RIP 2 packets, multicasting them)
 */
            tt8Bit                tvRipSendMode;
/*
 * tvRipRecvMode has 4 possible values that determine the RIP packets being
 * received: TM_RIP_NONE (no RIP packets are being received),
 * TM_RIP_1 (only RIP 1 packets are being received),
 * TM_RIP_2 (only RIP 2 packets are being received),
 * TM_RIP_1|TM_RIP_2 (both RIP 1 and Rip 2 packets are being received)
 */
            tt8Bit                tvRipRecvMode;
/* 
 * ICMP global variables
 */
            tt8Bit                tvIcmpAddrMaskAgent;
/*
 * UDP global variable
 */
/* Enable/disable Udp cheksum. Default is 1 (enabled). */
            tt8Bit                tvUdpChecksumOn;
/*
 * Device entries
 */
/*
 * Number of added interfaces. Adding interfaces increments this value.
 * Initialized to zero. Does not include Loop back interface.
 */
            tt8Bit                tvAddedInterfaces;

/*
 * Number of configured interfaces. Configuring interfaces increments
 * this value, unconfiguring interfaces decrements it. Initialized to zero.
 * Does not include Loop back interface.
 */
            tt8Bit                tvActiveInterfaces;
            tt8Bit                tvCharFiller3;
#ifdef TM_USE_IPSEC  /* IPsec global variable, of type ttIpsecEntryPtr */
            ttVoidPtr             tvIpsecPtr;
#endif
#ifdef TM_USE_IKE  /* IKE global variable, of type ttIkeGlobalPtr */
            ttVoidPtr             tvIkePtr;
#endif

#ifdef TM_SNMP_MIB
            ttVoidPtr             tvSnmpdPtr;
#endif /* TM_SNMP_MIB */
#ifdef TM_SNMP_CACHE
            ttSnmpdCacheHead      tvSnmpdCaches[TM_SNMPD_CACHES];
#endif /* TM_SNMP_CACHE */
} ttContext;

typedef ttContext TM_FAR * ttContextPtr;

TM_EXTERN ttContextPtr             tvCurrentContext;

#else /* ! TM_MULTIPLE_CONTEXT */

/*
 * Global variables that could be in a context.
 */

/* support for debug, error and trace logging to circular buffer */
#if (defined(TM_DEBUG_LOGGING) || defined(TM_TRACE_LOGGING) || \
     defined(TM_ERROR_LOGGING))
TM_EXTERN ttLogCtrlBlkPtr       tvLogCtrlBlkPtr;
#endif

/*
 * Timer global variables
 */
/*
 * Timer variables.
 */
/* maximum number of timers we execute in a single call to tfTimerExecute,
   a value of 0 means there is no limit */
TM_EXTERN int                   tvTimerMaxExecute;

/* Control block for managing timer queues */
TM_EXTERN ttTimerCtrl           tvTimerCtrl;

/* 
 * Globals Initialized Flag
 */
TM_EXTERN tt32Bit               tvGlobalsSet;

/*
 * Variables used for random seed generator.
 */
TM_EXTERN tt16Bit               tvVector1;
TM_EXTERN tt16Bit               tvVector2;

/*
 * ARP Resolve Queue
 */
TM_EXTERN ttPacketPtr           TM_GLOBAL_NEAR tvArpResolveQueuePtr;
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvArpResolveQLock;
TM_EXTERN ttLockEntry           tvArpResolveLockEntry;
#endif /* TM_LOCK_NEEDED */

/*
 * ARP resolution
 */

TM_EXTERN tt32Bit               tvArpRequestTries;
TM_EXTERN tt32Bit               tvArpRetryTime;
TM_EXTERN tt32Bit               tvArpQuietTime;


/* 
 * ARP cache
 */

/* ARP entry timeout in milliseconds (600,000) */
TM_EXTERN tt32Bit               tvArpTimeout;
/* ARP entries timer resolution in milliseconds (60,000) */
TM_EXTERN tt32Bit               tvArpResolution;
/* Maximum number of ARP entries */
TM_EXTERN int                   tvArpMaxEntries;
/* Whether to store gratuitious ARP mappings */
TM_EXTERN tt8Bit                tvArpSmart;

/*
 * Proxy ARP table
 */
/* Pointer to first element of proxy Arp table */
TM_EXTERN ttProxyEntryPtr       TM_GLOBAL_NEAR tvProxyHeadPtr;
TM_EXTERN ttLockEntry           tvProxyLockEntry;

#ifdef TM_USE_AUTO_IP
/*
 * Arp collision detection global variables.
 */
TM_EXTERN ttArpChkIn            tvArpChkInCBFunc;
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvArpChkListLock;
#endif /* TM_LOCK_NEEDED */
TM_EXTERN ttArpChkEntryPtr      tvArpChkList;
TM_EXTERN ttIpAddress           tvAutoIpAddress;
TM_EXTERN int                   tvArpChkActiveEntries;
#endif /* TM_USE_AUTO_IP */

/*
 * Socket Array of Pointers to the Socket Entries
 */
/* Allocated out of heap from size passed into initialize */
TM_EXTERN ttSocketEntryPtrPtr   TM_GLOBAL_NEAR tvSocketArray;
/* Maximum number of sockets */
TM_EXTERN tt32Bit               tvMaxNumberSockets;
/* Number of open sockets */
TM_EXTERN tt32Bit               tvNumberOpenSockets;
TM_EXTERN tt32Bit               tvSocketSearchIndex;
TM_EXTERN tt16BitPtr            TM_GLOBAL_NEAR tvSocketErrorArray;
/* No socket errorCode */
TM_EXTERN int                   tvErrorCode;
#ifdef TM_LOCK_NEEDED
/* Socket array lock */
TM_EXTERN ttLockEntry           tvSocketArrayLock;
#endif /* TM_LOCK_NEEDED */

/* Default socket options */
TM_EXTERN tt16Bit               tvSocDefOptions;

/* The root of the user socket table (red-black tree, or linked list) */
TM_EXTERN ttSocketEntryPtr      TM_GLOBAL_NEAR tvSocketTableRootPtr;
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvSocketRootLock;
/* To lock the number of open sockets */
TM_EXTERN ttLockEntry           tvSocketOpenLock;
#endif /* TM_LOCK_NEEDED */

/* 
 * Default Socket Queue Sizes
 */
TM_EXTERN tt32Bit               tvDefRecvQueueBytes; /* receive queue */
TM_EXTERN tt32Bit               tvDefSendQueueBytes; /* send queue */
/* send OOB data queue */
TM_EXTERN tt32Bit               tvDefSendOobQueueBytes;
/*
 * Threshold in bytes below which we try and append to previous send buffer
 * for TCP
 */
TM_EXTERN tt16Bit               tvDefSendAppendThreshold;
/*
 * Fraction use of the buffer below which we try and append to previous
 * recv buffer for TCP
 */
TM_EXTERN tt16Bit               tvDefRecvAppendFraction;
/*
 * Fraction use of the buffer below which we try and copy to a smaller
 * recv buffer for UDP
 */
TM_EXTERN tt16Bit               tvDefRecvCopyFraction;

/* Default Linger time when closing a TCP socket */
TM_EXTERN tt16Bit               tvDefLingerTime;

/* Default TCP options: window scale, selective ACK, time stamp options, plus
 * default congestion avoidance
 */
TM_EXTERN tt16Bit               tvTcpDefOptions;

/* 
 * IP global variables
 */
 
/* Forward directed broadcast IP packets (default is 1) */
TM_EXTERN tt8Bit                tvIpDbcastForward;
#ifdef TM_IP_MCAST_FORWARD
/* forward multicast IP packets (always 0) */
TM_EXTERN tt8Bit                tvIpMcastForward;
#endif /* TM_IP_MCAST_FORWARD */
/* Fragment packets bigger than MTU */
TM_EXTERN tt8Bit                tvIpFragment;  /* default 0 */
#ifdef TM_IP_FRAGMENT
/* Ip collection (reassembly) */
/* default IP reassembly timer resolution is 1 second */
TM_EXTERN tt32Bit               tvFragResolution; /* in milliseconds */
/* Maximum size in bytes of an IP datagram waiting to be reassembled */
TM_EXTERN tt32Bit               tvFragEntryMaxSize;
/* Maximum allowed number of IP datagrams waiting to be  reassembled. */
TM_EXTERN tt8Bit                tvFragMaxQSize;
/* Actual number of IP datagrams waiting to be reassembled */
TM_EXTERN tt8Bit                tvFragQSize;
/* IP Reassembly timeout in seconds. Default is 60 */
TM_EXTERN tt8Bit                tvFragTtl;
#endif /* TM_IP_FRAGMENT */
/* default IP time to live */
TM_EXTERN tt8Bit                tvIpDefTtl;
/* Default IP TOS */
TM_EXTERN tt8Bit                tvIpDefTos;

/* Host(do not forward) or Router (forward) */
TM_EXTERN tt8Bit                tvIpForward; /* 0 means host, 1 router */
/* 1 means multicast router */
TM_EXTERN tt8Bit                tvIpMcastForward;
TM_EXTERN ttIpAddress           tvRouterId; /* Router Id */
TM_EXTERN ttUserIpForwCBFuncPtr TM_GLOBAL_NEAR tvIpForwCBFuncPtr;
/* Single routing cache entry for forwarding IP packets */
TM_EXTERN ttRtCacheEntry        tvRtIpForwCache;
/*
 * single routing cache entry for sending IP packets (used by non socket
 * IP Send's)
 */
TM_EXTERN ttRtCacheEntry        tvRtIpSendCache;
/* Lock entry to access last sent packet routing cache */
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvRtIpSendCacheLock;
#endif /* TM_LOCK_NEEDED */

/* Lock entry to access last forwarded packet routing cache */
#ifdef TM_SINGLE_INTERFACE_HOME
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvRtIpForwCacheLock;
#endif /* TM_LOCK_NEEDED */
#else /* !TM_SINGLE_INTERFACE_HOME */
/*
 * Needed also when TM_LOCK_NEEDED not defined, because it is passed as
 * a parameter to tfIpSendPacket() inside tfIpForwardPacket().
 */
TM_EXTERN ttLockEntry           tvRtIpForwCacheLock;
#endif /* TM_SINGLE_INTERFACE_HOME */

/*
 * IP Reassembly global variables.
 */
/* queue of fragment heads */
TM_EXTERN ttIpFHEntryPtr                TM_GLOBAL_NEAR tvIpFHPtr;
#ifdef TM_LOCK_NEEDED
/*
 * lock for the fragment heads list, and recycle queue of fragment heads
 * Use only one lock for the 2 lists, since the recycle list is always
 * accessed when the fragment head list is accessed.
 */
TM_EXTERN ttLockEntry                   tvIpFHLock;
#endif
/* Aging timer for fragments */
TM_EXTERN ttTimerPtr                    TM_GLOBAL_NEAR tvIpFHTimerPtr;

 

/*
 * BOOTP/DHCP global variables
 */
/* BOOTP/DHCP client socket */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
TM_EXTERN int                   tvBootSocketDescriptor[2];
#else
TM_EXTERN int                   tvBootSocketDescriptor;
#endif
/* BOOTP/DHCP relay agent socket */
TM_EXTERN int                   tvBootRelayAgentDescriptor;
/* BOOTP/DHCP Relay variables */
TM_EXTERN ttDeviceEntryPtr      TM_GLOBAL_NEAR tvBootServDevEntryPtr;
TM_EXTERN tt8Bit                tvBootServMhomeIndex;
TM_EXTERN ttIpAddress           tvBootServIpAddress;


/*
 * Router global variables
 */
/* Rip enabled/disabled */
TM_EXTERN tt8Bit                tvRipOn;
/* RIP socket */
TM_EXTERN int                   tvRipSocketDescriptor;
/*
 * tvRipSendMode has 4 possible values that determine the RIP packets being
 * sent: TM_RIP_NONE (no RIP packets are being sent),
 * TM_RIP_1 (only RIP 1 packets are being sent), TM_RIP_1_COMPAT
 * (default, sending only RIP 2 packets, broadcasting them ),
 * TM_RIP_2 (sending only RIP 2 packets, multicasting them)
 */
TM_EXTERN tt8Bit                tvRipSendMode;
/*
 * tvRipRecvMode has 4 possible values that determine the RIP packets being
 * received: TM_RIP_NONE (no RIP packets are being received),
 * TM_RIP_1 (only RIP 1 packets are being received),
 * TM_RIP_2 (only RIP 2 packets are being received),
 * TM_RIP_1|TM_RIP_2 (both RIP 1 and Rip 2 packets are being received)
 */
TM_EXTERN tt8Bit                tvRipRecvMode;
/* Aging Router timer resolution */
TM_EXTERN tt32Bit               tvRtTimerResolution;
/* Default RIP/Redirect entry timeout value */
TM_EXTERN tt32Bit               tvRtTimeout;

#ifdef TM_PMTU_DISC
/*
 * Default Path MTU host routing entry timeout when the Path MTU estimate
 * is decreased in milliseconds. (10 minutes).
 */
TM_EXTERN tt32Bit               tvRtDecreasedMtuTimeout;
/*
 * Default Path MTU host routing entry timeout when a larger path MTU estimate
 * is attempted in milliseconds. (2 minutes).
 */
TM_EXTERN tt32Bit               tvRtLargerMtuTimeout;
#endif /* TM_PMTU_DISC */

/*
 * Maximum number of routing entries, not including ARP cache entries
 */
TM_EXTERN int                   tvRtMaxEntries;

/*
 * Empty Routing Table:
 * Structure containing three radix root nodes in the Patricia tree.
 * The middle one is the head of the tree. The left one is the root
 * leaf with all bits 0, and the right one is the root leaf with all
 * bits 1 (invalid route entry). (The default gateway in the Patricia
 * tree will be stored as a duplicate of the root left leaf.)
 */
TM_EXTERN ttRtRadixHeadEntry     tvRtRadixTreeHead;
/* Point to the top radix node (middle one in tvRtRadixTreeHead) */
TM_EXTERN ttRtRadixNodePtr       TM_GLOBAL_NEAR tvRtTreeHeadPtr;

#ifdef TM_LOCK_NEEDED
/* To lock the tree for read or write access */
TM_EXTERN ttLockEntry            tvRtTreeLock;
#endif /* TM_LOCK_NEEDED */

#ifdef TM_ERROR_CHECKING
/* Number of routing entries out of the tree, but not in the recycle queue */
TM_EXTERN int                    tvRteLimboCount;
#endif /* TM_ERROR_CHECKING */
/* Aging route timer */
TM_EXTERN ttTimerPtr             TM_GLOBAL_NEAR tvRtTimerPtr;
/* Number of dynamic routing entries */
TM_EXTERN int                    tvRtEntriesCount;

TM_EXTERN ttTimerPtr             TM_GLOBAL_NEAR tvRtArpTimerPtr;
/* Number of ARP entries and cloned multicast entries */
TM_EXTERN int                    tvRtArpEntriesCount;

/* 
 * ICMP global variables
 */

TM_EXTERN tt8Bit                tvIcmpAddrMaskAgent;
TM_EXTERN tt16Bit               tvIcmpSeqno; /* for request/reply */

/*
 * IGMP global variables
 */
#ifdef TM_IGMP
/* Default IGMP V1 Router present timeout in milliseconds (400 seconds) */
TM_EXTERN int                   tvIgmpRouterV1Timeout;
/* Default IGMP Unsolicited Report interval (10 secons) */
TM_EXTERN int                   tvIgmpUnsolReportIntv;
/*
 * Number of Ethernet multicast entries that can be allocated per allocation.
 */
TM_EXTERN int                   tvEnetMcastBlockEntries;
/* Maximum number of successive tvEnetMcastBlockEntries allocations */
TM_EXTERN int                   tvEnetMcastMaxAllocations;
#endif /* TM_IGMP */

/*
 * Raw socket global variables
 */
TM_EXTERN ttSocketEntryPtr      TM_GLOBAL_NEAR tvRawSocketPtr;
TM_EXTERN ttLockEntry           tvRawCacheLock;
    
/*
 * UDP global variable
 */
/* Enable/disable Udp cheksum. Default is 1 (enabled). */
TM_EXTERN tt8Bit                tvUdpChecksumOn;
TM_EXTERN ttSocketEntryPtr      TM_GLOBAL_NEAR tvUdpSocketPtr;
TM_EXTERN ttLockEntry           tvUdpCacheLock;

/*
 * TCP global variables
 */
TM_EXTERN tt16Bit               tvTcpDefMss; /* Default TCP MSS */
/* TCP timer resolution in milli-seconds */
TM_EXTERN tt32Bit               tvTcpResolution;
/* TCP delay ACK timeout in milli-seconds. Disabled is set to zero. */
TM_EXTERN tt32Bit               tvTcpDelayAckTime;
 /* ISS increase for each elapsed second */
TM_EXTERN tt32Bit               tvTcpIssIncr;
/* Tcp connection timeout in milli-seconds */
TM_EXTERN tt32Bit               tvTcpConnTime;
/* Default Tcp retransmission time in milli-seconds */
TM_EXTERN tt32Bit               tvTcpDefRtoTime;
/* min Tcp retransmission time in milli-seconds */
TM_EXTERN tt32Bit               tvTcpMinRtoTime;
/* max Tcp retransmission time in milli-seconds */
TM_EXTERN tt32Bit               tvTcpMaxRtoTime;
/* Max retransmission count */
TM_EXTERN int                   tvTcpMaxReXmitCnt;
/* min Tcp zero window probe time in milli-seconds */
TM_EXTERN tt32Bit               tvTcpMinProbeWndTime;
/* max Tcp zero window probe time in milli-seconds */
TM_EXTERN tt32Bit               tvTcpMaxProbeWndTime;
/*
 * Amount of time to stay in FIN WAIT 2 when socket has been closed
 * (Default 10 minutes)
 */
TM_EXTERN int                   tvTcpFinWt2Time; /* in seconds */
/* 2 * Maximum segment life time (2 * 30 seconds) (TIME WAIT time) */
TM_EXTERN int                   tvTcp2MSLTime; /* in seconds */
/* Keep alive time (2 hours) in seconds */
TM_EXTERN int                   tvTcpKeepAliveTime; /* in seconds */
/* Keep alive Probe Interval/Idle update time (75s) in seconds */
TM_EXTERN int                   tvTcpIdleIntvTime; /* in seconds */
/* Keep alive Max Probe count (8) */
TM_EXTERN int                   tvTcpKeepAliveProbeCnt;

/* One cache entry for TCP incoming packets */
TM_EXTERN ttTcpVectPtr          TM_GLOBAL_NEAR tvTcpVectPtr;
#ifdef TM_LOCK_NEEDED
/* Lock for the one cache entry for TCP incoming packets */
TM_EXTERN ttLockEntry           tvTcpCacheLock;
#endif /* TM_LOCK_NEEDED */
/*
 * One empty TCP state vector pointer (to allow usage of state functions for
 * destination with no TCP state vector)
 */
TM_EXTERN ttTcpVectPtr          TM_GLOBAL_NEAR tvTcpClosedVectPtr;
/*
 * Initial sequence number (incremented by 1 every 4us) and used by
 * the TCP code to initialize the initial sequence number (corresponding
 * to the SYN) of a new connection.
 */
TM_EXTERN ttSqn                 tvTcpIss;
/* keep track of time change */
TM_EXTERN tt32Bit               tvTcpTimerTime;


/*
 * SLIP global variables
 */

TM_EXTERN tt16Bit               tvSlipMtu;

/*
 * Device Entries
 */

/*
 * Number of added interfaces. Adding interfaces increments this value.
 * Initialized to zero. Does not include Loop back interface.
 */
TM_EXTERN tt8Bit                tvAddedInterfaces;

/*
 * Number of configured interfaces. Configuring interfaces increments
 * this value, unconfiguring interfaces decrements it. Initialized to zero.
 * Does not include Loop back interface.
 */
TM_EXTERN tt8Bit                tvActiveInterfaces;

TM_EXTERN ttDeviceEntryPtr      tvDeviceList; /* The first Active Device */
#ifdef TM_LOCK_NEEDED
/* Device List Lock */
TM_EXTERN ttLockEntry           tvDeviceListLock;
#endif /* TM_LOCK_NEEDED */
/* loop back device */
TM_EXTERN ttDeviceEntryPtr      TM_GLOBAL_NEAR tvLoopbackDevPtr;


TM_EXTERN ttLinkLayerEntryPtr   TM_GLOBAL_NEAR tvLinkLayerListPtr;
#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvLinkLayerListLock;
#endif /* TM_LOCK_NEEDED */
TM_EXTERN ttLinkLayerEntryPtr   tvNullLinkLayerHandle; /* Null link layer */
/*
 * Maximum user DHCP entries per device (on top of the TM_MAX_IPS_PER_IF
 * automatic configuration entries.)
 * (Default 0)
 */
TM_EXTERN int                   tvMaxUserDhcpEntries;

/* Size of trailer to add to tail of outgoing packets.  Initialized to zero */
TM_EXTERN ttPktLen              tvPktSendTrailerSize;

/*
 * FTP server global variables. Initialized in tfInit().
 */

/*
 * FTP server queue of connection entries.
 */
/* Pointer to FTP server connection queue head */
TM_EXTERN ttServerQueuePtr      tvFtpdConQHeadPtr;
/* Head of the FTP server connection queue */
TM_EXTERN ttServerQueue         tvFtpdConQHead;
/*
 * Lock for ftpd execution (protects #PendingConnections, RUN Q, connection
 * list, FTPD executing state (tvFtpdExecuting, tlFtpdShutdown,
 * tvFtpdListenDesc), and CB flags in each entry in RUN Q).
 */
#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
TM_EXTERN ttLockEntry           tvFtpdExecuteLockEntry;
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */

/* FTPD listening descriptor */
TM_EXTERN int                   tvFtpdListenDesc;

/* Indicates whether the FTPD is executing */
TM_EXTERN int                   tvFtpdExecuting;
/*
 * FTPD variables initialized when user starts the FTPD (tfFtpdUserStart()).
 */
/* Ftp connections Idle timeout */
TM_EXTERN tt32Bit               tvFtpdIdleTimeout;
/* Pend counting semaphore for the FTPD */
TM_EXTERN ttPendEntry           tvFtpdPendSem;
/* User file system flags */
TM_EXTERN int                   tvFtpdFsFlags;
/* Ascii like binary for FTP file transfer */
TM_EXTERN int                   tvFtpdFsTypeFlag;
/* Maximum number of open connections */
TM_EXTERN int                   tvFtpdMaxConnections;
/* Keep track of number of open connections */
TM_EXTERN int                   tvFtpdOpenConnections;
/* Keep track of number of pending connections */
TM_EXTERN int                   tvFtpdPendingConnections;
/* FTPD blocking or non blocking */
TM_EXTERN int                   tvFtpdBlockingState;
/* Indicates whether the FTPD is shutdown */
TM_EXTERN int                   tvFtpdShutdown;


/* Socket used for all DNS resolver activity */
TM_EXTERN int                   tvDnsSocket;

/*
 * SNMP AGENT MIB variables
 */
#ifdef TM_SNMP_MIB
TM_EXTERN ttIcmpMib             tvIcmpData;
TM_EXTERN ttUdpMib              tvUdpData;
TM_EXTERN ttTcpMib              tvTcpData;
TM_EXTERN ttIpMib               tvIpData;
#endif /* TM_SNMP_MIB */

/*
 * tfVSScanF() lock
 */
#ifdef TM_LOCK_NEEDED
/* Proxy Arp lock */
TM_EXTERN ttLockEntry           tvScanfLockEntry;
#endif /* TM_LOCK_NEEDED */

/* Pointer to TELNET server connection queue head */
TM_EXTERN ttServerQueuePtr      tvTeldConQHeadPtr;
/* Head of the TELNET server connection queue */
TM_EXTERN ttServerQueue         tvTeldConQHead;
TM_EXTERN int                   tvTeldExecuting;
TM_EXTERN int                   tvTeldListenDesc;
#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
TM_EXTERN ttLockEntry           tvTeldExecuteLockEntry;
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */
/*
 * Variables initialized when user starts the TELNETD
 */
/* Telnet options on */
TM_EXTERN int                   tvTeldOptionsAllowed;
/* Maximum number of open connections */
TM_EXTERN int                   tvTeldMaxConnections;
/* Keep track of number of open connections */
TM_EXTERN int                   tvTeldOpenConnections;
/* Keep track of number of pending connections */
TM_EXTERN int                   tvTeldPendingConnections;
/* TELNETD blocking or non blocking */
TM_EXTERN int                   tvTeldBlockingState;
/* Indicates whether the TELNETD is shutdown */
TM_EXTERN int                   tvTeldShutdown;
/* Telnet connections Idle timeout */
TM_EXTERN tt32Bit               tvTeldIdleTimeout;
#ifdef TM_PEND_POST_NEEDED
/* Pend counting semaphore for the TELNETD */
TM_EXTERN ttPendEntry           tvTeldPendSem;
#endif /* TM_PEND_POST_NEEDED */

/*
 * DNS resolver variables
 */
/* List of DNS servers in order of priority (index 0 is primary, etc) */
TM_EXTERN ttIpAddress           tvDnsServerList[TM_DNS_MAX_SERVERS];

/* indicates blocking mode of resolver: TM_BLOCKING_ON or TM_BLOCKING_OFF */
TM_EXTERN int                   tvDnsBlockingMode;

/* Points to the start of the DNS cache */
TM_EXTERN ttDnsCacheEntryPtr    TM_GLOBAL_NEAR tvDnsCachePtr;

/* Number of entries current in the DNS cache */
TM_EXTERN int                   tvDnsCacheEntries;

/* Last request ID to be sent. */
TM_EXTERN tt16Bit               tvDnsRequestId;

#ifdef TM_LOCK_NEEDED
TM_EXTERN ttLockEntry           tvDnsLockEntry;

TM_EXTERN ttLockEntry           tvDnsCacheLockEntry;
#endif /* TM_LOCK_NEEDED */

/* Maximum number of entries in the DNS cache.  Settable by user. */
TM_EXTERN int                   tvDnsCacheSize;

/* Maximum number of query retransmissions to attempt */
TM_EXTERN int                   tvDnsRetries;

/* Time (in seconds) to wait for a response to come back from the DNS server */
TM_EXTERN int                   tvDnsTimeout;

/* 
 * Pointer to IP decapsulation routine.  Initialized to null by 
 * tfGlobalVarsInit and set by tfUseIpTunneling
 */
TM_EXTERN ttIpHandlerFuncPtr    tvIpDecapFuncPtr;

#ifdef TM_USE_IPSEC
/* IPsec global variable  of type ttIpsecEntryPtr */
TM_EXTERN ttVoidPtr             tvIpsecPtr;
#endif

#ifdef TM_USE_IKE  /* IKE global variable, of type ttIkeGlobalPtr */
TM_EXTERN ttVoidPtr             tvIkePtr;
#endif

#ifdef TM_SNMP_MIB
TM_EXTERN ttVoidPtr             tvSnmpdPtr;
#endif /* TM_SNMP_MIB */
#ifdef TM_SNMP_CACHE
TM_EXTERN ttSnmpdCacheHead      tvSnmpdCaches[TM_SNMPD_CACHES];
#endif /* TM_SNMP_CACHE */
#endif /* ! TM_MULTIPLE_CONTEXT */



#ifdef __cplusplus
}
#endif

#endif /* _TRGLOBAL_H_ */
