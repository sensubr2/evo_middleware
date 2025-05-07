
/* tbd - check_emptylist for UDP             */
/*       retry on FIN flag                   */
/*       close tests                         */
/*       select - UDP                        */
/*       non-blocking read+write error tests */

#include    "socket.h"
#include    "demo.h"
#include    "tcreg.h"

#if (CONSOLE_DEVICE==CONDEV_ST20)
#include    <debug.h>
#elif (CONSOLE_DEVICE==CONDEV_TELNET)
BOOLEAN KS_FAR telnet_spawned = FALSE;
#endif

/* ********************************************************************   */
/* after xn_lcp_open() adjust output window size for PPP device           */
/* based upon MRU which was negotiated                                    */
#define ADJUST_REMOTE_TCP_WINDOW 1

#define MCAST_TEST   0  /* run multicast tests */
                        /* NOTE: this test assumes CFG_MCLISTSIZE is   */
                        /*       set to 4 for no IGMP and 5 if IGMP    */
                        /*       is configured                         */
#define SOCKOPT_TEST 0  /* run socket option tests */

#define IGMP_SOCK_TEST 1    /* use setsockopt() for adding multicast */
#define DEBUG_IGMP     0

#define DEBUG_TIME_TASK 0   /* should match value in tasks.c */
#if (DEBUG_TIME_TASK)       /* was TRACK_TIME_TASK */
extern long time_task_loop;
#endif

/* set to 1 for machine 1 to perform timing test of signals before   */
/* running any other tests                                           */
#define TEST_TIMING 0

#define DEBUG_TRAFFIC 0     /* turn on some DEBUG_ERRORs to help debug; */
                            /* in particular, track calls to send and recv   */
#define DEBUG_SET_VERIFY 0  /* turn on if failing */

/* maximum number of IP addresses for route IP options   */
#define MAX_ROUTES 4

/* number of routes to send in option   */
#define NUM_ROUTES 2    

/* port number used to send sync messages   */
#define SYNC_GT_PORT 940

/* ********************************************************************   */
extern EDEVTABLE KS_FAR *devices_ptr;
#if (INCLUDE_DNS && DO_REG_DNS)
extern BOOLEAN dns_quit;
#endif
extern int KS_FAR which_demo_running;
extern int KS_FAR machine;
#if (!USE_DB_L0)
extern BOOLEAN KS_FAR print_debug_log;
extern word KS_FAR say_port;
#endif
extern word KS_FAR lcp_open_tmo;
#if (INCLUDE_PPP_DNS)
extern dword KS_FAR server_ip_table[CFG_MAX_DNS_SRV]; /* name servers */
#endif

/* ********************************************************************   */
void do_exit(void);
#if (MCAST_TEST)
void do_mcast_test(void);
#endif
#if (SOCKOPT_TEST)
void do_tcpsockopt_test(void);
void do_udpsockopt_test(void);
#endif
BOOLEAN do_reg2_read_select(int socket_no);
void test_getsockname(int socket_no, word my_port_no, int my_ip);

/* ********************************************************************   */
/* TCP/IP REGRESSION TEST                                                 */
/* ********************************************************************   */

/* ********************************************************************     */
/* !!!! NOTE: SET BREAKPOINT at break_error() TO CAPTURE ANY ERRORS IF YOU  */
/*            DO NOT HAVE OUTPUT CAPABILITIES !!!!                          */
/* ********************************************************************     */

/* NOTE: GROUP number 100 are special sync commands where:              */
/*          - TEST 100 is message containing tests to run               */
/*          - TEST 101 is sync message containing group and test number */
/*          - TEST 102 is message specifying whether to run next test   */
/* At the start of each test, syncronization between the tests is done  */
/* as follows:                                                          */
/* TCP: server will send_gt_sync after listen in tcp_sbla()             */
/*      client will wait_gt_sync before connect in tcp_udp_sbc()        */
/* UDP: server will send_gt_sync at beginning of us_xxx_rs()            */
/*      client will wait_gt_sync at beginning of uc_xxx_sr()            */
/* NOTE: sync message is UDP packet sent with group# * 16 + test#       */

/* ********************************************************************     */
/* THE FOLLOWING SECTION CONTAINS ALL THE DEFAULT CONFIGURATION INFORMATION */
/* AND SPECIFIES WHICH TEST TO RUN.                                         */
/* YOU NEED TO REVIEW THIS INFORMATION FOR YOUR ENVIRONMENT.                */
/* YOU MIGHT NEED TO CHANGE SOME OF THE FOLLOWING VALUES IN THIS SECTION.   */

/* select which interface to use    */
#define USE_ETHER   0
#define USE_PPP     1
#define USE_SLIP    0
#define USE_CSLIP   0

byte KS_FAR ip_server_address[4] = {205,161,8,10};      /* server's ip address */
byte KS_FAR ip_client_address[4] = {205,161,8,11};      /* client's ip address */
byte KS_FAR ip_gw_address[NUM_GW][4] = 
    {{255,255,255,255},                                 /* gateway's ip address */
     {255,255,255,255},                                 /* all 255's means no gateway   */
     {255,255,255,255}};  
byte KS_FAR dns_ip_address[4]    = {255,255,255,255};   /* dns's ip address */
                                                        /* all 255's means no dns    */
                                                        /* server                    */
char KS_FAR dns_name[CFG_DNS_NAME_LEN] = "";    /* remote host name; only  */
                                                /* valid if dns server    */
                                                /* exists                 */
byte KS_FAR ip_trap_address[4]    = {255,255,255,255};  /* SNMP trap manager's ip 
                                                           address */
                                                        /* all 255's means no trap
                                                           manager */

#if (USE_ETHER)
    byte KS_FAR ip_mask_address[4] = {0xff, 0xff, 0xff, 0};  
#else
    byte KS_FAR ip_mask_address[4] = {0xff, 0xff, 0xff, 0xff};  
#endif

/* the following only needs to be setup for USE_ETHER   */
#if defined(EBSMC860ETH)
#if (USE_ETHER)
    int  KS_FAR device_id    = ETH860_DEVICE;  
    /* the following are not used by driver but need to be declared   */
    /* to avoid unresolved references in clisrv                       */
    int  KS_FAR minor_number;
#endif
    word KS_FAR ed_io_add;
    int  KS_FAR ed_irq;
    word KS_FAR ed_mem_add;

#elif (defined(CYGSLEB))    /* Cygnus SPARCLIGHT Eval board */
#if (USE_ETHER)
    int  device_id = MB86964_DEVICE;
    int  minor_number = MINOR_0;
#endif
    word ed_io_add  = 0x300; /* Unused */
    int  ed_irq     = 0x05;   /* Unused */
    word ed_mem_add = 0xD000;  /* Unused */

#else  /* default */
#if (USE_ETHER)
    int  KS_FAR device_id    = NE2000_DEVICE;
    int  KS_FAR minor_number = MINOR_0;
#endif

    word KS_FAR ed_io_add    = 0x300;
    int  KS_FAR ed_irq       = 0x05;
    word KS_FAR ed_mem_add   = 0xD000;
#endif

int KS_FAR mtu = 0;             /* MTU: 0 defaults to what is specified */
                                /*      in device table   */

/* the following only needs to be setup for USE_SLIP or USE_PPP   */
int KS_FAR comm_port = 1;
#if (defined(CYGSLEB))  /* Cygnus SPARCLIGHT Eval board */
int KS_FAR baud_rate = 192;         /* 19200 */
#else
int KS_FAR baud_rate = 96;          /* 9600 */
#endif
char KS_FAR handshake_type = 'N';   /* No handshaking */
#if (defined(INCLUDE_PPP))
    int  KS_FAR ppp_open_type = ACTIVE;   /* ACTIVE or PASSIVE */
    char KS_FAR remote_ppp_user[20] = "user";
    char KS_FAR remote_ppp_pwd[20]  = "password";
    char KS_FAR local_ppp_user[20]  = "";
    char KS_FAR local_ppp_pwd[20]   = "";
    int  KS_FAR want_compression = 0;   /* VanJacobson compression (0=YES; 1=NO) */
#endif

#define RETRY_SEC 40    /* number of seconds for UDP to retry send */
                        /* if no response is received   */

/* ********************************************************************   */
#if (USE_ETHER)
    int  KS_FAR iface_type = ETHER_IFACE;
#else
    int  KS_FAR iface_type = RS232_IFACE;
#endif

#if (USE_SLIP)  
    int  KS_FAR device_id   = SLIP_DEVICE;
    int  KS_FAR minor_number = MINOR_0;
#elif (USE_CSLIP)   
    int  KS_FAR device_id   = CSLIP_DEVICE;
    int  KS_FAR minor_number = MINOR_0;
#elif (USE_PPP)
    int  KS_FAR device_id   = PPP_DEVICE;
    int  KS_FAR minor_number = MINOR_0;
#endif

int  KS_FAR interface_no;
byte KS_FAR my_ip_address[4];
byte KS_FAR his_ip_address[4];
char KS_FAR dns_same_interface[4] = "YES";  /* dns server must be on same network */
                                            /* as remote host for this demo   */

int KS_FAR tot_iface_tasks = 1;     /* can be modified by 'd' in tcdemo to 2 or 4 */
                                    /* to enable multiple devices; for this   */
                                    /* demo it is always 1                    */
BOOLEAN KS_FAR use_rarp = FALSE;     
BOOLEAN KS_FAR use_bootp = FALSE;    
BOOLEAN KS_FAR use_dhcp = FALSE;     
                            
#if (INCLUDE_MODEM)
char KS_FAR *phone_number = "12";
char KS_FAR *user = "";
char KS_FAR *pass = "";
#endif
int KS_FAR rs232_mode     = DIAL_MODE;    /* rs232 mode (DIAL_MODE, ANSWER_MODE, */
                                        /* RAW_MODE, NO_MODE,                    */
                                        /* ACCEPT_NT_MODE, CONNECT_NT_MODE */
                                        /* ACCEPT_WIN95_MODE,              */
                                        /* CONNECT_WIN95_MODE              */


/* ********************************************************************   */
/* length of string needed to hold answers to which tests to run   */
/* (see inquire_tests_to_run() and set_tests_to_run())             */
#define TTR_SYNC_MSG_LEN 15

/* bad IP address, should be on same network as ip addresses above   */
/* NOTE: this is calculated based upon my_ip_address, therefore,     */
/*       depending upon system running on may not be done correctly  */
byte KS_FAR bad_ip_address[4];

byte KS_FAR bc_ip_address[4]     = {0xff,0xff,0xff,0xff};
byte KS_FAR zero_ip_address[4]   = {0,0,0,0};
byte KS_FAR mc1_ip_address[4]    = {224, 100, 1, 1};
byte KS_FAR mc2_ip_address[4]    = {224, 1, 100, 1};
byte KS_FAR mc3_ip_address[4]    = {224, 1, 1, 100};
byte KS_FAR mc4_ip_address[4]    = {224, 1, 1, 100};    /* tbd */
byte KS_FAR mc_bad_ip_address[4] = {224, 1, 1, 101};
                    /* bad multicast address; bad only because remote   */
                    /* host is not listening to this address            */

int     KS_FAR ppp_est;      /* set if PPP is opened */

timeval KS_FAR select_to; 
int     KS_FAR tc_ctr;           /* counts number of times tcp client executes mod 4 */
BOOLEAN KS_FAR tc_wait_every_send;
int     KS_FAR tc_wait_every_x;
word    KS_FAR pkt_wait_cnt = RTIP_INF;

/* ports for 4 tasks + 1 for udp sync messages   */
int KS_FAR ts_sock_m;
int KS_FAR ts_sock_s;
int KS_FAR tc_sock;
int KS_FAR us_sock;
int KS_FAR uc_sock;
int KS_FAR gt_sync_sock;
#if (INCLUDE_TCP && SYNC_WITH_TCP)
int KS_FAR gt_sync_sock_master;
#endif
int KS_FAR us_sock2;        /* used for RAW sockets */

int KS_FAR test_type;
int KS_FAR test_num;
int KS_FAR group_num;
int KS_FAR mcast_group;
int KS_FAR mcast_test;
char KS_FAR display_str[120];
char KS_FAR display_str2[120];
byte KS_FAR io_buf[MAX_XFER];
int  KS_FAR first_test;
int  KS_FAR first_group;
int  KS_FAR last_group;
int  KS_FAR exp_errno;  /* if set, error test in progress; don't exit upon error */
                    /* always 0 unless error test in progress   */
BOOLEAN KS_FAR read_one_to_one;
BOOLEAN KS_FAR run_forever;
BOOLEAN KS_FAR run_one;
byte KS_FAR sync_byte;
byte KS_FAR test_to_run[TTR_SYNC_MSG_LEN+5];
byte KS_FAR orig_ip[4];

/* ********************************************************************   */
#if (SUPPORTS_CONSOLE_OUT)
#if (INCLUDE_TCP && DO_REG_TCP)
char KS_FAR display_tcp_g1[][80] = 
    {"TCP GROUP 1, TEST 1 : testing send() and recv() - delay ack",
     "TCP GROUP 1, TEST 2 : testing sendto() and recvfrom() - no delay ack",
     "TCP GROUP 1, TEST 3 : testing bind to wild IP addr",
     "TCP GROUP 1, TEST 4 : testing send() blocking",
     "TCP GROUP 1, TEST 5 : testing send() sws send with NAGLE, delay ack",
     "TCP GROUP 1, TEST 6 : testing send() sws send no NAGLE, delay ack",
     "TCP GROUP 1, TEST 7 : testing send() sws send NAGLE, no delay ack",
     "TCP GROUP 1, TEST 8 : testing send() sws send no NAGLE, no delay ack",
     "TCP GROUP 1, TEST 9 : testing recv() message peek",
     "TCP GROUP 1, TEST 10 : testing IP option",
     "TCP GROUP 1, TEST 11 : send options",
     "TCP GROUP 1, TEST 12 : send options=>packet too large",
     "TCP GROUP 1, TEST 13 : send TCP and IP options",
     "TCP GROUP 1, TEST 14 : MTU = small",
     "TCP GROUP 1, TEST 15 : MTU = small, non-blocking",
     "TCP GROUP 1, TEST 16 : Large send",
    };

char KS_FAR display_tcp_g2[][80] = 
    {"TCP GROUP 2, TEST 1 : testing send() and recv() with SO_NO_COPY",
     "TCP GROUP 2, TEST 2 : testing sendto() and recvfrom() with SO_NO_COPY",
     "TCP GROUP 2, TEST 3 : testing bind to wild IP addr with SO_NO_COPY",
     "TCP GROUP 2, TEST 4 : testing send() blocking with SO_NO_COPY",
     "TCP GROUP 2, TEST 5 : testing send() sws send NAGLE, delay ack",
     "TCP GROUP 2, TEST 6 : testing send() sws send no NAGLE, delay ack",
     "TCP GROUP 2, TEST 7 : testing send() sws send NAGLE, no delay ack",
     "TCP GROUP 2, TEST 8 : testing send() sws send no NAGLE, no delay ack",
     "TCP GROUP 2, TEST 9 : testing recv() message peek",
     "TCP GROUP 2, TEST 10 : testing IP option",
     "TCP GROUP 2, TEST 11 : send options",
     "TCP GROUP 2, TEST 12 : send options=>packet too large",
     "TCP GROUP 2, TEST 13 : send TCP and IP options",
     "TCP GROUP 2, TEST 14 : MTU = small",
     "TCP GROUP 2, TEST 15 : MTU = small, non-blocking",
    };

char KS_FAR display_tcp_g3[][80] = 
    {"TCP GROUP 3, TEST 1 : testing pkt send() and pkt recv()",
     "TCP GROUP 3, TEST 2 : testing pkt sendto() and pkt recvfrom()",
     "TCP GROUP 3, TEST 3 : testing bind to wild IP addr",
     "TCP GROUP 3, TEST 4 : testing pkt send() blocking"
    };

char KS_FAR display_tcp_g4[][80] = 
    {"TCP GROUP 4, TEST 1 : error test - connect to unknown port",
     "TCP GROUP 4, TEST 2 : error test - connect to bad IP addr->arp tmeout",
     "TCP GROUP 4, TEST 3 : error test - timeout, send() detects bad state",
     "TCP GROUP 4, TEST 4 : error test - window probe test-runs forever",
     "TCP GROUP 4, TEST 5 : error test - bind to address in use, fails",
     "TCP GROUP 4, TEST 6 : error test - bind to address in use, succeeds",
     "TCP GROUP 4, TEST 7 : error test - connect to unknown port, blocking",
    };

char KS_FAR display_tcp_g5[][80] = 
    {"TCP GROUP 5, TEST 1 : graceful close with no blocking",
     "TCP GROUP 5, TEST 2 : hard close with no blocking",
     "TCP GROUP 5, TEST 3 : graceful close with blocking",
     "TCP GROUP 5, TEST 4 : testing recv() in CWAIT state",
     "TCP GROUP 5, TEST 5 : graceful close, wait until data segmentized",
     "TCP GROUP 5, TEST 6 : graceful close, read data while in CLOSED state",
     "TCP GROUP 5, TEST 7 : graceful close, read data after both closesocket",
    };

char KS_FAR display_tcp_g6[][80] = 
    {"TCP GROUP 6, TEST 1 : testing select() and non-blocking accept()",
     "TCP GROUP 6, TEST 2 : testing select() and non-blocking connect()",
     "TCP GROUP 6, TEST 3 : testing getpeername",
     "TCP GROUP 6, TEST 4 : testing wakeup due to close"
    };

char KS_FAR display_tcp_g7[][80] = 
    {"TCP GROUP 7, TEST 1 : testing shutdown - can transfer data",
     "TCP GROUP 7, TEST 2 : error test - testing shutdown in one direction",
     "TCP GROUP 7, TEST 3 : error test - testing shutdown in both directions",
    };

char KS_FAR display_tcp_g8[][80] = 
    {"TCP GROUP 8, TEST 1 : testing keepalive disabled",
     "TCP GROUP 8, TEST 2 : testing sending keepalives",
     "TCP GROUP 8, TEST 3 : testing no response to keepalives"
    };

char KS_FAR display_tcp_g9[][80] = 
    {"TCP GROUP 9, TEST 1 : continuous open and closes"
    };
#endif

#if (INCLUDE_UDP && DO_REG_UDP)
char KS_FAR display_udp_g1[][80] = 
    {"UDP GROUP 1, TEST 1 : testing xn_pkt_recv() and xn_pkt_send()",
     "UDP GROUP 1, TEST 2 : testing pkt sendto and recvfrom, sendto forced to bind",
     "UDP GROUP 1, TEST 3 : testing binding to wild IP addr",
     "UDP GROUP 1, TEST 4 : testing connect forced to bind",
     "UDP GROUP 1, TEST 5 : testing xfer even # bytes",
     "UDP GROUP 1, TEST 6 : testing xfer odd # bytes",
     "UDP GROUP 1, TEST 7 : testing fragment xfer even # bytes",
    };

char KS_FAR display_udp_g2[][80] = 
    {"UDP GROUP 2, TEST 1 : testing recv() and send()",
     "UDP GROUP 2, TEST 2 : testing recvfrom() and sendto()",
     "UDP GROUP 2, TEST 3 : testing binding to wild IP addr",
     "UDP GROUP 2, TEST 4 : testing connect forced to bind",
     "UDP GROUP 2, TEST 5 : testing xfer even # bytes",
     "UDP GROUP 2, TEST 6 : testing xfer odd # bytes",
     "UDP GROUP 2, TEST 7 : testing fragment xfer even # bytes",
     "UDP GROUP 2, TEST 8 : testing fragment xfer odd # bytes",
     "UDP GROUP 2, TEST 9 : testing fragment xfer variable # bytes",
     "UDP GROUP 2, TEST 10 : testing IP option",
     "UDP GROUP 2, TEST 11 : testing fragment, IP option",
    };

char KS_FAR display_udp_g3[][80] = 
    {"UDP GROUP 3, TEST 1 : testing broadcast, bind to wild IP",
     "UDP GROUP 3, TEST 2 : testing broadcast, bind to broadcast IP",
     "UDP GROUP 3, TEST 3 : testing broadcast; bind to IP addr;error test;no ICMP",
     "UDP GROUP 3, TEST 4 : testing broadcast-wild IP address",
     "UDP GROUP 3, TEST 5 : testing broadcast-wild IP address",
     "UDP GROUP 3, TEST 6 : testing net broadcast-bind to wild IP",
     "UDP GROUP 3, TEST 7 : testing net broadcast-bind to net broadcast",
    };

char KS_FAR display_udp_g4[][80] = 
    {"UDP GROUP 4, TEST 1 : error test - xn_pkt_recv() but not connected",
     "UDP GROUP 4, TEST 2 : error test - xn_pkt_send() to unknown port-ICMP",
    };

char KS_FAR display_udp_g5[][80] = 
    {"UDP GROUP 5, TEST 1 : error test - recv() but not connected"
    };

char KS_FAR display_udp_g6[][80] = 
    {"UDP GROUP 6, TEST 1 : testing shutdown - can transfer data",
     "UDP GROUP 6, TEST 2 : error test - shutdown one direction, pkt send and recv",
     "UDP GROUP 6, TEST 3 : error test - shutdown both directions, pkt send and recv"
    };

char KS_FAR display_udp_g7[][80] = 
    {"UDP GROUP 7, TEST 1 : testing shutdown - can transfer data",
     "UDP GROUP 7, TEST 2 : error test - shutdown one direction, send() and recv()",
     "UDP GROUP 7, TEST 3 : error test - shutdown both directions, send() and recv()"
    };

char KS_FAR display_udp_g8[][80] = 
    {"UDP GROUP 8, TEST 1 : testing multicast-address 1",
     "UDP GROUP 8, TEST 2 : testing multicast-address 2",
     "UDP GROUP 8, TEST 3 : testing multicast-bad address",
     "UDP GROUP 8, TEST 4 : testing multicast-wild IP address",
     "UDP GROUP 8, TEST 5 : testing multicast-wild IP address",
     "UDP GROUP 8, TEST 6 : testing multicast-wild IP address",
     "UDP GROUP 8, TEST 7 : testing multicast-loopback enabled",
     "UDP GROUP 8, TEST 8 : testing multicast-loopback disabled",
     "UDP GROUP 8, TEST 9 : testing multicast-not listening",
     "UDP GROUP 8, TEST 10 : testing multicast-interface not open"
    };
#endif
    
#if (INCLUDE_RAW && DO_REG_RAW)
char KS_FAR display_raw_g1[][80] = 
    {"RAW GROUP 1, TEST 1 : testing xn_pkt_recv() and xn_pkt_send()",
     "RAW GROUP 1, TEST 2 : testing pkt sendto and recvfrom, sendto forced to bind",
     "RAW GROUP 1, TEST 3 : testing binding to wild IP addr",
     "RAW GROUP 1, TEST 4 : testing connect forced to bind",
     "RAW GROUP 1, TEST 5 : testing xfer even # bytes",
     "RAW GROUP 1, TEST 6 : testing xfer odd # bytes",
    };

char KS_FAR display_raw_g2[][80] = 
    {"RAW GROUP 2, TEST 1 : testing recv() and send()",
     "RAW GROUP 2, TEST 2 : testing recvfrom() and sendto(), sendto forced to bind",
     "RAW GROUP 2, TEST 3 : testing binding to wild IP addr",
     "RAW GROUP 2, TEST 4 : testing connect forced to bind",
     "RAW GROUP 2, TEST 5 : testing xfer even # bytes",
     "RAW GROUP 2, TEST 6 : testing xfer odd # bytes",
     "RAW GROUP 2, TEST 7 : testing fragment xfer even # bytes",
     "RAW GROUP 2, TEST 8 : testing fragment xfer odd # bytes",
    };

char KS_FAR display_raw_g3[][80] = 
    {"RAW GROUP 3, TEST 1 : testing broadcast, bind to wild IP",
     "RAW GROUP 3, TEST 2 : testing broadcast, bind to broadcast IP",
     "RAW GROUP 3, TEST 3 : testing broadcast; bind to IP addr - error test",
     "RAW GROUP 3, TEST 4 : testing broadcast-wild IP address",
     "RAW GROUP 3, TEST 5 : testing broadcast-wild IP address",
    };

char KS_FAR display_raw_g4[][80] = 
    {"RAW GROUP 4, TEST 1 : error test - xn_pkt_recv() but not connected",
    };

char KS_FAR display_raw_g5[][80] = 
    {"RAW GROUP 5, TEST 1 : error test - recv() but not connected"
    };

char KS_FAR display_raw_g6[][80] = 
    {"RAW GROUP 6, TEST 1 : testing shutdown - can transfer data",
     "RAW GROUP 6, TEST 2 : error test - shutdown one direction, pkt send and recv",
     "RAW GROUP 6, TEST 3 : error test - shutdown both directions, pkt send and recv"
    };

char KS_FAR display_raw_g7[][80] = 
    {"RAW GROUP 7, TEST 1 : testing shutdown - can transfer data",
     "RAW GROUP 7, TEST 2 : error test - shutdown one direction, send() and recv()",
     "RAW GROUP 7, TEST 3 : error test - shutdown both directions, send() and recv()"
    };

char KS_FAR display_raw_g8[][80] = 
    {"RAW GROUP 8, TEST 1 : testing multicast-address 1",
     "RAW GROUP 8, TEST 2 : testing multicast-address 2",
     "RAW GROUP 8, TEST 3 : testing multicast-bad address",
     "RAW GROUP 8, TEST 4 : testing multicast-wild IP address",
     "RAW GROUP 8, TEST 5 : testing multicast-wild IP address",
     "RAW GROUP 8, TEST 6 : testing multicast-wild IP address"
    };

char KS_FAR display_raw_g9[][80] = 
    {"RAW GROUP 9, TEST 1 : testing pkt recv and pkt send, >1 recvs",
     "RAW GROUP 9, TEST 2 : testing pkt sendto, recvfrom, sendto binds, >1 recvs",
     "RAW GROUP 9, TEST 3 : testing binding to wild IP addr, >1 recvs",
     "RAW GROUP 9, TEST 4 : testing connect forced to bind, >1 recvs",
     "RAW GROUP 9, TEST 5 : testing xfer even # bytes, >1 recvs",
     "RAW GROUP 9, TEST 6 : testing xfer odd # bytes, >1 recvs",
    };

char KS_FAR display_raw_g10[][80] = 
    {"RAW GROUP 10, TEST 1 : testing recv and send, >1 recvs", 
     "RAW GROUP 10, TEST 2 : testing recvfrom, sendto, sendto binds, >1 recvs",
     "RAW GROUP 10, TEST 3 : testing binding to wild IP addr, >1 recvs",
     "RAW GROUP 10, TEST 4 : testing connect forced to bind, >1 recvs",
     "RAW GROUP 10, TEST 5 : testing xfer even # bytes, >1 recvs",
     "RAW GROUP 10, TEST 6 : testing xfer odd # bytes, >1 recvs",
     "RAW GROUP 10, TEST 7 : testing fragment xfer even # bytes, >1 recvs",
     "RAW GROUP 10, TEST 8 : testing fragment xfer odd # bytes, >1 recvs",
    };
#endif

#if (INCLUDE_RIP)
char KS_FAR display_rip_g1[][80] = 
    {"RIP GROUP 1, TEST 1 : Add RIP1 route, send update, request",
     "RIP GROUP 1, TEST 2 : Request bad RIP1 routes",
     "RIP GROUP 1, TEST 3 : Add multiple RIP1 routes, send update, request",
     "RIP GROUP 1, TEST 4 : Add RIP1 routes from various sources, test update",
     "RIP GROUP 1, TEST 5 : Reject bad RIP1 response",
     "RIP GROUP 1, TEST 6 : Accept RIP2 response, use only RIP1 info",
     "RIP GROUP 1, TEST 7 : Testing split of large routing tables"
    };

char KS_FAR display_rip_g2[][80] = 
    {"RIP GROUP 2, TEST 1 : Triggered update speed - check with snooper",
     "RIP GROUP 2, TEST 2 : Route timeout",
     "RIP GROUP 2, TEST 3 : Periodic routing table update - check with snooper"
    };
#endif

#if (INCLUDE_RIPV2)
char KS_FAR display_rip_g3[][80] = 
    {"RIP GROUP 3, TEST 1 : Add RIP2 route, send update, request",
     "RIP GROUP 3, TEST 2 : Request bad RIP2 route",
     "RIP GROUP 3, TEST 3 : Add multiple RIP2 routes, send update, request",
     "RIP GROUP 3, TEST 4 : Add RIP2 routes from various sources, test update",
    };

char KS_FAR display_rip_g4[][80] = 
    {"RIP GROUP 4, TEST 1 : Send RIP1 response to RIP1 request under RIP2",
     "RIP GROUP 4, TEST 2 : Don\'t reply to RIP2 request under RIP1"
    };
#endif

#if (defined(INCLUDE_PPP) && DO_REG_PPP)    
char KS_FAR display_ppp_g1[][80] = 
    {"PPP GROUP 1, TEST 1 : no options negotiated",
     "PPP GROUP 1, TEST 2 : reopen an already opened connection",
     "PPP GROUP 1, TEST 3 : close then open without otherside closing",
     "PPP GROUP 1, TEST 4 : interface close without ppp close",
    };

char KS_FAR display_ppp_g2[][80] = 
    {"PPP GROUP 2, TEST 1 : PAP:client sends good username and password",
     "PPP GROUP 2, TEST 2 : PAP:client sends bad username and password",
     "PPP GROUP 2, TEST 3 : PAP:client rejects PAP, lcp open fails",
     "PPP GROUP 2, TEST 4 : CHAP:client authenticates",
     "PPP GROUP 2, TEST 5 : CHAP:server CHAP or PAP, client PAP => PAP",
     "PPP GROUP 2, TEST 6 : CHAP:server CHAP or PAP, client CHAP => CHAP",
     "PPP GROUP 2, TEST 7 : CHAP:server MSCHAP, client PAP, CHAP - lcp open fails",
     "PPP GROUP 2, TEST 8 : CHAP:server MSCHAP, client CHAP - lcp open fails",
     "PPP GROUP 2, TEST 9 : CHAP:server MSCHAP, client PAP - lcp open fails",
     "PPP GROUP 2, TEST 10: PAP:server PAP, client PAP and CHAP=>PAP",
     "PPP GROUP 2, TEST 11: CHAP:server CHAP, client PAP and CHAP=>CHAP",
    };

char KS_FAR display_ppp_g3[][80] = 
    {"PPP GROUP 3, TEST 1 : IPCP:server sends addr and NAKs no addr with good addr",
     "PPP GROUP 3, TEST 2 : IPCP:server and client send valid CONFIG-REQ",
     "PPP GROUP 3, TEST 3 : IPCP:client NAKs bad addr, NAK accepted",
     "PPP GROUP 3, TEST 4 : IPCP:server requests local addr",
     "PPP GROUP 3, TEST 5 : IPCP:server requests remote addr via NAK",
     "PPP GROUP 3, TEST 6 : IPCP:client NAKs bad addr - lcp open fails",
     "PPP GROUP 3, TEST 7 : IPCP:client NAKs bad addr-iface addr used, NAK accepted",
     "PPP GROUP 3, TEST 8 : IPCP:server requests local addr-iface addr used",
     "PPP GROUP 3, TEST 9 : IPCP:client requests local addr-from pool",
    };

char KS_FAR display_ppp_g4[][80] = 
    {"PPP GROUP 4, TEST 1 : LCP: server requests AFCF",
     "PPP GROUP 4, TEST 2 : LCP: server requests AFCF via NAK",
     "PPP GROUP 4, TEST 3 : LCP: both sides request AFCF",
     "PPP GROUP 4, TEST 4 : LCP: server requests AFCF, rejected->dropped",
     "PPP GROUP 4, TEST 5 : LCP: server requests AFCF via NAK, retries->dropped",
     "PPP GROUP 4, TEST 6 : LCP: server requests ACCM",
     "PPP GROUP 4, TEST 7 : LCP: server and client request MAGIC",
     "PPP GROUP 4, TEST 8 : LCP: server requests MAGIC, client rejects MAGIC",
     "PPP GROUP 4, TEST 9 : LCP: server requests MAGIC, client accepts MAGIC",
    };

char KS_FAR display_ppp_g5[][80] = 
    {"PPP GROUP 5, TEST 1 : LCP: server requests PFC",
     "PPP GROUP 5, TEST 2 : LCP: server requests PFC via NAK",
     "PPP GROUP 5, TEST 3 : LCP: both sides request PFC",
     "PPP GROUP 5, TEST 4 : LCP: server requests PFC, rejected->dropped",
     "PPP GROUP 5, TEST 5 : LCP: server requests PFC via NAK, retries->dropped",
    };

char KS_FAR display_ppp_g6[][80] = 
    {"PPP GROUP 6, TEST 1 : IPCP: server requests compression",
     "PPP GROUP 6, TEST 2 : IPCP: server and client request compression",
     "PPP GROUP 6, TEST 3 : IPCP: client rejects compression request",
    };

char KS_FAR display_ppp_g7[][80] = 
    {"PPP GROUP 7, TEST 1 : LCP: MRU; client NAK < server request: 750",
     "PPP GROUP 7, TEST 2 : LCP: MRU: client NAK < server request: 750",
     "PPP GROUP 7, TEST 3 : LCP: MRU: client NAK < server request: 750",
     "PPP GROUP 7, TEST 4 : LCP: MRU: client NAK > server request: 750",
     "PPP GROUP 7, TEST 5 : LCP: MRU: client accepts since negotiable: 750",
    };

char KS_FAR display_ppp_g8[][80] = 
    {"PPP GROUP 8, TEST 1 : IPCP:server sends DNS addr and NAKs no addr",
     "PPP GROUP 8, TEST 2 : IPCP:server and client valid REQ, 2 DNS addr",
     "PPP GROUP 8, TEST 3 : IPCP:client NAKs DNS addr, NAK accepted",
     "PPP GROUP 8, TEST 4 : IPCP:server requests local DNS addr",
     "PPP GROUP 8, TEST 5 : IPCP:server requests remote DNS addr via NAK",
     "PPP GROUP 8, TEST 6 : IPCP:client NAKs DNS addr - lcp open fails",
     "PPP GROUP 8, TEST 7 : IPCP:client accepts different DNS addr",
     "PPP GROUP 8, TEST 8 : IPCP:server requests DNS, rejected unknown",
     "PPP GROUP 8, TEST 9 : IPCP:server requests null DNS, rejected unknown",
    };

#endif
#endif      /* SUPPORTS_CONSOLE_OUT */

/* ********************************************************************   */
void   break_error(void);
PFBYTE test_set_ip(int ip);
void   set_no_copy(int socket_no);

/* ********************************************************************   */
/* PROCESS INPUT FROM CONSOLE TASK                                        */
/* ********************************************************************   */
void  process_key(unsigned int key)
{
    if (key == 27) /* KEY_ESC */
    {
        do_exit();
    }

    else if (key == 'z')
    {
        display_table();    
    }

#if (DEBUG_TIME_TASK)
    else if (key == 'x')
    {
        DEBUG_ERROR("time_task_loop = ", DINT1, time_task_loop, 0);
    }
#endif

    else if (key == 'l')
{
PIFACE pi;

    pi = tc_ino2_iface(1, DONT_SET_ERRNO);
    if (!pi)
    {
        DEBUG_ERROR("interface closed", NOVAR, 0, 0);
    }
    else
    {
        OS_IFACE_SIGNAL_SET((IF_SIG_IP),  pi);
    }
}

#if (INCLUDE_DNS && DO_REG_DNS)
    else if (key == 'q' || key == 'Q')
        dns_quit = TRUE;    /* quits DNS forever test but not reg test */
#endif
}

int get_machine(void)     /* __fn__ */
{
	int ret_val = 0;
	byte io_buf[40];

#ifdef _UCOS
	/* We cannot be a Host if we don't have 
	   debug (and hence i/o) facilities */
	if (!debugconnected())
	{
		ret_val = 2;
	}
#endif

    while (!ret_val)
    {
        promptstring((PFCHAR)"Enter Machine (1 = host, 2 = embedded): ", (PFCHAR)io_buf);
        if (io_buf[0] == '1')
        {
            ret_val = 1;
        }
        else if (io_buf[0] == '2')
        {
            ret_val = 2;
        }
        else if (io_buf[0] == '3')
        {
            ret_val = 3;
        }
    }

    return(ret_val);
}

/* ********************************************************************      */
/* called by main program in os_app.c;  aos_start_tasks will spawn main_task */
/* which does any os specific stuff then calls app_entry                     */
/* ********************************************************************      */
void application_init(void)
{
    which_demo_running = TCREG_DEMO;

    /* set PPP open timeout; want to set it during initialization    */
    /* since user might change it in demo by stricking o or O        */
    lcp_open_tmo = (word)(60*ks_ticks_p_sec());
}

/* ********************************************************************   */
#if (TEST_TIMING)
BOOLEAN start_debug = FALSE;
void test_timeout(void)
{
int s;
PANYPORT port;
byte io_buf[10];

    tm_puts( "Perform timing test");
    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
    {
        tm_puts( "test_timeout - socket failed");
    }
    port = sock_to_port(s);


    promptstring("Press return to start - should time out in 20 seconds", (PFCHAR)io_buf);
start_debug = TRUE;
    if (!OS_TEST_READ_SIGNAL(port, 20*ks_ticks_p_sec()))
        promptstring("Timed out", (PFCHAR)io_buf);
    else
        promptstring("Signalled - oops", (PFCHAR)io_buf);
start_debug = FALSE;

    closesocket(s);
}
#endif

/* ********************************************************************   */
/* TASK which runs regression test                                        */
/* ********************************************************************   */
void app_entry(void)
{
BOOLEAN exit_loop;
    exit_loop = FALSE;
    exp_errno = 0;
    test_type = 0;
    test_num = 0;
    group_num = 0;

    /* ******   */
#    if (!RTIP_INITIALIZED)
        /* Initialize the tcp/ip subsystem   */
        if (xn_rtip_init() != 0)
            tcd_error(0, "Network Initialize Failed");
#    endif

#    if (!USE_DB_L0)
        /* set up logging over RS232 (must be turned on in debug.h also,   */
        /* i.e. LOG_ERRS should be set to 1)                               */
        /* NOTE: this needs to be done after xn_rtip_init but before       */
        /*       tm_open                                                   */
        /* NOTE: be careful doing this if running PPP or SLIP since        */
        /*       might have a comm port conflict                           */
/*      print_debug_log = TRUE;                                            */
/*      say_port = 1;                                                      */
#    endif

    /* ******                */
    /* get machine (1 or 2)  */
#    if (CONSOLE_DEVICE!=CONDEV_TELNET && SUPPORTS_CONSOLE_IN && SUPPORTS_CONSOLE_OUT)
        machine = get_machine();
#    else
        machine = 2;
#    endif

#if (INCLUDE_MODEM)
		if (machine == 2 && rs232_mode == DIAL_MODE)
		{
			/* Force Server into auto-answer mode */
			rs232_mode = ANSWER_MODE;
		}
#endif

        if ((machine == 1) || (machine == 3))
        {
            tc_mv4(my_ip_address, ip_server_address, 4);
            tc_mv4(his_ip_address, ip_client_address, 4);   
        }
        else
        {
            tc_mv4(my_ip_address, ip_client_address, 4);
            tc_mv4(his_ip_address, ip_server_address, 4);   
        }

#    if (TEST_TIMING)
        if ((machine == 1) || (machine == 3))
        {
            test_timeout();
            do_exit();
        }
#    endif

    /* ********************************************************************   */
    /* set up a bad ip address for use during testing                         */
    /* NOTE: this may not be a bad address for all systems!                   */
    tc_movebytes(bad_ip_address, my_ip_address, 4);
    bad_ip_address[3] += (byte)17;

    /* ******                                                 */
    /* initialize, ie interface open, xn_rtip_init etc        */
    /* must be done after ip addresses are set up and must be */
    /* done after get_machine                                 */
    test_init();

/*  ppp_est = TRUE; // connected by ifrtip.c   */
    ppp_est = FALSE;    /* connected by ifrtip.c; reconnect anyway */

    /* ******                                                         */
    /* set options to default (also done in reg test after ppp_close) */
#    if (defined(INCLUDE_PPP))
        if (!ppp_est && device_id == PPP_DEVICE)   
        {
            if (xn_ppp_init(interface_no, FALSE))
                tcd_error(0, "xn_ppp_init failed");
        }
#    endif

    run_forever = FALSE;
    run_one = FALSE;
    first_test = 1;

    do
    {
        /* need to est PPP connection in order to send sync msg   */
#if (defined(INCLUDE_PPP))  
#        if (!NT)
        if (!ppp_est && device_id == PPP_DEVICE)    
        {
            DEBUG_LOG("OPEN PPP - INORDER TO SEND TEST INFO", LEVEL_2,
                NOVAR, 0, 0);
            DEBUG_ERROR("OPEN PPP - INORDER TO SEND TEST INFO", NOVAR, 0, 0);
            rtip_ppp_open(256, 60);
        }
#        endif
#endif

        /* ******                                                        */
        /* always get tests first execution-only get tests on subsequent */
        /* loops if not run forever                                      */
        if (!run_forever)
        {
            get_tests_to_run();     /* sets test_to_run */
        }

        /* ******                                                    */
        /* if running PPP test, it will establish its own connection */
        /* so close interface, then open it again                    */
        if (device_id == PPP_DEVICE)
        {
#            if (defined(INCLUDE_PPP) && !NT)
            if (test_to_run[0] == 'p') 
            {
                if (ppp_est)
                {
                    DEBUG_LOG("CLOSE PPP - USED TO SEND TEST INFO", 
                        LEVEL_2, NOVAR, 0, 0);
                    DEBUG_ERROR("CLOSE PPP - USED TO SEND TEST INFO", NOVAR, 0, 0);
                    close_ppp();
                }
            }
#            endif
        }
            
        /* ******   */
        /* run UDP SERVER and CLIENT   */
        if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"udp", 
                         tc_strlen((PFCHAR)"udp")) ) 
        {
            if (machine == 1)
                run_all_1(UDP);
            else    
                run_all_2(UDP);
        }

#if (INCLUDE_RAW && DO_REG_RAW)
        /* run RAW SERVER and CLIENT   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"raw", 
                              tc_strlen((PFCHAR)"raw")) ) 
        {
            if (machine == 1)
                run_all_1(RAW);
            else    
                run_all_2(RAW);
        }

#endif

#if (DO_REG_TCP && INCLUDE_TCP)
        /* run TCP SERVER and CLIENT   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"tcp", 
                              tc_strlen((PFCHAR)"tcp")) ) 
        {
            if (machine == 1)
                run_all_1(TCP);   /* run server then client */
            else    
                run_all_2(TCP);   /* run client then server */
        }

        /* run TCP SERVER   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"ts", 
                              tc_strlen((PFCHAR)"ts")) ) 
        {
            test_type = TCP_SRV;
            tcsrv_test();
        }

        /* run TCP CLIENT   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"tc", 
                              tc_strlen((PFCHAR)"tc")) ) 
        {
            test_type = TCP_CLI;
            tccli_test();
        }
#endif

#if (DO_REG_UDP && INCLUDE_UDP)
        /* run UDP SERVER   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"us", 
                              tc_strlen((PFCHAR)"us")) ) 
        {
            test_type = UDP_SRV;
            udsrv_test();
        }

        /* run UDP CLIENT   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"uc", 
                              tc_strlen((PFCHAR)"uc")) ) 
        {
            test_type = UDP_CLI;
            udcli_test();
        }
#endif

#if (INCLUDE_RAW && DO_REG_RAW)
        /* run UDP SERVER   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"rs", 
                              tc_strlen((PFCHAR)"rs")) ) 
        {
            test_type = RAW_SRV;
            rwsrv_test();
        }

        /* run UDP CLIENT   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"rc", 
                              tc_strlen((PFCHAR)"rc")) ) 
        {
            test_type = RAW_CLI;
            rwcli_test();
        }
#endif

        /* run all tests - tbd PPP,DNS   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"all", 
                              tc_strlen((PFCHAR)"all")) ) 
        {
            if (machine == 1)
                run_all_1(UDP | TCP | RAW);   /* run TCP server then client,  */
                                              /* then UDP server then client   */
                                              /* then RAW server then client   */
            else    
                run_all_2(UDP | TCP | RAW); /* run TCP client then server */
                                            /* then UDP client then server   */
                                            /* then RAW client then server   */
        }

#if (defined(INCLUDE_PPP) && DO_REG_PPP)
        /* run PPP   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"ppp", 
                              tc_strlen((PFCHAR)"ppp")) ) 
        {
            /* run both if active or passive not specified   */
            if (machine == 1)
            {
                test_type = PPP_SRV;
                ppp_srv_test();

                test_type = PPP_CLI;
                ppp_cli_test();
            }
            else
            {
                test_type = PPP_CLI;
                ppp_cli_test();

                test_type = PPP_SRV;
                ppp_srv_test();
            }
        }

        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"ps", 
                              tc_strlen((PFCHAR)"ps")) ) 
        {
            test_type = PPP_SRV;
            ppp_srv_test();
        }
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"pc", 
                              tc_strlen((PFCHAR)"pc")) ) 
        {
            test_type = PPP_CLI;
            ppp_cli_test();
        }
#endif

#if (INCLUDE_DNS && DO_REG_DNS)
        /* run DNS Test   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"dns", 
                              tc_strlen((PFCHAR)"dns")) ) 
        {
            dns_test();
        }
#endif

#if (defined(INCLUDE_DHCP_CLI))
#if (DO_REG_DHCPC)
        /* run DHCP Test   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"dhcp", 
                              tc_strlen((PFCHAR)"dhcp")) ) 
        {
            dhcp_test();
        }
#endif
#endif
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
        /* run multicast router simulator   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"ir", 
                              tc_strlen((PFCHAR)"ir")) ) 
        {
            test_type = IGMP_ROUTER;
            igmp_router_test();
        }

        /* run host   */
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"ih", 
                              tc_strlen((PFCHAR)"ih")) ) 
        {
            test_type = IGMP_HOST;
            igmp_host_test();
        }
#endif
#if (INCLUDE_RIP || INCLUDE_RIPV2)
        else if ( !tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"rip", 
                              tc_strlen((PFCHAR)"rip")) ) 
        {
            test_type = RIP_TEST;
            if (machine == 1)
            {
                rip_test_1();
/*              rip_test_2();   */
            }
            else
            {
                rip_test_2();
/*              rip_test_1();   */
            }
        }
#endif

        else if (test_to_run[0] == 'x')
        {
            exit_loop = TRUE;
        }
        else if (test_to_run[0] == 'y')
        {
            do_exit();
        }
        else
        {
            tm_puts( "invalid input:");
            tm_puts( (PFCHAR)test_to_run);
            exit_loop = TRUE;
        }
    } while (!exit_loop);

    tm_puts( "close interface and exit");
    do_exit();
}


/* ********************************************************************   */
/* initialization routine                                                 */
void  test_init(void)                             /* __fn__ */
{
#if (INCLUDE_TCP && SYNC_WITH_TCP)
struct sockaddr_in sin;
int     sin_len;
#endif

    select_to.tv_sec = 20;      /* INF;  */
    select_to.tv_usec = 0;
    tc_ctr = 0;
    tc_wait_every_send = FALSE; /* default */
    tc_wait_every_x = -1;       /* default - don't wait */
    read_one_to_one = TRUE;     /* default */

    ppp_est = FALSE;        /* ppp opened */

#    if (!RTIP_INITIALIZED)
        /* Open the interface - i.e. do xn_interface_open or xn_attach          */
        /* depending upon the interface; possibly do xn_rarp or xn_bootp()      */
        /* then do xn_set_ip()                                                  */
        /* NOTE: this should not be done until after app_init_parms() is called */
        app_interface_open();
#    endif

    /* perform special tests and return (whether to run them is   */
    /* defined at top of file)                                    */
#if (MCAST_TEST)
    do_mcast_test();
#endif
#if (SOCKOPT_TEST)
#if (INCLUDE_TCP && DO_REG_TCP)
    do_tcpsockopt_test();
#endif
#if (DO_REG_UDP)
    do_udpsockopt_test();
#endif
#endif

    /* setup UDP connection so server can let client know when ready   */
    /* TCP: server will send_gt_sync after listen in tcp_sbla()        */
    /*      client will wait_gt_sync before connect in tcp_udp_sbc()   */
    /* UDP: server will send_gt_sync at beginning of us_xxx_rs()       */
    /*      client will wait_gt_sync at beginning of uc_xxx_sr()       */
    group_num = 0;
    test_num = 0;
    
    /* MACHINE 1   */
    if (machine == 1)
    {
#if (INCLUDE_TCP && SYNC_WITH_TCP)
        gt_sync_sock = tcp_udp_sbc(SOCK_STREAM, SYNC_GT_PORT, MY_IP, SYNC_GT_PORT, HIS_IP, DO_NO_OPTIONS);
#else
/*      gt_sync_sock = tcp_udp_sbc(SOCK_DGRAM, SYNC_GT_PORT, MY_IP, 0, NO_IP, DO_NO_OPTIONS);   */
        gt_sync_sock = tcp_udp_sbc(SOCK_DGRAM, SYNC_GT_PORT, WILD_IP, 0, NO_IP, DO_NO_OPTIONS);
#endif
        tc_mv4(orig_ip, his_ip_address, 4);

#if (INCLUDE_TCP && SYNC_WITH_TCP)
#else
        /* test some sends and receives to make sure works before using   */
        /* this method for syncing up the two machines                    */
/*      us_rs(gt_sync_sock, 17, 17, RCV|SND, 1, 10);                      */
/*      tm_puts( "SYNC TEST PASSED");                                     */
#endif
    }

    /* MACHINE 2   */
    else if (machine == 2)
    {
#if (INCLUDE_TCP && SYNC_WITH_TCP)
        gt_sync_sock_master = tcp_sbla(SYNC_GT_PORT, MY_IP, &gt_sync_sock, 
                                       (struct sockaddr_in KS_FAR *)&sin, 
                                       (int KS_FAR *)&sin_len,
                                       DO_NO_OPTIONS);
#else
/*      gt_sync_sock = tcp_udp_sbc(SOCK_DGRAM, SYNC_GT_PORT, MY_IP, 0, NO_IP, DO_NO_OPTIONS);   */
        gt_sync_sock = tcp_udp_sbc(SOCK_DGRAM, SYNC_GT_PORT, WILD_IP, 0, NO_IP, DO_NO_OPTIONS);
#endif
        tc_mv4(orig_ip, his_ip_address, 4);
        
#if (INCLUDE_TCP && SYNC_WITH_TCP)
#else
        /* test some sends and receives to make sure works before using   */
        /* this method for syncing up the two machines                    */
/*      uc_sr(gt_sync_sock, 17, 17, 0, NO_IP, SND|RCV, 1, 10);            */
/*      tm_puts( "SYNC TEST PASSED");                                     */
#endif
    }
    sync_byte = 1;
}

#if (defined(INCLUDE_PPP))  
/* ********************************************************************   */
/* open routine                                                           */
void  rtip_ppp_open(int mru, int tmeout)                             /* __fn__ */
{
#if (ADJUST_REMOTE_TCP_WINDOW)
IFACE_INFO pi_info;
int option_value;
#endif

    /* for PPP, set type of LCP OPEN, ACTIVE (client) or PASSIVE (server)   */
    if (tc_device_id(interface_no) == PPP_DEVICE)
    {
        if (mru != -1)
        {
            if (xn_lcp_want_mru(interface_no, LOCAL_HOST, mru, TRUE))
            {
                tm_puts( "xn_lcp_want_mru failed");
            }
        }

        /* if PPP, do LCP open (which will open PAP and IPCP also)   */
        if ( xn_ipcp_open(interface_no) )
            tcd_error(0, "doipcp_open Failed");

        /* if fails, report error; if error was expected will return   */
        /* without printing any error messages                         */
        if ( xn_lcp_open(interface_no, ppp_open_type, 
                         tmeout*ks_ticks_p_sec(), tmeout*ks_ticks_p_sec()) )
        {
            tm_puts( "xn_lcp_open failed");
            form_str(display_str, "xn_lcp_open failed");
            check_error();
        }
        else
        {
            DEBUG_LOG("xn_lcp_open succeeded", LEVEL_2, NOVAR, 0, 0);
            /* if an error is expected, make sure it is detected   */
            form_str(display_str, "xn_lcp_open succeeded");
            if (exp_errno)
                check_error();

            ppp_est = TRUE;
        }
    }
#if (ADJUST_REMOTE_TCP_WINDOW)
    if (xn_interface_info(interface_no, 
                          (PIFACE_INFO)&pi_info) == 0)
    {
/*DEBUG_ERROR("remote MTU = ", EBS_INT1, pi_info.remote_mtu, 0);   */
        option_value = (pi_info.remote_mtu - TCP_TLEN_BYTES) << 2;    
        if (xn_interface_opt(interface_no, IO_OUTPUT_WINDOW,
                             (PFCHAR)&option_value, sizeof(int)) < 0)
        {
            tm_puts("ppp_do_open_one: xn_interface_opt failed");
        }
    }
    else
    {
        tm_puts("ppp_do_open_one: xn_interface_info failed");
    }
#endif
}
#endif

/* ********************************************************************   */
void get_tests_to_run(void)
{
    /* NOTE: DNS test is always run on machine 1 only - it is run      */
    /*       against a domain name server but we are not a domain      */
    /*       name server, therefore, it is run against another machine */
    if  ( (machine == 1) || (machine == 3) )
    {
        /* get interactive info on test running and set up info about   */
        /* the test to run into out_buf                                 */
        inquire_tests_to_run(io_buf);
        if ( tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"dns", 
                        tc_strlen((PFCHAR)"dns")) &&
             tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"dhcp", 
                        tc_strlen((PFCHAR)"dhcp")) &&
             (test_to_run[0] != 'y') )
            send_sync(io_buf, TTR_SYNC_MSG_LEN);

    }
    else
    {
        wait_sync(io_buf, TTR_SYNC_MSG_LEN);
        set_tests_to_run(io_buf);
    }
}

/* ********************************************************************   */
void extract_group_range(byte *first_test_in)
{
    first_group = tc_atoi((PFCHAR)first_test_in);
    if (first_test_in[1] == '-')
        last_group = tc_atoi((PFCHAR)(first_test_in+2));
    else if (first_test_in[2] == '-')
        last_group = tc_atoi((PFCHAR)(first_test_in+3));
    else
        last_group = -1;
}

/* ********************************************************************   */
/* interactively inquires info about test to run and sets out_buf         */
/* to values other machine should use to run the mirror test where:       */
/*      out_buf[0]   = machine (2)                                        */
/*      out_buf[1-5] = test to run (ts, tc, etc)                          */
/*      out_buf[6]   = run forever (y or n)                               */
/*      out_buf[7]   = run one test (y or n)                              */
/*      out_buf[8-12] = group number                                      */
/*      out_buf[13-14] = test number                                      */
/* NOTE: sent_int_sync and wait_sync only send 10 bytes so if             */
/*       number of bytes to send changes, need to modify those routines   */
/*       also                                                             */
/*                                                                        */
void inquire_tests_to_run(PFBYTE out_buf) 
{
byte run_forever_in[10];
byte first_test_in[10];
int i;

#if (CONSOLE_DEVICE==CONDEV_TELNET)
    /* this first output to the screen gets lost; this fixes   */
    /* the problem - tbd                                       */
    promptstring((PFCHAR)"Press return ", (PFCHAR)test_to_run);
#endif

    io_buf[0] = '2';   /* machine running on */

    /* clear input string so nothing is left from previous inquiry   */
    for (i=0; i<=4; i++)
        test_to_run[i] = 0;

    /* NOTE: undocumented feature: ts, tc, us, uc, ps and pc also work   */
#if (defined(INCLUDE_DHCP_CLI))
    promptstring((PFCHAR)"Enter test to run: (udp, tcp, raw, ppp, dns, dhcp, rip, all or x=exit) ",
        (PFCHAR)test_to_run);
#else
    promptstring((PFCHAR)"Enter test to run: (udp, tcp, raw, ppp, dns, rip, all or x=exit) ",
        (PFCHAR)test_to_run);
#endif

    /* save test info to send to machine 2   */
    out_buf[1] = test_to_run[0];
    out_buf[2] = test_to_run[1];
    out_buf[3] = test_to_run[2];
    out_buf[4] = test_to_run[3];
    out_buf[5] = test_to_run[4];

    /* if exiting neither machine cares about the response to the   */
    /* rest of the questions so skip them                           */
    /* also dns and dhcp don't care                                 */
    if ( (test_to_run[0] != 'x') &&
         (test_to_run[0] != 'y') &&
         tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"dns", 
                    tc_strlen((PFCHAR)"dns")) &&
         tc_strncmp((PFCHAR)test_to_run, (PFCHAR)"dhcp", 
                    tc_strlen((PFCHAR)"dhcp")) )
    {
        tc_strcpy((PFCHAR)(out_buf+6), "ny0000101");

        if ( (test_to_run[0] == 'i') && (test_to_run[1] == 'h') )
            out_buf[2] = 'r';
        else if ( (test_to_run[0] == 'i') && (test_to_run[1] == 'r') )
            out_buf[2] = 'h';
        else
        {
            /* if not tcp; change tc to ts, ts to tc, uc to us, us to uc,   */
            /*                    ps to pc, pc to ps, rs to rc and rc to rs */
            if ( (test_to_run[0] != 't') || (test_to_run[1] != 'c') ||
                (test_to_run[2] != 'p') )
            {
                if (test_to_run[1] == 'c')      
                    out_buf[2] = 's';       
                else if (test_to_run[1] == 's')
                    out_buf[2] = 'c';       
            }

            promptstring((PFCHAR)"Run forever? (y or n) ", 
                (PFCHAR)run_forever_in);
            if (run_forever_in[0] == 'y')
                run_forever = TRUE;

            /* save test info to send to machine 2   */
            out_buf[6] = run_forever_in[0];

            run_one = FALSE;
            promptstring((PFCHAR)"Run only 1 test? (y or n) ", 
                (PFCHAR)run_forever_in);
            if (run_forever_in[0] == 'y')
                run_one = TRUE;

            if (run_forever || !run_one)
            {
                if ( (test_to_run[0] == 't') || (test_to_run[0] == 'a') )
                {
                    tm_puts( "WARNING: TCP GROUP 4, TEST 3 and TCP GROUP 8, TEST 3 WILL NOT BE RUN");
                    tm_puts( "         RUN THEM INDIVIDUALLY i.e. answer n to run forever and run only one");
                }
            }

            /* save test info to send to machine 2   */
            out_buf[7] = run_forever_in[0];

            promptstring((PFCHAR)"First group to run (1...) ", 
                (PFCHAR)first_test_in);
            extract_group_range(first_test_in);

            /* save test info to send to machine 2   */
            out_buf[8]  = first_test_in[0];
            out_buf[9]  = first_test_in[1];
            out_buf[10] = first_test_in[2];
            out_buf[11] = first_test_in[3];
            out_buf[12] = first_test_in[4];

            promptstring((PFCHAR)"First test to run (1...) ", 
                (PFCHAR)first_test_in);
            first_test = tc_atoi((PFCHAR)first_test_in);

            /* save test info to send to machine 2   */
            out_buf[13] = first_test_in[0];
            out_buf[14] = first_test_in[1];
        }
    }
}

/* ********************************************************************   */
/* set values of test to run from buffer received in sync message         */
/* called by machine 2                                                    */
void set_tests_to_run(PFBYTE in_buf)
{
byte temp_buf[12];

    /* extract which test to run from msg from machine 1   */
    test_to_run[0] = in_buf[1];
    test_to_run[1] = in_buf[2];
    test_to_run[2] = in_buf[3];
    test_to_run[3] = in_buf[4];
    test_to_run[4] = in_buf[5];

    /* extract if should run forever from msg from machine 1   */
    if (in_buf[6] == 'y')
        run_forever = TRUE;

    /* extract if should run only 1 test from msg from machine 1   */
    run_one = FALSE;
    if (in_buf[7] == 'y')
        run_one = TRUE;

    /* extract group number from msg from machine 1   */
    temp_buf[0] = in_buf[8];
    temp_buf[1] = in_buf[9];
    temp_buf[2] = in_buf[10];
    temp_buf[3] = in_buf[11];
    temp_buf[4] = in_buf[12];
    temp_buf[5] = '\n';
    extract_group_range(temp_buf);

    /* extract test number from msg from machine 1   */
    temp_buf[0] = in_buf[13];
    temp_buf[1] = in_buf[14];
    temp_buf[2] = '\n';
    first_test = tc_atoi((char *)temp_buf);
}

/* ********************************************************************   */
/* run server then client for machine 1 - first TCP (if requested) then   */
/* UDP (if requested)                                                     */
void run_all_1(int run_type)
{
#if (DO_REG_TCP && INCLUDE_TCP)
    if (run_type & TCP)
    {
        test_type = TCP_SRV;
        tcsrv_test();

        test_type = TCP_CLI;
        tccli_test();
    }
#endif

#if (DO_REG_UDP && INCLUDE_UDP)
    /* ******   */
    if (run_type & UDP)
    {
        test_type = UDP_SRV;
        udsrv_test();

        test_type = UDP_CLI;
        udcli_test();
    }
#endif

#if (INCLUDE_RIP)
    if (run_type & UDP)
    {
        test_type = RIP_TEST;
        rip_test_1();
/*      rip_test_2();   */
    }
#endif

#if (INCLUDE_RAW && DO_REG_RAW)
    /* ******   */
    if (run_type & RAW)
    {
        test_type = RAW_SRV;
        rwsrv_test();

        test_type = RAW_CLI;
        rwcli_test();
    }
#endif
}

/* ********************************************************************   */
/* run client then server for machine 2 - first TCP (if requested) then   */
/* UDP (if requested)                                                     */
void run_all_2(int run_type)
{
#if (INCLUDE_TCP && DO_REG_TCP)
    if (run_type & TCP)
    {
        test_type = TCP_CLI;
        tccli_test();

        test_type = TCP_SRV;
        tcsrv_test();
    }
#endif

#if (DO_REG_UDP && INCLUDE_UDP)
    /* ******   */
    if (run_type & UDP)
    {
        test_type = UDP_CLI;
        udcli_test();

        test_type = UDP_SRV;
        udsrv_test();
    }
#endif

#if (INCLUDE_RIP)
    if (run_type & UDP)
    {
        test_type = RIP_TEST;
        rip_test_2();
/*      rip_test_1();   */
    }
#endif

#if (INCLUDE_RAW && DO_REG_RAW)
    /* ******   */
    if (run_type & RAW)
    {
        test_type = RAW_CLI;
        rwcli_test();

        test_type = RAW_SRV;
        rwsrv_test();
    }
#endif
}

/* ********************************************************************   */
/* check any tests in group should be run (based upon group number)       */
BOOLEAN run_this_group(void)
{
BOOLEAN res;

    res = FALSE;

    if (run_one)
    {
        if (first_group == group_num)
            res = TRUE;
    }
    else if ( (first_group <= group_num) && 
              ((last_group < 0) || (last_group >= group_num)) )
    {
        res = TRUE;
    }
    return(res);
}

/* ********************************************************************   */
/* check any tests in group should be run (based upon group number)       */
BOOLEAN run_this_one_test(void)
{
BOOLEAN res;

    res = FALSE;

    if (run_one)
    {
        if ( (first_group == group_num) && (first_test == test_num) )
            res = TRUE;
    }
    else if ( (first_group <= group_num) && 
              ((last_group < 0) || (last_group >= group_num)) &&
              (first_test <= test_num) )
    {
        res = TRUE;
    }
    return(res);
}


/* ********************************************************************   */
/* check if current test should be run (based upon group number, test     */
/* number and type of test to run)                                        */
BOOLEAN run_this_test(void)
{
BOOLEAN res;

    res = run_this_one_test();

#if (SUPPORTS_CONSOLE_OUT)
    /* ******   */
    if (res)
    {
        switch (test_type)
        {
#if (INCLUDE_TCP && DO_REG_TCP)
            case TCP_SRV:
            case TCP_CLI:
                switch (group_num)
                {
                    case 1: 
                        tm_puts(  (PFCHAR)&display_tcp_g1[test_num-1][0] );
                        break;
                    case 2: 
                        tm_puts(  (PFCHAR)&display_tcp_g2[test_num-1][0] );
                        break;
                    case 3: 
                        tm_puts(  (PFCHAR)&display_tcp_g3[test_num-1][0] );
                        break;
                    case 4: 
                        tm_puts(  (PFCHAR)&display_tcp_g4[test_num-1][0] );
                        break;
                    case 5: 
                        tm_puts(  (PFCHAR)&display_tcp_g5[test_num-1][0] );
                        break;
                    case 6: 
                        tm_puts(  (PFCHAR)&display_tcp_g6[test_num-1][0] );
                        break;
                    case 7: 
                        tm_puts(  (PFCHAR)&display_tcp_g7[test_num-1][0] );
                        break;
                    case 8: 
                        tm_puts(  (PFCHAR)&display_tcp_g8[test_num-1][0] );
                        break;
                    case 9: 
                        tm_puts(  (PFCHAR)&display_tcp_g9[test_num-1][0] );
                        break;
                }
                break;
#endif

#if (INCLUDE_UDP && DO_REG_UDP)
            case UDP_SRV:
            case UDP_CLI:
                switch (group_num)
                {
                    case 1: 
                        tm_puts(  (PFCHAR)&display_udp_g1[test_num-1][0] );
                        break;
                    case 2: 
                        tm_puts(  (PFCHAR)&display_udp_g2[test_num-1][0] );
                        break;
                    case 3: 
                        tm_puts(  (PFCHAR)&display_udp_g3[test_num-1][0] );
                        break;
                    case 4: 
                        tm_puts(  (PFCHAR)&display_udp_g4[test_num-1][0] );
                        break;
                    case 5: 
                        tm_puts(  (PFCHAR)&display_udp_g5[test_num-1][0] );
                        break;
                    case 6: 
                        tm_puts(  (PFCHAR)&display_udp_g6[test_num-1][0] );
                        break;
                    case 7: 
                        tm_puts(  (PFCHAR)&display_udp_g7[test_num-1][0] );
                        break;
                    case 8: 
                        tm_puts(  (PFCHAR)&display_udp_g8[test_num-1][0] );
                        break;
                }
                break;
#endif

#if (INCLUDE_RAW && DO_REG_RAW)
            case RAW_SRV:
            case RAW_CLI:
                switch (group_num)
                {
                    case 1: 
                        tm_puts(  (PFCHAR)&display_raw_g1[test_num-1][0] );
                        break;
                    case 2: 
                        tm_puts(  (PFCHAR)&display_raw_g2[test_num-1][0] );
                        break;
                    case 3: 
                        tm_puts(  (PFCHAR)&display_raw_g3[test_num-1][0] );
                        break;
                    case 4: 
                        tm_puts(  (PFCHAR)&display_raw_g4[test_num-1][0] );
                        break;
                    case 5: 
                        tm_puts(  (PFCHAR)&display_raw_g5[test_num-1][0] );
                        break;
                    case 6: 
                        tm_puts(  (PFCHAR)&display_raw_g6[test_num-1][0] );
                        break;
                    case 7: 
                        tm_puts(  (PFCHAR)&display_raw_g7[test_num-1][0] );
                        break;
                    case 8: 
                        tm_puts(  (PFCHAR)&display_raw_g8[test_num-1][0] );
                        break;
                    case 9: 
                        tm_puts(  (PFCHAR)&display_raw_g9[test_num-1][0] );
                        break;
                    case 10:    
                        tm_puts(  (PFCHAR)&display_raw_g10[test_num-1][0] );
                        break;
                }
                break;
#endif

#if (defined(INCLUDE_PPP) && DO_REG_PPP)
            case PPP_SRV:
            case PPP_CLI:
                switch (group_num)
                {
                    case 1: 
                        tm_puts(  (PFCHAR)&display_ppp_g1[test_num-1][0] );
                        break;
                    case 2: 
                        tm_puts(  (PFCHAR)&display_ppp_g2[test_num-1][0] );
                        break;
                    case 3: 
                        tm_puts(  (PFCHAR)&display_ppp_g3[test_num-1][0] );
                        break;
                    case 4: 
                        tm_puts(  (PFCHAR)&display_ppp_g4[test_num-1][0] );
                        break;
                    case 5: 
                        tm_puts(  (PFCHAR)&display_ppp_g5[test_num-1][0] );
                        break;
                    case 6: 
                        tm_puts(  (PFCHAR)&display_ppp_g6[test_num-1][0] );
                        break;
                    case 7: 
                        tm_puts(  (PFCHAR)&display_ppp_g7[test_num-1][0] );
                        break;
                    case 8: 
                        tm_puts(  (PFCHAR)&display_ppp_g8[test_num-1][0] );
                        break;
                }
                break;
#endif
#if (INCLUDE_RIP)
            case RIP_TEST:
                switch (group_num)
                {
                    case 1: 
                        tm_puts( (PFCHAR)&display_rip_g1[test_num-1][0] );
                        break;
                    case 2: 
                        tm_puts( (PFCHAR)&display_rip_g2[test_num-1][0] );
                        break;
#if (INCLUDE_RIPV2)
                    case 3: 
                        tm_puts( (PFCHAR)&display_rip_g3[test_num-1][0] );
                        break;
                    case 4: 
                        tm_puts( (PFCHAR)&display_rip_g4[test_num-1][0] );
                        break;
#endif
                }
#endif              /* INCLUDE_RTIP */
                break;
        }
    }
#endif      /* SUPPORTS_CONSOLE_OUT */

    return(res);
}

/* ********************************************************************   */
void display_check_snooper(void)
{
    form_str(display_str, "****** CHECK RESULTS OF THIS TEST WITH SNOOPER ******");
    tm_puts( display_str);
}


/* ********************************************************************   */
/* report error detected - if not expecting an error (exp_errno = 0)      */
/* exit the program                                                       */
/*                                                                        */
/* INPUT:                                                                 */
/*   display_str - contains error msg to be printed                       */

void check_error(void)
{
int act_errno;
byte io_buf[10];

    act_errno = xn_getlasterror();

    /* if not expecting the error, report it   */
    if (!exp_errno)
    {
        promptstring("check_error - ERROR DETECTED: press return to continue",
            (PFCHAR)io_buf);
        DEBUG_ERROR("check_error", PORTS_ALL, 0, 0);

        switch (test_type)
        {
            case 0:
                form_str(display_str2, "ERROR : initialization");
                break;
            case TCP_SRV:
                form_str_int2(display_str2, "ERROR : tcp server - group, test # ", 
                              group_num, test_num);
                break;
            case TCP_CLI:
                form_str_int2(display_str2, "ERROR : tcp client - group, test # ", 
                              group_num, test_num);
                break;
            case UDP_SRV:
                form_str_int2(display_str2, "ERROR : udp server - group, test # ", 
                              group_num, test_num);
                break;
            case UDP_CLI:
                form_str_int2(display_str2, "ERROR : udp client - group, test # ", 
                              group_num, test_num);
                break;
#if (INCLUDE_RAW && DO_REG_RAW)
            case RAW_SRV:
                form_str_int2(display_str2, "ERROR : raw server - group, test # ", 
                              group_num, test_num);
                break;
            case RAW_CLI:
                form_str_int2(display_str2, "ERROR : raw client - group, test # ", 
                              group_num, test_num);
                break;
#endif
#if (defined(INCLUDE_PPP))
            case PPP_SRV:
                form_str_int2(display_str2, "ERROR : ppp server - group, test # ", 
                              group_num, test_num);
                tm_puts( display_str2);
                form_str_int(display_str2,  "         open type = ", ppp_open_type);
                break;
            case PPP_CLI:
                form_str_int2(display_str2, "ERROR : ppp client - group, test # ", 
                              group_num, test_num);
                tm_puts( display_str2);
                form_str_int(display_str2,  "        open type = ", ppp_open_type);
                break;
#endif
#if (INCLUDE_RIP || INCLUDE_RIPV2)
            case RIP_TEST:
                form_str_int2(display_str2, "ERROR : RIP - group, test # ", 
                              group_num, test_num);
                break;
#endif
            default:
                form_str(display_str2, "ERROR : check_error() - illegal test_type");
                break;
        }

        tm_puts( display_str2);

        /* ******                                                        */
        /* call routine which can set a break point at before error exit */
#if (CONSOLE_DEVICE==CONDEV_ST20)
		debugbreak();
#else
		break_error();
#endif
        /* ******                                       */
        /* clean up interface and exit                  */
        /* display string caller passed to this routine */
        tm_puts( display_str);

        /* display errno   */
        form_str_int2(display_str, "act errno, exp errno = ", 
                      act_errno, exp_errno);
        tm_puts( display_str);
        tm_cputs( "ACTUAL ERRNO = ");
        tm_puts( xn_geterror_string(act_errno));
        tm_cputs( "EXP ERRNO = ");
        tm_puts( xn_geterror_string(exp_errno));

        /* before exiting, ensure that no function left tcp or    */
        /* udp sem claimed                                        */
        check_sems();

#if (defined(INCLUDE_PPP) && INCLUDE_TRK_PPP)
        promptstring("check_error - ERROR DETECTED: press return to continue",
            (PFCHAR)io_buf);
        display_track_ppp_info();
#endif

        tm_puts( "close interface and exit");
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }

    /* ******************************************************   */
    /* error was expected: check if errno is correct            */
    else
    {
        if (act_errno != exp_errno)
        {
            form_str_int2(display_str, "ERROR: act <> exp errno; act,exp = ", 
                act_errno, exp_errno);
            tm_puts( display_str);
            tm_puts( "ACTUAL ERRNO = ");
            tm_puts( xn_geterror_string(act_errno));
            tm_puts( "EXP ERRNO = ");
            tm_puts( xn_geterror_string(exp_errno));

            /* ensure that no function left tcp or udp sem claimed   */
            check_sems();

            tm_puts( "close interface and exit");
            promptstring("Press Enter to continue or x to exit: ", 
                (PFCHAR)io_buf);
            if (io_buf[0] == 'x')
                do_exit();
        }

        /* ensure that no function left tcp or udp sem claimed   */
        /* check_sems();                                         */
    }
}

/* used to set break point on error - the following data should be examined:      */
/*      display_str  - contains message as to type of error detected              */
/*      display_str2 - contains message as to which test failed                   */
/*      exp_errno    - contains of expected ERRNO value (0 if not ERRNO expected) */
/*      act_errno    - contains actual value of ERRNO                             */
void break_error(void)
{
}

/* display pass or failure for a test   */
void display_test_res(BOOLEAN test_passed)
{
    if (test_passed)
    {
        switch (test_type)
        {
            case TCP_SRV:
                form_str(display_str, "tcp server:           test **passed**: "); 
/*              form_str_int2(display_str, "ts: group,test **passed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case TCP_CLI:
                form_str(display_str, "tcp client:           test **passed**: "); 
/*              form_str_int2(display_str, "tc: group,test **passed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case UDP_SRV:
                form_str(display_str, "udp server:           test **passed**: "); 
/*              form_str_int2(display_str, "us: group,test **passed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case UDP_CLI:
                form_str(display_str, "udp client:           test **passed**: "); 
/*              form_str_int2(display_str, "uc: group,test **passed**: ",    */
/*                  group_num, test_num);                                    */
                break;
#if (INCLUDE_RAW && DO_REG_RAW)
            case RAW_SRV:
                form_str(display_str, "raw server:           test **passed**: "); 
/*              form_str_int2(display_str, "rs: group,test **passed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case RAW_CLI:
                form_str(display_str, "raw client:           test **passed**: "); 
/*              form_str_int2(display_str, "rc: group,test **passed**: ",    */
/*                  group_num, test_num);                                    */
                break;
#endif
            case PPP_SRV:
                form_str(display_str, "ppp server:           test **passed**: "); 
/*              form_str_int2(display_str, "ppp s: group,test **passed**: ",    */
/*                  group_num, test_num);                                       */
                break;
            case PPP_CLI:
                form_str(display_str, "ppp client:           test **passed**: "); 
/*              form_str_int2(display_str, "ppp c: group,test **passed**: ",    */
/*                  group_num, test_num);                                       */
                break;
            case RIP_TEST:
                form_str(display_str, "rip:                  test **passed**: "); 
                break;
            default:
                form_str_int(display_str, "ERROR : display_test_res() - illegal test_type",
                    test_type);
                break;
        }
        tm_puts( display_str);
        DEBUG_LOG(display_str, LEVEL_2, NOVAR, 0, 0);
    }

    /* ******   */
    else
    {
        switch (test_type)
        {
            case TCP_SRV:
                form_str(display_str, "tcp server:           test **failed**: "); 
/*              form_str_int2(display_str, "ts: group,test **failed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case TCP_CLI:
                form_str(display_str, "tcp client:           test **failed**: "); 
/*              form_str_int2(display_str, "tc: group,test **failed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case UDP_SRV:
                form_str(display_str, "udp server:           test **failed**: "); 
/*              form_str_int2(display_str, "us: group,test **failed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case UDP_CLI:
                form_str(display_str, "udp client:           test **failed**: "); 
/*              form_str_int2(display_str, "uc: group,test **failed**: ",    */
/*                  group_num, test_num);                                    */
#if (INCLUDE_RAW && DO_REG_RAW)
            case RAW_SRV:
                form_str(display_str, "raw server:           test **failed**: "); 
/*              form_str_int2(display_str, "rs: group,test **failed**: ",    */
/*                  group_num, test_num);                                    */
                break;
            case RAW_CLI:
                form_str(display_str, "raw client:           test **failed**: "); 
/*              form_str_int2(display_str, "rc: group,test **failed**: ",    */
/*                  group_num, test_num);                                    */
#endif
                break;
            default:
                form_str(display_str, "ERROR : display_test_res() - illegal test_type");
                break;
        }
        exp_errno = 0;   /* force check_error to end test */
        check_error();   
        tm_puts( " ");
    }
}

void tcd_error(int tasknumber, char *str)
{
    ARGSUSED_INT(tasknumber);
    form_str(display_str, (PFCHAR)str);
    check_error();
}

/* ********************************************************************   */
void do_exit(void)
{
#if (INCLUDE_TCP && SYNC_WITH_TCP)
    if (machine == 1)
        xn_wait_tcp_output(2);      /* wait 2 secs for output queue to empty */
    xn_abort(gt_sync_sock, TRUE);
#endif
#ifndef _UCOS
    ks_splx();  /* Disable and  push interrupts */
#endif
    close_interface();
    aos_exit();
}

/* called before exiting program   */
void close_interface(void)
{
    app_interface_close();
    ppp_est = FALSE;
/*  check_rt_empty();   */
}

#if (defined(INCLUDE_PPP))
void close_ppp(void)
{
    /* sets options back to default                                  */
    /* NOTE: do this before close to ensure it completes before next */
    /*       lcp open is done by remote host                         */
    xn_ppp_init(interface_no, FALSE);   
/*  xn_ppp_close(interface_no, TRUE);   */
    xn_ppp_close(interface_no, FALSE);
    ppp_est = FALSE;
}
#endif

/* ********************************************************************   */
/* send sync msg - value sent is based upon group and test number         */
void send_gt_sync(void)
{
int n_sent;
int gn_save;
int tn_save;
struct sockaddr_in sin;
int sin_len;

#if (NT)
    return;
#endif

    gn_save = group_num;
    tn_save = test_num;
    group_num = 100;
    test_num = 101;

    sync_byte = (byte)(gn_save * 16 + tn_save);
    set_data(io_buf, 1, &sync_byte);

    sin_len = sizeof(sin);
/*  tc_mv4((PFBYTE)&sin.sin_addr, orig_ip, 4);     */
    tc_mv4((PFBYTE)&sin.sin_addr, his_ip_address, 4);   
            /* NOTE: PPP could has different addresses due to pool test   */
    sin.sin_port = hs2net(SYNC_GT_PORT);
/*DEBUG_ERROR("send_gt_sync", NOVAR, 0, 0);   */
    n_sent = sendto(gt_sync_sock, (PFCCHAR)io_buf, 1, 0,
                    (PSOCKADDR)&sin, sin_len);
    if (n_sent != 1)
    {
        form_str_int(display_str, "send_gt_sync - sync send failed - n_sent = ", n_sent);
        check_error();
    }
/*DEBUG_ERROR("send_gt_sync done", NOVAR, 0, 0);   */

    group_num = gn_save;
    test_num = tn_save;

}

/* wait sync msg - value sent is based upon group and test number   */
void wait_gt_sync(void)
{
int n_received;
int gn_save;
int tn_save;
struct sockaddr_in sin;
int sin_len;

#if (NT)
    return;
#endif

    gn_save = group_num;
    tn_save = test_num;
    group_num = 100;
    test_num = 101;

    if (!do_reg2_read_select(gt_sync_sock))
    {
    PUDPPORT pu;
    PIFACE   pi;
        pu = (PUDPPORT)sock_to_port(gt_sync_sock);
#if (INCLUDE_UDP)
        DEBUG_ERROR("tmo: udp avail = ", EBS_INT1, os_udp_pkt_avail(pu), 0);
#endif
        pi = tc_ino2_iface(0, DONT_SET_ERRNO);
        /*  DEBUG_ERROR("tmo: ip avail = ", EBS_INT1, os_ip_pkt_avail(pi), 0);   */
#        if (INCLUDE_TRK_PKTS)
            track_sem_info();
#        endif
#        if (INCLUDE_IGMP_V2)
            if (mcast_test == 5)
            {
                /* must reset from previous tests which were for IGMP_V1 querier   */
                /* under normal conditions they would reset themselves             */
                pi->mcast.mcast_querier = IGMP_V2; /*this query is IGMP_V2 style */
                pi->mcast.router1_present_tmr =  0; 
            }
#        endif
    }

    /* Get data   */
    sin_len = sizeof(sin);
    n_received = recvfrom(gt_sync_sock, (PFCHAR)io_buf, 1, 0, (PSOCKADDR)&sin, 
                          (PFINT)&sin_len);
    if (n_received != 1)
    {
        form_str_int(display_str, "wait_gt_sync - sync recvd bytes = ", 
            n_received);
        check_error();
        return;
    }

    /* check data against expected values   */
    sync_byte = (byte)(gn_save * 16 + tn_save);
    if (!verify_data(io_buf, &sync_byte, n_received, 0))
    {
        form_str(display_str, "sync verify data failed");
        check_error();
        return;
    }

    group_num = gn_save;
    test_num = tn_save;

}

/* send sync msg - send information on tests to run (i.e. responses   */
/*                 to queries to user on machine 1)                   */
/* this routine is call by machine 1                                  */
void send_sync(PFBYTE out_buf, int num_to_send)
{
int n_sent;
int gn_save;
int tn_save;
struct sockaddr_in sin;
int sin_len;

#if (NT)
    return;
#endif

    gn_save = group_num;
    tn_save = test_num;
    group_num = 100;
    test_num = 100;

    sin_len = sizeof(sin);
    /* tc_mv4((PFBYTE)&sin.sin_addr, his_ip_address, 4);       */
    tc_mv4((PFBYTE)&sin.sin_addr, orig_ip, 4);  
                /* NOTE: PPP could has different addresses due to pool test   */
    sin.sin_port = hs2net(SYNC_GT_PORT);
    n_sent = sendto(gt_sync_sock, (PFCCHAR)out_buf, num_to_send, 0,
                    (PSOCKADDR)&sin, sin_len);

    /* n_sent = send(gt_sync_sock, (PFCCHAR)out_buf, num_to_send, 0);   */
    if (n_sent != num_to_send)
    {
        form_str_int(display_str, "send_sync - sync send failed - n_sent = ", n_sent);
        check_error();
    }
    group_num = gn_save;
    test_num = tn_save;
}

/* wait sync msg - receive information on tests to run (i.e. responses   */
/*                 to queries to user on machine 1)                      */
/* this routine is call by machine 2                                     */
void wait_sync(PFBYTE in_buf, int num_to_rcv)
{
int n_received;
int gn_save;
int tn_save;
struct sockaddr_in sin;
int sin_len;

#if (NT)
    return;
#endif

    gn_save = group_num;
    tn_save = test_num;
    group_num = 100;
    test_num = 100;

    /* Get data   */
    sin_len = sizeof(sin);
    n_received = recvfrom(gt_sync_sock, (PFCHAR)in_buf, num_to_rcv, 0, 
                          (PSOCKADDR)&sin, (PFINT)&sin_len);
    if (n_received != num_to_rcv)
    {
        form_str_int2(display_str, "wait_sync - sync recvd bytes,exp = ", 
            n_received, num_to_rcv);
        check_error();
        return;
    }
    in_buf[num_to_rcv] = '\0';

    group_num = gn_save;
    test_num = tn_save;

}

void sync_send_wait(void)
{
    /* signal client receive is done so it can abort; this is done   */
    /* to avoid client aborting connection before server has sent    */
    /* it all its updated window sizes                               */
    send_gt_sync(); 

    /* wait for client to be done so it can abort; this is done   */
    /* to avoid server aborting connection before client has      */
    /* received its ack (delayed ack)                             */
    wait_gt_sync(); 
}

void sync_wait_send(void)
{
    /* wait until server signals its receives are done; this is done   */
    /* to avoid client aborting connection before server has sent      */
    /* it all its updated window sizes                                 */
    wait_gt_sync(); 

    /* tell server client is done so it can abort; this is done   */
    /* to avoid server aborting connection before client has      */
    /* received its ack (delayed ack)                             */
    send_gt_sync(); 
}

/* machine 1 - query user for test to run and send test sync to machine 2   */
/* machine 2 - wait for sync with value of test to run from machine 1       */
/* used for tests which need to exit one machine in order to run            */
/*                                                                          */
/* Returns run_test[0] = 'y' if test should be run or                       */
/*         run_test[0] = 'n' if test should not be run]                     */
/*                                                                          */
void sync_if_end_test(PFBYTE run_test)
{
int gn_save;
int tn_save;

    if (run_forever || !run_one)
    {
        run_test[0] = 'n';  /* run forever never runs test 1 */
        return;
    }

    gn_save = group_num;
    tn_save = test_num;
    group_num = 100;
    test_num = 102;

    if (machine == 1)
    {
        tm_puts( "NOTE: RUNNING NEXT TEST WILL END REGRESSION TEST");
        promptstring((PFCHAR)"Run next test (y or n)? ", (PFCHAR)   run_test);
        send_sync(run_test, 1);
    }
    else
        wait_sync(run_test, 1);

    group_num = gn_save;
    test_num = tn_save;
}

/* sender   - sends run_test[0] which is 'y' or 'n'                              */
/* receiver - wait for sync with value 'y' or 'n'; result written to run_test[0] */
/* used for a multicast test                                                     */
/*                                                                               */
/* Returns if receiver: run_test[0] = 'y' if test should be run or               */
/*                      run_test[0] = 'n' if test should not be run              */
/*         if sender:   nothing                                                  */
/*                                                                               */
void sync_if_run_test(PFBYTE run_test, BOOLEAN sender)
{
int gn_save;
int tn_save;

    gn_save = group_num;
    tn_save = test_num;
    group_num = 100;
    test_num = 103;

    if (sender)
    {
        send_sync(run_test, 1);
    }
    else
        wait_sync(run_test, 1);

    group_num = gn_save;
    test_num = tn_save;
}

/* *****************************************************************   */
int max_len(int socket_no, int bytes_per_recv)
{
int ret_val;

    ret_val = xn_pkt_data_max(socket_no, his_ip_address);
    if (ret_val == 0)
    {
        form_str(display_str, "xn_pkt_data_max returned 0");
        check_error();
    }

    /* -(8+3+1) for IP option where -8 for IP addresses, 3 for option   */
    /* header and 1 for padding                                         */
    if (bytes_per_recv == MAX_LEN_OPTION) 
        ret_val = ret_val - (NUM_ROUTES*IP_ALEN+3+1);

    return(ret_val);
}

#if (DO_REG_TCP || DO_REG_PPP)
#if (INCLUDE_TCP)
/* *****************************************************************   */
/* TCP bind, listen and accept routine                                 */
/* *****************************************************************   */
int tcp_sbla(word my_port_no, int ip, PFINT sport, PSOCKADDR_IN psin, 
             PFINT psin_len, int options)
{
int mport;
unsigned long arg;
int option;

    /* ******   */
    mport =  socket(AF_INET, SOCK_STREAM, 0);
    if (mport < 0)
    {
        form_str(display_str, "Couldn\'t Allocate a TCP Socket");
        check_error();
        return(mport);
    }
    
    /* ******   */
    if (options & DO_NO_COPY)
    {
        /* set socket option for TCP NO COPY mode -                         */
        /* NOTE: always needs to be done for TCP PKT and needs to be done   */
        /*       for TCP socket which will do recv() or recvfrom() if want  */
        /*       no copy mode                                               */
        /* NOTE: never done for UDP                                         */
        set_no_copy(mport);
    }

#if (INCLUDE_TCP_TIMESTAMP)
    if (options & DO_TCP_TIMESTAMP)
    {
        option = 1;     /* turn it on */
        if ( setsockopt(mport, SOL_SOCKET, SO_TCP_TIMESTAMP, (PFCCHAR)&option, 
                        sizeof(int)) )
            tm_puts( "TCREG: setsockopt failed: TIMESTAMP option");
    }
#else
    if (options & DO_TCP_TIMESTAMP)
        tm_puts( "TCREG: TCP TIMESTAMP option turned off");
#endif

    /* ******                                     */
    /* Bind it to socket # my_port_no, ip address */
    psin->sin_family = AF_INET;
    psin->sin_port = hs2net(my_port_no);
    if (ip == WILD_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, (PFBYTE)zero_ip_address, 4);
    }
    else if (ip == MY_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, my_ip_address, 4);
    }
    else if (ip == BAD_IP)   /* bad ip address but does not need gw */
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, bad_ip_address, 4);
    }

    if (bind(mport, (PSOCKADDR)psin, sizeof(*psin)) < 0)
    {
        form_str(display_str, "Bind Failed");
        check_error();
        return(mport);
    }

    /* test getsockname()   */
    if (ip == MY_IP)
    {
        test_getsockname(mport, my_port_no, ip);
    }

    /* ******   */
    if (listen(mport, 2) == -1)   /* 2 slave ports */
    {
        form_str(display_str, "Listen Failed");
        check_error();
        return(mport);
    }

    /* ******                                                           */
    /* let TCP client know it can do a connect (i.e. listen needs to be */
    /* done first);                                                     */
    /* NOTE: if setting up sync socket, don't send sync packet to it    */
    if (my_port_no != SYNC_GT_PORT)
        send_gt_sync();

    /* ******   */
    if (options & DO_SELECT)
    {
        /* turn blocking off so accept will return an error if port not   */
        /* ready to accept                                                */
        arg = 1;   /* enable non-blocking mode */
        if (ioctlsocket(mport, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
        {
            form_str(display_str, "ioctlsocket Failed");
            check_error();
            return(mport);
        }

        do_reg_read_select(mport);   /* wait for connection to be available */
    }

    /* ******   */
    *psin_len = sizeof(*psin);
    if ( (*sport = accept(mport, (PSOCKADDR)psin, psin_len)) < 0)
    {
        form_str(display_str, "Accept Failed");
        check_error();
        return(mport);
    }

    /* test getsockname()   */
    test_getsockname(*sport, my_port_no, ip);

    return(mport);
}
#endif  /* INCLUDE_TCP */
#endif  /* DO_REG_TCP */

#if (DO_REG_TCP || DO_REG_PPP)
/* *****************************************************************   */
/* TCP receive routine                                                 */
/* *****************************************************************   */
void tcp_r(int socket_no, PSOCKADDR_IN psin, PFINT psin_len, 
           byte exp_data, int io_type, int num_recvs, 
           int bytes_per_recv)
{
int  data_size;
byte edata;

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (bytes_per_recv == MAX_LEN) ||
         (bytes_per_recv == MAX_LEN_OPTION) ) 
    {
        data_size = max_len(socket_no, bytes_per_recv);
    }
    else
        data_size = bytes_per_recv;

    edata = exp_data;

    tcp_udp_r(socket_no, psin, psin_len, &edata, io_type, num_recvs, 
              data_size, 0, 0);
}

#if (INCLUDE_PKT_API)
void ts_pkt_r(int socket_no, byte exp_data, int io_type, int len)
{
DCU msg;
byte host_ip[4];
int host_port;
int data_size;
int i;

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (len == MAX_LEN) ||
         (len == MAX_LEN_OPTION) ) 
    {
        data_size = max_len(socket_no, len);
    }
    else
        data_size = len;

    for (i=0; i < NUM_LOOPS; i++)
    {
        if (io_type & RCV)
            msg = xn_pkt_recv(socket_no, pkt_wait_cnt);
        else if (io_type & RCVF)
        {
            msg = xn_pkt_recv_from(socket_no, (PFBYTE)host_ip, 
                              (PFINT)&host_port, pkt_wait_cnt);
        }
        else 
        {
            form_str_int(display_str, "ts_pkt_r - illegal io_type = ", 
                         io_type);
            check_error();
            return;
         }

        /* ******   */
        if (!msg)
        {
            form_str_int(display_str, "xn_pkt_recv/xn_pkt_recv_from failed - no msg: loop cnt = ", i);
            check_error();
            return;
         }

        if (xn_pkt_data_size(msg, FALSE) != data_size)
        {
            form_str_int(display_str, "xn_pkt_recv failed - loop cnt = ", 
                i);
            tm_puts( display_str);
            form_str_int2(display_str, "                   - msg data size, exp data size = ", 
                xn_pkt_data_size(msg, FALSE), data_size);
            os_free_packet(msg);
            check_error();
            return;
        }

        /* ******   */
        verify_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, INPUT_PKT), 
                    &exp_data, data_size, i);

        os_free_packet(msg);
    }
}
#endif


/* *****************************************************************   */
/* TCP send routine                                                    */
/* *****************************************************************   */
void tcp_s(int socket_no, PSOCKADDR_IN psin, PFINT psin_len,
           byte out_data, int io_type, int num_sends,
           int bytes_per_send)
{
int  data_size;
byte odata;

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (bytes_per_send == MAX_LEN) ||
         (bytes_per_send == MAX_LEN_OPTION) ) 
    {
        data_size = max_len(socket_no, bytes_per_send);
    }
    else
        data_size = bytes_per_send;

    odata = out_data;
    tcp_udp_s(socket_no, psin, psin_len, &odata, io_type, num_sends, data_size);
}

#if (INCLUDE_PKT_API)
void tc_pkt_s(int socket_no, byte out_data, word his_port, int his_ip, 
              int io_type, int num_sends, int len)
{
DCU    msg;
int    data_size;
int    i;
PFBYTE ip_addr;

    /* How much space is available for user data. in udp packets.    */
    /* Note: This is done outside the loop since is is fixed.        */
    /* tbd is his_ip_address really right?                   */
    if ( (len == MAX_LEN) ||
         (len == MAX_LEN_OPTION) ) 
        data_size = max_len(socket_no, len);
    else
        data_size = len;

    for (i=0; i < num_sends; i++)
    {
        msg = xn_pkt_alloc(CFG_ETHERSIZE);
        if (!msg)
        {
            form_str_int(display_str, "Can\'t allocate a packet - loop count =", i);
            check_error();
            return;
        }

        /* fill data area of pkt with data   */
        set_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, OUTPUT_PKT), data_size, 
                 &out_data);

        /* ******         */
        /* Send it across */
        if (io_type & SND)
        {
            if (xn_pkt_send(socket_no, msg, data_size, pkt_wait_cnt))
            {
                os_free_packet(msg);
                form_str_int(display_str, "xn_pkt_send() failed - loop count = ", i);
                check_error();
                return;
            }
        }
        else if (io_type & SNDTO) 
        {
            ip_addr = test_set_ip(his_ip);
            if (xn_pkt_send_to(socket_no, msg, data_size, ip_addr, 
                                hs2net(his_port), pkt_wait_cnt))
            {
                os_free_packet(msg);
                form_str(display_str, "xn_pkt_send() failed");
                check_error();
                return;
            }
        }
        else if (!(io_type & NOSND) )
        {
            os_free_packet(msg);
            form_str_int(display_str, "tc_pkt_s - illegal io_type = ", 
                         io_type);
            check_error();
            return;
        }
    }
}
#endif  /* INCLUDE_PKT_API */
#endif  /* DO_REG_TCP */

/* *****************************************************************   */
/* SET IP ADDRESS routines                                             */
/* *****************************************************************   */
void set_sin_ip(PSOCKADDR_IN  psin, int ip)
{
byte temp_ip[4];
int  i;

    if (ip == MY_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, my_ip_address, 4);
    }
    else if (ip == HIS_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, his_ip_address, 4);
    }
    else if (ip == BROADCAST_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, bc_ip_address, 4);
    }
    else if (ip == NET_BROADCAST_IP)
    {
        /* generate net broadcast address, for example: 205.161.8.ff   */
        /* in loop, mask ff.ff.ff.00 goes to 00.00.00.ff               */
        tc_movebytes(temp_ip, his_ip_address, 4);
        for (i=0; i <= 3; i++)
            temp_ip[i] =  (byte)(temp_ip[i] | ~(ip_mask_address[i]));
        tc_movebytes((PFBYTE)&psin->sin_addr, temp_ip, 4);

    }
    else if (ip == WILD_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, zero_ip_address, 4);
    }
    else if (ip == BAD_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, bad_ip_address, 4);
    }
    else if (ip == MC1_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, mc1_ip_address, 4);
    }
    else if (ip == MC2_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, mc2_ip_address, 4);
    }
    else if (ip == MC3_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, mc3_ip_address, 4);
    }
    else if (ip == MC4_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, mc4_ip_address, 4);
    }
    else if (ip == MC_BAD_IP)
    {
        tc_movebytes((PFBYTE)&psin->sin_addr, mc_bad_ip_address, 4);
    }
}

PFBYTE test_set_ip(int ip)
{
PFBYTE ip_addr;

    if (ip == MY_IP)
    {
        ip_addr = my_ip_address;
    }
    else if (ip == HIS_IP)
    {
        ip_addr = his_ip_address;
    }
    else if (ip == BROADCAST_IP)
    {
        ip_addr = bc_ip_address;
    }
    else if (ip == WILD_IP)
    {
        ip_addr = zero_ip_address;
    }
    else if (ip == BAD_IP)
    {
        ip_addr = bad_ip_address;
    }
    else if (ip == MC1_IP)
    {
        ip_addr = mc1_ip_address;
    }
    else if (ip == MC2_IP)
    {
        ip_addr = mc2_ip_address;
    }
    else if (ip == MC3_IP)
    {
        ip_addr = mc3_ip_address;
    }
    else if (ip == MC4_IP)
    {
        ip_addr = mc4_ip_address;
    }
    else if (ip == MC_BAD_IP)
    {
        ip_addr = mc_bad_ip_address;
    }
    else
    {
        tm_puts( "TCREG:test_set_ip - invalid parameter");
        ip_addr = zero_ip_address;
    }

    return(ip_addr);
}


/* *****************************************************************   */
/* TCP and UDP - socket, bind and connect routine                      */
/* *****************************************************************   */
int tcp_udp_sbc(int type, word my_port_no, int my_ip, 
                word his_port_no, int his_ip, int options)
{
int socket_no;
struct sockaddr_in sin;
int option;
unsigned long arg;
#if (INCLUDE_IP_OPTIONS)
ROUTE_INFO route_info;
byte route_address[IP_ALEN*MAX_ROUTES];
#endif

    /* ******            */
    /* Allocate a socket */
    if (type == SOCK_RAW)
    {
        if ( (socket_no = socket(AF_INET, type, 12)) < 0 )  /* tbd */
        {
            form_str(display_str, "Can\'t Allocate RAW Socket");
            check_error();
            return(socket_no);
        }
    }
    else
    {
        if ( (socket_no = socket(AF_INET, type, 0)) < 0 )
        {
            form_str(display_str, "Can\'t Allocate Socket");
            check_error();
            return(socket_no);
        }
    }
    
    /* ******   */
    if (options & DO_NO_COPY)
    {
        /* set socket option for TCP NO COPY mode -                         */
        /* NOTE: always needs to be done for TCP PKT and needs to be done   */
        /*       for TCP socket which will do recv() or recvfrom() if want  */
        /*       no copy mode                                               */
        /* NOTE: never done for UDP                                         */
        set_no_copy(socket_no);
    }

    /* ******   */
    if (options & DO_REUSESOCK)
    {
        /* let socket be reused if in TWAIT state and run out of sockets   */
        option = 1;     
        if ( setsockopt(socket_no, SOL_SOCKET, SO_REUSESOCK, (PFCCHAR)&option, 
                        sizeof(int)) )
        {
            tm_puts( "setsockopt failed - REUSESOCK");
        }
    }

    /* ******   */
    if (options & DO_REUSEADDR)
    {
        /* let address be reused (i.e. for bind)   */
        option = 1;     
        if ( setsockopt(socket_no, SOL_SOCKET, SO_REUSEADDR, (PFCCHAR)&option, 
                        sizeof(int)) )
        {
            tm_puts( "setsockopt failed - REUSEADDR");
        }
    }

    /* ******                                                     */
    /* NOTE: default is enabled so don't probably don't need this */
    if (options & DO_MCAST_LOOP)
    {
        option = 1;     
        if ( setsockopt(socket_no, IPPROTO_IP, IP_MULTICAST_LOOP, 
                        (PFCCHAR)&option, sizeof(int)) )
        {
            tm_puts( "setsockopt failed - MCAST LOOP");
        }
    }

    /* ******                   */
    /* NOTE: default is enabled */
    if (options & NO_MCAST_LOOP)
    {
        option = 0;     /* disable */
        if ( setsockopt(socket_no, IPPROTO_IP, IP_MULTICAST_LOOP, 
                        (PFCCHAR)&option, sizeof(int)) )
        {
            tm_puts( "setsockopt failed - MCAST LOOP");
        }
    }

    /* ******   */
#if (INCLUDE_IP_OPTIONS)
    if (options & DO_RECORD_ROUTE_OPTION)
    {
        route_info.route_addresses = route_address;
        route_info.route_len = NUM_ROUTES*IP_ALEN;
        if (xn_ip_set_option(socket_no, SO_RECORD_ROUTE_OPTION, 
                             (PFCCHAR)&route_info,
                             sizeof(ROUTE_INFO)))
            tm_puts( "TCREG: xn_ip_set_option failed: SO_RECORD_ROUTE_OPTION");
    }
#else
    if (options & DO_RECORD_ROUTE_OPTION)
        tm_puts( "TCREG: IP options turned off");
#endif

#if (INCLUDE_IP_OPTIONS)
    if (options & DO_LOOSE_ROUTE_OPTION)
    {
        route_info.route_addresses = route_address;
        route_info.route_len = NUM_ROUTES*IP_ALEN;
        if (xn_ip_set_option(socket_no, SO_LOOSE_ROUTE_OPTION, 
                             (PFCCHAR)&route_info,
                             sizeof(ROUTE_INFO)))
            tm_puts( "TCREG: xn_ip_set_option failed: SO_LOOSE_ROUTE_OPTION");
    }
#else
    if (options & DO_LOOSE_ROUTE_OPTION)
        tm_puts( "TCREG: IP options turned off");
#endif

#if (INCLUDE_IP_OPTIONS)
    if (options & DO_TIMESTAMP_OPTION)
    {
        route_info.route_addresses = route_address;
        route_info.route_len = NUM_ROUTES*IP_ALEN;
        if (xn_ip_set_option(socket_no, SO_TIMESTAMP_OPTION, 
                             (PFCCHAR)&route_info,
                             sizeof(ROUTE_INFO)))
            tm_puts( "TCREG: xn_ip_set_option failed: SO_TIMESTAMP_OPTION");
    }
#else
    if (options & DO_TIMESTAMP_OPTION)
        tm_puts( "TCREG: IP options turned off");
#endif

#if (INCLUDE_IP_OPTIONS)
    if (options & DO_STRICT_ROUTE_OPTION)
    {
        route_info.route_addresses = route_address;
        route_info.route_len = NUM_ROUTES*IP_ALEN;
        if (xn_ip_set_option(socket_no, SO_STRICT_ROUTE_OPTION, 
                             (PFCCHAR)&route_info,
                             sizeof(ROUTE_INFO)))
            tm_puts( "TCREG: xn_ip_set_option failed: SO_STRICT_ROUTE_OPTION");
    }
#else
    if (options & DO_STRICT_ROUTE_OPTION)
        tm_puts( "TCREG: IP options turned off");
#endif

    /* ******                           */
    /* Bind it if port number passed in */
    if (my_port_no != 0)
    {
        sin.sin_family = AF_INET;
        set_sin_ip((PSOCKADDR_IN )&sin, my_ip);
        sin.sin_port = hs2net(my_port_no);
        if (bind(socket_no, (PSOCKADDR)&sin, sizeof(sin)) < 0)
        {
            form_str(display_str, "Bind Failed");
            check_error();
            return(socket_no);
        }
    }

    /* ******                           */
    /* connect if port number passed in */
    if (his_port_no != 0)
    {
        /* if TCP, wait for TCP server to finish listen before doing connect   */
        /* NOTE: if setting up SYNC socket, don't wait for sync from remote    */
        if ( (type == SOCK_STREAM) && (his_port_no != SYNC_GT_PORT))
            wait_gt_sync();

        /* ******   */
        if (options & DO_SELECT_CONNECT)
        {
            /* turn blocking off so connect will not block   */
            arg = 1;   /* enable non-blocking mode */
            if (ioctlsocket(socket_no, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
            {
                form_str(display_str, "ioctlsocket Failed");
                check_error();
                return(socket_no);
            }
        }

        /* ******   */
        sin.sin_family = AF_INET;
        set_sin_ip((PSOCKADDR_IN )&sin, his_ip);
        sin.sin_port = hs2net(his_port_no);
        if (connect(socket_no, (PSOCKADDR)&sin, sizeof(sin)) < 0)
        {
            if (options & DO_SELECT_CONNECT)
            {
                if ( (xn_getlasterror() != EWOULDBLOCK) &&      /* WINSOCK */
                     (xn_getlasterror() != EINPROGRESS) )       /* BSD */
                {
                    exp_errno = EINPROGRESS;
                    form_str(display_str, "Connect Failed");
                    check_error();
                    exp_errno = 0;
                    return(socket_no);
                }
            }
            else
            {
                form_str(display_str, "Connect Failed");
                check_error();
                return(socket_no);
            }
        }

        /* ******   */
        if (options & DO_SELECT_CONNECT)
        {
            do_reg_write_select(socket_no);   /* wait for connection to be available */

            /* turn blocking back on for reads   */
            arg = 0;   
            if (ioctlsocket(socket_no, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
            {
                form_str(display_str, "ioctlsocket Failed");
                check_error();
                return(socket_no);
            }
        }
        if (options & DO_SELECT)
        {
            /* turn blocking off so send will not block   */
            arg = 1;   /* enable non-blocking mode */
            if (ioctlsocket(socket_no, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
            {
                form_str(display_str, "ioctlsocket Failed");
                check_error();
                return(socket_no);
            }
        }
    }

    /* must be bound or connected for getsockname to work;                  */
    /* NOTE: UDP might not be bound or connect if using recvfrom and sendto */
    if (((my_port_no != 0) && my_ip != WILD_IP) || 
        (his_port_no != 0))
    {
        test_getsockname(socket_no, my_port_no, my_ip);
    }

    return(socket_no);
}

/* *****************************************************************   */
/* GENERAL TCP/UDP receive routine                                     */
/* *****************************************************************   */
void tcp_udp_r(int socket_no, PSOCKADDR_IN psin, PFINT psin_len, 
           byte *exp_data, int io_type, int num_recvs, 
           int bytes_per_recv, int loop_num, int ip_hdr_len)
{
int n_received;
int i;

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("tcp_udp_r - start; num_recvs, bytes_per_recv = ", 
        EBS_INT2, num_recvs, bytes_per_recv);
#endif

    /* case where all reads must be of size bytes_per_recv - this is   */
    /* the normal case                                                 */
    if (read_one_to_one)
    {
        for (i=0; i < num_recvs; i++)
        {
            /* ******   */
            /* Get data */
            if (io_type == RCV)
                n_received = recv(socket_no, (PFCHAR)io_buf, 
                                  bytes_per_recv + ip_hdr_len, 0);
            else if (io_type == RCVF)
            {
                if (psin_len)
                    *psin_len = sizeof(*psin);
                n_received = recvfrom(socket_no, (PFCHAR)io_buf, 
                                      bytes_per_recv + ip_hdr_len, 0, 
                                      (PSOCKADDR)psin, psin_len);
        
            }
            else
            {
                form_str_int(display_str, "tcp_udp_r - illegal io_type = ", 
                                io_type);
                check_error();
                return;
            }

#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("tcp_udp_r - recv done; n_received = ", 
                EBS_INT1, n_received, 0);
#endif

            /* ******   */
            if (n_received != (bytes_per_recv+ip_hdr_len))
            {
                form_str_int(display_str, "recv/recvfrom failed: loop ", 
                    i);
                tm_puts( display_str);
                form_str_int2(display_str, "recv/recvfrom failed: exp, recvd bytes = ", 
                    (bytes_per_recv+ip_hdr_len), n_received);
                check_error();
                return;
            }

            /* check data against expected values   */
            verify_data(io_buf+ip_hdr_len, exp_data, 
                        n_received-ip_hdr_len, i+loop_num);
        }
    }

    /* ********************************************                  */
    /* case where reads do not have to be of size bytes_per_recv but */
    /* all data must be read - this is for special tests             */
    else
    {
        /* read num_recvs*bytes_per_recv bytes   */
        for (i=0; i < num_recvs*(bytes_per_recv+ip_hdr_len); )
        {
            /* ******   */
            /* Get data */
            if (io_type == RCV)
                n_received = recv(socket_no, (PFCHAR)io_buf, 
                                  bytes_per_recv+ip_hdr_len, 0);
            else if (io_type == RCVF)
            {
                if (psin_len)
                    *psin_len = sizeof(*psin);
                n_received = recvfrom(socket_no, (PFCHAR)io_buf, 
                                      bytes_per_recv+ip_hdr_len, 0, 
                                      (PSOCKADDR)psin, psin_len);
        
            }
            else
            {
                form_str_int(display_str, "tcp_udp_r - illegal io_type = ", 
                                io_type);
                check_error();
                return;
                }

            /* ******   */
            if (n_received <= 0)    /* recv failed or EOF */
            {
                form_str_int2(display_str, "recv/recvfrom failed: loop, recvd bytes = ", 
                    i, n_received);
                check_error();
                return;
            }

#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("tcp_udp_r - recv done; n_received = ", 
                EBS_INT1, n_received, 0);
#endif

            /* check data against expected values   */
            verify_data(io_buf+ip_hdr_len, exp_data, 
                        n_received-ip_hdr_len, i+loop_num);

            i += n_received;
        }
    }

}

/* *****************************************************************   */
/* GENERAL TCP/UDP send routine                                        */
/* *****************************************************************   */
/* NOTE: for SNDTO psin must already be set up                         */
void tcp_udp_s(int socket_no, PSOCKADDR_IN psin, PFINT psin_len,
               byte *out_data, int io_type, int num_sends,
               int bytes_per_send)
{
int n_sent;
int i;

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("tcp_udp_s - start, num_sends, bytes_per_send = ", 
        EBS_INT2, num_sends, bytes_per_send);
#endif
    for (i=0; i < num_sends; i++)
    {
        set_data(io_buf, bytes_per_send, out_data);

        /* set timeout value; note: periodically wait for data to be   */
        /* acked so do not block waiting for room in TCP window        */
        tc_ctr += 1;
        if ( tc_wait_every_send ||
             (tc_wait_every_x >= 0 && (tc_ctr %  tc_wait_every_x == 0)) )
        {
#if (INCLUDE_TCP)
#if (CFG_SELECT_TCP_EMPTY)
            do_reg_write_select(socket_no);
#else
            do_reg_wait_window_empty(socket_no);
#endif
#endif
            tc_ctr = 0;
        }

        /* ******   */
        if (io_type == SND)
            n_sent = send(socket_no, (PFCCHAR)io_buf, bytes_per_send, 0);
        else if (io_type == SNDTO)
        {
            *psin_len = sizeof(*psin);

            n_sent = sendto(socket_no, (PFCCHAR)io_buf, 
                            bytes_per_send, 0,
                            (PSOCKADDR)psin, *psin_len);
        }
        else
        {
            form_str_int(display_str, "tcp_udp_s - illegal io_type = ", 
                         io_type);
            check_error();
            return;
         }

#if (DEBUG_TRAFFIC)
        DEBUG_ERROR("tcp_udp_s - send done; n_sent = ", EBS_INT1, n_sent, 0);
#endif

        /* ******   */
        if (n_sent != bytes_per_send)
        {
            DEBUG_ERROR("tcp_udp_s: send_failed: n_sent, bytes_per_send = ",
                EBS_INT2, n_sent, bytes_per_send);
            form_str_int2(display_str, "send failed - n_sent, loop = ", n_sent, i);
            check_error();
            return;
        }
    }
}


/* *****************************************************************   */
/* UDP SERVER - receive and send loop routines                         */
/* *****************************************************************   */

#if (INCLUDE_PKT_API)
/* XN PACKET INTERFACE                                       */
/* pkt recv (no fragmentation), send (with no fragmentation) */
void us_pkt_rs_nf(int socket_no, byte exp_data, byte out_data,
                 int io_type, int num_loops, int data_size)
{
DCU msg;
byte host_ip[4];
int host_port;
int i;

    for (i=0; i < num_loops; i++)
    {
        msg = 0;

        if (io_type & RCV)
            msg = xn_pkt_recv(socket_no, pkt_wait_cnt);
        else if (io_type & RCVF)
        {
            msg = xn_pkt_recv_from(socket_no, (PFBYTE)host_ip, 
                              (PFINT)&host_port, pkt_wait_cnt);
        }
        else if ( !(io_type & NORCV) )
        {
            form_str_int(display_str, "us_pkt_rs - illegal io_type = ", 
                         io_type);
            check_error();
            return;
        }

        /* ******   */
        if ( (!msg) && (!(io_type & NORCV)) )
        {
            form_str_int(display_str, "xn_pkt_recv/xn_pkt_recv_from failed: no msg - loop cnt = ", i);
            check_error();
            return;
        }

        if (msg)
        {
            if (exp_errno)
            {
                tc_strcpy(display_str, "exp errno but no failure");
                check_error();
                return;
            }

            if (xn_pkt_data_size(msg, FALSE) != data_size)
            {
                form_str_int(display_str, "xn_pkt_recv failed - loop cnt = ", 
                    i);
                tm_puts(display_str);
                form_str_int2(display_str, "                   - msg data size, exp data size = ", 
                    xn_pkt_data_size(msg, FALSE), data_size);
                os_free_packet(msg);
                check_error();
                return;
             }

            /* ******   */
            verify_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, INPUT_PKT), 
                        &exp_data, data_size, i);
    
            /* fill data area of pkt with data   */
            set_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, OUTPUT_PKT), 4, 
                     &out_data);

            /* ******                                         */
            /* if recvfrom done then have host ip and port #  */
            if ( (io_type & SNDTO) && (io_type & RCVF) )
            {
                if (xn_pkt_send_to(socket_no, msg, 4, (PFBYTE)host_ip, 
                                    host_port, pkt_wait_cnt))
                {
                    os_free_packet(msg);
                    form_str(display_str, "xn_pkt_send_to() failed");
                    check_error();
                    return;
                }
            }

            /* if recvfrom not done then don't have host ip and port # so do   */
            /* peer_address first                                              */
            else if (io_type & SNDTO)
            {
                form_str(display_str, "us_pkt_rs() failed - illegal test");

                /* tbd - this isnt needed anymore but leave for now               */
                /* since client doesn't bind and now udp doesn't save other sides */
                /* port and ip address if not connected, get othersides address   */
                /* to send pkt to                                                 */
                tc_udp_pk_peer_address(msg, (PFBYTE)host_ip, (PFINT)&host_port);
    
                if (xn_pkt_send_to(socket_no, msg, 4, (PFBYTE)host_ip, 
                                    host_port, pkt_wait_cnt))
                {
                    os_free_packet(msg);
                    form_str(display_str, "xn_pkt_send() failed");
                    check_error();
                    return;
                }
            }
            else if (io_type & SND)
            {
                if (xn_pkt_send(socket_no, msg, 4, pkt_wait_cnt))
                {
                    os_free_packet(msg);
                    form_str(display_str, "xn_pkt_send() failed");
                    check_error();
                    return;
                }
            }
            else if (!(io_type & NOSND) )
            {
                os_free_packet(msg);
                form_str_int(display_str, "us_pkt_rs - illegal io_type = ", 
                             io_type);
                check_error();
                return;
             }

            /* ******   */
            os_free_packet(msg);
        }
    }
}
#endif

#if (INCLUDE_FRAG && INCLUDE_PKT_API)
/* pkt recv (fragmented packet), send (no fragmented packet)   */
void us_pkt_rs_f(int socket_no, byte exp_data, byte out_data,
                 int io_type, int num_loops, int data_size)
{
DCU msg;
DCU msg_ptr;
int size_ctr;
int size_pkt;
BOOLEAN first;
byte host_ip[4];
int host_port;
int i;
PIPPKT pip;

    for (i=0; i < num_loops; i++)
    {
        msg = 0;

        if (io_type & RCV)
            msg = xn_pkt_recv(socket_no, pkt_wait_cnt);
        else if (io_type & RCVF)
        {
            msg = xn_pkt_recv_from(socket_no, (PFBYTE)host_ip, 
                              (PFINT)&host_port, pkt_wait_cnt);
        }
        else if ( !(io_type & NORCV) )
        {
            form_str_int(display_str, "us_pkt_rs - illegal io_type = ", 
                         io_type);
            check_error();
            return;
        }

        /* ******   */
        if ( (!msg) && (!(io_type & NORCV)) )
        {
            form_str_int(display_str, "xn_pkt_recv/xn_pkt_recv_from failed: no msg - loop cnt = ", i);
            check_error();
            return;
        }

        if (msg)
        {
            /* check if total length (including frags) is what is    */
            /* expected                                              */
            if (xn_pkt_data_size(msg, TRUE) != data_size)
            {
                form_str_int(display_str, "xn_pkt_recv failed - loop cnt = ", 
                    i);
                tm_puts( display_str);
                form_str_int2(display_str, "                   - msg data size, exp data size = ", 
                    xn_pkt_data_size(msg, TRUE), data_size);
                os_free_packet(msg);
                check_error();
                return;
             }

            /* ******                                               */
            /* loop through the frag packet received and verify the */
            /* data                                                 */
            msg_ptr = msg;
            size_ctr = data_size;
            first = TRUE;
            while ( (size_ctr > 0) && msg_ptr)
            {
                /* get size of current frag   */
                size_pkt = xn_pkt_data_size(msg_ptr, FALSE);

                /* NOTE: xn_pkt_data_size always assumes UDP header so adjust   */
                /*       all but the first fragment                             */
                if (!first)
                    size_pkt += UDP_HLEN_BYTES;
                first = FALSE;

                if (size_pkt > size_ctr)
                    size_pkt = size_ctr;    /* for last packet, limit to what */
                                            /* is left   */

                verify_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg_ptr, INPUT_PKT), 
                            &exp_data, size_pkt, i);
                size_ctr -= size_pkt;
                msg_ptr = DCUTOPACKET(msg_ptr)->frag_next;
            }

            if (msg_ptr)
            {
                form_str_int(display_str, "us_pkt_rs_f - no more pkt, but size_ctr = ",
                    size_ctr);
                os_free_packet(msg);
                check_error();
            }
    
            /* ******                                                       */
            /* we want to use the received message to fill in new data and  */
            /* send it back but the received message is fragmented and      */
            /* we only need to send back 4 bytes, so                        */
            /* in frag linked list, free all but the first frag (msg) which */
            /* will be used to send a 4 byte packet                         */
            msg_ptr = DCUTOPACKET(msg)->frag_next;
            if (msg_ptr)
                os_free_packet(msg_ptr);

            /* fix up the frag (msg); i.e. clear pointer to next frag and   */
            /* clear frag bit in the first frag                             */
            DCUTOPACKET(msg)->frag_next = (DCU)0;  
            pip = DCUTOIPPKT(msg);
            pip->ip_fragoff = 0;

            /* fill data area of pkt with data to send a response   */
            set_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, OUTPUT_PKT), 4, 
                     &out_data);

            /* ******                                         */
            /* if recvfrom done then have host ip and port #  */
            if ( (io_type & SNDTO) && (io_type & RCVF) )
            {
                if (xn_pkt_send_to(socket_no, msg, 4, (PFBYTE)host_ip, 
                                    host_port, pkt_wait_cnt))
                {
                    os_free_packet(msg);
                    form_str(display_str, "xn_pkt_send_to() failed");
                    check_error();
                    return;
                }
            }

            /* if recvfrom not done then don't have host ip and port # so do   */
            /* peer_address first                                              */
            else if (io_type & SNDTO)
            {
                form_str(display_str, "us_pkt_rs() failed - illegal test");

                /* tbd - this isnt needed anymore but leave for now               */
                /* since client doesn't bind and now udp doesn't save other sides */
                /* port and ip address if not connected, get othersides address   */
                /* to send pkt to                                                 */
                tc_udp_pk_peer_address(msg, (PFBYTE)host_ip, (PFINT)&host_port);
    
                if (xn_pkt_send_to(socket_no, msg, 4, (PFBYTE)host_ip, 
                                    host_port, pkt_wait_cnt))
                {
                    os_free_packet(msg);
                    form_str(display_str, "xn_pkt_send() failed");
                    check_error();
                    return;
                }
            }
            else if (io_type & SND)
            {
                if (xn_pkt_send(socket_no, msg, 4, pkt_wait_cnt))
                {
                    os_free_packet(msg);
                    form_str(display_str, "xn_pkt_send() failed");
                    check_error();
                    return;
                }
            }
            else if (!(io_type & NOSND) )
            {
                os_free_packet(msg);
                form_str_int(display_str, "us_pkt_rs - illegal io_type = ", 
                             io_type);
                check_error();
                return;
             }

            /* ******   */
            os_free_packet(msg);
        }
    }
}
#endif

#if (INCLUDE_PKT_API)
void us_pkt_rs(int socket_no, byte exp_data, byte out_data,
                 int io_type, int num_loops, int len)
{
int data_size;
int max_size;

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("us_pkt_rs - start; num_loops, len = ", 
        EBS_INT2, num_loops, len);
#endif

    /* UDP: server will send_gt_sync at beginning of us_xxx_rs()   */
    /*      client will wait_gt_sync at beginning of uc_xxx_sr()   */
    if (!(io_type & NOSYNC))
        send_gt_sync();

    max_size = max_len(socket_no, MAX_LEN);

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (len == MAX_LEN) ||
         (len == MAX_LEN_OPTION) ) 
    {
        data_size = max_len(socket_no, len);
    }
    else
        data_size = len;

    if (data_size <= max_size)
        us_pkt_rs_nf(socket_no, exp_data, out_data, io_type, num_loops, 
                     data_size);
    else
#if (INCLUDE_FRAG)
        us_pkt_rs_f(socket_no, exp_data, out_data, io_type, num_loops, 
                    data_size);
#else
        tm_puts( "us_pkt_rs: frags turned off");
#endif
}
#endif

#if (INCLUDE_PKT_API)
void us_pkt_rs_no_sync(int socket_no, byte exp_data, byte out_data,
                       int io_type, int num_loops, int len)
{
int data_size;
int max_size;

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("us_pkt_rs_no_sync - start; num_loops, len = ", 
        EBS_INT2, num_loops, len);
#endif

    max_size = max_len(socket_no, MAX_LEN);

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (len == MAX_LEN) ||
         (len == MAX_LEN_OPTION) ) 
    {
        data_size = max_len(socket_no, len);
    }
    else
        data_size = len;

    if (data_size <= max_size)
        us_pkt_rs_nf(socket_no, exp_data, out_data, io_type, num_loops, 
                     data_size);
    else
#if (INCLUDE_FRAG)
        us_pkt_rs_f(socket_no, exp_data, out_data, io_type, num_loops, 
                    data_size);
#else
        tm_puts( "us_pkt_rs: frags turned off");
#endif
}
#endif

/* ******           */
/* SOCKET INTERFACE */
void us_rs(int socket_no, byte exp_data, byte out_data,
           int io_type, int num_loops, int len, int ip_hdr_len)
{
int         data_size;
int         i;
struct      sockaddr_in sin;
int         sin_len;
byte        edata;
byte        odata;

    /* UDP: server will send_gt_sync at beginning of us_xxx_rs()   */
    /*      client will wait_gt_sync at beginning of uc_xxx_sr()   */
    if (!(io_type & NOSYNC))
        send_gt_sync();

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("us_rs - start", NOVAR, 0, 0);
#endif
    edata = exp_data;
    odata = out_data;

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (len == MAX_LEN) ||
         (len == MAX_LEN_OPTION) ) 
    {
        data_size = max_len(socket_no, len);
    }
    else
        data_size = len;

    for (i=0; i < num_loops; i++)
    {
        /* ******   */
        if (io_type & ALL_RCV)
            tcp_udp_r(socket_no, (PSOCKADDR_IN )&sin, (PFINT)&sin_len, 
                      &edata, io_type & ALL_RCV, 1, data_size, i, ip_hdr_len);

        /* ******                                                        */
        /* if recvfrom not done then don't have host ip and port # so do */
        /* peer_address first                                            */
        if ( (io_type & SNDTO) && (io_type & RCV) )
        {
            /* since client doesn't bind and now udp doesn't save other sides   */
            /* port and ip address if not connected, get othersides address     */
            /* to send pkt to                                                   */
            form_str(display_str, "us_rs() failed - illegal test");
            check_error();
            return;
        }

        if (io_type & ALL_SND)
            tcp_udp_s(socket_no, (PSOCKADDR_IN )&sin, (PFINT)&sin_len,
                      &odata, io_type & ALL_SND, 1, 4);
    }
}

/* *****************************************************************   */
/* UDP CLIENT - send and receive loop routines                         */
/* *****************************************************************   */

#if (INCLUDE_PKT_API)
/* XN_PKT INTERFACE   */

/* sendto -   sends to his_port, his_ip_address   */
/* recvfrom - store in host_port, host_ip_address */
/* no fragmentation                               */
void uc_pkt_sr_nf(int socket_no, byte exp_data, byte out_data,
               word his_port, int his_ip, int io_type, int num_loops, 
               int data_size)
{
DCU    msg;
int    i;
int    host_port;
PFBYTE ip_addr;
byte host_ip[4];

    for (i=0; i < num_loops; i++)
    {
        msg = xn_pkt_alloc(CFG_ETHERSIZE);
        if (!msg)
        {
            form_str_int(display_str, "Can\'t allocate a packet - loop count =", i);
            check_error();
            return;
        }

        /* fill data area of pkt with data   */
        set_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, OUTPUT_PKT), data_size, 
                 &out_data);

        /* ******         */
        /* Send it across */
        if (io_type & SND)
        {
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_nf - send pkt: len = ", 
                EBS_INT1, data_size, 0);
#endif
            if (xn_pkt_send(socket_no, msg, data_size, pkt_wait_cnt))
            {
                os_free_packet(msg);
                form_str_int(display_str, "xn_pkt_send() failed - loop count = ", i);
                check_error();
                return;
            }
        }
        else if (io_type & SNDTO) 
        {
            ip_addr = test_set_ip(his_ip);
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_nf - sendto pkt: len = ", 
                EBS_INT1, data_size, 0);
#endif
            if (xn_pkt_send_to(socket_no, msg, data_size, ip_addr, 
                                hs2net(his_port), pkt_wait_cnt))
            {
                os_free_packet(msg);
                form_str(display_str, "xn_pkt_send() failed");
                check_error();
                return;
            }
        }
        else if (!(io_type & NOSND) )
        {
            os_free_packet(msg);
            form_str_int(display_str, "uc_pkt_rs - illegal io_type = ", 
                         io_type);
            check_error();
            return;
        }
        os_free_packet(msg);

        /* ******   */
        /* RECEIVE  */
        if (io_type & RCV)
        {
            msg = xn_pkt_recv(socket_no, pkt_wait_cnt); 
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_nf - rcv pkt: msg = ", DINT1,
                msg, 0);
#endif
        }
        else if (io_type & RCVF)
        {
            msg = xn_pkt_recv_from(socket_no, (PFBYTE)host_ip, 
                              (PFINT)&host_port, pkt_wait_cnt);
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_nf - rcv pkt: msg = ", DINT1,
                msg, 0);
#endif
            /* tbd - verify host_ip and host_port   */
        }
        else if (!(io_type & NORCV) )
        {
            os_free_packet(msg);
            form_str_int(display_str, "us_pkt_rs - illegal io_type = ", 
                         io_type);
            check_error();
            return;
         }
         else
            continue;

        /* ******   */
        if (!msg)
        {
            form_str_int(display_str, "xn_pkt_recv failed: no msg - loop cnt = ", 
                i);
            tm_puts( display_str);
            form_str_int(display_str, "                   - exp data size = ", 
                data_size);
            check_error();
            return;
        }
        else
        {
            if (xn_pkt_data_size(msg, TRUE) != 4)
            {
                form_str_int2(display_str, "xn_pkt_recv failed - data size, loop count = ",
                    xn_pkt_data_size(msg, TRUE), 4);
                os_free_packet(msg);
                check_error();
                return;
            }
                
            verify_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, INPUT_PKT), 
                        &exp_data, 4, i);

            /* Free the packet we just received. This is            */
            /* Important, if we did not we would run out of packets */
            os_free_packet(msg);
        }
    }

}
#endif

#if (INCLUDE_FRAG && INCLUDE_PKT_API)
/* sendto -   sends to his_port, his_ip_address   */
/* recvfrom - store in host_port, host_ip_address */
/* fragmentation done on send                     */
void uc_pkt_sr_f(int socket_no, byte exp_data, byte out_data,
               word his_port, int his_ip, int io_type, int num_loops, 
               int max_size, int data_size)
{
DCU     msg;
DCU     msg_ptr;
int     size_ctr;
int     size_pkt;
BOOLEAN first;
int     i;
int     host_port;
PFBYTE  ip_addr;
byte    host_ip[4];
PIFACE  pi;
byte     send_to_addr[4];   /* could be actual ip dest or gateway ip dest */
PANYPORT pport;
word    to_port;

    for (i=0; i < num_loops; i++)
    {
        msg = xn_pkt_alloc(CFG_ETHERSIZE);
        if (!msg)
        {
            form_str_int(display_str, "Can\'t allocate a packet - loop count =", i);
            check_error();
            return;
        }

        /* get port structure associated with the socket   */
        pport = sock_to_port(socket_no);

        if ( (io_type & SND) || (io_type & SNDTO) )
        {
            if (io_type & SND)
            {
                ip_addr = ((PUDPPORT)pport)->ip_connection.ip_dest;
                to_port = ((PUDPPORT)pport)->udp_connection.udp_dest;
            }
            else 
            {
                /* get remote IP address   */
                ip_addr = test_set_ip(his_ip);
                to_port = hs2net(his_port);
            }


            /* set up headers in first frag (ether, IP and UDP)            */
            /* NOTE: for raw will write over the UDP header with data and  */
            /*       tc_udp_set_header does not setup length fields anyway */
            if (tc_udp_set_header((PUDPPORT)pport, msg, ip_addr, to_port,
                                  (PIFACE KS_FAR *)&pi, send_to_addr, TRUE,
                                  max_size, data_size))
            {
                os_free_packet(msg);
                form_str_int(display_str, 
                    "uc_pkt_sr_f - call to tc_udp_set_header failed, errno = ",
                    xn_getlasterror());
                tm_puts( display_str);
                return;
            }

            /* create the fragmented packet   */
            msg = ipf_create_pkt(pi, (PANYPORT)0, msg, (word)data_size, 
                                 UDP_HLEN_BYTES);
            if (!msg)
            {
                form_str_int(display_str,
                             "uc_pkt_sr_f - call to ipf_create_pkt failed, errno = ",
                             xn_getlasterror());
                tm_puts( display_str);
                return;
            }

            msg_ptr = msg;
            size_ctr = data_size;
            first = TRUE;
            while (size_ctr > 0)
            {
                /* get max size data can write to a UDP packet   */
                size_pkt = max_len(socket_no, MAX_LEN);

                /* get max size data can write to current packet             */
                /* NOTE: xn_pkt_data_max always assumes UDP header so adjust */
                /*       all but the first fragment                          */
                if (!first)
                    size_pkt += UDP_HLEN_BYTES;
                first = FALSE;

                if (size_pkt > size_ctr)
                    size_pkt = size_ctr;    /* for last packet, limit to what */
                                            /* is left   */

                /* fill data area of pkt with data   */
                set_data(xn_pkt_data_pointer(socket_no, msg_ptr, OUTPUT_FRAG_PKT), 
                        size_pkt, &out_data);
                size_ctr -= size_pkt;
                msg_ptr = DCUTOPACKET(msg_ptr)->frag_next;
            }
        }

        /* ******         */
        /* Send it across */
        if (io_type & SND)
        {
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_f - send pkt: len = ", 
                EBS_INT1, data_size, 0);
#endif
            if (xn_pkt_send(socket_no, msg, data_size, pkt_wait_cnt))
            {
                os_free_packet(msg);
                form_str_int(display_str, "xn_pkt_send() failed - loop count = ", i);
                check_error();
                return;
            }
        }
        else if (io_type & SNDTO) 
        {
            ip_addr = test_set_ip(his_ip);
            if (xn_pkt_send_to(socket_no, msg, data_size, ip_addr, 
                                hs2net(his_port), pkt_wait_cnt))
            {
                os_free_packet(msg);
                form_str(display_str, "xn_pkt_send() failed");
                check_error();
                return;
            }
        }
        else if (!(io_type & NOSND) )
        {
            os_free_packet(msg);
            form_str_int(display_str, "uc_pkt_rs - illegal io_type = ", 
                         io_type);
            check_error();
            return;
        }
        os_free_packet(msg);

        /* ******   */
        /* RECEIVE  */
        if (io_type & RCV)
        {
            msg = xn_pkt_recv(socket_no, pkt_wait_cnt); 
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_f - rcv pkt: msg = ", DINT1,
                msg, 0);
#endif
        }
        else if (io_type & RCVF)
        {
            msg = xn_pkt_recv_from(socket_no, (PFBYTE)host_ip, 
                              (PFINT)&host_port, pkt_wait_cnt);
#if (DEBUG_TRAFFIC)
            DEBUG_ERROR("uc_pkt_sr_f - rcvfrom pkt: msg = ", DINT1,
                msg, 0);
#endif
            /* tbd - verify host_ip and host_port   */
        }
        else if (!(io_type & NORCV) )
        {
            os_free_packet(msg);
            form_str_int(display_str, "us_pkt_rs - illegal io_type = ", 
                         io_type);
            check_error();
            return;
         }
         else
            continue;

        /* ******   */
        if (!msg)
        {
            form_str_int(display_str, "xn_pkt_recv failed: no msg - loop cnt = ", 
                i);
            tm_puts( display_str);
            form_str_int(display_str, "                   - exp data size = ", 
                data_size);
            check_error();
            return;
        }
        else
        {
            if (xn_pkt_data_size(msg, TRUE) != 4)
            {
                form_str_int2(display_str, "xn_pkt_recv failed - data size, loop count = ",
                    xn_pkt_data_size(msg, TRUE), 4);
                os_free_packet(msg);
                check_error();
                return;
            }
                
            verify_data((PFBYTE)xn_pkt_data_pointer(socket_no, msg, INPUT_PKT), 
                        &exp_data, 4, i);

            /* Free the packet we just received. This is            */
            /* Important, if we did not we would run out of packets */
            os_free_packet(msg);
        }
    }
}
#endif

#if (INCLUDE_PKT_API)
/* sendto -   sends to his_port, his_ip_address   */
/* recvfrom - store in host_port, host_ip_address */
void uc_pkt_sr(int socket_no, byte exp_data, byte out_data,
               word his_port, int his_ip, int io_type, int num_loops, int len)
{
int    data_size;
int    max_size;

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("uc_pkt_sr - start; num_loops, len = ", 
        EBS_INT2, num_loops, len);
#endif

    /* UDP: server will send_gt_sync at beginning of us_xxx_rs()   */
    /*      client will wait_gt_sync at beginning of uc_xxx_sr()   */
    if (!(io_type & NOSYNC))
        wait_gt_sync();

    max_size = max_len(socket_no, MAX_LEN);

    /* How much space is available for user data. in udp packets.    */
    /* Note: This is done outside the loop since is is fixed.        */
    if (len == MAX_LEN)
    {
        data_size = max_size;
    }
    else
        data_size = len;

    if (data_size <= max_size)
        uc_pkt_sr_nf(socket_no, exp_data, out_data, his_port, his_ip, 
                     io_type, num_loops, data_size);
    else
#if (INCLUDE_FRAG)
        uc_pkt_sr_f(socket_no, exp_data, out_data, his_port, his_ip, 
                    io_type, num_loops, max_size, data_size);
#else
        tm_puts( "uc_pkt_sr: frags turned off");
#endif

}
#endif

/* ******           */
/* SOCKET INTERFACE */

/* sendto -   sends to his_port, his_ip_address   */
/* recvfrom - store in host_port, host_ip_address */
void uc_sr(int socket_no, byte exp_data, byte out_data,
           word his_port, int his_ip, int io_type, int num_loops, int len,
           int ip_hdr_len)
{           
int                i;
int                data_size;
struct sockaddr_in sin;
int                sin_len;
byte      edata;
byte      odata;

    /* UDP: server will send_gt_sync at beginning of us_xxx_rs()   */
    /*      client will wait_gt_sync at beginning of uc_xxx_sr()   */
    if (!(io_type & NOSYNC))
        wait_gt_sync();

#if (DEBUG_TRAFFIC)
    DEBUG_ERROR("uc_sr - start - len, ip_hdr_len", EBS_INT2, len, ip_hdr_len);
#endif
    edata = exp_data;
    odata = out_data;

    /* Note: This is done outside the loop since is is fixed.   */
    if ( (len == MAX_LEN) ||
         (len == MAX_LEN_OPTION) ) 
        data_size = max_len(socket_no, len);
    else
        data_size = len;

    for (i=0; i < num_loops; i++)
    {
        /* set up sin incase SNDTO   */
        if (io_type & SNDTO)
        {
            set_sin_ip((PSOCKADDR_IN )&sin, his_ip);
            sin.sin_port = hs2net(his_port);
        }
        if (io_type & ALL_SND)
            tcp_udp_s(socket_no, (PSOCKADDR_IN )&sin, (PFINT)&sin_len,
                      &odata, io_type & ALL_SND, 1, data_size);

        if (io_type & ALL_RCV)
            tcp_udp_r(socket_no, (PSOCKADDR_IN )&sin, (PFINT)&sin_len, 
                      &edata, io_type & ALL_RCV, 1, 4, i, ip_hdr_len);
    }

}

/* *****************************************************************   */
/* SELECT and SOCKET OPTIONS                                           */
/* *****************************************************************   */
void do_reg_write_select(int socket_no)
{
fd_set fd_write;
int ret;
PANYPORT port;

    FD_ZERO(&fd_write);
    FD_SET(socket_no, &fd_write);

    /* tbd, timeval, check select   */
    if (select_to.tv_sec == RTIP_INF)
    {
        if (select(1, (PFDSET)0, (PFDSET)&fd_write, (PFDSET)0, 
                   (PTIMEVAL)0) != 1)
        {
            form_str(display_str, "select error");
            check_error();
            return;
        }
    }
    else
    {
        ret = select(1, (PFDSET)0, (PFDSET)&fd_write, (PFDSET)0, 
                     (PTIMEVAL)&select_to);
        if (ret != 1)
        {
            DEBUG_ERROR("select failed: ret = ", EBS_INT1, ret, 0);
            port = sock_to_port(socket_no);
            if ( port && (port->port_type == TCPPORTTYPE) )
            {
                DEBUG_ERROR("select failed: nxt, nxt_to_send = ", EBS_INT2,
                    ((PTCPPORT)port)->out.nxt, 
                    ((PTCPPORT)port)->out.nxt_to_send);
                DEBUG_ERROR("select failed: out.contain, port_flags = ", EBS_INT2,
                    ((PTCPPORT)port)->out.contain, port->port_flags);
            }

            form_str(display_str, "select(write) timedout");
            check_error();
            return;
        }
    }
}

void do_reg_read_select(int socket_no)
{
fd_set fd_read;

    FD_ZERO(&fd_read);
    FD_SET(socket_no, &fd_read);

    /* tbd, timeval, check select   */
    if (select_to.tv_sec == RTIP_INF)
    {
        if (select(1, (PFDSET)&fd_read, (PFDSET)0, (PFDSET)0, 
                   (PTIMEVAL)0) != 1)
        {
            form_str(display_str, "select error");
            check_error();
            return;
        }
    }
    else
    {
        if (select(1, (PFDSET)&fd_read, (PFDSET)0, (PFDSET)0, 
                   (PTIMEVAL)&select_to) != 1)
        {
            form_str(display_str, "select(read) timedout");
            check_error();
            return;
        }
    }
}

BOOLEAN do_reg2_read_select(int socket_no)
{
fd_set fd_read;

    FD_ZERO(&fd_read);
    FD_SET(socket_no, &fd_read);

    /* tbd, timeval, check select   */
    if (select_to.tv_sec == RTIP_INF)
    {
        if (select(1, (PFDSET)&fd_read, (PFDSET)0, (PFDSET)0, 
                   (PTIMEVAL)0) != 1)
        {
            return(FALSE);
        }
    }
    else
    {
        if (select(1, (PFDSET)&fd_read, (PFDSET)0, (PFDSET)0, 
                   (PTIMEVAL)&select_to) != 1)
        {
            return(FALSE);
        }
    }
    return(TRUE);
}


#if (!CFG_SELECT_TCP_EMPTY && INCLUDE_TCP)
/* wait until output window is empty (i.e. all data has been acked);   */
/* cannot just use select since select will return when window is      */
/* not full for BSD mode                                               */
void do_reg_wait_window_empty(int sock)
{
int      device_off;
unsigned long arg;
PTCPPORT port;

    port = (PTCPPORT)sock_to_port(sock);
    if (port && (port->ap.options & IO_BLOCK_OPT))
    {
DEBUG_ERROR("do_reg_wait_window_empty: blocking mode: done",
        NOVAR, 0, 0);
        /* do_reg_write_select(sock);   */
        return;
    }

    /* first find the offset in the device table for the interface   */
    device_off = tc_find_device_minor(device_id, 
                                        minor_number);

    /* loop until output window is empty   */
    do
    {
        ks_sleep(2);

        /* make sure write is complete before close socket or otherside            */
        /* will still be sending it msgs (i.e. ACK) and we will send it a reset    */
        do_reg_write_select(sock);

        /* get the number of free bytes in the output window   */
        if (ioctlsocket(sock, FIONWRITE, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
        {
            DEBUG_ERROR("ioctlsocket (FIONWRITE) Failed", NOVAR, 0, 0);
        }
    } while (arg < devices_ptr[device_off].window_size_out);
}
#endif

/* tbd - only affects write - not read, ie. if NO_COPY read is always no copy   */
/*       NO_COPY must be set                                                    */
void set_no_copy(int socket_no)
{
int option;

    option = 1;     /* turn it on */
    if ( setsockopt(socket_no, SOL_SOCKET, SO_TCP_NO_COPY, (PFCCHAR)&option, 
                    sizeof(int)) )
        tcd_error(0, "TCREG: set_no_copy: setsockopt failed");
}


/* *****************************************************************   */
/* SHUTDOWN ROUTINE                                                    */
/* *****************************************************************   */
void tcp_udp_shutdown(int socket, int how)
{
    if (shutdown(socket, how))
    {
        form_str(display_str, "shutdown returned error");
        check_error();
    }
}


/* *****************************************************************   */
/* SET AND VERIFY DATA ROUTINES                                        */
/* *****************************************************************   */
BOOLEAN verify_data(PFBYTE in_buf, PFBYTE exp_data, int len,
                    int loop_num)
{
int i;

#if (DEBUG_SET_VERIFY)
    form_str_int2(display_str, "verify_data: input data, expected data: in,exp =",
                    (int)in_buf[0], (int)*exp_data);
    tm_puts( display_str);
    form_str_int2(display_str, "verify_data: len, loop_num = ", len, loop_num);
    tm_puts( display_str);
#endif

    /* check data against expected values   */
    for (i=0; i < len; i++)
    {
       if (in_buf[i] != *exp_data)
       {
            form_str_int2(display_str, "ERROR: verify_data: error in loop, byte #(within buffer) =", 
                loop_num, i);
            tm_puts( display_str);
            form_str_int2(display_str, "verify_data: input data != expected data: in,exp =",
                    (int)in_buf[i], (int)*exp_data);
            DEBUG_ERROR("PKT = ", PKT, in_buf, 20);
            check_error();
            return(FALSE);
        }
        (*exp_data)++;
        if (*exp_data > 120)    /* 0xff) */
            *exp_data = 0;
    }

    return(TRUE);

}

/* *****************************************************************   */
void set_data(PFBYTE out_buf, int len, PFBYTE out_data)
{
int i;
byte c;

    c = *out_data;

    /* initialize buffer to send                                               */
    /* initialize data values to be sent; send *out_data-120, 0-120, 0-120 etc */
    for (i=0; i < len; i++)
    {
        out_buf[i] = *out_data;
        (*out_data)++;
        if (*out_data > 120)   /* 0xff) */
            *out_data = 0;
        
    }
#if (DEBUG_SET_VERIFY)
    DEBUG_ERROR("set_data: first byte, last_byte = ", EBS_INT2, c, *out_data);
#endif
}

/* *****************************************************        */
/* GETPEERNAME CHECKER ROUTINES                                 */
/* *****************************************************        */
/* NOTE: exp_port is in host byte order but getpeername returns */
/*       it in network byte order                               */
/* NOTE: exp_port of 0 means do not check port number           */
void check_getpeername(int socket, int exp_ip, int exp_port)
{
struct sockaddr_in sin;
int                sin_len;

    sin_len = sizeof(struct sockaddr_in);
    getpeername(socket, (PSOCKADDR)&sin, (PFINT)&sin_len);

    if (exp_ip == HIS_IP)
    {
        if (!tc_comparen((PFBYTE)(&(sin.sin_addr)), his_ip_address, 4))
        {
            form_str_dint2(display_str, "check_getpeername: ip addr incorrect; act,exp =", 
                sin.sin_addr, *((PFDWORD)his_ip_address));
            check_error();
        }
    }
    else
    {
        form_str_int(display_str, "check_getpeername: ip parameter unsupported, ip = ", 
            exp_ip);
        check_error();
    }

    /* ******   */
    if ( (exp_port != 0) &&
         (sin.sin_port != hs2net((word)exp_port)) )
    {
        form_str_int2(display_str, "check_getpeername: port number wrong; exp,act =", 
            hs2net((word)exp_port), sin.sin_port);
        check_error();
    }

}


/* *****************************************************   */
/* MULTICAST ROUTINES                                      */
/* *****************************************************   */

void set_mcast_addrs(PFBYTE mcast_addrs)
{
    /* 
        Set the following multicast table:
        224.100.1.1
        224.1.100.1
        224.1.1.100
        225.1.1.100
        The board should accept all of these ip addresses 
        NOTE: these address should correspond to mc1_ip_address etc
    */
    SETMCASTADDR(mcast_addrs, 0, 224, 100, 1, 1)        /* mc1 */
    SETMCASTADDR(mcast_addrs, 1, 224, 1, 100, 1)        /* mc2 */
    SETMCASTADDR(mcast_addrs, 2, 224, 1, 1, 100)        /* mc3 */
    SETMCASTADDR(mcast_addrs, 3, 225, 1, 1, 100)        /* mc4 */
}

/* call by RAW and UDP multicast server tests                      */
/* set multicast addresses to receive, send message to remote host */
/* if should run this test                                         */
BOOLEAN set_multicasts(void)
{
PFBYTE  p;
BOOLEAN ret_val;
byte    run_test[10];

    run_test[0] = 'y';
    run_test[1] = '\0'; /* not needed but in case want to print string */
    ret_val = TRUE;

    p = (PFBYTE) io_buf;
    set_mcast_addrs(p);
    if (!xn_interface_mcast(interface_no, p, 4, SET_ENTRY))
    {
        tm_puts( "Set mcast failed - MULTICAST TESTS SKIPPED");
        run_test[0] = 'n';
        ret_val = FALSE;
    }

    sync_if_run_test((PFBYTE)run_test, TRUE);

    return(ret_val);
}

/* call by RAW and UDP multicast client tests   */
BOOLEAN wait_multicasts(void)
{
byte    run_test[10];
PFBYTE  p;
int     i;

    sync_if_run_test((PFBYTE)run_test, FALSE);
    run_test[1] = '\0'; /* not needed but in case want to print string */
    if (run_test[0] == 'y')
    {
        p = (PFBYTE) io_buf;
        set_mcast_addrs(p);

#if (1)
        /* add all multicast addresses to routing table      */
        /* since client sends to multicast address which the */
        /* server test is listening on                       */
        for (i=0; i<3; i++)
        {
            /* 0 means not gw, -1 means use metric for interface   */
            if (xn_rt_add((PFBYTE)&(p[i*IP_ALEN]), ip_ffaddr, 
                            0, -1,      
                            interface_no, RT_INF))
            {
                tm_puts( "rt_add failed");
                run_test[0] = 'n';
                return(FALSE);
            }
        }
#endif

        return(TRUE);
    }
    else
    {
        tm_puts( "Set mcast on other machine failed - MULTICAST TESTS SKIPPED");
        return(FALSE);
    }
}

/* call by RAW and UDP multicast client tests to clear out routing   */
/* table entries added during testing of GROUP 8                     */
void clear_rt(void)
{
PFBYTE  p;
int     i;

    p = (PFBYTE) io_buf;
    set_mcast_addrs(p);

    /* clear all multicast addresses from routing table   */
    /* since client sends to multicast address which the  */
    /* server test is listening on                        */
    for (i=0; i<3; i++)
    {
        if (!xn_rt_del((PFBYTE)&(p[i*IP_ALEN]), ip_ffaddr))
        {
            tm_puts( "clear_rt: rt_del failed");
        }
    }
DEBUG_ERROR("clear_rt done", NOVAR, 0, 0);
}

/* *****************************************************         */
/* ROUTING TABLE CHECKER ROUTINES                                */
/* *****************************************************         */
/* NOTE: if routing table is not empty, ie usecnt is not 0, it   */
/*       could be because the socket has not been freed by close */
/*       yet which is the real error                             */
void check_rt_empty(void)
{
#if (INCLUDE_ROUTING_TABLE)
int    i;
PROUTE prt;

    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        /* if entry is not valid, continue   */
        if (RT_FREE(prt))
            continue;

        DEBUG_LOG("RT ERROR", LEVEL_2, RT_ENTRY, i, 0);

        /* do not call report error since it could be recursive call and   */
        /* would end up in infinite loop                                   */
        form_str(display_str, "ERROR : ROUTING TABLE NOT EMPTY - displayed above");
        tm_puts( display_str);
    }
#endif
}


/* *****************************************************   */
/* GETSOCKOPT CHECKER ROUTINES                             */
/* *****************************************************   */

void check_linger_opt(int sock, int exp_onoff, int exp_linger)
{
LINGER  ling_out;
int     ling_len;

    /* verify socket option set correctly   */
    ling_len = sizeof(struct linger);
    if (getsockopt(sock, SOL_SOCKET, SO_LINGER, (PFCHAR)&ling_out, (PFINT)&ling_len))
    {
        form_str(display_str, "GETSOCKOPT Failed");
        check_error();
    }

    if (ling_out.l_onoff != exp_onoff)
    {
        form_str_int2(display_str, "GETSOCKOPT - l_onoff incorrect: act,exp =",
            ling_out.l_onoff, exp_onoff);
        check_error();
    }

    if (ling_out.l_linger != exp_linger)
    {
        form_str_int2(display_str, "GETSOCKOPT - l_linger incorrect: act,exp =",
            ling_out.l_linger, exp_linger);
        check_error();
    }

    if (ling_len != sizeof(struct linger))
    {
        form_str_int2(display_str, "GETSOCKOPT - addr len incorrect: act,exp =",
            ling_len, sizeof(struct linger));
        check_error();
    }
}

/* *****************************************************   */
/* PPP checker routines                                    */
/* *****************************************************   */
/* returns TRUE if addresses are ok                        */
BOOLEAN check_ipcp_addresses(BOOLEAN print_failure)
{
IFACE_INFO pi_info;

    tc_interface_info(interface_no, (PIFACE_INFO)&pi_info);

    if (!tc_comparen(pi_info.my_ip_address, my_ip_address, 4))
    {
        if (print_failure)
        {
            DEBUG_ERROR("ERROR: tc_interface_info - my ip ", IPADDR,
                pi_info.my_ip_address, 0);
            DEBUG_ERROR("ERROR: my_ip_address ", IPADDR,
                my_ip_address, 0);
            form_str(display_str, "check_ipcp_addresses - my ip address is incorrect");
            DEBUG_ERROR("                    iface.addr.my_ip_address ",
                IPADDR, pi_info.my_ip_address, 0);
        }
        return(FALSE);
    }

    if (!tc_comparen(pi_info.his_ip_address, his_ip_address, 4))
    {
        if (print_failure)
        {
            DEBUG_ERROR("ERROR: tc_interface_info - his ip (actual)", IPADDR,
                pi_info.his_ip_address, 0);
            DEBUG_ERROR("ERROR: ap_p[0] - his ip (expected)", IPADDR,
                his_ip_address, 0);
            form_str(display_str, "check_ipcp_addresses - his ip address is incorrect");
        }
        return(FALSE);
    }
    return(TRUE);
}

#if (INCLUDE_PPP_DNS)
void check_dns_addresses(PFBYTE dns1_addr, PFBYTE dns2_addr)
{
char io_str[10];
byte temp_ip[IP_ALEN];

    tc_mv4(temp_ip, ip_nulladdr, IP_ALEN);
    if (dns1_addr)
        tc_mv4(temp_ip, dns1_addr, IP_ALEN);
    if (!tc_cmp4(&(server_ip_table[0]), temp_ip, IP_ALEN))
    {
        DEBUG_ERROR("act: server table =", IPADDR, &(server_ip_table[0]), 0);
        DEBUG_ERROR("exp: dns1_addr     =", IPADDR, temp_ip, 0);
        promptstring("ERROR: hit return to continue", (PFCHAR)io_str);
    }

    tc_mv4(temp_ip, ip_nulladdr, IP_ALEN);
    if (dns2_addr)
        tc_mv4(temp_ip, dns2_addr, IP_ALEN);
    if (!tc_cmp4(&(server_ip_table[1]), temp_ip, IP_ALEN))
    {
        DEBUG_ERROR("act: server table =", IPADDR, &(server_ip_table[1]), 0);
        DEBUG_ERROR("exp: dns2_addr     =", IPADDR, temp_ip, 0);
        promptstring("ERROR: hit return to continue", (PFCHAR)io_str);
    }

}
#endif /* INCLUDE_PPP_DNS */


/* *****************************************************   */
/* General routines which access internal RTIP data        */
/* *****************************************************   */
int socket_state(int socket)
{
PTCPPORT port;

    port = (PTCPPORT)sock_to_port(socket);
    if (!port)
        return(-1);

    return(port->state);

}

#if (INCLUDE_TCP)
/* set new mtu value in device table; returns old mtu value   */
word set_mtu(word new_mtu)
{
PIFACE pi;
int    device_off;
word   old_mtu;

    /* first find the offset in the device table for the interface   */
    device_off = tc_find_device_minor(device_id, 
                                        minor_number);
    pi = tc_ino2_iface(interface_no, SET_ERRNO);

    /* save to return old mtu value   */
    old_mtu = devices_ptr[device_off].mtu;

    /* set new mtu   */
    if (device_off >= 0)
        devices_ptr[device_off].mtu = new_mtu;
    else
    {
        DEBUG_ERROR("set_mtu failed: tc_find_device_minor", NOVAR, 0, 0);
    }

    if (pi)
    {
        pi->addr.mtu = new_mtu;
    }
    else
    {
        DEBUG_ERROR("set_mtu failed: tc_ino2_iface", NOVAR, 0, 0);
    }
    return(old_mtu);
}
#endif

/* *****************************************************   */
/* TCPIP VARIABLE SET ROUTINES                             */
/* *****************************************************   */
void set_ka(int socket, word time, word ka_time)
{
PTCPPORT port;
word     temp;

    port = (PTCPPORT)sock_to_port(socket);
    if (!port)
    {
        form_str(display_str, "set_ka - illegal socket number"); 
        check_error();
        return;
    }

    if (time)
        port->intime = (word)(time - 2);

    if (ka_time)
    {
        if ( (port->ka_sincetime % ka_time) < (ka_time/2) )
        {
            temp = (word)(port->ka_sincetime % ka_time);
            port->ka_sincetime += (word)((ka_time-temp) - 2);
        }
    }
}

int undo_set_ip(void)
{
PIFACE pi;

    pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
    if (!pi)
        return(-1);   

    /* if addr valid, xn_ip_set was called previously, so delete   */
    /* any entries in routing table from the first call            */
    if (pi->addr.valid_flags & IP_ADDR_VALID)
        rt_del_from_iface(pi);

    /* set IP address   */
    pi->addr.my_ip_addr[0] = 0;
    pi->addr.my_ip_addr[1] = 0;
    pi->addr.my_ip_addr[2] = 0;
    pi->addr.my_ip_addr[3] = 0;

    /* set mask; if no mask use default   */
    /* SLIP/PPP uses all f's anyway       */
    pi->addr.my_ip_mask[0] = 0;
    pi->addr.my_ip_mask[1] = 0;
    pi->addr.my_ip_mask[2] = 0;
    pi->addr.my_ip_mask[3] = 0;

    pi->addr.valid_flags &= ~IP_ADDR_VALID;
    return(0);
}

int undo_attach(void)
{
PIFACE pi;

    pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
    if (!pi)
        return(-1);

    pi->addr.his_ip_addr[0] = 0;
    pi->addr.his_ip_addr[1] = 0;
    pi->addr.his_ip_addr[2] = 0;
    pi->addr.his_ip_addr[3] = 0;

    return(0);
}


/* *****************************************************   */
/* TCPIP VARIABLE CHECKER ROUTINES                         */
/* *****************************************************   */
BOOLEAN check_state(int socket, int exp_state)
{
int state;

    if ( (state = socket_state(socket)) != exp_state )
    {
        form_str_int2(display_str, "state incorrect: exp, act = ", 
                     exp_state, state);
        check_error();
        return(FALSE);
    }
    return(TRUE);
}

BOOLEAN check_state2(char *comment, int socket, int exp_state1, int exp_state2)
{
int state;
char dstr[80];
byte io_str[5];

    state = socket_state(socket);
    if ( (state != exp_state1) && (state != exp_state2) )
    {
        tc_strcpy(dstr, comment);
        tc_strcat(dstr, "state incorrect: act = ");
        form_str_int(display_str, dstr, state);
        tm_puts( display_str);
        form_str_int2(display_str, "               : exp1, exp2 = ", 
                      exp_state1, exp_state2);
        tm_puts( display_str);
        promptstring("ERROR: hit return to continue", (PFCHAR)io_str);
        check_error();
        return(FALSE);
    }
    return(TRUE);
}

/* wait for 20*16 seconds for port to be in exp_state state   */
BOOLEAN wait_state(int socket, int exp_state)
{
int i;
int state;

    for (i=0; i<16; i++)
    {
        if ( (state = socket_state(socket)) == exp_state )
            return(TRUE);

        form_str_int2(display_str, "waiting for state, loop,act state = ", 
                     i, state);
        tm_puts( display_str);

        ks_sleep((word)(20 * ks_ticks_p_sec()));
    }

    return(TRUE);
}

BOOLEAN check_ka(int socket, word time)
{
PTCPPORT port;

    port = (PTCPPORT)sock_to_port(socket);
    if (!port)
    {
        form_str(display_str, "check_ka - illegal socket number"); 
        check_error();
        return(FALSE);
    }

    if (port->intime >= time)
    {
        form_str_dint2(display_str, "check_ka - intime incorrect: exp(<), act = ", 
                     (dword)time, port->intime);
        check_error();
        return(FALSE);
    }
    return(TRUE);
}


/* ************************************************************   */
void wait_check_closed(BOOLEAN ok_if_closed)
{
int i;

    for (i=0; i<16; i++)
    {
        ks_sleep((word)(20 * ks_ticks_p_sec()));
        
        if (check_tcp_lists(FALSE, ok_if_closed))
        {
            break;
        }
        form_str_int(display_str, "waiting for close to complete, loop = ", 
                     i);
        tm_puts( display_str);
    }

    /* either lists empty or loop timed out so if timed out, report error   */
    check_tcp_lists(TRUE, ok_if_closed);
}

void wait_check_closed_read(int sock, BOOLEAN ok_if_closed)
{
int i;
unsigned long arg;
int fail_cnt;
PTCPPORT pport;

    fail_cnt = 0;
    for (i=0; i<16; i++)
    {
        ks_sleep((word)(20 * ks_ticks_p_sec()));
        
        /* empty out the input window; data in the input window will   */
        /* impede the socket from being freed                          */
        for (;;)
        {
            if (ioctlsocket(sock, FIONREAD, (unsigned long KS_FAR *)&arg) < 0) 
            {
                /* it is ok to fail - it probably means the socket   */
                /* has been freed which is what we are waiting for   */
                break;
            }
            if (arg == 0) /* this used to say (arg <= 0) but it's unsigned! */ 
                break;
            if (recv(sock, (PFCHAR)io_buf, MAX_LEN, 0) < 0)
            {
                DEBUG_ERROR("wait_check_closed_read: recv failed: errno = ",
                    STR1, xn_geterror_string(xn_getlasterror()), 0);
                pport = (PTCPPORT)sock_to_port(sock);
                if (pport)
                {
                    DEBUG_ERROR("                     : state, in.contain =",
                        EBS_INT2, pport->state, pport->in.contain);
                }
                DEBUG_ERROR("                        arg = ", EBS_INT1, arg, 0);
                fail_cnt++;
                if (fail_cnt >= 1)
                    break;
            }
        }
        if (check_tcp_lists(FALSE, ok_if_closed))
        {
            break;
        }
        form_str_int(display_str, "waiting for close to complete, loop = ", 
                     i);
        tm_puts( display_str);
    }

    /* either lists empty or loop timed out so if timed out, report error   */
    check_tcp_lists(TRUE, ok_if_closed);
}

/* ************************************************************             */
/* checks a TCP list (active, listen etc) and returns TRUE if it            */
/* is empty and FALSE if it is not; if it is not empty and call_check_error */
/* is true it prints an error messaga                                       */
BOOLEAN check_emptylist(POS_LIST tcp_list, BOOLEAN call_check_error)
{
PTCPPORT port;
BOOLEAN  ret_val;
#if (SYNC_WITH_TCP)
int non_empty_ctr = 0;
#endif

    ret_val = TRUE;
    port = (PTCPPORT)tcp_list;
    while (port)
    {
#if (SYNC_WITH_TCP)
        /* if regression test sync port is in the port list that is   */
        /* ok                                                         */
        if ( (non_empty_ctr < 1) && 
             (port->out_template.tcp_source == net2hs(SYNC_GT_PORT)) )
        {
            non_empty_ctr++;
            port = (PTCPPORT)os_list_next_entry_off(tcp_list, (POS_LIST)port,
                                                    ZERO_OFFSET);
            continue;
        }
#endif
        ret_val = FALSE;
        if (call_check_error)
        {
            form_str_int2(display_str, "ERROR: check_emptylist - list not empty - state,index = ", 
                    port->state, port->ap.ctrl.index);
            tm_puts( display_str);
        }
#if defined(DEBUG_CLOSE)
        DEBUG_ERROR("port in state, port flags = ", 
            EBS_INT2, port->state, port->ap.port_flags);
#endif
        port = (PTCPPORT)os_list_next_entry_off(tcp_list, (POS_LIST)port,
                                                ZERO_OFFSET);
    }
    return(ret_val);
}

/* checks all TCP lists (i.e. active, listen etc) to make sure they are empty   */
/* this is used for 2 different reasons:                                        */
/*   - to check while waiting until they are empty (call_check_error = FALSE)   */
/*   - to report and error if they are not empty (call_check_error = TRUE)      */
/* if the parameter ok_if_close will consider a list empty if it only           */
/* contains sockets in the CLOSED state                                         */
BOOLEAN check_tcp_lists(BOOLEAN call_check_error, BOOLEAN ok_if_closed)
{
BOOLEAN ret_val;

    ret_val = TRUE;

#if (INCLUDE_TCP)
    DEBUG_LOG("check root_tcp_listen_list", LEVEL_2, NOVAR, 0, 0);
    if (!check_emptylist(root_tcp_lists[LISTEN_LIST], call_check_error))
    {
#if defined(DEBUG_CLOSE)
        DEBUG_ERROR("LISTEN list not empty", NOVAR, 0, 0);
#endif
        ret_val = FALSE;
        if (call_check_error)
        {
            form_str(display_str, "ERROR: TCP listen list (displayed above) was not empty");
            check_error();
        }
    }

    DEBUG_LOG("check root_tcp_active_list", LEVEL_2, NOVAR, 0, 0);
    if (!check_emptylist(root_tcp_lists[ACTIVE_LIST], call_check_error))
    {
#if defined(DEBUG_CLOSE)
        DEBUG_ERROR("ACTIVE list not empty", NOVAR, 0, 0);
#endif
        if (!ok_if_closed || !check_active_tcp_list())
        {
            ret_val = FALSE;
            if (call_check_error)
            {
                form_str(display_str, "ERROR: TCP active list (displayed above) was not empty");
                check_error();
            }
        }
    }

    DEBUG_LOG("check root_tcp_socket_list", LEVEL_2, NOVAR, 0, 0);
    if (!check_emptylist(root_tcp_lists[SOCKET_LIST], call_check_error))
    {
        ret_val = FALSE;
        if (call_check_error)
        {
            form_str(display_str, "ERROR: TCP socket list (displayed above) was not empty");
            check_error();
        }
    }
#endif
    return(ret_val);
}
    
#if (INCLUDE_TCP)
/* returns TRUE if ther are only sockets in the closed state on the TCP   */
/* active list; returns FALSE if there are any sockets on the active      */
/* list which are not in the CLOSED state                                 */
BOOLEAN check_active_tcp_list(void)
{
PTCPPORT port;
#if (SYNC_WITH_TCP)
int non_empty_ctr = 0;
#endif

    port = (PTCPPORT)root_tcp_lists[ACTIVE_LIST];
    while (port)
    {
#if (SYNC_WITH_TCP)
        /* if regression test sync port is in the port list that is   */
        /* ok                                                         */
        if ( (non_empty_ctr < 1) && 
             (port->out_template.tcp_source == net2hs(SYNC_GT_PORT)) )
        {
            non_empty_ctr++;
            port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[ACTIVE_LIST], 
                                                    (POS_LIST)port,
                                                    ZERO_OFFSET);
            continue;
        }
#endif
        if (port->state != TCP_S_CLOSED)
        {
#if defined(DEBUG_CLOSE)
            DEBUG_ERROR("ACTIVE_LIST not closed: state = ", EBS_INT1, port->state, 0);
#endif
            return(FALSE);
        }

        port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[ACTIVE_LIST], 
                                                (POS_LIST)port,
                                                ZERO_OFFSET);
    }
tm_puts( "ACTIVE_LIST all are closed");
    return(TRUE);
}
#endif

/* ************************************************************   */
/* checks if routing table to make sure use count is 0 and        */
/* prints error message if it is not                              */
BOOLEAN check_rt(void)
{
#if (INCLUDE_ROUTING_TABLE)
int    i;
PROUTE prt;
int exp_cnt = 0;

    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

#if (INCLUDE_RT_LOCK)
#if (INCLUDE_TCP && SYNC_WITH_TCP)
        /* 1 TCP socket in system for sync socket   */
        exp_cnt++;
#endif
#if (CONSOLE_DEVICE==CONDEV_TELNET)
        /* 1 TCP socket in system for TELNET socket   */
        exp_cnt++;
#endif
        /* if entry is valid check it's use count   */
        if ( !RT_FREE(prt) && (prt->rt_usecnt != exp_cnt) &&
             (prt->rt_usecnt != 0) )
        {
            DEBUG_LOG("RT ERROR", LEVEL_2, RT_ENTRY, i, 0);
            form_str_int(display_str, "ERROR: RT entry use cnt = ",
                prt->rt_usecnt);
            check_error();
            return(FALSE);
        }
#endif
    }
#endif
    return(TRUE);
}


/* ********************************************************************   */
/* make sure semaphores are not claimed (i.e. will hang if claimed)       */
void check_sems(void)
{
    /* ******   */
    form_str(display_str, "CHECK_SEM - claim TCP sem");
    tm_puts( display_str);

    OS_CLAIM_TCP(0x1000);
    OS_RELEASE_TCP();

    /* ******   */
    form_str(display_str, "CHECK_SEM - claim UDP sem");
    tm_puts( display_str);

    OS_CLAIM_UDP(0x1000);
    OS_RELEASE_UDP();

    form_str(display_str, "CHECK_SEM - both sem tests passed");
    tm_puts( display_str);
}

/* ************************************************************   */
/* counts entries on a POS_LIST                                   */
int list_count(POS_LIST head) /*__fn__*/
{
int      list_cnt;
POS_LIST entry;

    list_cnt = 0;
    entry = head;

    /* if list empty   */
    if (!head)
        return(list_cnt);

    /* count entries on list; circular list so at end when next=first   */
    do
    {
        list_cnt++;
        entry = entry->pnext;
    }
    while (entry != head);

    return(list_cnt);
}


/* general checking routine to run after every test   */
/* returns FALSE if an error was detected             */
BOOLEAN check_general(void)
{
    /* check routing table entries   */
    if (!check_rt())
        return(FALSE);

    return(TRUE);
}

/* ********************************************************************   */
/* MULTICAST TESTS                                                        */
/* ********************************************************************   */
void display_mcasts(int iface_no)
{
PIFACE pi;
int i;

    pi = tc_ino2_iface(iface_no, DONT_SET_ERRNO);
    if (!pi)
    {
        tm_puts( "display_mcasts - interface not open");
    }

    form_str_int(display_str, "*** MULTICAST TABLE - interface ***", iface_no);
    tm_puts( display_str);
    for (i=0; i < pi->mcast.lenmclist; i++)
    {
        DEBUG_ERROR("", PKT, &(pi->mcast.mclist[i*ETH_ALEN]), 6);
        form_str_int(display_str, "    number users = ", pi->mcast.mcast_cnt[i]);
        tm_puts( display_str);
    }
}

#if (MCAST_TEST)
void check_mcasts(int iface_no, PFBYTE ipaddrs, int num_addrs)
{
PIFACE pi;
int i;
byte ether_addr[ETH_ALEN];
byte ip_all_hosts[IP_ALEN] = {224, 0, 0, 1};
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
BOOLEAN found_all_hosts;
#endif

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
    num_addrs++;    /* account for the ALL HOSTS GROUP */
#endif
    pi = tc_ino2_iface(iface_no, DONT_SET_ERRNO);
    if (!pi)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "display_mcasts - interface not open");
        do_exit();
    }

    if (pi->mcast.lenmclist != num_addrs)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        form_str_int2(display_str, "check_mcasts: num entries incorrect - act, exp = ",
            pi->mcast.lenmclist, num_addrs);
        tm_puts( display_str);
        display_mcasts(iface_no);
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
    found_all_hosts = FALSE;
#endif
    for (i=0; i < pi->mcast.lenmclist; i++)
    {
        if (!tc_cmp4(&(pi->mcast.mclist_ip[i][0]), ipaddrs, 4))
        {
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
            /* for IGMP one of the entries is the ALL HOSTS GROUP   */
            /* NOTE: doesn't check ether but we know the conversion */
            /*       works from the other tests                     */
            if (tc_cmp4(&(pi->mcast.mclist_ip[i][0]), ip_all_hosts, 4) &&
                !found_all_hosts)
            {
                found_all_hosts = TRUE;
                continue;
            }
#endif
            display_mcasts(interface_no);
            form_str_int(display_str, "check_mcast: i = ", i);
            tm_puts( display_str);
            DEBUG_ERROR("check_mcast: bad IP addr ", IPADDR, 
                &(pi->mcast.mclist_ip[i][0]), 0);
            DEBUG_ERROR("           : exp IP addr ", IPADDR, ipaddrs, 0);
            promptstring("Press Enter to continue or x to exit: ", 
                (PFCHAR)io_buf);
            if (io_buf[0] == 'x')
                do_exit();
            break;
        }
        ETHER_MAP_IP_MULTICAST(ipaddrs, ether_addr);
        if (!tc_comparen(&(pi->mcast.mclist[i*ETH_ALEN]), ether_addr, 6))
        {
            display_mcasts(interface_no);
            form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
                mcast_group, mcast_test);
            tm_puts( display_str);
            form_str_int(display_str, "check_mcast: i = ", i);
            tm_puts( display_str);
            DEBUG_ERROR("check_mcast: bad ETH addr = ", PKT, 
                &(pi->mcast.mclist[i*ETH_ALEN]), 6);
            DEBUG_ERROR("           : exp IP addr = ", PKT, ether_addr, 6);
            promptstring("Press Enter to continue or x to exit: ", 
                (PFCHAR)io_buf);
            if (io_buf[0] == 'x')
                do_exit();
            break;
        }
        ipaddrs += 4;
    }
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
    if (!found_all_hosts)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "check_mcast: ALL HOSTS GROUP address not found");
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }
#endif
}

void do_mcast_test(void)
{
PFBYTE  p;
byte mbuf[4*IP_ALEN];
byte p0[4];
byte p1[4];
byte p2[4];
byte p3[4];
int iface_no;
int option_value;
int i;        
    /* ---------------------------------------------------------------   */
    /* two groups where:                                                 */
    /*   group 1 the interface is specified                              */
    /*   group 2 default interface is used                               */
    for (mcast_group = 1; mcast_group <= 2; mcast_group++)
    {
    if (mcast_group == 1)
        iface_no = interface_no;
    else
    {
        iface_no = -1;
        option_value = 1;   
        if (xn_interface_opt(interface_no, IO_DEFAULT_MCAST, 
                             (PFCHAR)&option_value, sizeof(int)) < 0)
        {
            tm_puts( "xn_interface_opt: IO_DEFAULT_MCAST failed");
        }               
    }

    /* ---------------------------------------------------------------   */
    mcast_test = 1;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    p = (PFBYTE) mbuf;
    /* 
        Set the following multicast table:
                   IP ADDRESS              ETHER ADDRESS
                   ----------              -------------
        p0 - 224.100.1.1 = E0 64 01 01 -> 01 00 5E 64 01 01
        p1 - 224.1.100.1 = E0 01 64 01 -> 01 00 5E 01 64 01
        p2 - 224.1.1.100 = E0 01 01 64 -> 01 00 5E 01 01 64
        p3 - 225.1.1.100 = E1 01 01 64 -> 01 00 5E 01 01 64
        The board should accept all of these ip addresses 
        NOTE: these address should correspond to mc1_ip_address etc
    */
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 1, 224, 1, 100, 1)      /* p1 */
    SETMCASTADDR(p, 2, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 3, 225, 1, 1, 100)      /* p3 */
    if (!xn_interface_mcast(iface_no, p, 4, SET_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Set mcast failed");
        return;
    }
    check_mcasts(interface_no, p, 4);

    /* ---------------------------------------------------------------   */
    /* set up individual IP addresses                                    */
    SETMCASTADDR(p0, 0, 224, 100, 1, 1)
    SETMCASTADDR(p1, 0, 224, 1, 100, 1)
    SETMCASTADDR(p2, 0, 224, 1, 1, 100)
    SETMCASTADDR(p3, 0, 225, 1, 1, 100)

    /* ---------------------------------------------------------------   */
    /* delete p1                                                         */
    mcast_test = 2;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    if (!xn_interface_mcast(iface_no, p1, 1, DELETE_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Delete mcast failed");
        return;
    }
    tm_puts( "p1 deleted - (p0, p2, p3)");
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 1, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 2, 225, 1, 1, 100)      /* p3 */
    check_mcasts(interface_no, p, 3);

    /* ---------------------------------------------------------------   */
    /* delete p3                                                         */
    mcast_test = 3;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    if (!xn_interface_mcast(iface_no, p3, 1, DELETE_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Delete mcast failed");
        return;
    }
    tm_puts( "p3 deleted - (p0, p2)");
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 1, 224, 1, 1, 100)      /* p2 */
    check_mcasts(interface_no, p, 2);

    /* ---------------------------------------------------------------   */
    /* add p1                                                            */
    mcast_test = 4;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    if (!xn_interface_mcast(iface_no, p1, 1, ADD_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Delete mcast failed");
        return;
    }
    tm_puts( "p1 added - (p0, p2, p1)");
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 1, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 2, 224, 1, 100, 1)      /* p1 */
    check_mcasts(interface_no, p, 3);

    /* ---------------------------------------------------------------   */
    /* delete p1, p0                                                     */
    mcast_test = 5;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    SETMCASTADDR(p, 0, 224, 1, 100, 1)      /* p1 */
    SETMCASTADDR(p, 1, 224, 100, 1, 1)      /* p0 */
    if (!xn_interface_mcast(iface_no, p, 2, DELETE_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Delete mcast failed");
        return;
    }
    tm_puts( "p0,p1 deleted - (p2)");
    SETMCASTADDR(p, 0, 224, 1, 1, 100)      /* p2 */
    check_mcasts(interface_no, p, 1);

    /* ---------------------------------------------------------------   */
    /* add illegal entry {224,0,0,0}                                     */
    mcast_test = 6;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    SETMCASTADDR(p, 0, 224, 0, 0, 0)    /* illegal address */
    if (xn_interface_mcast(iface_no, p, 1, ADD_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "ADD mcast worked-should have been illegal entry");
        return;
    }
    exp_errno = EFAULT;
    if (xn_getlasterror() != exp_errno)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        form_str_int2(display_str,  " errno is incorrect: exp, act = ", 
            exp_errno, xn_getlasterror());
        tm_puts( display_str);
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }
    tm_puts( "illegal entry - (p2)");
    SETMCASTADDR(p, 0, 224, 1, 1, 100)      /* p2 */
    check_mcasts(interface_no, p, 1);

    /* ---------------------------------------------------------------   */
    /* add non-multicast entry {205,161,8,10}                            */
    mcast_test = 7;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    SETMCASTADDR(p, 0, 205, 161, 8, 10)  /* illegal multicast address */
    if (xn_interface_mcast(iface_no, p, 1, ADD_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "ADD mcast worked-should have been illegal entry");
        return;
    }
    exp_errno = EFAULT;
    if (xn_getlasterror() != exp_errno)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        form_str_int2(display_str,  " errno is incorrect: exp, act = ", 
            exp_errno, xn_getlasterror());
        tm_puts( display_str);
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }
    tm_puts( "illegal entry - (p2)");
    SETMCASTADDR(p, 0, 224, 1, 1, 100)      /* p2 */
    check_mcasts(interface_no, p, 1);

    /* ---------------------------------------------------------------   */
    /* add p0, p3, p1                                                    */
    mcast_test = 8;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 1, 225, 1, 1, 100)      /* p3 */
    SETMCASTADDR(p, 2, 224, 1, 100, 1)      /* p1 */
    if (!xn_interface_mcast(iface_no, p, 3, ADD_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Delete mcast failed");
        return;
    }
    tm_puts( "p0,p3,p1 added - (p2, p0, p3, p1)");
    SETMCASTADDR(p, 0, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 1, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 2, 225, 1, 1, 100)      /* p3 */
    SETMCASTADDR(p, 3, 224, 1, 100, 1)      /* p1 */
    check_mcasts(interface_no, p, 4);

    /* ---------------------------------------------------------------   */
    /* add p1 - error table full                                         */
    mcast_test = 9;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    if (xn_interface_mcast(iface_no, p1, 1, ADD_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "ADD mcast worked-table should have been full");
        return;
    }
    exp_errno = EMCASTFULL;
    if (xn_getlasterror() != exp_errno)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        form_str_int2(display_str,  " errno is incorrect: exp, act = ", 
            exp_errno, xn_getlasterror());
        tm_puts( display_str);
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }
    tm_puts( "p1 added (full) - (p2, p0, p3, p1)");
    SETMCASTADDR(p, 0, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 1, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 2, 225, 1, 1, 100)      /* p3 */
    SETMCASTADDR(p, 3, 224, 1, 100, 1)      /* p1 */
    check_mcasts(interface_no, p, 4);
    exp_errno = 0;

    /* ---------------------------------------------------------------   */
    /* delete px - entry does not exist                                  */
    mcast_test = 10;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    SETMCASTADDR(p, 0, 224, 1, 1, 101)      /* px */
    if (xn_interface_mcast(iface_no, p, 1, DELETE_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Delete mcast failed-entry should not be found");
        return;
    }
    exp_errno = EMCASTNOTFOUND;
    if (xn_getlasterror() != exp_errno)
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        form_str_int2(display_str, "errno incorrect: exp, act = ", 
            exp_errno, xn_getlasterror());
        tm_puts( display_str);
        promptstring("Press Enter to continue or x to exit: ", 
            (PFCHAR)io_buf);
        if (io_buf[0] == 'x')
            do_exit();
    }
    tm_puts( "p1 added (full) - (p2, p0, p3, p1)");
    SETMCASTADDR(p, 0, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 1, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 2, 225, 1, 1, 100)      /* p3 */
    SETMCASTADDR(p, 3, 224, 1, 100, 1)      /* p1 */
    check_mcasts(interface_no, p, 4);
    exp_errno = 0;

    /* ---------------------------------------------------------------   */
    /* CLEAR MCAST LIST                                                  */
    mcast_test = 11;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    if (!xn_interface_mcast(iface_no, mc1_ip_address, 0, 
                            CLEAR_ENTRY))
    {
        tm_puts( "MULTICAST TEST - clear multicast interface FAILED!!!!");
    }
    check_mcasts(interface_no, p, 0);

    }   /* end of loop thru groups 1 and 2 */

    /* ---------------------------------------------------------------   */
    /* GROUP 3                                                           */
    /* ---------------------------------------------------------------   */

    mcast_group = 3;

    /* ---------------------------------------------------------------   */
    /* default interface (-1) but interface option not set               */
    mcast_test = 1;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    option_value = 0;   /* turn off default value */
    if (xn_interface_opt(interface_no, IO_DEFAULT_MCAST, 
                         (PFCHAR)&option_value, sizeof(int)) < 0)
    {
        tm_puts( "xn_interface_opt: IO_DEFAULT_MCAST failed");
    }               

    p = (PFBYTE) mbuf;
    /* 
        Set the following multicast table:
                   IP ADDRESS              ETHER ADDRESS
                   ----------              -------------
        p0 - 224.100.1.1 = E0 64 01 01 -> 01 00 5E 64 01 01
        p1 - 224.1.100.1 = E0 01 64 01 -> 01 00 5E 01 64 01
        p2 - 224.1.1.100 = E0 01 01 64 -> 01 00 5E 01 01 64
        p3 - 225.1.1.100 = E1 01 01 64 -> 01 00 5E 01 01 64
        The board should accept all of these ip addresses 
        NOTE: these address should correspond to mc1_ip_address etc
    */
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    SETMCASTADDR(p, 1, 224, 1, 100, 1)      /* p1 */
    SETMCASTADDR(p, 2, 224, 1, 1, 100)      /* p2 */
    SETMCASTADDR(p, 3, 225, 1, 1, 100)      /* p3 */
    if (xn_interface_mcast(-1, p, 4, SET_ENTRY))
    {
        form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
            mcast_group, mcast_test);
        tm_puts( display_str);
        tm_puts( "Set mcast should have failed");
        return;
    }
    check_mcasts(interface_no, p, 0);

    /* ---------------------------------------------------------------       */
    /* GROUP 4                                                               */
    /* ---------------------------------------------------------------       */

    mcast_group = 4;

    /* ---------------------------------------------------------------       */
    /* add p1 - 10 times                                                     */
    mcast_test = 1;
    form_str_int2(display_str, "MULTICAST TEST: group, test = ", 
        mcast_group, mcast_test);
    tm_puts( display_str);

    if (!xn_interface_mcast(iface_no, mc1_ip_address, 0, 
                            CLEAR_ENTRY))
    {
        tm_puts( "MULTICAST TEST - clear multicast interface FAILED!!!!");
    }
    check_mcasts(iface_no, p, 0);

    mcast_test = 2;
    for (i=0; i<10; i++)
    {
        SETMCASTADDR(p, 0, 224, 1, 100, 1)      /* p1 */
        if (!xn_interface_mcast(iface_no, p1, 1, ADD_ENTRY))
        {
            form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
                mcast_group, mcast_test);
            tm_puts( display_str);
            tm_puts( "Delete mcast failed");
            return;
        }
        tm_puts( "p1 added - (p1)");
        SETMCASTADDR(p, 0, 224, 1, 100, 1)      /* p1 */
        check_mcasts(iface_no, p, 1);
    }
    mcast_test = 3;
    for (i=0; i<10; i++)
    {
        if (!xn_interface_mcast(iface_no, p1, 1, DELETE_ENTRY))
        {
            form_str_int2(display_str, "MULTICAST TEST FAILURE: group, test = ", 
                mcast_group, mcast_test);
            tm_puts( display_str);
            tm_puts( "Delete mcast failed");
            return;
        }
        tm_puts( "p1 added - (p1)");
        SETMCASTADDR(p, 0, 224, 1, 100, 1)      /* p1 */
        if (i < 9)
            check_mcasts(iface_no, p, 1);
        else
            check_mcasts(iface_no, p, 0);
    }
}
#endif

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
void igmp_send_query(void);
#if (INCLUDE_IGMP_V2)
void igmp_send_v2_query(void);
#endif
BOOLEAN do_reg_read_select_to(int socket_no, word to);
BOOLEAN wait_report(int socket_no, word wait_time, PFBYTE mcast_addr);
void igmp_setup_ip_header(DCU msg, PIFACE pi, PFBYTE dest_ip);
void igmp_send_report(PIFACE pi, PFBYTE ip_addr);

void igmp_router_test(void)                             /* __fn__ */
{
PFBYTE  p;
PFBYTE  p1;
byte mbuf[4*IP_ALEN];
byte mbuf1[4*IP_ALEN];
int socket_no;
struct sockaddr_in sin;
BOOLEAN res;
PIFACE pi;
byte ip_all_hosts[4] = {224, 0, 0, 1};
#if (DEBUG_IGMP)
int i;
#endif

    pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
    if (!pi)
    {
        tm_puts( "igmp_router_test - interface not open");
        return;
    }

    /* router must be listening on the same multicast address   */
    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    if (!xn_interface_mcast(interface_no, p, 1, ADD_ENTRY))
    {
        tm_puts( "igmp_router_test - mcast add failure");
        return;
    }

    /* add ALL HOST GROUP IP address to routing table so can send   */
    /* to it                                                        */
    /* 0 means not gw, -1 means use metric for interface            */
    if (xn_rt_add((PFBYTE)ip_all_hosts, ip_ffaddr, 
                0, -1,
                interface_no, RT_INF))
    {
        tm_puts( "igmp_router_test - rt_add failed");
        check_error();
        return;
    }    

    /* ******                                      */
    /* set up RAW socket to listen for all queries */

    /* Allocate a socket   */
    if ( (socket_no = socket(AF_INET, SOCK_RAW, PROTIGMP)) < 0 ) 
    {
        form_str(display_str, "Can\'t Allocate RAW Socket");
        check_error();
        do_exit();
    }

    /* Bind it to socket # my_port_no, ip address   */
    sin.sin_family = AF_INET;
    sin.sin_port = 0;       /* not used for raw */
    tc_movebytes((PFBYTE)&sin.sin_addr, (PFBYTE)zero_ip_address, 4);
    if (bind(socket_no, (PSOCKADDR)&sin, sizeof(sin)) < 0)
    {
        form_str(display_str, "Bind Failed");
        check_error();
        do_exit();
    }

#if (DEBUG_IGMP)
    /* cancel report_timers for router, doesn't need to send report 2nd time   */
    for (i = 0; i < pi->mcast.lenmclist; i++)
        pi->mcast.report_timer[i] = 0;
#endif

    /* the router needs to be running first; let host know it is running   */
    send_gt_sync();

    /* ---------------------------------------------------------------   */
    mcast_test = 1;

    /* wait for a report   */
    res = wait_report(socket_no, RTIP_INF, p);
    if (!res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "report 1 not received");
        return;
    }
#if (DEBUG_IGMP)   
    /*wait for the 2nd report which should be sent when a host joins a group   */
    res = wait_report(socket_no, 20, p);
    if (!res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "report2 not received");
        return;
    }
#endif
    tm_puts( "IGMP ROUTER: - test 1 passed");

    /* ---------------------------------------------------------------   */
    mcast_test = 2;

    send_gt_sync();

    /* send a QUERY   */
    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    igmp_send_query();

    /* wait for a report   */
    res = wait_report(socket_no, 30, p);    /* was 15 seconds */
    if (!res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "report not received");
        return;
    }

    /* only one report is expected   */
    res = wait_report(socket_no, 20, p);
    if (res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "extra report received");
        return;
    }
    tm_puts( "IGMP ROUTER: - test 2 passed");

    /* ---------------------------------------------------------------   */
    mcast_test = 3;

    send_gt_sync();

    /* send a QUERY   */
    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    igmp_send_query();

    /* send a report which will cause client to not send a report   */
    /* NOTE: timer on remote host is variable so this test could    */
    /*       fail once in a while                                   */
    igmp_send_report(pi, p);

    /* no report is expected   */
    res = wait_report(socket_no, 20, p);
    if (res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "extra report received");
        return;
    }
    tm_puts( "IGMP ROUTER: - test 3 passed");

    /* ---------------------------------------------------------------   */
    mcast_test = 4;

    send_gt_sync();

    /* send a QUERY   */
    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */
    igmp_send_query();

    /* send report to a different mcast addr;   */
    /* should still get report from remote      */
    p1 = (PFBYTE) mbuf1;
    SETMCASTADDR(p1, 0, 224, 1, 100, 1)
    igmp_send_report(pi, p1);

    /* wait for a report   */
    res = wait_report(socket_no, 15, p);
    if (!res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "report not received");
        return;
    }

    /* only one report is expected   */
    res = wait_report(socket_no, 20, p);
    if (res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "extra report received");
        return;
    }
    tm_puts( "IGMP ROUTER: - test 4 passed");

#if (INCLUDE_IGMP_V2)
    /* Tests above depend on INCLUDE_IGMP or INCLUDE_IGMP_V2 being set   */
    /* For IGMP_V2, tests are for a V2 host with a V1 Router             */

    /* Start of tests specific to Version 2                            */
    /* --------------------------------------------------------------- */

    mcast_test = 5;  /* V2 Host with V2 Router general query */

    send_gt_sync();

    /* send a QUERY   */
    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)              /* p0 */
    igmp_send_v2_query();

    /* wait for a report   */
    res = wait_report(socket_no, 15, p);
    if (!res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
    tm_puts( "report not received");
        return;
    }

    /* only one report is expected   */
    res = wait_report(socket_no, 20, p);
    if (res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
    tm_puts( "extra report received");
        return;
    }
    tm_puts( "IGMP ROUTER: - test 5 passed");


    /* ---------------------------------------------------------------   */
    mcast_test = 6;    /*   V2 Host with V2 Router specific query */

    send_gt_sync();

    /* send a QUERY   */
    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)              /* p0 */
    igmp_send_v2_query();

    /* wait for a report   */
    res = wait_report(socket_no, 15, p);
    if (!res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "report not received");
        return;
    }

    /* only one report is expected   */
    res = wait_report(socket_no, 20, p);
    if (res)
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "extra report received");
        return;
    }
    tm_puts( "IGMP ROUTER: - test 6 passed");


#endif /* INCLUDE_IGMP_V2 */

    /* ---------------------------------------------------------------   */
    /* we are done                                                       */
    send_gt_sync();

    if (!xn_interface_mcast(interface_no, mc1_ip_address, 0, 
                            CLEAR_ENTRY))
    {
        tm_puts( "MULTICAST ROUTER - clear multicast interface FAILED!!!!");
    }

    /* close the raw socket   */
    closesocket(socket_no);
}

void igmp_host_test(void)                             /* __fn__ */
{
PFBYTE  p;
byte mbuf[4*IP_ALEN];
#if (IGMP_SOCK_TEST)
struct ip_mreq mcreq;
byte mcreq_ip_addr[IP_ALEN] = {224, 100, 1, 1};
#endif
int socket_no;

    /* make sure the igmp router is running first   */
    wait_gt_sync();   

    p = (PFBYTE) mbuf;
    SETMCASTADDR(p, 0, 224, 100, 1, 1)      /* p0 */

#if (!IGMP_SOCK_TEST)
    /* NOTE: this is taken out since it is now done by setsockopt   */

    /* add multicast IP address to routing table so can send   */
    /* reports to the multicast address                        */
    /* 0 means not gw, -1 means use metric for interface       */
    if (xn_rt_add((PFBYTE)p, ip_ffaddr, 
                  0, -1,
                  interface_no, RT_INF))
    {
        tm_puts( "igmp_host_test - rt_add failed");
        check_error();
        return;
    }    
#endif

    if ( (socket_no = socket(AF_INET, SOCK_DGRAM, 0)) < 0 )
    {
        tm_puts("igmp_host_test - Can\'t Allocate Socket");
        check_error();
        return;
    }

    /* ---------------------------------------------------------------   */
    mcast_test = 1;

#if (IGMP_SOCK_TEST)
    /* ******   */
#if (1)
    tc_mv4(&mcreq.imr_multiaddr.s_un.s_addr, mcreq_ip_addr, IP_ALEN);
#else
    mcreq.imr_multiaddr.s_un.s_addr = 0x010164E0; /* network byte order for little endian */
#endif

    mcreq.imr_interface.s_un.s_un_b.s_b1 = my_ip_address[0];
    mcreq.imr_interface.s_un.s_un_b.s_b2 = my_ip_address[1];
    mcreq.imr_interface.s_un.s_un_b.s_b3 = my_ip_address[2];
    mcreq.imr_interface.s_un.s_un_b.s_b4 = my_ip_address[3];

    /* send report to IGMP router   */
    if ((setsockopt(socket_no, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&mcreq,
                    sizeof(mcreq))) == -1)
#else
    if (!xn_interface_mcast(interface_no, p, 1, SET_ENTRY))
#endif
    {
        form_str_int(display_str, "mcast_test failure: test = ", mcast_test);
        tm_puts( display_str);
        tm_puts( "Set mcast failed");
        return;
    }
    tm_puts( "IGMP HOST: - test 1 passed");

    /* ---------------------------------------------------------------   */
    /* nothing to do; just respond to queries                            */
    mcast_test = 2;
    wait_gt_sync();   
    tm_puts( "IGMP HOST: - test 2 passed");

    /* ---------------------------------------------------------------   */
    /* nothing to do; just respond to queries                            */
    mcast_test = 3;
    wait_gt_sync();   
    tm_puts( "IGMP HOST: - test 3 passed");

    /* ---------------------------------------------------------------   */
    /* nothing to do; just respond to queries                            */
    mcast_test = 4;
    wait_gt_sync();   
    tm_puts( "IGMP HOST: - test 4 passed");

#if (INCLUDE_IGMP_V2)
    /* ---------------------------------------------------------------   */
    /* nothing to do; just respond to queries                            */
    mcast_test = 5;
    wait_gt_sync();   
    tm_puts( "IGMP HOST: - test 5 passed");


    /* ---------------------------------------------------------------   */
    /* nothing to do; just respond to queries                            */
    mcast_test = 6;
    wait_gt_sync();   
    tm_puts( "IGMP HOST: - test 6 passed");
#endif /*INCLUDE_IGMP_V2 */

    /* ---------------------------------------------------------------   */
    /* wait for done signal                                              */
    wait_gt_sync();   
    if (!xn_interface_mcast(interface_no, mc1_ip_address, 0, 
                            CLEAR_ENTRY))
    {
        tm_puts( "MULTICAST IGMP HOST - clear multicast interface FAILED!!!!");
    }
}

void igmp_send_query(void)
{
DCU msg;
PIGMPPKT igmp;
PIFACE pi;
byte ip_all_hosts[IP_ALEN]  = {0xe0, 0, 0, 1};

    pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
    if (!pi)
    {
        tm_puts( "igmp_send_query - interface not open");
        return;
    }

    if ( (msg = ip_alloc_packet((PANYPORT)0, IGMP_TLEN_BYTES, 0, 
                                 IGMP_ALLOC)) == (DCU)0 )
    {
        tm_puts( "ERROR(rtip) - tc_tcp_reset() - ip_alloc_packet failed");
        return;
    }

    igmp_setup_ip_header(msg, pi, ip_all_hosts);

    igmp = DCUTOIGMPPKT(msg);

#if (INCLUDE_IGMP_V2)
    igmp->igmp_type = IGMP_QUERY;
    igmp->igmp_max_resp_time = 0;
#else
    igmp->igmp_vertype = (2<<4) | (IGMP_QUERY);
    igmp->igmp_unused = 0;
#endif
    tc_mv4(igmp->igmp_ip_addr, ip_nulladdr, IP_ALEN);

    /* compute checksum   */
    igmp->igmp_chk = 0;
#if (INCLUDE_IGMP_V2)
    igmp->igmp_chk = tc_ip_chksum((PFWORD)&igmp->igmp_type, IGMP_HLEN);
#else
    igmp->igmp_chk = tc_ip_chksum((PFWORD)&igmp->igmp_vertype, IGMP_HLEN);
#endif

    /* Call netwrite to send it through - netwrite will discard it   */
    /* tbd - for this one only send to specified pi                  */
    tc_netwrite(pi, (PANYPORT) 0, msg, (PFBYTE)ip_all_hosts, NO_DCU_FLAGS, 0);
}

#if (INCLUDE_IGMP_V2)
void igmp_send_v2_query(void)
{
DCU msg;
PIGMPPKT igmp;
PIFACE pi;
byte ip_all_hosts[IP_ALEN]  = {0xe0, 0, 0, 1};
byte ip_testaddr[IP_ALEN] = {0xe0, 0x64, 1, 1};  /*224.100.1.1 */

    pi = tc_ino2_iface(interface_no, DONT_SET_ERRNO);
    if (!pi)
    {
        tm_puts( "igmp_send_query - interface not open");
        return;
    }

    if ( (msg = ip_alloc_packet((PANYPORT)0, IGMP_TLEN_BYTES, 0, 
                 IGMP_ALLOC)) == (DCU)0 )
    {
    tm_puts( "ERROR(rtip) - tc_tcp_reset() - ip_alloc_packet failed");
    return;
    }
        
    igmp_setup_ip_header(msg, pi, ip_all_hosts);

    igmp = DCUTOIGMPPKT(msg);

    igmp->igmp_type = IGMP_QUERY;
    igmp->igmp_max_resp_time = 100; /* 10 seconds */
    if (mcast_test == 6)    /* group specific query */
    {
        tc_mv4(igmp->igmp_ip_addr, ip_testaddr, IP_ALEN);
    }
    else
        tc_mv4(igmp->igmp_ip_addr, ip_nulladdr, IP_ALEN);

    /* compute checksum   */
    igmp->igmp_chk = 0;
    igmp->igmp_chk = tc_ip_chksum((PFWORD)&igmp->igmp_type, IGMP_HLEN);

    /* Call netwrite to send it through - netwrite will discard it   */
    /* tbd - for this one only send to specified pi                  */
    tc_netwrite(pi, (PANYPORT) 0, msg, (PFBYTE)ip_all_hosts, NO_DCU_FLAGS, 0);
}
#endif /* INCLUDE_IGMP_V2 */

BOOLEAN wait_report(int socket_no, word wait_time, PFBYTE mcast_addr)
{
struct sockaddr_in sin;
int sin_len;
int n_received;

    if (!do_reg_read_select_to(socket_no, wait_time))
        return(FALSE);

    /* read the IGMP packet   */
    sin_len = sizeof(sin);
#if (INCLUDE_IGMP_V2)
    n_received = recvfrom(socket_no, (PFCHAR)io_buf, IP_HLEN_BYTES+8+4, 0,  
                          (PSOCKADDR)&sin, (PFINT)&sin_len);  /* adjust for Router alert option */
#else
    n_received = recvfrom(socket_no, (PFCHAR)io_buf, IP_HLEN_BYTES+8, 0, 
                          (PSOCKADDR)&sin, (PFINT)&sin_len);
#endif
    if (n_received < 0)
    {
        DEBUG_ERROR("wait_report: recvfrom failed", NOVAR, 0, 0);
    }

    /* get the mcast addr out of the message (it should match mcast_addr)   */
#if (INCLUDE_IGMP_V2)
    if (!tc_cmp4((io_buf+IP_HLEN_BYTES+8), mcast_addr, 4)) /* adjust for IP Router Alert option */
#else
    if (!tc_cmp4((io_buf+IP_HLEN_BYTES+4), mcast_addr, 4))
#endif
    {
#if (INCLUDE_IGMP_V2)
        DEBUG_ERROR("wait_report: multicast addr mismatch - act", IPADDR, 
            io_buf+IP_HLEN_BYTES+4, 0);
#else
        DEBUG_ERROR("wait_report: multicast addr mismatch - exp", IPADDR, 
            mcast_addr, 0);
#endif
        DEBUG_ERROR("wait_report: multicast addr mismatch - act", IPADDR, 
            io_buf+IP_HLEN_BYTES+4, 0);
    }

    /* get IP address of sender   */
    getpeername(socket_no, (PSOCKADDR)&sin, (PFINT)&sin_len);
    DEBUG_ERROR("sender of report: ", IPADDR, (PFBYTE)(&(sin.sin_addr)), 0);
    return(TRUE);
}

BOOLEAN do_reg_read_select_to(int socket_no, word to)
{
fd_set fd_read;
timeval tmo; 

    FD_ZERO(&fd_read);
    FD_SET(socket_no, &fd_read);

    if (to == RTIP_INF)
    {
        if (select(1, (PFDSET)&fd_read, (PFDSET)0, (PFDSET)0, 
                   (PTIMEVAL)0) != 1)
        {
            return(FALSE);
        }
    }
    else
    {
        tmo.tv_sec = to;
        tmo.tv_usec = 0;
        if (select(1, (PFDSET)&fd_read, (PFDSET)0, (PFDSET)0, 
                   (PTIMEVAL)&tmo) != 1)
        {
            return(FALSE);
        }
    }
    return(TRUE);       /* packet is available */
}

#endif      /* INCLUDE_IGMP */

/* ********************************************************************   */
/* SOCKET OPTIONS TEST ROUTINES                                           */
/* ********************************************************************   */
void test_sockopt_int(int sock_no, int option, int value)
{
int set_val; 
int len;

    if ( setsockopt(sock_no, SOL_SOCKET, option, (PFCCHAR)&value, 
                    sizeof(int)) )
    {
        tm_puts( "setsockopt failed");
    }

    /* verify socket option set correctly   */
    len = sizeof(int);
    if (getsockopt(sock_no, SOL_SOCKET, option, (PFCHAR)&set_val, (PFINT)&len))
    {
        form_str(display_str, "GETSOCKOPT Failed");
        check_error();
    }

    if (set_val != value)
    {
        form_str_int2(display_str, "test_sock_opt failed: exp, act = ", 
            value, set_val);
        tm_puts( display_str);
    }
}

/* get the TCP or UDP default option for allocating a socket (defaults   */
/* changed by calling setsockopt with -1 for socket)                     */
int get_default_options(int protocol)
{
int default_opt;
int sock_no;
PANYPORT port;

    sock_no = socket(AF_INET, protocol, 0);
    if (sock_no < 0)
    {
        tm_puts( "do_tcp_sockopt_test - socket failed");
    }

    port = sock_to_port(sock_no);
    default_opt = port->options;
    closesocket(sock_no);
    return(default_opt);
}

BOOLEAN set_non_block(int sock, BOOLEAN on)
{
unsigned long arg;

    /* turn blocking off so accept will return an error if port not   */
    /* ready to accept                                                */
    if (on)
        arg = 1;   /* enable non-blocking mode */
    else
        arg = 0;   /* disble non-blocking mode (i.e set to blocking mode) */

    if (ioctlsocket(sock, FIONBIO, (unsigned long KS_FAR *)&arg) != 0)  /* all options off */
    {
        return(FALSE);
    }
    return(TRUE);
}

BOOLEAN wait_out_window_empty(int sock)
{
PTCPPORT pport;

    pport = (PTCPPORT)sock_to_port(sock);
    if (!pport)
        return(FALSE);

    for (;;)
    {
        if (pport->out.contain == 0)
            break;
        ks_sleep(ks_ticks_p_sec());
    }
    return(TRUE);
}

/* ********************************************************************   */
/* GETSOCKNAME TEST ROUTINE                                               */
/* ********************************************************************   */
/* wait for user input; called when error detected                        */
void wait_error(void)
{
byte io_buf[10];

    promptstring((PFCHAR)"ERROR DETECTED: press return to continue", 
        (PFCHAR)io_buf);
}

void test_getsockname(int socket_no, word my_port_no, int my_ip)
{
struct sockaddr_in sin;
struct sockaddr_in sin2;
byte exp_ip_addr[IP_ALEN];
int n;

    if (my_port_no != 0)
    {
        set_sin_ip((PSOCKADDR_IN )&sin, my_ip);
        tc_mv4(exp_ip_addr, (PFBYTE)&sin.sin_addr, IP_ALEN); 
        if (tc_cmp4(exp_ip_addr, ip_nulladdr, IP_ALEN))
            tc_mv4(exp_ip_addr, my_ip_address, 4);
    }
    else
        tc_mv4(exp_ip_addr, my_ip_address, 4);

    /* select is done, verify getsockname works   */
    n = sizeof(sin2);
    if (getsockname(socket_no, (PSOCKADDR) &sin2, (PFINT) &n) < 0)
    {
        tm_puts("getsockname failed");
        wait_error();
    }
    else if (!tc_cmp4((PFBYTE)&sin2.sin_addr, exp_ip_addr, 4))
    {
        DEBUG_ERROR("getsockname wrong ip addr: act ", IPADDR, &sin2.sin_addr, 0);
        DEBUG_ERROR("                           exp ", IPADDR, exp_ip_addr, 0);
        wait_error();
    }
    if (n != sizeof(sin2))
    {
        DEBUG_ERROR("getsockname size mismatch: exp: act ", EBS_INT2,
            sizeof(sin2), n);
        wait_error();
    }
}
