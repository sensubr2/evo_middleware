
/* RTIPDATA.C - RTIP GLOBAL DATA                                        */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Module description:                                                 */
/*      This module contains all the global data for RTIP               */
/*      which is not constant.                                          */



#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"  /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#if (defined(INCLUDE_RTIP))
#include "socket.h"
#include "os.h"
#endif

#if (defined(INCLUDE_TERMINAL))
#include "terminal.h"
#endif


#if (LOG_FILE && DO_FILE)
    #include <stdio.h>
#endif

#if (INCLUDE_VFS)
#include "vfile.h"
#if (INCLUDE_MFS)
    #include "memfile.h"
#endif 
#endif

#if (CONSOLE_DEVICE==CONDEV_TELNET)     /* - telnet server */
#include <telnet.h>
#endif


/* ********************************************************************   */
/* TABLES                                                                 */
/* ********************************************************************   */
IFACE     ifaces[CFG_NIFACES];            /* interface structures */
#if (INCLUDE_ROUTING_TABLE)
ROUTE     rt_table[CFG_RTSIZE];           /* routing table */
POS_LIST        root_rt_default;                /* default gateways */
#else
byte  default_gateway_address[IP_ALEN];
#endif
#if (INCLUDE_ARP)
ARPCACHE  tc_arpcache[CFG_ARPCLEN];       /* arp cache */
#endif

#if (INCLUDE_RARP_SRV)
    /* Table containing IP address an ether address of clients.            */
    /* The rarp server function will look up the IP address based on the   */
    /* RARP requestors etehernet address. The IP address will be returned  */
    /* to the client.                                                      */
    /*                                                                     */
    struct rarp_table  rt[RT_TABLE_SIZE] = 
    {
        { {192,42,172,10 }, { 0x00,0x00, 0xc0, 0x6d, 0xb8, 0x17 } },  /* rachel */
        { {192,42,172,11 }, { 0x02,0x60, 0x8c, 0xad, 0x44, 0xf9 } },  /* scott */
        { {0,0,0,0 } , { 0x0,0x0, 0x0, 0x0, 0x0, 0x0 } }               /* Null term    */
    };
#endif


/* ********************************************************************   */
/* RTIP API DATA                                                          */
/* ********************************************************************   */
/* See the RTFS/RTIP common section at the end for more                   */

#if (INCLUDE_RARP)
/* depth of calls to xn_rarp; used for reentrancy test   */
int  rarp_depth;
#endif
#if (INCLUDE_BOOTP)
/* depth of calls to xn_bootp; used for reentrancy test   */
int  bootp_depth;
#endif

/* default interface for xn_interface_mcast if -1 is passed as the   */
/* interface (the value is set by xn_interface_opt)                  */
int  default_mcast_iface;

/* initialization functions   */
P_INIT_FNCS registered_fncs = 0;

/* ********************************************************************   */
/* IP DATA                                                                */
/* ********************************************************************   */
word   ipsequence;                /* ip packet numbers start here  */
                                        /* and increment   */
dword  ip_ttl_val;                /* time-to-live for IP packets */
                                        /* modified by SNMP only   */
dword  ip_forwarding;             /* 1=can forward; 2=can't forward */
                                        /* can be modified by SNMP   */

/* ********************************************************************   */
/* SOCKET DATA                                                            */
/* ********************************************************************   */

/* global data returned by inet_ntoa                             */
/* NOTE: user must extract the data from ntoa_str before calling */
/*       inet_ntoa again                                         */
char  ntoa_str[20];

/* ********************************************************************   */
/* DNS                                                                    */
/* ********************************************************************   */

#if (INCLUDE_DNS)

/* h_table is the user host table. Names which have known IP addresses    */
/* can be added to this table using API calls. This will make the service */
/* of these domain names much faster.  This host table is the first place */
/* that gethostbyname() will look for names. The host_cache is the second */
/* place, and the name server is the third.                               */
struct  hostentext  h_table[CFG_MAX_HT_ENT];

/* host_cache is the internal host cache.                                  */
/* If caching is disabled, every time that gethostbyname()/gethostbyaddr() */
/* is called, it adds an entry to this cache and returns a pointer to the  */
/* cached entry.                                                           */
/* If caching is enabled, gethostbyname()/gethostbyaddr() will look for    */
/* entry in cache and return it if found.  If not found, it performs       */
/* DNS lookup and adds an entry to cache.  If free entry is not found,     */
/* the entry with the smallest ttl is used                                 */
struct  hostentext   host_cache[CFG_MAX_HC_ENT];

#if (!INCLUDE_DNS_CACHE)
/* host_cache[host_cache_index] is the current cached name entry. When    */
/* gethostbyname() and gethostbyaddr() finds a host, it will cache the    */
/* name at the index+1; xn_add_host_cache_entry also adds entries to      */
/* the host_cache                                                         */
int     host_cache_index;                    /* index to host cache */
#endif /* !INCLUDE_DNS_CACHE */

/* the server_ip_table is a list of IP addresses.  Both gethostbyname and   */
/* gethostbyaddr loop through this list looking for name servers.           */
/* addresses are in network byte order                                      */
dword  server_ip_table[CFG_MAX_DNS_SRV];  /* 32-bit IP addresses */

char  my_domain_name[CFG_DNS_NAME_LEN];
int   cnt_dns;    /* number of valid DNS servers */

#endif

/* ********************************************************************   */
/* OS DATA                                                                */
/* ********************************************************************   */

POS_LIST root_dcu;                          /* head of the free DCU list */
                                            /* Only used at startup   */
int  dcu_size_array[CFG_NUM_FREELISTS]; /* Table of sizes of DCUs */
                                              /* managed by root_dcu_array[]                                                 */
POS_LIST root_dcu_array[CFG_NUM_FREELISTS];/* head of the free DCU list */
                                           /* Used to manage free list by   */
                                           /* one list per dcu size         */
#if (INCLUDE_UDP || INCLUDE_RAW)
POS_LIST root_udp_port;         /* head of the free UDP port list */
#endif
#if (INCLUDE_TCP)
POS_LIST root_tcp_port;         /* head of the free TCP port list */
#endif

/* array of allocated port pointers   */
PANYPORT  alloced_ports[CFG_NUDPPORTS+CFG_NTCPPORTS];

/* Pools of memory that are threaded onto freelist by os_memory_init(). 
   they may be replaced by calling an allocator function instead of
   declaring them externally. The memory doesnt have to be contiguous 

   Note: Some architectures limit an array size (intel real mode for example)
   We may want to allocate > a segment's worth so to do so we allocate two
   arrays. More could be added if needed
*/

#if (MALLOC_PACKET_INIT)

PFBYTE packet_pool0;
PFBYTE packet_pool1;
PFBYTE packet_pool2;
PFBYTE packet_pool3;
PFBYTE packet_pool4;
PFBYTE packet_pool5;

#endif


#if (!MALLOC_PACKET_INIT)
/* DCU structures   */
EPACKET  tc_dcu_pool[CFG_NDCUS];
/* DATA AREA FOR DCUs   */
#if (CFG_NUM_PACKETS0)
#if (defined(MC68K))
#pragma minalign(4) /* align on 4 byte boundary */
#endif /* MC68K */
word  packet_pool0[CFG_NUM_PACKETS0][CFG_PACKET_SIZE0/2+PKT_GUARD_SIZE]; 
#endif

#if (CFG_NUM_PACKETS1)
#if (defined(MC68K))
#pragma minalign(4) /* align on 4 byte boundary */
#endif /* MC68K */
word  packet_pool1[CFG_NUM_PACKETS1][CFG_PACKET_SIZE1/2+PKT_GUARD_SIZE]; 
#endif

#if (CFG_NUM_PACKETS2)
#if (defined(MC68K))
#pragma minalign(4) /* align on 4 byte boundary */
#endif /* MC68K */
word  packet_pool2[CFG_NUM_PACKETS2][CFG_PACKET_SIZE2/2+PKT_GUARD_SIZE]; 
#endif

#if (CFG_NUM_PACKETS3)
#if (defined(MC68K))
#pragma minalign(4) /* align on 4 byte boundary */
#endif /* MC68K */
word  packet_pool3[CFG_NUM_PACKETS3][CFG_PACKET_SIZE3/2+PKT_GUARD_SIZE]; 
#endif

#if (CFG_NUM_PACKETS4)
#if (defined(MC68K))
#pragma minalign(4) /* align on 4 byte boundary */
#endif /* MC68K */
word  packet_pool4[CFG_NUM_PACKETS4][CFG_PACKET_SIZE4/2+PKT_GUARD_SIZE]; 
#endif

#if (CFG_NUM_PACKETS5)
#if (defined(MC68K))
#pragma minalign(4) /* align on 4 byte boundary */
#endif /* MC68K */
word  packet_pool5[CFG_NUM_PACKETS5][CFG_PACKET_SIZE5/2+PKT_GUARD_SIZE]; 
#endif

#endif /* if !MALLOC_PACKET_INIT */

/* pointers to DCUs and packets   */
EPACKET  *dcu_pool_ptr;
#if (MALLOC_PACKET_INIT)
    /* total number of packets to allocate (most of these will be attached    */
    /* to DCUs); initialized to CFG_NPACKETS but you should change this value */
    /* before calling xn_rtip_init in order to allocate a different           */
    /* number of packets                                                      */

    /* total number of DCUs to allocate;                            */
    /* initialized to CFG_NDCUS but you should change this value    */
    /* before calling xn_rtip_init in order to allocate a different */
    /* number of DCUs                                               */
    int  total_ndcus = CFG_NDCUS;
#endif /* MALLOC_PACKET_INIT */

/* total number of packets and dcus allocated   */
int  ndcus_alloced;

#if (INCLUDE_UDP || INCLUDE_RAW)
    UDPPORT  tc_udpp_pool[CFG_NUDPPORTS];   /* UDP Ports */
#endif /* INCLUDE_UDP */
#if (INCLUDE_TCP)
    TCPPORT  tc_tcpp_pool[CFG_NTCPPORTS];   /* TCP ports */
#endif /* INCLUDE_TCP */

int  lowest_free_packets;     /* lowest number of free packet ever */
int  current_free_packets;    /* lowest number of free packets now */

/* If this value is one or more the device layer ks_invoke_input() accepts   */
/* UDP broadcasts. Otherwise it throws them away. Each port that wishes      */
/* to receive UDP broadcasts increments this variable and decrements         */
/* it when it no longer wants them                                           */
int  allow_udp_broadcasts;

#if (INCLUDE_TRK_PKTS)
#if (!MALLOC_PACKET_INIT)
    BOOLEAN  dcu_table[CFG_NDCUS];
#endif /* MALLOC_PACKET_INIT */
    BOOLEAN  *dcu_table_ptr;
    int  num_dropped;
    int  frag_tbl;
    int  udp_exch;
    int  out_wind;
    int  in_wind;
    int  ip_exch;
    int  ping_exch;
    int  input_list;
    int  output_list;
    int  free_list;
    int  arp_cache;
    int  rs232_info;
#endif /* INCLUDE_TRK_PKTS */


#if (!defined(_UCOS) && !defined(EBSMC860EXCLUDEOSINT))
	/* ********************************************************************   */
	/* OSINT DATA                                                             */
	/* ********************************************************************   */
	/* When interrupt N (n = 0-KS_NUM_INTS) comes through we will call
	    rtip_isr_strategy[N](rtip_args[N]);
	*/
	#if (INCLUDE_TASK_ISRS)
		/* If doing the strategy from task level we leave the option to      */
		/* call a routine from the interrupt which may have to mask off      */
		/* interrupts or do some early processing (this will usually be null */
		RTIPINTFN_POINTER rtip_isr_interrupt[KS_NUM_INTS];
		PIFACE  rtip_irq_iface[KS_NUM_INTS];
	#endif

	RTIPINTFN_POINTER rtip_isr_strategy[KS_NUM_INTS];
	int  rtip_args[KS_NUM_INTS];
#endif

/* depth of currents calls to interrupt service   */
int  in_irq;

#if (INCLUDE_MODEM)
/* ********************************************************************   */
/* MODEM                                                                  */
/* ********************************************************************   */

#ifdef NDS_UNUSED_CODE
/* default script used to dial a modem where login is required   */
struct al_command  default_script_login[] = 
{
    {AL_PRINT,      "AL: Logging in . . .",    0},
    {AL_SEND,       "ATM1L1",                  0},      /* setup string goes here */
    {AL_WAIT,       "OK",                      5},
    {AL_BRKERR,     "error1",                  0},
    {AL_SEND,       "ATDT5555555",             0},      /* phone number goes here */
    {AL_WAITLIST,   "CONNECT",                 60},
    {AL_WAITLIST,   "BUSY",                    0},
    {AL_BRKFND,     "error5",                  0},
    {AL_WAITLIST,   "NO DIAL",                 0},
    {AL_BRKFND,     "error6",                  0},
    {AL_BRKERR,     "error4",                  0},
    {AL_WAITLIST,   "ogin:",                   40},
    {AL_WAITLIST,   "sername:",                0},
    {AL_BRKERR,     "error2",                  0},
    {AL_SEND,       "johndoe",                 0},      /* username goes here */
    {AL_WAIT,       "ssword",                  10},
    {AL_BRKERR,     "error3",                  0},
    {AL_SEND,       "xxx",                     0},      /* password goes here */
    {AL_END,        "",                        0},
    {AL_LABEL,      "error1",                  0},
    {AL_PRINT,      "AL: Modem not responding",0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error2",                  0},
    {AL_PRINT,      "AL: Login failed.",       0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error3",                  0},
    {AL_PRINT,      "AL: No passwd prompt",    0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error4",                  0},
    {AL_PRINT,      "AL: Not connecting",      0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error5",                  0},
    {AL_PRINT,      "AL: Busy",                0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error6",                  0},
    {AL_PRINT,      "AL: NO DIAL TONE",        0},
    {AL_ENDERR,     "",                        0},
};

/* Pointer to structure; this is done this way due to avoid some compilers   */
/* giving you an error if you extern an array without its size               */
struct al_command  *default_script_login_ptr = default_script_login;

/* default script used to dial a modem with no login required   */
struct al_command  default_script[] = 
{
    {AL_PRINT,      "AL: Logging in . . .",    0},
    {AL_SEND,       "ATM1L1",                  0},      /* setup string goes here */
    {AL_WAIT,       "OK",                      5},
    {AL_BRKERR,     "error1",                  0},
    {AL_SEND,       "ATDT5555555",             0},      /* phone number goes here */
    {AL_WAITLIST,   "CONNECT",                 60},
    {AL_WAITLIST,   "BUSY",                    0},
    {AL_BRKFND,     "error3",                  0},
    {AL_WAITLIST,   "NO DIAL",                 0},
    {AL_BRKFND,     "error4",                  0},
    {AL_BRKERR,     "error2",                  0},
    {AL_END,        "",                        0},
    {AL_LABEL,      "error1",                  0},
    {AL_PRINT,      "AL: Modem not responding",0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error2",                  0},
    {AL_PRINT,      "AL: Modem not connected", 0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error3",                  0},
    {AL_PRINT,      "AL: Busy",                0},
    {AL_ENDERR,     "",                        0},
    {AL_LABEL,      "error4",                  0},
    {AL_PRINT,      "AL: NO DIAL TONE",        0},
    {AL_ENDERR,     "",                        0},
};

/* Pointer to structure; this is done this way due to avoid some compilers   */
/* giving you an error if you extern an array without its size               */
struct al_command  *default_script_ptr = default_script;
#endif /* NDS_UNUSED_CODE */
#endif      /* INCLUDE_MODEM */

/* ********************************************************************   */
/* OS PORT DATA                                                           */
/* ********************************************************************   */

#ifdef NDS_UNUSED_CODE
/* used to pass task number to tasks spawned   */
int  static_iface_no = 0;
int  static_interrupt_no = 0;
#endif /* NDS_UNUSED_CODE */

/* Kernel independent  declaration of semaphores and signals.
   The types are defined in os_port.h */
KS_RTIPSIG ifsig[CFG_NIFACES][NUM_SIG_PER_IFACE];
KS_RTIPSIG portsig[CFG_NUDPPORTS+CFG_NTCPPORTS][NUM_SIG_PER_PORT];

#if (defined(PEGRTIP))

#ifdef __cplusplus
extern "C" {
#endif

BOOLEAN hand_kb_to_peg = FALSE;
BOOLEAN hand_timer_to_peg = FALSE;

KS_RTIPSIG ks_peg_sig[NUM_PEG_EVENTS];
KS_RTIPSEM ks_peg_sem[NUM_PEG_SEM];
#ifdef __cplusplus
}
#endif
#endif




KS_RTIPSEM ifsem[CFG_NIFACES];
KS_RTIPSEM criticalsem;
KS_RTIPSEM tcpsem;
KS_RTIPSEM udpsem;
KS_RTIPSEM tablesem;
#if (INCLUDE_MFS)
KS_RTIPSEM memfilesem;
#endif


/* ********************************************************************   */
/* RS232 DATA                                                             */
/* ********************************************************************   */

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY)
    RS232_IF_INFO  rs232_if_info_arry[CFG_NUM_RS232];
#endif

/* ********************************************************************   */
/* TCP                                                                    */
/* ********************************************************************   */

#if (INCLUDE_TCP)
/* TCP LISTS which include:                                               */
/* offset LISTEN_LIST: Head of list of listener TCP ports                 */
/* offset SOCKET_LIST: Head of list of allocated but not active TCP ports */
/* offset ACTIVE_LIST: Head of list of active TCP ports                   */
/* offset MASTER_LIST: Head of list of master sockets that had a problem  */
/*                     (probably allocating a new socket) during          */
/*                     tcp_interpret; i.e. a SYNC came in and there       */
/*                     was room in the backlog but listen() failed        */
POS_LIST root_tcp_lists[NUM_TCP_LISTS];   

word  tcp_port_number;     /* port number to use for new sockets */
dword  ka_interval;        /* interval to start sending keepalives */
                                 /* if do not hear from remote host   */
BOOLEAN  ka_send_garbage;  /* if set, keepalive will send a garbage */
                                 /* byte   */
word  default_tcp_options; /* default options when allocating a */
                                 /* TCP socket   */
#if (INCLUDE_TCP_OUT_OF_ORDER)
BOOLEAN  free_ooo_lists;   /* flag for alloc_packet to tell */
                                 /* timeout routine to free all out of   */
                                 /* order packet                         */
#endif
#if (INCLUDE_TCP_PORT_CACHE)
PTCPPORT  cached_tcp_port; /* This value stores the last port */
                                /* we found in tcp_interpret.   */
#endif


#if (CFG_NUM_OOO_QUE != -1)
int  num_ooo_que;          /* number of DCUs on the out of order list */
#endif
#endif      /* INCLUDE_TCP */

/* ********************************************************************   */
/* UDP                                                                    */
/* ********************************************************************   */
#if (INCLUDE_UDP)
/* list of heads of UDP socket lists where:                               */
/* offset ACTIVE_LIST: Head of list of active UDP ports                   */
/* offset SOCKET_LIST: Head of list of allocated but not active UDP ports */
POS_LIST root_udp_lists[NUM_UDP_LISTS];   

word  udp_port_number;    /* port number used by socket to assign */
                                /* unique port numbers to sockets   */
#if (INCLUDE_UDP_PORT_CACHE)
PUDPPORT  cached_udp_port; /* This value stores the last port */
                                /* we found in udp_interpret.        */
                                /* We only save it if port number is */
                                /* unique                            */
#endif
#endif      /* INCLUDE_UDP */

#if (INCLUDE_UDP || INCLUDE_RAW)
word  default_udp_options;     /* default options when allocating a */
                                     /* UDP socket   */
#endif

#if (INCLUDE_RAW)
/* ********************************************************************   */
/* RAW                                                                    */
/* ********************************************************************   */
/* list of heads of TCP socket lists where:                               */
/* offset ACTIVE_LIST: Head of list of active UDP ports                   */
/* offset SOCKET_LIST: Head of list of allocated but not active UDP ports */
POS_LIST root_raw_lists[NUM_UDP_LISTS];   
#endif


/* ********************************************************************   */
/* ARP                                                                    */
/* ********************************************************************   */
dword  arpc_res_tmeout;

/* ********************************************************************   */
/* PACKET DRIVER                                                          */
/* ********************************************************************   */
#if (INCLUDE_PKT)
word packet_vector;                       /* non-zero if we found it */
word ip_handle;
word arp_handle;
word rarp_handle;

byte iptype[2];
byte arptype[2];
byte rarptype[2];

/* Unknown bugs in the WD packet driver cause the driver to stall if there is   */
/* too much traffic. We delay 1000 microseconds before each write to fix this   */
/* pressing the '-' key in the demo reduces this by 100. pressing '+'           */
/* increases it by 100.                                                         */
word  packet_delay;

/* set class to ETHERNET   */
word  packet_class;

/* Pointer to the interface structure. We look at this inside interrupt service   */
PIFACE pktpi;
#endif

/* ********************************************************************   */
/* TCDEVTBL                                                               */
/* ********************************************************************   */

/* size of device table; setup at initialization   */
int  total_devices;

#if (INCLUDE_LOOP)
/* ********************************************************************   */
/* LOOP                                                                   */
/* ********************************************************************   */
PIFACE         loop_pi;
unsigned long  loop_packets_in;
unsigned long  loop_packets_out;
unsigned long  loop_bytes_in;
unsigned long  loop_bytes_out;
unsigned long  loop_errors_in;
unsigned long  loop_errors_out;
#endif                                                                                                                                                                                                                                                     

/* ********************************************************************   */
/* DRIVERS (IFED, SMC91C9X, 3C509, 3C589, EEPRO 595                       */
/* ********************************************************************   */

#if (INCLUDE_ED)
/* apps sets these values to set board info before calling    */
/* xn_interface_open; if not set, default values used         */
word  ed_io_address;
int   ed_irq_val;
word  ed_mem_address;
#endif /* INCLUDE_ED */

#if (INCLUDE_NE2000)
NE2000_SOFTC  ne2000softc[CFG_NUM_NE2000];
#endif

#if (INCLUDE_ED)
    ED_SOFTC  softc[CFG_NUM_ED];
#endif

#if (INCLUDE_SMC91C9X)
    _91_PARMS  _91parms[CFG_NUM_SMCX];
#endif

#if (INCLUDE_3C509)
    EL3_SOFTC  elssoftc[CFG_NUM_3C];
#endif

#if (INCLUDE_CS89X0)
    CS89X0_SOFTC  cs89x0ssoftc[CFG_NUM_CS89X0];
#endif

#if (INCLUDE_3C589)
    EL3_SOFTC  el89ssoftc[CFG_NUM_3C];
#endif

#if (INCLUDE_EEPRO)
    EEPRO_LOCAL  eepro_device[CFG_NUM_EEPRO];
    int  jiffies;
#endif

#if (INCLUDE_XIRCOM)
    XIRCOM_SOFTC  xircomssoftc[CFG_NUM_XIRCOM];
#endif



/* ********************************************************************   */
/* FRAGMENT.C                                                             */
/* ********************************************************************   */

#if (INCLUDE_FRAG)
IP_FRAGLIST  frag_table[CFG_MAXFRAGS];
/* dword max_frag_size replaced by IFACE_IP.max_reasm_size */ 
#endif


/* ********************************************************************   */
/* TOOLS.C                                                                */
/* ********************************************************************   */


/* ********************************************************************   */
/* DEBUG data                                                             */
/* ********************************************************************   */
#if (!USE_DB_L0)
    word     say_port = SAY_COMM_PORT;
    int      write_to_file;
    BOOLEAN  say_init_done = FALSE;

    BOOLEAN  print_debug_log;
#    if (LOG_FILE && DO_FILE)
        FILE    *say_fp = 0;
#    endif

    /* Select COMM portBase   */
    unsigned  sayportBase;   /* I/O address for COM */

#endif


/* ********************************************************************   */
/* OSPORT.C                                                               */
/* ********************************************************************   */

/* set when RTIP has been initialized by xn_rtip_init   */
BOOLEAN  rtip_initialized = FALSE;

/* set when resources initialized by xn_rtip_init (by RTIP) or by   */
/* pc_kernel_init (by ERTFS);                                       */
/* possible values are INIT_NOT_DONE, INIT_IN_PROG and INIT_DONE    */
int  resource_initialized = INIT_NOT_DONE;


/* ********************************************************************   */
/* POLLOS.C                                                               */
/* ********************************************************************   */
#if (INCLUDE_RIP)
/* ********************************************************************   */
/* RIP                                                                    */
/* ********************************************************************   */
byte rip_buffer[RIP_MAX_PKTLEN] = {0};
byte rip_version_running = 0;
int  rip_udp_socket = -1;
int  rip_secs_to_update = 5;
int  rip_update_flag = 0;
#endif /* INCLUDE_RIP */

/* ********************************************************************   */
/* TASK                                                                   */
/* ********************************************************************   */
/* Head of running timer chain.
 * The list of running timers is sorted in increasing order of expiration;
 * i.e., the first timer to expire is always at the head of the list.
 */
PTIMER ebs_timers;

dword  timer_freq; /* frequency timer task should run; set to CFG_TIMER_FREQ */
                         /* if there are any TCP sockets or 1 sec if no TCP sockets   */
                         /* are allocated                                             */
                         /* UNITS: msecs                                              */

/* the following data needs to be global for POLLOS only since the   */
/* POLLOS version of tc_timer_main is called every interval versus   */
/* looping forever while sleeping every loop                         */
#if (INCLUDE_MEASURE_PERFORMANCE)
/* ********************************************************************   */
/* MEASURE PERFORMANCE PERFORMANCE                                        */
/* ********************************************************************   */
BOOLEAN do_sock_arp_cache = FALSE;
BOOLEAN do_sock_udp_cache = FALSE;
BOOLEAN do_sock_tcp_cache = FALSE;
#endif

#if (INCLUDE_VFS)
/* ********************************************************************   */
/* MEMORY FILE SYSTEM                                                     */
/* ********************************************************************   */
/* API structures. These are initialized with pointers to file system 
   specific api functions */
#if (defined(INCLUDE_ERTFS))
    VFILEAPI vfrtfs_api;
#elif (defined(INCLUDE_DOS_FS))
    VFILEAPI vfdos_api;
#elif (defined(INCLUDE_RTFILES))
    VFILEAPI vfrtfi_api;
#endif
#if (defined(INCLUDE_NFS_CLI))
    VFILEAPI vfnc_api;
#endif  


#if (INCLUDE_MFS)
/* Array handed to bcore() for use by the bget and brel memory allocator
   pair. Only used if dynamic allocation of core for file data. */
#if (INCLUDE_DYNAMIC)
#if (INCLUDE_BGET)
char  __ebs_core1[CFG_MFCORESIZE];
#endif
#endif

VFILEAPI mfs_api = {0};
PMFSYSTEM pmfsys;

#if (INCLUDE_FILES)
    /* Core to hold dirent structures   */
MFDIRENT  __mf_dirent_core[CFG_MF_NDIRENTS];
#if (INCLUDE_MTPOINTS)
    /* Core to hold vnode structures (mount points)   */
MFVNODE   __mf_vnode_core[CFG_MF_NVNODES];
    /* Core to hold vfile structures (files)   */
MFVFILE   __mf_vfile_core[CFG_MF_NVFILES];
#endif
#endif

MFSYSTEM  __mf_system;
#if (INCLUDE_FILES || INCLUDE_DYNAMIC)
MFPARMS   __mf_parms;
#endif
#endif  /* INCLUDE_MFS */

PVFILEAPI vf_api;
#endif      /* INCLUDE_VFS */



int task_errno[NO_OF_TASKS]; /* current errno value for each uC/OS task */



/* ********************************************************************   */
/* TERMINAL                                                               */
/* ********************************************************************   */
#ifdef NDS_UNUSED_CODE
BOOLEAN  terminal_is_open;
#endif /* NDS_UNUSED_CODE */
#if (CONSOLE_DEVICE==CONDEV_TELNET)     /* - telnet server */
PTELNET_CONTEXT telnet_console_context;
#endif


