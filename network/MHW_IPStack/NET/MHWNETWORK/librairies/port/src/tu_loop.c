/* 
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
**  IDENTIFIER	 : $Id:
**
**  CREATION 	 : 
**  AUTHOR	     : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 17 Octobre 2006 (12:57) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

/**
 * liste de buffer pour la reception des data sous IT.
 * Elle est partagée par la routine d'interruption (allocation / ecriture) et 
 * la couche consomatrice, hors interruption (lecture / liberation).
 */
#if !defined (WIN32)

#include <stdarg.h>
#include <port/types.h>
#include <port/os_dep.h>
#include <port/rt_api.h>
#include <port/internal.h>
#include <util/util.h>
#include <port/MhwNetError.h>
#include <mhwsys/mbuf.h>

#include <mhwsys/socket.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/sysctl.h>

#include <mhwcore/net/if.h>

#include <mhwcore/netinet/in.h>
#include <mhwcore/netinet/in_systm.h>
#include <mhwcore/netinet/ip.h>
#include <mhwcore/netinet/in_pcb.h>
#include <mhwcore/netinet/in_var.h>
#include <mhwcore/netinet/ip_var.h>
#include <mhwcore/netinet/ip_icmp.h>
#include <mhwcore/netinet/icmp_var.h>
#include <mhwcore/netinet/udp.h>
#include <mhwcore/netinet/udp_var.h>
#include <mhwcore/net/ethernet.h>

#include <port/Ethernet_Interface.h>
#include <port/chunk_interface.h>

void  loop_shared_queue_init (eth_id_t id, struct ifnet *ifp);
void *loop_frame_consumption    (eth_id_t id);

void  loop_put_cluster_in_free_list   (struct mbuf *m);

void           loop_frame_delivery             (long, long, long, long, short, short);
unsigned char* loop_get_cluster_from_free_list (long, long, long, short);
void loop_mload_sections_flush (void);

extern void MhwTraces (int type, const char* msg, ...);
int loop_get_ts (
				 unsigned char **section, 
				 unsigned int *size, 
				 unsigned char *offset_ip
				 );

#define SECTION_COUNT 11676
#define QUEUE_LENGTH 300
static volatile void *paquet_queue [QUEUE_LENGTH+2];
static volatile void **qfirst;
static volatile void **qlast;
static volatile void **qbase, **qend;

#define FRAME_MAX_SIZE 0x800

/* static volatile char rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE]; */
static volatile char *rx_buffer;

static volatile char *free_frame_addr = 0;
static unsigned int free_elemt;

static  unsigned int intr_signal;

#ifdef TU_LOOP_LOCAL_TEST
static unsigned long tu_loop_id;
static void *tu_loop (void *arg);
#endif /* TU_LOOP_LOCAL_TEST */
#ifdef LOOP_USE_TCPIP_STACK
static unsigned long tu_loop_id;
static void *loopme_input (void *arg);
#endif /* LOOP_USE_TCPIP_STACK */

void loop_shared_queue_init (eth_id_t id, struct ifnet *ifp) {
  (void)id;
  
  rx_buffer = (char*) NetMalloc (QUEUE_LENGTH * FRAME_MAX_SIZE + FRAME_MAX_SIZE /* for alignement */, M_NOWAIT);
  if (rx_buffer == NET_NULL) {
	MhwTraces (0, "\n ################ loop_shared_queue_init : rx buffer allocation failed ###############\n");
	return;
  }
  free_frame_addr = &rx_buffer [0];
  net_memset ((void*)rx_buffer, 0, QUEUE_LENGTH * FRAME_MAX_SIZE);
  paquet_queue[0] = (void*)0xCAFECAFE;
  paquet_queue[QUEUE_LENGTH+1] = (void*)0xCAFECAFE;
  qfirst = qlast = qbase = &paquet_queue[1];
  qend = &paquet_queue[QUEUE_LENGTH];
  net_memset ((char*)qbase, 0, QUEUE_LENGTH * sizeof(void*));
  intr_signal = net_sem_create (0);
  free_elemt = QUEUE_LENGTH;

#ifdef RX_QUEUE_DBG
  MhwTraces (0, "\nshared_queue_init : paquet_queue <s=0x%08x / e=0x%08x>\n", (int)paquet_queue, (int)(&paquet_queue[QUEUE_LENGTH+1]));
  MhwTraces (0, "\nshared_queue_init : qfirst=0x%08x / qlast=0x%08x / qbase=0x%08x / qend=0x%08x\n", qfirst, qlast, qbase, qend);
  MhwTraces (0, "\nshared_queue_init : rx_buffer => start=0x%08x / end=0x%08x\n", (int)rx_buffer, (int)&(rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE - 1]));
#endif /* RX_QUEUE_DBG */
#ifdef TU_LOOP_LOCAL_TEST
  tu_loop_id = net_thread_create ("TU_LOOP", 63, tu_loop, (void*)ifp);
#endif /* TU_LOOP_LOCAL_TEST */

#ifdef LOOP_USE_TCPIP_STACK
  tu_loop_id = net_thread_create ("LOOPME_INPUT", 63, loopme_input, (void*)ifp);
#endif /* LOOP_USE_TCPIP_STACK */
}

static unsigned int mload_lack_of_memory_delivery = 0;
unsigned int mload_lack_of_memory_get = 0;

void loop_mload_sections_flush (void) {
  free_elemt = QUEUE_LENGTH;
  mload_lack_of_memory_delivery = 0;
  mload_lack_of_memory_get = 0;
  free_frame_addr = &rx_buffer [0];
  net_memset ((void*)rx_buffer, 0, QUEUE_LENGTH * FRAME_MAX_SIZE);
  paquet_queue[0] = (void*)0xCAFECAFE;
  paquet_queue[QUEUE_LENGTH+1] = (void*)0xCAFECAFE;
  qfirst = qlast = qbase = &paquet_queue[1];
  qend = &paquet_queue[QUEUE_LENGTH];
  net_memset ((char*)qbase, 0, QUEUE_LENGTH * sizeof(void*));
}
#ifdef INJECTION_INSIDE_CB
extern void injector_process_inside_cb (void);
#endif  /* INJECTION_INSIDE_CB */

void loop_frame_delivery (long cid, long did, long ec, long p1, short p2, short pid) {
  if (p1 == 0) {
	mload_lack_of_memory_delivery++;
	return;
  }
  if (*qlast) { /* ne peut pas se produire */
	MhwTraces (0, "loop_frame_delivery : queue managment error\n");
	for (;;);
  }
  *qlast = (void*)p1;
  if (qlast == qend)
	qlast = qbase;
  else
	qlast++;

#ifdef INJECTION_INSIDE_CB
  injector_process_inside_cb ();
#else /* !INJECTION_INSIDE_CB */
  net_sem_post(intr_signal);
#endif  /* INJECTION_INSIDE_CB */
}

void* loop_frame_consumption (eth_id_t id) {
  volatile void *p, **old_first;

  (void)id;

#ifndef INJECTION_INSIDE_CB
  do {
	net_sem_wait(intr_signal);
  } while (*qfirst == 0);
#endif  /* !INJECTION_INSIDE_CB */

  p = *qfirst;
  old_first = qfirst;
  if (qfirst == qend)
	qfirst = qbase;
  else
	qfirst++;
  *old_first = 0;
#if defined (CHECK_OVERFLOW)
  if ((unsigned int)p < (unsigned int)(&rx_buffer[0]) && (unsigned int)p > (unsigned int)(&rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE]))
	for (;;);
#endif
  return (void*)p;
}

unsigned char* loop_get_cluster_from_free_list (long cid, long did, long ec, short pid) {
  volatile char *free_frame = free_frame_addr;

  if (*((unsigned int*)free_frame_addr) == 0) {
	free_frame_addr += FRAME_MAX_SIZE;
	if (free_frame_addr >= &rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE]) {
	  free_frame_addr = &rx_buffer [0];
	}
	*((unsigned int*)free_frame) = 0x0ABCDEF0;
	--free_elemt;
	return (char*)free_frame;
  } else {
	mload_lack_of_memory_get++;
	return (char*)NET_NULL;
  }
}

void loop_put_cluster_in_free_list (struct mbuf *m) {
}

void MhwchunkprocessgetCallBacks (unsigned long *cb) {
  *cb = (unsigned long)&loop_get_cluster_from_free_list;
  cb ++;
  *cb = (unsigned long)&loop_frame_delivery;
}

#define LENGTH_MASK 0x0FFF;
int loop_get_ts (
				 unsigned char **section, 
				 unsigned int *size, 
				 unsigned char *offset_ip
				 ) {
  unsigned char *p;
  char off_num = 8;

  *offset_ip = off_num + 4;

  *section = loop_frame_consumption (NET_NULL /* to be clarified */);
  if (*section == 0)  {/* This shouldn't happen. */
	MhwTraces (0, "loop_get_ts : NET_NULL SECTION\n");
	return -1;
  }
  p= *section + 1;
  *size = (p[0] << 8 | p[1]) & LENGTH_MASK;
  *size -= (*offset_ip - 3 /* les trois premiers octets ne sont pas comptés dans la longueur de section */) + 4 /* crc length */;
  return 0;
}

#ifdef LOOP_USE_TCPIP_STACK
extern int build_udp_header(char* data, int len /* 1316 = 7 * 188 */);
extern void give_datagram_to_ip (struct mbuf *m);

void	loopme_free(char * frame, unsigned int size) {		/* free routine / not the usual */
  (void)size;
  *((unsigned long*)frame) = 0L;
}

void *loopme_input (void* a) {
  unsigned char			*section;
  int                    size;
  char                   off_ip;
  unsigned int          *frame_start;
  register struct mbuf	*m        = NET_NULL;
  int					total_len, ip_udp_hdr = 28;
  (void)a;
  
  for (;;) {
	loop_get_ts (&section, &size, &off_ip);
	m        = NET_NULL;
	frame_start = (unsigned int *) section;
	total_len   = size;
	
#ifdef LOOP_USE_TCPIP_STACK
	build_udp_header(section+off_ip, size - ip_udp_hdr);
#endif /* LOOP_USE_TCPIP_STACK */	
	if (frame_start == NET_NULL) {
	  *frame_start = 0;
	  /* 	sc->common.ac_if.if_ierrors++; */
	  MhwTraces (0, "\neth_input :  ERROR\n");
	  continue;
/* 	  return NET_NULL; */
	}
	
	MGETHDR (m, M_DONTWAIT, MT_DATA);
	if (m == NET_NULL) {
	  *frame_start = 0; /* release frame */
	  /* 	sc->common.ac_if.if_ierrors++; */
	  MhwTraces (0, "\neth_input :  MGETHDR ERROR\n");
	  continue;
/* 	  return NET_NULL; */
	}
	
	m->m_pkthdr.len = total_len;
	m->m_pkthdr.rcvif = NET_NULL;
	
	MGET(m->m_next, M_DONTWAIT, MT_DATA);
	if (m->m_next == NET_NULL) {
	  *frame_start = 0; /* release frame */
	  m_free(m);
	  /* 	sc->common.ac_if.if_ierrors++; */
	  MhwTraces (0, "\neth_input : MGET ERROR\n");
	  continue;
/* 	  return NET_NULL; */
	}
	m->m_next->m_ext.ext_buf   = section;
	m->m_next->m_data          = section + off_ip + ip_udp_hdr;
	m->m_next->m_flags        |= M_EXT;
	m->m_next->m_ext.ext_free  = loopme_free;
	m->m_next->m_ext.ext_ref   = NET_NULL;
	m->m_next->m_ext.ext_size  = MCLBYTES;
	m->m_next->m_len           = size - ip_udp_hdr;
	
	net_memcpy (mtod(m, char*), section + off_ip, ip_udp_hdr);
	m->m_len = ip_udp_hdr;
	
	give_datagram_to_ip (m);
  }
  return 0;
}

extern unsigned int sem_ip_soft_it;
#include <mhwcore/net/if_handoff.h>

void give_datagram_to_ip (struct mbuf *m) {
   unsigned int signal;
   struct ifqueue *inq;
   
   signal = sem_ip_soft_it;
   inq = &ipintrq;
   (void) IF_HANDOFF(inq, m, NET_NULL, signal);
}


/* nbre de carte ethernet */
#define NLOOP 1
#define LOOPMTU ETHERMTU
#define LOOP_NAME_LENGTH 32
static char loop_name [NLOOP][LOOP_NAME_LENGTH] = {{'l', 'o', 'o', 'p', 0, 0, 0,},};

#include <mhwsys/socket.h>
#include <mhwcore/net/ethernet.h>
#include <mhwcore/net/if.h>
#include <mhwcore/net/if_types.h>
#include <mhwcore/net/if_dl.h>

#include <mhwcore/netinet/in.h>
#include <mhwcore/netinet/if_ether.h>

#include <mhwcore/net/bpf.h>
#include <mhwsys/sockio.h>

struct loop_softc {
  struct 	ifnet	ac_if;			/* network-visible interface */
  void (*if_init)  (struct loop_softc*);/* Interface init routine */
  void (*if_reset) (struct loop_softc*);/* Interface reset routine */
  unsigned int loop_flags;
} loop_softc_list [NLOOP];
 static int loop_index = 0;

int loop_if_init (unsigned char *mac_addr, unsigned int filtre);
int loop_attach(int);

static void loop_null (struct loop_softc*);
static int loop_ioctl (struct ifnet*, unsigned long, char*);

void loop_null (struct loop_softc* sc) {
	MhwTraces (0, "\n\t>>> loop_null <<<\n");
}

/* gestion de la routine d'interruption soft ;-)*/

int loop_if_init (unsigned char *mac_addr, unsigned int filtre) {
  struct loop_softc *sc = &loop_softc_list [loop_index];

  if (loop_index >= NLOOP) {
	MhwTraces (0, "loop_if_init : too many devices \n[current ethernet device index : %d]\n", loop_index);
	return -1;
  }
  loop_name[loop_index][net_strlen (loop_name[loop_index])] = 0;
  sc->ac_if.if_name = loop_name[loop_index];
  sc->ac_if.if_unit = loop_index++;

  sc->loop_flags &= ~(IFF_UP|IFF_ALLMULTI);

  return 0;
}

int loop_attach(int idx) {
    struct loop_softc *sc = &loop_softc_list[idx];
    struct ifnet *ifp = &sc->ac_if;

    ifp->if_softc = sc;
    ifp->if_mtu = LOOPMTU;

	ifp->if_init  = (void (*)(void *)) loop_null;
	sc->if_init  = loop_null /* lemac_init */;
	sc->if_reset = loop_null /* lemac_reset */;

    ifp->if_flags   = (short)(IFF_BROADCAST | IFF_SIMPLEX | IFF_MULTICAST);
    ifp->if_output  = NET_NULL; /* this interface is one way. (only the reception is supported)*/
	ifp->if_start   = NET_NULL; /* this interface is one way. (only the reception is supported)*/
    ifp->if_ioctl   = loop_ioctl;
    ifp->if_type    = IFT_ETHER;
    ifp->if_addrlen = 0;
    ifp->if_hdrlen  = 0;
	ifp->if_snd.ifq_maxlen = 0; /* this interface is one way. (only the reception is supported)*/

    ether_ifattach(ifp, ETHER_BPF_SUPPORTED);

	ifp->if_flags |= IFF_RUNNING; /* !!! is it the good place of this initialisation ?? !! */
    return 1;
}

static int loop_ioctl (struct ifnet *ifp, unsigned long cmd, char *data) {
  int s, error = 0;
  
    s = splimp();

    switch (cmd) {
        case SIOCSIFADDR:
        case SIOCGIFADDR:
        case SIOCSIFMTU:
/*                 error = ether_ioctl(ifp, cmd, data); */
                break;

	case SIOCSIFFLAGS: {
/* 	  sc->if_init(sc); */
	  break;
	}

	case SIOCADDMULTI:
	case SIOCDELMULTI:
	    /*
	     * Update multicast listeners
	     */
/* 	  sc->if_init(sc); */
	  error = 0;
	  break;
	  
	default: {
	    error = NET_EINVAL;
	  }
    }

    splx(s);
    return error;
}

#endif /* LOOP_USE_TCPIP_STACK */


/**
 * #################################################################################
 */
#ifdef TU_LOOP_LOCAL_TEST

/* #define CHUNK_TEST 1 */

#if defined (CHUNK_TEST)

static unsigned int chunk_size = 188*512*2;
static unsigned int chunk_number = 3;
static unsigned int current_chunk_index = 0;
static unsigned int remaining_size_in_current_chunk;

typedef struct {
  unsigned char  *chunk_addr;
  unsigned char   chunk_status;
  unsigned char   unused [3];
} chunk_object;

#define CHUNK_BUSY 0

/* chunks maximum number is set to 8 */
#define CHUNK_MAX_NUMBER 8
static chunk_object chunk_list [CHUNK_MAX_NUMBER]; /* max chunk number = 10 */

void wait (void) {
  MhwTraces (0, "\n\t##############\n\twait : injector functioning inconsistency\n\tall is stoped\n\t##############\n");
  for (;;);
}

unsigned char chunk [188*512*2*3];
void init_chunk (void) {
  int i;
  net_memset (chunk_list, 0, sizeof (chunk_object) * CHUNK_MAX_NUMBER);
  net_memset (chunk, 0, sizeof (chunk));
  for(i = 0; i < chunk_number; i++) {
	chunk_list[i].chunk_addr = &chunk[i*188*512*2];
	chunk_list[i].chunk_status = 1;
  }

}

#define min(x,y) ((x > y) ? y : x)

#endif /* CHUNK_TEST */

char section_data [2048];
extern eth_id_t  port_ids_list[];
/* #define NEW_SHARED_QUEUE 1 */
void *tu_loop (void *arg) {
  int b = 0, max_busy = 0, max_busy_prev = 0, i = 1, j = 0, first_time = 1;
  unsigned char	*p, *data;
  unsigned char tid;/* off = 0 */
  unsigned short section_length = 0;/* off = 1 */
  /* unsigned char section_number = 0; */ /* off = 6 */
  /* unsigned char last_section_number = 0; */ /* off = 7 */
  char *ip_section, off_num, off_ip, off_ts, hdr_ip;
  unsigned int section_count = 0, last_section_count = 0, lost_section = 0;
  struct ip *ip;
  unsigned int waiting = 0;
/*   long start_time = 0, end_time = 0; */
  unsigned int   total_copied_size = 0, lost = 0;

  MhwTraces (1, "### >>> TU_LOOP thread ID = 0x%x <<< ###\n", net_thread_id () );

#if defined (CHUNK_TEST)
  init_chunk ();
#endif

#define OLD_STREAM 1

  hdr_ip = 28;
#ifdef OLD_STREAM
  off_ip = 8;
  off_ts = off_num = off_ip + hdr_ip;
#else /* ! OLD_STREAM */
  off_num = 8;
  off_ip = off_num + 4;
  off_ts = off_ip + hdr_ip;
#endif /*  OLD_STREAM */
  for (;;) {
	p = data = loop_frame_consumption (port_ids_list[0]);
/* 	if (start_time == 0) */
/* 	  get_dli_ticks (&start_time); */
/* 	tid = *p; */

	p= data + 1;
	section_length = p[0];
	section_length = section_length << 8;
	section_length = section_length | p[1];
	section_length = section_length & LENGTH_MASK;

/* 	p = data + 8; */
/* 	ip_section = p; */

	last_section_count = section_count;

	p = data + off_num;
	section_count = p[0];
	section_count = section_count << 8;
	section_count = section_count | p[1];
/* 	section_count = p[1]; */
/* 	section_count = section_count << 8; */
/* 	section_count = section_count | p[0]; */

	if (first_time) {
	  last_section_count = section_count;
	  first_time = 0;
	} else {
	  if (last_section_count < section_count) {
		j = section_count - last_section_count;
	  } else /* (last_section_count > section_count) */ {
		j = section_count + (SECTION_COUNT - last_section_count);
	  }
	  if (j != 1)
		lost_section += (j - 1);
	}
	p  = data + off_ts;
	ip = data + off_ip;
#ifdef CHUNK_TEST
	{
	  unsigned int   ii = 0, current_size = 0;
	  do {                 /* start : demux input buffer filling */
		ii = 0; 
		current_size = 0;

		if (chunk_list[current_chunk_index].chunk_status == CHUNK_BUSY) {
		  wait (); /* this should never happen */
		}
		current_size = min (section_length, remaining_size_in_current_chunk);
		if (current_size == 0) {
		  current_chunk_index = (current_chunk_index + 1) % 3;
		  remaining_size_in_current_chunk = chunk_size;
		  continue;
		}
		net_memcpy (&(chunk_list[current_chunk_index].chunk_addr[chunk_size - remaining_size_in_current_chunk]), &p[ii], current_size);
		total_copied_size += current_size;
		remaining_size_in_current_chunk -= current_size;
		ii += current_size;
		section_length -= current_size;
	  } while (section_length > 0); /* end   : demux input buffer filling */

	}
	++free_elemt;
	b = SECTION_COUNT - free_elemt;
	max_busy_prev = max_busy;
	max_busy = b > max_busy ? b : max_busy;
	b = max_busy;
#else /* ! CHUNK_TEST */
	net_memcpy (section_data, data + 8, section_length - 8);
	ip = (struct ip *)section_data;
#endif /* CHUNK_TEST */
	*((unsigned int*)data) = 0; /* release frame */
	if ((i % 2000) == 0) {
#ifdef CHUNK_TEST
	  if ((lost = (total_copied_size / i)) != 1349) {
		MhwTraces (0, "WARNING : loop(*2000)=%d / total copied size = %d\n", i, total_copied_size);
	  }
	  MhwTraces (0, "received sections=%10d> / lost section=%10d / lack of memory=%10d / max busy= %4d / free bloc= %4d\n", 
				 i, lost_section, mload_lack_of_memory_get, max_busy, free_elemt);
	  if (max_busy >= 599)
		max_busy = 0;
#else /* ! CHUNK_TEST */
	  MhwTraces (0, "received sections=%10d> / lost section=%10d / lack of memory=%10d\n", i, lost_section, mload_lack_of_memory_get);
#endif /* CHUNK_TEST */

	}
	i++;
  }
  return NET_NULL;
}
#endif /* TU_LOOP_LOCAL_TEST */

#endif /* WIN32 */
