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
**  IDENTIFIER	 : $Id: rx_queue.c,v 1.11 2006/12/15 08:36:36 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 15 Decembre 2006 (09:34) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

/**
 * liste de buffer pour la reception des data sous IT.
 * Elle est partagée par la routine d'interruption (allocation / ecriture) et 
 * la couche consomatrice, hors interruption (lecture / liberation).
 */
#include <stdarg.h>
#include <port/os_dep.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/Ethernet_Interface.h>
#include <mhwsys/mbuf.h>

/* typedef struct { */
  /* functions */
/* void   (*_shared_queue_init)          (eth_id_t); */
/* void   (*_frame_delivery)             (eth_id_t, char*); */
/* void*  (*_frame_consumption)          (eth_id_t); */

/* char*  (*_get_cluster_from_free_list) (eth_id_t); */
/* void   (*_put_cluster_in_free_list)   (struct mbuf*); */

  /* fields */
 /*  unsigned int flags; */ /* debug, check overflow, ....*/
/*   unsigned int queue_length; */

/*   volatile void *paquet_queue[QUEUE_LENGTH+2]; */
/*   volatile void **qfirst; */
/*   volatile void **qlast; */
/*   volatile void **qbase, **qend; */

/*   unsigned int  element_max_size; */
/*   volatile char rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE]; */
/*   volatile char *free_frame_addr; */

/*   volatile unsigned int intr_signal; */

/* } shared_queue; */

/* int shared_queue_constructeur (unsigned int q_length, unsigned int max_elmt_size) { */
/* } */

void shared_queue_flush (void);
void  shared_queue_init (eth_id_t id);
void  frame_delivery    (eth_id_t id, unsigned char* frame);
void *frame_consumption    (eth_id_t id);
static void do_queue_flush (void);
static int frame_consumption_in_progress = 0;
static int flush_requested = 0;
unsigned char *get_cluster_from_free_list (eth_id_t id);
void  put_cluster_in_free_list   (struct mbuf *m);

extern void MhwTraces (int type, const char* msg, ...);

#define QUEUE_LENGTH 64 /*david*/
static volatile void *paquet_queue [QUEUE_LENGTH+2];
static volatile void **qfirst;
static volatile void **qlast;
static volatile void **qbase, **qend;

#define FRAME_MAX_SIZE 0x800
/* static volatile char rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE]; */
static volatile char *rx_buffer = NET_NULL;
static volatile char *free_frame_addr = 0;
static volatile char *allocated_area = 0;

volatile unsigned int intr_signal;


/* static int frame_in = 0, frame_out = 0, dbg_queue = 0; */

void shared_queue_flush (void) {
  if (flush_requested != 0) {
	MhwTraces (0, "\n ### shared_queue_flush : in progress ... ###\n");
	return;
  }
  flush_requested = 1;  
}

void do_queue_flush (void) {
  char *old_qfirst = (char *)*qfirst;

  if (*qfirst) *qfirst = 0;
  if (old_qfirst) *((unsigned int*)old_qfirst) = 0x0;

  while (qlast != qfirst) {
	*((unsigned int*)free_frame_addr) = 0x0;
	free_frame_addr -= FRAME_MAX_SIZE;
	if (free_frame_addr < &rx_buffer [0])
	  free_frame_addr = &rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE - 1];
	*((unsigned int*)free_frame_addr) = 0x0;
	if (qlast == qbase)
	  qlast = qend;
	else
	  qlast--;
  }
  flush_requested = 0;
/*   MhwTraces (1, "\n ### shared_queue_flush : done ###\n"); */
}

void shared_queue_init (eth_id_t id) {
  int requested_size = QUEUE_LENGTH * FRAME_MAX_SIZE + FRAME_MAX_SIZE/* for alignement */;

  (void)id;

  allocated_area = (char*) NetMalloc (requested_size, M_NOWAIT);
  if (allocated_area == NET_NULL) {
	MhwTraces (0, "\n ################ shared_queue_init : rx buffer allocation failed ###############\n");
	return;
  }

  rx_buffer = (char *)(((int)allocated_area & ~(FRAME_MAX_SIZE - 1)) + FRAME_MAX_SIZE - 4/* alignement sur 2048-4*/);

  free_frame_addr = &rx_buffer [0];
  net_memset ((void*)rx_buffer, 0, QUEUE_LENGTH * FRAME_MAX_SIZE);
  paquet_queue[0] = (void*)0xCAFECAFE;
  paquet_queue[QUEUE_LENGTH+1] = (void*)0xCAFECAFE;
  qfirst = qlast = qbase = &paquet_queue[1];
  qend = &paquet_queue[QUEUE_LENGTH];
  net_memset ((char*)qbase, 0, QUEUE_LENGTH * sizeof(void*));
  intr_signal = net_sem_create (0);
#ifdef RX_QUEUE_DBG
  MhwTraces (1, "\nshared_queue_init : paquet_queue <s=0x%08x / e=0x%08x>\n", (int)paquet_queue, (int)(&paquet_queue[QUEUE_LENGTH+1]));
  MhwTraces (1, "\nshared_queue_init : qfirst=0x%08x / qlast=0x%08x / qbase=0x%08x / qend=0x%08x\n", qfirst, qlast, qbase, qend);
  MhwTraces (1, "\nshared_queue_init : rx_buffer => start=0x%08x / end=0x%08x\n", (int)rx_buffer, (int)&(rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE - 1]));
#endif /* RX_QUEUE_DBG */ 
}

extern int dump_beginning_of_ethernet_frame;
void frame_delivery (eth_id_t id, unsigned char* pkt) {
  (void)id;
  if (*qlast) { /* ne peut pas se produire */
	/* 	MhwTraces (1, "\n\t###>>> frame_delivery failed  <0x%x> <<<###\n", pkt); */ /* context d'IT => pas de traces*/
	for (;;);
  }
  *qlast = pkt;
  if (qlast == qend)
	qlast = qbase;
  else
	qlast++;
/*   frame_in ++; */
  net_sem_post(intr_signal);
}

#if defined (NET_DEBUG)
static int frame_consumption_count = 0;
#endif /* NET_DEBUG */

void* frame_consumption (eth_id_t id) {
  volatile void *p, **old_first;
  (void)id;

/*   while (*qfirst == 0) */
/* 	MhwNetUSleep (1000); */

 retry:
  do {
#if 1
	frame_consumption_in_progress = 0; /* to do flush */
#endif /* 1 */
	net_sem_wait(intr_signal);
#if 1
	while (flush_requested) {
	  MhwTraces (1, "\n\t###>>> frame_consumption : waiting (flush requested) ... <<<###\n");
	  MhwNetUSleep (1000);
	}
	frame_consumption_in_progress = 1;
#endif /* 1 */
  } while (*qfirst == 0);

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
  if (frame_consumption_in_progress == 0) /* interrupted by hardware IT */
	goto retry;
  frame_consumption_in_progress = 0;
#if defined (NET_DEBUG)
  frame_consumption_count++;
#endif /* NET_DEBUG */
  return (void*)p;
}

#if 1
#ifdef ST20TP4_CC2_0_0
static int set_prio = 1;
#include <task.h>
#endif /* ST20TP4_CC2_0_0 */

#endif /* 1 */

#if defined (NET_DEBUG)
static unsigned long lack_of_memory = 0;
static unsigned long free_memory    = 0;
#endif /* NET_DEBUG */

extern unsigned int dli_rx_ethernet_priority;

unsigned char* get_cluster_from_free_list (eth_id_t id) {
  volatile char *free_frame;

  (void)id;

#if 1
#ifdef ST20TP4_CC2_0_0
  if (set_prio) {
	task_t *id;
	set_prio = 0;

	task_lock();
	id = task_id ();
	task_unlock ();
	task_priority_set (id, dli_rx_ethernet_priority);
  }
#endif /* ST20TP4_CC2_0_0 */

  if (flush_requested) {
#if 0
	while (frame_consumption_in_progress) { /* dans le cas ou c'est le contecxt d'interruption qui appelle cette fonction : on ne peut faire un sleep*/
 	  MhwNetUSleep (10000);
 	}
#else /* 0 */
	if (frame_consumption_in_progress == 1) /* obliger "frame_consumption" à recommencer */
	  frame_consumption_in_progress = 0;
#endif /* 0 */
	do_queue_flush ();
  }

#endif /* 1 */
  free_frame = free_frame_addr;
  if (*((unsigned int*)free_frame_addr) == 0) {
	free_frame_addr += FRAME_MAX_SIZE;
	if (free_frame_addr >= &rx_buffer[QUEUE_LENGTH * FRAME_MAX_SIZE]) {
	  free_frame_addr = &rx_buffer [0];
	}
	*((unsigned int*)free_frame) = 0x0ABCDEF0;
#if defined (NET_DEBUG)
	free_memory++;
#endif /* NET_DEBUG */
	return (char*)free_frame;
  } else {
/*  	MhwTraces (1, "###>>> get_cluster_from_free_list : no more free frame <<<###\n"); */
/* 	MhwNetSleep (1); */
#if defined (NET_DEBUG)
#if 0
 	if ((++lack_of_memory % 20) == 0)
#else /* 0 */
	++lack_of_memory;
#endif /* 0 */
#endif /* NET_DEBUG */
	return (char*)NET_NULL;
  }
}

void put_cluster_in_free_list (struct mbuf *m) {
}
