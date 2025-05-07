#ifndef __TCREG__
#define __TCREG__ 1


/* defines to turn off some of the tests; can be used if load image is   */
/* to large to run                                                       */
#define DO_REG_TCP      1
#define DO_REG_UDP      1
#define DO_REG_RAW      0
#define DO_REG_DNS      0
#define DO_REG_PPP      1
#define DO_REG_DHCPC    1       /* DHCP client */

#define TEST_LARGE_SEND 0       /* TCP: GROUP 1,2: TEST 16 */
                                /* DO NOT CHANGE   */

/* ********************************************************************   */
/* TCP/IP REGRESSION TEST                                                 */
/* ********************************************************************   */

/* ********************************************************************       */
/* There are two host/embedded methods to run this test:                      */
/* 1- embedded: no querying will be done (EMBEDDED_TARGET = 1, machine=2)     */
/*    host:     will query for interface, IP addresses, tests to run etc      */
/*              (EMBEDDED_TARGET = 0, machine=1)                              */
/* 2- embedded: user will be quered as to machine, interface and IP addresses */
/*              (EMBDEDDED_TARGET=0, machine=2)                               */
/*    host: user will be quered as to machine, interface, IP addresses,       */
/*          tests to run etc (EMBEDDED_TARGET = 0,machine=1)                  */
/* ********************************************************************       */
/* DATA WHICH MIGHT NEED MODIFYING                                            */
/* NOTE: DEFAULTS ETC. ALSO NEED TO BE SET UP IN OS_APP.H (in the shared      */
/*       application directory)                                               */

#define NT 1    /* PPP: set if testing against NT, i.e. just testing opening */
                /* of PPP connection but the regression test is not     */
                /* running on the NT so it will skip sending of TCP/UDP */
                /* packets                                              */


#define RTIP_INITIALIZED 0  /* set only if RTIP already initialized and */
                            /* interfaces are already opened   */

/* ********************************************************************   */
/* maximum number of packets which will fit in a TCP window;              */
/* the 4 is based on the configuration information for each interface     */
/* and the packet sizes the reg test sends                                */
#define NUM_PKTS_PER_WINDOW 4

/* number of times to loop for each test      */
/* NOTE: must correspond to other sides test) */
#define NUM_LOOPS_ONE      (1)
#define NUM_LOOPS_SHORT    (NUM_PKTS_PER_WINDOW+1)
#define NUM_LOOPS_SHORTEST (NUM_PKTS_PER_WINDOW-1)
#define NUM_LOOPS          (NUM_PKTS_PER_WINDOW+5)     

/* number of bytes to send for shorter tests   */
#define SHORT_LEN       50

/* number of bytes to send for frag tests; maybe want to cut this number   */
/* down if CFG_NPACKETS is cut down                                        */
#define FRAG_LEN        2000

#define TMEOUT_EXEC 3       /* number of seconds to wait to guarentee */
                            /* timeout routine has executed -              */
                            /* used as time to sleep after abort           */
                            /* to give timeout routine time to free socket */
                            /* and by keepalive tests                      */
                            /* was set to 1 but POLLOS needs 2             */
#define KA_WAIT_SECS (CFG_KA_RETRY+10)  
                            /* number of seconds to wait for keepalive to   */
                            /* be sent considering incrementing timeout     */
                            /* value to force sending them sooner           */

#if (INCLUDE_TCP)
#define SYNC_WITH_TCP 0     /* YOU MAY CHANGE THIS */
                            /* 1 means sync of tests (wait_gt_sync,         */
                            /* send_gt_sync) should use TCP instead of UDP) */
#else
#define SYNC_WITH_TCP 0     /* DO NOT CHANGE */
#endif


/* ******                                                          */
/* parameter values specifying send or sendto and recv or recvfrom */
#define SND    0x01
#define SNDTO  0x02
#define NOSND  0x04
#define RCV    0x08
#define RCVF   0x10
#define NORCV  0x20
#define NOSYNC 0x40         /* don't send or wait for a sync message */
#define ALL_SND (SND|SNDTO)
#define ALL_RCV (RCV|RCVF)

/* parameter to send/recv routines which specifies length of xfer should   */
/* be max possible                                                         */
#define MAX_LEN        -1
#define MAX_LEN_OPTION -2

#if (TEST_LARGE_SEND)
#define LARGE_BUFFER   0x10000      /* NOTE: 0x10000 only works for */
                                    /* protected mode since 0xffff     */
                                    /* is the largest int              */
#define MAX_XFER       LARGE_BUFFER /* max xfer size done by sockets */
#define NUM_LARGE_SEND 2
#else
#define MAX_XFER (1480*NUM_LOOPS)     /* max xfer size done by sockets */
#endif

/* parameter for ip address   */
#define NO_IP               0
#define WILD_IP             1
#define MY_IP               2
#define HIS_IP              3
#define BAD_IP              4
#define BROADCAST_IP        5
#define NET_BROADCAST_IP    6
#define MC1_IP              7
#define MC2_IP              8
#define MC3_IP              9
#define MC4_IP              10
#define MC_BAD_IP           11

/* parameter values for run_all_1 and run_all_2   */
#define TCP 1
#define UDP 2
#define RAW 4

/* parameter to tcp_sbla and tcp_udp_sbc   */
#define DO_NO_OPTIONS           0x0000 
#define DO_SELECT_CONNECT       0x0001
#define DO_SELECT               0x0002
#define DO_NO_COPY              0x0004
#define DO_REUSESOCK            0x0005
#define DO_MCAST_LOOP           0x0010
#define NO_MCAST_LOOP           0x0020
#define DO_REUSEADDR            0x0040
#define DO_PEEK                 0x0080  /* read but don't dequeue */
#define DO_TCP_TIMESTAMP        0x0100
#define DO_LOOSE_ROUTE_OPTION   0x0200  /* loose source route */
#define DO_TIMESTAMP_OPTION     0x0400  /* timestamp */
#define DO_RECORD_ROUTE_OPTION  0x0800  /* record route */
#define DO_STRICT_ROUTE_OPTION  0x1000  /* strict source route */

/* parameters to shutdown   */
#define SD_R    0
#define SD_S    1
#define SD_B    2

/* test types   */
#define TCP_SRV     1
#define TCP_CLI     2
#define UDP_SRV     3
#define UDP_CLI     4
#define RAW_SRV     5
#define RAW_CLI     6
#define PPP_SRV     7
#define PPP_CLI     8
#define IGMP_ROUTER 9
#define IGMP_HOST   10
#define RIP_TEST    11

/* ********************************************************************   */
extern int interface_no;
extern int device_id;
extern int iface_type;
extern int minor_number;
extern word ed_io_add;
extern int  ed_irq;
extern word ed_mem_add;
extern BOOLEAN use_rarp;
extern BOOLEAN use_bootp;
extern byte my_ip_address[4];
extern byte his_ip_address[4];
extern byte ip_gw_address[NUM_GW][4];
extern byte dns_ip_address[4];
extern char dns_name[CFG_DNS_NAME_LEN];
extern byte ip_mask_address[4];
#if (INCLUDE_SLIP || defined(INCLUDE_PPP))
extern int  comm_port;
extern int  baud_rate;
extern char handshake_type;  
#endif
#if (defined(INCLUDE_PPP))
extern int  ppp_open_type;       
extern char remote_ppp_user[20];
extern char remote_ppp_pwd[20];
extern char local_ppp_user[20];
extern char local_ppp_pwd[20];
#endif
extern byte dns_ip_address[4];       /* The Address of DNS server */
extern char dns_same_interface[4];

/* ********************************************************************   */
/* local function prototypes                                              */

void    switch_ip_addresses(int iface_task);
void    get_tests_to_run(void);
void    inquire_tests_to_run(byte *out_buf);
void    set_tests_to_run(byte *in_buf);
BOOLEAN run_this_group(void);
BOOLEAN run_this_test(void);
void    display_check_snooper(void);
void    check_error(void);
void    display_test_res(BOOLEAN test_passed);
void    wait_sync(byte *in_buf, int num_to_rcv);
void    send_sync(byte *out_buf, int num_to_send);
void    sync_send_wait(void);
void    sync_wait_send(void);
void    send_gt_sync(void);
void    wait_gt_sync(void);
void    sync_if_end_test(byte *run_timeout);
void    sync_if_run_test(byte *run_test, BOOLEAN sender);
void    run_all_1(int run_type);
void    run_all_2(int run_type);
BOOLEAN verify_data(PFBYTE in_buf, PFBYTE exp_data, int len, int loop_num);
void    set_data(PFBYTE out_buf, int len, PFBYTE out_data);
void    test_init(void);
void    rtip_ppp_open(int mru, int tmeout);
void    close_interface(void);
void    close_ppp(void);
void    tcsrv_test(void);
void    tccli_test(void);
void    udsrv_test(void);
void    udcli_test(void);
#if (INCLUDE_RAW)
void    rwsrv_test(void);
void    rwcli_test(void);
#endif
void    dns_test(void);
#if (defined(INCLUDE_DHCP_CLI) && DO_REG_DHCPC)
void    dhcp_test(void);
#endif
#if (defined(INCLUDE_PPP))
void    ppp_srv_test(void);
void    ppp_cli_test(void);
#endif
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
void igmp_router_test(void);
void igmp_host_test(void);
#endif
void    set_sin_ip(struct sockaddr_in * psin, int ip);
int     max_len(int socket_no, int bytes_per_recv);
int     tcp_sbla(word my_port_no, int ip, PFINT sport, struct sockaddr_in *psin, 
                 int *psin_len, int options);
void    tcp_r(int socket_no, struct sockaddr_in *psin, int *psin_len, 
              byte exp_data, int io_type, int num_recvs, 
              int bytes_per_recv);
void    ts_pkt_r(int socket_no, byte exp_data, int io_type, int len);
void    tcp_udp_r(int socket_no, struct sockaddr_in *psin, int *psin_len, 
                  byte *exp_data, int io_type, int num_recvs, 
                  int bytes_per_recv, int loop_num, int prot_hdr_len);
void    tcp_s(int socket_no, struct sockaddr_in *psin, int *psin_len,
              byte out_data, int io_type, int num_sends,
              int bytes_per_send);
void    tc_pkt_s(int socket_no, byte out_data, word his_port, int his_ip, 
                 int io_type, int num_sends, int len);
void    tcp_udp_s(int socket_no, struct sockaddr_in *psin, int *psin_len,
                  byte *out_data, int io_type, int num_sends,
                  int bytes_per_send);
int     tcp_udp_sbc(int type, word my_port_no, int my_ip, word his_port_no, int his_ip, int options);
void    us_pkt_rs(int us_port, byte exp_data, byte out_data,
                  int io_type, int num_loops, int len);
void us_pkt_rs_no_sync(int socket_no, byte exp_data, byte out_data,
                       int io_type, int num_loops, int len);
void    us_rs(int socket_no, byte exp_data, byte out_data,
              int io_type, int num_loops, int len, int prot_hdr_len);
void    uc_pkt_sr(int uc_port, byte exp_data, byte out_data,
                  word his_port, int his_ip, int io_type, int num_loops, int len);
void    uc_sr(int socket_no, byte exp_data, byte out_data,
              word his_port, int his_ip, int io_type, int num_loops, int len,
              int prot_hdr_len);
void    tcp_udp_shutdown(int socket, int how);
void    do_reg_write_select(int socket_no);
void    do_reg_read_select(int socket_no);
#if (!defined(CFG_WINSOCK) && INCLUDE_TCP)
void do_reg_wait_window_empty(int sock);
#endif

BOOLEAN set_multicasts(void);
BOOLEAN wait_multicasts(void);
void    clear_rt(void);

void    check_rt_empty(void);
BOOLEAN check_ipcp_addresses(BOOLEAN print_failure);
#if (INCLUDE_PPP_DNS)
void    check_dns_addresses(PFBYTE dns1_addr, PFBYTE dns2_addr);
#endif
void    check_getpeername(int socket, int exp_ip, int exp_port);
void    check_linger_opt(int tc_sock, int exp_onoff, int exp_linger);
void    set_ka(int socket, word time, word ka_time);
BOOLEAN check_state(int socket, int exp_state);
BOOLEAN check_state2(char *comment, int socket, int exp_state1, int exp_state2);
BOOLEAN wait_state(int socket, int exp_state);
BOOLEAN check_ka(int socket, word time);
BOOLEAN check_active_tcp_list(void);
BOOLEAN check_emptylist(POS_LIST tcp_list, BOOLEAN call_check_error);
BOOLEAN check_tcp_lists(BOOLEAN call_check_error, BOOLEAN ok_if_closed);
void    check_sems(void);
int     list_count(POS_LIST head);
BOOLEAN check_general(void);
void    wait_check_closed(BOOLEAN ok_if_closed);
void    wait_check_closed_read(int sock, BOOLEAN ok_if_closed);
int     socket_state(int socket);
int     undo_set_ip(void);
int     undo_attach(void);
void    test_sockopt_int(int sock_no, int option, int value);
int     get_default_options(int protocol);
BOOLEAN set_non_block(int sock, BOOLEAN on);
BOOLEAN wait_out_window_empty(int sock);
word    set_mtu(word new_mtu);

/* ********************************************************************   */
/* EXTERNALS - not within TCREG                                           */

/* RTIP variables   */
extern POS_LIST root_tcp_lists[NUM_TCP_LISTS];   

#if (!defined(NO_COPY))
    extern POS_LIST root_tcp_wind;   
#endif
#if (INCLUDE_ROUTING_TABLE)
extern ROUTE  rt_table[CFG_RTSIZE];   /* routing table */
#endif
extern POS_LIST root_dcu;

/* ********************************************************************   */
/* EXTERNALS - within TCREG                                               */

/* bad IP address, should be on same network as ip addresses above   */
extern byte bad_ip_address[4];

extern byte bc_ip_address[4];
extern byte zero_ip_address[4];

extern int ppp_est;       /* set if PPP is opened */

extern timeval tcp_cli_send_to; 
extern int tc_ctr;           /* counts number of times tcp client executes mod 4 */
extern BOOLEAN tc_wait_every_send;
extern int     tc_wait_every_x;
extern BOOLEAN read_one_to_one;

/* ports for 4 tasks + 1 for udp sync messages   */
extern int ts_sock_m;
extern int ts_sock_s;
extern int tc_sock;
extern int us_sock;
extern int uc_sock;
extern int u_sock_wait;
extern int us_sock2;

extern int  test_type;
extern int  test_num;
extern int  group_num;
extern char display_str[120];
extern char display_str2[120];
extern byte io_buf[MAX_XFER];
extern int  first_test;
extern int  first_group;
extern int  exp_errno;   /* if set, error test in progress; don't exit upon error */
                                /* always 0 unless error test in progress   */
#endif /* __TCREG__ */
