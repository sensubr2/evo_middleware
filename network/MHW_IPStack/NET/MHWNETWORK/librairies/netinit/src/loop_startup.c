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
**  IDENTIFIER	 : $Id: loop_startup.c,v 1.2 2006/07/03 14:16:32 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 29 Juin 2006 (13:07) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifdef LOOP_USE_TCPIP_STACK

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
extern int  loop_if_init (unsigned char *mac_addr, unsigned char* filtre);
extern int  loop_attach(int);
#endif

static int sifaddr       (char* ifname, char *o, char *b, char *m);
static int sifup         (char *ifname);

int OpenLoop (char *mac_addr, char *myip, char *brcast, char *mask, char *gw ) {
#if (defined (LINUX2_2))
  (void)mac_addr;
  (void)myip;
  (void)brcast;
  (void)mask;
  (void)gw;
#else
  struct in_addr our, our_mask, our_brcast;
  int error;

/*   MhwTraces (1, "OpenEthernet : my ip: %s / mask: %s / gw: %s\n", myip, mask, gw); */
  if ((inet_aton(myip, &our)) < 0) {
	MhwTraces (1, "OpenEthernet BAD IP ADDRESS <%s> ! \n", myip);
	return -1;
  }
  if ((inet_aton(mask, &our_mask)) < 0) {
	MhwTraces (1, "OpenEthernet BAD MASK <%s> ! \n", mask);
	return -1;
  }

  error = loop_if_init (mac_addr, 0);
  if (error < 0)
	return -1;
  
  error = loop_attach (0);
  ifinit (NET_NULL);
/*    error = sifaddr("loop0", "172.21.107.220", "172.21.107.255", "255.255.252.0"); */
/*    error = dodefaultroute("172.21.107.254", 's'); */
  if (myip != 0) {
	if (brcast == NET_NULL) {
	  our_brcast.s_addr = (our.s_addr | ~(our_mask.s_addr));
	  brcast = inet_ntoa (our_brcast);
	}
	error = sifaddr("loop0", myip, brcast, mask);
/* 	error = dodefaultroute(gw, 's'); */
  } else {
	error = sifaddr("loop0", "192.168.19.20", "192.168.19.255", "255.255.255.128");
/* 	error = dodefaultroute("192.168.19.1", 's'); */
  }
  error = sifup("loop0");

#endif
	MhwTraces (1, "OpenLoop : The loop interface is ready\n");
  return 0;
}

int CloseLoop () {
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

  error = inet_aton(o, &our);
  if (error == 0) {invalid_addr = o; goto bad_address;}
  error = inet_aton(b, &broadaddr);
  if (error == 0) {invalid_addr = b; goto bad_address;}
  error = inet_aton(m, &mask);
  if (error == 0) {invalid_addr = m; goto bad_address;}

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
#endif /* LOOP_USE_TCPIP_STACK */
