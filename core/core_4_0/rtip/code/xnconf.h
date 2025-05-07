/* XNCONF.H  - configuration file
  
   EBS - RTIP
  
   Copyright Peter Van Oudenaren , 1993
   All rights reserved.
   This code may not be redistributed in source or linkable object form
   without the consent of its author.

    Module description:
        This module contains constants that may be change to the modify 
        the build characteristics of smxNet. 
       
        SMX resource requirements are calculated at the bottom of the
        file.
  
        Constants and their roles.

        ----------------------------------------------------------
        The following constants are defined by the make files:

        INCLUDE_RTIP        - Include RTIP.  
        INCLUDE_FTP         - Include FTP.  
        INCLUDE_TFTP        - Include TFTP.  
        INCLUDE_TELNET_SRV  - Include TELNET Server.  
        INCLUDE_TELNET_CLI  - Include TELNET CLient.  
        INCLUDE_PPP         - Include PPP.  
        INCLUDE_SNMP        - This is set you have SNMP.  If it is not
                              set, none of the code to support SNMP
                              will be compiled in.
        INCLUDE_WEB         - Include WEB Server.  
        INCLUDE_DHCP_SRV    - Include DHCP Server.  
        INCLUDE_DHCP_CLI    - Include DHCP CLient.  
        INCLUDE_SMTP        - Include SMTP Client.
        INCLUDE_POP3        - Include POP3 Client.
        INCLUDE_NFS_SRV     - Include NFS Server.  
        INCLUDE_NFS_CLI     - Include NFS CLient.  
        INCLUDE_RTFS        - This is set if RTFS is used for FTP, TFTP, WEB,
                              MAIL and NFS; only one file system may be used.
        INCLUDE_DOS_FS      - This is set if DOS FILE I/O is used for FTP,
                              TFTP, WEB, MAIL and NFS; only one file system 
                              may be used.
*/

#ifndef __XNCONF__
#define __XNCONF__ 1

/* added to cooperate with our own build script  */
#ifdef IP_STACK_USED	/* define the protocol used */
#define INCLUDE_RTIP
/*
  Use BOOTP for now
  
#define INCLUDE_DHCP_CLI
*/
#define INCLUDE_HDICABLEMODEM
#define INCLUDE_PPP				/* NDS implementation include BOOTP which is set later in this file */
#define INCLUDE_SNMP
/* #define NDS_UNUSED_CODE    ** this will compile in things we don't need! */
#endif  /* end of added definitions */



/* ************************************************************************       */
/* *******************     LARGE/SMALL CONFIGURATION     ******************       */
/* ************************************************************************       */

/* Set this define to 1 to turn on all the options.               */
/* Set this define to 0 for a small configuration where           */
/* certain features such as RARP, BOOTP, MODEM, IGMP, RAW socket, */
/* all device drivers except NE2000 etc. are turned off           */
#ifdef DEBUG
#define DEBUG_ONLY  1
#else
#define DEBUG_ONLY  0
#endif

/* ************************************************************************       */
/* *******************        INCLUDE Protocols      **********************       */
/* ************************************************************************       */

/* Set to 1 if you will use tcp. If you don't (udp/raw only) set to zero       */
/* to save code space and resources                                            */
#define INCLUDE_TCP 1

/* Set to 1 if you will use udp. If you don't (tcp/raw only) set to zero       */
/* to save code space and resources                                            */
#define INCLUDE_UDP 1

/* Set to 1 if you will use raw sockets. If you don't set to zero      */
/* to save code space and resources;
   NOTE: if this is set, INCLUDE_UDP must also be set */
#define INCLUDE_RAW	0

/* Set to 1 if you will include calls to xn_ping(). If not set this to zero      */
/* to save code space and resources                                              */
#define INCLUDE_PING 0

/* Set to 1 if you do need ICMP support (except ping which is controlled
   by INCLUDE_PING. If not set this to zero to save code space and resources */
#define INCLUDE_ICMP 1

/* Set to 1 if you do need IGMP support (host side only, i.e. RTIP
   is not a multicast router 
   NOTE: set to 0 if INCLUDE_IGMP_V2 is set to 1 */
#define INCLUDE_IGMP	0

/* Set to 1 if you need IGMP Version 2 support (host side only)
   NOTE: if set to 1, set INCLUDE_IGMP to 0 */
#define INCLUDE_IGMP_V2 0

/* Set to 1 to include a rarp server 0 otherwise. The rarp server is in       */
/* arp.c It must be generalized                                               */
#define INCLUDE_RARP_SRV 0

/* Set to 1 if you will call xn_rarp(). Set to zero to save code space     */
#define INCLUDE_RARP 0

/* Set to 1 if you will call xn_bootp(). Set to zero to save code space     */
#define INCLUDE_BOOTP 1 /* DEBUG_ONLY */

/* defines to turn off the various applications; may be used to decrease      */
/* code size                                                                  */
#if (defined(INCLUDE_FTP))
#define INCLUDE_FTP_SRV  1
#define INCLUDE_FTP_CLI  1
#else
#define INCLUDE_FTP_SRV  0
#define INCLUDE_FTP_CLI  0
#endif
#if (defined(INCLUDE_TFTP))
#define INCLUDE_TFTP_SRV 1
#define INCLUDE_TFTP_CLI 1
#else
#define INCLUDE_TFTP_SRV 0
#define INCLUDE_TFTP_CLI 0
#endif

/* ************************************************************************    */
/* *********************    VIRTUAL FILE SYSTEM     ***********************    */
/* ************************************************************************    */
/* Set to force Virtual File system to be on 

     Set this to 1 to unconditionally include the virtual file system.

     Set to 0 to include the virtual file system only if an EBS add-on
     which requires it is turned on.

     Note: If any EBS addon that requires virtual file system support is
     included then this value of INCLUDE_VFS will overridden and forced to
     one. 
*/
#define INCLUDE_VFS 0   /* 0 - only include VFS if ebs add-ons present */


/* Set to force Memory file system on.

     Set to 1 to include the memory file system even if not using EBS add-ons
     that require a file system.
     
     Set to 0 to include the memory file system only if add-ons are present
     which require it.

     Note: This value of INCLUDE_MFS will be overridden and forced to 1 
           in the following cases.
     . An addon that requires a file system is being used and NO external
       file system support (DOS, ERTFS, RTFILES) etc is present. This will
       force a memory file system to be present for use by the application.
     . The web server is included. The web server requires a subset of the 
       memory file system to access virtual pages.
*/
#define INCLUDE_MFS 0   /* 0 - only include MFS if ebs add-ons present */

/* Set to include virtual web page support. 
 
    Set to 1 to include virtual web pages. If set to zero all web pages
    are read from the disk or memory file system but no virtual web pages
    are included 
*/
#define INCLUDE_MFS_WEB 0 /* Include virtual web page support */

/* Set to force inclusion of virtual table support; the virtual table         */
/* (in virttble.c) contains virtual files which are available at compile time */
#define INCLUDE_VIRTUAL_TABLE 0

/* Set to force using a full memory file system, not just virtual page 
   support.

   Set 1 to include the full memory file system including read\write 
   and subdirectory capabilities.
     
   Set to 0 to include only the subset of the memory file system that is 
   required to present read only virtual pages for the web server.

   Note: This value of INCLUDE_MFS_FULL will be overridden and forced to 1 
         if applications that require a full file system are present
         and no file system is available.
*/

#define INCLUDE_MFS_FULL 0

/* Set to 1 to include all virtual file calls including routines that 
   may not be required by the included ebs applications */
#define INCLUDE_VF_ALL  0
 
#if (defined(INCLUDE_FTP)  || defined(INCLUDE_WEB)  ||       \
     defined(INCLUDE_SMTP) || defined(INCLUDE_POP3) ||       \
     defined(INCLUDE_TFTP) || defined(INCLUDE_WEB_BROWSER) || \
     defined(INCLUDE_NFS_SRV))
/* One or more of the applications that require the virtual file system is
   enabled. So force it on */
#undef INCLUDE_VFS
#define INCLUDE_VFS 1

#if (defined(INCLUDE_WEB) && INCLUDE_MFS_WEB)
/* Force MFS if web server is included   */
#undef INCLUDE_MFS
#define INCLUDE_MFS 1   
#endif

#if (!defined(INCLUDE_WEB) && INCLUDE_MFS_WEB)
/* Force INCLUDE_MFS_WEB should not be on   */
#undef INCLUDE_MFS_WEB
#endif

/* We are building disk apps. And no file system is present then force MFS on   */
#if (defined(INCLUDE_FTP)     || defined(INCLUDE_SMTP) ||\
     defined(INCLUDE_POP3)    || defined(INCLUDE_TFTP) ||\
     defined(INCLUDE_NFS_SRV) || defined(INCLUDE_WEB_BROWSER))
#if (!(defined(INCLUDE_ERTFS)   || defined(INCLUDE_DOS_FS) || \
       defined(INCLUDE_RTFILES) || defined(INCLUDE_NFS_CLI)))
#undef INCLUDE_MFS
#define INCLUDE_MFS 1   /* no file system so must have memory file system */
#undef INCLUDE_MFS_FULL
#define INCLUDE_MFS_FULL 1 /* Want all function since we are an app  */
#endif /* !(defined(INCLUDE_ERTFS) ..  */
#endif /* defined(INCLUDE_FTP)  || .. */
#endif /* defined(INCLUDE_FTP)  || .. */


/* ************************************************************************    */
/* *********************         MISC               ***********************    */
/* ************************************************************************    */
/* Set to 1 to include various error checking code such as parameter checking
   and if system has been initialized.  This should be set to 1 for 
   development but can be set to 0 to save space for production */
#define INCLUDE_ERROR_CHECKING		DEBUG_ONLY

/* Set to 1 if you will need fragmentation support. Set to zero to save code space     */
#define INCLUDE_FRAG			1

/* Set to 1 if you need select (and xn_tcp_is_connect, xn_tcp_is_read or
   xn_tcp_is_write) */
#define INCLUDE_SELECT			1

/* Set to 1 to gather statistics about interfaces and ports (see tcdemo.c)     */
/* Statistics are stored in the interface structure and are useful for
   debugging applications. This may be turned of for a production system if 
   the statistics won't be used. */
/* NOTE: the statistics are used by SNMP also, therefore, if SNMP is on
         do not turn this off */
#if (defined(INCLUDE_SNMP) || defined(INCLUDE_WEB))
#define INCLUDE_KEEP_STATS 1
#else
#define INCLUDE_KEEP_STATS 0
#endif

/* Set to 1 to include DNS functions     */
#define INCLUDE_DNS 1

/* Set to 1 to include DNS cache, i.e. cache results of lookup   */
#define INCLUDE_DNS_CACHE 1

/* Set to 1 to include database functions, i.e. getprotobynumber(),
   getprotobyname(), getservbyname() and getservbyport() */
#define INCLUDE_DB 0

/* Set to 1 to include packet API, i.e. xn_pkt_send() etc     */
#define INCLUDE_PKT_API 0

/* Set to 1 to enable ARP code; ARP is only needed for ethernet
   interfaces */
#define INCLUDE_ARP 0

/* Set to 1 to enable routing table code; routing table code allows 
   determination of which interface a packet is sent out on based upon
   the IP address sending to; This should only be turned off if there
   is only one interface, i.e. CFG_NIFACES is 1;
   NOTE: if using SNMP, INCLUDE_ROUTING_TABLE must be set */
#define INCLUDE_ROUTING_TABLE 1

/* Set to 1 to enable a time-to-live timer in routing table entries; if
   this is set, the ttl value is set by a parameter in xn_rt_add.  If
   this is set to 0, routing table entries do not expire and are only
   removed by calls to xn_rt_del */
#define INCLUDE_RT_TTL   1

/* Set to 1 to enable code which locks a routing table entry while a
   TCP socket which uses the entry is connected. Turning this off save
   a small amount of code but if a routing table entry is deleted which
   is being used by a TCP connection, sends will fail */
#define INCLUDE_RT_LOCK  1

/* Set to 1 to build static routes when default gateway is chosen, 
   NOTE: this enables ICMP redirects to effect sending to a better gateway */
#define INCLUDE_BUILD_STATIC_ROUTES 0

/* Set to 1 to enable routing of packets, i.e. forwarding packets not destined
   for our IP address; the routing table is used to determine where to
   forward the packet
   NOTE: INCLUDE_ROUTING_TABLE must also be set to 1
   NOTE: RTIP provides a very simple router, we are not a "router" */
#define INCLUDE_ROUTER 0

/* Set to 1 to include code to act as a PROXY ARP; this is valid only 
   if INCLUDE_ROUTER is set to 1 */
#define INCLUDE_PROXY_ARP 0

/* Set these to enable RIP, version 1 or versions 1 and 2   */
#define INCLUDE_RIPV1         0
#define INCLUDE_RIPV2         0
#define CFG_RIP_LISTEN_ONLY   0

#if (INCLUDE_RIPV1 || INCLUDE_RIPV2)
#define INCLUDE_RIP               1
#else
#define INCLUDE_RIP               0
#endif

#if (INCLUDE_RIP)
#undef  INCLUDE_ROUTING_TABLE
#define INCLUDE_ROUTING_TABLE   1
#undef  INCLUDE_RT_TTL
#define INCLUDE_RT_TTL          1
#endif

/* Set to 1 to enable strings associated with the API calls (used for debugging
   purposes).  The strings can be used for debugging purposes to track
   calls to the API layer, i.e. every api routine calls the macro 
   RTIP_API_ENTER passing a unique parameter.  The macro which is defined in
   rtip.h calls the diagnostic routing DEBUG_LOG to print the name of the
   api.  (See the Users/Porting Manual for more details on DEBUG_LOG).  
   The strings are defined in rtipcons.c */
#define INCLUDE_API_STR DEBUG_ONLY

/* Set to 1 to enable the routine geterror_string() which converts an
   errno value to a string.  A large array of data strings describing
   the errno values will be included if this is set.  The strings are
   define in rtipcons.c */
#define INCLUDE_ERRNO_STR DEBUG_ONLY

/* ************************************************************************    */
/* *********************     TCP ALGORITHMS         ***********************    */
/* ************************************************************************    */
/* Set to 1 to enable FAST RETRANSMIT in TCP; fast retransmit will
   retransmit packets if too many duplicate acks are received */
#define INCLUDE_FAST_RETRANS 1

/* Set to 1 to enable Congestion avoidance and SLOW START in TCP   */
#define INCLUDE_CWND_SLOW 1

/* Set to 1 to enable round-trip time calculations for TCP; if this
   is not calculated CFG_MINRTO is used to determine intervals
   to retransmit data */
#define INCLUDE_TCP_RTT 1

/* Set to 1 to enable code to do out of order processing, i.e. if set
   out of order packets are keep and processed when they are no longer
   out of order; if turned off, out of order packets are dropped */
#define INCLUDE_TCP_OUT_OF_ORDER 1

/* Set to 1 to include code to support NO COPY mode for TCP   */
#define INCLUDE_TCP_NO_COPY     0

/* Set to 1 to include code to support COPY mode for TCP   */
#define INCLUDE_TCP_COPY        1

/* Set to 1 to include code to perform fast processing of TCP input
   packets; this code will perform delayed ack process but none of
   the other TCP algorithms such as congestion fast retransmit,
   out of order processing, etc.  This code not handle packets for
   sockets in COPY mode or packets which have RESET, SYNC or FIN bits set */
#define INCLUDE_FAST_TCP 0

/* ************************************************************************    */
/* *********************       OPTIONS              ***********************    */
/* ************************************************************************    */
/* Set to 1 to include support for IP options                                  */
#define INCLUDE_IP_OPTIONS 1

/* Set to 1 to include code to support timestamp option   */
#define INCLUDE_TCP_TIMESTAMP 1

/* ************************************************************************    */
/* *********************     PERFORMANCE            ***********************    */
/* ************************************************************************    */

/* Set to 1 to include code in UDP that will speed up matching incoming
   packets with ports. It will speed up only if the port number of the socket
   in the previous packet is the same as the port number in the current packet
   and there is only one udp socket bound to that port number */
#define INCLUDE_UDP_PORT_CACHE 0

/* Set to 1 to include code in UDP that will speed up transmission by 
   cacheing routing table information in udp sockets. 
   Recommended setting 1 */
#define INCLUDE_UDP_IFACE_CACHE 0

/* This configuration flag is meaningfull only if INCLUDE_UDP_IFACE_CACHE
   is 1. If CFG_SYNCHRONIZE_UDP_IFACE_CACHE is 1 then code is included to
   make sure that if a routing table entry changes then all routes cached 
   at the socket level will be cleared. This feature may be disabled to 
   save code space if you are sure that routes will not dynamically change  
   Recommended setting 1 */
#define CFG_SYNCHRONIZE_UDP_IFACE_CACHE 0

/* Set to 1 to include code that will speed up transmission by 
   cacheing arp table information in tcp and udp sockets. 
   Recommended setting 1 */
#define INCLUDE_SOCK_ARP_CACHE 0

/* Set this value to 1 if you are using UDP_PORT_CACHE and you can guarantee
   that your application will never bind the same socket number to more than
   one udp port. If this value is set to one some code is excluded but 
   udp port cacheing is unreliable if more than one socket has the same 
   port number.
   The recommended value is zero unless you are in a deeply embedded system
   and are very clear on the usage of this flag */
#define GUARANTEE_UNIQUE_UDP_PORT_NUMBERS 0

/* Set to 1 to include code in TCP that will speed up matching incoming
   packets with ports. This is a straightforward algorithm and should be
   left on */
#define INCLUDE_TCP_PORT_CACHE 1

/* ************************************************************************    */
/* *********************     DIAGNOSTICS            ***********************    */
/* ************************************************************************    */

/* Set to one to enable PERFORMANCE measuring features. This should normally
   be set to zero */
#define INCLUDE_MEASURE_PERFORMANCE 0

/* Set to 1 to include execution profiling code   */
/* Note: Only currently works for NET186 board    */
#define INCLUDE_PROFILING  0

/* Set to 1 to include debug code to track DCUs; if this is set the
   routine track_packet_info() is available in os.c which will
   scan all RTIP internal exchanges, lists, TCP windows etc and 
   to gather statistics; this routine will call DEBUG_ERROR to prints
   the results;
   if DEBUG_TRACK in os.c is set to 1 and INCLUDE_TRK_PKTS is set, 
   the routine track_packet_info() will be called if call to allocate
   a packet fails;
   track_packet_info() calls DEBUG_ERROR() to display the summary */
/* NOTE: CFG_TRK_NUM_PPP controls the number of packets to track                */
/* NOTE: CFG_TRK_PPP_LEN controls the number of bytes per packet to track       */
#define INCLUDE_TRK_PKTS 0

/* Set to 1 to include save history of all PPP input and output packets;
   the history can be displayed by calling display_track_ppp_info().
   The routine display_track_ppp_info() will call DEBUG_ERROR to
   print the error messages */
#define INCLUDE_TRK_PPP 0


/* ************************************************************************    */
/* *********************     TERMINAL I/O           ***********************    */
/* ************************************************************************    */

/* We have provided low level drivers for the following devices:               */
/*                                                                             */
/* CONDEV_VT100C   - The rtip vt100 terminal emulator                          */
/* CONDEV_PCVIDEO  - Direct mapped pc video                                    */
/* CONDEV_PC_STDIO - Use putch() for output. Compiler specific kbhit for input */
/* CONDEV_SMX      - Use the SMX kernels io functions                          */
/* CONDEV_TELNET   - Send over a telnet port                                   */
/* CONDEV_16550_TX - Send over the 16550 port of a Toshiba TX39 eval board     */
/* CONDEV_16550_1  - Send over Com port 1 of a PC                              */
/* CONDEV_16550_2  - Send over Com port 2 of a PC                              */
/* CONDEV_16550_3  - Send over Com port 3 of a PC                              */
/* CONDEV_16550_4  - Send over Com port 4 of a PC                              */
/* CONDEV_NET186_0 - Send over Com port 0 of a net 186 board                   */
/* CONDEV_NET186_1 - Send over Com port 0 of a net 186 board                   */
/* CONDEV_CMX_0    - Send over Com port 0                                      */
/* CONDEV_CMX_1    - Send over Com port 1                                      */
/* CONDEV_CMX_2    - Send over Com port 2                                      */
/* CONDEV_360      - Send over Com port 360 SMC                                */
/* CONDEV_860      - Send over Com port 360 SMC                                */


/* Define the output device   */
#define CONDEV_VT100C   1   /* - The rtip vt100 terminal emulator */
#define CONDEV_PCVIDEO  2   /* - Direct mapped pc video */
#define CONDEV_PC_STDIO 3   /* - putch() for output, kbhit for input */
#define CONDEV_SMX      4   /* - Use the SMX kernels io functions */
#define CONDEV_TELNET   5   /* - Send over a telnet port */
#define CONDEV_16550_TX 6   /* - Send over the 16550 port of a Toshiba TX39 eval board */
#define CONDEV_16550_1  7   /* - Send over Com port 1 of a PC  */
#define CONDEV_16550_2  8   /* - Send over Com port 1 of a PC  */
#define CONDEV_16550_3  9   /* - Send over Com port 1 of a PC  */
#define CONDEV_16550_4  10  /* - Send over Com port 1 of a PC  */
#define CONDEV_NET186_0 11  /* - Send over Com port 0 of a net 186 board */
#define CONDEV_NET186_1 12  /* - Send over Com port 0 of a net 186 board */
#define CONDEV_ECOS     13  /* - Use ECOS driver on cyg_ser.cxx */
#define CONDEV_CMX_0    14  /* - Use CMX driver on serial port 0 */
#define CONDEV_CMX_1    15  /* - Use CMX driver on serial port 1 */
#define CONDEV_CMX_2    16  /* - Use CMX driver on serial port 2 */
#define CONDEV_360      17  /* - Send over Com port 360 SMC */
#define CONDEV_860      18  /* - Use 860 serial driver */
#define CONDEV_RPX_860  19  /* - Use Rpx utility 860 serial driver */

#define CONDEV_RTKERNEL 20  /* NDS: added just to make it compile */
#define CONDEV_NORTEL   21  /* NDS: added just to make it compile */

#define CONDEV_ST20     22  /* NDS: uses ST20 toolset facilities */

#define CONDEV_NODEV    99  /* - No output device but don't complain about it */

/* Select the console driver.
   Note: You may choose to override the selected console driver */
#if (defined(ECOS))
	#if (defined(JMRTX3904))
		#define CONSOLE_DEVICE CONDEV_16550_TX	/* - 16550 port of a Toshiba TX39 eval */
												/* board   */
	#elif (defined(CYGMN10300))
		#define CONSOLE_DEVICE CONDEV_NODEV    /* - ECOS. Trun this off if using slip */
	#elif (defined(CYGMA860))
		#define CONSOLE_DEVICE CONDEV_TELNET
	#else
		#error - Define terminal environment for ECOS port
	#endif

#elif (defined(EBSMC860TERM))   /* See ostype.h */
	#define CONSOLE_DEVICE CONDEV_860

#else
/* Note: you could change this to any of the supported output drivers 
   such as TELNET, 16550 etcs */
	#if (defined(INCLUDE_TELNET_CLI))
		#define CONSOLE_DEVICE CONDEV_VT100C
	#else
		#define CONSOLE_DEVICE CONDEV_ST20       /* NDS: use ST20 toolset */
		/* #define CONSOLE_DEVICE CONDEV_PCVIDEO  // Default to PCVIDEO */
	#endif
#endif

#if(!defined(AT_MOTHERBOARD) || defined(GNU))	/* #if (!AT_MOTHERBOARD || GNU) */
/* a pc specific VT100 emulator       */
#define INCLUDE_VT100C  0    /* DO NOT CHANGE */
#elif (CONSOLE_DEVICE == CONDEV_VT100C)
/* a pc specific VT100 emulator used by Telnet Client   */
#define INCLUDE_VT100C  1
#else
#define INCLUDE_VT100C  0
#endif


/* ************************************************************************    */
/* *******************       DEVICES         ******************************    */
/* ************************************************************************    */

/* determines PCMCIA support is included in various drivers.  See the
   device table (tcdevtbl.c) to determine which device drivers
   can support PCMCIA */
#ifndef AT_MOTHERBOARD
#define INCLUDE_PCMCIA      0   /* DO NOT CHANGE */
#else
#define INCLUDE_PCMCIA      1
#endif

/* set up defines what what drivers are allowed for the various platforms;   */
/* the drivers may still be turned off individually to save space            */
#if (defined(MC68K))
#define PC_DRV  0
#define LAN_DRV 0
#define ETH_DRV 0
#define ETH8_DRV 0   

#elif (defined(EBSMC860ETH)) /* See ostype.h */
#define PC_DRV  0
#define LAN_DRV 0
#define ETH_DRV 0
#define ETH8_DRV 1

#elif (defined(ECOS))
#define PC_DRV   0
#define LAN_DRV  0
#define ETH_DRV  0
#define ETH8_DRV 0   

#else
#define PC_DRV   0
#define LAN_DRV  0
#define ETH_DRV  0
#define ETH8_DRV 0   
#endif

/* ethernet drivers     */
#define INCLUDE_NE2000      0           /* Standalone NE2000 (ne2000.c) */
#define INCLUDE_ED          PC_DRV      /* INCLUDE_ED_NE2000, INCLUDE_SMC8XXX,
                                           or INCLUDE_3C503; (ifed.c) */
#define INCLUDE_ED_NE2000   0           /* INCLUDE_ED must also be set (ifed.c) */
#define INCLUDE_SMC8XXX     PC_DRV      /* INCLUDE_ED must also be set */
#define INCLUDE_3C503       PC_DRV      /* INCLUDE_ED must also be set */
#define INCLUDE_SMC91C9X    PC_DRV
#define INCLUDE_3C509       PC_DRV

#if (!INCLUDE_PCMCIA)
  #define INCLUDE_3C589     0           /* Can't use 3c589 without pcmcia */
#else
  #define INCLUDE_3C589     PC_DRV      /* 3COM 3C589 card */
#endif

#define INCLUDE_LANCE       0           /* LAN_DRV  */
#define INCLUDE_RTLANCE     0
#define INCLUDE_EEXP        0           /* Intel 82586 - not supported yet */
#define INCLUDE_EEPRO       PC_DRV      /* Intel 82595 */
#define INCLUDE_I82559      0           /* Intel 82559 (ether express pro 100 */
#define INCLUDE_DE4X5       0           /* not supported yet */
#define INCLUDE_CS89X0      PC_DRV      /* Cirrus Crystal 8900/8920 */
#define INCLUDE_XIRCOM      PC_DRV      /* Xircom RealPort 10/100 CE3 */
#define INCLUDE_ETH360      ETH_DRV     /* Motorola 68EN360 - (68360 only) */
#define INCLUDE_ETH860      ETH8_DRV    /* Motorola mpc860 or mpc 821 */

/* This is a special testing-only ethernet device that is only used (at the
   moment) by the RIP testing code; if you plan to run the RIP regression
   test, but don't have a second device on the test machine, just open one
   of type NIL_ETHER_DEVICE; otherwise set to 0 to save code space */
#define INCLUDE_NIL         0           /* NIL Ethernet device */

/* Just a reminder. NE2000 and ED_NE2000 are incompatible     */
#if (INCLUDE_NE2000)
#undef INCLUDE_ED_NE2000
#define INCLUDE_ED_NE2000   0           
#endif

#if (defined(CYGTX39))
/* Include a driver for the NE2000 driver on the TX39 EVAL board   */
#undef INCLUDE_NE2000
#define INCLUDE_NE2000   1
#endif

#if (defined(CYGSLEB))
/* Include a driver for the MB86964 on the Sparclite eval boar   */
#define INCLUDE_MB86964     1
#else
#define INCLUDE_MB86964     0
#endif


#define INCLUDE_PKT         0           /* packet driver - NOTE: not supported for
                                           protected mode or RTXC */
#define INCLUDE_LOOP        1           /* NDS: set = 1 to include loop back */

/* Set to 1 to include SLIP     */
#define INCLUDE_SLIP  0

/* Set to 1 to include CSLIP     */
#define INCLUDE_CSLIP 0

/* modem support included     */
/* NB. NDS implementation should not ultimately require modem support */
#if (defined(INCLUDE_PPP) || INCLUDE_SLIP || INCLUDE_CSLIP)
	#define INCLUDE_MODEM 1
#else
	#define INCLUDE_MODEM 0     /* DO NOT CHANGE */
#endif

#if (defined(CYGMN10300))
#if (INCLUDE_PPP || INCLUDE_SLIP || INCLUDE_CSLIP)
#if (CONSOLE_DEVICE==CONDEV_ECOS)
#   error - SLIP and CONDEV_ECOS can not coexist
#endif
#endif
#endif

/* Set to 1 to include support for device drivers to take advantage
   of device drivers ability to queue packets in the transmit queue
   NOTE: not all drivers have this feature */
#define INCLUDE_XMIT_QUE 0

/* *********************************************************************       */
/* ******               Compile Time Tuning Constants       ************       */
/* *********************************************************************       */

/* ************************************************************************       */
/* *******************       DEVICES         ******************************       */
/* ************************************************************************       */

/* number of seconds to wait for transmit of ethernet or loopback 
   output packet to complete   */
#define CFG_ETHER_XMIT_TIMER 4

/* number of seconds to wait for transmit of SLIP or PPP output packet 
   to complete   */
#define CFG_RS232_XMIT_TIMER 6

/* number of comm ports supported (supports COMM1-COMM4)     */
/* NDS: 2 ports (RS-232/external modem, internal modem) */
#define CFG_COMM_NUM 2 

/* number of rs232 lines supported     */
#define CFG_NUM_RS232 1

/* Size of the interem buffer used when PPP and SLIP prepare for transmit     */
#define CFG_RS232_XMBUFSIZE 256

/* number of PPP connections supported - must be less than or equal to
   CFG_NUM_RS232 */
#define CFG_NUM_PPP 1

/* number of ED connections (NE2000, SMC8XXX and 3C503) supported     */
#define CFG_NUM_ED 0

/* number of SMC91C9X connections supported     */
#define CFG_NUM_SMCX 0

/* number of 3C509 connections supported      */
#define CFG_NUM_3C 0

/* number of 3C589 connections supported      */
#define CFG_NUM_3C89 0

/* number of Intel 82559 based devices    */
#define CFG_NUM_I82559 0

#define CFG_82559_PCI_IRQ       0x0a     /* Default IRQ if not in cfg space */
#define CFG_82559_PCI_IOBASE    0x1000   /* Default io base if not in cfg space */


/* number of LANCE connections supported      */
#define CFG_NUM_LANCE 0

/* if LANCE is PCI-based (Am79C972), CFG_AMD_PCI must be set              */
#define CFG_AMD_PCI 0     /* not supported for protected mode yet */

/* if LANCE is 32 bit, INCLUDE_RTLANCE must be set            */
#define CFG_AMD_32bit 1

#define CFG_LANCE_BUS_MASTER 1
#define CFG_LANCE_SHARED_MEM 0
#if (CFG_LANCE_SHARED_MEM)
#   if (IS_MS_PM || IS_BCC_PM)  /* protected mode */
#       define CFG_LANCE_SH_MEM_ADDR  (PFBYTE) 0xD0000
#   elif (defined(__BORLANDC__) || defined(_MSC_VER) )
#       define CFG_LANCE_SH_MEM_ADDR (PFBYTE) 0xD0000000
#   else
#       error - Define an address for the shared memory area of the lance card
#   endif
#endif

/* Use these values for the AM79C972 if probes of the IOBASE and IRQ
   Registers show that the System BIOS is not assigning these resources
   to the device.
   Values set below are used instead of values from the device table 
   or the global configuration values */
#define CFG_AMD_PCI_IOBASE 0x1000   /* 1st valid PCI address    */
#define CFG_AMD_PCI_IRQ    0x0A     /* IRQ available to system  */

/* The rtlance driver allows for the "manual" setting of the PHY speed 
     (as opposed to auto-negotiation) when the ethernet interface is an 
     Am79C972.  One of the following must be written into rt_set_phy_speed
     (defined in rtipdata.c) prior to opening the device. */
#define PHY_10BT_HD     0
#define PHY_10BT_FD     1
#define PHY_100BT_HD    2
#define PHY_100BT_FD    3
#define PHY_AUTO        4
 
/* The rtlance driver allows the Am79C972 to be placed in loopback mode.
     NO_LOOP indicates that loopback mode is not enabled.
     EXTERNAL_LOOP indicates that loopback is in the PHY.
     INTERNAL_LOOP indicates that loopback is in the MII.
     GPSI loopback is not implemented.  */
#define NO_LOOP         0
#define EXTERNAL_LOOP   1
#define INTERNAL_LOOP   2
 

/* number of EEXPRESS (Intel 82586) connections supported     */
#define CFG_NUM_EEXP 0

/* number of EEXPRESS PRO (Intel 82595) connections supported     */
#define CFG_NUM_EEPRO 0

/* number of CS89X0 connections supported     */
#define CFG_NUM_CS89X0 0

/* number of DE4X5 connections supported     */
#define CFG_NUM_DE4X5 0

/* number of NE2000 connections (standalone NE2000) supported     */
#define CFG_NUM_NE2000 0


#define CFG_NUM_XIRCOM   0

/* Set to one to hardwire the NE2000 to Board address and IRQ rather
   then extracting from global parms or device table (Saves space on
   little systems) */
#define CFG_NE2000_HW    0

/* Use these values in hardwired mode (i.e. for the NE2000 driver
   (INCLUDE_NE2000 is 1 and CFG_NE2000_HW is 1), the configuration 
   values set below are used instead of values from the device table 
   or the global configuration values */
#define CFG_NE2000_IOBASE 0x300 
#define CFG_NE2000_IRQ    0x05 

/* If the following is set to 1 a probe for the device is done. Set to
   0 for a product with ne2000/83902 embedded */
#define CFG_NE2000_PROBE 0

/* Set this if we know it is an  NE1000     */
#define CFG_FORCE_NE1000 0

/* mode to run packet driver n(see INCLUDE_PKT) where:
      4 = accept packets to this board, multicast and broadcast 
      3 = accept packets to this board and broadcast
   NOTE: 4 did not work for 3c509 packet driver (3 did work)
*/
#define CFG_PKT_MODE 4

/* ************************************************************************       */
/* ******************* VANJ COMPRESSION (CSLIP/PPP) ***********************       */
/* ************************************************************************       */

/* Set to 1 to include Van Jacobson Compression for PPP     */
#if (defined(INCLUDE_PPP))
#define INCLUDE_PPP_VANJC  1
#else
#define INCLUDE_PPP_VANJC  0        /* DO NOT CHANGE */
#endif

#define CFG_CSLIP_ON       1        /* compress output packets - CSLIP only */
#define CFG_MAX_VJC_SLOTS 16        /* maximum number of slots (0-255 where
                                       0 means no compression */
#define CFG_CSLIP_SLOTS    8        /* number of slots - CSLIP only */

/* ************************************************************************       */
/* *******************       POOLS and TABLE SIZES     ********************       */
/* ************************************************************************       */

/* Ethernet data frame size - size of data area in a DCU 
   NOTE: DCUs are also used for DNS buffers, therefore, the buffer within
        the DCU should never be less than CFG_DNS_NAME_LEN or 260 bytes  */
#if (INCLUDE_RTLANCE || INCLUDE_LANCE || INCLUDE_DE4X5 || defined(MC68360))
#define CFG_ETHERSIZE  1518     /* LANCE requires at least 1518 */
#else
#define CFG_ETHERSIZE  1514   
#endif

/* Number of DCUs; DCUs are the internal RTIP data structure which
   contains information about packets received, about to be sent etc, etc;
   the TCP windows and other internal lists consist of linked lists of
   DCUs; DCUs contain a pointer to the data area whose size is defined
   by CFG_ETHERSIZE */
#define CFG_NDCUS    (CFG_NUM_PACKETS0+CFG_NUM_PACKETS1+CFG_NUM_PACKETS2+\
                      CFG_NUM_PACKETS3+CFG_NUM_PACKETS4+CFG_NUM_PACKETS5)


/* Memory packet pool configuration.                                             */
/*                                                                               */
/* Network packets vary in size. Many small control packets are sent and         */
/* recieved such as ARP requests, TCP acknowledgement packets and small          */
/* application specific packets. These packets are typically less then           */
/* 128 bytes in length. Medium sized packets are sent and recieved               */
/* frequently as well. Examples of applications that use these packets           */
/* are web page downloads, mail downloads and FTP control socket traffic.        */
/* These packets often carry a payload of 512 bytes plus framing overhead.       */
/* Then there are large packets that consume the maximum link layer frame        */
/* size. These large packets are often used during bulk transfer operations      */
/* such as FTP.                                                                  */
/*                                                                               */
/* To handle multiple packet sizes RTIP uses multiple packet pools containing    */
/* packets of different sizes. We default to four pools. One for small           */
/* packets <= 128 bytes,  one for medium packets <= 256, one for medium          */
/* packets <= 596 bytes and one for large packets <= 1518 bytes.                 */
/*                                                                               */
/* When a packet allocation is requested we allocate it from the pool that       */
/* contains the smallest packet that will fit our requirement. If that pool      */
/* is full we look to the larger pools until we find space.                      */
/*                                                                               */
/* We provide a template for allocating six packet pools of the various          */
/* sizes. Note: we only utilize four of the pools but having six pools           */
/* available allows you to add finer granularity memory allocation without       */
/* having to resort to modifying source code.                                    */
/*                                                                               */
/* To configure the packet buffers you must modify several defines               */
/* in xnconf.h There are six pairs of defines that define the layout.            */
/* Each pair defines the number of packets and the packet size of the            */
/* pool where the pool is zero to five.                                          */
/*                                                                               */
/* #define CFG_NUM_PACKETSv YY                                                   */
/* #define CFG_PACKET_SIZEv XX                                                   */
/*                                                                               */
/* Where v is the pool number (0 to 5), YY is the number of packets and          */
/* XX is the packet size.                                                        */
/*                                                                               */
/* Notes:                                                                        */
/* 1. (YY * XX) may not exceed 64K. If you wish to allocate more than            */
/* 64 K of data to a specific packet size then add another pool containing       */
/* packets of the same size.                                                     */
/* 2. The packet sizes must be specified in ascending order. Packets will        */
/* be allocated from the first pool that contains packets >= the required        */
/* size so in order to allocate the smallest packet possible the pools must      */
/* be declared in ascending order.                                               */
/* 3. In our sample we only use four of the possible six pools. If you add       */
/* entries then you must insert them into the list in ascendig order and         */
/* will have to move our assignments up. For example if you add a pool of        */
/* 20 packates of size 1200 bytes you must move the 1518 byte pool               */
/* configuration up and put the 1200 byte configuration in its place.            */
/*                                                                               */
/* Eg:                                                                           */
/* Change the configuration block from:                                          */
/*                                                                               */
/* #define CFG_NUM_PACKETS3  10                                                  */
/* #define CFG_PACKET_SIZE3  1518                                                */
/*                                                                               */
/* #define CFG_NUM_PACKETS4  0                                                   */
/* #define CFG_PACKET_SIZE4  0                                                   */
/*                                                                               */
/* To:                                                                           */
/*                                                                               */
/* #define CFG_NUM_PACKETS3  20                                                  */
/* #define CFG_PACKET_SIZE3  1200                                                */
/*                                                                               */
/* #define CFG_NUM_PACKETS4  10                                                  */
/* #define CFG_PACKET_SIZE4  1518                                                */
/*                                                                               */
/*                                                                               */
/*                                                                               */
/*                                                                               */

/* Define the byte alignment requirements for packets. The default value is
   2; other possible values are 1, 2, 4 and 8 */
#if (defined(ECOS_POWERPC))
#define CFG_PKT_ALIGNMENT 4
#else
#define CFG_PKT_ALIGNMENT 1
#endif


#define CFG_NUM_FREELISTS 6     /* Set for up to six free lists. Do not 
                                   reduce. If you increase it you must add
                                   declarations to rtipdata.c and you must
                                   modify the subroutine os_init_packet_pools()
                                   in os.c */

#define CFG_NUM_PACKETS0  10    /* allocate room for 10 128 byte packets */
#define CFG_PACKET_SIZE0  128   /* This utilizes 1280 bytes */

#define CFG_NUM_PACKETS1  20    /* allocate room for  20 256 byte packets */
#define CFG_PACKET_SIZE1  256   /* This utilizes 5120 bytes */

#define CFG_NUM_PACKETS2  10    /* Allocate room for  10 512 byte packets */
#define CFG_PACKET_SIZE2  512   /* This utilizes 5120 bytes */

#define CFG_NUM_PACKETS3  20    /*  Allocate room for 20 1536 byte packets */
#define CFG_PACKET_SIZE3  1536  /*  This uses 30720 bytes */

#define CFG_NUM_PACKETS4  15    /*  Allocate room for 15 1536 byte packets */
#define CFG_PACKET_SIZE4  1536  /*  This utilizes 23040 bytes */

#define CFG_NUM_PACKETS5  0     /*  Place holder. Assign segment size and */
#define CFG_PACKET_SIZE5  0     /*  packet size to create more segments */

/* Lowwater mark where allocation of packets for input will fail. 
   This allows sending of packets to succeed even if input packets are 
   being blasted in faster than they can be handled.  This number should
   be less than CFG_DCUS. */
#define CFG_PKT_LOWWATER 2

/* Lowwater mark for packets where all the DCUs in the TCP out-of-order
   lists will be freed.  The packets will be freed by the timer task.
   This number should be less than CFG_DCUS but greater that 
   CFG_PKT_LOWWATER. */
#define CFG_PKT_LOWWATER_OOO 5

/* Lowwater mark where source quench messages will be sent for input packets -
   this should be less than CFG_DCUS and greater than CFG_PKT_LOWWATER;
   INCLUDE_ICMP must also be set */
#define CFG_PKT_QUENCH  10

/* Number of ports (sockets) available to UDP (minimize to save space);
   UDP sockets and resources are preallocated. Each UDPPORT uses 
   approximately 58 bytes, One exchange, one semaphore and
   one message. We pre-allocate 4 structures. It should be set to at 
   least one. UDP ports are allocated from far memory. */
#define CFG_NUDPPORTS   4

/* Number of ports (sockets) available to TCP (minimize to save space) 
   Ignored if INCLUDE_TCP is zero;
   TCP sockets and resources are preallocated and are in far memory */
#define CFG_NTCPPORTS  10

/* Size of the ARP cache per interface.  The arp cache  is used
   for address resolution (IP to ethernet address) by hosts on the net. 
   Each entry has an exchange consisting of all packets waiting for the
   same address to be resolved */
#define CFG_ARPCLEN 5        


/* Number of interfaces allowed to be open at one time. An interface
   structure (see IFACE in rtip.h) is allocated for each open device).
   Each interface requires two TASKs plus CFG_ARPCLEN exchanges for 
   queueing packets for output once an address is resolved. 
   Each interface uses 82 plus 16 * (CFG_ARPCLEN).  If INCLUDE_KEEP_STATS is 
   one an additional approx 160 bytes is used for statistics. 
   Interface structures are in far memory */
#define CFG_NIFACES 2

/* maximum number of multicast addresses which each interface can be
   listeneing for; 
   NOTE: if INCLUDE_ICMP is 1, an extra entry is needed for the 
         ALL HOSTS GROUP which is automatically added */
#define CFG_MCLISTSIZE 5

/* Size of routing table     */
#define CFG_RTSIZE 10

/* Size of fragment table     */
#define CFG_MAXFRAGS 6

/* Time-to-Live for fragment table entries (in seconds)     */
#define CFG_IP_FRAG_TTL 100

/* IP time to live - this value is used unless otherwise specified; 
   useful to limit lifetime of segments and to terminate routing loops; 
   only gateways will discard packets when TTL is exceeded;
   Note: the value used in output packets can be changed by SNMP or DHPC
         client */
/* Units: seconds although each gateway reduces it by one     */
#define CFG_IP_TTL 60

/* Maximum fragment size (in bytes) will process for all protocols 
   except ping; size includes protocol header; 
   larger packets will be dropped */
#define CFG_MAX_FRAG      6000

/* Maximum fragment size (in bytes) will process for ICMP packets;
   size includes protocol header; larger packets will be dropped */
#define CFG_MAX_FRAG_ICMP 2000

/*   *********************************************************************       */
/*   ******               TCP and UDP port numbers            ************       */
/*   *********************************************************************       */

/* mimimum and maximum range of port numbers assigned to TCP and UDP          */
/* sockets (assigned when socket is called)                                   */
/* NOTE: calling bind will overrule the unique random port number assigned    */
/*       by socket                                                            */
/* NOTE: reserved ports:              1-1023                                  */
/*       ports assigned by socket: 1024-5000                                  */
/*       ports for bind:           5001-0xffff                                */
/* NOTE: bind does not check range (it only checks if address is in use)      */
/*       but using the range 5001-0xffff ensures no conflict with reserved    */
/*       ports or ports assigned by socket                                    */
/* NOTE: NFS assigns UDP ports in the range RESV_PORT_FIRST-RESV_PORT_LAST    */
/*       (600-1023)                                                           */
#define CFG_UDP_PORT_MIN 1024
#define CFG_UDP_PORT_MAX 5000
#define CFG_TCP_PORT_MIN 1024
#define CFG_TCP_PORT_MAX 5000

/*   *********************************************************************       */
/*   ******           TCP Compile Time Tuning Constants       ************       */
/*   ******           (don't change lightly)                  ************       */
/*   *********************************************************************       */

/* Send a keep alive packet if socket is quiescent for > CFG_KA_INTERVAL seconds      */
/* Units: seconds                                                                     */
#define CFG_KA_INTERVAL     7200

/* Retransmit keep alive packet if still have not heard from other side      */
/* after CFG_KA_RETRY seconds                                                */
/* Units: seconds                                                            */
#define CFG_KA_RETRY        75

/* Close the connection if do not hear from other side for CFG_KA_TMO 
   seconds even though sent keepalive packets */
/* Units: seconds     */
#define CFG_KA_TMO          750

/* Interval between updating timers - must be less time than the timeout
   and delayed ack processing; the smaller this number the more acurate
   the delayed ack and timeout processing will be; this number will be
   converted to ticks and rounded up */
/* Units: msec     */
/* Default: 110    */
#define CFG_TIMER_FREQ     120  /* NDS: multiple of RTC_TIMER_UNITS_MS for accuracy */

/* Interval to perform TCP timeout processing      */
/* Units: msec                                     */
/* Range: word                                     */
#define CFG_TMO_PROC       500

/* Interval to send delayed TCP ACKS      */
/* Units: msec                            */
/* Range: word                            */
#define CFG_MAX_DELAY_ACK  200 

/* As packets are acked a round trip time estimate is calculated. Packets 
   are resent if not acked within this time. The estimated round trip is
   constantly adjusted. These two values put limits on the estimate. */
/* Units: msec                       */
/* Range: word (see port->rto)       */
#define CFG_MAXRTO       60000UL
#define CFG_MINRTO       6000UL 

/* Amount of time TCP will retransmit packets before giving up -
   default is 3 minutes */
/* Units: msec        */
/* Range: dword       */
#define CFG_RETRANS_TMO 180000UL

/* Amount of time TCP will retransmit packets before reporting error to 
   application - default is 3*CFG_MINRTO */
/* Units: msec       */
/* Range: word       */
#define CFG_REPORT_TMO  18000UL

/* The minimum interval to send a window probe      */
/* Units: sec                                       */
#define CFG_WIN_PROBE_MIN 5

/* The maximum interval to send a window probe      */
/* Units: sec                                       */
#define CFG_WIN_PROBE_MAX 60

/* Waits this long between completing a close handshake and releasing the 
   socket (ticks), i.e. after we initiate a close and the other side 
   has responded with FIN|ACK, the socket will be released after 
   CFG_TWAITTIME seconds */
/* Units: seconds      */
/* Range: word         */
#define CFG_TWAITTIME      120

/* How long a CLOSE connection non initiater should wait for ACK of the final
   FIN it sent in close before closing (aborting) the socket, i.e.
   after we have received a FIN (close) request from the other side we 
   send FIN|ACK. The other side should respond by ACKING the message. When 
   he does we release the socket.  If he does respond within LASTTIME 
   ticks we close the socket. The default value is set to 4000 (approx. 3.75)
   minutes. */
/* Units: seconds      */
/* Range: word         */
#define CFG_LASTTIME   220

/* Maximum number of outstanding connection requests allowed for a port;
   used to limit the backlogsize parameter of xn_listen */
#define CFG_TCP_MAX_CONN    10

/* maximum segment size to use if input SYNC message does not contain a
   MSS option; RFC 1122 says to use 536 */
#define CFG_NO_MSS_VAL 536     /* equivalent to MTU of 576 */

/* maximum segment size to limit sends to if need to send over a gateway -
   RFC 1122 says to use 536 */
#define CFG_MSS_GATEWAY  536   /* equivalent to MTU of 576 */

/* total number of DCUs which may be queued on all the TCP out-of-order
   lists; if this value is -1 there is no limit */
#define CFG_NUM_OOO_QUE 8

/* *********************************************************************       */
/* ******                    RARP and BOOTP                 ************       */
/* *********************************************************************       */

/*   How many times to retry rarp before giving up     */
#define CFG_RARP_TRIES   10

/* Number of second to wait before retrying a RARP request     */
#define CFG_RARP_TMO     30

/* How many times to retry BOOTP before giving up     */
#define CFG_BOOTP_RETRIES   4

/* ************************************************************************       */
/* *********************      TCP BEHAVIOR   ******************************       */
/* ************************************************************************       */

/* wake up select for TCP when output window is empty (versus any room   */
/* in output window)                                                     */
#define CFG_SELECT_TCP_EMPTY 0

/* when send in in non-blocking mode, will return if cannot queue all the   */
/* data (versus queueing what it can)                                       */
#define CFG_SEND_TCP_QUE_ALL 0

/* when send is in blocking mode, send will wait until all bytes are   */
/* acked (versus waiting until all are queued)                         */
#define CFG_TCP_SEND_WAIT_ACK 1

/* ************************************************************************       */
/* *******************     DNS and DATABASE  ******************************       */
/* ************************************************************************       */

#define CFG_MIN_DNS_DELAY           10      /* The minimum (initial) delay between & */
                                            /* name server retries.                        */
                                            /* Units: seconds                              */
#define CFG_MAX_DNS_DELAY           60      /* The maximum delay between retries */
                                            /* Units: seconds     */
#define CFG_DNS_RETRIES             3       /* Max # of retries - delay is doubled
                                               for each retry */
#define CFG_DNS_NAME_LEN            100     /* Maximum length of a hostname */
#define CFG_HOST_NAME_LEN           64      /* Max length of a host name */
#define CFG_MAX_HT_ENT              6       /* Maximum # of host table entries */
#define CFG_MAX_HC_ENT              6       /* Maximum # of host cache entries */
#define CFG_MAX_DNS_SRV             2       /* Maximum # of name servers **Reduced from 5 for NDS*/
#define CFG_MAX_HX_ADDRS            3       /* Size of array h_addr_list in */
                                            /* hostentext (extended hostent)      */
                                            /*  structure.                        */
#define CFG_MAX_HX_ALIAS            1       /* Size of h_aliases in hostentext */

/* ************************************************************************       */
/* *********************            IGMP            ***********************       */
/* ************************************************************************       */

/* Maximum delay for sending a IGMP report after receiving an IGMP query;
   If report is sent by another IGMP host before the timer expires the
   timer will be stopped and the report will not be sent */   
/* Note: This is only used for queries from an IGMP Version 1 router   */
/* Units: seconds                                                      */
#define CFG_IGMP_MAX_DELAY 10

/*****************************************************************      */
/* POP, WEB                                                             */
/*****************************************************************      */

/* maximum file length including directory name                              */
/* (used for virtual files as well as file system files for pop, web etc)    */
#define CFG_MAX_FILE_LEN  128

/* ************************************************************************       */
/* ******************      SERVERS (WEB/FTP/TELNET)     *******************       */
/* ************************************************************************       */

#if (defined(INCLUDE_WEB))
/* set to 1 to spawn tasks to process WEB connections; this enables
   processing of multiple connections */
#define CFG_SPAWN_WEB     1

/* maximum number of tasks server can spawn to process incoming      */
/* WEB requests                                                      */
#define CFG_WEB_MAX_SPAWN 5

#else
#define CFG_SPAWN_WEB     0     /* DO NOT CHANGE */
#define CFG_WEB_MAX_SPAWN 0     /* DO NOT CHANGE */
#endif

#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
/* set to 1 to spawn tasks to process FTP connections; this enables
   processing of multiple connections */
#define CFG_SPAWN_FTP        1

/* maximum number of tasks server can spawn to process incoming        */
/* FTP requests (CFG_SPAWN_FTP must be set to 1) w                     */
#define CFG_FTP_MAX_SPAWN    5

#else
#define CFG_SPAWN_FTP        0      /* DO NOT CHANGE */
#define CFG_FTP_MAX_SPAWN    0      /* DO NOT CHANGE */
#endif

#if (defined(INCLUDE_TELNET_SRV))
/* set to 1 to spawn tasks to process telnet connections; this enables
   processing of multiple connections */
#define CFG_SPAWN_TELNET 1

/* maximum number of tasks server can spawn to process incoming       */
/* TELNET requests                                                    */
#define CFG_TELNET_MAX_SPAWN 5

#else
#define CFG_SPAWN_TELNET 0          /* DO NOT CHANGE */
#define CFG_TELNET_MAX_SPAWN 0      /* DO NOT CHANGE */
#endif
/* maximum number of tasks to spawn (should be set to max of    */
/* CFG_WEB_MAX_SPAWN, CFG_TELNET_MAX_SPAWN, CFG_FTP_MAX_SPAWN   */
#define CFG_MAX_CONTEXT 32

/*****************************************************************      */
/* SERVER BACKLOG CONSTANTS                                             */
/*****************************************************************      */
/* backlog values for servers when doing a listen                       */
#define CFG_FTP_LISTEN_BACKLOG 5
#define CFG_TEL_LISTEN_BACKLOG 5
#define CFG_WEB_LISTEN_BACKLOG 10


/*****************************************************************      */
/* FTP/TFTP CONSTANTS                                                   */
/*****************************************************************      */

/*****************************************************************      */
/* FTP/TFTP TIMEOUT CONSTANTS                                           */
/*****************************************************************      */
/* timeout for FTP Client to wait for data to arrive                    */
/* units: seconds                                                       */
#define CFG_FTP_READ_TMO    30

/* timeout waiting for a connection to become established      */
/* units: seconds                                              */
#define CFG_FTP_WRITE_TMO   10

/* timeout waiting for a command from remote host    */
/* units: seconds                                    */
#define CFG_FTP_COMMAND_TMO  RTIP_INF

/* timeout used by TFTP      */
/* units: seconds            */
#define CFG_TFTP_TIMEOUT    5   

/* buffer side used to send data; should be a multiple of 512 to
   get best possible file system access time; if it is less than
   or equal to CFG_ETHERSIZE then a DCU is used; otherwise
   bget() is used */
#define CFG_FTP_BUF_SIZE  8192      /* CFG_ETHERSIZE */

#if (CFG_FTP_BUF_SIZE > CFG_ETHERSIZE)
/* number of large buffers used to xfer data; should be less than         */
/* or equal to CFG_FTP_MAX_SPAWN; if there are not enough large           */
/* buffers, then a DCU is used instead which works except file xfer speed */
/* would not be as optimal                                                */
#define CFG_FTP_NUM_LARGE_BUF 2
#endif

/*****************************************************************      */
/* FTP/TFTP DISPLAY STATUS                                              */
/*****************************************************************      */

/* call back (to application) macros to display progress     */
#if (INCLUDE_VT100C)
#define SHOW_INPUT(P)       {tm_cputs("<< "); tm_puts(P);}
#define SHOW_OUTPUT(P)      {tm_cputs(">> "); tm_puts(P);}
#define SHOW_ERROR(P)       {tm_cputs("!! "); tm_puts(P);}
#else
#define SHOW_INPUT(P)           
#define SHOW_OUTPUT(P)          
#define SHOW_ERROR(P)           
#endif

#define SHOW_PROGRESS(STR)  DEBUG_ERROR(STR, NOVAR, 0, 0);
                            
/* *********************************************************************       */
/* ******               TELNET Client Constants             ************       */
/* *********************************************************************       */
/* Number of bytes allocated for incoming Telnet packets                       */
#define CFG_TEL_INPKTLEN            512

/* Number of bytes allocated for outgoing Telnet packets     */
#define CFG_TEL_OUTPKTLEN           256

/* maximum number of options the Telnet client can negotiate.  Used as the 
   size of the array telnetc_context.options_supported[]. */
#define CFG_TELNET_MAXOPS           16

/* timeout waiting to send (echo) character   */
/* units: seconds                             */
#define CFG_TELNET_WRITE_TMO   10

/* ********************************************************************       */
/* *************        PPP (see PPP Reference Manual)     ************       */
/* ********************************************************************       */

/* Set to 1 to include Challange-Handshake Protocol     */
#define INCLUDE_CHAP 0

/* Set to 1 to include IPCP DNS Protocol     */
#define INCLUDE_PPP_DNS 1

/* Set to 1 to include support for IPCP addresses option; NOTE: IPCP
   ADDRESSES option is obsoleted by IPCP ADDRESS so it probably is
   not needed */
#define INCLUDE_PPP_IPCP_ADDRESSES 1

/* default character control map if none negotiated     */
#define CFG_LCP_ACCM_DFLT   0xffffffffL

/* default MRU if none negotiated     */
#define CFG_LCP_MRU_DFLT    1500

/* minimum MRU value to limit value from otherside     */
#define CFG_LCP_MRU_HI      4096        /* High MRU limit */

/* minimum MRU value to limit value from otherside     */
#define CFG_LCP_MRU_LO      128         /* Lower MRU limit */

/* ********     */
/* The following constants control the maximum size and number of 
   PAP accounts. */

/* maximum user name length for PAP account     */
#define CFG_PAP_NAMELEN     30          

/* maximum password length for PAP account     */
#define CFG_PAP_PWDLEN      20 

/* maximum record length which includes user account, password etc. for 
   PAP account */
#define CFG_USER_REC_LEN    128

/* max number of PAP accounts     */
#define CFG_PAP_USERS       53          

 /* ********                      */
/* TIMEOUT AND RETRY VALUES       */
/* LCP config values              */
#define CFG_LCP_REQ_TRY     20      /* REQ attempts before giving up */
#define CFG_LCP_NAK_TRY     10      /* NAK attempts before drop option */
#define CFG_LCP_TERM_TRY    10      /* TERM REQ attempts before giving up */
#define CFG_LCP_TIMEOUT     3       /* Seconds to wait for response before
                                       retrying  */

/* PAP config values     */
#define CFG_PAP_REQ_TRY     100     /* # attempts from us LCP shutdown */
#define CFG_PAP_FAIL_MAX    5       /* # attempts from remote before  */
                                    /* LCP shutdown     */
#define CFG_PAP_TIMEOUT     3       /* Seconds to wait for response before
                                       retrying logon request */

/* IPCP config values     */
#define CFG_IPCP_REQ_TRY    20      /* REQ attempts before giving up */
#define CFG_IPCP_NAK_TRY    10      /* NAK attempts before REJECT */
#define CFG_IPCP_TERM_TRY   10      /* TERM REQ attempts before giving up */
#define CFG_IPCP_TIMEOUT    3       /* Seconds to wait for response to request
                                       before retrying */

/* CHAP config values     */
#define CFG_CHAP_REQ_TRY 100        /* # times to retry a CHAP challenge before 
                                       giving up and shutting down the connection */
#define CFG_CHAP_TIMEOUT 3          /* Seconds to wait for response before
                                       retrying challange */

/* CHAP     */
#define CFG_CHAP_NAMELEN 100        /* max machine name length */
#define CFG_CHAP_VALLEN  100        /* max len of challenge value */
#define CFG_CHAP_SECRETS 5         /* max number of machine name, secrets */
#define CFG_MAXSECRETLEN 32        /* max secret length */

/* if set, then the first entry in the secrets table (if there is      */
/* an entry) is always used                                            */
#define CFG_CHAP_SINGLE_SECRET 0

#if (INCLUDE_TRK_PPP)
/* number of PPP packets to track; INCLUDE_TRK_PPP must be 1 to save      */
/* PPP input/output packets                                               */
#define CFG_TRK_NUM_PPP 60

/* number of bytes (minus PPP header) in PPP packet to track             */
/* INCLUDE_TRK_PPP must be set to 1 to save PPP input/output packets;    */
/* packets are saved in track_ppp_msg and may be displayed by            */
/* display_track_ppp_info()                                              */
#define CFG_TRK_PPP_LEN 40
#endif

/* *********************************************************************       */
/* ******     SNMP Includes (see SNMP Reference Manual)     ************       */
/* *********************************************************************       */

/* Set to 1 to include code to support SNMP V2     */
#define INCLUDE_SNMPV2 1 

/* Set to 1 to include authentication code for V2; must also have 
   INCLUDE_SNMPV2 set to 1 for authentication code to be enabled;
   NOTE: SNMPV2c means INCLUDE_SNMPV2 set to 1 and authenication turned off */
#define INCLUDE_SNMPV2_AUTHENTICATE 0	/* 0 => SNMPv2c */

/* Set to 1 to include code to support SNMP traps     */
#define INCLUDE_TRAPS 1

/* Set to 1 to include code so RTIP can generate traps; see the SNMP Reference
   Manual for list of traps generated by RTIP */
#define INCLUDE_RTIP_TRAP 1

/* set if the mib table should include the MIB string; the strings
   are never used by SNMP but are useful when stepping through
   the code with a debugger */
#define INCLUDE_MIB_STRING 0

/* *********************************************************************       */
/* ******    SNMP Constants (see SNMP Reference Manual)     ************       */
/* *********************************************************************       */

/* Maximum length of descrtiption of the node.  See snmp_config_info in
   snmp.h */
#define CFG_SNMP_VER_LEN 256

/* Maximum length of contact person for this node.  See snmp_config_info in
   snmp.h */
#define CFG_SNMP_CON_LEN 256

/* Maximum number of community names which are acceptable for GET and GETN
   requests.  Valid community names are specified by calling xn_snmp_config() */
#define CFG_SNMP_MAX_COMM_GET 2

/* Maximum number of community names which are acceptable for SET
   requests.  Valid community names are specified by calling xn_snmp_config() */
#define CFG_SNMP_MAX_COMM_SET 2

/* Maximum length of physical location of this node.  See snmp_config_info in
   snmp.h */
#define CFG_SNMP_LOC_LEN 256

/* Maximum length of name (fully qualified domain name) of the node.  
   See snmp_config_info in snmp.h */
#define CFG_SNMP_NAME_LEN 256

/* Maximum length of community name.  See snmp_config_info in snmp.h     */
#define CFG_SNMP_COMM_LEN 20

/* Maximum number of trap managers - trap managers are setup by
   xn_snmp_config() and xn_snmp_config_trap() */
#define CFG_MAX_TRAP_MGRS 1

/* speed of the various devices (used by devices table)
   Units: bits per second */
#define CFG_SPEED_NE2000    1000    /* tbd */
#define CFG_SPEED_SMC8X     2000    /* tbd */
#define CFG_SPEED_EL3       3400    /* tbd */
#define CFG_SPEED_PKT       1000    /* tbd */
#define CFG_SPEED_SMC9X     2000    /* tbd */
#define CFG_SPEED_DE4X5     3000    /* tbd */
#define CFG_SPEED_EL9       3500    /* tbd */
#define CFG_SPEED_EL89      3500    /* tbd */
#define CFG_SPEED_LANCE     3500    /* tbd */
#define CFG_SPEED_XIRCOM    1000    /* tbd */
#define CFG_SPEED_CS89X0    3500    /* tbd */
#define CFG_SPEED_EEXP      3500    /* tbd */
#define CFG_SPEED_EEPRO     3500    /* tbd */
#define CFG_SPEED_I82559    3500    /* tbd */
#define CFG_SPEED_ETH360    3500    /* tbd */
#define CFG_SPEED_ETH860    3500    /* tbd */
#define CFG_SPEED_HDICM   100000    /* tbd */
#define CFG_SPEED_LOOP    100000    /* tbd */

#if !defined(__MIB_OID__)
/*
 * This is properly defined in snmp.h, but is needed here
 * before we include snmp.h..
 */
#define __MIB_OID__
#define MIB_OID             0x2b,6,1,2,1
#define MIB_OID_SIZ         5
#endif

/* OID of the various devices (used by devices table)     */
#define CFG_OID_NE2000  {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_SMC8X   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_EL3     {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_PKT     {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_SMC9X   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_DE4X5   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_EL9     {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_EL89    {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_LANCE   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_XIRCOM  {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_CS89X0  {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_EEXP    {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_EEPRO   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_I82559  {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_ETH360  {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_ETH860  {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_HDICM   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_LOOP    {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_SLIP    {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_CSLIP   {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}
#define CFG_OID_PPP     {{MIB_OID, 0, 0}, MIB_OID_SIZ + 2}

/* SNMP V2 configuration     */

/* Maximum username length     */
#define CFG_V2_USR_LEN  64

/* Maximum password length     */
#define CFG_V2_PASS_LEN 64

/* ************************************************************************       */
/* *********************        DHCP CLIENT         ***********************       */
/* ************************************************************************       */

/* maximum number of DHCPOFFER messages the client will receive     */
#define CFG_DHCP_OFFERS  2

/* number of times the client will re-broadcast the DHCPDISOVER message;
   the message is re-broadcast when it receives no responses */
#define CFG_DHCP_RETRIES 1

/* number of seconds the client will wait for a server response     */
#define CFG_DHCP_TIMEOUT 4

/* ************************************************************************       */
/* *********************        DHCP SERVER         ***********************       */
/* ************************************************************************       */

/* Maximum number of "address bindings" in the table,       */
/* dhcps_config.address_pool.                               */
#define CFG_DHCPS_MAX_BINDINGS        8

/* Maximum # of IP addresses that are "spanned" in the ranges given in the      */
/* address pool -- this is used for the address state table,                    */
/* dhcps_context.address_states;                                                */
#define CFG_DHCPS_MAX_ADDRESSES     255

/* The maximum number of IP addresses that have been OFFERED but not ACKED;      */
/* This specifies the size of dhcps_context.sales_pending.                       */
#define CFG_DHCPS_MAX_SALES_PENDING   5

/* The maximum number of IP addresses that been ACKED;        */
/* This specifies the size of dhcps_context.active_leases.    */
#define CFG_DHCPS_MAX_ACTIVE_LEASES  10

/* Maximum number of DNS servers to configure client with.  This      */
/* specifies the size of dhcps_params.dns_servers.                    */
#define CFG_DHCPS_MAX_DNS_SERVERS     2

/* Number of seconds for server to keep lease longer than client
   lease time; this is used in case server and clients timers
   are not in sync */
#define CFG_DHCP_LEASE_TIME_DIFF      10

/* ************************************************************************       */
/* *********************            MAIL            ***********************       */
/* ************************************************************************       */

/* POP                                      */
/* size of buffer for server response       */
#define CFG_POP_BUF_SIZE    1000    

/* maximum boundary length saved; used to determine end of message
   when reading a multi-part mime message */
#define CFG_POP_MAX_BOUNDARY 70

/* SMTP                                       */
/* maximum # of recipients for a message (includes recipients to send message
   to and recipients to cc   */
#define CFG_SMTP_MAX_RCPTS  5

/* size of buffer for server response     */
#define CFG_SMTP_BUF_SIZE   500 

/* SMTP and POP     */
/* timeout when waiting for response from server;
   Units: seconds */
#define CFG_MAIL_TIMEOUT    30

/* maximum length of from field in MIME message (POP and SMTP)     */
#define CFG_MAX_FROM_LEN    100     

/* maximum length of subject field in MIME message (POP and SMTP)     */
#define CFG_MAX_SUBJECT_LEN 100


/* ************************************************************************          */
/* *********************     Virtual file system    ***********************          */
/* ************************************************************************          */
#if (!INCLUDE_MFS_FULL)
/* Set up minimum memory file system for virtual web pages only. See below
   for a description of the configuration constants */

#define CFG_MF_NAMESIZE 33
#define CFG_MF_MAXPATH  33
#define INCLUDE_BLOCKS      0
#define INCLUDE_STATIC      1
#define INCLUDE_CALLBACK    0
#define INCLUDE_DYNAMIC     0
#define INCLUDE_FILES       1
#define INCLUDE_SUBDIRS     0
#define INCLUDE_READ        1  
#define INCLUDE_WRITE       0
#define INCLUDE_MTPOINTS    0

#define CFG_MF_NDIRENTS       64
#define CFG_MF_NVNODES        1
#define CFG_MF_NVFILES        0

#else
/* Size of core in bites handed to bget. The memory file system will 
   use this core to create directory entries and data files. The default
   value is 1024. If you plan to use the virtual file system this should
   be increased. 
   Note: the routine vf_init calls bpool() to assign free core to the lower 
   level allocator. We currently only give it on block of CFG_MFCORESIZE
   bytes. bpool can be called multiple times to assign multiple discontiguous
   block of core */

#define CFG_MFCORESIZE 1024
#define CFG_MFCORESIZE 32000

/* Maximum dir or file name size including 0   */
#define CFG_MF_NAMESIZE VF_FILENAMESIZE

/* Maximum path size including 0   */
#define CFG_MF_MAXPATH  VF_MAXPATHLEN


/* If 1 Include support for Files with more than one data block   */
#define INCLUDE_BLOCKS      1

/* If 1 Include support for manually assigning data blocks to files   */
#define INCLUDE_STATIC      1

/* If 1 Include support for assigning subroutines to perform 
   open/read/write/close operations */
#define INCLUDE_CALLBACK    0

/*  If 1 Include support for Dynamic block allocation/deallocation 
    using bget and bfree */
#define INCLUDE_DYNAMIC     1

/*  If 1 Include support for creating more than one file per file
    system. If this is set to 1 we have a usable traditional file
    system. If not 1 a file system with one file is supported. 
    This save memory */
#define INCLUDE_FILES       1

/*  If 1 Include support for subdirectories   */
#define INCLUDE_SUBDIRS     1 

/*  If 1 Include support for File input   */
#define INCLUDE_READ        1  

/*  If 1 Include support for  File output   */
#define INCLUDE_WRITE       1  

/*  If 1 Include support for Mounting alternative file systems    */
#define INCLUDE_MTPOINTS    1  

#if (!INCLUDE_FILES)
#undef  INCLUDE_SUBDIRS
#define INCLUDE_SUBDIRS  0
#undef  INCLUDE_MTPOINTS
#define INCLUDE_MTPOINTS 0
#endif

#define CFG_MF_NDIRENTS       64
#define CFG_MF_NVNODES        3
#define CFG_MF_NVFILES        20

#endif      /* (!INCLUDE_MFS_FULL) */


/* ************************************************************************          */
/* *********************     TASK MANAGER           ***********************          */
/* ************************************************************************          */

/* Configure the task manager section in osport.c     */

/* The total maximum number of tasks we wish to manage. Each task that 
   uses the package needs to have one of task control blocks. For internally
   spawned tasks it contains information used for spawning the task, its 
   priority, its stack size and its entry point. All tasks have a user
   structure that contains task specific data such as errno values current
   working directory (if rtfs is included) and user defined void data pointers */ 
#define CFG_NUM_TASK_CONTROL_BLOCKS   30

/* The first of the task control blocks to be available for storing 
   task specific data for tasks that were spawned externally and then
   called the api. Ther are 
    CFG_NUM_TASK_CONTROL_BLOCKS - CFG_FIRST_EXTERNAL_TASK of these
   available (ie: this many externally spawned tasks may use the 
   api and have unique contexts. 
*/
#define CFG_FIRST_EXTERNAL_TASK       25 /* Here and above are never spawned */

/* ************************************************************************          */
/* *********************            STACKS          ***********************          */
/* ************************************************************************          */

/* IGNORE THIS SECTION IF KS_DECLARE_STACK is 0 (see osport.h)   */

#if (defined(INCLUDE_SNMP))
#define SNMP_STACK 1
#else
#define SNMP_STACK 0
#endif

#if (defined(INCLUDE_NFS_SRV))
#define NFS_STACK 1
#else
#define NFS_STACK 0
#endif

#if (defined(INCLUDE_DHCP_SRV))
#define DHCP_STACK 1
#else
#define DHCP_STACK 0
#endif


/* Number of normal (small stacks) that we manage. ie stacks of size 
   SIZESTACK_NORMAL. (osport.h). This is only needed if the kernel being
   used requires stacks to be provide by the user (KS_DECLARE_STACK = 1)
   in osport.h. There are two of these provided in case we are running
   in a segmnented architecture and the total stack size does not fit 
   in one segment */
/* need 1 for timer, 2 per interface, main, SNMP, DHCP, FTP, TELNET etc   */
/* NOTE: maximum number of stacks for FTP and TELNET would be
         CFG_SPAWN_FTP * CFG_FTP_MAX_SPAWN + 
         CFG_SPAWN_TELNET * CFG_TELNET_MAX_SPAWN
         but to cut down on the number of stacks it is defined as * 2 */

#define CFG_N_STACKS_NORMAL_1   6
#define CFG_N_STACKS_NORMAL_2   (2*CFG_NIFACES+ \
                                 SNMP_STACK + \
                                 DHCP_STACK +  \
                                 CFG_SPAWN_FTP * 2 + \
                                 CFG_SPAWN_TELNET * 2)

/* Number of big stacks that we manage. ie stacks of size 
   SIZESTACK_BIG. (osport.h). This is only needed if the kernel being
   used requires stacks to be provide by the user (KS_DECLARE_STACK = 1)
   in osport.h. 
*/
/* NOTE: maximum number of stacks needed for WEB is
   CFG_SPAWN_WEB*CFG_WEB_MAX_SPAWN 
   but we cut down on the number of stacks it is defined as * 2 */
#define CFG_N_STACKS_BIG         (1 + CFG_SPAWN_WEB * CFG_WEB_MAX_SPAWN + \
                                  NFS_STACK)

/* Derive the total number of stacks     */
#define CFG_N_STACKS_TOTAL (CFG_N_STACKS_NORMAL_1 +  \
                            CFG_N_STACKS_NORMAL_2 +  \
                            CFG_N_STACKS_BIG)

#define INCLUDE_MOUSE        0

#endif /* __XNCONF__ */

