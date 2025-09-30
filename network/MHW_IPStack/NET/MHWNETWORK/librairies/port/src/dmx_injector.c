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
**  IDENTIFIER	 : $Id: dmx_injector.c,v 1.13 2006/12/14 16:25:44 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 14 Decembre 2006 (17:20) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#include <port/types.h>
#include <port/internal.h>
#include <port/os_dep.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/Ethernet_Interface.h>
#include <port/chunk_interface.h>

#define DEMUX_DEVICE_ID              34
#define DEMUX_SET_CHUNK          0x025E
#define DEMUX_INFO_CHUNK         0x025F
#define DEMUX_CHUNK_RELEASE      0x0261
#define DEMUX_FLUSH_BUFFER       0x0262
#define EVT_DEMUX_COMPLETE_CHUNK 0x00F0
#define RET_EVENT                0x0000
#define GET_EVENT                0x0001

extern int Device_Call ( long Client_Id, long Device_Id, long Call_Cmde, char *Em_Adr, char *Rec_Adr, long *Call_Report, long *Error_Code );
extern int Device_Event (long Client_Id, long Device_Id, long Event_Cmde, long Event_Code, long Event_Priority, long *Error_Code);
extern int Device_Open_Channel (long*, long*);
extern int Device_Open_Device (long, long, long*);
extern int Device_Free_Buffer(int  Client_Id, char*  Buffer_Adr, int* Error_Code);
struct ifnet;
extern void loop_shared_queue_init (eth_id_t, struct ifnet *);
extern void loop_mload_sections_flush (void);
extern void MhwSimulTRPInjection (void);

#ifdef LOOP_DEBUG
#define DISPLAY_TRACES(x) MhwTraces x
#else  /* !LOOP_DEBUG */
#define DISPLAY_TRACES(x)
#endif /*  LOOP_DEBUG */
#ifndef min
#define min(a,b) (a > b ? b : a)
#endif /* min */

/**
 * vérifier rec_addr
 */
#ifdef NEW_CHUNK_API

/* ################################################################################## */
/* ################################## VERY IMPORTANT ################################ */
/* ###### <CHUNK_SIZE must be multiple of 7 and 188 => CHUNK_SIZE=7 * 188 * N> ###### */
/* ################################################################################## */

#if defined(WIN32)

/* ###### N = 128 datagramm per chunk ###### */
#define CHUNK_SIZE   (7*188*128)
#undef __FreeBSD__
#include <MHOK.h> /* pour accéder à la valeur de "MHOK_MIN_P4_PRIO" */
#define __FreeBSD__

#else /* ! WIN32 */

/* ###### N = 64 datagramm per chunk ###### */
#define CHUNK_SIZE   (7*188*64)

#endif /* WIN32 */

#define CHUNK_NUMBER      10
#ifndef CHUNK_CALLBACK
#define CHUNK_ALIGNMENT 128
#endif /* CHUNK_CALLBACK */

/* ################################################################################## */

#endif /* NEW_CHUNK_API */

/**
 * chunk infos
 */

typedef struct {
  unsigned char  *chunk_addr;
  /*   unsigned char   chunk_status; */ /* c'est plus rapide de flasher les status en les regroupant */
  unsigned char   unused [3];
} chunk_object;

typedef struct {
  /* common */
  unsigned long  chunk_size;
  unsigned short chunk_number;
  unsigned short unused1;
  unsigned long  pending_chunk_filling;

/* chunks maximum number is set to 16 */
#define CHUNK_MAX_NUMBER 16
  chunk_object chunk_list [CHUNK_MAX_NUMBER]; /* max chunk number = 16 */
  unsigned long chunks_status;
} dmx_chunk;

dmx_chunk chunk_info;

static unsigned long current_chunk_index = 0;
static unsigned long remaining_size_in_current_chunk;

#define chunk_list      chunk_info.chunk_list
#define chunk_number    chunk_info.chunk_number
#define chunk_size      chunk_info.chunk_size
/* #define chunk_status(x) chunk_list[x].chunk_status */

/**
 * chunk status 
 */
#define CHUNK_BUSY    0x0 /* the owner is demux device */
#define CHUNK_FREE    0x1 /* the owner is the middleware */
#define CHUNK_PENDING 0x2 /* the owner is demux device */

static int           injector_started  = 0;
static int           injector_ready  = 0;
static long          demux_client_id = -1;
static unsigned char rec_addr [128];                /**/
#ifdef NEW_CHUNK_API
static unsigned char em_addr [128];                /**/
#endif /* NEW_CHUNK_API */
static unsigned int  complete_signal = -1;               /* to signal that a chunk has been processed by the demux device */
/* static unsigned char *demux_chunk_complete_addr;  */    /* to check the address of the chunk that has been processed by the demux device */

static unsigned int  allow_callback = 0;
static unsigned int  pump_lock = -1;                  /* to protect the ip pump */
static unsigned int  pump_control = -1;                  /* to control the ip pump : start / stop */
static unsigned int  stop_chunk_processing = 0;     /* */
static unsigned int  quit_chunk_processing = 0;     /* */
static unsigned long current_released_chunk_index = 0;
static unsigned short wait_for_complete_event = 0;

/* #define TRP_CHECK_SYNCHRO 1 */
/* #define CHECK_CHUNK_INTEGRITY 1 */

#ifdef CHECK_CHUNK_INTEGRITY

#define PID_MASK                            0x01FFF
#define TRANSPORT_ERROR_INDICATOR_MASK      0x08000
#define PLAYLOAD_UNIT_START_INDICATOR_MASK  0x04000
#define TRANSPORT_PRIORITY_MASK             0x02000
#define TRANSPORT_SCRAMBLING_CONTROL_MASK   0x000C0
#define ADAPTATION_FIELD_CONTROL_MASK       0x00030
#define CONTINUITY_CONTROL_MASK             0x0000F

#define DO_CHECK_CHUNK_INTEGRITY(p, i) { \
  unsigned short pid; \
  unsigned char continuity, start, error, priority, scrambling, adaptation; \
  pid = *(p+1) << 8 | *(p+2); \
  error = pid & TRANSPORT_ERROR_INDICATOR_MASK; \
  start = pid & PLAYLOAD_UNIT_START_INDICATOR_MASK; \
  priority = pid & TRANSPORT_PRIORITY_MASK; \
  pid = pid & PID_MASK; \
  continuity = *(p + 3); \
  scrambling = continuity & TRANSPORT_SCRAMBLING_CONTROL_MASK; \
  adaptation = continuity & ADAPTATION_FIELD_CONTROL_MASK; \
  continuity = continuity & CONTINUITY_CONTROL_MASK; \
  MhwTraces (0, "%4d) pid:%5d / cont:%3d / start:%2d / error:%2d / priority:%2d / scrambling:%2d / adapt:%2d\n", \
			 i, pid, continuity, start, error, priority, scrambling, adaptation); \
}

#endif /* CHECK_CHUNK_INTEGRITY */

/**
 * protos
 */
long injector_init                 (void);
void *injector_process             (void*);
long give_chunk_to_demux           (unsigned char *chunk_addr);
long event_subscription            (int event_cmd/* GET_EVENT or RET_EVENT */);
#ifdef CHUNK_CALLBACK
long demux_chunk_complete_event_cb (long client_id, long device_id, long p1, short p2);
#else  /* CHUNK_CALLBACK */
long demux_chunk_complete_event_cb (long client_id, long device_id, long evt_code, long p1, short p2);
#endif  /* CHUNK_CALLBACK */
long demux_flush_buffer            (void);
void shared_queue_flush (void);

/* static void set_chunks_status      (int); */

#ifdef TRP_CHECK_SYNCHRO
static int check_synchro (unsigned char *section, int count);
#endif /* TRP_CHECK_SYNCHRO */

static unsigned long injector_id;
/**
 *>>>>>>>>>>>>>>>>>> ==========
 *>>>>>>>>>>>>>>>>>> public API
 *>>>>>>>>>>>>>>>>>> ==========
 */

extern unsigned int mvm_priority;
extern unsigned int injector_process_priority;

#if defined (ST20TP4_CC2_0_0)
static int mvm_set_prio = 1;
#include <task.h>
#endif /* ST20TP4_CC2_0_0 */
/**
 * injector initialization
 */
long MhwChunkProcessInit (long cid) {
  long error;

  if (injector_ready != 0) {
	MhwTraces (0, "injector_init : the demux injector is already initialized !\n");
	return 0;
  }

  /* changement de la priorité de la MVM */
#ifdef ST20TP4_CC2_0_0
  if (mvm_set_prio) {
	task_t *id;
	mvm_set_prio = 0;

	task_lock();
	id = task_id ();
	task_unlock ();
	task_priority_set (id, mvm_priority /*MHOK_MAX_P3_PRIO*/);
	MhwTraces (0, "MhwChunkProcessInit : <mvm priority = %d>\n", mvm_priority);
  }
#endif /* ST20TP4_CC2_0_0 */

  pump_lock = net_mutex_create_0 ();

#ifdef LOOP_USE_TCPIP_STACK
  loop_shared_queue_init (0, 0);
#endif /* !LOOP_USE_TCPIP_STACK */
  demux_client_id = cid;
  if (complete_signal != -1) /* from previous session*/
	net_sem_destroy(complete_signal);
  if (pump_control != -1) /* from previous session*/
	net_sem_destroy(pump_control);

  chunk_info.chunks_status = 0xFF000000; /* for test */
  error = injector_init ();
  if (error != 0) {
	return error;
  }
#ifdef INJECTION_INSIDE_CB
  current_chunk_index = 0;
  remaining_size_in_current_chunk = chunk_size;
#else /* INJECTION_INSIDE_CB */
#if defined (WIN32)
  injector_process_priority = MHOK_MIN_P4_PRIO + 1;
#endif /* WIN32 */
  injector_id = net_thread_create ("INJECTOR", injector_process_priority/* NET_PRIO_HIGH */, injector_process, (void*)0);
#endif /* INJECTION_INSIDE_CB */
  return 0;
}

/**
 * injector start
 */
/* static int init_first_time = 1; */
int MhwChunkProcessStart (void) {
  int error = -1;

  net_mutex_lock_0 (pump_lock);
  if (injector_ready == 0) {
	MhwTraces (0, "MhwChunkProcessStart : The demux injector process can not be started, it is not yet initialized\n");
	net_mutex_unlock_0 (pump_lock);
	return error;
  }

#if 0
  stop_chunk_processing = 0;
#endif /* 0 */

/*   if (init_first_time) { */
/* 	current_released_chunk_index = 0; */
/* 	init_first_time = 0; */
/*   } */
/*   current_released_chunk_index = 0; */
  net_sem_post(pump_control);
  injector_started = 1;
  net_mutex_unlock_0 (pump_lock);
  return 0;
}

/**
 * injector stop
 */
int MhwChunkProcessStop () {
  int error = -1;

  net_mutex_lock_0 (pump_lock);

  if (injector_started == 0) {
	MhwTraces (0, "MhwChunkProcessStop : The demux injector process is not started\n");
	net_mutex_unlock_0 (pump_lock);
	return error;
  }
  injector_started = 0;

  if (injector_ready == 0) {
	MhwTraces (0, "MhwChunkProcessStop : The demux injector process is not initialized\n");
	net_mutex_unlock_0 (pump_lock);
	return error;
  }
#if 0
  stop_chunk_processing = 1;
/*   demux_flush_buffer (); */
#endif /* 0 */
  demux_flush_buffer ();

#if (defined (LOOP_USE_TCPIP_STACK) || defined (USE_TCPIP_STACK))
#if (defined (LOOP_USE_TCPIP_STACK))
  loop_mload_sections_flush ();
#else /* (defined (LOOP_USE_TCPIP_STACK))*/
  shared_queue_flush();
#endif /* (defined (LOOP_USE_TCPIP_STACK)) */
#endif /* (defined (LOOP_USE_TCPIP_STACK) || defined (USE_TCPIP_STACK)) */

#if 0
  chunk_info.chunks_status = 0xFFFFFFFF;
  current_released_chunk_index = 0;
#endif /* 1 */

  if (wait_for_complete_event == 1) {
	MhwTraces (1, "\nMhwChunkProcessStop : notify injector process\n");
	net_sem_post(complete_signal);
  }
  remaining_size_in_current_chunk = chunk_size; /* flush current chunk */
  net_mutex_unlock_0 (pump_lock);
  return 0;
}

/**
 * injector abort
 */
int MhwChunkProcessAbort () {
  int error = -1;

  net_mutex_lock_0 (pump_lock);
  MhwTraces (1, "\nMhwChunkProcessAbort: |#>#>#>#>#>#>#>>>> injection process aborted <<<<#<#<#<#<#<#<#|\n");
  if (injector_ready == 0) {
	MhwTraces (0, "injector_abort : The demux injector process is not yet ready\n");
  net_mutex_unlock_0 (pump_lock);
	return error;
  }

  quit_chunk_processing = 1;
  stop_chunk_processing = 1;
  net_sem_post(pump_control);


  /* chunk complete event unsubscription */
#ifndef CHUNK_CALLBACK
  error = (int)event_subscription (RET_EVENT);
#endif /* CHUNK_CALLBACK */
  demux_client_id = -1;

  injector_ready  = 0;
  net_mutex_unlock_0 (pump_lock);
  net_mutex_destroy (pump_lock);
  return 0;
}

/**
 * EVT_DEMUX_COMPLETE_CHUNK event processing
 */
extern unsigned int dli_chunk_injector_priority;

#ifdef ST20TP4_CC2_0_0
static int set_prio = 1;
#include <task.h>
#endif /* ST20TP4_CC2_0_0 */

/* static int chunk_idx = 0; */
#ifdef LOOP_DEBUG
static int event_count = 1;
#endif /* LOOP_DEBUG */
#ifdef CHUNK_CALLBACK
long demux_chunk_complete_event_cb (long client_id, long device_id
#else /* CHUNK_CALLBACK */
long demux_chunk_complete_event_cb (long client_id, long device_id, long evt_code
#endif /* CHUNK_CALLBACK */
  , long p1, short p2) {

  int error = -1/*,  index = chunk_idx */;
  if (allow_callback == 0) {
	MhwTraces (0, "demux_chunk_complete_event : This event is ignored <chunk=0x%x>\n", p1);
	return 0;
  }
#ifdef ST20TP4_CC2_0_0
  if (set_prio) {
	task_t *id;
	set_prio = 0;

	task_lock();
	id = task_id ();
	task_unlock ();
	task_priority_set (id, dli_chunk_injector_priority);
	MhwTraces (1, "demux_chunk_complete_event : <dli chunk injector priority = %d>\n", dli_chunk_injector_priority);
  }
#endif /* ST20TP4_CC2_0_0 */

  if (client_id != demux_client_id 
#ifndef CHUNK_CALLBACK
	  || evt_code != EVT_DEMUX_COMPLETE_CHUNK
#endif /* CHUNK_CALLBACK */
	  ) {
#ifdef CHUNK_CALLBACK
	MhwTraces (0, "demux_chunk_complete_event : This event is not for us <client_id = 0x%08x>\n", client_id);
#else /* CHUNK_CALLBACK */
	MhwTraces (0, "demux_chunk_complete_event : This event is not for us <client_id = 0x%08x / evt_code = 0x%08x>\n", client_id, evt_code);
#endif /* CHUNK_CALLBACK */
	return error;
  }

  if ((p2 != 1 && p2 != 0) || (p2 != 1 && p1 == 0)) {
	MhwTraces (0, "demux_chunk_complete_event error <p1 = 0x%08x / p2 = 0x%08x>\n", p1, p2);
	return error;
  }
  net_mutex_lock_0 (pump_lock);
  if (p2 == 1) {
/* 	int i; */
	MhwTraces (0, "demux_chunk_complete_event : all chunks are flushed\n", p1, p2);
/* 	current_released_chunk_index = 0; */
/* 	for(i = 0; i < chunk_number; i++) */
/* 	  chunk_list[i].chunk_status = CHUNK_FREE; */
	chunk_info.chunks_status = 0xFFFFFFFF;
  } else {
	if (chunk_list[current_released_chunk_index].chunk_addr != (unsigned char *)p1) {
	  MhwTraces (1, "\ndemux_chunk_complete_event : <current idx= %d> <chunk addr= 0x%x> <p1 addr= 0x%x>\n", 
				 current_released_chunk_index, chunk_list[current_released_chunk_index].chunk_addr, (unsigned long *)p1);	
	} else {
/* 	  chunk_list[current_released_chunk_index++].chunk_status = CHUNK_FREE; */
	  chunk_info.chunks_status |= (1UL << current_released_chunk_index++);
	  current_released_chunk_index %= chunk_number;
	}
  }
#ifdef LOOP_DEBUG
  DISPLAY_TRACES ((1, "\nWARNING : demux_chunk_complete_event : <chunk addr = 0x%x> / <event count = %d>\n", (unsigned long *)p1, event_count));
  event_count ++;
#endif /* LOOP_DEBUG */

#ifndef NO_CHECK_OVERFLOW
  if (wait_for_complete_event == 1) {
	MhwTraces (1, "demux_chunk_complete_event : notify injector process <status:0x%08x>\n", chunk_info.chunks_status);
	net_sem_post(complete_signal);
  }

#endif /* NO_CHECK_OVERFLOW */
  net_mutex_unlock_0 (pump_lock);

  return 0;
}

/**
 *>>>>>>>>>>>>>>>>>> ===========
 *>>>>>>>>>>>>>>>>>> private API
 *>>>>>>>>>>>>>>>>>> ===========
 */
/**
 * injector init
 */
long injector_init () {
  int i = 0, ret = 0;
  unsigned char *dli_buffer, *p = rec_addr, s;
  long call_report = 0, error = 0;

  if (demux_client_id == -1) {
	MhwTraces (0, "injector_init : invalid client ID !\n");
	return 0;
  }

#if 0
  Device_Open_Channel(&demux_client_id, &error);
  if (error != 0) {
	MhwTraces (0, "injector_init : Device_Open_Channel call error\n");
	return error;
  }

  Device_Open_Device(demux_client_id, DEMUX_DEVICE_ID, &error);
  if (error != 0) {
	MhwTraces (0, "injector_init : Device_Open_Channel call error\n");
	return error;
  }
#endif /* 0 */

  net_memset (rec_addr, 0, sizeof (rec_addr));

#ifdef NEW_CHUNK_API
 {
   unsigned long d;
   net_memset (em_addr, 0, sizeof (em_addr));
   p = em_addr;
   *(unsigned long*)p  = htonl(CHUNK_SIZE);   p+=4;
   *(unsigned short*)p = htons(CHUNK_NUMBER); p+=4;
#ifdef CHUNK_CALLBACK
   d = htonl((unsigned long)&demux_chunk_complete_event_cb);
#else /* !CHUNK_CALLBACK */
   d = htonl(CHUNK_ALIGNMENT);
#endif /* CHUNK_CALLBACK */
   *(unsigned long*)p = d;
 }
 MhwTraces (0, "#### injector_init : requested chunk size   : %d\n", CHUNK_SIZE);
 MhwTraces (0, "#### injector_init : requested chunk number : %d\n", CHUNK_NUMBER);
  ret = Device_Call(demux_client_id,
					  DEMUX_DEVICE_ID,
					  DEMUX_SET_CHUNK,
					  em_addr,
					  rec_addr,
					  &call_report,
					  &error);
  if (ret != 0 || error != 0) {
	MhwTraces (0, "injector_init : DEMUX_SET_CHUNK command <error = 0x%8x/ report = 0x%8x>\n", error, call_report);
	return error;
  }
#else /* ! NEW_CHUNK_API */
  ret = Device_Call(demux_client_id,
					  DEMUX_DEVICE_ID,
					  DEMUX_INFO_CHUNK,
					  NET_NULL,
					  rec_addr,
					  &call_report,
					  &error);
  if (ret != 0 || error != 0) {
	MhwTraces (0, "injector_init : DEMUX_INFO_CHUNK command <error = 0x%8x/ report = 0x%8x>\n", error, call_report);
	return error;
  }
#endif /* NEW_CHUNK_API */
  p = (unsigned char*)ntohl(*(unsigned long*)rec_addr);
  dli_buffer = p; /* dli buffer base address : used by "Device_Free_Buffer" call */

#ifdef NEW_CHUNK_API
  chunk_size                       = CHUNK_SIZE;
#else /* ! NEW_CHUNK_API */
  chunk_size                       = ntohl(*(unsigned long*) p); p+=4;
  MhwTraces (0, "injector_init : <chunk size = %d>\n", chunk_size);
#endif /* NEW_CHUNK_API */

  chunk_number                     = ntohs(*(unsigned short*)p); p+=4; /* 4 = 2 + 2 (reserved = 2 bytes) */
  MhwTraces (0, "injector_init : <chunk number = %d>\n", chunk_number);

#ifndef NEW_CHUNK_API
  chunk_info.pending_chunk_filling = ntohl(*(unsigned long*) p); p+=4;
#endif /* NEW_CHUNK_API */

  if (chunk_number > CHUNK_MAX_NUMBER) {
	MhwTraces (0, "injector_init : DEMUX_INFO_CHUNK <The maximum number of chunk is exceeded (received=%d / authorized=%d)>\n", 
					 chunk_number, CHUNK_MAX_NUMBER);
	return -1;	
  }

  DISPLAY_TRACES ((0, "injector_init : <chunks number=%d / chunk size=%d bytes> \n", chunk_number, chunk_size));
  net_memset (chunk_list, 0, sizeof (chunk_object) * CHUNK_MAX_NUMBER);
  for(i = 0; i < chunk_number; i++) {
	chunk_list[i].chunk_addr = (unsigned char*) ntohl(*(unsigned long*) p); p+=4;
	/* chunk_list[i].chunk_status = *p; p+=4; */ /* 4 = 1 + 3 (reserved = 3 bytes) */
	s = *p; p+=4; /* 4 = 1 + 3 (reserved = 3 bytes) */
	if (s == CHUNK_FREE) chunk_info.chunks_status |= 1UL << (unsigned long)i;
	else if (s == CHUNK_BUSY) chunk_info.chunks_status &= ~(1UL << (unsigned long)i);
	else MhwTraces (0, "injector_init : DEMUX_SET_CHUNK error\n");
	MhwTraces (0, "injector_init : chunk # %d / addr=0x%x /  status=%d\n", i, chunk_list[i].chunk_addr, s);
  }

  Device_Free_Buffer((int)demux_client_id,
					 (unsigned char*)dli_buffer,
					 (int*)&error);
  if (error != 0) {
	MhwTraces (0, "injector_init : Device_Free_Buffer call error < 0x%8x >\n", error);
	return error;
  }

#ifndef CHUNK_CALLBACK
  /* chunk complete event subscription */
  ret = (int)event_subscription (GET_EVENT);
  if (ret != 0)
	return error;
#endif /* CHUNK_CALLBACK */

  complete_signal = net_sem_create (0);
  pump_control    = net_sem_create (0);
  injector_ready = 1;
  stop_chunk_processing = 0;
  quit_chunk_processing = 0;

  DISPLAY_TRACES ((0, "injector_init : The demux injector is initialized correctly\n", error));

  return 0;
}

/**
 * injector process
 */
#define LENGTH_MASK 0x0FFF;
#define SECTION_COUNT 11676

static int injected_chunks_count = 0; 
static int injection_actived = 1;
/**
 * mode  = 0 : injection disabled
 * mode != 0 : injection enabled
 */
void MhwChunkProcessInjectionONOFF(int mode) {
  net_mutex_lock_0 (pump_lock);
  injection_actived = mode;
  net_mutex_unlock_0 (pump_lock);
  DISPLAY_TRACES ((0, "MhwChunkProcessInjectionONOFF : Process Injection is %s\n", ((mode == 0) ? "disabled" : "enabled")));
}

#if (defined (LOOP_USE_TCPIP_STACK) || defined (USE_TCPIP_STACK))
int get_multicast_stream (
				 unsigned char *section,
				 unsigned int  *size,
				 unsigned int   lock
				 );
#else /* (defined (LOOP_USE_TCPIP_STACK) || defined (USE_TCPIP_STACK)) */
extern int loop_get_ts (
				 unsigned char **section, 
				 unsigned int *size, 
				 unsigned char *offset_ip);
#endif /* (defined (LOOP_USE_TCPIP_STACK) || defined (USE_TCPIP_STACK)) */

void *injector_process (void* args) {
  unsigned int dgm_count = 0;
  MhwTraces (1, "### >>> injector thread ID = 0x%x <<< ###\n", net_thread_id () );
  (void)args;
  if (injector_ready == 0) {
	MhwTraces (0, "injector_process : The demux injector process is not yet ready\n");
	return NET_NULL;
  }
  
  net_sem_wait(pump_control);
  MhwTraces (1, "injector_process : The demux injector process is started\n");
  
  current_chunk_index = 0;
  remaining_size_in_current_chunk = chunk_size;
  
  do {
	register unsigned int   current_size = 0, first = 1;
	
	injected_chunks_count = 0;
	dgm_count = 0;
	
	net_mutex_lock_0 (pump_lock);
	do {                 /* start : demux input buffer filling */
#ifndef NO_CHECK_OVERFLOW 
	  wait_for_complete_event = 1;
	  /* 		if (chunk_list[current_chunk_index].chunk_status == CHUNK_BUSY) { */
	  if (!(chunk_info.chunks_status & (1UL << current_chunk_index))) {
		MhwTraces (0, "injector_process : current chunk is busy (index:%d / status:0x%x)!\n", current_chunk_index, chunk_info.chunks_status);

		net_mutex_unlock_0 (pump_lock);
		/* 		  MhwNetUSleep (100000); */
		net_sem_wait (complete_signal);
		net_mutex_lock_0 (pump_lock);
		wait_for_complete_event = 0;
		MhwTraces (0, "injector_process : chunk became free     (index:%d / status:0x%x))\n", current_chunk_index, chunk_info.chunks_status);
		continue;
	  }
	  wait_for_complete_event = 0;
#endif /* NO_CHECK_OVERFLOW */
	  
	  if (remaining_size_in_current_chunk == 0) {
		if (injection_actived) {
		  DISPLAY_TRACES ((0, "injector_process : try to release chunk 0x%x\n", chunk_list[current_chunk_index].chunk_addr));
		  injected_chunks_count++;
		  while (stop_chunk_processing == 0) {
			/* 			  chunk_list[current_chunk_index].chunk_status = CHUNK_BUSY; */
			chunk_info.chunks_status &= ~(1UL << current_chunk_index); 
#ifdef TRP_CHECK_SYNCHRO
			if (check_synchro (chunk_list[current_chunk_index].chunk_addr, 36) < 0)
			  for (;;);
#endif /* TRP_CHECK_SYNCHRO */

			net_mutex_unlock_0 (pump_lock);
			if (give_chunk_to_demux (chunk_list[current_chunk_index].chunk_addr) != 0) {
			  MhwTraces (0, "injector_process.give_chunk_to_demux (waiting 1 ms) : (index:%d / addr:0x%8x)\n", 
						 current_chunk_index, chunk_list[current_chunk_index].chunk_addr);
			  MhwNetUSleep (1000);
			  net_mutex_lock_0 (pump_lock);
			  continue;
			}
			net_mutex_lock_0 (pump_lock);
			dgm_count++;
			if ((dgm_count % 100) == 0) {
			  struct net_timespec current_time, start_time;
			  long sec, nsec;
			  if (first) {
				first = 0;
				MhwGetTimeOfDay (&start_time);
				sec = 0, nsec = 0;
			  } else {
				MhwGetTimeOfDay (&current_time);
				sec  = current_time.tv_sec  - start_time.tv_sec;
				nsec = current_time.tv_nsec - start_time.tv_nsec;
				if (nsec < 0) {
				  sec--;
				  nsec += 1000000000;
				}
				if (nsec >= 1000000000) {
				  sec ++;
				  nsec -= 1000000000;
				}
			  }
			  MhwTraces (1, "<%dsec %dmsec> : injected chunk count (size of one chunk = %dKbytes): %d => (%d Kbytes)\n", 
						 sec, nsec/1000000, CHUNK_SIZE/1024, dgm_count, (CHUNK_SIZE/1024)*dgm_count);
			}
			break;
		  }
		  
		  DISPLAY_TRACES ((0, "injector_process : chunk released 0x%x / the number of injected chunks : %d\n",
						   chunk_list[current_chunk_index].chunk_addr, injected_chunks_count));
		}
		current_chunk_index = (current_chunk_index + 1) % chunk_number;
		remaining_size_in_current_chunk = chunk_size;
		continue;
	  }
	  current_size = (unsigned int)remaining_size_in_current_chunk;
/* 	  MhwTraces (0, "injector_process : get_multicast_stream (addr=0x%x, size=%d)\n",  */
/* 				 &(chunk_list[current_chunk_index].chunk_addr[chunk_size - remaining_size_in_current_chunk]), */
/* 				 remaining_size_in_current_chunk); */
	  get_multicast_stream (&(chunk_list[current_chunk_index].chunk_addr[chunk_size - remaining_size_in_current_chunk]), 
							(unsigned int*)&remaining_size_in_current_chunk,
							pump_lock);
	  if (remaining_size_in_current_chunk == current_size)
		MhwTraces (1, "injector_process : N O  D A T A (the stream is cut !)\n");
	} while (stop_chunk_processing == 0); /* end   : demux input buffer filling */
	
	MhwTraces (1, "injector_process : stop_chunk_processing == 1\n");
	
	stop_chunk_processing = 0;
	
	if (quit_chunk_processing == 0) {
	  net_mutex_unlock_0 (pump_lock);
	  net_sem_wait(pump_control);
	  net_mutex_lock_0 (pump_lock);
	}
	current_chunk_index = 0;
	remaining_size_in_current_chunk = chunk_size;
	net_mutex_unlock_0 (pump_lock);
  } while (quit_chunk_processing == 0);
  
  return NET_NULL;
}

/* #define NO_INJECTION 1 */

/**
 * Informs the demux that a full chunk is ready to be processed
 */
long give_chunk_to_demux (unsigned char *chunk_addr) {
#ifndef NO_INJECTION 
  int ret = 0;
  long call_report = 0, error = 0;
  unsigned long local_em_addr = htonl((unsigned long)chunk_addr);
  allow_callback = 1;
  ret = Device_Call(demux_client_id,
					DEMUX_DEVICE_ID,
					DEMUX_CHUNK_RELEASE,
					(char*)&local_em_addr,
					NET_NULL,
					&call_report,
					&error);
  if (ret != 0 || error != 0)
	MhwTraces (0, "give_chunk_to_demux failed : <error= 0x%8x / report= 0x%8x>\n", error, call_report);

  DISPLAY_TRACES ((0, "\ngive_chunk_to_demux : <0x%x>\n", chunk_addr));
  return error;
#else /* NO_INJECTION  */
  chunk_info.chunks_status |= (1UL << current_released_chunk_index++);
  current_released_chunk_index %= chunk_number;
  return 0;
#endif /* NO_INJECTION  */
}

/**
 * chunk complete event subscription
 */
long event_subscription (int event_cmd/* GET_EVENT or RET_EVENT */) {
  long call_report = 0, error = 0;
  int  ret = 0;
  ret = Device_Event(demux_client_id,
					 DEMUX_DEVICE_ID,
					 event_cmd,
					 EVT_DEMUX_COMPLETE_CHUNK,
					 0, /* event priority !! */
					 &error);
  if (ret != 0 || error != 0)
	MhwTraces (0, "event_subscription : EVT_DEMUX_COMPLETE_CHUNK event subscription failed <error = 0x%8x / report = 0x%8x>\n", error, call_report);

  return error;
}

/**
 * freed all chunks
 */
long demux_flush_buffer (void) {
  long call_report = 0, error = 0;
  int ret = 0;

  ret = Device_Call(demux_client_id,
					  DEMUX_DEVICE_ID,
					  DEMUX_FLUSH_BUFFER,
					  NET_NULL,
					  NET_NULL,
					  &call_report,
					  &error);
  if (ret != 0 || error != 0)
	MhwTraces (0, " demux_flush_buffer: DEMUX_FLUSH_BUFFER command <error = 0x%8x / report = 0x%8x>\n", error, call_report);

  return error;
}

#ifdef TRP_CHECK_SYNCHRO
int check_synchro (unsigned char *section, int count) {
  int i;
  for (i = 0; i < count; i++) {
	if (section [i*188] != 0x47) {
	  MhwTraces (0, "check_synchro : synchro error\n\tall is stoped\n", current_chunk_index);
	  return -1;
	}
	DO_CHECK_CHUNK_INTEGRITY(&section [i*188], i);
  }
  return 0;
}
#endif /* TRP_CHECK_SYNCHRO */

/**
 * DLI calls stubs
 */
#if 0
int Device_Call ( long Client_Id, long Device_Id, long Call_Cmde, char *Em_Adr, char *Rec_Adr, long *Call_Report, long *Error_Code ) {
  (void)Client_Id;
  (void)Device_Id;
  (void)Call_Cmde;
  (void)Em_Adr;
  (void)Rec_Adr;
  (void)Call_Report;
  (void)Error_Code;

  DISPLAY_TRACES ((0, "Device_Call ...\n"));

  return 0;
}

int Device_Event (long Client_Id, long Device_Id, long Event_Cmde, long Event_Code, long Event_Priority, long *Error_Code) {

  (void)Client_Id;
  (void)Device_Id;
  (void)Event_Cmde;
  (void)Event_Code;
  (void)Event_Priority;
  (void)Error_Code;

  return 0;
}

int Device_Open_Channel (long *cid, long *err_code) {
  (void)cid;
  (void)err_code;

  return 0;
}

int Device_Open_Device (long cid, long did, long *err_code) {
  (void)cid;
  (void)did;
  (void)err_code;

  return 0;
}
#endif /* 0 */
#ifdef INJ_LOCAL_STREAM
/* #include "ts.c" */
extern unsigned short trp_pid_video;
extern unsigned short trp_pid_audio;
extern unsigned int trp_count;
extern unsigned char videoSample[];

#define TS_PER_DGM 7
#define TS_LENGTH 188
static char *trp_start = videoSample;
static char *trp_limit = 0;
static char *current_trp = videoSample;

static char p_section [2048];

int get_multicast_stream (
				 unsigned char *section,
				 unsigned int *size,
				 unsigned int lock
				 ) {

  int i = 0, j = 0, len;

  trp_limit = &videoSample[trp_count * TS_LENGTH];
  
  while (i < TS_PER_DGM) {
	if (current_trp < trp_limit) {
	  len = min (trp_limit - current_trp, (TS_PER_DGM - i) * TS_LENGTH);
	  i += len / TS_LENGTH;
	  net_memcpy (&p_section[j], current_trp, len);
	  current_trp += len;
	  j += len;
	} else
	  current_trp = trp_start;
  }
  *section = p_section;
  *size = TS_PER_DGM * TS_LENGTH;
  *offset_ip = 0;

  return 0;
}

#endif /* INJ_LOCAL_STREAM */
