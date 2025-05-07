/*                                                                         */
/* RTIP.H  - RTIP header file                                              */
/*                                                                         */
/*   EBS - RTIP                                                            */
/*                                                                         */
/*   Copyright Peter Van Oudenaren , 1993                                  */
/*   All rights reserved.                                                  */
/*   This code may not be redistributed in source or linkable object form  */
/*   without the consent of its author.                                    */
/*                                                                         */
/*    Module description:                                                  */
/*        This file contains prototypes constants and structure            */
/*        declarations required to build RTIP libraries and applications.  */
/*        There should be no need to change values in this file            */
/*        configuration values are in xnconf.h                             */
/*                                                                         */

#ifndef __RTIP__
#define __RTIP__ 1

#define ZERO_TIMEOUT	0
extern byte * ERR;

#define DHCP_RENEW_NO_BLOCK 1


#define RTIP_VERSION 25     /* RTIP version 2.5 */

/* enables using code as DLL            */
/* NOTE: the same define in in socket.h */
/*#define   __stdcall __export   SOCKAPI_   */

/* *********************************************************************   */
#define BUILD_BINARY 0      /* set to 1 to build binary version */

/* *********************************************************************   */
#define INCLUDE_IPV4 1      /* DO NOT CHANGE */
#define INCLUDE_IPV6 0      /* NOT SUPPORTED YET */

/* *********************************************************************   */
/* CHECK CONFIGURATION DEFINES                                             */
/* *********************************************************************   */
#if (defined(INCLUDE_WEB)        || defined(INCLUDE_FTP)        || \
     defined(INCLUDE_TELNET_SRV) || defined(INCLUDE_TELNET_CLI) || \
     defined(INCLUDE_DHCP_SRV)   || defined(INCLUDE_DHCP_CLI)   || \
     defined(INCLUDE_SMTP)       || defined(INCLUDE_POP3))
#if (!INCLUDE_TCP)
#error: INCLUDE_TCP must be turned on
#endif
#endif

#if (defined(INCLUDE_NFS_CLI) || defined(INCLUDE_TFTP) || defined(INCLUDE_SNMP))
#if (!INCLUDE_UDP)
#error: INCLUDE_UDP must be turned on
#endif
#endif

#if (!INCLUDE_UDP && INCLUDE_RAW)
#error: UDP must be on for RAW to be on.
#endif

#if (INCLUDE_TCP)
#if (!INCLUDE_TCP_NO_COPY && !INCLUDE_TCP_COPY)
#error TCP: copy or no copy must be on.
#endif
#define PROCESS_ALL 0       /* Controls tc_ip_interpret() - MUST be 0 for UCOS */
#define TCP_WAIT_SEND 0     /* Process all input before sending */
#endif      /* INCLUDE_TCP */

#if ((INCLUDE_ROUTING_TABLE == 0) && (CFG_NIFACES > 1))
#error: INCLUDE_ROUTINE_TABLE must be on if more than 1 interface
#endif

#if (INCLUDE_IGMP && INCLUDE_IGMP_V2)
#error: Both INCLUDE_IGMP and INCLUDE_IGMP_V2 are set
#endif


/* *********************************************************************   */
/* GENERAL DEFINES                                                         */
/* *********************************************************************   */

#define DEBUG_SEND_NO_BLOCK 0       /* set to aid in debug of xmitting */
                                    /* packets thru the IP layer   */
                                    /* i.e. turns on DEBUG_ERRORs  */

/* add-ons use xn_pkt API calls instead of socket calls;   */
/* WARNING: this is not supported                          */
#if (INCLUDE_PKT_API)
#define USE_PKT_API 0   /* DO NOT CHANGE */
#else
#define USE_PKT_API 0   
#endif

/* Structure copy causes call to memcpy(), and we can't have that on   */
/* SH1 platform                                                        */
#define STRUCT_COPY(x, y) tc_movebytes((PFBYTE)&(x), (PFBYTE)&(y), sizeof(y))   

/* address comparison   */
#define ADDR_GR_EQUAL(addr1, addr2) ( (dword)addr1 >= (dword)addr2 ) 

#define IP_ALEN  4              /* number of bytes in an IP address */
#define ETH_ALEN 6              /* number of bytes in an ETHERNET address */
#define ETHER_ALEN     ETH_ALEN /* number of bytes in an ETHERNET address */
#define ETHER_ADDR_LEN ETH_ALEN /* number of bytes in an ETHERNET address */

#define MAX_ETHERSIZE  1514   /* maximum number of bytes in ETHERNET packet */



/* *********************************************************************   */
/* POS_LIST                                                                */
/* *********************************************************************   */

#define ZERO_OFFSET     0

typedef struct os_list 
{
    struct os_list  *pnext;
    struct os_list  *pprev;
} OS_LIST;
typedef struct os_list  * POS_LIST;   /* head of list */


/* *********************************************************************   */
/* DCU DEFINES                                                             */
/* *********************************************************************   */

#define DCUTOPACKET(X)   (X)
#define DCUTOCONTROL(X)  (X)->ctrl

#define DCUTODATA(X)     ((X)->data)
#define DCUTOUDPDATA(X)  ((PFBYTE) ((X)->data + \
                                    (X)->ip_option_len + UDP_TLEN_BYTES))
#define DCUTOTCPOPT(X)   ((PFBYTE) ((X)->data + \
                                    (X)->ip_option_len + TCP_TLEN_BYTES))

/* macros which assume PROTOCOL pointers are set up   */
#define DCUTOIPPKT(X)    ( (PIPPKT)  ((X)->inet.ptr) )
#define DCUTOICMPPKT(X)  ( (PICMPPKT)((X)->prot.ptr) )
#define DCUTOIGMPPKT(X)  ( (PIGMPPKT)((X)->prot.ptr) )
#define DCUTOTCPPKT(X)   ( (PTCPPKT) ((X)->prot.ptr) )
#define DCUTOUDPPKT(X)   ( (PUDPPKT) ((X)->prot.ptr) )

/* macros which calculate PROTOCOL pointers   */
#define DCUTOETHERPKT(X) ( (PETHER)  ((X)->data) )
#define DCUTOARPPKT(X)   ( (PARPPKT) ((X)->data + ETH_HLEN_BYTES) )

#define DCUTOPROTPKT(X)  ( (X)->data + (X)->ip_option_len + IP_TLEN_BYTES )

#define DCUDATA(X)       ((X)->data)

/* macro to setup PROTOCOL pointers for ETHERNET (assumes ip_option_len setup)   */
#define DCUSETUPIP(msg) \
    DCUTOPACKET(msg)->inet.ptr = DCUTODATA(msg) + ETH_HLEN_BYTES;   

#define DCUSETUPPROT(msg)   \
    DCUTOPACKET(msg)->prot.ptr = DCUTOPROTPKT(msg);

#define DCUSETUPPTRS(msg)   \
    DCUSETUPIP(msg)         \
    DCUSETUPPROT(msg)   


/* copy DCU (from) to DCU to; flags are set up to not keep and not signal   */
#define COPY_DCU_FLAGS(to, from)                                                \
    tc_movebytes(DCUTODATA(to), DCUTODATA(from), DCUTOPACKET(from)->length);\
    DCUTOCONTROL(to).dcu_flags = NO_DCU_FLAGS;                              \
    DCUTOPACKET(to)->length = (word)DCUTOPACKET(from)->length;               

#define GUARD_PACKET 0      /* set to 1 to include code to guard the */
                            /* end of PACKET which is connected to             */
                            /* DCU; a fixed pattern will be stored             */
                            /* at the end of the packet and each time          */
                            /* a DCU is freed the guard will be checked        */
                            /* to ensure it has not been changed;              */
                            /* if turned on set a break point at break_guard() */
                            /* which will be called if the guard is corrupted  */
#if (GUARD_PACKET)
#define PKT_GUARD_SIZE 16
#else
#define PKT_GUARD_SIZE 0    /* DO NOT CHANGE */
#endif


/* *********************************************************************   */
/* ******    Pointers to socket structures                         *****   */
/* *********************************************************************   */
#define PUDPPORT  struct _udpport  *
#define PTCPPORT  struct _tcpport  *
#define PANYPORT  struct _anyport  *
typedef struct _iface  * PIFACE;



/* *********************************************************************   */
/* ******    Control structures                                    *****   */
/* *********************************************************************   */

/* OS specific packet control structure. Objects in this structure are touched   */
/* only by the os specific porting layer                                         */
typedef struct _os_packet_control 
{
#define PACKET_OFFSET       0
#define TCP_WINDOW_OFFSET   1
#define TCP_OOO_OFFSET      2
#define OUTPUT_LIST_OFFSET  2
#if (INCLUDE_XMIT_QUE)
#define XMIT_LIST_OFFSET    2
#endif
    OS_LIST list1;          /* Must be at the beginning of the DCU; */
                            /* pointer to next or previous DCU on    */
                            /* free list, arp cache, udp exchange,   */
                            /* input list, ip exchange etc.          */
    OS_LIST list2;          /* Must be second entry of the DCU; */
                            /* pointer to next and previous DCU on    */
                            /* TCP window                             */
    OS_LIST list3;          /* Must be third entry of the DCU; */
                            /* pointer to next and previous DCU on TCP   */
                            /* out of order list, output list            */

#if (INCLUDE_TRK_PKTS)
    int      index;         /* packet number  */
    int      requestor;     /* who alloced the packet */
#define IN_NO_LIST          -1
#define IN_FRAG_LIST        1
#define IN_OUT_WIN_LIST     2
#define IN_IN_WIN_LIST      3
#define IN_IP_LIST          4
#define IN_UDP_LIST         5
#define IN_PING_LIST        6
#define IN_INPUT_LIST       7
#define IN_ARP_LIST         8
#define IN_RS232_LIST       9
#define IN_FREE_LIST        10
#define IN_OOO_LIST         11
#define OUT_OOO_LIST        12
    int    list_id;
#endif

    /* Flag values (saved based upon parameter to tc_netwrite and other   */
    /* flags related to outputing packets)                                */
    /* NOTE: PKT_FLAG_SIGNAL and PKT_FLAG_KEEP_ERROR do not work in       */
    /*       conjunction but we never use that combination                */
    #define NO_DCU_FLAGS        0x0000  /* No flags are set  */
    #define PKT_FLAG_KEEP       0x0001  /* Don't discard after sending if set */
    #define PKT_FLAG_KEEP_ERROR 0x0002  /* Don't discard on error; */
                                        /* only used if API will return       */
                                        /* the error, i.e. for tc_release_msg */
                                        /* which is called after the          */
                                        /* packet has been xmitted, this is   */
                                        /* equivalent to NO_DCU_FLAGS         */
    #define PKT_FLAG_SIGNAL     0x0004  /* Signal "sem (below)" after sending */
    /* flags used to ensure packet not freed before it is output   */
    #define PKT_SEND_IN_PROG    0x0008  /* packet on output list */
    #define PKT_FREE            0x0010  /* packet freed but not sent yet */
    /* flags used signal IP layer of event   */
    #define CLOSE_IFACE         0x0020  /* IP task will close interface  */
                                        /* when output que empties   */
    #define MODEM_DROP          0x0040  /* IP task will process modem */
                                        /* drop by calling callback routine   */
    int  dcu_flags;                         

    PIFACE pi_out;                  /* Send to this iface (saved in case put */
                                    /* on arp cache)   */
    PANYPORT port;                  /* port associated with the packet; */
                                    /* 1) arp layer: if this packet is     */
                                    /*    from a UDP or TCP port           */
                                    /*    further port specific            */
                                    /*    processing is needed (such as    */
                                    /*    signalling the socket etc. etc)  */
                                    /*    NOTE: the packet is stored on    */
                                    /*    the arp cache                    */
                                    /* 2) out of order processing: if      */
                                    /*    run out of DCUs, scarfs one from */
                                    /*    the out of order list            */
} OS_PACKET_CTRL;

/* ********************************************************************   */
/* free DCU depending upon dcu_flags; this is used to determine whether   */
/* to free the DCU when if an error occurs, this error will be returned   */
/* to the application                                                     */
/* NOTE: xn_pkt_send will set PKT_FLAG_KEEP_ERROR this for UDP when       */
/*       wait count is 0                                                  */
/* NOTE: tc_release_msg will not check PKT_FLAG_KEEP_ERROR since the      */
/*       API will already have returned if PKT_FLAG_KEEP_ERROR is         */
/*       set                                                              */
#define FREE_DCU(msg, dcu_flags)                                            \
    if (!(dcu_flags & PKT_FLAG_KEEP) && !(dcu_flags & PKT_FLAG_KEEP_ERROR))     \
        os_free_packet(msg);        /* Free message */


/* ********************************************************************   */
/* set up protocols which use exchange                                    */
#if (INCLUDE_UDP || INCLUDE_RAW || INCLUDE_PING)
#define USE_PORT_EXCHANGE 1
#else
#define USE_PORT_EXCHANGE 0
#endif

/* OS specific port control structure. Objects in this structure are touched   */
/* only by the os specific porting layer                                       */
typedef struct _os_port_control 
{
    OS_LIST  list;          /* Must be at the beginning of the DCU; */
                            /* pointer to next socket on Free list, PING,   */
                            /* list, or various TCP or UDP lists            */
#if (USE_PORT_EXCHANGE)
    POS_LIST exch_list[1];  /* UDP/PING input packet exchange,  */
                            /* 0 = UDP, 0 = PING                   */
                            /* this works since PING uses a socket */
#endif
    int      index;         /* port number  */
    int      sent_status;   /* If port is waiting for ARP to complete it */
                            /* checks here for the result after being    */
                            /* signaled                                  */
                            /*   0 = success;                            */
                            /*   nonzero = failure = value of errno      */
    int      read_status;   /* If port is waiting for input data it */
                            /* checks here for the result after being    */
                            /* signaled                                  */
                            /*   0 = success;                            */
                            /*   nonzero = failure = value of errno      */
    int      write_status;  /* If port is waiting for output data to be acked */
                            /* it checks here for the result after be   */
                            /*   0 = success;                           */
                            /*   nonzero = failure = value of errno     */
    PANYPORT select_root;   /* points to the first socket in the group if */
                            /* this socket is in a select group. Only    */
                            /* valid during a select call.               */
    #define WRITE_SELECT     0x01
    #define READ_SELECT      0x02
    #define EXCEPTION_SELECT 0x04
    int     select_flags;   /* lets os layer know which event select is  */
                            /* waiting to be signalled   */
    int     rtip_errno;     /* errno value for port; used by os layer and */
                            /* by tc_tcp_interpret   */
} OS_PORT_CONTROL;

/* ********************************************************************   */
/* OS specific arp cache control structure. Objects in this structure     */
/* are touched only by the os specific porting layer                      */
typedef struct _os_arpc_control 
{
    POS_LIST msg_list;      /* Queue for outgoing packets awaiting  */
                            /* resolution                               */
                            /* When resolved they are dequeued and sent */
} OS_ARPC_CONTROL;

/* ********************************************************************   */
/* OS specific interface control structure. Objects in this structure     */
/* are touched only by the os specific porting layer                      */
typedef struct _os_iface_control 
{
    int      index;
    POS_LIST exch_list[1];    /* 0 == IP  */
    POS_LIST list_output;     /* Packets which need to be sent */
#if (INCLUDE_XMIT_QUE)
    POS_LIST list_xmit;       /* Packets which xmit has started */
#endif
    POS_LIST list_input;      /* Packets recieved by driver ISR layer */
                              /* but not yet placed on the ip exchange   */
#if (INCLUDE_PING)
    POS_LIST root_ping_ports; /* List of ports waiting for PING response */
#endif

#if (defined(INCLUDE_PPP))
    #define PPP_SIGNAL_SUCCESS  1
    #define PPP_SIGNAL_FAIL     2
    int      signal_status;   /* status send to xn_lcp_open() which */
                              /* set the PPP signal   */
#endif
} OS_IFACE_CONTROL;



/* *********************************************************************   */
/* ******     PROTOCOL FRAMES as they appear "on the wire"  ************   */
/* ******     Note that the structures are nested. with     ************   */
/* ******     ethernet at the lowest layer.                 ************   */
/* ******     This makes the implementation ethernet        ************   */
/* ******     specific or at least the transport layer      ************   */
/* ******     must emulate ethernet at the driver layer     ************   */
/* ******     see slip and ppp for examples                 ************   */
/* *********************************************************************   */

/* Protocol frames   */

/* ******                            */
/* Ethernet protocol frame structure */
#define ETH_HLEN_BYTES 14

typedef struct _ether 
{
    byte eth_dest[ETH_ALEN];    /* where the packet is going  */
    byte eth_source[ETH_ALEN];  /* who it came from           */
    word eth_type;              /* Ethernet packet type. Big (68000) endian.  */
                                /* off net   */
} ETHER;
typedef ETHER  * PETHER;
typedef ETHER ETHERPKT;

/* ******                       */
/* Arp protocol frame structure */

#define ARP_HLEN_BYTES 28

typedef struct _arppkt 
{
    word    ar_hw_type;
    word    ar_pr_type;
    byte    ar_hw_len;
    byte    ar_pr_len;
    word    ar_opcode;

    /* These fields are wired for IP over Ethernet. The sizes are   */
    /* actually variable length depending on the values above.      */
    byte    ar_sha[ETH_ALEN];    /* Sender's hardware address  */
    byte    ar_spa[IP_ALEN];     /* Sender's protocol address  */
    byte    ar_tha[ETH_ALEN];    /* Target's hardware address  */
    byte    ar_tpa[IP_ALEN];     /* Target's protocol address  */
} ARPPKT;
typedef struct _arppkt  * PARPPKT;

/* ******                      */
/* ip protocol frame structure */

#define IPV4 4      /* ip_verlen field (hi order 4 bytes) for IPV4 */
#define IPV6 6      /* ipv6_verlen field (hi order 4 bytes) for IPV6 */

/* Classful Addressing: If the first octet of the address, ANDed with
   the mask gives the class value, then the address is of that class */
#define IP_CLASS_A_MASK 0x80
#define IP_CLASS_A      0x00
#define IP_CLASS_B_MASK 0xc0
#define IP_CLASS_B      0x80
#define IP_CLASS_C_MASK 0xe0
#define IP_CLASS_C      0xc0
#define IP_CLASS_D_MASK 0xf0
#define IP_CLASS_D      0xe0  /* multicast addresses */
#define IP_CLASS_E_MASK 0xf0
#define IP_CLASS_E      0xf0  /* reserved */


#define IP_ISMCAST_ADDR(X)  (((X) & IP_CLASS_D_MASK) == IP_CLASS_D)

#define IP_LOOP_ADDR  0x7f      /* most significant byte of loopback addr */
                                /* least significant 3 bytes are don't care   */
#define ip_broadaddr  ip_ffaddr /* broadcast address */

#define IP_HLEN_BYTES 20        /* min num of bytes in IP header */
#define IP_TLEN_BYTES (IP_HLEN_BYTES+ETH_HLEN_BYTES)

/* macros to determine number of bytes in an IP header; converts number   */
/* of dwords (32-bit words) to number of bytes                            */
#define IP_HLEN(pip)     ((pip->ip_verlen&0x0f)<<2) 

typedef struct _ippkt 
{
    byte    ip_verlen;          /* 4 hi bits == version, lo 4 == length */
                                /* len includes options (# 32 bit words)   */
    byte    ip_tos;             /* service type */
    word    ip_len;             /* total len(including options + data (# bytes)) of */
                                /* of packet   */
    word    ip_id;              /* */
    word    ip_fragoff;         /* 3 hi bits == flags, lo 13 == frag offset */
    byte    ip_ttl;             /* time to live */
    byte    ip_proto;           /* protocol i.e. TCP, UDP */
    word    ip_cksum;           /* header checksum */
    byte    ip_src[IP_ALEN];
    byte    ip_dest[IP_ALEN]; 

    /* IP options and padding (if any) are here   */
    #define END_OF_LIST_OPTION  0   /* end of list */
    #define LOOSE_ROUTE_OPTION  3   /* loose source route */
    #define TIMESTAMP_OPTION    4   /* timestamp */
    #define RECORD_ROUTE_OPTION 7   /* record route */
    #define STRICT_ROUTE_OPTION 9   /* strict source route */
#if (INCLUDE_IGMP_V2)
    #define ROUTER_ALERT_OPTION 0x94 /* router alert Type 1|00|10100 */
                                     /* copied flag = 1, option class = 0   */
                                     /* option number = 20                  */
    #define ROUTER_ALERT_LEN    4
#endif

} IPPKT;
typedef IPPKT  * PIPPKT;

/* ******                       */
/* udp protocol frame structure */

#define UDP_HLEN_BYTES 8        /* UDP header len in units of bytes */
#define UDP_TLEN_BYTES (UDP_HLEN_BYTES+IP_HLEN_BYTES+ETH_HLEN_BYTES)

typedef struct _udp 
{
    word    udp_source;         /* Source port bound to */
    word    udp_dest;           /* Destination port connected to */
    word    udp_len;            /* Length of data to follow */
    word    udp_chk;            /* checksum */
} UDPPKT;
typedef UDPPKT  * PUDPPKT;


/* ******                       */
/* tcp protocol frame structure */

#define TCP_HLEN_SFT   (5<<4) /* TCP header len with no options in units of bytes */
                              /* shifted to proper bits in field in packet   */
#define TCP_HLEN_BYTES   20   /* number of bytes in TCP header */
#define TCP_TLEN_BYTES (TCP_HLEN_BYTES+IP_HLEN_BYTES+ETH_HLEN_BYTES)

typedef struct _tcp 
{
    word    tcp_source;        /* Source port */
    word    tcp_dest;          /* Destination port */

    /* Note tcp_seq and tcp_ack are longs, but on some architectures such   */
    /* as Alpha and PowerPC longs must be long aligned. With ethernet       */
    /* frames this is not true so we make them arrays of words.             */
    word    tcp_seq[2];        /* Sequence # this packet */
    word    tcp_ack[2];        /* If ACK valid flag sequence number acked by */
                               /* this packet   */
    byte    tcp_hlen;          /* length of TCP header (includes options) */
                               /* length is in dwords in the high 4 bits   */
                               /* so (tcp_hlen&0xf0)>>2 gives len in bytes */

    /* Flag values   */
    #define NO_TCP_FLAGS  0x00     /* no flags are set */
    #define TCP_F_URGENT  0x20     /* urgent pointer field is valid */
    #define TCP_F_ACK     0x10     /* ack field is valid */
    #define TCP_F_TPUSH   0x08     /* this segment requests push */
    #define TCP_F_RESET   0x04     /* reset the connection */
    #define TCP_F_SYN     0x02     /* want to start up a sequence */
    #define TCP_F_FIN     0x01     /* sender has reached end of its byte stream */
                                   /* i.e. connection closed in input direction   */
    byte    tcp_flags;         /* Packet flags see preceeding lines */
    word    tcp_window;        /* receiver side window width */
    word    tcp_chk;           /* checksum */
    word    tcp_urgent;        /* Urgent pointer if flag set */

    /* options and padding (if any) are here   */
    /* Option types                            */
    #define TCP_EOL_OPTION       0
    #define TCP_NOP_OPTION       1
    #define TCP_MSS_OPTION       2
    #define TCP_TIMESTAMP_OPTION 8
} TCPPKT;
typedef TCPPKT  * PTCPPKT;


/* ******                        */
/* icmp protocol frame structure */
#define ICMP_HLEN_BYTES 8
#define ICMP_TLEN_BYTES (ICMP_HLEN_BYTES+IP_HLEN_BYTES+ETH_HLEN_BYTES)

typedef struct _icmp 
{
    byte    icmp_type;      /* Type field See above */
    byte    icmp_code;      /* Code field See above */
    word    icmp_chk;       /* Check sum */
    byte    _4bytes[4];     /* Context dependent. (see source in icmp.c) */
} ICMPPKT;
typedef ICMPPKT  * PICMPPKT;

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
/* ******                        */
/* igmp protocol frame structure */
#define IGMP_HLEN       4
#define IGMP_HLEN_BYTES 8
#define IGMP_TLEN_BYTES (IGMP_HLEN_BYTES+IP_HLEN_BYTES+ETH_HLEN_BYTES)

#endif

#if (INCLUDE_IGMP)
typedef struct _igmp
{
    byte    igmp_vertype;               /* 4 hi bits == version, lo 4 == type */
    byte    igmp_unused;
    word    igmp_chk;                               /* checksum */
    byte    igmp_ip_addr[IP_ALEN];  /* group address */
} IGMPPKT;

typedef IGMPPKT  * PIGMPPKT;

/* IGMP types (lower 4 bits of igmp_vertype field of IGMP message)   */
#define IGMP_QUERY      1               /* host membership query */
#define IGMP_REPORT     2               /* host membership report */

#endif

#if (INCLUDE_IGMP_V2)
typedef struct _igmpv2
{
    byte    igmp_type;            /* just type, version not included anymore */
    byte    igmp_max_resp_time;       /* Max Response Time */
    word    igmp_chk;             /* checksum */
    byte    igmp_ip_addr[IP_ALEN];/* group address */
} IGMPPKT2;

typedef IGMPPKT2  * PIGMPPKT;

/* IGMP types   */
#define IGMP_QUERY    0x11      /*host membership query */
                                /* group addr = 0 is general query         */
                                /* group addr filled in is specific query  */
                                /* for that group                          */
#define IGMP_REPORT2  0x16      /* Version 2 host membership report */
#define IGMP_LEAVE    0x17      /* Version 2 host leave group */
#define IGMP_REPORT1  0x12      /* Version 1 host membership report for  */
                                /* backwards compatibility   */
                                /* with version 1            */

/* Various default values   */
#define IGMP_V1   0x01   /* used for type of querier on a given interface */
#define IGMP_V2   0x02

#define VERS1_ROUTER_PRESENT_TMO 400 /* how long in secs  a host must wait after */
                     /* hearing a V1 Query before may send V2 messages   */
#endif


/* ****************************************************************************   */
/* ******  PACKET (DCU) structure. We use a message exchange as a free   *****    */
/* ******  list for this structure. The driver loads the packet and      *****    */
/* ******  places it on another exchange for use by the IP demuxer. This *****    */
/* ******  in turn either uses the packet (arp, icmp) or demuxes         *****    */
/* ******  it further to UPD or TCP                                      *****    */
/* ****************************************************************************   */

#if (INCLUDE_BOOTP)
typedef struct bootpkt  * PBOOTPKT;
#endif


/* packet structure - structure used to contain packets and packet info for   */
/* both input and output packets                                              */
typedef struct _epacket 
{
    OS_PACKET_CTRL  ctrl;   /* ptr to next epacket; epacket could be in free */
                            /* list (header=root_dcu) or an exchange or frag    */
                            /* chain (header=PEXCHANGE->packet_list)            */

#if (defined(INCLUDE_PPP))
    word protocol;          /* protocol  */
#endif

    /* address of IP header   */
    union
    {
        PFBYTE    ptr;
        PARPPKT   arp;
#if (INCLUDE_BOOTP)
        PBOOTPKT  bootp;
#endif
        PIPPKT    ipv4;
    } inet;

    /* address of protocol header (i.e. TCP, UDP etc)   */
    union
    {
        PFBYTE    ptr;
        PICMPPKT  icmp;
#if (INCLUDE_IGMP)
        PIGMPPKT  igmp;
#endif
        PTCPPKT   tcp;
        PUDPPKT   udp;
    } prot;

    int    ip_route_option_len; /* length of the routing option, */
                            /* i.e. SOURCE_ROUTE, RECORD_ROUTE etc     */
                            /* NOTE: only one can be turned on at time */

    struct 
    {
        byte ip_hlen;
        word ip_len;
    } ip_info;
#define IP_HLEN_DCU(msg) (DCUTOPACKET(msg)->ip_info.ip_hlen)
#define IP_LEN_DCU(msg)  (DCUTOPACKET(msg)->ip_info.ip_len)

#if (INCLUDE_TCP)
    /* WINDOW STUFF; chain of DCUs where head is stored in port structure    */
    /* and next pointer is stored in OS_PACKET_CTRL                          */
    int  data_start;        /* offset in data of start of data in TCP window */
    int  data_len;          /* length of data in this packet which is  */
                            /* in TCP window   */
#endif

#if (INCLUDE_FRAG)
    word    fragoff_info;
    struct  _epacket  *frag_next; /* next DCU in fragmented packet */
#endif

    int     ip_option_len;      /* length of IP options which will be */
                                /* written to output pkt              */
                                /* NOTE: the same value was           */
                                /*       stored in the PORT           */
                                /*       structure for output packets */

    int root_dcu_index;         /* Which list in root_dcu_array[] is it from */
#if (INCLUDE_IGMP_V2)
    int  ip_options;            /* ip options associated per message */
#endif
    /* Below here gets passed to the device driver   */
    int    length;              /* message length */
    PFBYTE data;                /* ethernet frame as seen on the wire */
} EPACKET;

typedef EPACKET  *DCU;



/* *********************************************************************   */
/* ERRNO                                                                   */
/* *********************************************************************   */
#if (INCLUDE_ERRNO_STR)

typedef struct _errno_strings
{
    int    errno_val;       
    PFCHAR errno_string;        /* descriptive string for errno value */
} ERRNO_STRINGS;
#endif


/* *********************************************************************   */
/* STATISTICS                                                              */
/* *********************************************************************   */
#if (INCLUDE_KEEP_STATS)
#define UPDATE_INFO(X,Y,Z)      X->stats.Y += Z;
#define UPDATE_SET_INFO(X,Y,Z)  X->stats.Y = Z;
#define INCR_INFO(X,Y)          X->stats.Y++;

#else
#define UPDATE_INFO(X,Y,Z)
#define UPDATE_SET_INFO(X,Y,Z)
#define INCR_INFO(X,Y) 
#endif



#if (defined(INCLUDE_SNMP))
/* *********************************************************************   */
/* SNMP                                                                    */
/* *********************************************************************   */
#define INCR_SNMP(X)                MIB_VAR(X) += 1;
#define DECR_SNMP(X)                MIB_VAR(X) -= 1;
#define RST_SNMP(X)                 MIB_VAR(X) = 0;
#define SET_SNMP(X, Y)              MIB_VAR(X) = Y;
#define rt_add(A, B, C, D, E, F, G, H) rt_add_one(A, B, C, D, E, F, G, H) 
#define SNMP_DEVICE_INFO(A, B)      A,B,
#if (INCLUDE_TRAPS)
/* macro for sending traps; lets SNMP alloc buffers to send traps,    */
/* therefore, assumes size of data need to send will fit in a DCU     */
#if (INCLUDE_SNMPV2)
#define SEND_SNMP_TRAP(w, x, y, z)  \
    xn_snmp_send_trap(w, x, y, z, (PFBYTE)0, (PFBYTE)0, 0, TRUE)
#else
#define SEND_SNMP_TRAP(w, x, y, z)  \
    xn_snmp_send_trap(w, x, y, z, (PFBYTE)0, (PFBYTE)0, 0, FALSE)
#endif

#else       /* INCLUDE_TRAPS */
#define SEND_SNMP_TRAP(w, x, y, z)
#endif      /* INCLUDE_TRAPS */

#else       /* INCLUDE_SNMP */
#define INCR_SNMP(X)  
#define DECR_SNMP(X)  
#define RST_SNMP(X)     
#define SET_SNMP(X, Y)
#define rt_add(A, B, C, D, E, F, G, H) rt_add_one(A, B, C, D, E, F, G)
#define SNMP_DEVICE_INFO(A, B)
#define SEND_SNMP_TRAP(w, x, y, z)
#endif      /* INCLUDE_SNMP */


/* *********************************************************************   */
/* ******                                                   ************   */
/* ******     Protocol elements in network byte order       ************   */
/* ******                                                   ************   */
/* *********************************************************************   */

#define RARPR       0x0004      /* RARP reply, from host - 0004 */
#define RARPQ       0x0003      /* RARP request - 0003 */
#define ARPREP      0x0002      /* reply - 0002 */
#define ARPREQ      0x0001      /* request - 0001 */
#define ARPPRO      0x0800      /* IP protocol - 0800 */
#define HTYPE       0x0001      /* Ethernet hardware type - 0001  */

/* frame types in Ethernet frame   */
#define EIP         0x0800      /* IPV4 - 0800 */
#define EIPV6       0x86dd      /* IPV6 - 86dd */
#define EARP        0x0806      /* ARP  - 0806 */
#define ERARP       0x8035      /* RARP - 8035 */

/* standard protocol types for IP - ip_proto field of IP packet   */
#define PROTUDP     17
#define PROTTCP     6       
#define PROTICMP    1
#define PROTIGMP    2
/* ICMP TYPES   */
#define ICMP_T_ECHO_REPLY       0
#define ICMP_T_DEST_UNREACH     3
#define ICMP_T_SOURCE_QUENCH    4
#define ICMP_T_REDIRECT         5
#define ICMP_T_ECHO_REQUEST     8
#define ICMP_T_TIME_EXCEEDED    11
#define ICMP_T_PARAM_PROBLEM    12
#define ICMP_T_TIME_REQUEST     13
#define ICMP_T_TIME_REPLY       14
#define ICMP_T_INFO_REQUEST     15
#define ICMP_T_INFO_REPLY       16
#define ICMP_T_MASK_REQUEST     17
#define ICMP_T_MASK_REPLY       18

/* Codes to DEST_UNREACH   */
#define ICMP_C_NETUR            0       /* network unreachable */
#define ICMP_C_HOSTUR           1       /* host unreachable */
#define ICMP_C_PROTUR           2       /* protocol unreachable */
#define ICMP_C_PORTUR           3       /* port unreachable */
#define ICMP_C_FRAG             4       /* fragmentation needed and DF set */
#define ICMP_C_SRCROUTE         5       /* bad source route */
#define ICMP_C_NETUK            6       /* dest network unknown */
#define ICMP_C_HOSTUK           7       /* dest host unknown */
#define ICMP_C_HOSTISS          8       /* source host isolated */
#define ICMP_C_NETPROH          9       /* dest net administratively prohibited */
#define ICMP_C_HOSTPROH        10       /* dest host administratively prohibited */
#define ICMP_C_NETTOS          11       /* net unreachable for TOS */
#define ICMP_C_HOSTTOS         12       /* host unreachable for TOS */

/* Codes to REDIRECT   */
#define ICMP_C_REDIR_NET        0
#define ICMP_C_REDIR_HOST       1
#define ICMP_C_REDIR_TOSN       2
#define ICMP_C_REDIR_TOSH       3

/* Codes to TIME_EXCEEDED   */
#define ICMP_C_TEXP_TTL         0       /* time exceeded */
#define ICMP_C_TEXP_FRAG        1       /* reassembly timeout */

/* Codes to PARAM_PROBLEM   */
#define ICMP_C_PTR_VALID        0

/* Codes to QUENCH   */
#define ICMP_C_SOURCE_QUENCH    0       /* source quench */

/* Pointer values to PARAM_PROBLEM   */
#define ICMP_P_IPCHKSUM        10       /* IP checksum error */
#define ICMP_P_TCPCHKSUM       36       /* TCP checksum error */
#define ICMP_P_TCPSEQ          24       /* TCP sequence number not in window */
#define ICMP_P_UDPCHKSUM       26       /* UDP checksum error */



/* ****************************************************************************   */
/* ******                 ERRNO and REPORT_ERROR                          *****   */
/* NOTE: see rtip manual for functions which set errno                            */
/* ****************************************************************************   */
            
#define RTIP_ERRNO       0      /* allows errno values to be offset */
                                /* NOTE: the errno values in the Reference   */
                                /*       Manual correspond to this value     */
                                /*       being 0                             */

#define EADDRNOTAVAIL    (1+RTIP_ERRNO) /* endpoint address not available */
#define EADDRINUSE       (2+RTIP_ERRNO) /* address in use */
#define EAFNOSUPPORT     (3+RTIP_ERRNO) /* family not supported */
#define EARPFULL         (4+RTIP_ERRNO) /* arp table full */
#define EBADBAUD         (5+RTIP_ERRNO) /* invalid baud rate */
#define EBADCOMMNUM      (6+RTIP_ERRNO) /* invalid comm port number */
#define EBADDEVICE       (7+RTIP_ERRNO) /* invalid device type */
#define EBADIFACE        (8+RTIP_ERRNO) /* invalid interface number */
#define EBADMASK         (9+RTIP_ERRNO) /* invalid mask (ether must not be all fs) */
#define EBADRESP        (10+RTIP_ERRNO) /* invalid ping response */
#define ECONNREFUSED    (11+RTIP_ERRNO) /* endpoint refused connection */
#define EDESTADDREQ     (12+RTIP_ERRNO) /* destination address is required */
#define EDESTUNREACH    (13+RTIP_ERRNO) /* destination unreachable (ICMP) */
#define EFAULT          (14+RTIP_ERRNO) /* invalid parameter (pointer is 0) */
#define EIFACECLOSED    (15+RTIP_ERRNO) /* interface closed */
#define EIFACEFULL      (16+RTIP_ERRNO) /* interface table full */
#define EIFACEOPENFAIL  (17+RTIP_ERRNO) /* interface open failed */
#define EINPROGRESS     (18+RTIP_ERRNO) /* operation (connect) is in progress */
                                        /* (non-blocking mode)   */

#if (defined(ECOS))
#warning - In RTIP.H We are undefining the following ECOS defined 
#warning - Constants EINVAL, EWOULDBLOCK and EMFILE
#undef EINVAL
#undef EWOULDBLOCK
#undef EMFILE
#endif

#define EINVAL          (19+RTIP_ERRNO) /* invalid function call (parameter) */
#define EISCONN         (20+RTIP_ERRNO) /* socket is already connected */
#define EMCASTFULL      (21+RTIP_ERRNO) /* multicast table full */
#define EMCASTNOTFOUND  (22+RTIP_ERRNO) /* multicast address not found */
#define EMFILE          (23+RTIP_ERRNO) /* out of ports */
#define ENETDOWN        (24+RTIP_ERRNO) /* network is down (send failed) */
#define ENETUNREACH     (25+RTIP_ERRNO) /* network unreachable (keepalive failed) */
#define ENOPKTS         (26+RTIP_ERRNO) /* out of DCUs (packets) */
#define ENOPROTOOPT     (27+RTIP_ERRNO) /* option parameter is invalid */
#define ENOTCONN        (28+RTIP_ERRNO) /* socket is not connected */
#define ENOTINITIALIZED (29+RTIP_ERRNO) /* RTIP not initialized (i.e. xn_rtip_init  */
                                        /* not called)   */
#define ENOTSOCK        (30+RTIP_ERRNO) /* invalid socket descriptor */
#define ENUMDEVICE      (31+RTIP_ERRNO) /* not enough devices (see CFG_NUM_ED,  */
                                        /* CFG_NUM_SMCX, NUM_3C, NUM_RS232 etc)   */
#define EOPNOTSUPPORT   (32+RTIP_ERRNO) /* socket type or specified operation not  */
                                        /* supported for this function   */
#define EOUTPUTFULL     (33+RTIP_ERRNO) /* send failed due to output list  */
                                        /* being full   */
#define EPROBEFAIL      (34+RTIP_ERRNO) /* could not determine device */
#define ERENTRANT       (35+RTIP_ERRNO) /* non-reentrancy error */
#define ERTNOTFOUND     (36+RTIP_ERRNO) /* routing table entry not found */
#define ERTFULL         (37+RTIP_ERRNO) /* routing table full */
#define ERSCINITFAIL    (38+RTIP_ERRNO) /* resource initialization failed */
#define ESHUTDOWN       (39+RTIP_ERRNO) /* illegal operation due to socket shutdown */
#define ETIMEDOUT       (40+RTIP_ERRNO) /* timeout */
#define ETNOSUPPORT     (41+RTIP_ERRNO) /* type not supported (only SOCK_STREAM and */
                                        /* SOCK_DGRAM are supported)   */
#define EWOULDARP       (42+RTIP_ERRNO) /* send needs to ARP but ARP is disabled */
                                        /* (see INCLUDE_ARP)   */
#define EWOULDBLOCK     (EINPROGRESS)   /* socket non-blocking but function would    */
                                        /* block                                     */

/* DNS and database   */
#define EHTABLEFULL     (100+RTIP_ERRNO) /* The global host table is full */
#define EENTRYNOTFOUND  (101+RTIP_ERRNO) /* The host table entry wasn't found */
#define ETOOMANYSERVERS (102+RTIP_ERRNO) /* For xn_set_server_list(). Means */
                                         /* # of servers is greater than   */
                                         /* CFG_MAX_DNS_SERVERS            */
#define ENO_RECOVERY    (103+RTIP_ERRNO) /* DNS server returned error */
#define ENAME_TOO_LONG  (104+RTIP_ERRNO) /* DNS name is too long */
#define ETRYAGAIN       (105+RTIP_ERRNO) /* DNS call to socket function failed */
#define ENODATA         (106+RTIP_ERRNO) /* data not available */
#define ENORESPONSE     (107+RTIP_ERRNO) /* socket call within DNS failed; probably */
                                         /* No response recieved from server   */
#define ENOSERVERS      (108+RTIP_ERRNO) /* No server in server table */

/* MODEM CONTROL   */
#define EMODEMNORING     (109+RTIP_ERRNO) /* No ring received in specified time */
#define EMODEMSENDFAILED (110+RTIP_ERRNO) /* sending char failed */
#define EMODEMBADRESP    (111+RTIP_ERRNO) /* unexpected response from modem */

/* PPP   */
#define EPPPFULL        (200+RTIP_ERRNO) /* PPP - table full  */
#define EPPPNOTOPEN     (201+RTIP_ERRNO) /* PPP - not open for IP traffic (IPCP not  */
                                         /*       open)   */
#define EPPPLINEDOWN    (202+RTIP_ERRNO) /* PPP - line not up */
#define EPPPNOLINKHDR   (203+RTIP_ERRNO) /* PPP - link header missing */
#define EPPPBADPKT      (204+RTIP_ERRNO) /* PPP - bad IP packet  */
#define EPPPTIMEDOUT    (205+RTIP_ERRNO) /* PPP - LCP open timed out */
#define EPPPNOTCLOSED   (206+RTIP_ERRNO) /* PPP - previous CLOSE not done */

/* SNMP   */
#define ESNMPFOUND      (300+RTIP_ERRNO) /* SNMP - trap manager already in table */
#define ESNMPFULL       (301+RTIP_ERRNO) /* SNMP - trap manager table full or */
                                         /*        too many community names   */
#define ESNMPNOTFOUND   (302+RTIP_ERRNO) /* SNMP - trap manager not found in table */
#define ESNMPSEND       (303+RTIP_ERRNO) /* SNMP - sending the response to a request */
                                         /*        failed   */

/* WEB   */
#define ERTFSINITFAIL   (400+RTIP_ERRNO) /* WEB - RTFS - pc_memory_init failed */

/* DHCP   */
#define EDHCPSERVNORESP   (500+RTIP_ERRNO) /* DHCP - DHCP server not responding */
#define EDHCPSERVBADRESP  (501+RTIP_ERRNO) /* DHCP - Bad response from server (NI) */
#define EDHCPSERVNOOFFER  (502+RTIP_ERRNO) /* DHCP - no DHCPOFFERS from server met */
                                           /*        user's criteria   */
#define EDHCPSERVNOACK    (503+RTIP_ERRNO) /* DHCP - acknowledgement not received (NI) */
#define EDHCPSERVNOACKNAK (504+RTIP_ERRNO) /* DHCP - nak not received (NI) */
#define EDHCPOPNOTFOUND   (505+RTIP_ERRNO) /* DHCP - option not found in server */
                                           /*        response   */
#define EDHCPOPOVERFLOW   (506+RTIP_ERRNO) /* DHCP - size of option exceeds allocated */
                                           /*        buffer   */
#define EDHCPOPBADLEN     (507+RTIP_ERRNO) /* DHCP - bad length (NI) */
#define EDHCPBADPARAM     (508+RTIP_ERRNO) /* DHCP - bad parmameter (NI) */

/* NFS SERVER   */
#define ENFSEXPORTFOUND    (600+RTIP_ERRNO) /* NFS - entry already in export table  */
#define ENFSEXPORTFULL     (601+RTIP_ERRNO) /* NFS - export table is full  */
                                            /*       (CFG_NS_EXPORT_DIRS)   */
#define ENFSEXPORTNOTFOUND (602+RTIP_ERRNO) /* NFS - entry not found export table  */
#define ENFSNOBUFS         (603+RTIP_ERRNO) /* NFS - out of server structures (svcxprt */
                                            /*       or svc_buf (CFG_NSERVERS)   */
#define ENFSNOPROC         (604+RTIP_ERRNO) /* NFS - out of procedure structures  */
                                            /*       (CFG_NUM_PROC)   */
#define ENFSNOPROG         (605+RTIP_ERRNO) /* NFS - out of program structures  */
                                            /*       (CFG_NUM_PROGRAM)   */
#define ENFSPMAPFULL       (606+RTIP_ERRNO) /* NFS - port map table full (CFG_MAX_PMAP) */
#define ENFSREGERR         (607+RTIP_ERRNO) /* NFS - program register error */
#define ENFSUSERFOUND      (608+RTIP_ERRNO) /* NFS - user already in unix user table  */
#define ENFSUSERFULL       (609+RTIP_ERRNO) /* NFS - unix user table is full  */
                                            /*       (CFG_NS_UNIX_USERS)   */
#define ENFSUSERNOTFOUND   (610+RTIP_ERRNO) /* NFS - user not found unix user table  */

/* SMTP and POP   */
#define ESRVBADRESP       (700+RTIP_ERRNO)  /* SMTP/POP3 server sent invalid response  */
                                            /* or error response   */
#define ESRVDOWN          (701+RTIP_ERRNO)  /* SMTP/POP3 server not responding */

/* TFTP   */
#define EREQNOTSUPPORT    (702+RTIP_ERRNO)  /* TFTP Server - requested from */
                                            /* client unrecognized or not     */
                                            /* supported (i.e. not            */
                                            /* Read request or Write request) */
#define EBADREQ           (703+RTIP_ERRNO)  /* TFTP Server - request */
                                            /* incorrectly formatted   */
#define EMODENOTSUPPORT   (704+RTIP_ERRNO)  /* TFTP Server - mode in request */
                                            /* was unsupported or unrecognized   */
#define EIOERR            (705+RTIP_ERRNO)  /* TFTP Server - file system */
                                            /* error   */
#define ESENDFAILED       (706+RTIP_ERRNO)  /* TFTP Server - send did not */
                                            /* send the requested number   */
                                            /* of bytes                    */
#define ECLIERROR         (707+RTIP_ERRNO)  /* TFTP Server - client sent */
                                            /* an error response   */
#define ETFTPERROR        (708+RTIP_ERRNO)  /* TFTP Client - TTFTPERROR */
                                            /* response received from   */
                                            /* server                   */

/* FILE I/O LAYER   */
#define EFOPENFAILED      (800+RTIP_ERRNO)  /* File open failed */
#define EFREADFAILED      (801+RTIP_ERRNO)  /* File read failed */
#define EFWRITEFAILED     (802+RTIP_ERRNO)  /* File write failed */

/* ******                                                                  */
/* REPORT_ERROR is callback routine to the application to process certain  */
/* errors/events                                                           */
/* YOU MIGHT WANT TO CHANGE ERROR_REPORT TO CALL YOUR OWN RECOVERY ROUTINE */
#define ERROR_REPORT(socket_no, reason, subreason)  \
    display_error_report(socket_no, reason, subreason);

/* reasons for ERROR_REPORT   */
#define TCP_RETRANS             1   /* excessive retransmissions */
#define TCP_CONNECTION_CLOSING  2   /* FIN received from otherside */
#define ICMP_QUENCH             3   /* ICMP quench message received */
#define ICMP_UNREACH            4   /* ICMP unreachable message received */
#define ICMP_TIME_EXCEEDED      5   /* ICMP time exceeded message received */
#define ICMP_PARAM_PROBLEM      6   /* ICMP parameter problem message  */
                                    /* received   */

/* subreasons for ERROR_REPORT                 */
/* for ICMP, subreason is code in ICMP message */


/* *********************************************************************   */
/* ******            Routing Table                                ******   */
/* *********************************************************************   */
#if (INCLUDE_ROUTING_TABLE)
typedef struct _route  * PROUTE;
typedef struct _route
{
#define ROUTE_OFFSET        0
    OS_LIST list;               /* Must be at the beginning of the ROUTE; */
                                /* pointer to next or previous ROUTE in    */
                                /* routing table; currently used for       */
                                /* list default gateways                   */
    byte    rt_dest[IP_ALEN];   /* network address; */
                                /* all 0's if default entry   */
    byte    rt_mask[IP_ALEN];   /* IP mask; */
                                /* (all f's for host entries,              */
                                /*  network and subnet or just network     */
                                /*  for non-host entries)                  */
                                /* determines whether entry is host or not */
    byte    rt_gw[IP_ALEN];     /* gateway address (if gateway entry); */
                                /* local IP address of outgoing interface (if   */
                                /*   not gateway entry-ignored anyway)          */
    dword   rt_metric;
    int     rt_iface;           /* interface number */
    byte    rt_masklen;         /* length of mask in bits (used for */
                                /*   determining best fit match in routing   */
                                /*   table)                                  */
#if (INCLUDE_RT_TTL)
    int     rt_ttl;             /* time to live (seconds);  */
                                /* entry is invalid if ttl = 0   */
#endif
#if (INCLUDE_RT_LOCK)
    int     rt_usecnt;          /* use count; (cannot be deleted if not 0) */
                                /* TCP locks entry for life of connection   */
#endif
    int     rt_opencnt;         /* number of times current entry was */
                                /*   added (used to determine when   */
                                /*   entry can be deleted)           */

    #define RT_INUSE 0x01       /* entry in use  */
    #define RT_DEL   0x02       /* entry needs to be deleted when no longer */
                                /* in use (it is invalid to new accesses)   */
    #define RT_GW    0x04       /* entry is a gateway (but not a multicast */
                                /* router   */
    #define RT_CHANGED 0x08
    word    rt_flags;           /* general routine table flags */
    int     rt_tag;             /* used by RIP */

#if (defined(INCLUDE_SNMP))
    int     snmp_proto;         /* who added this entry */
    dword   route_age;          /* sysUpTime when route last changed or */
                                /* determined to be correct             */
                                /* NOTE: currently no determination is  */
                                /*       made that the route is correct */
#endif

} ROUTE;

#if (INCLUDE_RT_TTL)
#define RT_FREE(X)           (X->rt_ttl <= 0)
#define RT_SET_FREE_INDEX(I) rt_table[i].rt_ttl = 0;
#define RT_SET_FREE(X)       X->rt_ttl = 0;
#else
#define RT_FREE(X)           (!(X->rt_flags & RT_INUSE))
#define RT_SET_FREE_INDEX(X) rt_table[i].rt_flags &= ~RT_INUSE;
#define RT_SET_FREE(X)       X->rt_flags &= ~RT_INUSE;
#endif

typedef struct rtinfo
{
    PROUTE  rt_default;     /* points to default entry (may be 0) */
} RTINFO;

#else       /* INCLUDE_ROUTING_TABLE */
#define rt_get(A)                   0
#define rt_add_from_iface(A)        0
#define rt_del_from_iface(A)        0
#define rt_del_iface(A)
#define rt_del(A, B)                0
#define rt_redirect(A, B, C, D)
#if (INCLUDE_RT_LOCK)
#define rt_free(A)
#endif
#if (INCLUDE_RT_TTL)
#define rt_timer()
#endif
#endif      /* INCLUDE_ROUTING_TABLE */

#if (INCLUDE_RIP)
#include <rip.h>
#endif /* RIP */

#define RT_DEFAULT        ip_nulladdr       /* default gateway */
#define RT_INF            999               /* no timeout for this route */
#define RTM_INF           16                /* infinite metric */
#define RT_USEIFACEMETRIC 0x80000000L       /* use interface's default metric */


/* *********************************************************************   */
/* ******           Fragmentation                                 ******   */
/* *********************************************************************   */

/* fragmentation flags - corresponds to ip_fragoff in IPPKT   */
#define IP_MOREFRAG 0x2000  /* & w/ip_fragoff for more frags flag */
#define IP_DONTFRAG 0x4000  /* & w/ip_fragoff for don't frag flag */
#define IP_FRAGOFF  0x1fff  /* & w/ip_fragoff for frag offset */
#define IP_HASFRAG  0x3fff  /* & w/ip_fragoff to test if pkt is a fragment */

/* entry in fragment table   */
typedef struct _ip_fraglist 
{
    dword   ipf_src;                /* IP src addr saved as dword for speed */
    word    ipf_id;
    int     ipf_ttl;
    byte    ipf_prot;
    struct  _epacket  *ipf_next;  /* The first fragment in the chain; */
                                        /* if 0 then list is empty   */
} IP_FRAGLIST;



/* *********************************************************************   */
/* ******     PORT STRUCTURES (TCP and UDP/RAW) i.e. sockets API  ******   */
/* ******     calls use port structures in the same way that the  ******   */
/* ******     Unix sockets implementation uses socket numbers     ******   */
/* ******     Most calls take either UDP, RAW or TCP ports as     ******   */
/* ******     arguments. Thus we have created the _anyport        ******   */
/* ******     structure which includes fields common to both UDP, ******   */
/* ******     RAW and TCP port structures. These fields contain   ******   */
/* ******     the port type UDPPORTTYPE or TCPPORTTYPE that allow ******   */
/* ******     the api call to process the request correctly.      ******   */
/* *********************************************************************   */

/* list types for TCP and UDP (list_type entry in _anyport)   */
#define     FREE_LIST   0    /* not allocated (ctrl.list is head) */
#define     SOCKET_LIST 1    /* not active; i.e. xn_socket done  */
#define     ACTIVE_LIST 2    /* xn_connect done */
#define     LISTEN_LIST 3    /* xn_listen done, i.e. slave only (TCP only) */
#define     MASTER_LIST 4    /* xn_listen done, i.e. master with problem (TCP only) */

/* total number of lists used for TCP and UDP   */
#define     NUM_TCP_LISTS 6
#define     NUM_UDP_LISTS 3  /* FREE, SOCKET and ACTIVE Lists */

/* common elements of both TCP and UDP ports   */
typedef struct _anyport 
{
    /* Note: The first 4 fields must be the same for both udp and tcp ports   */
    OS_PORT_CONTROL  ctrl;      /* OS specific object for port managment */
    PIFACE           iface;     /* Iface structure the port is attached to */
                                /* i.e. iface send msgs out on; can come   */
                                /* in over any iface; based on ip addrs    */
                                /* connect to or receive first msg from    */
                                /* for listen (TCP only)                   */
    byte             send_ip_addr[IP_ALEN];  
                                /* IP address to send packets to    */
                                /* either a gateway or same address */
                                /* as in outgoing packet (TCP only) */
#if (INCLUDE_SOCK_ARP_CACHE)
    int              cached_arp_index;
                                /* This is the index in the arp table   */
                                /* that matched the IP address of the   */
                                /* previous IP address we resolved      */
                                /* when transferring over this socket   */
                                /* This is true only if                 */
                                /* SOCK_ARP_CACHE_VALID in              */
                                /* port_cache_flags                     */
    
#endif

#if (INCLUDE_ROUTING_TABLE && INCLUDE_RT_LOCK)
    PROUTE           prt;       /* routing table entry to use for the */
                                /* connection (TCP only)   */
#endif

    /* For API calls that take UDP or TCP ports this identifies the socket    */
    #define UDPPORTTYPE 1
    #define TCPPORTTYPE 2
    #define RAWPORTTYPE 3
    byte             port_type;  

    int              list_type;   /* which list port is on (active,  */
                                  /* listen or none if free - see above)   */

    int              ping_sequence; /* sequence number in ping; used to */
                                    /* match reply with request   */

    /* options set by setsockopt and ioctlsocket   */
    /* (see SO_xxx and IO_xxx in socket.h)         */
    word             options;     

#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
    /* options set by xn_ip_set_option()   */
    #define SO_LOOSE_ROUTE_OPTION  0x01 /* loose source route */
    #define SO_TIMESTAMP_OPTION    0x02 /* timestamp */
    #define SO_RECORD_ROUTE_OPTION 0x04 /* record route */
    #define SO_STRICT_ROUTE_OPTION 0x08 /* strict source route */
#if (INCLUDE_IGMP_V2)
    /* not set by xn_ip_set_option since per message not per port   */
    /* required for all IGMP V2 messages                            */
    #define RALERT_OPTION 0x10    /*required for IGMP V2 messages */
#endif
    int              ip_options;        /* IP options set for the port */

    int              route_option_len;  /* length of route data in */
                                        /* one of the routing option   */
    PFBYTE           route_option_addresses;  
                                        /* buffer of addresses to put in   */
                                        /* STRICT and LOOSE route options  */
#endif
    int              ip_option_len;     /* length of IP options which */
                                        /* will be written to output pkt   */
                                        /* NOTE: the same value will be    */
                                        /*       stored in the DCU when    */
                                        /*       it is allocated           */
    int              linger_secs;       /* seconds to linger before close;  */
                                        /* set by setsockopt() when linger    */
                                        /* option is specified                */

    #define NO_FLAGS              0x0000
    #define PORT_BOUND            0x0001    /* TCP and UDP */
    #define PORT_WILD             0x0002    /* TCP and UDP */
    #define READ_SHUTDOWN         0x0004    /* read shutdown by shutdown */
    #define WRITE_SHUTDOWN        0x0008    /* write shutdown by shutdown */
    #define TCP_CONN_IN_PROG      0x0010    /* flags used for select when */
                                            /* TCP conn in progress   */
    #define TCP_CONN_EST          0x0020    /*   connecting on non-blocking  */
                                            /*   socket   */
    #define RETRANS_EN            0x0040    /* retransmission enabled  */
                                            /* (i.e. arp resolved)   */
    #define REPORT_RETRANS        0x0080    /* retransmission reported to app */
    #define API_CLOSE_DONE        0x0100    /* app has done xn_close;  */
    #define WAIT_CLOSE_SEG        0x0200    /* wait to send fin until data */
                                            /* segmentized   */
    #define WAIT_GRACE_CLOSE      0x0400    /* waiting on graceful close */
                                            /* with timeout   */
    #define WINDOW_PROBE_STARTED  0x0800    /* window probe in progress */
    #define RETRANS_RUNNING       0x1000    /* retransmit timer running */
    #define EOF_READ_RETURNED     0x2000    /* EOF has been returned by read */
    #define GOT_TIMESTAMP_SYNC    0x4000    /* got timestamp option in sync=> */
                                            /* can send timestamp option   */
    #define GOT_TIMESTAMP         0x8000    /* got timestamp in current */
                                            /* packet   */
    word        port_flags;                 /* general flags used by TCP  */
                                            /* and UDP   */
    word        port_cache_flags;           /* Flags used to manage caching. */
    #define UDP_PORT_CACHEABLE    0x0001    /* If 1 then the port number */
                                            /* of this socket is unqiue for   */
                                            /* all udp packets.               */
    #define UDP_IFACE_CACHE_VALID 0x0002    /* If true then the values iface */
                                            /* and send_ip_addr[] cached in           */
                                            /* the port structure are the valid       */
                                            /* interface and ip address to send       */
                                            /* the packet to if the desination        */
                                            /* ip address matched last_sent_ip_addr[] */
                                            /* in the udpport structure               */
    #define SOCK_ARP_CACHE_VALID  0x0004    /* If 1 then the value for  */
                                            /* cached_arp_index           */
                                            /* is valid and we should see */
                                            /* if we can bypass the arp   */
                                            /* lookup in tc_netwrite      */

                                            /*    */
    int         ip_ttl;                     /* time to live set by socket  */
                                            /* option (-1 means not set    */
                                            /* by sockopt so use default); */
                                            /* legal values are:           */
                                            /*   -1     = not set up       */
                                            /*   0-0xff = IP ttl           */
    int         mcast_ip_ttl;               /* time to live set by socket option */
                                            /* for multicast packets       */
} ANYPPORT;

/* ******   */
/* ******                     */
/* UDP AND RAW PORT STRUCTURE */
typedef struct _udpport 
{
    ANYPPORT    ap;             /* Common to UDP and TCP */
    int         protocol;       /* protocol for RAW sockets only (analogous */
                                /* ip_proto in IP header)   */
    ETHER       eth_connection; /* Contains ethernet address info for the port */
    IPPKT       ip_connection;  /* Contains port/ip address info for the port */
    UDPPKT      udp_connection; /* Contains port/ip address info for the port */
                                /* by providing a template for sends and a database   */
                                /* for demuxing incoming packets                      */
    int         max_udp_que;    /* maximum number of udp packet allowed */
                                /* in input queue; only valid if option   */
                                /* SO_MAX_UDP_QUE is on                   */
    int         no_udp_que;     /* number of packets queued */
#if (INCLUDE_UDP_IFACE_CACHE)
    byte        last_sent_ip_addr[IP_ALEN];  
                                /* Last destination IP address we addressed         */
                                /* A packet to. In tc_udp_write. If                 */
                                /* (port->port_cache_flags & UDP_IFACE_CACHE_VALID) */
                                /* we compare port->last_sent_ip_addr               */
                                /* to the current ip address to send to.            */
                                /* If they match we do not have to look             */
                                /* to the routing table for the interface.          */
#endif

} UDPPORT;

/* ******             */
/* TCP PORT STRUCTURE */

/* States in the tranport control block state table.   */
#define TCP_S_CLOSED    1
#define TCP_S_LISTEN    2
#define TCP_S_TWAIT     3
#define TCP_S_SYNR      4
#define TCP_S_SYNS      5
#define TCP_S_EST       6
#define TCP_S_CWAIT     10
#define TCP_S_FW1       7
#define TCP_S_FW2       8
#define TCP_S_CLOSING   9
#define TCP_S_LAST      11
#define TCP_S_ALLOCED   12  /* Special state. Allocated, xn_socket but Connect */
                            /* or Accept were never called. The socket is not   */
                            /* on the interface socket list                     */
#define TCP_S_FREE      13  /* Special state. Not allocated. */

/* window buffers and connection management for input and output              */
/*  Tcp queuing and port structures are pretty similar to NCSA.               */
/*  TCP is messy & NCSA has evolved to be a good implementation of it         */
/*  so we follow their implementation closely where it is practical to do so. */
/*   TCP queuing                                                              */
/*   data types for all TCP queuing operations                                */
/*   Each open port will have one of these structures assigned to it.         */
typedef struct window
{
    dword  nxt;                /* sequence number, not byte-swapped */
                               /*   in = nxt seq # expect (i.e. value to ack)   */
                               /*   out = seq # of first byte in output window  */
                               /*   NOTE: for out not incremented when sent but */
                               /*         it is incremented when acked          */
    dword  nxt_to_send;        /* sequence number, not byte-swapped */
                               /*   in = if write is shutdown and FIN has not   */
                               /*        been received, set to ack              */
                               /*        value to send to otherside             */
                               /*   out = seq # of first byte which has not     */
                               /*         been sent                             */
    dword  max_nxt_to_send;    /* largest nxt_to_send */
                               /*   out = largest seq # of first byte which       */
                               /*         has not been sent; need to track incase */
                               /*         graceful close with timeout is done     */
                               /*         and retransmit is in prog; i.e. to      */
                               /*         avoid sending FIN with seq # which      */
                               /*         is in the middle of data already sent   */
                               /*         i.e. this is used to determine          */
                               /*         seq no of FIN bit                       */
    dword  ack;                /* what the other machine acked, ie first seq # */
                               /*   not acked   */
    /* WINDOW STUFF                             */
    POS_LIST dcu_start;        /* first DCU in window */
    DCU    nxt_to_send_dcu;    /* output only */
    int    nxt_to_send_off;    /* output only */

    byte   push;               /* flag for TCP push  */
    word   window_size;        /* our total window size */
                               /*   in = total input window size   */
                               /*   out = total output window size */
    word   size;               /* size of window available  */
                               /*   in = actual room left in input window         */
                               /*   out = actual room in other sides input window */
    word   ad_size;            /*   in = room advertised in input window  */
                               /*   out = room advertised in othersides input window    */
    word   max_size;           /*   in  = not used */
                               /*   out = largest input window size of otherside   */
    word   mss;                /* MTU value for this connection  */
                               /*   in = mss to send in sync msg (max to recv)   */
                               /*   out = mss received (max to send)             */
    word   port;               /* port numbers from one host or another */
                               /*   in = local port bound to, set to random #     */
                               /*        by xn_socket(), can be overwritten by    */
                               /*        xn_bind()                                */
                               /*   out = port connected to (thru xn_connect() or */
                               /*         receive sync when in LISTEN state);     */
                               /*         0 means accept any port #               */
    word   contain;            /* how many bytes in queue?  */
} WINDOW;
typedef WINDOW  * PWINDOW;
 

typedef struct _tcpport 
{
    ANYPPORT    ap;             /* Common to UDP and TCP */

    #define  INVALID_PORT_TYPE   -4
    #define  NOT_SLAVE_OR_MASTER -3 /* actively opened port (xn_connect) */
    #define  SLAVE_PORT          -2 /* passive opened slave port (xn_listen) */
    #define  MASTER_NO_LISTENS   -1 /* master port with no slaves in LISTEN  */
                                    /* state                                */
                                    /* 0..TCP_MAX_CONNECTIONS for master    */
                                    /*   ports (xn_listen) with at least 1  */
                                    /*   in LISTEN state                    */
    int      tcp_port_type;         /* type of port; for master port  */
                                    /* >= -1  means number of connections    */
                                    /* which can go in listen                */
                                    /* state if needed                       */

    PTCPPORT    next_slave;     /* next slave port in linked list of slave */
                                /* ports connected to a master port   */
    PTCPPORT    master_port;    /* points to master port  */
                                /* (used for SLAVE only)   */
    ETHER       out_eth_temp;   /* Template used for sending packets */
                                /* Preinitialized as much as useful in   */
                                /* tc_tcp_socket().                      */
    IPPKT       out_ip_temp;    /* Template used for sending packets */
                                /* Preinitialized as much as useful in   */
                                /* tc_tcp_socket().                      */
    TCPPKT      out_template;   /* Template used for sending packets */
                                /* Preinitialized as much as useful in   */
                                /* tc_tcp_socket().                      */

    /* NOTE: to conserve signals, listen, connect and read use same signal    */
    /*       read and write need to be different signals                      */
    /* NOTE: the following flag values are passes to signal_api_error also    */
    #define NO_SIGNAL_FLAGS       0x0000
    #define READ_WAKEUP_SUCCESS   0x0001 
    #define READ_WAKEUP_FAIL      0x0002   
    #define WRITE_WAKEUP_SUCCESS  0x0004   
    #define WRITE_WAKEUP_FAIL     0x0008    /* signal write and sent signals */
    #define SELECT_WRITE_WAKEUP   0x0010    /* signal select signal (when set */
                                            /* write signal - when set read   */
                                            /* signal, alway signals select   */
    #define SEND_PKT              0x0020   
    #define SEND_DATA_PKT         0x0040   
    #define SEND_SYN              0x0080   
    #define SEND_FIN              0x0100   
    #define SEND_ACK              0x0200
    #define DELAYED_ACK           0x0400    /* delay the ack */
    #define DELAYED_LAST          0x0800    /* last pkt, ack was delayed on  */
                                            /* size pkt   */
    int         interp_port_flags; /* general flags used by state machine etc */

    /* SELECT behavior override   */
    word        select_size;    /* if this is set to anything other than 0, */
                                /* select will wake up on write when   */
                                /* there are this many free bytes      */

    /* WINDOWS   */
    WINDOW      in;             /* Buffer & connection mgmnt incoming */
    WINDOW      out;            /* Buffer & connection mgmnt outgoing */

#if (defined(NAGLE_STEVENS))
    dword       small_unacked;  /* sequence number of small segment */
                                /* which needs to be acked before   */
                                /* another small segment can be     */
                                /* sent (if NAGLE is on)            */
#endif

#if (INCLUDE_TCP_OUT_OF_ORDER)
    POS_LIST    out_order_dcu;  /* head of out of order input packets;  */
                                /* saved in sequence order   */
#endif

    int         state;          /* connection state  */
    int         from_state;     /* previous state (used for SYNR state only) */
    dword       closetime;      /* time since entered TWAIT or LAST state; */
                                /* used to close port when timeout;         */
                                /* can't use sincetime since while in TWAIT */
                                /* and LAST will retrans, therefore, will   */
                                /* reset sincetime                          */
                                /* units = sec                              */
    /* timers                                                               */
    dword       lasttime;       /* used for timeout checking  */
                                /*   out = time simce last retry msg sent   */
                                /*         units = msec                     */
    dword       sincetime;      /* used for timeout checking */
                                /* time since origional msg sent   */
                                /*         units = msec            */
    dword       intime;         /* time since last msg rcvd  */
                                /*         units = sec           */
                                /* DHCP specifies this is 32-bit */
                                /* unsigned                      */

    dword       ka_sincetime;   /* used for keepalive timeout checking; */
                                /* time last keepalive pkt sent   */
                                /* units = sec                    */
    BOOLEAN     ka_started;     /* used for keepalive timeout checking; */
                                /* set if in middle of keepalive   */
    dword       wp_sincetime;   /* time since last window probe */
                                /* units = sec   */
    dword       wp_sendtime;    /* interval to send window probe (ranges from */
                                /* WINDOW_PROBE_MIN to WINDOW_PROBE_MAX   */
                                /* units = sec                            */

    word        credit;         /* choked-down window for fast hosts  */
    dword       rto;            /* retrans timeout (units : msecs) */
                                /* limited see MINRTO and MAXRTO) in xnconf.h   */
#if (INCLUDE_TCP_RTT)
    dword       smooth_rtt;     /* smoothed RTT */
    dword       smooth_mean_dev; /* smoothed mean deviation */
    dword       rtttime;        /* used to measure round trip time */
                                /*   i.e. time since origional msg sent   */
                                /*   units = msec                         */
    dword       rtt_nxt;        /* seq number measuring RTT for */
#endif
    dword       dactime;        /* timer used to measure delayed acks */
                                /*   units = msec   */
#if (INCLUDE_CWND_SLOW)
    word        cwnd;           /* congestion window for output */
    word        ssthresh;       /* slow start threshold size */
#endif
#if (INCLUDE_FAST_RETRANS)
    dword       fr_nxt;         /* seq number waiting for during  */
                                /* fast retransmit   */
    word        dup_ack_cnt;    /* number of dup acks in a row */
#endif
#if (INCLUDE_TCP_TIMESTAMP)
    dword       tsvalue;        /* time stamp option value from input packet; */
                                /* saved in network byte order   */
#endif
    int         tcp_option_len; /* length of output options */
} TCPPORT;


/* enable TCP retransmit   */
#define TCP_SETUP_RETRANS(port)   \
    port->ap.port_flags |= RETRANS_EN;  
#define TCP_STOP_RETRANS(port)   \
    port->ap.port_flags &= ~RETRANS_RUNNING;

/* ********************************************************************    */
/* checks if X greater then Y taking into consideration wrapping of        */
/* sequence numbers                                                        */
/* NOTE: All of this casting eliminates the segment wrap problem.          */
/*       If ak is a small number and nxt is very large and they differ by  */
/*       less then 0xfffffff/2. Then ak will be > nxt by this calculation  */
/*       which is what we want. (see Comer Vol II page 171)                */
#define SUB_SEGMENT(X, Y)    \
           (long)( (long)(X) - (long)(Y) )
#define CHECK_GREATER(X, Y)    \
           ( ((long)((long)(X) - (long)(Y))) > 0L )
#define CHECK_GREATER_EQUAL(X, Y)    \
           ( ((long)((long)(X) - (long)(Y))) >= 0L )

/* *********************************************************************   */
/* ******   ARP CACHE entry.                                      ******   */
/* ******   Each interface structure contains a table of          ******   */
/* ******   these entries. We search the table to map IP          ******   */
/* ******   addresses to ethernet addresses. If the IP address    ******   */
/* ******   has not been determined we queue the packet for later ******   */
/* ******   sending and send an ARP request. When a reply comes   ******   */
/* ******   comes from an ARP server we transmit all queued       ******   */
/* ******   packets.                                              ******   */
/* *********************************************************************   */

typedef struct _arpcache 
{
    OS_ARPC_CONTROL ctrl;
    byte arpc_hw_addr[ETH_ALEN]; /* hardware address for this IP address  */
    byte arpc_ip_addr[IP_ALEN];  /* the IP # in question  */

    #define ARPC_STATE_FREE     0   /* Arp state definitions (do not change  */
                                    /* since table initialized to all 0s)   */
    #define ARPC_STATE_PENDING  1
    #define ARPC_STATE_RESOLVED 2
    byte arpc_state;

    #define ARPC_REQ_TIMEOUT    1   /* Requests are retried every second */
    #define ARPC_RES_TIMEOUT    600 /* Resolutions are stale after 10 minutes */
                                    /* i.e. 600 secs                     */
                                    /* These values assume gran is 1 sec */
                                    /* (see tc_arp_or_gw_to())           */
                                    /* This value might be changed by    */
                                    /* DHCP                              */
    dword arpc_ttl;                 /* time-to-live (in seconds) of the */
                                    /* arp table entry             */
                                    /* NOTE: DHCP specifies ttl as */
                                    /*       32-bit unsigned       */
    #define ARPC_MAX_RETRIES    4   /* Maximum of four retries */
    int arpc_nretries;          /* number of times to retry arp */
    PIFACE pi;                  /* Interface sent arp request out on  */
                                /* Saved for retries for unresolved entries   */
                                /* and for SNMP for resolved entries          */
} ARPCACHE;

typedef ARPCACHE  * PARPCACHE;

/* *********************************************************************   */
/* RARP TABLE                                                              */
/* *********************************************************************   */

#if (INCLUDE_RARP_SRV)

#define RT_TABLE_SIZE 3

struct rarp_table 
{
    byte ip_addr[IP_ALEN];
    byte ether_addr[ETH_ALEN];
};
#endif

/*****************************************************************   */
/* VIRTUAL FILE LAYER                                                */
/*****************************************************************   */

#define OPEN_READ  1
#define OPEN_WRITE 2    /* implies create */

/* max length of date strings including eos   */
#define MAX_DATE_LEN 35   

/* virtual file table entry   */
typedef struct virtual_file_entry 
{
    char * name;        /* file name (URL name for WEB) */
    PFBYTE data;        /* pointer to web page data in memory  */
    long   curr_size;   /* current size of file (will change if write */
                        /* file via ftp, tftp or WEB PUT)   */
    long   max_size;    /* size of data */
#if (defined(INCLUDE_WEB))
    char   mod_date[MAX_DATE_LEN];
#endif
} virtual_file_entry;

typedef struct virtual_file_entry  *PVFILEE;


/* end of table marker for virtual file table; name field in last   */
/* entry is set to END_OF TABLE                                     */
#define END_OF_TABLE 0

#if (INCLUDE_ED)
/*****************************************************************   */
/* ethernet values                                                   */
/*****************************************************************   */
/* **** INTERFACE TO APPLICATIONS ****                               */
/* if these are not all 0 or -1 for irq (which only will be set to   */
/* nonzero by an application; these values are used instead of the   */
/* default values; the default values are chosen based upon the type */
/* of board and are setup in tcdevtbl.c                              */
extern word  ed_io_address;
extern int   ed_irq_val;
extern word  ed_mem_address;
#endif /* INCLUDE_ED */


/*****************************************************************   */
/* TERMINAL STUFF                                                    */
/* NOTE: this is default configuration; YOU MIGHT WANT TO CHANGE     */
/*       USE_PCVID_OUTPUT, USE_PCVID_INPUT or USE_KEYSCAN            */
/*****************************************************************   */
#if (CONSOLE_DEVICE==CONDEV_SMX)
#define USE_PCVID_OUTPUT 0

#elif (defined(AT_MOTHERBOARD))
#if ((CONSOLE_DEVICE==CONDEV_PCVIDEO) || INCLUDE_VT100C)
#define USE_PCVID_OUTPUT 1        /* ebs screen IO */
#else
#define USE_PCVID_OUTPUT 0
#endif

#else
#define USE_PCVID_OUTPUT 0   /* always off if not AT_MOTHERBOARD */
#endif

#if (defined(AT_MOTHERBOARD))
#if ( (CONSOLE_DEVICE==CONDEV_PCVIDEO) || (CONSOLE_DEVICE==CONDEV_VT100C) || (CONSOLE_DEVICE==CONDEV_SMX))    
#define USE_PCVID_INPUT 1       /* EBS keyboard IO */
#else
#define USE_PCVID_INPUT 0
#endif

#else
#define USE_PCVID_INPUT 0   /* always off for AT_MOTHERBOARD */
#endif

#if (defined(AT_MOTHERBOARD))
	#if(USE_PCVID_INPUT)
	#define USE_KEYSCAN      1
	#endif
#else
#define USE_KEYSCAN      0
#endif

/* Macro to tell if we are using a 16550 device   */
#define IS_16550_DEVICE (CONSOLE_DEVICE==CONDEV_16550_TX || \
                        CONSOLE_DEVICE==CONDEV_16550_1   || \
                        CONSOLE_DEVICE==CONDEV_16550_2   || \
                        CONSOLE_DEVICE==CONDEV_16550_3   || \
                        CONSOLE_DEVICE==CONDEV_16550_4)

#if (INCLUDE_MOUSE)
#define MOUSE_LEFT_BUTTON_DOWN  0x02
#define MOUSE_RIGHT_BUTTON_DOWN 0x01
#endif


/* ***********************************************************************   */
/* ******    Device table structure. A table of these structures is  *****   */
/* ******    built in tcdevtbl.c. The contents are copied to the     *****   */
/* ******    interface structures during xn_rtip_init()              *****   */
/* ***********************************************************************   */

#if (defined(IX86))
/* IRQs   */
#define IRQ1   1
#define IRQ2   2
#define IRQ3   3
#define IRQ4   4
#define IRQ5   5
#define IRQ6   6
#define IRQ7   7
#define IRQ8   8
#define IRQ9   IRQ2
#define IRQ10 10
#define IRQ11 11
#define IRQ12 12
#define IRQ13 13
#define IRQ14 14
#define IRQ15 15
#endif

/* null pointer to a function; used for end of table marker etc   */
#define NULLP_FUNC 0

/* values for device_id */
#define NE2000_DEVICE           1
#define NE2000_PCMCIA_DEVICE    2
#define SMC8XXX_DEVICE          3
#define EL3_DEVICE              4   /* 3C503 */
#define SMC91C9X_DEVICE         5
#define SMC91C9X_PCMCIA_DEVICE  6
#define DE4X5_DEVICE            7
#define EL9_DEVICE              8   /* 3C509 */
#define EL89_PCMCIA_DEVICE      9   /* 3C589 */
#define LANCE_DEVICE            10  /* LANCE */
#define EEXP_DEVICE             11  /* Intel 82586 - EtherExpress */
#define EEPRO_DEVICE            12  /* Intel 82595 - EtherExpress PRO */
#define PKT_DEVICE              13
#define SLIP_DEVICE             14
#define CSLIP_DEVICE            15
#define LOOP_DEVICE             16
#define PPP_DEVICE              17
#define ETH360_DEVICE           18  /* Motorola 68EN360 - 68K only */
#define ETH860_DEVICE           19  /* Motorola mpc860 or mpc821 */
#define CS89X0_DEVICE           20  /* Crystal CS89[02]0 */
#define MB86964_DEVICE          21  /* Mitsubishi MB86964 */
#define CE3_PCMCIA_DEVICE       22  /* XIRCOM */
#define I82559_DEVICE           23  /* Intel Etherexpress PRO+ and 82559ER */
#define HDICM_DEVICE            24  /* HDI Cable Modem */
#define NIL_ETHER_DEVICE        25  /* used for testing purposes */


#define MAX_DEVICE_NAME_LEN 22

/* minor_number values */
#define MINOR_0         0   /* first device of same device type */
#define MINOR_1         1   /* second device of same device type */
#define MINOR_2         2   /* third device of same device type */
#define MINOR_3         3   /* fourth device of same device type */

/* iface_type values */
#define ETHER_IFACE     1   /* ethernet */
#define RS232_IFACE     2   /* rs232 (SLIP, CSLIP or PPP) */
#define LOOP_IFACE      3   /* loop back */
#define CABLE_IFACE     4   /* cable modem */

/* cable type used by 3c590 device driver;                */
/* NOTE: there is no way to override the value set in the */
/*       device table;                                    */
#define TENBASET    1
#define THINNET     2
#define THICKNET    3

#if !defined (__OID__)
/*****************************************************************
 This is really defined in SNMP.H, but is needed here for EDEVTABLE.
 Can't make sure that snmp.h appears in the header list before
 rtip.h, as snmp.h uses lots of rtip.h.....
 *****************************************************************/
/* ********************************************************************     */
/* internal representation of an ASN.1 object id (a1readoid and l1writeoid */
/* convert from ASN.1 to internal and vice versa)                           */
#define SMAXOBJID   32      /* max # of sub object ids  */
#define OBJSUBIDTYPE word   /* type of sub object ids   */
struct oid              
{
    OBJSUBIDTYPE id[SMAXOBJID]; /* array of sub-identifiers     */
    word         len;           /* length of this object id */
};
typedef struct oid * POID;
#define __OID__
#endif

typedef struct _edevtable 
{
    /* Hardware level access data and routines   */
    BOOLEAN (*open)(struct _iface  *pi);
    void    (*close)(struct _iface  *pi);
    int     (*xmit)(struct _iface  *pi, DCU msg);
    BOOLEAN (*xmit_done)(struct _iface  *pi, DCU msg, BOOLEAN success);
    void    (*proc_interrupts)(struct _iface  *pi);
    BOOLEAN (*statistics)(struct _iface  *pi);
    BOOLEAN (*setmcast)(struct _iface  *pi);

    int     device_id;   /* device type - same as device type in iface struct */

    char device_name[MAX_DEVICE_NAME_LEN];

    int minor_number;           /* minor number - if one device of a type  */
                                /* it is 0, if two devices, the devices   */
                                /* are 0 and 1, etc.                      */

    int     iface_type;         /* interface type  */

#if (defined(INCLUDE_SNMP))
    struct oid media_mib;           /* mib definitions specific to the interface */
    dword speed;                    /* bandwidth in bits/sec */
                                    /* NOTE: for RS232 baud rate is used   */
#endif

    word        mtu;            /* MAX IP packet size; used for the following: */
                                /* - to determine mss sent in TCP sync msg   */
                                /*   if on the same network, i.e. max amount */
                                /*   of data which can be received in one    */
                                /*   packet; if not on the same network      */
                                /*   send 536 for our mss)                   */
                                /* - if need to fragment and size of         */
                                /*   fragments                               */
                                /* MTU = data + IP header + TCP header       */
    word        max_mss_out;    /* MAX TCP data size to send regardless */
                                /* of mss recieved in TCP sync message   */
                                /* MSS = data                            */

    /* TCP WINDOW SIZES                                                     */
    /* They should be relative to the MTU size, i.e. for a MTU of 1500, the */
    /* MSS would be 1460, therefore with window size of 5840, 4 full-sized  */
    /* packets would fit in the window                                      */
    word        window_size_in; /* size of TCP input window */
    word        window_size_out;/* size of TCP outut window */

    /* defaults   */
    union
    {
        word io_address;
        int  comm_port;
    } default1;

    union
    {
        word mem_address;
        word cable_type;

        word baud_rate;
    } default2;

    union
    {
        int irq;
        char handshake_type;
    } default3;
} EDEVTABLE;

typedef EDEVTABLE  * PDEVTABLE;


/* *********************************************************************   */
/* INTERFACE OPTIONS                                                       */
/* *********************************************************************   */
#define IO_DEFAULT_MCAST  0x0001    /* default mcast interface to listen */
                                    /* on   */
#define IO_MAX_OUTPUT_QUE 0x0002    /* maximum number of packets which can be  */
                                    /* queued on output list      */
                                    /* (-1 = no limit = default)  */
#define IO_INPUT_WINDOW   0x0004    /* input window size */
#define IO_OUTPUT_WINDOW  0x0008    /* output window size */
#define IO_MTU            0x0010    /* MTU (max transfer unit) */

/* *********************************************************************   */
/* ******  INTERFACE STRUCTURE - Each interface on the system     ******   */
/* ******  (there will typically only  be one). Is controlled by  ******   */
/* ******  one of these structures.                               ******   */
/* *********************************************************************   */

/* statistics structure locally by ethernet (ED, SMCX etc) drivers   */
struct ether_statistics 
{
    long packets_in;
    long packets_out;
    long bytes_in;
    long bytes_out;
    long errors_in;
    long errors_out;
    long packets_lost;      
    long one_collision;             /* one collison occurred, xmit ok */
    long multiple_collisions;       /* more than one collision, xmit ok */
    long owc_collision;             /* out of window collison occurred,  */
                                    /* xmit ok   */
    long collision_errors;          /* excessive collisions, xmit aborted */
    long rx_overwrite_errors;       /* ring buffer overflow */
    long rx_frame_errors;           /* packet to large */
    long rx_crc_errors;
    long rx_fifo_errors;            /* rx fifo overrun */
    long rx_other_errors;           /* other errors not counted in SNMP */
                                    /* statistics (includes ring buffer   */
                                    /* corrupt, ring buffer overflow,     */
                                    /* frame alignment error, FIFO        */
                                    /* overrun, missed packet             */
    long tx_carrier_errors;         /* carrier sense errors */
    long tx_fifo_errors;            /* fifo underrun */
    long tx_delayed;                /* xmit delayed due to medium busy */
    long tx_sqe_errors;             /* SQE Error */
    long tx_other_errors;           /* other errors not counted in SNMP */
                                    /* statistics (includes xmit timeout,      */
                                    /* remote transmit DMA failed to complete, */
};
typedef struct ether_statistics  * PETHER_STATS;

struct rs232_statistics 
{
    dword packets_in;
    dword packets_out;
    dword bytes_in;
    dword bytes_out;
    dword errors_in;
    dword errors_out;
    dword packets_lost;      
    dword overrun_errors_in;
    dword parity_errors_in;
    dword framing_errors_in;
};
typedef struct rs232_statistics  * PRS232_STATS;

/* ******                                  */
/* Statistics accumulated during operation */
typedef struct _iface_stats 
{
    dword interface_packets_in;
    dword interface_packets_out;
    dword interface_bytes_in;
    dword interface_bytes_out;
    dword interface_errors_in;       /* # pkts dropped by driver due to errors */
    dword interface_errors_out;
    dword interface_packets_lost;   /* input packets lost (alloc fails etc) */
    dword rcv_packets;
    dword rcv_bytes;
    dword rcv_ucast;
    dword rcv_nucast;
    dword xmit_errors;
    dword xmit_packets;
    dword xmit_bytes;
    dword xmit_ucast;
    dword xmit_nucast;
    dword rcv_ip_packets;
    dword ip_fragments;
    dword ip_cksum;
    dword ip_dropped;                /* not ours, drop the packet */
    dword ip_routed;                 /* # pkts simple router rerouted */
    dword ip_options;
    dword ip_unknown;                /* unknown protocol (not TCP, UDP or ICMP) */
    dword rcv_arp_packets;
    dword rcv_rarp_packets;
    dword unk_packets;               /* not IP, RARP or BOOTP */
    dword rcv_tcp_packets;
    dword tcp_cksum;
    dword tcp_dropped;               /* no ports found */
    dword tcp_retries;               /* # pkts retransmitted */
    dword tcp_window_probes;
    dword tcp_keepalives;
    dword tcp_keepalive_retries;
    dword tcp_duplicates;
    dword tcp_options;
    dword tcp_options_us;            /* unsupported options (ignored) */
    dword rcv_udp_packets;
    dword udp_cksum;
    dword udp_dropped;               /* no port found */
    dword udp_que_full;              /* input queue is full */
    dword raw_que_full;              /* input queue is full */
    dword udp_sends;
    dword udp_send_bytes;
    dword raw_sends;
    dword rcv_raw_packets;
    dword raw_send_bytes;
    dword icmp_ping_send;
    dword icmp_ping_answered;
    dword icmp_packets;
    dword icmp_cksum;
    dword icmp_unreach;
    dword icmp_quench;
    dword icmp_redir;
    dword icmp_echo_requests;
    dword icmp_time_exceeded;
    dword icmp_param_problem;
    dword icmp_not_handled;
 } IFACE_STATS;

/* multicast information   */
typedef struct _mcast_info
{
    int     lenmclist;                  /* number of address  */
    byte    mclist_ip[CFG_MCLISTSIZE][IP_ALEN];
    byte    mclist[CFG_MCLISTSIZE * ETH_ALEN];
    int     mcast_cnt[CFG_MCLISTSIZE];  /* number of tasks set up */
                                        /* each address   */
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
    dword   report_timer[CFG_MCLISTSIZE]; /* timer to delay sending */
                                          /* reports after receiving   */
#endif
#if (INCLUDE_IGMP_V2)
    byte    last_host_toreply[CFG_MCLISTSIZE];  /* True if this host was the last  */
                                                /* to reply to a query   */
    byte    mcast_querier;                      /* state variable determines  */
                                                /* if querier                         */
                                                /* for the interface is IGMP V1 or V2 */
    int     router1_present_tmr;                /* counter is positive if  */
                                                /* querier is V1   */
#endif

} MCAST_INFO;


#if (defined(INCLUDE_DHCP_CLI) || BUILD_BINARY)

/********** DHCP ARRAY SIZE CONSTANTS *********  */
#define DHCP_PKT_OP_SIZE      312
#define DHCP_PKT_SNAME_SIZE    64
#define DHCP_PKT_FILE_SIZE    128
#define DHCP_PKT_CHADDR_SIZE   16
#define NUM_DHCP_OPS           62
#define DHCP_STD_PARAMS        10

/* STRUCT DHCP_std_params;                                           */
/* the pointers are setup to point to the option information; if the */
/* option is not available the entry is set to 0;                    */
/* the types for the options are based upon the types in the message */
/* received (i.e. 1 byte, 2 bytes or 4 bytes); they are converted    */
/* to the internal RTIP type if they differ                          */
typedef struct DHCP_std_params /* RTIP standard configuration params */
{
    /* Capitalized names in comments correspond to constants for these
     options. */
    dword *  subnet_mask;       /* SUBNET_MASK */
    dword *  dns_server;        /* DNS */
    int      dns_server_len;    /* length of dns */
    byte *   domain_name;       /* DOMAIN_NAME */
    int      domain_name_len;   /* length of domain name */
    byte *   be_a_router;       /* ROUTER_OPTION */
    word *   mdrs;              /* MDRS (maximum datagram reassembly size) */
    byte *   default_ip_ttl;    /* DEFAULT_IP_TTL */
    word *   mtu;               /* PATH_MTU_AT */
    dword *  static_route;      /* STATIC_ROUTE_OP */
    int      static_route_len;  /* length of static route information */
    dword *  router_option;     /* ROUTER_OPTION */
    int      router_option_len; /* length of router option information */
    dword *  arp_cache_timeout; /* ARP_CT_OP */
    byte *   tcp_default_ttl;   /* TCP_DEFAULT_TTL */
    dword *  tcp_ka_interval;   /* TCP_KA_INTERVAL */
    byte *   tcp_ka_garbage;    /* TCP_KA_GARBAGE */
} DHCP_std_params /* RTIP standard configuration params */;

typedef struct DHCP_std_params  * PFDHCP_std_params;

/* struct DHCP_packet   */
typedef struct DHCP_packet
{
    byte  op;
    byte  htype;
    byte  hlen;
    byte  hops;
    dword xid;
    word  secs;
    word  flags;
    dword ciaddr;                           /* address client knows it wants */
    dword yiaddr;
    dword siaddr;
    dword giaddr;
    byte  chaddr[DHCP_PKT_CHADDR_SIZE];     /* client ether address */
    byte  sname[DHCP_PKT_SNAME_SIZE];
    byte  file[DHCP_PKT_FILE_SIZE];
    byte  options[DHCP_PKT_OP_SIZE];

    word  options_index;     /* internal */
    byte  overload_type;     /* internal */
} DHCP_packet;

#define DHCP_PKT_EXTRA  3   /* size of internal fields in packet */

typedef struct DHCP_packet  * PFDHCP_packet;

/* STRUCT DHCP_session   */
typedef struct DHCP_session
{
    struct DHCP_packet     outmsg;
    struct DHCP_packet     replies[CFG_DHCP_OFFERS];
    byte                   client_ip[IP_ALEN];
    dword                  lease_time;      /* units: seconds */
    byte                   server_ip[IP_ALEN]; 
    struct DHCP_std_params params;
    /* internal   */
    byte                   packet_style;
#if (DHCP_RENEW_NO_BLOCK)
    int                    dhcpc_sock;
    long                   timeout_ticks;
    int                    retries;
    dword                  start_time;
    int                    rindex;
#endif
} DHCP_session;

typedef struct DHCP_session  * PFDHCP_session;

#endif /* (defined(INCLUDE_DHCP_CLI) || BUILD_BINARY) */


/* ******                          */
/* IP/ETHERNET address information */
typedef struct _iface_ip 
{
    byte        my_hw_addr[ETHER_ADDR_LEN]; /* Ethernet address on the board */
    byte        my_ip_addr[IP_ALEN];        /* My IP address (192.42.55.1 for example) */
    byte        my_net_bc_ip_addr[IP_ALEN]; /* My IP net-directed broadcast */
                                            /* address   */
#if (defined(INCLUDE_DHCP_CLI) || BUILD_BINARY)
    dword       orig_lease_time;            /* amount of lease time given by  */
                                            /* server   */
    dword       lease_time;                 /* amount of lease time left */
    dword       renew_lease_time;           /* time left before renew  */
                                            /* (typically .5 x orig)   */
    dword       rebind_lease_time;          /* time left before rebind */
                                            /* (typically .875 x orig)   */
    byte        dhcp_server_ip_addr[IP_ALEN];   /* IP address of server; */
                                                /* set by xn_dhcp;        */
                                                /* used for sending       */
                                                /* extend (renew) request */
#if (DHCP_RENEW_NO_BLOCK || BUILD_BINARY)
    /* extend lease from timer task information                               */
    /* NOTE: need state machine to avoid blocking or sleeping from timer task */
    #define DHCP_EXTEND_IDLE   0            /* extend is not in progress */
                                            /* NOTE: this must be 0 since the   */
                                            /*       addr structure is zeroed   */
                                            /*       at interface open          */
    #define DHCP_EXTEND_INPROG 1            /* extend is in progress */
    int          dhcp_extend_status;        /* status of extend lease */
    DHCP_session dhcp_session;              /* session used to extend lease */
#endif /* (DHCP_RENEW_NO_BLOCK || BUILD_BINARY) */

#endif /* (defined(INCLUDE_DHCP_CLI) || BUILD_BINARY) */

    byte        his_ip_addr[IP_ALEN];       /* remote IP address for dedicated lines */
                                            /* (SLIP and PPP)    */
    byte        bootp_ip_addr[IP_ALEN];     /* BOOTP IP address */
    byte        my_ip_mask[IP_ALEN];        /* subnet mask ff.ff.ff.00 for example */

    #define   IP_ADDR_VALID 0x01            /* xn_set_ip done */
    byte        valid_flags;                /* ip addr and ip mask valid flags */
    word        mtu;                        /* MAX IP packet size from device */
                                            /* table (may be overwritten by   */
                                            /* PPP negotiation)               */
    word        remote_mtu;                 /* remote MTU negotiated */
                                            /* (now valid for all interface types) */
    word        max_mss_out;                /* MAX TCP data size (regardless */
                                            /* of sync message); set from   */
                                            /* value in device table        */
    dword       metric;
#if (INCLUDE_FRAG)
    dword       max_reasm_size;             /* maximum reassembled packet size */
                                            /* (replaces global max_frag_size) */
#endif /* (INCLUDE_FRAG) */
} IFACE_IP;

/* ******   */
#if (defined(INCLUDE_PPP))
#ifndef __PPP_TYPES
#define __PPP_TYPES
    typedef struct ppp_s  * PPPPS;    
#endif
#endif

typedef struct _iface 
{
    OS_IFACE_CONTROL ctrl;              /* Iface Output and ARP Output queues */

    PDEVTABLE   pdev;                   /* IO routines and device type */
#if (INCLUDE_TASK_ISRS)
    int         irq_no;                 /* IRQ number to use when task calls */
                                        /* rtip_handler[irq](rtip_args[irq])   */
#endif
    int         xmit_que_depth;         /* depth of driver's output que; */
                                        /* default is 1; can be set higher   */
                                        /* by device open                    */
    int         xmit_done;              /* count of number of signals */
                                        /* which are due to send complete   */
    int         xmit_started;           /* count of number xmits in progress */
                                        /* which are due to send complete   */
#if (!INCLUDE_XMIT_QUE)
    DCU         xmit_dcu;               /* DCU which was previously sent */
#endif
    int         xmit_done_timer;        /* timer used by timer task to */
                                        /* detect send timeouts   */
    int         xmit_status;            /* used to pass xmit status (errno) */
                                        /* to IP layer   */
    int         open_count;             /* if 0, not in use */

    #define CLOSE_IN_PROGRESS 0x01      /* IP task will close interface */
                                        /* (rs232_connection_lost)   */
    int         iface_flags;
    int         minor_number;           /* Offset from first entry of same type */
                                        /*   for the device (SLIP and PPP   */
                                        /*   both use RS232)                */
    int         max_output_que;         /* maximum number of packets which */
                                        /*   can be queued on output list    */
                                        /*   where -1 = no limit (default)   */
    int         no_output_que;          /* number of packets queued on */
                                        /*   output list    */

    IFACE_IP    addr;                   /* IP/ETHERNET address information */

#    if (defined(INCLUDE_PPP))
        PPPPS   edv;                    /* PPP control block */
#    endif

#    if (INCLUDE_KEEP_STATS)
        IFACE_STATS stats;              /* Statistics accumulated during  */
                                        /* operation   */
#    endif

    union
    {
        PETHER_STATS ether_stats;           /* ethernet specific statistics */
        PRS232_STATS rs232_stats;           /* rs232 specific statistics */
    } driver_stats;

    /* When the user calls ed_set_multicast() we put the addresses here
       and the size of the array.
       The array is broken up into six byte chunks, each representing 
       an address. The length of the array is in bytes not addresses. */
    MCAST_INFO mcast;

#    if (defined(INCLUDE_SNMP))
        dword   lastchange;             /* sysUpTime when interface opened */
                                        /* or closed   */
#    endif
} IFACE;

/* convert offset to interface structure   */
#define PI_FROM_OFF(pi, iface_no)          \
    if ((word)(iface_no) < CFG_NIFACES)    \
    {                                      \
        pi = (PIFACE) &ifaces[(iface_no)]; \
    }                                      \
    else                                   \
    {                                      \
        pi = (PIFACE)0;                    \
    }


/* ********************************************************************   */
/* ******  RS232                                                 ******   */
/* ********************************************************************   */
#define SLIP_END 0300
#define SLIP_ESC 0333
#define SLIP_ESC_END 0334
#define SLIP_ESC_ESC 0335

/* PPP frame format (see pg 6 of RFC 1331)   */
#if (defined(INCLUDE_PPP))
/* Define this structure here to untangle header include orders.
   see ppp.h for ppp_hdr */
struct ppp_hdr_alias
{                                
    byte   addr;
    byte   control;
    word  protocol;
};
#endif
/* ******   */
typedef struct _rs232_if_info
{
    int     index;      /* index into rs232_if_info_arry */
    /* These three field pass info between the app layer and the driver    */
    int     comm_port;    /* Comm Port */
    int     baud_rate;   /* Baud rate - see above */
    char    handshake_type;     /* (N)one (D)tr/Dsr (R)ts/Cts */

    PIFACE  rs232_pi;
    byte    rs232_end;
    struct  rs232_statistics stats;
    PFBYTE  input_buffer;
    int     input_buffer_len;
    /* circular output buffer written to by uart_send   */
    PFBYTE  output_buffer;          
    int     output_buffer_len;
#if (INCLUDE_CSLIP)
    /* Van Jacobson TCP/IP header compression   */
    struct slcompress  *cslip_slhcp;
#endif
#if (defined(INCLUDE_PPP))
    BOOLEAN in_header;
    word    calc_fcs;
    byte    header[4];
    dword   rs232_accm;    
    struct ppp_hdr_alias ph;
#endif
    /* escape buffer   */
    /* We escacpe chars to send in this buffer before calling uart_send.
       Note: Leave the +10.. the blocking code needs some breathing room */ 
    byte out_buf_esc_base[CFG_RS232_XMBUFSIZE+10];

    /* pointers to escaped buffer (out_buf_esc_base) which is being output;    */
    /* this is need in case need to wait for room to open up in                */
    /* circular output buffer                                                  */
    PFBYTE   out_buf_esc_out;   /* pointer to next byte to send to uart_send */
    int      nout_esc;          /* number of chars in out_buf_esc_out */
    PFBYTE   out_buf_esc_in;    /* pointer to next byte to write */

#if (defined(INCLUDE_PPP))
    word     out_buf_calc_fcs;  /* FCS calculation */
    dword    out_buf_accm;
#endif  

    /* pointer to DCU which is being output; this is needed in case   */
    /* need to wait for room to open up in circular output buffer     */
    PFBYTE   packet_out;
    int      packet_out_left;

    /* INPUT INFO   */
#if (defined(INCLUDE_MODEM))
    BOOLEAN  raw_mode;
    PFCHAR   raw_mode_buffer;
    int      raw_mode_index;
    DCU      raw_mode_buffer_dcu;
#endif
    DCU      msg_in;        /* input packet - will be sent to input list */
                            /* when pkt separator received   */
    PFBYTE   pb_in;
    BOOLEAN  esc_chars;
    BOOLEAN  toss_chars;
    int      length;
} RS232_IF_INFO;
typedef struct _rs232_if_info  *PRS232_IF_INFO;

#if (defined(INCLUDE_MODEM))
/* *********************************************************************   */
/* MODEM                                                                   */
/* *********************************************************************   */

/* constants for autologin commands   */
#define AL_WAIT     1
#define AL_WAITLIST 2
#define AL_BRKERR   3
#define AL_BRKFND   4
#define AL_SEND     5
#define AL_SLEEP    6
#define AL_LABEL    7                                                        
#define AL_PRINT    8   
#define AL_END      9                                  
#define AL_ENDERR  10                                  

typedef struct al_command
{
    int    command;
    PFCHAR str_arg;
    word   num_arg;
} al_command;
typedef struct al_command  *PAL_COMMAND;

#endif



/* *********************************************************************   */
/* BOOTP                                                                   */
/* *********************************************************************   */

#if (INCLUDE_BOOTP || defined(INCLUDE_DHCP_CLI) || defined(INCLUDE_DHCP_SRV))
/********** CONSTANTS FOR 'OP' FIELD IN DHCP/BOOTP MESSAGE *********  */
#define BOOTREQUEST 1
#define BOOTREPLY   2
#endif /* (INCLUDE_BOOTP || defined(INCLUDE_DHCP_CLI) || defined(INCLUDE_DHCP_SRV)) */

#if (INCLUDE_BOOTP)
/* BOOTP support    */

/* This is the bootp packet sent between client & server    */
struct bootpkt
{
    byte    bp_op;          /* packet opcode type  */
    byte    bp_htype;               /* hardware addr type  */
    byte    bp_hlen;                /* hardware addr length  */
    byte    bp_hops;                /* gateway hops  */
    dword   bp_xid;                 /* transaction ID  */
    word    bp_secs;                /* seconds since boot began      */
    word    bp_unused;
    byte    bp_ciaddr[IP_ALEN];     /* client IP address  */
    byte    bp_yiaddr[IP_ALEN];     /* 'your' IP address  */
    byte    bp_siaddr[IP_ALEN];     /* server IP address  */
    byte    bp_giaddr[IP_ALEN];     /* gateway IP address  */
    byte    bp_chaddr[16];          /* client hardware address  */
    byte    bp_sname[64];           /* server host name  */
    byte    bp_file[128];           /* boot file name  */
    byte    bp_vend[64];            /* vendor-specific area  */
};

typedef struct static_route_t 
{
    byte dest_ip[IP_ALEN];       /* destination addr */
    byte gw_ip[IP_ALEN];         /* gateway's addr */
} STATIC_ROUTE;

/* We parse the BOOTP packet returned by the server and put it into         */
/* One of these structures. This seperates the parsing and processing       */
/* This is especially important in version 1 because we are adding gateways */
/* and name servers incrementally.                                          */
/* Since it is a big structure we use a packet structure to allocate        */
/* the storage. We point pself at the structure so we can free the          */
/* structure when done with it.                                             */

struct boot_p_results 
{
    DCU     pself;                     /* We put bootp results in a packet  */
                                       /* structure   */
    BOOLEAN have_mask;                 /* True is subnet mask returned */
    byte    my_ip_address[IP_ALEN];    /* local IP address  */
    byte    bootp_ip_address[IP_ALEN]; /* local IP address  */
    byte    my_net_mask[IP_ALEN];      /* Subnet mask */
/*
 * BOOTP needs to support assignment of host name and default
 * domain name.
*/
    byte    my_host_name[CFG_HOST_NAME_LEN];    /* My host name   */
    byte    my_domain_name[CFG_DNS_NAME_LEN];   /* My domain name */
    byte    default_gateway[IP_ALEN];  /* Default gateway */
    int     n_gateways;                /* Number of gateways in vendor  */
                                       /* specific   */
    byte    gateways[CFG_RTSIZE][IP_ALEN];
    int     n_domservers;
    byte    domservers[CFG_MAX_DNS_SRV][IP_ALEN];   /* Allow up to CFG_MAX_DNS_SRV */
    int     n_static_routes;
    STATIC_ROUTE static_routes[CFG_RTSIZE];   /* static routes */
};

typedef struct boot_p_results  * PBOOTR;

/* UDP port numbers, server and client.    */
#define IPPORT_BOOTPS        67
#define IPPORT_BOOTPC        68

/* *********************************************************************   */
/* "vendor" data permitted for Stanford boot clients.                      */
struct vend 
{
    byte    v_magic[4];    /* magic number */
    dword   v_flags;       /* flags/opcodes, etc. */
    byte    v_unused[56];  /* currently unused  */
};

#define VM_STANFORD    "STAN"               /* v_magic for Stanford  */
#define VM_RFC1048      "\143\202\123\143"  /* same as 99.130.83.99 */

/* v_flags values   */
#define VF_PCBOOT          1    /* an IBMPC or Mac wants environment info */
#define VF_HELP            2    /* help me, I'm not registered  */
#define TAG_BOOTFILE_SIZE  13   /* tag used by vend fields rfc 1048 */

void parse_bootpacket(PBOOTPKT pb, PBOOTR  presults);

#endif /* (INCLUDE_BOOTP) */


/* *********************************************************************   */
/* ******    BGET                                                 ******   */
/* *********************************************************************   */
/* track calls to bget and brel check for invalid frees                    */
#define INCLUDE_DEBUG_MALLOC      1

/* check for overwritting end of dynamic memory   */
#define INCLUDE_GUARD_MALLOC      1

/* number of malloc's to track   */
#define CFG_DEBUG_MALLOC_SIZE 1000

#define BGET_OVERHEAD 16

#if (INCLUDE_GUARD_MALLOC)
#define GUARD_MALLOC_SIZE 16        /* number of guard bytes */
#else
#define GUARD_MALLOC_SIZE 0         /* DO NOT CHANGE */
#endif

#if (INCLUDE_DEBUG_MALLOC)
#define xn_malloc(A, B) debug_bget(A, B)
#define xn_free(A)      debug_brel(A)
#else
#define xn_malloc(A, B) bget(A)
#define xn_free(A)      brel(A)
#endif

/* ********************************************************************   */
/* who parameter to xn_malloc                                             */
/* NOTE: who parameter used for xn_malloc                                 */
#define XDRBYTES_MALLOC     0x1001
#define XDRSTRING_MALLOC    0x1002
#define XDRARR_MALLOC       0x1003
#define XDRREF_MALLOC       0x1004
#define XDRCALL1_MALLOC     0x1005
#define XDRCALL2_MALLOC     0x1006
#define XDRREC1_MALLOC      0x1007
#define XDRREC2_MALLOC      0x1008
#define NSPROG_MALLOC       0x1009
#define NSREAD_MALLOC       0x1010
#define NSPATH_MALLOC       0x1011
#define ALLOCDIR_MALLOC     0x1012
#define UNIX_MALLOC         0x1013
#define CACHE_MALLOC        0x1014
#define XDRBUF_MALLOC       0x1015
#define FTP_XFER_MALLOC     0x1016
#define COOKIE_MALLOC       0x1017
#define COOKIE_NAME_MALLOC  0x1018
#define FHANDLE_MALLOC      0x1019      /* should be last */

/* *********************************************************************   */
/* ******    MULTICAST                                            ******   */
/* *********************************************************************   */

/*
 * Macro to map an IP multicast address to an Ethernet multicast address.
 * The high-order 25 bits of the Ethernet address are statically assigned,
 * and the low-order 23 bits are taken from the low end of the IP address.
 * Complements NetBsd
 */
#define ETHER_MAP_IP_MULTICAST(ipaddr, enaddr) \
    /* PFBYTE ipaddr; */                       \
    /* PFBYTE enaddr;      */                  \
{                                              \
    (enaddr)[0] = (byte)0x01;                  \
    (enaddr)[1] = (byte)0x00;                  \
    (enaddr)[2] = (byte)0x5e;                  \
    (enaddr)[3] = (byte) ((ipaddr)[1] & 0x7f); \
    (enaddr)[4] = (ipaddr)[2];                 \
    (enaddr)[5] = (ipaddr)[3];                 \
}            

/* Macro to set address I to B0, B1, B2, B3   */
#define SETMCASTADDR(P, I, B0, B1, B2, B3) \
    *(P+(4*I)+0) = B0; *(P+(4*I)+1) = B1; *(P+(4*I)+2) = B2; *(P+(4*I)+3) = B3;


/* *********************************************************************   */
/* ******    register initialization routines                     ******   */
/* *********************************************************************   */

typedef void (*REGISTER_PROC)(void);

typedef struct _init_fncs  * P_INIT_FNCS;
typedef struct _init_fncs
{
    REGISTER_PROC init_fnc;
    P_INIT_FNCS   nxt_fnc;
} INIT_FNCS;


/* *********************************************************************   */
/* ******    space saving function macros                         ******   */
/* *********************************************************************   */

#if (!INCLUDE_ERROR_CHECKING)
#define api_sock_to_port(socket_index) alloced_ports[(socket_index)]
#endif

/* *********************************************************************   */
/* ******    REGISTER ADD-ONS                                     ******   */
/* *********************************************************************   */

/* macros to register add-ons   */
#define XN_REGISTER_SNMP()       xn_register_init_fnc(&snmp_fnc, init_snmp);
#define XN_REGISTER_DHCP_CLI()   xn_register_init_fnc(&dhcp_fnc, init_dhcp);
#define XN_REGISTER_FTP_SRV()    xn_register_init_fnc(&ftp_fnc, init_ftp_srv);
#define XN_REGISTER_WEB_SRV()    xn_register_init_fnc(&web_fnc, init_web_srv);
#define XN_REGISTER_TELNET_SRV() xn_register_init_fnc(&telnet_fnc, init_telnet_srv);

#if (defined(INCLUDE_SNMP))
extern INIT_FNCS  snmp_fnc;       /* used to register SNMP init fnc */
#endif      /* end of if SNMP */

#if (defined(INCLUDE_DHCP_CLI))
extern INIT_FNCS  dhcp_fnc;       /* used to register DHCP init fnc */
#endif

#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
extern INIT_FNCS  ftp_fnc;        /* used to register FTP init fnc */
#endif

#if (defined(INCLUDE_WEB))
extern INIT_FNCS  web_fnc;        /* used to register WEB init fnc */
#endif

#if (defined(INCLUDE_TELNET_SRV))
extern INIT_FNCS  telnet_fnc; /* used to register TELNET init fnc */
#endif
    
/* *********************************************************************   */
/* ******    parameter, return values etc                         ******   */
/* *********************************************************************   */

/* parameter to xn_interface_info   */
typedef struct _iface_info
{
    int  device_id;                 /* device type (NE2000_DEVICE etc) */
    byte my_ip_address[IP_ALEN];    /* local ip address */
    byte ip_mask[IP_ALEN];          /* network mask */
    byte his_ip_address[IP_ALEN];   /* remote ip address -
                                       valid only for SLIP, CSLIP or PPP */
    byte bootp_ip_address[IP_ALEN]; /* valid if BOOTP was done */
    int  mtu;
    int  remote_mtu;                /* remote MTU negotiated */
                                    /* (now valid for all interface types) */
} IFACE_INFO;
typedef struct _iface_info  * PIFACE_INFO;

/* parameter option_value to xn_ip_set_option for options STRICT ROUTE   */
/* and LOOSE ROUTE                                                       */
typedef struct _route_info
{
    int    route_len;
    PFBYTE route_addresses;
} ROUTE_INFO;
typedef struct _route_info  * PROUTE_INFO;

/* parameter to trans_state()   */
#define FROM_INTERPRET      TRUE
#define NOT_FROM_INTERPRET  FALSE

/* parameter options to tcpsend()   */
#define NO_OPTIONS 1
#define MSS_OPTION 2

/* parameters to tcpsend() which are plugged in tcp output packet   */
typedef struct tcp_out_params
{
    word    dlen;
    byte    tcp_flags;
    int     msg_type;           /* keepalive pkt */
} TCP_OUT_PARAMS;

/* parameter to tc_tcpsend()   */
#define KEEPALIVE        1
#define NORMAL_SEND      2
#define NORMAL_DATA_ONLY 3  /* send packet only if can send data; */
                            /* already passed sender SWS and NAGLE test   */
#define NORMAL_DATA      4  /* send packet along with any data; */
                            /* passed sender SWS and NAGLE test   */
#define RETRANS          5  /* retransmit due to timeout */
#define FAST_RETRANS     6  /* fast retransmit due to dup acks */
#define WINDOW_PROBE     7  /* window probe - i.e. send 1 byte */

/* parameter to tc_ino2_iface   */
#define SET_ERRNO        TRUE
#define DONT_SET_ERRNO   FALSE

/* return values from check_syn()   */
#define VALID_PKT       1
#define DROP_PKT        2
#define PROC_FLAGS_ONLY 3

/* return values from closesocket    */
/* NOTE: errno can also be returned  */
#define CLOSE_SUCCESS   0
#define PORT_FREED     -1

/* parameter to xn_pkt_data_pointer   */
#define INPUT_PKT       1   /* pkt was input, therefore, all fields are  */
                            /* set up   */
#define OUTPUT_PKT      2   /* pkt will be used for output, no fields in  */
                            /* packet been set up   */
#define OUTPUT_FRAG_PKT 3   /* pkt will be used for output, frag fields are */
                            /* already set up   */

/* parameter to tc_find_accept_port   */
#define TAKE_SLAVE_OFF      TRUE
#define NO_TAKE_SLAVE_OFF   FALSE

/* parameter to tc_udp_pk_send   */
#define NO_FRAG 0

/* parameter to xn_abort   */
#define SEND_RESET      TRUE
#define DONT_SEND_RESET FALSE

/* parameter to xn_interface_mcast_entry() and xn_snmp_config_trap()   */
#define SET_ENTRY       1
#define ADD_ENTRY       2
#define DELETE_ENTRY    3
#define CLEAR_ENTRY     4

/* tcp - parameter to setup_ws   */
#define INPUT  1
#define OUTPUT 2



/* values for resource_initialized   */
#define INIT_NOT_DONE 0
#define INIT_DONE     1
#define INIT_IN_PROG  2

/* *********************************************************************   */
/* ******        TIMERS                                            *****   */
/* *********************************************************************   */
/* There is one of these structures for each simulated timer.
 * Whenever the timer is running, it is on a linked list
 * pointed to by "Timers". 
 *
 * Stopping a timer or letting it expire causes it to be removed
 * from the list. Starting a timer puts it on the list.
 */

typedef struct ebs_timer  *PTIMER;
typedef struct ebs_timer 
{
    PTIMER       next;                      /* Linked-list pointer */
    int          duration;                  /* Duration of timer, in seconds */
    int          expiration;                /* expiration timer - counts down */
    void         (*func) (void  *);   /* Function to call at timer expiration */
    void  *arg;                       /* Arg to pass timeout function */

    #define TIMER_STOP      0
    #define TIMER_RUN       1
    #define TIMER_EXPIRE    2
    byte         state;                 /* Timer state */
} EBS_TIMER;

/*****************************************************************   */
/* TASK STUFF                                                        */
/*****************************************************************   */

/* maximum number of tasks which will be spawned to handle server requests   */
#define TASKS_MAX_SPAWN \
    (CFG_WEB_MAX_SPAWN+CFG_FTP_MAX_SPAWN+CFG_TELNET_MAX_SPAWN)

/* set up simplier defines for spawning task for server based up        */
/* if the protocol is configure and if spawning of task to process      */
/* requests is configured                                               */
/* NOTE: if POLLOS must use SPAWN code; even though it does not spawn   */
/*       the request is serviced with the spawn code at poll_os_cycle() */
#if (defined(INCLUDE_FTP) && INCLUDE_FTP_SRV)
#if (CFG_SPAWN_FTP)
#define SPAWN_FTP 1
#else
#define SPAWN_FTP 0     /* FTP SERVER but not SPAWN */
#endif
#else
#define SPAWN_FTP 0     /* FTP SERVER not configured */
#endif

#if (defined(INCLUDE_TELNET_SRV))
#if (CFG_SPAWN_TELNET)
#define SPAWN_TELNET 1
#else
#define SPAWN_TELNET 0      /* TELNET SERVER but not SPAWN */
#endif
#else
#define SPAWN_TELNET 0      /* TELNET SERVER not configured */
#endif

#if (defined(INCLUDE_WEB))
#if (CFG_SPAWN_WEB)
#define SPAWN_WEB 1
#else
#define SPAWN_WEB 0     /* WEB SERVER but not SPAWN */
#endif
#else
#define SPAWN_WEB 0     /* WEB SERVER not configured */
#endif


#if (defined(INCLUDE_WEB) || INCLUDE_FTP_SRV || defined(INCLUDE_TELNET_SRV))
/* parameter passed to server processing routines in tasks.c   */
typedef struct server_context
{
    int       server_port;      /* port number */
    int       master_socket;    /* master socket */
    int       option_off;       /* socket option to turn off */
    int       option_on;        /* socket option to turn on */
    int       backlog;          /* backlog size for listen() */
    BOOLEAN   (*server_prot)(int socket_no, int proto_index);
    char      task_name[10];    /* name of task */
    int       task_class;       /* use this for spawning */
    /* map of available contexts we can allocate from   */
    int       n_contexts_available;
    char      ctxt_avail_map[CFG_MAX_CONTEXT];
} server_context;
typedef struct server_context  *PSERVER_CONTEXT;

#endif

#if (defined(INCLUDE_SMTP) || defined(INCLUDE_WEB))
/* *********************************************************************   */
/* BASE 64 ENCODING/DECODING STUFF                                         */
/* *********************************************************************   */
typedef struct _base64_enconde_context
{
    int  current_line_length;
    byte triplet[3];
    byte bytes_in_triplet;
    byte line_len;              /* length of line before putting in \r\n; */
                                /* 0 means unlimited length   */
} base64_encode_context;                     
typedef base64_encode_context  *PBASE64_ENCODE_CONTEXT;

#define BASE64_LINE_LENGTH 76

/* calculates the maximum length of an encoded string given the length   */
/* if the input (i.e. the unencoded string)                              */
/* For example, if you want to encode read_buf which is 512 bytes into   */
/* base64_buf, you would declare the 2 buffers as follows:               */
/*  byte read_buf[512];                                                  */
/*  byte base64_buf[BASE64_MAX_ENCODED_SIZE(512)];                       */
#define BASE64_MAX_ENCODED_SIZE(input_size)     \
(((((unsigned long)input_size)/3UL+1UL)*4UL)+2*(((((unsigned long)input_size)/\
3UL+1UL)*4UL)/BASE64_LINE_LENGTH+1UL))
#endif

#if (defined(INCLUDE_POP3))
/* *********************************************************************   */
typedef struct 
{
    byte quad[4];
    byte bytes_in_quad;
} base64_decode_context;
typedef base64_decode_context  *PBASE64_DECODE_CONTEXT;

/* calculates the maximum length of an input string, i.e. the unencoded    */
/* string given the length if the encoded string                           */
/* For example, if you know you want to write at most 512 bytes at a time, */
/* you would declare the 2 buffers as follows:                             */
/*  byte read_buf[BASE64_MAX_INPUT_SIZE(512)];                             */
/*  byte base64_buf[512];                                                  */
#define BASE64_MAX_INPUT_SIZE(encoded_size)  \
(((((unsigned long)encoded_size)*BASE64_LINE_LENGTH)/(4UL*BASE64_LINE_LENGTH\
+6UL) - 1UL) * 3UL)

#endif

/* *********************************************************************   */
/* ******       EXTERNS declaration section.                      ******   */
/* *********************************************************************   */
/*                                                                         */
/*  Global variables are declared in rtipdata.c                            */

extern BOOLEAN  rtip_initialized;
extern const byte  broadaddr[ETH_ALEN];
extern const byte  nulladdr[ETH_ALEN];
extern const byte  ip_ffaddr[IP_ALEN];
extern const byte  ip_nulladdr[IP_ALEN];
extern const byte  ip_lbmask[IP_ALEN];
extern const byte  ip_a_mask[IP_ALEN];
extern const byte  ip_b_mask[IP_ALEN];
extern const byte  ip_c_mask[IP_ALEN];
extern word  ipsequence;
extern IFACE  ifaces[CFG_NIFACES];    /* interface structures */

/* array of allocated port pointers   */
extern PANYPORT  alloced_ports[CFG_NUDPPORTS+CFG_NTCPPORTS];


/* *********************************************************************   */
/* ******                  ENTER API MACRO                        ******   */
/* *********************************************************************   */

/* parmeter to RTIP_API_ENTER   */
#if (INCLUDE_API_STR)
    extern const char  xn_rarp_name[8];
    extern const char  xn_bootp_name[9];
    extern const char  xn_ping_name[8];
    extern const char  xn_set_ip_name[10];
    extern const char  xn_attach_name[10];
    extern const char  xn_rt_add_name[10];
    extern const char  xn_rt_del_name[10];
    extern const char  xn_abort_name[9];
    extern const char  xn_pkt_alloc_name[13];
    extern const char  xn_pkt_data_max_name[16];
    extern const char  xn_data_pointer_name[16];
    extern const char  xn_pkt_data_size_name[17];
    extern const char  xn_pkt_recv_name[29];
    extern const char  xn_pkt_send_name[27];
    extern const char  xn_interface_open_name[18];
    extern const char  xn_interface_opt_name[17];
    extern const char  xn_pkt_free_name[12];
    extern const char  xn_tcp_is_connect_name[18];
    extern const char  xn_tcp_is_read_name[15];
    extern const char  xn_tcp_is_write_name[16];
    extern const char  xn_getlasterror_name[16];
    extern const char  xn_geterror_string_name[19];
    extern const char  xn_arp_send_name[12];
    extern const char  socket_name[7];
    extern const char  listen_name[7];
    extern const char  connect_name[8];
    extern const char  bind_name[5];
    extern const char  accept_name[7];
    extern const char  getsockopt_name[11];
    extern const char  setsockopt_name[11];
    extern const char  ioctlsocket_name[12];
    extern const char  select_name[7];
    extern const char  shutdown_name[9];
    extern const char  closesocket_name[12];
    extern const char  recv_name[14];
    extern const char  send_name[12];
    extern const char  getpeername_name[12];
    extern const char  getsockname_name[12];
#endif  

/* *********************************************************************   */
/* ******   redefinitions of TCP functions if TCP not defined     ******   */
/* *********************************************************************   */
#if (!INCLUDE_TCP)
int tc_tcp_error(int rtip_errno);
int tc_tcp_error_zero(int rtip_errno);
int tc_tcp_error_errno(int rtip_errno);

#define tc_tcp_sock_alloc(A)         (PTCPPORT) tc_tcp_error_zero(EOPNOTSUPPORT)
#define tc_tcp_bind(A,B,C,D)         tc_tcp_error(EOPNOTSUPPORT)
#define tc_tcp_listen(A,B,C)         tc_tcp_error(EOPNOTSUPPORT)
#define tc_tcp_accept(A)             (PTCPPORT) tc_tcp_error_zero(EOPNOTSUPPORT)
#define tc_tcp_connect(A,B,C)        tc_tcp_error(EOPNOTSUPPORT)
#define tc_tcp_pk_peer_address(A,B,C) tc_tcp_error(0)
#define tc_tcp_read(A,B,C,D,E,F)     tc_tcp_error(EOPNOTSUPPORT)
#define tc_tcp_write(A,B,C,D,E,F)    tc_tcp_error(EOPNOTSUPPORT)
#define tc_tcp_abort(A,B)            tc_tcp_error(EOPNOTSUPPORT)
#define tc_tcp_close(A)              tc_tcp_error(EOPNOTSUPPORT)
#define tc_find_accept_port(A,B)     (PTCPPORT)tc_tcp_error_zero(EOPNOTSUPPORT)
#define tc_is_read_state(A)          (BOOLEAN)tc_tcp_error_zero(0)
#define tc_is_write_state(A)         (BOOLEAN)tc_tcp_error_zero(0)
#define tc_tcpsend(A,B,C,D,E)        tc_tcp_error_errno(EOPNOTSUPPORT)
#define tc_tcp_timeout(A, B)         tc_tcp_error(0)
#endif

#if (!INCLUDE_UDP)
int tc_udp_error(int rtip_errno);
int tc_udp_error_zero(int rtip_errno);
int tc_udp_error_errno(int rtip_errno);

#define tc_udp_sock_alloc(A, B)      (PTCPPORT) tc_udp_error_zero(EOPNOTSUPPORT)
#define tc_udp_bind(A, B, C)         tc_udp_error(EOPNOTSUPPORT)
#define tc_udp_connect(A, B, C)      tc_udp_error(EOPNOTSUPPORT)
#define tc_udp_pk_peer_address(A, B, C) tc_udp_error(0)
#define tc_udp_close(A)              tc_udp_error(EOPNOTSUPPORT)
#endif

/* *********************************************************************   */
/* ******  redefinitions of ICMP functions if ICMP not defined    ******   */
/* *********************************************************************   */
#if (!INCLUDE_ICMP)
#define tc_icmp_send(A, B, C, D)
#define check_send_icmp(A)          FALSE
#endif

/* *********************************************************************   */
/* ******    redefinitions of DNS functions if DNS not defined    ******   */
/* *********************************************************************   */
#if (!INCLUDE_DNS)
#define init_dns()
#endif

/* *********************************************************************   */
/* ***** definition of who called os_alloc_packet (passed as a parameter); */
/* ***** used for tracking packets (see INCLUDE_TRK_PACKETS)               */
/* ***** NOTE: also passed to xn_malloc                                    */
/* *********************************************************************   */
#define ARP_SEND_ALLOC          1       /* arp.c */
#define CAST_ALLOC              2       /* arp.c */
#define RARP_SEND_ALLOC         3       /* arp.c */
#define DE4X5_ALLOC             4       /* de4x5.c */
#define DNS_STRING_ALLOC        5       /* dns.c */
#define DNS_SPACE_ALLOC         6       /* dns.c */
#define DNS_HOST1_ALLOC         7       /* dns.c */
#define DNS_HOST2_ALLOC         8       /* dns.c */
#define DNS_HOST3_ALLOC         9       /* dns.c */
#define FRAG_ALLOC              10      /* fragment.c */
#define ICMP_ALLOC              11      /* icmp.c */
#define IGMP_ALLOC              12      /* igmp.c */
#define ED_ALLOC                13      /* ifed.c */
#define EEXP_ALLOC              14      /* eexpress.c */
#define EEPRO_ALLOC             15      /* eepro595.c */
#define EL89_ALLOC              16      /* 3c589.c */
#define EL9_ALLOC               17      /* 3c509.c */
#define LANCE_ALLOC             18      /* lance.c */
#define LOOP_ALLOC              19      /* loop.c */
#define PKT_ALLOC               20      /* packet.c */
#define PPP_ALLOC               21      /* ppp.c */
#define FSM_TR_ALLOC            22      /* pppfsm.c */
#define FSM_TA_ALLOC            23      /* pppfsm.c */
#define IPCP_MR_ALLOC           24      /* pppipcp.c */
#define IPCP_REPLY_ALLOC        25      /* pppipcp.c */
#define LCP_MR_ALLOC            26      /* ppplcp.c */
#define LCP_REPLY_ALLOC         27      /* ppplcp.c */
#define PAP_MR_ALLOC            28      /* ppppap.c */
#define PAP_REPLY_ALLOC         29      /* ppppap.c */
#define CHAP_MR_ALLOC           30      /* pppchap.c */
#define CHAP_REPLYC_ALLOC       31      /* pppchap.c */
#define CHAP_REPLYR_ALLOC       32      /* pppchap.c */
#define ECHO_ALLOC              33      /* pppfsm.c */
#define RS232_IN_ALLOC          34      /* rs232.c */
#define RS232_OUT1_ALLOC        35      /* rs232.c */
#define RS232_OUT2_ALLOC        36      /* rs232.c */
#define RS232_BUF_ALLOC         37      /* rs232.c */
#define BOOTP_ALLOC             38      /* rtipapi.c */
#define PING_ALLOC              39      /* rtipapi.c */
#define USER_ALLOC              40      /* rtipapi.c */
#define MODEM_ALLOC             41      /* rtipapi.c */
#define MODEM_ANS_ALLOC         42      /* rtipapi.c */
#define SLIP_ALLOC              43      /* slip.c */
#define SMC_ALLOC               44      /* smc91c9x.c */
#define SENDTO_ALLOC            45      /* socket.c */
#define TCP_RESET_ALLOC         46      /* tcp.c */
#define TCP_OUTPUT_ALLOC        47      /* tcp.c */
#define TCP_QUE_IN_ALLOC        48      /* tcp.c */
#define TCP_QUE_OUT_ALLOC       49      /* tcp.c */
#define RAW_RCV                 50      /* udp.c */
#define LINE_INIT1_ALLOC        51      /* rtipapi.c */
#define LINE_INIT2_ALLOC        52      /* rtipapi.c */
#define LINE_PUT_ALLOC          53      /* rtipapi.c */
#define RS232_RAW_ALLOC         54      /* rs232.c */
#define CS89X0_ALLOC            55      /* cs89x0.c */
#define ETH360_ALLOC            56      /* eth360.c */
#define ETH860_ALLOC            57      /* eth860.c */
#define CLOSE_IFACE_ALLOC       58      /* iface.c */
#define DCU_ALLOC_CORE_ALLOC    59      /* os.c  */
#define MB86964_ALLOC           60      /* MB86964.c */
#define XIRCOM_ALLOC            61      /* xircom.c */
#define I82559_ALLOC            63      /* i82559.c */
#ifdef INCLUDE_HDICABLEMODEM
#define HDICM_ALLOC             64      /* HDI Cable Modem */
#endif
#define NFS_AUTHU_ALLOC        100      /* ncauth.c */
#define NFS_DYN_ALLOC          101      /* nfs_util.c */
#define NFS_UNIVERSAL_ALLOC    102      /* nsrpc.c */
#define NFS_MNT_ALLOC          103      /* nsmount.c */
#define NFS_UMNT_ALLOC         104      /* nsmount.c */
#define NFS_LOOKUP_ALLOC       105      /* nsnfs.c */
#define NFS_CREATE_ALLOC       106      /* nsnfs.c */
#define NFS_REMOVE_ALLOC       107      /* nsnfs.c */
#define NFS_RENAME_FROM_ALLOC  108      /* nsnfs.c */
#define NFS_RENAME_TO_ALLOC    109      /* nsnfs.c */
#define NFS_MKDIR_ALLOC        110      /* nsnfs.c */
#define NFS_RMDIR_ALLOC        111      /* nsnfs.c */
#define NFS_READDIR_ALLOC      112      /* nsnfs.c */
#define FTP_DAEMON_ALLOC       113      /* ftpsrv.c */
#define SNMP_IO_ALLOC          114      /* snmpapi.c */
#define SNMP_RQD_ALLOC         115      /* snmpapi.c */
#define SNMP_DYN_ALLOC         116      /* snmputil.c */
#define SNMP_SNB2A_ALLOC       117      /* snmputil.c */
#define SNMP_RSLV_ALLOC        118      /* snmputil.c */
#define SNMP_MKSNMP_ALLOC      119      /* snmpproc.c */
#define SNMP_MKTRAP_ALLOC      120      /* snmpproc.c */
#define SNMP_MKTRAPV2_ALLOC    121      /* snmpproc.c */
#define WEB_USER_ALLOC         122      /* in webserm directory */
#define WEB_MHDR_ALLOC         123      /* webproc.c */
#define WEB_XFER_ALLOC         124      /* webproc.c */
#define RIP_ALLOC              125      /* rip.c */
#define SMTP_FORMAT_ALLOC      200      /* smtp.c */

/* *********************************************************************   */
/* ***** definition of who called OS_CLAIM_XXX (passed as a parameter);    */
/* ***** used for tracking packets (see INCLUDE_TRK_PACKETS)               */
/* ***** NOTE: SEMAPHORE DEFINITIONS ARE IN os.h                           */
/* *********************************************************************   */

/* TABLE SEMAPHORE   */
#define ARP_SEARCH_TABLE_CLAIM      1   /* arp.c */
#define ARP_REMOVE_TABLE_CLAIM      2   /* arp.c */
#define ARP_ADDIN_TABLE_CLAIM       3   /* arp.c */
#define ARP_INTERPRET_TABLE_CLAIM   4   /* arp.c */
#define ARP_REPLY_TABLE_CLAIM       5   /* arp.c */
#define ARP_TMEOUT_TABLE_CLAIM      6   /* arp.c */
#define ARP_CLOSE_ARP_TABLE_CLAIM   7   /* arp.c */
#define ARP_SOCK_ARP_TABLE_CLAIM    8   /* arp.c */
#define RT_GET_TABLE_CLAIM          9   /* iface.c */
#define RT_ADD_TABLE_CLAIM          10  /* iface.c */
#define RT_DEL_TABLE_CLAIM          11  /* iface.c */
#define RT_DIFACE_TABLE_CLAIM       12  /* iface.c */
#define RT_REDIRECT_TABLE_CLAIM     13  /* iface.c */
#define RT_FREE_TABLE_CLAIM         14  /* iface.c */
#define RT_TIMER_TABLE_CLAIM        15  /* iface.c */
#define RT_GETR_TABLE_CLAIM         16  /* iface.c */
#define IPF_ADD_TABLE_CLAIM         17  /* ip.c */
#define IPF_TIMER1_TABLE_CLAIM      18  /* ip.c */
#define IPF_TIMER2_TABLE_CLAIM      19  /* ip.c */
#define SERVER1_TABLE_CLAIM         20  /* tasks.c */
#define SERVER2_TABLE_CLAIM         21  /* tasks.c */
#define SERVER3_TABLE_CLAIM         22  /* tasks.c */
#define SERVER4_TABLE_CLAIM         23  /* tasks.c */
#define SERVER5_TABLE_CLAIM         24  /* tasks.c */
#define DNS_INIT_TABLE_CLAIM        25  /* dns.c */
#define DNS_HOST1_TABLE_CLAIM       26  /* dns.c */
#define DNS_HOST2_TABLE_CLAIM       27  /* dns.c */
#define DNS_HOST3_TABLE_CLAIM       28  /* dns.c */
#define DNS_ADD_TABLE_CLAIM         29  /* dns.c */
#define DNS_DEL_TABLE_CLAIM         30  /* dns.c */
#define SNMP_CONFIG_TABLE_CLAIM     31  /* snmpapi.c */
#define SNMP_CONFIGT_TABLE_CLAIM    32  /* snmpapi.c */
#define SNMP_TRAP1_TABLE_CLAIM      33  /* snmpapi.c */
#define SNMP_TRAP2_TABLE_CLAIM      34  /* snmpapi.c */
#define NFS_USER_TABLE_CLAIM        35  /* ncutil.c */
#define NFS_ALLOC_TABLE_CLAIM       36  /* ncutil.c */
#define WEB_PAGE_TABLE_CLAIM        37  /* httppstf.c */
#define NFS_MNT_CLAIM               38  /* nsmount.c */
#define USER_TABLE_CLAIM            39  /* osport.c, tools.c */
#define PING_ADD_TABLE_CLAIM        40  /* rtipapi.c */
#define PING_DEL_TABLE_CLAIM        41  /* rtipapi.c */
#define PING_SEARCH_TABLE_CLAIM     42  /* icmp.c */
#define NFS_DIR_INFO1_TABLE_CLAIM   43  /* nsutil.c */
#define NFS_DIR_INFO2_TABLE_CLAIM   43  /* nsutil.c */
#define NFS_DIR_INFO3_TABLE_CLAIM   43  /* nsutil.c */
#define NFS_DIR_INFO4_TABLE_CLAIM   43  /* nsutil.c */

/* TCP SEMAPHORE   */
#define TME_CLAIM_TCP               52  /* tcp.c */
#define OUT_CLAIM_TCP               53  /* tcp.c */
#define INT_CLAIM_TCP               54  /* tcp.c */
#define SOCK_CLAIM_TCP              55  /* tcpuser.c */
#define BIND_CLAIM_TCP              56  /* tcpuser.c */
#define LISTEN_CLAIM_TCP            57  /* tcpuser.c */
#define ACCEPT_CLAIM_TCP            58  /* tcpuser.c */
#define CONNECT_CLAIM_TCP           59  /* tcpuser.c */
#define READ1_CLAIM_TCP             60  /* tcpuser.c */
#define READ2_CLAIM_TCP             61  /* tcpuser.c */
#define WRITE_CLAIM_TCP             62  /* tcpuser.c */
#define ABORT_CLAIM_TCP             63  /* tcpuser.c */
#define CLOSE1_CLAIM_TCP            64  /* tcpuser.c */
#define CLOSE2_CLAIM_TCP            65  /* tcpuser.c */
#define SELECT1_CLAIM_TCP           66  /* socket.c */
#define SELECT2_CLAIM_TCP           67  /* socket.c */
#define SHUT_CLAIM_TCP              68  /* socket.c */

/* UDP SEMAPHORE   */
#define SOCK_CLAIM_UDP              80  /* udp.c */
#define BIND_CLAIM_UDP              81  /* udp.c */
#define CONNECT_CLAIM_UDP           82  /* udp.c */
#define WRITE_CLAIM_UDP             82  /* udp.c */
#define CLOSE_CLAIM_UDP             84  /* udp.c */
#define INTERPRET_CLAIM_UDP         85  /* udp.c */
#define INTERPRETR_CLAIM_UDP        86  /* udp.c */
#define HEADER_CLAIM_UDP            87  /* udp.c */
#define SELECT1_CLAIM_UDP           88  /* socket.c */
#define SELECT2_CLAIM_UDP           89  /* socket.c */
#define CLEAR_CACHE_CLAIM_UDP       90  /* udp.c */

/* IFACE SEMAPHORE   */
#define DEVICE_CLAIM_IFACE          100 /* iface.c */
#define MCAST1_CLAIM_IFACE          101 /* iface.c */
#define MCAST2_CLAIM_IFACE          102 /* iface.c */
#define MCAST3_CLAIM_IFACE          103 /* iface.c */
#define OPEN1_CLAIM_IFACE           104 /* iface.c */
#define OPEN2_CLAIM_IFACE           105 /* iface.c */
#define SEND_CLAIM_IFACE            106 /* iface.c */
#define OUTPUT_CLAIM_IFACE          107 /* iface.c */
#define STATS_CLAIM_IFACE           108 /* iface.c */
#define CLOSE_CLAIM_IFACE           109 /* iface.c */
#define FCLOSE_CLAIM_IFACE          110 /* iface.c */
#define IGMP_TIMER_CLAIM_IFACE      111 /* igmp.c */
#define IGMP_STIMER_CLAIM_IFACE     112 /* igmp.c */
#define IGMP_RESET_CLAIM_IFACE      113 /* igmp.c */
#define PPP_CLAIM_IFACE             114 /* ppp.c */
#define PPP_CLOSE_CLAIM_IFACE       115 /* pppapi.c */
#define ATTACH_CLAIM_IFACE          116 /* rtipapi.c */
#define XMIT_DONE_IFACE             117 /* iface.c */
#define MCAST4_CLAIM_IFACE          118 /* iface.c */
#define DHCP_TO_CLAIM_IFACE         119 /* dhcpproc.c */
#define DHCP_RELEASE_CLAIM_IFACE    120 /* dhcpapi.c */
#define DHCP_EXTEND_CLAIM_IFACE     121 /* dhcpapi.c */

/* CRITICAL SEMAPHORE   */
#define ARPRM_CLAIM_CRITICAL        120 /* os.c */
#define ARPS_CLAIM_CRITICAL         121 /* os.c */
#define ARPCP_CLAIM_CRITICAL        122 /* arp.c */
#define ARPRC_CLAIM_CRITICAL        123 /* os.c */
#define EXCHS_CLAIM_CRITICAL        124 /* os.c */
#define EXCHR_CLAIM_CRITICAL        125 /* os.c */
#define EXCHC_CLAIM_CRITICAL        126 /* os.c */
#define ALLOCU_CLAIM_CRITICAL       127 /* os.c */
#define FREEU_CLAIM_CRITICAL        128 /* os.c */
#define ALLOCT_CLAIM_CRITICAL       129 /* os.c */
#define FREET_CLAIM_CRITICAL        130 /* os.c */
#define SNMP_CLAIM_CRITICAL         131 /* snmputil.c */
#define SNMP_RELEASE_CRITICAL       132 /* snmputil.c */
#define NFS_CLIENTA_CRITICAL        133 /* nfsutil.c */
#define NFS_CLIENTF_CRITICAL        134 /* nfsutil.c */
#define NFS_CTA_CRITICAL            135 /* nfsutil.c */
#define NFS_CTF_CRITICAL            136 /* nfsutil.c */
#define NFS_PMAPA_CRITICAL          137 /* nfsutil.c */
#define NFS_PMAPF_CRITICAL          138 /* nfsutil.c */
#define NFS_OPSA_CRITICAL           139 /* nfsutil.c */
#define NFS_OPSF_CRITICAL           140 /* nfsutil.c */
#define NFS_DCUA_CRITICAL           141 /* nfsutil.c */
#define NFS_DCUF_CRITICAL           142 /* nfsutil.c */
#define NFS_SDCUF_CRITICAL          143 /* nfsutil.c */
#define NFS_SVCA_CRITICAL           144 /* nfsutil.c */
#define NFS_SVCF_CRITICAL           145 /* nfsutil.c */
#define NFS_SVCXA_CRITICAL          146 /* nfsutil.c */
#define NFS_SVCXF_CRITICAL          147 /* nfsutil.c */
#define NFS_SVCBUFA_CRITICAL        148 /* nfsutil.c */
#define NFS_SVCBUFF_CRITICAL        149 /* nfsutil.c */
#define NFS_NSUA_CRITICAL           150 /* nfsutil.c */
#define NFS_NSUF_CRITICAL           151 /* nfsutil.c */

/* MEMFILE SEMAPHORE   */
#define ENTER_CLAIM_MEMFILE         200 /* vfile.c */


/* *********************************************************************   */
/* ******           Function prototypes                     ************   */
/* *********************************************************************   */

#ifdef __cplusplus
extern "C" {
#endif

/* File RTIPAPI.C:   */
int          xn_rtip_init(void);
void         xn_register_init_fnc(P_INIT_FNCS init_fnc, REGISTER_PROC fnc);
#ifdef NDS_UNUSED_CODE
int          xn_rtip_restart(void);
int          xn_rtip_exit(void);
#endif /* NDS_UNUSED_CODE */
#if (INCLUDE_RARP)
int          xn_rarp(int iface_no);
#endif /* INCLUDE_RARP */
int          xn_bootp(int iface_no);
#if (INCLUDE_IPV4 && INCLUDE_PING)
int          xn_ping(int sequence, int len, int ttl, PFBYTE host, 
                    int route_type, PROUTE_INFO route_info, 
                    unsigned int wait_count, long *elapsed_msec);
#endif
int          set_ip(int iface_no, PFBYTE local_ip_address, PFCBYTE ip_mask);
int          xn_set_ip(int iface_no, PFBYTE my_ip_address, PFCBYTE ip_mask);
int          xn_rt_add(PFCBYTE net, PFCBYTE mask, PFCBYTE gw, dword metric, int iface, int ttl);
int          xn_rt_del(PFBYTE net, PFCBYTE mask);
int          xn_rt_cycle_gw(void);
int          xn_abort(int socket, BOOLEAN tcp_send_reset);
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY)
int          xn_attach(int device_id, int minor_number, PFBYTE his_ip_address,
                      int port_com, int baud_rate, char handshake_type,
                      PFBYTE input_buffer, int input_buffer_len,
                      PFBYTE output_buffer, int output_buffer_len);
#endif
#if (INCLUDE_KEEP_STATS)
int          xn_interface_stats(int interface_no);
#endif

#if (defined(INCLUDE_MODEM))
void        buffer_char(char chr, PRS232_IF_INFO pif_info);

int          xn_scriptlogin(int iface_no, PAL_COMMAND script,
                                    int num_commands, PFCHAR term_str);
#ifdef NDS_UNUSED_CODE
int          xn_autologin(int iface_no, PFCHAR setupstr, PFCHAR phonenum,
                                  PFCHAR username, PFCHAR passwd, PFCHAR term_str);
int          xn_autoanswer(int iface_no, PFCHAR setupstr, word timeout,
                                   PFCHAR term_str);
#endif /* NDS_UNUSED_CODE */
int          xn_hangup(int iface_no, PFCHAR term_str);
BOOLEAN      xn_wait_tcp_output(int sec_wait);
#endif
int          xn_interface_open(int device_id, int minor_number);
int          xn_interface_opt(int iface_no, int option_name, 
                                      PFCCHAR option_value, int optionlen);
DCU          xn_pkt_alloc(int nbytes);
#if (INCLUDE_PKT_API)
int          xn_pkt_free(DCU msg);
DCU          xn_pkt_recv_from(int socket, PFBYTE from, PFINT from_port, unsigned int wait_count);
int          xn_pkt_send_to(int socket, DCU msg, int len, PFBYTE to, int to_port, unsigned int wait_count);
#endif /* INCLUDE_PKT_API */
#if (INCLUDE_PKT_API || INCLUDE_UDP || INCLUDE_RAW)
int          xn_pkt_data_max(int socket, PFBYTE dest_ip_addr);
PFBYTE       xn_pkt_data_pointer(int socket, DCU msg, int type);
int          xn_pkt_data_size(DCU msg, BOOLEAN count_frags);
#endif /* INCLUDE_PKT_API || INCLUDE_UDP || INCLUDE_RAW */
BOOLEAN      xn_tcp_is_write(int socket);
BOOLEAN      xn_tcp_is_read(int socket);
BOOLEAN      xn_tcp_is_connect(int socket);
int          xn_getlasterror(void);
PFCCHAR      xn_geterror_string(int errno_val);
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
int          xn_ip_set_option(int socket, int option_name,      
                                      PFCCHAR option_value, int optionlen);
#endif
#if (INCLUDE_ARP)
int          xn_arp_send(int interface_no);
#endif

/* File DNS.C:   */
#if (INCLUDE_DNS)
void init_dns(void);
int     xn_has_dns(void);
int     xn_add_dns_server(PFCBYTE addr);
int     xn_set_server_list(dword list[], int num_elements);

#if (INCLUDE_DNS_CACHE)
void dns_timer(void);
#endif
#endif

/* File ARP.C:   */
int     tc_netwrite(PIFACE pi, PANYPORT pport,DCU msg,PFBYTE ipn,int flags,word wait_count);
void    tc_arp_interpret(PIFACE pi, DCU msg);
void    tc_release_message(DCU msg, int errno_val);
#if (INCLUDE_ARP)
int     tc_arp_send(PIFACE pi, PFBYTE ipn);
void    tc_arp_purge_timeout(int i);
void    tc_arp_timeout(dword gran);
void    tc_arp_closeport(PANYPORT port);
#endif
#if (INCLUDE_RARP)
int     tc_rarp_send(PIFACE pi);
#endif /* INCLUDE_RARP */
#if (INCLUDE_RARP_SRV)
void    tc_rarp_reply(PIFACE pi, DCU msg, PFBYTE ip_address);
PFBYTE  tc_rarp_lookup(PFBYTE ether_address);
#endif /* INCLUDE_RARP_SRV */

/* File BASE.C   */
#if (defined(INCLUDE_SMTP) || defined(INCLUDE_WEB))
void      base64_init_encode_context(PBASE64_ENCODE_CONTEXT pContext, byte line_len);
int       base64_encode_finish(PBASE64_ENCODE_CONTEXT pContext, PFBYTE dest);
int       base64_encode(PBASE64_ENCODE_CONTEXT pContext, PFBYTE source, PFBYTE dest, int len);
#endif
#if (defined(INCLUDE_POP3))
int       xn_decode_base64(PBASE64_DECODE_CONTEXT pContext,PFBYTE buffer, PFCHAR input, int input_length);
void      xn_base64_decode_init(PBASE64_DECODE_CONTEXT pContext);
#endif
#if (defined(INCLUDE_POP3) || defined(INCLUDE_WEB))
int       decode_base64_msg(PFCHAR input, int input_len);
#endif

/* File ICMP.C:   */
void    tc_icmp_interpret(PIFACE pi, DCU msg);
#if (INCLUDE_ICMP)
BOOLEAN check_send_icmp(DCU msg);
int     tc_icmp_send(DCU msg, byte type, byte code, byte ptr);
#endif

/* File IFACE.C:   */
#if (INCLUDE_ROUTING_TABLE)
PROUTE      rt_get(PFCBYTE dest_ip_addr);
int         rt_add_from_iface(PIFACE pi);
int         rt_del_from_iface(PIFACE pi);
void        rt_del_iface(int iface_no);
int         rt_del(PFBYTE net, PFCBYTE mask);
void        rt_redirect(PIFACE pi, PFBYTE src_ip_addr, PFBYTE orig_dest_ip_addr, PFBYTE new_gw_addr);
#if (INCLUDE_RT_LOCK)
void        rt_free(PROUTE prt);
#endif
#if (INCLUDE_RT_TTL)
void        rt_timer(void);
#endif
#endif      /* INCLUDE_ROUTING_TABLE */
/* ROUTING TABLE ROUTINES WHICH EXIST EVEN IF ROUTING TABLE DOES NOT EXIST   */
void        rt_init(void);
#if (defined(INCLUDE_SNMP))
    int     rt_add_one(PFCBYTE net, PFCBYTE mask, PFCBYTE gw, dword metric, 
                       int iface, int ttl, int tag, int snmp_proto); 
#else
    int     rt_add_one(PFCBYTE net, PFCBYTE mask, PFCBYTE gw, dword metric, 
                       int iface, int ttl, int tag);
#endif
PIFACE      rt_get_iface(PFBYTE ip_addr, PFBYTE send_addr, PANYPORT port, BOOLEAN *is_gw);

int      rt_get_output(PFBYTE dest_ip_addr, PFBYTE send_addr, PANYPORT port, BOOLEAN *is_gw);
PIFACE      tc_ino2_iface(int iface_no, BOOLEAN do_set_errno);
PIFACE      tc_ino2_device(int device_off);
int         tc_device_id(int iface_no);
int         tc_find_device_minor(int device_id, int minor_number);
int         get_local_ifaceno(PFBYTE ip_addr);
int         tc_find_iface_minor(int iface_type, int minor_number);
int         tc_iface_type(int iface_no);
#if (INCLUDE_ROUTER)
PIFACE      tc_get_route(PFBYTE ip_addr);
#endif
PIFACE      tc_get_nxt_bc_iface(int iface);
PIFACE      tc_get_src_ip(PFBYTE src_ip_addr, PFBYTE dest_ip_addr);
int         tc_interface_open(int device_id, int minor_number);
BOOLEAN     tc_interface_mcast(int iface_no, PFBYTE mclist, 
                               int nipaddrs, int add);
int         tc_interface_send(PIFACE pi, DCU msg);
BOOLEAN     tc_process_output(PIFACE pi);
BOOLEAN     tc_interface_stats(int iface_no);
int         tc_interface_close(int iface_no);
int         signal_ip_via_dcu(PIFACE pi, int flag);
int         _interface_write(PIFACE pi, DCU msg);
void        xmit_done_timer(void);
int         mcast_write_loop(DCU msg);
int         tc_interface_info(int iface_no, PIFACE_INFO pi_info);

/* File IGMP.C:   */
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
void tc_igmp_interpret(PIFACE pi, DCU msg);
void igmp_timer(void);
#endif

/* File IP.C:   */
void        tc_ip_interpret(PIFACE pi, DCU msg);
DCU         ip_alloc_packet(PANYPORT port, int nbytes, int frag_off, int who);
#if (INCLUDE_IPV4)
void        setup_ipv4_header(DCU msg, PANYPORT port, word len, word ip_frag, BOOLEAN more_frag, int ttl);
#endif
BOOLEAN     is_frag_not_first(DCU msg); 
BOOLEAN     is_frag(DCU msg);           
#if (INCLUDE_FRAG)
DCU         ipf_add(PIFACE pi, DCU msg);
DCU         ipf_join(int table_entry);
int         ipf_extract_data(DCU msg, PFBYTE buffer, int buflen, int protocol_hlen,
                             BOOLEAN save_ip_hdr);
DCU         ipf_create_pkt(PIFACE pi, PANYPORT port, DCU msg, int buflen, int hlen);
DCU         ipf_fill_pkt(PIFACE pi, DCU msg, PFBYTE buffer, int buflen, int hlen);
int         ipf_send_udp_pkt(PIFACE pi, PFBYTE to, PUDPPORT pport, DCU msg, 
                     word total_dlen, word wait_count, int dcu_flags);
word        ipf_tcp_tlen(DCU msg, int hlen);

int         ipf_netwrite(PIFACE pi, PANYPORT port, DCU msg, PFBYTE ipn, 
                         word flags, word wait_count);

void        ipf_timer(void);
#endif
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
int         ip_set_option(PANYPORT port, int option_name, PFCCHAR option_value);
#endif
BOOLEAN     is_net_broadcast(PIFACE pi, PFBYTE ipn);
PIFACE      tc_get_local_pi(PFBYTE ip_addr);
BOOLEAN     is_local_mcast(PIFACE pi, PFBYTE ipn);

/* File PACKET.C:   */

/* File OS.C:   */
void        os_set_sent_signal(PANYPORT port, BOOLEAN success);
void        os_set_write_signal(PANYPORT port, BOOLEAN success);
void        os_set_read_signal(PANYPORT port, BOOLEAN success);
void        os_set_select_signal(PANYPORT port);
#if (defined(ECOS) || defined(NOSTRIP))
DCU         os_rcvx_input_list(PIFACE pi);
#endif /* defined(ECOS) || defined(NOSTRIP) */
void        os_memory_init(void);
#if (MALLOC_PACKET_INIT)
void        os_memory_free(void);
#endif
POS_LIST    os_list_add_front_off(POS_LIST head, POS_LIST entry, int offset);
POS_LIST    os_list_add_rear_off(POS_LIST head, POS_LIST entry, int offset);
POS_LIST    os_list_add_middle_off(POS_LIST head, POS_LIST entry, 
                                   POS_LIST entry_prev, int offset);
POS_LIST    os_list_remove_off(POS_LIST head, POS_LIST entry, int offset);
POS_LIST    os_list_next_entry_off(POS_LIST head, POS_LIST entry, int offset);
POS_LIST    os_list_last_off(POS_LIST head, int offset);
DCU         os_alloc_packet(int nbytes, int who);   
DCU         os_alloc_packet_input(int nbytes, int who);
void        os_free_packet(DCU msg);
#ifdef NDS_UNUSED_CODE
PFBYTE      dcu_alloc_core(int size);
void        dcu_free_core(PFBYTE p);
#endif /* NDS_UNUSED_CODE */
PUDPPORT    os_alloc_udpport(void);
void        os_free_udpport(PUDPPORT port);
PTCPPORT    os_alloc_tcpport(void);
void        os_free_tcpport(PTCPPORT port);
PFBYTE      os_alloc_tcpwind(void);
void        os_clear_udpapp_exchg(PUDPPORT pport);
void        os_sndx_udpapp_exchg(PUDPPORT pport, DCU msg);
DCU         os_rcvx_udpapp_exchg(PUDPPORT pport, word wait_count);
BOOLEAN     os_udp_pkt_avail(PUDPPORT pport);
int         os_udp_first_pkt_size(PUDPPORT pport);
#if (INCLUDE_ARP)
void        os_sndx_arpcache_list(int index, DCU msg);
DCU         os_rcvx_arpcache_list(int index);
void        os_rmvx_arpcache_list(int index, DCU msg);
#endif /* INCLUDE_ARP */

#if (INCLUDE_TRK_PKTS)
    BOOLEAN track_packet_info(BOOLEAN display);
    void track_sem_info(void); 
#if (MALLOC_PACKET_INIT)
    void free_dcu_table(void);
#endif
#endif      /* INCLUDE_TRK_PKTS */

/* File OSPORT.C   */
BOOLEAN		ks_resource_init(void);
void		ks_bind_task_index(int taskindex);
void        ks_invoke_input(PIFACE pi,DCU msg);
void        ks_invoke_output(PIFACE pi);
#ifndef _UCOS
void        ks_invoke_interrupt(PIFACE pi);
#endif /* _UCOS */
/* timer functions   */
void    ebs_timeout(void);
void    ebs_set_timer(PTIMER t, int x);
void    ebs_start_timer(PTIMER t);
void    ebs_stop_timer(PTIMER timer);


/* File OSENV.C                                    */
#if (INCLUDE_ED || USE_PCVID_OUTPUT || INCLUDE_LANCE || INCLUDE_RTLANCE || INCLUDE_PCMCIA || defined(INCLUDE_ERTFS))
  int     phys_to_virtual(PFBYTE * virt, unsigned long phys);
  dword   kvtop(PFBYTE p);
#endif /* INCLUDE_ED || USE_PCVID_OUTPUT || INCLUDE_LANCE || INCLUDE_RTLANCE || INCLUDE_PCMCIA || defined(INCLUDE_ERTFS) */
#if INCLUDE_DRIVER_IO
	void    io_delay(void);
#endif
void    ks_restore_interrupts(void);


/* File RS232.C   */
void    rs232_xmit_init(PRS232_IF_INFO pif_info, DCU msg, BOOLEAN ether_encap);
BOOLEAN rs232_xmit_uart(PRS232_IF_INFO pif_info);
BOOLEAN rs232_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
void    rs232_raw_mode(PIFACE pi, BOOLEAN raw_on);
void    rs232_give_string(int minor_number, PFBYTE buffer, int n);
BOOLEAN rs232_init(PIFACE pi);
void    rs232_close(PIFACE pi);
void    rs232_error(int channel, int error);


/* See the RTIP/RTFS common section below for more   */
#if (SPAWN_WEB || SPAWN_FTP || SPAWN_TELNET)
int server_daemon(PSERVER_CONTEXT server_context);
int process_one_task(PSERVER_CONTEXT server_context);
#endif
#if (defined(INCLUDE_WEB) || INCLUDE_FTP_SRV || defined(INCLUDE_TELNET_SRV))
int server_process_init(PSERVER_CONTEXT server_context);
int server_accept_one(PSERVER_CONTEXT server_context, int *csock);
#endif

/* File TCP.C:   */
#if (INCLUDE_TCP)
void      start_retrans_timer(PTCPPORT port);
BOOLEAN   tc_tcp_timeout(BOOLEAN do_to_proc, BOOLEAN do_sec_proc);
void      fix_master(PTCPPORT mport);
void      trans_state(PTCPPORT port, int new_state, BOOLEAN interpret, BOOLEAN free_in_win);
void      tc_tcp_abort_connection(PTCPPORT port, int signal_flags, int errno_val, BOOLEAN interpret);
void      wake_up(PTCPPORT port, BOOLEAN interpret, int signal_flags,
                  int errno_val);
PTCPPORT  tc_find_port(DCU msg);
void      tc_tcp_interpret(PIFACE pi, DCU msg);
#if (TCP_WAIT_SEND)
void      tc_tcp_output(void);
#endif /* TCP_WAIT_SEND */
DCU       get_new_out_pkt(PTCPPORT port, byte tcp_flags_to_send, int size);
void      add_tcpport_list(PTCPPORT port, int list_type);
void      delete_tcpport_list(PTCPPORT port);
BOOLEAN   tcpinit(PTCPPORT port, PFBYTE ip_dest);
int       enqueue_out(PTCPPORT port, PFBYTE buffer, int nbytes);  
#if (INCLUDE_PKT_API)
int       enqueue_pkt_out(PTCPPORT port, DCU msg);
DCU       dequeue_pkt(PWINDOW wind, int flags);
#endif /* INCLUDE_PKT_API */
int       dequeue(PWINDOW wind, PFBYTE buffer, int nbytes, int flags);
int       rmqueue(PWINDOW wind, int nbytes);
void      setup_both_windows(PTCPPORT port);
BOOLEAN   tc_is_write_state(PTCPPORT port);
BOOLEAN   tc_is_read_state(PTCPPORT port);
void      setup_ws(PWINDOW w, word wsize, int io_type);
void      tcp_invalidate_sockets(PFBYTE ip_addr);

/* File TCPOUT.C:   */
int       tc_tcpsend(PIFACE pi, PTCPPORT port, int dcu_flags, 
                     int msg_type, byte tcp_flags);
/* File TCPUSER.C:   */
PTCPPORT  tc_tcp_sock_alloc(BOOLEAN sem_claimed);
int       tc_tcp_bind(PTCPPORT port, PFBYTE ip_addr, word port_number, BOOLEAN sem_claimed);
int       tc_tcp_listen(PTCPPORT port, int backlogsize, BOOLEAN sem_claimed);
PTCPPORT  tc_find_accept_port(PTCPPORT mport, BOOLEAN take_off_flag);
PTCPPORT  tc_tcp_accept(PTCPPORT port);
int       tc_tcp_connect(PTCPPORT port,  PFBYTE to, word to_port);
void      tc_tcp_pk_peer_address(PTCPPORT port, PFBYTE host_ip, PFINT host_port);
int       tc_tcp_read(PTCPPORT port, PFBYTE buf, int n, DCU  *pmsg, int flags, word wait_count);
int       tc_tcp_write(PTCPPORT port, PFBYTE buf, int n, DCU msg, int flags, word wait_count);
void      tcp_abort(PTCPPORT port, BOOLEAN tcp_send_reset);
void      tc_tcp_abort(PTCPPORT port, BOOLEAN tcp_send_reset);
int       tcp_close(PTCPPORT port);
int       tc_tcp_close(PTCPPORT port);
void      free_tcpport_avail(PTCPPORT port, BOOLEAN sem_claimed);
void      delete_tcpport_master_list(PTCPPORT port);
#endif      /* INCLUDE_TCP */

/* File TOOLS.C:   */
PANYPORT  sock_to_port(int socket_index);
#if (INCLUDE_ERROR_CHECKING)
PANYPORT  api_sock_to_port(int socket_index);
#endif
word      tc_ip_chksum(PFWORD pw, int len);
word      ipf_icmp_chksum(DCU msg, int len);
word      tc_udp_chksum(DCU msg);
word      tc_tcp_chksum(DCU msg);
#if (!INLINE_SUPPORT)
  word    net2hs(word w);
  word    hs2net(word w);
#endif
dword     net2hl(dword l);
dword     hl2net(dword l);
void      display_error_report(int socket_no, int reason, int subreason);
BOOLEAN   do_read_select(int socket, long wait);
BOOLEAN   do_write_select(int socket_no, long wait);

#if (INCLUDE_TCP_TIMESTAMP || defined(INCLUDE_SNMP) || defined(INCLUDE_NFS_CLI) || defined(INCLUDE_NFS_SRV) || INCLUDE_RIP || BUILD_BINARY) 
dword byte_to_long(PFDWORD pd);
void long_to_bytes(PFDWORD pd, dword d);
#endif


#if (!KS_USE_ASCII_LIB)
PFCHAR    tc_strrchr(PFCCHAR str, int find_chr);
#if (defined(INCLUDE_FTP) || defined(INCLUDE_TFTP) || defined(INCLUDE_NFS_CLI) || defined(INCLUDE_NFS_SRV) || BUILD_BINARY) 
char      tc_toupper(char c);
#endif
#if (INCLUDE_TFTP_SRV || BUILD_BINARY)
BOOLEAN   tc_isupper(char c);
char      tc_tolower(char c);
#endif
#endif      /* KS_USE_ASCII_LIB */
BOOLEAN   ip_bin_to_str(PFCHAR string, PFCBYTE n);
BOOLEAN   ip_str_to_bin(PFBYTE address, PFCCHAR string);
#ifdef NDS_UNUSED_CODE
BOOLEAN   set_blocking_mode(int sock);
#endif /* NDS_UNUSED_CODE */
BOOLEAN   set_non_blocking_mode(int sock);

/* File: UART.C   */
int       uart_send(int index, PFBYTE pb, int tot_to_send);
void      uart_close(int  index);
#ifndef _UCOS
void      uart_receive(PIFACE pi);
#endif
BOOLEAN   rtipUartInit(int index, PIFACE rs232_pi, char handshake_type,
                    int baud_rate, int comm_port, byte framing_char, PFBYTE input_buffer,
                    int input_buffer_len, PFBYTE output_buffer, int output_buffer_len);
void      uart_raw_mode(int index, BOOLEAN raw_on);
void      uart_setouttrigger(PRS232_IF_INFO pif_info, int trigger);


/* File UDP.C:   */
#if (INCLUDE_UDP)
int       tc_udp_connect(PUDPPORT pport, PFBYTE to, word to_port);
int       tc_udp_bind(PUDPPORT pu_port, PFCBYTE ip_addr, word port_number);
PUDPPORT  tc_udp_sock_alloc(int type, int protocol);
void      udp_close(PUDPPORT pu_port);
void      tc_udp_close(PUDPPORT pu_port);
void      udp_find_port(PIFACE pi, PUDPPORT *port, PUDPPORT *listener_port, DCU msg);
void      tc_udp_interpret(PIFACE pi, DCU msg);
#if (INCLUDE_RAW)
BOOLEAN   tc_raw_interpret(PIFACE pi, DCU msg);
#endif /* INCLUDE_RAW */
int       tc_udp_pk_send(PIFACE pi, PFBYTE send_to_addr, PUDPPORT pport,    
                         DCU msg, word pkt_len, word total_pkt_len, 
                         word wait_count, int dcu_flags);
int tc_udp_set_header(PUDPPORT pport, DCU msg, PFBYTE to, word to_port, /*__fn__*/
                      PIFACE  *ppi, PFBYTE send_to_addr,        /*__fn__*/
                      BOOLEAN set_prot_hdr, int data_len, int total_data_len);
void      tc_udp_pk_peer_address(DCU msg, PFBYTE host_ip, PFINT host_port);
#if (INCLUDE_UDP_IFACE_CACHE && CFG_SYNCHRONIZE_UDP_IFACE_CACHE)
void clear_udp_iface_cache(void);
#endif
#endif
void      udp_invalidate_sockets(PFBYTE ip_addr);

/* File MOUSE.C   */
#if (INCLUDE_MOUSE)
typedef void (*MOUSE_UPDATE_FN)(int);

void mouse_set_update(MOUSE_UPDATE_FN fn, int arg);
void mouse_reset(void);
int  mouse_init(int comm_port);
void mouse_poll_state(PFWORD x_pos, PFWORD y_pos, PFBYTE buttons);
#endif

/* *********************************************************************   */
/* API MACROS                                                              */
/* *********************************************************************   */
/* These macros implement functions documented in the API layer            */
#define xn_pkt_recv(socket, wait_count) xn_pkt_recv_from((socket), (PFBYTE)0, (PFINT)0, (wait_count))
#define xn_pkt_send(socket, msg, len, wait_count) \
        xn_pkt_send_to((socket), (msg), (len), (PFBYTE)0, 0, (wait_count) )
#define xn_interface_close(iface_no) tc_interface_close((iface_no))
#define xn_interface_info(iface_no, pi_info)      \
        tc_interface_info((iface_no), (pi_info))
#define xn_interface_mcast(iface_no, mclist, nipaddrs, add) \
        tc_interface_mcast((iface_no), (mclist), (nipaddrs), (add))
#ifdef __cplusplus
}
#endif

#define SETIPADDR(TO, A,B,C,D) \
        *(TO) = A; *((TO)+1) = B; *((TO)+2) = C; *((TO)+3) = D;

/* *********************************************************************   */
/* ******           INCLUDE Various header files            ************   */
/* *********************************************************************   */

/* *********************************************************************   */
/* ******     MISC stuff which needs to be after os.h       ************   */
/* *********************************************************************   */

/* define strings used at RTIP_API_ENTER() beginning of API routines   */
/* whose main purpose is to step state machine for POLLOS              */
#if (INCLUDE_API_STR)
    #define API_XN_RARP             xn_rarp_name
    #define API_XN_BOOTP            xn_bootp_name
    #define API_XN_PING             xn_ping_name
    #define API_XN_SET_IP           xn_set_ip_name
    #define API_XN_ATTACH           xn_attach_name
    #define API_XN_RT_ADD           xn_rt_add_name
    #define API_XN_RT_DEL           xn_rt_del_name
    #define API_XN_ABORT            xn_abort_name
    #define API_XN_PKT_ALLOC        xn_pkt_alloc_name
    #define API_XN_PKT_DATA_MAX     xn_pkt_data_max_name
    #define API_XN_DATA_POINTER     xn_data_pointer_name
    #define API_XN_PKT_DATA_SIZE    xn_pkt_data_size_name
    #define API_XN_PKT_RECV         xn_pkt_recv_name
    #define API_XN_PKT_SEND         xn_pkt_send_name
    #define API_XN_INTERFACE_OPEN   xn_interface_open_name
    #define API_XN_INTERFACE_OPT    xn_interface_opt_name
    #define API_XN_PKT_FREE         xn_pkt_free_name
    #define API_XN_TCP_IS_CONNECT   xn_tcp_is_connect_name
    #define API_XN_TCP_IS_READ      xn_tcp_is_read_name
    #define API_XN_TCP_IS_WRITE     xn_tcp_is_write_name
    #define API_XN_GETLASTERROR     xn_getlasterror_name
    #define API_XN_GETERROR_STRING  xn_geterror_string_name
    #define API_XN_ARP_SEND         xn_arp_send_name
    #define API_SOCKET              socket_name
    #define API_LISTEN              listen_name
    #define API_CONNECT             connect_name
    #define API_BIND                bind_name
    #define API_ACCEPT              accept_name
    #define API_GETSOCKOPT          getsockopt_name
    #define API_SETSOCKOPT          setsockopt_name
    #define API_IOCTLSOCKET         ioctlsocket_name
    #define API_SELECT              select_name
    #define API_SHUTDOWN            shutdown_name
    #define API_CLOSESOCKET         closesocket_name
    #define API_RECV                recv_name
    #define API_SEND                send_name
    #define API_GETPEERNAME         getpeername_name
    #define API_GETSOCKNAME         getsockname_name
    
    #define RTIP_API_ENTER(X)   {DEBUG_LOG(X, LEVEL_3, NOVAR, 0, 0);    \
                                 KS_API_ENTER()}
#else
    #define API_XN_RARP             0
    #define API_XN_BOOTP            0
    #define API_XN_PING             0
    #define API_XN_SET_IP           0
    #define API_XN_ATTACH           0
    #define API_XN_RT_ADD           0
    #define API_XN_RT_DEL           0
    #define API_XN_ABORT            0
    #define API_XN_PKT_ALLOC        0
    #define API_XN_PKT_DATA_MAX     0
    #define API_XN_DATA_POINTER     0
    #define API_XN_PKT_DATA_SIZE    0
    #define API_XN_PKT_RECV         0
    #define API_XN_PKT_SEND         0
    #define API_XN_INTERFACE_OPEN   0
    #define API_XN_INTERFACE_OPT    0
    #define API_XN_PKT_FREE         0
    #define API_SOCKET              0
    #define API_XN_ARP_SEND         0
    #define API_LISTEN              0
    #define API_CONNECT             0
    #define API_BIND                0
    #define API_ACCEPT              0
    #define API_GETSOCKOPT          0
    #define API_SETSOCKOPT          0
    #define API_IOCTLSOCKET         0
    #define API_SELECT              0
    #define API_SHUTDOWN            0
    #define API_CLOSESOCKET         0
    #define API_RECV                0
    #define API_SEND                0
    #define API_GETPEERNAME         0
    #define API_GETSOCKNAME         0
    
    #define RTIP_API_ENTER(X)   {KS_API_ENTER()}
 
#endif

#endif /* __RTIP__ */


