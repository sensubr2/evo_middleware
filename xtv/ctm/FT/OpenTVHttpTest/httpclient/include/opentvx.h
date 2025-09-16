/*
 * =======================================================================
 * THIS SOFTWARE IS CONFIDENTIAL AND PROPRIETARY PROPERTY OF OPENTV, INC.
 *
 * Copyright (c) 1994-2006 OpenTV, Inc. All rights reserved.
 *
 * OpenTV, the OpenTV logo, OpenTV Hardware Porting Kit, OpenTV Software
 * Development Kit, It's the Experience and Powered by OpenTV are either
 * service marks, trademarks and/or registered trademarks of OpenTV, Inc.
 * in the United States and other countries. All other trademarks are the
 * property of their respective owners.
 *
 * This software and the accompanying documentation are the confidential
 * and proprietary products of OpenTV, Inc., the use of which is governed
 * by the terms and conditions of a separate license agreement. This 
 * software may not be copied, compiled, decompiled, distributed, modified,
 * or transferred without the prior written permission of OpenTV, Inc. and
 * its licensors, if any. See 'Release Notes' for more information.
 * 
 * 275 Sacramento Street
 * San Francisco, CA 94111-3810
 * Tel: (415) 962-5000, Fax: (415) 962-5300
 * 
 * =======================================================================
 */

/*
 * ---------------------------------------------------------------------------
 * 
 * Version 1.33E02
 * Thu Dec  7 14:06:34 2006 GMT *
 * ---------------------------------------------------------------------------
 */

#ifndef	__OPTVX_H__
#define	__OPTVX_H__

#include "custom.h"
#include <stddef.h>


/*--------------------------------------------------------------------------+
| defines																	|
+--------------------------------------------------------------------------*/
#ifndef NULL
#define NULL		0
#endif /* NULL */

#ifndef SUCCESS
#define SUCCESS		0
#endif

#ifndef FAILURE
#define FAILURE		-1
#endif

#ifndef PENDING
#define PENDING		1
#endif

/*--------------------------------------------------------------------------+
| boolean																	|
+--------------------------------------------------------------------------*/
typedef int bool;


#if 0
    /* Thomson change: prevent compile conflict */
#ifndef not
#define not(b) (!(b))
    #endif
#endif

#ifndef FALSE
#define FALSE		0
#endif

#ifndef TRUE
#define TRUE		(!FALSE)
#endif
 
/*--------------------------------------------------------------------------+
| error & co																|
+--------------------------------------------------------------------------*/

#ifndef GOOD
#define GOOD	(0)
#endif

#ifndef BAD
#define BAD		(-1)
#endif

/*--------------------------------------------------------------------------+
| type definitions															|
+--------------------------------------------------------------------------*/

typedef signed char		int8;
typedef signed short	int16;
typedef signed long		int32;

typedef unsigned char	u_int8;
typedef unsigned short	u_int16;
typedef unsigned long	u_int32;

typedef u_int32			handle_t;
typedef unsigned long 	far_size_t;

/* 64 bit integers */
typedef struct
{
   int32    high;
   u_int32  low;
}  int64;

typedef struct
{
   u_int32  high;
   u_int32  low;
} u_int64;


#ifndef _SSIZE_T
#define	_SSIZE_T
typedef int	ssize_t;	/* used by functions which return a */
						/* count of bytes or an error indication */
#endif /* _SSIZE_T */

/*--------------------------------------------------------------------------+
| macros																	|
+--------------------------------------------------------------------------*/

/* When you got zillion line switch, all the cases with a break,
// it might be simpler to use this macro...
*/
#ifndef Case
	#define Case break; case
#endif

/* use STMT to implement macros with compound statement */
#define STMT(stuff)		do { stuff } while(0)


/*
	sign :	keep it as a macro and not as an inline function,
			because x may be any size of signed integer and
			since the argument is evaluared only once, there
			is no risk of side effect.
*/
#ifndef sgn
#define  sgn(x)         (((x) < 0) ? -1 : 1)
#endif

#ifdef __GNUC__
#if __GNUC__ == 1 /* only for gcc version 1 (gcc9), version 2 predefines abs, labs and fabs */
#ifndef abs
	inline static int abs(int a)
	{
	return (a<0?-a:a) ;
	}
	inline static long labs(long a)
	{
	return (a<0?-a:a) ;
	}
#endif /*abs*/
#endif /* __GNUC__ == 1 */
#endif


#ifndef max
#define max(a,b)		((a)<(b)?(b):(a))
#endif

#ifndef min
#define min(a,b)	((a)>(b)?(b):(a))
#endif


/* inclue some type access macros */
#ifndef     __win__
#define  LOWORD(x)      ((unsigned short)((unsigned int)x))
#define  HIWORD(x)      ((unsigned short)(((unsigned long)x) >> 16))

#define  LOBYTE(x)      ((unsigned char)x)
#define  HIBYTE(x)      ((unsigned char)(((unsigned short)x) >> 8))
#endif   /* not __win__ */

#define  LOWORD_PTR(x)  ((unsigned short*)&x + 1)
#define  HIWORD_PTR(x)  ((unsigned short*)&x)
#define  LOBYTE_PTR(x)  ((unsigned char*)&x + 1)
#define  HIBYTE_PTR(x)  ((unsigned char*)&x)


/* definitions used in the file system API and in the demux API: */
#define	OTV_SEEK_SET	0		/* seek from beginning */
#define	OTV_SEEK_CUR	1		/* seek from current */
#define	OTV_SEEK_END	2		/* seek from end */

/* PR2021834 moved this macro from httpx.h, osmx.h, scx.h, and svlx.h to here.
 * This gives it a central location and prevents it from being duplicated in
 * otxdvbsi.h */
#define ILLEGAL_HANDLE	0


#ifdef __BANKS__

#define SAVE_BANK()			{ unsigned char bank_saver = GET_BANK();
#define RESTORE_BANK()		SET_BANK(bank_saver); }

#ifdef __st9__
#include <bank.h>
#define GET_BANK()			(R_DATA_BANK)
#define SET_BANK(_b)		(R_DATA_BANK=(_b))
#endif /* __st9__ */


#endif /* __BANKS__ */



#ifndef BANK_OF
#define BANK_OF(name)			((unsigned int) 0)
#endif

#ifndef EXTERN_IN_BANK
#define EXTERN_IN_BANK(name)  extern int __not_on_this_machine
#endif

#ifndef GET_BANK
#define GET_BANK()	(0)
#endif

#ifndef SET_BANK
#define SET_BANK(_bank)
#endif

#ifndef SAVE_BANK
#define SAVE_BANK()			{ 
#define RESTORE_BANK()		}
#endif



/*
// ---------------------------------------------------------------------------
//						The generic F macros.
// ---------------------------------------------------------------------------
*/

#ifdef	__BANKS__

#define banked volatile

typedef void * offset_type;
typedef unsigned int bank_type;

#define	farptr_define( _t )												\
typedef	struct	{ bank_type bank; banked _t * offset; } _t##BankEntry;	\
typedef	union	{ _t##BankEntry b; unsigned long ul;}    _t##F;  		\
typedef	union	{ unsigned long i; _t##F p; voidF v; } _t##P;

#define F_make(_type,_bnk,_off)	({_type##F _tmp;  _tmp.b.bank = _bnk; 	\
								_tmp.b.offset = _off; _tmp;})
#define F_eq(_fp1,_fp2)			((_fp1).ul == (_fp2).ul)
#define F_is_null(_fp)			((_fp).b.offset == 0)
#define F_get_offset(_fp)		((_fp).b.offset)
#define F_near(_type,_fp)		({ _type##F _x; _x = (_fp); 			\
									SET_BANK((_x.b.bank)); _x.b.offset;})
#define P_near(_type,_fp)		(F_near(_type,(_fp).p))
#define F2farptr(_fp)			({voidP tmpP; tmpP.i = (_fp).ul; tmpP.v;})
#define farptr2F(_type,_fp)		({ _type##P tmp; tmp.v = (_fp); tmp.p;})
#define F2ulong(_fp)			((_fp).ul)
#define ulong2F(_type,_l)		({ _type##P tmp; tmp.i = (unsigned long)(_l); \
								tmp.p;})
#define F_add(_type,_fp,_inc)	({_type##F _tmp; _tmp = (_fp);			\
								_tmp.b.offset += (_inc); _tmp;})
#define voidF_add_offset(_fp, _offset)									\
	({voidF tmp; tmp.ul = (_fp).ul;										\
	 tmp.b.offset = (void *)((char *)tmp.b.offset + (_offset)); tmp;})

#define farptr_begin_use( _fp )	SAVE_BANK(); SET_BANK( (_fp).b.bank )
#define farptr_end_use( _fp )	RESTORE_BANK()
#define	farptr_get_bank( _fp )	( (_fp).b.bank )
#define farptr_set_bank( _fp )	STMT( SET_BANK( (_fp).b.bank ); )

#else	/* ! __BANKS__ */

#define banked 
typedef void * offset_type;
typedef unsigned int bank_type;

#define	farptr_define( _t )												\
typedef	_t * _t##F;														\
typedef	union	{ unsigned long i; _t##F p; voidF v; } _t##P;

#define F_make(_type,_bnk,_off)	(_off) 

#define F_eq(_fp1,_fp2)			((_fp1) == (_fp2))
#define F_is_null(_fp)			((_fp) == NULL)
#define F_get_offset(_fp)		(_fp)
#define F_near(_type,_fp)		(_fp)
#define P_near(_type,_fp)		((_fp).p)
#define F2farptr(_fp)			((voidF) (_fp))
#define F2ulong(_fp)			((unsigned long) (_fp))
#define farptr2F(_type,_fp)		((_type##F)(_fp))
#define ulong2F(_type,_l)		((_type##F)(_l))
#define F_add(_type,_fp,_inc)	((_fp) + (_inc))
#define voidF_add_offset(_fp, _offset)									\
						((voidF) (((char *)(_fp)) + (_offset)))

#define farptr_begin_use( _fp )
#define farptr_end_use( _fp )
#define	farptr_get_bank( _fp )	0
#define farptr_set_bank( _fp )

#endif	/* __BANKS__ */

#define F_ne(_fp1_, _fp2_)		(!F_eq(_fp1_, _fp2_))
#define F_not_null(_fp1_)		(!F_is_null(_fp1_))
#define NULLF(_t)				ulong2F(_t, 0L)

farptr_define( void )

#define voidF_increment(_f,_o,_s)	(voidF_add_offset((_f), ((_o)*(_s))))

/* ---------------------------------------------------------------------------
//                  	Far Pointers and Far size_t
// -------------------------------------------------------------------------*/

typedef unsigned long o_size_t;


#ifndef __MISC_H__
#endif

#ifndef __BANKS_H__
#endif

#ifndef	__GENERIC_H__
#endif

/* to get size_t defined */
#include <stddef.h>

/*
// ---------------------------------------------------------------------------
//							The voidF type.
// ---------------------------------------------------------------------------
*/

/*
   voidF is now defined into generic.h, because the type voidF is always needed
*/

/* farptr is an homonimous name for voidF, that is a far pointer to a void */
/* the following definitions simulate the old farptr stuff */

typedef	voidF	farptr;
#define	NULL_FARPTR					NULLF( void )

/*
// ---------------------------------------------------------------------------
//							The charF type.
// ---------------------------------------------------------------------------
*/

farptr_define( char )

#ifdef		__BANKS__

#define	charF_ppnear( _fp ) 					\
( _fp.b.offset++, F_near( char, _fp ) )

#define charF_nearpp( _fp )	({					\
	banked char * tmp = F_near( char, _fp );	\
	_fp.b.offset++;								\
	tmp;})

#else	/* ! __BANKS__ */

#define	charF_ppnear( _fp )	( ++( _fp ) )
#define charF_nearpp( _fp ) ( ( _fp )++ )

#endif /* __BANKS__ */


/*--------------------------------------------------------------------------+
| type definitions  							|
+--------------------------------------------------------------------------*/

typedef unsigned int		notify_cond_t;
typedef unsigned int		notify_type_t;

/*--------------------------------------------------------------------------+
| defines								|
+--------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------+
|
| the different notify types
|
+--------------------------------------------------------------------------*/

#define NOTIFY_TYPE_START	0

#define ADDRESS_ERROR		(NOTIFY_TYPE_START)
#define ADDRESS_CONNECTED	(NOTIFY_TYPE_START+1)
#define ADDRESS_DISCONNECTED	(NOTIFY_TYPE_START+2)
#define ADDRESS_INFO		(NOTIFY_TYPE_START+3)

/*--------------------------------------------------------------------------+
| for cmodule 
+--------------------------------------------------------------------------*/

#define CMODULE_INFO				(NOTIFY_TYPE_START+4)

/*--------------------------------------------------------------------------+
| for playback 
+--------------------------------------------------------------------------*/

#define POSITION_INFO			(NOTIFY_TYPE_START+5)
#define POSITION_EOF			(NOTIFY_TYPE_START+6)
#define SPEED_INFO				(NOTIFY_TYPE_START+7)

/*--------------------------------------------------------------------------+
|
| the different notify's
|
+--------------------------------------------------------------------------*/

#define NOTIFY_START		0

/*
	all conditions between 0 and 255 are reserved for OpenTV usage
*/

/* cstack generic */
#define	CONNECT_REQUESTED				(NOTIFY_START)
#define	DISCONNECT_REQUESTED			(NOTIFY_START+1)
#define ADDRESS_IN_USE					(NOTIFY_START+2)
#define	CSTACK_DOWN						(NOTIFY_START+3)

/* station_control */

#define	STATION_NOTIFY_START	(NOTIFY_START+8)

#define	COND_NOT_USED			(STATION_NOTIFY_START)
#define ILLEGAL_HANDLE_ERROR	(STATION_NOTIFY_START+1)
#define	CONNECTION_ABORTED		(STATION_NOTIFY_START+2)
#define	SAME_CONNECTION			(STATION_NOTIFY_START+3)
#define	NO_RIGHTS				(STATION_NOTIFY_START+4)
#define PIPE_UNKNOWN			(STATION_NOTIFY_START+5)

/* modem service */

#define	MODEM_NOTIFY_START	(NOTIFY_START+16)

#define MODEM_SVC_ILLEGAL_NAME			(MODEM_NOTIFY_START)
#define MODEM_SVC_OUT_OF_RESOURCES		(MODEM_NOTIFY_START+1)
#define MODEM_SVC_TX					(MODEM_NOTIFY_START+2)
#define MODEM_SVC_RCV					(MODEM_NOTIFY_START+3)

/*--------------------------------------------------------------------------+
| for broadcast cstack 
+--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------+
| 							(Detected by name server)
+--------------------------------------------------------------------------*/

#define BROADCAST_NOTIFY_START	(NOTIFY_START+256)

#define ALREADY_IN_USE			(BROADCAST_NOTIFY_START + 1)
#define	LACK_OF_RESOURCES		(BROADCAST_NOTIFY_START + 2)
#define NETWORK_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 3)
#define BOUQUET_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 4)
#define SERVICE_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 7)
#define TRANSPORT_STREAM_NON_AVAILABLE	(BROADCAST_NOTIFY_START + 8)
#define NAME_SERVER_ABORTED		(BROADCAST_NOTIFY_START + 9)
#define NAME_SERVER_NOT_SET		(BROADCAST_NOTIFY_START + 10)
#define TSL_TRANSPORT_MISSING	(BROADCAST_NOTIFY_START + 11)
#define SVL_SERVICE_MISSING		(BROADCAST_NOTIFY_START + 12)
#define SVL_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 13)
#define BAD_DEMODULATOR_TYPE	(BROADCAST_NOTIFY_START + 14)
#define TRANSPONDER_NOT_AVAILABLE	(BROADCAST_NOTIFY_START + 15)
#define TUNER_NOT_AVAILABLE         (BROADCAST_NOTIFY_START + 16)
#define TUNER_HAS_BEEN_DISCONNECTED (BROADCAST_NOTIFY_START + 17)

/*--------------------------------------------------------------------------+
| 							(Detected by the demodulator)
+--------------------------------------------------------------------------*/

#define DEMODULATOR_NOTIFY_START	(BROADCAST_NOTIFY_START+128)

#define	DEMOD_BUSY				(DEMODULATOR_NOTIFY_START + 1)
#define DEMOD_FREE				(DEMODULATOR_NOTIFY_START + 2)
#define DEMOD_LOST_SIGNAL		(DEMODULATOR_NOTIFY_START + 3)
#define DEMOD_OUT_OF_RANGE		(DEMODULATOR_NOTIFY_START + 4)
#define DEMOD_BAD_VALUES		(DEMODULATOR_NOTIFY_START + 5)
#define DEMOD_NOT_WORKING		(DEMODULATOR_NOTIFY_START + 6)


/*--------------------------------------------------------------------------+
| for cmodule 
+--------------------------------------------------------------------------*/

#define CMODULE_MODULE_NOTIFY_START		(NOTIFY_START+256*2)

/*
for MODULE_INFO
*/

#define CMOD_READ				(CMODULE_MODULE_NOTIFY_START+1)
#define CMOD_WRITE				(CMODULE_MODULE_NOTIFY_START+2)

/*--------------------------------------------------------------------------+
| for cmodule modem driver
+--------------------------------------------------------------------------*/

#define CMODULE_MODEM_ADDRESS_NOTIFY_START	(NOTIFY_START+256*3)

/*
for ADDRESS_CONNECTED
*/

#define MODEM_COND_CONNECTED			(CMODULE_MODEM_ADDRESS_NOTIFY_START+1)
#define MODEM_COND_CONNECTED_75_1200			(CMODULE_MODEM_ADDRESS_NOTIFY_START+2)
#define MODEM_COND_CONNECTED_1200_75		(CMODULE_MODEM_ADDRESS_NOTIFY_START+3)

/*
for ADDRESS_DISCONNECTED
*/

#define MODEM_COND_ON_HOOK			(CMODULE_MODEM_ADDRESS_NOTIFY_START+4)
#define MODEM_COND_ERROR_BUSY				(CMODULE_MODEM_ADDRESS_NOTIFY_START+5)
#define MODEM_COND_ERROR			(CMODULE_MODEM_ADDRESS_NOTIFY_START+6)
#define MODEM_COND_ERROR_CARRIER_LOSS		(CMODULE_MODEM_ADDRESS_NOTIFY_START+7)
#define MODEM_COND_ERROR_NO_DIALTONE		(CMODULE_MODEM_ADDRESS_NOTIFY_START+8)
#define MODEM_COND_ERROR_NO_ANSWER		(CMODULE_MODEM_ADDRESS_NOTIFY_START+9)
#define MODEM_COND_ERROR_UNINITIALIZED		(CMODULE_MODEM_ADDRESS_NOTIFY_START+12)

/*
for ADDRESS_INFO
*/

#define MODEM_COND_CONTROL_FINISHED			(CMODULE_MODEM_ADDRESS_NOTIFY_START+10)
#define MODEM_COND_CONNECTED_VOICE			(CMODULE_MODEM_ADDRESS_NOTIFY_START+11)

/*--------------------------------------------------------------------------+
| for cmodule serial driver
+--------------------------------------------------------------------------*/

#define CMODULE_SERIAL_ADDRESS_NOTIFY_START	(NOTIFY_START+256*4)

/*
for ADDRESS_CONNECTED
*/

#define SERIAL_COND_CONNECTED			(CMODULE_SERIAL_ADDRESS_NOTIFY_START+1)

/*
for ADDRESS_DISCONNECTED
*/

#define SERIAL_COND_ERROR			(CMODULE_SERIAL_ADDRESS_NOTIFY_START+2)
#define SERIAL_COND_DISCONNECTED		(CMODULE_SERIAL_ADDRESS_NOTIFY_START+3)

/*
for ADDRESS_INFO
*/

#define SERIAL_COND_CONTROL_FINISHED		(CMODULE_SERIAL_ADDRESS_NOTIFY_START+4)

/*--------------------------------------------------------------------------+
| for rawpppstk
+--------------------------------------------------------------------------*/

#define RAWPPP_ADDRESS_NOTIFY_START		(NOTIFY_START+256*5)

#define RAWPPP_VOICE_BUSY_ERROR			(RAWPPP_ADDRESS_NOTIFY_START+1)
#define RAWPPP_PPP_NO_LINK_ERROR 		(RAWPPP_ADDRESS_NOTIFY_START+2)
#define RAWPPP_PPP_LINK_UP			(RAWPPP_ADDRESS_NOTIFY_START+4)
#define RAWPPP_PPP_BRINGUP_FAILED_ERROR		(RAWPPP_ADDRESS_NOTIFY_START+5)
#define RAWPPP_PPP_LINK_FAILED_ERROR		(RAWPPP_ADDRESS_NOTIFY_START+6)
#define RAWPPP_DATA_LINK_IDLE_TIMEOUT_ERROR	(RAWPPP_ADDRESS_NOTIFY_START+7)
#define RAWPPP_PPP_ECONNECT_ERROR 		(RAWPPP_ADDRESS_NOTIFY_START+8)



/*
	This file provides the kernel extensions needed for opentv portable layers.

	The basic services added are the message queue management, the alarm/timer
	management, and a heap memory management. These services are built on top
	of the low level kernel services, process, irq, tick and low level memory
	management.
	
*/

	/* OpenTV configuration structures */

typedef	struct
{
	unsigned int	priority,
			stack_size,
			msg_number;

} optv_thread_config;

typedef	struct
{
	void * 			buf_ptr;
	unsigned int	buf_size;
} optv_buffer_config;

typedef	struct
{
    unsigned int max_msg_size, direct_size, handle_number, msg_number,
		 filesys_number, store_n_forward_max_file_size,
                 max_wakeup_client, default_country_code, 
		default_language_code, max_ext_msg_size, max_num_ext_msgs;

    optv_buffer_config	serial_ports, scratchpad;
    optv_thread_config	video, service, postload, interp, manager, bgload;
    optv_thread_config	bib_onlsec, rawppp, http_mod_dl, psw_timer;
    optv_thread_config  si_mngr, subtbl;
    optv_thread_config	playback_class, broadcast_class, record_class, display_class;

	 unsigned int max_playback_sources, max_broadcast_sources, max_tuners;
	 unsigned int max_record_destinations, max_display_destinations;
   
    unsigned long       config_flags;

   size_t additional_clients, max_number_channels, max_number_filters, additional_requests;

	char		appl_root_path[ 16 ],
				safe_root_path[ 16 ];

  /* number of pipes, sources, and destination classes */
   u_int16 pipecount, max_src_classes, max_dest_classes, max_client_notifications;

   u_int32 sm_app_id;   /* Simple Multi PID application id */
   u_int32 sm_prod_id;  /* Simple Multi PID producer id */
   u_int16 sm_pid;      /* Simple Multi PID */
   u_int8  sm_table_id; /* Simple Multi PID table id */

   /* ffr  06-16-2000  PR:2006712.  Allow customer to set max number of SVL entries. */
   size_t max_number_of_full_scan_svl_entries;
   size_t max_number_of_sky_bat_svl_entries;

   u_int32 time_threshold,		/* timer notification threshold in sec */
      max_time_client;		/* maximum number of timer clients */

   u_int8  popup_region_depth;
   u_int16 popup_region_left;
   u_int16 popup_region_top;
   u_int16 popup_region_right;
   u_int16 popup_region_bottom;
   /* jyu 06/19/2001 Allow customer to set max number of XSI services */
   size_t	xsi_max_num_services;
   
} optv_config;

#define OPTV_CONFIG_AUDIO_STOP_REVERSE_ORDER    1
#define OPTV_CONFIG_VIDEO_STOP_REVERSE_ORDER    2

/*
	OpenTV system relies on a bunch of functions from a kernel API.
*/

extern opentv_pid_t	process_create( void (*entry_point)(void *), void *arg, 
									void *stack, size_t stack_size, int prio );

extern opentv_pid_t process_self( void );
extern char	process_priority( signed char delta );

extern void	process_sleep( void );
extern void process_time_sleep(unsigned int ms);

extern void	process_wakeup( opentv_pid_t process_id );
extern void process_mask( bool on_off );

extern void	process_exit( void );

/* ----------------------- direct segment management ----------------------- */

extern void		*direct_segment_create( size_t size );
extern size_t	direct_segment_size( void );

/* ----------------------- private memory management ------------------------ */

extern void	*private_memory_access( opentv_pid_t process_id );
extern int	private_memory_attach( void *chunk );

/* --------------------- far segment memory management ---------------------- */


extern far_size_t	far_size_inquire( void );
extern int			far_segments_add( far_size_t minimum_size );

extern int		far_segments_create( void );
extern void		far_segments_delete( void );
extern int		far_segments_number( void );

extern voidF	far_segment_address( int seg );
extern  size_t	far_segment_size( int seg );

/* ----------------- kernel semaphore function prototypes ------------------ */

semaphore_id_t	semaphore_create( int initial_value );
void			semaphore_delete( semaphore_id_t which );
void			semaphore_wait( semaphore_id_t which );
int				semaphore_try( semaphore_id_t which );
void			semaphore_signal( semaphore_id_t which );

/* ------------------------- tick related interface ------------------------ */

typedef void (*irq_fct_t)( void );
extern void 	kernel_tick_attach( irq_fct_t tick );
extern unsigned int kernel_tick_period(void);

/* ---------------------- far segments memory protection -------------------- */

extern bool is_memprot( voidF address );
extern void (memprot)(voidF address);
extern void should_stay_in_same_segment( voidF fp1, size_t offset );

extern void abort_report (u_int32 guru_meditation);

extern bool add_memprot_segment(voidF start, voidF end);
extern void remove_memprot_segment(voidF start, voidF end);
extern void remove_all_memprot_segments(voidF start, voidF end);

/*
	Now the functions that OpenTV system provides.
*/

extern void mem_violation(void);

/* -------------------- Critical Section macros ---------------------------- */

#define	BEGIN_CRITICAL_SECT() {	kernel_state _save_cpu_state = critical_start();

#define	END_CRITICAL_SECT()	critical_stop( _save_cpu_state); }

/* ----------------------------- heap management ---------------------------- */


/*
	The near_heap structure is private. The near heap manager interface need
	only a pointer to the current near heap, not the actual structure size.
*/


/*
	A 'direct heap' is allocated for system internal usage.
	This must be a small and as fast access as possible memory area.
*/

/*
	because the direct memory segment is used as a shared heap, the malloc
	function must be protected against reentrency. This is done by the way
	of a global semaphore. This means however, that memory must not be
	allocated under interrupt.
*/

extern void	*(direct_memory_alloc)( size_t size );
extern void	*(direct_memory_realloc)( void *ptr, size_t size );

extern void	*_direct_memory_alloc( u_int32 private, size_t size );
extern void	*_direct_memory_realloc( u_int32 private, void *ptr, size_t size );

#ifdef ENABLE_DIRECT_MEMORY_DEBUG
#ifdef __LINE__
#define direct_memory_alloc(_size)		_direct_memory_alloc(__LINE__, _size)
#define direct_memory_realloc(_ptr, _size)	_direct_memory_realloc(__LINE__, _ptr, _size)
#else
#define direct_memory_alloc(_size)		_direct_memory_alloc(0, _size)
#define direct_memory_realloc(_ptr, _size)	_direct_memory_realloc(0, _ptr, _size)
#endif
#endif /* ENABLE_DIRECT_MEMORY_DEBUG */

/*
	because direct memory free may be called under interrupt, we use the
	delayed memory free feature instead of a semaphore to protect against 
	reentrancy.
*/

extern void	direct_memory_free( void *ptr );

/*  As direct_memory_usage might try to free some cells, it has to be
	protected against reentrency. Still, this function should not be
	called from interrupt service routines.
*/

extern size_t	direct_memory_usage( void );

extern void* direct_heap_test (void);
extern size_t direct_heap_block_size (void* ptr);

/* --------------- Dynamic process and message queue creation -------------- */

extern opentv_pid_t	(system_process_create)(void (*fct)(void * arg), void * arg,
											int prio, size_t stack_size,
											size_t msg_number,size_t msg_size );
extern opentv_pid_t	_system_process_create(const char *name, void (*fct)(void * arg), void * arg,
											int prio, size_t stack_size,
											size_t msg_number,size_t msg_size );
extern opentv_pid_t	system_process_exit(void);

#ifdef ENABLE_PROCESS_NAME_DEBUG
#define system_process_create(__fct, __arg, __prio, __stack_size, __msg_number, __msg_size) \
	_system_process_create(#__fct, __fct, __arg, __prio, __stack_size, __msg_number, __msg_size)
#else
#define system_process_create(__fct, __arg, __prio, __stack_size, __msg_number, __msg_size) \
	_system_process_create(NULL, __fct, __arg, __prio, __stack_size, __msg_number, __msg_size)
#endif /* ENABLE_PROCESS_NAME_DEBUG */

/* --------------------------- message queues ------------------------------ */

/* The Message Class enumeration */

typedef enum
{
    OPTV_NULL_CLASS        = 0,             /* empty message (dummy) */

    OPTV_SOCKET_CLASS      = 1,             /* Socket communication System */
    OPTV_UIMS_CLASS        = 2,             /* User Interface System */
    OPTV_REDISPLAY_CLASS   = 4,             /* Graphic Display System */
    OPTV_SYSTEM_CLASS      = 8,             /* System such as timers, etc. */
    OPTV_CALLBACK_CLASS    = 16,            /* Gadgets Callback */

    OPTV_SI_CLASS          = 32,            /* used for si messages */
    OPTV_AUDIO_VIDEO_CLASS = 64,            /* Video/Audio Service */

    OPTV_CONTROL_CLASS     = 128,           /* Control class  */
    OPTV_USER_CLASS        = 256,           /* User Defined */

    OPTV_PROGRAM_CLASS     = 512,           /* Program connection */
    OPTV_MODULE_CLASS      = 1024,          /* Module download Service */
    OPTV_CA_CLASS          = 2048,          /* Conditional Access class */
    OPTV_TLTXT_CLASS       = 4096,          /* Teletext class */

    OPTV_RESERVED_1_CLASS  = 8192,          /* OpenTV reserved class */
    OPTV_RESERVED_0_CLASS  = 16384,         /* OpenTV reserved class */

    OPTV_EXTERNAL_CLASS	   = 32768          /* External device (system control) class */

}  message_class;

#define OPTV_TIMER_CLASS 	OPTV_SYSTEM_CLASS

#define OPTV_COMM_CLASS		OPTV_PROGRAM_CLASS
#define OPTV_HTTP_CLASS		OPTV_PROGRAM_CLASS

#define OPTV_SMART_CARD_CLASS 	OPTV_RESERVED_1_CLASS

#define OPTV_CI_CLASS 			OPTV_RESERVED_1_CLASS
/* reserved message range for CI messages */
#define CI_BASE_EVENT   0x200
#define CI_LAST_EVENT   0x2FF



#define	OPTV_TIMER_OUT		1

union optv_message_info {
	char	c[8];
	short	s[4];
	long	l[2];
	voidF	vfp[2];
};

typedef struct _optv_message
{
	u_int16					class, type;
	union optv_message_info	info;
} optv_message;

/* For extended messages */
typedef struct _optv_extended_message
{
	u_int16 size;
        u_int8 *msg;
} optv_extended_message;

#define MSG_TYPE_EXTENDED_MESSAGE 65535

/*
 * ---------------------------------------------------------------------------
 *								message hook				
 * ---------------------------------------------------------------------------
 *
 * A special hook is provided to allow some clean up, before the actual
 * copy of message from queue to the application space. This hook function
 * is set by the message sender, and called when the receipient try to read
 * the message. This function may remove the message or modify during the
 * copy to the user's space.
 */

typedef bool ( *message_hook_fct )( optv_message *u_msg, optv_message *q_msg );

/*
 * ---------------------------------------------------------------------------
 *								message_queue				
 * ---------------------------------------------------------------------------
 */

extern int system_queue_put_message(opentv_pid_t pid, const optv_message * msg);

extern int system_queue_put_message_notify( opentv_pid_t pid,
												const optv_message * msg,
													message_hook_fct hook );

extern int	system_queue_put_data( opentv_pid_t pid, size_t len,
												const void * data );

extern int system_queue_put_priority_message( opentv_pid_t pid,
													const optv_message * msg);

extern int system_queue_put_priority_message_notify( opentv_pid_t pid,
												const optv_message * msg,
													message_hook_fct hook );

extern int	system_queue_put_priority_data( opentv_pid_t pid, size_t len,
												const void * data );

extern int system_queue_put_message_abort(opentv_pid_t pid, const optv_message * msg);

extern int system_queue_put_message_notify_abort(opentv_pid_t pid,
		const optv_message * msg,
		message_hook_fct hook);

extern void user_queue_wait_message( optv_message * msg );
extern void user_queue_wait_data( void * data );

extern int user_queue_get_message( optv_message * msg );

extern int user_queue_extract_message( optv_message * msg,
										u_int16 class_inspect );

extern bool user_queue_is_class_message( u_int16 class_inspect );

/* --------------------- extended message functions ------------------------- */

extern int app_post_extended_message(u_int16 msg_class, u_int16 msg_type, u_int16 ext_msg_size, u_int8 *ext_msg);

extern int app_post_extended_message_notify(u_int16 msg_class, u_int16 msg_type, u_int16 ext_msg_size, u_int8 *ext_msg, message_hook_fct hook);

extern int o_get_extended_message(u_int16 index, u_int8 *ext_msg, u_int16 *ext_msg_size);

extern void extended_message_init(void);

/* -------------------------- timed alarm functions ------------------------- */

typedef	struct _system_timer	system_timer;
typedef struct _system_alarm	system_alarm;

typedef	system_timer		 *	timer_handle;

extern system_alarm *system_alarm_new( u_int32 period, void (*fct)(
													system_alarm *alarm ) );
extern int			system_alarm_del( system_alarm * alarm );

extern void			system_alarm_run( system_alarm *alarm );
extern void			system_alarm_pause( system_alarm *alarm );

extern system_timer	*system_timer_new( unsigned long tag );
extern system_timer	*system_timer_callback_new(	void (*callback_function)
											           (unsigned long tag),
														unsigned long tag );

int					system_timer_start( system_timer * timer, long time );
long				system_timer_pause( system_timer * timer );

int					system_timer_stop( system_timer * timer );
int					system_timer_del( system_timer * timer );



/* ---------------------------------------------------------------------------
//							The rect object
// -------------------------------------------------------------------------*/
/*
// 'rect' should always have a positive width and height, 'rect' with
// null width or height are considered empty. 
//
// When used with the graphic library, rect coordinates are points coordinates,
// not pixels. Ex: when drawing a box with a rect, the box is filled up to,
// but not including, the right column and bottom row of pixels.
// Also, { 10,10,100,100 } do not intersect with { 100,10,200,100}, they
// just touch each other.
*/
/* ---------------------------------------------------------------------------
//							The Rect structure
// -------------------------------------------------------------------------*/

typedef short coordinate;

typedef struct  {
	coordinate left;
	coordinate top;
	coordinate right;
	coordinate bottom;
	} Rect;
farptr_define(Rect)

/* ---------------------------------------------------------------------------
//							The Point structure
// -------------------------------------------------------------------------*/

typedef struct  {
	coordinate x;
	coordinate y;
	} Point;

/* ---------------------------------------------------------------------------
//							PixelSize
// -------------------------------------------------------------------------*/
/*
// to be used for width, height etc.
*/

typedef unsigned short PixelSize;

/* ---------------------------------------------------------------------------
//						Acces to members and simple stuff
// -------------------------------------------------------------------------*/

/*
//	Caution
//
//	Rectangle functions assume that the given rectangle is in order 
//	I.E. left <= right and top <= bottom.
//
//	Note how rect_width and rect_height returns unsigned so to avoid overflow
//	on calculation such as rect_?_center.
//	x_center = (left+right)/2 could easily overflow. (20000 + 20000) = -12768 !
//  
*/

#define rect_left(r) 	((r)->left)
#define rect_top(r) 	((r)->top)
#define rect_bottom(r) 	((r)->bottom)
#define rect_right(r) 	((r)->right)

extern PixelSize rect_width(const Rect *r);
extern PixelSize rect_height(const Rect *r);

extern bool rect_do_intersect(const Rect * r1, const Rect * r2);


typedef struct {
	unsigned char	*buffer;	/* ptr to buffer */
	unsigned char	*head;		/* next output ptr */
	unsigned char	*tail;		/* next write ptr */
	unsigned char	*end;		/* ending ptr of buffer */
	int             max_size;
} cir_q;


/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/


/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros/inlines, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *  Part 2.1. exported to drivers:
 */
  

/* The data structure of farcir_q */
typedef struct {
	voidF		begin;
	int		size;		/* NOTE:It holds at most (size-1)  bytes in queue. */
	int		in;		/* Write  offset from the beginning of the buffer. */
	int		out;		/* Read offset form the beginning of the buffer. */
} farcir_q;

/*
// ---------------------------------------------------------------------------
// macros to access the farcir_q structure 
// ---------------------------------------------------------------------------
*/

#define farcir_q_buffer(q)		((q)->begin)
#define farcir_q_in_offset(q)	((q)->in)
#define farcir_q_out_offset(q)	((q)->out)
#define farcir_q_size(q)		((q)->size - 1)

/*
// ---------------------------------------------------------------------------
//	Public function prototypes
// ---------------------------------------------------------------------------
*/

extern void farcir_q_init(voidF buf, farcir_q *q, int size);
extern int farcir_q_read(voidF buf, farcir_q *q, int size);	
extern int farcir_q_write(voidF buf, farcir_q *q, int size); 
extern int farcir_q_read_write(farcir_q *dst, farcir_q *src, int size); 
extern int farcir_q_move_write_offset(farcir_q *q, int size);
extern int farcir_q_move_read_offset(farcir_q *q, int size);
extern bool farcir_q_is_empty(farcir_q *q);
extern bool farcir_q_is_full(farcir_q *q);
extern int farcir_q_empty_slots_left(farcir_q *q);
extern int farcir_q_elements(farcir_q *q);
extern int farcir_q_peek(farcir_q *q, u_int8 *buf, int index, int len);



/* 
 *  Part 2.2. exported to control task etc.:
 */
  

/* 
 *  Part 2.3. exported to box init routine: 
 */


/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/






#ifdef __ocod__
#error gluex.h is suppose to be included from native code only!
#endif /* __ocod__ */

/*
// ---------------------------------------------------------------------------
//							
//					How to create opentv functions
//
// ---------------------------------------------------------------------------
*/

/*
 * In Ocode, all arguments use 32 bits on the stack
 *
 */
 
typedef long			O_STACK_INT;
typedef unsigned long	O_STACK_UINT;
typedef long			O_STACK_LONG;
typedef unsigned long	O_STACK_ULONG;
typedef long			O_STACK_SHORT;
typedef unsigned long	O_STACK_USHORT;
typedef long			O_STACK_CHAR;
typedef unsigned long	O_STACK_UCHAR;
typedef unsigned long	O_STACK_FLOAT;
typedef unsigned long	O_STACK_PTR;
typedef long			O_STACK_BOOL;



#define OPENTV_FUNCTION(_name, _parameters)				\
	unsigned long _name _parameters;					\
	unsigned long _name _parameters	


#define VOID_OPENTV_FUNCTION( _name, _parameters)		\
	void _name _parameters;								\
	void _name _parameters	


#define FAR_ARG(_t, _arg) ulong2F(_t,_arg)
#define RETURN_FAR(_t,_farptr)	return F2ulong(_farptr)



/* ---------------------------------------------------------------------------
//                          system and extension function's tables
// -------------------------------------------------------------------------*/
/*
// The following defines are used to create the list of
// parameters for OpenTV functions descriptors.
*/

#define ARG_LIST				""
#define ARG_DONT_CARE           "\001"
#define ARG_POINTER             "\002"
#define ARG_ZERO_POINTER        "\003"
#define ARG_ELLIPSIS            "\004"

#define RET_0					"\000"
#define RET_1					"\001"

/* If the function can only be called by the opentv-flavored superuser
   the return type in the table has the high bit set. */

#define SU_RET_0				"\200"
#define SU_RET_1				"\201"




#include <stddef.h>

extern u_int16	compute_crc( const u_int8 *dp, size_t len );
extern u_int16	update_crc( u_int16 crc, u_int8 *dp, size_t len );



/************************************************************
  This file contains only externally visible API info
 ***********************************************************/
#ifndef MAX_DRIVER_NAME_LENGTH
#define MAX_DRIVER_NAME_LENGTH	32
#endif

#define O_PIPE_USE_PSI						0x00000001
#define O_PIPE_MONITOR_CAT					0x00000002
#define O_PIPE_RESET_IDS_ON_TS_CHANGE		0x00000004
/* The values in between are used in EN2.3 */

#define O_PIPE_USE_AV_PES					0x00000080 /* flag bit to indicate pipe must allocate AV PES chans */

#define O_PIPE_IGNORE_ON_TS_ID_FOR_PSI      0x00000100

#define O_CLASS_NAME_MAX	64
#define O_PIPE_NAME_MAX		64
#define O_SRC_NAME_MAX		64
#define O_DEST_NAME_MAX		64

#define O_PL_OK			SUCCESS
#define O_PL_ERROR		FAILURE
#define O_PL_UNKNOWN_PIPE	-2
#define O_PL_IN_USE		-3
#define O_PL_BAD_PARAM		-4

#define O_PIPE_ILLEGAL_TAG	0

typedef u_int32 o_pipe_tag_t;
typedef u_int32	o_pipe_ref_t;
typedef u_int32 o_pl_elmID_t;

/* define the NULL source and destination class */
#define NULL_SOURCE_CLASS_DEFUALT_NAME      "null_src_class"
#define NULL_DESTINATION_CLASS_DEFAULT_NAME "null_dest_class"

/**
 * 
 */

#define	message_pipe_handle		info.s[0]
#define	message_pipe_cond		info.s[1]

/**
 * This is used for the message type
 */
#define OPTV_PIPE			21
#define OPTV_RECORD			100

#define O_PIPE_ILLEGAL_HANDLE		0

typedef enum 
{
  /* external elements */
  O_PL_ETYPE_EXTERNAL_BEGIN,
  O_PL_ETYPE_TUNER					= O_PL_ETYPE_EXTERNAL_BEGIN, 
  O_PL_ETYPE_DEMUX, 
  O_PL_ETYPE_DISK_PLAY, 
  O_PL_ETYPE_CA, 
  O_PL_ETYPE_A_DECOD, 
  O_PL_ETYPE_V_DECOD, 
  O_PL_ETYPE_DISK_REC, 
  O_PL_ETYPE_VBI,
  O_PL_ETYPE_DEMUX_INPUT,
  O_PL_ETYPE_EOL,
  
  /* add external elements here... */
  O_PL_ETYPE_EXTERNAL_END,

  /* internal elements */
  O_PL_ETYPE_INTERNAL_BEGIN		= 1000,

  /* add internal elements here... */
  O_PL_ETYPE_INTERNAL_END
} o_pl_elm_type_t;

typedef struct
{
  o_pl_elm_type_t	type;
  o_pl_elmID_t		elmID;
}  o_elm_description_t;

typedef struct
{
  o_elm_description_t	elm_desc;
  char			sqc_name[MAX_DRIVER_NAME_LENGTH];
} o_elm_info_t;

typedef enum
{
  O_PL_ESTATUS_BUSY = -3,
  O_PL_ESTATUS_BAD_ID = -2,
  O_PL_ESTATUS_BAD_TYPE = -1,
  O_PL_ESTATUS_OK = 0,
  O_PL_ESTATUS_SHARED_DATA = 1
} o_elm_status_t;

typedef struct
{
  o_elm_description_t		elm;
  void*				fct_table;
  o_elm_status_t		status;
} o_pipe_description_t;


typedef enum 
{
  O_PL_NOTIFY_UNREALIZING,
  O_PL_NOTIFY_UNREALIZED,
  O_PL_NOTIFY_REALIZED,
  O_PL_NOTIFY_UNDEFINED,
  O_PL_NOTIFY_DEFINED,
  O_PL_NOTIFY_DEFAULT_GAINED,
  O_PL_NOTIFY_DEFAULT_LOST,
  O_PL_NOTIFY_MASTERY_GAINED,
  O_PL_NOTIFY_MASTERY_LOST
} o_pipe_notify_action_t;

typedef void (*o_pipe_nfy_fct)(o_pipe_tag_t pipe_tag, o_pipe_notify_action_t action);

typedef enum
{
  O_PIPE_STATUS_DEFINED		= 0x1,
  O_PIPE_STATUS_REALIZED	= 0x2,
  O_PIPE_STATUS_MASTER		= 0x4,
  O_PIPE_STATUS_DEFAULT		= 0x8,
  O_PIPE_STATUS_SELECTED	= 0x10
} o_pipe_flags_t;

/* ---------------------------------------------------------------------------
 * FUNCTION PROTOTYPES
 * ------------------------------------------------------------------------ */

extern int o_pipe_define_destination (const char* dest_name, 
				      const char* dest_class_name, 
				      const o_elm_description_t *dest_elm_list);

extern int o_pipe_define_source (const char* src_name,
				 const char* src_class_name,
				 const o_elm_description_t *src_elm_list);

extern int o_pipe_define (const char* pipe_name,
			  const char* src_name,
			  const char* dest_name,
			  u_int32 flags,
			  o_pipe_tag_t *pipe_tag,
			  u_int32 permissions);

extern int o_pipe_realize (const char* pipe_name,
			   o_pipe_tag_t *pipe_tag);

extern int o_pipe_register_notify (const o_pipe_nfy_fct notify);

extern int o_pipe_make_master (o_pipe_tag_t pipe_tag,
			       bool state);

extern int o_pipe_set_default (o_pipe_tag_t pipe_tag);

extern int o_pipe_unrealize (o_pipe_tag_t pipe_tag);

extern o_pipe_flags_t o_pipe_get_status (o_pipe_tag_t pipe_tag);

extern int o_pipe_get_name (o_pipe_tag_t pipe_tag,
			    char* pipe_name);

extern o_pipe_tag_t o_pipe_get_default (void);

extern o_pipe_tag_t o_pipe_get_tag (const char* pipe_name);

extern int o_pipe_set_name_space (o_pipe_tag_t pipe_tag, 
				  const char* name_space);

extern int o_pipe_get_name_space (o_pipe_tag_t pipe_tag, 
				  char* name_space, 
				  size_t length);

/**
 * this is the pipeline driver function prototypes
 * these functions are implemented by the manufacturer
 */
extern int pld_init(void);
extern int pld_check_pipe (o_pipe_tag_t          pipe_tag,
                           o_pipe_ref_t*         pipe_ref,
                           o_pipe_description_t* pipe_elements);
extern int pld_activate_pipe (o_pipe_ref_t          pipe_ref,
                              o_pipe_description_t* pipe_elements);
extern o_pipe_tag_t pld_map_ref_to_tag (o_pipe_ref_t pipe_ref);
extern int pld_deactivate_pipe (o_pipe_ref_t pipe_ref);



/* ------------------------------- name space ------------------------------- */
#define SRC_NS_FAILURE      FAILURE
#define ILLEGAL_NS_ID       1

#define NAME_SPACE_SVL_BY_ID			"SVL_ID:"
#define NAME_SPACE_SVL_BY_NAME			"SVL_NAME:"
#define NAME_SPACE_DIRECTORY			"DIR_PATH:"

/* ------------------------------- networks ------------------------------- */

#define	MAX_NETWORK_NAME_LENGTH		O_PIPE_NAME_MAX

typedef	unsigned char	network_id_t;

#define	GENERIC_TR_ADDRESS										\
	struct _cstack_t	*cstack;								\
	u_int32				media_support_mask, media_enabled_mask;

typedef struct _tr_address_t
{
	GENERIC_TR_ADDRESS

	/*		each network address must be defined below :

	network_dependant_structure		network_address;

	*/

} tr_address_t;

#define	HASH_ENTRY_HEADER				\
	struct	_hash_entry *next;			\
	u_int16				value;

typedef unsigned short	hash_handle;
#define ILLEGAL_HASH_HANDLE			0
#define ILLEGAL_PROGRAM_HANDLE		ILLEGAL_HASH_HANDLE

typedef hash_handle		program_h;		/* program connection handle */

#define	MAX_NETWORK_PARAMETERS_LENGTH	48

typedef enum
{
	UNDEF_T = 0, VIDEO_T, AUDIO_T, SUBTITLE_T, TELETEXT_T,
	MODULE_T, PURE_DATA_T, STREAM_T_END_MARK
} o_stream_t;

typedef	int32		o_speed_t;
typedef	int32		o_offset_t;
typedef int			o_bitmask_t;

#define NOT_A_DEFAULT	0	/* A track with this attribute
							IS NOT the DEFAULT_CHANNEL. */
#define IS_A_DEFAULT	1	/* A track with this attribute
							IS the DEFAULT_CHANNEL */
#define NEVER_A_DEFAULT	2	/* A track with this attribute voids the
							DEFAULT_CHANNEL for a stream: regardless
							whether IS_A_DEFAULT is set or not, this
							track IS NEVER the DEFAULT_CHANNEL */

typedef struct _o_track_info_t 
{
	unsigned long	tag;
	o_stream_t		type;
	unsigned char	isdefault;
} o_track_info_t;

#define GENERIC_NETWORK_T(ADDR_T)											\
	char			name[MAX_NETWORK_NAME_LENGTH];							\
	o_pipe_tag_t	pipe_tag;												\
	void			(*program_name_server)(char *params,					\
						network_id_t network, void *program_tag);			\
	void			(*program_addr_free)(ADDR_T *addr);						\
	bool			(*program_enable_clock_capture)(ADDR_T *addr,			\
						bool enable);										\
	int				(*addr_set_speed)(ADDR_T *addr,	o_speed_t speed,        \
	                   u_int16 tag);		                                \
	o_speed_t		(*addr_get_speed)(ADDR_T *addr);						\
	int				(*addr_set_position)(ADDR_T *addr, o_offset_t offset,	\
						int origin, u_int16 tag); 							\
	o_offset_t		(*addr_get_position)(ADDR_T *addr);						\
	size_t			(*addr_get_info)(ADDR_T *address, u_int8 *buffer,		\
						size_t length);										\
	ssize_t			(*addr_get_track_count)(ADDR_T *address,				\
						o_bitmask_t mask);									\
	int				(*addr_get_track_info)(ADDR_T *address,					\
						o_bitmask_t *pmask, o_track_info_t *tracks,			\
						size_t count)

#define GENERIC_NETWORK		GENERIC_NETWORK_T(tr_address_t)

typedef struct	_generic_network_t
{
	GENERIC_NETWORK;

} generic_network_t;

#define	ILLEGAL_NETWORK			255

extern network_id_t	network_register( generic_network_t *network );
extern network_id_t	o_network_register_pipe(generic_network_t *network);
extern generic_network_t *o_network_unregister_pipe(network_id_t network_id);
extern void o_network_registration_pipe_init(void);

#define	PROGRAM_NAME_SEPARATOR	'.'

typedef unsigned int name_cond_t;

#define NAME_RETRIEVED			0
#define UNKNOWN_NAME			1

/*
	A service_info is an information returned by the name server,
	when it calls program_name_notify. It is returned in the
	program connect message (message_service_info).
*/

extern void	program_name_notify( name_cond_t name_cond, void * program_tag,
								tr_address_t *address,
								unsigned int service_info );


/* ---------------------------------- media --------------------------------- */

typedef enum
{
	ILLEGAL_MEDIUM_TYPE = -1, SATELLITE_TYPE,
	SERIAL_TYPE,  MODEM_TYPE,
	PLAYBACK_DISK_TYPE
	/*
		warning this order matches the security flags. See securex.h

		SATELLITE : 0 => (1<<0) == BROADCAST_DOWNLOAD
		SERIAL 	  : 1 => (1<<1) == LOCAL_DOWNLOAD
		MODEM	  : 2 => (1<<2) == REMOTE_DOWNLOAD.

		The PLAYBACK_DISK_TYPE is handled separately, and matches with
		the LOCAL_DOWNLOAD security permission flag...
	*/

} medium_type_t;

#define	MAX_MEDIUM_NAME			12

/* Definitions for video open mode, returned by program_get_track_data_format */

enum 
{
	VIDEO_PTS_MODE = 1,
	VIDEO_VBV_DELAY_MODE,
	VIDEO_NONREAL_TIME_MODE,
	VIDEO_UNKNOWN_MODE,
	VIDEO_NONREAL_TIME_MODE_NO_DISPLAY,

	VIDEO_AVC_PTS_MODE = 0x11,
	VIDEO_AVC_VBV_DELAY_MODE,
	VIDEO_AVC_NONREAL_TIME_MODE,
	VIDEO_AVC_NONREAL_TIME_MODE_NO_DISPLAY
};

/* Definitions for audio open mode returned by prorogram_get_track_format */

enum 
{
	AUDIO_UNSPECIFIED_FORMAT = 0,
	AUDIO_PCM_FORMAT,
	AUDIO_PURE_MPEG1_FORMAT,
	AUDIO_MPEG_PACKET_FORMAT,
	AUDIO_AC2_FORMAT,
	AUDIO_AC3_FORMAT,
	AUDIO_G729_DATA_FORMAT,
	AUDIO_ENHANCED_AC3_FORMAT,
	AUDIO_AAC_FORMAT
};

#define GENERIC_MEDIUM_T(ADDR_T)											\
	medium_type_t	type;													\
	char			name[MAX_MEDIUM_NAME];									\
	int				(*select_stream)(ADDR_T *address, o_stream_t type,		\
						u_int32 track_tag, void *private);					\
	int				(*free_stream)(ADDR_T *address, o_stream_t type,		\
						u_int32 track_tag);									\
	bool			(*control_stream)(ADDR_T *address, bool enable,			\
						o_stream_t type, u_int32 track_tag, void *filter);	\
	int				(*get_stream_mode)(ADDR_T *address, o_stream_t type,	\
						u_int32 track_tag)

#define GENERIC_LINK_T		GENERIC_MEDIUM_T(tr_address_t)

typedef struct	_generic_medium_t
{
	GENERIC_LINK_T;

} generic_medium_t;

typedef unsigned char	medium_id_t;

#define	ILLEGAL_MEDIUM			255
#define IS_VALID_MEDIUM( _m )	( ILLEGAL_MEDIUM != ( _m ) )

extern medium_id_t		medium_register( generic_medium_t *medium );


/* ---------------------------------- program --------------------------------- */

typedef enum
{
	PROGRAM_SWITCH_OFF = 0,  /* When a program is getting disconnected */
	PROGRAM_SWITCH_ON,       /* When the program PMT is first acquired */
	PROGRAM_UPDATE = 3,      /* when there is a PMT change */
   
	STREAM_REMOVED = 4,      /* When a stream is not used anymore */
	STREAM_ADDED,            /* When a stream starts to be used */
	STREAM_UPDATE,           /* When a stream in use is updated in PMT */
   
	CAT_UPDATE,              /* When a new CAT is available */
	CAT_INVALIDATE,          /* When a CAT is no more valide */
   TUNER_CONNECTED    = 9,  /* Tuner locked onto signal, no tables yet */
   TUNER_DISCONNECTED = 10,  /* Tuner disconnected, signal will be lost. */
  
    PLAYBACK_CONNECTED = 11,  	/* Playback file opened, vPMT accessed, no tables yet */
	PLAYBACK_DISCONNECTED= 12,  /* Playback file closed */
	PLAYBACK_POSITION = 13,		/* Playback position changed */
	PLAYBACK_SPEED,		 	 	/* Playback speed changed */
	PLAYBACK_AT_EOF, 	 	 	/* Playback EOF reached */
	RECORD_ON,
	RECORD_OFF,
	STANDBY_ON,					/* entered standby */
	STANDBY_OFF,				/* exiting standby mode */
	VIDEO_SCREEN,               /* status of video draw boundaries */
	APPLICATION_IN_EXEC	 		/* application currently running */
}  o_program_cond;


/*
 * --------------------------------------------------------------------------
 *				message types for class OPTV_PROGRAM_CLASS
 * --------------------------------------------------------------------------
 */

typedef	enum
{
	PROGRAM_ERROR = 0,
	PROGRAM_CONNECTED = 1,
	PROGRAM_DISCONNECTED = 2,
	PROGRAM_INFO = 3,
	PROGRAM_STREAM_INFO = 4,
	PROGRAM_STREAMS_UPDATED = 5,

	PROGRAM_POSITION = 32,
	PROGRAM_EOF = 33,
	PROGRAM_SPEED = 34,

	PROGRAM_HDCP_STATE = 200
} optv_program_type;

#define O_PROGRAM_NORMAL_SPEED		100
#define O_PROGRAM_UNKNOWN_POSITION	-1
#define O_ILLEGAL_TRICK_MODE_TAG	-1

/*
 * message for PROGRAMM_STREAM_INFO & PROGRAM_STREAMS_UPADATE
 */
#define message_track_type			info.c[0]
#define message_track_default		info.c[1]
#define	message_track_program		info.s[1]
#define message_track_tag			info.l[1]
/*
 * All others messages have this template
 */
#define	message_program_handle		info.l[0]
#define	message_service_info		info.l[1]
#define	message_trick_mode_handle 	info.s[1]
#define	message_trick_mode_tag 		info.s[0]  /* set speed or position tag */
#define	message_program_position	info.l[1]
#define	message_program_speed		info.l[1]

extern program_h	program_connect( charF name );
extern void			program_disconnect( program_h program );
extern bool			program_control( program_h program, voidF data );

extern program_h 	program_from_tag( void * program_tag );
extern char 	  *	program_params_from_tag( void * program_tag );

extern tr_address_t *program_get_address( program_h program );
extern program_h 	program_from_address( tr_address_t *address,
											unsigned int index );

extern int			program_set_speed( program_h program, o_speed_t speed );
extern int			program_set_position( program_h program,
											ssize_t offset, int origin );
extern o_speed_t	program_get_speed( program_h program );
extern ssize_t		program_get_position( program_h program );

extern ssize_t		program_get_connection_info( program_h program,
											u_int8 *buffer, size_t length );
extern ssize_t		program_get_track_count( program_h program,
											o_bitmask_t bitmask );
extern int			program_get_track_info( program_h program,
										o_bitmask_t *pmask,
							    		o_track_info_t *tracks, size_t count );


extern int program_get_track_data_format(program_h connection, o_stream_t type,
                                  u_int32 tag);



/*----------------------------------------------------------------------+
|    includes
+----------------------------------------------------------------------*/

/*----------------------------------------------------------------------+
|    defines
+----------------------------------------------------------------------*/
#define MAX_UCHAR    255
#define MAX_USHORT   65535
#define MAX_ULONG    4294967295UL

/* flags for graphic capability */
#define DEPTH_FLAG_1  0x01
#define DEPTH_FLAG_2  0x02
#define DEPTH_FLAG_4  0x04
#define DEPTH_FLAG_8  0x08
#define DEPTH_FLAG_16 0x10
#define DEPTH_FLAG_24 0x20
#define DEPTH_FLAG_32 0x40

farptr_define( u_int8 )
farptr_define( u_int16 )
farptr_define( u_int32 )

/*----------------------------------------------------------------------+
|    typedefs
+----------------------------------------------------------------------*/
typedef struct GraphicContext GraphicContext;
farptr_define( GraphicContext )

struct PixMap_RAW_RW {
    u_int16         bytes_per_line;    /* number of bytes per line */
    GraphicContextF gc;                /* context for drawing operations */
    char        pad[2];            /* to make it multiple of 32 bits */
};

struct PixMap_RAW_RO {
    u_int16     bytes_per_line;        /* number of bytes per line */
};

struct PixMap_RL {
   u_int16F    offsets;        /* far offsets to line starts */
};

typedef struct PixMap {
    u_int32   type;            /* type of the data (normal, r_l..) */
    u_int8    depth;            /* number of bits per pixel        */
    u_int8    pad[3];            /* to align data on 32 bits */
    u_int8F   data;            /* far address of pixmap's data     */
    Rect      bounds;            /* clipping rectangle and origin */
    union {
        struct PixMap_RAW_RW pix_raw_rw;
        struct PixMap_RAW_RO pix_raw_ro;
        struct PixMap_RL pix_rl;
    } info;
} PixMap;
farptr_define( PixMap )

/* describes the graphic capabilities */
typedef struct {
    u_int16  pixmap_support_flag;       /* is a combination of DEPTH_FLAG
                                        defined above */
    u_int16  reserved;
} graphic_cap_sys_desc_t;


/*----------------------------------------------------------------------+
|    prototypes
+----------------------------------------------------------------------*/
extern  void skip_n_rl_bytes_fast(int skip, signed char *count_ptr, signed char **source);


/* --------------------------------------------------------------------------- 
   Definition  of system time structure. The system time and time-zone info
   is maintained by a driver. Access by the external world to these
   values is provided by driver functions whose prototypes  are listed here.
*/
      

typedef struct {
  int32 	standard;	/* seconds from Jan 1, 00:00:00, 1970 GMT 
				   NOTE: this field could be negative */ 
  u_int32 	msec;	/* extra millisecond field for more accurate use 
			   NOTE: This field is always positive!!
			   so actual offset is
			   standard + msec */
} time_o;  				/* structure of OpenTV Time */

farptr_define(time_o)

typedef struct {
  int32 seconds;
  u_int32  msec;	/* NOTE this field is always POSITIVE */
} time_in;				/* Structure of opentv time interval */

farptr_define(time_in)


typedef struct {
  int32 offset_from_gmt_standard;	/* signed seconds offset
					   during Standard Time
					   */
  int32 offset_from_gmt_daylight;	/* signed secods offset
					   during Daylight saving time
					   */
  
  int32 	current_offset;				/*   1 for daylight
							     0 for standard
							     -1 for uninitialized
							     */ 
} time_zone;	/* Time Zone information structure */

farptr_define(time_zone)

typedef	u_int32	date_t;

typedef struct {
  void		(*otv_system_time_get)( time_oF );
  void		(*otv_system_time_zone_get)( time_zoneF );
  date_t	(*otv_system_get_date)( void );
  int		(*otv_system_time_set)( time_oF );
  int		(*otv_system_time_zone_set)( time_zoneF );
} rtclock_driver_ftable;

/* Prototype of rtclock init function */
extern void rtclock_driver_register (rtclock_driver_ftable *table);


#include <stddef.h>			   /* to get size_t */


extern void * o_memset(void * str_a, int ch, size_t count );
extern void * o_memchr( const void * str, int ch, size_t count );
extern void * o_memmove( void * dest, const void * src, size_t size );
extern int    o_memcmp( const void * str_a, const void * str_b, size_t count );

/* defined to maintain ANSI compatibility */
#define		o_memcpy(_A, _B, _C)	o_memmove(_A, _B, _C)

#ifdef		__BANKS__

extern farptr far_memset ( farptr str, int ch, size_t count );
extern farptr far_memchr ( farptr str, int ch, size_t count );

extern farptr far_memmove( farptr dest, farptr src, size_t count );
extern int    far_memcmp ( farptr str_a, farptr str_b, size_t count );

extern banked void * bank_memmove(
						int str_dest_bank, banked void * str_dest_offset, 
 						int str_src_bank,  banked const void *str_src_offset, 
 						size_t count
						);

extern int	bank_memcmp( int str_a_bank, banked const void *str_a_offset, 
						int str_b_bank, banked const void * str_b_offset, 
						size_t count
						);
		  
#else	/* ! __BANKS__ */

#define	far_memset( _d, _v, _c )	o_memset( _d, _v, _c )
#define	far_memchr( _s, _v, _c )	o_memchr( _s, _v, _c )
#define	far_memmove( _d, _s, _c )	o_memmove( _d, _s, _c )
#define	far_memcmp( _a, _b, _c )	o_memcmp( _a, _b, _c )

#endif	/* __BANKS__ */

	/* defined to maintain ANSI compatibility */
#define far_memcpy(_A, _B, _C)	far_memmove(_A, _B, _C)


#include <stddef.h>			   /* to get size_t */

extern voidF            app_malloc( size_t size);
extern void             app_free( voidF ptr);
extern voidF            app_realloc( voidF ptr, size_t size);

extern voidF            app_heap_health_test(void);
extern size_t		far_heap_block_size(voidF ptr);


/*----------------------------------------------------------------------
|	includes
+---------------------------------------------------------------------*/

/*----------------------------------------------------------------------
|	types and macros
+---------------------------------------------------------------------*/
/* palette model constants */

typedef enum {
	RGB_MODEL = 1,
	YUV_MODEL = 2
} ColorModel;

typedef struct
{
	u_int8	coef1, coef2, coef3, alpha;
} color_def;

farptr_define(color_def)
typedef color_defF Palette;

typedef	struct
{
	u_int8		red, green, blue, alpha;
} color_rgb;

typedef	struct
{
	u_int8		y, u, v, alpha;
} color_yuv;

/* transparency for the palette */
#define MAX_TRANSPARENCY	0xFF


typedef enum {
	MSG_TYPE_NONE = 0,
	
	MSG_TYPE_NEW,
	MSG_TYPE_DELETE,

	MSG_TYPE_LOST_FOCUS,
	MSG_TYPE_GOT_FOCUS,
	
	MSG_TYPE_ACTIVATE,
	MSG_TYPE_DEACTIVATE,
	
	MSG_TYPE_KEY_DOWN,
	MSG_TYPE_KEY_UP,
	MSG_TYPE_KEY_REPEAT,
	MSG_TYPE_SMART_CHANGE,
	
	MSG_TYPE_XY_MOVE,
	MSG_TYPE_XY_IN,
	MSG_TYPE_XY_OUT,

	MSG_TYPE_BUTTON_CHANGE	
} o_uims_msg_type;

/* user input messages: keyboard type  */
#define INFO_KEY			info.l[0]
#define INFO_DEVICE			info.l[1]

/* user input messages: mouse type  */
#define INFO_X				info.s[0]
#define INFO_Y				info.s[1]
#define INFO_XY_DEVICE		info.s[2]
#define INFO_BUTTON			info.s[3]


/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/



/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */
  
/* ---------------------------------------------------------------------------
	Key values <  256 are user keys handled by an OpenTV application.
	Key values >= 256 are system keys handled by the decoder control task.
---------------------------------------------------------------------------- */

#define	SYSTEM_CODE_OFFSET				256

/*

  The following key codes are defined in OpenTV :

 1. User key space.

*/

/* USER_INFORMATION_SET */

#define OPTV_HELP_CODE             0x0001
#define OPTV_INFO_CODE             0x0002

/* SCROLL_SET */

#define OPTV_HOME_CODE             0x0004
#define OPTV_PAGE_UP_CODE          0x0005
#define OPTV_PAGE_DOWN_CODE        0x0006
#define OPTV_END_CODE              0x0007

/* NAVIGATION_SET */

#define OPTV_LEFT_ARROW_CODE       0x0008
#define OPTV_RIGHT_ARROW_CODE      0x0009
#define OPTV_DOWN_ARROW_CODE       0x000a
#define OPTV_UP_ARROW_CODE         0x000b

/* SELECTION_SET */

#define OPTV_CANCEL_CODE           0x000c
#define OPTV_ENTER_CODE            0x000d
#define OPTV_UNDO_CODE             0x000e

/* VCR_CONTROL_SET */

#define OPTV_STOP_CODE             0x0010
#define OPTV_PLAY_CODE             0x0011
#define OPTV_PAUSE_CODE            0x0012
#define OPTV_RESUME_CODE           0x0013
#define OPTV_RECORD_CODE           0x0013

/* EDITION_SET */

#define OPTV_CUT_CODE              0x0014
#define OPTV_COPY_CODE             0x0015
#define OPTV_PASTE_CODE            0x0016

/* TELETEXT_SET */

#define OPTV_MIXING_CODE           0x0018
#define OPTV_MAGNIFY_CODE          0x0019
#define OPTV_CONTENT_CODE          0x001a
#define OPTV_REVEAL_CODE           0x001b

/* COLOR_SET */

#define OPTV_RED_CODE              0x001c
#define OPTV_GREEN_CODE            0x001d
#define OPTV_BLUE_CODE             0x001e
#define OPTV_YELLOW_CODE           0x001f

/* RESERVED */

#define OPTV_TAB_CODE		   0x0098
#define OPTV_BACKSPACE_CODE        0x0099
#define OPTV_RETURN_CODE           0x009a

/* VCR_CONTROL_SET (again) */

#define OPTV_SINGLE_STEP_FORWARD_CODE 0x009c
#define OPTV_SINGLE_STEP_REVERSE_CODE 0x009d
#define OPTV_FAST_FORWARD_CODE        0x009e
#define OPTV_FAST_REVERSE_CODE        0x009f

/*
   NUMERIC_SET      : 0 to 9 [ 0x0030 to 0x0039 ]
   PUNCTUATION_SET  : all non alphanumeric codes in [ 0x0020 to 0x007f ]
   ALPHA_UPPER_SET  : all alphabetic codes in [ 0x0041 to 0x005a ]
   ALPHA_LOWER_SET  : all alphabetic codes in [ 0x0061 to 0x007a ]
   NETWORK_SET      : all codes in [ 0x0080 t0 0x008f ]
   MANUFACTURER_SET : all codes in [ 0x0090 t0 0x0097 ]
   RESERVED         : all codes in [ 0x0098 t0 0x009f ]
   EXTENDED         : all ISO-LATIN codes in [ 0x00a0 t0 0x00ff ]
*/

/*

 2. system key space.

*/

/* INPUT_SET */

#define OPTV_ON_OFF_CODE           0x0100
#define OPTV_VCR_CODE              0x0101

#define OPTV_SAT_CODE              0x0108
#define OPTV_CABLE_CODE            0x0109
#define OPTV_TERSTRL_CODE          0x010a

/* CLOCK_SET */

#define OPTV_DISPLAY_CODE          0x0200
#define OPTV_SET_TIME_CODE         0x0201

/* SOUND_SET */

#define OPTV_VOLUME_DOWN_CODE      0x0300
#define OPTV_VOLUME_UP_CODE        0x0301
#define OPTV_MUTE_CODE             0x0302

/* PICTURE_SET */

#define OPTV_COLOR_DOWN_CODE       0x0400
#define OPTV_COLOR_UP_CODE         0x0401
#define OPTV_BRIGHTNESS_DOWN_CODE  0x0402
#define OPTV_BRIGHTNESS_UP_CODE    0x0403
#define OPTV_CONTRAST_DOWN_CODE    0x0404
#define OPTV_CONTRAST_UP_CODE      0x0405

/* SATION_SET */

#define OPTV_CHANNEL_DOWN_CODE     0x0500
#define OPTV_CHANNEL_UP_CODE       0x0501
#define OPTV_PREVIOUS_CODE         0x0502

#define OPTV_RADIO_CODE            0x0503
#define OPTV_TV_CODE               0x0504

/* SYSTEM_INFORMATION_SET */

#define OPTV_GUIDE_CODE            0x0600
#define OPTV_PILOT_CODE            0x0601
#define OPTV_MENU_CODE             0x0602
#define OPTV_PREFERENCES_CODE      0x0603
#define OPTV_PARENTAL_CONTROL_CODE 0x0604

/* PAY_TV_SET */

#define OPTV_BOX_OFFICE_CODE       0x0700
#define OPTV_PURCHASES_CODE        0x0701
#define OPTV_SERVICES_CODE         0x0702

/* INTERACTIVE_SET */

#define OPTV_ON_LINE_CODE          0x0800
#define OPTV_EXIT_CODE             0x0801
#define OPTV_INTERACTIVE_SERVICES_CODE 0x0802

/* all other codes in system key space are reserved */

#define MAXIMUM_NUMBER_OF_KEYBOARD_DEVICES (16)

/* ---------------------------------------------------------------------------
	keyboard report 2 types of events :
		Key pressed ( KB_DOWN_EVENT ) and key depressed ( KB_UP_EVENT ).
---------------------------------------------------------------------------- */

#define	KB_UP_EVENT			0
#define	KB_DOWN_EVENT		1

/* ---------------------------------------------------------------------------
	The following enum gives the logical device identifier.
---------------------------------------------------------------------------- */

typedef enum {
    KB_ALL = -1, /* only for kb_device_set_filter */
    KB_FAKE = 0,
    KB_FRONT_PANEL = 1,
    
    KB_REMOTE_CONTROL = 2,
    KB_REMOTE_CONTROL_1 = 3,
    KB_REMOTE_CONTROL_2 = 4,
    KB_REMOTE_CONTROL_3 = 5,
    
    KB_REMOTE_CONTROL_EXT = 10, /* AUX IR Remote id = 0 */
    KB_REMOTE_CONTROL_EXT_1 = 11,
    KB_REMOTE_CONTROL_EXT_2 =12,
    KB_REMOTE_CONTROL_EXT_3 = 13
} kb_device_enum;

/* ---------------------------------------------------------------------------
	Drivers initialization should register themselves to the keyboard manager
---------------------------------------------------------------------------- */
/*
// Note that the following structure is for use by the drivers 
// only... Do not mess with it. The drivers actually just need it 
// so to allocate space for it...
*/

typedef struct	_device_status
{
	timer_handle	kb_timer;
	u_int16			kb_latency, kb_period,
					kb_code, kb_device; 
	u_int32			kb_masks; /* hugo! */
} kb_device_status;

extern void kb_device_register(int device, kb_device_status *);
extern void kb_device_unregister(int device);
extern void kb_send_msg( unsigned int type, unsigned int device, u_int16 command );

/* 
 *  Part 2.2. exported to control task etc.:
 */
  
/* ---------------------------------------------------------------------------
	A user key message is always sent to the process which called the function
	kb_get_user_focus last, and a system key msg is sent to the process which 
	called the function kb_get_sys_focus last.
---------------------------------------------------------------------------- */

extern void kb_get_user_focus( void );	/* calling process will get user key msg */
extern void kb_get_sys_focus( void );	/* calling process will get system key msg */

typedef unsigned long o_key_mask;

/* The following o_key_mask are defined */
#define USER_INFORMATION_SET	0x00000001
#define SCROLL_SET				0x00000002
#define NAVIGATION_SET			0x00000004
#define SELECTION_SET			0x00000008
#define VCR_CONTROL_SET			0x00000010
#define EDITION_SET				0x00000020
#define TELETEXT_SET			0x00000040
#define COLORS_SET				0x00000080
#define NUMERIC_SET				0x00000100
#define PUNCTUATION_SET			0x00000200
#define ALPHA_UPPER_SET			0x00000400
#define ALPHA_LOWER_SET			0x00000800
#define NETWORK_SET				0x00001000
#define MANUFACTURER_SET		0x00002000
#define RESERVED				0x00004000
#define EXTENDED				0x00008000

#define INPUT_SET				0x00010000
#define CLOCK_SET				0x00020000
#define SOUND_SET				0x00040000
#define PICTURE_SET				0x00080000
#define STATION_SET				0x00100000
#define SYSTEM_INFORMATION_SET	0x00200000
#define PAY_TV_SET				0x00400000
#define INTERACTIVE_SET			0x00800000
#define RESERVED_SET_1			0x01000000
#define RESERVED_SET_2			0x02000000
#define RESERVED_SET_3			0x04000000
#define RESERVED_SET_4			0x08000000
#define RESERVED_SET_5			0x10000000
#define RESERVED_SET_6			0x20000000
#define RESERVED_SET_7			0x40000000
#define OTHER_SET				0x80000000

extern bool kb_device_set_filter( int device, o_key_mask mask );
extern o_key_mask kb_device_get_filter( int device );
extern o_key_mask am_key_filter_check( int device, o_key_mask mask,
									u_int32 authorization, bool super );

/* --------------------------------------------------------------------------
	This function sets the key repeat latency and key repeat delay period.
	The key repeat latency refers to the time between the key down and the
	first repeat key. The key delay period refers to the time between two
	repeat keys.
--------------------------------------------------------------------------- */

extern void kb_device_set_repeat( unsigned int device,
									unsigned int key_repeat_latency_ms, 
											unsigned int key_repeat_delay_ms );

/* 
 *  Part 2.3. exported to box init routine: 
 */

/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/


/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros/inlines, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *  Part 2.1. exported to drivers:
 *
 */
typedef int32 o_who;
farptr_define(o_who)

/*
 *	Drivers should implement 'read', 'write' and 'get_property_len' functions.
 */
typedef struct _user_profile_device_info {
	struct _user_profile_device_info *next;
	int32 (* read) (u_int32 user_id, charF property_name, charF buffer, size_t maxlen);
	int32 (* write) (u_int32 user_id, charF property_name, charF stringz);
	int32 (* get_property_len) (u_int32 user_id, charF property_name);
} user_profile_device_info_t;

/* 
 * ---------------------------------------------------------------------------
 * Drivers should register themselves with the User Profile Manager.
 * --------------------------------------------------------------------------- 
 */
extern void userprof_device_register (user_profile_device_info_t *user_prof_device);  

/* 
 * ---------------------------------------------------------------------------
 * Drivers should call this function during initialization routine and inform 
 * User Profile Manager, the userids of users whose profile they are storing.
 * --------------------------------------------------------------------------- 
 */
extern int	userprof_add_new_user (u_int32 userid);

/*
 * ---------------------------------------------------------------------------
 * This function should be called to delete the profile of user 'userid'.
 * (This function does not delete profile stored in the devices. It deletes
 * profile stored in the file system if any.)
 * ---------------------------------------------------------------------------
 */
extern int	userprof_delete_user (u_int32 userid);


/* 
 *  Part 2.2. exported to control task etc.:
 */

/* 
 *  Part 2.3. exported to box init routine: 
 */


/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/



/*********************************************************************
   Part 1. Other Export header files to include:
*********************************************************************/


/*********************************************************************
   Part 2. Exports from who library
*********************************************************************/


/*********************************************************************
   Part 2.1   Constants and Data types Exported
*********************************************************************/


typedef enum {
	DONT_KNOW_USER,
	PROBABLE_USER,
	PROVED_USER
} o_who_status;

/*********************************************************************
   Part 2.2  Prototypes of exported functions to control task and 
   resident menus.
*********************************************************************/

/* The following functions implemented in the who libarary need to
   be called by the control task/ resident menus in order to keep 
   it up to date
*/


/********************************************************************
 * Whenever any part of the system verifies a user (e.g., during a 
 * a signature, it should call the following function to update the
 * who library with the user currently proved.
 *********************************************************************/
void who_inform_user_proved(o_who user, o_who_status status);


/* The following functions which are implemented by the who library 
   provide an interface to the rest of the system about the knowledge 
   present in the who library about who is watching
*/


/********************************************************************
 * Returns number of users in the system.
 *********************************************************************/
size_t			who_number_of_users(void);


/********************************************************************
 * Set (reduces) the status in the who libarary
 *********************************************************************/
o_who_status	who_status_set(o_who_status st);


/********************************************************************
 * Interface to get who is watching with desired degree of confidence
 * this may result in system popping a menu to verify user, in case 
 * the desired degree of confidence is more that what the current
 * status is.
 *********************************************************************/
o_who_status	who_is_watching(o_whoF who, o_who_status status_goal);


/*********************************************************************
   Part 3.  Function that must be implemented by the resident menus
   to support the who library.
   See popupx.h
*********************************************************************/



/* typedef a 32-bit type */
typedef u_int32 UINT4;

/* Data structure for MD5 (Message-Digest) computation */
typedef struct {
  UINT4 i[2];                   /* number of _bits_ handled mod 2^64 */
  UINT4 buf[4];                                    /* scratch buffer */
  unsigned char in[64];                              /* input buffer */
  unsigned char digest[16];     /* actual digest after MD5Final call */
} MD5_CTX;

/*
  Initializes the message context. Sets md5 buffer with magic values
  and sets the remaining fields to zero. This has to be called first
  before calls to MD5Update() and MD5Final().
*/
void MD5Init (MD5_CTX *mdContext);

/*
  Updates the message-digest context to account for the presence of
  each of the characters inBuf[0..inLen-1] in the message whose digest
  is being computed. Can be called multiple times with different messages.
*/
void MD5Update (MD5_CTX *mdContext, unsigned char *inBuf, unsigned int inLen);


/*
  Terminates the message-digest computation and ends with the desired
  128-bit message digest in mdContext->digest[0...15].
*/
void MD5Final (MD5_CTX *mdContext);



/*********************************************************************
   Part 1. Other Export header files to include:
*********************************************************************/


/*********************************************************************
   Part 2. Exports from crypto API library
*********************************************************************/

/*********************************************************************
   Part 2.1  Exports to API Implementation. 
*********************************************************************/

/*********************************************************************
   Part 2.1.1   Constants and Data types exported to API Implementation 
*********************************************************************/



/* Stuff related to secure channels */

/* Definitions of mode of encryption */

typedef enum
{
	BLOCK = 0,
	CHAIN = 1,
	ILLEGAL_CRYPT_MODE = 2
}crypt_mode_t;

typedef enum
{
	IN = 0,
	OUT = 1,
	ILLEGAL_CRYPT_DIRECTION = 2
}crypt_direction_t;



typedef unsigned char * o_crypt_chain_vector;
typedef struct _crypt_session crypt_session;
typedef struct _crypt_stream  crypt_stream;


/* Stuff related to key management and authorization */

#define STORED_KEYS_OK			 0
#define STORED_KEYS_LOCKED 	    -1
#define NO_STORED_KEYS			-2
#define OPERATION_FAILED		-6

/*********************************************************************
   Part 2.1.2  Exported Function to API implementation 
*********************************************************************/
void crypto_cipher_block_size_register(int block_size);

/*********************************************************************
   Part 2.2  Exports to Control Task and Resident Menus 
*********************************************************************/

/* 
   Type definition of the native view of the o_signature_result
   data structure
*/

typedef struct {
	voidF signed_string;
	int32 signed_string_size;
	voidF signature;
	int32	signature_size;
}signature_result;

farptr_define(signature_result)

typedef struct {
	charF string_to_sign;
	signature_resultF sign_res;
	int32 crypted;
	int32 stream;
	o_who who;
} sign_popup_parameters ;

farptr_define(sign_popup_parameters)

int crypto_popup_expand(sign_popup_parametersF);
int crypto_popup_finish(sign_popup_parametersF, bool cancel);

/*********************************************************************
   Part 3 	External Functions to be implementation
*********************************************************************/

/*********************************************************************
   Part 3.1 	Function to be implementated by resident menu
*********************************************************************/

/* See popux.h. The popup_sign() function */

/*********************************************************************
   Part 3.2 	Functions to be implemented by the Crypto API implementation
*********************************************************************/

/*
   The following functions deal with general cryptographic functionality
*/

/* 1 :
 ***************************************************************************

   Input:
         voidF pointer to data buffer.
		 size of data.
		 voidF pointer to 16 bytes of a buffer holding the purported hash value
		 of the data
   Output:
         TRUE if data hashes to the value.
		 FALSE otherwise.
 ***************************************************************************
*/

bool data_hash_consistent(voidF data, size_t size_of_data, voidF hash_value);

/* 2 :
 ***************************************************************************

   Input: voidF pointer to producer certificate.
          int   data type.
          voidF pointer to data buffer.
          size_t size of data
		  voidF pointer to signature data.
          size_t size of signature data

   Output:
         TRUE, if the signature computed over the data
         using the producer certificate public keys matches
         the passed signature.
		 FALSE, otherwise.
 ***************************************************************************
*/

#define VOLATILE_APP_TYPE	0
#define RESIDENT_APP_TYPE	1
#define RUNTIME_TYPE		2
#define CREDENTIAL_TYPE		3

bool data_signature_check(voidF certificate, int data_type,
						  voidF data, size_t data_size,
						  voidF sign, size_t sign_size);


/*	3:
 ***************************************************************************
 
 Input: 	voidF pointer to the certificate.
            int certificate class
 Output: 	TRUE if the certificate is good.
            FALSE otherwise.
 ***************************************************************************
*/

#define	PRODUCER_CERTIFICATE	2
#define	SERVER_CERTIFICATE		4

bool certificate_validate(voidF certificate, int certificate_class,
							size_t *certificate_length );

						

/* 5:
 ************************************************************************** 
 Input:	pointer to a callback function, which needs to be checked often
		  enough to decide whether to abort. If the callback returns TRUE
		  the operation needs to be aborted.

 Output:	
       SUCCESS, if successful.
	   FAILURE: if failed, reasons could be unavailability of initial random
		seed, or the callback function returned TRUE during computation.
 **************************************************************************
*/
int opentv_box_secret_key_generate( int (*abort_callback)(void));


/* 6:
 *************************************************************************
 Input:	
       voidF pointer to a 17 byte ASCII string consisting of 16 numeric
	   characters.
 Output:
       SUCCESS if the internal keys get locked by the 16 byte code.
	   FAILURE if the input is not upto these specs.

 *************************************************************************
*/

int box_secret_key_lock(voidF numeric_key);


/* 7:
 *************************************************************************
 Input:	
       voidF pointer to a 17 byte ASCII string consisting of upto 16 numeric
	   characters.
 Output:
       SUCCESS if the internal keys get succeed in getting unlocked
	   by the 16 byte code.
	   FAILURE if the input is not upto these specs, or if the numeric
	   string fails to unlock the secret. This would most likely happen
	   if a different key is given than the one used to lock.

 *************************************************************************
*/
int box_secret_key_unlock(voidF numeric_key);

/* 8:
 *************************************************************************
	 Input:
		voidF pointer to a buffer of at least 21 bytes.
	 Output:
		SUCCESS if there is a public key of the OpenTV box which gets
		cryptographically hashed to a value which is then converted to
		human readable (alphanumeric) form and stored in the buffer as
		a 20 ascii character string (i.e., 21st character is 0)
		FAILURE if the public key of the box does not exist.
 *************************************************************************
*/
int box_public_key_readable_get(voidF buffer);

/* 9:
	This functionality is implemented by the following two functions.
*/

/* 9a:
 *************************************************************************
	Input:
	Output: size of current box's in-built public key structure in bytes.

	Note: 	Each opentv box has an in-built public key size. This call 
	returns the built in size. It does not mean that the box actually a 
	key in it. That will be found out in call(s) to actually access
	the key.
 *************************************************************************
*/
size_t box_public_key_size(void);


/* 9b:
 *************************************************************************
	Input:
		voidF pointer to buffer large enough to hold box's public key 
	    structure.
	Output:
	SUCCESS if box's public key gets output into buffer.
	FAILURE if box has no public key.
 *************************************************************************
*/
int box_public_key_get(voidF buffer);


/* 10:
	This functionality is implemented by the following two functions
*/

/* 10 a:
 *************************************************************************
	Input:
	Output:
		The in-built size of the box's signature in bytes
	
		Note: this does not mean that the box has a usable key. The
		correct method would be for an application to get the box's
		public keys (it will need them anyway) and a failure there
		would alert it to non-presence of usable keys.
 *************************************************************************
*/
size_t box_signature_size_get(void);


/* 10b:
 *************************************************************************
	Input:
		voidF pointer to data to sign,
		size of data,
		voidF pointer to buffer large enough to hold signature,
		pointer to abort callback function which needs to be called frequently
		and operation aborted if it returns TRUE
	Output:
		SUCCESS if box signs.
		FAILURE if box cannot sign (no keys) or callback returned TRUE
 *************************************************************************
*/
int box_sign(voidF data, size_t data_size, voidF signature_buffer,
				 int (*abort_callback)(void));

/* 11: 
   This is implemented with the following two functions.
*/

/* 11a:
 *************************************************************************
 Input: voidF pointer to a  server certificate.

 Output: A int value, which if positive, gives the size of the envelope
 data that must be sent to the server to establish crypted session. The
 application can then be sure that, if the certificate turns out to be valid
 the envelope size needed to establish crypted session will be exactly this
 size. The certificate is not fully checked at this point. I.e., in trying
 to establish crypted session later the system may discover faults with
 the certificate.
 A negative value means that a preliminary look at the certificate shows it
 it bad.

 
 *************************************************************************
*/
int crypted_session_envelope_size_hint(voidF server_certificate);

/* 11b:
 **************************************************************************
 Input:
      u_int32 Producer ID of application.
	  voidF   pointer to server_certificate.
	  voidF   pointer to envelope buffer (assumed large enough, see 11a);

 Output:
 pointer to crypted session (the handle could NULL if
 the certificate is incorrect, or other errors (e.g., not enough system
 memory etc).


 **************************************************************************  
*/

crypt_session * crypted_session_establish(u_int32 producer_id, 
								  voidF server_certificate,
								  voidF envelope_buffer);

/* 12:
   *************************************************************************
   Input:
      pointer to a crypted session structure under which this
	  stream is being opened.
	  encryption mode (BLOCK or CHAIN)
	  direction (IN or OUT)
	  voidF pointer to chain vector (for CHAIN MODE), NULL otherwise.

   Output:
      pointer to crypted stream.
	  NULL pointer on error.
*/

crypt_stream * crypted_stream_open(crypt_session *session_ptr, 
									 crypt_mode_t mode,
									 crypt_direction_t direction, 
									 voidF ivec);

/* 13:
   *************************************************************************
   Input:
      crypted stream pointer.
	  voidF pointer to data to be encrypted
	  size of data to be encrypted, which MUST be multiple of the block size
	  of the cipher.
   Output:
       SUCCESS, if the data gets in-place encrypted.
	   FAILURE, if stream handle is incorrect, direction of stream is not
	   OUT or size of data is not a multiple of block size.
   *************************************************************************
*/

int crypted_stream_encrypt(crypt_stream *stream_ptr, 
								voidF data, size_t length);


/* 14:
   *************************************************************************
   Input:
      crypted stream pointer.
	  voidF pointer to data to be decrypted
	  size of data to be decrypted, MUST be multiple of block size of
	  cipher.
   Output:
       SUCCESS, if the data gets in-place decrypted.
	   FAILURE, if stream handle is incorrect, direction of stream is not
	   IN or size of data is nota multiple of block size.
   *************************************************************************
*/

int  crypted_stream_decrypt(crypt_stream *stream_ptr, 
	  						voidF data, size_t length);


/* 15:
 ************************************************************************* 
   This function is called when the stream is being closed, the
   api implementation should free up memory used for it.
   Input:
         crypted stream ptr
   Output:
 *************************************************************************
*/
void crypted_stream_close(crypt_stream *stream_ptr);

/* 16:
 ************************************************************************* 
 
 This function is called when the secure session is being closed, the
 api implementation should free up memory used for it.
 
 Input:
        crypted  session pointer
 Output:
 *************************************************************************
*/
void crypted_session_close(crypt_session *session_ptr);


/* 17
 ************************************************************************* 
 
 This function is called once for each of the currently open secure streams
 called when a secure session is being closed. The API implementation
 should check whether the stream belongs to the session being closed
 and somehow invalidate it so that any encrypt decrypt operations are
 no longer possible on it.
 
 Input:
        crypted  session pointer (of session being closed)
		crypted  stream pointer	 (of stream to be checked against the
		                          session being closed)
 Output:
 *************************************************************************
*/

void check_and_invalidate_stream(crypt_session * session_being_closed_ptr, 
								 crypt_stream *stream_to_check_ptr);


/* 
   The next function intializes the crypto api implementation,
   this must be called in the BOX INITIALIZATION and is implemented
   by the API implementation
   
*/

void crypto_init(void);



/*
  ************************************************************************* 
   The following set of functions to be implementated by the API
   implementation have are related to key/authorization
   storage and management
  ************************************************************************* 
*/

u_int32 get_box_authorization_flags(void);
int get_box_key_state(void);
int delete_box_keys(void);
int store_external_new_box_keys(voidF p, voidF q, voidF e);
int update_opentv_box_authorization(u_int32 flags_affected_mask,
									u_int32 value);





typedef unsigned long o_pop_up_attr;

/* The following o_pop_up_attr are defined */
#define OSD_STATE_PRESERVED		1
#define UIMS_STATE_PRESERVED		2
#define RESOURCE_STATE_PRESERVED	4
#define LINKED_MODULES_PRESERVED	8
#define MESSAGE_QUEUE_PRESERVED	        16
#define PRIVATE_DL_MODULE_LIST          32
#define O_KEY_MASK_PRESERVED		64
#define ALL_STATES_PRESERVED		0x0FFFFFFF


extern int popup_begin(void);
extern void popup_end(void);
extern bool o_app_pop_up(charF name, o_pop_up_attr att, int argc, char **argv);
extern bool o_application_run(charF name, int argc, char **argv);
extern bool o_app_is_pop_up( void );

typedef struct {
	int (*popup_phone_authorization)(charF phonename);
	int (*popup_file_authorization)(charF filename, int status);
	int (*popup_sign)(sign_popup_parametersP);
	void (*popup_who)(o_whoF, o_who_status);
} popup_ftable;

extern void popup_register(const popup_ftable * table);

typedef void (*popup_async_func)(void);
extern void popup_async(popup_async_func);



typedef u_int32		ot_uid;

/* group id from 0 to 8 are reserved */

#define	ILLEGAL_ID					0	/* illegal group/user 0:* or *:0 */

#define	SUPER_GROUP_ID				1	/* super group is 1:* - except 1:0 */
#define	SYSTEM_USER_ID				1	/* system is 1:1 */
#define MANUFACTURER_ID				3	/* manufacturer group is 3:* */

#define	UNDEFINED_DATE				0xffffffff

typedef struct
{
	charF	prod_name, appl_name;
	ot_uid	prodid, applid;
	date_t	expiration_date; 
	u_int32	authorization_flags;
	size_t	file_limits;
	size_t	file_usage;
} secure_attb;

/* authorization flags  */

#define	BROADCAST_DOWNLOAD			0x00000001		/* satellite download */
#define	LOCAL_DOWNLOAD				0x00000002		/* PC-local download */
#define	REMOTE_DOWNLOAD				0x00000004		/* Modem download */

#define	ALL_DOWNLOAD				0x00000007		/* all the above */

#define	BROADCAST_CONTROL			0x00000008		/* sel track in cur prog */

#define	BROADCAST_CONNECTION		0x00000010		/* sel satellite program */
#define	LOCAL_CONNECTION			0x00000020		/* sel PC-local progrm */
#define	REMOTE_CONNECTION			0x00000040		/* sel Modem program */

#define	ALL_CONNECTION				0x00000070		/* all the above */

#define	EXTERNAL_DEVICES_CONTROL	0x00000080		/* VCR/TV ir blaster */

#define	ALLOW_UNCHECKED_MODULES		0x00000100		/* download non signed */
#define ALLOW_APPLICATION_STORAGE	0x00000200		/* store applications in flash */

#define	SIGNATURE_GRANTED			0x00001000		/* user signature */
#define	USER_AUTHORIZATION			0x00002000		/* user authorization */

#define	DEBUG_AUTHORIZATION			0x00004000		/* user debug */

#define DEFAULT_SETTING				0x00008000		/* change default settings */

#define	MANUFACTURER_RESERVED		        0x0f000000		/* manufacturer reserved */

#define	NETWORK_RESERVED			0xf0000000		/* network reserved */
#define NETWORK_CHANNEL_UP_DOWN			0x10000000 /* this is SKY specific (CR102)
                                                            which allows app with this flag
                                                            to receive channel up/down keys.*/
#define	NETWORK_CA_Related			0x20000000		/* indicates if an application handle CA related messages */
#define NETWORK_MS_ENABLED                      0x40000000     /* indicates an application can handle mass storage keys */

#define NETWORK_NOTIFY_ALLOW		       0x80000000 	/* this is SKY specific flag indicating applications with 
														this flag can receive broadcast notifications*/


#define SVL_CREATE				0x00000400	/* creating a service list */
#define SVL_USE				0x00000800	/* using a service list */
#define DONT_CLEAN_APPLICATION_MEMORY_ON_EXIT	0x00010000 /* application doesn't care about its memory not being cleaned */
#define DONT_CLEAN_OSD_MEMORY_ON_EXIT	0x00020000 /* application doesn't care about its OSD memory being cleaned */

#define	NO_FILE_LIMITS				0xffffffff

extern	bool	security_does_user_authorize_that_phone( charF phone_number );

extern	void	security_get_attrb( secure_attb *attributes );

extern int32	security_set_app_priv_mask( u_int32 app_id, u_int32 prod_id,
					u_int32 privilege_mask);



typedef u_int32 section_id;

typedef struct _section_header {
	section_id	big_endian_id;					/* id of the section */
	u_int32		big_endian_size;	/* size of the section including section header */
} section_header;

farptr_define(section_header)




/*
//	The 'function_descriptor' describe one OpenTV function.
// It gives its address and a pointer to parameters descriptor.
*/

#ifndef __st9__ /* That is any normal processor */

typedef struct {
	O_STACK_INT (*name)(void);
	const char * params;
	} function_descriptor;

#define FUNCTION_DESCRIPTOR_MAKE(_return_type, _name, _params)	\
	extern O_STACK_INT _name(void);									\
	static  const function_descriptor _name##_desc =			\
		{ _name													\
		, _return_type _params									\
		};

#else	/* on the ST9 processor, use banks... */

typedef struct _system_function_desc {
	O_STACK_INT (*name)();
	const char * params;

    const unsigned char bank; /* we're talking program bank here, not data bank */
	} function_descriptor;

#define FUNCTION_DESCRIPTOR_MAKE(_return_type, _name, _params)	\
	extern O_STACK_INT _name(void);									\
	EXTERN_IN_BANK(_name);										\
	static const function_descriptor _name##_desc =					\
		{ _name													\
		, _return_type _params									\
		, BANK_OF(_name)										\
		};
		
#endif /* __st9__ */
#define FUNCTION_POINTER_MAKE(_name) &_name##_desc,



#define FUNCTION_TABLE_SET(_t)						\
{													\
extern function_descriptor * _t##_function_table[];	\
function_table_set(_t##_number, _t##_function_table);\
}

#define FUNCTION_TABLE_RESET(_t) function_table_reset(_t##_number)

extern void function_table_set(unsigned int table_number, function_descriptor ** table);
extern void function_table_reset(unsigned int table_number);

/* ---------------------------------------------------------------------------
//               How to call back OCOD function from native.
// -------------------------------------------------------------------------*/

extern void ncall_2(int function_number, O_STACK_INT p1, O_STACK_INT p2);

/* ---------------------------------------------------------------------------
//               Dynamic link of OCOD libraries
// -------------------------------------------------------------------------*/

extern int dl_link_code_module(section_headerF module);
extern int dl_unlink_code_module(section_headerF module);

/*
// The LINK_CODE & UNLINK_CODE are there to help attaching
// and detaching OCOD romed modules from native code. 
// these macros also take care of the bank business...
*/

#define LINK_CODE(_code_)	STMT(							\
	extern char _code_[];									\
	EXTERN_IN_BANK(_code_);									\
	(void) dl_link_code_module							\
					( F_make(section_header,BANK_OF(_code_)	\
					, (section_header *)_code_)				\
					);										\
	)
	
#define UNLINK_CODE(_code_)	STMT(							\
	extern char _code_[];									\
	EXTERN_IN_BANK(_code_);									\
	(void) dl_unlink_code_module							\
				( F_make(section_header,BANK_OF(_code_)		\
				, (section_header *)_code_)					\
				);											\
	)


/*
	test if an appliction is currently running
*/
#ifdef CA_EX_HANDLER
extern	bool	o_interp_running(void);
#endif


/*
 * --------------------------------------------------------------------------
 *                              Module download
 * --------------------------------------------------------------------------
 */ 


/*
 * --------------------------------------------------------------------------
 *			message types for class OPTV_MODULE_CLASS
 * --------------------------------------------------------------------------
 */

typedef	enum
{
	OPTV_MODULE_SVC_DOWN		= 0,	/* service is no longer available */
	OPTV_MODULE_SVC_UP			= 1,	/* service is connected and ready */
	OPTV_MODULE_LOADED			= 2,	/* module successfully loaded */

	OPTV_PRELOAD_DONE			= 4,	/* last module success. pre-loaded */
	OPTV_MODULE_PRELOAD_FAILED	= 5,	/* pre-load cannot recover. Abort */
	
	OPTV_MODULE_SVC_RESTART		= 7,	/* svc abort, restart with new dir */

	OPTV_DOWNLOAD_FAILED		= 8,	/* load failed due to bad version */
	OPTV_MODULE_BAD_CRC			= 9,	/* load failed due to bad CRC */
	OPTV_POSTLOAD_FAILED		= 10,	/* load failed during post processing */
	OPTV_SECURITY_REJECT		= 11,	/* security checking failed */
	OPTV_LACK_OF_RESOURCES		= 12,	/* ran out of system resources */
	OPTV_MODULE_SVC_BUSY		= 13,	/* module is already downloading */
	OPTV_DOWNLOAD_ABORTED		= 14,	/* module download aborted */
	OPTV_NO_SUCH_DOWNLOAD		= 15,	/* request to stop a unknown download */
	OPTV_DIRECTORY_MODULE_NOTIFIED = 16, /* used by CT to tell watcher to do nothing (BSkyB specific) */
	OPTV_MODULE_NEED_BUFFER		= 17,	/* request needs a buffer for the module */
	OPTV_MODULE_CAROUSEL_OPEN	= 18,	/* carousel opened (directory received) */
	OPTV_MODULE_CLEANUP_DONE	= 19,	/* clean-up (all carousel closed) */
	OPTV_MODULE_CAROUSEL_UPDATED = 20,	/* the carousel has changed */
	OPTV_MODULE_CAROUSEL_CLOSED	= 21,	/* Carousel is now closed */
	OPTV_MODULE_NO_SUCH_CAROUSEL = 22	/* Carousel is not found */

} optv_module_type;

/*
 * ---------------------------------------------------------------------------
 *				    predefined identifiers
 * ---------------------------------------------------------------------------
 */

#define	MODULE_DIRECTORY_ID				0

#define	ANY_MODULE_HANDLE				0xffffffff
#define	ANY_MODULE_VERSION				0xffffffff

#define	ILLEGAL_MODULE_HANDLE			0

#define AUTHORIZATION_ANY_APPLICATION (-1)
#define AUTHORIZATION_ANY_PRODUCER    (-1)
#define	CERTIFICATE_SIGNATURE_LENGTH	64

#define	MODULE_NAME_LENGTH				31
#define	MODULE_CRC_LENGTH				2

#define	NULL_MODULE_FLAGS				0
#define	DIRECTORY_MODULE_ENTRY			0

#define	GET_MODULE_HANDLE( _pg, _me )	( ( ( (module_handle_t)_pg ) << 16 ) | ( _me ) )
#define	GET_PROGRAM_FROM_HANDLE( _h )	( ( _h ) >> 16 )
#define	GET_ENTRY_FROM_HANDLE( _h )	( ( _h ) & 0xffff )
#define GET_CAROUSEL_FROM_HANDLE(X) ((X >> 16) & 0x0000ffff)

#define	message_module_handle		info.l[0]
#define	message_module_load		info.l[1]
#define	INFO_MODULE_HANDLE		info.l[0]
#define	INFO_MODULE_LOAD		info.vfp[1]
#define ct_producer_id                  info.l[0]
#define ct_application_id               info.l[1]

/*
 * ---------------------------------------------------------------------------
 *				structure definition
 * ---------------------------------------------------------------------------
 */

typedef	u_int32						module_handle_t;
typedef u_int32						module_version_t;
typedef u_int32						module_size_t;

typedef hash_handle	carousel_handle;

typedef u_int32 	application_id_t;
typedef u_int32 	producer_id_t;

typedef struct  carousel_id_t {
	producer_id_t		producer;
	application_id_t	application;
} carousel_id_t;

typedef struct _module_load_info_t
{
	module_handle_t		handle;		/* must be filled by caller */
	module_version_t	version;	/* filled by caller, changed by loader */
	voidF				data;		/* initialized by caller */
	module_size_t		size;		/* actual size, returned by loader */

} module_load_info_t;

farptr_define( module_load_info_t )

typedef	struct _authorization
{
	u_int8			accessed_application	[4];
	u_int8			authorized_producer		[4];
	u_int8			authorized_application	[4];
} authorization_t;

typedef	struct _credential
{
	u_int8			credential_end     [2];
	u_int8			certificate_offset [2];
	u_int8			expiration         [4];
	u_int8			credential_flags   [4];
	u_int8			authorization_count[4];
	authorization_t	authorizations[1];

} credential_t;

typedef int (*client_notify_fct)( optv_message* msg);

struct _client_entry;

/*
 * ---------------------------------------------------------------------------
 *				function definition
 * ---------------------------------------------------------------------------
 */

extern struct _client_entry* module_client_add ( client_notify_fct	func,
                                                 carousel_id_t		requestor);

extern u_int32 module_credential_register(const void *credential);

extern u_int32 module_credential_register_persistent(const void *credential);

extern void module_credential_unregister(u_int32 cred_handle);

extern module_handle_t module_get_handle( carousel_handle carousel, 
                                   char*           module_name );

extern u_int32 module_get_name_size( module_handle_t module_entry );

extern bool    module_get_name( char*           module_name,
                                module_handle_t module_entry );

extern u_int32 module_get_requirement( module_handle_t module_entry );

extern u_int32 module_get_size( module_handle_t module_entry );

extern u_int32 module_get_flags( module_handle_t module_entry );

extern voidF module_alloc( module_handle_t module_entry );

extern bool module_free( module_handle_t module_entry, 
                         voidF           module_data );

extern bool module_load( module_load_info_tF desc, 
                         struct _client_entry* client);

extern bool module_request ( carousel_handle 	carousel,
                             module_load_info_t* 	desc);

extern bool module_request_partial ( carousel_handle 	carousel,
                                     module_load_info_t* 	desc,
                                     size_t			offset);

extern bool module_stop_load( module_load_info_tF desc );

extern bool module_request_buffer( module_load_info_tF 	request,
                                   void*               	buffer,
                                   size_t                      size);

extern carousel_handle module_carousel_open( carousel_id_t*             carousel,
                                             struct _client_entry*      client);

extern bool module_carousel_close( carousel_handle              carousel ,
                                   struct _client_entry*        client);

extern u_int32 module_directory_identifier ( carousel_handle carousel);

extern u_int32 module_directory_requirement( carousel_handle carousel);

extern u_int32 module_directory_nb_module  ( carousel_handle carousel);

extern u_int32 module_directory_producer   ( carousel_handle carousel);

extern u_int32 module_directory_application_authorization( carousel_handle carousel);

extern u_int32 module_carousel_get_uid(hash_handle handle);

extern u_int32 module_carousel_get_source(hash_handle handle);



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/

/* Relies on the fact that genericx.h includes stddef.h */

/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes the list of  
       1) function prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported from opentv library. They can be
   used/referenced when implementing box-specific
       1) drivers 
       2) high-level applications like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */

/* 
 *  Part 2.2. exported to control task etc.:
 */
 /* Here both the parts 2.1 and 2.2 are the same */


/*  The ANSI Interface */

char *	o_strcat(char *str_a, const char *str_b);
char *	o_strncat(char *str_a, const char *str_b, size_t len);
char *	o_strcpy(char *str_a, const char *str_b);
char *	o_strncpy(char *str_a, const char *str_b, size_t len);
char *	o_strstr(const char *str_a, const char *match);
/*mhib 01/17/01 PR2007775*/
char	* o_strtok(char *str_a, const char *str_delimiter);
/*mhie*/
char *	o_strchr(const char *str_a, int match_ch);
char *	o_strrchr(const char *str_a, int match_ch);
size_t	o_strlen(const char *str_a);
int		o_strcmp(const char *str_a, const char *str_b);
int		o_strncmp(const char *str_a, const char *str_b, size_t len);

/* Extensions to ANSI- Interface */

char *	o_strlwr(char *str_a);
char *	o_strup(char *str_a);
size_t	o_strcspn(const char *str_a, const char *str_b);
char *	o_strpbrk(const char *str_a, const char *str_b);
size_t	o_strspn (const char *str_a, const char *str_b);
/*mhib 01/29/01 PR2007910*/
char* o_strtok_r (char *string, const char	*delimiter, char**	lasts);
/*mhie*/
/* 
 *  Part 2.3. exported to box init routine: 
 */

/* This part is blank. No init functions to be 
   exported. 
*/

/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/

/* No functions to be implemented in the drivers */



	/* control task / application manager public interface */

#define	IN_UNKNOWN_APP				(0)
#define	IN_EXTERNAL_APP				(-1)
#define	IN_RESIDENT_APP				(-2)
#define IN_REQUESTED_APP                        (-3)
#define APP_NOT_FOUND                           (-4)

/* range of token number for application stored in flash: */
#define IN_FLASH_APP_MAX_TOKEN                  (-10)
#define IN_FLASH_APP_MIN_TOKEN                  (-40)

	/* functions provided by appman */

/* Station control and inquire */

/* Command Tag Definition */

#define	C_PROGRAM_OFF			4	/* state is 0, program is 4 */
#define C_PROGRAM_ON			5	/* off is 0, on is 1 */
#define C_PROGRAM_INQUIRE		6	/* inquire is 2 */
#define C_PROGRAM_ERROR			7	/* error is 3 */

#define C_STREAM_OFF			8	/* state is 0, stream is 8 */
#define C_STREAM_ON				9
#define C_STREAM_INQUIRE		10
#define C_STREAM_ERROR			11

#define C_PIPE                          12

/**
 *  C_RECORD, C_SPEED, and C_OFFSET are part of C_UTIL
 *  these values are masked with C_UTIL_MASK to get the
 *  correct value.
 *	tag & C_UTIL_MASK
 */
#define C_RECORD                        32
#define C_SPEED                         33
#define C_OFFSET                        34

#define C_PROGRAM_GOAL_OFF		20	/* goal is 16, program is 4 */
#define C_PROGRAM_GOAL_ON		21
#define C_PROGRAM_GOAL_INQUIRE	22
#define C_PROGRAM_GOAL_ERROR	23

#define C_STREAM_GOAL_OFF		24	/* goal is 16, stream is 8 */
#define C_STREAM_GOAL_ON		25
#define C_STREAM_GOAL_INQUIRE	26
#define C_STREAM_GOAL_ERROR		27

#define	C_END					0

/* Stream Command Type definition */

#define	O_VIDEO				'V'
#define	O_AUDIO				'A'
#define	O_OPENTV			'O'
#define	O_SUBTITLE			'S'
#define	O_TELETEXT			'T'
#define	O_DATA				'D'
#define	O_NULL				' '

/*
	BEWARE !

	tracks are now identified by tags coded on 4 bytes and corresponding
	to whatever the stream checking function has returned. This is mainly
	intended for language descriptors according to the ISO format.

	Note that for compatibility we have kept tag 0 as default track, and tag
	0xffffffff is considered as illegal (and can be used with station_status).
*/

#define DEFAULT_TRACK			0x00000000
#define ILLEGAL_TAG				0xffffffff

#define TAG_2_BYTE(_idx, _tag)  ((unsigned char)(_tag >> (32 - (_idx * 8))))

#define TAG_2_1ST_BYTE(_tag)    (TAG_2_BYTE(1, _tag))
#define TAG_2_2ND_BYTE(_tag)    (TAG_2_BYTE(2, _tag))
#define TAG_2_3RD_BYTE(_tag)    (TAG_2_BYTE(3, _tag))
#define TAG_2_4TH_BYTE(_tag)    (TAG_2_BYTE(4, _tag))

#define	MAX_CTL_LIST_LEN		512

#define	OPTV_STATION_CONTROL		18
#define	OPTV_STATION_STATUS		19

#define OPTV_STATION_RECORD			100
#define OPTV_STATION_PROGRAM_SPEED		101
#define OPTV_STATION_PROGRAM_POSITION		102
#define OPTV_STATION_PROGRAM_EOF		103

extern void o_station_control( u_int8 *ap );
extern void o_station_status( u_int8 *ip );

/*
	Notifications are done through MSG_CLASS_CONTROL messages.

	class : MSG_CLASS_CONTROL
	type  : MSG_TYPE_STATION_CONTROL | MSG_TYPE_STATION_STATUS
	cond  : C_PROGRAM_ON | C_PROGRAM_OFF | C_PROGRAM_ERROR
			C_STREAM_ON | C_STREAM_OFF | C_STREAM_ERROR |
			C_PROGRAM_GOAL_ON | C_PROGRAM_GOAL_OFF | C_PROGRAM_GOAL_ERROR |
			C_STREAM_GOAL_ON  | C_STREAM_GOAL_OFF | C_STREAM_GOAL_ERROR

	union of 
		stream
			type   : O_VIDEO | O_AUDIO | O_OPENTV | O_SUBTITLE | O_TELETEXT
			handle : AV stream handle [ 0 - 65535 ] or 0.
			track  : stream tag [ 0 for default - 4294967295 ]

		program
			type   : 0
			handle : [ 1 - 65535 ]
			reason : [ 0 - 4294967295 ]

		pipe
			cond   : o_pipe_notify_action_t (pipelinex.h)
			handle : [ 1 - 65535 ]
*/

#define	message_control_type		info.c[0]
#define	message_control_cond		info.c[1]

#define	message_control_handle		info.s[1]
#define	message_control_track		info.l[1]
#define message_control_reason		info.l[1]

#define message_record_handle           info.s[1]
#define message_record_condition        info.c[0]
#define message_record_stream           info.c[1]
#define message_record_xtra_status      info.l[1]

/* application management */

extern void		app_maximize( void );

extern bool		app_is_ready( void );
extern short	app_current( void );

extern void		app_run( int app_number );

/*
	the argument 'why' indicates the reason to stop.
	The OpenTV application manager may ask an application to stop
	for the following reasons :

#define	NEW_APPLICATION				1
#define	BATCH_SCHEDULED				2

	A control task may give the following reasons :
*/

#define	USER_REQUEST				3
#define	SYSTEM_REQUEST				4

extern void		app_stop( int why );

extern void 	app_watch_enable( program_h program, int track );
extern void 	app_watch_disable( program_h program, int track  );

#define	OPTV_WATCH_ERROR			20

/*
	ctl_post_message is called to send a message to control task.
	At boot time synchronization can be achieve by sending a message
	of class OPTV_CONTROL_CLASS, type OPTV_PROCESS_STARTED.
	(control task waits for all declared processes to send that
	message. See ctl_decoder_init_2().
*/

#define	OPTV_PROCESS_STARTED	0	/* a new process has just started */

extern int		ctl_post_message( const optv_message *msg );

extern int		app_post_message( const optv_message *msg );
extern int		app_post_priority_message( const optv_message *msg );
extern int		app_post_message_notify( const optv_message *msg, 
										message_hook_fct action );

extern void 	control_task_main( void );

	/* functions provider by decoder libraries */

#define	APPLICATION_MINIMIZED		0
#define	APPLICATION_MAXIMIZED		1

extern void		am_message_notify( optv_message * ev );
extern void		am_ready_notify( short next_app_number );
extern void		am_rejected_stop_notify( void );
extern void		am_status_notify( int status );

extern voidF	am_init_notify( int app_number, int *argc, char **argv, 
                                secure_attb *attr, bool is_popup );
extern void		am_exit_notify( int app_number, bool is_popup );

/* new structure added for am_storing request */
typedef struct _flash_appl_info {
    u_int32 producer_id;
    u_int32 application_id;
    u_int32 application_version;
} flash_appl_info;

extern int builtin_application_name_search(charF name);
extern bool am_security_check(int new_app_token, secure_attb *current_app_sec_att,
                       secure_attb *next_app_sec_att);
extern void am_shutdown_notify(int condition);
extern bool am_storing_request(flash_appl_info *new_info, flash_appl_info *old_info);

extern void		ctl_decoder_init_1( optv_config *conf );	/* hardware init */
extern int		ctl_decoder_init_2( void );		/* non opentv processes fork */
extern void		ctl_decoder_init_3( void );		/* non opentv extra init */

/*
 *  These messages are sent by Interpreter task to Control task
 *  in response to File System clean up message.
 */
#define OPTV_FILESYS_CLEANUP_DONE   14  	/*  Tell the control task that file system
                                            	garbage collection was successful. */
#define OPTV_FILESYS_CLEANUP_ERROR  15  	/*  Tell the control task that file system
                                            	garbage collection was not successful. */

/* Notification about flash completion status after a call to bgload_start_completion: */
#define OPTV_COMPLETION_STARTING 24
#define OPTV_NO_COMPLETION_NEEDED 25
#define OPTV_COMPLETION_ERROR 26

/* The OPTV_RQST_REBOOT msg tell when to reboot : */
#define OPTV_RQST_REBOOT 27
#define message_reboot_when		info.c[0]
#define REBOOT_NOW                      0
#define REBOOT_IN_STANDBY               1
#define REBOOT_WHEN_LEAVING_STANDBY     2

/* Messages for startup app */
#define OPTV_STARTUP 32
#define SUA_STATUS              info.l[0]
typedef enum {
        SUA_FAILURE = 0,
        SUA_SUCCESS = 1,
        SUA_SUCCESS_BUT_REBOOT = 2
} o_sua_status;

#define OPTV_STANDBY_STATUS  33 /* used by SKY specific EPG to inform CT of standby status */
#define message_standby_status info.l[0]

/* Global variable specifying whether interpreter has started */
extern bool Interp_start;

/* Build date/time stamp */
extern const char *Opentv_pkgs_build_date;

/*
 * Added for PR#2009863 Fix.
 */
extern bool o_am_I_in_intp_thread(void);

/* CA status constants */
#define CLEAR_AND_RUNNING 0
#define SCRAMBLED_AND_RUNNING 1
#define CLEAR_AND_NOT_RUNNING 2
#define SCRAMBLED_AND_NOT_RUNNING 3
#define C_C_STREAM_RUNNING 40
#define C_S_STREAM_RUNNING 41
#define C_C_STREAM_WAITING 42
#define C_S_STREAM_WAITING 43

/*----------------------------------------------------------------------+
|    o_get_external_app_ids: this fcn retrieves prod_id and app_id of
|		the dir module most recently received in stream. Best place to call
|		is in am_ready_notify to identity ext app's ID's right before launch.
+-----------------------------------------------------------------------+
|    INPUT: my_prod_id: to be filled with prod_id
|    		my_app_id: to be filled with app_id
+----------------------------------------------------------------------*/
extern void o_get_external_app_ids (u_int32* my_prod_id,
                                    u_int32* my_app_id);



#define		OTV_PATH_SEPARATOR					'/'

/* OTV_MAX_FILE_NAME_LENGTH must be exactly PROD_NAME_LENGTH - 1 */
#define		OTV_MAX_FILE_NAME_LENGTH			15

/* Maximum number of native processes that can access file system at a time. */
#define     MAX_FS_PROCESS                      5

/* 
 * This are the values of the 'wanna' parameter in the file
 *	authorize popup function.
 */
#define	OTV_ACCESS_DENIED						0
#define	OTV_ACCESS_GRANTED						1
#define	OTV_ACCESS_ONLY_CRYPTED					2

/*
 *	OpenTV file address
 */

#ifdef	FULL_RANGE

typedef struct 
{
	unsigned short	f_sys;
	unsigned int	f_node;
} ot_fnode;

#define		FSYS( _fn )				((_fn).f_sys)
#define		NODE( _fn )				((_fn).f_node)

#define		SET_FSYS( _fn, _fs )	(_fn).f_sys = (_fs)
#define		SET_NODE( _fn, _nd )	(_fn).f_node = (unsigned int)(_nd)

#define		MAKE_FILE_NODE( _fn, _fs, _nd )	\
				SET_DISK(_fn,_fs), SET_NODE(_fn,_nd)

#else	/* ! FULL_RANGE */

#ifndef	NODE12

/*
	split 32 bits into 8 bits file system, (which limits the range to 255
	file systems), and 24 bits file node (which limits to about 16 Million 
	files per file system) - I do not believe that this constitute an 
	unreasonable limitation
*/

typedef u_int32 ot_fnode;

#define		FSYS( _fn )				((_fn) >> 24)
#define		NODE( _fn )				((_fn) & 0x00ffffff)

#define		SET_FSYS( _fn, _fs )	(_fn) = (NODE( _fn ) | ( (_fs) << 24 ))
#define		SET_NODE( _fn, _nd )	(_fn) = (((_fn) & 0xff000000) |	\
											 NODE((unsigned int)(_nd)))

#define		MAKE_FILE_NODE( _fn, _fs, _nd )	\
				(_fn) = (((_fs) << 24) | NODE((unsigned int)(_nd)))

#else	/* NODE12 */

/*
	split 16 bits into 4 bits file system, (which limits the range to 16 file
	systems), and 12 bits file node (which limits to 4096 files per file 
	system).
*/

typedef u_int16 ot_fnode;

#define		FSYS( _fn )				((_fn) >> 12)
#define		NODE( _fn )				((_fn) & 0x0fff)

#define		SET_FSYS( _fn, _fs )	(_fn) = (NODE( _fn ) | ( (_fs) << 12 ))
#define		SET_NODE( _fn, _nd )	(_fn) = (((_fn) & 0xf000) |	\
											 NODE((unsigned int)(_nd)))

#define		MAKE_FILE_NODE( _fn, _fs, _nd )	\
				(_fn) = (((_fs) << 12) | NODE((unsigned int)(_dn)))

#endif	/* NODE12 */

#endif	/* ! FULL_RANGE */

#define		ILLEGAL_NODE	0

#define		IS_VALID_NODE( _fn )	(ILLEGAL_NODE != NODE( _fn ))

#define		MAKE_ILLEGAL_NODE( _nn, _fn )	\
				MAKE_FILE_NODE( _nn, FSYS( _fn ), ILLEGAL_NODE )

#define		ARE_FILE_EQUAL( _f1, _f2 )		\
				( ( FSYS(_f1) == FSYS(_f2) ) && ( NODE(_f1) == NODE(_f2) ) )

typedef u_int16	ot_mode;

typedef
struct
  {
    ot_uid   owner_id;
    ot_uid   group_id;
    date_t   creation_date;
    date_t   last_modified;
    date_t   expiration_date;
    ot_mode  permissions;
  }
ot_file_attr;

/*
 *	permissions field.
 */
#define	PERMISSION_MASK		0x0fff
#define	DIRECTORY_FLAG		0x8000
#define  STREAM_FLAG            0x4000

/*
        Codes used in the functions:
	- file_sys_info
        - o_file_sys_get_info
        - O_file_sys_get_info (in app_ocod/o_file2.h, be careful with compatibility!)
*/

enum file_sys_info
{
    FILE_SYSTEM_NAME = 1,
    PHYSICAL_DISK_NAME,
    FILE_SYSTEM_TOTAL_STORAGE,
    FILE_SYSTEM_FREE_STORAGE,
    FILE_SYSTEM_MINIMAL_GARBAGE_AMOUNT,
    FILE_SYSTEM_MAXIMAL_GARBAGE_AMOUNT,
    FILE_ALLOCATION_MODE,
    FILE_MINI_ALLOC_SIZE,
    DISK_TYPE,
    DISK_ACCESS_TYPE,
    DISK_STORAGE_TYPE,
    FILE_SYSTEM_TYPE,
    FILE_SYSTEM_TOTAL_STORAGE_64,
    FILE_SYSTEM_FREE_STORAGE_64,
	FILE_SYSTEM_BYTES_REMAINING
  };

enum file_allocation_mode
{
	VARIABLE_LENGTH = 0, FIXED_LENGTH
} ;

/******(sp)
enum
file_system_type
  {
    REGULAR_FILE_SYSTEM,
    STREAM_FILE_SYSTEM,
    REGULAR_N_STREAM_FILE_SYSTEM
  };
(sp)******/

enum
file_system_type
  {
    REGULAR_FILE_SYSTEM = 1,
    STREAM_FILE_SYSTEM = 2,
    REGULAR_N_STREAM_FILE_SYSTEM = REGULAR_FILE_SYSTEM | STREAM_FILE_SYSTEM
  };

enum disk_type
{
        RAM = 0, EEPROM, FLASH, MAGNETIC, ROM, CD_ROM
} ;

enum disk_access_type
{
	HEAP = 0, SECTOR
} ;

enum disk_storage_type
{
        VOLATILE = 0, BACKUP, PERMANENT, READ_ONLY
} ;

/* 'level' for:
   - file_sys_garbage_collect
   - o_file_sys_recycle_garbage
   - O_file_sys_recycle_garbage
*/
#define GC_MINIMAL 0
#define GC_MAXIMAL 1


/*
	File System table structure :
*/

typedef struct
{
    size_t    (*file_sys_info)( ot_fnode file, enum file_sys_info code,
					       size_t length,
					       void *buffer );
    void      *private_data;
    ot_fnode  (*directory_get_parent)(ot_fnode dir_node);
    size_t    (*directory_get_size)(ot_fnode dir_node);
    ssize_t   (*directory_alloc_entry)(ot_fnode dir_node);
    size_t    (*directory_free_entry)(ot_fnode dir_node, size_t entry_number);
    ot_fnode  (*directory_read_entry)( ot_fnode dir_node, size_t entry_number,
							  charF name );
    int       (*directory_write_entry)( ot_fnode dir_node, size_t entry_number,
							   charF name,
							   ot_fnode file_node );
    ot_fnode  (*file_alloc_attr)(ot_fnode relative);
    void      (*file_free_attr)(ot_fnode file_node);
    int       (*file_read_attr)(ot_fnode file_node, ot_file_attr *attr);
    int       (*file_write_attr)(ot_fnode file_node, ot_file_attr *attr);
    int       (*file_get_data_length)(ot_fnode address, u_int64* data_length);
    int       (*file_set_data_length)(ot_fnode address, u_int64* data_length);
    size_t    (*file_read_data)(ot_fnode address, u_int64* offset,
						  size_t length,
						  voidF buffer);
    size_t    (*file_write_data)(ot_fnode address, u_int64* offset,
						   size_t length,
						   voidF buffer);
    int       (*file_sys_garbage_collect)(void *private_data, int level);
    int       (*file_get_duration)(ot_fnode address);
    void      (*file_sync_data)(ot_fnode address);
    int       (*file_chop)(ot_fnode address, int offset, int seek);
    int       (*file_chop_and_save)(ot_fnode address, int offset, int seek, ot_fnode new_node);
    ot_fnode  mount_point;

} file_sys;

extern	file_sys		*File_systems;

/* ------------------ POSIX style directory interface ------------------ */

/* the following structure is known at the external interface */

typedef struct  _ot_dirent
{
	u_int32			d_off;						/* ocode for ot_off */
	unsigned short	d_reclen;					/* that's Posix */
	char			d_name[ OTV_MAX_FILE_NAME_LENGTH + 1 ];
} ot_dirent;

farptr_define( ot_dirent )

/* the following structure is NOT known at the external interface */
typedef struct _ot_dir	ot_dir;

farptr_define( ot_dir )

typedef	int		ot_fh;
typedef ssize_t ot_off;

typedef struct
  {
    ot_uid   owner_id;
    ot_uid   group_id;
    date_t   expiration_date;
    date_t   creation_date;
    date_t   last_modified;
    u_int64  file_length;
    u_int32  permissions;  /* ot_mode for ocode. */
  }
ot_stat_64;

typedef struct
{
	ot_uid		owner_id, group_id;
	date_t		expiration_date, creation_date, last_modified;
	u_int32		file_length;						/* size_t for ocode */
	u_int32		permissions;						/* ot_mode for ocode */
} ot_stat;

farptr_define( ot_stat )


					/* file opening flags */

#define	OTV_O_RDONLY	0		/* Open for reading only. */
#define	OTV_O_WRONLY	1		/* Open for writing only. */
#define	OTV_O_RDWR		2		/* Open for reading and writing. */

#define OTV_O_APPEND	8		/* Appends when writing */

#define	OTV_O_CREAT		0x100	/* Open or create */
#define OTV_O_TRUNC		0x200	/* open with truncation */

					/* file creation mode/permission */

#define		OTV_O_NO_CREATION_MODE				0

#define  OTV_O_STREAM    0x1000  /*  Create as a stream file.  */
#define  OTV_O_DEFERRED  0x2000  /*  Open with deferred writing.  */

#define		OTV_WORLD_CRYPTED_ONLY_READ			0x800
#define		OTV_WORLD_READ_WITH_USER_PERMISSION	0x400

#define		OTV_WORLD_READ_WRITE_PERMISSION		0x300
#define		OTV_WORLD_WRITE_PERMISSION			0x200
#define		OTV_WORLD_READ_PERMISSION			0x100

#define		OTV_GROUP_CRYPTED_ONLY_READ			0x080
#define		OTV_GROUP_READ_WITH_USER_PERMISSION	0x040

#define		OTV_GROUP_READ_WRITE_PERMISSION		0x030
#define		OTV_GROUP_WRITE_PERMISSION			0x020
#define		OTV_GROUP_READ_PERMISSION			0x010

#define		OTV_OWNER_CRYPTED_ONLY_READ			0x008
#define		OTV_OWNER_READ_WITH_USER_PERMISSION	0x004

#define		OTV_OWNER_READ_WRITE_PERMISSION		0x003
#define		OTV_OWNER_WRITE_PERMISSION			0x002
#define		OTV_OWNER_READ_PERMISSION			0x001

#define		OTV_MAX_PATH_LENGTH					89
#define		OTV_MAX_PATTERN_LENGTH				( OTV_MAX_PATH_LENGTH + 1 )

/*
 *	OpenTV file system library functions
 */

extern void     o_file_sys_init( int file_sys_nb );
extern void     o_file_sys_init2( void );
extern int	    o_file_sys_mount( char *path, ot_fnode root, file_sys *manager );
extern void	    o_file_sys_unmount( char *path, ot_fnode root );
extern void	    o_file_sys_root_attr_init( ot_file_attr *ptr );
extern int      o_file_sys_clean( int file_sys_nb );
extern size_t   o_file_sys_get_info ( const char* path, enum file_sys_info code,
                                      size_t length, void *buffer );
extern int      o_file_sys_recycle_garbage( const char* path, u_int32 level );

extern int      o_fs_register_client( secure_attb *client_attb, const charF client_home );
extern int      o_fs_unregister_client( void );

extern int		o_dir_create( const charF path, ot_mode permission,
														date_t expiration );
extern int		o_dir_change( const charF path );
extern charF	o_dir_get_path( charF buf, size_t size );
extern int		o_dir_remove( const charF path );

extern ot_dirF	o_dir_open( const charF path );
extern int		o_dir_close( ot_dirF dirp );

extern ot_direntF	o_dir_read( ot_dirF dirp, ot_direntF datap );

extern long 	o_dir_tell( ot_dirF dirp );
extern void 	o_dir_seek( ot_dirF dirp, long loc );
extern void 	o_dir_rewind( ot_dirF dirp );

extern ot_fh	o_file_open( const charF path, u_int16 oflag, ot_mode permissions,
														date_t expiration );
extern ot_fh	o_file_create( const charF path, ot_mode permissions,
														date_t expiration );
extern int 		o_file_remove( const charF path );
extern int		o_file_truncate( const charF path, size_t length );
extern int		o_file_chmod( const charF path, ot_mode mode );
extern int		o_file_chlife( const charF path, date_t expiration );
extern int		o_file_get_stat( const charF path, ot_statF buf);
extern int o_file_get_stat_64(const char* path, ot_stat_64* buf);

extern int		o_fh_truncate( ot_fh fildes, size_t length );
extern int		o_fh_chmod( ot_fh fildes, ot_mode mode );
extern int		o_fh_chlife( ot_fh fildes, date_t expiration );
extern int o_fh_get_duration(ot_fh fildes);
extern ssize_t	o_fh_get_length( ot_fh fildes );
extern int o_fh_get_length_64(ot_fh fildes, u_int64* len);
extern ot_off	o_fh_seek( ot_fh fildes, ot_off offset, int whence);
extern ot_off	o_fh_tell( ot_fh fildes );
extern int		o_fh_is_eof( ot_fh fildes );
extern ot_off	o_fh_pattern_search( ot_fh fildes, const voidF data, size_t len );
extern ssize_t	o_fh_read( ot_fh fildes, voidF buf, size_t nbytes );
extern ssize_t	o_fh_write( ot_fh fildes, voidF buf, size_t nbytes );
extern int		o_fh_close( ot_fh fildes );

extern ot_fnode o_directory_read_entry (ot_fnode dir_node, size_t entry_number, charF name);
extern size_t o_file_sys_reclaim(const char *path, size_t min_size, date_t max_date);
extern size_t o_file_sys_reclaim_fs(const char *path, size_t min_size, date_t max_date);

extern int o_fh_sync(ot_fh fildes);

extern int o_fh_chop(ot_fh fildes, int offset, int seek);
extern int o_fh_chop_and_save(ot_fh fildes, int offset, int seek, char *name);

/*
 *	Some useful macros.
 */

#define		FILE_SYS_INFO( _fn, _cd, _ln, _bf )								\
	File_systems[ FSYS(_fn) ].file_sys_info( _fn, _cd, _ln, _bf )

#define		DIR_GET_PARENT( _dn )											\
	File_systems[ FSYS(_dn) ].directory_get_parent( _dn )

#define		DIR_GET_SIZE( _dn )												\
	File_systems[ FSYS(_dn) ].directory_get_size( _dn )

#define		DIR_ALLOC_ENTRY( _dn )											\
	File_systems[ FSYS(_dn) ].directory_alloc_entry( _dn )

#define		DIR_FREE_ENTRY( _dn, _en )										\
	File_systems[ FSYS(_dn) ].directory_free_entry( _dn, _en )

#define     DIR_READ_ENTRY( _dn, _en, _fnp)                                 \
    o_directory_read_entry(_dn, _en, _fnp)

#define		DIR_WRITE_ENTRY( _dn, _en, _fnp, _fn )							\
	File_systems[ FSYS(_dn) ].directory_write_entry( _dn, _en, _fnp, _fn )

#define		FILE_ALLOC_ATTR( _dn )											\
	File_systems[ FSYS(_dn) ].file_alloc_attr( _dn )

#define		FILE_FREE_ATTR( _dn )											\
	File_systems[ FSYS(_dn) ].file_free_attr( _dn )

#define		FILE_READ_ATTR( _fn, _fap )										\
	File_systems[ FSYS(_fn) ].file_read_attr( _fn, _fap )

#define		FILE_WRITE_ATTR( _fn, _fap )									\
	File_systems[ FSYS(_fn) ].file_write_attr( _fn, _fap )

#define		FILE_SET_LENGTH( _fn, _sz )										\
	File_systems[ FSYS(_fn) ].file_set_data_length( _fn, _sz )

/******(sp)
#define		FILE_GET_LENGTH( _fn )											\
	File_systems[ FSYS(_fn) ].file_get_data_length( _fn )
(sp)******/

#define  FILE_GET_LENGTH(_fn, _len)	\
		File_systems[FSYS(_fn)].file_get_data_length(_fn, _len)


#define		FILE_READ_DATA( _fn, _of, _sz, _bf )							\
	File_systems[ FSYS(_fn) ].file_read_data( _fn, _of, _sz, _bf )

#define		FILE_WRITE_DATA( _fn, _of, _sz, _bf )							\
	File_systems[ FSYS(_fn) ].file_write_data( _fn, _of, _sz, _bf )

#define  FILE_SYNC_DATA(_node)  File_systems[FSYS(_node)].file_sync_data(_node);

#define  FILE_GET_DURATION(_node)	\
		File_systems[FSYS(_node)].file_get_duration(_node)

#define		FILE_SYS_CLEAN( _fs, _lv )											\
	File_systems[ _fs ].file_sys_garbage_collect( File_systems[ _fs ].private_data, _lv )

#define  FILE_CHOP(_node, _offset, _seek)   \
         File_systems[FSYS(_node)].file_chop(_node, _offset, _seek) 

#define  FILE_CHOP_AND_SAVE(_node, _offset, _seek, _new_node)  \
       	File_systems[FSYS(_node)].file_chop_and_save(_node, _offset, _seek, _new_node)



extern farptr	RM_attach(farptr memory_image);
extern farptr 	RM_detach(farptr memory_image);

/* ---------------------------------------------------------------------------
//                              
// -------------------------------------------------------------------------*/
/*
// The ATTACH_RESOURCE & DETACH_RESOURCE are there to help attaching
// and detaching resources from native code. It native code attaches
// a resource, it should be there, so it is asserted.
// these macros also take care of the bank business
*/

#define ATTACH_RESOURCE(_res_) STMT(						\
	extern char _res_[];									\
	EXTERN_IN_BANK(_res_);									\
	farptr result;											\
	result = RM_attach(F_make(void,BANK_OF(_res_),_res_));\
	)
	
#define DETACH_RESOURCE(_res_) STMT(						\
	extern char _res_[];									\
	EXTERN_IN_BANK(_res_);									\
	farptr result;											\
	result = RM_detach(F_make(void,BANK_OF(_res_),_res_));\
	)


typedef void (*gdbo_notify_func)(void);


/* gdbo raw should call this function when init is done (successful) */
int gdbo_raw_init(gdbo_notify_func);

/* gdbo raw should call this function when this character is received */
int gdbo_raw_notify (gdbo_notify_func, unsigned char);

/* return char, or -1 if error or no character */
int gdbo_raw_getchar (void);

/* return 0 if no error, -1 if full or error */
int gdbo_raw_putchar (unsigned char); 

/* flush output */
int gdbo_raw_flush(void);

/*
 *
 * Function to register gdbo raw port number and baudrate.
 *
 *    normally baudrate for gdbo is 38400.
 *
 */
int register_gdbo_raw (int port, unsigned int baudrate);

/*
 *
 * Function to register putchar raw port number and baudrate.
 *
 *    normally baudrate is 19200.
 *
 */
int	register_putchar (int port, unsigned int baudrate );



/* ---------------------------------------------------------------------------
	The following enum gives the logical device identifier.
---------------------------------------------------------------------------- */

typedef enum {
    XYMAN_FAKE=0,
    XYMAN_FRONT_PANEL=1,
    XYMAN_REMOTE_CONTROL=2,
    XYMAN_GAMEPAD_1=6,
    XYMAN_GAMEPAD_2=7,
    XYMAN_GAMEPAD_3=8,
    XYMAN_GAMEPAD_4=9
}  xyman_device_enum;

/* ---------------------------------------------------------------------------
	There could be no device, a relative or an absolute device
---------------------------------------------------------------------------- */

typedef enum {
    NO_DEVICE,
    ABS_DEVICE,
    REL_DEVICE,
    BUTTON_ONLY_DEVICE
}  server_type_enum;

/* ---------------------------------------------------------------------------
	Drivers initialization should register themselves to the xy manager
---------------------------------------------------------------------------- */

typedef struct 
{
    server_type_enum server_type;
    char *server_subtype;
} _xyman_device_status;

typedef union optv_message_info xy_but_state;

typedef struct 
{
    int32      device_id;
    u_int32    type;          /* The possible types are listed in server_type_enum. */
    char       subtype[20];
} xy_device_info;    

typedef void (*xy_filter_fct_t)(xyman_device_enum device,
                                u_int16 button_mask,
                                int move_flag);
typedef struct
{
	server_type_enum	server_type;
	char*			    server_subtype;
	u_int32			    max_button_msg;
	xy_filter_fct_t		device_filter_fct;
	u_int16			    default_button_mask;
	int			        default_move_flag;
} xyman_device_info;

/*
  Macro to set the button value.
  The range of the button values is :  1 <= x <= 16
*/
#define XYMAN_BUTTON(x)  ( 1 << ((x)-1))

/*
  For a gamepad device, OpenTV predefines the
  following button id values:
  
            OpenTV       bit
*/
#define O_GAME_ACTION_1   0  
#define O_GAME_ACTION_2   1  
#define O_GAME_ACTION_3   2  
#define O_GAME_ACTION_4   3  

#define O_GAME_MOVEMENT_1 4  
#define O_GAME_MOVEMENT_2 5  
#define O_GAME_MOVEMENT_3 6  
#define O_GAME_MOVEMENT_4 7  

#define O_GAME_FRONT_1    8  
#define O_GAME_FRONT_2    9  
#define O_GAME_FRONT_3    10 
#define O_GAME_FRONT_4    11 

#define O_GAME_CENTER_1   12 
#define O_GAME_CENTER_2   13 
#define O_GAME_CENTER_3   14
#define O_GAME_EXIT       15

/*
  XYMAN API for the native application
*/
extern
void o_xyman_change_focus_owner( opentv_pid_t owner );

extern
int o_xyman_get_nb_device(void);

extern
int o_xyman_get_device_info(int index, xy_device_info *dinfo);

extern
int o_xyman_set_filter(int device_id, u_int32 but_mask, bool move_flag);

extern
int o_xyman_set_cursor(int device_id, bool flag);

extern
int o_xyman_client_register(opentv_pid_t client);

extern
int o_xyman_get_state (int device_id, xy_but_state* xyp);


/*
  XYMAN API for driver.  These functions are used to register/unregister
  a given input device with OpenTV.
*/
extern
void xyman_device_register(	xyman_device_enum device, 
                            xyman_device_info *dinfo);

extern
void xyman_device_unregister(xyman_device_enum device);

extern
int xyman_set_server_type(xyman_device_enum device, server_type_enum srv_type);

extern
int xyman_set_server_subtype(xyman_device_enum device, char * srv_subtype);

/* ---------------------------------------------------------------------------
	Drivers should call the following functions
	as xy or button events occur.
---------------------------------------------------------------------------- */

extern
void xyman_send_abs_move_msg (xyman_device_enum device,coordinate x, coordinate y);

extern
void xyman_send_rel_move_msg (xyman_device_enum device,int16 dx, int16 dy);

extern
void xyman_send_button_abs_xy_msg (xyman_device_enum device, u_int16 button_info,
                                   coordinate x, coordinate y);

extern
void xyman_send_button_rel_xy_msg (xyman_device_enum device, u_int16 button_info,
                                   int16 dx, int16 dy);




typedef struct {
	int16 tm_msec;	/* milliseconds after second (NEW)
					   (0, 999) 
					*/
	int16 tm_sec;		
	                /* seconds after the minute (0, 59)
					   NOTE: no leap seconds
					*/

	int16 tm_min;		/* minutes after the hour	(0, 59)	*/
	int16 tm_hour;	/* hours since midnight		(0, 23)	*/
	int16 tm_mday;	/* day of the month			(1, 31) */
	int16 tm_mon;		/* months since Jan			(0, 11) */
	int16 tm_year;	/* years since 1900		  			*/
	int16 tm_wday;	/* days since Sunday		(0, 6)	*/
	int16 tm_yday;	/* days since Jan 1			(0, 365)*/

	int16 tm_isdt;	/* Daylight Saving Time Flag,
					   0 - no;
					   > 0 - yes;
					   < 0 - not-known
					*/
} o_tm;

typedef void (*o_time_new_time_notify_fct)(int32 offset);

farptr_define(o_tm)

/*-------------------------------------------------------------------------
								Prototypes
  -------------------------------------------------------------------------*/

extern date_t o_date_get( void );
extern void o_time_get( time_oF time );

extern int o_time_diff( time_inF diff, time_oF time1, time_oF time0 ); 
extern int o_time_interval_negate(time_inF interval);
extern int o_time_interval_add( time_inF result,
						time_inF interval0, time_inF interval1 );
extern int o_time_add( time_oF time, time_inF interval );

extern void o_time_zone_get( time_zoneF tz );

extern bool
    o_time_register_new_time_notification(o_time_new_time_notify_fct notify);

extern void time_init(u_int32 threshold, u_int32 max_client);

/*------------------------------------------------------------------------
						Conversion Functions
  ------------------------------------------------------------------------*/

extern void o_time_to_gmt_tm(time_oF standardtime, o_tmF gm_time);
extern void o_time_to_local_tm(time_oF standardtime, o_tmF lc_time);

int  o_time_from_local_tm(time_oF otv_time, o_tmF lc_time);
int  o_time_from_gmt_tm(time_oF otv_time, o_tmF gmt_time);

/*------------------------------------------------------------------------
	Much of opentv (e.g.) timers use a single unsigned long as a
	representation for an interval in milliseconds. These functions
	provide conversions from a time interval to a long representing
	milliseconds. It is up to the application to make sure that only
	positive long intervals derived from this routines are used for
	timers etc.
  ------------------------------------------------------------------------*/

extern void o_time_interval_from_ms( time_inF interval, long time_ms );

farptr_define(long)

/*	return 0 in case of success or -1 if
	interval in milliseconds does not fit into a long. */

extern int o_time_interval_to_ms(time_inF interval, longF result);

extern int o_time_daylight_change (time_o* daylight_change_time,
                                   long*   local_offset,
                                   long*   next_offset);



#include <stdarg.h>

/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/



/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/
/* These are here because of the stdio included problem. */

extern int o_sprintf (char *buffer, const char *format, ...);

/* putchar function used by opentv print */
extern int putchar_serial(int);

#ifndef __st9__

extern int o_printf (const char *format, ...);
extern int o_printf_serial (const char *format, ...);

#else /* __st9__ */

/*********************************************************************/
/*  -----------------------------------------------------
 *  MACROS TO GENERATE PRINTF USING FORMAT STRING IN TEXT
 *  -----------------------------------------------------
 *	Those macros implies that we are using a SPECIAL version
 *	of cpp9 named otvcpp9. otvcpp9 is based on GNU CPP version 2
 *	and thus accepts macros with variable number of arguments.
 *
 *	The following macros are DELICATE. Better not touch them...
 *
 */
/* #include "bank.h"	*//* to define R_PROG_BANK */
register unsigned char OTV_R_PROG_BANK asm("R227");
/* 
 *  \040 is space character
 */

#define ROMADDSTR(x,y) x ##y
#define ROMXSTR(s) ROMSTR(s)
#define ROMSTR(s) #s
#define ROMSTRASCIZ(x) ROMXSTR(ROMADDSTR(.asciz\040,x))

/* The +2 is the size of 'jr' instruction.
   "Q" means no '#' before constant.
   We have to use 3 separate asm() because the second one may contain
   '%' followed by format character (eg, %d) and cc9 will complain
   that it is an invalid asm operand if this asm has any operand.
   WARNING : volatile is VERY important (we do not want the compiler
   to move those asm ! else the .+sizeof(format) would point to nowehere.
*/
#define ST9ROMSTRING(addr,x) \
asm volatile ("jr %Q0+.+2"::"i" (sizeof(x))); \
asm volatile (ROMSTRASCIZ(x)); \
asm volatile ("ldw %0,#-%Q1+.": "=r" (addr): "i" (sizeof(x)))

/* The following macro uses special GNU feature of CPP version 2.
   This implies using 'otvcpp9' instead of normal 'cpp9'.

   The string size must be < 128 because of 'jr' instruction used
   in ST9ROMSTRING (gas9 would give 'cannot be written in one byte'
   if using a too long string).
*/

#define o_printf(_FORMAT, _ARGS...) \
	{char *_addr; \
	 ST9ROMSTRING(_addr,_FORMAT); \
	 o_printf_rom (OTV_R_PROG_BANK, (_addr) , ## _ARGS);}

extern int o_printf_rom (unsigned char bank, const char *, ...); /* private */

/*********************************************************************/

#define o_printf_serial(_FORMAT, _ARGS...) \
	{char *_addr; \
	 ST9ROMSTRING(_addr,_FORMAT); \
	 o_printf_serial_rom (OTV_R_PROG_BANK, (_addr) , ## _ARGS);}

extern int o_printf_serial_rom (unsigned char bank, const char *, ...); /* private */

/*********************************************************************/

#endif  /* __st9__ */

/* some constants for leveled debug trace */
#define DEBUG_PRNT_LEVEL_MAX 		(0x000000FF)  	/* used to set debug trace to turn on all 
												O_trace() & O_debug(), regardless of the level */
#define DEBUG_PRNT_LEVEL_NONE 		(0x00000000)	   	/* used to turn off all debug trace for O_trace() & O_debug() */
#define DEBUG_PRNT_LEVEL_O_DEBUG 	(0x0000000A)	/* used as the constant print level of O_debug() which means O_debug() 
												goes to output if the current level is larger than this */
/* get the current debug trace level */
extern u_int32 	o_debug_get_level(void);

/* set the debug trace level so that only O_trace() calls with level smaller than this level 
	goes to debug output */
extern int 		o_debug_set_level(u_int32 level);

/* 
 *  Part 2.3. exported to box init routine: 
 */

extern int  o_vprintf (const char *format, va_list va_param);

/* gdb 10 feb 2006: CR Debug-To-Disk CHO10025 - PR#2023171 - Begin */
#define O_PRINTF_REDIRECT_STRING_LENGHT_MAX 256
typedef void (*o_printf_redirect_callback_fct) (unsigned short msg_len, char *msg);
extern int o_printf_redirect_set_msg_callback (o_printf_redirect_callback_fct fct);
extern void o_printf_redirect_cancel_msg_callback (void);
extern int o_printf_redirect_uart_printf (const char *format, ...);
/* gdb 10 feb 2006: CR Debug-To-Disk CHO10025 - PR#2023171 - End */

/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/



/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros/inlines, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *  Part 2.1. exported to drivers:
 */

enum rs_config_bits {
	RS_7BITS = 0,
	RS_8BITS = 1,
	RS_STOPBIT_1 = 0,
	RS_STOPBIT_2 = 1,
	RS_PARITY_OFF = 0,
	RS_PARITY_ODD = 1,
	RS_PARITY_EVEN = 2
};

  
/*
 * Define bits value for flags
 *
 */
enum rsb_flags_value {
	RSB_TX_FLOW 		= 0x01,
	RSB_RCV_FLOW 		= 0x02,
	RSB_PATTERN 		= 0x04,
	RSB_XON_TO_SEND		= 0x08,
	RSB_XON_WAS_SENT	= 0x10,
	RSB_XOFF_TO_SEND	= 0x20,
	RSB_XOFF_WAS_SENT	= 0x40,
	RSB_XOFF_RECEIVED	= 0x80,
	RSB_TX_READY		= 0x0100,
	RSB_RCV_7BITS		= 0x0200    /* means only 7 bits significant */
};

/* ANG */
enum rsb_error {
	RSB_ERR_OVERRUN		= 0x1,
	RSB_ERR_HARD_OVERRUN	= 0x2,
	RSB_ERR_PARITY		= 0x4,
	RSB_ERR_FRAMING		= 0x8,
	RSB_ERR_CARRIER		= 0x10
};

typedef struct {
	unsigned int baud_rate;
	unsigned int word_len:1;	/* 7 or 8 bits */ 
	unsigned int stop_bit:1;	/* 0 -> 1 stop bit, 1 -> 2 stop bits */
	unsigned int parity:2;		/* 0 -> no parity */
	unsigned int tx_flow:1;		/* 0 ->driver does not send XON XOFF */
	unsigned int rx_flow:1;		/* 0 ->driver does not interpret 
					       XON XOFF from receiving data */
} rs_config;

/*
 * Define values sent by notify function
 *
 */
typedef enum {
	RSB_RECEIVE_CONDITION	= 0x1,
	RSB_TRANSMIT_CONDITION	= 0x2,
	RSB_PATTERN_CONDITION	= 0x4,
	RSB_ERROR_CONDITION	= 0x8,
	RSB_RECEIVE_RELATIVE_CONDITION = 0x10
} rsb_condition;

typedef void (*rsb_notify_func)(rsb_condition condition, unsigned int length,
				unsigned char byte_rcvd, void *notify_data);

typedef int  (*rsb_open_func) ( rs_config *cf );
typedef int  (*rsb_close_func)( void );
typedef void (*rsb_write_func)( unsigned char c );

typedef struct {
	unsigned char errors;
	unsigned int flags;	      /* misc flags */
	unsigned int xoff_latency;    /* number of bytes in rcv buffer before
					 sending XOFF */
	unsigned int xon_latency;     /* number of bytes in rcv buffer before
				         sending XON */
	cir_q  rcv_buffer;	      /* receive buffer */
	cir_q  tx_buffer;	      /* transmit buffer */
	unsigned int rcv_condition;   /* number of bytes to receive before
					 notify caller (default is 0xffff) */
	unsigned int tx_condition;    /* number of bytes left + 1 in output
				         buffer before notify (default is 0) */
	rsb_notify_func notify_func;  /* One function for all notify types */
	rsb_write_func	write_func;   /* function to write one byte */
	rsb_open_func	open_func;    /* function to write one byte */
	rsb_close_func	close_func;   /* function to write one byte */
	unsigned char rcv_pattern;    /* char to test for pattern condition */
	int rcv_counter;	      /* counter which keeps track of the 
					 number of characters received since 
					 the last call to rsb_get_nb_rcv */
	int rcv_condition_rel;        /* Counter to get a notify when it hits
					 zero. Set with the function
					 rsb_set_rcv_condition_relative().  */
	void *notify_data;	      /* Data returned to the notify function
					 to identify the originator of the 
					 notify. */
} rsb;


#define rsb_flags(rspt)		((rspt)->flags)
#define rsb_errors(rspt)	((rspt)->errors)
#define rsb_is_tx_ready(rspt)  	(rsb_flags(rspt) & RSB_TX_READY)


void rsb_set_rcv_flow (rsb *rspt);
void rsb_set_tx_flow  (rsb *rspt, unsigned int xon_latency, 
		       unsigned int xoff_latency);

#define rsb_rcv_7bits(rspt)	(rsb_flags((rsb *)(rspt)) |= RSB_RCV_7BITS)

void rsb_send_next_char (rsb *rspt);
void rsb_write_rcv_char (rsb *rspt, unsigned char val);
void rsb_drv_init ( int index, rsb_write_func drv_write_func,
		    rsb_open_func drv_open_func, rsb_close_func drv_close_func,
		    unsigned char *rcv_buf, int rcv_size,
		    unsigned char *tx_buf, int tx_size);

#define rsb_tx_ready(rspt)	(rsb_flags((rsb *)(rspt)) |= RSB_TX_READY)
#define rsb_set_error(rspt, error) \
			(rsb_errors((rsb *)(rspt)) |= (enum rsb_error)(error))

void rsb_error_notify (rsb *rspt);
void rsb_reset (rsb *rspt);


/* 
 *  Part 2.2. exported to control task etc.:
 */
  

/* 
 *  Part 2.3. exported to box init routine: 
 */
void rsb_init ( rsb *array[], int number );


/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/




/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/


/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */

#define	SOCKET_GET_CSTACK( _s )				( (_s)->program->address->cstack )
#define	SOCKET_GET_NETWORK( _s )			( (_s)->program->network )

#define	SOCKET_GET_ADDRESS( _s )			( (_s)->program->address )
#define	SOCKET_GET_PEER_PORT( _s )			( (_s)->peer_port )
#define	SOCKET_SET_PEER_PORT( _s, _p )		( (_s)->peer_port = _p )

#define	SOCKET_GET_LOCAL_PORT( _s )			( (_s)->local.value )
#define	SOCKET_GET_FLUSH_FLAG( _s )			( (_s)->output_flush )

#define	SOCKET_GET_WRITE_CIRQ( _s )			( & ( (_s)->wq ) )
#define	SOCKET_GET_READ_CIRQ( _s )			( & ( (_s)->rq ) )

#define	SOCKET_GET_TRNSPRT_LINK( _s )		( (_s)->trnsprt_link )
#define	SOCKET_SET_TRNSPRT_LINK( _s, _l )	( (_s)->trnsprt_link = _l )

enum _socket_mode
{
	SOC_UNKNOWN_MODE = 0,
	SOC_PASSIVE_MODE,
	SOC_ACTIVE_MODE
};

#define	SOCKET_IS_ACTIVE_MODE( _s )			( SOC_ACTIVE_MODE == (_s)->mode )
#define	SOCKET_IS_PASSIVE_MODE( _s )		( SOC_PASSIVE_MODE == (_s)->mode )

/* OpenTV socket notify condition */

typedef enum
{
	SOCKET_CONNECTED,
	SOCKET_DISCONNECTED,
	DATA_RECEIVED,
	DATA_SENT,
	SOCKET_OVERFLOW,
	LINK_ERROR
} scond_t;

enum _socket_flush
{
	SOC_FLUSH_DONE = 0,
	SOC_ACTIVATE,
	SOC_FLUSH
};

/* OpenTV socket handle */

typedef	hash_handle			shandle_t;

typedef struct	_hash_entry
{
	HASH_ENTRY_HEADER

	/*
		Then the real stuff here, depending on the object type.
		The definition of HASH_ENTRY_HEADER guaranties
		that the first following field is properly aligned to
		hold any data type.
	*/

} hash_entry;

typedef void ( *sfunc_t )( scond_t condition, void *ptr, shandle_t socket );

typedef struct _socket_t
{
	HASH_ENTRY_HEADER					/* hash structure (shandle) */
	struct _socket_t	*soc_next;		/* double linked list */
	struct _socket_t	*soc_prev;		/* for faster insert/delete */

	shandle_t			ghost;

	hash_entry			local;

	u_int16				peer_port;
	u_int8				mode, status;

	farcir_q			wq,rq;

	ssize_t				input_length_condition,
						output_length_condition;

	enum _socket_flush	output_flush;

	opentv_pid_t		svc_task;

	sfunc_t				notify_fct;
	void				*notify_data;

	struct _program_t	*program;
	void				*trnsprt_link;

} socket_t;

/* 
 *  Part 2.2. exported to control task etc.:
 */

	/* Well known service ports */

#define	AUDIO_DATA_PORT				270
#define	AUDIO_CONTROL_PORT			271

#define	VIDEO_DATA_PORT				280
#define	VIDEO_CONTROL_PORT			281

#define	MODULE_DATA_PORT			290
#define	MODULE_CONTROL_PORT			291

#define	DATA_DATA_PORT				300
#define	DATA_CONTROL_PORT			301

#define DEBUG_SERVICE_PORT			302
#define GDBO_SERVICE_PORT			303
#define GDBO_CTRL_SERVICE_PORT		304

#define	FILE_DATA_PORT				310
#define	FILE_CONTROL_PORT			311

#define	SCR_CONTROL_PORT			321

#define	XY_SERVICE_PORT				331
#define	KEY_SERVICE_PORT			333

#define FD_PORT_DATA_PORT			340	/* fast data port */
#define FD_PORT_CONTROL_PORT		        341     /* fast data port */

#define TLTXT_DATA_PORT                         350
#define TLTXT_CONTROL_PORT                      351

#define VBI_TLTXT_CONTROL_PORT                  361

/* 
 *  Part 2.3. exported to box init routine: 
 */


/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/


/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */
/*
 * Conditions returned to socket notify fct. It doesn;t make sense to have an
 * ECONNECT condition because it won't help the user in
 * deallocing stuff since there can
 * be a link error at any time and the app needs to be able
 * to tell the difference between
 * connected and unconnected sockets anyhow.
 *
 * If there's a fatal error on the transport or an address on the transport,
 * The transport cleans all stuff related to the transport/address and calls
 * cstack_notify() with an error which makes no more calls to the transport
 * until theres another cstack_connect.
 */
typedef enum
{
	SOC_CONNECT,		/* Sucessful connect */
	SOC_DOWN,                /* Socket not good for anything */	
	SOC_READ,SOC_WRITE,	/* Sucessful read,write */
	SOC_EREAD_BUFFER_FULL	/* Socket input buffer overflow. 
				   Some data has been lost. */
} socket_cond_t;

/*
 * The transport calls this when any of the above conditions
 * arrive on the socket
 */
void socket_notify(socket_cond_t cond, socket_t *socket);

typedef enum
{
	PASSIVE_CONNECT = 0, ACTIVE_CONNECT
} connect_t;

typedef struct _cstack_t cstack_t;
typedef struct _cstack_task_t cstack_task_t;

struct _cstack_task_t {
	opentv_pid_t	pid;
	size_t 		msg_size;
};

typedef struct _cstack_assoc_t cstack_assoc_t;


typedef enum
{
	INVALID_ADDRESS = -1, ADDRESSES_NON_EQUAL, ADDRESSES_ARE_EQUAL
} addr_cond_t;

#define GENERIC_CSTACK_T(ADDR_T)											\
	cstack_assoc_t	*assoc;													\
	cstack_task_t	*task;													\
	void			*xtra;													\
	bool			msg_queue_locked;										\
	addr_cond_t		(*trnsprt_addr_compare)(ADDR_T *newaddr,				\
						ADDR_T *existing);									\
	void			(*trnsprt_connect)(ADDR_T *address);					\
	void			(*trnsprt_disconnect)(ADDR_T *address);					\
	void 			(*trnsprt_add)(cstack_t *me, socket_t *socket,			\
						connect_t active);									\
	void			(*trnsprt_remove)(cstack_t *me, socket_t *socket);		\
	bool			(*trnsprt_activate)(cstack_t *me, socket_t *socket,		\
						bool flush);										\
	bool			(*trnsprt_control)(ADDR_T *address, voidF data)

#define CSTACK_T	GENERIC_CSTACK_T(tr_address_t);

struct _cstack_t {
CSTACK_T
};

 /*
 * Called from individual transports
 */

void cstack_notify( notify_type_t ctype, notify_cond_t cond,
					tr_address_t *address);

typedef void (*cstack_fct_t)(void *);

/*
 * Called from program API, socket API, and drivers to call a hook function
 * from within the context of the com stack task.
 */
bool cstack_call(cstack_t *cstack, cstack_fct_t, void * data, size_t len);


/* 
 *  Part 2.2. exported to control task etc.:
 */


/* 
 *  Part 2.3. exported to box init routine: 
 */

/*
 * Called at init in the following order
 */

/* called once for each task */
void cstack_task_init(cstack_task_t *me);

/* Called by each library that uses cstack_call */
void cstack_task_register(cstack_task_t *me,size_t msg_size);

/* Called once, after all cstack_register calls */
void cstack_task_run( cstack_task_t *me, int priority,
						size_t stack_size, size_t queue_size );

extern void cstack_init(cstack_t *me,
				  cstack_task_t *task,
				 addr_cond_t (*trnsprt_compare)(tr_address_t *,
												tr_address_t *),
				  void	( *trnsprt_connect)(tr_address_t *),
				  void	( *trnsprt_disconnect)(tr_address_t *),	
				  void  ( *trnsprt_add)( struct _cstack_t *,
											socket_t * ,
											connect_t ), 
				  void	( *trnsprt_remove)( struct _cstack_t *,
										   socket_t * ),
				  bool	( *trnsprt_activate)( struct _cstack_t *,
											 socket_t *,
											 bool ), 
				  bool	( *trnsprt_control)( tr_address_t *,
											voidF ),
				  void *xtra
				  );


/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/




/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/



/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/
 
/* 
 *   Part 2.1. exported to drivers:
 */

void  modem_notify(notify_type_t modem_type, notify_cond_t modem_cond);

 
/* 
 *  Part 2.3. exported to box init routine: 
 */



/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/
void	modem_dial( void *address );
void	modem_hangup( void );
void    modem_control( voidF command );
addr_cond_t modem_compare_address(void *a1, void *a2 );



/*********************************************************************
   Part 1. Other Export header files to include:
*********************************************************************/

/*********************************************************************
   Part 2. Constants/datatypes exported from modem service library: 
*********************************************************************/

#define MODEM_SVC_OK			0
#define MODEM_SVC_IN_USE		-1
#define	MODEM_SVC_NO_MEMORY		-2
#define MODEM_SVC_NOT_IN_USE	-3
#define	MODEM_SVC_IN_ERROR		-4

#define	MODEM_SVC_CONNECT_ERROR		ADDRESS_ERROR
#define MODEM_SVC_CONNECT_SUCCESS	ADDRESS_CONNECTED
#define MODEM_SVC_DISCONNECTED		ADDRESS_DISCONNECTED
#define	MODEM_SVC_INFO				ADDRESS_INFO

typedef	void   (* modem_callback_func_t)( notify_type_t tp, notify_cond_t cd );

/*********************************************************************
   Part 2.1.2  Prototypes of functions exported to drivers. 
*********************************************************************/
extern int modem_connect( const char *connect_string , size_t read_buf_len,
				size_t write_buf_len, modem_callback_func_t cback );

extern int modem_tx	( const char *buf, size_t len );
extern int modem_rcv	( char *buf, size_t len );
extern void modem_disconnect( void );
extern int modem_ioctl( void * command );
extern  int	modem_can_tx_bytes( size_t	*len );
extern  int	modem_can_rcv_bytes( size_t	*len );

/*********************************************************************
   Part 3 	Functions to be implemented by the drivers.
*********************************************************************/



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/



/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */

typedef struct _trnslnk_t trnslnk_t;
typedef struct _trnsraw_t trnsraw_t;

/* ---------------------------------------------------------------------------
	Drivers initialization should register themselves to the keyboard manager
---------------------------------------------------------------------------- */

/* 
 *  Part 2.2. exported to control task etc.:
 */
  
/* ---------------------------------------------------------------------------
	A user key message is always sent to the process which called the function
	kb_get_user_focus last, and a system key msg is sent to the process which 
	called the function kb_get_sys_focus last.
---------------------------------------------------------------------------- */



/* 
 *  Part 2.3. exported to box init routine: 
 */




















/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/


/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */
cstack_t *serial_stack_init(cstack_task_t *task, int port);


/* 
 *  Part 2.2. exported to control task etc.:
 */

/* 
 *  Part 2.3. exported to box init routine: 
 */
#define RSLNKPRT_OPEN_INIT_CONNECTION	0x1
#define RSLNKPRT_OPEN_USE_XON_XOFF	0x2
#define RSLNKPRT_OPEN_USE_RTS_CTS	0x4
#define RSLNKPRT_OPEN_USE_CRC		0x8

typedef struct _rslnkprt_open_t {
	u_int16 baud_rate;
	u_int16 flags;
}rslnkprt_open_t;
typedef struct _rslnkprt_address_t {
	GENERIC_TR_ADDRESS
	 rslnkprt_open_t open_params;
}rslnkprt_address_t;
typedef struct _rslnkprt_t rslnkprt_t;
typedef struct _rslnkprt_new_params_t {
	int port;
	char *medium_name;
	cstack_task_t *task;
}  rslnkprt_new_params_t;


/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/



/*********************************************************************

   Part 1. Other header files to include:

   You can include genericx.h (basicly an ordered concatenation of all 
   files in opentv/src/include ), kernel.h, or other libx.h files;
   
   If  you include some .h  files other than  mentioned above when you
   experiment, put an out-commented  FIXME there to   indicate further
   cleaning should be done later. eg.  

*********************************************************************/



/*********************************************************************

   Part 2. Functions exported from opentv library: 

   Here comes  the list of  
       1) function  prototypes, 
       2) macros, 
       3) data types and/or
       4) varibles  
   that are to be exported  from opentv library. They can be
   used/referenced  when implemanting box-specific
       1) drivers 
       2) high-level appliactions like control task and/or
       3) box initialization routine

*********************************************************************/

/* 
 *   Part 2.1. exported to drivers:
 */

typedef struct {
    int            len;
    char          *buf;
}buf_t;

typedef     struct _cmodule_t       cmodule_t;

typedef     void (*cmod_connect_fun)(cmodule_t *, void *);
typedef     void (*cmod_disconnect_fun)(cmodule_t *);
typedef     void (*cmod_peek_fun)(cmodule_t *, buf_t *);
typedef     int (*cmod_write_fun)(cmodule_t *, buf_t *);
typedef     void (*cmod_activate_fun)(cmodule_t *, int);
typedef     void (*cmod_notify_fun)(cmodule_t *, notify_type_t, notify_cond_t, int);
typedef     void  (*cmod_ioctl_fun)(cmodule_t *, voidF);
typedef     addr_cond_t (*cmod_compare_fun)(void *, void *);

#define     CMODULE_T   \
    char                     name[4]; \
    cmod_connect_fun         connect; \
    cmod_disconnect_fun      disconnect; \
    cmod_peek_fun            peek; \
    cmod_write_fun           write; \
    cmod_activate_fun        activate; \
    cmod_compare_fun         compare; \
    cmod_ioctl_fun           ioctl; \
    cmod_notify_fun          notify; \
    cstack_t                *cstack;
 
struct _cmodule_t {
    CMODULE_T
};


/* 
 *  Part 2.2. exported to control task etc.:
 */
  


/* 
 *  Part 2.3. exported to box init routine: 
 */




















/*********************************************************************

   Part 3. Functions to be implemented in  drivers:

   Here is  the list of prototypes  of the functions to be implemented
   in  drivers.    They are  to be  called  from  opentv library.  The
   functions/symbols defined in Part 2 of libx.h  files may be used in
   the implementation.  

*********************************************************************/




typedef struct {
    CSTACK_T    /* use cstack.xtra to store addr retrieved by name server */
    socket_t    *socket;
    cmodule_t   *cmod_drv;
    int          state;
} rawstk_t;


extern rawstk_t *raw_stack_init(cstack_task_t *task, cmodule_t *cmod_drv);



typedef struct {
    CSTACK_T    
    socket_t    	*socket;
    cmodule_t   	*cmod_drv;
    int          	state;
    int          	prev_state;
    farcir_q		*writeq;
    void		*ndp;
    int		 	event;
    socket_t		*ppp_socket;
    system_timer	*ppp_idle_timer;
    int			ppp_idle_timer_id;
    long		ppp_idle_timer_timeout;
    int			preexisting_cond;
    tr_address_t	*param_addr;
    socket_t		*param_socket;
    notify_type_t	param_type;
    notify_cond_t	param_cond;
    int			param_len;
} rawpppstk_t;



extern rawpppstk_t *rawppp_stack_init(cstack_task_t *task, cmodule_t *cmod_drv);


#define O_SKY_HTTP_HDR_BAD_HDR	0

typedef struct _o_sky_http_hdr_t o_sky_http_hdr_t;

o_sky_http_hdr_t *o_sky_http_hdr_create(void);
int o_sky_http_hdr_add_field(o_sky_http_hdr_t *hdr, char *attribute, char *value);
int o_sky_http_hdr_delete_field(o_sky_http_hdr_t *hdr, char *attribute);
int o_sky_http_hdr_set_value(o_sky_http_hdr_t *hdr, char *attribute, char *value);
char *o_sky_http_hdr_get_value(o_sky_http_hdr_t *hdr, char *attribute);
void o_sky_http_hdr_destroy(o_sky_http_hdr_t *hdr);
int o_sky_http_hdr_get_data_len(o_sky_http_hdr_t *hdr);
void o_sky_http_hdr_print(o_sky_http_hdr_t *hdr);
o_sky_http_hdr_t *o_sky_http_req_read_header(int handle);

/* new functions */
int o_sky_http_hdr_get_first_field(o_sky_http_hdr_t *hdr, char **attribute, char **value);
int o_sky_http_hdr_get_next_field(o_sky_http_hdr_t *hdr, char **attribute, char **value);



typedef struct http_mod_dl
{
	int	(*examine)(o_sky_http_hdr_t	*hdr);
	void	(*notify)(int handle, int event, int detail);

} http_mod_dl_t;

typedef struct http_mod_info
{
	u_int32		carousel_uid;
	u_int32		module_version_num;

	u_int16		module_uid;
} http_mod_info_t;

int  module_dl_examine(o_sky_http_hdr_t *hdr);
void module_dl_notify(int handle, int event, int detail);
http_mod_dl_t *http_mod_dl_init(void);



typedef struct _onlsec_t	onlsec_t;

typedef unsigned int onlsec_state_t;

typedef int (*onlsec_http_start_request_f)( void *session_data, o_sky_http_hdr_t *hdr, int flags, int state_flags, void **cookie );
typedef int (*onlsec_http_modify_req_f)( void **cookie, o_sky_http_hdr_t *hdr, char *data, int *len);
typedef int (*onlsec_http_modify_resp_hdr_f)( void **cookie, o_sky_http_hdr_t *hdr);
typedef int (*onlsec_http_modify_resp_data_f)( void **cookie, char *data, int *len);
typedef void (*onlsec_http_end_request_f)( void **cookie );

#define ONLSEC_T \
   onlsec_state_t state; \
	onlsec_http_start_request_f			txn_start_func; \
	onlsec_http_modify_req_f				mod_req_func; \
	onlsec_http_modify_resp_hdr_f		mod_resp_hdr_func; \
	onlsec_http_modify_resp_data_f		mod_resp_data_func; \
	onlsec_http_end_request_f			txn_end_func; \

/*
 *
 * The new definitions are above. This section is obsolete
 * -------------------------------------------------------
 * 
 * typedef int (*onlsec_modify_request_fun)(int hh, void **security, o_sky_http_hdr_t *hdr, char *request_data, u_int32 *request_data_len);

 * typedef int (*onlsec_modify_resp_hdr_fun)(int hh, o_sky_http_hdr_t *hdr, void **security);

 * typedef int (*onlsec_modify_response_fun)(int hh, void **security, char *response_data, u_int32 *response_data_len);

 * #define ONLSEC_T \
 *   onlsec_state_t state;	\
 *   onlsec_modify_request_fun		modify_request; \
 *   onlsec_modify_resp_hdr_fun	modify_resp_hdr; \
 *   onlsec_modify_response_fun		modify_response; \
 */

struct _onlsec_t {
	ONLSEC_T
};

#define MODIFIED		0
#define UNMODIFIED_WAIT		1
#define UNMODIFIED_FAIL		-1

void onlsec_init( onlsec_t  *me,
	onlsec_http_start_request_f			txn_start_func,
	onlsec_http_modify_req_f				mod_req_func,
	onlsec_http_modify_resp_hdr_f		mod_resp_hdr_func,
	onlsec_http_modify_resp_data_f		mod_resp_data_func,
	onlsec_http_end_request_f			txn_end_func );

/*
 *
 * This section is obsolete. The above declaration is correct
 * ----------------------------------------------------------
 *
 * void onlsec_init(onlsec_t *me,
 *		 onlsec_modify_request_fun modify_request,
 *		 onlsec_modify_resp_hdr_fun modify_resp_hdr,
 *		 onlsec_modify_response_fun modify_response);
 */








#define O_SKY_HTTP_RESOLVING_NAME				101
#define O_SKY_HTTP_NAME_RESOLVED				102
#define O_SKY_HTTP_CONNECTING_TO_SERVER			103
#define O_SKY_HTTP_CONNECTED_TO_SERVER			104
#define O_SKY_HTTP_SENDING_REQUEST				105
#define O_SKY_HTTP_REQUEST_SENT				    106
#define O_SKY_HTTP_COMPLETED_REQUEST			107
#define O_SKY_HTTP_CLOSING_REQUEST				108
#define O_SKY_HTTP_REQUEST_CLOSED				109
#define O_SKY_HTTP_RECEIVED_HEADER				110
#define O_SKY_HTTP_RECEIVED_DATA				111
#define O_SKY_HTTP_COMPLETE_REQUEST				112

#define O_SKY_HTTP_NO_COND						0

#define O_SKY_HTTP_ERR_GENERIC					-1

#define O_SKY_HTTP_ERR_USER_ABORT				-2
#define O_SKY_HTTP_ERR_TCP_ERROR				-3
#define O_SKY_HTTP_ERR_PROTO_ERROR				-4
#define O_SKY_HTTP_ERR_OUT_OF_MEMORY			-5
#define O_SKY_HTTP_ERR_INVALID_URL				-6
#define O_SKY_HTTP_ERR_NO_MORE_CONNS			-7
#define O_SKY_HTTP_ERR_NO_DATA					-8
#define O_SKY_HTTP_ERR_INVALID_HANDLE			-9
#define O_SKY_HTTP_ERR_SERV_STATUS				-10

/* this is only temporary */
#define	O_SKY_HTTP_ERR_AUTH_ERR					-10

#define O_SKY_HTTP_HANDLE						info.c[0]
#define O_SKY_HTTP_COND							info.c[1]
#define O_SKY_HTTP_SERV_STATUS					info.s[1]
#define O_SKY_HTTP_LEN							info.s[1]
#define O_SKY_HTTP_TAG							info.l[1]

#define	O_SKY_MODIFIED							0
#define	O_SKY_UNMODIFIED_WAIT					1
#define	O_SKY_REDIRECT							2
#define	O_SKY_UNMODIFIED_FAIL					-1

typedef enum o_sky_http_method 
{
	HTTP_GET = 0, 
	HTTP_POST
} o_sky_http_method_t;

struct o_sky_http_config
    {
    int	    resp_bufsize;
    int	    drain_bufsize;
    int	    peek_bufsize;
    long	connect_timeout;
    long	response_timeout;
    long	idle_timeout;
};

typedef struct o_sky_http_config o_sky_http_config_t;
/* aurbansk cr2016963 */
typedef void (*o_sky_http_notify_t)(int handle, int event, void *caller_tag, int detail);

void o_sky_http_init(onlsec_t *onlsec, http_mod_dl_t *dl, o_sky_http_config_t *config);

int o_sky_http_request_open(o_sky_http_hdr_t *hdr, char *url, enum o_sky_http_method method,\
                        void *tag, o_sky_http_notify_t notify,\
                         char *data, int len, unsigned int flags);

int     o_sky_http_req_read_data(int handle, int offset, char *buf, int len);
int     o_sky_http_req_close(int handle);
long	o_sky_http_get_ip_addr(int handle);
void	o_sky_http_cleanup_app( opentv_pid_t pid, int did_app_abort );




#define BIB_AUTHURL_ERR_GENERIC				-1
#define BIB_AUTHURL_ERR_FILESYS_FAILED		-2

int bib_authurl_init(void);


#define BIB_HTTP_SESSION_OPEN		200
#define BIB_HTTP_SESSION_CLOSED		201

#define BIB_HTTP_TIMED_OUT				-100
#define BIB_HTTP_ERR_SOCK_SETUP_FAILED			-101
#define BIB_HTTP_ERR_MODEM_ERROR			-102
#define BIB_HTTP_ERR_MODEM_BUSY				-103
#define BIB_HTTP_ERR_MODEM_NO_DIAL_TONE			-104
#define BIB_HTTP_ERR_MODEM_NO_ANSWER			-105
#define BIB_HTTP_ERR_MODEM_CARRIER_LOST			-106
#define BIB_HTTP_ERR_PPP_BRINGUP_FAILED			-107
#define BIB_HTTP_ERR_CHAP_FAILED			-108
#define BIB_HTTP_ERR_BILAT_AUTH_FAILED			-109
#define BIB_HTTP_ERR_PPP_LINK_FAILED			-110
#define BIB_HTTP_REQ_ERR_DECRYPT_RESPONSE_FAILED	-111
#define BIB_HTTP_REQ_ERR_CHECK_SIGNATURE_FAILED		-112


#define BIB_HTTP_ERR_MODEM_UNINITIALIZED		-113

#define BIB_HTTP_ERR_SESSION_IN_PROGRESS		-150
#define BIB_HTTP_ERR_NO_SESSION_IN_PROGRESS		-151

#define BIB_HTTP_ERR_AUTH_URL_LEN_ERR		-170
#define BIB_HTTP_ERR_AUS_DOM_LEN_ERR		-171

#define BIB_ENABLE_RESPONSE_SIGNATURE		0x00001
#define BIB_ENABLE_ENCRYPT_REQUEST			0x00002
#define BIB_ENABLE_RESPONSE_DECRYPT			0x00004

#define BIB_HTTP_PHONE_NO_MAX_LEN		32
#define BIB_HTTP_AUTH_URL_MAX_LEN		128
#define BIB_HTTP_AUS_DOM_MAX_LEN			32

typedef void (*bib_http_notify_t)(void * caller_data, int event, int cond);

int o_sky_bib_http_open_session(char *calldata_id, char *auth_url,\
                            char *aus_domain, \
                            void *caller_tag,\
                            bib_http_notify_t bib_notify,
                            int timeout);

int o_sky_bib_http_close_session(void);



typedef struct _bib_onlsec_t bib_onlsec_t;

typedef struct {
	onlsec_http_start_request_f		txn_start_func;
	onlsec_http_modify_req_f			mod_req_func;
	onlsec_http_modify_resp_hdr_f	mod_resp_hdr_func;
	onlsec_http_modify_resp_data_f	mod_resp_data_func;
	onlsec_http_end_request_f		txn_end_func;
} bib_http_data_plugin;

bib_onlsec_t *bib_onlsec_init( void );
bib_onlsec_t *bib_onlsec_init_1( bib_http_data_plugin *plugin );
int	bib_session_authenticated(void);



typedef struct {
	GENERIC_TR_ADDRESS
	char bib_modem_addr[64];
} bib_cmod_modem_addr_t;

cmodule_t       *bib_cmod_modem_drv_init(int    rsb_id);



typedef struct {
	GENERIC_TR_ADDRESS
	rs_config  config;
	int        rcv_blk_size;
	int        rcv_timeout_period;
} cmod_rs232_addr_t;

cmodule_t       *cmod_rsb_rs232_drv_init(int    rsb_id);


typedef struct {
	GENERIC_TR_ADDRESS
	int     rcv_blk_size;
	int     rcv_timeout_period;
	char    modem_addr[1];
} cmod_modem_addr_t;

cmodule_t       *cmod_rsb_modem_drv_init(int    rsb_id);



typedef struct {
	CMODULE_T
	int               rsb_id;
	int               peeked_len;
	int               rcv_blk_size;
	int               rcv_timeout_period;
	system_timer     *rcv_timer;
}cmod_rsb_drv_t;

typedef struct {
    cstack_fct_t dummy;
    notify_type_t type;
    notify_cond_t cond;
    cmodule_t   *me;
} cmod_rsb_msg_t;

void     cmod_rsb_peek(cmodule_t *drv, buf_t *buf);
int     cmod_rsb_write(cmodule_t *drv, buf_t *buf);
void    cmod_rsb_send_notify(rsb_condition cond, unsigned int len, 
					unsigned char byte_rcvd, void *notify_data);
void    cmod_rsb_notify_stub(void *data);
void    cmod_rsb_activate(cmodule_t *drv, int len);
void    cmod_rsb_rcv_timeout(unsigned long drv);



/********************************
*  # defines
********************************/
#define O_LINK_MAX_LINK_SEC_MOD_NAME                 16

#define O_LINK_SYS_DESC_FLAG_PERSISTENT_CAPABLE      1
#define O_LINK_STATE_FLAG_PERSISTENT                 1

#define O_LINK_SEC_NAME_LEN                          32
#define O_LINK_SEC_AUTH_DISABLE                      0
#define O_LINK_SEC_AUTH_ENABLE                       1


/*******************************
 * Data Types
 ******************************/
typedef enum {
        O_LINK_ERR_NO_ERROR = 0,
        O_LINK_ERR_LINK_NOT_FOUND = -1,
        O_LINK_ERR_LINK_WRONG_STATE = -2,
        O_LINK_ERR_PERMISSION_DENIED = -3,
	    O_LINK_ERR_OUT_OF_RESOURCES = -4,
        O_LINK_ERR_LINK_MGR_NO_INIT = -5
} o_link_error;

typedef enum {
        O_LINK_TYPE_PPP_1           = 0x0001,
        O_LINK_TYPE_DVBRC_1    =      0x0001 << 1,
        O_LINK_TYPE_ETHERNET   =      0x0001 << 2,
        O_LINK_TYPE_DOCSIS_SCM_1    = 0x0001 << 3
} o_link_type; /* Each type is defined by a bit */

/*
 * O_LINK_TYPE_PPP and O_LINK_TYPE_CABLEMODEM  were the former
 * values of the PPP link and the CME link
 * These defines allow the compatibility with the former versions
 */
#define O_LINK_TYPE_PPP O_LINK_TYPE_PPP_1
#define O_LINK_TYPE_CABLEMODEM O_LINK_TYPE_DVBRC_1



#ifndef __EXTENSION_SQ_C__
#define __EXTENSION_SQ_C__

/* NEW GET/SET OPERATIONS FOR EXTENSIONS */
#define PRNT_CTRL_LEVEL_DATA    0x12


/*******************************/
/* EXTENSION VERSION DEFINITIONS  */
/*******************************/

/* The structure below is to be used along with a sys_info_query()
 * call
 */

typedef struct o_extension_info_struct_tag
{
    char                  str_ver[32];
    unsigned long         hex_ver;
    unsigned int          max_print_ctrl_level;
} o_extension_info_struct;

/* The structure below is to be used with sys_get() and sys_set()
 * calls with the PRNT_CTRL_LEVEL_DATA query
 */

typedef struct o_extension_print_struct_tag
{
        unsigned int      print_ctrl_level;
} o_extension_print_struct;

#endif /* __EXTENSION_SQ_C__ */


#define HTTP_HDR_BAD_HDR	0

#ifndef __HTTPHDR_H__
typedef void http_hdr_t;
#endif

/* Native Interface Functions */
http_hdr_t *o_http_hdr_create(void);
int32 o_http_hdr_destroy(http_hdr_t *);
int32 o_http_hdr_add_hdr_entry(http_hdr_t *, const char *, const char *);
int32 o_http_hdr_set_hdr_entry_value(http_hdr_t *,const char *, const char *);
int32 o_http_hdr_delete_hdr_entry(http_hdr_t *, const char *);      
size_t o_http_hdr_get_max_hdr_entry_value_len(http_hdr_t *);
size_t o_http_hdr_get_hdr_entry_value_len(http_hdr_t *, const char *);
int32 o_http_hdr_get_hdr_entry_value(http_hdr_t *, const char *, char *, size_t );
int32 o_http_hdr_reset_hdr_entry(http_hdr_t *,size_t *, size_t *);
int32 o_http_hdr_get_next_hdr_entry(http_hdr_t *, char *, size_t, char *,
				   size_t, size_t *, size_t *);
size_t o_http_hdr_get_data_len(http_hdr_t *);

#define  O_HTTP_HEADERLIB_BAD_REQUEST                -1
#define  O_HTTP_HEADERLIB_OUT_OF_MEMORY              -2
#define  O_HTTP_HEADERLIB_UNSUPPORTED_PRAGMA         -3
#define  O_HTTP_HEADERLIB_ATTRIBUTE_ALREADY_ADDED    -4
#define  O_HTTP_HEADERLIB_ATTRIBUTE_NEVER_ADDED      -5
#define  O_HTTP_HEADERLIB_MINIMUM_SIZE_NOT_MET       -6
#define  O_HTTP_HEADERLIB_RESET_HDR_NOT_CALLED       -7
#define  O_HTTP_HEADERLIB_NO_MORE_ENTRIES            -8
#define  O_HTTP_HEADERLIB_INVALID_HANDLE             -9
#define	 O_HTTP_HEADERLIB_ERR_GENERIC		     -10

#define USE_PROXY_STRING       "USE_THE_PROXY"
#define USE_EXCLUSIVE_STRING   "USE_EXCLUSIVE_CONNECTION"
#define CLEAR_PROXY_STRING     "RESET_THE_PROXY"
#define CLEAR_EXCLUSIVE_STRING "RESET_EXCLUSIVE_CONNECTION"




/*****************************
 * Header Files
 ****************************/


/******************************
 *  #defines
 *****************************/

#define	HTTP_RESOLVING_NAME			101
#define	HTTP_NAME_RESOLVED			102
#define	HTTP_CONNECTING_TO_SERVER		103
#define	HTTP_CONNECTED_TO_SERVER		104
#define	HTTP_SENDING_REQUEST			105
#define	HTTP_REQUEST_SENT			106
#define	HTTP_CLOSING_REQUEST			108
#define	HTTP_REQUEST_CLOSED			109
#define	HTTP_RECEIVED_HEADER			110
#define	HTTP_RECEIVED_DATA			111
#define	HTTP_RECEIVED_MIME_HEADERS		112
#define	HTTP_RECEIVED_MIME_DATA			113
#define HTTP_CHUNK_BUFFER_OVERFLOW		114
#define HTTP_CHUNK_TRAILER_BUFFER_OVERFLOW      115
#define HTTP_CHUNK_RECV_COMPLETE		116
#define	HTTP_CHUNK_TRAILER_RECV_COMPLETE	117
#define	HTTP_RECEIVED_CHUNK_HEADER		118
#define	HTTP_PROVIDE_REQUEST_DATA		119

#define HTTP_NO_COND	 	                0

#define	HTTP_ERR_GENERIC			-1
#define	HTTP_ERR_USER_ABORT			-2
#define	HTTP_ERR_TCP_ERROR			-3
#define	HTTP_ERR_PROTO_ERROR			-4
#define	HTTP_ERR_OUT_OF_MEMORY			-5
#define	HTTP_ERR_INVALID_URL			-6
#define	HTTP_ERR_NO_MORE_CONNS			-7
#define	HTTP_ERR_NO_DATA			-8
#define	HTTP_ERR_INVALID_HANDLE			-9
#define	HTTP_ERR_SERV_STATUS			-10
#define	HTTP_ERR_NAME_LOOKUP_FAILED	        -11
#define	HTTP_ERR_INVALID_METHOD			-12
#define HTTP_ERR_CONNECTION_REFUSED		-13

/* this is only temporary */
#define	HTTP_ERR_AUTH_ERR		        -10

#define	MODIFIED				0
#define	UNMODIFIED_WAIT	                        1
#define	REDIRECT				2
#define	UNMODIFIED_FAIL	                        -1

/* Currently defined flags for security API */
#define HTTP_OUTGOING			        1
#define	HTTP_INCOMING			        2

/* Currently defined conditions for security API */
#define	HTTP_SECURE_SUCCESS	                0
#define	HTTP_SECURE_FAIL		        -1


/*******************************
 * Data Types
 ******************************/
typedef int32   o_http_handle_t;
typedef enum http_method {GET, POST, HEAD} http_method_t;

struct http_config
	{
	int32	resp_bufsize;
	int32	drain_bufsize;
	int32	idle_timeout;
	int32	max_num_hdr_glue_handles;
	int32	max_num_http_reqs;
	int32	max_num_hdrs_per_req;
	};

typedef struct http_config http_config_t;
typedef int32 (*notify_t)(o_http_handle_t handle, int32 event, void *tag, int32 detail);

 
/******************************** 
 *   Function Declarations 
 ********************************/
void http_extension_init(http_config_t *config);

o_http_handle_t o_http_req_open(http_hdr_t *hdr, char *url, http_method_t method, void *tag, 
                    notify_t notify, handle_t session_handle,
                    char *data, size_t len);
http_hdr_t *o_http_req_read_header(o_http_handle_t handle);
int32 o_http_req_read_data(o_http_handle_t handle, size_t offset, char *buf, size_t len);
int32 o_http_hdr_create_copy(http_hdr_t *from_hdr, http_hdr_t *to_hdr);
int32 o_http_req_close(o_http_handle_t handle);
void    http_init_ctrl_blks(int32 max_num_ctrl_blks);
http_hdr_t *o_http_get_hdr_from_tag(const void *tag);
int32 o_http_done_with_hdr_for_tag(const void *tag,int32 cond, size_t res_bytes);
char *o_http_get_data_ptr_from_tag(const void *tag, size_t *data_length, size_t *max_length);
int32 o_http_get_status_for_tag(const void* tag);
int32 o_http_get_abs_url_for_req (const void* tag, char *abs_url, size_t *abs_url_length);
int32 o_http_replace_data_ptr_for_tag(const void *tag, char *new_data_ptr,
					size_t new_data_length);
int32 o_http_done_with_data_ptr_for_tag(const void *tag, int32 cond);
void *o_http_alloc(int size);
void o_http_free(void *to_free_ptr);
void o_http_cleanup_app(opentv_pid_t pid);

int32 o_http_req_send_data( o_http_handle_t handle, char *data_buf, size_t data_len);
 


#define PROXY_VALUE_DATA        0x15

#define HTTP_QRY_NAME "http_extension"

#define O_HTTP_DEBUG_DISABLE    0
#define O_HTTP_DEBUG_LEVEL_1    1
#define O_HTTP_DEBUG_LEVEL_2    2
#define O_HTTP_DEBUG_LEVEL_5    5
#define O_HTTP_DEBUG_TRACE      10

typedef struct o_http_proxy_struct_tag
{
	unsigned char		proxy_server[4];
	unsigned short	proxy_port;
}o_http_proxy_struct;

/* General address */
typedef void o_sockaddr;


/* Socket types */
#define SOCK_STREAM     1       /* virtual circuit */
#define SOCK_DGRAM      2       /* datagram */

/* Address Family supported */
#define AF_INTRA  1
#define AF_INET   2

#define O_INADDR_ANY      0x00000000L

/* Error codes */
typedef enum { 
        O_ERR_SOCK_NO_ERROR = 0,
        O_ERR_SOCK_INVALID_ARGUMENT = -1,
        O_ERR_SOCK_WRITE_IN_PROGRESS = -2,
        O_ERR_SOCK_WRONG_TYPE = -3,
        O_ERR_SOCK_ADDR_ALREADY_IN_USE = -4,
        O_ERR_SOCK_WRONG_STATE = -5,
        O_ERR_SOCK_READ_SHUTDOWN = -6,
        O_ERR_SOCK_WRITE_SHUTDOWN = -7,
        O_ERR_SOCK_ACCESS_DENIED = -8,
	O_ERR_SOCK_OUT_OF_RESOURCES = -9

} o_sock_error;

typedef enum {
    O_SOCK_OPT_SO_SECURE = 100,          /* set the socket to secure type */
    O_SOCK_OPT_IP_ADD_MEMBERSHIP,        /* Join the mutlicast group */
    O_SOCK_OPT_IP_DROP_MEMBERSHIP,       /* Leave the mutlicast group */
    O_SOCK_OPT_SO_REUSEADDR,             /* reuse of the local address in a bind */
    O_SOCK_OPT_SO_REUSEPORT              /* reuse of local address/port in a bind */

} o_sock_optname;

typedef enum {
    O_SOCK_LEVEL_SOL_SOCKET  = 0xffff,  /* socket level option */
    O_SOCK_LEVEL_IPPROTO_TCP = 6,       /* TCP level option */
    O_SOCK_LEVEL_IPPROTO_IP  = 7        /* IP Level option */
} o_sock_optlevel;



typedef int16 o_sock_descriptor; 

typedef struct {
        u_int16     ip_af;
        u_int16     ip_port;
        u_int32     ip_nethost;
} o_ip_addr_t;
        
/* IP multicast request */
typedef struct {
  o_ip_addr_t imr_multiaddr;       /* IP multicast address of the group */
  o_ip_addr_t imr_interface;       /* Local IP address of the interface */
} o_ip_mreq_t;

/* Socket events 
   WARNING! This event enum should match EXACTLY the o_xsocket_msg_type
   enum because the O-code nfy function passes the event value directly.
   Any change here must be reproduced on the other enum too.
   */
typedef enum { O_SOCK_EVENT_CONNECTED = 100,
        O_SOCK_EVENT_READ_NFY,
        O_SOCK_EVENT_WRITE_NFY,
        O_SOCK_EVENT_WRITE_FAILED,
        O_SOCK_EVENT_CONN_RESET_BY_PEER,
        O_SOCK_EVENT_CLOSED,
        O_SOCK_EVENT_CONNECTION_REFUSED,
        O_SOCK_EVENT_READ_SHUTDOWN,
        O_SOCK_EVENT_WRITE_SHUTDOWN
} o_sock_event;

/* IOCTL commands - USE with CAUTION !! */
typedef enum
{
  O_SOCK_IOCTL_MSGNOCOPY       = 200,   /* To support MSG_NOCOPY in recv/recvfrom() */
  O_SOCK_IOCTL_RELEASE_BUFFER           /* To release the socket buffer */
}o_sock_ioctl_commands;

/* An illegal descriptor is negative, and not equal to 0, as handles are */

#define ILLEGAL_DESCRIPTOR -1

/* 
 * Notify function used for notification from the Socket Library to
 * the native clients
 */

typedef void (socket_nfy_fct)(o_sock_descriptor sd, o_sock_event event);

/*
 * Initialization functions
 */

void o_sock_extension_init_1(void);
void o_sock_extension_init_2(void);

/* 
 * Native function calls
 */

o_sock_descriptor o_sock_create(int af, int type, int protocol, socket_nfy_fct* nfy_fct);
o_sock_error o_sock_connect(o_sock_descriptor sd, const o_sockaddr* addr, size_t addr_len);
o_sock_error o_sock_getpeername(o_sock_descriptor sd, o_sockaddr* addr, size_t* addr_len);
o_sock_error o_sock_close(o_sock_descriptor sd);
o_sock_error o_sock_bind(o_sock_descriptor sd, const o_sockaddr* addr, size_t addr_len);
o_sock_descriptor o_sock_accept(o_sock_descriptor sd);
int o_sock_read(o_sock_descriptor sd, void* buffer, size_t len);
o_sock_error o_sock_write(o_sock_descriptor sd, const void* buffer, size_t len);
int o_sock_recvfrom(o_sock_descriptor sd, void* buffer, size_t len, o_sockaddr* from, size_t* from_len);
o_sock_error o_sock_sendto(o_sock_descriptor sd, const void* buffer, size_t len, const o_sockaddr* dest, size_t dest_len);
o_sock_error o_sock_getsockopt(o_sock_descriptor sd, o_sock_optlevel level, o_sock_optname optname, void *optval, size_t *optlen);
o_sock_error o_sock_setsockopt(o_sock_descriptor sd, o_sock_optlevel level, o_sock_optname optname, void *optval, size_t optlen);
o_sock_descriptor o_sock_create_socket_from_ssl_session(int sslid, socket_nfy_fct* nfy);
o_sock_error o_sock_ioctl(o_sock_descriptor sd, o_sock_ioctl_commands cmd, void *argument);



typedef enum {
        O_LINK_EVENT_LINKUP = 64,
        O_LINK_EVENT_LINKDOWN
} o_link_event;

typedef void o_link_nfy_fct(o_link_event event, short cond);

#define O_LINK_SEC_DENIED       NULL

typedef struct {
        void* (*open_request)(o_link_type link_type, char* options, u_int32 *timeout);
        bool  (*close_request)(void);
        void  (*app_started)(int app_number, int argc, char** argv, secure_attb *attb, bool is_popup);
        void  (*app_exited)(void);
        void  (*report_bringup)(bool success);
        void  (*report_bringdown)(void);
        bool  (*is_same_link)(char* options);
        bool  (*link_in_use)(void);
} link_security_t;

/* Native interface */
o_link_error o_link_open(o_link_type linktype, char* linkname, char* linkoptions, u_int32 timeout, o_link_nfy_fct *nfy);

/* aurbansk pr2022958 */
o_link_error o_link_open_with_owner(o_link_type linktype, char* linkname, \
                                    char* linkoptions, \
                                    u_int32 timeout, 
                                    o_link_nfy_fct *nfy, u_int32 \
/* aurbansk end of pr 2022958*/     link_producer_id, u_int32 link_app_id);


o_link_error o_link_close(void);
unsigned int o_link_get_num_links(void);
o_link_error o_link_get_link(unsigned int link_number, o_link_type *link_type_mask, char* link_name);


/* Security interface */
void o_link_register_security_module(char* link_name, o_link_type link_type, link_security_t *link_sec, long version);



/* System Query & Control Interface */

typedef struct {
        u_int32          version;
        u_int32          capabilities;
} o_link_sys_desc_t;


typedef struct {
        u_int32          type_mask;
        u_int32          state;
} o_link_state_t;

typedef struct {
  u_int32 link_sec_type;     /* enabled or disabled ? */
  char username[O_LINK_SEC_NAME_LEN];
  char password[O_LINK_SEC_NAME_LEN];
} o_link_auth_attributes_t;



 /* AU mods for LINK USER */
typedef enum {
        O_LINK_STATE_CLOSED,
        O_LINK_STATE_OPENING,
        O_LINK_STATE_OPEN,
        O_LINK_STATE_CLOSING,
        O_LINK_STATE_CHANGING,
        O_LINK_STATE_ILLEGAL
} _link_state;


 typedef  _link_state o_opened_link_state;


 typedef struct o_link_params
 {
   o_link_type linktype;
   char *linkname;
   char *linkoptions;
   u_int32 timeout;
   u_int32 link_producer_id;
   u_int32 link_app_id;
 } o_link_params_t;

typedef void (* o_link_state_nfy_fct_t)(o_opened_link_state state, o_link_params_t * link_params_struct_p);

void o_link_register_link_user(o_link_state_nfy_fct_t link_user_nfy_fct);


/* AU */


/* Constants */

#define O_SESSION_SUCCESS					0
#define O_SESSION_ERROR_GENERIC					-1
#define O_SESSION_ERROR_INVALID_HANDLE				-2
#define O_SESSION_ERROR_INVALID_NUMBER				-3
#define O_SESSION_ERROR_TABLE_OVERFLOW				-5
#define O_SESSION_ERROR_NAME_TOO_LONG				-6

#define MSG_TYPE_SESSION_OPENED					200
#define MSG_TYPE_SESSION_CLOSED					201

#define O_SESSION_STATUS_SESSION_OPENED				1
#define O_SESSION_STATUS_SESSION_CLOSED				2
#define O_SESSION_STATUS_LINK_DISCONNECTED			3
#define O_SESSION_STATUS_APP_EXITED				4


#define O_SESSION_SECURITY_SUCCESS				0
#define O_SESSION_SECURITY_ERROR				-1

#define O_SECURITY_MODULE_NAME_MAX_LEN				32


/* The following are the states for the session manager */
typedef enum
{
    OSM_STATE_IDLE = 0,
    OSM_STATE_LINK_CONNECTING,
    OSM_STATE_SESSION_AUTHENTICATING,
    OSM_STATE_SESSION_OPEN,
    OSM_STATE_LINK_DISCONNECTING,
    OSM_STATE_PROTOCOLS_CLOSING,
    OSM_MAX_STATE
} osm_state_t ;

/* The following are the events that the session manager can receive */
typedef enum
{
    OSM_EVENT_OPEN_SESSION = 0,
    OSM_EVENT_LINK_CONNECTED,
    OSM_EVENT_SESSION_AUTHENTICATED,
    OSM_EVENT_AUTHENTICATION_FAILED,
    OSM_EVENT_CLOSE_SESSION,
    OSM_EVENT_LINK_DISCONNECTED,
    OSM_EVENT_PROTOCOLS_CLOSED,
    OSM_MAX_EVENT

} osm_event_t ;

/* Type definitions */

typedef handle_t o_session_handle;

typedef void (*session_notify_fct)( o_session_handle handle, 
	int32 status,
	int32 condition);

typedef void (*session_open_fct)( o_session_handle handle, 
	const void *options ) ;

typedef void (*session_close_fct)( o_session_handle handle );

typedef int32 (*session_change_options_fct)( o_session_handle handle, 
	const void *options ) ;

typedef int32 (*session_secure_transaction_fct)( u_int32 protocol,
	o_session_handle handle, u_int32 flags, const void *tag ) ;

typedef int32 (*session_secure_transaction_cleanup_fct)( u_int32 protocol,
	o_session_handle handle, const void *tag ) ;

typedef void (*session_security_notify_fct)( int32 status,
	int32 condition ) ;


/* the following are the link types */
#define PPP_TYPE		0x0001
#define CABLE_MODEM_TYPE	0x0002


#define OSM_ONLINE_LINK_MAX_LEN		64
#define OSM_LINK_DATA_MAX_LEN		32

/* The following is used to pass the condition to app in a msg. */
#define ONLINE_COND info.l[1]
#define OSM_NO_COND			0

#define OSM_NETWORK_SUCCESS		0
#define OSM_NETWORK_ERROR		1

#define OSM_CLEANUP_COMPLETE		0
#define OSM_CLEANUP_IN_PROGRESS		1

#define OSM_SESSION_OPEN		200
#define OSM_SESSION_CLOSED		201

#define OPTV_OSM_CLASS		OPTV_PROGRAM_CLASS	

typedef osm_event_t (*link_bringup_fun)(char* link_data, int timeout) ;
typedef osm_event_t (*link_bringdown_fun)(void) ;
typedef osm_event_t (*session_authenticate_fun)(void) ;
typedef int (*online_protocol_cleanup_fun)(int tag) ;
typedef int (*network_session_open_fun)(void) ;
typedef int (*network_session_close_fun)(void) ;
typedef void (*notify_fun)(int event, long cond) ;

int o_online_open_session( char* online_link, char* session_data, 
    int timeout, notify_fun notify );
int o_online_close_session( void ) ;

void osm_send_event( osm_event_t event, long condition ) ;
osm_state_t osm_get_state( void ) ;

int osm_register_session_security( char* online_link, 
    session_authenticate_fun f1, network_session_open_fun f2, 
    network_session_close_fun f3 ) ;
    
int osm_register_link_interface( int link_type, char* online_link, 
    link_bringup_fun f1, link_bringdown_fun f2 ) ;

int osm_register_online_protocol( online_protocol_cleanup_fun f ) ;

void osm_callback_all_conns_closed(int tag) ;



#define O_CONN_SEC_FLAG_SOCKET_TCP     1
#define O_CONN_SEC_FLAG_SOCKET_UDP     2
#define O_CONN_SEC_FLAG_HTTP           4
#define O_CONN_SEC_FLAG_DNS            8   /* for DNS */
#define O_CONN_SEC_FLAG_SSL            16  /* for SSL */

void o_connectivity_set_protocol_access( u_int32 protocol_mask, bool enable );
bool o_connectivity_is_protocol_access_enabled( u_int32 protocol );


/* For External BSD Network */

#define O_EBN_MAX_NUM_SOCKETS	20	

typedef void    o_ebn_socket_config_t;
typedef struct  {
        int     l_onoff;        /* nonzero to indicate active */
        int     l_linger;       /* linger timeout */
}       o_ebn_socket_linger;

typedef struct  {
        int     socket;         /* socket descriptor */
        u_int16 events;         /* requested events */
        u_int16 revents;        /* returned events */
}       o_ebn_socket_pollfd;


typedef struct {
        int (*ebn_socket_socketpair)(int, int, int, int *, int *);
        int (*ebn_socket_create)(int, int, int, int *);
        int (*ebn_socket_ioctl)(int, int, void *, int *);
        int (*ebn_socket_setsockopt)(int, int, int, const void *, int, int *);
        int (*ebn_socket_getsockopt)(int, int, int, const void *, int *, int *);
        int (*ebn_socket_close)(int, int *);
        int (*ebn_socket_bind)(int, o_sockaddr *, size_t, int *);
        int (*ebn_socket_connect)(int, o_sockaddr *, size_t, int *);
        int (*ebn_socket_send)(int, void *, size_t, int *);
        int (*ebn_socket_sendto)(int, void *, size_t, o_sockaddr *, size_t, int *);
        int (*ebn_socket_recv)(int, void *, size_t, int *);
        int (*ebn_socket_recvfrom)(int, void *, size_t, o_sockaddr *, size_t *, int*);
        int (*ebn_socket_getsockname)(int, o_sockaddr *, size_t *, int *);
        int (*ebn_socket_getpeername)(int, o_sockaddr *, size_t *, int *);
        int (*ebn_socket_listen)(int, int, int *);
        int (*ebn_socket_accept)(int, o_sockaddr *, size_t *, int *);
        int (*ebn_socket_poll)(o_ebn_socket_pollfd *, unsigned int, int, int *);
}       o_ebn_socket_ftable_t;

/* IOCTL commands */
#define O_FIONBIO               0x5421  /* nonblocking command  */
#define O_FIOMSGNOCOPY          0x5422  /* for NO COPY recv/recvfrom */
#define O_FIORELEASEBUFFER      0x5423  /* for releasing socket buffer after NO COPY reads */

/* socket events */
#define O_EBN_SOCKET_READ_NOTIFY             ((u_int16)0x1)   /* read data available */
#define O_EBN_SOCKET_WRITE_NOTIFY            ((u_int16)0x2)   /* write data space available */
#define O_EBN_SOCKET_ACCEPT_NOTIFY           ((u_int16)0x4)   /* connection request awaits */
#define O_EBN_SOCKET_CONNECT_NOTIFY          ((u_int16)0x10)  /* connection completed */
#define O_EBN_SOCKET_EXCEPT_NOTIFY           ((u_int16)0x20)  /* exception has occurred */
#define O_EBN_SOCKET_RSHUTDOWN_NOTIFY        ((u_int16)0x40)  /* read direction shutdown by peer */
#define O_EBN_SOCKET_WSHUTDOWN_NOTIFY        ((u_int16)0x100) /* write direction shutdown by peer */
#define O_EBN_SOCKET_SENDQEMPTY_NOTIFY       ((u_int16)0x2000) /* socket send queue is empty */
/*****************/

/* Levels */
#define O_IPPROTO_IP    0  /* IP Level */
#define O_SOL_SOCKET    1  /* socket level for ebn_socket_setsockopt level */


/* Options */
#define O_SO_LINGER	         13 /* linger option for ebn_socket_setsockopt */
#define O_IP_ADD_MEMBERSHIP      35 /* Join the multicast group option */
#define O_IP_DROP_MEMBERSHIP     36 /* Leave the multicast group option */
#define O_SO_REUSEADDR           37 /* reuse the local address in a bind */
#define O_SO_REUSEPORT           38 /* reuse of local address/port in a bind */

/* abstraction layer function error code */
#define        O_EPERM                  1       /* Operation not permitted */
#define        O_ENOENT                 2       /* No such file or directory */
#define        O_ESRCH                  3       /* No such process */
#define        O_EINTR                  4       /* Interrupted system call */
#define        O_EIO                    5       /* I/O error */
#define        O_ENXIO                  6       /* No such device or address */
#define        O_E2BIG                  7       /* Arg list too long */
#define        O_ENOEXEC                8       /* Exec format error */
#define        O_EBADF                  9       /* Bad file number */
#define        O_ECHILD                 10      /* No child processes */
#define        O_EAGAIN                 11      /* Try again */
#define        O_ENOMEM                 12      /* Out of memory */
#define        O_EACCES                 13      /* Permission denied */
#define        O_EFAULT                 14      /* Bad address */
#define        O_ENOTBLK                15      /* Block device required */
#define        O_EBUSY                  16      /* Device or resource busy */
#define        O_EEXIST                 17      /* File exists */
#define        O_EXDEV                  18      /* Cross-device link */
#define        O_ENODEV                 19      /* No such device */
#define        O_ENOTDIR                20      /* Not a directory */
#define        O_EISDIR                 21      /* Is a directory */
#define        O_EINVAL                 22      /* Invalid argument */
#define        O_ENFILE                 23      /* File table overflow */
#define        O_EMFILE                 24      /* Too many open files */
#define        O_ENOTTY                 25      /* Not a typewriter */
#define        O_ETXTBSY                26      /* Text file busy */
#define        O_EFBIG                  27      /* File too large */
#define        O_ENOSPC                 28      /* No space left on device */
#define        O_ESPIPE                 29      /* Illegal seek */
#define        O_EROFS                  30      /* Read-only file system */
#define        O_EMLINK                 31      /* Too many links */
#define        O_EPIPE                  32      /* Broken pipe */
#define        O_EROFS                  30      /* Read-only file system */
#define        O_EMLINK                 31      /* Too many links */
#define        O_EPIPE                  32      /* Broken pipe */
#define        O_EDOM                   33      /* Math argument out of domain of func */
#define        O_ERANGE                 34      /* Math result not representable */
#define        O_EDEADLK                35      /* Resource deadlock would occur */
#define        O_ENAMETOOLONG           36      /* File name too long */
#define        O_ENOLCK                 37      /* No record locks available */
#define        O_ENOSYS                 38      /* Function not implemented */
#define        O_ENOTEMPTY              39      /* Directory not empty */
#define        O_ELOOP                  40      /* Too many symbolic links encountered */
#define        O_EWOULDBLOCK            O_EAGAIN        /* Operation would block */
#define        O_ENOMSG                 42      /* No message of desired type */
#define        O_EIDRM                  43      /* Identifier removed */
#define        O_ECHRNG                 44      /* Channel number out of range */
#define        O_EL2NSYNC               45      /* Level 2 not synchronized */
#define        O_EL3HLT                 46      /* Level 3 halted */
#define        O_EL3RST                 47      /* Level 3 reset */
#define        O_ELNRNG                 48      /* Link number out of range */
#define        O_EUNATCH                49      /* Protocol driver not attached */
#define        O_ENOCSI                 50      /* No CSI structure available */
#define        O_EL2HLT                 51      /* Level 2 halted */
#define        O_EBADE                  52      /* Invalid exchange */
#define        O_EBADR                  53      /* Invalid request descriptor */
#define        O_EXFULL                 54      /* Exchange full */
#define        O_ENOANO                 55      /* No anode */
#define        O_EBADRQC                56      /* Invalid request code */
#define        O_EBADSLT                57      /* Invalid slot */

#define        O_EDEADLOCK              O_EDEADLK

#define        O_EBFONT                 59      /* Bad font file format */
#define        O_ENOSTR                 60      /* Device not a stream */
#define        O_ENODATA                61      /* No data available */
#define        O_ETIME                  62      /* Timer expired */
#define        O_ENOSR                  63      /* Out of streams resources */
#define        O_ENONET                 64      /* Machine is not on the network */
#define        O_ENOPKG                 65      /* Package not installed */
#define        O_EREMOTE                66      /* Object is remote */
#define        O_ENOLINK                67      /* Link has been severed */
#define        O_EADV                   68      /* Advertise error */
#define        O_ESRMNT                 69      /* Srmount error */
#define        O_ECOMM                  70      /* Communication error on send */
#define        O_EPROTO                 71      /* Protocol error */
#define        O_EMULTIHOP              72      /* Multihop attempted */
#define        O_EDOTDOT                73      /* RFS specific error */
#define        O_EBADMSG                74      /* Not a data message */
#define        O_EOVERFLOW              75      /* Value too large for defined data type */
#define        O_ENOTUNIQ               76      /* Name not unique on network */
#define        O_EBADFD                 77      /* File descriptor in bad state */
#define        O_EREMCHG                78      /* Remote address changed */
#define        O_ELIBACC                79      /* Can not access a needed shared library */
#define        O_ELIBBAD                80      /* Accessing a corrupted shared library */
#define        O_ELIBSCN                81      /* .lib section in a.out corrupted */
#define        O_ELIBMAX                82      /* Attempting to link in too many shared libraries */
#define        O_ELIBEXEC               83      /* Cannot exec a shared library directly */
#define        O_EILSEQ                 84      /* Illegal byte sequence */
#define        O_ERESTART               85      /* Interrupted system call should be restarted */
#define        O_ESTRPIPE               86      /* Streams pipe error */
#define        O_EUSERS                 87      /* Too many users */
#define        O_ENOTSOCK               88      /* Socket operation on non-socket */
#define        O_EDESTADDRREQ           89      /* Destination address required */
#define        O_EMSGSIZE               90      /* Message too long */
#define        O_EPROTOTYPE             91      /* Protocol wrong type for socket */
#define        O_ENOPROTOOPT            92      /* Protocol not available */
#define        O_EPROTONOSUPPORT        93      /* Protocol not supported */
#define        O_ESOCKTNOSUPPORT        94      /* Socket type not supported */
#define        O_EOPNOTSUPP             95      /* Operation not supported on transport endpoint */
#define        O_EPFNOSUPPORT           96      /* Protocol family not supported */
#define        O_EAFNOSUPPORT           97      /* Address family not supported by protocol */
#define        O_EADDRINUSE             98      /* Address already in use */
#define        O_EADDRNOTAVAIL          99      /* Cannot assign requested address */
#define        O_ENETDOWN               100     /* Network is down */
#define        O_ENETUNREACH            101     /* Network is unreachable */
#define        O_ENETRESET              102     /* Network dropped connection because of reset */
#define        O_ECONNABORTED           103     /* Software caused connection abort */
#define        O_ECONNRESET             104     /* Connection reset by peer */
#define        O_ENOBUFS                105     /* No buffer space available */
#define        O_EISCONN                106     /* Transport endpoint is already connected */
#define        O_ENOTCONN               107     /* Transport endpoint is not connected */
#define        O_ESHUTDOWN              108     /* Cannot send after transport endpoint shutdown */
#define        O_ETOOMANYREFS           109     /* Too many references: cannot splice */
#define        O_ETIMEDOUT              110     /* Connection timed out */
#define        O_ECONNREFUSED           111     /* Connection refused */
#define        O_EHOSTDOWN              112     /* Host is down */
#define        O_EHOSTUNREACH           113     /* No route to host */
#define        O_EALREADY               114     /* Operation already in progress */
#define        O_EINPROGRESS            115     /* Operation now in progress */
#define        O_ESTALE                 116     /* Stale NFS file handle */
#define        O_EUCLEAN                117     /* Structure needs cleaning */
#define        O_ENOTNAM                118     /* Not a XENIX named type file */
#define        O_ENAVAIL                119     /* No XENIX semaphores available */
#define        O_EISNAM                 120     /* Is a named type file */
#define        O_EREMOTEIO              121     /* Remote I/O error */
#define        O_EDQUOT                 122     /* Quota exceeded */
#define        O_ENOMEDIUM              123     /* No medium found */
#define        O_EMEDIUMTYPE            124     /* Wrong medium type */
/***********************************************************************************************/

/* Function prototypes */
int     o_ebn_socket_al_register(o_ebn_socket_ftable_t *p_ebn_socket_ftable);
int ebn_socket_init(o_ebn_socket_config_t *config);

int o_ebn_socket_get_interface(o_ebn_socket_ftable_t *p_ebn_socket_ftable);


/* For External BSD Network */

typedef int     o_ebn_link_id;
typedef void    o_ebn_link_private_data_t;

typedef struct  __o_ebn_link_ftable_t
{
        int (*ebn_link_bringup)(o_ebn_link_private_data_t       *, void *, u_int32);
        int (*ebn_link_bringdown)(o_ebn_link_private_data_t     *);
}       o_ebn_link_ftable_t;

typedef enum    {
        O_EBN_LINK_EVENT_LINKUP,
        O_EBN_LINK_EVENT_LINKDOWN
}       o_ebn_link_event_t;

typedef int     o_ebn_link_condition_t;


o_ebn_link_id   o_ebn_link_al_register( o_link_type link_type,
                        o_ebn_link_ftable_t     *p_ebn_link_ftable,
                        o_ebn_link_private_data_t       *private_data_p);

void    o_ebn_link_event_notify( o_ebn_link_id  link_id,
                        o_ebn_link_event_t      event,
                        o_ebn_link_condition_t  condition);



/***********************************
 * System query and control 
 ***********************************/

#define  DNS_QRY_NAME                                   "domain_name_resolver"

#define O_DNS_NAME_SERVER_IPV4                          1
#define O_DNS_DOMAIN_NAME                               2


/*****************************************
 * Data structures to be used for SQ & C 
 ******************************************/

typedef struct 
{
  unsigned long name_server1;                         /* IP address of name server 1 Ex: 0a004011*/
  unsigned long name_server2;                         /* IP address of name server 2 Ex: 0a004012*/
}o_dns_nameservers_ipv4;

typedef struct 
{
  int domain_name_length;                             /* Length of the domain name. Ex: 10 */
  char domain_name[256];                              /* Domain Name. Ex: opentv.com */ 
}o_dns_domain_name;                        





/*
 * Data Types
 */ 

/* 
 * o_dns_status_t: status of a request
 */
typedef enum 
{
  O_DNS_S_OK=0,                 /* Everything is OK!                    */
  O_DNS_S_OUT_OF_RESOURCES,     /* Out of resources                     */
  O_DNS_S_TIMEOUT,              /* Query timed out                      */
  O_DNS_S_INVALID_INPUT,        /* Input domain name is invalid         */
  O_DNS_S_PROTOCOL_ERROR,       /* Error in responses from the server   */
  O_DNS_S_ACCESS_DENIED,        /* Insufficient privileges              */ 
  O_DNS_S_NODOMAIN = 300        /* No such domain name                  */
} o_dns_status_t;

#define o_dns_status o_dns_status_t



/*******************************
 * Data Types
 ******************************/

/* DNS events 
   WARNING! This event enum should match EXACTLY the o_dns_message
   enum because the O-code nfy function passes the event value directly.
   Any change here must be reproduced on the other enum too.
   */

typedef enum 
{ 
  O_DNS_EVENT_REPLY = 300,
 /* AU cr2019400 */
 /* O_DNS_EVENT_REQUEST_ABORTED (301) is used for HPK only. Therefore, it is not included */
 /* into o_dns_message enum.                                                      */ 
  O_DNS_EVENT_REQUEST_ABORTED = 301
  
} o_dns_event;


/*******************************
 * Function Declarations 
 ******************************/

/* 
 * Notify function used for notification from the name resolver Library to
 * the native clients
 */

typedef void (dns_nfy_fct)(o_dns_event dns_event, const void *tag, o_dns_status dns_status );


/*
 * Initialization functions
 */

void o_dns_init(void);

/* 
 * Native function calls
 */

extern o_dns_status o_dns_get_host_by_name(const char *host_name,size_t host_name_len, void *addr, size_t *addr_len, const void *tag, dns_nfy_fct* nfy_fct);


   /* aurbansk cr2019400 */
extern o_dns_status  o_dns_abort_request(const void * tag);


/*******************************
 * Data Types
 ******************************/

/* SSL status - That can be returned by the SSL library to the client */

typedef enum 
{
  O_SSL_S_OK=0,		                     /* Everything is OK! */
  O_SSL_S_OK_NO_RESUMPTION_ALLOWED = 1,      /* Session is opened, but session resumption is not allowed */
  O_SSL_S_OUT_OF_RESOURCES = -10,            /* Out of resources */
  O_SSL_S_PROTOCOL_ERROR = -11,              /* Protocol error during handshake */
  O_SSL_S_CIPHER_ERROR = -12,                /* a cipher error */ 
  O_SSL_S_DIGEST_ERROR = -13,                /* a digest error */
  O_SSL_S_INVALID_ARGUMENT = -14,            /* An invalid argument */
  O_SSL_S_CERTIFICATE_ERROR = -15,           /* Bad certificate, no certificate or unsupported certificate type */
  O_SSL_S_PUBLIC_KEY_ERROR = -16             /* A key exchange error */
  
} o_ssl_status;






/*****************************
 * Header Files
 ****************************/


/******************************
 *  #defines
 *****************************/
#define ILLEGAL_SSL_ID         0

/*******************************
 * Data Types
 ******************************/

/* SSL ID */

typedef int o_ssl_session_id;

/* SSL events 
   WARNING! This event enum should match EXACTLY the o_ssl_message
   enum because the O-code nfy function passes the event value directly.
   Any change here must be reproduced on the other enum too.
   */

typedef enum 
{ 
  O_SSL_EVENT_SESSION_OPENED = 400,
  O_SSL_EVENT_SESSION_CLOSED = 401,
  O_SSL_EVENT_CERT_FILE_REHASHED = 402,
  O_SSL_EVENT_CERT_FILE_REHASH_FAILED = 403

} o_ssl_event;


/* o_ssl_init_config_t - holds the initialization parameter for SSL extension*/

typedef struct
{

  unsigned short num_of_ciphersuites;       /* number of cipher suites to be initialized */
  char           *ssl_certificate_path;     /* Certificate path */

}o_ssl_init_config_t;


/******************************** 
 *   Function Declarations 
 ********************************/

/* 
 * Notify function used for notification from the SSL Library to
 * the native clients
 */

typedef void (ssl_nfy_fct)(o_ssl_session_id sslid, o_ssl_event ssl_event, const void *tag, o_ssl_status ssl_status );


/*******************************
 * Initialization functions
 *******************************/

void o_sslext_extension_init(o_ssl_init_config_t *ssl_arg);

/* Cipher init Functions */

/* NULL cipher */
void o_ssl_null_with_null_null_init(void);

/* NULL cipher with RSA key exchange */
void o_ssl_rsa_with_null_md5_init(void);
void o_ssl_rsa_with_null_sha_init(void);

/* RSA key exchange */
void o_ssl_rsa_with_rc4_40_md5_init(void);
void o_ssl_rsa_with_rc4_128_md5_init(void);
void o_ssl_rsa_with_rc4_128_sha_init(void);
void o_ssl_rsa_with_rc2_40_md5_init(void);
void o_ssl_rsa_with_des40_sha_init(void);
void o_ssl_rsa_with_des_sha_init(void);
void o_ssl_rsa_with_3des_sha_init(void);

/* Ephemeral Diffie-Hellman key exchnage with RSA signatures */
void o_ssl_dhe_rsa_with_des40_sha_init(void);
void o_ssl_dhe_rsa_with_des_sha_init(void);
void o_ssl_dhe_rsa_with_3des_sha_init(void);


/******************************* 
 * Native function calls
 ******************************/
o_ssl_status o_ssl_session_close( o_ssl_session_id sslid);

o_ssl_session_id  o_ssl_session_open( const char *host_name, size_t host_name_len, const void *addr, size_t addr_len, const void *tag, ssl_nfy_fct *ssl_notify_function);

o_ssl_status o_ssl_rehash_certificate_file( ssl_nfy_fct *ssl_notify_function);
o_ssl_status o_ssl_get_certificate_path(char *cert_file_path, size_t path_len);


/*******************************
 * Historic Values
 ******************************/
#define ILLEGAL_SSLID          ILLEGAL_SSL_ID





/***********************************
 * System query and control 
 ***********************************/

#define SSL_QRY_NAME                                   "ssl_extension"

#define	O_SSL_DISABLE_DEBUG				0
#define	O_SSL_DEBUG_LEVEL_1				1
#define	O_SSL_DEBUG_LEVEL_2				2
#define	O_SSL_DEBUG_LEVEL_3				3
#define	O_SSL_DEBUG_LEVEL_4				4


 
/*******************************************************************************
 * GNP definitions
 *******************************************************************************/

#define	GNP_TRACK_LINK_STATS		  	        0x256
#define	GNP_LINK_STATS				        0x257 
#define GNP_GET_DHCP_DATA				0x258

#define	O_GNP_DISABLE_DEBUG				0
#define O_GNP_DEBUG_LEVEL_0                             O_GNP_DISABLE_DEBUG
#define	O_GNP_DEBUG_LEVEL_1				1
#define	O_GNP_DEBUG_LEVEL_2				2
#define	O_GNP_DEBUG_LEVEL_3				3
#define	O_GNP_DEBUG_PKT_TRACE				4

#define	O_GNP_STATS_ON					1
#define	O_GNP_STATS_OFF					2
#define	O_GNP_STATS_RESET				3

#define MAX_ENTRIES_PER_DHCP_OPTION		        4
#define MAX_LEN_OF_DHCP_NAME			        256


/**************************************************************************************
 * Data structures to be used for SQ & C of the GNP link.
 **************************************************************************************/


struct server_identifier {

  unsigned long server_addr;       /* IP address of the DHCP server */
};

struct subnet_mask {
  unsigned char	netmask[4];	  /* subnet mask */
};

struct lease_time {
  unsigned long	 leasetime;	  /* Time Offset from UTC in seconds */
};


struct host_name_options {
  unsigned long host_name_length;  	   /* Number of bytes in name */
  char host_name[MAX_LEN_OF_DHCP_NAME];    /* Name of the client */
};				           /* NOT null terminated */

struct domain_name_options {
  unsigned long domain_name_length;  	   /* Number of bytes in name */
  char domain_name[MAX_LEN_OF_DHCP_NAME];  /* Domain name */
};				           /* NOT null terminated */



/* This data type is used to retrieve the information received from the DHCP server */
typedef struct {

  unsigned long                     client_addr;     /* Clients IP address */
  struct	server_identifier		server_id;
  struct 	subnet_mask			net_mask;
  struct	lease_time			time;
  struct	host_name_options		host_opts;
  struct	domain_name_options		domain_opts;
  unsigned long      router_addr;
} o_gnp_dhcp_options;


/* This data type is used for starting and stopping the collection of link statistics.... */
typedef struct
{
	unsigned int	track_status;
} o_gnp_stats_track_struct;

/* This data type is used for collecting the link statistics */
typedef struct
{
	unsigned	long	n_pkts_sent;
	unsigned	long	n_pkts_rcvd;
	unsigned	long	n_pkts_dropd;
	unsigned	long	n_bytes_sent;
	unsigned	long	n_bytes_rcvd;
	unsigned	long	n_bytes_dropd;
} o_gnp_link_statistics;


/*
 * Condition codes passed when the GNP link is either disconnected
 * or could not be  brought up.
 */

typedef enum
{
	O_GNPLINK_COND_NO_ERROR = 0,		        /* No error */
	O_GNPLINK_COND_DEVICE_ERROR = -1,		/* some hardware failure */
	O_GNPLINK_COND_CARRIER_LOST = -2,		/* if the cable is removed */
	O_GNPLINK_COND_OUT_OF_MEMORY = -3,		/* if packet allocation fails */
	O_GNPLINK_COND_IDLE_TERMINATE = -4,              /* Link Idle, Terminate... */
	O_GNPLINK_COND_DHCP_ERROR = -5 /* DHCP internal error */

} o_gnplink_cond;




/*****************************
*       Header Files
*****************************/






/*****************************
* # defines
*****************************/

#define O_GNP_DRV_DEFAULT_MTU		  1500		/* default mtu */

/*****************************
*  Driver Data Types 
******************************/

/* Events notified by the driver to GNP link */
typedef enum
{
	O_GNP_DRV_EVENT_READ = 1,				/* when there is a packet to be read */
	O_GNP_DRV_EVENT_PKTS_DROPPED = 2,		/* when a packet is dropped by Driver */
	O_GNP_DRV_EVENT_DEVICE_OPENED = 3,		/* when the device is Opened */
	O_GNP_DRV_EVENT_DEVICE_CLOSED = 4,		/* when the device is closed */
	O_GNP_DRV_EVENT_MAC_ADDRESS_CHANGED = 5         /* when the MAC address of the device is changed */
} o_gnp_drv_to_gnp_event_t;

/* Conditions notified by the driver to GNP */
typedef enum
{
	O_GNP_DRV_COND_NO_ERROR = 0,			/* No error */
	O_GNP_DRV_COND_DEVICE_ERROR = -1,		/* some hardware failure */
	O_GNP_DRV_COND_CARRIER_LOST = -2,		/* if the cable is removed */
	O_GNP_DRV_COND_OUT_OF_MEMORY = -3,   	/* if packet allocation fails */
	O_GNP_DRV_COND_IDLE_TERMINATE= -4      /* Link idle, terminate ... */

} o_gnp_drv_to_gnp_cond_t;

typedef enum {
  O_GNP_DATA_LINK_IEEE_802_2 =1,
  O_GNP_DATA_LINK_DIX =2
} o_gnp_data_link_layer_t;

typedef enum {
	O_GNP_IOCNORMAL,       /* accept broadcast and specific */
	O_GNP_IOCPROMISC,      /* accept all undamaged packets */
	O_GNP_IOCALL,          /* accept ALL packets */
	O_GNP_IOADDMULTI,      /* add multicast address */
	O_GNP_IODELMULTI       /* delete multicast address */
} o_gnp_ioctl_t;

/* packet data type */
typedef void o_gnp_packet ;

/* Driver function table */
typedef struct {
	void			(*gnp_drv_init) (void);
	void			(*gnp_drv_open) (void *driver_data);
	void			(*gnp_drv_close)(void);
    o_gnp_packet *  (*gnp_drv_read) (void);
    void            (*gnp_drv_activate)(void); 
/* #ifdef O_GNP_IOCTL */
	void (*gnp_drv_ioctl)(o_gnp_ioctl_t opt, char * addr, int addr_len);
/* #endif */
} o_gnp_drv_ftable_t;


/* Type for the driver's identifier */

typedef int o_gnp_driver_id_t;

/*********************************************************
*  OpenTV Function declarations - Called by the driver, docsis_scm extension.
**********************************************************/

o_gnp_driver_id_t o_gnp_drv_driver_register(o_gnp_drv_ftable_t  *drv_fn_table, size_t mtu, size_t header_reserved_size, size_t trailer_reserved_size, char mac_address[6],o_link_type link);

char * o_gnp_drv_get_data_ptr_of_packet(o_gnp_packet *packet);

size_t o_gnp_drv_get_data_length_of_packet(o_gnp_packet *packet);

void o_gnp_drv_set_data_ptr_offset_of_packet(o_gnp_packet *packet, unsigned int offset);

void o_gnp_drv_set_data_length_of_packet(o_gnp_packet *packet, size_t size_of_actual_data);

o_gnp_packet * o_gnp_drv_packet_allocate(size_t size_to_allocate, o_gnp_driver_id_t link_id);

void o_gnp_drv_packet_free(o_gnp_packet *ptr_to_packet);

o_gnp_packet * o_gnp_drv_packet_get(o_gnp_driver_id_t link_id );

void o_gnp_drv_to_gnp_event_notify( o_gnp_drv_to_gnp_event_t drv_event, int32 data, o_gnp_driver_id_t link_id);

typedef struct _o_ipstack_heap_t
{
    void *       heap_ptr;
    unsigned int heap_size;
} o_ipstack_heap_t;
void o_ipstack_allocate_heap(o_ipstack_heap_t * heap_cnf_ptr);



/******************************
 * Data Types
 *****************************/
typedef enum  {
  O_DHCP_HTYPE_10MB_ETHER = 1,	/* Type 1 = 10Mb Ethernet */
  O_DHCP_HTYPE_CHAOS = 5,	/* Type 5 = Chaos */
  O_DHCP_HTYPE_IEEE_802 = 6,	/* Type 6 = IEEE 802 Networks */
  O_DHCP_HTYPE_ATM = 16		/* Type 16 = Asynchronous Transfer Mode */ 
}o_dhcp_htype;


typedef struct {
  o_dhcp_htype	type;		/* Hardware type */
  unsigned char	addr_len;	/* Number of bytes in address */
  unsigned char	*address;	/* Hardware address */
  unsigned char	req_list_len;	/* Number of parameters requested */
  unsigned char	*param_req;	/* Array of requested parameters */
} o_dhcp_input;


typedef struct {
  u_int32       client_addr;           /* Clients IP address */
  struct	server_identifier		server_id;
  struct 	subnet_mask			net_mask;
  struct	lease_time			time;
  struct	host_name_options		host_opts;
  struct	domain_name_options		domain_opts;
  u_int32       router_addr;         

} o_dhcp_output;

typedef struct{
  o_dhcp_input *input;
  o_dhcp_output *output;
  void *driver_data;
} o_gnp_bringup_args_t;

/********************************
 * Functions
 *******************************/
int o_dhcp_get_dns_nameservers(o_link_type link, void * pPtr, size_t * pPsze, int i);



typedef struct{
  o_gnp_data_link_layer_t data_type;
} o_ethernet_config_t;

void o_ethernet_extension_init (o_ethernet_config_t  *params);


 

/***********************************
 * # defines
 ***********************************/
#define	ETHERNET_QRY_NAME			"ethernet_extension"
#define ETHERNET_DRIVER             "ethernet"


/***********************************
 * Data Types
 ***********************************/
/* This data type is used for GET/SET the MAC address using SQ & C*/
typedef struct
{
  unsigned char mac_addr[6];
} o_ethernet_attributes;

typedef struct 
{
  char ethernet_drv_desc[50];
}o_ethernet_drv_sys_desc;




			/* broadcast network structure */

typedef struct	_broadcast_network_t
{
	GENERIC_NETWORK;
	int		(*stream_pid_mapper)( struct _tr_address_t *transport_address,
							bool activity, o_stream_t type, unsigned long logical_id );
} broadcast_network_t;

			/* broadcast medium structure */

typedef	enum
{
	LINK_BUSY = -1, LINK_DOWN = 0, LINK_UP = 1

} link_status_t;

typedef struct	_broadcast_medium_t
{
	GENERIC_LINK_T;

	addr_cond_t		(*addr_cmp)( struct _tr_address_t *newaddr,
									struct _tr_address_t *existing );
	void 			(*connect)( struct _tr_address_t *address );
	void 			(*disconnect)( struct _tr_address_t *address );
	link_status_t 	(*get_status)( struct _tr_address_t *address );

	bool			(*set_filter)( bool enable, o_stream_t type, int id );
	bool			(*control_filter)( bool enable, o_stream_t type, void *fr );
	int				(*get_stream_open_mode)( o_stream_t type, int id );

} broadcast_medium_t;

typedef struct _filter_buffer
{
	voidF					buffer_ptr;
	u_int32					buffer_size;

} filter_buffer;

typedef enum
{
	TRANSMISSION_OVERFLOW = 1,

	ACCESS_ERROR = 5, ACCESS_SUSPENDED, ACCESS_GRANTED,
	TRANSPORT_DOWN

} bc_link_cond_t;


			/* teletext filter defines and types */
typedef enum
{
	O_TLTXT_STREAM_MODE_INVALID,
	O_TLTXT_STREAM_MODE_STB,
	O_TLTXT_STREAM_MODE_VBI

} o_tltxt_stream_mode_t;

typedef struct
{
	u_int32		request_size;
	void		*request;

} o_tltxt_filter_enable_t;

typedef struct
{
	u_int32		request_tag;

} o_tltxt_filter_disable_t;


			/* broadcast cstack init */

cstack_t *	brdcast_init( medium_id_t brdlink, int bc_priority,
								size_t stack_size, size_t queue_size );


	/* notify function called back on link conditions */

extern void	bc_link_notify( bc_link_cond_t condition,
							o_stream_t type, void *fr );




int data_decompress_no_check(voidF decompression_output_buffer, 
                    voidF compressed_data_ptr);



extern voidF locate_module_in_flash (charF appl_name, charF mod_name,                         
                                     u_int32 requester_prod_id, u_int32 requester_app_id);
extern int flash_application_name_search(charF name);



#ifdef RAMFS_SIZE2

typedef u_int16 sec_bytes;  /*sector number*/
typedef u_int32 fsize_size; /*filesize */

#else

typedef u_int8 sec_bytes;   /*sector number*/
typedef u_int16 fsize_size; /*filesize */

#endif

/* structure of ram_fsys_init */

int	ram_fsys_init( char *pathname, int filesys_id, char d_name[20], voidF where, size_t ramsize, size_t secsize);


/* structure of read and write routines and ee_filesys_init */

typedef u_int16 (*ee_rw)(u_int16 address, voidF buffer, u_int16 count,
		                void* private);

int	ee_filesys_init( char *pathname, int filesys_id, char d_name[20], size_t eesize, size_t secsize, ee_rw ee_r, ee_rw ee_w, void* rw_priv);


#define	MAX_DISKNAME_LEN	16

/*
 *	Data structure to describe a Block.
 */
typedef struct _fm_block_info 
{
	size_t		block_size;				/* Size of the block in number of bytes. */
	u_int8		*start_address;			/* Starting address of the block. */
} fm_block_info;

/*
 *  Data structure to describe Flash memory file system.
 */
typedef struct	_fm_disk_info
{
	char			disk_name[MAX_DISKNAME_LEN];		/* The name of the disk. */
	unsigned char	filesys_id;							/* The file system id. */
	size_t			sector_size;						/* Sector size. */
	unsigned short 	num_blks;							/* Number of blocks. */
	fm_block_info	*blks;								/* The blocks. */

	/* Functions to read, write and erase a block. */
	size_t			(*block_read_data) (u_int8 *addr, size_t count, voidF buffer);
	size_t			(*block_write_data) (u_int8 *addr,	size_t length, voidF buffer);
	int	    		(*block_erase) (u_int8 *start_addr, size_t block_size);
} fm_disk_info;


extern int fm_file_sys_init (char *path_name, fm_disk_info *fmdisk);



#define SCD_ATR_MAX_LENGTH 32

#define SC_INVALID_ID -1
#define SC_ID_IN_VALID_RANGE(id) (((id>=0) && (id<MAX_SC_CARDS)))
#define SC_MODE_IN_VALID_RANGE(mode) (((mode==0) || (mode ==1)))
#define SC_HANDLE_IN_VALID_RANGE(sc) (((sc>=1) && (sc<=MAX_SC_CLIENTS)))

/*#define ILLEGAL_HANDLE 0*/

/* Smartcrd message type */

typedef enum 
{
    MSG_TYPE_SMART_CARD_RW_COMPLETED = 256,
    MSG_TYPE_SMART_CARD_SETPARAM_COMPLETED = 257,
    MSG_TYPE_SMART_CARD_POWERDOWN_COMPLETED = 258,
    MSG_TYPE_SMART_CARD_INSERTED = 259, 
    MSG_TYPE_SMART_CARD_REMOVED = 260, 
    MSG_TYPE_SMART_CARD_ERROR = 261, 
    MSG_TYPE_SMART_CARD_RESET = 262, 
    MSG_TYPE_SMART_CARD_MUTE = 263 
} scd_msg;

typedef u_int8 o_sc;

typedef enum 
{
    SCD_RW_COMPLETED, SCD_SETPARAM_COMPLETED, SCD_POWERDOWN_COMPLETED,  
    SCD_INSERTED, SCD_REMOVED, SCD_ERROR, SCD_RESET, SCD_MUTE	
} scd_condition;

/* Mask for communication parameter setting */
#define CONVENTION_MASK         0x001
#define PROTOCOL_MASK           0x002
#define FI_MASK                 0x004
#define DI_MASK                 0x008
#define PI1_MASK                0x010
#define PI2_MASK                0x020
#define II_MASK                 0x040
#define N_MASK                  0x080
#define TIMEOUT_MASK            0x100
#define RETRY_MASK              0x200

/* Smart Card Mode */
#define SC_OPEN_EXCLUSIVE 0
#define SC_OPEN_SHARED 1


/* Smart card communication parameters */
typedef struct {
    u_int8 convention;
    u_int8 protocol;
    u_int8 FI;  /* clock rate conversion rate */
    u_int8 DI;  /* bit rate adjustment factor */
    u_int8 PI1; /* programming voltage factor */
    u_int8 PI2; /* programming voltage factor */
    u_int8 II;  /* maximum programming current factor */
    u_int8 N;   /* extra guardtime */
    u_int8 *historical;
    u_int8 historical_length;
    u_int8 retry;
    u_int16 timeout;
} comm_params;

/* smart card slot registration structure */
typedef struct {
    int	scd_id;
    int (* scd_detect_card_presence)(int slot_id);
    int (* scd_get_comm_parameters)(int slot_id, comm_params *par);
    int (* scd_set_comm_parameters)(int slot_id, u_int16 parameter_mask, 
	comm_params par);
    int (* scd_rw) (int slot_id, char *out, unsigned int out_length, char *in, 
	unsigned int *in_length, bool direction);
    int (* scd_atr) (int id, char *buf);
    void (* scd_reset)(int id);
    int (* scd_power_down)(int id);
} scd_registration;

/* Implemented native Functions */
extern int o_sc_open(int sc_id, int mode, int (*sc_notify)(int id, scd_msg message)); 
extern int o_sc_close(o_sc sc);
extern int o_sc_lock(o_sc sc);
extern int o_sc_unlock(o_sc sc);

extern int o_sc_answer_to_reset(int sc_id, char *atr_buffer);

extern int o_sc_rw(o_sc sc, char *out, unsigned int out_length, char *in,
        unsigned int *in_length, bool direction);
extern int o_sc_reset(int sc_id);
extern int o_sc_detect_card_presence(int sc_id);
extern int o_sc_get_comm_parameters(o_sc sc, comm_params *par);
extern int o_sc_set_comm_parameters(o_sc sc, u_int16 mask, comm_params *par);

extern int scd_init(int num_cards, int num_clients);
extern int scd_register(const scd_registration *descriptor);
extern int scd_unregister(const scd_registration *descriptor);
extern int scd_notify(int scd_id, scd_condition condition);




typedef int o_power_on_t;

#define		POWER_ON_UNKNOWN		0
#define		POWER_ON_ALARM			1
#define		POWER_ON_FRONT_PANEL	2

typedef enum {
	SHUTDOWN_REQUEST = 0,
	SHUTDOWN_CANCEL,
	WAKEUP_BEFORE_SHUTDOWN
} o_notify_type;

/* wake up manager API */

typedef void (*o_shut_down_notify_fct_t)(handle_t , o_notify_type , unsigned long );

extern handle_t o_shut_down_notify_register(o_shut_down_notify_fct_t notify);
extern void o_shut_down_request(handle_t client, unsigned long reason);
extern int o_shut_down_cancel(handle_t client, unsigned long reason);
extern bool o_set_wake_up_time(handle_t client, date_t alarm_time);
extern void o_shutdown_notify_ack(handle_t client, o_notify_type);
extern o_power_on_t o_why_am_i_running(handle_t client);

/* power driver API */

typedef void (*power_on_at_fct_t)(date_t );
typedef void (*power_off_fct_t)(void);
typedef o_power_on_t (*power_on_by_fct_t)(void);

extern void o_power_driver_register(power_on_at_fct_t power_on_at,
			power_off_fct_t power_off, power_on_by_fct_t power_on_by);





/*********************************************************************
 * Definitions
 *********************************************************************/

#define NULL_PACKET_PID ((u_int16) 0x1fff)

#define CAPABILITY_DESCRAMBLING       ((u_int32) 0x00000001)
#define CAPABILITY_VIRTUAL_FILTERING  ((u_int32) 0x00000002)
#define CAPABILITY_HIGH_BIT_RATE      ((u_int32) 0x00000004)

#define BUFFER_CAP_INTERNAL_ALLOCATION     ((u_int32) 0x00000001)
#define BUFFER_CAP_HARDWARE_TRANSFER       ((u_int32) 0x00000002)
#define BUFFER_CAP_FIXED_SIZE_BUFFERRING   ((u_int32) 0x00000004)
#define BUFFER_CAP_ALLOCATED_BUFFER        ((u_int32) 0x00000008)

#define ILLEGAL_DEMUX_CHANNEL ((o_channel) -1)
#define ILLEGAL_DEMUX_FILTER  ((o_filter)  -1)

#define SECT_OFFS_TABLE_ID             0
#define SECT_OFFS_LENGTH               1
#define SECT_OFFS_TABLE_EXT_ID         3
#define SECT_OFFS_VERSION              5
#define SECT_OFFS_SECTION_NUMBER       6
#define SECT_OFFS_LAST_SECTION_NUMBER  7
#define SECT_OFFS_FIRST_PAYLOAD_WORD   8
#define SECT_OFFS_SECOND_PAYLOAD_WORD 10

#define FILTER_LEN_TABLE_ID              1
#define FILTER_LEN_TABLE_EXT_ID          5
#define FILTER_LEN_FIRST_PAYLOAD_WORD   10
#define FILTER_LEN_SECOND_PAYLOAD_WORD  12

typedef int o_channel;
typedef int o_filter;

typedef enum
{
   VIDEO_PES = 1,
	AUDIO_PES,
	SUBTITLE_PES,
	TELETEXT_PES
}  pes_t;

typedef enum
{
   PES_OVERFLOW      = 1,
   PES_NEW_DATA      = 3,
   PES_ACCESS_ERROR  = 5
}  pes_condition_t;

typedef enum
{
   SECT_AVAILABLE,
   SECT_ERROR,
   SECT_CRC_CHECKED
}  sect_condition_t;

typedef enum
{
   CHANNEL_DISABLE,
   CHANNEL_ENABLE,
   CHANNEL_RESET
}  channel_action_t;

typedef enum
{
   FILTER_DISABLE,
   FILTER_ENABLE
}  filter_action_t;

typedef struct _channel_nfy_t
{
   void*   section_nfy_tag;
   u_int8* buffer;
   size_t  buffer_size;
   size_t  skip;
   bool    check_crc;
}  channel_nfy_t;

typedef struct _channel_capability
{
	u_int32 buffering_type;
	size_t  buffer_size;
}  channel_capability;

typedef struct _pcr_t
{
   u_int32 pcr_base_1msb;
   u_int32 pcr_base_32lsb;
   u_int32 pcr_extension_9b;
}  pcr_t;

typedef struct _pts_t
{
   u_int32 pts_1msb;
   u_int32 pts_32lsb;
}  pts_t;


/*********************************************************************
 * Function table prototypes
 *********************************************************************/

typedef int (*o_demux_pes_nfy_fct) (o_pipe_tag_t    pipe_tag,
                                    o_channel       channel_id,
                                    pes_t           pes_type,
                                    pes_condition_t cond);

typedef bool (*o_demux_header_nfy_fct) (o_pipe_tag_t    pipe_tag,
                                        void*           header_nfy_tag,
                                        u_int8*         sect_header,
                                        channel_nfy_t*  notify);

typedef int (*o_demux_section_nfy_fct) (o_pipe_tag_t     pipe_tag,
                                        void*            section_nfy_tag,
                                        sect_condition_t cond,
                                        u_int8*          buffer,
                                        size_t           buffer_size);

typedef int (*o_demux_init_f) (o_pipe_ref_t pipe_id);

typedef int (*o_demux_exit_f) (o_pipe_ref_t pipe_id);

typedef int (*o_demux_allocate_channel_buffer_f) (o_pipe_ref_t pipe_id,
                                                  o_channel    channel_id,
                                                  size_t       min_size);

typedef int (*o_demux_control_channel_f) (o_pipe_ref_t     pipe_id,
                                          o_channel        channel_id,
                                          channel_action_t action);

typedef int (*o_demux_free_channel_f) (o_pipe_ref_t pipe_id,
                                       o_channel    channel_id);

typedef int (*o_demux_set_channel_pid_f) (o_pipe_ref_t pipe_id,
                                          o_channel    channel_id,
                                          u_int16      pid);

typedef o_channel (*o_demux_allocate_pes_channel_f) (o_pipe_ref_t pipe_id,
                                                     pes_t        pes_type);

typedef int (*o_demux_pes_channel_buffer_capability_f) (o_pipe_ref_t        pipe_id,
                                                        o_channel           channel_id,
                                                        channel_capability* capability);

typedef int (*o_demux_register_pes_channel_nfy_f) (o_pipe_ref_t        pipe_id,
                                                   o_channel           channel_id,
                                                   o_demux_pes_nfy_fct pes_nfy);

typedef int (*o_demux_set_pes_channel_buffer_f) (o_pipe_ref_t pipe_id,
                                                 o_channel    channel_id,
                                                 void*        buffer,
                                                 size_t       buffer_size);

typedef o_channel (*o_demux_allocate_section_channel_f) (o_pipe_ref_t pipe_id,
                                                         size_t       max_filter_length,
                                                         u_int32      capability,           
                                                         size_t       number_of_filters);

typedef o_filter (*o_demux_allocate_section_filter_f) (o_pipe_ref_t pipe_id,
                                                       o_channel    channel_id,
                                                       size_t       filter_length);

typedef int (*o_demux_control_section_filter_f) (o_pipe_ref_t    pipe_id,
                                                 o_channel       channel_id,
                                                 o_filter        filter_id,
                                                 filter_action_t action);

typedef int (*o_demux_free_section_filter_f) (o_pipe_ref_t pipe_id,
                                              o_channel    channel_id,
                                              o_filter     filter_id);

typedef size_t (*o_demux_number_of_section_channels_f) (o_pipe_ref_t pipe_id,
                                                        size_t       max_filter_length,
                                                        u_int32      capability,
                                                        size_t       number_of_filters);

typedef int (*o_demux_register_section_channel_nfy_f) (o_pipe_ref_t            pipe_id,
                                                       o_channel               channel_id,
                                                       size_t                  header_nfy_length,
                                                       void*                   header_nfy_tag,
                                                       o_demux_header_nfy_fct  header_nfy,
                                                       o_demux_section_nfy_fct section_nfy);

typedef int (*o_demux_section_unlock_f) (o_pipe_ref_t pipe_id,
                                         o_channel    channel_id,
                                         u_int8*      buffer,
                                         size_t       length);

typedef int (*o_demux_set_section_filter_f) (o_pipe_ref_t pipe_id,
                                             o_channel    channel_id,
                                             o_filter     filter_id,
                                             u_int8*      filter,
                                             u_int8*      match);

typedef int (*o_demux_get_current_pcr_f) (o_pipe_ref_t pipe_id,
                                          pcr_t*       pcr);

typedef int (*o_demux_set_pcr_pid_f) (o_pipe_ref_t pipe_id,
                                      u_int16      pid);

typedef int (*o_demux_set_target_pts_f) (o_pipe_ref_t pipe_id,
                                         pts_t        target_pts);

typedef int (*o_demux_get_buffer_limit_f) (o_pipe_ref_t pipe_id,
                                           o_channel    channel_id,
                                           u_int8**     buffer_start,
                                           u_int8**     buffer_end);

typedef int (*o_demux_get_write_ptr_f) (o_pipe_ref_t pipe_id,
                                        o_channel    channel_id,
                                        u_int8**     write_ptr,
                                        u_int8**     buff_end);

typedef int (*o_demux_read_buffer_f) (o_pipe_ref_t pipe_id,
                                      o_channel    channel_id,
                                      u_int8*      buffer,
                                      size_t       buffer_size);

typedef int (*o_demux_seek_buffer_f) (o_pipe_ref_t pipe_id,
                                      o_channel    channel_id,
                                      int          offset,
                                      int          seek_type);


/*********************************************************************
 * Function table
 *********************************************************************/

typedef struct _o_demux_ftable_t
{
   o_demux_init_f                          init;
   o_demux_exit_f                          exit;
   o_demux_allocate_channel_buffer_f       allocate_channel_buffer;
   o_demux_control_channel_f               control_channel;
   o_demux_free_channel_f                  free_channel;
   o_demux_set_channel_pid_f               set_channel_pid;
   o_demux_allocate_pes_channel_f          allocate_pes_channel;
   o_demux_pes_channel_buffer_capability_f pes_channel_buffer_capability;
   o_demux_register_pes_channel_nfy_f      register_pes_channel_nfy;
   o_demux_set_pes_channel_buffer_f        set_pes_channel_buffer;
   o_demux_allocate_section_channel_f      allocate_section_channel;
   o_demux_allocate_section_filter_f       allocate_section_filter;
   o_demux_control_section_filter_f        control_section_filter;
   o_demux_free_section_filter_f           free_section_filter;
   o_demux_number_of_section_channels_f    number_of_section_channels;
   o_demux_register_section_channel_nfy_f  register_section_channel_nfy;
   o_demux_section_unlock_f                section_unlock;
   o_demux_set_section_filter_f            set_section_filter;
   o_demux_get_current_pcr_f               get_current_pcr;
   o_demux_set_pcr_pid_f                   set_pcr_pid;
   o_demux_set_target_pts_f                set_target_pts;
   o_demux_get_buffer_limit_f              get_buffer_limit;
   o_demux_get_write_ptr_f                 get_write_ptr;
   o_demux_read_buffer_f                   read_buffer;
   o_demux_seek_buffer_f                   seek_buffer;
}  o_demux_ftable_t;



/* Country codes: used in calls to set_current_country().
 * Note: Setting the country alone is not sufficient to specify a locale.
 *       There can be multiple languages per country: Switzerland, Canada, etc.
 *       So as it becomes necesssary to differentiate languages within a
 *       single country, we'll have to add sub-categories by adding a
 *       trailing digit to the basic country code:
 *             #define COUNTRY_CH_DE	7561	// Swiss German
 *             #define COUNTRY_CH_FR	7562	// Swiss French
 *
 * Note: The basic country codes conform to the ISO-3166 standard.
 *       When adding new countries, be sure to consult this standard.
 *       The text file ISO_CODE.txt contains this data.  See also:
 *         http://www.cpe.surrey.ac.uk/support/ISO_CODE.HTM
 *         http://www.cs.ucl.ac.uk/misc/iso-country-codes.html
 *         http://www.iso.ch
 *
 */
#define	COUNTRY_DE		276		/* Germany */
#define	COUNTRY_DK		208		/* Denmark */
#define	COUNTRY_ES		724		/* Spain */
#define	COUNTRY_FR		250		/* France */
#define	COUNTRY_GB		826		/* United Kingdom */
#define	COUNTRY_IT		380		/* Italy */
#define	COUNTRY_NL		528		/* Netherlands */
#define	COUNTRY_NO		578		/* Norway */
#define	COUNTRY_PT		620		/* Portugal */
#define	COUNTRY_SE		752		/* Sweden */

#define	COUNTRY_US		840		/* United States */

#define	COUNTRY_JP		392		/* Japan */
#define	COUNTRY_KR		410		/* Republic of Korea */ 
#define	COUNTRY_TW		158		/* Taiwan */
#define	COUNTRY_CN		156		/* China */

#define	COUNTRY_SA		682		/* Saudi Arabia */
#define	COUNTRY_IL		376		/* Israel */
#define	COUNTRY_AE		784		/* United Arab Emirates */

#define	COUNTRY_END		-1		/* "end of array" sentinel */

/*	ISO-3166 Alphabetic Country Codes */

#define CHINA_CODE					"CHN"
#define DENMARK_CODE				"DNK"
#define FRANCE_CODE					"FRA"
#define GERMANY_CODE				"DEU"
#define ISRAEL_CODE					"ISR"
#define ITALY_CODE					"ITA"
#define JAPAN_CODE					"JPN"
#define KOREA_CODE					"KOR"
#define NETHERLANDS_CODE			"NLD"
#define NORWAY_CODE					"NOR"
#define PORTUGAL_CODE				"PRT"
#define SPAIN_CODE					"ESP"
#define SWEDEN_CODE					"SWE"
#define TAIWAN_CODE					"TWN"
#define UNITED_ARAB_EMIRATES_CODE	"ARE"
#define UNITED_KINGDOM_CODE			"GBR"
#define UNITED_STATES_CODE			"USA"

/* Function prototypes */

extern int o_get_locale (void);
extern int o_set_locale (int country_number);

typedef char	ISO3166_country_code_t[3];

extern int o_ISO3166_country_number_from_code( ISO3166_country_code_t code );
extern int o_ISO3166_country_code_from_number( int number, ISO3166_country_code_t code);

/* end of localex.h */



/*********************************************************************
   Part 1. Other export header files to include:
*********************************************************************/


/*********************************************************************
   Part 2. Constants and Data Types Exported to Driver and Control Task.
*********************************************************************/
typedef	u_int8	o_dvb_time[5];

typedef	struct 	_dvb_time_offset_t {
	u_int8	local_offset_polarity;
	u_int16 standard_local_time_offset, daylight_savings_time_offset;
	o_dvb_time	time_of_change;
} o_dvb_time_offset_t;

farptr_define(o_dvb_time_offset_t)


/*********************************************************************
   Part 4. Prototypes Functions to be called by the driver
*********************************************************************/

/*--------------------------------------------------------------------------
  Conversion Functions 
--------------------------------------------------------------------------*/

extern void o_time_from_dvb_time(time_oF std_time, o_dvb_time dvb_time);
extern void o_dvb_time_from_std_time( o_dvb_time dvb_time, time_oF std_time);
extern void o_time_in_from_duration(time_in *interval, u_int8 *event_duration);

/*------------------------------------------------------------------------
  Setting time functions
--------------------------------------------------------------------------*/

extern int	o_time_set( time_oF time);
extern int	o_time_zone_set( time_zoneF tz );


/*********************************************************************
   Part 4. Prototypes Functions to be implemented by the driver which also
   happen to be exported to the control task.
*********************************************************************/




/* ---------------------------------------------------------------------------
 * Definitions
 * ------------------------------------------------------------------------ */
typedef struct {
    int (* copyprotect_set_config) (const unsigned char* data,
                                    size_t               data_length);
    int (* copyprotect_set_mode) (bool enable);
} copyprotect_driver_ftable;

/* ---------------------------------------------------------------------------
 * Function Prototypes
 * ------------------------------------------------------------------------ */
extern void o_copyprotect_driver_register (copyprotect_driver_ftable* table);
extern int o_copyprotect_enable (void);
extern int o_copyprotect_disable (void);
extern bool o_copyprotect_is_present (void);
extern int o_copyprotect_set_config (const unsigned char* data,
                                     size_t               data_length);



/*----------------------------------------------------------------------
|   structures
+---------------------------------------------------------------------*/
/* flash format information */
typedef struct {

    u_int8  *bank0;       /* the two bank pointers in memory */
    u_int8  *bank1;
    u_int32 block_size;   /* the size of a block */
    u_int32 block_number; /* number of blocks in each bank */

} flash_format_t;

/* function table to write in flash */
typedef struct {

    size_t (*write) (u_int8 *addr, size_t count, void *buffer);
    int (*erase_block) (u_int8 *blk_addr, size_t blk_size);

} flash_ftable_t;

/* Serialization info to identify a box */
typedef struct {
    u_int32 CA_identification_number;
    u_int8  manufacturer_id;
    u_int8  model_type;
    u_int8  hardware_version;
} serialization_info_t;

/* definition for download: type of action */
typedef enum {
    BGLOAD_UPGRADE_CONTENT_REQ,
    BGLOAD_SWITCH_REQ,
    BGLOAD_EMERGENCY_REQ
} bgload_request_t;

/* definition for download: switch time */
typedef enum {
    BGLOAD_DOWNLOAD_VALID,
    BGLOAD_DOWNLOAD_INVALID,
    BGLOAD_DOWNLOAD_IMMEDIATLY,
    BGLOAD_DOWNLOAD_VALID_SWITCH_IN_STANDBY,
    BGLOAD_DOWNLOAD_VALID_SWITCH_LEAVING_STANDBY
} bgload_switch_time_t;

/* definition for download: multiple apps EMM */
typedef struct {
    u_int32 type;      /* can be NATIVE_CODE_PARTITION or
                        * RESIDENT_APP_PARTITION */
    u_int32 app_id;
    u_int32 prod_id;
    u_int32 version;
} o_component_description_t;

typedef struct {
    u_int8                    component_number;
    bgload_switch_time_t      switch_time;
    o_component_description_t components[15];

    /* DOC: this byte is meant to avoid dynamic allocation of memory:
     * the caglue declares a static o_content_description_t, and when
     * it receives an EMM, checks (under critical section) the in_use
     * flag. If not set, it can call bgload_download_switch_multiple.
     * If set, it should just discard the EMM. */
    u_int8                    in_use;
} o_content_description_t;

/* partition format to get info on the current flash content */
typedef struct {
    u_int32 status;
    u_int32 application_id; /*= model_type if OS BOOT*/
    u_int32 producer_id;    /*= manufacturer_id if OS BOOT*/
    u_int32 version;
    u_int32 sub_version;    /*valid only for OS BOOT*/
    u_int32 size;
    u_int32 num_blocks;
} o_partition_t;

/* partition status can be: */
#define UNUSED_PARTITION        0x80000000
#define NATIVE_CODE_PARTITION   0x40000000
#define RESIDENT_APP_PARTITION  0x20000000
#define FILE_SYSTEM_PARTITION   0x10000000
#define BOOTABLE_PARTITION      0x00000002
#define VALIDATED_PARTITION     0x00000001

/*-------------------------------------------------------------------------
|                   Handling Graceful shutdown (CR CHO10027)
+-------------------------------------------------------------------------*/

#define GRACEFUL_SHUTDOWN		3
#define SHUTDOWN_DONE			4


/*----------------------------------------------------------------------
|   exported variables
+---------------------------------------------------------------------*/
/* Segment where application can be stored (for memprot use) */
extern u_int8 *flash_app_start;
extern u_int8 *flash_app_end;

/*----------------------------------------------------------------------
|   functions that have to be implemented by manufacturer
+---------------------------------------------------------------------*/

extern void get_serialization_info( serialization_info_t *info );

extern void reboot(void);

/*----------------------------------------------------------------------
|   function prototypes
+---------------------------------------------------------------------*/
/* The driver should register itself using this function.
 * If this function is not called, the background download is deactivated.
 */
extern void flash_format_register (flash_format_t *format);
extern void flash_routines_register (flash_ftable_t *table);

/* Upgrade requests. Called by the EMM engine. */
extern bool bgload_download_switch_multiple (bgload_request_t req,
                                             o_content_description_t *content,
                                             bool ignore_serialization_info);


/* Start completion and then run the bg loader if there is no completion */
/* should be called by the control task, which will be notified later by 
   one of the following message of class CONTROL:
   - OPTV_COMPLETION_STARTING (will reboot soon)
   - OPTV_NO_COMPLETION_NEEDED (no completion / bg load task running)
   - OPTV_COMPLETION_ERROR (flash completion aborted)
*/
extern void bgload_start_completion(void* otrml, u_int32 otrml_size);


/* this interface is for CA glue to get the content of the flash */
extern ssize_t o_get_nb_partitions( size_t flash_id );

extern ssize_t o_get_partitions( size_t flash_id,
				 size_t offset, 
				 size_t nb, 
				 o_partition_t *buffer);

extern void* search_application_in_flash_by_ids(u_int32 prod_id,
                                                u_int32 app_id,
                                                u_int32 *version,
                                                u_int32 *size,
                                                u_int8 **app_start,
                                                u_int8 **app_end);

extern void* search_module_in_flash_by_ids(u_int32 prod_id,
					   u_int32 app_id,
					   u_int32 module_id,
					   u_int32 *version,
					   u_int32 *size);

#define	BC_SRC_CLASS_NAME	"broadcast_class"
#define	BC_CAT_CLASS_NAME	"cat_class"

/****************************************************************
*
*        Name : bc_src_class_register
*
*    Function :	Initialises the broadcast source class
*
*  Parameters : None
*
*     Returns :	0 on success
*
*      Caller :	Decoder initialisation
*
*  Side effect:
*
*       NOTES :	1. Called once only to initialise the class
*               2. Abort reports on initialisation failure
*
*****************************************************************/
extern int	bc_src_class_register(char *class_name);
extern int	bc_cat_src_class_register(char *class_name);


/* SSP registration and initialisation */
/* Call these function at ctrl_decoder_init_2 or ctrl_decoder_init_3 time */
typedef int (*ssp_init_fct)(unsigned char priority);
typedef int (*ssp_event_fct)(unsigned char source, short length, void *event);

/* Register NDS functions to initialise and send the events */ 
extern void o_ssp_register(ssp_init_fct ssp_engine_init, ssp_event_fct ssp_engine_send_event, unsigned char priority);

/* After registration start the event notification engine */
extern int o_ssp_run(void);



/* Driver function pointer types */
typedef int (*o_hdcp_get_srm_version)(u_int16 *version);
typedef int (*o_hdcp_update_srm_version)(u_int16 version);
typedef int (*o_hdcp_get_number_of_devices)(void);  
typedef int (*o_hdcp_read_ksv_from_memory)(int *nr_of_ksv, void *ksv_list);
typedef int (*o_hdcp_write_ksv_to_memory)(int nr_of_ksv, void *ksv_list);
typedef int (*o_hdcp_get_device_ksv)(int *nr_of_ksv, void *ksv_list);
typedef int (*o_hdcp_get_device_status)(int device_id, int *status);
typedef int (*o_hdcp_authenticate_devices)(int nr_of_ksv, void *ksv_list);
typedef int (*o_hdcp_control_output)(int action);

typedef struct
{
    o_hdcp_get_srm_version          get_srm_version;
    o_hdcp_update_srm_version       update_srm_version;
    o_hdcp_get_number_of_devices    get_number_of_devices;
    o_hdcp_read_ksv_from_memory     read_ksv_from_memory;
    o_hdcp_write_ksv_to_memory      write_ksv_to_memory;
    o_hdcp_get_device_ksv           get_device_ksv;
    o_hdcp_get_device_status        get_device_status;
    o_hdcp_authenticate_devices     authenticate_devices;
    o_hdcp_control_output           control;
} o_hdcp_driver_table_t;

/* Driver device status notification. */
enum
{
    HDCP_STATUS_NONE = 0,        /* No HDMI link. */
    HDCP_STATUS_CONNECTED,       /* Display device connected to the HDMI link. */
    HDCP_STATUS_AUTHENTICATED,   /* Dispaly device connected & authenticated. */
    HDCP_STATUS_REVOKED,         /* Display device revoked after SRM authenticate_devices. */
    HDCP_STATUS_DISCONNECTED,    /* Display device disconnected from the HDMI link. */
    HDCP_STATUS_ERROR            /* Abort, Retry or Error ... */
};

/* Driver will register function pointers with this function. */
int o_hdcp_register_driver_table(o_hdcp_driver_table_t *driver_table);

/* Driver can asychronously notify a display device status */
int o_hdcp_device_status_notify(int device_id, int status);

/* HDCP control from the verifier. */
enum
{
    HDCP_CONTROL_ENABLE_ENCRYPTION = 0,             /* HDCP encryption is enabled. */
    HDCP_CONTROL_DISABLE_ENCRYPTION,                /* HDCP encryption is disabled. */
    
    HDCP_CONTROL_FORCE_AV_PRESENTATION,             /* HDCP failure, enable OSD display. */
    HDCP_CONTROL_DISABLE_AV_PRESENTATION            /* HDCP failure, user ack received, disable output. */
};

/* System HDCP state to the application. */
enum
{
    HDCP_STATE_HDCP_UNAVAILABLE = 0,    /* HDCP is not supported / available. */
    HDCP_STATE_NOT_REQUIRED,            /* HDCP5 - enable video on all outputs. */
    HDCP_STATE_REQUIRED_NOT_CONNECTED,  /* HDCP4 - disable video on HDMI outputs. */
    HDCP_STATE_REQUIRED_RUNNING,        /* HDCP3 - enable video on all outputs. */
    HDCP_STATE_REQUIRED_REVOKED,        /* HDCP2 - disable video on HDMI outputs after USER_ACK. */
    HDCP_STATE_REQUIRED_FAILED          /* HDCP1 - disable video on HDMI outputs. */
};                                      /* this may not be possible as the link may be disabled by the HW. */

/* Published native HDCP types and interfaces. */
typedef int (*o_hdcp_terminate_application) (void);
typedef int (*o_hdcp_notify_device_state)   (int device_index, int hdcp_state);

typedef struct
{
    o_hdcp_notify_device_state    notify_device_state;
    o_hdcp_terminate_application  terminate_application;
} o_hdcp_ftable_t;

int o_hdcp_register_client(o_hdcp_ftable_t *client_ftable);
int o_hdcp_control_encryption(int link_control_flag);



/*
 * These are used for to indicate handle types externally
 */
typedef enum {
    O_SI_ILLEGAL = -1,

    O_SI_PAT,
    O_SI_PMT,
    O_SI_STREAM,
    O_SI_CAT,
    
    O_SI_NETWORK,
    O_SI_TRANSPORT_STREAM,

    O_SI_BOUQUET,

    
    O_SI_SERVICE,
    O_SI_CLIENT,
    O_SI_EVENT,

    /*
     * These two go at the end to keep compatibility with handle
     * types in opentv.h
     */
    O_SI_BOUQUET_TRANSPORT_STREAM,    
    O_SI_SDT,

    
    O_SI_SERVICE_LIST,
    O_SI_TSDT = 32
} o_si_type;


typedef enum
{
    /* for si library and service list */
    O_SI_BAD_HANDLE_TYPE = -5,
    O_SI_OBJECT_NON_AVAILABLE = -4,    
    O_SI_OUT_OF_HANDLE = -3,    
    O_SI_OUT_OF_MEMORY = -2,
    O_SI_OBJECT_BAD_HANDLE = -1,


    O_SI_OBJECT_FIND_RETRY_NOW,
    O_SI_OBJECT_FIND_RETRY_LATER,
    
    O_SI_OBJECT_TRANSITION,
    O_SI_OBJECT_NEW_VERSION,
    O_SI_OBJECT_AVAILABLE,


    /* for service list only */
    O_SI_OBJECT_NOT_FOUND,
    O_SI_OBJECT_NOT_ACCESSIBLE,
    O_SI_OBJECT_OUT_OF_BOUNDS,
    O_SI_HANDLE_ADDED,
    O_SI_HANDLE_REMOVED,

    O_SI_ACTUAL_NIT_CHANGED = 100,    
    O_SI_ACTUAL_SDT_CHANGED = 101
} o_si_cond;


typedef u_int16 o_handle;


typedef struct _o_si_handle_info {
    o_handle handle;
    o_si_cond state;
} o_si_handle_info;


typedef void (*o_si_notify_fct)
         ( o_si_cond cond, o_handle handle,void *private );


/*
 * This is called whenever a new client should come to life.
 */
extern o_handle o_si_client_register( o_si_notify_fct notify, int nhandle );

/* This is called first in init */
extern void o_si_client_init(size_t nclient);


/* Define for types of array structures that can become full
 * Debugging only */
enum si_full_enum {
    PATS_FULL                          = 1, 
    PROGS_FULL                         = 2, 
    PMTS_FULL                          = 3, 
    STREAMS_FULL                       = 4, 
    CATS_FULL                          = 5,    
    NITS_FULL                          = 6, 
    NITS_TRANSPS_FULL                  = 7, 
    BATS_FULL                          = 8, 
    BATS_TRANSPS_FULL                  = 9,        
    SDTS_FULL                          = 10, 
    SDTS_SERVICES_FULL                 = 11, 
    EIT_PF_FULL                        = 12, 
    EITS_EVENTS_FULL                   = 13,
    VPMTS_FULL                         = 14,
    TAB_MARK,
    MEM_FULL_ON_CAT_DESC               = 16,
    MEM_FULL_ON_PMT_DESC               = 17,
    MEM_FULL_ON_FIRST_LOOP_NIT_DESC    = 18,
    MEM_FULL_ON_SECOND_LOOP_NIT_DESC   = 19,
    MEM_FULL_ON_LOOPS_NIT_DESC         = 20,
    MEM_FULL_ON_FIRST_LOOP_BAT_DESC    = 21,
    MEM_FULL_ON_SECOND_LOOP_BAT_DESC   = 22,
    MEM_FULL_ON_LOOPS_BAT_DESC         = 23,
    MEM_FULL_ON_LOOP_SDT_DESC          = 24,
    MEM_FULL_ON_LOOP_EIT_DESC          = 25,
    MEM_FULL_ON_TSDT_DESC              = 26,
    DESC_MARK 
};  

typedef struct {
	u_int16  first;
	u_int16  second;
	u_int16  third;
	u_int16  fourth;
	u_int8   desc_tag;
}si_mem_full_debug_t;

/*End - Define for types of array structures that can become full*/
typedef void (*si_out_of_memory_nfy_fct_t)( u_int8 val, si_mem_full_debug_t *debug_ids);



/*********************************************************************
 * Exported constants and data types
 *********************************************************************/

/* Base request type for "o_si_object_get_info". */
typedef enum
{
   SI_REQ_IGNORE = -1,
   SI_REQ_OBJ_INFO
}  o_si_req_type_t;


typedef u_int8  o_si_tag;
typedef u_int16 o_si_id;

typedef struct _o_si_object_id_t
{
   o_si_type type;
   
   u_int16 ids [4];  /*
                      * For Network ids[0] is network id (nid).
                      * For Bouquet ids[0] is bouquet id (bid).
                      * For TS, BTS, SDT ids[0,1] is onid,tsid.
                      * For Service ids[0,1,2] is onid, tsid, svid.
                      * For Event ids[0,1,2,3] is onid, tsid, svid, evid.
                      */
}  o_si_object_id_t;

typedef struct _o_dvb_cable_desc
{
    u_int32     frequency;
    u_int32     symbol_rate;
    u_int8      modulation;
    
    /*
     * From MSB to LSB
     * fec inner: 4 bits
     * fec outer: 4 bits
     */
    u_int8      fec;
} o_dvb_cable_desc;

typedef struct _o_dvb_satellite_desc
{
    u_int32     frequency;
    u_int32     symbol_rate;    
    u_int16     orbital_position;

    /*
     * From MSB to LSB:
     * unused: 4 bits for DVB S, else these 4 selector bits are used as follows:
     *  scrambling_sequence_selector: 1 bit indicating index = 0,
     *  multiple_input_stream_flag: 1 bit,
     *  backward_compatibility_indicator: 1 bit,
     *  unused: 1 bit.
     * west_east_flag: 1 bits
     * polarization: 2 bits
     * modulation: 5 bits [4..0] which map to bits [9..5] in the w_e_pol_mod_fec 16 bit field 
     *   These 5 bits are mapped as follows:
     *   - bit 4,3  = rolloff (0=.35, 1=.25, 2=.2, 3 = reserved)
     *   - bit 2    = 0 selects DVB S, 1 selects DVB S2
     *   - bit 1,0 = Modulation (0 = auto, 1 =qpsk, 2=8psk, 3=16qam).
     *  DVB S2 modulation:  1 bit flag to indicate DVB S2 (0 = DVB S)
     *  roll-off:  2 bits (for DVB S2 only)
     * fec inner: 4 bits 
     */
    u_int16     w_e_pol_mod_fec; 
} o_dvb_satellite_desc;


typedef struct _o_dvb_terrestrial_desc
{
    u_int32     frequency;
    /*
     * From MSB to LSB
     * unused: 13 bits
     * bandwidth: 3 bits
     */
    u_int16     bandwidth;
    /*
     * From MSB to LSB
     * constellation: 2 bits
     * hierarchy information:  3 bits
     * code_rate-HP_stream:  3 bits
     * code_rate-LP_stream:  3 bits
     * guard interval:  2 bits
     * transmission_mode: 2 bits
     * other_frequency_flag: 1 bit
     */
    u_int16     fcodes;
} o_dvb_terrestrial_desc;

typedef struct _o_atsc_tuner_desc
{
    unsigned int    frequency;
    unsigned char   mode;
} o_atsc_tuner_desc;

typedef struct _o_iptv_desc
{
   unsigned short   svcid_port;
   unsigned short   tsid_ipaddr;
   unsigned short   onid_ipaddr;
} o_iptv_desc;

/*
    Values for the 'type' field below.
*/

#define SATELLITE_DEMOD        		0x0100	/* 0x0100 to 0x01FF */
#define DVB_S2_SATELLITE_DEMOD 0x0110
#define CABLE_DEMOD            			0x0200	/* 0x0200 to 0x02FF */
#define TERRESTRIAL_DEMOD      		0x0300	/* 0x0300 to 0x03FF */
#define IPTV_DEMOD               			0x0500	/* 0x0500 to 0x05FF */

typedef struct _o_tuner_delivery
{
    u_int32 type;
    u_int32 demodulator_flags;
    union
    {
       o_dvb_cable_desc        cable;
       o_dvb_satellite_desc    satellite;  
       o_dvb_terrestrial_desc  terrestrial;
       o_atsc_tuner_desc       atsc;
	o_iptv_desc                iptv;
    }  delivery;
} o_tuner_delivery;

#define o_dvb_delivery o_tuner_delivery 

typedef struct _ts_desc_t {
    u_int16  onid, tsid;
    u_int32  flags;
    o_tuner_delivery delivery;
} ts_desc_t;

typedef struct _o_dvb_delivery_info
{
   u_int16 onid;
   u_int16 tsid;
   
   o_tuner_delivery delivery;
}  o_dvb_delivery_info;

#define EVENT_RUNNING_STATUS(event_flags) ((event_flags) >> 1) & 7
#define EVENT_FREE_CA_MODE(event_flags)   ((event_flags)&1)

typedef struct _event_timing
{
   time_o  event_start_time;
   time_in event_duration;
   u_int8  event_flags;
}  event_timing;

typedef struct _o_dvb_event_info
{
   u_int16 original_network_id;
   u_int16 transport_stream_id;
   u_int16 service_id;
   u_int16 event_id;
   
   event_timing timing;
}  o_dvb_event_info;


/*********************************************************************
 * Hook's
 *********************************************************************/

typedef int (*o_desc_fct) (u_int8* desc,
                           int     idx,
                           void*   pvt_local);


/*********************************************************************
 * Prototypes
 *********************************************************************/

extern void o_si_handle_free (o_handle handle);
extern o_si_cond o_si_object_get_state (o_handle handle);
extern o_si_type o_si_object_get_type (o_handle handle);
extern o_si_cond o_si_object_get_num_items (o_handle  handle,
                                            o_si_type object_type,
                                            size_t*   nbelmts);
extern o_si_cond o_si_object_get_item (o_handle          parent,
                                       void*             object_private,
                                       o_si_type         object_type,
                                       int               index,
                                       o_si_handle_info* hinfo);
extern o_si_cond o_si_object_find_from_ids (o_handle          parent,
                                            void*             object_private,
                                            o_si_object_id_t* object,
                                            o_si_handle_info* hinfo);
extern o_si_cond o_si_object_find_from_id (o_handle          parent,
                                           void*             object_private,
                                           o_si_type         object_type,
                                           o_si_id           object_id,
                                           o_si_handle_info* hinfo );
extern o_si_cond o_si_object_get_ids (o_handle          handle,
                                      o_si_object_id_t* ids);
extern o_si_cond o_si_object_get_num_descs (o_handle handle,
                                            o_si_tag tag,
                                            size_t*  ndescs);
extern o_si_cond o_si_object_parse_descs (o_handle handle, o_si_tag tag, 
										void* o_si_local, 
										o_desc_fct fct);
extern o_si_cond o_si_transport_get_delivery_info (o_handle handle, o_dvb_delivery_info* info);
extern o_si_cond o_si_object_get_version (o_handle handle,
                                          u_int8*  ver_num);
extern o_si_cond o_si_object_get_info (o_si_req_type_t req_type,
                                       void*           req_info,
                                       size_t          req_size,
                                       void*           info);
extern o_si_cond o_si_object_get_item_by_time (o_handle          handle,
                                               void*             object_private,
                                               o_si_type         object_type,
                                               time_o*           object_time,
                                               o_si_handle_info* hinfo);
extern o_si_cond o_si_object_notify_id_change (o_handle client,
                                               bool     enable,
                                               u_int16  table_type,
                                               void*    req_info,
                                               void*    id_info);
extern o_si_cond o_dvb_event_get_info (o_handle          handle,
                                       o_dvb_event_info* info);


extern int tsl_init (int initial_num_entries,
                     int increment);





#define  MAX_SI_NAME 32

enum sect_ord_enum
{
    SECT_ORD_FIRST   = 0x1,
    SECT_ORD_LAST    = 0x2,
    SECT_ORD_FIRST_LAST = 0x3
};


typedef u_int16 MPEG2_stream_pid;
typedef u_int8 MPEG2_stream_type;



typedef struct _o_psi_stream_info {
    u_int16 pid;
    u_int8 type;
} o_psi_stream_info;

typedef struct _mpsi_init_t {
    size_t num_pat;
    size_t num_pmt;
    size_t num_program;
    size_t num_stream;
} o_psi_init_t;

typedef struct
{
	o_si_id program_number;
	u_int16	program_pid;
} o_psi_program_info;

typedef struct
{
	o_si_id tsid;
	MPEG2_stream_pid nit_pid; /* 0xffff means there is none */
} o_psi_pat_info;

typedef struct
{
	o_si_type	object_type;
	o_si_id	object_id;
	char object_name[ MAX_SI_NAME + 1 ];
} o_dvb_object_info;


/*
 * Pertains to mpeg psi and other extensions (dvb, atsc?)
 */

extern o_si_cond o_dvb_object_get_info(o_handle handle,
                                 o_dvb_object_info *info );

/*
 * pertains to mpeg psi only
 */    
extern o_si_cond	o_psi_get_stream_info(o_handle stream,
                                  o_psi_stream_info *info);
extern  o_si_cond	o_psi_get_pcr_pid(o_handle pmt,
                              u_int16 *pcr);
extern o_si_cond  o_psi_get_pat_info(o_handle pat, o_psi_pat_info *info);
extern o_si_cond  o_psi_get_program_info(o_handle pat, int idx,
                                    o_psi_program_info *info);



/* For compatibility with EN-2. SI_CONF_... are defined in proginfox.h  */
#define TIME_TABLE_NONE 0
#define TIME_TABLE_TOT  SI_CONF_USE_TOT
#define TIME_TABLE_TDT  SI_CONF_USE_TDT
#define TIME_TABLE_BOTH (SI_CONF_USE_TOT | SI_CONF_USE_TDT)


/* DVB service types */

#define DVB_ALL_SVC         0   /* illegal in DVB used as a wild card */
#define DVB_DTV_SVC         1   /* MPEG-2 SD digital television */
#define DVB_DRD_SVC         2   /* digital radio */
#define DVB_TLTXT_SVC       3   /* teletext service */
#define DVB_NVOD_REF_SVC    4   /* NVOD reference service */
#define DVB_NVOD_SHT_SVC    5   /* NVOD time shifted service */
#define DVB_MOSAIC_SVC      6   /* Mosaic service */
#define DVB_PAL_COD_SVC     7   /* PAL coded analog signal */
#define DVB_SECAM_COD_SVC   8   /* SECAM coded analog signal */
#define DVB_DD2_MAC_COD_SVC 9   /* D/D2 MAC */
#define DVB_FMRD_COD_SVC    10  /* FM analog Radio */
#define DVB_NTSC_COD_SVC    11  /* NTSC coded analog signal */
#define DVB_DATA_SVC        12  /* Data broadcast service */

#define DVB_MHP_SVC          16
#define DVB_MPEG2_HD_SVC     17 /* MPEG-2 HD digital television service */
#define DVB_MPEG2_HD_TS_SVC  18 /* MPEG-2 HD time shifted service */
#define DVB_MPEG2_HD_REF_SVC 19 /* MPEG-2 HD reference service */
#define DVB_AAC_SVC          20 /* AAC audio service */
#define DVB_AAC_V2_SVC       21 /* AAC audio service */
#define DVB_AVC_SD_SVC       22 /* AVC SD digital television service */
#define DVB_AVC_SD_TS_SVC    23 /* AVC SD time shifted service */
#define DVB_AVC_SD_REF_SVC   24 /* AVC SD reference service */
#define DVB_AVC_HD_SVC       25 /* AVC HD digital television service */
#define DVB_AVC_HD_TS_SVC    26 /* AVC HD time shifted service */
#define DVB_AVC_HD_REF_SVC   27 /* AVC HD reference service */

/*
 * This two masks  apply to the service_flags field of o_dvb_service_info.
 */

#define SCHEDULE_EVENTS     0X20
#define PRESENT_EVENTS      0X10

/*
 * These  masks  apply to the service_flags field of o_dvb_service_info
 * typedef and  the event_flags field of event_timing typedef
 */

#define RUNNING_SVC         0X08
#define PAUSE_SVC           0X06
#define EVENT_SOON_SVC      0X04
#define UNAVAILABLE_SVC     0X02
#define SCRAMBLED_SVC       0X01

typedef struct _o_dvb_service_info
{
    u_int16 original_network_id;
    u_int16 transport_stream_id;
    u_int16 service_id;
    u_int8  service_type;
    u_int8  service_flags;
    char    service_name[ MAX_SI_NAME + 1 ];
    char    provider_name[ MAX_SI_NAME + 1 ];
} o_dvb_service_info;


/*
 * Note: caching only currently only works on NIT's and BAT's
 */

typedef void (*dvb_add_to_cache_fct)(u_int8 *section,
                                     enum sect_ord_enum first_last_section);

typedef int ( *dvb_request_cache_fct)
    (o_si_object_id_t *subtbl_id, void *tag);
    
/*
 * Called by manufacturer to feed a section. The same tag should be
 * handed back that was passed in the request function.
 */
extern void o_dvb_feed_from_cache(u_int8 *section,
                           u_int8 first_last_section,
                           void *tag);


typedef struct _dvb_init_t {
    size_t num_service;
    size_t num_network;
    size_t num_transport_stream;
    size_t num_bouquet;
    size_t num_bouquet_entries;
    size_t num_events;

    /*
     * For cache functionality
     */
    size_t tb_type_nb;             /* Indicate the type and number of
                                      tables to be cached */
    o_si_type *tb_type_ptr;        
    dvb_add_to_cache_fct add;      /* Called by si module when there's a
                                      section to be added to cache */
    dvb_request_cache_fct request; /* Called by si module when a section
                                      is wanted from cache. */
    si_out_of_memory_nfy_fct_t si_out_of_memory;  /* Called if registered during 
                                                   * debug_si_out_of_memory */
}    o_dvb_init_t;

/*
 * A client can call this to be notified of changes to the
 * actual nit.
 *
 * When a change occurs, the clients notify function will be
 * called with condition ==  O_SI_ACTUAL_NIT_CHANGED and
 * private info pointer containing the 16 bit value for the network id.
 */
extern o_si_cond o_dvb_notify_actual_nit_changes(o_handle client,
                                        int enable, u_int16 *nidatsp );
extern o_si_cond o_dvb_notify_actual_sdt_changes(o_handle client,
                            int enable, u_int16 *tsid, u_int16 *onid );

extern void o_si_get_actual_sdt_ids( u_int16 *tsid, u_int16 *onid );


extern o_si_cond  o_dvb_object_find_from_name(o_handle parent,
                                        void *object_private,
                                        o_si_type object_type,
                                        char *object_name,
                                        o_si_handle_info *hinfo);
extern o_si_cond o_dvb_service_get_info(o_handle handle,
                                  o_dvb_service_info *info );
extern o_si_cond o_dvb_service_get_transport_stream(o_handle handle,
                                           void *private,
                                           o_si_handle_info *info );

extern o_si_cond o_dvb_transport_get_delivery_info(o_handle handle,
                                             o_dvb_delivery_info *info );


extern o_si_cond
o_dvb_object_get_ids(o_handle handle,o_si_object_id_t *ids);

/*
 * Transport stream list library
 */

/*
 * If the ids for 'new' are already in the list, the
 * entry will be overwritten
 */
extern int o_tsl_add_entry(ts_desc_t *new);

extern int o_tsl_remove_entry(u_int16 onid,u_int16 tsid);
extern int o_tsl_get_num_entries(void);
extern int o_tsl_get_transport_stream(int ts_index, ts_desc_t *ts_desc);
extern int o_tsl_search_by_ids(unsigned short onid, unsigned short tsid);


extern o_si_cond o_si_network_check_against_tsl(o_handle nit_handle, bool *success);



/*********************************************************************
 * Prototypes
 *********************************************************************/

void o_si_use_pipe (o_pipe_tag_t pipe_tag);
o_pipe_tag_t o_si_get_pipe (void);



#define MPEG2_VIDEO_STREAM_TYPE		1
#define OTHER_VIDEO_STREAM_TYPE		2

#define	MPEG2_AUDIO_STREAM_TYPE		3
#define	OTHER_AUDIO_STREAM_TYPE		4

#define	MPEG2_PRIVATE_SECTIONS		5
#define	MPEG2_PRIVATE_DATA_IN_PES	6

#define	MPEG_PID_MAX				0x1fff
#define	ILLEGAL_DESCRAMBLER_HANDLE	ILLEGAL_HANDLE

typedef int descrambler_t;

extern descrambler_t	descrambler_open( MPEG2_stream_type type );
extern int				descrambler_close( descrambler_t descrambler );
extern int				descrambler_set_pid( descrambler_t descrambler,
											MPEG2_stream_pid pid );
extern int				descrambler_set_keys( descrambler_t descrambler,
											size_t odd_key_length,
											const char *odd_key,
											size_t even_key_length,
											const char *even_key );




/********************************/
/* DRIVER INTERFACE DEFINITIONS */
/********************************/
typedef struct {
	charF	name;
	voidF	sys_query_data;
	int	sys_query_length;
	int	(* sys_set)(int request, voidF data, long authority, bool super_user); 
	int	(* sys_get)(int request, voidF data, long authority, bool super_user);
} sys_driver_ftable;

int o_sys_driver_register(sys_driver_ftable *table);
void o_sys_control_user_register(long authority, bool super_user);
void o_sys_driver_notify(int driver_id, unsigned short status, int request);
bool o_sys_info_query(charF name, voidF data);
int o_sys_control_set(charF name, int request, voidF data);
int o_sys_control_get(charF name, int request, voidF data);
int o_sys_control_get_id(charF name);
int o_sys_control_get_name(int driver_id, charF buffer);


/***********************************/
/* DRIVER NAMES AND REQUEST VALUES */
/***********************************/

#define BOX_DRIVER		"box"
#define PANEL_DISPLAY_DRIVER	"panel_display"
#define PANEL_LEDS_DRIVER	"panel_leds"
#define VIDEO_ENCODER_DRIVER	"video_encoder"
#define RF_MODULATOR_DRIVER	"rf_modulator"
#define AUDIO_ENCODER_DRIVER	"audio_encoder"
#define SERIAL_DRIVER		"serial"
#define DEMODULATOR_DRIVER	"demodulator"
#define SMART_CARD_DRIVER	"smart_card"
#define AV_DRIVER		"av"
#define REMOTE_INPUT_DRIVER     "remote_input"
#define SPIN_LED_DRIVER 	"spin_leds"
#define HD_OUT_DRIVER		"hd_out"
#define AUDIO_DELAY_DRIVER	"audio_delay"

#define BOX_SYS_INFO		BOX_DRIVER
#define PANEL_DISPLAY_SYS_INFO	PANEL_DISPLAY_DRIVER
#define PANEL_LEDS_SYS_INFO	PANEL_LEDS_DRIVER
#define VIDEO_ENCODER_SYS_INFO	VIDEO_ENCODER_DRIVER
#define RF_MODULATOR_SYS_INFO	RF_MODULATOR_DRIVER
#define AUDIO_ENCODER_SYS_INFO	AUDIO_ENCODER_DRIVER
#define SERIAL_SYS_INFO		SERIAL_DRIVER
#define DEMODULATOR_SYS_INFO	DEMODULATOR_DRIVER
#define SMART_CARD_SYS_INFO	SMART_CARD_DRIVER
#define AV_SYS_INFO		AV_DRIVER
#define SPIN_LED_SYS_INFO 	SPIN_LED_DRIVER
#define HD_OUT_SYS_INFO		HD_OUT_DRIVER
#define AUDIO_DELAY_SYS_INFO 	AUDIO_DELAY_DRIVER

#define FONT_SYS_INFO		"font"
#define OSD_SYS_INFO		"osd"

#define VIDEO_SYS_INFO		"video"
#define IMAGE_SYS_INFO		"image"
#define AUDIO_SYS_INFO		"audio"
#define JPEG_SYS_INFO		"jpeg"

#define G729_STREAMING_INFO	"g729 streaming"

#define NO_REQUEST			0x00
#define MODE_DATA			0x01
#define STATE_DATA			0x02
#define STRING_DATA			0x03
#define ATTRIBUTES_DATA			0x04
#define FORMAT_DATA			0x05
#define ASPECT_DATA			0x06
#define VOLUME_DATA			0x07
#define OUTPUT_DATA			0x08
#define CONNECT_DATA			0x09
#define TYPE_DATA			0x0A
#define LNB_DATA			0x0B
#define SCAN_MODE_DATA			0x0C
#define SCAN_REQUEST_DATA		0x0D
#define UNLOCK_REQUEST			0x0E
#define ABORT_REQUEST			0x0F
#define DEVICE_DATA        		0x10
#define CEC_REQUEST_DATA		0x11
#define RESOLUTION_DATA			0x12

#define APPLICATION_FOCUS       	0x3E
#define APPLICATION_EXIT        	0x3F


/****************************************************/
/* FRONT PANEL CHARACTER DISPLAY DRIVER DEFINITIONS */
/****************************************************/
typedef struct { 
        unsigned char   type;
        unsigned char   blink_capability;
        unsigned char   intensity_levels; 
        unsigned char   columns;
        unsigned char   rows; 
} o_panel_display_sys_desc;

#define DISPLAY_NONE            0
#define DISPLAY_NUM             1
#define DISPLAY_7HEX            2
#define DISPLAY_7ALPHA          3
#define DISPLAY_FULL            4

#define BLINKING_NONE           0 
#define BLINKING_PANEL          1 
#define BLINKING_ROW            2
#define BLINKING_CHAR           3

typedef struct {
        unsigned char   mode;
} o_panel_display_mode;

#define DISPLAY_SYSTEM          0
#define DISPLAY_APPLICATION     1 

typedef struct { 
        unsigned char   *string; 
        unsigned char   *attributes; 
        unsigned char   column; 
        unsigned char   row; 
} o_panel_display_string;

#define CHAR_DISPLAY            0x01
#define CHAR_BLINK              0x02
#define DP_TOP_LEFT             0x10
#define DP_TOP_RIGHT            0x20
#define DP_BOTTOM_LEFT          0x40
#define DP_BOTTOM_RIGHT         0x80

typedef struct { 
        unsigned long   blinking_period;
        unsigned char   intensity;
        unsigned char   blinking_ratio;
} o_panel_display_attributes;  

#define MAX_INTENSITY           255 
#define MAX_BLINK_RATIO         255 


/**************************************/
/* FRONT PANEL LEDS DRIVER DEFINTIONS */
/**************************************/
#define POWER_LED               0
#define MESSAGE_LED             1
#define ON_LINE_LED             2
#define ON_LINE_MESSAGE_LED     3
#define PLAY_LED                4
#define RECORD_LED              5 

typedef struct { 
        unsigned long   leds_mask;
        unsigned long   blink_mask;
        unsigned char   intensity_levels;
} o_panel_leds_sys_desc; 

#define POWER_LED_MASK                  (1<<POWER_LED) 
#define MESSAGE_LED_MASK                (1<<MESSAGE_LED) 
#define ON_LINE_LED_MASK                (1<<ON_LINE_LED) 
#define ON_LINE_MESSAGE_LED_MASK        (1<<ON_LINE_MESSAGE_LED)
#define PLAY_LED_MASK                   (1<<PLAY_LED)
#define RECORD_LED_MASK                 (1<<RECORD_LED)

typedef struct { 
        unsigned char   led;
        unsigned char   state;
} o_panel_leds_state;

#define LED_OFF                 0 
#define LED_ON                  1 
#define LED_BLINK               2

typedef struct { 
        unsigned long   blinking_period;
        unsigned char   intensity;
        unsigned char   blinking_ratio;
} o_panel_leds_attributes;  


/*********************************/
/* AV CONTROL DRIVER DEFINITIONS */
/*********************************/
typedef struct {
	long		memory_support;
	long		time_code_sync_support;
} o_av_sys_desc;

typedef struct { 
        unsigned char   aspect_ratio;
        unsigned char   aspect_mode;
} o_av_attributes; 

#define ASPECT_4_3              0
#define ASPECT_16_9             1

#define USE_PAN_SCAN            0
#define USE_LETTERBOX           1
#define IGNORE_ASPECT           2

typedef struct {
        unsigned char   memory_mode;
} o_av_mode;

#define DECODE_MEM_OPTIMIZE	0
#define DECODE_MEM_NORMAL	1
#define DECODE_MEM_MAXIMUM	2

#define ASPECT_4_3_ON_16_9_LETTERBOX	2
#define ASPECT_4_3_ON_16_9_PAN_SCAN	3
#define ASPECT_16_9_ON_4_3_LETTERBOX	4
#define ASPECT_16_9_ON_4_3_PAN_SCAN	5
#define ASPECT_4_3_USER			6
#define ASPECT_16_9_USER		7

#define O_CHANGE_OF_VIDEO_FORMAT	1

typedef enum
{
	VIDEO_FORMAT_576I,
	VIDEO_FORMAT_576P,
	VIDEO_FORMAT_720P,
	VIDEO_FORMAT_1080I
} av_video_format_t;

typedef struct
{
	av_video_format_t format;
} o_av_resolution_data;

/************************************/
/* VIDEO ENCODER DRIVER DEFINITIONS */
/************************************/
typedef struct { 
        unsigned char   aspects_mask; 
        unsigned char   formats_mask; 
        unsigned char   signals_mask; 
        unsigned char   color_levels; 
        unsigned char   brightness_levels; 
        unsigned char   contrast_levels; 
} o_video_encoder_sys_desc; 

#define ASPECT_4_3_MASK         (1<<ASPECT_4_3) 
#define ASPECT_16_9_MASK        (1<<ASPECT_16_9) 

#define FORMAT_PAL_MASK         (1<<FORMAT_PAL)
#define FORMAT_SECAM_MASK       (1<<FORMAT_SECAM)
#define FORMAT_NTSC_MASK        (1<<FORMAT_NTSC)

#define VIDEO_SIGNAL_CVBS	1
#define VIDEO_SIGNAL_YC		2
#define VIDEO_SIGNAL_RGB	4

typedef struct {
        unsigned char   format;
} o_video_encoder_format;  

#define FORMAT_PAL              0
#define FORMAT_SECAM            1
#define FORMAT_NTSC             2

typedef struct {
        unsigned char   aspect;
} o_video_encoder_aspect; 

typedef struct {
        unsigned char   type;
        unsigned char   color;
        unsigned char   brightness;
        unsigned char   contrast;
} o_video_encoder_attributes;  

#define MAX_COLOR               255
#define MAX_BRIGHTNESS          255 
#define MAX_CONTRAST            255 


/***********************************/
/* RF MODULATOR DRIVER DEFINITIONS */
/***********************************/
typedef struct { 
        unsigned long   standards_mask; 
        unsigned char   channel_min; 
        unsigned char   channel_max; 
} o_rf_modulator_sys_desc; 

#define MODULATION_BG_MASK      (1<<MODULATION_BG) 
#define MODULATION_DK_MASK      (1<<MODULATION_DK) 
#define MODULATION_H_MASK       (1<<MODULATION_H) 
#define MODULATION_I_MASK       (1<<MODULATION_I) 
#define MODULATION_K_MASK       (1<<MODULATION_K) 
#define MODULATION_L_MASK       (1<<MODULATION_L) 
#define MODULATION_M_MASK       (1<<MODULATION_M) 
#define MODULATION_N_MASK       (1<<MODULATION_N) 

typedef struct {
        unsigned char   channel;
        unsigned char   standard;
} o_rf_modulator_attributes;  

#define MODULATION_BG           0
#define MODULATION_DK           1
#define MODULATION_H            2
#define MODULATION_I            3
#define MODULATION_K            4
#define MODULATION_L            5
#define MODULATION_M            6
#define MODULATION_N            7


/************************************/
/* AUDIO ENCODER DRIVER DEFINITIONS */
/************************************/
typedef struct { 
        unsigned char   modes_mask;
        unsigned char   volume_levels;
        unsigned char   balance_levels;
        unsigned char   equalizer_levels;
        unsigned char   nr_capability;
} o_audio_encoder_sys_desc; 

#define MONO_SOUND_MASK         (1<<MONO_SOUND)
#define STEREO_SOUND_MASK       (1<<STEREO_SOUND)
#define SURROUND_SOUND_MASK     (1<<SURROUND_SOUND)

#define NO_NOISE_REDUCTION      0 
#define NOISE_REDUCTION         1 

typedef struct { 
        unsigned char   mode;
} o_audio_encoder_mode; 

#define MONO_SOUND              0 
#define STEREO_SOUND            1 
#define SURROUND_SOUND          2 

typedef struct { 
        unsigned char   volume;
} o_audio_encoder_volume; 

#define MAX_VOLUME              255 

typedef struct { 
        unsigned char   nr_mode;
        signed char     balance;
        signed char     bass;
        signed char     mid;
        signed char     treble;
} o_audio_encoder_attributes;

#define MAX_BALANCE             127
#define MAX_EQUALIZATION        127 


/************************************************/
/* SERIAL PORT CONFIGURATION DRIVER DEFINITIONS */
/************************************************/
typedef struct { 
        unsigned char   ports;
} o_serial_sys_desc; 

typedef struct { 
        unsigned char   port;
        unsigned char   data_bits;
        unsigned char   stop_bits;
        unsigned char   parity;
        unsigned long   rate;
        unsigned char   flow_control;
} o_serial_attributes; 

#define STOP_BITS_ONE           0
#define STOP_BITS_ONE_PT_FIVE   1
#define STOP_BITS_TWO           2

#define NO_PARITY               0
#define ODD_PARITY              1
#define EVEN_PARITY             2

#define NO_FC                   0 
#define XON_XOFF_FC             1
#define HARDWARE_FC             2


/******************************************/
/* DEMODULATOR CONTROL DRIVER DEFINITIONS */
/******************************************/
typedef struct {
	long		number_of_demodulators;
} o_demodulator_sys_desc;

typedef struct {
	unsigned long	index;
	unsigned long	demodulator;
} o_demodulator_type;

typedef struct {
	unsigned long	low_freq;
	unsigned long	high_freq;
	unsigned long	switch_freq;
} o_demodulator_lnb;

typedef struct 
{
	unsigned long	demodulator;
	unsigned long	symbol_rates[16];
	unsigned long	modulations_mask;
	unsigned long	convolutions_mask;
	unsigned long	polarization_mask;
	unsigned char	analog_search;		
	unsigned char	afc_disabled;
} o_demodulator_scan_mode;

/* DVB S modulation masks */
#define MODULATION_QPSK		1			/* DVB value 0x01 */
#define MODULATION_16QAM	2			/* DVB value 0x11 */
#define MODULATION_32QAM	4
#define MODULATION_64QAM	8
#define MODULATION_128QAM	16
#define MODULATION_256QAM	32
#define MODULATION_COFDM	64
#define MODULATION_8PSK  	128			/* DVB value 0x10 */
#define MODULATION_AUTO     256
#define MODULATION_RESERVED_3	512
#define MODULATION_AM_AUDIO	1024
#define MODULATION_FM_AUDIO	2048
#define MODULATION_MAC_VIDEO	4096
#define MODULATION_NTSC_VIDEO	8192
#define MODULATION_PAL_VIDEO	16384
#define MODULATION_SECAM_VIDEO	32768

/* DVB S2 roll off masks */
#define ROLL_OFF_DVB_S2_POINT_35	((u_int32) 0x00000000)
#define ROLL_OFF_DVB_S2_POINT_25  ((u_int32) 0x40000000)
#define ROLL_OFF_DVB_S2_POINT_20  ((u_int32) 0x80000000)

/* DVB S FEC masks */
#define CONVOLUTION_1_OVER_2	1
#define CONVOLUTION_2_OVER_3	2
#define CONVOLUTION_3_OVER_4	4
#define CONVOLUTION_5_OVER_6	16
#define CONVOLUTION_7_OVER_8	32
#define CONVOLUTION_8_OVER_9	64
#define CONVOLUTION_3_OVER_5	128
#define CONVOLUTION_4_OVER_5	256
#define CONVOLUTION_9_OVER_10	512

#define POLARIZATION_HORIZONTAL	1
#define POLARIZATION_VERTICAL	2
#define POLARIZATION_LEFT	4
#define POLARIZATION_RIGHT	8

typedef struct {
	o_dvb_delivery_info	descriptor;
	unsigned long		hop_frequency;
	char			direction;
} o_demodulator_scan_request;

/* Signal data structures */
typedef struct o_demodulator_signal_tag
{
    unsigned char signal_strength;
    unsigned char signal_quality;
    unsigned char signal_lock;
}o_demodulator_signal;

#define MAX_STRENGTH                   255
#define MAX_QUALITY                    255

#define LOCATE_PREVIOUS		-1
#define LOCATE_EXACT		0
#define LOCATE_NEXT		    1

#define NOTIFY_DEMOD_LOCKED		    1
#define NOTIFY_DEMOD_END_OF_RANGE	2
#define NOTIFY_DEMOD_OUT_OF_BOUNDS	3
#define NOTIFY_DEMOD_UNLOCKED		4
#define NOTIFY_DEMOD_ABORTED		5
#define NOTIFY_DEMOD_LOCK_FAILED	6


/*********************************/
/* FONT SYSTEM QUERY DEFINITIONS */
/*********************************/
typedef struct {
	long		number_of_fonts;
} o_font_sys_desc;


/********************************/
/* BOX SYSTEM QUERY DEFINITIONS */
/********************************/
typedef struct {
	char		opentv_version[8];
	char		manufacturer[12];
	char		manufacturer_version[8];
} o_box_sys_desc;


/********************************/
/* OSD SYSTEM QUERY DEFINITIONS */
/********************************/
typedef struct {
	long		number_of_modes;
} o_osd_sys_desc;

/* for the "osd" ATTRIBUTES_DATA query */
typedef struct {
    u_int16   number_of_devices;      /* output values */
} o_osd_attributes;

/* for the "osd" DEVICE_DATA query */
typedef struct {
    u_int16   device_number;          /* those are input values for the get */
    u_int16   number_of_modes;        /* those are output values */
} o_osd_device;
    
/* for the "osd" MODE_DATA query */
typedef struct {
    u_int16   device_number;          /* those are input values for the get */
    u_int16   mode_number;
    u_int8    supported_depth;        /* those are output values */
    u_int8    color_model;
    u_int8    transparency_levels;
    u_int8    transparency_model;
    u_int16   aspect_ratio;
    u_int16   flags;
    u_int16   left;
    u_int16   top;
    u_int16   right;
    u_int16   bottom;
} o_osd_mode;

/*****************************************/
/* VIDEO DISPLAY LAYER QUERY DEFINITIONS */
/*****************************************/
typedef struct {
	unsigned char	depth;
	unsigned char	color_model;
	unsigned char	color_format;
	unsigned char	transparency_levels;
	unsigned short	width;
	unsigned short	height;
	unsigned short	horizontal_res;
	unsigned short	vertical_res;
	unsigned long	reserved;
} o_video_sys_desc;


/*****************************************/
/* IMAGE DISPLAY LAYER QUERY DEFINITIONS */
/*****************************************/
typedef struct {
	unsigned char	depth;
	unsigned char	color_model;
	unsigned char	color_format;
	unsigned char	transparency_levels;
	unsigned short	width;
	unsigned short	height;
	unsigned short	horizontal_res;
	unsigned short	vertical_res;
	unsigned long	reserved;
} o_image_sys_desc;


/**********************************/
/* JPEG DECODER QUERY DEFINITIONS */
/**********************************/
typedef struct {
	char		name[12];
	char		version[8];
	unsigned char	type;
} o_jpeg_sys_desc;

#define UNKNOWN_JPEG_DECODER	0
#define SOFTWARE_JPEG_DECODER	1 
#define HARDWARE_JPEG_DECODER	2
#define HYBRID_JPEG_DECODER	3


/******************************************/
/* AUDIO DECODER DEVICE QUERY DEFINITIONS */
/******************************************/
typedef struct {
	unsigned long	audio_formats;
} o_audio_sys_desc;

#define PCM_MASK		(1<<(PCM-1))
#define PURE_MPEG_MASK		(1<<(PURE_MPEG-1))
#define MPEG_PACKET_MASK	(1<<(MPEG_PACKET-1))
#define AC2_MASK		(1<<(AC2-1)) 
#define AC3_MASK		(1<<(AC3-1))
#define G729_DATA_MASK		(1<<(G729_DATA-1))
#define ENHANCED_AC3_MASK	(1<<(ENHANCED_AC3-1))
#define AAC_MASK			(1<<(AAC-1))


/***********************************************/
/* SMART-CARD CONFIGURATION DRIVER DEFINITIONS */
/***********************************************/
typedef struct {
        unsigned char   slots;
} o_smart_card_sys_desc; 

typedef struct { 
        unsigned char   slot;
        unsigned char   voltage;
} o_smart_card_attributes; 

typedef struct {
        unsigned char   slot;
        unsigned char   error;
        unsigned short  extended_error;
} o_smart_card_state; 

#define SMART_NO_ERROR                  0
#define SMART_NOT_INSERTED              1
#define SMART_CARD_INVALID              2
#define SMART_WRONG_TS_CHAR             3
#define SMART_OVERRUN_ERROR             4
#define SMART_PARITY_ERROR              5
#define SMART_FRAME_ERROR               6
#define SMART_NO_ANSWER                 7
#define SMART_NOT_RESET                 8
#define SMART_CHECKSUM_ERROR            9
#define SMART_DEVICE_TDA8006_ERROR      32


/**************************************/
/* REMOTE INPUT DRIVER DEFINTIONS */
/**************************************/
typedef struct {
    unsigned long max_external_devices;
} o_rmt_input_sys_desc ;

typedef struct {
    unsigned long interface;
    unsigned long device_id;
    unsigned long device_state;
} o_remote_input_state;

typedef enum {
    O_NO_INPUT=0,
    O_KEYBOARD_INPUT,
    O_XY_INPUT
} o_remote_input_type;

#define O_RMT_INPUT_CONNECTED      1
#define O_RMT_INPUT_LOW_BATTERY    2

#define O_UNINITIALIZED_DEVICE     1

/* SPIN LEDS DRIVER DEFINTIONS */
/**************************************/

#define SPIN_LED_PLAYBACK_1     0 /* Playback  0.. 7 */
#define SPIN_LED_RECORD_1       8 /* Record    8..15 */

#define SPIN_LED_PLAYBACK_1_MASK    (1<<SPIN_LED_PLAYBACK_1) 
#define SPIN_LED_RECORD_1_MASK      (1<<SPIN_LED_RECORD_1) 

typedef struct { 
        unsigned long  spin_led_mask;
} o_spin_led_sys_desc; 

#define SPIN_LED_DISABLE    0
#define SPIN_LED_ENABLE     1
#define SPIN_LED_DEMO_MODE  2

typedef struct { 
        unsigned long  spin_led;
        unsigned long  spin_mode;
} o_spin_led_mode;

#define SPIN_LED_FORWARD_DIR  0
#define SPIN_LED_REVERSE_DIR  1

#define SPIN_LED_PAUSE        0
#define SPIN_LED_SLOW         1
#define SPIN_LED_NORMAL       2
#define SPIN_LED_FAST         3

typedef struct {
        unsigned long  spin_led;
        unsigned long  spin_direction; /* SPIN_LED_FORWARD_DIR, SPIN_LED_REVERSE_DIR */
        unsigned long  spin_speed;     /* SPIN_LED_PAUSE, SPIN_LED_SLOW, SPIN_LED_NORMAL, SPIN_LED_FAST */
} o_spin_led_state;  

#define SPIN_LED_PAUSE_MASK   (1<<SPIN_LED_PAUSE)
#define SPIN_LED_SLOW_MASK    (1<<SPIN_LED_SLOW)
#define SPIN_LED_NORMAL_MASK  (1<<SPIN_LED_NORMAL)
#define SPIN_LED_FAST_MASK    (1<<SPIN_LED_FAST)

typedef struct {
        unsigned long spin_led;
        unsigned long speeds_mask;
        unsigned long reverse_capable;    /* Supports reverse speeds */
        unsigned long demo_mode_capable;  /* Supports demo mode */
} o_spin_led_attributes;

/******************************/
/* HD OUTPUT DEFINITIONS	  */
/******************************/

typedef enum
{
	FORMAT_PASS_THRU,
	FORMAT_576I,
	FORMAT_576P,
	FORMAT_720P,
	FORMAT_1080I
} hd_out_format_t;

#define FORMAT_576I_MASK		(1 << FORMAT_576I)
#define FORMAT_576P_MASK		(1 << FORMAT_576P)
#define FORMAT_720P_MASK		(1 << FORMAT_720P)
#define FORMAT_1080I_MASK		(1 << FORMAT_1080I)

#define HD_FORMAT_DEVICE_ADDED				0x00
#define HD_FORMAT_DEVICE_REMOVED			0x01
#define HD_FORMAT_DEVICE_CHANGED			0x02

typedef struct
{
	unsigned char	connected;
	unsigned int	supported_screen_format;
} o_hd_out_sys_desc;

typedef struct
{
	hd_out_format_t preferred_format;
} o_hd_out_format_data;

/* CEC related */
typedef enum
{
	CEC_ONE_TOUCH_PLAY,
	CEC_DEVICE_OSD_NAME
} cec_cmd_t;

typedef struct
{
	unsigned int cec_cmd;
	void* cec_cmd_data;	
} o_hd_out_cec_request_data;

/******************************/
/* AUDIO DELAY DEFINITIONS	  */
/******************************/

typedef struct
{
	unsigned char delay_units_ms;
	unsigned int delay_range_ms;
} o_audio_delay_sys_desc;

typedef struct
{
	int delay;
} o_audio_delay_state;

/******************************/
/* OTHER REQUIRED DEFINITIONS */
/******************************/
#define INFO_SYS_DRIVER_REQUEST	info.l[0]
#define INFO_SYS_DRIVER_ID	info.l[1]


/***********************************/
/* OPENTV 1.1 "LEGACY" DEFINITIONS */
/***********************************/
#define GRAPHIC_CAP_SYS_INFO            "graphic"
#define MEDIUM_SYS_INFO        		"medium"
#define FAST_DATA_PORT_SYS_INFO         "fd"
#define INPUT_DEVICES_SYS_INFO          "inputs"
#define REAL_TIME_CLOCK_SYS_INFO        "rtc"
#define OPENTV_VERSION_SYS_INFO		"opentv"
#define BOX_ID_SYS_INFO			"boxid"
#define TTX_SYS_INFO                    "teletext"

typedef struct _sys_info {
	charF			name;
	int			data_len;
	voidF			data;
	struct _sys_info	*next;
} sys_info_t;
	
typedef struct {
	char	manufacturer[12];
	char	manufacturer_version[8];
} box_sys_desc_t;

typedef struct {
	char	opentv_version[8];
} opentv_version_sys_desc_t;

typedef struct {
        u_int32 number_of_fonts;
} font_sys_desc_t;

typedef struct {
	u_int32 number_of_keyboards;
	u_int32	number_of_remote_controls;
	u_int32 number_of_xy_devices;			/* internal xy pointing device */
	u_int32 number_of_external_devices;		/* such as serial ports */
} input_devices_sys_desc_t;

void sys_info_register(sys_info_t *sys_desc);


/* G.729 Streaming related macros */
#define BUFFER_PARMS		(1)
#define TIMEOUT_PARMS		(2)
#define BYTES_TO_PROCESS	(3)
#define CONFIG_PARMS		(4)
#define G729_PARAMS_VERSION	(5)

#define LOW_MARK		(0x1)
#define BUFFER_SIZE		(0x2)

#define CONNECTION_TIMEOUT	(0x1)
#define INITIAL_READ_TIMEOUT	(0x2)
#define READ_TIMEOUT		(0x4)

#define SOURCE_TCP_IP		(1)
#define SOURCE_UDP_IP		(2)

#define DEST_G729		(0x01)
#define DEST_MPEG_AUDIO		(0x10)
#define DEST_MPEG_VIDEO		(0x20)

#define G729_STREAM_PORT_NUMBER	(9729)

#define G729_STREAM_VERSION	(1)



/***********************************/
/* DRIVER NAMES AND REQUEST VALUES */
/***********************************/
#define OUTPUT_SWITCH_DRIVER	"output_switch"
#define MODEM_DRIVER			"modem"
#define POWER_CONTROL_DRIVER	"power_control"
#define IR_BLASTER_DRIVER		"ir_blaster"
#define SCART_DRIVER			"scart"
#define BEEP_DRIVER				"beep"
#define AC3_DECODER_DRIVER		"ac3_decoder"

#define DEMODULATOR_1_DRIVER	"demodulator_1"
#define DEMODULATOR_2_DRIVER	"demodulator_2"
#define DEMODULATOR_3_DRIVER	"demodulator_3"
#define DEMODULATOR_4_DRIVER	"demodulator_4"
#define HDD_DRIVER				"hdd"

#define OUTPUT_SWITCH_SYS_INFO	OUTPUT_SWITCH_DRIVER
#define MODEM_SYS_INFO			MODEM_DRIVER
#define POWER_CONTROL_SYS_INFO	POWER_CONTROL_DRIVER
#define IR_BLASTER_SYS_INFO		IR_BLASTER_DRIVER
#define SCART_SYS_INFO			SCART_DRIVER
#define BEEP_SYS_INFO			BEEP_DRIVER
#define AC3_DECODER_SYS_INFO	AC3_DECODER_DRIVER

#define DEMODULATOR_1_SYS_INFO	DEMODULATOR_1_DRIVER
#define DEMODULATOR_2_SYS_INFO	DEMODULATOR_2_DRIVER
#define DEMODULATOR_3_SYS_INFO	DEMODULATOR_3_DRIVER
#define DEMODULATOR_4_SYS_INFO	DEMODULATOR_4_DRIVER

#define HDD_SYS_INFO			HDD_DRIVER

#define ID_DATA			0x40		/* define customer specific stuff starting at 0x40 */
#define NUMBER_DATA		0x41
#define BUILD_DATA		0x42
#define STATUS_DATA		0x43
#define SIGNAL_DATA		0x44
#define CONTENTS_DATA		0x45


/***************************************/
/* OUTPUT SWITCHING DRIVER DEFINITIONS */
/***************************************/
typedef struct { 
        unsigned char   scarts_mask;
} o_output_switch_sys_desc;

#define TV_SCART_MASK           (1<<TV_SCART)
#define VCR_SCART_MASK          (1<<VCR_SCART)
#define AUX_SCART_MASK          (1<<AUX_SCART)

typedef struct {
        unsigned char   mode;
} o_output_switch_mode; 

#define SWITCH_STANDBY          0
#define SWITCH_INTERNAL         1
#define SWITCH_TV               2
#define SWITCH_VCR              3
#define SWITCH_AUX              4

typedef struct {
        unsigned char   scart;
        unsigned char   function;
} o_output_switch_state;

#define SCART_FUNCTION_LOW	0
#define SCART_FUNCTION_MID	1
#define SCART_FUNCTION_HIGH	2

typedef struct {
        unsigned char   scart;
        unsigned char   signal_type;
	unsigned char   audio_mode;
} o_output_switch_attributes; 

#define TV_SCART                0
#define VCR_SCART               1
#define AUX_SCART               2

#define UNKNOWN_TYPE            0 
#define RGB_VIDEO               1
#define YC_VIDEO                2 
#define CVBS_VIDEO              3

#define NOTIFY_VCR_SCART_FUNCTION	1
#define NOTIFY_AUX_SCART_FUNCTION	2


/************************************/
/* SCART CONTROL DRIVER DEFINITIONS */
/************************************/
typedef struct { 
        unsigned char   scarts_mask;
} o_scart_sys_desc;

/* These are already defined for the Output Switching driver */
/* #define TV_SCART_MASK           (1<<TV_SCART) */
/* #define VCR_SCART_MASK          (1<<VCR_SCART) */
/* #define AUX_SCART_MASK          (1<<AUX_SCART) */

typedef struct {
        unsigned char   mode;
} o_scart_mode; 

#define SCARTS_OFF		0
#define SCARTS_ON		1
#define SCARTS_STANDBY		2

typedef struct {
        unsigned char   scart;
        unsigned char   pin8_state;
        unsigned char   pin16_state;
} o_scart_state;

/* These are already defined for the Output Switching driver */
/* #define TV_SCART                0 */
/* #define VCR_SCART               1 */
/* #define AUX_SCART               2 */

#define SCART_PIN_DISABLED	0
#define SCART_PIN_ENABLED	1

typedef struct {
        unsigned char   scart;
        unsigned char   pin8_enabled_voltage;
	unsigned char   pin16_enabled_voltage;
} o_scart_attributes; 

#define SCART_PIN_VOLTAGE_LOW	0
#define SCART_PIN_VOLTAGE_MID	1
#define SCART_PIN_VOLTAGE_HIGH	2


/******************************************/
/* MODEM CONFIGURATION DRIVER DEFINITIONS */
/******************************************/
typedef struct { 
        unsigned char   init_status;
} o_modem_sys_desc; 

#define MODEM_NEVER_INITIALIZED         0
#define MODEM_INITIALIZED               1

typedef struct {
        unsigned long   rate;
        unsigned char   status;
} o_modem_status;

#define MODEM_LINE_NOT_CONNECTED	0
#define MODEM_NOT_CONNECTED		1
#define MODEM_CONNECTED			2 
#define MODEM_CONNECTING		3 
#define MODEM_DISCONNECTING		4
#define MODEM_LINE_BUSY			5

#define MAX_PREFIX_CHARACTERS   16 

typedef struct { 
        unsigned char   all_prefix[MAX_PREFIX_CHARACTERS + 1];
        unsigned char   use_external_modem;
        unsigned char   exchange_type;
} o_modem_attributes;  

#define TONE_DIALING		0 
#define PULSE_DIALING		1 
#define DIGITAL_CONNECTION	2 

typedef struct { 
        unsigned long   voice_timeout;
} o_modem_connect;

typedef struct { 
	unsigned char	internal_port;
	unsigned char	external_port;
} o_modem_output;

/************************************/
/* POWER CONTROL DRIVER DEFINITIONS */
/************************************/
typedef struct {
        unsigned long   devices_mask;
        unsigned long   devices_states;
} o_power_control_sys_desc;

#define EC_DEVICE_POWER_MASK    (1<<EC_DEVICE_POWER) 
#define IR_DEVICE_POWER_MASK    (1<<IR_DEVICE_POWER)
#define LNB_POWER_MASK          (1<<LNB_POWER)

typedef struct { 
        unsigned char   device;
        unsigned char   status;
} o_power_control_mode; 

#define EC_DEVICE_POWER         0 
#define IR_DEVICE_POWER         1
#define LNB_POWER               2

#define DEVICE_POWER_OFF        0 
#define DEVICE_POWER_ON         1


/***************************************************/
/* STB SYSTEM INFORMATION CONTROL DRIVER ADDITIONS */
/***************************************************/
typedef struct {
	unsigned long	hardware_error_flags;
} o_box_status;

#define CPU_ERROR_FLAG		0x01
#define AV_ERROR_FLAG		0x02
#define CA_ERROR_FLAG		0x04

typedef struct { 
	unsigned char	signal_strength;
	unsigned char	signal_quality;
	unsigned char	signal_lock;
} o_box_signal;

/*#define MAX_STRENGTH		255
#define MAX_QUALITY		255*/


/********************************/
/* IR BLASTER DRIVER DEFINTIONS */
/********************************/
typedef struct {
	unsigned short	vcr_id;
	unsigned char	record_sequence_id;
	unsigned char	stop_sequence_id;
} o_ir_blaster_attributes;

typedef struct {
	unsigned short	vcr_id;
	unsigned char	number_of_records;
	unsigned char	number_of_stops;
} o_ir_blaster_number;

typedef struct {
	unsigned char	command;
} o_ir_blaster_output;

#define IR_SEND_STOP		0
#define IR_SEND_RECORD		1


/***************************/
/* BEEP DRIVER DEFINITIONS */
/***************************/
typedef struct {
	unsigned long	beeps_mask;
} o_beep_sys_desc;

#define BEEP_CLICK		0
#define BEEP_YES		1
#define BEEP_NO			2
#define BEEP_OKAY		3
#define BEEP_ERROR		4
#define BEEP_ATTENTION		5
#define BEEP_MAIL		6

#define BEEP_CLICK_MASK		(1<<BEEP_CLICK)
#define BEEP_YES_MASK		(1<<BEEP_YES)
#define BEEP_NO_MASK		(1<<BEEP_NO)
#define BEEP_OKAY_MASK		(1<<BEEP_OKAY)
#define BEEP_ERROR_MASK		(1<<BEEP_ERROR)
#define BEEP_ATTENTION_MASK	(1<<BEEP_ATTENTION)
#define BEEP_MAIL_MASK		(1<<BEEP_MAIL)

typedef struct {
	unsigned char	name;
	unsigned char	volume;
	unsigned short	duration;
} o_beep_attributes;

typedef struct {
	unsigned char	name;
	unsigned char	state;
} o_beep_state;

#define BEEP_SOUND_OFF		0
#define BEEP_SOUND_ON		1
#define BEEP_SOUND_PULSE	2


/**********************************/
/* AC3 DECODER DRIVER DEFINITIONS */
/**********************************/
typedef struct {
	unsigned long	spdif_mask;
	unsigned long	output_mask;
} o_ac3_decoder_sys_desc;

#define AC3_DECODER_SPDIF_AC3				0
#define AC3_DECODER_SPDIF_PCM				1
#define AC3_DECODER_SPDIF_BOTH				2
#define AC3_DECODER_SPDIF_NONE              3

#define AC3_DECODER_SPDIF_AC3_MASK			(1<<AC3_DECODER_SPDIF_AC3)
#define AC3_DECODER_SPDIF_PCM_MASK			(1<<AC3_DECODER_SPDIF_PCM)
#define AC3_DECODER_SPDIF_BOTH_MASK			(1<<AC3_DECODER_SPDIF_BOTH)
#define AC3_DECODER_SPDIF_NONE_MASK			(1<<AC3_DECODER_SPDIF_NONE)

#define AC3_DECODER_OUTPUT_LINE				0
#define AC3_DECODER_OUTPUT_COMPRESSED		1

#define AC3_DECODER_OUTPUT_LINE_MASK		(1<<AC3_DECODER_OUTPUT_LINE)
#define AC3_DECODER_OUTPUT_COMPRESSED_MASK	(1<<AC3_DECODER_OUTPUT_COMPRESSED)

typedef struct {
	long			spdif_mode;
} o_ac3_decoder_mode;

typedef struct {
	long			ac3_output;
} o_ac3_decoder_output;


/****************************************/
/******** HDD DRIVER DEFINITIONS*********/
/****************************************/

/* hard disk attributes struct */
typedef struct{
	unsigned long		relocated_sector_count;
	unsigned long 		device_power_cycle_count;
	signed long		temperature;
	signed long 		hdd_condition;
	signed long 		is_hdd_known;
}o_hdd_atributes;

#define HDD_CONDITION_OK			 0
#define HDD_CONDITION_IMMIMENT_FAILURE		-2
#define HDD_CONDITION_FAILURE			-4

/* Request values for SQ&C */ 
#define HDD_ATTRIBUTES_DATA			0x04
#define HDD_TEST_DATA				0x05 /* needs approval */

/* Test Data Struct */
typedef struct{
	unsigned long		result;		
} o_hdd_test_data; 

/* Test Data Values */
#define HDD_TEST_NO_ERROR		0x0
#define HDD_TEST_MINOR_ERRORS		0x1
#define HDD_TEST_MAJOR_ERRORS		0x2
#define HDD_TEST_FAT_ERRORS		0x3
#define HDD_TEST_FAILED_RUN		0x4

/* hdd system description */
#define HDD_MAX_NAME_LENGTH  	16
#define HDD_MAX_MODEL_LENGTH 	16

typedef struct{
	unsigned char	hdd_name[HDD_MAX_NAME_LENGTH];
	unsigned char	hdd_model[HDD_MAX_MODEL_LENGTH];
}o_hdd_sys_desc_t;



/*----------------------------------------------------------------------
|	includes
+---------------------------------------------------------------------*/

/*----------------------------------------------------------------------
|	types and macros
+---------------------------------------------------------------------*/
#define OSD_MODE_INTERLACED                        0x00000001
#define OSD_MODE_PALETTE_CAPABLE                   0x00000002
#define OSD_MODE_CURSOR_CAPABLE                    0x00000004
#define OSD_MODE_LIMITED_REGION                    0x00000008
#define OSD_MODE_VIDEO_DEPENDENT                   0x00000010
#define OSD_MODE_MULTIPLE_REGIONS_CAPABLE          0x00000020
#define OSD_MODE_MULTIPLE_DEPTHS_CAPABLE           0x00000040
#define OSD_MODE_MULTIPLE_PALETTES_CAPABLE         0x00000080
#define OSD_MODE_MULTIPLE_TRANSPARENCIES_CAPABLE   0x00000100

typedef int RegionHandle;

typedef struct {
    u_int16 number_of_modes;
    u_int16 reserved1l;
    u_int32 reserved2;
    u_int32 reserved3;
    u_int32 reserved4;
} DeviceInfo;

/* Supported depths for the driver */
#define OSD_DEPTH_2_BITS  0x01
#define OSD_DEPTH_4_BITS  0x02
#define OSD_DEPTH_8_BITS  0x04

/* when adding a model, make sure it is consistent in
 * O_palette_set_transparency for compatibility reasons */
typedef enum {
    TRANSPARENCY_NO_MODEL,
    TRANSPARENCY_ENTRY_0_MODEL,
    TRANSPARENCY_GLOBAL_LEVEL_MODEL,
    TRANSPARENCY_INDIVIDUAL_LEVELS_MODEL,
    TRANSPARENCY_HYBRID_1_MODEL
} TransparencyModel;

/* default palette rgb definitions */

#define	DEFAULT_PALETTE_0_RED		0x00
#define	DEFAULT_PALETTE_0_GREEN		0x00
#define	DEFAULT_PALETTE_0_BLUE		0x00

#define	DEFAULT_PALETTE_1_RED		0x80
#define	DEFAULT_PALETTE_1_GREEN		0x80
#define	DEFAULT_PALETTE_1_BLUE		0x80

#define	DEFAULT_PALETTE_2_RED		0x00
#define	DEFAULT_PALETTE_2_GREEN		0x00
#define	DEFAULT_PALETTE_2_BLUE		0xff

#define	DEFAULT_PALETTE_3_RED		0xff
#define	DEFAULT_PALETTE_3_GREEN		0x00
#define	DEFAULT_PALETTE_3_BLUE		0x00

/* lavender */
#define	DEFAULT_PALETTE_4_RED		0xE6
#define	DEFAULT_PALETTE_4_GREEN		0xE6
#define	DEFAULT_PALETTE_4_BLUE		0xFA

/* slate blue */
#define	DEFAULT_PALETTE_5_RED		0x6A
#define	DEFAULT_PALETTE_5_GREEN		0x5A
#define	DEFAULT_PALETTE_5_BLUE		0xCD

/* hot pink */
#define	DEFAULT_PALETTE_6_RED		0xFF
#define	DEFAULT_PALETTE_6_GREEN		0x69
#define	DEFAULT_PALETTE_6_BLUE		0xB4

/* orange */
#define	DEFAULT_PALETTE_7_RED		0xEE
#define	DEFAULT_PALETTE_7_GREEN		0x9A
#define	DEFAULT_PALETTE_7_BLUE		0x00

/* cyan */
#define	DEFAULT_PALETTE_8_RED		0x00
#define	DEFAULT_PALETTE_8_GREEN		0xFF
#define	DEFAULT_PALETTE_8_BLUE		0xFF

/* aquamarine */
#define	DEFAULT_PALETTE_9_RED		0x7F
#define	DEFAULT_PALETTE_9_GREEN		0xFF
#define	DEFAULT_PALETTE_9_BLUE		0xD4

/* sea green */
#define	DEFAULT_PALETTE_10_RED		0x2E
#define	DEFAULT_PALETTE_10_GREEN	0x8B
#define	DEFAULT_PALETTE_10_BLUE		0x57

/* chartreuse */
#define	DEFAULT_PALETTE_11_RED		0x7F
#define	DEFAULT_PALETTE_11_GREEN	0xFF
#define	DEFAULT_PALETTE_11_BLUE		0x00

/* tomato */
#define	DEFAULT_PALETTE_12_RED		0xFF
#define	DEFAULT_PALETTE_12_GREEN	0x63
#define	DEFAULT_PALETTE_12_BLUE		0x47

/* khaki */
#define	DEFAULT_PALETTE_13_RED		0xF0
#define	DEFAULT_PALETTE_13_GREEN	0xE6
#define	DEFAULT_PALETTE_13_BLUE		0x8C

/* gold */
#define	DEFAULT_PALETTE_14_RED		0xFF
#define	DEFAULT_PALETTE_14_GREEN	0xD7
#define	DEFAULT_PALETTE_14_BLUE		0x00

/* saddle brown */
#define	DEFAULT_PALETTE_15_RED		0x8B
#define	DEFAULT_PALETTE_15_GREEN	0x45
#define	DEFAULT_PALETTE_15_BLUE		0x13

typedef u_int32 cursor_handle;
#define CURSOR_NULL_HANDLE 0

farptr_define(short)

/* error codes, all negative numbers, except success, because of
 * osd_region_create */
#define OSD_SUCCESS                    (0)
#define OSD_INVALID_DEVICE             (-1)
#define OSD_INVALID_MODE               (-2)
#define OSD_INVALID_REGION             (-3)
#define OSD_OUT_OF_RESOURCES           (-4)
#define OSD_INVALID_BOUNDS             (-5)
#define OSD_INVALID_DEPTH              (-6)
#define OSD_REGION_NOT_SHOWN           (-7)
#define OSD_INVALID_COORDINATES        (-8)
#define OSD_INVALID_COMMAND            (-9)
#define OSD_INVALID_PARAMS             (-10)
#define OSD_RL_FILL_NOT_DONE           (-11)
#define OSD_GRAB_NOT_DONE              (-12)
#define OSD_SCROLL_NOT_DONE            (-13)

/*----------------------------------------------------------------------
|	driver function specs
+---------------------------------------------------------------------*/
typedef struct {
    /* structure for system query and control registration */
    sys_driver_ftable osd_query_control_ftable;

    /* ------------ OSD regions ---------------------------------- */
    RegionHandle (*osd_region_create)(u_int16 device, Rect *bounds,
                                      u_int8 depth);
    int          (*osd_region_resize)(RegionHandle id, Rect *bounds);
    int          (*osd_region_delete)(RegionHandle id);
    int          (*osd_region_show)(RegionHandle id);
    int          (*osd_region_hide)(RegionHandle id);
    int          (*osd_region_set_xy) (RegionHandle id, short x, short y);
    int          (*osd_region_set_palette)(RegionHandle id, Palette palette);
    int          (*osd_region_set_transparency)(RegionHandle id, u_int8 level);

    int          (*osd_region_blit)(RegionHandle id, u_int8 *data,
                                    u_int16 bytes_per_line, Rect *dst);
    int          (*osd_region_grab)(RegionHandle id, u_int8 *data, Rect *dst);
    int          (*osd_region_mirror)(RegionHandle from, RegionHandle to);
    int          (*osd_region_rect_fixup)(RegionHandle id, Rect *rect);
    int          (*osd_region_fill)(RegionHandle id, u_int32 color, Rect *dst);
    int          (*osd_region_rl_fill)(RegionHandle id, PixMapF pix,
                                       Rect *dst);
    int          (*osd_region_scroll)(RegionHandle id, Rect *rect,
                                      short x, short y);
    
    /* ------------ OSD ------------------------------------------ */
    int      (*osd_display_enable)(u_int16 device);
    int      (*osd_display_disable)(u_int16 device);
    int      (*osd_display_set_mode)(u_int16 device, u_int16 mode);
    int      (*osd_display_get_mode)(u_int16 device, u_int16 *mode);
    int      (*osd_display_get_startup_config)(u_int16 device, u_int16 mode,
                                               Rect *bounds, u_int8 *depth,
                                               ColorModel *color_model);

  /* ------------- CURSOR  -------------------------------------*/
    cursor_handle (*osd_cursor_create)(u_int8F data, u_int8 width,
                                   u_int8 height,
                                   u_int8 dx, u_int8 dy);
    int           (*osd_cursor_delete)(cursor_handle cursor);
    void          (*osd_cursor_set)(cursor_handle cursor);
    cursor_handle (*osd_cursor_get)(void);
    void          (*osd_cursor_set_xy)(short x, short y);
    void          (*osd_cursor_set_xy_no_clip)(short x, short y);
    void          (*osd_cursor_xy_clip)(short *x, short *y);
    void          (*osd_cursor_get_xy)(shortF x, shortF y);
    void          (*osd_cursor_get_xy_near)(short *x, short *y);
    void          (*osd_cursor_show)(void);
    void          (*osd_cursor_hide)(void);
    void          (*osd_cursor_clean_up)(void);
    void          (*osd_cursor_warm_init)(void);
} osd_driver_ftable;

void osd_driver_register (osd_driver_ftable *table);




/* ---------------------------------------------------------------------------
 * Definitions
 * ------------------------------------------------------------------------ */
typedef enum {
	/* original AV service task commands */
	O_AV_CLOSE = 1,
	O_AV_PLAY_VIDEO,
	O_AV_PLAY_AUDIO,
	O_AV_PLAY_SYNC_AUDIO,
	O_AV_PLAY_SOUND,
	O_AV_BLANK_SCREEN,
	O_AV_UNBLANK_SCREEN,
	O_AV_MUTE_AUDIO,
	O_AV_UNMUTE_AUDIO,
	O_AV_STOP,
	O_AV_PAUSE,
	O_AV_RESUME,
	O_AV_REPORT_TIME_CODE,
	O_AV_FREEZE_FRAME_AT_TIME_CODE,
	O_AV_FEED_DATA,
	O_AV_MARK_DATA,
	O_AV_TURN_AUDIO_SYNC_OFF,
	O_AV_TURN_AUDIO_SYNC_ON,
	O_AV_FLUSH_DATA,

	/* video extensions */
	O_VIDEO_SET_WINDOW,
	O_VIDEO_SET_VERTICAL_SCALING,
	O_VIDEO_SET_HORIZONTAL_SCALING,
	O_VIDEO_SET_OFFSET_VECTOR,
	O_VIDEO_SET_AUTO_MODE,
	O_VIDEO_FILL,
	O_VIDEO_SET_BACKGROUND_COLOR,
	O_VIDEO_SET_BACKGROUND_TRANSPARENCY,
	O_IMAGE_SET_WINDOW,
	O_IMAGE_SET_VERTICAL_SCALING,
	O_IMAGE_SET_HORIZONTAL_SCALING,
	O_IMAGE_SET_OFFSET_VECTOR,
	O_IMAGE_SET_AUTO_MODE,
	O_IMAGE_SET_BACKGROUND_TRANSPARENCY,
	/* image extensions */
	O_IMAGE_SCREEN_NEW,
	O_IMAGE_SCREEN_NEW_FROM_STILL,
	O_IMAGE_SCREEN_DELETE,
	O_VIDEO_SET_SCREEN,
	O_IMAGE_SET_SCREEN,
	O_IMAGE_SET_SPLIT_SCREEN,
	O_IMAGE_SCREEN_PAINT_STILL,
	O_IMAGE_SCREEN_PAINT_OBJECT,
	O_IMAGE_SCREEN_SHOW_OBJECTS,
	O_IMAGE_SCREEN_HIDE_OBJECTS,
	O_IMAGE_SCREEN_FILL,
	O_IMAGE_SCREEN_COPY_RECT,
	O_OBJECT_NEW_FROM_STILL,
	O_OBJECT_NEW_FROM_SCREEN,
	O_OBJECT_DELETE,
	O_OBJECT_SET_XY,
	O_OBJECT_SET_IMAGE_SCREEN,
	O_OBJECT_SET_DISPLAY_DEPTH,
	O_OBJECT_SHOW,
	O_OBJECT_HIDE,
	/* audio extensions */
	O_AUDIO_SET_VOLUME,
	O_AUDIO_DEVICE_MUTE,
	O_AUDIO_DEVICE_UNMUTE,
	O_AUDIO_SET_FORMAT,

	/* G.729 Audio */
	O_AV_START_STREAMING_G729,
	O_AV_STOP_STREAMING_G729
} av_command_code_t;

#define AV_BAD_STREAM			(-1)
#define AV_COMMAND_NOT_ACCEPTED		FAILURE		/* -1 */
#define AV_COMMAND_ACCEPTED		SUCCESS		/* 0 */

#define INFO_AV_COMMAND			info.l[0]
#define INFO_AV_STREAM			info.l[1]
#define INFO_STATUS			info.l[0]
#define INFO_HANDLE			info.l[1]

typedef enum {
	MSG_TYPE_AV_COMMAND_SUCCESS,
	MSG_TYPE_AV_COMMAND_FAILURE,
	G729_UNABLE_TO_CREATE_SOCKET,
	G729_UNABLE_TO_ESTABLISH_CONNECTION,
	G729_UNABLE_TO_ALLOCATE_BUFFER,
	G729_PPP_LINK_UNAVAILABLE,
	G729_CONNECTION_TIMED_OUT,
	G729_CONNECTION_CLOSED,
	G729_DRIVER_ERROR,
	G729_ASKED_TO_STOP,
	G729_SUCCESSFULLY_COMPLETED
} av_message_type_t;

typedef int32		av_stream;
typedef u_int32		av_id_t;

typedef enum {
	HORIZONTAL_DIR = 0,
	VERTICAL_DIR
} o_direction;

typedef enum {
	VIDEO_MEMORY_FIRST = 0,
	VIDEO_MEMORY,
	SYSTEM_MEMORY
} o_memory;

typedef enum {
	MPEG_OBJECT = 0,
	JPEG_OBJECT = 4,
	JPEGx2_OBJECT,
	JPEGx05_OBJECT,
	AVC_OBJECT

} o_still_type;

typedef u_int32			o_image;
typedef u_int32			o_object;

#define NO_SCREEN		((o_image) 0)

#define AUTO_NONE		(0)
#define AUTO_SCALING		(1)
#define AUTO_OFFSET_VECTOR	(2)
#define AUTO_WINDOW		(4)
#define AUTO_ALL		(AUTO_SCALING|AUTO_OFFSET_VECTOR|AUTO_WINDOW)

#define AV_SCALE_CONSTANT	(1024L)
#define MAX_IMAGE_SCREENS	(8)
#define MAX_IMAGE_OBJECTS	(24)

typedef enum {
	SCREEN_INVALID_HANDLE = -1,
	SCREEN_COMPLETE = 0,
	SCREEN_UPDATING,
	SCREEN_CREATE_DECODE_PENDING,
	SCREEN_PAINT_DECODE_PENDING,
	SCREEN_CREATE_DECODE_FAILED,
	SCREEN_PAINT_DECODE_FAILED,
	SCREEN_CREATE_MALLOC_FAILED,
	SCREEN_PAINT_FAILED,		/* for an unknown reason */
	SCREEN_CREATE_FAILED,		/* for an unknown reason */
	SCREEN_UPDATE_FAILED,		/* for an unknown reason */
	SCREEN_INVALID_REGION,
	SCREEN_NOT_CREATED
} image_screen_status_t;

typedef enum {
	OBJECT_INVALID_HANDLE = -1,
	OBJECT_COMPLETE = 0,
	OBJECT_COMPLETE_AND_VISIBLE,
	OBJECT_CREATE_DECODE_PENDING,
	OBJECT_CREATE_DECODE_FAILED,
	OBJECT_CREATE_MALLOC_FAILED,
	OBJECT_CREATE_FAILED,		/* for an unknown reason */
	OBJECT_INVALID_REGION,
	OBJECT_NOT_CREATED
} object_status_t;


/* Definitions for video open mode, to be used by audio video drivers */

typedef enum {
	DECIDE_YOURSELF = VIDEO_UNKNOWN_MODE,
	USE_PTS = VIDEO_PTS_MODE,			/* As in DirecTV */
	USE_VBV_DELAY = VIDEO_VBV_DELAY_MODE,		/* MPEG standard for pure video stream */
	USE_NONREAL_TIME_MODE = VIDEO_NONREAL_TIME_MODE,
	USE_NONREAL_TIME_MODE_NO_DISPLAY = VIDEO_NONREAL_TIME_MODE_NO_DISPLAY,
	USE_AVC_PTS = VIDEO_AVC_PTS_MODE,
	USE_AVC_VBV_DELAY = VIDEO_AVC_VBV_DELAY_MODE,
	USE_AVC_NONREAL_TIME_MODE = VIDEO_AVC_NONREAL_TIME_MODE,
	USE_AVC_NONREAL_TIME_MODE_NO_DISPLAY = VIDEO_AVC_NONREAL_TIME_MODE_NO_DISPLAY

} video_starting_mode;

/* Definitions for audio open mode to be used by audio video drivers */

typedef enum {
	UNSPECIFIED = AUDIO_UNSPECIFIED_FORMAT,
	PCM = AUDIO_PCM_FORMAT,
	PURE_MPEG_1 = AUDIO_PURE_MPEG1_FORMAT,
	MPEG_PACKET = AUDIO_MPEG_PACKET_FORMAT,
	AC2 = AUDIO_AC2_FORMAT,
	AC3 = AUDIO_AC3_FORMAT,
	G729_DATA = AUDIO_G729_DATA_FORMAT,
	PURE_MPEG = PURE_MPEG_1,				/* need this for sysqryx.h */
	ENHANCED_AC3 = AUDIO_ENHANCED_AC3_FORMAT,
	AAC = AUDIO_AAC_FORMAT
} audio_format;

#define AUDIO_FORMAT_MASK(x) ((1)<<((x)-1))

typedef struct {
	u_int8		hour;
	u_int8		minute;
	u_int8		second;
	u_int8		frame;
} time_code_t;		

typedef enum {
	AV_REPORT_TIME_CODE = O_AV_REPORT_TIME_CODE,
	AV_FREEZE_FRAME_AT_TIME_CODE = O_AV_FREEZE_FRAME_AT_TIME_CODE
} av_set_time_code_mode;
	
/* structure for system query registration */
typedef struct {
	u_int32		memory_support;
	u_int32		time_code_sync_support;
} av_sys_desc_t;


typedef struct {
	unsigned short	width;
	unsigned short	height;
	unsigned long	address;
} image_screen_t;
typedef image_screen_t *	imageF;

typedef struct {
	unsigned short	width;
	unsigned short	height;
	unsigned long	bitmap_address;
	unsigned long	cache_address;
	unsigned char	memory; 
} object_t;
typedef object_t *		objectF;

typedef struct {
	unsigned char	depth;
	unsigned char	color_model;
	unsigned char	color_format;
	unsigned char	transparency_levels;
	unsigned short	width;
	unsigned short	height;
	unsigned short	horizontal_res;
	unsigned short	vertical_res;
	unsigned long	reserved;
} display_sys_desc_t;		/* system query structure for video and image
				   layers.  This must be identical to the
				   o_video_sys_desc and o_image_sys_desc
				   structures. */

typedef int *			intF;

/* SB_AC3_CHANGES */

typedef enum {
    O_AV_DELIVERY_FROM_MEMORY,  /* audio stream will be played using play-from-memory */
    O_AV_DELIVERY_BROADCAST     /* audio stream will be played using the broadcast connection */
} o_av_delivery_t;

/* END SB_AC3_CHANGES */


/* Function table for registration of the audio-video services. */
typedef struct {
	/* system query components */
	sys_driver_ftable	av_control_driver;
	display_sys_desc_t	video_sys_info;
	display_sys_desc_t	image_sys_info;
	unsigned long		audio_formats_mask;
	/* audio service functions */
	voidF		(*audio_get_buffer)(void);
	int		(*audio_buffer_size)(void);
	int		(*audio_data_ready)(farcir_q *q);
	void		(*audio_report_empty_data)(void);
	void		(*audio_play)(audio_format a_format, int sync);
	void		(*audio_stop)(void);
	void		(*audio_pause)(void);
	void		(*audio_resume)(void);
	void		(*audio_mute)(void);
	void		(*audio_unmute)(void);
	void		(*audio_turn_sync_off)(void);
	void		(*audio_turn_sync_on)(void);
	int		(*audio_set_volume)(int volume);
	int		(*audio_get_volume)(void);
	/* video service functions */
	voidF		(*video_get_buffer)(void);
	int		(*video_buffer_size)(void);
	int		(*video_data_ready)(farcir_q *q);
	void		(*video_report_empty_data)(void);
	void		(*video_play)(video_starting_mode starting_mode);
	void		(*video_stop)(void);
	void		(*video_pause)(void);
	void		(*video_resume)(void);
	void		(*video_blank)(void);
	void		(*video_unblank)(void);
	/* timecode functions */
	int		(*av_set_time_code)(time_code_t time_code, av_set_time_code_mode mode);
	int		(*av_cancel_time_code)(av_set_time_code_mode mode); 
	int		(*av_get_time_code)(time_code_t *cur_time_code);
	/* video layer functions */
	int		(*video_set_window)(RectF coords);
	void		(*video_get_window)(RectF coords);
	int		(*video_set_horizontal_scaling)(intF scale_factor);
	int		(*video_set_vertical_scaling)(intF scale_factor);
	int		(*video_get_horizontal_scaling)(void);
	int		(*video_get_vertical_scaling)(void);
	int		(*video_set_offset_vector)(intF pan, intF scan);
	void		(*video_get_offset_vector)(intF pan, intF scan);
	int		(*video_set_auto_mode)(int mode);
	int		(*video_get_auto_mode)(void);
	int		(*video_color_fill)(const color_defF color);
	int		(*video_set_background_color)(const color_defF color);
	int		(*video_get_background_color)(color_defF color);
	int		(*video_set_background_mix_factor)(int mix);
	int		(*video_get_background_mix_factor)(void);
	int		(*video_image_get_width)(void);
	int		(*video_image_get_height)(void);
	int		(*video_image_screen_enable)(const imageF screen);
	void		(*video_image_screen_disable)(void);
	/* image layer functions */
	int		(*image_set_window)(RectF coords);
	void		(*image_get_window)(RectF coords);
	int		(*image_set_horizontal_scaling)(intF scale_factor);
	int		(*image_set_vertical_scaling)(intF scale_factor);
	int		(*image_get_horizontal_scaling)(void);
	int		(*image_get_vertical_scaling)(void);
	int		(*image_set_offset_vector)(intF pan, intF scan);
	void		(*image_get_offset_vector)(intF pan, intF scan);
	int		(*image_set_auto_mode)(int mode);
	int		(*image_get_auto_mode)(void);
	int		(*image_set_background_mix_factor)(int mix);
	int		(*image_get_background_mix_factor)(void);
	int		(*image_screen_enable)(const imageF screen);
	int		(*image_split_screen_enable)(const imageF top_screen, const imageF bot_screen, int top_lines);
	void		(*image_screen_disable)(void);
	int		(*image_screen_color_fill)(const imageF screen, const color_defF color, const RectF coords);
	void		(*image_screen_rect_fixup)(RectF coords, bool up_size);
	void		(*image_screen_object_rect_fixup)(RectF coords);
	int		(*image_screen_calculate_buffer_size)(int width, int height);
	int		(*image_screen_object_calculate_buffer_size)(int width, int height);
	/* memory manipulation functions */
	int		(*mem_video_alloc)(size_t size);
	int		(*mem_video_realloc)(int id, size_t size);
	void		(*mem_video_free)(int id);
	void		(*mem_video_free_all)(void);
	int		(*copy_image_rect_to_object_xy)(const imageF source, const RectF coords, const objectF dest, int x, int y, bool use_cache);
	int		(*copy_object_rect_to_image_xy)(const objectF source, const RectF coords, const imageF dest, int x, int y, bool use_cache);
	int		(*copy_object_rect_to_object_xy)(const objectF source, const RectF coords, bool use_source_cache, const objectF dest, int x, int y, bool use_dest_cache);
	int		(*copy_image_rect_to_image_xy)(const imageF source, const RectF coords, const imageF dest, int x, int y);
	int		(*copy_video_rect_to_object_xy)(const RectF coords, const objectF dest, int x, int y, bool use_cache);
	int		(*copy_video_rect_to_image_xy)(const RectF coords, const imageF dest, int x, int y);
} av_driver_ftable;


/* Table used when registering additional audio devices */
typedef struct
{
	/* initialization parameters */
	voidF (* audio_device_get_buffer)(void);
	int   (* audio_device_get_buffer_size)(void);
	/* volume control */
	void  (* audio_device_mute)(void);
	void  (* audio_device_unmute)(void);
	int   (* audio_device_set_volume)(int volume);
	int   (* audio_device_get_volume)(void);
	/* decode control */
	void  (* audio_device_play)(audio_format format);
	void  (* audio_device_stop)(void);
	void  (* audio_device_pause)(void);
	void  (* audio_device_resume)(void);
	/* data transfer */
	int   (* audio_device_data_ready)(farcir_q *queue);
	void  (* audio_device_report_empty_data)(void);
} audio_device_ftable;


/* ---------------------------------------------------------------------------
 * Native Code Library Function Prototypes
 * ------------------------------------------------------------------------ */
av_stream av_open(program_h program, av_id_t desc_handle);
av_stream av_memory_open(void);
int av_reopen(av_stream, program_h program, av_id_t desc_handle);
int av_close(av_stream stream);
int av_play_video(av_stream stream);
int av_play_audio(av_stream stream);
int av_play_sync_audio(av_stream audio_stream, av_stream video_stream);
int av_stop(av_stream stream);
int av_blank_screen(void);
int av_unblank_screen(void);
int av_mute_audio(void);
int av_unmute_audio(void);
int av_feed_data(av_stream stream, voidF buf, u_int32 size);
int av_mark_data(av_stream stream);
int av_flush_data(av_stream stream);

av_stream av_current_video_stream(void);
av_stream av_current_audio_stream(void);


/* ---------------------------------------------------------------------------
 * OpenTV Supplied functions (to be called by the driver)
 * ------------------------------------------------------------------------ */
void av_video_driver_failure(void);
void av_audio_driver_failure(void);
void av_driver_failure(void);
void av_command_done(void);
void av_command_failed(void);
void av_time_code_notify(av_set_time_code_mode notify_reason);

int av_driver_register(av_driver_ftable *table);

void o_audio_device_associate(int, audio_format);
int  o_audio_device_register(audio_device_ftable *table);
void o_audio_device_command_done (int driver_id);
void o_audio_device_command_failed (int driver_id);
void o_audio_device_failure (int driver_id);

/* SB_AC3_CHANGES */
bool o_av_is_audio_format_supported(o_av_delivery_t delivery, audio_format format);
/*END SB_AC3_CHANGES */
unsigned long o_av_get_audio_formats_supported(o_av_delivery_t delivery);


typedef struct
{
	unsigned long timeout;  /* Time that G.729 thread waits on socket before returning error */
	unsigned long filesize; /* Filesize that G.729 thread can expect from server.
	                           maybe zero to indicate that the stream is live.    */
} g729_stream_info_t; 



typedef enum {
        O_REC_COND_FAILED,                                /* open or start failed */
        O_REC_COND_READY,                                 /* open succeeded */
        O_REC_COND_STARTED,                               /* start succeeded */
        O_REC_COND_STOPPED,                               /* stop succeeded or was forced */
        O_REC_COND_CLOSED,                                /* close succeeded or was forced */
        O_REC_COND_TRACK_ADDED,
        O_REC_COND_TRACK_NOT_ADDED,
        O_REC_COND_TRACK_REMOVED,
        O_REC_COND_TRACK_NOT_REMOVED,
        O_REC_COND_STATUS
} o_rec_cond_t;

typedef enum {
        O_REC_REASON_AS_REQUESTED,                /* default "success" reason */
        O_REC_REASON_OUT_OF_SPACE,                /* stop reason */
        O_REC_REASON_END_OF_FILE,                 /* stop reason */
        O_REC_REASON_INVALID_HANDLE,
        O_REC_REASON_INVALID_COMMAND,
        O_REC_REASON_NO_ACCESS,
        O_REC_REASON_REACH_MAX_TRACK,
        O_REC_REASON_NO_TRACKS,
        O_REC_REASON_NO_VIRT_PMT,
        O_REC_REASON_DISCONNECTED,
        O_REC_REASON_COULD_NOT_OPEN,
        O_REC_REASON_CRITICAL_FAILURE,
        O_REC_REASON_NOT_SUPPORTED,              
        O_REC_REASON_DRIVER_FAILED
} o_rec_reason_t;

typedef enum {
	O_REC_INFO_SPACE_WARNING,
	O_REC_INFO_REACH_LIMIT,
	O_REC_INFO_BUFFER_WRAP
} o_rec_info_t;

/* ---------------------------------------------------------------------------
 * RECORD DRIVER DEFINITIONS
 * ------------------------------------------------------------------------ */
#define O_REC_TRACK_CHANGE_OK			0x01
#define O_REC_TRACK_CHANGE_STOP_START		0x02
#define O_REC_CIRCULAR_MODE_OK			0x10
#define O_REC_APPEND_MODE_OK			0x20
#define RECORD_DESTINATION_CLASS_DEFAULT_NAME   "record_class"

typedef enum {
	O_REC_CIRCULAR,
	O_REC_TRUNCATE,
	O_REC_APPEND
} o_rec_mode_t;

typedef enum {
	O_RCD_COND_FAILED,			/* open or start failed */
	O_RCD_COND_READY,			/* open succeeded */
	O_RCD_COND_SPACE_WARNING,		/* warning of insufficient space for complete recording */
	O_RCD_COND_WRAP,			/* circular recording wrapped around */
	O_RCD_COND_STARTED,			/* start succeeded */
	O_RCD_COND_STOPPED,			/* stop succeeded or was forced */
	O_RCD_COND_CLOSED,			/* close succeeded */
	O_RCD_COND_REACH_LIMIT			/* warning of reaching the end of file */
} o_rec_drv_cond_t;

typedef enum {
	O_RCD_REASON_AS_REQUESTED,		/* default "success" reason */
	O_RCD_REASON_OUT_OF_SPACE,		/* stop reason */
	O_RCD_REASON_END_OF_FILE,		/* the end of the file is reached */
	O_RCD_REASON_COULD_NOT_START,		/* unspecified failure to start */
	O_RCD_REASON_COULD_NOT_OPEN,		/* unspecified failure to open */
	O_RCD_REASON_NOT_SUPPORTED,		/* operation not supported */
	O_RCD_REASON_CRITICAL_FAILURE	 	/* any failure that can not be recovered */
} o_rec_drv_reason_t;

/* ---------------------------------------------------------------------------
 * FUNCTIONS 
 * ------------------------------------------------------------------------ */
void record_dest_class_register(const char* name);

typedef void (*o_record_nfy_fct)(o_pipe_tag_t pipe_tag, u_int32 condition, void *xtra_status, void *private);
typedef	int (*o_record_init_f)(o_pipe_ref_t pipe_id, o_record_nfy_fct notify);
typedef	int (*o_record_exit_f)(o_pipe_ref_t pipe_id);
typedef	int (*o_record_open_f)(o_pipe_ref_t pipe_id, ot_fnode file_node, u_int32 max_duration,
		 o_rec_mode_t mode, void *private);
typedef	int (*o_record_close_f)(o_pipe_ref_t pipe_id);
typedef	int (*o_record_store_virt_pmt_f)(o_pipe_ref_t pipe_id, const void *virt_pmt, size_t length);
typedef	int (*o_record_start_f)(o_pipe_ref_t pipe_id);
typedef	int (*o_record_stop_f)(o_pipe_ref_t pipe_id);

typedef struct {
	u_int32					record_flags;
	o_record_init_f				init;
	o_record_exit_f				exit;
	o_record_open_f				open;
	o_record_close_f			close;
	o_record_store_virt_pmt_f		store_virt_pmt;
	o_record_start_f			start;
	o_record_stop_f				stop;
} o_record_ftable_t;

typedef o_handle record_h;


/* ---------------------------------------------------------------------------
 * PLAYBACK CLASS DEFINES
 * ------------------------------------------------------------------------ */
#define PLAYBACK_SOURCE_CLASS_DEFAULT_NAME	"playback_class"

void playback_source_class_register(const char *class_name);


/* ---------------------------------------------------------------------------
 * PLAYBACK DRIVER DEFINITIONS
 * ------------------------------------------------------------------------ */
typedef enum {
	O_PBD_COND_VIRT_PMT,
	O_PBD_COND_CLOSED,
	O_PBD_COND_SET_SPEED,
	O_PBD_COND_SET_POSITION,
	O_PBD_COND_EOF
} o_playback_cond_t;

typedef enum {
	O_PBD_REASON_AS_REQUESTED,
	O_PBD_REASON_COULD_NOT_OPEN,
	O_PBD_REASON_FILE_REMOVED,
	O_PBD_REASON_CRITICAL_FAILURE
} o_playback_reason_t;

typedef int (*o_playback_nfy_fct)(o_pipe_tag_t pipe_tag, o_playback_cond_t cond, void *data, void *private);

typedef int (*o_playback_init_f)(o_pipe_ref_t pipe_id, o_playback_nfy_fct notify);
typedef int (*o_playback_exit_f)(o_pipe_ref_t pipe_id);
typedef int (*o_playback_open_f)(o_pipe_ref_t pipe_id, ot_fnode node, void *private);
typedef void (*o_playback_unlock_virt_pmt_f)(o_pipe_ref_t pipe_id, void *data);
typedef int (*o_playback_close_f)(o_pipe_ref_t pipe_id);
typedef int (*o_playback_set_speed_f)(o_pipe_ref_t pipe_id, int speed);
typedef int (*o_playback_get_speed_f)(o_pipe_ref_t pipe_id);
typedef int (*o_playback_set_position_f)(o_pipe_ref_t pipe_id, int32 offset, int origin);
typedef int32 (*o_playback_get_position_f)(o_pipe_ref_t pipe_id);

typedef struct {
	o_playback_init_f               init;
	o_playback_exit_f               exit;
	o_playback_open_f               open;
	o_playback_unlock_virt_pmt_f    unlock_virt_pmt;
	o_playback_close_f              close;
	o_playback_set_speed_f          set_speed;
	o_playback_get_speed_f          get_speed;
	o_playback_set_position_f       set_position;
	o_playback_get_position_f       get_position;
} o_playback_ftable_t;





/**
 *  01/17/2001 - LC
 *  data structures for o_station_query
 */

typedef enum
{
  O_CURRENT_PROGRAM_STATUS	= 0x00,
  O_CURRENT_STREAM_STATUS	= 0x01,
  O_PIPE_CURRENT_PROGRAM_STATUS	= 0x10,
  O_PIPE_CURRENT_STREAM_STATUS	= 0x11,
  O_LAST_MESSAGE_PROGRAM	= 0x20,
  O_LAST_MESSAGE_PIPE		= 0x21
} o_station_request;

/* defines values for when all tracks have been added or removed */
#define ALL_TRACKS_ADDED	0
#define ALL_TRACKS_REMOVED	1

#define MAX_NFY_QUEUE_SIZE	16

/**
 *  02/27/2001 - LC 
 *  focus message groups
 *  this bit field is used to identify the focus message group
 */

#define STATION_STREAM_FOCUS_GROUP		0x00000001
#define STATION_PROGRAM_FOCUS_GROUP		0x00000002
#define STATION_RECORD_FOCUS_GROUP		0x00000004
#define STATION_PLAYBACK_FOCUS_GROUP		0x00000008
#define STATION_CA_FOCUS_GROUP			0x00000010
#define STATION_ALL_FOCUS_GROUP			0xFFFFFFFF

/**
 *  01/17/2001 - LC
 *  data structures for o_station_query
 */

/**
 *  currently these values are the same as osc_stream_states,
 *  but we want a duplicate so they are decoupled from each other
 */

typedef enum
{
  ST_CLOSED,
  ST_CLOSING,
  ST_OPENED,
  ST_RUNNING,
  ST_STOPPING,
  ST_STOPPED,
  ST_REOPENING,
  ST_RESTARTING  
} o_stream_state_t;

typedef enum
{
  CON_DISCONNECTED,
  CON_CONNECTING,
  CON_CONNECTED,
  CON_DISCONNECTING,
  /* recording states */
  CON_ADD_TRACKS,
  CON_REMOVE_TRACKS,
  CON_REC_STARTED
} o_connection_state_t;

typedef struct
{
  o_stream_state_t		stream_status;				/* stream state */
  unsigned int			stream_tag;				/* stream tag */
  o_stream_t			stream_type;				/* stream type */
} o_stream_status_t;

typedef struct
{
  o_connection_state_t		connection_state;			/* current program state */
  program_h			connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */
} o_current_program_status_t;

typedef struct
{
  o_connection_state_t		connection_state;			/* current program state */
  program_h			connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */
  int				stream_count;				/* number of streams to be connected */
  o_stream_status_t		stream_array[1];			/* this is a variable length array which is difined by stream_count, but need to define a size for the compiler */
} o_current_stream_status_t;

typedef struct
{
  o_pipe_tag_t			pipe_tag;				/* current pipe tag */
  o_connection_state_t		connection_state;			/* current program state */
  program_h			connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */  
} o_pipe_current_program_status_t;

typedef struct
{
  o_pipe_tag_t			pipe_tag;				/* current pipe handle */
  o_connection_state_t		connection_state;			/* current program state */
  program_h			connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */  
  int				stream_count;				/* number of streams to be connected */
  o_stream_status_t		stream_array[1];			/* this is a variable length array which is difined by stream_count, but need to define a size for the compiler */
} o_pipe_current_stream_status_t;

typedef struct
{
  o_pipe_tag_t			pipe_tag;
} o_last_message_pipe_t;

typedef struct
{
  program_h			prog_handle;
} o_last_message_program_t;

extern int o_station_query (o_station_request req, void* data);

/* 02/27/2001 - LC set focus API */
extern int32 o_station_set_msg_focus (o_pipe_tag_t pipe_tag, u_int32 msg_group);
extern u_int32 o_station_get_msg_focus (o_pipe_tag_t pipe_tag);
extern u_int32 o_station_get_app_msg_focus (o_pipe_tag_t pipe_tag);
extern int o_station_forward_msg (o_pipe_tag_t pipe_tag, optv_message *msg, int focus);



/* ---------------------------------------------------------------------------
 * DEFINITIONS
 * ------------------------------------------------------------------------ */

#define DISPLAY_DESTINATION_CLASS_DEFAULT_NAME "display_class"

/* ---------------------------------------------------------------------------
 * LOCAL TYPE DEFINITIONS
 * ------------------------------------------------------------------------ */

/* ---------------------------------------------------------------------------
 * LOCAL FUNCTION PROTOTYPES
 * ------------------------------------------------------------------------ */

int display_dest_register(char* name);



/* ---------------------------------------------------------------------------
 * Definitions
 * ------------------------------------------------------------------------ */
typedef struct { 
	/* system query registration data */ 
	o_jpeg_sys_desc	jpeg_sys_info;
	/* decode parameters */ 
	int	(* jpeg_decode_set_horizontal_scaling)(intF scale_factor);
	int	(* jpeg_decode_set_vertical_scaling)(intF scale_factor);
	int	(* jpeg_decode_get_horizontal_scaling)(void);
	int	(* jpeg_decode_get_vertical_scaling)(void);
	/* decode control */ 
	int	(* jpeg_decode_start)(voidF jpeg_data, int size);
	int	(* jpeg_decode_resume)(void);
	void	(* jpeg_decode_abort)(void);
	/* decoded image retrieval */ 
	int	(* jpeg_image_get_width)(void);
	int	(* jpeg_image_get_height)(void);
	voidF	(* jpeg_image_get_buffer)(void);
	int	(* jpeg_image_get_current_segment)(intF start, intF height);
	void	(* jpeg_image_free_buffer)(void);
} jpeg_driver_ftable;

#define JPEG_COMMAND_NOT_ACCEPTED	FAILURE
#define JPEG_COMMAND_ACCEPTED		SUCCESS
#define JPEG_SCALE_CONSTANT		(1024L)


/* ---------------------------------------------------------------------------
 * Function Prototypes
 * ------------------------------------------------------------------------ */
void o_jpeg_driver_register(jpeg_driver_ftable *table);
void o_jpeg_driver_failure(void);
void o_jpeg_command_done(void);
void o_jpeg_command_failed(void);



#define BIB_COMMQ_MODEM_NOT_IN_USE		100
#define BIB_COMMQ_MODEM_IN_USE			101
#define BIB_COMMQ_LINE_CONNECTED_IN_USE		102
#define BIB_COMMQ_LINE_CONNECTED_NOT_IN_USE	103

typedef struct {
    long ip_addr;
    int comm_status;
    char phone_number[BIB_HTTP_PHONE_NO_MAX_LEN+1];
} bib_commq_info_t;

void bib_commq_query(bib_commq_info_t *info);



#ifndef PRG_NUMBER_ELS
/*
 * A manufacturer may wants to change this value by setting it in custom.h
 */
#define PRG_NUMBER_ELS					32
#endif

/*
 * Values for "name_srv_cmd.flag" field
 */
#define O_SVC_ABORT					0
#define O_CHANNEL					2
#define O_SVC_IN_LIST				4
#define O_SVC_KNOWN					8	/* Search by onid + tsid + srvid */
#define O_TS_KNOWN					16
#define O_DELIVERY_KNOWN			32
#define	O_PROGRAM					64 	/* 
										 * Search by svc_id and tsid  
										 * unless already on a transponder 
										 */
#define	O_TRUSTED_DELIVERY 			128

#define O_SVC_SEARCH_BY_NAME		0
#define O_SVC_SEARCH_BY_INDEX		1

#define O_SVC_SEARCH_ONLY_BY_ID		1

typedef struct _ns_service_t
{
	u_int16		onid, tsid, svcid;
} ns_service_t;

typedef struct _o_dvb_trusted_name
{
	o_dvb_delivery	delivery;
	ns_service_t   service;

} o_dvb_trusted_name;

typedef struct _name_srv_cmd 
{
	unsigned short	flag;
	union 
	{
		unsigned short	array[4];
		char	name[ MAX_SI_NAME ];
		o_dvb_delivery	descriptor;
		o_dvb_trusted_name	trusted_name;
	} desc;
} o_name_srv_cmd;



#define DEFAULT_CHANNEL	0		

#ifndef DVB_NETWORK_NAME
/*
 * A manufacturer may wants to change this value by setting it in custom.h
 */
#define DVB_NETWORK_NAME "broadcast"
#endif

#ifndef NETWORK_DEFAULT_NAME
/*
 * A manufacturer may wants to change this value by setting it in custom.h
 */
#define NETWORK_DEFAULT_NAME "otv"
#endif

typedef struct _o_track_t
{
	unsigned long	tag;
	o_stream_t		type;
	unsigned char	def_track;	/* 
								 * 3 value logic:
								 * NEVER_A_DEFAULT: 
								 *  there is NO default for this stream type,
								 * IS_A_DEFAULT:
								 *  this track IS the default for this stream type, 
								 * NOT_A_DEFAULT:
								 *  this track IS NOT the default for this stream 
								 *  type.
								 */
	unsigned char	tid;	/* 
							 * Can be table_id or page_number according 
							 * to the type 
							 */
	unsigned char	mid;	/* Magazine number */
    u_int8          format;    /* Data format of the track.  For AUDIO_T streams this will
                                  be the audio data type from the audio_type enumerated type. */
} o_track_t;


typedef bool (*stream_checking_fct)( o_handle stream_handle,
										  o_psi_stream_info *stream_info,
										  unsigned char index);

typedef bool (*name_checking_fct)(char *params);
typedef bool (*pipe_name_checking_fct)(void *private, char *params);

typedef void (*program_nfy_fct) (o_pipe_tag_t   pipe_tag,
                                 o_program_cond cond,
                                 u_int32        arg_1,
                                 u_int32        arg_2,
                                 program_h      program);

extern o_handle o_program_client_register (program_nfy_fct notify );
extern void o_program_client_unregister (o_handle client);

/*
 * Useful macros to exploit the values associated with 
 * the CAT_INVALIDATE notification.
 */
#define GET_ONID_FROM_TRANSPONDER(_tspnd)	(((_tspnd) >> 16) & 0x0000FFFF)
#define GET_TSID_FROM_TRANSPONDER(_tspnd)	((_tspnd) & 0x0000FFFF)
#define IS_A_CONNECTION_BY_DELIVERY(_tspnd)	(GET_ONID_FROM_TRANSPONDER(_tspnd) == 0)

#define NOT_AN_MPEG_CONNECTION ((int) -100)

typedef u_int8 MPEG2_psi_tag;

extern int o_cat_get_num_descs (program_h     program,
                                MPEG2_psi_tag desc_tag,
                                size_t*       count);
extern int o_pmt_get_num_descs (program_h     program,
                                MPEG2_psi_tag desc_tag,
                                o_stream_t    track_type,
                                u_int32       track_tag,
                                size_t*       count);

extern int o_pmt_get_stream_info (program_h          program,
                                  o_stream_t         track_type,
                                  u_int32            track_tag,
                                  o_psi_stream_info* info);

extern int o_cat_parse_descs (program_h     program,
                              MPEG2_psi_tag desc_tag,
                              void*         local,
                              o_desc_fct    parsing_fct);
extern int o_pmt_parse_descs (program_h     program,
                              MPEG2_psi_tag desc_tag,
                              o_stream_t    track_type,
                              u_int32       track_tag,
                              void*         local,
                              o_desc_fct    parsing_fct);

/* SB_AC3_CHANGES */
extern bool o_dvb_name_get_track(o_stream_t type, u_int32 tag, o_track_t *track);
/* END SB_AC3_CHANGES */

typedef bool (*time_table_notify_fct_t)( u_int8 * section );

typedef struct
{
	char	*name;					/* name of the network to register. */
	size_t	priority,				/* of the cstack task for this network. */
			stack_size,				/* of the cstack task for this network. */
			queue_size;				/* of the cstack for this network. */
	size_t	max_network_clients;	/* maximum number of clients for this
										Network name server. */

} network_config;

/* Si configuration flags */
#define SI_CONF_USE_TDT                   		((u_int32) 0x00000001)
#define SI_CONF_USE_TOT                   		((u_int32) 0x00000002)
#define SI_CONF_SDT_USE_SI_PIPE           		((u_int32) 0x00000004)
#define SI_CONF_EIT_PF_USE_SI_PIPE        		((u_int32) 0x00000008)
#define SI_CONF_SDT_USE_SPECIFIC_PIPE     		((u_int32) 0x00000010)
#define SI_CONF_EIT_PF_USE_SPECIFIC_PIPE  		((u_int32) 0x00000020)
#define SI_CONF_USE_TSDT                       	((u_int32) 0x00000040)
#define SI_CONF_EIT_SCHEDULE_USE_SI_PIPE       	((u_int32) 0x00000080)
#define SI_CONF_EIT_SCHEDULE_USE_SPECIFIC_PIPE 	((u_int32) 0x00000100)
#define SI_CONF_ATSC_TERRESTRIAL                ((u_int32) 0x00000200)
#define SI_CONF_ATSC_CABLE                      ((u_int32) 0x00000400)
#define SI_CONF_ATSC_USE_STT                    ((u_int32) 0x00000800)
#define SI_CONF_CAT_FILTER_NOT_REQUIRED         ((u_int32) 0x20000000)
#define SI_CONF_MONITOR_ON_DEMAND               ((u_int32) 0x40000000)
#define	SI_CONF_ASTRA_SDT_SVL_FILTER			((u_int32) 0x80000000)

typedef struct
{
	size_t					nb_providers;	/* array of provider tags */
											/* for the default stream checking */
	u_int32					*provider_tags;	/* array of tags of providers */

    u_int32                 si_conf_flags; /* SI / PSI configuration flags. */
   
	time_table_notify_fct_t	time_table_notify;		/* notify function to be
													called when a subtable of
													type time_table_selector
													is acquired. */
	o_psi_init_t			psi_tables;
	o_dvb_init_t			dvb_tables;

	size_t					other_si_clients;		/* number of other
													SI engine clients */
} dvb_config;

extern void  dvb_network_init( network_config *net_conf, dvb_config *si_confp);

extern bool o_current_service_get_ids(ns_service_t *service);


/********************************************************
 *
 * Service List 
 *
 ********************************************************/
/*
 * Error Code for the functions listed below
 */
#define SVL_FAILURE				(-1)	  /* This value is returned by the service list library */
#define	NAME_SERVER_BUSY		(-2)	  /* The name server is not UNUSED, a connection is on */
#define	SVL_ALREADY_SELECTED	(-3)	  /* A service list has been selected and not freed */
#define ILLEGAL_SVL_ID			(-4)	  /* The service list id is 0 (illegal value) */


/********************************************************
 *
 * AUDIENCE DRIVER
 *
 ********************************************************/

typedef void (*svc_info_monitor_fct)(u_int16 onid, u_int16 tsid, u_int16 svid);

void audience_driver_register(svc_info_monitor_fct report);






/*********************************************************************
 * Function table prototypes
 *********************************************************************/

typedef int (*o_tuner_nfy_fct) (o_pipe_tag_t pipe_tag,
                                u_int32      cond,
                                void*        private);

typedef int (*o_tuner_init_f) (o_pipe_ref_t    pipe_id,
                               o_tuner_nfy_fct nfy);

typedef int (*o_tuner_exit_f) (o_pipe_ref_t pipe_id);

typedef int (*o_tuner_connect_f) (o_pipe_ref_t          pipe_id,
                                  const o_dvb_delivery* delivery,
                                  void*                 private);

typedef int (*o_tuner_disconnect_f) (o_pipe_ref_t pipe_id);


/*********************************************************************
 * Function table
 *********************************************************************/

typedef struct _o_tuner_ftable_t
{
   o_tuner_init_f       init;
   o_tuner_exit_f       exit;
   o_tuner_connect_f    connect;
   o_tuner_disconnect_f disconnect;
}  o_tuner_ftable_t;






/*********************************************************************
 * Definitions
 *********************************************************************/

typedef enum
{
	STREAM_ERROR = 0,			/* When a stream is not usable */
	STREAM_WAITING,			/* When CA is still working  */
	STREAM_RUNNING,			/* When a stream may be used */
	DOWNLINK_ERROR				/* When the transport is interrupted */
}  o_stream_cond;


/*********************************************************************
 * Function table prototypes
 *********************************************************************/

typedef int (*o_ca_nfy_fct) (o_pipe_tag_t  pipe_tag,
                             o_stream_cond cond,
                             o_stream_t    track_type,
                             u_int32       track_tag,
                             program_h     program);

typedef int (*o_ca_init_f) (o_pipe_ref_t pipe_id,
                            o_ca_nfy_fct nfy);

typedef int (*o_ca_exit_f) (o_pipe_ref_t pipe_id);

typedef int (*o_ca_control_f) (o_pipe_ref_t   pipe_id,
                               o_program_cond action,
                               u_int32        arg_1,
                               u_int32        arg_2,
                               program_h      program);


/*********************************************************************
 * Function table
 *********************************************************************/

typedef struct _o_ca_ftable_t
{
   o_ca_init_f    init;
   o_ca_exit_f    exit;
   o_ca_control_f control;
}  o_ca_ftable_t;




#define ILLEGAL_HANDLE 0
#define O_SI_SEARCH_RETRY_NOW O_SI_OBJECT_FIND_RETRY_NOW

#define SVL_ENTRY_INFO  \
    u_int16      channel_key;  \
    size_t       data_length;  \
    void         *private_data

typedef struct  {
    SVL_ENTRY_INFO;
}  o_svl_search_entry_t;

typedef void *o_svl_tag;
typedef void *o_svl_si_tag;

typedef o_handle o_svl_handle;

typedef enum  {
    O_SVL_NOT_OWNER = -2,
    O_SVL_NON_EXISTENT = -1,
    O_SVL_TRANSITION_SUCCESS
}  o_svl_transition_status;

typedef enum  {
    O_SVL_SEARCH_ENTRY_NOT_ACCESSIBLE = -2,
    O_SVL_SEARCH_NO_MATCH = -1,
    O_SVL_SEARCH_MATCH = 0,
    O_SVL_SEARCH_BOUNDRY_MATCH = 1
}  o_svl_search_cond;

typedef int (* o_svlm_create_fct)( o_svl_handle svl_handle, u_int32 auth_flags,
    void *creation_args );

typedef int (* o_svlm_load_fct)( o_svl_handle svl_handle);

typedef int (* o_svlm_control_fct)( o_svl_handle svl_handle, u_int32 auth_flags, 
    void *args);

typedef o_svl_search_cond (*svc_search_fct)( o_svl_handle svl_handle,
    o_svl_search_entry_t *svc_info, o_handle svc_handle, void *filter);

typedef enum  {
    O_SVL_SEARCH_FOR_FIRST,
    O_SVL_SEARCH_FOR_PREVIOUS,
    O_SVL_SEARCH_FOR_NEXT,
    O_SVL_SEARCH_FOR_LAST
}  o_svl_search_direction;

typedef enum  {
    O_SVL_ENTRY_CANNOT_INSERT = -5,
    O_SVL_BAD_ARGUMENT = -4,
    O_SVL_ENTRY_NOT_FOUND = -3,
    O_SVL_ENTRY_NON_AVAILABLE = -2,
    O_SVL_ENTRY_NOT_ACCESSIBLE = -1,
    O_SVL_ENTRY_FOUND = 0
}  o_svl_error_cond;

typedef struct  {
    int svc_index;
    o_svl_error_cond cond;
}  o_svl_search_svc_info;

typedef struct  {
    u_int32 svl_service_flags;
    size_t data_length;
    void *private_data;
    u_int16 service_id;
    u_int16 transport_stream_id;
    u_int16 original_network_id;
    u_int16 channel_key;
}  o_svl_service_info;

typedef struct  {
    size_t max_nb_entries;
    date_t expiration;
    ot_mode permissions;
    u_int16 list_id;
    char name[OTV_MAX_FILE_NAME_LENGTH+1];
}  o_svl_info; 

typedef struct  {
    char manager_name[MAX_SI_NAME+1];
    size_t max_pd_length;
    size_t nhandle;
    o_si_notify_fct notify;
    o_svlm_create_fct create;
    o_svlm_load_fct load;
    o_svlm_control_fct control;
}  o_svl_manager_table_t;

typedef enum
{
    SORT_UNKNOWN = -1,
    SORT_BY_SERVICE_NAME         = 0,
    SORT_BY_SERVICE_NAME_ASCEND  = 0,
    SORT_BY_SERVICE_NAME_DESCEND = 1
}  sort_criterion;

extern o_handle                Mgr_client_handle;

extern o_si_cond o_svl_allocate(o_handle client_handle, size_t max_nb_entries,
    size_t max_private_data_length, u_int16 list_id, o_svl_tag tag,
    char *name, char *manager_name, ot_mode permissions, date_t expiration,
    o_si_handle_info *new_handle_and_state);

extern o_svl_transition_status o_svl_enter_transition(o_svl_handle svl_handle);

extern o_svl_transition_status o_svl_exit_transition(o_svl_handle svl_handle);

extern o_si_cond o_svl_find_channel(o_svl_handle svl_handle,
    u_int16 ch_key, int *svc_index );

extern o_si_cond o_svl_find_ids(o_svl_handle svl_handle,
    u_int16 service_id, u_int16 transport_stream_id,
    u_int16 original_network_id, int *svc_index);

extern o_si_cond o_svl_get_channel(o_svl_handle svl_handle, int svc_index,
    u_int16 *ch_key, o_svl_error_cond *error);

extern o_si_cond o_svl_get_flags(o_svl_handle svl_handle, int svc_index,
    u_int32 *flags, o_svl_error_cond *error);

extern o_si_cond o_svl_update_flags(o_svl_handle svl_handle, int svc_index,
    u_int32 *flags, o_svl_error_cond *error);

extern o_si_cond o_svl_get_handle(o_svl_handle svl_handle, int svc_index,
    o_svl_si_tag tag, o_si_handle_info *svc_handle_info);

extern o_si_cond o_svl_get_ids(o_svl_handle svl_handle, int svc_index,
    u_int16 *svid, u_int16 *tsid, u_int16 *onid, 
    o_svl_error_cond *error);

extern o_si_cond o_svl_get_num_services(o_svl_handle svl_handle,
    int *nb_services);

extern o_si_cond o_svl_get_service_info(o_svl_handle svl_handle,
    int svc_index, o_svl_service_info *svc_info, o_svl_error_cond *error);

extern o_si_cond o_svl_insert_entry(o_svl_handle svl_handle,
    o_svl_service_info *service_info, int svc_index, o_svl_error_cond *error);

extern o_si_cond o_svl_reallocate(o_svl_handle svl_handle,
    size_t max_nb_entries);

extern o_si_cond o_svl_remove_entry(o_svl_handle svl_handle, int svc_index,
    o_svl_error_cond *error );

extern o_si_cond o_svl_search(o_svl_handle svl_handle,
    int current_svc_index, o_svl_search_direction direction,
    u_int32 svc_flags, int fcn_index,  void *filter,
    o_svl_search_svc_info *info);

extern o_si_cond o_svl_extended_search(o_svl_handle svl_handle,
    int current_svc_index, o_svl_search_direction direction,
    u_int32 svc_flags, int fcn_index,  void *filter,
    o_svl_search_svc_info *info, u_int32 svc_match_flags);

extern int o_sfl_add_entry(char *fcn_name,svc_search_fct fcn_address,
    int need_svc_handle);

extern int o_sfl_find_name(char *fcn_name);

extern int o_sfl_remove_entry(int fcn_index);

extern int o_svl_store(o_svl_handle svl_handle, size_t buffer_size, void *buffer);

extern o_si_cond o_svl_get_list_info(o_svl_handle svl_handle, size_t *max_pd_length,
    ot_uid *prod_id, ot_uid *app_id, o_svl_info *info );

extern int o_svl_get_list_data(char *service_list_filename, size_t max_length, 
    void *buffer);

extern int o_svl_register_list_manager(o_svl_manager_table_t *manager_table);

extern o_si_cond o_svl_manage(o_handle client_handle, o_svl_info *info, 
    char *manager_name, void *creation_args, o_svl_tag tag, o_si_handle_info 
    *app_handle_and_state);

extern o_si_cond o_svl_control(o_svl_handle svl_handle, void *args);

extern o_si_cond o_svl_update_entry(o_svl_handle svl_handle, 
    o_svl_service_info *service_info, int svc_index, o_svl_error_cond *error);

extern o_si_cond o_svl_retrieve_by_id(o_handle client_handle, u_int16 list_id,
    o_svl_tag tag, ot_mode permissions, date_t expiration, 
    o_si_handle_info *app_handle_and_state);

extern o_si_cond o_svl_retrieve_by_name(o_handle client_handle, char *name,
    o_svl_tag tag, ot_mode permissions, date_t expiration, 
    o_si_handle_info *app_handle_and_state);

/* New func, Marc and Charles */
extern u_int16 o_svl_get_list_id(o_svl_handle svl_handle);

extern int o_svl_sort(o_svl_handle svl_handle,
    u_int16           list_id, 
    char              *list_name,
    sort_criterion    sort_by);



#define MAX_NB_NIT_SVL_HANDLES 10


typedef struct  {
    o_si_notify_fct notify;
    struct _o_nit_svl_mgr_data *ldp;
}  nit_svl_notify_t;

typedef struct _o_nit_svl_mgr_data
{
    nit_svl_notify_t		*nit_notify;
    nit_svl_notify_t		*svl_notify;
    o_svl_handle		svl_handle;
    o_si_handle_info		nhinfo;
    u_int16			nid;
    int				nb_handles;
} o_nit_svl_mgr_data;

typedef struct
{
    u_int16	nid;
} o_nit_svl_create_args;


extern void o_nit_svl_mgr_init( size_t max_nb_lists, size_t max_nb_entries );



/*********************************************************************
   Part 1. Other Export header files to include:
*********************************************************************/



/*********************************************************************
   Part 2. Functions exported from teletext library: 
*********************************************************************/


/*********************************************************************
   Part 2.1  Exports to Control Task 
*********************************************************************/

/*********************************************************************
   Part 2.1.1   Constants and Data types exported to Control Task 
*********************************************************************/

#define SPECIFIED_MAGAZINE_NUMBER  0x01
#define SPECIFIED_PAGE_NUMBER      0x02
#define SPECIFIED_PAGE_SUBCODE     0x04
#define SINGLE_PACKET_REQUEST      0x08
#define PARTIAL_PAGE_NOTIFICATION  0x10 /*only for subtitling*/

#define TTX_SUCCESS             0
#define TTX_FAILURE             -1

/* coding scheme for line 1 to 25 */
#define CODING_7_BITS		 		0 	/*default*/
#define CODING_ALL_BITS				1
#define CODING_TRIPLETS				2
#define CODING_HAMMING_8_4			3
#define CODING_MIXED_8_4_AND_7_BITS		4 
#define CODING_CONTAINED_IN_FIRST_BYTE	        5

typedef u_int16 tltxt_stream_t;

typedef struct {
    u_int32 request_tag;
    u_int32 request_flags;
    u_int8  magazine_number;
    u_int8  page_number;
    u_int16 page_subcode;
    u_int32 packet_mask;
    u_int32 raw_mask;
    u_int32 line_1_to_25_expected_coding;
} tltxt_request_t;

/*buffer description*/
typedef struct {
  u_int32  magazine_number;
  u_int32  line_1_to_25_coding;

  /*index corresponds to packet 0-31*/
  u_int16 packet_offset[32]; /*pointer on the first packet (might be several)
                              offset relates to the beginning of the page buffer*/
  u_int8  number_of_packets[32]; 
  u_int8  raw_flag[32]; /* equals 1 if set, 0 if not set*/

} tltxt_buffer_desc_t;

/*plain packet*/
typedef u_int8 tltxt_line_t[40];        /*40 bytes*/

typedef struct {
  u_int8   bits_1_8;
  u_int8   bits_9_16;
  u_int8   bits_17_18;
  u_int8   padding;
} tltxt_triplet_t;

typedef struct {
  u_int32          first;
  tltxt_triplet_t  triplet[13];
} tltxt_triplet_packet_t;

typedef union {
  tltxt_line_t            line;
  tltxt_triplet_packet_t  triplet_packet;
} tltxt_plain_packet_t;


/*header packet (packet X/0)*/
typedef struct {
  u_int32  page_number;            /*0x00 to 0xff*/
  u_int32 page_subcode;           /*3F7F mask*/
  u_int32 control_flags;          /*C4-C14 are 10 lsb*/
  u_int8  header_data[32];        /*32 bytes of header data*/
} tltxt_header_t;

/*packet X/26*/
typedef struct {
    u_int32 designation_code;  /*4 lsb*/
    struct {
      u_int8 address;   /*6 lsb*/
      u_int8 mode;      /*5 lsb*/
      u_int8 data;      /*7 lsb*/
      u_int8 padding;
    } data[13];
} tltxt_packet26_t;


/*  packet X/27/0-3*/
typedef struct {
   struct {
     u_int32 relative_magazine_number;        /*3 lsb*/
     u_int32 page_number;
     u_int32 page_subcode;   /*0x3F7F mask*/
   } page_link[6];
   u_int32 link_control;     /*4 lsb*/
} tltxt_editorial_link_t;

/*  packet X/27/4-5 format 1*/
typedef struct {
  struct {
    u_int32 page_subcode_flags;
    u_int8 relative_magazine_number;        /*3 lsb*/
    u_int8 page_number;
    u_int8 link_function;   /*2 lsb*/
    u_int8 page_validity; /*2 lsb*/
  } page_link[6];
} tltxt_compositional_link_1_t;

/*packet X/27*/
typedef struct {
   u_int32 designation_code;  /*4 lsb*/
   union {
     tltxt_editorial_link_t  editorial_link ; /*X/27/0-3*/
     tltxt_compositional_link_1_t  compositional_link; /*X/27/4-5*/
     tltxt_triplet_t triplet[13]; /*other*/
   } data;
} tltxt_packet27_t;

/*presentation_data for X/28 & X/29*/
typedef struct {
  struct {
    u_int8 red;
    u_int8 green;
    u_int8 blue;
    u_int8 padding;
  } entry[8]; /*alpha set to 0*/
} tltxt_clut_t;

typedef struct {
  u_int8 character_set_designation[2];  /*7 lsb each*/
  u_int8 side_panel_flags; /*3 lsb*/
  u_int8 nb_columns_in_side_panel; /*4 lsb*/
  tltxt_clut_t clut[2];
  u_int8 default_screen_color;     /*5 lsb*/
  u_int8 default_row_color; /*5 lsb*/
  u_int8 black_background_colour_substitution; /*1 lsb*/
  u_int8 colour_table_remapping;  /*3 lsb*/
} tltxt_presentation_data_t;

/*packet X/28/1 or X/29/1*/
typedef struct {
    u_int8 G0_table;  /*7 lsb*/
    u_int8 G1_table;  /*7 lsb*/
} tltxt_character_set_t;

/*packet X/28*/
typedef struct {
  u_int32 designation_code;  /*4 lsb*/
  union {
    /* X/28/0, X/28/3, X/28/4 */
    struct {
      u_int8 page_function;
      u_int8 page_coding;
      u_int8 padding[2];
      union {
	/* page_function = 0 */
	tltxt_presentation_data_t presentation;
	/* other page_function */
	struct {
	  u_int32 bits_8_18;
	  tltxt_triplet_t triplet[12];  /*triplet 2-13*/
	} other;
      } data;
     
    } packet_28_0;
    
    /* X/28/1 */
    tltxt_character_set_t character_set;
    
    /* other packets */
    tltxt_triplet_t triplet[13];
  } data;
} tltxt_packet28_t;

/*packet X/29*/
typedef struct {
  u_int32 designation_code;  /*4 lsb*/
  union {
    /* X/29/0, X/29/4 */
    struct {
      u_int32 packet_coding;   /*7 lsb*/
      tltxt_presentation_data_t presentation_data;
    } data;
    
    /* X/29/1 */
    tltxt_character_set_t character_set;
    
    /* other packets */
    tltxt_triplet_t  triplet[13];
  } data;
} tltxt_packet29_t;

/*packets 8/30*/
typedef struct {
    u_int32 network_id;
    u_int32 time_offset_code; /*8 lsb*/
    u_int32 julian_date; /*24 lsb - as transmitted*/
    u_int32 universal_time; /*24 lsb - as transmitted*/
    u_int32 first_prog_label;
    u_int32 second_prog_label;
} tltxt_packet30_type1_t;

typedef struct {
    u_int8 data[12];
} tltxt_packet30_type2_t;

typedef struct {
    u_int8  designation_code;
    u_int8  magazine_number;
    u_int8  page_number;
    u_int8  padding;
    u_int32 page_subcode; /*0x3f7f mask*/
    union {
        tltxt_packet30_type1_t type1;
        tltxt_packet30_type2_t type2;
    } data;
    u_int8 display[20];
} tltxt_packet30_t;

/*page description*/
typedef struct {

   u_int8  magazine_number;
   u_int32  line_1_to_25_coding;
   struct {
      u_int8  number_of_packets; 
      u_int8  raw_flag; /* equals 1 if set, 0 if not set*/
      u_int32 packet_offset; /*pointer on the first packet (might be several)
                               offset relates to the beginning of the page*/
   } packet[32]; /*index corresponds to packet 0-31*/

} o_tltxt_buffer_desc_t;



/*********************************************************************
   Part 2.1.2  Prototypes of functions exported to Control Task
*********************************************************************/

/*********************************************************************
   Part 2.2  Exports to drivers. 
*********************************************************************/

/*********************************************************************
   Part 2.2.1   Constants and Data types exported to drivers. 
*********************************************************************/


/* definitions for teletext open mode, to be used both by broadcast server
   and teletext drivers */

typedef enum {
    SUBTITLE = 0,
    TELETEXT = 1
} TltxtType;

typedef enum {
    RAW = 0,
    ATF = 1
} TltxtMode;


/* Function table for the teletext service */
typedef struct {
    int32 (*ttx_open)(u_int32 pid, TltxtType type);
    void  (*ttx_play)(void);
    int32 (*ttx_set_request)(tltxt_request_t *request, u_int32 size);
    int32 (*ttx_clear_request)(u_int32 request_tag);
    void  (*ttx_stop)(void);
    void  (*ttx_close)(void);
} tltxt_driver_ftable;


/*********************************************************************
   Part 2.2.2  Prototypes of functions exported to drivers. 
*********************************************************************/

void tltxt_done(void);
void tltxt_failure(void);
void tltxt_page_notify(u_int32 tag, void *page);
void tltxt_partial_page_notify(u_int32 tag, void *packet, u_int8 magazine_nb, u_int32 packet_nb);

/*********************************************************************
   Part 2.3  Exports to the box init routine
*********************************************************************/

/* Prototype of audio video service init function */
void tltxt_driver_register (tltxt_driver_ftable *table);

/*********************************************************************
   Part 3 	Functions to be implemented by the drivers.
*********************************************************************/




/*********************************************************************
   Part 1. Other Export header files to include:
*********************************************************************/



/*********************************************************************
   Part 2. Functions exported from teletext library: 
*********************************************************************/


/*********************************************************************
   Part 2.1  Exports to Control Task 
*********************************************************************/

/*********************************************************************
   Part 2.1.1   Constants and Data types exported to Control Task 
*********************************************************************/

/*********************************************************************
   Part 2.1.2  Prototypes of functions exported to Control Task
*********************************************************************/

/*********************************************************************
   Part 2.2  Exports to drivers. 
*********************************************************************/

/*********************************************************************
   Part 2.2.1   Constants and Data types exported to drivers. 
*********************************************************************/


/* definitions for teletext open mode, to be used both by broadcast server
   and teletext drivers */

/* Function table for the teletext service */
typedef struct {
  int32 (*ttx_vbi_open)(u_int32 pid, TltxtType type);
  void  (*ttx_vbi_play)(void);
  void  (*ttx_vbi_stop)(void);
  void  (*ttx_vbi_close)(void);
} vbi_tltxt_driver_ftable;


/*********************************************************************
   Part 2.2.2  Prototypes of functions exported to drivers. 
*********************************************************************/

void tltxt_vbi_failure(void);


/*********************************************************************
   Part 2.3  Exports to the box init routine
*********************************************************************/

/* Prototype of audio video service init function */
void tltxt_vbi_driver_register(vbi_tltxt_driver_ftable *table);

/*********************************************************************
   Part 3 	Functions to be implemented by the drivers.
*********************************************************************/





/* Sky state */
typedef enum {
O_SKY_BAD_HANDLE_TYPE = 995, 
O_SKY_OBJECT_NON_AVAILABLE,
O_SKY_OUT_OF_HANDLE,
O_SKY_OUT_OF_MEMORY,
O_SKY_OBJECT_BAD_HANDLE,
O_SKY_OBJECT_FIND_RETRY_NOW,
O_SKY_OBJECT_TRANSITION = 1002,
O_SKY_OBJECT_NEW_VERSION,
O_SKY_OBJECT_AVAILABLE,
O_SKY_OBJECT_NOT_FOUND,
O_SKY_OBJECT_NOT_ACCESSIBLE,
O_SKY_OBJECT_OUT_OF_BOUNDS,
O_SKY_HANDLE_ADDED,
O_SKY_HANDLE_REMOVED,
O_SKY_MEL_APPEAR,
O_SKY_MEL_CHANGE,
O_SKY_MEL_DISAPPEAR,
O_SKY_TSL_IS_CORRECT,
O_SKY_TSL_IS_NOT_CORRECT,
O_SKY_FULL_SCAN_ABORTED
} o_sky_cond;

/* Sky object types */
#define EVENT_OBJECT 1
#define EXT_EVENT_OBJECT 2
#define PROMO_OBJECT 3
#define SKEST_OBJECT 4
#define MEL_OBJECT 5
#define FECM_OBJECT 6

typedef u_int32 o_sky_tag;

/* XSI client structure */
typedef void (* xsi_notify_fct) (o_sky_cond cond, o_handle handle, o_sky_tag tag, u_int8 object_type, u_int16 skest_tid_ext);

/* For storage of cache in application space */
#define MIN_CACHE_SIZE  0x00004000 /* or some other value */
extern void *XSI_Cache;
#define XSI_CACHE_RECLAIMED 0
#define XSI_APP_EXIT 1

#define MAX_TEXT_NAME 256
#define MAX_DVB_TEXT   40

/* Event Flags */
#define MONAURAL_SND 		0x01
#define SIMPLE_STEREO 		0x02
#define SURROUND_SND	 	0x04
#define DIGITAL_SURROUND 	0x08
#define LANG_SUBTITLE 		0x10
#define CLOSED_CAPTION 		0x20
#define WIDE_SCREEN 		0x40
#define LETTERBOX 		    0x80
#define COPY_PROTECT	 	0x100
#define CRITICS_CHOICE_SKEVT 	0x200
#define PPV_EVENT 		    0x400
#define LINKED_EVENT 		0x800
#define REF_EVENT		    0x1000
#define VIDEO_INSET		    0x2000
#define VISUAL_INFO		    0x4000
#define SKEVTA_FLAG		    0x8000
#define CA_RELATED_FLAG		0x10000
#define PARENT_EVENT_FLAG   0x20000
#define CHILD_EVENT_FLAG    0x40000

/* Extended Event Flags */
#define VIDEO_PLUS 	    0x01
#define SPECIAL_MSG 	0x02
#define SERIES_LINK 	0x04

/* CA flags */
#define IPPV_FLAG       0x01
#define OPPV_FLAG       0x02


enum object_direction {FIRST, PREVIOUS, NEXT, LAST, PREVIOUS_24, NEXT_24};
typedef enum object_direction direction;

typedef struct
{
   u_int16 channel_key;
   u_int16 event_id;
}  event_ref_t;

typedef struct
{
   o_handle handle;
   o_sky_cond state;
}  o_sky_handle_info;

typedef struct
{
   u_int16 svc_type;
   u_int16 logical_channel_id;
   u_int16 service_key;
   u_int8 grid_flags;
   u_int8 service_flags;
   u_int8 SKEVT_depth_6h;
   u_int8 main_genre;
   u_int8 owning_CMS;
   u_int8 sub_upgradable;
   char service_name [MAX_SI_NAME + 1];
   char provider_name [ MAX_SI_NAME + 1];
   char extended_svc_info [MAX_TEXT_NAME + 0]; /* CR2019970	Changed from "+ 1" to "+ 0" so we */
   unsigned char other_genre; /* CR2019970	       could add the "unsigned char other_genre"  */
}  sky_dvb_svc_info_t;

typedef struct
{
   time_o start_time;
   time_in duration;
   u_int16 flags;
   u_int8 genre;
   u_int8 parental_rating;
   char short_event_name [MAX_SI_NAME + 1];
}  sky_linked_event_info_t;

typedef struct
{
   u_int16 onid;
   u_int16 tid;
   u_int16 sid;
}  svc_ref_t;

typedef struct
{
	event_ref_t event_ref;  /* channel key & event ID */
	time_o      start_time;	
} full_event_ref_t;

typedef struct
{
   time_o 		start_time;
   time_in		duration;
   time_in		buying_window_start;
   time_in		buying_window_end;
   unsigned long 	flags;
   unsigned short 	dth_window_price;
   unsigned short 	telephone_code;
   unsigned short	fecm_bundle_id;
   unsigned short	video_inset_svc_key;
   unsigned char 	genre;
   unsigned char 	parental_rating;
   unsigned char	ca_flags;
   char 		    short_event_name [MAX_DVB_TEXT+1];
   char 		    visual_information_name [MAX_TEXT_NAME+1];
   full_event_ref_t parent_event_ref;
   full_event_ref_t child_event_ref[MAX_TEXT_NAME/8]; /* Max 32 child events per descriptor */
}  sky_event_info_t;

typedef struct
{
   unsigned char 	flags;
   char 		video_plus_code [MAX_DVB_TEXT+1];
   char 		special_msg [MAX_TEXT_NAME+1];
   char 		extended_event_description [MAX_TEXT_NAME+1];
   u_int32 		series_id[MAX_TEXT_NAME/2]; /* Max possible 128 links per descriptor */
}  sky_extended_event_info_t;

typedef struct
{
   u_int16 start_day_MJD;
   u_int16 ts_service_key;
   u_int16 start_time2;
   u_int16 ts_event_id;
}  ts_event_ref_t;

typedef struct
{
   ts_event_ref_t ts_event_ref;
   
   u_int16 		fecm_bundle_id;
   u_int8 		ca_flags;
}  ts_event_info_t;

typedef struct
{
	int				index; 
	direction		dir; 
	unsigned char	genre_flags; 
	unsigned char	category_flags;
} o_sky_skest_data_t;

typedef struct
{
    int             index; 
    direction       dir; 
    unsigned char   genre_flags; 
    unsigned char   category_flags;
    unsigned long   subgenre_mask;
    unsigned long   reserved;
} o_sky_skest_filter_t;		/* PR2019986 jb 04/14/2005 */    

/* External Functions */
/* xsi.c */
extern int xsi_init (void);

extern o_handle o_xsi_client_register (xsi_notify_fct notify, size_t n_handles);
extern void o_xsi_client_unregister (o_handle client_handle);

extern int o_sky_set_current_currency (u_int16 currency_code);
extern int o_sky_set_essential_data (u_int16 hours);
extern int o_sky_set_bouquet_id (u_int16 bouquet_id);
extern int o_sky_set_sub_bouquet_id (u_int16 sub_bouquet_id);

extern o_si_cond o_sky_service_get_info (o_handle            svl_handle,
                                         int                 idx,
                                         sky_dvb_svc_info_t* sinfo,
                                         o_svl_error_cond*   error);
extern int o_sky_service_get_replacement_svc (svc_ref_t* replacement_svc);
extern o_si_cond o_sky_linked_get_event_info (o_handle                 eitpf_event_handle,
                                              sky_linked_event_info_t* einfo,
                                              event_ref_t*             linked_event);

extern o_sky_cond o_sky_nvod_cache_ref (o_handle event_ref);
extern o_sky_cond o_sky_nvod_uncache_ref (o_handle event_ref);
extern o_sky_cond o_sky_nvod_get_time_shifted_event (o_handle           ref_event, 
                                                     o_handle           current_event,
                                                     direction          dir,
                                                     o_sky_handle_info* event, 
                                                     o_sky_tag          tag);
extern o_sky_cond o_sky_nvod_get_ref_event (o_handle           event_handle, 
                                            o_sky_handle_info* ref_event,
                                            o_sky_tag          tag);

extern o_si_cond o_sky_get_default_svc (o_handle svl_handle,
                                        int*     index);
extern o_si_cond o_sky_get_epg_data_svc (o_handle svl_handle,
                                         int*     index);
extern o_si_cond o_sky_get_barker_svc (o_handle svl_handle,
                                       int*     index);

extern o_sky_cond o_sky_object_get_state (o_handle sky_handle);
extern int o_sky_object_get_type (o_handle sky_handle);

extern o_sky_cond o_sky_event_get_num_descs (o_handle sky_event_handle, 
                                             o_si_tag tag,
                                             size_t*  num_descs);
extern o_sky_cond o_sky_event_parse_descs (o_handle   sky_event_handle,
                                           o_si_tag   tag,
                                           void*      local,
                                           o_desc_fct parsing_fct);
extern int o_sky_get_event_ref (o_handle     sky_event_handle,
                                event_ref_t* event);
extern o_si_cond o_sky_get_event_handle (o_handle           svl_handle,
                                         o_handle           xsi_client_handle,
                                         event_ref_t*       event_reference,
                                         time_o*            start_time, 
                                         o_sky_handle_info* event,
                                         o_sky_tag          tag);
extern o_si_cond o_sky_service_request_event (o_handle           svl_handle,
                                              o_handle           xsi_client_handle,
                                              int                svc_idx,
                                              time_o*            time,
                                              long               interval,
                                              bool               next, 
                                              o_sky_handle_info* event,
                                              o_sky_tag          tag);
extern o_sky_cond o_sky_service_request_next_prev_event (o_handle           curr_event_handle,
                                                         long               interval,
                                                         direction          dir,
                                                         o_sky_handle_info* event, 
                                                         o_sky_tag tag);

extern void o_sky_skest_inform (o_handle client_handle,
                                bool     inform);
extern int o_sky_event_get_by_alphabet (u_int8       letter,
                                        int          index,
                                        direction    dir,
                                        u_int8       genre_subgenre,
                                        u_int8       flags,
                                        event_ref_t* new_event,
                                        int*         new_index,
                                        time_o*      new_time);
extern int o_sky_get_index_by_alphabet (u_int8       letter,
                                        event_ref_t* event);
extern int o_sky_event_get_by_time (time_o*      time,
                                    int          index,
                                    direction    dir,
                                    u_int8       genre_subgenre,
                                    u_int8       flags,
                                    event_ref_t* new_event,
                                    int*         new_index,
                                    time_o*      new_time);
extern int o_sky_get_index_by_time (time_o*      time,
                                    event_ref_t* event);

extern int o_sky_promo_get_event_info (o_handle                   client_handle,
                                       u_int16                    promo_id,
                                       u_int16                    service_key,
                                       sky_event_info_t*          event_info, 
                                       sky_extended_event_info_t* extended_info,
                                       event_ref_t*               event_ref, 
                                       o_sky_handle_info*         phinfo,
                                       o_sky_tag                  tag);
extern o_sky_cond o_sky_promo_nvod_get_ts (o_handle         promo_handle, 
                                           ts_event_ref_t*  curr_ts_ref,
                                           direction        dir,
                                           ts_event_info_t* new_ts_info);

extern o_sky_cond o_sky_event_get_info (o_handle          sky_event_handle, 
                                        sky_event_info_t* info);
extern o_sky_cond o_sky_event_get_extended_info (o_handle                   skevt_event_handle, 
                                                 sky_extended_event_info_t* eeinfo,
                                                 o_sky_handle_info*         eehinfo, 
                                                 o_sky_tag                  tag);

extern void o_sky_object_free_handle (o_handle sky_handle);

extern void o_xsi_use_pipe (o_pipe_tag_t pipe_tag);
extern o_pipe_tag_t o_xsi_get_pipe (void);

extern int o_sky_event_genre_get_by_alphabet (u_int8       letter,
													o_sky_skest_data_t *skest_data,
													event_ref_t* 			new_event,
													int*         			new_index,
													time_o*      			new_time,
													unsigned char* 		new_genre);
extern int o_sky_event_genre_get_by_time (time_o*	time,
										o_sky_skest_data_t*	skest_data,  
												event_ref_t* 	new_event,
												int*         	new_index,
												time_o*      	new_time,
												unsigned char* new_genre);

extern int o_sky_event_genre_filter_by_alphabet (u_int8          letter,
                                          o_sky_skest_filter_t*  skest_filter,
                                                  event_ref_t*   new_event,
                                                  int*           new_index,
                                                  time_o*        new_time,
                                                  unsigned char* new_genre);

extern int o_sky_event_genre_filter_by_time (time_o*         time,
                                      o_sky_skest_filter_t*  skest_filter,
                                              event_ref_t*   new_event,
                                              int*           new_index,
                                              time_o*        new_time,
                                              unsigned char* new_genre);

extern void *XSI_cache_init( void *address, size_t size );
extern void XSI_cache_reclaimed( void );
extern void *XSI_cache_malloc( size_t size );
extern void XSI_cache_free( void *ptr );
extern void xsi_reset_state(bool app_exit_or_cache_reclaimed);





/*********************************************************************
 * Definitions
 *********************************************************************/

typedef struct  
{
   time_o  event_time;
   time_in duration;
   
   u_int16 svl_id; 
   u_int16 event_id; 
   u_int16 channel_key;
}  mel_entry_t;

typedef struct  
{
   u_int16 channel_key;
   u_int16 event_id;
}  mel_event_ref_t;

typedef enum  
{
   MEL_INV_CLIENT              = -3,
   MEL_OUT_OF_MEMORY           = -2,
   MEL_SPACE_ALREADY_ALLOCATED = -1,
   MEL_ALLOCATION_SUCCESS      = 0
}  mel_error_cond;


/*********************************************************************
 * Prototypes
 *********************************************************************/

extern mel_error_cond o_sky_mel_allocate (o_handle client,
                                          size_t   max_nb_entries);
extern mel_error_cond o_sky_mel_reallocate (o_handle client,
                                            size_t   max_nb_entries);
extern int o_sky_mel_add_event (o_handle     client,
                                mel_entry_t* entry,
                                o_sky_tag    event_tag);
extern int o_sky_mel_remove_event (o_handle client,
                                   int      index);
extern int o_sky_mel_remove_event_by_tag (o_handle  client,
                                          o_sky_tag tag);
extern int o_sky_mel_find_event (o_handle         client,
                                 mel_event_ref_t* event_ref);
extern int o_sky_mel_find_event_by_tag (o_handle     client,
                                        o_sky_tag    tag,
                                        mel_entry_t* entry);
extern int o_sky_mel_get_event (o_handle     client,
                                int          index,
                                mel_entry_t* entry);
extern int o_sky_mel_get_num_events (o_handle client);
extern int o_sky_mel_get_updated_event_info (o_handle     client,
                                             int          index,
                                             mel_entry_t* entry);
extern int o_sky_mel_get_updated_event_info_by_tag (o_handle     client,
                                                    o_sky_tag    tag,
                                                    mel_entry_t* entry);

extern void o_sky_mel_register_app_notify (xsi_notify_fct notify);



#define XSI_MAX_NUM_FECM_SECTIONS 10

/* Service Reference */
typedef struct {
    u_int16 service_id;
    u_int16 xponder_id;
    u_int16 network_id;
} service_ref_t;

/* FECM section structure */
typedef struct {
    u_int16 fecm_id;
    u_int16 skfbt_length;
    u_int8  *skfbt_section;
    u_int8  valid;
} fecm_section_t;

/* FECM handle structure */
typedef struct {
    service_ref_t service;
    u_int16 fecm_id;
    u_int8  fecm_index;
} fecm_handle_t;

/* FECM_KEY */
typedef struct {
    u_int16 fecm_id;
    service_ref_t service;
} fecm_key_t;

int o_sky_fecm_load(o_handle client_handle, fecm_key_t fecm_key);
int o_sky_fecm_free(o_handle client_handle, fecm_key_t fecm_key);
int o_sky_read_fecm(o_handle client_handle, u_int16 sky_casid, 
    fecm_key_t fecm_key, u_int16 component_tag, u_int8 *buffer, 
    u_int16 *length);
o_sky_cond o_sky_fecm_get_info(o_handle fecm_handle, fecm_key_t *fecm_key);
o_sky_cond sky_fecm_get_info(o_handle fecm_handle, fecm_key_t *fecm_key);




/*********************************************************************
 * Definitions
 *********************************************************************/

#define NUM_VERSIONS		   4
#define NUM_VERSION_BITS	2	/* must be less than 8 */


/*********************************************************************
 * Prototypes
 *********************************************************************/

void o_sky_decomp_register_table(int version, short *zeros, short *ones, int size);
/* This function tells the decompression engine where the decode table data
   is located, and the number of nodes in the table.  The table is assumed
   to be structured as two arrays representing the destination nodes for
   the two possible branching directions (ones or zeros).  The arrays of short
   integer (16 bit) data are required to be in big endian order (i.e., highest
   byte first).  NOTE that on little endian machines, this function will
   automatically swap the order of the entries in the arrays, so the calling
   routine should NOT assume that the data passed to this routine will be
   unchanged.  The version number allows up to NUM_VERSIONS (version
   number in the range 0 to NUM_VERSIONS-1) different tables to be
   registered. */

void o_sky_decomp_register_dictionary(int version, const char *strings, const char **index, int size);
/* This function tells the decompression engine where the tokenizing
   dictionary is located, and the number of string entries in the
   dictionary buffer.  The index is an array of pointers into the
   buffer that indicate the start of each token string for speed of
   access.  The version number allows up to NUM_VERSIONS different
   dictionaries to be registered. */

int o_sky_decomp_convert_data(const u_int8 *data, int data_size, char *text, int text_size);
/* This function decompresses the given huffman encoded text data using the
   previously registered decode table and tokenizing dictionary.  The number
   of characters (including a terminating zero character) stored in the
   text buffer will be returned explicitly.  Note that this will never be
   more than text_size characters.  If an error condition is encountered,
   the decompression process will stop and return the currently converted
   string and string length without any indication of error.
   The huffman encoded data is assumed to start with NUM_VERSION_BITS bits
   that indicate which decode table and dictionary should be used for the
   decode process. */




typedef enum
{
    DMXINDRV_BUFFER_RELEASED = 0
} dmxindrv_event_t;

/*********************************************************************
 * Function table prototypes
 *********************************************************************/
typedef int (*dmxindrv_client_fct_t)(o_pipe_tag_t       pipe_tag, 
                                     dmxindrv_event_t   event, 
                                     int                param1, 
                                     int                param2, 
                                     void*              param3);
typedef int (*o_dmxindrv_init_f) (o_pipe_ref_t          pipe_id, 
                                  dmxindrv_client_fct_t nfy);
typedef int (*o_dmxindrv_feed_data_f) (o_pipe_ref_t pipe_id,
                                       void*        buffer,
                                       size_t       buffer_size,
                                       void*        cookie);
typedef int (*o_dmxindrv_exit_f) (o_pipe_ref_t pipe_id);

/*********************************************************************
 * Function table
 *********************************************************************/

typedef struct _o_dmxindrv_ftable_t
{
   o_dmxindrv_init_f      init;
   o_dmxindrv_feed_data_f feed_data;
   o_dmxindrv_exit_f      exit;

}  o_dmxindrv_ftable_t;


/*****************************
 * Header Files
 ****************************/


/******************************
 *  #defines
 *****************************/


/*******************************
 * Data Types
 ******************************/

/* This data type is used to set the information to init the iptv package */
struct iptv_config
{
    name_checking_fct               iptv_name_checking;   
    bool                            use_default_ipdd;
    unsigned short                  nid;
    char                            *path;
    char                            *file;
};

typedef struct iptv_config o_iptv_config_t;

/********************************
 *   Function Declarations
 ********************************/
void o_iptv_extension_init( o_iptv_config_t *config );

/**********************************
        tuning table data structure and API
**********************************/
#define IPTV_MAX_NUM_COMPONENTS_PER_STREAM      6
#define IPTV_MAX_NUM_ALT_STREAMS_PER_SERVICE    4

#ifndef _O_IPTV_IPV4_ADDRESS_T_
#define _O_IPTV_IPV4_ADDRESS_T_
typedef struct _o_iptv_ipv4_address_t {
    unsigned int                    ip_address;
    unsigned short                  port_number;
} o_iptv_ipv4_address_t;
#endif

typedef struct  {
    unsigned short                  onid;
    unsigned short                  tsid;
    unsigned short                  svid;
}  o_iptv_service_t;

typedef struct {
    o_iptv_ipv4_address_t           ipv4_address;
    unsigned char                   num_component;
    unsigned char                   component_tag[IPTV_MAX_NUM_COMPONENTS_PER_STREAM];
} o_iptv_ipv4_component_list_t;

typedef struct {
    o_iptv_ipv4_address_t           primary_stream;
    unsigned char                   num_alternate_stream;
    o_iptv_ipv4_component_list_t    alternate_stream[IPTV_MAX_NUM_ALT_STREAMS_PER_SERVICE];
}o_iptv_data_t;

typedef struct  {
    o_iptv_service_t                service;
    o_iptv_data_t                   main_address;
    o_iptv_data_t                   backup_address;
}  o_iptv_tuning_table_entry_t;

typedef enum {
    FIELD_MAIN,
    FIELD_BACKUP,
    FIELD_BOTH
} o_iptv_tuning_table_field_t;

typedef enum {
    EXIST_TRUE,
    EXIST_FALSE,
    EXIST_INVALID,
    EXIST_PRIMARY,
    EXIST_ALTERNATE,
    EXIST_PRI_ALT
} o_iptv_tuning_table_element_exist_t;


int o_iptv_tuning_table_insert_entry( const o_iptv_tuning_table_entry_t *entry,
                                      o_iptv_tuning_table_field_t which );
int o_iptv_tuning_table_remove_entry( const  o_iptv_service_t *service, 
                                      o_iptv_tuning_table_field_t which  );
int o_iptv_tuning_table_replace_entry( const o_iptv_tuning_table_entry_t *entry, 
                                       o_iptv_tuning_table_field_t which );
void o_iptv_tuning_table_empty( void );

o_iptv_tuning_table_element_exist_t 
o_iptv_tuning_table_entry_exist( const o_iptv_tuning_table_entry_t *entry, 
                                 o_iptv_tuning_table_field_t which );
int o_iptv_tuning_table_validate_entry( const o_iptv_tuning_table_entry_t *entry, 
                                        o_iptv_tuning_table_field_t which );
unsigned long o_iptv_tuning_table_get_num_entry ( void );
unsigned long o_iptv_tuning_table_get_table_size( void );
int o_iptv_tuning_table_get_entry_by_index ( unsigned short index, 
                                             o_iptv_tuning_table_entry_t *entry );
unsigned long o_iptv_tuning_table_read_n_entry( o_iptv_tuning_table_entry_t *out_table,
                                                size_t n, 
                                                o_iptv_tuning_table_field_t which, 
                                                unsigned int where );
unsigned long o_iptv_tuning_table_write_n_entry( o_iptv_tuning_table_entry_t *int_table,  
                                                 size_t n, 
                                                 o_iptv_tuning_table_field_t which, 
                                                 unsigned int where );

/*****************************************************
    additional IPDD tables and APIs
*****************************************************/
#define ADDITIONAL_IPDD_TABLE_NUM_ELEM    4

typedef u_int16 ipdd_handle;

typedef enum 
{
    IPDD_TABLE_CHANGED
    
} ipdd_cond_t;

typedef enum 
{
    IPDD_PRIMARY,
    IPDD_FIRST_BACKUP,
    IPDD_SECOND_BACKUP,
    IPDD_THIRD_BACKUP
} ipdd_desc_class_t;

typedef struct
{
    u_int16                         source_id;
    u_int8                          class_flag;  
    o_iptv_ipv4_address_t           ipv4_addr[ADDITIONAL_IPDD_TABLE_NUM_ELEM];
}  ipdd_sourceID_addr_t;
 
typedef struct 
{
    u_int16                         source_id;
    u_int8                          class_flag;   
    u_int8                          *url[ADDITIONAL_IPDD_TABLE_NUM_ELEM];
} ipdd_sourceID_url_t;

typedef void (*ipdd_notify_fct) ( ipdd_cond_t cond, ipdd_handle handle);

#define NUM_IPDD_ADDRESS(class_flag) ((class_flag)&0x01 + (class_flag)&0x02 + (class_flag)&0x04 + (class_flag)&0x08);
#define IPDD_ADDRESS_EXIST(class_flag, class) ((class_flag)&(0x1<<(class)))

ipdd_handle o_iptv_ipdd_manager_register_client( ipdd_notify_fct nfy_fct );
int o_iptv_ipdd_manager_unregister_client( ipdd_handle handle );
int o_ipdd_source_table_get_address( u_int16 sourceID, o_iptv_ipv4_address_t* addr,  ipdd_desc_class_t class );
int o_ipdd_source_table_get_url( u_int16 sourceID, u_int8 *url, ipdd_desc_class_t class );
int o_ipdd_source_table_get_addr_entry( u_int8 index, ipdd_sourceID_addr_t* entry );
int o_ipdd_source_table_get_url_entry( u_int8 index, ipdd_sourceID_url_t* entry );
u_int8 o_ipdd_source_table_get_num_addr_entries( void );
u_int8 o_ipdd_source_table_get_num_url_entries( void );
int o_iptv_ipdd_manager_register_custom_tag_parser( unsigned short tag, o_desc_fct parsing_fct);



#define IPTV_QRY_NAME              		"iptv_extension"
#define IPTV_DEMODULATOR_DRV       	IPTV_QRY_NAME

#define O_IPTV_DEBUG_LEVEL_0         	0
#define O_IPTV_DEBUG_LEVEL_1         	1
#define O_IPTV_DEBUG_LEVEL_2         	2
#define O_IPTV_DEBUG_LEVEL_3         	3

#define O_IPTV_STATS_ON              	1
#define O_IPTV_STATS_OFF             	2
#define O_IPTV_STATS_RESET           	3

#define O_IPTV_SCAN_REQUEST       	0x40
#define O_IPTV_LINK_STATS         		0x41
#define O_IPTV_TRACK_LINK_STATS   	0x42
#define O_IPTV_LINK_STATUS        		0x43

/* This data type is used to setup the address/port to establish a connection */
#ifndef _O_IPTV_IPV4_ADDRESS_T_
#define _O_IPTV_IPV4_ADDRESS_T_
typedef struct _o_iptv_ipv4_address_t
    {
        unsigned int   ip_address;
        unsigned short port_number;
    } o_iptv_ipv4_address_t;
#endif

/* This data type is used for collecting the driver statistics */
typedef struct _o_iptv_stats_t
    {
        unsigned long   pipe_tag;
        unsigned long   n_pkts_rcvd;
        unsigned long   n_bytes_rcvd;
        unsigned long   n_bytes_dropd;
        unsigned long   n_errors;
    } o_iptv_stats_t;

typedef struct _o_iptv_stats_track_t
    {
       unsigned long    pipe_tag;
       unsigned int	    track_status;
    } o_iptv_stats_track_t;

/* This data type is used for starting and stopping the collection of statistics */
typedef struct _o_iptv_link_status_t
    {
        unsigned long   pipe_tag;
        unsigned char   locked;
    } o_iptv_link_status_t;


/* SQ&C definitions of the Default IPDD Manager provided by OpenTV */
/* Those Definitions are used by the default IPDD Manager using the OpenTV DVB-IPI parsing functions */
/* This SQ&C driver name and those commands can be reused by an external IPDD Manager*/ 

#define IPTV_IPDDMGR_DRV   			"ipddmgr"

typedef enum { 
	IPDD_SET_NID, 
	IPDD_GET_NID, 
	IPDD_LOAD_TABLE, 
	IPDD_STORE_TABLE
} iptv_IPDD_mgr_sqc_command;



#ifndef __IPTUNER_SHARED__
#define __IPTUNER_SHARED__


/******************************
 *  #defines
 *****************************/
#define IPTUNER_MAX_NUM_TUNERS	        	15
#define IPTUNER_DEFAULT_TUNER_HEAP_SIZE 	65536

#define IPTV_ADDR    0x500 /* The delivery carries an IP address:port_number */
#define IPTV_TRIPLET 0x501 /* The delivery carries a DVB triplet */

/*******************************
 * Data Types
 ******************************/
typedef enum {
	O_IP_TCP_CONNECTION = 0,
	O_IP_UDP_CONNECTION
} o_iptuner_connection_type_t;

/* This structure is used to initialize the IP tuner library */
typedef struct
{
    int16                       bytes_in_mtu;           		/* Exmpl.: 1500 (10mbps ethernet) */
    int16                       bytes_per_mpeg_packet;  /* Exmpl.: 188 */
} o_iptuner_init_t;

/* This structure is used to configure an IP tuner */
typedef struct
{
    o_pl_elmID_t                		drv_id;                 	/* id to register IP tuner        	*/
    int32                       			heap_size;              	/* Exmpl.: 0 or 65536             	*/
    o_iptuner_connection_type_t 	connection_type;    	/* connection type                	*/
    int32                       			connection_timeout;	/* In milliseconds                		*/
    int32                       			max_idle_time;          /* Max idle time in milliseconds  	*/
} o_iptuner_config_t;

/********************************
 *   Function Declarations
 ********************************/
extern void o_iptuner_init( o_iptuner_init_t *config );
extern int o_iptuner_setup( o_iptuner_config_t *config, o_tuner_ftable_t * tnr_tbl );

#endif /*__IPTUNER_SHARED__*/

#endif /* __OPTVX_H__ */
