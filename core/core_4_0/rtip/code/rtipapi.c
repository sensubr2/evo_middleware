/*                                                                      */
/* RTIPAPI.C - API functions                                            */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*                                                                      */
/*  Module description:                                                 */
/*  This module provides the application prgrammers interface layer     */
/*  for the udp/tcp implementation.                                     */
/*                                                                      */
/*  Functions in this module                                            */
/* xn_rtip_init         - Initialize the tcpip run time environment     */
/* xn_rtip_exit         - Perform cleanup before exiting                */
/* xn_rarp              - Determine the local IP address using RARP     */
/* xn_bootp             - Determine the local IP address using BOOTP    */
/* xn_ping()            - "PING" a host and wait for it to reply        */
/* xn_set_ip            - Set the ports IP address                         */
/* xn_abort             - Abort a connection                               */
/* xn_pkt_data_max      - Returns the size of the data area in a           */
/*                        message packet                                   */
/* xn_pkt_data_size     - Returns the amount of valid data in a received   */
/*                        message packet                                   */
/* xn_pkt_data_pointer  - Returns a pointer to the first byte of the data  */
/*                        area of a message packet                         */
/* xn_pkt_recv          - wait for the system to deliver a message packet  */
/*                        from a port.                                     */
/* xn_pkt_send          - send a message packet through a port.            */
/* xn_attach            - Opens an interface for PPP, SLIP or CSLIP        */
/* xn_interface_open    - Opens an interface for LOOKBACK or ETHERNET      */
/* xn_pkt_alloc         - Allocate a DCU                                   */
/* xn_pkt_free          - Frees a DCU                                      */
/* xn_ip_set_options    - Set IP options                                   */
/* xn_arp_send          - Sends a gratuitous arp                           */


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"
#include "rtip.h"
#include "os.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#include "socket.h"
#include "inlines.h"


#if (INCLUDE_VFS)
    #include "vfile.h"
#endif
#if (INCLUDE_MODEM)
    #include "uart.h"
#endif
#if(INCLUDE_RIP)
    #include "rip.h"
#endif
#if (defined(INCLUDE_DHCP_CLI))
    #include "dhcp.h"
#endif
#if (defined(INCLUDE_DHCP_SRV))
    #include "dhcps.h"
#endif
#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
    #include "ftpsrv.h"
#endif
#if (defined(INCLUDE_TELNET_SRV))
    #include "telnet.h"
#endif

/* ********************************************************************   */
#ifdef NDS_UNUSED_CODE
#define TEST_MODEM  0   /* set to 1 if using direct modem to modem connection */
#endif /* NDS_UNUSED_CODE */


/* ********************************************************************   */
/* EXTERNAL DECLARATIONS                                                  */

#if (INCLUDE_ARP)
    extern ARPCACHE  tc_arpcache[CFG_ARPCLEN];        /* arp cache */
#endif
extern dword  arpc_res_tmeout;
extern dword  ip_forwarding;
extern EDEVTABLE  *devices_ptr;
#if (INCLUDE_FRAG)
    extern IP_FRAGLIST  frag_table[CFG_MAXFRAGS];
#endif
extern int  total_devices;
extern int  default_mcast_iface;
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY)
    extern RS232_IF_INFO  rs232_if_info_arry[CFG_NUM_RS232];
#endif

#if (INCLUDE_ED || INCLUDE_SMC91C9X || INCLUDE_DE4X5 || INCLUDE_NE2000)
#if (INCLUDE_ED)
    extern ED_SOFTC  softc[CFG_NUM_ED];
#endif
#if (INCLUDE_NE2000)
    extern NE2000_SOFTC  ne2000softc[CFG_NUM_NE2000];
#endif
#if (INCLUDE_SMC91C9X)
    extern _91_PARMS  _91parms[CFG_NUM_SMCX];
#endif

#if (INCLUDE_3C509)
    extern EL3_SOFTC  elssoftc[CFG_NUM_3C];
#endif
#if (INCLUDE_DE4X5)
    extern struct de4x5_private  de4x5_priv[CFG_NUM_DE4X5];
#endif
#endif /* (INCLUDE_ED || INCLUDE_SMC91C9X || INCLUDE_DE4X5 || INCLUDE_NE2000) */

extern dword  timer_freq;
extern dword  ip_ttl_val;
extern dword  ka_interval;

extern POS_LIST root_dcu;
extern POS_LIST root_dcu_array[CFG_NUM_FREELISTS];
extern int  dcu_size_array[CFG_NUM_FREELISTS];
extern int  lowest_free_packets;
extern int  current_free_packets;
#ifdef NDS_UNUSED_CODE
extern int  static_iface_no;
extern int  static_interrupt_no;
#endif /* NDS_UNUSED_CODE */
extern int  allow_udp_broadcasts;

#if (INCLUDE_TCP)
    extern POS_LIST root_tcp_port;
    extern POS_LIST root_tcp_lists[NUM_TCP_LISTS];   
    extern word  tcp_port_number;
    extern word  default_tcp_options;
#if (INCLUDE_TCP_OUT_OF_ORDER)
    extern BOOLEAN  free_ooo_lists;
#endif
#if (INCLUDE_TCP_PORT_CACHE)
    extern PTCPPORT  cached_tcp_port;
#endif

#if (CFG_NUM_OOO_QUE != -1)
    extern int  num_ooo_que;      
#endif
#endif      /* INCLUDE_TCP */
#if (INCLUDE_UDP)
    extern POS_LIST root_udp_lists[NUM_UDP_LISTS];   
    extern word  udp_port_number;
#if (INCLUDE_UDP_PORT_CACHE)
extern PUDPPORT  cached_udp_port;
#endif
#endif
#if (INCLUDE_UDP || INCLUDE_RAW)
    extern POS_LIST root_udp_port;
    extern word  default_udp_options;
#endif
#if (INCLUDE_RAW)
    extern POS_LIST root_raw_lists[NUM_UDP_LISTS];   
#endif
#if (INCLUDE_PKT)
    extern word packet_vector;
    extern word ip_handle;
    extern word arp_handle;
    extern word rarp_handle;
    extern word  packet_delay;
    extern word  packet_class;
    extern PIFACE pktpi;
    extern byte iptype[2];
    extern byte arptype[2];
    extern byte rarptype[2];
#endif
#if (INCLUDE_LOOP)
    extern PIFACE         loop_pi;
    extern unsigned long  loop_packets_in;
    extern unsigned long  loop_packets_out;
    extern unsigned long  loop_bytes_in;
    extern unsigned long  loop_bytes_out;
    extern unsigned long  loop_errors_in;
    extern unsigned long  loop_errors_out;
#endif
#if (!USE_DB_L0)
    extern word  say_port;
    extern BOOLEAN  say_init_done;
    extern BOOLEAN  print_debug_log;
#endif

#if (INCLUDE_RARP)
extern int  rarp_depth;
#endif
#if (INCLUDE_BOOTP)
extern int  bootp_depth;
extern const byte  bootp_VM_RFC1048[5];
#endif
#if (INCLUDE_MODEM)
#ifdef NDS_UNUSED_CODE
    extern struct al_command  *default_script_ptr;
    extern struct al_command  *default_script_login_ptr;
#endif /* NDS_UNUSED_CODE */
#endif
extern PTIMER ebs_timers;

#if (INCLUDE_MODEM)
    extern const char  *modem_off_line;
    extern const char  *modem_ath0;
    extern const char  *modem_ok;
#endif
extern P_INIT_FNCS registered_fncs;

#if (INCLUDE_ERRNO_STR)
extern const ERRNO_STRINGS  *error_strings_ptr;
#endif

extern PFCCHAR bad_errno_string;
extern int  in_irq;

/* ********************************************************************   */
/* LOCAL FUNCTIONS                                                        */
int     rtip_init(BOOLEAN restart);
void    init_data(void);
void    initrawdatabuf(PRS232_IF_INFO pif_info);
#if (INCLUDE_IPV4 && INCLUDE_PING)
DCU     do_ping(PANYPORT port, int sequence, int len, int ttl, PFBYTE host, unsigned int wait_count);
#endif
#if (INCLUDE_MODEM)
int     send_modem_command(PFCCHAR str, PIFACE pi);
int     wait_modem_response(PFCCHAR str, word timeout, PRS232_IF_INFO pif_info);
int     wait_modem_response_list(PAL_COMMAND waitlist, word timeout, PRS232_IF_INFO pif_info);
#endif
void    abort_all_sockets(BOOLEAN tcp_send_reset);


/* ********************************************************************      */
/* xn_rtip_init() -  Initialize TCP/IP runtime environment                   */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_rtip_init()                                                      */
/*                                                                           */
/* Description:                                                              */
/*   Performs the following:                                                 */
/*     Allocates memory for the system                                       */
/*     Creates signals semaphores and tasks required by the system           */
/*     Initializes RTIP data                                                 */
/*                                                                           */
/*   NOTE: call xn_rtip_restart if RTIP needs to be initialized again        */
/*   after xn_rtip_init has already been called.                             */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   Zero is returned on success. Otherwise -1                               */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_rtip_init(void)                                         /*__fn__*/
{
    /* if already initialized, do nothing; this is not considered an   */
    /* error                                                           */
    if (rtip_initialized)
        return(0);

    rtip_initialized = TRUE;

    /* initialize global data   */
    return(rtip_init(FALSE));
}

#ifdef NDS_UNUSED_CODE
/* ********************************************************************     */
/* xn_rtip_restart() -  Restarts RTIP                                       */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_rtip_restart()                                                  */
/*                                                                          */
/* Description:                                                             */
/*   Performs the following:                                                */
/*     Allocates memory for the system                                      */
/*     Creates signals semaphores and tasks required by the system          */
/*     Initializes RTIP data                                                */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   Zero is returned on success. Otherwise -1                              */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */

int xn_rtip_restart(void)                                           /*__fn__*/
{
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));

    return(rtip_init(TRUE));
}
#endif /* NDS_UNUSED_CODE */

/* ********************************************************************   */
/* INITIALIZE ADD-ONS                                                     */
/* ********************************************************************   */
/* register_add_ons() - register initialization routines                  */
/*                                                                        */
/*   Registers initialization routines so the various add-ons             */
/*   will be initialized by xn_rtip_init() and xn_rtip_reset();           */
/*   this needs to be called before xn_rtip_init()                        */
/*                                                                        */
void register_add_ons(void)
{
#if (defined(INCLUDE_SNMP))
    XN_REGISTER_SNMP()
#endif      /* end of if SNMP */

#if (defined(INCLUDE_DHCP_CLI))
    XN_REGISTER_DHCP_CLI()
#endif

#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
    XN_REGISTER_FTP_SRV()
#endif

#if (defined(INCLUDE_WEB))
    XN_REGISTER_WEB_SRV()
#endif

#if (defined(INCLUDE_TELNET_SRV))
    XN_REGISTER_TELNET_SRV()
#endif
}

/* ********************************************************************     */
/* rtip_init() -  Initialize TCP/IP runtime environment                     */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_rtip_init()                                                     */
/*                                                                          */
/* Description:                                                             */
/*   Performs the following:                                                */
/*     Allocates memory for the system                                      */
/*     Creates signals semaphores and tasks required by the system          */
/*     Initializes RTIP data                                                */
/*                                                                          */
/* Returns:                                                                 */
/*   Zero is returned on success. Otherwise -1                              */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

int rtip_init(BOOLEAN restart)                                   /*__fn__*/
{
    /* register add-ons   */
    register_add_ons();

    /* initialize global data   */
    init_data();

    /* MEMORY INITIALIZATION - initialze routing table, interface structure,   */
    /* create pools (put element of array into linked list) etc                */
    os_memory_init();

    /* RESOURCE INITIALIZAION - spawn tasks, create semaphores and signals   */
    if (!restart)
    {
        if (!ks_resource_init())
        {
            DEBUG_ERROR("ERROR(RTIP): xn_rtip_init() - resource initialization failed",
                NOVAR, 0, 0);
            return(set_errno(ERSCINITFAIL));
        }
    }

#if (INCLUDE_DNS)
    init_dns();
#endif

#if (INCLUDE_VFS)
    /* **********************************************************    */
    vf_init();  /* NOTE: uses semaphore */
#endif

    return(0);
}

/* ********************************************************************      */
/* init_data() - initialize all RTIP data                                    */
/*                                                                           */
/*   Initializes all RTIP data.  Called by xn_rtip_init and xn_rtip_restart. */
/*                                                                           */
/*   NOTE: this routine is called before resources are initialized so        */
/*         it cannot use any resources (semaphores, signals etc)             */
/*                                                                           */
/*   Returns nothing                                                         */
/*                                                                           */
void init_data(void)        /*__fn__*/
{
int i;
P_INIT_FNCS p_init_fnc;

    /* **********************************************************    */
#if (INCLUDE_RARP)
    rarp_depth = 0;
#endif
#if (INCLUDE_BOOTP)
    bootp_depth = 0;
#endif

    /* **********************************************************    */
    /* IP DATA                                                       */
    ipsequence = 1;             /*  ip packet numbers start here  */
                                /*  and increment   */
    ip_ttl_val = CFG_IP_TTL;    /*  time-to-live for IP packets */

#if (INCLUDE_ROUTER)
    ip_forwarding = 1;      /* enable */
#else
    ip_forwarding = 2;      /* disable */
#endif

    /* **********************************************************    */
    /* Input ethernet Packet filtering                               */
    allow_udp_broadcasts = 1;

    /* **********************************************************    */
    /* ROUTING TABLE                                                 */
    rt_init();

    /* **********************************************************    */
    /* RIP                                                           */
#if (INCLUDE_RIP)
    _rip_init_data();
#endif

    /* **********************************************************    */
    /* OS DATA                                                       */
    root_dcu      = 0;  
    for (i = 0; i < CFG_NUM_FREELISTS; i++)
    {
        root_dcu_array[i] = 0;
        dcu_size_array[i] = 0;

    }
#if (INCLUDE_UDP)
    root_udp_port = 0;
#if (INCLUDE_UDP_PORT_CACHE)
    cached_udp_port = 0;
#endif

#endif
#if (INCLUDE_TCP)
    root_tcp_port = 0;
#if (INCLUDE_TCP_PORT_CACHE)
    cached_tcp_port = 0;
#endif

#endif

    lowest_free_packets = 0;
    current_free_packets = 0;

#ifdef NDS_UNUSED_CODE
    /* **********************************************************    */
    /* OS PORT DATA                                                  */
    static_iface_no = 0;
    static_interrupt_no = 0;
#endif /* NDS_UNUSED_CODE */

    /* **********************************************************    */
    /* OS INT DATA                                                   */
    in_irq = 0;

    /* **********************************************************    */
    /* TASK                                                          */
    /* **********************************************************    */
    /* TCP                                                           */
#if (INCLUDE_TCP)
    for (i=0; i < NUM_TCP_LISTS; i++)
        root_tcp_lists[i] = (POS_LIST)0;

    tcp_port_number = 0;
    ka_interval = CFG_KA_INTERVAL;
    default_tcp_options = IO_BLOCK_OPT | SO_NAGLE | SO_DELAYED_ACK;
                                        /* default is:                      */
                                        /*    - blocking mode               */
                                        /*    - keepalive disabled          */
                                        /*    - not linger on close         */
                                        /*    - read and write not shutdown */
                                        /*    - TCP copy mode               */
                                        /*    - do not reuse while TWAIT    */
                                        /*    - NAGLE algorithm enabled     */
                                        /*    - delayed ack enabled         */
                                        /*    - not streaming mode          */
#if (!INCLUDE_TCP_COPY)
    default_tcp_options |= SO_TCP_NO_COPY;
#endif          /* !INCLUDE_TCP_COPY */

#if (INCLUDE_TCP_OUT_OF_ORDER)
    free_ooo_lists = FALSE;
#endif
#if (CFG_NUM_OOO_QUE != -1)
    num_ooo_que = 0;     /* number of DCUs on the out of order list */
#endif
#endif      /* INCLUDE_TCP */

    /* **********************************************************    */
#if (INCLUDE_UDP)
    /* UDP    */
    for (i=0; i < NUM_UDP_LISTS; i++)
    {
        root_udp_lists[i] = (POS_LIST)0;
#if (INCLUDE_RAW)
        root_raw_lists[i] = (POS_LIST)0;
#endif
    }
    udp_port_number = 0;
#endif

#if (INCLUDE_UDP || INCLUDE_RAW)
    default_udp_options = IO_BLOCK_OPT | SO_UDPCKSUM_OUT | SO_UDPCKSUM_IN |
                          SO_MCAST_LOOP;
#endif

    /* **********************************************************    */
    /* ARP                                                           */
    arpc_res_tmeout = ARPC_RES_TIMEOUT;

#if (INCLUDE_PKT)
    /* **********************************************************    */
    /* PACKET                                                        */
    packet_vector = 0;
    ip_handle = 0xffff;
    arp_handle = 0xffff;
    rarp_handle = 0xffff;

    iptype[0] = 8;
    iptype[1] = 0;
    arptype[0] = 8;
    arptype[1] = 6;
    rarptype[0] = 0x80;
    rarptype[1] = 0x35;

    packet_delay = 1000;
    packet_class = 1;
    pktpi = 0;
#endif

#if (INCLUDE_LOOP)
    /* **********************************************************    */
    /* LOOP                                                          */
    loop_pi = 0;
    loop_packets_in = 0L;
    loop_packets_out = 0L;
    loop_bytes_in = 0L;
    loop_bytes_out = 0L;
    loop_errors_in = 0L;
    loop_errors_out = 0L;
#endif

#if (!USE_DB_L0)
    /* **********************************************************    */
    /* DEBUG                                                         */
    say_port = SAY_COMM_PORT;
    say_init_done = FALSE;

    print_debug_log = FALSE;
#endif

    /* **********************************************************    */
    /* POLLOS.C                                                      */
    /* **********************************************************    */
    tc_memset((PFBYTE)ifaces, 0, sizeof(IFACE)*CFG_NIFACES);

    /* count number of entries in device table - total_devices is kept    */
    /* globally                                                           */
    for (total_devices = 0; ; total_devices++)
    {
        if (devices_ptr[total_devices].device_id == 0)  /* if end of table */
            break;
    }
    default_mcast_iface = -1;

    /* set up frequency of timer task   */
    timer_freq = CFG_TIMER_FREQ;

    /*  **********************************************************    */
    /* DEVICE DRIVE                                                   */

#if (INCLUDE_ED)
    /* apps sets these values to set board info before calling    */
    /* xn_interface_open; if not set, default values used         */
    /* USED BY ETHERNET ONLY                                      */
    ed_io_address = 0;
    ed_irq_val = -1;
    ed_mem_address = 0;

    /* in particular, set do_recover to false and reset all statistics   */
    tc_memset((PFBYTE)softc, 0,
              sizeof(struct _ed_softc)*CFG_NUM_ED);
#endif
#if (INCLUDE_NE2000)
    /* in particular, set do_recover to false and reset all statistics   */
    tc_memset((PFBYTE)ne2000softc, 0,
              sizeof(struct _ne2000_softc)*CFG_NUM_NE2000);
#endif


#if (INCLUDE_3C509)
    /* in particular, reset all statistics   */
    tc_memset((PFBYTE)elssoftc, 0,
              sizeof(struct _el3_softc)*CFG_NUM_3C);
#endif

#if (INCLUDE_SMC91C9X)
    /* in particular, reset all statistics   */
    tc_memset((PFBYTE)_91parms, 0, 
              sizeof(struct _91_parms)*CFG_NUM_SMCX);
#endif

#if (INCLUDE_DE4X5)
    /* in particular, reset all statistics   */
    tc_memset((PFBYTE)de4x5_priv, 0,
              sizeof(struct de4x5_private)*CFG_NUM_DE4X5);
#endif

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY)
    tc_memset((PFBYTE)rs232_if_info_arry, 0,
            sizeof(rs232_if_info_arry));
#endif

    /* **********************************************************    */
    /* TABLES                                                        */
#if (INCLUDE_FRAG)
       tc_memset((PFBYTE)frag_table, 0, sizeof(IP_FRAGLIST)*CFG_MAXFRAGS);
#endif
    
#if (INCLUDE_ARP)
    /* clear the arpcache   */
    tc_memset((PFBYTE)tc_arpcache, 0, sizeof(ARPCACHE)*CFG_ARPCLEN);
#endif

    /* **********************************************************    */
    /* TIMERS                                                        */
    ebs_timers = (PTIMER)0;

    /* **********************************************************     */
    /* INITIALIZE ADD-ONS (SNMP, WEB, FTP, TELNET, ETC)               */
    /* initialization routines were registered by application calling */
    /* xn_register_init_fnc()                                         */
    p_init_fnc = registered_fncs;
    while (p_init_fnc)
    {
        p_init_fnc->init_fnc();
        p_init_fnc = p_init_fnc->nxt_fnc;
    }

}

/* ********************************************************************    */
/* REGISTER INIT FNCS                                                      */
/* ********************************************************************    */
/* ********************************************************************    */
/* xn_register_init_fnc() -  Register initialization functions             */
/*                                                                         */
/* Summary:                                                                */
/*   #include "rtip.h"                                                     */
/*                                                                         */
/*   void xn_register_init_fnc(init_fnc, fnc)                              */
/*      P_INIT_FNCS init_fnc   - structure used internally                 */
/*                               does not need to be initialized by caller */
/*      REGISTER_PROC fnc      - function to be registered                 */
/*                                                                         */
/* Description:                                                            */
/*   Performs the following:                                               */
/*     Register initialization functions.  The functions registered        */
/*     will be called by xn_rtip_init.                                     */
/*                                                                         */
/*     Needs to be called before xn_rtip_init for each add-on which        */
/*     has an initialization routine.  The add-ons which require           */
/*     initialization routines include SNMP, DHCP client, FTP server,      */
/*     WEB server and TELNET server.                                       */
/*                                                                         */
/*   For more details see the RTIP Manual.                                 */
/*                                                                         */
/* Returns:                                                                */
/*   Nothing                                                               */
/*                                                                         */

void xn_register_init_fnc(P_INIT_FNCS init_fnc, REGISTER_PROC fnc)
{
    init_fnc->init_fnc = fnc;

    /* put initialization routine at the beginning of the list   */
    init_fnc->nxt_fnc = registered_fncs;
    registered_fncs = init_fnc;
}

#ifdef NDS_UNUSED_CODE
/* ********************************************************************     */
/* xn_rtip_exit() -  Restores environment                                   */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_rtip_exit()                                                     */
/*                                                                          */
/* Description:                                                             */
/*   Performs the following:                                                */
/*     Restores the interrupt vectors to state prior to opening interfaces. */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   Zero is returned on success. Otherwise -1                              */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

int xn_rtip_exit(void)                                           /*__fn__*/
{
int    iface_no;
PIFACE pi;
int    total_wait;

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    OS_ENTER_CRITICAL();
    ks_restore_interrupts();
    OS_EXIT_CRITICAL();

#if (MALLOC_PACKET_INIT)
    /* free dynamic memory   */
    os_memory_free();

#if (INCLUDE_TRK_PKTS)
        free_dcu_table();
#endif
#endif      /* MALLOC_PACKET_INIT */

    /* rtip is not initailized   */
    rtip_initialized = FALSE;

#if (CFG_NIFACES == 1)
    iface_no = 0;
#else
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#endif
    {
        PI_FROM_OFF(pi, iface_no)

        total_wait = 0;

        /* wait until interfaces closes which were started are done   */
        OS_CLAIM_IFACE(iface_no, DEVICE_CLAIM_IFACE)
        while (pi->iface_flags & CLOSE_IN_PROGRESS)
        {
            OS_RELEASE_IFACE(iface_no)
            
            iface_no = 0;
            ks_sleep(2);

            /* wait at most 3 secs - tbd   */
            total_wait += 2;
            if (total_wait < (int)(ks_ticks_p_sec() * 3))   
                continue;
            else
                break;
        }
        OS_RELEASE_IFACE(iface_no)
    }

    return(0);
}
#endif /* NDS_UNUSED_CODE */

/* ********************************************************************        */
/* xn_rarp() -  Send a rarp request to look up my IP number                    */
/*                                                                             */
/* Summary:                                                                    */
/*   #include "rtip.h"                                                         */
/*                                                                             */
/*   int xn_rarp(iface_no)                                                     */
/*      int  iface_no  - Interface number (see rtip.h)                         */
/*                                                                             */
/* Description:                                                                */
/*   In a rommed system it may not be practical to hard code the internet      */
/*   address for a machine. RARP will broadcast a RARP request which will      */
/*   prompt any RARP servers on the net to reply with the machines IP address. */
/*   By default this capability is not compiled in. If you require RARP you    */
/*   should set INCLUDE_RARP to 1 in the rtip.h header file.                   */
/*                                                                             */
/*   An unsupported RARP server capability is provide with this package.       */
/*   you may modify it to work in your environment if you wish (see arp.c)     */
/*                                                                             */
/*   Note: xn_bootp() provides a similar/superior capability.                  */
/*                                                                             */
/*   For more details see the RTIP Manual.                                     */
/*                                                                             */

#if (INCLUDE_RARP)

int xn_rarp(int iface_no)                             /*__fn__*/
{
PIFACE pi;
int i;
int ret_val;

    RTIP_API_ENTER(API_XN_RARP)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
        return(-1);   

    /* xn_rarp is non-reentrant; check for reentry error   */
    if (rarp_depth)
        return(set_errno(ERENTRANT));
    rarp_depth++;

    /* set null address to the interface so nxt_bc_iface will work   */
    set_ip(iface_no, (PFBYTE)ip_nulladdr, (PFCBYTE)0);
    
    for (i = 0; i < CFG_RARP_TRIES; i++)
    {
        /* bind the signal to the application task so ip task knows who   */
        /* to signal when response is in                                  */
        OS_BIND_RARP_SIGNAL(pi);

        /* send RARP msg and wait for it to be sent over wire   */
        ret_val = tc_rarp_send(pi);
        if (!ret_val)
        {
            if (OS_TEST_RARP_SIGNAL(pi, (word)(CFG_RARP_TMO*ks_ticks_p_sec())))
            {
                rarp_depth--;
                return(0);
            }
            else
            {
                ret_val = ETIMEDOUT;
                DEBUG_ERROR("ERROR(RTIP): xn_rarp() - rarp timed out",
                    NOVAR, 0, 0);
            }
        }
    }

    DEBUG_ERROR("ERROR(RTIP): xn_rarp() - no response to rarp - quitting",
        NOVAR, 0, 0);
    rt_del_from_iface(pi);
    rarp_depth--;
    return(set_errno(ret_val));
}
#endif /* INCLUDE_RARP */



#if (INCLUDE_BOOTP)
/* ********************************************************************      */
/* xn_bootp() - Call a bootp server to get this node's IP address            */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_bootp(iface_no)                                                  */
/*      int iface_no            - Interface number. (see rtip.h)             */
/*                                                                           */
/* Description:                                                              */
/*   This routine implements a Stanford BOOTP protocol client over UDP. It   */
/*   may be called after the interface has been initialized and the network  */
/*   daemons are running. It sets the interface's IP address and optionally  */
/*   its IP mask based on the return value. All returned bootp values are    */
/*   accessible if needed.                                                   */
/*                                                                           */
/*   This code will not be compiled if INCLUDE_BOOTP is not defined in       */
/*   xnconf.h                                                                */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   0 if a bootp server responded, -1 otherwise.                            */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_bootp(int iface_no)                         /*__fn__*/
{
int      socket_no;
PUDPPORT pport;
DCU      msg;
PBOOTPKT pb;
word     delay;
int      x;
int      ret_val, rval;
PBOOTR   presults;      /* Parse results */
dword    bootp_xid;
PIFACE   pi;
struct sockaddr_in sin;
#if (INCLUDE_DNS)
dword srv_list[CFG_MAX_DNS_SRV];
#endif
#if (!INCLUDE_PKT_API)
int nread;
#endif

    RTIP_API_ENTER(API_XN_BOOTP)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
        return(-1);   

    /* xn_bootp is non-reentrant; check for reentry error   */
    if (bootp_depth)
        return(set_errno(ERENTRANT));
    bootp_depth++;

    ret_val = -1;   /* failure */

    /* set null address to the interface so nxt_bc_iface() will work   */
    set_ip(iface_no, (PFBYTE)ip_nulladdr, (PFCBYTE)0);

    /* Allocate a packet we can use to store the results of parsing             */
    /* a BOOTP response. For now the scope of this packet will be local to this */
    /* routine. If later it is convenient to make the scope global we can do    */
    /* that                                                                     */
    msg = os_alloc_packet(sizeof(*presults), BOOTP_ALLOC);
    if (!msg)
    {
        set_errno(ENOPKTS);
        goto ex_and_cl_tab;
    }

    presults = (PBOOTR)(DCUTODATA(msg));
    tc_memset((PFBYTE)presults, 0, sizeof(*presults));
    presults->pself = msg;
    
    /* Grab a udp port.    */
    socket_no = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_no < 0)
    {
        os_free_packet(msg);
        goto ex_and_cl_tab;
    }

    /* get port structure   */
    pport = (PUDPPORT)sock_to_port(socket_no);
    if (pport == (PUDPPORT)0)
    {
        os_free_packet(msg);
        goto ex_and_cl_tab;  /* should never happen */
    }

    /* Set my port to BOOTP client (binds to wild since by ip is 0)   */
    sin.sin_family = AF_INET;
    tc_mv4((PFBYTE)&sin.sin_addr, pi->addr.my_ip_addr, 4);
    sin.sin_port = hs2net((word)IPPORT_BOOTPC);
    if (bind(socket_no, (PCSOCKADDR)&sin, sizeof(sin)) < 0)
        goto ex_and_cl_s_tab;   /* bind set errno */

    /* Set his port to BOOTP server. His ip addr to broadcast (ff,ff,ff,ff)   */
    /* Connect does no IO for UDP                                             */
    sin.sin_family = AF_INET;
    tc_mv4((PFBYTE)&sin.sin_addr, ip_broadaddr, 4);
    sin.sin_port = hs2net((word)IPPORT_BOOTPS);
    if (connect(socket_no, (PCSOCKADDR)&sin, sizeof(sin)) < 0)
    {
        goto ex_and_cl_s_tab;   /* bind set errno */
    }

    bootp_xid = ks_get_ticks();   /* get a unique transaction ID  */

    /* This should only happen when codeview is running   */
    if (!bootp_xid)
        bootp_xid = 1139;

    /* Start with a delay between 0 and 4 seconds   */
    delay = (word) ((ks_get_ticks()) % (4*ks_ticks_p_sec()));
    if (!delay)
        delay = (word) (ks_ticks_p_sec()/2);

    for (x=0; x <= CFG_BOOTP_RETRIES; x++)
    {
        /* Grap a message to send bootp request in.   */
#if (INCLUDE_PKT_API)
        msg = xn_pkt_alloc(sizeof(*pb)+UDP_TLEN_BYTES);
#else
        msg = xn_pkt_alloc(sizeof(*pb));
#endif
        if (!msg)
        {
            set_errno(ENOPKTS);
            goto ex_and_cl_s_tab;   /* bind set errno */
        }
#if (INCLUDE_PKT_API)
        pb = (PBOOTPKT)xn_pkt_data_pointer(socket_no, msg, OUTPUT_PKT);
#else
        pb = (PBOOTPKT)DCUTODATA(msg);
#endif

        tc_memset((PFBYTE)pb, 0, sizeof(*pb));
        pb->bp_op = BOOTREQUEST;
        pb->bp_htype = 1;     /* hardware type 1 is ethernet. (should come from iface) */
        pb->bp_hlen = sizeof(pport->ap.iface->addr.my_hw_addr); /* address length */
        pb->bp_xid = bootp_xid;
        pb->bp_secs = 1;

        pport->ap.iface = pi;       /* port iface to point to pi  */

        /* Copy my ethernet address to the boot structure   */
        tc_movebytes((PFBYTE)pb->bp_chaddr, 
                     (PFBYTE)pport->ap.iface->addr.my_hw_addr,
                     sizeof(pport->ap.iface->addr.my_hw_addr) );

        /* **************************************************   */
        /* Send the message off                                 */
#if (INCLUDE_PKT_API)
        rval = xn_pkt_send(socket_no, msg, sizeof(*pb), RTIP_INF);
        os_free_packet(msg);

        /* if send failed   */
        if (rval)
        {
            ret_val = -1;
            goto ex_and_cl_s_tab;   /* xn_pkt_send set errno */
        }

#else
        rval = send(socket_no, (PFCCHAR)pb, sizeof(*pb), 0);
        if (rval != (int)sizeof(*pb))
        {
            os_free_packet(msg);
        /* if send failed   */
            ret_val = -1;
            goto ex_and_cl_s_tab;   /* xn_pkt_send set errno */
        }
#endif
#if (INCLUDE_PKT_API)
        msg = xn_pkt_recv(socket_no, delay); 
        if (msg)
#else
        nread = 0;
        if (do_read_select(socket_no, delay))
            nread = recv(socket_no, (PFCHAR)pb, CFG_ETHERSIZE, 0);  
        if (nread)
#endif

        /* If no reply. Adjust the wait count. Double until 60 seconds.    */
        /* Then use random values < 60 secs                                */
        {
            /* **************************************************   */
            /* process the reply                                    */
#if (INCLUDE_PKT_API)
            pb = (PBOOTPKT)xn_pkt_data_pointer(socket_no, msg, INPUT_PKT);
#endif

            if ( (pb->bp_xid==bootp_xid) && (pb->bp_op==BOOTREPLY) &&
                tc_comparen((PFBYTE)pb->bp_chaddr, 
                            (PFBYTE)pport->ap.iface->addr.my_hw_addr,
                             sizeof(pport->ap.iface->addr.my_hw_addr) ) )
            {
                parse_bootpacket(pb, presults);
                os_free_packet(msg);    /* Free the input packet */
                ret_val = 0;
                break;                  /* break out of retry loop */
            }
            os_free_packet(msg);        /* Free the input packet */
        }       /* end of if read worked */

        /* In debug mode show that we're not succeeding   */
        DEBUG_ERROR("ERROR(RTIP): xn_bootp() - BOOTP timed out - Retry",
            NOVAR, 0, 0);
        delay <<= 1;
        if (delay > (word) (60*ks_ticks_p_sec()))
            delay = (word) (ks_get_ticks() % (60*ks_ticks_p_sec()));
    }       /* end of retry loop */

    /* **************************************************   */
    /* if succeeded, offload the results                    */
    if (!ret_val)
    {
        /* IP ADDRESS, MASK   */
        if (presults->have_mask)
            set_ip(iface_no,  presults->my_ip_address, 
                   (PFCBYTE)presults->my_net_mask);
        else
            set_ip(iface_no,  presults->my_ip_address, (PFCBYTE)0);

        /* BOOTP SERVERS ADDRESS   */
        tc_mv4(pi->addr.bootp_ip_addr, presults->bootp_ip_address, 4);

        /* GATEWAYS                                                     */
        /* install one gateway as default                               */
        /* NOTE: mask does not matter for default; metric=1; ttl=RT_INF */
        if (presults->n_gateways)
        {
            for (x=0; x < presults->n_gateways; x++)
            {
                if (!rt_add(RT_DEFAULT, (PFBYTE)ip_ffaddr, 
                            presults->gateways[x], RT_USEIFACEMETRIC, 
                            pi->ctrl.index, RT_INF, 0, SNMP_OTHER))
                {
                    break;  /* only add one; there are in order of preference */
                }
            }
        }

#if (INCLUDE_DNS)
        /* DNS SERVERS   */
        if (presults->n_domservers)  /* Number of domservers in vendor specific */
        {
            if (presults->n_domservers > CFG_MAX_DNS_SRV)
                presults->n_domservers = CFG_MAX_DNS_SRV;
            for (x=0; x < presults->n_domservers; x++)
            {
                tc_mv4((PFBYTE)&srv_list[x], presults->domservers[x], 4);
            }
            xn_set_server_list(srv_list, presults->n_domservers);
        }
#endif
    }
    else
    {
        DEBUG_ERROR("ERROR(RTIP): xn_bootp() - BOOTP no response - quit trying",
            NOVAR, 0, 0);
    }

ex_and_cl_s_tab:
    /* Free the storage for the results packet   */
    os_free_packet(presults->pself);             /* Free packet used for results */

    /* Close the socket   */
    closesocket(socket_no);

ex_and_cl_tab:
    if (ret_val)
        rt_del_from_iface(pi); /*  clear the routing table */
    bootp_depth--;
    return(ret_val);
}


/* ********************************************************************      */
/* Bootp routines : from the Clarkson 2.2 version of NCSA Telnet.            */
/* Thanks to Brad Clements for implementing this!                            */
/*                                                                           */
/* bootp routines - These routines are based on the stanford/clarkson        */
/*                  bootp code. Originally developed at Stanford University. */
/*                                                                           */
/* Bootp is a UDP based protocol that determines the clients IP address and  */
/* gateway information etc.                                                  */
/*                                                                           */
/* Bootp is a stand alone module that will only be linked in if xuxn_bootp   */
/* is called.                                                                */
/*                                                                           */

/* parse an incoming bootp packet    */
void parse_bootpacket(PBOOTPKT pb, PBOOTR  presults)       
{
int    x,len;
PFBYTE c;
    /* Save my ip address   */
    tc_mv4(presults->my_ip_address, pb->bp_yiaddr, 4);

    /* Save servers ip address   */
    tc_mv4(presults->bootp_ip_address, pb->bp_siaddr, 4);

    /* Save default gateway address. This is superceded if gateways are   */
    /* enclosed later                                                     */
    tc_mv4(presults->default_gateway, pb->bp_giaddr, 4);

    if (tc_cmp4((PFBYTE)pb->bp_vend, bootp_VM_RFC1048, 4))
    {
        c = pb->bp_vend + 4;
        while ((*c!=255) && ((c-pb->bp_vend)<64))
        {
            switch(*c) 
            {
                case 0:        /* nop pad */
                    c++;
                    break;

                case 1:        /* subnet mask  */
                    len = *(c+1);
                    c += 2;
                    tc_mv4(presults->my_net_mask, c, 4);
                    c += len;
                    presults->have_mask = TRUE;
                    break;

                case 2:        /* time offset  */
                    c += *(c+1)+2;
                    break;

                case 3:        /* gateways  */
                    len = *(c+1);     /* len is number of gw * 4 */
                    presults->n_gateways = 0;      /* Number of gateways in vendor specific */
                    c += 2;
                    for (x=0; x < (len / 4); x++)
                    {
                        /* discard additional gateways   */
                        if (x < CFG_RTSIZE) 
                        {
                            presults->n_gateways++;
                            tc_mv4(presults->gateways[x], c, 4);
                        } 
                        DEBUG_ASSERT(x < CFG_RTSIZE,
                                     "parse_bootpacket - discarding gateway: ",
                                     IPADDR, c, 0);
                        c += 4;
                    }
                    break;

                case 4:        /* time servers  */
                case 5:        /* IEN=116 name server  */
                    c += *(c+1)+2;
                    break;

                case 6:        /* domain name server  */
                    len = *(c+1);     /* len is number of DNS * 4 */
                    presults->n_domservers = 0;  /* Number of domservers in vendor specific */
                    c += 2;
                    for (x=0; x < (len / 4); x++)
                    {
                        /* discard additional DNS servers   */
                        if (x < CFG_MAX_DNS_SRV) 
                        {
                            presults->n_domservers++;
                            tc_mv4(presults->domservers[x], c, 4);
                        } 
                        DEBUG_ASSERT(x < CFG_MAX_DNS_SRV,
                                     "parse_bootpacket - discarding dns: ",
                                     IPADDR, c, 0);
                        c += 4;
                    }
                    break;

                case 7:        /* log server  */
                case 8:        /* cookie server */
                case 9:        /* lpr server  */
                case 10:       /* impress server */
                case 11:       /* rlp server  */
                    c += *(c+1)+2;
                    break;

                case 12:        /* client host name     */
                    len = *(c+1);
                    tc_movebytes(presults->my_host_name,c+2, len);
                    presults->my_host_name[len] = 0;
                    c += len + 2;
                    break;

                /* assigning default domain name   */
                case 15:        /* default domain name  */
                    len = *(c+1);
                    if (len > CFG_DNS_NAME_LEN-3) 
                    {
                        DEBUG_ERROR("parse_bootpacket: CFG_DNS_NAME_LEN is too small",
                            NOVAR, 0, 0);
                    } 
                    else 
                    {
                        tc_movebytes(presults->my_domain_name, c+2, len);
                        presults->my_domain_name[len] = 0;
                    }
                    c += len + 2;
                    break;

                /* assigning static routes                              */
                /* each static route entry consists of (dest_ip, gw_ip) */
                case 33:
                    len = *(c+1);
                    presults->n_static_routes = len/8;
                    if (presults->n_static_routes > CFG_RTSIZE) 
                    {
                        DEBUG_ERROR("parse_bootpacket: dropping static route",
                            NOVAR, 0, 0);
                    }
                    c += 2;
                    for (x=0; x < presults->n_static_routes; x++) 
                    {
                        if (x < CFG_RTSIZE) 
                        {
                            tc_memmove(presults->static_routes[x].dest_ip,
                                       c, 4);
                            tc_memmove(presults->static_routes[x].gw_ip,
                                       c+4, 4);
                        }
                        c += 8;
                    }
                    if (presults->n_static_routes > CFG_RTSIZE) 
                    {
                        presults->n_static_routes = CFG_RTSIZE;
                    }
                    break;

                case 255:
                    break;

                default:
                    c += *(c+1)+2;
                    break;                        
            }                /* end switch */
        }                    /* end while    */
    }                        /* end if comparen */
}

#endif /* INCLUDE_BOOTP */



#if (INCLUDE_IPV4 && INCLUDE_PING)
/* ********************************************************************                */
/*  xn_ping() - "PING" a host and wait for it to reply                                 */
/*                                                                                     */
/* Summary:                                                                            */
/*   #include "rtip.h"                                                                 */
/*                                                                                     */
/*   int xn_ping(sequence, len, host, route_type, route_info, wait_count)              */
/*     int sequence            - Integer sent to the host. Reply should contain this #*/
/*     int len                 - Number of bytes to send in the packet (helps measure  */
/*                               throughput)                                           */
/*     int ttl                 - Time to live to use for IP header.  If 0,             */
/*                               the default value will be used.                       */
/*     PFBYTE host             - IP address of the host. 4 unsigned chars              */
/*     int route_type          - IP options (SO_RECORD_ROUTE_OPTION,                   */
/*                                           SO_LOOSE_ROUTE_OPTION,                    */
/*                                           SO_STRICT_ROUTE_OPTION)                   */
/*     PROUTE_INFO route_info  - specifies routing information, i.e.                   */
/*                               addresses for LOOSE and STRICT routes                 */
/*                               and size for all routing options;                     */
/*                               also returns routing information for all              */
/*                               routing options                                       */
/*     unsigned int wait_count - Wait this long for a reply                            */
/*     long *elapsed_msec      - Elapsed time for PING request/response                */
/*                                                                                     */
/* Description:                                                                        */
/*                                                                                     */
/*   This routine uses the ICMP layer to "ping" another network node. If the           */
/*   other node is up it will return the the packet to this node. The user             */
/*   supplies a sequence number which will be echoed back from the other               */
/*   node. The user also supplies the requested packet length.                         */
/*                                                                                     */
/*   For more details see the RTIP Manual.                                             */
/*                                                                                     */
/* Returns:                                                                            */
/*  n  - If the other side replied with the correct sequence number                    */
/*       within wait count ticks where n is the length of route                        */
/*       information (0-route_len)                                                     */
/*  -1 - Otherwise                                                                     */
/*                                                                                     */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set            */
/*   by this function.  For error values returned by this function see                 */
/*   RTIP Reference Manual.                                                            */
/*                                                                                     */

int xn_ping(int sequence, int len, int ttl, PFBYTE host,    /* __fn__ */
            int route_type, PROUTE_INFO route_info, /* __fn__ */
            unsigned int wait_count,                /* __fn__ */
            long *elapsed_msec)                     /* __fn__ */
{
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
PFBYTE    pb;
int       exp_route_type;
int       optionlen;
#endif
int       sock;
PANYPORT  port;
DCU       msg_reply;
PIPPKT    pip;
dword     start_time;
word      msec_p_tick;
int       orig_route_len;

    RTIP_API_ENTER(API_XN_PING)

    start_time = ks_get_ticks();

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

#if (INCLUDE_ERROR_CHECKING)
    if (len < 0)
        len = 0;
#endif

#if (INCLUDE_UDP)
    port = (PANYPORT)os_alloc_udpport();
#elif (INCLUDE_TCP)
    port = (PANYPORT)os_alloc_tcpport();
#else
#error: INCLUDE_TCP or INCLUDE_UDP has to be on for PING
#endif

    if (!port)
        return(set_errno(EMFILE));

    port->ip_ttl = -1;        /* set thru socket option (TCP, UDP and RAW) */
    sock = port->ctrl.index;

    if (route_type && route_info && route_info->route_addresses)
    {
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
        optionlen = sizeof(ROUTE_INFO);
        if (route_type == SO_RECORD_ROUTE_OPTION)
            optionlen = sizeof(int);
        if ( xn_ip_set_option(sock, route_type, (PFCCHAR)route_info, 
                              optionlen) )
        {
            DEBUG_ERROR("xn_ping_option: ip_set_option failed", NOVAR, 0, 0);
#if (INCLUDE_UDP)
            /* NOTE: do not need to deference port in arp table since   */
            /*       port structure is not passed to tc_netwrite()      */
            port->list_type = FREE_LIST; 
            os_free_udpport((PUDPPORT)port);
#elif (INCLUDE_TCP)
            free_tcpport_avail((PTCPPORT)port, FALSE);
#endif
            return(-1);
        }

#else       /* INCLUDE_IPV4 && INCLUDE_IP_OPTIONS */
        DEBUG_ERROR("xn_ping: IP options not turned on", NOVAR, 0, 0);
#endif      /* INCLUDE_IPV4 && INCLUDE_IP_OPTIONS */
    }

    msg_reply = do_ping(port, sequence, len, ttl, host, wait_count);

#if (INCLUDE_UDP)
    port->list_type = FREE_LIST; 
    os_free_udpport((PUDPPORT)port);
#elif (INCLUDE_TCP)
    free_tcpport_avail((PTCPPORT)port, FALSE);
#endif

    if (!msg_reply)
    {
        return(-1);
    }

    if (route_info)
    {   
        orig_route_len = route_info->route_len;
        route_info->route_len = 0;
        if (route_type)
        {
            pip = DCUTOIPPKT(msg_reply);
            if (IP_HLEN(pip) > IP_HLEN_BYTES)   /* if there are any IP options */
            {
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
                /* copy the route information back to the user   */
                /* first check the option type in the reply      */
                exp_route_type = -1;
                if (route_type == SO_STRICT_ROUTE_OPTION)
                    exp_route_type = STRICT_ROUTE_OPTION;
                else if (route_type == SO_LOOSE_ROUTE_OPTION)
                    exp_route_type = LOOSE_ROUTE_OPTION;
                else if (route_type == SO_RECORD_ROUTE_OPTION)
                    exp_route_type = RECORD_ROUTE_OPTION;
                pb = (PFBYTE)(DCUTOIPPKT(msg_reply)) + IP_HLEN_BYTES;
                if (exp_route_type == *pb)
                {
                    route_info->route_len = *(pb+2) - 4;
                    /* protect against more info being returned than   */
                    /* space to pass to user (should never happen)     */
                    if (orig_route_len > route_info->route_len)
                        orig_route_len = route_info->route_len;

                    tc_movebytes(route_info->route_addresses, pb+3, 
                                 orig_route_len);
                }
                else
                {
                    DEBUG_ERROR("xn_ping_option: exp route type != actual: exp, act = ",
                        EBS_INT2, exp_route_type, *pb);
                }
#endif              /* INCLUDE_IPV4 && INCLUDE_IP_OPTIONS */
            }
        }       /* if route_type */
    }           /* if route_info */

    os_free_packet(msg_reply);

    if (elapsed_msec)
    {
        msec_p_tick = ks_msec_p_tick();
        *elapsed_msec = (long)((ks_get_ticks() - start_time)*msec_p_tick);
        if (*elapsed_msec <= 0)
            *elapsed_msec = (long)msec_p_tick;
    }

    if (route_info)
        return(route_info->route_len);
    else
        return(0);
}

DCU do_ping(PANYPORT port, int sequence, int len, int ttl, PFBYTE host, unsigned int wait_count)  /* __fn__ */
{
PICMPPKT  pic;
PIPPKT    pip;
PETHER    pe;
PFWORD    pw;
PFBYTE    pb;
word      icmp_len;
DCU       msg;
PIFACE    pi;
int       status;
int       n_max;
byte      send_ip_addr[4];
word      t;
word      first_len;

    /* get the interface structure   */
    pi = rt_get_iface(host, (PFBYTE)send_ip_addr, (PANYPORT)0, (BOOLEAN *)0);
    if (!pi)
    {
        INCR_SNMP(IpOutNoRoutes)
        set_errno(EADDRNOTAVAIL);
        return((DCU)0);
    }

    /* get maximum data which can be sent without fragmentation   */
    n_max = pi->addr.mtu - IP_HLEN_BYTES - ICMP_HLEN_BYTES;
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
    if (port)
        n_max -= port->ip_option_len;
#endif

#if (!INCLUDE_FRAG)
    /* Xfer a whole packet's worth or based on mtu, whichever is less   */
    len = n_max > len ? len : n_max;
#endif

    /* calculate total length   */
    first_len = (word)(ICMP_TLEN_BYTES + (word)len + port->ip_option_len);
    if (first_len > MAX_ETHERSIZE)
        first_len = MAX_ETHERSIZE;

    /* A little defensive code here. Free any packets already queued on the   */
    /* ping exchange. (should never happen, but if something goes wrong       */
    /* we don't want to use up our packet pool).                              */
    OS_CLEAR_PING_EXCHG(port);

    /* allocate packet; set up IP options; set up pointer to protocol header   */
    msg = ip_alloc_packet(port, first_len, 0, PING_ALLOC);
    if (!msg)
    {
        set_errno(ENOPKTS);
        return((DCU)0);
    }

    /* Look at the message data as an ICMP packet   */
    pe  = DCUTOETHERPKT(msg);

    pic = DCUTOICMPPKT(msg);
    pic->icmp_type = ICMP_T_ECHO_REQUEST;
    pic->icmp_code = 0;
    
    pw = (PFWORD)pic->_4bytes;
    *pw = 0;                            /* Identifier */
    pw++;
    *pw = hs2net((word)sequence);       /* sequence number */

    /* Fill in the ethernet header   */
    tc_movebytes(pe->eth_source, pi->addr.my_hw_addr, ETH_ALEN);
    pe->eth_type = hs2net(EIP);

#if (INCLUDE_IPV4)
    /* **************************************************   */
    /* Fill in the IP header                                */
    pip = DCUTOIPPKT(msg);
    pip->ip_proto = PROTICMP;   /* ICMP */
    tc_mv4(pip->ip_src, pi->addr.my_ip_addr, 4);
    tc_mv4(pip->ip_dest, host, 4);

    /* set up header of first packet; sets up checksum   */
    setup_ipv4_header(msg, port, 
                      (word)(first_len - ETH_HLEN_BYTES), 0,
                      len > n_max ? TRUE : FALSE, ttl);
#endif

    /* **************************************************   */
#if (INCLUDE_FRAG)
    if (len > n_max)
    {
        /* create rest of packet filling in IP header   */
        msg = ipf_create_pkt(pi, port, msg, len, ICMP_HLEN_BYTES);
        if (!msg)
        {
            return((DCU)0);
        }

        /* fill in the data into the IP packet                      */
        /* NOTE: since a buffer is not specified, ipf_fill_pkt will */
        /*       fill a data byte into the data area;               */
        msg = ipf_fill_pkt(pi, msg, (PFBYTE)0, len, ICMP_HLEN_BYTES);
        if (!msg)           /* should never happen */
            return((DCU)0);
    }
    else
    {
#endif
        /* Point to the icmp optional data area and create a pattern   */
        if (len)
        {
            pb = (PFBYTE) &pic->_4bytes[3];
            pb++;
            for (t = 0; t < (word)len; t++) 
                *pb++ = 0x5e;
        }
#if (INCLUDE_FRAG)
    }
#endif

    /* prepare ICMP checksum   */
    pic = DCUTOICMPPKT(msg);
/*  icmp_len = (word)(ICMP_HLEN_BYTES + len + port->ip_option_len);   */
    icmp_len = (word)(ICMP_HLEN_BYTES + len);
    pic->icmp_chk = 0;
    pic->icmp_chk = ipf_icmp_chksum(msg, icmp_len);

    /* set up length for netwrite()   */
    DCUTOPACKET(msg)->length = first_len;

    /* save sequence number of tc_icmp_interpret() can match reply with   */
    /* request                                                            */
    port->ping_sequence = sequence;

    /* bind exchange to this application task so IP task knows who to send   */
    /* response to                                                           */
    /* NOTE: this code may be called only once at a time per interface       */
    OS_BIND_PING_EXCHG(port);

    /* add port to interface list so tc_icmp_interpret() will know who   */
    /* to send response to                                               */
    OS_CLAIM_TABLE(PING_ADD_TABLE_CLAIM)
    pi->ctrl.root_ping_ports = 
        os_list_add_rear_off(pi->ctrl.root_ping_ports,
                             (POS_LIST)port, ZERO_OFFSET);
    OS_RELEASE_TABLE()

    UPDATE_INFO(pi, icmp_ping_send, 1)
    INCR_SNMP(IcmpOutEchos)
    
    /* **************************************************   */
    /* Send the packet. No port, no flags no timeout        */
    /* **************************************************   */
#if (INCLUDE_FRAG)
    status = ipf_netwrite(pi, (PANYPORT)0, msg, send_ip_addr, NO_DCU_FLAGS, 0);
#else
    status = tc_netwrite(pi, (PANYPORT)0, msg, send_ip_addr, NO_DCU_FLAGS, 0);
#endif

    if (status)
    {
        set_errno(status);
        return((DCU)0);
    }

    /* **************************************************   */
    /* Now wait for the reply                               */
    /* **************************************************   */
    msg = OS_RCVX_PING_EXCHG(port, (word)wait_count);

    OS_CLAIM_TABLE(PING_DEL_TABLE_CLAIM)
    /* remove port from ping list (it was used by tc_icmp_interpret())   */
    pi->ctrl.root_ping_ports = 
        os_list_remove_off(pi->ctrl.root_ping_ports, (POS_LIST)port, 
                           ZERO_OFFSET);
    OS_RELEASE_TABLE()

    if (!msg)
    {
        set_errno(ETIMEDOUT);
        return((DCU)0);
    }

    /* Check the source of the echo and the sequence number   */
    pip = DCUTOIPPKT(msg);
    pic = DCUTOICMPPKT(msg);
    pw = (PFWORD) pic->_4bytes;      /* Identifier */
    pw++;

    /* if sequence number or hosts IP address do not match then   */
    /* not the correct response                                   */
    if ( (net2hs(*pw) != (word)sequence)  ||   
         !(tc_cmp4(pip->ip_src, host, 4) ||
           ((host[0] == 0x7f) && (pip->ip_src[0] == 0x7f))) )
    {
        os_free_packet(msg);                /* Free the input packet */
        set_errno(EBADRESP);
        return((DCU)0);
    }

    /* Ping worked. Free the packet and return the good news   */
    UPDATE_INFO(pi, icmp_ping_answered, 1)
    return(msg);                     /* success */
}
#endif      /* INCLUDE_IPV4 && INCLUDE_PING */


/* ********************************************************************       */
/* xn_set_ip() - Set the ip address for this interface.                       */
/*                                                                            */
/* Summary:                                                                   */
/*   #include "rtip.h"                                                        */
/*                                                                            */
/*   int xn_set_ip(iface_no, local_ip_address, ip_mask)                       */
/*      int iface_no               - Interface number. (see rtip.h)           */
/*      PFBYTE local_ip_address    - The ip address. Four bytes               */
/*      PFCBYTE ip_mask            - The network mask. Four bytes             */
/*                                   If 0, use default                        */
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Before a network node can access IP services it must have an IP address. */
/*   There are three ways to establish the IP address. You may call           */
/*   xn_bootp(), xn_rarp() to get your address from a bootp or rarp           */
/*   server, or you may call this function directly to set the IP address.    */
/*                                                                            */
/*   Adds entry in routing table corresponding to interface.                  */
/*   The network mask is used to determine values of entries to be added      */
/*   to routing table, i.e. if host or network entry etc.                     */
/*   The default mask is 255.255.255.0.                                       */
/*                                                                            */
/*   xn_interface_open() or xn_attach() must be called prior to calling       */
/*   this routine.                                                            */
/*                                                                            */
/*   For more details see the RTIP Manual.                                    */
/*                                                                            */
/* Returns:                                                                   */
/*   0 if successful, -1 if not successful                                    */
/*                                                                            */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set   */
/*   by this function.  For error values returned by this function see        */
/*   RTIP Reference Manual.                                                   */
/*                                                                            */

int xn_set_ip(int iface_no, PFBYTE local_ip_address, PFCBYTE ip_mask)  /*__fn__*/
{
    RTIP_API_ENTER(API_XN_SET_IP)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    return(set_ip(iface_no, local_ip_address, ip_mask));
}

/* ********************************************************************   */
/* set_ip() - Set the ip address for this interface.                      */
/*                                                                        */
/*    Performs the processing for xn_set_ip.  Called internally by        */
/*    the stack.  Needed by POLLOS to avoid calling poll_os_cycle         */
/*    (which is called by RTIP_API_ENTER).                                */
/*                                                                        */
/*    Returns 0 if successful, -1 if not successful                       */
/*                                                                        */
int set_ip(int iface_no, PFBYTE local_ip_address, PFCBYTE ip_mask)  /*__fn__*/
{
PIFACE pi;
int i;

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
        return(-1);   

#if (INCLUDE_ERROR_CHECKING)
    /* mask of all fs for ethernet is invalid   */
    if ( (pi->pdev->iface_type == ETHER_IFACE) && ip_mask &&
         tc_cmp4(ip_mask, ip_ffaddr, 4) )
        return(set_errno(EBADMASK));
#endif

    /* if addr valid, xn_set_ip was called previously, so delete   */
    /* any entries in routing table from the first call            */
    if (pi->addr.valid_flags & IP_ADDR_VALID)
        rt_del_from_iface(pi);

    /* set IP address   */
    tc_mv4(pi->addr.my_ip_addr, local_ip_address, 4);

    /* set mask; if no mask value from previous xn_set_ip or if xn_set_ip   */
    /* has not been called previously, use mask appropriate to the address  */
    /* [and NOT the default Class C mask set up by tc_interface_open()]     */
    if (ip_mask)
    {
        tc_mv4(pi->addr.my_ip_mask, ip_mask, 4);
    }
    else if ((local_ip_address[0] & IP_CLASS_A_MASK) == IP_CLASS_A)
    {
        tc_mv4(pi->addr.my_ip_mask, ip_a_mask, 4);
    }
    else if ((local_ip_address[0] & IP_CLASS_B_MASK) == IP_CLASS_B)
    {
        tc_mv4(pi->addr.my_ip_mask, ip_b_mask, 4);
    }
    else if ((local_ip_address[0] & IP_CLASS_C_MASK) == IP_CLASS_C)
    {
        tc_mv4(pi->addr.my_ip_mask, ip_c_mask, 4);
    }

    switch (pi->pdev->iface_type)
    {
    case RS232_IFACE:
        pi->addr.metric = 2;
        break;
    case ETHER_IFACE:
        pi->addr.metric = 1;
        break;
    case CABLE_IFACE:
        pi->addr.metric = 2;
        break;
    default:
    case LOOP_IFACE:
        pi->addr.metric = 0;
        break;
    }
    
    /* calc our net-directed broadcast address (205.161.8.255 for example) */

    for (i=0; i<IP_ALEN; i++)
    {
        pi->addr.my_net_bc_ip_addr[i] = 
            (byte)(local_ip_address[i] | ~(pi->addr.my_ip_mask[i]));
    }

    pi->addr.valid_flags |= IP_ADDR_VALID;

    if (!tc_cmp4(local_ip_address, ip_nulladdr, IP_ALEN))
        i = rt_add_from_iface(pi);
    else
        i = 0;

#if (INCLUDE_RIP)
    if (_rip_daemon_is_running())
        _rip_broadcast_request_all(rip_get_version());
#endif

    return(i);
}


#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY)
/* ********************************************************************            */
/* xn_attach() - Attach interface to a point-to-point remote host                  */
/*                                                                                 */
/* Summary:                                                                        */
/*   #include "rtip.h"                                                             */
/*                                                                                 */
/*   int xn_attach(device_id, minor_number, his_ip_address, port_com, baud_rate)   */
/*      int  device_id          - Device Type (see possible definitions in rtip.h) */
/*      int  minor_number       - Minor number for the device                      */
/*      PFBYTE his_ip_address   - The ip address of remote host. Four bytes        */
/*      int  port_com           - Comm number (CSLIP/SLIP/PPP only - supports      */
/*                                COM1-COM4)                                       */
/*      int baud_rate           - Baud rate (12=1200,24=2400,96=9600,              */
/*                                192=19200,384=38400,1152=115200)                 */
/*      char handshake_type     - N=NONE, R = RTS/CTS, D = DTR/DSR                 */
/*      PFBYTE input_buffer     - buffer used to queue input chars which           */
/*                                will be processes at task level.  If             */
/*                                none specified, a DCU will be allocated          */
/*                                by the uart driver.                              */
/*      int input_buffer_len    - size of input buffer                             */
/*      PFBYTE output_buffer    - buffer used to queue output chars which          */
/*                                will be sent from the interrupt level.  If       */
/*                                none specified, a DCU will be allocated by       */
/*                                the uart driver.                                 */
/*      int output_buffer_len   - size of output buffer                            */
/*                                                                                 */
/*                                                                                 */
/* Description:                                                                    */
/*                                                                                 */
/*   Opens interface to a dedicated host for a point-to-point interface.           */
/*   xn_attach() is equivalent to xn_interface_open() but is used for              */
/*   dedicated interfaces.                                                         */
/*                                                                                 */
/*   If his_ip_address is 0.0.0.0, then the remote IP address is unknown           */
/*   at this point and a network entry will be added to the routing                */
/*   table by xn_set_ip() instead of a host entry.  For a remote                   */
/*   address to match a network entry in the routing table it must                 */
/*   match the entry exactly whereas it will match the network entry               */
/*   after it is anded with the mask.  For PPP, if the address is negotiated       */
/*   his_ip_address will be modified to reflect the negotiated IP address.         */
/*                                                                                 */
/*   For more details see the RTIP Manual.                                         */
/*                                                                                 */
/* Returns:                                                                        */
/*   The interface number, 0-CFG_NIFACES-1 (i.e. offset into interface table,      */
/*   PIFACE), if the interface is opened successfully.                             */
/*   -1 if not successful                                                          */
/*                                                                                 */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set        */
/*   by this function.  For error values returned by this function see             */
/*   RTIP Reference Manual.                                                        */
/*                                                                                 */

int xn_attach(int device_id, int minor_number, PFBYTE his_ip_address, /*__fn__*/
              int comm_port, int baud_rate, char handshake_type,       /*__fn__*/
              PFBYTE input_buffer, int input_buffer_len,
              PFBYTE output_buffer, int output_buffer_len)                        /*__fn__*/
{
PIFACE pi;
int iface_no;
PRS232_IF_INFO pinfo;

    RTIP_API_ENTER(API_XN_ATTACH)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

#if (INCLUDE_ERROR_CHECKING)
    if ( (device_id != SLIP_DEVICE) && (device_id != PPP_DEVICE) &&
         (device_id != CSLIP_DEVICE) )
         return(set_errno(EINVAL)); 
#endif

    pinfo = (PRS232_IF_INFO)&rs232_if_info_arry[minor_number];
    pi = pinfo->rs232_pi;
    
    /* if already open   */
    if (pi)
    {
        OS_CLAIM_IFACE(pi->ctrl.index, ATTACH_CLAIM_IFACE)
        /* check pi again in case it closed   */
        if (pinfo->rs232_pi && pinfo->rs232_pi->open_count)
        {
            pi->open_count++;
            OS_RELEASE_IFACE(pi->ctrl.index)
            return(pi->ctrl.index);
        }
        OS_RELEASE_IFACE(pi->ctrl.index)
    }

    pinfo->index = minor_number;

    /* Handshake type (N)one (D)tr/Dsr (R)ts/Cts   */
    pinfo->handshake_type = handshake_type;

    /* save buffer info;   */
    pinfo->input_buffer = input_buffer;
    pinfo->input_buffer_len = input_buffer_len;
    pinfo->output_buffer = output_buffer;
    pinfo->output_buffer_len = output_buffer_len;

    /* save values; NOTE: values may be overwritten with values from   */
    /* device table                                                    */
    pinfo->comm_port = comm_port;
    pinfo->baud_rate =  baud_rate;
    pinfo->handshake_type = handshake_type;

    iface_no = tc_interface_open(device_id, minor_number);
    if (iface_no == -1)
        return(-1);
    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
        return(-1);   

    /* save his IP address                                      */
    /* NOTE: if the interface was opened, his ip address is set */
    tc_mv4(pi->addr.his_ip_addr, his_ip_address, IP_ALEN);

    tc_mv4(pi->addr.my_net_bc_ip_addr, his_ip_address, 
           IP_ALEN);

    return(iface_no);
}
#endif  /* INCLUDE_SLIP || INCLUDE_CSLIP || INCLUDE_PPP || BUILD_BINARY */

#if (INCLUDE_KEEP_STATS)
/* ********************************************************************      */
/* xn_interface_stats() - Update interface statistics                        */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_interface_stats(interface_no)                                    */
/*      int interface_no - interface number returned by xn_interface_open or */
/*                         xn_attach                                         */
/*                                                                           */
/* Description:                                                              */
/*                                                                           */
/*   Updates the statistics for the specified interface.                     */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   0 if successful or -1 if an error was detected                          */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_interface_stats(int interface_no)    /*__fn__*/
{
PIFACE pi;

    pi = (PIFACE) tc_ino2_iface(interface_no, SET_ERRNO);
    if (!pi || !pi->pdev)
    {
        return(-1);
    }

    if (!(*(pi->pdev->statistics))(pi))
    {
        DEBUG_ERROR("xn_interface_stats - device statistics routine failed",
            NOVAR, 0, 0);
        return(-1);
    }
    return(0);
}
#endif  /* INCLUDE_KEEP_STATS */

#if (INCLUDE_MODEM)
/* ********************************************************************   */
/* MODEM STUFF                                                            */
/* ********************************************************************   */

/* ********************************************************************   */
void initrawdatabuf(PRS232_IF_INFO pif_info)
{
    OS_ENTER_CRITICAL();
    
    if (pif_info->raw_mode)
    {
        /* initialize raw data buffer   */
        pif_info->raw_mode_buffer[0] = '\0';
    }
    pif_info->raw_mode_index = 0;

    OS_EXIT_CRITICAL();
}

/* ********************************************************************   */
/* returns number of bytes sent                                           */
int send_modem_command(PFCCHAR str, PIFACE pi)
{
    return(uart_send(pi->minor_number, (PFBYTE)str, (int)tc_strlen(str)));
}

/* ********************************************************************   */
/* wait for response str,                                                 */
/* Returns 0 if expected string is received, -1 if not found              */
int wait_modem_response(PFCCHAR str, word timeout, PRS232_IF_INFO pif_info)
{
dword n, num_loops;
word delay_ticks;

    /* set-up to check for string every quarter second   */
    delay_ticks = (word)(ks_ticks_p_sec() / 4);
    num_loops = (dword)timeout * 4UL;

    for (n=0; (n<num_loops) || (timeout == RTIP_INF); n++)
    {
        ks_sleep(delay_ticks);
        if (tc_strstr((PFCHAR)pif_info->raw_mode_buffer, str))
            return(0);
    }
    return(-1);
}

/* ********************************************************************      */
/* wait for response str,                                                    */
/* Returns offset of WAITLIST command in script if expected string is 
   received, -1 if not found              */
int wait_modem_response_list(PAL_COMMAND waitlist, word timeout, PRS232_IF_INFO pif_info)
{
int n, num_loops, offset;
word delay_ticks;
PAL_COMMAND loopvar;

    /* set-up to check for string every quarter second     */
    delay_ticks = (word)(ks_ticks_p_sec() / 4);
    num_loops = timeout * 4;

    for (n=0; (n<num_loops) || (timeout == RTIP_INF); n++)
    {
        ks_sleep(delay_ticks);
        for (offset = 0, loopvar=waitlist; 
             (loopvar->command==AL_WAITLIST) || (loopvar->command==AL_BRKFND); 
             loopvar++, offset++)
        {
            /* NB. ignores AL_BRKFND entries */
            if (loopvar->command==AL_WAITLIST &&
                tc_stristr((PFCHAR)pif_info->raw_mode_buffer, loopvar->str_arg))
            {
                return(offset);
            }
        }
    }
    return(-1);
}

/* ********************************************************************   */
/* buffer_char() - save an input char from the modem                      */
/*                                                                        */
/*    Called by rs232_give_string within an OS_ENTER/EXIT_CRITICAL        */
/*    block to save characters from the modem while in raw mode.          */
/*    Characters are tossed if the buffer (of size CFG_ETHERSIZE)         */
/*    is full.                                                            */
/*                                                                        */
/*    Returns nothing                                                     */

void buffer_char(char chr, PRS232_IF_INFO pif_info)
{
    int index;

    index = pif_info->raw_mode_index + 1;
    if (index < CFG_ETHERSIZE)
    {
        /* NB. put new terminator in first to ensure string is
           terminated at all times */
        pif_info->raw_mode_buffer[index] = '\0';
        pif_info->raw_mode_buffer[pif_info->raw_mode_index] = chr;
        pif_info->raw_mode_index = index;
    }
}

/* ********************************************************************      */
/* xn_scriptlogin() -  Login to remote server using script                   */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_scriptlogin(iface_no, script, num_commands)                      */
/*      int iface_no                 - interface number                      */
/*      PAL_COMMAND script           - instructions for login procedure      */
/*      int num_commands             - number of commands in script          */
/*      PFCHAR term_str              - termination string for sending        */
/*                                     commands                              */
/*                                                                           */
/* Description:                                                              */
/*   Automates login to remote server via Hayes compatible modem using a     */
/*   script.    For information on scripting language see RTIP Reference     */
/*   Manual.                                                                 */
/*                                                                           */
/*  For more details see the RTIP Manual.                                    */
/*                                                                           */
/* Returns:                                                                  */
/*   Zero is returned on success. Otherwise -1                               */
/*   NOTE: returns status of last modem response expected                    */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_scriptlogin(int iface_no, PAL_COMMAND script,  /*__fn__*/
                   int num_commands, PFCHAR term_str)
{
int n,l;
int result;
PIFACE pi;
DCU msg;
PFCHAR send_str;
PRS232_IF_INFO pif_info;

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
    {
        DEBUG_ERROR("xn_scriptlogin - interface is not open", NOVAR, 0, 0);
        return(set_errno(EBADIFACE));
    }

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];

    msg = os_alloc_packet(CFG_ETHERSIZE, MODEM_ALLOC);
    if (!msg)
    {
        DEBUG_ERROR("xn_scriptlogin - out of DCUs", NOVAR, 0, 0);
        return(set_errno(ENOPKTS));
    }
    send_str = (PFCHAR)DCUTODATA(msg);

    rs232_raw_mode(pi, TRUE);
    result = 0;     /* assume success */
    initrawdatabuf(pif_info);
    for (n = 0; n < num_commands; n++)
    {
        if (script[n].command == AL_SEND)
        {
            tc_strcpy(send_str, script[n].str_arg);
            tc_strcat(send_str, term_str);
            DEBUG_ERROR("modem send: ", STR1, send_str, 0);
            initrawdatabuf(pif_info);
            if (!send_modem_command(send_str, pi))
            {
                os_free_packet(msg);
                return(set_errno(EMODEMSENDFAILED));
            }
        }
        else if (script[n].command == AL_WAIT)
        {
            result = wait_modem_response(script[n].str_arg,
                                         script[n].num_arg, pif_info);
        }
        else if (script[n].command == AL_WAITLIST)
        {
            result = wait_modem_response_list(&script[n], script[n].num_arg,
                                              pif_info);
            if ((result >= 0) && (script[n+result+1].command == AL_BRKFND))
                n = n + result + 1;     /* point to AL_BRKFND */
            else
            {
                while ( (script[n].command == AL_WAITLIST) ||
                        (script[n].command == AL_BRKFND) )
                    n++;
            }
            /* Decrement by one, so that the CURRENT item is the LAST item in the
               waitlist; NOTE: n will be incremented by for loop */
            n--;
        }
        else if (script[n].command == AL_SLEEP)
        {
            ks_sleep((word)(script[n].num_arg*ks_ticks_p_sec()));
        }
        else if (script[n].command == AL_PRINT)
        {
            DEBUG_ERROR(script[n].str_arg, NOVAR, 0, 0);
        }
        else if (script[n].command == AL_END)
        {
            break;
        }
        else if (script[n].command == AL_ENDERR)
        {
            result = -1;
            break;
        }
        else if ( (script[n].command == AL_BRKERR) ||
                  (script[n].command == AL_BRKFND) )
        {
            /* if error occured in script, goto label specified by    */
            /* break command in script OR                             */
            /* if found in WAITLIST and there is a BRKFND after found */
            /* string, then goto label; NOTE: for this case WAITLIST  */
            /* left n pointing to BRKFND command                      */
            if ( ((script[n].command == AL_BRKERR) && (result < 0)) ||
                 ((script[n].command == AL_BRKFND) && (result >= 0)) ) 
            {
                for (l = 0; l < num_commands; l++)
                {
                    if (script[l].command == AL_LABEL)
                    {
                        /* if label we are looking for, set command   */
                        /* working on to the offset of the label      */
                        if (tc_strcmp(script[l].str_arg, 
                                      script[n].str_arg) == 0)
                        {
                            n = l-1;        /* do the goto to the LABEL */
                            break;
                        }       
                    }
                }
                if (l == num_commands)
                {
                    DEBUG_ERROR("xn_scriptlogin: label not found - ", STR1, script[n].str_arg, 0);
                    result = -1;
                    break;
                }
            }   /* end of BRKERR or BRKFND */
        }       /* end of BRKERR or BRKFND and jump condition is TRUE */
    }           /* end of loop thru script commands */
    rs232_raw_mode(pi, FALSE);
    os_free_packet(msg);
    if (result < 0)
        return(set_errno(EMODEMBADRESP));
    return(0);
}

#ifdef NDS_UNUSED_CODE
/* ********************************************************************           */
/* xn_autologin() -  automated login to remote server via Hayes modem             */
/*                                                                                */
/* Summary:                                                                       */
/*   #include "rtip.h"                                                            */
/*                                                                                */
/*   int xn_autologin(iface_no, setupstr, phonenum, username, passwd, term_str)   */
/*      int iface_no        - interface number                                    */
/*      PFCHAR setupstr     - modem initialization string. "ATM1L1", for example. */
/*      PFCHAR phonenum     - the phone number to dial                            */
/*      PFCHAR username     - the username to enter at login: prompt              */
/*      PFCHAR passwd       - the password to enter at password: prompt           */
/*      PFCHAR term_str     - termination string for sending commands             */
/*                                                                                */
/* Description:                                                                   */
/*   Automates login to remote server via Hayes compatible modem.                 */
/*                                                                                */
/*   For more details see the RTIP Manual.                                        */
/*                                                                                */
/* Returns:                                                                       */
/*   Zero is returned on success. Otherwise -1                                    */
/*                                                                                */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set       */
/*   by this function.  For error values returned by this function see            */
/*   RTIP Reference Manual.                                                       */
/*                                                                                */

int xn_autologin(int iface_no, PFCHAR setupstr, PFCHAR phonenum,
                 PFCHAR username, PFCHAR passwd, PFCHAR term_str)
{
char _setupstr[100];
char _phonenum[40];
char _username[40];
char _passwd[40];

    /* check if username/password is required   */
    if (username && tc_strlen(username))
    {
        /* connect to modem where username/password is required   */

        /* modify fields of script for specific info for this connect   */
        tc_strcpy(_setupstr, setupstr);
        default_script_login_ptr[1].str_arg = _setupstr;

        tc_strcpy(_phonenum, "ATDT");
        tc_strcat(_phonenum, phonenum);
        default_script_login_ptr[4].str_arg = _phonenum;

        tc_strcpy(_username, username);
        default_script_login_ptr[14].str_arg = _username;

        tc_strcpy(_passwd, passwd);
        default_script_login_ptr[17].str_arg = _passwd;

        return xn_scriptlogin(iface_no, default_script_login_ptr, 37, 
                              term_str);
    }

    /* connect to modem where username/password is not required   */
    /* modify fields of script for specific info for this connect */
    tc_strcpy(_setupstr, setupstr);
    default_script_ptr[1].str_arg = _setupstr;

    tc_strcpy(_phonenum, "ATDT");
    tc_strcat(_phonenum, phonenum);
    default_script_ptr[4].str_arg = _phonenum;

    return xn_scriptlogin(iface_no, default_script_ptr, 24, term_str);
}

/* ********************************************************************      */
/* xn_autoanswer() -  waits for remote login via modem and answers           */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_autoanswer(iface_no, setupstr, timeout)                          */
/*      int iface_no            - interface number                           */
/*      PFCHAR setupstr         - modem initialization string.               */
/*      word timeout            - number of seconds to wait for ring         */
/*      PFCHAR term_str         - termination string for sending commands    */
/*                                                                           */
/* Description:                                                              */
/*   Waits for a remote modem to dial in and answers it.                     */
/*                                                                           */
/*  For more details see the RTIP Manual.                                    */
/*                                                                           */
/* Returns:                                                                  */
/*   Zero is returned on success. Otherwise -1                               */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_autoanswer(int iface_no, PFCHAR setupstr, word timeout, PFCHAR term_str)
{
int n;
PIFACE pi;
DCU msg;
PFCHAR send_str;
PRS232_IF_INFO pif_info;

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
    {
        DEBUG_ERROR("xn_autoanswer - interface is not open", NOVAR, 0, 0);
        return(set_errno(EBADIFACE));       
    }

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];

    msg = os_alloc_packet(sizeof(setupstr)+sizeof(term_str), MODEM_ANS_ALLOC);
    if (!msg)
    {
        DEBUG_ERROR("xn_autoanswer - out of DCUs", NOVAR, 0, 0);
        return(set_errno(ENOPKTS));
    }
    send_str = (PFCHAR)DCUTODATA(msg);
    
    rs232_raw_mode(pi, TRUE);
    DEBUG_ERROR("Initializing modem . . .", NOVAR, 0, 0);
    tc_strcpy(send_str, setupstr);
    tc_strcat(send_str, term_str);
    send_modem_command(send_str, pi);

    /* free msg (send_str is no longer needed)   */
    os_free_packet(msg);

#if (!TEST_MODEM)
    n = wait_modem_response(modem_ok, 10, pif_info);
    if (n < 0) 
    {
        DEBUG_ERROR("xn_autoanswer: modem not responding.", NOVAR, 0, 0);
        rs232_raw_mode(pi, FALSE);
        return(set_errno(EMODEMBADRESP));
    }

    DEBUG_ERROR("Waiting for ring . . .", NOVAR, 0, 0);
#endif

    initrawdatabuf(pif_info);

#if (!TEST_MODEM)
    n = wait_modem_response("RING", timeout, pif_info);
    if (n < 0)
    {
        DEBUG_ERROR("xn_autoanswer: no ring.", NOVAR, 0, 0);
        rs232_raw_mode(pi, FALSE);
        return (set_errno(EMODEMNORING));
    }

    DEBUG_ERROR("Ring detected", NOVAR, 0, 0);
#endif

    n = wait_modem_response("CONNECT", timeout, pif_info);
    if (n < 0)
    {
        DEBUG_ERROR("xn_autoanswer: no connect.", NOVAR, 0, 0);
        rs232_raw_mode(pi, FALSE);
        return(set_errno(EMODEMBADRESP));
    }

    DEBUG_ERROR("Answering . . .", NOVAR, 0, 0);
    rs232_raw_mode(pi, FALSE);
    return 0;
}
#endif /* NDS_UNUSED_CODE */

/* ********************************************************************      */
/* xn_hangup() - hangs up modem                                              */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_hangup(iface_no, term_str)                                       */
/*      int iface_no    - interface number                                   */
/*      PFCHAR term_str - termination string for sending commands            */
/*                                                                           */
/* Description:                                                              */
/*                                                                           */
/*  For more details see the RTIP Manual.                                    */
/*                                                                           */
/* Returns:                                                                  */
/*   Zero is returned on success. Otherwise -1                               */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_hangup(int iface_no, PFCHAR term_str)    /* __fn __ */
{
PIFACE pi;
char hang_str[100];
PRS232_IF_INFO pif_info;
PUART_INFO uinfo;

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
    {
        DEBUG_ERROR("xn_hangup - interface is not open", NOVAR, 0, 0);
        return(set_errno(EBADIFACE));       
    }

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];

    ks_sleep((word)(3*ks_ticks_p_sec()));

    rs232_raw_mode(pi, TRUE);

    /* put modem off line   */
    if (!send_modem_command(modem_off_line, pi))
    {
        rs232_raw_mode(pi, FALSE);
        return(set_errno(EMODEMSENDFAILED));
    }

    /* hardwired to 3 seconds - should be a config?   */
    if (wait_modem_response(modem_ok, 3, pif_info) < 0)
    {
        DEBUG_ERROR("xn_hangup: no response to +++, probably already in command mode", NOVAR, 0, 0);
    }

    /* send the hangup command   */
    tc_strcpy(hang_str, modem_ath0);
    tc_strcat(hang_str, term_str);
    if (!send_modem_command(hang_str, pi))
    {
        rs232_raw_mode(pi, FALSE);
        return(set_errno(EMODEMSENDFAILED));
    }

    rs232_raw_mode(pi, FALSE);

    /* MODEM_CONNECTED is a uart porting layer issue (see uartport.c)   */
    /* but it should be done here and it won't hurt anything if         */
    /* it is done for a port which doesn't need this flag               */
    uinfo = get_uinfo_struct(pi->minor_number);
    if (uinfo)
        uinfo->flags &= ~MODEM_CONNECTED;
    return 0;
}

#endif      /* end of INCLUDE_MODEM */


/* ********************************************************************     */
/* xn_interface_info() - returns interface information                      */
/*                                                                          */
/* Implemented as a macro in rtip.h                                         */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_interface_info(iface_no, pi_info)                               */
/*      int iface_no   - Interface number. (see rtip.h)                     */
/*      PIFACE_INFO    - Structure in which interface information is stored */
/*                       (see rtip.h)                                       */
/* Description:                                                             */
/*                                                                          */
/*   Saves information about an opened interface in the pi_info parameter.  */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   Returns 0 if successful or -1 if not.                                  */
/*   If errno is set sets errno if an error was detected.                   */
/*                                                                          */



/* ********************************************************************      */
/* xn_rt_add() - add an ip address to the routing table                      */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   xn_rt_add(dest, mask, gw, metric, iface, ttl)                           */
/*     PFCBYTE dest         - destination IP address                         */
/*     PFCBYTE mask         - network mask (possibly includes subnet mask)   */
/*     PFCBYTE gw           - if gateway, gateway IP address; if not gateway */
/*                            then set to 0                                  */
/*     int    metric        - number of hops; NOTE: set to RT_USEIFACEMETRIC */
/*                            to use default metric specified for the        */
/*                            interface                                      */
/*     int    iface_no      - Interface number                               */
/*     int    ttl           - time to live (RT_INF is live forever)          */
/*                                                                           */
/*   Install the IP address in the routing table                             */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   Returns 0 if added or -1 if the routing table is full                   */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_rt_add(PFCBYTE dest, PFCBYTE mask, PFCBYTE gw, dword metric,  /*__fn__*/
              int iface, int ttl)                                    /*__fn__*/
{
    RTIP_API_ENTER(API_XN_RT_ADD)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    return(rt_add(dest, mask, gw, metric, iface, ttl, 0, SNMP_LOCAL)); 
}   

/* ********************************************************************     */
/* xn_rt_del() - delete an entry from routing table                         */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   xn_rt_del(dest, mask)                                                  */
/*     PFBYTE dest          - destination IP address                        */
/*     PFCBYTE mask         - network mask (possibly includes subnet mask)  */
/*                                                                          */
/*   Delete the IP address in the routing table                             */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   Returns 0 if added or -1 if the routing table is not found             */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

int xn_rt_del(PFBYTE dest, PFCBYTE mask)              /*__fn__*/
{
byte net_addr[IP_ALEN];
int i;

    RTIP_API_ENTER(API_XN_RT_DEL)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    for (i=3; i>= 0; i--)
        net_addr[i] = (byte)(dest[i] & mask[i]);

    return(rt_del(net_addr, mask));
}

/* ********************************************************************     */
/* xn_rt_cycle_gw() - Cycle default gateway                                 */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   xn_rt_cycle_gw(void)                                                   */
/*                                                                          */
/*   Use next default gateway in list of the multiple default gateways.     */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   Returns 0 if successful or -1 upon error                               */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

#if (INCLUDE_ROUTING_TABLE)

extern POS_LIST root_rt_default;

int xn_rt_cycle_gw(void)                      /*__fn__*/
{
    RTIP_API_ENTER(API_XN_RT_ADD)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    /* if default list is not empty and it has more than one entry   */
    if (root_rt_default && (root_rt_default->pnext != root_rt_default))
    {
        root_rt_default = 
                os_list_next_entry_off(root_rt_default,
                                       root_rt_default, ROUTE_OFFSET);
    }

    return(0);
}   
#endif

/* ********************************************************************         */
/* xn_abort() - Abort a socket and sever any connections                        */
/*                                                                              */
/* Summary:                                                                     */
/*   #include "rtip.h"                                                          */
/*                                                                              */
/*   int  xn_abort(socket)                                                      */
/*      int socket             - Socket returned by socket                      */
/*      BOOLEAN tcp_send_reset - Specifies whether to send reset to remote host */
/*                                                                              */
/* Description:                                                                 */
/*   This routine shuts down a TCP connection and frees all buffers associated  */
/*   with the connection.  All readers, writers, listeners and connectors are   */
/*   signaled and the socket is closed. TCP resources are freed                 */
/*   unconditionally.                                                           */
/*                                                                              */
/*   This routine is for TCP only if a specific socket is aborted.  If          */
/*   all socket are to be aborted, then all TCP, UDP and RAW sockets            */
/*   will be aborted.                                                           */
/*                                                                              */
/*   For more details see the RTIP Manual.                                      */
/*                                                                              */
/* Returns:                                                                     */
/*   0 if successful (valid TCP socket) or -1 if not successful.                */
/*                                                                              */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set     */
/*   by this function.  For error values returned by this function see          */
/*   RTIP Reference Manual.                                                     */
/*                                                                              */

int xn_abort(int sock, BOOLEAN tcp_send_reset)              /*__fn__*/
{
#if (INCLUDE_TCP)   
PANYPORT pport;
#endif

    RTIP_API_ENTER(API_XN_ABORT)

    if (sock == -1)
    {
        abort_all_sockets(tcp_send_reset);
        return(0);      /* tbd: check for failures */
    }


#if (INCLUDE_TCP)   
    pport = api_sock_to_port(sock);
    if (!pport)
        return(-1);

    if (pport->port_type == TCPPORTTYPE)
    {
        tc_tcp_abort((PTCPPORT) pport, tcp_send_reset);
        return(0);
    }

#else
    ARGSUSED_INT(tcp_send_reset);
    ARGSUSED_INT(sock);
#endif

    return(set_errno(EOPNOTSUPPORT));
}

#define CLOSE_CLAIM_SEMS 1
void abort_all_sockets(BOOLEAN tcp_send_reset)      /* __fn__ */
{
#if (INCLUDE_UDP)
    PUDPPORT uport;
#endif
#if (INCLUDE_TCP)
    PTCPPORT tport;
#endif
    int i;

    /* UDP PORTS                                                       */
    /* Manually add all entries to their lists. We can't call standard */
    /* calls because they use kernel services which aren't yet set up  */
#if (INCLUDE_UDP || INCLUDE_RAW)
#if (CLOSE_CLAIM_SEMS)
    OS_CLAIM_UDP(CLOSE_CLAIM_UDP)
#endif

    for (i = 0; i < CFG_NUDPPORTS; i++)
    {
        uport = (PUDPPORT)sock_to_port(i);
        if (uport)
            udp_close(uport);
    }
#if (CLOSE_CLAIM_SEMS)
    OS_RELEASE_UDP()
#endif
#endif

    /* TCP PORTS   */
#if (INCLUDE_TCP)
#if (CLOSE_CLAIM_SEMS)
    OS_CLAIM_TCP(ABORT_CLAIM_TCP) 
#endif

    for (i = 0; i < CFG_NTCPPORTS; i++)
    {
        tport = (PTCPPORT)sock_to_port(i+CFG_NUDPPORTS);
        if (tport)
        {
            tport->ap.port_flags |= API_CLOSE_DONE;
            tcp_abort(tport, tcp_send_reset); 
        }
    }

#if (CLOSE_CLAIM_SEMS)
    OS_RELEASE_TCP()              
#endif
#endif
}


/* ********************************************************************          */
/* xn_interface_open() - Opens an interface                                      */
/*                                                                               */
/* Summary:                                                                      */
/*   #include "rtip.h"                                                           */
/*                                                                               */
/*   int xn_interface_open(int device_id, int minor_number)                      */
/*     int  device_id  - Device Type (see possible definitions in rtip.h)        */
/*     int  minor_number - Minor number for the device                           */
/*                                                                               */
/* Description:                                                                  */
/*   This function opens an interface of type device_id and offset               */
/*   minor_number.  There must be enough driver structures to accomadate         */
/*   minor_number (see CFG_NUM_ED etc).  CSLIP, SLIP and PPP both use the        */
/*   rs232 driver, therefore, the total number of CSLIP, SLIP and PPP interfaces */
/*   cannot exceed CFG_NUM_RS232).                                               */
/*   xn_interface_open() is equivalent to xn_attach() but is used for            */
/*   non-dedicated interfaces.                                                   */
/*                                                                               */
/*   For more details see the RTIP Manual.                                       */
/*                                                                               */
/* Returns:                                                                      */
/*   The interface number, 0-CFG_NIFACES-1 (i.e. offset into interface table,    */
/*   PIFACE), if the interface is opened successfully.                           */
/*   -1 if the interface cannot be opened.                                       */
/*                                                                               */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set      */
/*   by this function.  For error values returned by this function see           */
/*   RTIP Reference Manual.                                                      */
/*                                                                               */
int xn_interface_open(int device_id, int minor_number)  /*__fn__*/
{
int i;

    RTIP_API_ENTER(API_XN_INTERFACE_OPEN)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    /* check interface type;                                       */
    /* must be LOOP, ETHER or CABLE for xn_interface_open          */
    /* NOTE: if do not find a match, tc_interface_open will fail   */
    for (i = 0; ; i++)
    {
        if (devices_ptr[i].open == NULLP_FUNC)  /* if end of table */
        {
            DEBUG_ERROR("xn_interface_open: trying to open a device which is not in device table",
                NOVAR, 0, 0);
            DEBUG_ERROR("                   device_id, minor_number = ",
                EBS_INT2, device_id, minor_number);
            return(set_errno(EBADDEVICE));
        }
        if (devices_ptr[i].device_id == device_id)
        {
            if ( (devices_ptr[i].iface_type != ETHER_IFACE) &&
                 (devices_ptr[i].iface_type != CABLE_IFACE) &&
                 (devices_ptr[i].iface_type != LOOP_IFACE) )
                return(set_errno(EINVAL));  
            break;
        }
    }

    return(tc_interface_open(device_id, minor_number));
}



/* ********************************************************************     */
/* xn_interface_close() - Opens an interface                                */
/*                                                                          */
/* Implemented as a macro in rtip.h                                         */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_interface_close(int iface_no)                                   */
/*     int  iface_no  - Interface number                                    */
/*                                                                          */
/* Description:                                                             */
/*   This function close an interface.                                      */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   0 if the interface is closed successfully.                             */
/*   -1 if the interface cannot be closed.                                  */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

/* THIS FUNCTION IS DEFINED AS A MACRO (SEE RTIP.H)   */


#ifdef NDS_UNUSED_CODE
/* ********************************************************************      */
/* xn_wait_tcp_output() - Waits for all TCP sockeOpens an interface          */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_wait_tcp_output(int sec_wait)                                    */
/*     int  sec_wait  - Number of seconds to wait for output window to empty */
/*                                                                           */
/* Description:                                                              */
/*   Waits for all TCP data (queued on all sockets) to be sent               */
/*   and acknowledged (i.e. waits for output window to emtpy.                */
/*                                                                           */
/*   This is useful to call before closing an interface.                     */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   Returns TRUE if all data has been sent or FALSE if timeout              */
/*                                                                           */

BOOLEAN xn_wait_tcp_output(int sec_wait)
{
#if (INCLUDE_TCP)
int i;
PTCPPORT port;
BOOLEAN done;

    done = TRUE;
    for (i=0; i<sec_wait || (i==0 && sec_wait == 0); i++)
    {
        port = (PTCPPORT)(root_tcp_lists[ACTIVE_LIST]);
        done = TRUE;

        /* loop thru all the ports to see if there is any data in the   */
        /* output windows                                               */
        while (port)
        {
            if (port->out.contain)
            {
                done = FALSE;
                break;
            }
            port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[ACTIVE_LIST], 
                                                    (POS_LIST)port, ZERO_OFFSET);
        }
        /* if everything has been sent, we are done and will return TRUE   */
        if (done || (sec_wait == 0))
            break;
        ks_sleep(ks_ticks_p_sec());
    }
    return(done);
#else
    return(FALSE);
#endif
}
#endif /* NDS_UNUSED_CODE */

/* ********************************************************************     */
/* xn_interface_mcast() - Setup/Add/Delete a multicast list                 */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_interface_set_mcast(iface_no, mclist, mclistsize, op)           */
/*     int iface_no   - Interface number                                    */
/*     PFBYTE mclist  - List of multicast IP address                        */
/*     int mclistsize - Number of IP addresses in mclist                    */
/*     int op         - Operation to perform (SET_ENTRIES, ADD_ENTRIES,     */
/*                      DELETE_ENTRIES, CLEAR_ENTRIES)                      */
/*                                                                          */
/* Description:                                                             */
/*   This function sets up, adds to, deletes from or clears the             */
/*   multicast list for an interface.  It also sets up the device           */
/*   driver for that interface to accept packets sent to any                */
/*   of the multicast addresses in the list.                                */
/*                                                                          */
/*   A default interface may be setup by calling xn_interface_opt().  If    */
/*   the value of the parameter iface_no is -1, the default value will      */
/*   be used.                                                               */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   Returns TRUE if successful or FALSE if failure                         */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

/* THIS FUNCTION IS DEFINED AS A MACRO (SEE RTIP.H)   */

/* ********************************************************************         */
/* xn_interface_opt() - Change an option associated with an interface           */
/*                                                                              */
/* Summary:                                                                     */
/*   #include "rtip.h"                                                          */
/*                                                                              */
/*   int xn_interface_opt(iface_no, option_name, option_value, optionlen)       */
/*     int iface_no              - interface number returned by                 */
/*                                 xn_interface_open or xn_attach               */
/*     int option_name           - options                                      */
/*     PFCCHAR option_value      - buffer which contains values for option      */
/*     int optionlen             - length of option_value                       */
/*                                                                              */
/* Description:                                                                 */
/*   Allows application set the following options associated with               */
/*   an interface:                                                              */
/*     IO_DEFAULT_MCAST  - default multicast interface                          */
/*     IO_MAX_OUTPUT_QUE - maximum number of packets which can be queued        */
/*                         on output list (-1 = no limit = default)             */
/*     IO_OUTPUT_WINDOW  - TCP output window size; does not affect sockets      */
/*                         already connected                                    */
/*     IO_INPUT_WINDOW   - TCP input window size; does not affect sockets       */
/*                         already connected                                    */
/*     IO_MTU            - MTU: Maximum Transfer Unit (maximum size of          */
/*                         packet, includes IP header)                          */
/*                                                                              */
/*   For more details see the RTIP Manual.                                      */
/*                                                                              */
/* Returns:                                                                     */
/*   0 if option set successfully.                                              */
/*   -1 if an error occurred.                                                   */
/*                                                                              */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set     */
/*   by this function.  For error values returned by this function see          */
/*   RTIP Reference Manual.                                                     */
/*                                                                              */

int xn_interface_opt(int iface_no, int option_name, PFCCHAR option_value, /*__fn__*/
                     int optionlen)                                       /*__fn__*/
{
PIFACE pi;

    RTIP_API_ENTER(API_XN_INTERFACE_OPT)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    switch (option_name)
    {
    case IO_DEFAULT_MCAST:
        if (optionlen != (int)sizeof(int))
            return(set_errno(EFAULT));

        if (*((PFINT)option_value))
            default_mcast_iface = iface_no;
        else
            default_mcast_iface = -1;
        return(0);

    case IO_MAX_OUTPUT_QUE:
    case IO_OUTPUT_WINDOW:
    case IO_INPUT_WINDOW:
    case IO_MTU:
        if (optionlen != (int)sizeof(int))
            return(set_errno(EFAULT));

        pi = tc_ino2_iface(iface_no, SET_ERRNO);
        if (!pi)
            return(-1);

        pi->max_output_que = -1;        /* no limit (default) */
        if (*((PFINT)option_value) >= 0)
        {
            switch (option_name)
            {
            case IO_MAX_OUTPUT_QUE:
                pi->max_output_que = *((PFINT)option_value);
                break;
            case IO_INPUT_WINDOW:
                pi->pdev->window_size_in = (word)*((PFINT)option_value);
                break;
            case IO_OUTPUT_WINDOW:
                pi->pdev->window_size_out = (word)*((PFINT)option_value);
                break;
            case IO_MTU:
                pi->pdev->mtu = (word)*((PFINT)option_value);
                break;
            default:
                break;
            }
        }

        return(0);

    default:
        break;
    }
    
    return(set_errno(ENOPROTOOPT));
}

/* ********************************************************************   */
/* PKT API                                                                */
/* ********************************************************************   */

#if (INCLUDE_PKT_API || INCLUDE_UDP || INCLUDE_RAW)
/* ********************************************************************     */
/* xn_pkt_data_max() - Maximum number of bytes transferable per packet      */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_pkt_data_max(int socket, dest_ip_addr)                          */
/*      int socket          - Socket returned by socket                     */
/*      PFBYTE dest_ip_addr - Destination IP address - UDP only             */
/*                            (used to determine interface to get MTU)      */
/*                                                                          */
/* Description:                                                             */
/*   The high speed interface allows the user to copy data directly into    */
/*   a packet structure which may then be queued for sending. The packet    */
/*   structure is of fixed length and contains preamble information. This   */
/*   routine returns the number of bytes available for user data in the     */
/*   packet while xn_pkt_data_pointer() returns the address of that         */
/*   data area.  The number of bytes returned assumes no IP or protocol     */
/*   options.                                                               */
/*                                                                          */
/*   For TCP, the value is the maximum segment size sent in the             */
/*   initial sync message, therefore, this routine should not               */
/*   be called until the connection has been established.                   */
/*                                                                          */
/*   For UDP, the socket has to be connected or the destination address     */
/*   must be passed as the parameter dest_ip_addr.                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/*   For a socket, the return value is the same for all packets             */
/*   so the function return value may be saved once for a                   */
/*   given socket and need not be called for every packet.  The only        */
/*   exception for UDP where a different destination address may            */
/*   lead to a different data length (i.e. due to different MTU values      */
/*   for the different interfaces).                                         */
/*                                                                          */
/* Returns:                                                                 */
/*   An integer indicating how many bytes are available in the user area of */
/*   a packet or 0 if an error was detected.                                */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

int xn_pkt_data_max(int sock, PFBYTE dest_ip_addr) 
{
PANYPORT pport;
int      ret_val;
#if (INCLUDE_UDP || INCLUDE_RAW)
PFBYTE   to;
PIFACE   pi;
#endif

    RTIP_API_ENTER(API_XN_PKT_DATA_MAX)

    pport = api_sock_to_port(sock);
    if (!pport)
        return(0);

    /* ******   */
    switch (pport->port_type)
    {
#if (INCLUDE_UDP || INCLUDE_RAW)
    case UDPPORTTYPE:
    case RAWPORTTYPE:
        if (dest_ip_addr)
            pi = rt_get_iface(dest_ip_addr, (PFBYTE)0, (PANYPORT)0, 
                              (BOOLEAN *)0);
        else
        {
            to = ((PUDPPORT)pport)->ip_connection.ip_dest;
            if (tc_cmp4(to, ip_nulladdr, 4)) 
            {
                set_errno(ENOTCONN);
                return(0);
            }
            pi = rt_get_iface(to, (PFBYTE)0, (PANYPORT)0, (BOOLEAN *)0);
        }

        if (!pi)
        {
            set_errno(EADDRNOTAVAIL);
            return(0);
        }

        ret_val = pi->addr.mtu - IP_TLEN_BYTES - pport->ip_option_len;
        if (pport->port_type == UDPPORTTYPE) 
            ret_val -= UDP_HLEN_BYTES;
        return(ret_val);
#else
        ARGSUSED_PVOID(dest_ip_addr);
#endif

    /* ******   */
#if (INCLUDE_TCP)
    case TCPPORTTYPE:
        /* must be connected to know mss from sync message   */
        if (tc_cmp4((((PTCPPORT)pport)->out_ip_temp.ip_dest), ip_nulladdr, 4)) 
        {
            set_errno(ENOTCONN);        
            return(0);
        }

        /* size is based on minimum of MSS and MTU */
        ret_val = (int)((pport)->iface->addr.mtu) - TCP_TLEN_BYTES - pport->ip_option_len;
        if (ret_val > (int)(((PTCPPORT)pport)->out.mss))
        {
            ret_val = (int)(((PTCPPORT)pport)->out.mss);
        }
        return(ret_val);
#endif

    default:
        /* Added to keep lint happy - there are only the 3 port types */
        break;
    }

    /* ******   */
    set_errno(EOPNOTSUPPORT);
    return(0);
}


/* ********************************************************************        */
/* xn_pkt_data_pointer() - Returns the address of the user area in a packet    */
/*                                                                             */
/* Implemented as a macro in rtip.h                                            */
/*                                                                             */
/* Summary:                                                                    */
/*   #include "rtip.h"                                                         */
/*                                                                             */
/*   PFBYTE xn_pkt_data_pointer(socket, msg, type)                             */
/*     int socket   - Socket returned by socket                                */
/*     DCU  msg     - Message structure returned from either                   */
/*                    xn_pkt_recv or xn_pkt_alloc                              */
/*     int type     - type of packet (INPUT_PKT, OUTPUT_PKT)                   */
/*                                                                             */
/* Description:                                                                */
/*   The high speed interface allows the user to copy data directly into       */
/*   a packet structure which may then be queued for sending. The packet       */
/*   structure is of fixed length and contains preamble information.           */
/*   This routine returns a pointer to the user data in the packet.            */
/*                                                                             */
/*   For send operations this returns the offset of the user data area and     */
/*   xn_pkt_data_max() returns the number of bytes that may be copied          */
/*   to it.                                                                    */
/*                                                                             */
/*   For receive operations, this returns the offset of the user data area and */
/*   xn_pkt_data_size() returns the number of valid bytes in the user          */
/*   data area.                                                                */
/*                                                                             */
/*   If type is INPUT_PKT, it is assumed the packet is already formatted       */
/*   and a pointer to the data area taking into account options and            */
/*   fragmentation is returned.                                                */
/*                                                                             */
/*   If type is OUTPUT_PKT, it is assumed the packet has not been              */
/*   formatted and a pointer to the data area assuming no options and          */
/*   no fragmentation is returned.                                             */
/*                                                                             */
/*   If type is OUTPUT_FRAG_PKT, it is assumed the only                        */
/*   formatting which has been done is the fragment fields, therefore,         */
/*   the pointer to the data area returned takes into consideration            */
/*   whether the packet is fragmented.                                         */
/*                                                                             */
/*   For more details see the RTIP Manual.                                     */
/*                                                                             */
/* Returns:                                                                    */
/*                                                                             */
/*   A pointer to the user data area in the packet or 0 if error               */
/*                                                                             */

PFBYTE xn_pkt_data_pointer(int sock, DCU msg, int type)           /*__fn__*/
{
PANYPORT pport;
int option_len;
PIPPKT pip;

    RTIP_API_ENTER(API_XN_DATA_POINTER)

    ARGSUSED_INT(type); /* keep compiler happy (will be needed when options */
                        /* supported)   */

    pport = api_sock_to_port(sock);
    if (!pport)
        return(0);

    if (!msg)
    {
        set_errno(EFAULT);
        return((PFBYTE)0);
    }

    /* determine length of IP options (in bytes)   */
    option_len = DCUTOPACKET(msg)->ip_option_len;
    if (type == INPUT_PKT)
    {
        pip = DCUTOIPPKT(msg);
        option_len = IP_HLEN(pip) - IP_HLEN_BYTES;
    }

    /* if fragment, but not first fragment then the packet does not   */
    /* have a protocol header                                         */
    if ( (type == INPUT_PKT) || (type == OUTPUT_FRAG_PKT) )
    {
        if (is_frag_not_first(msg))
            return( (PFBYTE)(DCUTODATA(msg) + IP_TLEN_BYTES + option_len) );
    }

    /* ******   */
    switch (pport->port_type)
    {
#if (INCLUDE_UDP)
    case UDPPORTTYPE:
        return( (PFBYTE)(DCUTODATA(msg) + UDP_TLEN_BYTES + option_len) );
#endif

#if (INCLUDE_RAW)
    case RAWPORTTYPE:
        /* raw packets do not have a protocol header   */
        return( (PFBYTE)(DCUTODATA(msg) + IP_TLEN_BYTES) );
#endif

#if (INCLUDE_TCP)
    case TCPPORTTYPE:
            return( (PFBYTE)(DCUTODATA(msg) + TCP_TLEN_BYTES + option_len) );
#endif

    default:
        /* Added to keep lint happy - there are only the 3 port types */
        break;
    }

    set_errno(EOPNOTSUPPORT);
    return(0);
}

/* ********************************************************************     */
/* pkt_data_size() - Return count of valid user byte in a received packet   */
/*                                                                          */
/*   This function examines the packet structure and returns the number of  */
/*   valid user bytes in the user data area of the current msg only (i.e    */
/*   it does not count any fragments which are linked to msg.               */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/*   Returns the number of valid user bytes in the user data area.          */
/*                                                                          */

int pkt_data_size(DCU msg)      /*__fn__*/
{
word dlen;
#if (INCLUDE_TCP)
    PTCPPKT  pt;   
    word     hlen;
#endif
PIPPKT  pip;

    pip = DCUTOIPPKT(msg);

    switch (pip->ip_proto)
    {
#if (INCLUDE_UDP)
    case PROTUDP:
        /* Get total packet length of current frag excluding IP header    */
        /* and IP options                                                 */
        dlen = net2hs(pip->ip_len);
        dlen = (word)(dlen - IP_HLEN(pip));  /* sub number of bytes in  */
                                             /* IP header   */

        /* sub out UDP header; UDP header is only on the first datagram   */
        /* received in a message; i.e. if not a frag packet or first      */
        /* fragmented packet, then it contains a UDP header               */
        if (!is_frag(msg) || !is_frag_not_first(msg))
            dlen = (word)(dlen - UDP_HLEN_BYTES);
        return(dlen);
#endif

#if (INCLUDE_TCP)
    case PROTTCP:
        pt = DCUTOTCPPKT(msg);  

        /* Get total packet length excluding IP header and IP options   */
        dlen = net2hs(pip->ip_len);
        dlen = (word)(dlen - IP_HLEN(pip));  /* sub number of bytes in IP header */

        /* Tcp header length in bytes                                   */
        /* i.e. ((x&0xf0)>>4)<<2); i.e.                                 */
        /*   - mask out lower 4 bits (reserved)                         */
        /*   - shift upper 4 bits to lower bits                         */
        /*   - convert #words to #bytes                               */
        /* which is equivalent to ((x&0xf0)>>2)                         */
        /* sub out TCP header; TCP header is only on the first datagram */
        /* received in a message; i.e. if not a frag packet or first    */
        /* fragmented packet, then it contains a TCP header             */
        if (!is_frag(msg) || !is_frag_not_first(msg))
        {
            hlen = (word) ((pt->tcp_hlen & 0xf0)>>2);  

            /* length in the data area of the TCP packet   */
            if (hlen > dlen)
                dlen = 0;
            else
                dlen = (word)(dlen - hlen);
        }
        return(dlen);

#endif
    default:
#if (INCLUDE_RAW)
        /* if none of the above, assume RAW socket;       */
        /* RAW Length it total length minus the IP header */
        dlen = net2hs(pip->ip_len);
        dlen = (word)(dlen - IP_HLEN(pip));  /* sub number of bytes  */
                                             /* in IP header   */
        return(dlen);
#else
        set_errno(EOPNOTSUPPORT);
        return(0);
#endif
    }
}


/* ********************************************************************      */
/* xn_pkt_data_size() - Return count of valid user byte in a received packet */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int  xn_pkt_data_size(msg, count_frag)                                  */
/*     DCU msg            - Message handle returned by xn_pkt_recv()         */
/*     BOOLEAN count_frag - specified whether should count any fragments     */
/*                          which are attached to msg                        */
/*                                                                           */
/*                                                                           */
/* Description:                                                              */
/*   This function examines the packet structure and returns the number of   */
/*   valid user bytes in the user data area.  If the parameter count_frags   */
/*   is TRUE, all fragments in the linked list are counted including the     */
/*   current msg.  If count_frags is FALSE, only the size of the current     */
/*   frag (msg) is counted.                                                  */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   The number of valid user bytes in the user data area.                   */
/*                                                                           */

int xn_pkt_data_size(DCU msg, BOOLEAN count_frags)      /*__fn__*/
{
#if (INCLUDE_UDP)
    PUDPPKT pu;
    word l;
#endif
PIPPKT  pip;
#if (INCLUDE_TCP || INCLUDE_RAW)
    int    dlen;
#endif

    RTIP_API_ENTER(API_XN_PKT_DATA_SIZE)

#if (!INCLUDE_FRAG && !INCLUDE_UDP)
    ARGSUSED_INT(count_frags);
#endif

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    if (!msg)
        return(set_errno(EFAULT));

    pip = DCUTOIPPKT(msg);

    switch (pip->ip_proto)
    {
#if (INCLUDE_UDP)
    case PROTUDP:
        pu = DCUTOUDPPKT(msg);

        if (count_frags)
        {
            /* Udp Length is the size of the data plus the udp header length (8)         */
            /* of the whole packet, therefore, subtract the header from the total length */
            l = net2hs(pu->udp_len);
            if (l >= UDP_HLEN_BYTES)
                return(l-UDP_HLEN_BYTES);
            else
                return(0);
        }
        else
        {
            return(pkt_data_size(msg));
        }
#endif

#if (INCLUDE_RAW)
    default:
#endif
#if (INCLUDE_TCP || INCLUDE_RAW)
    case PROTTCP:
#if (INCLUDE_FRAG)
        if (count_frags && is_frag(msg))
        {
            dlen = 0;
            while (msg)
            {
                dlen += pkt_data_size(msg);
                msg = DCUTOPACKET(msg)->frag_next;
            }
        }
        else
#endif
        {
            dlen = pkt_data_size(msg);
        }
        return(dlen);

#endif
#if (!INCLUDE_RAW)
    default:
        set_errno(EOPNOTSUPPORT);
        return(0);
#endif
    }
}

#endif

#if (INCLUDE_PKT_API)

/* ********************************************************************       */
/* xn_pkt_recv() - Wait for the next packet at a port                         */
/*                                                                            */
/* Implemented as a macro in rtip.h                                           */
/*                                                                            */
/* Summary:                                                                   */
/*   #include "rtip.h"                                                        */
/*                                                                            */
/*   DCU xn_pkt_recv(socket, wait_count)                                      */
/*     int socket              - Socket returned in socket                    */
/*     unsigned int wait_count - Wait this many ticks for a message packet    */
/*                               0 == 's None, RTIP_INF =='s forever          */
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   This routine waits at the port's input queue for the next packet to come */
/*   from the net. If a packet is already there it returns immediately. If no */
/*   packets arrive before wait_count expires it return (DCU) 0.              */
/*                                                                            */
/*   The aplication should use the functions xn_pkt_data_pointer() and        */
/*   xn_pkt_data_size() to access the data.                                   */
/*                                                                            */
/*   It is the application's job to release the packet. It must return it to  */
/*   the free pool by calling xn_pkt_free.                                    */
/*                                                                            */
/*   For more details see the RTIP Manual.                                    */
/*                                                                            */
/* Returns:                                                                   */
/*   A valid message pointer if data was received or zero on a timeout        */
/*   or error.                                                                */
/*                                                                            */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set   */
/*   by this function.  For error values returned by this function see        */
/*   RTIP Reference Manual.                                                   */
/*                                                                            */

/* THIS FUNCTION IS DEFINED AS A MACRO (SEE RTIP.H)   */


/* ********************************************************************       */
/* xn_pkt_recv_from() - Wait for the next packet at a port                    */
/*                                                                            */
/* Summary:                                                                   */
/*   #include "rtip.h"                                                        */
/*                                                                            */
/*   DCU xn_pkt_recv_from(socket, from, from_port, wait_count)                */
/*     int socket              - Socket returned in socket                    */
/*     PFBYTE from             - IP address of the target received from       */
/*     PFINT from_port         - Port number of the target received from      */
/*     unsigned int wait_count - Wait this many ticks for a message packet    */
/*                               0 == 's None, RTIP_INF =='s forever          */
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   This routine waits at the port's input queue for the next packet to come */
/*   from the net. If a packet is already there it returns immediately. If no */
/*   packets arrive before wait_count expires it return (DCU) 0.  It returns  */
/*   the address of the sender in from parameter.                             */
/*                                                                            */
/*   The application should use the functions xn_pkt_data_pointer() and       */
/*   xn_pkt_data_size() to access the data.                                   */
/*                                                                            */
/*   It is the application's job to release the packet. It must return it to  */
/*   the free pool by calling os_free_packet(msg).                            */
/*                                                                            */
/*   For more details see the RTIP Manual.                                    */
/*                                                                            */
/* Returns:                                                                   */
/*   A valid message pointer if data was received or zero on a timeout        */
/*   or error.                                                                */
/*                                                                            */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set   */
/*   by this function.  For error values returned by this function see        */
/*   RTIP Reference Manual.                                                   */
/*                                                                            */

DCU xn_pkt_recv_from(int socket, PFBYTE from, PFINT from_port, unsigned int wait_count)       /*__fn__*/
{
DCU msg;
PANYPORT pport;
#if (INCLUDE_UDP || INCLUDE_RAW)
PUDPPORT pu_port;
#endif

    RTIP_API_ENTER(API_XN_PKT_RECV)

#if (!INCLUDE_UDP && !INCLUDE_RAW)
    ARGSUSED_PVOID(from);
    ARGSUSED_PVOID(from_port);
#endif

    msg = (DCU) 0;

    pport = api_sock_to_port(socket);
    if (!pport)
        return((DCU)0);

    /* check if operation is illegal due to receive shutdown   */
    if (pport->port_flags & READ_SHUTDOWN)
    {
        set_errno(ESHUTDOWN);
        return((DCU)0);
    }

    /* ******   */
#if (INCLUDE_UDP || INCLUDE_RAW)
    if ( (pport->port_type == UDPPORTTYPE) ||
         (pport->port_type == RAWPORTTYPE) )
    {
        /* pport and pu_port are same port just cast as different types   */
        pu_port = (PUDPPORT)pport;

        if (from && from_port)   /* if recvfrom */
        {
            if ( !(pu_port->ap.port_flags & PORT_BOUND) )
            {
                set_errno(EINVAL);
                return((DCU)0);
            }
        }
        else                    /* if recv */
        {
            /* check if it is connected   */
            DEBUG_LOG("pkt_recv: ", LEVEL_3, IPADDR, pu_port->ip_connection.ip_dest, 0);
            if (tc_cmp4((pu_port->ip_connection.ip_dest), ip_nulladdr, 4)) 
            {
                set_errno(ENOTCONN);
                return((DCU)0);
            }
        }

        /* if no block and packet is not available, return error              */
        /* NOTE: pport and pu_port are same port just cast as different types */
        if ( !(pport->options & IO_BLOCK_OPT) &&
             !os_udp_pkt_avail(pu_port) )
        {
            set_errno(EWOULDBLOCK);              
            return((DCU)0);
        }

        /* get UDP input packet (can block in none available)   */
        msg = os_rcvx_udpapp_exchg(pu_port, (word)wait_count);
        if (!msg)
        {
            /* only an error if there is a wait count   */
            if (wait_count)
            {
                DEBUG_ERROR("os_rcvx_udpapp_exchg() timed out", 
                    NOVAR, 0, 0);
                set_errno(ETIMEDOUT);
            }
            return((DCU)0);
        }

        if (from  && from_port)
            tc_udp_pk_peer_address(msg, from, (PFINT)from_port);
        return(msg);
    }
    else
#endif

    /* ******   */
#if (INCLUDE_TCP)
    if (pport->port_type == TCPPORTTYPE) 
    {
        if (pport->options & SO_TCP_NO_COPY)
        {
            tc_tcp_read((PTCPPORT)pport, (PFBYTE)0, 0, (DCU  *)&msg, 
                        0, (word)wait_count);
            return(msg);
        }
    }
#endif
    
    /* ******   */
    set_errno(EOPNOTSUPPORT);
    return(msg);
}


/* ********************************************************************           */
/* xn_pkt_send() - Send data directly to a protocol port (unbuffered)             */
/*                                                                                */
/* Implemented as a macro in rtip.h                                               */
/*                                                                                */
/* Summary:                                                                       */
/*   #include "rtip.h"                                                            */
/*                                                                                */
/*   int xn_pkt_send(socket, msg, n, wait_count)                                  */
/*     int  socket             - Socket returned in socket                        */
/*     DCU  msg                - Message structure returned from  xn_pkt_alloc    */
/*     int  n                  - Reference bytes to send                          */
/*     unsigned int wait_count - In ticks.                                        */
/*                               TCP: Fail if all data in the packet              */
/*                               can't be deliver to the other side of            */
/*                               the socket in this many ticks.                   */
/*                               UDP: Fail if the packet can't be sent over       */
/*                               the interface in this many ticks. If wait_count  */
/*                               is zero the packet is queued for output and      */
/*                               success is returned immediately (asynchronous).  */
/*                                                                                */
/*                                                                                */
/* Description:                                                                   */
/*   See xn_pkt_send_to                                                           */
/*                                                                                */
/*   For more details see the RTIP Manual.                                        */
/*                                                                                */
/* Returns:                                                                       */
/*   0 if the packet was sent. -1 otherwise                                       */
/*                                                                                */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set       */
/*   by this function.  For error values returned by this function see            */
/*   RTIP Reference Manual.                                                       */
/*                                                                                */

/* THIS FUNCTION IS DEFINED AS A MACRO (SEE RTIP.H)   */



/* ********************************************************************            */
/* xn_pkt_send_to() - Send data directly to a protocol port (unbuffered)           */
/*                                                                                 */
/* Summary:                                                                        */
/*   #include "rtip.h"                                                             */
/*                                                                                 */
/*   int xn_pkt_send_to(socket, msg, n, to, to_port, wait_count)                   */
/*     int  socket             - Socket returned in socket                         */
/*     DCU  msg                - Message structure returned from  xn_pkt_alloc     */
/*     int  n                  - Reference bytes to send                           */
/*     PFBYTE to               - IP address of the target to send to (UDP only)    */
/*     int to_port             - Port number at the target to send to (UDP only)   */
/*     unsigned int wait_count - In ticks.                                         */
/*                               TCP: Fail if all data in the packet               */
/*                               can't be deliver to the other side of             */
/*                               the socket in this many ticks.                    */
/*                               UDP: Fail if the packet can't be sent over        */
/*                               the interface in this many ticks. If wait_count   */
/*                               is zero the packet is queued for output and       */
/*                               success is returned immediately (asynchronous).   */
/*                                                                                 */
/*                                                                                 */
/* Description:                                                                    */
/*   This function queues the packet on the port's output queue incurring          */
/*   minimal overhead. This is in contrast to xn_send_to() which copies            */
/*   data from the user's buffer before queueing.                                  */
/*   The packet must have been allocated by xn_pkt_alloc.                          */
/*                                                                                 */
/*   If the protocol is UDP and wait_count is 0 (asynchronous) the packet          */
/*   will be freed automatically after it is sent. Otherwise the user must         */
/*   free the packet after this routine returns by calling xn_pkt_free().          */
/*   The packet must have been bound and connected.                                */
/*                                                                                 */
/*   If the protocol is TCP the packet will be freed automatically after all       */
/*   the data has been acked.  NOTE: TCP will free the packet even if an error     */
/*   is detected.                                                                  */
/*                                                                                 */
/*   For TCP, the socket must have been bound.  For UDP it cannot be connected but */
/*   TCP ignores the destination ip address and port.                              */
/*                                                                                 */
/*    Note: For TCP wait_count determines how long to wait for each packet to be   */
/*          delivered, not the maximum time spent in the routine. The time         */
/*          spent inside the routine can be > wait_count. It is advisable to use   */
/*          xn_send() instead for TCP.                                             */
/*                                                                                 */
/*   For more details see the RTIP Manual.                                         */
/*                                                                                 */
/* Returns:                                                                        */
/*   0 if the packet was sent. -1 otherwise                                        */
/*                                                                                 */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set        */
/*   by this function.  For error values returned by this function see             */
/*   RTIP Reference Manual.                                                        */
/*                                                                                 */

int xn_pkt_send_to(int socket, DCU msg, int len,                     /*__fn__*/
                   PFBYTE to, int to_port, unsigned int wait_count)  /*__fn__*/
{
PANYPORT pport;
#if (INCLUDE_UDP || INCLUDE_RAW)
PIFACE   pi;
byte     send_to_addr[4];   /* could be actual ip dest or gateway ip dest */
BOOLEAN  set_prot_hdr;
int      dcu_flags;
#endif

    RTIP_API_ENTER(API_XN_PKT_SEND)

#if (!INCLUDE_UDP && !INCLUDE_RAW)
    ARGSUSED_INT(to_port);
    ARGSUSED_PVOID(to);
#endif

    pport = api_sock_to_port(socket);
    if (!pport)
        return(-1);

    /* check if operation is illegal due to send shutdown   */
    if (pport->port_flags & WRITE_SHUTDOWN)
        return(set_errno(ESHUTDOWN));

    if (!msg)
        return(set_errno(EFAULT));

    /* set up pointer to ip header and protocol header    */
    /* (options are not supported for xn_pkt_xxx)         */
    DCUTOPACKET(msg)->ip_option_len = 0;
    DCUSETUPPTRS(msg);

    /* ******   */
#if (INCLUDE_UDP || INCLUDE_RAW)
    if ( (pport->port_type == UDPPORTTYPE) ||
         (pport->port_type == RAWPORTTYPE) )
    {
        if (pport->port_type == UDPPORTTYPE)
            set_prot_hdr = TRUE;
        else
            set_prot_hdr = FALSE;

        if (wait_count)
            dcu_flags = PKT_FLAG_KEEP | PKT_FLAG_SIGNAL;
        else
            dcu_flags = PKT_FLAG_KEEP_ERROR;    /* free packet except upon error */

        /* if send, get IP addr and port from packet   */
        if (!to)
        {
            to_port = ((PUDPPORT)pport)->udp_connection.udp_dest;
            to = ((PUDPPORT)pport)->ip_connection.ip_dest;

            /* send must be connected   */
            if (tc_cmp4(to, ip_nulladdr, 4)) 
                return(set_errno(ENOTCONN));
        }

        if (!is_frag(msg))
        {
            /* set up the ETHER, IP and UDP headers except for lengths   */
            /* and checksums                                             */
            /* NOTE: for raw will not write UDP header                   */
            if (tc_udp_set_header((PUDPPORT)pport, msg, to, (word)to_port, 
                                  (PIFACE  *)&pi, send_to_addr, 
                                  set_prot_hdr, len, len))
            {
                return(-1);
            }

            /* Call packet send; sets up IP and UDP lengths and IP and   */
            /* UDP checksum fields before sending                        */
            /* 0 parameters for to and to_port signify send, not sendto  */
            return(tc_udp_pk_send(pi, (PFBYTE)send_to_addr, (PUDPPORT)pport, 
                                  msg, (word)len, (word)len, (word)wait_count,
                                  dcu_flags));
        }
        else
        {
#if (INCLUDE_FRAG)
            pi = rt_get_iface(to, (PFBYTE)send_to_addr, (PANYPORT)0, 
                              (BOOLEAN *)0);
            if (!pi)
            {
                DEBUG_LOG("xn_pkt_send - rt_get_iface failed", LEVEL_3, NOVAR, 0, 0);
                INCR_SNMP(IpOutNoRoutes)
                return(set_errno(EADDRNOTAVAIL));
            }

/* tbd: IP len and checksum                                                */
            /* fill in the UDP len and checksum and send out the fragments */
            return(ipf_send_udp_pkt(pi, send_to_addr, (PUDPPORT)pport, 
                                    msg, (word)len, (word)wait_count, 
                                    dcu_flags));
#else
            return(set_errno(EINVAL));
#endif
        }
    }
    else
#endif

    /* ******   */
#if (INCLUDE_TCP)
    if (pport->port_type == TCPPORTTYPE) 
    {
        if (pport->options & SO_TCP_NO_COPY)
        {
            /* if DCU is invalid or sending pkt larger than MTU value, error   */
            if ( !msg || (len > (int)((PTCPPORT)pport)->out.mss) )
            {
                DEBUG_ERROR("xn_pkt_send - TCP - len, out.mss = ", EBS_INT2,
                    len, ((PTCPPORT)pport)->out.mss);
                return(set_errno(EFAULT));
            }

            DCUTOPACKET(msg)->length = len + TCP_TLEN_BYTES;
            if (tc_tcp_write((PTCPPORT)pport, (PFBYTE)0, len, msg, 0, 
                             (word)wait_count) == len)
            {
                return(0);
            }
            else
                return(-1);
        }
    }
#endif

    /* ******                                                           */
    /* If we get here it failed either do to incorrect port type or TCP */
    /* port not in no copy mode                                         */
    return(set_errno(EOPNOTSUPPORT));
}

#endif

/* ********************************************************************   */
/* MEMORY ALLOCALTION                                                     */
/* ********************************************************************   */

/* ********************************************************************          */
/* xn_pkt_alloc() - Allocate a message buffer for the high speed interface       */
/*                                                                               */
/* Implemented as a macro in rtip.h                                              */
/*                                                                               */
/* Summary:                                                                      */
/*   #include "rtip.h"                                                           */
/*                                                                               */
/*   DCU xn_pkt_alloc(nbytes)                                                    */
/*      int nbytes - number of bytes in the data field of dcu to be              */
/*                   allocated                                                   */
/*                                                                               */
/* Description:                                                                  */
/*   The high speed interface allows data to be sent to a port with minimal      */
/*   data copying. The application copies data directly to the message structure */
/*   which is then placed directly on the output queue.                          */
/*                                                                               */
/*   For more details see the RTIP Manual.                                       */
/*                                                                               */
/* Returns:                                                                      */
/*   A valid message handle or 0 if no messages are available                    */
/*                                                                               */

DCU xn_pkt_alloc(int nbytes)                                    /*__fn__*/
{
DCU msg;
PIPPKT pip;

    RTIP_API_ENTER(API_XN_PKT_ALLOC)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
    {
        set_errno(ENOTINITIALIZED);
        return((DCU)0);
    }
#endif

    msg = os_alloc_packet(nbytes, USER_ALLOC);
    if (!msg)
    {
        set_errno(ENOPKTS);
        return((DCU)0);
    }

    /* set up pointer to protocol header and IP address    */
    /* (setup just in case using for xn_pkt_xxx interface) */
    /* NOTE: options not supported for xn_pkt_xxx          */
    DCUTOPACKET(msg)->ip_option_len = 0;
    DCUSETUPPTRS(msg);

    /* clear the packet; especially the fragoff field in the IP header   */
    /* (for send)                                                        */
    tc_memset(DCUTODATA(msg), 0, nbytes);
    pip = DCUTOIPPKT(msg);
    pip->ip_fragoff = 0;

    return(msg);

}

#if (INCLUDE_PKT_API)
/* ********************************************************************     */
/* xn_pkt_free() - frees a packet (DCU)                                     */
/*                                                                          */
/* Implemented as a macro in rtip.h                                         */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtip.h"                                                      */
/*                                                                          */
/*   int xn_pkt_free(msg)                                                   */
/*     DCU msg - packet to be freed                                         */
/*                                                                          */
/* Description:                                                             */
/*   Puts a packet on the free list so it can be allocated again.           */
/*                                                                          */
/*   For more details see the RTIP Manual.                                  */
/*                                                                          */
/* Returns:                                                                 */
/*   0 if successful; -1 if error                                           */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference Manual.                                                 */
/*                                                                          */

int xn_pkt_free(DCU msg)                                  /*__fn__*/
{

    RTIP_API_ENTER(API_XN_PKT_FREE)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    if (!msg)
        return(set_errno(EFAULT));

    os_free_packet(msg);
    return(0);
}
#endif /* INCLUDE_PKT_API */

#if (INCLUDE_SELECT)
/* *****************************************************                   */
/* USEFUL SELECT UTILITIES                                                 */
/* *****************************************************                   */
/* THE FOLLOWING 3 ROUTINES ARE USEFUL AFTER CALLING SELECT:               */
/* NOTE: select checks if the socket will block, i.e. it is ready or       */
/*       it is in an illegal state where call to read/write/connect/accept */
/*       will not block                                                    */
/* these routines check for legal states; it is useful to call select      */
/* until the socket will not block, then you may call these routines       */
/* to check the reason select returned ready                               */

/* ********************************************************************   */
/* xn_tcp_is_write - checks state of socket                               */
/*                                                                        */
/* Summary:                                                               */
/*   #include "rtip.h"                                                    */
/*                                                                        */
/*   BOOLEAN xn_tcp_is_write(int socket)                                  */
/*      int socket   -  Socket returned by socket                         */
/*                                                                        */
/* Description:                                                           */
/*                                                                        */
/*   Checks if the socket is in a legal state to write data to it.        */
/*                                                                        */
/*   For more details see the RTIP Manual.                                */
/*                                                                        */
/* Returns:                                                               */
/*   returns TRUE if the socket is a TCP socket and it is legal           */
/*   write data to it; returns FALSE if socket is not a TCP socket        */
/*   or not legal to write to the socket                                  */
/*                                                                        */

BOOLEAN xn_tcp_is_write(int sock)
{
PANYPORT pport;

    RTIP_API_ENTER(API_XN_TCP_IS_WRITE)

    pport = api_sock_to_port(sock);
    if (!pport)
        return(FALSE);

    if (pport->port_type == TCPPORTTYPE)
    {
        if (tc_is_write_state((PTCPPORT)pport))
               return(TRUE);
    }
    return(FALSE);
    
}

/* ********************************************************************   */
/* xn_tcp_is_read - checks state of socket                                */
/*                                                                        */
/* Summary:                                                               */
/*   #include "rtip.h"                                                    */
/*                                                                        */
/*   BOOLEAN xn_tcp_is_read(int socket)                                   */
/*      int socket   -  Socket returned by socket                         */
/*                                                                        */
/* Description:                                                           */
/*                                                                        */
/*   Checks if the socket is in a legal state to read data to it.         */
/*                                                                        */
/*   For more details see the RTIP Manual.                                */
/*                                                                        */
/* Returns:                                                               */
/*   returns TRUE if the socket is a TCP socket and it is legal           */
/*   read data to it; returns FALSE if socket is not a TCP socket         */
/*   or not legal to read to the socket                                   */
/*                                                                        */

BOOLEAN xn_tcp_is_read(int sock)
{
PANYPORT pport;

    RTIP_API_ENTER(API_XN_TCP_IS_READ)

    pport = api_sock_to_port(sock);
    if (!pport)
        return(FALSE);

    if ( pport && (pport->port_type == TCPPORTTYPE) )
    {
        if (tc_is_read_state((PTCPPORT)pport))
               return(TRUE);
    }
    return(FALSE);
    
}

/* ********************************************************************   */
/* xn_tcp_is_connect - checks state of socket                             */
/*                                                                        */
/* Summary:                                                               */
/*   #include "rtip.h"                                                    */
/*                                                                        */
/*   BOOLEAN xn_tcp_is_connect(int socket)                                */
/*      int socket   -  Socket returned by socket                         */
/*                                                                        */
/* Description:                                                           */
/*                                                                        */
/*   Checks if the socket is connected.                                   */
/*                                                                        */
/*   For more details see the RTIP Manual.                                */
/*                                                                        */
/* Returns:                                                               */
/*   returns TRUE if the socket is a connected TCP socket.                */
/*   returns FALSE if socket is not a connected TCP socket.               */
/*                                                                        */

BOOLEAN xn_tcp_is_connect(int sock)
{
PANYPORT pport;
PTCPPORT tport;

    RTIP_API_ENTER(API_XN_TCP_IS_CONNECT)

    pport = api_sock_to_port(sock);
    if (!pport)
        return(FALSE);

    tport = (PTCPPORT)pport;
    if (pport->port_type == TCPPORTTYPE)
    {
        /* if the connection is established, it could be in one of the   */
        /* following states:                                             */
        /*    EST        - established                                   */
        /*    CWAIT      - established and remote host did a closesocket */
        /*    FW1 or FW2 - established and local host did a closesocket  */
        if ((tport->state == TCP_S_EST) || (tport->state == TCP_S_CWAIT) ||
            (tport->state == TCP_S_FW1) || (tport->state == TCP_S_FW2) )
               return(TRUE);
    }
    return(FALSE);  
}
#endif      /* INCLUDE_SELECT */

/* ********************************************************************   */
/* ERRNO ROUTINES                                                         */
/* ********************************************************************   */

/* ********************************************************************   */
/* xn_getlasterror() - get errno for the calling task                     */
/*                                                                        */
/* Summary:                                                               */
/*   #include "rtip.h"                                                    */
/*                                                                        */
/*   int xn_getlasterror(void)                                            */
/*                                                                        */
/* Description:                                                           */
/*    Returns last errno for the calling task.                            */
/*                                                                        */
/* Returns:                                                               */
/*    Returns errno or -1 upon error                                      */
/*                                                                        */

int xn_getlasterror(void)    /*__fn__*/
{
    RTIP_API_ENTER(API_XN_GETLASTERROR)
    return task_errno[ks_get_task_index()];
}

/* ********************************************************************   */
/* xn_geterror_string() - get string for specified errno                  */
/*                                                                        */
/* Summary:                                                               */
/*   #include "rtip.h"                                                    */
/*                                                                        */
/*   PFCCHAR xn_geterror_string(void)                                     */
/*                                                                        */
/* Description:                                                           */
/*    Returns string representation for errno_val.  The errno_val         */
/*    is returned by xn_getlasterror().                                   */
/*                                                                        */
/* Returns:                                                               */
/*    Returns the errno string or a warning message if errno not found    */
/*                                                                        */

PFCCHAR xn_geterror_string(int errno_val)   /* __fn__ */
{
#if (INCLUDE_ERRNO_STR)
int i;
#endif

    RTIP_API_ENTER(API_XN_GETERROR_STRING)

	/* WHF 10May2000 Handle no error case sensibly */
	if (errno_val == (0+RTIP_ERRNO))
	{
		return "(no error)";
	}
	
    /* Search errno table for string which describes the errno   */
#if (INCLUDE_ERRNO_STR)
    for (i=0; ; i++)
    {
        if (error_strings_ptr[i].errno_val == 0)
            break;
        if (errno_val == error_strings_ptr[i].errno_val)
            return((PFCCHAR)error_strings_ptr[i].errno_string);
    }
#else
    ARGSUSED_INT(errno_val);
#endif
    return(bad_errno_string);
}


#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
/* ********************************************************************                */
/* xn_ip_set_option() - Change an IP option associated with an UDP or TCP socket port. */
/*                                                                                     */
/* Summary:                                                                            */
/*   #include "socket.h"                                                               */
/*                                                                                     */
/*   int xn_ip_set_option(socket, option_name, option_value, optionlen)                */
/*     int socket                - socket returned by socket                           */
/*     int option_name           - options                                             */
/*     PFCCHAR option_value      - buffer which contains values for option             */
/*     int optionlen             - length of option_value                              */
/*                                                                                     */
/* Description:                                                                        */
/*   Allows application set the following IP options associated with a socket:         */
/*      SO_LOOSE_ROUTE_OPTION:                                                         */
/*         option value is of type struct route_info (PROUTE_INFO)                     */
/*      SO_TIMESTAMP_OPTION:                                                           */
/*      SO_RECORD_ROUTE_OPTION:                                                        */
/*         option value is of type int                                                 */
/*      SO_STRICT_ROUTE_OPTION:                                                        */
/*         option value is of type struct route_info (PROUTE_INFO)                     */
/*                                                                                     */
/*      NOTE: when xn_ip_set_option is called, the route_addresses are not             */
/*            copied off into RTIP data area but the address is saved,                 */
/*            therefore, the route_addresses should not be changed by                  */
/*            the application while the routing option is on                           */
/*      NOTE: only one route IP option can be in effect; for example                   */
/*            if the LOOSE route option is turned on and xn_ip_set_option              */
/*            is called to turn on RECORD route, then LOOSE route                      */
/*            will be turned off                                                       */
/*                                                                                     */
/*   For more details see the RTIP Manual.                                             */
/*                                                                                     */
/* Returns:                                                                            */
/*   0 if option set successfully.                                                     */
/*   -1 if an error occurred.                                                          */
/*                                                                                     */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set            */
/*   by this function.  For error values returned by this function see                 */
/*   RTIP Reference Manual.                                                            */
/*                                                                                     */

int xn_ip_set_option(int sock, int option_name,           /*__fn__*/
                     PFCCHAR option_value, int optionlen)   /*__fn__*/
{
PANYPORT pport;
PROUTE_INFO proute;

    RTIP_API_ENTER(API_SETSOCKOPT)

    pport = api_sock_to_port(sock);
    if (!pport)
        return(-1);

    if (!option_value)
        return(set_errno(EFAULT));

    switch (option_name)
    {
    case SO_RECORD_ROUTE_OPTION:
        if (optionlen != (int)sizeof(int))
            return(set_errno(EFAULT));

        if (*((PFINT)option_value) == 0)
        {
            /* turn option off   */
            pport->ip_options &= ~(word)option_name;
            return(0);
        }
        else
        {
            /* turn option on but only allow one of the route options   */
            pport->ip_options = pport->ip_options & 
                ~(SO_LOOSE_ROUTE_OPTION | SO_RECORD_ROUTE_OPTION | 
                  SO_STRICT_ROUTE_OPTION);

            pport->ip_options |= (word)option_name;
        }
        break;

    case SO_LOOSE_ROUTE_OPTION:
    case SO_STRICT_ROUTE_OPTION:
        if (optionlen != (int)sizeof(ROUTE_INFO))
            return(set_errno(EFAULT));

        proute = (PROUTE_INFO)option_value;
        if (proute->route_len == 0)
        {
            /* turn option off   */
            pport->ip_options &= ~(word)option_name;
            return(0);
        }
        else
        {
            /* turn option on but only allow one of the route options   */
            pport->ip_options = pport->ip_options & 
                ~(SO_LOOSE_ROUTE_OPTION | SO_RECORD_ROUTE_OPTION | 
                  SO_STRICT_ROUTE_OPTION);

            pport->ip_options |= (word)option_name;
        }
        break;

    default:
        break;
    }

    return(ip_set_option(pport, option_name, option_value));
}

#endif      /* INCLUDE_IPV4 && INCLUDE_IP_OPTIONS */


#if (INCLUDE_ARP)
/* ********************************************************************      */
/* xn_arp_send() - Sends a gratuitous arp                                    */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtip.h"                                                       */
/*                                                                           */
/*   int xn_arp_send(interface_no)                                           */
/*      int interface_no - interface number returned by xn_interface_open or */
/*                         xn_interface_atach                                */
/*                                                                           */
/* Description:                                                              */
/*                                                                           */
/*   Broadcasts an ARP request to all hosts on the network using its own     */
/*   IP address as the sender and target protocol address in order to force  */
/*   all other hosts on the network to update the entry in their ARP cache   */
/*   for this IP address.                                                    */
/*                                                                           */
/*   For more details see the RTIP Manual.                                   */
/*                                                                           */
/* Returns:                                                                  */
/*   0 if successful or -1 if an error was detected                          */
/*                                                                           */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set  */
/*   by this function.  For error values returned by this function see       */
/*   RTIP Reference Manual.                                                  */
/*                                                                           */

int xn_arp_send(int interface_no)
{
PIFACE pi;
      
    RTIP_API_ENTER(API_XN_ARP_SEND)

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
       return(set_errno(ENOTINITIALIZED));
#endif

    pi = tc_ino2_iface(interface_no, SET_ERRNO);
    if (!pi)
       return(-1);

    DEBUG_LOG("Arp send", LEVEL_3, NOVAR, 0, 0);
    return(tc_arp_send(pi, pi->addr.my_ip_addr));
}

#endif /* INCLUDE_ARP */

