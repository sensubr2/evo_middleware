/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : netinit
**
**  COMPOSANT    : ethernet_startup.c
**  VERSION      : 
**
**  IDENTIFIER   : ethernet_startup.c,v 1.10 2006/07/03 14:16:00 lelalem Exp
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 07 Novembre 2006 (17:42) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <util/util.h>
#include <port/MhwNetTime.h>

#include <util/net/MhwInet.h>

#include <port/MhwNetApi.h>
#include <mhwsys/socket.h>
#include <mhwcore/netinet/in.h>
#include <mhwsys/socketvar.h>
#include <mhwcore/net/route.h>
#include <mhwcore/net/if.h>
#include <mhwsys/sockio.h>


#if !(defined (LINUX2_2))
extern int  eth_if_init (unsigned char *mac_addr, unsigned char* filtre);
extern int  eth_attach(int);
extern void _mhw_arp_init   (void);
extern void ifinit     (void *);
extern void eth_if_start(void);
extern void eth_if_stop (void);
#endif

static int sifaddr       (char* ifname, char *o, char *b, char *m);
static int difaddr       (char* ifname, char *o, char *b, char *m);
static int sifup         (char *ifname);
static int sifdown       (char *ifname);
static int dodefaultroute(char *g, int cmd);
extern void start_reception_process (void);

int attach_ethernet_interface (unsigned char *mac_addr) {
  int error = 0;
#define MAC_ADDR_LEN 6
  char real_mac_addr [MAC_ADDR_LEN];
  char *p_mac_addr = NET_NULL;

  if (mac_addr)
	p_mac_addr = mac_addr;
  else {
	net_memset (real_mac_addr, 0, MAC_ADDR_LEN);
	p_mac_addr = real_mac_addr;
  }
  error = eth_if_init (p_mac_addr, 0);
  if (error < 0) {
	MhwTraces (0, "attach_ethernet_interface : eth_if_init failed\n");
	return error;
  }
  error = eth_attach (0);
  if (error < 0) {
	MhwTraces (0, "attach_ethernet_interface : eth_attach failed\n");
	return error;
  }
  ifinit (NET_NULL);
  _mhw_arp_init();

/*   MhwTraces (0, "attach_ethernet_interface : Ethernet Network Interface is attached successfully to the IP Stack\n"); */
  return error;
}

extern void (*get_dns_addresses) (struct in_addr *addr, int *count);
void eth_get_dns_addresses (struct in_addr *addr, int *count);
void eth_set_dns_addresses (struct in_addr *addr, int count);
static struct in_addr dns_addr[2];
static int dns_addr_count = 2;
void eth_set_dns_addresses (struct in_addr *addr, int count) {
  int i = 0;
  dns_addr_count = count <= 2 ? count : 2;
  for (i = 0; i < dns_addr_count; i++) {
    dns_addr[i].s_addr = addr[i].s_addr;
  }
}

void eth_get_dns_addresses (struct in_addr *addr, int *count) {
  int i = 0;

  if (addr == NET_NULL)
	return;

  *count = dns_addr_count;
  for (i = 0; i < dns_addr_count; i++) {
    addr[i].s_addr = dns_addr[i].s_addr;
  }
}

int startup_ethernet_interface (char *myip, char *brcast, char *mask, char *gw) {
  struct in_addr our, our_mask, our_brcast;
  int error;

  net_memset (&our, 0, sizeof (our));
  net_memset (&our_mask, 0, sizeof (our_mask));
  net_memset (&our_brcast, 0, sizeof (our_brcast));

/*   MhwTraces (1, "startup_ethernet_interface : our ip address : %s / brodcast : %s / mask: %s / gw: %s\n",  */
/* 			 myip, (brcast ? brcast : "no brcast addr"), (mask ? mask : "NO MASK"), (gw ? gw : "NO GATEWAY")); */
  if (myip && ((inet_aton(myip, &our)) < 0)) {
	MhwTraces (1, "startup_ethernet_interface :  our ip address is invalid <%s>\n", myip);
	return -1;
  }
  if (mask && ((inet_aton(mask, &our_mask)) < 0)) {
	MhwTraces (1, "startup_ethernet_interface :  our mask address is invalid <%s>\n", mask);
	return -1;
  }
  if (myip != 0) {
	if (brcast == NET_NULL) {
	  our_brcast.s_addr = (our.s_addr | ~(our_mask.s_addr));
	  brcast = inet_ntoa (our_brcast);
	}
	error = sifaddr("eth0", myip, brcast, mask);
	if (gw != NET_NULL) error = dodefaultroute(gw, 's');
  } else {
	error = sifaddr("eth0", "0.0.0.0", "0.0.0.0", "0.0.0.0");
  }
  sifup("eth0");
  start_reception_process ();

  get_dns_addresses = eth_get_dns_addresses;
/*   MhwTraces (0, "startup_ethernet_interface : Ethernet Network Interface is now ready\n"); */
  return 0;
}

int disconnect_ethernet_interface (char *myip, char *brcast, char *mask, char *gw) {
  struct in_addr our, our_mask, our_brcast;
  int error;

  net_memset (&our, 0, sizeof (our));
  net_memset (&our_mask, 0, sizeof (our_mask));
  net_memset (&our_brcast, 0, sizeof (our_brcast));
  get_dns_addresses = NET_NULL;

/*   MhwTraces (1, "disconnect_ethernet_interface : our ip address : %s / brodcast : %s / mask: %s / gw: %s\n",  */
/* 			 myip, (brcast ? brcast : "no brcast addr"), (mask ? mask : "NO MASK"), (gw ? gw : "NO GATEWAY")); */
  if (myip && ((inet_aton(myip, &our)) < 0)) {
	MhwTraces (1, "disconnect_ethernet_interface :  our ip address is invalid <%s>\n", myip);
	return -1;
  }

  if (mask && ((inet_aton(mask, &our_mask)) < 0)) {
	MhwTraces (1, "disconnect_ethernet_interface :  our mask address is invalid <%s>\n", mask);
	return -1;
  }

  if (myip != 0) {
	if (brcast == NET_NULL) {
	  our_brcast.s_addr = (our.s_addr | ~(our_mask.s_addr));
	  brcast = inet_ntoa (our_brcast);
	}
	error = difaddr("eth0", myip, brcast, mask);
	if (gw != NET_NULL) error = dodefaultroute(gw, 'd');
  } else {
	error = difaddr("eth0", "0.0.0.0", "0.0.0.0", "0.0.0.0");
  }
  sifdown("eth0");
/*   MhwTraces (0, "disconnect_ethernet_interface : Ethernet Network Interface is now disabled\n"); */
  return 0;
}

int OpenEthernet (char *mac_addr, char *myip, char *brcast, char *mask, char *gw ) {
#if (defined (LINUX2_2))
  (void)mac_addr;
  (void)myip;
  (void)brcast;
  (void)mask;
  (void)gw;
#else
  int error;

  error = attach_ethernet_interface (mac_addr);
  if (error < 0) {
	MhwTraces (1, "OpenEthernet failed : Ethernet Network Interface Initialization is interrupted\n");	
	return error;
  }

  error = startup_ethernet_interface (myip, brcast, mask, gw);
  if (error < 0) {
	MhwTraces (1, "OpenEthernet failed : Ethernet Network Interface is in an erroneous state\n");
	return error;
  }

#endif
  return 0;
}

int CloseEthernet () {
  return 0;
}

#define SET_SA_FAMILY(addr, family)		\
    net_bzero((char *) &(addr), sizeof(addr));	\
    addr.sa_family = (family); 			\
    addr.sa_len = sizeof(addr);

/*
 * sifup - Config the interface up and enable IP packets to pass.
 */
int sifup(char *ifname) {
    struct ifreq ifr;
	int sock;

    net_strncpy(ifr.ifr_name, ifname, sizeof (ifr.ifr_name));

	sock = mhw_socket(AF_INET, SOCK_DGRAM, 0);
    if (mhw_ioctl(sock, SIOCGIFFLAGS, (char *) &ifr) < 0) {
	  MhwTraces(NET_LOG_ERR, "sifup : ioctl (SIOCGIFFLAGS)\n");
	  mhw_close(sock);
	  return 0;
    }
    ifr.ifr_flags |= IFF_UP | IFF_RUNNING;
    if (mhw_ioctl(sock, SIOCSIFFLAGS, (char *) &ifr) < 0) {
	  MhwTraces(NET_LOG_ERR, "sifup : ioctl(SIOCSIFFLAGS)\n");
	  mhw_close(sock);
	  return 0;
    }
	mhw_close(sock);
    return 1;
}

/*
 * sifdown - Config the interface down and disable IP packets to pass.
 */
int sifdown(char *ifname) {
    struct ifreq ifr;
	int sock;

    net_strncpy(ifr.ifr_name, ifname, sizeof (ifr.ifr_name));

	sock = mhw_socket(AF_INET, SOCK_DGRAM, 0);
    if (mhw_ioctl(sock, SIOCGIFFLAGS, (char *) &ifr) < 0) {
	  MhwTraces(NET_LOG_ERR, "sifup : ioctl (SIOCGIFFLAGS)\n");
	  mhw_close(sock);
	  return 0;
    }
    ifr.ifr_flags &= ~(IFF_UP | IFF_RUNNING);
    if (mhw_ioctl(sock, SIOCSIFFLAGS, (char *) &ifr) < 0) {
	  MhwTraces(NET_LOG_ERR, "sifup : ioctl(SIOCSIFFLAGS)\n");
	  mhw_close(sock);
	  return 0;
    }
	mhw_close(sock);
    return 1;
}

/*
 * sifaddr - Config the interface IP addresses and netmask.
 */
int sifaddr(char* ifname, char *o, char *b, char *m) {
  int error, sock;
  struct ifaliasreq ifra;
  struct ifreq ifr;
  char *invalid_addr;

  struct in_addr our;
  struct in_addr broadaddr;
  struct in_addr mask;

  net_memset (&our, 0, sizeof (our));
  net_memset (&broadaddr, 0, sizeof (broadaddr));
  net_memset (&mask, 0, sizeof (mask));

  if (o) {
	error = inet_aton(o, &our);
	if (error == 0) {invalid_addr = o; goto bad_address;}
  }

  if (b) {
	error = inet_aton(b, &broadaddr);
	if (error == 0) {invalid_addr = b; goto bad_address;}
  }

  if (m) {
	error = inet_aton(m, &mask);
	if (error == 0) {invalid_addr = m; goto bad_address;}
  }
  net_memset ((char *)&ifra, 0, sizeof (struct ifaliasreq) );
  net_memset ((char *)&ifr, 0, sizeof (struct ifreq) );
  sock = mhw_socket(AF_INET, SOCK_DGRAM, 0);
  net_strncpy(ifra.ifra_name, ifname, sizeof(ifra.ifra_name));
  SET_SA_FAMILY(ifra.ifra_addr, AF_INET);
  ((struct sockaddr_in *) &ifra.ifra_addr)->sin_addr.s_addr = our.s_addr;
  SET_SA_FAMILY(ifra.ifra_broadaddr, AF_INET);
  ((struct sockaddr_in *) &ifra.ifra_broadaddr)->sin_addr.s_addr = broadaddr.s_addr;
  if (m != 0) {
	SET_SA_FAMILY(ifra.ifra_mask, AF_INET);
	((struct sockaddr_in *) &ifra.ifra_mask)->sin_addr.s_addr = mask.s_addr;
  } else
	net_bzero(&ifra.ifra_mask, sizeof(ifra.ifra_mask));
  net_bzero(&ifr, sizeof(ifr));
  net_strncpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name));
  if ((error = mhw_ioctl(sock, SIOCDIFADDR, (char *) &ifr)) < 0) {
	if (error != NET_EADDRNOTAVAIL)
	  MhwTraces(NET_LOG_WARNING, "sifup : Couldn't remove interface address\n");
  }
  if ((error = mhw_ioctl(sock, SIOCAIFADDR, (char *) &ifra)) < 0) {
	if (error != NET_EEXIST) {
	  MhwTraces(NET_LOG_ERR, "sifup : Couldn't set interface address\n");
	  mhw_close(sock);
	  return 0;
	}
	MhwTraces(NET_LOG_WARNING, "sifup : Couldn't set interface address: Address <%s> already exists", o);
  }

  mhw_close(sock);
  return 1;

bad_address:
  MhwTraces (0, "sifaddr : invalid address : <%8x>\n", invalid_addr);
  return 0;
}

/*
 * difaddr - Delete an interface IP addresses.
 */
int difaddr(char* ifname, char *o, char *b, char *m) {
  int error, sock;
  struct ifaliasreq ifra;
  struct ifreq ifr;
  char *invalid_addr;

  struct in_addr our;
  struct in_addr broadaddr;
  struct in_addr mask;

  net_memset (&our, 0, sizeof (our));
  net_memset (&broadaddr, 0, sizeof (broadaddr));
  net_memset (&mask, 0, sizeof (mask));

  if (o) {
	error = inet_aton(o, &our);
	if (error == 0) {invalid_addr = o; goto bad_address;}
  }
  if (b) {
	error = inet_aton(b, &broadaddr);
	if (error == 0) {invalid_addr = b; goto bad_address;}
  }
  if (m) {
	error = inet_aton(m, &mask);
	if (error == 0) {invalid_addr = m; goto bad_address;}
  }

  net_memset ((char *)&ifra, 0, sizeof (struct ifaliasreq) );
  net_memset ((char *)&ifr, 0, sizeof (struct ifreq) );
  sock = mhw_socket(AF_INET, SOCK_DGRAM, 0);
  net_strncpy(ifra.ifra_name, ifname, sizeof(ifra.ifra_name));
  SET_SA_FAMILY(ifra.ifra_addr, AF_INET);
  ((struct sockaddr_in *) &ifra.ifra_addr)->sin_addr.s_addr = our.s_addr;
  SET_SA_FAMILY(ifra.ifra_broadaddr, AF_INET);
  ((struct sockaddr_in *) &ifra.ifra_broadaddr)->sin_addr.s_addr = broadaddr.s_addr;
  if (m != 0) {
	SET_SA_FAMILY(ifra.ifra_mask, AF_INET);
	((struct sockaddr_in *) &ifra.ifra_mask)->sin_addr.s_addr = mask.s_addr;
  } else
	net_bzero(&ifra.ifra_mask, sizeof(ifra.ifra_mask));
  net_bzero(&ifr, sizeof(ifr));
  net_strncpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name));
  if ((error = mhw_ioctl(sock, SIOCDIFADDR, (char *) &ifr)) < 0) {
	if (error != NET_EADDRNOTAVAIL)
	  MhwTraces(NET_LOG_WARNING, "sifup : Couldn't remove interface address\n");
  }
  mhw_close(sock);
  return 1;

bad_address:
  MhwTraces (0, "sifaddr : invalid address : <%8x>\n", invalid_addr);
  return 0;
}

/*
 * dodefaultroute - talk to a routing socket to add/delete a default route.
 */
static int eth_rtm_seq = 0;
int dodefaultroute(char *g, int cmd) {
    int routes, error;
    struct {
	  struct rt_msghdr	hdr;
	  struct sockaddr_in	dst;
	  struct sockaddr_in	gway;
	  struct sockaddr_in	mask;
    } rtmsg;

	struct in_addr gway;

	error = inet_aton(g, &gway);
	if (error == 0) {
	  MhwTraces (0, "dodefaultroute : invalid address : <%8x>\n", g);
	  return 0;
	}

    if ((routes = mhw_socket(PF_ROUTE, SOCK_RAW, AF_INET)) < 0) {
	  MhwTraces(NET_LOG_ERR, "Couldn't %s default route: socket\n", cmd=='s'? "add": "delete");
	  return 0;
    }

    net_memset(&rtmsg, 0, sizeof(rtmsg));
    rtmsg.hdr.rtm_type = cmd == 's'? RTM_ADD: RTM_DELETE;
    rtmsg.hdr.rtm_flags = RTF_UP | RTF_GATEWAY | RTF_STATIC;
    rtmsg.hdr.rtm_version = RTM_VERSION;
    rtmsg.hdr.rtm_seq = ++eth_rtm_seq;
    rtmsg.hdr.rtm_addrs = RTA_DST | RTA_GATEWAY | RTA_NETMASK;
    rtmsg.dst.sin_len = sizeof(rtmsg.dst);
    rtmsg.dst.sin_family = AF_INET;
    rtmsg.gway.sin_len = sizeof(rtmsg.gway);
    rtmsg.gway.sin_family = AF_INET;
    rtmsg.gway.sin_addr.s_addr = gway.s_addr;
    rtmsg.mask.sin_len = sizeof(rtmsg.dst);
    rtmsg.mask.sin_family = AF_INET;

    rtmsg.hdr.rtm_msglen = sizeof(rtmsg);
    if (NetWrite(routes, (char*)&rtmsg, sizeof(rtmsg), 0) < 0) {
	  MhwTraces(NET_LOG_ERR, "Couldn't %s default route\n", cmd=='s'? "add": "delete");
	  mhw_close(routes);
	  return 0;
    }

	mhw_close(routes);
    return 1;
}

void net_delete_route (char *address) {
/*   MhwTraces (1, "deleteRoute <%s>\n", address);   */
  dodefaultroute (address, 'd');
}

void net_add_route    (char *address) {
/*   MhwTraces (1, "addRoute <%s>\n", address);   */
  dodefaultroute (address, 's');
}
