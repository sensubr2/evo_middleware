/*
   DHCP.H  - DHCP Client header file

   EBS - RTIP

   Copyright Peter Van Oudenaren , 1996
   All rights reserved.
   This code may not be redistributed in source or linkable object form
   without the consent of its author.

   Module description:
    This file contains constants, structures, and function prototypes
    for use in DHCP client and server applications.
*/

#ifndef __DHCP_H__
#define __DHCP_H__


/************************************************************   */
/************************* CONSTANTS ************************   */
/************************************************************   */

/* set to 1 to send extend lease to server's IP address       */
/* NOTE: renew will send to server's IP and rebind will send  */
/*       to broadcast                                         */
/* NOTE: setting it to 1 is RFC compliant but not all servers */
/*       will respond to and extend address sent directly to  */
/*       it's IP address                                      */
#define DHCP_RENEW_RFC_NETADDR 1

#define ONE_MINUTE 60       /* number of seconds in a minute */

/********** DHCP RUNTIME BEHAVIOR CONTROL CONSTANTS *********  */
#define DHCP_DUMP_PACKETS               0
#define DHCP_TRACE                      0

/********** CONSTANTS FOR 'htype' FIELD IN DHCP_conf *********  */
#define ETHERNET_10MB 1     /* 10 Megabyte Ethernet */
#define ETHERNET_3MB  2     /* 3 MB Experimental Ethernet */
#define AMATEUR_RADIO 3     /* Amateur Radio AX.25 */
#define TOKEN_RING    4     /* Proteon ProNET Token Ring */
#define CHAOS         5     /* Chaos */
#define IEEE_802      6     /* IEEE 802 Networks */
#define ARCNET        7     /* ARCNET */
#define HYPERCHANNEL  8     /* Hyperchannel */
#define LANSTAR       9     /* Lanstar */
#define AUTONET      10     /* Autonet Short Address */
#define LOCALTALK    11     /* LocalTalk */
#define LOCALNET     12     /* LocalNet (IBM PCNet or SYTEK LocalNET) */

/********** CONSTANTS FOR 'prio' FIELD IN DHCP_param *********  */
/* normal values are 0-99                                       */
#define DHCPP_MUST_HAVE  100


/********** PORT CONSTANTS *********  */
#define DHCP_SERVER_PORT 67     /* messages from client to server */
#define DHCP_CLIENT_PORT 68     /* messages from server to client */

/********** DHCP MESSAGE TYPE CONSTANTS *********  */
#define DHCPDISCOVER 1
#define DHCPOFFER    2
#define DHCPREQUEST  3
#define DHCPDECLINE  4
#define DHCPACK      5
#define DHCPNAK      6
#define DHCPRELEASE  7

/* Maskable constants for message type   */
#define DHCPDISCOVER_MC (0x01)
#define DHCPOFFER_MC    (0x02)
#define DHCPREQUEST_MC  (0x04)
#define DHCPDECLINE_MC  (0x08)
#define DHCPACK_MC      (0x10)
#define DHCPNAK_MC      (0x20)
#define DHCPRELEASE_MC  (0x40)

/* constant used in creation of dhcp_msg_masks table:   */
#define DHCP_MSG_TYPES 7


/********** CONSTANTS FOR 'overload_type' IN struct DHCP_message ********  */
#define NO_OVERLOAD             0
#define INTO_FILE               1
#define INTO_SNAME              2
#define INTO_BOTH               3

/********** CONSTANTS FOR DHCP OPTIONS *********  */
#define PAD                     0
#define END                   255
#define SUBNET_MASK             1
#define TIMEOFDAY_OFFSET        2
#define ROUTER_OPTION           3
#define TIME_SERVER_OP          4
#define NAME_SERVER_OP          5
#define DNS_OP                  6
#define LOG_SERVER_OP           7
#define COOKIE_SERVER_OP        8
#define LPR_SERVER_OPTION       9
#define IMPRESS_SERVER_OP      10
#define RLS_OP                 11
#define HOST_NAME_OP           12
#define BFS_OP                 13
#define MERIT_DUMP             14
#define DOMAIN_NAME            15
#define SWAP_SERVER            16
#define ROOT_PATH              17
#define EXTENSIONS_PATH        18
#define IP_FORWARDING          19
#define NLSR                   20
#define POLICY_FILTER          21
#define MDRS                   22
#define DEFAULT_IP_TTL         23
#define PATH_MTU_AT            24
#define PATH_MTU_PLATEAU       25
#define INTERFACE_MTU          26
#define ALL_SUBNETS_LOCAL      27
#define BROADCAST_ADDRESS      28
#define MASK_DISCOVERY         29
#define MASK_SUPPLIER          30
#define ROUTER_DISCOVERY       31
#define RSA_OP                 32
#define STATIC_ROUTE_OP        33
#define TRAILER_ENCAP_OP       34
#define ARP_CT_OP              35
#define EE_OP                  36
#define TCP_DEFAULT_TTL        37
#define TCP_KA_INTERVAL        38
#define TCP_KA_GARBAGE         39
#define NISD                   40
#define NIS_OP                 41
#define NTPS_OP                42
#define VENDOR_SPECIFIC        43
#define NET_OVER_TCP_NS        44
#define NET_OVER_TCP_DDS       45
#define NET_OVER_TCP_NT        46
#define NET_OVER_TCP_SCOPE     47
#define XWIN_SFS               48
#define XWIN_SDM               49
#define REQ_IP                 50
#define IP_LEASE               51
#define OP_OVERLOAD            52
#define DHCP_MSG_TYPE          53
#define SERVER_ID              54
#define PARAM_REQ_LST          55
#define MESSAGE                56
#define MAX_DHCP_MSG_SIZE      57
#define RENEWAL_TIME           58
#define REBINDING_TIME         59
#define CLASS_ID               60
#define CLIENT_ID              61

/********** CONSTANTS FOR 'packet_style' in DHCP_session *********  */
#define DHCP_RFC        1
#define DHCP_MICROSOFT  2

#define DHCP_DEF_PKT_STYLE DHCP_MICROSOFT
#define DHCP_REQ_STYLES 2

/********** CONSTANTS for return value of is_dhcp_response_valid() *********  */
#define DHCP_INVALID    (-1)
#define DHCP_VALID      (0)
#define DHCP_ACCEPTABLE (1)

/********** CONSTANT for 'prio' field of DHCP_param *********  */
#define DHCP_MUST_HAVE  100

/********** CONSTANTS FOR OPTION TABLE (used in debugging) *********  */

#if(DHCP_DUMP_PACKETS==1)
    #define BOOL_OP         1
    #define BYTE_OP         2
    #define WORD_OP         3
    #define DWORD_OP        4
    #define STRING_OP       5
    #define BL_OP           6   /* byte list (for CLIENT_ID etc) */
    #define WL_OP           7
    #define DWL_OP          8
#endif

/************************************************************   */
/************************ STRUCTURES ************************   */
/************************************************************   */

typedef BOOLEAN  * PFBOOLEAN;

/* parameter to request from server   */
typedef struct DHCP_param
{
    byte id;
    byte prio; /* 0-99, 100=must have */
} DHCP_param;

typedef struct DHCP_param  * PFDHCP_param;

/* STRUCT DHCP_conf   */
typedef struct DHCP_conf
{
    PFDHCP_param plist; /* list of parameters to request from server */
                        /* set to NULL if:                                */
                        /* a) you have no parameters to request,          */
                        /* b) you are requesting only the RTIP standard   */
                        /* parameters, and have set request_std_params to */
                        /* TRUE.                                          */
    int          plist_entries;
    BOOLEAN      request_std_params; /* set to TRUE to request RTIP standard */
                                     /* configuration parameters in addition   */
                                     /* to those in plist (if any). Any RTIP   */
                                     /* standard parameters returned by the    */
                                     /* server can be accessed through the     */
                                     /* 'std_params' field of DHCP_session.    */
    BOOLEAN      apply_std_params;   /* if set to TRUE, any RTIP standard */
                                     /* parameters returned by the server   */
                                     /* will be applied.                    */
    dword        lease_time;         /* desired ip lease time (units: seconds) */
    byte         client_ip_addr[4];  /* fill in if known, otherwise you will */
                                     /* be leased one from server   */
    byte         req_ip_addr[4];
    PFBYTE       vendor_specific;
    int          vs_size;
} DHCP_conf;

typedef struct DHCP_conf  * PFDHCP_conf;


typedef int (*DHCP_callback_fp)(PFDHCP_packet,int,PFDHCP_conf);

/************************************************************   */
/******************** FUNCTION PROTOTYPES *******************   */
/************************************************************   */

/********** DHCP CLIENT API FUNCTIONS (DHCPAPI.C) *********  */
/* basic API functions                                       */
void xn_init_dhcp_conf(PFDHCP_conf conf);
int  xn_dhcp(int iface_no,PFDHCP_session session,PFDHCP_conf conf);
int  xn_extend_dhcp_lease(PFDHCP_session session,dword lease_time);
int  xn_dhcp_release(PFDHCP_session session);
int  xn_dhcp_decline(PFDHCP_session session);

/* API functions for advanced use of DHCP:   */
void xn_set_dhcp_callback(DHCP_callback_fp fp);
int  xn_get_dhcp_op(PFDHCP_session session,byte op_id,byte bufsize,PFVOID vpdest);

/********** DHCP CLIENT INTERNAL FUNCTIONS (DHCPPROC.C) *********  */
void init_dhcp(void);
int  extend_dhcp_lease_start(PFDHCP_session session, dword lease_time);
void process_extend_results(PFDHCP_session session, int dhcpc_sock);
void apply_dhcp_std_ops(PFDHCP_session session, int iface_no);
void get_dhcp_params(PFDHCP_packet ack,PFDHCP_std_params params);
int  open_dhcp_socket(void);
void init_dhcp_packet(PFDHCP_packet packet);
int  format_dhcp_discinf(PFDHCP_packet packet,int iface_no,PFDHCP_conf conf,
                         byte msg_type);
int  format_dhcp_discover(PFDHCP_packet packet,int iface_no,PFDHCP_conf conf);
int  format_dhcp_inform(PFDHCP_packet packet,int iface_no,PFDHCP_conf conf);
void format_dhcp_request(PFDHCP_packet discover,PFDHCP_packet offer,
                         int style);
void format_dhcp_extend(PFDHCP_packet prev_req, dword ciaddr,dword lease_time);
void format_dhcp_decrel(PFDHCP_packet packet,PFBYTE server_ip,
                        PFBYTE client_ip,byte msg_type);

int  do_dhcp_packet(PFDHCP_packet outmsg,PFDHCP_packet replies,int dhcpc_sock,
                    PFCBYTE ip_addr,int max_replies,int timeout,int max_retries,
                    byte ok_msg_types);

int  is_dhcp_response_valid(PFDHCP_packet client_pkt, PFDHCP_packet serv_resp);

int  dhcp_choose_offer(PFDHCP_packet offers,int num_offers,PFDHCP_conf conf);

PFBYTE map_dhcp_op(PFDHCP_packet packet,int index);

BOOLEAN is_dhcp_op_there(PFDHCP_packet packet, byte op_id,
                         PFINT pindex,PFINT plen);

int  set_dhcp_op(PFDHCP_packet packet,byte op_id,byte len,PFVOID vpdata);
int  get_dhcp_op(PFDHCP_packet packet,byte op_id,byte bufsize,PFVOID vpdest);
int  remove_dhcp_op(PFDHCP_packet packet,byte op_id);

int  recv_dhcp_packet(PFDHCP_packet recv_pkt,int dhcpc_sock,
                      long timeout_in_ticks);
int  send_dhcp_packet(PFDHCP_packet send_pkt,int dhcpc_sock,PFCBYTE ip_addr);

/********** DHCP CLIENT DEBUG UTILITY FUNCTIONS (DHCPUTIL.C) *********  */

#if (DHCP_DUMP_PACKETS==1)
void dhcp_dump_packet(PFDHCP_packet packet);
void dhcp_dump_packet_hdr(PFDHCP_packet packet);
void dhcp_dump_packet_ops(PFDHCP_packet packet);
void db_out_ip_addr(char *line_start,dword num);
#endif

#endif
