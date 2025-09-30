/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: ird_id.c,v 1.14 2006/12/15 08:42:06 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 12 Decembre 2006 (18:21) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#define IN_FRANCE
#ifdef IN_FRANCE

/* IRD MAC address */
#ifdef AMINET_STB
unsigned char *p_mhw_mac_address = (unsigned char*)0xA0003D40;
unsigned char  mhw_mac_address [] = {0, 0, 0, 0 , 0, 0};
#else /* AMINET_STB */
unsigned char mhw_mac_address [] = {0x00, 0x02, 0x02, 0x0D, 0xA9, 0xBF}; /* AMINO STB */
#endif /* AMINET_STB */
/* unsigned char mhw_mac_address [] = {0x0, 0x78, 0x25, 0x26, 0x18, 0x35}; */
/* DHCP server port */

/* #define DIF_IP_PRISE_3 */
#ifdef DIF_IP_PRISE_3
unsigned short mhw_dhcp_port = 68;

/* IRD IP addresses */
char *mhw_ird_ip_address         = "172.21.119.208";
/* char *mhw_remote_server_address  = "172.21.107.214"; */ /* not used in this test (ethernet test) */
char *mhw_remote_server_address  = "172.21.119.186";
char *mhw_ip_host_mask           = "172.21.119.255";
char *mhw_ip_net_mask            = "255.255.255.0";
char *mhw_ip_gateway             = "172.21.119.254";

struct Service_ID {
  char            name[16]; /* ip multicast address */
  unsigned short  port;
  unsigned short  pid_v; /* pid video */
  unsigned short  pid_a; /* pid audio */
  unsigned char  pid_type_v; /* pid type video */  
  unsigned char  pid_type_a; /* pid type audio */  
};

  /* {"239.1.2.1",  1314, 0x00, 0x00}, */  /* data */
struct Service_ID ip_service_maddr [] = {
  {"239.1.1.1", 10000, 0x64, 0x65, 0x0, 0x01},  /* 0 */ /* Pid PMT :0x20 */
  {"239.1.1.2", 10000, 0x64, 0x65, 0x0, 0x01},  /* 1 */ /* Pid PMT :0x20 */
  {"239.1.1.3", 10000, 0x64, 0x65, 0x0, 0x01},  /* 2 */
  {"239.1.1.21", 10000, 0x0200, 0x0201, 0x0, 0x01},  /* 3 */
  {"239.1.1.5", 10000, 0x64, 0x65, 0x0, 0x01},  /* 4 */
  {"239.1.1.6", 10000, 0x64, 0x65, 0x0, 0x01},  /* 5 */
  {"239.255.0.4", 1234, 160, 161, 0x0, 0x01},   /* 6 */
  {"239.1.1.20",    10000, 0x00ff, 0x0103, 0x10, 0x01}, /* 9 : HD stream */
  /* zappeur auto : 8 */
  {"239.6.6.66",  6666,  100, 101, 0x0, 0x01} /* 9 */
  /* {"239.25.25.25",  10000,  160, 161}, */ /* 9 */
  /* {"239.1.1.20",  10000, 0x00ff, 0x0103} */ /* 9 */
  /* {"239.15.15.15",  10000, 0x31, 0x32} */ /* 9 */
};
int ip_service_count = 9;

#else /* DIF_IP_PRISE_3 */

unsigned short mhw_dhcp_port = 5678;
/* IRD IP addresses */
char *mhw_ird_ip_address         = "172.21.107.21";
char *mhw_remote_server_address  = "172.21.107.214"; /* not used in this test (ethernet test) */
char *mhw_ip_host_mask           = "172.21.107.255";
char *mhw_ip_net_mask            = "255.255.252.0";
char *mhw_ip_gateway             = "172.21.107.254";

extern int  proc(char*);
void manufacturer_print_method (char* message);
void manufacturer_print_method (char* message) {
  proc (message);
}
#endif /* DIF_IP_PRISE_3 */
#else /* IN_FRANCE */

/** 
 * INDIA NETWORK : The below are addresses used for ethernet testing in india.
 */
unsigned short mhw_dhcp_port = 68;

unsigned char mhw_mac_address [] = {0x00, 0x02, 0x02, 0x0C, 0x91, 0x28};
char *mhw_ird_ip_address         = "10.201.45.235"; /* IRD IP addresses */
char *mhw_remote_server_address  = "172.21.107.214"; /* not used in this test (ethernet test) */
char *mhw_ip_host_mask           = "10.201.45.255";
char *mhw_ip_net_mask            = "255.255.254.0";
char *mhw_ip_gateway             = "10.201.45.254";

extern int  proc(char*);
void manufacturer_print_method (char* message) {
  proc (message);
}


#endif /* IN_FRANCE */
