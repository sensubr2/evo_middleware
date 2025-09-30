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
**  COMPOSANT    : netstartup.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: netstartup.c,v 1.18 2006/08/02 12:53:18 lelalem Exp $
**
**  CREATION     : 20 Juin 2003 (15:15) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 02 Aout 2006 (09:30) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <port/types.h>
#include <port/MhwNetTime.h>
#include <mhwsys/queue.h>
#include <port/internal.h>
#include <port/MhwNetError.h>
#include <port/MhwNetMemory.h>
#include <port/netfile.h>
#include <port/os_dep.h>

#include <mhwsys/socket.h>
#include <mhwcore/netinet/in.h>
#include <mhwsys/domain.h>
#include <mhwcore/net/if.h>
#include <mhwcore/net/route.h>
#include <mhwsys/sockio.h>

#include <port/rt_api.h>
#include <port/MhwNetApi.h>
#include <util/util.h>

extern int  nmbclusters;

extern struct domain inetdomain;
extern struct domain routedomain;

extern void domaininit (void *);
void loopattach (void *);
void	pppattach (void *);
extern void mbinit (void *);
/*  extern void tunable_mbinit (void *dummy); */
extern void initclocks(void *dummy);
extern void ifinit     (void *);
extern void route_init (void);
extern void clist_init (void *);
extern void clist_destroy(void);
extern int selectinit(void *dummy);

int	in_control (struct socket *, unsigned long, char *, struct ifnet *);

struct ifnet *ifppp;
extern struct ppp_softc ppp_softc[];

/*  struct ifreq pppreq = { */
/*    {'p', 'p', 'p', '0', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, */
/*    { */
/*  	16, */
/*  	2, */
/*  	0,0, */
/*  	172, 20, 9, 3, */
/*  	0,0,0,0,0,0,0,0 */
/*    } */
/*  }; */

static unsigned char loop_addr [] = {127, 0, 0, 1};
static unsigned char loop_mask [] = {0xff, 0, 0, 0}; /* loop mask*/

#ifndef NO_TRACES
extern unsigned int print_fifo;
#endif
extern unsigned int net_layers_lock;
unsigned int mem_alloc_lock = -1;

#ifdef DBG_PPP_IO
struct net_timespec start_time;
#endif /* DBG_PPP_IO */

#ifdef CPU_USE_CALCULATION
long cpu_use_total = 0, cpu_use_last = 0, cpu_use_unit = 0;
long cpu_use_interval_begin = 0, cpu_use_interval_end = 0;
#endif /* CPU_USE_CALCULATION */

int startup_done = 0;
/**
 * max_socket : nombre maximum de socket
 * max_device : nombre maximum de device (réseaux physiques)
 */
int  NetStartUp (int max_sock, int max_dev) {
  if (startup_done != 0)
	return 0;

#ifdef DBG_PPP_IO
  MhwGetMicroTime (&start_time);
#endif /* DBG_PPP_IO */

/*    net_layers_lock = net_mutex_create (); */
/*    if (net_layers_lock == 0) */
/*  	net_panic ("\n NetStartUp : Mutex creation error\n"); */

  /* memory allocator protection*/
  if (mem_alloc_lock == -1) mem_alloc_lock = net_mutex_create_0 (); /* "mem alloc lock" */

#ifndef NO_TRACES
  if (print_fifo == -1) {/* sérialisation des traces */
	print_fifo =  net_mutex_create_0 ();
	if (print_fifo == 0) {
	  print_fifo = -1;
	  net_panic ("\n NetStartUp : Mutex creation error\n");
	}
  }
#endif /* NO_TRACES */

  /**
   * initialisation du lock tcp/ip
   */
  mhw_net_lock_init ();
 
	/**
   * initialisation du système de fichier pour les sockets et les interfaces réseaux
   */
  sofileInit (max_sock, max_dev);

  /*
   * initialisation mbuf
   *  static struct proc *mclallocproc;
   *  static struct kproc_desc mclalloc_kp = {
   *  	"mclalloc",
   *  	kproc_mclalloc,
   *  	&mclallocproc
   *  };
   *  SYSINIT(mclallocproc, SI_SUB_KTHREAD_UPDATE, SI_ORDER_ANY, kproc_start,
   *  	   &mclalloc_kp);
   *  SYSINIT(tunable_mbinit, SI_SUB_TUNABLES, SI_ORDER_ANY, tunable_mbinit, NET_NULL);
   *  SYSINIT(mbuf, SI_SUB_MBUF, SI_ORDER_FIRST, mbinit, NET_NULL)
   */
  /*    tunable_mbinit(NET_NULL); */
  mbinit (NET_NULL);

  /* initialisation de la clock du réseau :-)) */
  initclocks (NET_NULL);

  /*
   * initialisation domain internet
   * 
   * SYSINIT(domain, SI_SUB_PROTO_DOMAIN, SI_ORDER_FIRST, domaininit, NET_NULL)
   * DOMAIN_SET(inet)
   *
   */
  domaininit((void*)NET_NULL);
  net_add_domain(&inetdomain);
  net_add_domain(&routedomain);

  /*
   *initialisation de clist (buffer des devices series)
   */
  clist_init (NET_NULL);

  /*
   * This must be before ip6_init2(), which is now SI_ORDER_MIDDLE
   *  SYSINIT(route, SI_SUB_PROTO_DOMAIN, SI_ORDER_THIRD, route_init, 0);
   *
   *  SYSINIT(arp, SI_SUB_PROTO_DOMAIN, SI_ORDER_ANY, _mhw_arp_init, 0);
   *
   */
  route_init();

  /* attach loop back network interface */
  loopattach (NET_NULL);

  /*
   * initialisation interfaces réseaux
   *  SYSINIT(interfaces, SI_SUB_PROTO_IF, SI_ORDER_FIRST, ifinit, NET_NULL)
   */
  ifinit (NET_NULL);

  MhwTraces (1, "stack initialization end\n");

  /**
   * select
   */
  if ((selectinit(NET_NULL)) < 0)
	net_panic ("\n NetStartUp : select initialisation error\n");

  /**
   * add default route : done by pppd / ethernet startup / ...
   */

  startup_done = 1; /* stack initialized */
  /**
   * set loopback address
   */
  mhwSetIfAddr ("lo0", *((unsigned int*)loop_addr), 0, *((unsigned int*)loop_mask));

  /**
   * attach  supported network interfaces : pp, ethernet, docsis / cablemodem, ...
   */
  /* 1) attach ppp network interface */
/*   pppattach (NET_NULL); */
/*   eth_attach (0); */

 return 0;
}

void stop_ppp_it (void);
void stop_ip_it (void);
void stop_eth_it (void);
void stop_net_clock (void);
/*  #ifndef IFNET_PPP */
/*  void stop_eth_it (void); */
/*  #endif */
extern void selectEnd(void);

void NetShutdown () {
  MhwNetSleep (3); /* */
  MhwTraces (1, "\nnetstartup.NetShutdown : S T A R T\n");
/*  #ifndef IFNET_PPP */
/*    stop_eth_it (); */
/*  #endif */
/*    m_reclaim (); */
  MhwTraces (1, "netstartup.NetShutdown : stop_ppp_it call\n");
  stop_ppp_it ();
  MhwTraces (1, "netstartup.NetShutdown : stop_ip_it call\n");
  stop_ip_it ();
  MhwTraces (1, "netstartup.NetShutdown : stop_net_clock call\n");
  stop_net_clock ();
  MhwTraces (1, "clean select tools\n");
  selectEnd();
  if (print_fifo != -1) net_mutex_destroy_0 (print_fifo);
  print_fifo = -1;
  sofileClean ();
  domains = NET_NULL;
  clist_destroy();
  if (mem_alloc_lock != -1) net_mutex_destroy_0 (mem_alloc_lock); /* "mem allocator lock" */
  MhwTraces (1, "netstartup.NetShutdown : E N D\n");
  startup_done = 0;
}

/*
 * getLocalHostAddr : retourne l'adresse IP de la première interface réseau
 *                    dans l'état UP et différente de la loopback.
 *                    elle retourne 0 si aucune interface n'est dans l'état UP (sans compter la loopback)
 * Dans le cas ou le host est multi-interface, le choix de l'interface réseaux se fera donc lors de l'initialisation.
 * Si on veut que l'adresse local du host soit l'adresse de l'interface X alors l'interface X devrait 
 * être initialiser en premier.
 */
unsigned long getLocalHostAddr () {
  int sock, error;
  struct ifconf ifc;
  struct ifreq ifs[8], *ifend, *ifr = NET_NULL, ifreq; /* je suppose qu'au maximum il y aura 8 interfaces réseaux !!!! */
  
  sock = mhw_socket(AF_INET, SOCK_DGRAM, 0);
  if (sock < 0) {
	MhwTraces (1, "getLocalHostAddr : socket creation error\n");
	return 0;
  }

  ifc.ifc_len = sizeof(ifs);
  ifc.ifc_req = ifs;
  if ((error = mhw_ioctl(sock, SIOCGIFCONF, (char *)&ifc)) < 0) {
	MhwTraces(NET_LOG_ERR, "ioctl(SIOCGIFCONF): <%d>", error);
	mhw_close (sock);
	return 0;
  }
  ifend = (struct ifreq *) (ifc.ifc_buf + ifc.ifc_len);
#define SMAX(a,b) (a > b ? a : b)
  for (ifr = ifc.ifc_req; 
	   ifr < ifend;
	   ifr = (struct ifreq *) ((char *)&ifr->ifr_addr + SMAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr)))) {

	if (ifr->ifr_addr.sa_family != AF_INET) /*le type d'adresse devrait être AF_INET */
	  continue;

	/*
	 * Check that the interface is up, and not point-to-point or loopback.
	 */
	net_strncpy(ifreq.ifr_name, ifr->ifr_name, sizeof(ifreq.ifr_name));
	if (mhw_ioctl(sock, SIOCGIFFLAGS, (char *)&ifreq) < 0)
	  continue;
	if ((ifreq.ifr_flags & IFF_UP) != IFF_UP) /* interface non initialisée*/
	  continue;
	if (ifreq.ifr_flags & IFF_LOOPBACK) /* skip loopback interface */
	  continue;

	/*
	  si on arrive ici c'est que ifr pointe sur la premiere interface réseau en état de marche et 
	   qui est différente de la loopback 
	   dans ce cas on retourne l'adresse IP de celle-ci comme étant l'adresse IP local.
	   le choix de l'interface réseaux se fera donc lors de l'initialisation des interfaces réseaux.
	   Si on veut que l'adresse local du host soit l'adresse de l'interface X alors l'interface X devrait 
	   être initialiser en premier.
	*/
	break;
  }

  mhw_close (sock);
  if (ifr && (ifr < ifend))
	return  ((struct sockaddr_in *) &ifr->ifr_addr)->sin_addr.s_addr;
  else
	return 0;
}

/**
 * get dns server addresses
 *
 * Cette méthode permet de récupérer les adresses du serveur DNS négocier par PPP.
 * ppp_unit : est la valeur retourner par l'appel à openPPP
 * addr     : est un emplacement mémoire, réserver par l'appelant, de {2 * sizeof (unsigned long)}
 *
 */
void (*get_dns_addresses) (struct in_addr *addr, int *count) = NET_NULL;

void getDNSAddresses (struct in_addr *addr, int *count) {
  MhwTraces(1, "getDNSAddresses ...\n");
  if (addr == NET_NULL) {
	MhwTraces(1, "getDNSAddresses failed : null address\n");
	*count = 0;
	return;
  }

  if (get_dns_addresses != NET_NULL)
	get_dns_addresses (addr, count);
}

static int myseq = 0;
int mhwAddRoute (int dst, int gateway, int mask, int cmd, int flags, int addrs) {
    int routes;
    struct {
	struct rt_msghdr	hdr;
	struct sockaddr_in	dst;
	struct sockaddr_in	gway;
	struct sockaddr_in	mask;
	struct sockaddr_in	ifa;
    } rtmsg;

    if ((routes = mhw_socket(PF_ROUTE, SOCK_RAW, AF_INET)) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't %s default route: socket",
	       cmd=='s'? "add": "delete");
	return 0;
    }

    net_memset(&rtmsg, 0, sizeof(rtmsg));
    rtmsg.hdr.rtm_type = cmd == 's'? RTM_ADD: RTM_DELETE;
    rtmsg.hdr.rtm_flags = flags;
    rtmsg.hdr.rtm_version = RTM_VERSION;
    rtmsg.hdr.rtm_seq = ++myseq;
    rtmsg.hdr.rtm_addrs = addrs;

    rtmsg.dst.sin_len = sizeof(rtmsg.dst);
    rtmsg.dst.sin_family = AF_INET;
    rtmsg.dst.sin_addr.s_addr = dst;

    rtmsg.gway.sin_len = sizeof(rtmsg.ifa);
    rtmsg.gway.sin_family = AF_INET;
    rtmsg.gway.sin_addr.s_addr = gateway;

    rtmsg.mask.sin_len = sizeof(rtmsg.dst);
    rtmsg.mask.sin_family = AF_INET;
    rtmsg.mask.sin_addr.s_addr = mask;

    rtmsg.ifa.sin_len = sizeof(rtmsg.ifa);
    rtmsg.ifa.sin_family = AF_INET;
    rtmsg.ifa.sin_addr.s_addr = gateway;

    rtmsg.hdr.rtm_msglen = sizeof(rtmsg);
    if (NetWrite(routes, (char*)&rtmsg, sizeof(rtmsg), 0) < 0) {
	  MhwTraces(NET_LOG_ERR, "Couldn't %s default route\n", cmd=='s'? "add": "delete");
	
	  mhw_close (routes);
	  return 0;
    }

	  mhw_close (routes);
    return 1;
}

/*
 * attribution d'une adresse à une interface
 */
int mhwSetIfAddr (char* name, unsigned int o, unsigned int h, unsigned int m) {
  int error;
    struct ifaliasreq ifra;
    struct ifreq ifr;
	int desc;

	net_memset ((char *)&ifra, 0, sizeof (struct ifaliasreq));
	net_memset ((char *)&ifr, 0, sizeof (struct ifreq));

	desc = mhw_socket(AF_INET, SOCK_DGRAM, 0);
	if (desc < 0) {
	  MhwTraces(NET_LOG_ERR, "Couldn't create socket\n");
	  return 0;
	}
    net_strncpy(ifra.ifra_name, name, net_strlen(name));
    net_memset((char *) &(ifra.ifra_addr), 0, sizeof(ifra.ifra_addr));
    ifra.ifra_addr.sa_family = AF_INET;
    ifra.ifra_addr.sa_len = sizeof(ifra.ifra_addr);

    ((struct sockaddr_in *) &ifra.ifra_addr)->sin_addr.s_addr = o;
    net_memset((char *) &(ifra.ifra_broadaddr), 0, sizeof(ifra.ifra_broadaddr));
    ifra.ifra_broadaddr.sa_family = AF_INET;
    ifra.ifra_broadaddr.sa_len = sizeof(ifra.ifra_broadaddr);

    ((struct sockaddr_in *) &ifra.ifra_broadaddr)->sin_addr.s_addr = h;
    if (m != 0) {
	  net_memset((char *) &(ifra.ifra_mask), 0, sizeof(ifra.ifra_mask));
	  ifra.ifra_mask.sa_family = (AF_INET);
	  ifra.ifra_mask.sa_len = sizeof(ifra.ifra_mask);
	  ((struct sockaddr_in *) &ifra.ifra_mask)->sin_addr.s_addr = m;
    } else
	  net_memset(&ifra.ifra_mask, 0, sizeof(ifra.ifra_mask));
    net_memset(&ifr, 0, sizeof(ifr));
    net_strncpy(ifr.ifr_name, name, net_strlen(name));
    if ((error = mhw_ioctl(desc, SIOCDIFADDR, (char *) &ifr)) < 0) {
	  if (error != NET_EADDRNOTAVAIL)
	    MhwTraces(NET_LOG_WARNING, "Couldn't remove interface address: %m");
    }
    if ((error = mhw_ioctl(desc, SIOCAIFADDR, (char *) &ifra)) < 0) {
	  if (error != NET_EEXIST) {
	    MhwTraces(NET_LOG_ERR, "Couldn't set interface address");
		mhw_close (desc);
	    return 0;
	  }
	  {
	  struct in_addr a;
	  a.s_addr = (unsigned int)o;
	  MhwTraces(NET_LOG_WARNING, "Couldn't set interface address: Address %s already exists", inet_ntoa (a));
	  }
    }
	mhw_close (desc);
    return 1;
}
