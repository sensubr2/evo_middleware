/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : mhw
**
**  COMPOSANT    : eth_generic.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: eth_generic.c,v 1.24 2006/12/15 08:46:32 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 15 Decembre 2006 (09:44) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#if !defined (WIN32)

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/os_dep.h>
#include <port/internal.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/Ethernet_Interface.h>
#include "common.h"

/* nbre de carte ethernet */
#define NETHER 1
/* index des interfaces réseaux */
static int  eth_index= 0;
#define ETH_NAME_LENGTH 32
static char eth_name [NETHER][ETH_NAME_LENGTH] = {{'e', 't', 'h', 0, 0, 0, 0,},};

#include <mhwsys/socket.h>
#include <mhwcore/net/ethernet.h>
#include <mhwcore/net/if.h>
#include <mhwcore/net/if_types.h>
#include <mhwcore/net/if_dl.h>

#include <mhwcore/netinet/in.h>
#include <mhwcore/netinet/if_ether.h>

#include <mhwcore/net/bpf.h>
#include <mhwsys/sockio.h>

struct eth_softc {
    struct arpcom common;		        /* Common Ethernet/ARP Structure */
    unsigned int  eth_flags;			/* ethernet link layer flags (normaly the same value as if_flags) */

    void (*if_init)  (struct eth_softc*);/* Interface init routine */
    void (*if_reset) (struct eth_softc*);/* Interface reset routine */

  /* specific information ... */
  /* ... */
  unsigned long device_id;
  unsigned long eth_buffer_size;
  int interrupted;
  unsigned long input_thread;
} eth_softc_list [NETHER];

#define MAX_PORT_COUNT 16
eth_id_t  port_ids_list [MAX_PORT_COUNT]; 

int eth_if_init (unsigned char *mac_addr, unsigned int filtre);
int eth_attach(int);

static void eth_null (struct eth_softc*);
static int eth_input (struct eth_softc*);
static void eth_start (struct ifnet*, struct mbuf*);
static int eth_ioctl (struct ifnet*, unsigned long, char*);
static void *eth_intr (void *args);
void stop_eth_it (void);
extern void eth_if_start (void);

extern void  shared_queue_init (eth_id_t id);
extern void  frame_delivery    (eth_id_t id, unsigned char* frame);
extern void *frame_consumption    (eth_id_t id);
extern unsigned char *get_cluster_from_free_list   (eth_id_t id);
extern void start_reception_process (void);
extern void eth_if_stop (void);
static void	eth_frame_free(char * frame, unsigned int size);

void eth_null (struct eth_softc* sc) {
/* 	MhwTraces (1, "\neth_null <0x%8x>\n", (int)sc); */
}

/* gestion de la routine d'interruption soft ;-)*/
static int eth_if_init_done = 0;
int eth_if_init (unsigned char *mac_addr, unsigned int filtre) {
  struct eth_softc *sc = &eth_softc_list [eth_index];
  int count = 0, error = 0;

  if (eth_if_init_done == 1) {
	MhwTraces (1, "eth_if_init : ethernet port already initialized\n");
	return PROCEDURE_OK;
  }
  if (eth_index >= NETHER) {
	MhwTraces (0, "eth_if_init : too many devices \n[current ethernet device index : %d]\n", eth_index);
	return -1;
  }
  net_memset (port_ids_list, 0, sizeof (port_ids_list));
  eth_list_ids( &count, port_ids_list);
  if (count <= 0) {
	MhwTraces (0, "eth_if_init.eth_list_ids : no available ethernet port !!\n");
	return -1;
  }

  sc->common.ac_if.if_unit = eth_index;
  sc->common.ac_if.if_name = eth_name[sc->common.ac_if.if_unit];

  sc->eth_flags &= ~(IFF_UP|IFF_ALLMULTI);

  /* init memory pool */
  shared_queue_init (port_ids_list[0]);


  /* open the ethernet device*/
  if ((mac_addr[0] + mac_addr[1] + mac_addr[2] + mac_addr[3] + mac_addr[4] + mac_addr[5]) == 0) {
	error = eth_init (port_ids_list[0], NET_NULL, get_cluster_from_free_list, frame_delivery);
	MhwTraces (1, "port.mhw.eth_if_init.eth_init : get the mac address from flash memory\n");
	net_bzero (mac_addr, 6);
	eth_option (port_ids_list[0], ETH_OPTION_GET_MAC_ADDRESS, mac_addr); /* remise à jour de la mac addr */
  } else
	error = eth_init (port_ids_list[0], mac_addr, get_cluster_from_free_list, frame_delivery);
  if (error < 0) {
	MhwTraces (0, "port.mhw.eth_if_init.eth_init : failed to initialize ethernet port id %x\n", port_ids_list[0]);
	return -1;
  } else if (error == 1) {
	MhwTraces (1, "port.mhw.eth_if_init.eth_init : The mac address is read only\n");
	net_bzero (mac_addr, 6);
	eth_option (port_ids_list[0], ETH_OPTION_GET_MAC_ADDRESS, mac_addr); /* remise à jour de la mac addr */
  }

  net_memcpy (sc->common.ac_enaddr, mac_addr, 6);
  MhwTraces(1, "eth_if_init => [MAC ADDRESS= <0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x>]\n",
			  mac_addr [0], mac_addr [1], mac_addr [2], mac_addr [3], mac_addr [4], mac_addr [5]);
  eth_if_init_done = 1;

#if 0
  eth_start_stop (port_ids_list[0], 1);
#endif

  return PROCEDURE_OK;
}

static int eth_if_start_done = 0;
static int eth_input_thread_created = 0;

extern unsigned int rx_ethernet_priority;
/**
 * creation du thread de reception pour les trames Ethernet
 */
void start_reception_process () {
	extern struct eth_softc eth_softc_list [];
	struct eth_softc *sc = &eth_softc_list[eth_index];
	struct ifnet *ifp = &sc->common.ac_if;
	if (eth_input_thread_created == 0) {
	  sc->interrupted = 0;
	  sc->input_thread = net_thread_create("intr_ethernet", /* NET_PRIO_HIGH */ rx_ethernet_priority, eth_intr, sc);
	  if (sc->input_thread == 0) {
		ether_ifdetach(ifp, 0);
		ifp->if_flags &= ~(IFF_RUNNING | IFF_BROADCAST | IFF_SIMPLEX | IFF_MULTICAST);
	  }
	  eth_input_thread_created = 1;
	} /* else */
/* 	  MhwTraces (1, "start_reception_process : ethernet input thread already created\n"); */	

	eth_if_start();
}

void eth_if_start () {
  if (eth_if_start_done == 0) {
	eth_start_stop (port_ids_list[0], 1);
	eth_if_start_done = 1;
#if 1
	MhwTraces (1, "port.mhw.eth_generic.eth_if_start : waiting 5 sec (P/CR # 4254)\n");
	MhwNetSleep (5); /* P/CR STB#4254 */
#endif /* 0 */
  } else
	MhwTraces (1, "eth_if_start : ethernet port already started\n");
}

void eth_if_stop () {
  if (eth_if_start_done == 1) {
	eth_start_stop (port_ids_list[0], 0);
	eth_if_start_done = 0;
  } else
	MhwTraces (1, "eth_if_start : ethernet port already stoped\n");	
}

int eth_attach(int idx) {
    struct eth_softc *sc = &eth_softc_list[idx];
    struct ifnet *ifp = &sc->common.ac_if;

    ifp->if_softc = sc;
    ifp->if_mtu = ETHERMTU;
	ifp->if_name = eth_name[sc->common.ac_if.if_unit];

	/* ifp->if_unit = eth_index; *//* c'est fait dans eth_if_init (à revoir)*/
#ifdef DBG_ETHERNET
    MhwTraces (0, "%s%d: %s ethernet address %6D\n", ifp->if_name, ifp->if_unit, sc->common.ac_enaddr, ":");
#endif
	/* à revoir après la démo OCAP */
	ifp->if_init  = /* eth_null; */ /* !!! */ (void (*)(void *)) eth_null;
	sc->if_init  = eth_null /* lemac_init */;
	sc->if_reset = eth_null /* lemac_reset */;

    ifp->if_flags   = (short)(IFF_BROADCAST | IFF_SIMPLEX | IFF_MULTICAST);
    ifp->if_output  = ether_output;
	ifp->if_start   = eth_start;
    ifp->if_ioctl   = eth_ioctl;
    ifp->if_type    = IFT_ETHER;
    ifp->if_addrlen = 6;
    ifp->if_hdrlen  = 14;
	ifp->if_snd.ifq_maxlen = ifqmaxlen;

    ether_ifattach(ifp, ETHER_BPF_SUPPORTED);

	ifp->if_flags |= IFF_RUNNING; /* !!! est ce que c'est ça place ?? !! je ne pense pas !! après OCAP on ... ;-))((*/

    return 0;
}


void *eth_intr (void *args) {
  struct eth_softc *sc = (struct eth_softc *)args;
  int error;

  MhwTraces (1, "### >>> eth_intr thread ID = 0x%x <<< ###\n", net_thread_id () );
  if (sc == NET_NULL) {
	MhwTraces (0, "\ndev_intr : ethernet reception process not started : null ifnet object\n");
	return NET_NULL;
  }
  while (sc->interrupted == 0) {
	
	CPU_USE_GET_TICKS();
	error = eth_input (sc);
	if (error != 0) {
	  MhwTraces (0, "\ndev_intr : eth_input failed <error : %d>!!\n", error);
	}
	CPU_USE_ADD_TICKS();
  }
  net_thread_exit (NET_NULL);
  return NET_NULL;
}

void stop_eth_it (void) {
  eth_softc_list[0].interrupted = 1; /* temporaire jusqu'a ce qu'on ait deux ports Ethernet sur la STB */
}
/* #define NEW_SHARED_QUEUE 1 */
#if defined (NET_DEBUG)
static int eth_frame_free_call = 0;
#endif /* NET_DEBUG */
void	eth_frame_free(char * frame, unsigned int size) {		/* free routine / not the usual */
  (void)size;
/*   MhwTraces (1, "eth_frame_free : 0x%x\n", frame); */
  *((unsigned long*)frame) = 0L;
#if defined (NET_DEBUG)
  eth_frame_free_call++;
#endif /* NET_DEBUG */
}

/* static int eth_frame_count = 0; */
int dump_beginning_of_ethernet_frame = 0;
static int eth_input (struct eth_softc *sc) {
  struct ether_header	eh;
  char					*data;
  unsigned int *frame_start;
  register struct mbuf	*m        = NET_NULL;
  register unsigned int	hlen      = sizeof(struct ether_header); /*sizeof return 16 au lieu de 14 */
  int					total_len, ip_udp_hdr = 28;

#ifdef THREAD_SEQ
  THREAD_SEQ_SET("EtI", 3, 0);
#endif

  data = frame_consumption (port_ids_list[0]);

  frame_start = (unsigned int *)  data;
  total_len   = (*(unsigned int*) data);
#ifdef NEW_SHARED_QUEUE
  m = *(struct mbuf**)(&data [MCLBYTES-4]);
#endif
  if (
	  ((total_len - hlen) > ETHERMTU) || /* Too big */
	  ((total_len /*  - hlen */) < ETHERMIN) || /* Too small */
	  (frame_start == NET_NULL) || /* invalid param*/
	  (total_len < 0)   /* invalid param*/
	 ) {
#ifdef NEW_SHARED_QUEUE
	 m_free (m);
#endif
	*frame_start = 0;
	sc->common.ac_if.if_ierrors++;
	MhwTraces (0, "\neth_input :  ERROR => <total len = %d / hlen = %d / frame = %d>\n", total_len, hlen, (int)frame_start);
	return NET_EIO;
  }
  
  data += 4; /* skip the length*/
  if (dump_beginning_of_ethernet_frame)
	DUMP_IO(data, 14,total_len,"First 50 bytes of the received Ethernet frame :\n");

#ifdef THREAD_SEQ
  THREAD_SEQ_SET("EtI", 3, 1);
#endif

  net_memcpy(&eh, data, hlen); /* save ethernet header */
  data      += hlen;           /* Skip Ethernet Header */
  total_len -= hlen;

#ifdef NEW_SHARED_QUEUE
  m->m_pkthdr.len = total_len;
  m->m_pkthdr.rcvif = &sc->common.ac_if;
  space = total_len < (MHLEN - 64) ? total_len : (MHLEN - 64);
  /* on laisse de la place au debut du mbuf ... / il ne faut pas que ce pool se mélange avec les autres mbuf */
  m->m_data += 64;
  net_memcpy (mtod(m, char*), data, space);
  m->m_len = space;
  (m->m_next)->m_data = data + space;
  (m->m_next)->m_len = total_len - space;
#else /* NEW_SHARED_QUEUE */

  MGETHDR (m, M_DONTWAIT, MT_DATA);
  if (m == NET_NULL) {
	*frame_start = 0; /* release frame */
	sc->common.ac_if.if_ierrors++;
	MhwTraces (0, "\neth_input :  MGETHDR ERROR\n");
	return NET_ENOMEM;
  }

  m->m_pkthdr.len = total_len; /* ip packet length without eth header */
  m->m_pkthdr.rcvif = &sc->common.ac_if;

#if 0
  if (total_len < MHLEN) {
	net_memcpy (mtod(m, char*), data, total_len);
	m->m_len = total_len;
  } else if (total_len > (MHLEN + MLEN)) {
	MCLGET(m, M_DONTWAIT);
	if ((m->m_flags & M_EXT) == 0) {
	  *frame_start = 0; /* release frame */
	  m_free(m);
	  sc->common.ac_if.if_ierrors++;
	  MhwTraces (0, "\neth_input : MCLGET ERROR\n");
	  return NET_ENOMEM;
	}
	net_memcpy (mtod(m, char*), data, total_len);
	m->m_len = total_len;
  } else { /* total_len > MHLEN && total_len < (MHLEN + MLEN) */
	MGET(m->m_next, M_DONTWAIT, MT_DATA);
	if (m->m_next == NET_NULL) {
	  *frame_start = 0; /* release frame */
	  m_free(m);
	  sc->common.ac_if.if_ierrors++;
	  MhwTraces (0, "\neth_input : MGET ERROR\n");
	  return NET_ENOMEM;
	}
	m->m_len = MHLEN;
	net_memcpy (mtod(m, char*), data, MHLEN);
	m->m_next->m_len = total_len - MHLEN;
	net_memcpy (mtod(m->m_next, char*), &data[MHLEN], m->m_next->m_len);
  }
  *frame_start = 0; /* release frame */
#else /* 0 */
	MGET(m->m_next, M_DONTWAIT, MT_DATA);
	if (m->m_next == NET_NULL) {
	  *frame_start = 0; /* release frame */
	  m_free(m);
	  /* 	sc->common.ac_if.if_ierrors++; */
	  MhwTraces (0, "\neth_input : MGET ERROR\n");
	  return NET_NULL;
	}
	m->m_next->m_ext.ext_buf   = (char*)frame_start;
	m->m_next->m_data          = data + ip_udp_hdr;
	m->m_next->m_flags        |= M_EXT;
	m->m_next->m_ext.ext_free  = eth_frame_free;
	m->m_next->m_ext.ext_ref   = NET_NULL;
	m->m_next->m_ext.ext_size  = MCLBYTES;
	m->m_next->m_len           = total_len - ip_udp_hdr;
	
	net_memcpy (mtod(m, char*), data, ip_udp_hdr);
	m->m_len = ip_udp_hdr;
#endif /* 0 */

/*   MhwTraces (0, "\neth_input : %d received bytes\n", total_len); */
#endif /* NEW_SHARED_QUEUE */

/* 	if (eh.ether_dhost[0] == 0x01 && eh.ether_dhost[2] == 0x5E) { */
/* 	  eth_frame_count++; */
/* 	  if ((eth_frame_count % 50) == 0) */
/* 		MhwTraces (0, "\neth_input : multicast frame count : %d\n", eth_frame_count); */
/* 	} */
	ether_input(&sc->common.ac_if, &eh, m);
 return 0;
}

static int eth_ioctl (struct ifnet *ifp, unsigned long cmd, char *data) {
  struct eth_softc *sc = ifp->if_softc;
  int s, error = 0;
  
/*    if ((sc->eth_flags & IFF_UP) == 0) */
/*  	return NET_EIO; */

    s = splimp();

    switch (cmd) {
        case SIOCSIFADDR:
        case SIOCGIFADDR:
        case SIOCSIFMTU:
                error = ether_ioctl(ifp, cmd, data);
                break;

	case SIOCSIFFLAGS: {
	  sc->if_init(sc);
	  break;
	}

	case SIOCADDMULTI:
	case SIOCDELMULTI:
	  {
		if (cmd == SIOCADDMULTI) {
		  error = eth_option (port_ids_list[0], ETH_OPTION_JOIN_GROUP, ((void*)data));
		  
		}

		if (cmd == SIOCDELMULTI) {
		  error = eth_option (port_ids_list[0], ETH_OPTION_LEAVE_GROUP, ((void*)data));
		}

	    /*
	     * Update multicast listeners
	     */
		sc->if_init(sc);
		error = 0;
	  }
	  break;
	  
	default: {
	    error = NET_EINVAL;
	  }
    }

    splx(s);
    return error;
}

static void eth_start (struct ifnet* ifp, struct mbuf *m) {
  char tx_buff [ETHER_MAX_LEN]; /* 1,5 Ko ça passe en pile. 
								   c'est mieux que de faire une protection de mutex sur une zone static.
								   c'est moins couteux */
  if ((ifp->if_flags & IFF_RUNNING) == 0)
	return;

  /*
   * Copy the packet to the board
   */
  if (m->m_pkthdr.len > ETHER_MAX_LEN) {
	m_freem(m);
	return;
  }

  m_copydata(m, 0, m->m_pkthdr.len, tx_buff);
#ifdef THREAD_SEQ
  THREAD_SEQ_SET("EtO", 3, 0);
#endif
/*   MhwTraces(1, "sending ethernet frame <len:%d>\n", m->m_pkthdr.len); */
  eth_send_frame (port_ids_list[0], (const unsigned char*)tx_buff, (unsigned int)m->m_pkthdr.len);

#ifdef THREAD_SEQ
  THREAD_SEQ_SET("EtO", 3, 1);
#endif
  m_freem(m);			/* free the mbuf */
}

#endif /* WIN32 */
