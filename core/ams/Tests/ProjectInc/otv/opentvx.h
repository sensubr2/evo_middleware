/*
 * =======================================================================
 * THIS SOFTWARE IS CONFIDENTIAL AND PROPRIETARY PROPERTY OF OPENTV, INC.
 *
 * Copyright (c) 1994-2003 OpenTV, Inc. All rights reserved.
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
 * OpenTV, Inc.
 * 275 Sacramento Street
 * San Francisco, CA 94111-3810
 * Tel: (415) 962-5000, Fax: (415) 962-5300
 * =======================================================================
 */

/*
 * ---------------------------------------------------------------------------
 * 
 * Version EN22008
 * Wed Aug  6 16:33:02 PDT 2003
 *
 * ---------------------------------------------------------------------------
 */

#ifndef       __OPTVX_H__
#define       __OPTVX_H__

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

/*--------------------------------------------------------------------------+
| boolean																	|
+--------------------------------------------------------------------------*/

#ifdef __st9__
	typedef unsigned char bool;
#else
	typedef int bool;
#endif /*__st9__ */

#ifndef not
#define not(b) (!(b))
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
typedef	unsigned long	u_int32;

typedef	u_int32			handle_t;
typedef unsigned long 	far_size_t;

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
#endif /* __GNUC__ */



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

typedef int (*locale_setinfo_callback_t)(int);

typedef	struct
{
    unsigned int max_msg_size, direct_size, handle_number, msg_number,
		 filesys_number, store_n_forward_max_file_size,
                 max_wakeup_client, default_country_code, 
		default_language_code;

    optv_buffer_config	serial_ports, scratchpad;
    optv_thread_config	video, service, postload, interp, manager, osm, eits, sgmr;

    unsigned long       config_flags;

    size_t additional_clients, additional_filters,
	   additional_subtables, additional_nodes;

	char		appl_root_path[ 16 ],
				safe_root_path[ 16 ];

   /* ffr  Oct 20, 98  Allow the manufacturer to define the number of handles for applications. */
	int number_of_appl_handles;                 /* number of application handles */
	u_int32	time_threshold,			/* timer notification threshold in sec */
			max_time_client;			/* maximum number of timer clients */

	char 	event_root_path [ 16 ];
	u_int32	cld_producer_number,	/* number of producers for calendar manager */
		    events_per_producer;	/* maximum number of events per producer */

	/* Size and max number of extended messages to be received by an application */
	u_int16	interp_xmsg_size, interp_xmsg_max_number;

	/* Max number of notification functions the xmsg library can handle */
	u_int16 xmsg_max_nfy_fncts;

	/* Locale info */
	locale_setinfo_callback_t		locale_setinfo_callback;

	/* Configuration of flash optimization parameters	*/
	u_int16			sizeof_flash_cache_block;
	u_int16			number_of_flash_cache_blocks;
	u_int16			flash_address_lookup_nodes;
	int				region_id;					/* region ID for DVB TOT processing */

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

/* --------------------- optional far memory management --------------------*/

extern int		far_memory_set (voidF address, size_t size);
extern int		far_memory_unset (voidF address);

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

/******
typedef struct NEAR_HEAP_ near_heap;
******/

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

extern void	*direct_memory_alloc( size_t size );
extern void * direct_memory_realloc( void *ptr, size_t size );
 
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

#ifdef MSG_QUEUE_MONITOR
#define system_process_create(__fct, __arg, __prio, __stack_size, __msg_number, __msg_size) \
	_system_process_create(#__fct, __fct, __arg, __prio, __stack_size, __msg_number, __msg_size)
#else
#define system_process_create(__fct, __arg, __prio, __stack_size, __msg_number, __msg_size) \
	_system_process_create(NULL, __fct, __arg, __prio, __stack_size, __msg_number, __msg_size)
#endif 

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

#define OPTV_SMART_CARD_CLASS   OPTV_RESERVED_1_CLASS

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
	


extern int system_queue_put_message_retry(opentv_pid_t pid, const optv_message * msg);

extern int system_queue_put_message_notify_retry( opentv_pid_t pid,
												const optv_message * msg,
													message_hook_fct hook );

extern int system_queue_put_priority_message_retry( opentv_pid_t pid,
													const optv_message * msg);

extern int system_queue_put_priority_message_notify_retry( opentv_pid_t pid,
												const optv_message * msg,
													message_hook_fct hook );

extern int 	system_queue_put_data_retry( opentv_pid_t pid, size_t len,
												const void * data );

extern int 	system_queue_put_priority_data_retry( opentv_pid_t pid, size_t len,
												const void * data );

extern int system_queue_put_message_abort(opentv_pid_t pid, const optv_message * msg);

extern int system_queue_put_message_notify_abort( opentv_pid_t pid,
												const optv_message * msg,
													message_hook_fct hook );

extern int system_queue_put_priority_message_abort( opentv_pid_t pid,
													const optv_message * msg);

extern int system_queue_put_priority_message_notify_abort( opentv_pid_t pid,
												const optv_message * msg,
													message_hook_fct hook );

extern int 	system_queue_put_data_abort( opentv_pid_t pid, size_t len,
												const void * data );

extern int 	system_queue_put_priority_data_abort( opentv_pid_t pid, size_t len,
												const void * data );


extern void user_queue_wait_message( optv_message * msg );
extern void user_queue_wait_data( void * data );

extern int user_queue_get_message( optv_message * msg );

extern int user_queue_extract_message( optv_message * msg,
										u_int16 class_inspect );

extern	void user_queue_wait_specific_message(optv_message * msg, u_int16 class_inspect, u_int16 given_type);
extern bool user_queue_is_class_message( u_int16 class_inspect );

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



#define	MSG_TYPE_EXTENDED_MESSAGE	0xffff	/* 65535 */

#define	XMSG_ILLEGAL_TAG	0

#define XMSG_OK					0
#define XMSG_BAD_PARAM			(-1)
#define XMSG_WRONG_SIZE			(-2)
#define	XMSG_WENT_OBSOLETE		(-3)

typedef enum {
	XMSG_READ = 0,
	XMSG_OVERWRITTEN
}xmsg_nfy_t;

typedef enum {
	XMSG_ACK = 0,
	XMSG_OBSOLETE,
	XMSG_CLEAR_ALL
}xmsg_ack_t;

typedef xmsg_ack_t	(*xmsg_fct)(xmsg_nfy_t 	cond, 
								u_int16 	tag, 
								u_int8 		*xmsg, 
								u_int16 	msg_size);




void app_register_extended_message_sender(xmsg_fct notify);

void ctl_register_extended_message_sender(xmsg_fct notify);

int app_post_extended_message(u_int16 class, 
							  u_int16 type, 
							  u_int16 xmsg_size, 
							  u_int8 *xmsg);

int ctl_post_extended_message(u_int16 class, 
							  u_int16 type, 
							  u_int16 xmsg_size, 
							  u_int8 *xmsg);


int o_xmsg_put_message(opentv_pid_t pid, 
					   u_int16 class, 
					   u_int16 type,
					   u_int16 xmsg_size, 
					   u_int8 *xmsg);


int o_xmsg_put_message_notify(opentv_pid_t pid, 
							  u_int16 class, 
							  u_int16 type,
							  u_int16 xmsg_size, 
							  u_int8 *xmsg, 
							  message_hook_fct hook);


int o_xmsg_put_priority_message(opentv_pid_t pid, 
								u_int16 class, 
								u_int16 type,
								u_int16 xmsg_size, 
								u_int8 *xmsg);


int o_xmsg_put_priority_message_notify(opentv_pid_t pid, 
									   u_int16 class, 
									   u_int16 type,
									   u_int16 xmsg_size, 
									   u_int8 *xmsg, 
									   message_hook_fct hook);


int o_xmsg_get_message(u_int16 req_tag, u_int16 xmsg_size, u_int8 *xmsg);

void o_xmsg_register_sender(opentv_pid_t receiver, xmsg_fct notify);

void o_xmsg_register_receiver(u_int16 xmsg_size, u_int32 max_xmsgs);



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

typedef int16 coordinate;

typedef struct  {
	coordinate left;
	coordinate top;
	coordinate right;
	coordinate bottom;
	} Rect;

farptr_define(Rect)

typedef Rect o_rect;
	
/* ---------------------------------------------------------------------------
//							The Point structure
// -------------------------------------------------------------------------*/

typedef struct  {
	coordinate x;
	coordinate y;
	} Point;

typedef Point o_point;

/* ---------------------------------------------------------------------------
//							PixelSize
// -------------------------------------------------------------------------*/
/*
// to be used for width, height etc.
*/

typedef u_int16 PixelSize;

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


#include <stddef.h>

extern u_int32	o_compute_crc32( const u_int8 *dp, size_t len );
extern u_int32	o_update_crc32( u_int32 crc, u_int8 *dp, size_t len );



/* ---------------------------------- media --------------------------------- */

typedef enum
{
	ILLEGAL_MEDIUM_TYPE = -1, SATELLITE_TYPE,
	SERIAL_TYPE,  MODEM_TYPE

	/*
		warning this order matches the security flags. See securex.h

		SATELLITE : 0 => (1<<0) == BROADCAST_DOWNLOAD
		SERIAL 	  : 1 => (1<<1) == LOCAL_DOWNLOAD
		MODEM	  : 2 => (1<<2) == REMOTE_DOWNLOAD.
	*/

} medium_type_t;

#define	MAX_MEDIUM_NAME			12

#define	GENERIC_LINK_T														\
	medium_type_t	type;													\
	char			name[ MAX_MEDIUM_NAME ]

typedef struct	_generic_medium_t
{
	GENERIC_LINK_T;

} generic_medium_t;

typedef unsigned char	medium_id_t;

#define	ILLEGAL_MEDIUM			255
#define IS_VALID_MEDIUM( _m )	( ILLEGAL_MEDIUM != ( _m ) )

extern medium_id_t		medium_register( generic_medium_t *medium );

/* ------------------------------- networks ------------------------------- */

#define	MAX_NETWORK_NAME_LENGTH		16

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

#define	GENERIC_NETWORK													\
	char	name[ MAX_NETWORK_NAME_LENGTH ];							\
	void	(*program_name_server)( char *params, network_id_t network,	\
										void * program_tag );			\
	void	(*program_addr_free)( tr_address_t *addr );					\
	bool	(*program_enable_clock_capture)( tr_address_t *addr )

typedef struct	_generic_network_t
{
	GENERIC_NETWORK;

} generic_network_t;

#define	ILLEGAL_NETWORK			255

extern network_id_t	network_register( generic_network_t *network );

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
	PROGRAM_STREAMS_UPDATED = 5

} optv_program_type;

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

extern program_h	program_connect( charF name );
extern void			program_disconnect( program_h program );
extern bool			program_control( program_h program, voidF data );

extern program_h 	program_from_tag( void * program_tag );
extern char 	  *	program_params_from_tag( void * program_tag );

extern tr_address_t *program_get_address( program_h connection );
extern program_h 	program_from_address( tr_address_t *address,
											unsigned int index );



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
extern  void skip_n_rl_bytes_fast(int skip, int *count_ptr, signed char **source);



/*********************************************************************
   Part 1. Other export header files to include:
*********************************************************************/


/*********************************************************************
   Part 2. Constants and Data Types Exported to Driver and Control Task.
*********************************************************************/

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

/*********************************************************************
   Part 4. Prototypes Functions to be called by the driver
*********************************************************************/

/* Prototype of rtclock init function */
extern void rtclock_driver_register (rtclock_driver_ftable *table);

/*********************************************************************
   Part 4. Prototypes Functions to be implemented by the driver which also
   happen to be exported to the control task.
*********************************************************************/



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

/* font info definitions */


typedef	enum{
	BMP_FONT_TYPE =	 1,
	COLOR_BMP_FONT_TYPE ,
	SCALABLE_FONT_TYPE 
}o_font_type;

typedef	enum{
	BOLD =	 		(1 <<0),
	ITALIC =		(1 <<1),
	OUTLINED =		(1 <<2),
	UNDERLINED =		(1 <<3),	
	FIXED =	 		(1 <<4),
	SERIF =	 		(1 <<5)
}o_font_rendering;


typedef enum{
  UNKNOWN_ENCODING            =    0,

           /* 8 bit encoding schemes bit7=0*/

  ISO_8859_1_LATIN        =    1,  /* ISO 8859-1, 1998 includes ASCII */
  ISO_8859_2_LATIN       =    2,  /* ISO 8859-2, 1987 */
  ISO_8859_3_LATIN        =    3,  /* ISO 8859-3, 1988 */
  ISO_8859_4_LATIN        =    4,  /* ISO 8859-4, 1998 */
  ISO_8859_9_LATIN        =    5,  /* ISO 8859-9, 1989 */
  ISO_8859_10_LATIN        =    6,  /* ISO 8859-10, 1992 */
  ISO_8859_13_LATIN        =    7,  /* ISO 8859-13, 1998 */
  ISO_8859_14_LATIN        =    8,  /* ISO 8859-14, 1998 */
  ISO_8859_15_LATIN        =    9,  /* ISO 8859-15, 1998 
                                 		Will include the Euro sign */

  ISO_8859_5_CYRILLIC =   20,  		/* ISO 8859-5, 1988 */
  KOI_8_RUSSIAN =   21,  		/*KOI8-R*/
  KOI_8_UKRAINIAN =   22,  		/*KOI8-U*/
  ISO_8859_6_ARABIC   =   25,  		/* ISO 8859-6, 1987 */
  ISO_8859_7_GREEK    =   30,  		/* ISO 8859-7, 1987 */
  ISO_8859_8_HEBREW   =   35, 		 /* ISO 8859-8, 1988 */
  ISO_8859_11_THAI     =   40,		/* ISO 8859-11 == TIS620 */

  ISO_8859_12_INDIAN     =   45,		/* ISO 8859-12, not yet published */

        /* legacy encoding schemes */

  ASCII              =  120,  /* ISO 646:1991 */
  ISO_DIACRITICAL    =  121,  /* ISO 6937:1994 */

           /* 16 bit encoding schemes bit7=1*/

  UNICODE_2_0            	=  128 ,  		/* ISO 10646-1  UNICODE 2.0*/

  CJKV_GB         	   		= 130,  		/* Continental China GB 2312-80 */
  EUC_TW          			=  140, 		 /* Taiwan */
  CJKV_BIG5          		=  141, 		 /* Taiwan */
  CJKV_BIG5_PLUS         	=  142, 		 /* Taiwan */
  EUC_JP          			=  150, 		/* Japan */
  CJKV_SHIFT_JIS           	=  151,		 	/* Japan */
  EUC_KR	           		=  160,  		/* Korea */
  CJKV_KS_X	           		=  161,  		/* Korea */
  JOHAB						=  162 ,
  CJKV_TCVN          		=  170, 		 /* Vietnamese */
  HONG_KONG_CGCS     		=  180 		 /* Hong Kong */

} o_encoding_scheme;

#define	o_encoding_scheme_is_16bit(_es_)	((_es_) >= UNICODE_2_0)

/* For compatibility */
#define	UNKNOW_ENCODING	UNKNOWN_ENCODING

typedef enum{
        LATIN=(1 <<0),              /* Unicode block 00 */
        EXTENDED_LATIN=(1 <<1),     /* Unicode blocks 01-02 */ 
        GREEK=(1 <<2),              /* Unicode block 03 */
        CYRILLIC=(1 <<3),           /* Unicode block 04 */
        ARMENIAN=(1 <<4),           /* Unicode block 05, 1st half */
        HEBREW=(1 <<5),             /* Unicode block 05, 2nd half */
        ARABIC=(1 <<6),             /* Unicode block 06 */
        INDIAN=(1 <<7),             /* Unicode blocks 09-0D */
        THAI=(1 <<9),               /* Unicode block 0E */
        GEORGIAN=(1 <<10),          /* Unicode block 10 */
        JAMOS=(1 <<11),             /* Unicode block 11 */
        SYMBOLS=(1 <<12),           /* Unicode blocks 20-27 */
        HIRAGANA=(1 <<14),          /* Unicode block 30, 2nd third */
        KATAKANA=(1 <<15),          /* Unicode block 30, 3nd third */
        BOPOMOFO=(1 <<16),          /* Unicode block 31, 1st third */
        KS=(1 <<17),                /* Unicode blocks 34-4D */
        CJK_GB=(1 <<19),       /* Unicode blocks 4E-9F */
        CJK_BIG5=(1 <<20),       /* Unicode blocks 4E-9F */
        CJK_JIS=(1 <<21),       /* Unicode blocks 4E-9F */
        CJK_KS=(1 <<22),       /* Unicode blocks 4E-9F */
        CJK_CNS=(1 <<23),       /* Unicode blocks 4E-9F */
        CJK_EACC=(1 <<24),       /* Unicode blocks 4E-9F */
        HANGUL_SYLLABLES=(1 <<25),  /* Unicode blocks AC-D7 */
        CUSTOM_CHAR_SET=(1 <<29),            /* Unicode blocks E0-F8 */
        SPECIAL_CHARACTERS=(1 <<30), /* Unicode blocks F9-FE */
/* 
		FULL_WIDTH_LATIN=(1 <<31)
enumerated type is signed 
and some compiler does not like (1 <<31) because is a positive value
*/
        FULL_WIDTH_LATIN=((1 <<30)*-2)   /* Unicode block FF */ 
}o_char_set;

typedef	enum{
	LATIN_1_SUP =	 (1 <<0)	,	/* Unicode 0080-00FF */
	LATIN_EXTD_A =	 (1 <<1)	,	/* Unicode 0100-017F */
	LATIN_EXTD_B =	 (1 <<2)	,	/* Unicode 0100-024F */
	LATIN_IPA_EXT =	 (1 <<3)		/* Unicode 0250-02AF */
}o_char_set_additional_info;



typedef struct _font_query{
		char	name[16];
		unsigned long	char_sets;
		unsigned long	char_set_additional_info;
		unsigned short	encoding;
		unsigned char	type;
		unsigned char	rendering;
		unsigned char	rendering_mask;
		unsigned char	min_height;
		unsigned char	max_height;
		unsigned char	min_width;
		unsigned char	max_width;
		unsigned char	min_point_size;
		unsigned char	max_point_size;
}o_font_query;

/*
 * ---------------------------------------------------------------------------
 * These bits will be set in the "dirs" field to indicate the 
 * allowable rendering directions of the font.  L_TO_R and R_TO_L are
 * mutually exclusive.  But VERTICAL and L_TO_R are not.
 * ---------------------------------------------------------------------------
 */


typedef enum{
	L_TO_R_TEXT =	 (1 <<0)	,
	R_TO_L_TEXT =	 (1 <<1)	,
	VERTICAL_TEXT =	 (1 <<2)	
}o_text_direction;



typedef		struct	_font_info_desc{
			char 		name[16];
			char 		char_set_authority[16];
			unsigned long		char_sets;
			unsigned long		char_set_additional_info;
			size_t				count;     /* number of glyphs in font        */
			
			unsigned short		encoding;			/* o_encoding_scheme */
			unsigned char		type;
			unsigned char		rendering;			/* o_font_rendering */
			
			unsigned char 		version;
			unsigned char		dirs;		/* o_text_direction */
			unsigned char		width;     /* glyph pixel width               */
			unsigned char		height;    /* glyph pixel height              */
			
			unsigned char		ascender;  /* height above baseline           */
			unsigned char		descender; /* height below baseline           */
			signed	 char		linespace; /* pixels between baselines        */
			signed	 char		charspace; /* pixels between chars            */
			unsigned char		point_size; /* original height in point       */
}o_font_info_desc;

typedef		struct	_font16_desc{
	unsigned	long	type;			/* 'bmpx' */
	const unsigned short	*code;
	const unsigned char	*data;
	o_font_info_desc	*font_info;
}o_font16_desc;

#define o_font16_desc_ID	o_font_ID


#define FONT16_TYPE_BITMAP_INFO      0x626d7078    /* 'bmpx' */
 
#define	INVALID_FONT16_EXT_ID	0


#define	FONT16_UNKNOWN_RESOURCE		-1
#define	FONT16_NOT_INSTALLED		0
#define	FONT16_INSTALLED			1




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


/* typedef for drawing */
typedef unsigned long o_color;

/* ---------------------------------------------------------------------------
//                         Polygons. 
// -------------------------------------------------------------------------*/

typedef short o_polygon_element;
typedef o_polygon_element o_polygon_list [];

/* ---------------------------------------------------------------------------
//                         DRAWING AND FILLING MODES. 
// -------------------------------------------------------------------------*/

typedef enum {PEN_NONE, PEN_COPY, PEN_NOT}	o_pen_mode;
typedef enum {PIXMAP_COPY, PIXMAP_TRANSPARENT} o_pixmap_mode;

typedef enum {FILL_NONE, FILL_COPY, FILL_REPLACE, FILL_NOT, FILL_PATTERN_COPY, FILL_PATTERN_TRANSPARENT, FILL_PATTERN_XOR} o_fill_mode;

typedef struct {
  u_int8 mapping_2_bits[256];
  u_int8 mapping_4_bits[256];
  u_int8 mapping_8_bits[256];
} o_fill_replace_table;

/* ---------------------------------------------------------------------------
//                         PIXMAPS 
// -------------------------------------------------------------------------*/

/*----------------------------------------------------------------------+
|    typedefs
+----------------------------------------------------------------------*/
#define PIXMAP_RAW_RW    0x52415757    /* 'RAWW' */
#define PIXMAP_RAW_RO    0x52415752    /* 'RAWR' */
#define PIXMAP_RL        0x424d524c    /* 'BMRL' */
 
typedef struct _o_pixmap_rl {
	unsigned int		type;
	unsigned char		depth;
	unsigned char		pad[3];
	char   				*data;
	unsigned short		left;
	unsigned short		top;
	unsigned short 		right;
	unsigned short 		bottom;
	unsigned short 		*offsets;
} o_pixmap_rl;

typedef struct _o_pixmap_raw_ro {
	unsigned int		type;
	unsigned char		depth;
	unsigned char		pad[3];
	char   				*data;
	unsigned short		left;
	unsigned short		top;
	unsigned short 		right;
	unsigned short 		bottom;
	unsigned short 		bytes_per_line;
	char				more_pad[2];
} o_pixmap_raw_ro;


typedef void o_pixmap;
/* ---------------------------------------------------------------------------
//                         Replace Table Manipulation
// -------------------------------------------------------------------------*/

typedef struct {
	o_color from; 
	o_color to;
} o_replace_mapping;


/* ---------------------------------------------------------------------------
//                              Font stuff
// -------------------------------------------------------------------------*/
typedef void o_font;

typedef void o_font_mapping_table;



/*----------------------------------------------------------------------
|	includes
+---------------------------------------------------------------------*/

/*----------------------------------------------------------------------
|	types and macros
+---------------------------------------------------------------------*/
/* Next struct needs to be consistent with what's in o_new.h (eventually
   o_osd.h). */
typedef struct _display_mode {
    u_int8    depth;
    u_int8    color_mode;
    u_int8    transparency_levels;
    u_int8    transparency_models;
    u_int16   aspect_ratio;
    u_int16   left;
    u_int16   top;
    u_int16   right;
    u_int16   bottom;
    u_int16   flags;
    u_int32   reserved;
} display_mode;

farptr_define(display_mode)

#define OSD_MODE_INTERLACED      0x00000001
#define OSD_MODE_PALETTE_CAPABLE 0x00000002
#define OSD_MODE_CURSOR_CAPABLE  0x00000004
#define OSD_MODE_LIMITED_REGION  0x00000008
#define OSD_MODE_VIDEO_DEPENDENT 0x00000010


/* transparency model constants */

typedef enum 
{
    TRANSPARENCY_DEFAULT_MODEL,
    TRANSPARENCY_ONE_SHARED_LEVEL_MODEL,
    TRANSPARENCY_ONE_SHARED_LEVEL_AND_ZERO_MODEL,
    TRANSPARENCY_INDIVIDUAL_LEVEL_MODEL
} OsdTransparencyModel;

       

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


#define MAX_TRANSPARENCY	0xFF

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

/*----------------------------------------------------------------------
|	exported to drivers
+---------------------------------------------------------------------*/


/*----------------------------------------------------------------------
|	driver function specs
+---------------------------------------------------------------------*/
typedef struct {
        u_int32         number_of_modes;
} osd_sys_desc_t;
 
typedef struct {
  /* struture for registration */
  osd_sys_desc_t osd_sys_info;
  /* ------------ OSD ------------------------------------------ */
  void       (*hardware_display_reset)(void);
  void       (*hardware_display_get_bounds)(Rect *area );
  u_int8     (*hardware_display_get_bits_per_pixel)(void);
  void 	     (*hardware_display_rect_fixup)(Rect *rect);
  void 	     (*hardware_display_enable)(void);
  void 	     (*hardware_display_disable)(void);
  bool       (*hardware_display_set_mode)(u_int16 mode);
  u_int16    (*hardware_display_get_mode)(void);
  bool       (*hardware_display_set_region)(Rect *bounds);
  void       (*hardware_display_get_region)(Rect *bounds);
  bool	     (*hardware_display_get_mode_info)(u_int16 mode, 
					       display_modeF mode_info);

  /* ------------- BITBLIT ------------------------------------- */
  void	   (*bitblit_mem2screen)(u_int8 *data, u_int16 row_bytes, Rect *dst);
  void	   (*bitblit_screen2mem)(u_int8 *data, u_int16 row_bytes, Rect *dst);
  void     (*bitblit_fill)( u_int32 value, Rect *dst );
  int      (*bitblit_rl_fill)(PixMapF pix, Rect *dst);
  
  /* ------------- PALETTE -------------------------------------*/
  ColorModel	(*hardware_palette_get_color_model)(void);
  void 		(*hardware_palette_set)(Palette palette );
  void 		(*hardware_palette_set_transparency)(u_int8 level);  
  bool 		(*hardware_palette_set_transparency_model)(OsdTransparencyModel transparency_model);  
  
  /* ------------- CURSOR  -------------------------------------*/
  cursor_handle  (*cursor_create)(u_int8F data, u_int8 width, u_int8 height,
				  u_int8 dx, u_int8 dy);
  int            (*cursor_delete)(cursor_handle cursor);
  void           (*cursor_set)(cursor_handle cursor);
  cursor_handle  (*cursor_get)(void);
  void           (*cursor_set_xy)(short x, short y);
  void           (*cursor_set_xy_no_clip)(short x, short y);
  void           (*cursor_xy_clip)(short *x, short *y);
  void           (*cursor_get_xy)(shortF x, shortF y);
  void           (*cursor_get_xy_near)(short *x, short *y);
  void           (*cursor_show)(void);
  void           (*cursor_hide)(void);
  void           (*cursor_clean_up)(void);
  void           (*cursor_warm_init)(void);
} osd_driver_ftable;

void osd_driver_register (osd_driver_ftable *table);



typedef enum {
	PALETTE_RGB_MODEL = 1,
	PALETTE_YUV_MODEL = 2
} o_color_model;

typedef enum {
  PIXEL_FORMAT_PALETTE2 = 1,
  PIXEL_FORMAT_PALETTE4,
  PIXEL_FORMAT_PALETTE8
} o_pixel_format;

typedef struct	GraphicContext *o_graphic_context;
typedef struct _graphic_client *o_graphic_client;

typedef void* (*o_malloc_fct)(size_t size);
typedef void* (*o_realloc_fct)(void *p, size_t size);
typedef void  (*o_free_fct)(void *p);
typedef void  (*o_redraw_fct)(o_graphic_client client, o_pixmap * pix);

typedef struct _o_graphic_client_desc {
  o_malloc_fct  malloc;
  o_realloc_fct realloc;
  o_free_fct    free;
  o_redraw_fct  redraw;
  void          *extra;
  char          rank;
} o_graphic_client_desc;

extern o_graphic_client
o_graphic_client_register(o_graphic_client_desc *desc);
extern void
o_graphic_client_get_desc(o_graphic_client client, o_graphic_client_desc *desc);
extern bool
o_graphic_update(o_graphic_client client,
                 Rect rect_list[],
                 unsigned int count);

/* drawing primitives */

extern void
o_graphic_draw_string(o_graphic_client client,
                      o_pixmap *dst_pix, o_graphic_context gc,
                      char *str8, u_int16 *str16, size_t len,
                      int x, int y,
                      Rect *clipping_rect);

extern void
o_graphic_get_bounds_string(o_graphic_client client, o_graphic_context gc,
                            Rect *bounds,
                            char *str8, u_int16 *str16, size_t len);

extern void
o_graphic_draw_line(o_graphic_client client,
                    o_pixmap *dst_pix, o_graphic_context gc,
                    int x, int y,
                    int dx, int dy,
                    Rect *clipping_rect);

extern void
o_graphic_draw_rectangle(o_graphic_client client,
                         o_pixmap *dst_pix, o_graphic_context gc,
                         int x, int y,
                         int w, int h,
                         Rect *clipping_rect);

extern void
o_graphic_draw_round_rectangle(o_graphic_client client,
                               o_pixmap *dst_pix, o_graphic_context gc,
                               int x, int y,
                               int w, int h,
                               int round_width, int round_height,
                               Rect *clipping_rect);

extern void
o_graphic_draw_ellipse(o_graphic_client client,
                       o_pixmap *dst_pix, o_graphic_context gc,
                       int x, int y,
                       int w, int h,
                       Rect *clipping_rect);

extern void
o_graphic_draw_poly(o_graphic_client client,
                    o_pixmap *dst_pix, o_graphic_context gc,
                    o_polygon_list p,
                    int x, int y,
                    Rect *clipping_rect);

extern void
o_graphic_draw_pixmap(o_graphic_client client,
                      o_pixmap *dst_pix, o_graphic_context gc,
                      o_pixmap *src_pix,
                      int x, int y,
                      Rect *clipping_rect);


extern bool
o_graphic_palette_set(o_color_model model, color_def * palette, u_int8 first, int count);
extern	bool
o_graphic_palette_get(o_color_model model, color_def *  palette, u_int8 first, int count);


/* graphic context */

extern	o_graphic_context     o_graphic_context_new(o_graphic_client client);
extern	void	              o_graphic_context_delete(o_graphic_client gr_client,o_graphic_context gc);
extern	void	              o_graphic_context_set_pen_color(o_graphic_context gc,o_color color);
extern	void	              o_graphic_context_set_pen_height(o_graphic_context gc,u_int8 height);
extern	void	              o_graphic_context_set_pen_width(o_graphic_context gc,u_int8 width);
extern	void	              o_graphic_context_set_pen_mode(o_graphic_context gc,o_pen_mode mode);
extern	void	              o_graphic_context_set_pen_size(o_graphic_context gc,u_int8 width, u_int8 height);
extern	void                  o_graphic_context_set_font(o_graphic_context gc,o_font *font );
extern	void                  o_graphic_context_set_font_size(o_graphic_context gc,int size );
extern	void	              o_graphic_context_set_font_spacing(o_graphic_context gc,int spacing );
extern	void	              o_graphic_context_set_font_from_resource(o_graphic_context gc,short font_res_id );
extern	void	              o_graphic_context_set_font_mapping_table(o_graphic_context gc, o_font_mapping_table *table);
extern	void	              o_graphic_context_set_fill_color(o_graphic_context gc,o_color color);
extern	void	              o_graphic_context_set_fill_mode(o_graphic_context gc,o_fill_mode fillmode);
extern	void	              o_graphic_context_set_fill_pattern(o_graphic_context gc,const o_pixmap *pattern);
extern	void	              o_graphic_context_set_pixmap_mode(o_graphic_context gc, o_pixmap_mode pixmap_mode);
extern	void	              o_graphic_context_set_replace_table(o_graphic_context gc,o_fill_replace_table *table);
extern	void	              o_graphic_context_set_font_mapping_table(o_graphic_context gc, o_font_mapping_table *table);
extern	o_color	              o_graphic_context_get_pen_color(o_graphic_context gc);
extern	u_int8	              o_graphic_context_get_pen_height(o_graphic_context gc);
extern	u_int8	              o_graphic_context_get_pen_width(o_graphic_context gc);
extern	o_pen_mode	          o_graphic_context_get_pen_mode(o_graphic_context gc);
extern	o_font *	          o_graphic_context_get_font(o_graphic_context gc );
extern	int	                  o_graphic_context_get_font_size(o_graphic_context gc );
extern	int	                  o_graphic_context_get_font_spacing(o_graphic_context gc );
extern  o_color	              o_graphic_context_get_fill_color(o_graphic_context gc);
extern	o_fill_mode	          o_graphic_context_get_fill_mode(o_graphic_context gc);
extern	o_pixmap *	          o_graphic_context_get_fill_pattern(o_graphic_context gc);
extern	o_pixmap_mode	      o_graphic_context_get_pixmap_mode(o_graphic_context gc);
extern	o_fill_replace_table*  o_graphic_context_get_replace_table(o_graphic_context gc);
extern	o_font_mapping_table*  o_graphic_context_get_font_mapping_table(o_graphic_context gc);
extern  o_fill_replace_table*  o_graphic_fill_replace_table_new(o_graphic_client client,size_t n, const o_replace_mapping * list);
extern  void                  o_graphic_fill_replace_table_delete(o_graphic_client client,o_fill_replace_table *table);
extern  void	              o_graphic_fill_replace_table_set(o_fill_replace_table *table, size_t n, const o_replace_mapping * list);
o_color	                      o_graphic_fill_replace_table_get(o_fill_replace_table *table, o_color from);
extern  o_font_mapping_table* o_graphic_font_mapping_table_new(o_graphic_client client,
                                                               size_t n,
                                                               const o_color *list);
extern  void                  o_graphic_font_mapping_table_set(o_font_mapping_table *table,
                                                               size_t n,
                                                               const o_color *list);
extern  void                  o_graphic_font_mapping_table_delete(o_graphic_client client,
                                                                  o_font_mapping_table* table);

/* pixmap */
void o_graphic_pixmap_delete(o_graphic_client client, o_pixmap *pixmap, bool delete_data);
void o_graphic_pixmap_get_bounds(o_pixmap *pixmap, Rect *rect);
int o_graphic_pixmap_get_bpl(o_pixmap *pixmap);
void* o_graphic_pixmap_get_data(o_pixmap *pixmap);
o_pixel_format o_graphic_pixmap_get_pixel_format(o_pixmap *pixmap);
o_pixmap* o_graphic_pixmap_new(o_graphic_client client,
                               int width, int height,
                               o_pixel_format pixel_format,
                               int bytes_per_line,
                               void *data);

/* misc defines */
#define	O_GRAPHIC_BAD_REF	0
#define	O_GRAPHIC_OCODE_APPLICATION_RANK	0

/* display configuration */
extern bool
o_graphic_display_set_mode(o_graphic_client client, u_int16 mode);
extern u_int16
o_graphic_display_get_mode(o_graphic_client client);
extern bool
o_graphic_display_get_mode_info (u_int16 mode, display_mode* mode_info);


/* prototype for font query API */

extern int   o_font_get_num(o_font_query *query);

extern int   o_font_get(o_font_query *query, int index);

extern bool  o_font_get_info(unsigned short font_res_id, 
                            o_font_info_desc *font_info);

extern int   o_font_is_char_exist(unsigned short font_res_id, int char_code);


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
#define OPTV_PVR_CODE              0x0605
#define OPTV_BROWSER_CODE          0x0606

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

typedef enum
{
	KB_ALL            = -1,	/* only for kb_device_set_filter */
	KB_FAKE           = 0,
	KB_FRONT_PANEL    = 1,
	KB_REMOTE_CONTROL = 2,
	KB_REMOTE_CONTROL_1 = 3,
	KB_REMOTE_CONTROL_2 = 4,
	KB_REMOTE_CONTROL_3 = 5,
	
	KB_REMOTE         = 8,

	KB_REMOTE_CONTROL_EXT   = 10,
	KB_REMOTE_CONTROL_EXT_1 = 11,
	KB_REMOTE_CONTROL_EXT_2 = 12,
	KB_REMOTE_CONTROL_EXT_3 = 13
} kb_device_enum;

#define KB_REMOTE_KEYBOARD KB_REMOTE_CONTROL_3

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


/* extern int popup_begin(void);   unused?
   extern void popup_end(void);    unused?    */
extern o_pop_up_attr popup_pending_attrs_get( void );
extern bool o_app_pop_up(charF name, o_pop_up_attr att, int argc, char **argv);
extern bool o_application_run(charF name, int argc, char **argv);
extern bool o_application_run_because(charF name, int argc, char **argv, int why);
extern bool o_app_is_pop_up( void );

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

typedef struct {
	int (*popup_phone_authorization)(charF phonename);
	int (*popup_file_authorization)(charF filename, int status);
	int (*popup_sign)(sign_popup_parametersP parameters);
	void (*popup_who)(o_whoF, o_who_status);
} popup_ftable;

extern void popup_register(const popup_ftable * table);

typedef void (*popup_async_func)(void);
extern void popup_async(popup_async_func);


/* Moved to appmanx.h 
#define APP_NOT_FOUND (-4)
#define IN_FLASH_APP (-5)
*/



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
#define SVL_CREATE					0x00000400	/* creating a service list */
#define SVL_USE						0x00000800	/* using a service list */

#define	SIGNATURE_GRANTED			0x00001000		/* user signature */
#define	USER_AUTHORIZATION			0x00002000		/* user authorization */
#define	DEBUG_AUTHORIZATION			0x00004000		/* user debug */
#define DEFAULT_SETTING				0x00008000		/* change default settings */

#define DONT_CLEAN_APPLICATION_MEMORY_ON_EXIT	0x00010000 /* application doesn't care about its memory not being cleaned */
#define DONT_CLEAN_OSD_MEMORY_ON_EXIT			0x00020000 /* application doesn't care about its OSD memory being cleaned */
#define EVENT_BROKER_RANKING		0x00100000 	/* change event booked  ranks   */

/* Authorization attributes */
/* PR:2004813  ffr  10-05-99  Move EITS authorization flags to securityx.h */
#define EITS_CHANGE_CACHE_WND    0x00040000 /* EIT-Schedule allow cache window modifications */
#define EITS_RELEASE_CACHE_MEM   0x00080000 /* EIT-Schedule release cache memory if required */

#define	MANUFACTURER_RESERVED		0x0f000000		/* manufacturer reserved */
#define	NETWORK_RESERVED			0xf0000000		/* network reserved */

#define	NO_FILE_LIMITS				0xffffffff

extern	bool	security_does_user_authorize_that_phone( charF phone_number );



typedef u_int32 section_id;

typedef struct _section_header {
	section_id	big_endian_id;					/* id of the section */
	u_int32		big_endian_size;	/* size of the section including section header */
} section_header;

farptr_define(section_header)





extern O_STACK_INT O_dummy_fct_exit(void);
extern O_STACK_INT O_dummy_fct_exit_super(void);

/* If you change the prototype for this function. Make sure you change
the function prototype in src/interp/dumfct.c */
void interpretor2_exit(void);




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
	extern O_STACK_INT _name(void);				\
	 static  const function_descriptor _name##_desc =	\
		{ _name						\
		, _return_type _params				\
		};

#define FUNCTION_EXIT_DESCRIPTOR_MAKE(_return_type, _name, _params)	\
	static  const function_descriptor _name##_desc =       		\
		{ O_dummy_fct_exit 					\
		, _return_type _params		     			\
		};

#define FUNCTION_EXITS_DESCRIPTOR_MAKE(_return_type, _name, _params)    \
        static  const function_descriptor _name##_desc =                \
                { O_dummy_fct_exit_super                                \
                , _return_type _params                                  \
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
#define FUNCTION_EXIT_DESCRIPTOR_MAKE(_return_type, _name, _params)	\
        EXTERN_IN_BANK(O_dummy_fct_exit);                               \
        static  const function_descriptor _name##_desc =       		\
		{ O_dummy_fct_exit 					\
		, _return_type _params                                  \
                , BANK_OF(O_dummy_fct_exit)                             \
		};

#define FUNCTION_EXITS_DESCRIPTOR_MAKE(_return_type, _name, _params)    \
        EXTERN_IN_BANK(O_dummy_fct_exit_super);                         \
        static  const function_descriptor _name##_desc =                \
                { O_dummy_fct_exit_super                                \
                , _return_type _params                                  \
                , BANK_OF(O_dummy_fct_exit_super)                       \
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

/*---------------------------------------------------------------------------
  REPLACEMENT LIST STRUCTURE TO BE USED WITH MEOR MODULES
 ---------------------------------------------------------------------------*/
typedef struct table_fct_replacement_list_tag {
        unsigned int table_number;
        unsigned int first_func_offset;
        unsigned int num_descs;
        function_descriptor **descr_addr;
} table_fct_replacement_list;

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


				/* module download service definitions */

#define	MODULE_DIRECTORY_ID				0

/*

MODULE download service behavior :

1. allocate and add a download property to the program.
2. create a socket and accept on the well known MODULE_CONTROL_PORT number.
3. get ready to send track tag, and after connection, wait until the server
	returns a directory size.

4. allocate inside the system heap that size and request a download (see
	point 6 below).

5. check directory validity and returns to the originator
	DOWNLOAD_SVC_READY, or DOWNLOAD_SVC_DOWN depending on the result.

6. then, as long as the service is still running, each time a module
	is requested, allocate a new structure to hold the pending request,
	create and connect a new socket to MODULE_DATA_PORT, then send on
	the common control socket the request with the new socket local port.
	When the module has been entirely loaded, close the data socket and
	free the pending request.

7. when someone cancels a request, if the download was not completed at
	this moment, the data socket is closed and the memory freed. If the
	module was already loaded but still in postprocessing, the memory is
	not freed, but instead a new state is entered for that request
	(LINGERING). At the end of postprocessing, then the request memory
	is eventually freed.

8. if the download service owner requests to close the service, all
	the pending requests are cancelled (see above 7.) and a shutdown
	message sent to the requests owner, then the download property is 
	removed from the program.

9. if at any time the program gets disconnected or the original stream id
	obsolete, then the service is automatically closed and a service
	shutdown message is sent also to the original service initiater.

10. If the current application is no longer available for some reason,
	all data sockets corresponding to pending requests are closed and a
	condition MODULE_SVC_CLOSED is returned on the control socket.

MODULE service open request format :

MODULE_OPEN_SRQ		(4) track tag.
MODULE_SVC_START	(4) actual or estimated length.

MODULE download requests format :

MODULE_READ_SRQ		(2) data port, (2) data id, (4) version, (4) length.
MODULE_SVC_READ		(2) data id, (4) actual version, (4) actual length.

MODULE_SVC_OBSOLETE	(2) data id, (4) actual version.
MODULE_SVC_CLOSED	(0)

*/

#define	MODULE_OPEN_SRQ					0x02
#define	MODULE_OPEN_SRQ_LEN				5

#define	MODULE_SVC_START				0x82
#define	MODULE_SVC_START_LEN			5

#define	MODULE_SVC_ABORT				0x83
#define	MODULE_SVC_ABORT_LEN			1

#define	MODULE_READ_SRQ					0x06
#define	MODULE_READ_SRQ_LEN				13

#define	MODULE_SVC_READ					0x86
#define	MODULE_SVC_READ_LEN				11

#define	MODULE_SVC_OBSOLETE				0x88
#define	MODULE_SVC_OBSOLETE_LEN			7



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

/* Used by popup (formerly in popupx.h) */
#define APP_NOT_FOUND                        (-4)
#define IN_FLASH_APP                         (-5)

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
#define O_DVBST				'B'
#define	O_NULL				' '

/*
	BEWARE !

	tracks are now identified by tags coded on 4 bytes and corresponding
	to whatever the stream checking function has returned. This is mainly
	intended for language descriptors according to the ISO format.

	Note that for compatibility we have kept tag 0 as default track, and tag
	0xffffffff is considered as illegal (and can be used with station_status).
*/


#define DEFAULT_TRACK		0x00000000
#define ILLEGAL_TAG			0xffffffff


#define TAG_2_BYTE(_idx, _tag)	((unsigned char)(_tag >> (32 - (_idx * 8))))

#define TAG_2_1ST_BYTE(_tag)	(TAG_2_BYTE(1, _tag))
#define TAG_2_2ND_BYTE(_tag)	(TAG_2_BYTE(2, _tag))
#define TAG_2_3RD_BYTE(_tag)	(TAG_2_BYTE(3, _tag))
#define TAG_2_4TH_BYTE(_tag)	(TAG_2_BYTE(4, _tag))

#define	MAX_CTL_LIST_LEN		512

#define	OPTV_STATION_CONTROL	18
#define	OPTV_STATION_STATUS		19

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
*/

#define	message_control_type		info.c[0]
#define	message_control_cond		info.c[1]

#define	message_control_handle		info.s[1]
#define	message_control_track		info.l[1]
#define message_control_reason		info.l[1]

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

/*
#define	APPLICATION_REQUEST 5 
#define	EVBRK_REQUEST		6

Networks are also authorized to use the values from 1024-2047 for
network specific quit reasons
*/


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
extern int		app_post_message_notify( const optv_message *msg, 
										message_hook_fct action );
/*mhib*/
extern int		ctl_post_message_retry( const optv_message *msg );
extern int		app_post_message_retry( const optv_message *msg );
extern int		app_post_message_notify_retry( const optv_message *msg, 
										message_hook_fct action );
extern int		ctl_post_message_abort( const optv_message *msg );
extern int		app_post_message_abort( const optv_message *msg );
extern int		app_post_message_notify_abort( const optv_message *msg, 
										message_hook_fct action );
/*mhie*/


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

/*----------------------------------------------------------------------+
|    o_get_external_app_ids: this fcn retrieves prod_id and app_id of
|		the dir module most recently received in stream. Best place to call
|		is in am_ready_notify to identity ext app's ID's right before launch.
+-----------------------------------------------------------------------+
|    INPUT: my_prod_id: to be filled with prod_id
|    		my_app_id: to be filled with app_id
+----------------------------------------------------------------------*/
extern void o_get_external_app_ids(u_int32 *my_prod_id, u_int32 *my_app_id);
/*mhib*/
extern bool o_am_I_in_intp_thread(void);
/*mhie*/

/* PR 2006614 */
extern bool	app_change_focus( bool on_off ) ;

/* PR 2010796 */
int app_get_stop_reason(void);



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

typedef	struct
{
	ot_uid			owner_id, group_id;

	date_t			creation_date, last_modified;
	date_t			expiration_date;

	ot_mode			permissions;

} ot_file_attr;

/*
 *	permissions field.
 */
#define	PERMISSION_MASK		0x0fff
#define	DIRECTORY_FLAG		0x8000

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
	DISK_STORAGE_TYPE
} ;

enum file_allocation_mode
{
	VARIABLE_LENGTH = 0, FIXED_LENGTH
} ;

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
	size_t 		(*file_sys_info)( ot_fnode file, enum file_sys_info code,
									size_t length, void *buffer );
	void		*private_data;

	ot_fnode	(*directory_get_parent)( ot_fnode dir_node );
	size_t		(*directory_get_size)( ot_fnode dir_node );

	ssize_t		(*directory_alloc_entry)(ot_fnode dir_node);
	size_t		(*directory_free_entry)(ot_fnode dir_node, size_t entry_number);

	ot_fnode	(*directory_read_entry)( ot_fnode dir_node, size_t entry_number,
                                                 charF name );
	int             (*directory_write_entry)(ot_fnode dir_node, size_t entry_number,
                                                 charF name, ot_fnode file_node );

	ot_fnode 	(*file_alloc_attr)( ot_fnode relative );
	void		(*file_free_attr)( ot_fnode file_node );

	int             (*file_read_attr)( ot_fnode file_node, ot_file_attr *attr );
	int		(*file_write_attr)( ot_fnode file_node, ot_file_attr *attr );

	size_t		(*file_get_data_length)( ot_fnode address );
	size_t		(*file_set_data_length)( ot_fnode address, size_t length );

	size_t 		(*file_read_data)( ot_fnode address, size_t offset,
                                           size_t length, voidF buffer );
	size_t 		(*file_write_data)( ot_fnode address, size_t offset,
                                            size_t length, voidF buffer );

	int		(*file_sys_garbage_collect)( void *private_data, int level );
    
	ot_fnode	mount_point;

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

extern int		o_fh_truncate( ot_fh fildes, size_t length );
extern int		o_fh_chmod( ot_fh fildes, ot_mode mode );
extern int		o_fh_chlife( ot_fh fildes, date_t expiration );
extern ssize_t	o_fh_get_length( ot_fh fildes );
extern ot_off	o_fh_seek( ot_fh fildes, ot_off offset, int whence);
extern ot_off	o_fh_tell( ot_fh fildes );
extern int		o_fh_is_eof( ot_fh fildes );
extern ot_off	o_fh_pattern_search( ot_fh fildes, const voidF data, size_t len );
extern ssize_t	o_fh_read( ot_fh fildes, voidF buf, size_t nbytes );
extern ssize_t	o_fh_write( ot_fh fildes, voidF buf, size_t nbytes );
extern int		o_fh_close( ot_fh fildes );

extern ot_fnode o_directory_read_entry (ot_fnode dir_node, size_t entry_number, charF name);
extern size_t o_file_sys_reclaim(const char *path, size_t min_size, date_t max_date);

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

#define		FILE_GET_LENGTH( _fn )											\
	File_systems[ FSYS(_fn) ].file_get_data_length( _fn )

#define		FILE_READ_DATA( _fn, _of, _sz, _bf )							\
	File_systems[ FSYS(_fn) ].file_read_data( _fn, _of, _sz, _bf )

#define		FILE_WRITE_DATA( _fn, _of, _sz, _bf )							\
	File_systems[ FSYS(_fn) ].file_write_data( _fn, _of, _sz, _bf )

#define		FILE_SYS_CLEAN( _fs, _lv )											\
	File_systems[ _fs ].file_sys_garbage_collect( File_systems[ _fs ].private_data, _lv )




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

/*
 *
 * Function to register gdbo raw port number and baudrate.
 *
 *    normally baudrate for gdbo is 38400.
 *
 */
int register_gdbo_raw (int port, unsigned int baudrate);
int unregister_gdbo_raw( void );

/*
 *
 * Function to register putchar raw port number and baudrate.
 *
 *    normally baudrate is 19200.
 *
 */
int	register_putchar (int port, unsigned int baudrate );
int unregister_putchar( void );



/* ---------------------------------------------------------------------------
	The following enum gives the logical device identifier.
---------------------------------------------------------------------------- */

typedef enum {
XYMAN_FAKE=0,
XYMAN_FRONT_PANEL=1,
XYMAN_REMOTE_CONTROL=2,
XYMAN_REMOTE=8
}  xyman_device_enum;

/* ---------------------------------------------------------------------------
	There could be no device, a relative or an absolute device
---------------------------------------------------------------------------- */

typedef enum {
NO_DEVICE,
ABS_DEVICE,
REL_DEVICE
}  server_type_enum;

/* ---------------------------------------------------------------------------
	Drivers initialization should register themselves to the xy manager
---------------------------------------------------------------------------- */

typedef struct 
{
server_type_enum server_type;
char *server_subtype;
} _xyman_device_status;

extern void xyman_device_register(int device, _xyman_device_status * ds);
extern void xyman_device_unregister(int device);
extern int xyman_set_server_type(xyman_device_enum device, server_type_enum srv_type);
extern int xyman_set_server_subtype(xyman_device_enum device, char * srv_subtype);

#define MAXIMUM_NUMBER_OF_XYMAN_DEVICES (16)
#define SUBTYPE_MAX_LEN 20   /*including '\0'*/



/* ---------------------------------------------------------------------------
	Drivers should call the following functions
	as xy or button events occur.
---------------------------------------------------------------------------- */

extern void xyman_send_abs_move_msg (xyman_device_enum device,coordinate x, coordinate y);
extern void xyman_send_rel_move_msg (xyman_device_enum device,int16 dx, int16 dy);
extern void xyman_send_button_abs_xy_msg (xyman_device_enum device, unsigned long button_info, coordinate x, coordinate y);
extern void xyman_send_button_rel_xy_msg (xyman_device_enum device, unsigned long button_info, int16 dx, int16 dy);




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

farptr_define(o_tm)

typedef void (*o_time_new_time_notify_fct)(int32 offset);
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

extern size_t o_tm_to_string(o_tm* tp, char* s, size_t smax, char* fmt);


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

/* 
 *  Part 2.3. exported to box init routine: 
 */

extern int  o_vprintf (const char *format, va_list va_param);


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

#define DVBST_DATA_PORT                         360
#define DVBST_CONTROL_PORT                      361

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

#define CSTACK_T \
	cstack_assoc_t			*assoc;\
	cstack_task_t			*task;\
	void					*xtra;\
	bool					msg_queue_locked; \
	addr_cond_t	(*trnsprt_addr_compare)( tr_address_t *newaddr,			\
									tr_address_t *existing );			\
	void	( *trnsprt_connect)(tr_address_t *address);					\
	void	( *trnsprt_disconnect)(tr_address_t *address);				\
	void 	( *trnsprt_add)( cstack_t *me, socket_t * socket,			\
													connect_t active);	\
	void	( *trnsprt_remove)( cstack_t *me, socket_t * socket );		\
	bool	( *trnsprt_activate)( cstack_t *me, socket_t * socket, bool flush);\
	bool	( *trnsprt_control)( tr_address_t *address, voidF data);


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
bool cstack_call(cstack_t *cstack, cstack_fct_t fct, void * data, size_t len);
/*mhib*/
void cstack_notify_retry( notify_type_t ctype, notify_cond_t cond,
					tr_address_t *address);

void cstack_notify_abort( notify_type_t ctype, notify_cond_t cond,
					tr_address_t *address);

bool cstack_call_abort(cstack_t *cstack, cstack_fct_t fct, void * data, size_t len);

bool cstack_call_retry(cstack_t *cstack, cstack_fct_t fct, void * data, size_t len);
/*mhie*/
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
#define OTV_RAW_NAME "otvrawstkmodem"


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



			/* broadcast network structure */

/* jin: DVBST_T and MAX_T added */
typedef enum
{
	UNDEF_T = 0, VIDEO_T, AUDIO_T, SUBTITLE_T, TELETEXT_T, MODULE_T, PURE_DATA_T, DVBST_T, MAX_T
} o_stream_t;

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
	int				(*get_stream_mode)( o_stream_t type, int id );

} broadcast_medium_t;

typedef struct _filter_request
{
	voidF					module_ptr;
	u_int32					module_size;
	u_int32					version_id;
	u_int16					module_id;
	u_int16					obsolete;
	u_int8					*loaded_area_beg,
							*loaded_area_end;

} filter_request;

#define ANY_VERSION_ID		0xffffffff

typedef struct _filter_buffer
{
	voidF					buffer_ptr;
	u_int32					buffer_size;

} filter_buffer;

typedef enum
{
	TRANSMISSION_OVERFLOW = 1, VERSION_OBSOLETE,
	NEW_DATA_STREAM, LAST_TRANSMISSION_UNIT,

	ACCESS_ERROR, ACCESS_SUSPENDED, ACCESS_GRANTED,
	TRANSPORT_DOWN

} bc_link_cond_t;

			/* broadcast cstack init */

cstack_t *	brdcast_init( medium_id_t brdlink, int bc_priority,
								size_t stack_size, size_t queue_size );

	/* notify function called back on link conditions */

extern void	bc_link_notify( bc_link_cond_t condition,
							o_stream_t type, void *fr );



/**
 *  01/17/2001 - LC
 *  data structures for o_station_query
 */

typedef enum
{
  O_CURRENT_PROGRAM_STATUS	= 0x00,
  O_CURRENT_STREAM_STATUS	= 0x01
} o_station_request;

/* defines values for when all tracks have been added or removed */
#define ALL_TRACKS_ADDED	0
#define ALL_TRACKS_REMOVED	1

#define MAX_NFY_QUEUE_SIZE	16

/**
 *  01/17/2001 - LC
 *  data structures for o_station_query
 */

/**
 *  current these are the same as osc_stream_states, but we want a duplicate so that these values are decoupled from each other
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

/**
 *  current these are the same as program_states, but we want a duplicate so that these values are decoupled from each other
 */

typedef enum
{
  CON_DISCONNECTED,
  CON_CONNECTING,
  CON_CONNECTED,
  CON_DISCONNECTING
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

extern int o_station_query (o_station_request req, void* data);


int data_decompress_no_check(voidF decompression_output_buffer, 
                    voidF compressed_data_ptr);



#define	MAX_FILE_NAME			15

#define IGNORE_APPLICATION		0	/* ignore this application, donot acquire remaining modules. */
#define	EXECUTE_APPLICATION		1	/* acquire remaining modules and execute this application. */
#define	STORE_APPLICATION		2	/* acquire remaining modules and store this application in flash. */

/*
 *	Only applications with version number greater than this
 *	are stored in the flash.
 */
#define MIN_STORAGE_VERSION		0x7FFF

/*
 *	The flash memory driver has to implement functions to read, write and erase flash.
 *	
 *	FIXME - these are used in flash memory file system also. 
 */
typedef size_t (*write_flash_func) (u_int8 *addr, size_t nbytes, voidF buffer);
typedef int (*erase_flash_func) (u_int8 *addr, size_t nbytes);

/*
 *	OpenTV application storage library functions exported.
 */	
extern int appstore_verify_application (program_h program);
extern int appstore_write_application (program_h program);
extern voidF setup_application_in_flash (charF        appl_name, 
					 secure_attb *appl_attrb); 
extern opentv_pid_t kb_inquire_user_focus_owner( void ) ;
extern voidF        get_app_in_flash( int token, secure_attb *sec_att) ;
extern u_int32      get_mod_flags( void) ;
extern bool         flash_app_is_runmini( void) ;

extern voidF locate_module_in_flash (charF appl_name, charF mod_name);

extern int appstore_init (u_int8 *start_addr, u_int32 max_app_size, write_flash_func write_flash, 
						  erase_flash_func erase_flash);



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


#include <stddef.h>

/*
					MPEG2 Private Section Definition
*/

#define	TABLE_ID_OFFSET					0
#define	TABLE_ID_SIZE					1

#define	SECTION_LENGTH_OFFSET			(TABLE_ID_OFFSET + TABLE_ID_SIZE)
#define	SECTION_LENGTH_SIZE				2

#define	TABLE_ID_EXTENSION_OFFSET		(SECTION_LENGTH_OFFSET + \
											SECTION_LENGTH_SIZE)
#define	TABLE_ID_EXTENSION_SIZE			2

#define	VERSION_NUMBER_OFFSET			( TABLE_ID_EXTENSION_OFFSET + \
											TABLE_ID_EXTENSION_SIZE )
#define	VERSION_NUMBER_SIZE				1

#define	SECTION_NUMBER_OFFSET			( VERSION_NUMBER_OFFSET + \
											VERSION_NUMBER_SIZE )
#define	SECTION_NUMBER_SIZE				1

#define	LAST_SECTION_OFFSET				( SECTION_NUMBER_OFFSET + \
											SECTION_NUMBER_SIZE )
#define	LAST_SECTION_SIZE				1

#define	FIRST_WORD_PAYLOAD_OFFSET		( LAST_SECTION_OFFSET + \
											LAST_SECTION_SIZE )
#define	FIRST_WORD_PAYLOAD_SIZE			2

#define	SECOND_WORD_PAYLOAD_OFFSET		( FIRST_WORD_PAYLOAD_OFFSET + \
											FIRST_WORD_PAYLOAD_SIZE )
#define	SECOND_WORD_PAYLOAD_SIZE		2

typedef unsigned int o_channel;
#define	ILLEGAL_CHANNEL					((unsigned int)(-1))

typedef enum
{
	VIDEO_PES = 1,
	AUDIO_PES,
	SUBTITLE_PES,
	TELETEXT_PES,
	DVB_SUBTITLE_PES
} pes_t;

/* returns the channel id of demux channel dedicated to a given pes type */
extern o_channel demux_allocate_pes_channel( pes_t stype );

/*
					Section Filtering Capabilities
*/

#define	TABLE_ID_CAPABILITY				0
#define	TABLE_ID_EXTENSION_CAPABILITY	1
#define	VERSION_NUMBER_CAPABILITY		2
#define	FIRST_WORD_PAYLOAD_CAPABILITY	3
#define	SECOND_WORD_PAYLOAD_CAPABILITY	4

#define DESCRAMBLING_CAPABILITY			16	/* channel may be scrambled */
#define VIRTUAL_FILTERING_CAPABILITY	32	/* virtual filtering */
#define HIGH_BIT_RATE_CAPABILITY        64      /* filter must be able to handle high bit rates */

extern size_t demux_inquire_how_many_section_channels( int filtering_capability,
												size_t how_many_filters );

extern o_channel demux_allocate_section_channel( int filtering_capability,
										  size_t how_many_filters );

extern int demux_set_pes_channel_buffer( o_channel ch_id,
										voidF buffer, size_t size );

typedef struct _channel_capabilities
{
	unsigned int	buffering_type;
	size_t			buffer_size;
} channel_capabilities;

#define INTERNAL_ALLOCATION     1 /* 0 if external */
#define HARDWARE_TRANSFER       2 /* 0 if software */
#define FIXED_SIZE_BUFFERRING   4 /* 0 if not fixed size */
#define ALLOCATED_BUFFER        8 /* 0 if not already allocated */


extern int demux_inquire_channel_buffering_capability( o_channel chid,
												channel_capabilities *chcap );

extern int demux_allocate_channel_buffer( o_channel chid,
													size_t good_size );

#define	PES_OVERFLOW	TRANSMISSION_OVERFLOW
#define PES_SCRBLERR	ACCESS_ERROR
/* new pes packet notification */
#define PES_NEW_DATA	9

typedef void (*pes_notify_fct_t)( int condition, pes_t stype, o_channel ch_id );

extern int demux_register_pes_channel_notification( o_channel ch_id,
											pes_notify_fct_t pes_notify );

struct bit33_pts_t {
  u_int32 pts_1msb;   /*equals TTX_NO_PTS if no pts*/
  u_int32 pts_32lsb;
} ;

typedef struct bit33_pts_t pts_t;

/* PTS notification function */
typedef void (*pts_notify_fct_t)(pts_t cur_pts, pts_t reg_pts);

extern int demux_register_pts_notification(o_channel ch_id, pts_t pts, pts_notify_fct_t pts_notify);

typedef struct _channel_notify_t
{
	o_channel	chid;
	bool		check_CRC;
	char 		*write_ptr;
	size_t		skip, length;
	void		* tag;
} channel_notify_t;

typedef u_int8 mpeg_section_header;

#define SECTION_AVAILABLE		0
#define	SECTION_ERROR			1
#define	SECTION_CRC_CHECKED		2

typedef bool (*header_notify_fct_t)( mpeg_section_header *header,
								channel_notify_t    *notify_data );

typedef void (*section_notify_fct_t)( int condition,
								u_int8 *buffer, size_t length,
								void *tag );

extern int demux_register_section_channel_notifications( o_channel chid,
									size_t header_notify_size,
									header_notify_fct_t	header_notify,
									section_notify_fct_t	section_notify );

extern int demux_buffers_inquire ( o_channel chid, 
							  u_int8 ** beg, u_int8 ** end );

extern void demux_section_unlock( o_channel chid,
								 u_int8 * buffer, size_t length );

typedef unsigned int o_filter;
#define	ILLEGAL_FILTER					((unsigned int)(-1))

extern o_filter demux_allocate_section_filter( o_channel chid,
												size_t actual_size );

extern void demux_free_section_filter( o_channel chid, o_filter fid );

#define DEMUX_FILTER_FIELD_IGNORE    0
#define DEMUX_FILTER_FIELD_TO_MATCH  1

extern int demux_set_section_filter( o_channel chid, o_filter fid,
										u_int8 *filter, u_int8 *mask);

#define	NULL_PACKET_PID			0x1fff

extern void demux_set_channel_pid ( o_channel chid, u_int16 pid);

/* set PCR PID - may be one of the video/audio pes or yet another one */
extern bool demux_set_pcr_pid( u_int16 pid );

#define	DEMUX_DISABLE	0
#define	DEMUX_ENABLE	1

extern int demux_control_section_filter( o_channel chid, o_filter fid,
										unsigned int enable_disable );

#define	DEMUX_RESET		2

extern int  demux_control_channel( o_channel chid,
										unsigned int enable_disable_reset );

extern int demux_get_pes_channel_write_pointer(o_channel chid, u_int8** write_ptr);
extern int demux_get_pes_channel_write_pointer_ext(o_channel chid, u_int8** write_ptr, u_int8** wrap_ptr);

extern int demux_seek_pes_buffer(o_channel chid, int offset, int whence);

extern int demux_read_pes_buffer(o_channel chid, size_t size, u_int8* buffer);

typedef struct {
  u_int32 pcr_base_1msb;
  u_int32 pcr_base_32lsb;
  u_int32 pcr_extension_9b;
} pcr_t;

extern int demux_get_current_pcr(pcr_t* cur_pcr);

typedef struct{
	char	country_3166_A2[2];
	char	country_3166_A3[3];
	char	language_639_1[2];
	char	language_639_2_T[3];
	char	language_639_2_B[3];
	unsigned char	region;
}o_locale_code;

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

#define COUNTRY_AU		036		/* Australia */
#define COUNTRY_NZ		554		/* New Zealand */


/*	ISO-3166 Alphabetic Country Codes */

#define CHINA_3166_A3					"CHN"
#define DENMARK_3166_A3				"DNK"
#define FRANCE_3166_A3					"FRA"
#define GERMANY_3166_A3				"DEU"
#define ISRAEL_3166_A3					"ISR"
#define ITALY_3166_A3					"ITA"
#define JAPAN_3166_A3					"JPN"
#define KOREA_3166_A3					"KOR"
#define NETHERLANDS_3166_A3			"NLD"
#define NORWAY_3166_A3					"NOR"
#define PORTUGAL_3166_A3				"PRT"
#define SPAIN_3166_A3					"ESP"
#define SWEDEN_3166_A3					"SWE"
#define TAIWAN_3166_A3					"TWN"
#define UNITED_ARAB_EMIRATES_3166_A3	"ARE"
#define UNITED_KINGDOM_3166_A3			"GBR"
#define UNITED_STATES_3166_A3			"USA"

#define AUSTRALIA_3166_A3			"AUS"
#define NEW_ZEALAND_3166_A3			"NZL"

#define CHINA_3166_A2		"CN"
#define DENMARK_3166_A2		"DK"
#define FRANCE_3166_A2		"FR"
#define GERMANY_3166_A2		"DE"
#define ISRAEL_3166_A2		"IL"
#define ITALY_3166_A2		"IT"
#define JAPAN_3166_A2		"JP"
#define KOREA_3166_A2		"KR"
#define NETHERLANDS_3166_A2			"NL"
#define NORWAY_3166_A2				"NO"
#define PORTUGAL_3166_A2			"PT"
#define SPAIN_3166_A2				"ES"
#define SWEDEN_3166_A2				"SE"
#define TAIWAN_3166_A2				"TW"
#define UNITED_ARAB_EMIRATES_3166_A2		"AE"
#define UNITED_KINGDOM_3166_A2		"GB"
#define UNITED_STATES_3166_A2		"US"

#define AUSTRALIA_3166_A2			"AU"
#define NEW_ZEALAND_3166_A2			"NZ"


/*	ISO-639 ISO-3166 local Codes */
#define	LANG_CHINESE_1			"zh"
#define	LANG_CHINESE_2_T		"chi"
#define	LANG_CHINESE_2_B		"zho"

#define	LANG_DANISH_1		"da"
#define	LANG_DANISH_2_T		"dan"
#define	LANG_DANISH_2_B		"dan"

#define	LANG_DUTCH_1			"nl"
#define	LANG_DUTCH_2_T			"dut"
#define	LANG_DUTCH_2_B			"nla"

#define	LANG_ENGLISH_1		"en"
#define	LANG_ENGLISH_2_T	"eng"
#define	LANG_ENGLISH_2_B	"eng"

#define	LANG_FRENCH_1		"fr"
#define	LANG_FRENCH_2_T		"fra"
#define	LANG_FRENCH_2_B		"fre"

#define	LANG_GERMAN_1		"de"
#define	LANG_GERMAN_2_T		"deu"
#define	LANG_GERMAN_2_B		"ger"

#define	LANG_ITALIAN_1			"it"
#define	LANG_ITALIAN_2_T		"ita"
#define	LANG_ITALIAN_2_B		"ita"

#define	LANG_JAPANESE_1			"ja"
#define	LANG_JAPANESE_2_T		"jpn"
#define	LANG_JAPANESE_2_B		"jpn"

#define	LANG_KOREAN_1			"ko"
#define	LANG_KOREAN_2_T			"kor"
#define	LANG_KOREAN_2_B			"kor"

#define	LANG_NORWEGIAN_1			"no"
#define	LANG_NORWEGIAN_2_T			"nor"
#define	LANG_NORWEGIAN_2_B			"nor"

#define	LANG_PORTUGUESE_1			"pt"
#define	LANG_PORTUGUESE_2_T			"por"
#define	LANG_PORTUGUESE_2_B			"por"

#define	LANG_SPANISH_1				"es"
#define	LANG_SPANISH_2_T			"esl"
#define	LANG_SPANISH_2_B			"spa"

#define	LANG_SWEDISH_1				"sv"
#define	LANG_SWEDISH_2_T			"sve"
#define	LANG_SWEDISH_2_B			"swe"




/* Function prototypes */

extern int o_get_locale (void);
extern int o_set_locale (int country_number);

extern o_encoding_scheme o_locale_get_encoding_scheme (void);
extern bool	o_locale_set_locale(char *locale_str);
extern void	o_locale_get_locale(o_locale_code * locale_codes);
extern void o_locale_information_updated(int country);
extern int  o_locale_get_max_locales(void);

typedef char	ISO3166_country_code_t[3];

#define	MAIN_LANGUAGE				0		
#define	SECONDARY_LANGUAGE			(1 << 0)
#define	MAIN_LANGUAGE_NOT_SUPORTED	(1 << 1)
/* locale returned in case of several languages
for the same country */
#define	MAIN_COUNTRY				0		
#define	SECONDARY_COUNTRY			(1 << 2)
#define	MAIN_COUNTRY_NOT_SUPORTED	(1 << 3)

#define O_LOCALE_8_BIT_ENCODING		(0x01)
#define O_LOCALE_16_BIT_ENCODING	(0x02)

#define	IS_MAIN_COUNTRY(__locale__)	(((__locale__)->code.flags&(SECONDARY_COUNTRY|MAIN_COUNTRY_NOT_SUPORTED)) == 0)
#define	IS_MAIN_LANGUAGE(__locale__)	(((__locale__)->code.flags&(SECONDARY_LANGUAGE|MAIN_LANGUAGE_NOT_SUPORTED)) == 0)


extern int o_ISO3166_country_number_from_code( ISO3166_country_code_t code );
extern int o_ISO3166_country_code_from_number( int number, ISO3166_country_code_t code);

struct _code {
	u_int16 country_number;						  /* ISO 3166 Country number */
	u_int16 encoding;						  /* encoding   */
	u_int8	flags;							/* MAIN_COUNTRY,MAIN_LANGUAGE ... */
	char    country_3166_A2[2];
	char    country_3166_A3[3];
	char    language_639_1[2];
	char    language_639_2_T[3];
	char    language_639_2_B[3];
	unsigned char    region;				 /* region code is not defined */
	unsigned char    not_used;						  

};

struct _date_str {
	char   *short_month[12];					  /* abbreviated month name */
	char   *long_month[12];						  /* full month name */

	char   *short_day[7];						  /* abbreviated weekday name */
	char   *long_day[7];						  /* full weekday name */

	char   *local_time_format;					  /* time representation */
	char   *local_date_format;					  /* date representation */
	char   *local_date_and_time_format;				  /* appropriate date and time representation */

	char   *AM_string;						  /* AM string (if applicable) */
	char   *PM_string;						  /* PM string (if applicable) */

};

struct _date_str16 {
	const	unsigned short  *short_month[12];				  /* abbreviated month name */
	const	unsigned short *long_month[12];				  /* full month name */

	const	unsigned short *short_day[7];					  /* abbreviated weekday name */
	const	unsigned short *long_day[7];					  /* full weekday name */

	char   *local_time_format;					  /* time representation ascii chars are converted in
									     Basic-Latin Block 0 for fullwidth latin use \\u e.g
									     time format 00:00:00
									     %H\\uff1a%M\\uff1a%S" is fullwidth 
									     "%H:%M:%S" is   Basic-Latin */
	char   *local_date_format;					  /* date representation */
	char   *local_date_and_time_format;				  /* appropriate date and time representation */

	const unsigned short *AM_string;					  /* AM string (if applicable) */
	const unsigned short *PM_string;					  /* PM string (if applicable) */

};

struct _number_str {
	char   *decimal_point;						  /* decimal point for non-monetary quantities */
	char   *thousands_sep;						  /* separator for non-monetary quantities */
	char   *grouping;						  /* sequence of : nb of digits that are grouped before the
									     next separator (right to left), or 0 => repeat some
									     grouping for the remainder, -1 => don't separate
									     groups anymore */
};

struct _number_str16 {
	const unsigned short *decimal_point;					  /* decimal point for non-monetary quantities */
	const unsigned short *thousands_sep;					  /* separator for non-monetary quantities */
	char   *grouping;						  /* sequence of : nb of digits that are grouped before the
									     next separator (right to left), or 0 => repeat some
									     grouping for the remainder, -1 => don't separate
									     groups anymore */
	const unsigned short digits[10];					  /* character code for digits */
};


struct _currency_str {
	char   *int_curr_symbol;					  /* ISO 4217 Currency Code USD, DEM, FRF, ... */
	char   *currency_symbol;					  /* monetary symbol $, DM, F, ... */

	char   *monetary_decimal_point;					  /* decimal point for monetary quantities */
	char   *monetary_thousands_sep;					  /* separator for monetary quantities */
	char   *monetary_grouping;					  /* grouping for monetary quantities. See above */

	char   *positive_sign;						  /* prefix for a positive monetary quantity */
	char   *negative_sign;						  /* prefix for a negative monetary quantity */

	char    int_frac_digits;					  /* for international monetary quantity */
	char    frac_digits;						  /* for  monetary quantity */
 /* for positive numbers : */
	char    p_cs_precedes;						  /* 1 if currency symbol precedes, 0 otherwise */
	char    p_sep_by_space;						  /* 1 if space between value and currency symbol, 0
									     otherwise */
 /* For negative numbers : */
	char    n_cs_precedes;						  /* 1 if currency symbol precedes, 0 otherwise */
	char    n_sep_by_space;						  /* 1 if space between value and currency symbol, 0
									     otherwise */
	char    p_sign_posn;						  /* position of the positive sign */
	char    n_sign_posn;						  /* position of the negative sign */

/* Sign position are defined as :
	0	Parentheses surround the quantity and currency_symbol.
	1	The sign string precedes the quantity and currency_symbol.
	2	The sign string succeeds the quantity and currency_symbol.
	3	The sign string immediately precedes the currency_symbol.
	4	The sign string immediately succeeds the currency_symbol.
*/
};

struct _currency_str16 {
	const unsigned short *int_curr_symbol;				  /* ISO 4217 Currency Code USD, DEM, FRF, ... */
	const unsigned short *currency_symbol;				  /* monetary symbol $, DM, F, ... */

	const unsigned short *monetary_decimal_point;			  /* decimal point for monetary quantities */
	const unsigned short *monetary_thousands_sep;			  /* separator for monetary quantities */
	char   *monetary_grouping;					  /* grouping for monetary quantities. See above */

	const unsigned short *positive_sign;					  /* prefix for a positive monetary quantity */
	const unsigned short *negative_sign;					  /* prefix for a negative monetary quantity */

	char    int_frac_digits;					  /* for international monetary quantity */
	char    frac_digits;						  /* for  monetary quantity */
 /* for positive numbers : */
	char    p_cs_precedes;						  /* 1 if currency symbol precedes, 0 otherwise */
	char    p_sep_by_space;						  /* 1 if space between value and currency symbol, 0
									     otherwise */
 /* For negative numbers : */
	char    n_cs_precedes;						  /* 1 if currency symbol precedes, 0 otherwise */
	char    n_sep_by_space;						  /* 1 if space between value and currency symbol, 0
									     otherwise */
	char    p_sign_posn;						  /* position of the positive sign */
	char    n_sign_posn;						  /* position of the negative sign */

/* Sign position are defined as :
	0	Parentheses surround the quantity and currency_symbol.
	1	The sign string precedes the quantity and currency_symbol.
	2	The sign string succeeds the quantity and currency_symbol.
	3	The sign string immediately precedes the currency_symbol.
	4	The sign string immediately succeeds the currency_symbol.
*/
};

/*O_LOCALE_INFO16 -Locale 16-bit encoding structure
*/
typedef struct {
	struct _code code;
	struct _date_str16 date_str;
	struct _number_str16 number_str;
	struct _currency_str16 currency_str;
}o_locale_info16;

/*O_LOCALE_INFO -Locale 8-bit encoding structure
 */ typedef struct {
	struct _code code;
	struct _date_str date_str;
	struct _number_str number_str;
	struct _currency_str currency_str;
}       o_locale_info;

extern o_locale_info* o_locale_get_empty_locale(int type);
/* end of localex.h */

/*
	The following code is the standard implementation of existing
	supported locales.  To enable any of these locales, the desired
	locale can be pasted into the network implementation.  

	o_locale_info *my_locale_info;
	switch (new_locale)
	{
		case COUNTRY_US:
		{
			o_locale_info	usa_locale =
			{
				{
					(int) COUNTRY_US, ISO_8859_1_LATIN,SECONDARY_LANGUAGE|MAIN_COUNTRY,
					UNITED_STATES_3166_A2,UNITED_STATES_3166_A3,
					LANG_ENGLISH_1,LANG_ENGLISH_2_T,LANG_ENGLISH_2_B
				},
				{
					{"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"},
					{"January","February","March","April","May","June",
						"July","August","September","October","November","December"},
					{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"},
					{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},
					"%H:%M:%S",
					"%m/%d/%y",
					"%a %b %d %H:%M:%S %Y",
					"AM","PM"
				},
				{
					".", "","\255"
				},
				{
					"USD ","$",
					".",",","\3\0",
					"","-",
					2,2,
					1,0,
					1,0,
					1,1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = usa_locale;

		}
		break;

		case COUNTRY_GB:
		{
			o_locale_info united_kingdom_locale =
			{
				{
					(int) COUNTRY_GB, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					UNITED_KINGDOM_3166_A2, UNITED_KINGDOM_3166_A3,
					LANG_ENGLISH_1, LANG_ENGLISH_2_T, LANG_ENGLISH_2_B
				},
				{
					{"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
					{"January", "February", "March", "April", "May", "June",
					"July", "August", "September", "October", "November", "December"},
					{"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
					{"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
					"%I:%M:%S %p",
					"%d/%m/%y",
					"%a %d %b %Y %I:%M:%S %p",
					"AM", "PM"
				},
				{
					".", ",", "\3\0"
				},
				{
					"GBP ", "£",
					".", ",", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = united_kingdom_locale;
		}
		break;

		case COUNTRY_FR:
		{
			o_locale_info	france_locale =
			{
				{
					(int) COUNTRY_FR, ISO_8859_1_LATIN,MAIN_LANGUAGE|MAIN_COUNTRY,
					FRANCE_3166_A2,FRANCE_3166_A3,
					LANG_FRENCH_1,LANG_FRENCH_2_T,LANG_FRENCH_2_B
				},
				{
					{"jan","fév","mar","avr","mai","juin","juil","août","sep","oct","nov","déc"},
					{"janvier", "février", "mars", "avril", "mai", "juin",
					 "juillet", "août", "septembre", "octobre", "novembre", "décembre"},
					{"dim","lun","mar","mer","jeu","ven","sam"},
					{"dimanche","lundi","mardi","mercredi","jeudi","vendredi","samedi"},
					"%H:%M:%S",
					"%d.%m.%y",
					"%a %d %b %y, %H:%M:%S",
					"AM","PM"
				},
				{
					",",".","\3\0"
				},
				{
					"FRF ","F",
					",",".","\3\0",
					"","-",
					2,2,
					0,1,
					0,1,
					1,1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = france_locale;
		}
		break;

		case COUNTRY_DE:
		{
			o_locale_info	germany_locale =
			{
				{
					(int) COUNTRY_DE, ISO_8859_1_LATIN,MAIN_LANGUAGE|MAIN_COUNTRY,
					GERMANY_3166_A2,GERMANY_3166_A3,
					LANG_GERMAN_1,LANG_GERMAN_2_T,LANG_GERMAN_2_B
				},
				{
					{"Jan","Feb","Mär","Apr","Mai","Jun","Jul","Aug","Sep","Okt","Nov","Dez"},
					{"Januar", "Februar", "März", "April", "Mai", "Juni",
					 "Juli", "August", "September", "Oktober", "November", "Dezember"},
					{"So","Mo","Di","Mi","Do","Fr","Sa"},
					{"Sonntag","Montag","Dienstag","Mittwoch","Donnerstag","Freitag","Samstag"},
					"%H:%M:%S",
					"%d.%m.%y",
					"%a %d %b %y, %H:%M:%S",
					"AM","PM"
				},
				{
					", "," ","\3\0"
				},
				{
					"DEM ","DM",
					",",".","\3\0",
					"","-",
					2,2,
					1,0,
					1,0,
					1,1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = germany_locale;
		}
		break;

		case  COUNTRY_IT:
		{
			o_locale_info italy_locale =
			{
				{
					(int) COUNTRY_IT, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					ITALY_3166_A2, ITALY_3166_A3,
					LANG_ITALIAN_1, LANG_ITALIAN_2_T, LANG_ITALIAN_2_B
				},
				{
					{"gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov", "dic"},
					{"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno",
					"luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"},
					{"dom", "lun", "mar", "mer", "gio", "ven", "sab"},
					{"domenica", "lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato"},
					"%H:%M:%S",
					"%d/%m/%y",
					"%a %d %b %y, %H:%M:%S",
					"AM", "PM"
				},
				{
					",", ".", "\3\0"
				},
				{
					"ITL ", "L",
					",", ".", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = italy_locale;
		}
		break;

		case COUNTRY_ES:
		{
			o_locale_info spain_locale =
			{
				{(int) COUNTRY_ES, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					SPAIN_3166_A2, SPAIN_3166_A3,
					LANG_SPANISH_1, LANG_SPANISH_2_T, LANG_SPANISH_2_B
				},
				{
					{"eno", "fbro", "mzo", "ab", "may", "jun", "jul", "agto", "sbre", "obre", "nbre", "dbre"},
					{"enero", "febrero", "marzo", "abril", "mayo", "junio",
					"julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"},
					{"dom", "lun", "mar", "mié", "jue", "vie", "sáb"},
					{"domingo", "lunes", "martes", "miércoles", "jueves", "viernes", "sábado"},
					"%H:%M:%S",
					"%d/%m/%y",
					"%a %d %b %y %H:%M:%S",
					"AM", "PM"
				},
				{
					",", ".", "\3\0"
				},
				{
					"ESP ", "Ptas",
					",", ".", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = spain_locale;
		}
		break;

		case COUNTRY_PT:
		{
			o_locale_info portugal_locale =
			{
				{(int) COUNTRY_PT, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					PORTUGAL_3166_A2, PORTUGAL_3166_A3,
					LANG_PORTUGUESE_1, LANG_PORTUGUESE_2_T, LANG_PORTUGUESE_2_B
				},
				{
					{"jan", "fev", "mar", "abr", "mai", "jun", "jul", "ago", "set", "out", "nov", "dez"},
					{"janeiro", "fevereiro", "março", "abril", "maio", "junho",
					"julho", "agosto", "setembro", "outubro", "novembro", "dezembro"},
					{"dom", "seg", "ter", "qua", "qui", "sex", "sáb"},
					{"domingo", "segunda-feira", "terçai-feira", "quarta-feira", "quinta-feira", "sexta-feira", "sábado"},
					"%I:%M:%S %p",
					"%d/%m/%y",
					"%a %d %b %Y %I:%M:%S %p",
					"AM", "PM"
				},
				{
					".", ",", "\3\0"
				},
				{
					"PTE ", "ESC",
					".", ",", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = portugal_locale;
		}
		break;

		case COUNTRY_NL:
		{
			o_locale_info netherlands_locale =
			{
				{(int) COUNTRY_NL, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					NETHERLANDS_3166_A2, NETHERLANDS_3166_A3,
					LANG_DUTCH_1, LANG_DUTCH_2_T, LANG_PORTUGUESE_2_B
				},
				{
					{"Jan", "Feb", "Mrt", "Apr", "Mei", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dec"},
					{"Januari", "Februari", "Maart", "April", "Mei", "Juni",
					"Juli", "Augustus", "September", "Oktober", "November", "December"},
					{"Zo", "Ma", "Di", "Wo", "Do", "Vr", "Za"},
					{"Zondag", "Maandag", "Dinsdag", "Woensdag", "Donderdag", "Vrijdag", "Zaterdag"},
					"%H:%M:%S",
					"%d-%m-%Y",
					"%a %d %b %Y %H:%M:%S",
					"AM", "PM"
				},
				{
					",", " ", "\3\0"
				},
				{
					"NLG ", "FL",
					",", ".", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = netherlands_locale;
		}
		break;

		case COUNTRY_DK:
		{
			o_locale_info denmark_locale =
			{
				{
					(int) COUNTRY_DK, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					DENMARK_3166_A2, DENMARK_3166_A3,
					LANG_DANISH_1, LANG_DANISH_2_T, LANG_DANISH_2_B
				},
				{
					{"Jan", "Feb", "Mar", "Apr", "Maj", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"},
					{"Januar", "Februar", "Marts", "April", "Maj", "Juni",
					"Juli", "August", "September", "Oktober", "November", "Dezember"},
					{"Søn", "Man", "Tir", "Ons", "Tor", "Fre", "Lør"},
					{"Søndag", "Mandag", "Tirsdag", "Onsdag", "Torsdag", "Fredag", "Lørdag"},
					"%H:%M:%S",
					"%Y-%m-%d",
					"%a %d %b %Y %H:%M:%S",
					"AM", "PM"
				},
				{
					",", ".", "\3\0"
				},
				{
					"DKK ", "Kr",
					",", ".", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = denmark_locale;
		}
		break;

		case COUNTRY_SE:
		{
			o_locale_info sweden_locale =
			{
				{
					(int) COUNTRY_SE, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					SWEDEN_3166_A2, SWEDEN_3166_A3,
					LANG_SWEDISH_1, LANG_SWEDISH_2_T, LANG_SWEDISH_2_B
				},
				{
					{"jan", "feb", "mar", "apr", "maj", "jun", "jul", "aug", "sep", "okt", "nov", "dec"},
					{"januari", "februari", "mars", "april", "maj", "juni",
					"juli", "augusti", "september", "oktober", "november", "december"},
					{"sön", "mån", "tis", "ons", "tor", "fre", "lör"},
					{"söndag", "måndag", "tisdag", "onsdag", "torsdag", "fredag", "lördag"},
					"%H.%M.%S",
					"%y-%m-%d",
					"%a %d %b %y kl %H:%M:%S",
					"AM", "PM"
				},
				{
					",", " ", "\3\0"
				},
				{
					"SEK ", "Kr",
					",", ".", "\3\0",
					"", "-",
					2, 2,
					0, 1,
					0, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = sweden_locale;
		}
		break;

		case COUNTRY_NO:
		{
			o_locale_info norway_locale =
			{
				{
					(int) COUNTRY_NO, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					NORWAY_3166_A2, NORWAY_3166_A3,
					LANG_NORWEGIAN_1, LANG_NORWEGIAN_2_T, LANG_NORWEGIAN_2_B
				},
				{
					{"jan", "feb", "mar", "apr", "mai", "jun", "jul", "aug", "sept", "okt", "nov", "des"},
					{"januar", "februar", "mars", "april", "mai", "juni",
					"juli", "august", "september", "oktober", "november", "desember"},
					{"sø", "ma", "ti", "on", "to", "fr", "lø"},
					{"søndag", "mandag", "tirsdag", "onsdag", "torsdag", "fredag", "lørdag"},
					"%H:%M:%S",
					"%d.%m.%Y",
					"%a %d %b %Y %H:%M:%S",
					"AM", "PM"
				},
				{
					",", " ", "\3\0"
				},
				{
					"NOK ", "Kr",
					",", " ", "\3\0",
					"", "-",
					0, 0,
					1, 1,
					1, 1,
					1, 1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = norway_locale;
		}
		break;

		case COUNTRY_AU:
		{
			o_locale_info	australia_locale =
			{
				{
					(int) COUNTRY_AU, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					AUSTRALIA_3166_A2, AUSTRALIA_3166_A3,
					LANG_ENGLISH_1, LANG_ENGLISH_2_T, LANG_ENGLISH_2_B
				},
				{
					{"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
					{"January", "February", "March", "April", "May", "June",
					"July", "August", "September", "October", "November", "December"},
					{"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
					{"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
					"%I:%M:%S %p",
					"%d/%m/%y",
					"%a %d %b %Y %I:%M:%S %p",
					"AM", "PM"
				},
				{
					".", ",","\3\0"
				},
				{
					"AUD ","$",
					".",",","\3\0",
					"","-",
					2,2,
					1,0,
					1,0,
					1,1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = australia_locale;
		}
		break;

		case COUNTRY_NZ:
		{
			o_locale_info	new_zealand_locale =
			{
				{
					(int) COUNTRY_NZ, ISO_8859_1_LATIN, MAIN_LANGUAGE | MAIN_COUNTRY,
					NEW_ZEALAND_3166_A2, NEW_ZEALAND_3166_A3,
					LANG_ENGLISH_1, LANG_ENGLISH_2_T, LANG_ENGLISH_2_B
				},
				{
					{"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
					{"January", "February", "March", "April", "May", "June",
					"July", "August", "September", "October", "November", "December"},
					{"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
					{"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
					"%I:%M:%S %p",
					"%d/%m/%y",
					"%a %d %b %Y %I:%M:%S %p",
					"AM", "PM"
				},
				{
					".", ",","\3\0"
				},
				{
					"NZD ","$",
					".",",","\3\0",
					"","-",
					2,2,
					1,0,
					1,0,
					1,1
				}
			};
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_8_BIT_ENCODING);
			*my_locale_info = new_zealand_locale;
		}
		break;

#ifdef USE_THE_UNICODE
		case COUNTRY_CN:
		{
			unsigned short	cn_jan[] = {0x4e00,0x6708,0}; 
			unsigned short	cn_feb[] = {0x4e8c,0x6708,0}; 
			unsigned short	cn_mar[] = {0x4e09,0x6708,0}; 
			unsigned short	cn_apr[] = {0x56db,0x6708,0}; 
			unsigned short	cn_may[] = {0x4e94,0x6708,0}; 
			unsigned short	cn_jun[] = {0x516d,0x6708,0}; 
			unsigned short	cn_jul[] = {0x4e03,0x6708,0}; 
			unsigned short	cn_aug[] = {0x516b,0x6708,0}; 
			unsigned short	cn_sep[] = {0x4e5d,0x6708,0}; 
			unsigned short	cn_oct[] = {0x5341,0x6708,0}; 
			unsigned short	cn_nov[] = {0x5341,0x4e00,0x6708,0}; 
			unsigned short	cn_dec[] = {0x5341,0x4e8c,0x6708,0}; 
			unsigned short	cn_sun[] = {0x661f,0x671f,0x65e5,0}; 
			unsigned short	cn_mon[] = {0x661f,0x671f,0x4e00,0}; 
			unsigned short	cn_tue[] = {0x661f,0x671f,0x4e8c,0}; 
			unsigned short	cn_wed[] = {0x661f,0x671f,0x4e09,0}; 
			unsigned short	cn_thu[] = {0x661f,0x671f,0x56db,0}; 
			unsigned short	cn_fri[] = {0x661f,0x671f,0x4e94,0}; 
			unsigned short	cn_sat[] = {0x661f,0x671f,0x516d,0}; 
			unsigned short	cn_AM[] = {0x4e0a,0x5348,0}; 
			unsigned short	cn_PM[] = {0x4e0b,0x5348,0}; 
			unsigned short	cn_int_curr_symbol[] = {0xff23,0xff2e,0xff39,0};
			unsigned short	cn_currency_symbol[] = {0xffe5,0};
			unsigned short	cn_comma[] = {0xff0c,0};
			unsigned short	cn_hyphen_minus[] = {0xff0d,0};
			unsigned short	cn_full_stop[] = {0xff0e,0};
			unsigned short	cn_positive_sign[] = {0};
			o_locale_info16	china_locale ={
					{
						(int) COUNTRY_CN,UNICODE_2_0,MAIN_LANGUAGE|MAIN_COUNTRY,
						CHINA_3166_A2,CHINA_3166_A3,
						LANG_CHINESE_1,LANG_CHINESE_2_T,LANG_CHINESE_2_B
					},
					{
						{ NULL, NULL, NULL, NULL, NULL, NULL, 
						  NULL, NULL, NULL, NULL, NULL, NULL },
						{ NULL, NULL, NULL, NULL, NULL, NULL, 
						  NULL, NULL, NULL, NULL, NULL, NULL },
						{NULL, NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL, NULL},
						"%H:%M:%S",
						"%y.%m.%d",
						"%Y\\u5e74 %b %a %d %H:%M:%S",	
						NULL,
						NULL
					},
					{
						NULL,NULL,"\3\0",{0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39}
					},
					{
						NULL,NULL, NULL,NULL,"\3\0",
						NULL,NULL,
						2,2,
						0,1,
						0,1,
						1,1
					}
			};
			china_locale.date_str.short_month[0] = cn_jan;
			china_locale.date_str.short_month[1] = cn_feb;
			china_locale.date_str.short_month[2] = cn_mar;
			china_locale.date_str.short_month[3] = cn_apr;
			china_locale.date_str.short_month[4] = cn_may;
			china_locale.date_str.short_month[5] = cn_jun;
			china_locale.date_str.short_month[6] = cn_jul;
			china_locale.date_str.short_month[7] = cn_aug;
			china_locale.date_str.short_month[8] = cn_sep;
			china_locale.date_str.short_month[9] = cn_oct;
			china_locale.date_str.short_month[10] = cn_nov;
			china_locale.date_str.short_month[11] = cn_dec;
			china_locale.date_str.long_month[0] = cn_jan;
			china_locale.date_str.long_month[1] = cn_feb;
			china_locale.date_str.long_month[2] = cn_mar;
			china_locale.date_str.long_month[3] = cn_apr;
			china_locale.date_str.long_month[4] = cn_may;
			china_locale.date_str.long_month[5] = cn_jun;
			china_locale.date_str.long_month[6] = cn_jul;
			china_locale.date_str.long_month[7] = cn_aug;
			china_locale.date_str.long_month[8] = cn_sep;
			china_locale.date_str.long_month[9] = cn_oct;
			china_locale.date_str.long_month[10] = cn_nov;
			china_locale.date_str.long_month[11] = cn_dec;
			china_locale.date_str.short_day[0] = cn_sun;
			china_locale.date_str.short_day[1] = cn_mon;
			china_locale.date_str.short_day[2] = cn_tue;
			china_locale.date_str.short_day[3] = cn_wed;
			china_locale.date_str.short_day[4] = cn_thu;
			china_locale.date_str.short_day[5] = cn_fri;
			china_locale.date_str.short_day[6] = cn_sat;
			china_locale.date_str.long_day[0] = cn_sun;
			china_locale.date_str.long_day[1] = cn_mon;
			china_locale.date_str.long_day[2] = cn_tue;
			china_locale.date_str.long_day[3] = cn_wed;
			china_locale.date_str.long_day[4] = cn_thu;
			china_locale.date_str.long_day[5] = cn_fri;
			china_locale.date_str.long_day[6] = cn_sat;
			china_locale.date_str.AM_string = cn_AM;
			china_locale.date_str.PM_string = cn_PM;
			china_locale.number_str.decimal_point = cn_comma;
			china_locale.number_str.thousands_sep = cn_full_stop; 
			china_locale.currency_str.int_curr_symbol = cn_int_curr_symbol;
			china_locale.currency_str.currency_symbol = cn_currency_symbol;
			china_locale.currency_str.monetary_decimal_point = cn_comma;
			china_locale.currency_str.monetary_thousands_sep = cn_full_stop;
			china_locale.currency_str.positive_sign = cn_positive_sign;
			china_locale.currency_str.negative_sign = cn_hyphen_minus;
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_16_BIT_ENCODING);
			*((o_locale_info16*)my_locale_info) = china_locale;
		}
		break;

		case COUNTRY_TW:
		{
			u_int16	tw_jan[] = {0x4e00,0x6708,0}; 
			u_int16	tw_feb[] = {0x4e8c,0x6708,0}; 
			u_int16	tw_mar[] = {0x4e09,0x6708,0}; 
			u_int16	tw_apr[] = {0x56db,0x6708,0}; 
			u_int16	tw_may[] = {0x4e94,0x6708,0}; 
			u_int16	tw_jun[] = {0x516d,0x6708,0}; 
			u_int16	tw_jul[] = {0x4e03,0x6708,0}; 
			u_int16	tw_aug[] = {0x516b,0x6708,0}; 
			u_int16	tw_sep[] = {0x4e5d,0x6708,0}; 
			u_int16	tw_oct[] = {0x5341,0x6708,0}; 
			u_int16	tw_nov[] = {0x5341,0x4e00,0x6708,0}; 
			u_int16	tw_dec[] = {0x5341,0x4e8c,0x6708,0}; 
			u_int16	tw_sun[] = {0x661f,0x671f,0x65e5,0}; 
			u_int16	tw_mon[] = {0x661f,0x671f,0x4e00,0}; 
			u_int16	tw_tue[] = {0x661f,0x671f,0x4e8c,0}; 
			u_int16	tw_wed[] = {0x661f,0x671f,0x4e09,0}; 
			u_int16	tw_thu[] = {0x661f,0x671f,0x56db,0}; 
			u_int16	tw_fri[] = {0x661f,0x671f,0x4e94,0}; 
			u_int16	tw_sat[] = {0x661f,0x671f,0x516d,0}; 
			u_int16	tw_AM[] = {0x4e0a,0x5348,0}; 
			u_int16	tw_PM[] = {0x4e0b,0x5348,0}; 
			u_int16	tw_int_curr_symbol[] = {0xff34,0xff37,0xff24,0}; 
			u_int16	tw_currency_symbol[] = {0xffe5,0};
			u_int16	tw_comma[] = {0xff0c,0};
			u_int16	tw_hyphen_minus[] = {0xff0d,0};
			u_int16	tw_full_stop[] = {0xff0e,0};
			u_int16	tw_positive_sign[] = {0};

			o_locale_info16	taiwan_locale ={
					{
						(int) COUNTRY_TW, UNICODE_2_0,MAIN_LANGUAGE|SECONDARY_LANGUAGE,
						TAIWAN_3166_A2,TAIWAN_3166_A3,
						LANG_CHINESE_1,LANG_CHINESE_2_T,LANG_CHINESE_2_B
					},
					{
						{NULL, NULL, NULL, NULL, NULL, NULL, 
						 NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL, 
						 NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL, NULL},
						"%H:%M:%S",
						"%y.%m.%d",
						"%Y\\u5e74 %b %a %d %H:%M:%S",	
						NULL,
						NULL
					},
					{
						NULL,NULL,"\3\0",{0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39}
					},
					{
						NULL, NULL,
						NULL,NULL,"\3\0",
						NULL,NULL,
						2,2,
						0,1,
						0,1,
						1,1
					}
			};
			taiwan_locale.date_str.short_month[0] = tw_jan;
			taiwan_locale.date_str.short_month[1] = tw_feb;
			taiwan_locale.date_str.short_month[2] = tw_mar;
			taiwan_locale.date_str.short_month[3] = tw_apr;
			taiwan_locale.date_str.short_month[4] = tw_may;
			taiwan_locale.date_str.short_month[5] = tw_jun;
			taiwan_locale.date_str.short_month[6] = tw_jul;
			taiwan_locale.date_str.short_month[7] = tw_aug;
			taiwan_locale.date_str.short_month[8] = tw_sep;
			taiwan_locale.date_str.short_month[9] = tw_oct;
			taiwan_locale.date_str.short_month[10] = tw_nov;
			taiwan_locale.date_str.short_month[11] = tw_dec;
			taiwan_locale.date_str.long_month[0] = tw_jan;
			taiwan_locale.date_str.long_month[1] = tw_feb;
			taiwan_locale.date_str.long_month[2] = tw_mar;
			taiwan_locale.date_str.long_month[3] = tw_apr;
			taiwan_locale.date_str.long_month[4] = tw_may;
			taiwan_locale.date_str.long_month[5] = tw_jun;
			taiwan_locale.date_str.long_month[6] = tw_jul;
			taiwan_locale.date_str.long_month[7] = tw_aug;
			taiwan_locale.date_str.long_month[8] = tw_sep;
			taiwan_locale.date_str.long_month[9] = tw_oct;
			taiwan_locale.date_str.long_month[10] = tw_nov;
			taiwan_locale.date_str.long_month[11] = tw_dec;
			taiwan_locale.date_str.short_day[0] = tw_sun;
			taiwan_locale.date_str.short_day[1] = tw_mon;
			taiwan_locale.date_str.short_day[2] = tw_tue;
			taiwan_locale.date_str.short_day[3] = tw_wed;
			taiwan_locale.date_str.short_day[4] = tw_thu;
			taiwan_locale.date_str.short_day[5] = tw_fri;
			taiwan_locale.date_str.short_day[6] = tw_sat;
			taiwan_locale.date_str.long_day[0] = tw_sun;
			taiwan_locale.date_str.long_day[1] = tw_mon;
			taiwan_locale.date_str.long_day[2] = tw_tue;
			taiwan_locale.date_str.long_day[3] = tw_wed;
			taiwan_locale.date_str.long_day[4] = tw_thu;
			taiwan_locale.date_str.long_day[5] = tw_fri;
			taiwan_locale.date_str.long_day[6] = tw_sat;
			taiwan_locale.date_str.AM_string = tw_AM;
			taiwan_locale.date_str.PM_string = tw_PM;
			taiwan_locale.number_str.decimal_point = tw_comma;
			taiwan_locale.number_str.thousands_sep = tw_full_stop; 
			taiwan_locale.currency_str.int_curr_symbol = tw_int_curr_symbol;
			taiwan_locale.currency_str.currency_symbol = tw_currency_symbol;
			taiwan_locale.currency_str.monetary_decimal_point = tw_comma;
			taiwan_locale.currency_str.monetary_thousands_sep = tw_full_stop;
			taiwan_locale.currency_str.positive_sign = tw_positive_sign;
			taiwan_locale.currency_str.negative_sign = tw_hyphen_minus;
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_16_BIT_ENCODING);
			*((o_locale_info16)my_locale_info) = taiwan_locale;
		}
		break;

		case COUNTRY_KR:
		{
			u_int16	kr_jan[] = {0xc77c,0xc6d4,0}; 
			u_int16	kr_feb[] = {0xc774,0xc6d4,0}; 
			u_int16	kr_mar[] = {0xc0bc,0xc6d4,0}; 
			u_int16	kr_apr[] = {0xc0ac,0xc6d4,0}; 
			u_int16	kr_may[] = {0xc624,0xc6d4,0}; 
			u_int16	kr_jun[] = {0xc721,0xc6d4,0}; 
			u_int16	kr_jul[] = {0xce60,0xc6d4,0}; 
			u_int16	kr_aug[] = {0xd314,0xc6d4,0}; 
			u_int16	kr_sep[] = {0xad6c,0xc6d4,0}; 
			u_int16	kr_oct[] = {0xc2ed,0xc6d4,0}; 
			u_int16	kr_nov[] = {0xc2ed,0xc77c,0xc6d4,0}; 
			u_int16	kr_dec[] = {0xc2ed,0xc774,0xc6d4,0}; 
			u_int16	kr_sun[] = {0xc77c,0xc694,0xc77c,0}; 
			u_int16	kr_mon[] = {0xc6d4,0xc694,0xc77c,0}; 
			u_int16	kr_tue[] = {0xd654,0xc694,0xc77c,0}; 
			u_int16	kr_wed[] = {0xc218,0xc694,0xc77c,0}; 
			u_int16	kr_thu[] = {0xbaa9,0xc694,0xc77c,0}; 
			u_int16	kr_fri[] = {0xae08,0xc694,0xc77c,0}; 
			u_int16	kr_sat[] = {0xd1a0,0xc694,0xc77c,0}; 
			u_int16	kr_AM[] = {0xfffd,0}; 
			u_int16	kr_PM[] = {0xfffd,0}; 
			u_int16	kr_int_curr_symbol[] = {0xff23,0xff2e,0xff39,0};	
			u_int16	kr_currency_symbol[] = {0xffe5,0};
			u_int16	kr_comma[] = {0xff0c,0};
			u_int16	kr_hyphen_minus[] = {0xff0d,0};
			u_int16	kr_full_stop[] = {0xff0e,0};
			u_int16	kr_positive_sign[] = {0};
			o_locale_info16	korea_locale =
			{
					{
						(int) COUNTRY_KR, UNICODE_2_0,MAIN_LANGUAGE|MAIN_COUNTRY,
						KOREA_3166_A2,KOREA_3166_A3,
						LANG_KOREAN_1,LANG_KOREAN_2_T,LANG_KOREAN_2_B
					},
					{
						{NULL, NULL, NULL, NULL, NULL, NULL,
						 NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL,
						 NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL, NULL},
						{NULL, NULL, NULL, NULL, NULL, NULL, NULL},
						"%H:%M:%S",
						"%y.%m.%d",
						"%Y\\ub144 %b %a %d %H:%M:%S",	
						NULL,
						NULL
					},
					{
						NULL,NULL,"\3\0", {0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39}
					},
					{
						NULL,NULL,
						NULL,NULL,"\3\0",
						NULL,NULL,
						2,2,
						0,1,
						0,1,
						1,1
					}
			};
			korea_locale.date_str.short_month[0] = kr_jan;
			korea_locale.date_str.short_month[1] = kr_feb;
			korea_locale.date_str.short_month[2] = kr_mar;
			korea_locale.date_str.short_month[3] = kr_apr;
			korea_locale.date_str.short_month[4] = kr_may;
			korea_locale.date_str.short_month[5] = kr_jun;
			korea_locale.date_str.short_month[6] = kr_jul;
			korea_locale.date_str.short_month[7] = kr_aug;
			korea_locale.date_str.short_month[8] = kr_sep;
			korea_locale.date_str.short_month[9] = kr_oct;
			korea_locale.date_str.short_month[10] = kr_nov;
			korea_locale.date_str.short_month[11] = kr_dec;
			korea_locale.date_str.long_month[0] = kr_jan;
			korea_locale.date_str.long_month[1] = kr_feb;
			korea_locale.date_str.long_month[2] = kr_mar;
			korea_locale.date_str.long_month[3] = kr_apr;
			korea_locale.date_str.long_month[4] = kr_may;
			korea_locale.date_str.long_month[5] = kr_jun;
			korea_locale.date_str.long_month[6] = kr_jul;
			korea_locale.date_str.long_month[7] = kr_aug;
			korea_locale.date_str.long_month[8] = kr_sep;
			korea_locale.date_str.long_month[9] = kr_oct;
			korea_locale.date_str.long_month[10] = kr_nov;
			korea_locale.date_str.long_month[11] = kr_dec;
			korea_locale.date_str.short_day[0] = kr_sun;
			korea_locale.date_str.short_day[1] = kr_mon;
			korea_locale.date_str.short_day[2] = kr_tue;
			korea_locale.date_str.short_day[3] = kr_wed;
			korea_locale.date_str.short_day[4] = kr_thu;
			korea_locale.date_str.short_day[5] = kr_fri;
			korea_locale.date_str.short_day[6] = kr_sat;
			korea_locale.date_str.long_day[0] = kr_sun;
			korea_locale.date_str.long_day[1] = kr_mon;
			korea_locale.date_str.long_day[2] = kr_tue;
			korea_locale.date_str.long_day[3] = kr_wed;
			korea_locale.date_str.long_day[4] = kr_thu;
			korea_locale.date_str.long_day[5] = kr_fri;
			korea_locale.date_str.long_day[6] = kr_sat;
			korea_locale.date_str.AM_string = kr_AM;
			korea_locale.date_str.PM_string = kr_PM;
			korea_locale.number_str.decimal_point = kr_comma;
			korea_locale.number_str.thousands_sep = kr_full_stop; 
			korea_locale.currency_str.int_curr_symbol = kr_int_curr_symbol;
			korea_locale.currency_str.currency_symbol = kr_currency_symbol;
			korea_locale.currency_str.monetary_decimal_point = kr_comma;
			korea_locale.currency_str.monetary_thousands_sep = kr_full_stop;
			korea_locale.currency_str.positive_sign = kr_positive_sign;
			korea_locale.currency_str.negative_sign = kr_hyphen_minus;
			my_locale_info = o_locale_get_empty_locale(O_LOCALE_16_BIT_ENCODING);
			*((o_locale_info16)my_locale_info) = korea_locale;
		}
		break;
#endif
	}
	o_locale_information_updated(new_locale);
*/




/* ---------------------------------------------------------------------------
 * Definitions
 * ------------------------------------------------------------------------ */
typedef struct {
    int (* copyprotect_set_config)(const unsigned char *data, int size);
    int (* copyprotect_set_mode)(bool enable);
} copyprotect_driver_ftable;

/* ---------------------------------------------------------------------------
 * Function Prototypes
 * ------------------------------------------------------------------------ */
extern void o_copyprotect_driver_register(copyprotect_driver_ftable *table);
extern int o_copyprotect_enable(void);
extern int o_copyprotect_disable(void);
extern bool o_copyprotect_is_present(void);
extern int o_copyprotect_set_config(const unsigned char *data, int size);




typedef	u_int8	o_dvb_time[5];

typedef	struct 	_dvb_time_offset_t 
{
	u_int8	    local_offset_polarity;
	u_int8	    daylight_savings_flag;
	u_int16     standard_local_time_offset;
	u_int16     daylight_savings_time_offset;
	o_dvb_time	time_of_change;
} o_dvb_time_offset_t;

farptr_define(o_dvb_time_offset_t)

/*--------------------------------------------------------------------------
  Conversion Functions 
--------------------------------------------------------------------------*/
extern void o_time_from_dvb_time(time_oF std_time, o_dvb_time dvb_time);
extern void o_dvb_time_from_std_time(o_dvb_time dvb_time, time_oF std_time);
extern void o_time_in_from_duration(time_in *interval, u_int8 *event_duration);

/*------------------------------------------------------------------------
  Setting time functions
--------------------------------------------------------------------------*/
extern int	o_time_set( time_oF time);
extern int	o_time_zone_set( time_zoneF tz );

/*------------------------------------------------------------------------
  DVB TOT region ID functions
--------------------------------------------------------------------------*/
void	o_dvb_set_region_id(int region_id);
int		o_dvb_get_region_id(void);



/* --- FEP handle */
typedef u_int32     o_fep_handle_t;

/* --- FEP client handle */
typedef u_int32     o_fep_client_handle_t;

/* --- FEP capabilities */
typedef struct
{
    o_fep_handle_t  fep_h;
    char            name[32];
    char            language_code[4];
    char            reserved[28];
    u_int32         ver;
    u_int16         width;
    u_int16         height;
} o_fep_capabilities_t;

/* --- Return status */
#define FEP_SUCCESS                          (1 << 0)
#define FEP_ERROR_NO_SUCH_CLIENT             (1 << 1)
#define FEP_ERROR_NO_SUCH_FEP                (1 << 2)
#define FEP_ERROR_RESOURCE_CONFLICT          (1 << 3)
#define FEP_ERROR_INVALID_CONFIG             (1 << 4)
#define FEP_ERROR_INVALID_ENCODING           (1 << 5)
#define FEP_ERROR_NOT_ENOUGH_BUFFER          (1 << 6)
#define FEP_ERROR_TOO_MANY_FEPS              (1 << 7)
#define FEP_ERROR_NOT_SUPPORTED_FUNCTION     (1 << 8)
#define FEP_ERROR_ALREADY_SHOWN              (1 << 9)
#define FEP_ERROR_INVALID_VERSION            (1 << 10)

/* --- Client APIs */
extern o_fep_client_handle_t o_fep_client_register( void );
extern u_int32 o_fep_client_unregister( o_fep_handle_t client_h );
extern u_int32 o_fep_get_num_feps( void );
extern u_int32 o_fep_query_capabilities( u_int16 index, o_fep_capabilities_t *cap );
extern u_int32 o_fep_set_config( o_fep_client_handle_t client_h, o_fep_handle_t fep_h, void *config, size_t size );
extern u_int32 o_fep_get_config( o_fep_client_handle_t client_h, o_fep_handle_t fep_h, void *config, size_t size );
extern u_int32 o_fep_send_event( o_fep_client_handle_t client_h, o_fep_handle_t fep_h, void *event_ptr, void *output_ptr );
extern u_int32 o_fep_convert( o_fep_client_handle_t client_t, o_fep_handle_t fep_h, 
                              u_int8 in_encoding, u_int8 *in_ptr, u_int8 out_encoding, u_int8 *out_ptr,
                              u_int16 max_length, u_int32 *result );
extern u_int32 o_fep_show( o_fep_client_handle_t client_h, o_fep_handle_t fep_h, 
                           bool flag, o_point *position, char graphic_rank );


/* --- FEP APIs */

/* --- FEP function table */
typedef struct 
{
    u_int32 (*set_config)( const void *config, size_t size );
    u_int32 (*send_event)( void *input_ptr, void *output_ptr );
    u_int32 (*convert)( u_int8 in_encoding, u_int8 *input_ptr, u_int8 out_encoding, u_int8 *out_ptr, 
                        u_int16 max_length, u_int32 *result );
    u_int32 (*show)( bool flag, o_point *position, signed char graphic_rank ); 
} o_fep_ftable_t;

extern u_int32 o_fep_extension_register( char *name, char *language_code, u_int32 ver, 
                                         o_rect *ui_rect, o_fep_ftable_t *ftable );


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

    
    O_SI_SERVICE_LIST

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






#define  MAX_SI_NAME 32


enum sect_ord_enum
{
    SECT_ORD_FIRST   = 0x1,
    SECT_ORD_LAST    = 0x2,
    SECT_ORD_FIRST_LAST = 0x3
};


typedef u_int16 MPEG2_stream_pid;
typedef u_int8 MPEG2_stream_type;
typedef u_int8 o_si_tag;
typedef u_int16 o_si_id;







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

typedef struct _o_si_handle_info {
    o_handle handle;
    o_si_cond state;
} o_si_handle_info;



typedef void (*o_si_notify_fct)
         ( o_si_cond cond, o_handle handle,void *private );

typedef int (*o_desc_fct)(u_int8 *desc, int idx, void *local_si);






/*
 * Pertains to mpeg psi and other extensions (dvb, atsc?)
 */

extern void o_si_handle_free( o_handle handle );
extern o_si_cond o_si_object_get_state( o_handle handle );
extern o_si_type o_si_object_get_type( o_handle handle );
extern o_si_cond o_si_object_get_version( o_handle handle, u_int8 *ver_num );

    


extern o_si_cond o_si_object_find_from_id(o_handle parent,
                                     void * object_private,
                                     o_si_type object_type,
                                     o_si_id object_id,
                                     o_si_handle_info *hinfo );
extern o_si_cond o_dvb_object_get_info(o_handle handle,
                                 o_dvb_object_info *info );
extern o_si_cond o_si_object_get_num_descs(o_handle handle,
                                    o_si_tag tag,
                                    size_t *ndescs );
extern o_si_cond o_si_object_parse_descs(o_handle handle,
                                    o_si_tag tag,
                                    void *local_si,
                                    o_desc_fct parsing_fct );
extern o_si_cond o_si_object_get_num_items(o_handle handle,
                                    o_si_type object_type,
                                    size_t *nbelmts );
extern o_si_cond o_si_object_get_item(o_handle parent,
                               void * object_private,
                               o_si_type object_type,
                               int index,
                               o_si_handle_info *info);


int tsl_init(int initial_num_entries, int increment);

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

/* This is called first in init */
extern void
o_si_client_init(size_t nclient);

/*
 * This is called whenever a new client should come to life.
 */
extern o_handle o_si_client_register( o_si_notify_fct notify, int nhandle );


enum time_table_enum {TIME_TABLE_TOT, TIME_TABLE_TDT,
									TIME_TABLE_NONE, TIME_TABLE_BOTH};

/* DVB service types */

#define DVB_ALL_SVC         0   /* illegal in DVB used as a wild card */
#define DVB_DTV_SVC         1   /* digital television */
#define DVB_DRD_SVC         2   /* digital radio */
#define DVB_TLTXT_SVC       3   /* teletext service */
#define DVB_NVOD_REF_SVC    4   /* NVOD reference service */
#define DVB_NVOD_SHT_SVC    5   /* NVOD time shifted service */
#define DVB_MOSAIC_SVC      6   /* Mosaic service */
#define DVB_PAL_COD_SVC     7   /* PAL coded analog signal */
#define DVB_SECAM_COD_SVC   8   /* SECAM coded analog signal */
#define DVB_DD2_MAC_COD_SVC 9	/* D/D2 MAC */
#define DVB_FMRD_COD_SVC    10  /* FM analog Radio */
#define DVB_NTSC_COD_SVC    11  /* NTSC coded analog signal */
#define	DVB_DATA_SVC        12  /* Data broadcast service */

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

/*
 * List of types corresponging to the 
 * types of strings managed by OpenTV
 * during parsing and stored not as normal 
 * descriptors.
 */
typedef enum
{
    NAME_START_MARK = 0,

    DVB_NETWORK_NAME = 1,
    DVB_BOUQUET_NAME,
    DVB_SERVICE_NAME,
    DVB_PROVIDER_NAME,
    
    NAME_END_MARK
} o_dvb_string_type;

typedef struct _o_dvb_service_info
{
    u_int16 original_network_id;
    u_int16 transport_stream_id;
    u_int16 service_id;
    u_int8	service_type;
    u_int8	service_flags;
    char	service_name[ MAX_SI_NAME + 1 ];
    char	provider_name[ MAX_SI_NAME + 1 ];
} o_dvb_service_info;

#define EVENT_RUNNING_STATUS(event_flags) ((event_flags) >> 1) & 7
#define EVENT_FREE_CA_MODE(event_flags)   ((event_flags)&1)

typedef struct _event_timing {
    time_o   event_start_time;
    time_in  event_duration;
    u_int8   event_flags;
} event_timing;

typedef struct _o_dvb_event_info
{
    u_int16 original_network_id, transport_stream_id, service_id, event_id;
    event_timing timing;
} o_dvb_event_info;

typedef struct _o_dvb_cable_desc
{
	u_int32		frequency;
	u_int32		symbol_rate;
    u_int8		modulation;
    
    /*
     * From MSB to LSB
     * fec outer: 4 bits
     * fec inner: 4 bits
     */
	u_int8		fec;
} o_dvb_cable_desc;

typedef struct _o_dvb_satellite_desc
{
    u_int32		frequency;
    u_int32		symbol_rate;    
    u_int16		orbital_position;

    /*
     * From MSB to LSB:
     * unused: 4 bits
     * west_east_flag: 1 bits
     * polarization: 2 bits
     * modulation: 5 bits
     * fec inner: 4 bits
     */
    u_int16		w_e_pol_mod_fec; 
} o_dvb_satellite_desc;

typedef struct _o_dvb_terrestrial_desc
{
	u_int32		frequency;
    /*
     * From MSB to LSB
     * unused: 13 bits
     * bandwidth: 3 bits
     */
    u_int16 	bandwidth;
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
    u_int16		fcodes;
} o_dvb_terrestrial_desc;

/*
	Values for the 'type' field below.
*/

#define SATELLITE_DEMOD        0x0100
#define CABLE_DEMOD            0x0200
#define TERRESTRIAL_DEMOD      0x0300

typedef struct _o_dvb_delivery
{
    u_int32 type;
    u_int32 demodulator_flags;
    union {
        o_dvb_cable_desc        cable;
        o_dvb_satellite_desc    satellite;
		o_dvb_terrestrial_desc  terrestrial;
    }delivery;
} o_dvb_delivery;

typedef struct _ts_desc_t {
    u_int16  onid, tsid;
    u_int32  flags;
    o_dvb_delivery delivery;
} ts_desc_t;

typedef  struct _o_si_object_id_t {
    o_si_type type;  
    u_int16 ids[4];  /*
                      * For Network ids[0] is network id (nid).
                      * For Bouquet ids[0] is bouquet id (bid).
                      * For TS, BTS, SDT ids[0,1] is onid,tsid.
                      * For Service ids[0,1,2] is onid, tsid, svid.
                      * For Event ids[0,1,2,3] is onid, tsid, svid, evid.
                      */
} o_si_object_id_t ;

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
    TAB_MARK,
    MEM_FULL_ON_CAT_DESC               = 15,
    MEM_FULL_ON_PMT_DESC               = 16,
    MEM_FULL_ON_FIRST_LOOP_NIT_DESC    = 17,
    MEM_FULL_ON_SECOND_LOOP_NIT_DESC   = 18,
    MEM_FULL_ON_LOOPS_NIT_DESC         = 19,
    MEM_FULL_ON_FIRST_LOOP_BAT_DESC    = 20,
    MEM_FULL_ON_SECOND_LOOP_BAT_DESC   = 21,
    MEM_FULL_ON_LOOPS_BAT_DESC         = 22,
    MEM_FULL_ON_LOOP_SDT_DESC          = 23,
    MEM_FULL_ON_LOOP_EIT_DESC          = 24,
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


typedef struct _o_dvb_delivery_info{
    u_int16 onid;
    u_int16 tsid;
    o_dvb_delivery delivery;
} o_dvb_delivery_info;

extern o_si_cond  o_dvb_object_find_from_name(o_handle parent,
                                        void *object_private,
                                        o_si_type object_type,
                                        char *object_name,
                                        o_si_handle_info *hinfo);
extern o_si_cond o_si_object_find_from_ids(o_handle parent,
                                   void * object_private,
                                   o_si_object_id_t *object,
                                   o_si_handle_info *hinfo);
extern o_si_cond o_si_get_sdt_actual( o_handle client,
									void *object_private,
									o_si_handle_info *hinfo );
extern o_si_cond
o_dvb_get_encoding_scheme( o_handle handle, 
                           o_dvb_string_type stype, 
                           int *enc_out );

extern o_si_cond o_dvb_service_get_info(o_handle handle,
                                  o_dvb_service_info *info );
extern o_si_cond o_dvb_event_get_info(o_handle handle,o_dvb_event_info *info );

extern o_si_cond o_dvb_service_get_transport_stream(o_handle handle,
                                           void *private,
                                           o_si_handle_info *info );

extern o_si_cond o_dvb_transport_get_delivery_info(o_handle handle,
                                             o_dvb_delivery_info *info );

/*
 * Returns -1 on client handle or bad handle and 0 otherwise
 */
extern int
o_si_handle_change_tag(o_handle handle, void *new_tag);


extern o_si_cond
o_si_handle_duplicate(o_handle handle,
					  o_handle new_client_handle,
					  void *new_handle_tag, o_si_handle_info *hinfo);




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
 * Exported constants and data types
 *********************************************************************/

/* Return values of o_si_eits_status */
#define O_EITS_STATUS_ENG_AVAIL       ((u_int32) 0x00000001)
#define O_EITS_STATUS_CACHE_MEM_AVAIL ((u_int32) 0x00000002)
#define O_EITS_STATUS_CACHE_MEM_FULL  ((u_int32) 0x00000004)


/*********************************************************************
 * Prototypes
 *********************************************************************/

extern u_int32 o_si_eits_status (void);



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



/* **************************** Exported Defines ************************** */
#define	ANY_VERSION				0xff
#define	DISABLE_FILTER			0	/* stop acquiring sub-table             */
#define	SUBTABLE_ONE_SHOT		2	/* acquire one complete sub-table       */
#define	SUBTABLE_NEW_VERSION	3	/* acquire new versions of sub-table    */
#define SUBTABLE_ALL_SECTIONS   4   /* acquire all sections of sub-table    */


/* ***************************** Exported Types *************************** */
typedef struct 
{												
    size_t subtbl_clients;	   /* clients to initialize						*/
	size_t subtbl_channels;	   /* demux channels to allocate				*/
	size_t subtbl_filters;	   /* filters to allocate on all channels		*/
	size_t subtbl_priv_tables; /* complete private dvb tables to be acquired 
								* tables_level_1 + tables_level_2 + 
								* tables_level_3 + tables_level_4			*/
	size_t subtbl_nodes;	   /* tables_level_1 +
								* (2 * tables_level_2) +
								* (3 * tables_level_3) + 
								* (4 * tables_level_4)						*/

	void (*subtbl_cls_init_f)( void );			
    
} subtable_table_t;


typedef enum
{
	READY_TO_ACQUIRE = -1,
	TIME_OUT = 0,
	SECTION_ACQUIRED = 1,
	VERSION_CHANGED = 2,
	NEW_VERSION_SECTION_ACQUIRED = 3,
	LAST_SECTION = 4,
	LAST_SECTION_ACQUIRED = 5,
	NEW_VERSION_LAST_SECTION_ACQUIRED = 7

} sect_cond;


/*
	The client section notify function is responsible to allocate
	memory and copy the section out of the drivers's buffer.

	In some cases, this cannot be done synchronously and the function
	o_subtbl_section_unlock must be called later.

	The return value (bool) indicates if the section can be freed
	immediately or not :
	- TRUE means free section right away.
	- FALSE means do not automatically free the section.
*/
typedef bool (*sect_notify_t)( sect_cond code, u_int8 version,
								void * tag, unsigned char *sec_ptr);

typedef void (*client_lock_t)( bool lock );

typedef struct _sub_table
{
	u_int16		t_id;	/* 16 bits  (8 bits) mask + (8 bits) table ID */
	u_int16		t_ix;	/* 16 bits	table ID extension */

	u_int16		f_pw;	/* 16 bits	first payload word */
	u_int16		s_pw;	/* 16 bits	second payload word */

} sub_table;
                                      

typedef struct _acquire_request
{
	void		*tag;
	u_int8		version, mode;

} acquire_request;

/* *************************** Exported Functions ************************* */
extern handle_t o_subtbl_client_register( sect_notify_t notify_fct,
						  client_lock_t lock_fct,
						  size_t        min_hard_filters,
						  size_t        max_hard_filters );

extern int o_subtbl_filter_requirement( handle_t  client,
									 	size_t    findex, 
										u_int16   p_id,
										int	      capability, 
										size_t    buffer_size );

extern int o_subtbl_add_sub_table( handle_t        client_handle, 
								   size_t          index,
								   sub_table       *st, 
								   size_t          levels,
								   acquire_request *request );

extern int o_subtbl_free_sub_table( handle_t  client_handle, 
								    size_t    filter_index,
								    sub_table *st, 
									size_t    levels );

extern int o_subtbl_activate_filter( handle_t client_handle,
								size_t *pindex, 
								size_t how_many );

extern void o_subtbl_section_unlock( handle_t client_handle, 
									size_t filter_index,
								unsigned char *sec_ptr );

extern int o_subtbl_set_channel_pid( handle_t client_handle,
								size_t filter_index, 
								u_int16 p_id );


/****************************************************************************
 *
 *      ROUTINE : o_subtbl_clients_init
 *     
 *  DESCRIPTION : Registration function for the external subtable clients. 
 *                This function has to be called before dvb_network_init to
 *                to be effective.
 *       
 *        INPUT : The clients definition description and initialization 
 *				  function.
 *    
 *       OUTPUT : nn.
 *    
 *      RETURNS :
 *    
 ****************************************************************************/
extern void o_subtbl_clients_init( subtable_table_t *table );

/* ffr  06-23-2000  PR:2006684  Added o_... */
extern void o_subtbl_forget_actual_ids( void );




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
void o_sys_driver_post_message(int driver_id, optv_message	*msg);
bool o_sys_info_query(charF name, voidF data);
int o_sys_control_set(charF name, int request, voidF data);
int o_sys_control_get(charF name, int request, voidF data);
int o_sys_control_get_id(charF name);
int o_sys_control_get_name(int driver_id, charF buffer);


/***********************************/
/* DRIVER NAMES AND REQUEST VALUES */
/***********************************/
#define MAX_DRIVER_NAME_LENGTH	32

#define PANEL_DISPLAY_DRIVER	"panel_display"
#define PANEL_LEDS_DRIVER	"panel_leds"
#define VIDEO_ENCODER_DRIVER	"video_encoder"
#define RF_MODULATOR_DRIVER	"rf_modulator"
#define AUDIO_ENCODER_DRIVER	"audio_encoder"
#define SERIAL_DRIVER		"serial"
#define DEMODULATOR_DRIVER	"demodulator"
#define AV_DRIVER		"av"
#define MODEM_DRIVER		"modem"

#define PANEL_DISPLAY_SYS_INFO	PANEL_DISPLAY_DRIVER
#define PANEL_LEDS_SYS_INFO	PANEL_LEDS_DRIVER
#define VIDEO_ENCODER_SYS_INFO	VIDEO_ENCODER_DRIVER
#define RF_MODULATOR_SYS_INFO	RF_MODULATOR_DRIVER
#define AUDIO_ENCODER_SYS_INFO	AUDIO_ENCODER_DRIVER
#define SERIAL_SYS_INFO		SERIAL_DRIVER
#define DEMODULATOR_SYS_INFO	DEMODULATOR_DRIVER
#define SMART_CARD_SYS_INFO	SMART_CARD_DRIVER
#define AV_SYS_INFO		AV_DRIVER
#define MODEM_SYS_INFO		MODEM_DRIVER

#define FONT_SYS_INFO		"font"
#define BOX_SYS_INFO		"box"
#define OSD_SYS_INFO		"osd"

#define VIDEO_SYS_INFO           "video"
#define IMAGE_SYS_INFO           "image"
#define AUDIO_SYS_INFO           "audio"
#define ANTIFLICKERING_SYS_INFO    "anti-flickering"

#define NO_REQUEST		0x00
#define MODE_DATA		0x01
#define STATE_DATA		0x02
#define STRING_DATA		0x03
#define ATTRIBUTES_DATA		0x04
#define FORMAT_DATA		0x05
#define ASPECT_DATA		0x06
#define VOLUME_DATA		0x07
#define OUTPUT_DATA		0x08
#define CONNECT_DATA		0x09
#define TYPE_DATA		0x0A
#define LNB_DATA		0x0B
#define SCAN_MODE_DATA		0x0C
#define SCAN_REQUEST_DATA	0x0D
#define UNLOCK_REQUEST		0x0E
#define ABORT_REQUEST		0x0F
#define DEVICE_DATA             0x10

#define EXTENDED_REQUEST      0x11

/* There are some slots left for extensions */
#define SIGNAL_DATA             0x20

#define INPUT_DATA      0x21    /* --- 2000-Oct-02 Dowon Kim */
#define NOTIFY_DATA     0x22    /* --- 2000-Nov-02 Dowon Kim */


#define APPLICATION_FOCUS       0x3E
#define APPLICATION_EXIT        0x3F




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

#define DISPLAY_STRING_LENGTH	32

typedef struct { 
        unsigned char   string[DISPLAY_STRING_LENGTH]; 
        unsigned char   attributes[DISPLAY_STRING_LENGTH]; 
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

typedef struct { 
        unsigned long   leds_mask;
        unsigned long   blink_mask;
        unsigned char   intensity_levels;
} o_panel_leds_sys_desc; 

#define POWER_LED_MASK                  (1<<POWER_LED) 
#define MESSAGE_LED_MASK                (1<<MESSAGE_LED) 
#define ON_LINE_LED_MASK                (1<<ON_LINE_LED) 
#define ON_LINE_MESSAGE_LED_MASK        (1<<ON_LINE_MESSAGE_LED)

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

/* ffr  02-10-2000  PR:2004968  Differentiate between PAL-BG and PAL-B */
#define MODULATION_B_MASK       (1<<MODULATION_B)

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

/* ffr  02-10-2000  PR:2004968  Differentiate between PAL-BG and PAL-B */
#define MODULATION_B            8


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

#define SATELLITE_DEMOD		0x0100		/* 0x0100 to 0x01FF */
#define CABLE_DEMOD		0x0200		/* 0x0200 to 0x02FF */
#define TERRESTRIAL_DEMOD	0x0300		/* 0x0300 to 0x03FF */
#define ANALOG_DEMOD            0x0400          /* 0x0400 to 0x04FF */

typedef struct {
        unsigned long   demodulator;
	unsigned long	low_freq;
	unsigned long	high_freq;
	unsigned long	switch_freq;
} o_demodulator_lnb;

typedef struct {
	unsigned long	demodulator;
	unsigned long	symbol_rates[16];
	unsigned long	modulations_mask;
	unsigned long	convolutions_mask;
	unsigned long	polarization_mask;
#if 0
        unsigned char	analog_search;
#endif
        unsigned char	afc_disabled;
} o_demodulator_scan_mode;

#define MODULATION_QPSK		1
#define MODULATION_BPSK         2
#define MODULATION_16QAM	16
#define MODULATION_32QAM	32
#define MODULATION_64QAM	64
#define MODULATION_128QAM	128
#define MODULATION_256QAM	256

/* Analog Modulations */
#if 0
#define MODULATION_BG_MASK      1
#define MODULATION_DK_MASK      2
#define MODULATION_H_MASK       4
#define MODULATION_I_MASK       8
#define MODULATION_K_MASK       16
#define MODULATION_L_MASK       32
#define MODULATION_M_MASK       64
#define MODULATION_N_MASK       128
#endif
#define MODULATION_K1_MASK      256
#define MODULATION_A_MASK       512
#define MODULATION_C_MASK       1024
#define MODULATION_E_MASK       2048


#if 0
#define MODULATION_16QAM	2
#define MODULATION_32QAM	4
#define MODULATION_64QAM	8
#define MODULATION_128QAM	16
#define MODULATION_256QAM	32
#define MODULATION_COFDM	64
#define MODULATION_RESERVED_1	128
#define MODULATION_RESERVED_2	256
#define MODULATION_RESERVED_3	512
#define MODULATION_AM_AUDIO	1024
#define MODULATION_FM_AUDIO	2048
#define MODULATION_MAC_VIDEO	4096
#define MODULATION_NTSC_VIDEO	8192
#define MODULATION_PAL_VIDEO	16384
#define MODULATION_SECAM_VIDEO	32768
#endif


#define CONVOLUTION_1_OVER_2	1
#define CONVOLUTION_2_OVER_3	2
#define CONVOLUTION_3_OVER_4	4
#define CONVOLUTION_5_OVER_6	16
#define CONVOLUTION_7_OVER_8	32

#define CONVOLUTION_NONE        65536

#define POLARIZATION_HORIZONTAL	1
#define POLARIZATION_VERTICAL	2
#define POLARIZATION_LEFT	4
#define POLARIZATION_RIGHT	8

typedef struct {
        long                    direction;
        unsigned long		hop_frequency;
	o_dvb_delivery  	descriptor;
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
#define LOCATE_NEXT		1

#define NOTIFY_DEMOD_LOCKED		1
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


/*************************************/
/* ANTI-FLICKERING QUERY DEFINITIONS */
/*************************************/
typedef struct {
	u_int8 * table;
	Rect     area;
	bool     enable;
} o_antiflickering_sys_desc;

#define ANTIFLICKERING_ENABLE           1
#define ANTIFLICKERING_TABLE            2
#define ANTIFLICKERING_AREA             3
#define ANTIFLICKERING_ALL              4
#define ANTIFLICKERING_RESET            5


/*****************************************/
/* VIDEO DISPLAY LAYER QUERY DEFINITIONS */
/*****************************************/
typedef struct {
	unsigned char	depth;
	unsigned char	color_model;
	unsigned char	color_format;
	unsigned char	reserved_1;
	unsigned short	width;
	unsigned short	height;
	unsigned short	reserved_2;
	unsigned short	reserved_3;
	unsigned short	alignment_modes;
	unsigned short	reserved_4;
} o_video_sys_desc;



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

/**********************************/
/* MODEM DRIVER QUERY DEFINITIONS */
/**********************************/

#define O_MODEM_MAX_DESC_CHARS          32

typedef struct {
        unsigned char modem_desc[O_MODEM_MAX_DESC_CHARS];
} o_modem_sys_desc;


#define O_MODEM_MAX_EXTRA_CHARS         16

typedef struct {
        unsigned char pre_call_string[O_MODEM_MAX_EXTRA_CHARS];
        unsigned char post_call_string[O_MODEM_MAX_EXTRA_CHARS];
} o_modem_attributes;

/* o_modem_extended_attributes structure is to be used with EXTENDED_REQUEST
 * request type, and have its request and size fields filled before calling
 * SQ&C APIs
 */
typedef struct {
    u_int32        request; /* should be ATTRIBUTES_DATA */
    u_int32        size;    /* should be sizeof(o_modem_extended_attributes) */
    unsigned char  pre_call_string[O_MODEM_MAX_EXTRA_CHARS];
    unsigned char  post_call_string[O_MODEM_MAX_EXTRA_CHARS];
    u_int32        delay_char_value; /* in milliseconds */
} o_modem_extended_attributes;


#define O_MODEM_DIAL_TYPE_UNUSED         0
#define O_MODEM_DIAL_TYPE_TONE           1
#define O_MODEM_DIAL_TYPE_PULSE          2

typedef struct {
        unsigned int dial_type;        /* Tone/Pulse */
        unsigned int min_baud_rate;
        unsigned int max_baud_rate;
        unsigned int reserved1;
        unsigned int reserved2;
} o_modem_connect;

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





/* ---------------------------------------------------------------------------
 * Definitions
 * ------------------------------------------------------------------------ */
typedef enum {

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
	O_AV_FLUSH_DATA
} av_command_code_t;


#define AV_BAD_STREAM			(-1)
#define AV_COMMAND_NOT_ACCEPTED		FAILURE		/* -1 */
#define AV_COMMAND_ACCEPTED		SUCCESS		/* 0 */

#define INFO_AV_COMMAND			info.l[0]
#define INFO_AV_STREAM			info.l[1]

typedef enum {
	MSG_TYPE_AV_COMMAND_SUCCESS,
	MSG_TYPE_AV_COMMAND_FAILURE
} av_message_type_t;

typedef int32		av_stream;
typedef u_int32		av_id_t;


/* Definitions for video open mode, to be used both by broadcast server
   and audio video drivers */
enum {
	VIDEO_PTS_MODE = 1,
	VIDEO_VBV_DELAY_MODE,
	VIDEO_NONREAL_TIME_MODE,
	VIDEO_UNKNOWN_MODE,
	VIDEO_NONREAL_TIME_MODE_NO_DISPLAY
};

typedef enum {
	DECIDE_YOURSELF = VIDEO_UNKNOWN_MODE,
	USE_PTS = VIDEO_PTS_MODE,			/* As in DirecTV */
	USE_VBV_DELAY = VIDEO_VBV_DELAY_MODE,		/* MPEG standard for pure video stream */
	USE_NONREAL_TIME_MODE = VIDEO_NONREAL_TIME_MODE,
	USE_NONREAL_TIME_MODE_NO_DISPLAY = VIDEO_NONREAL_TIME_MODE_NO_DISPLAY
} video_starting_mode;

/* Definitions for audio open mode to be used by broadcast server and
   audio video drivers */
enum {
	AUDIO_UNSPECIFIED_FORMAT = 0,
	AUDIO_PCM_FORMAT,
	AUDIO_PURE_MPEG1_FORMAT,
	AUDIO_MPEG_PACKET_FORMAT,
	AUDIO_AC2_FORMAT,
	AUDIO_AC3_FORMAT
};

typedef enum {
	UNSPECIFIED = AUDIO_UNSPECIFIED_FORMAT,
	PCM = AUDIO_PCM_FORMAT,
	PURE_MPEG_1 = AUDIO_PURE_MPEG1_FORMAT,
	MPEG_PACKET = AUDIO_MPEG_PACKET_FORMAT,
	AC2 = AUDIO_AC2_FORMAT,
	AC3 = AUDIO_AC3_FORMAT,
	PURE_MPEG = PURE_MPEG_1				/* need this for sysqryx.h */
} audio_format;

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
  /* system query and control component */
  sys_driver_ftable av_control_driver;
  /* audio services */
  voidF (*audio_get_buffer)(void);
  int (*audio_buffer_size)(void);
  int  (*audio_data_ready)(farcir_q *q);
  void (*audio_report_empty_data)(void);
  void (*audio_play)(audio_format a_format, int sync);
  void (*audio_stop)(void);
  void (*audio_pause)(void);
  void (*audio_resume)(void);
  void (*audio_mute)(void);
  void (*audio_unmute)(void);
  void (*audio_turn_sync_off)(void);
  void (*audio_turn_sync_on)(void);
  /* video services */
  voidF (*video_get_buffer)(void);
  int (*video_buffer_size)(void);
  int  (*video_data_ready)(farcir_q *q);
  void (*video_report_empty_data)(void);
  void (*video_play)(video_starting_mode starting_mode);
  void (*video_stop)(void);
  void (*video_pause)(void);
  void (*video_resume)(void);
  void (*video_blank)(void);
  void (*video_unblank)(void);
  /* timecode services */
  int (*av_set_time_code)(time_code_t time_code, av_set_time_code_mode mode);
  int (*av_cancel_time_code)(av_set_time_code_mode mode); 
  int (*av_get_time_code)(time_code_t *cur_time_code);
} av_driver_ftable;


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

int av_turn_audio_sync_off(av_stream stream);
int av_turn_audio_sync_on(av_stream stream);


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




#ifndef PRG_NUMBER_ELS
/*
 * A manufacturer may wants to change this value by setting it in custom.h
 */
#define PRG_NUMBER_ELS					16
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

#define O_SVC_SEARCH_BY_NAME		0
#define O_SVC_SEARCH_BY_INDEX		1

#define O_SVC_SEARCH_ONLY_BY_ID		1

typedef struct _name_srv_cmd {
	unsigned short	flag;
	union {
		unsigned short	array[4];
		char	name[ MAX_SI_NAME ];
		o_dvb_delivery	descriptor;
	} desc;
} o_name_srv_cmd;



#define DEFAULT_CHANNEL	0		

#ifndef CUSTOM_NETWORK_NAME
/*
 * A manufacturer may wants to change this value by setting it in custom.h
 */
#define CUSTOM_NETWORK_NAME "broadcast"
#endif	/* CUSTOM_NETWORK_NAME */

#define NEVER_A_DEFAULT	2	/* 
							 * A track with this attribute voids the DEFAULT_CHANNEL 
							 * for a stream
							 */
#define IS_A_DEFAULT	1	/* A track with this attribute IS the DEFAULT_CHANNEL */
#define NOT_A_DEFAULT	0	/* 
							 * A track with this attribute IS NOT the 
							 * DEFAULT_CHANNEL.
							 */

typedef struct _o_track_t{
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
	u_int16		comp_page;	/* DVB subtitle composition page id */
	u_int16		anci_page;	/* DVB subtitle ancillary page id */
} o_track_t;


typedef bool (*stream_checking_fct)( o_handle stream_handle,
										  o_psi_stream_info *stream_info,
										  unsigned char index);

typedef bool (*name_checking_fct)(char *params);

extern int o_dvb_name_count_language(o_stream_t type, unsigned long lang);

extern bool o_dvb_name_check_OTVTAG(u_int8 *desc);

extern bool o_dvb_name_record_track( o_track_t *track);

extern bool o_dvb_name_set_default_language(unsigned long default_language_code);
extern unsigned long o_dvb_name_get_default_language(void);

extern void o_dvb_name_update(o_name_srv_cmd *cmd);

extern void o_dvb_name_register(stream_checking_fct stream_fct, 
							 name_checking_fct name_fct);

typedef int (*demod_fct)( o_dvb_delivery *addr);

extern int program_info_register_demod( sys_driver_ftable *table,
										demod_fct connect,
										demod_fct disconnect );

extern void program_info_connect_notify(unsigned int cond);


typedef enum
{
	PROGRAM_SWITCH_OFF = 0,		/* When a program is getting disconnected */
	PROGRAM_SWITCH_ON,			/* When the program PMT is first acquired */
	PROGRAM_UPDATE = 3,			/* when there is a PMT change */

	STREAM_REMOVED = 4,			/* When a stream is not used anymore */
	STREAM_ADDED,				/* When a stream starts to be used */
	STREAM_UPDATE,				/* When a stream in use is updated in PMT */

	CAT_UPDATE,					/* When a new CAT is available */
	CAT_INVALIDATE,         /* When a CAT is no more valide */
   TUNER_CONNECTED    = 9, /* Tuner locked onto signal, no tables yet */
   TUNER_DISCONNECTED = 10 /* Tuner disconnected, signal will be lost. */
} o_program_cond;

typedef void (*program_notify_fct)( o_program_cond cond, int arg_1, int arg_2 );

extern o_handle	o_program_client_register( program_notify_fct notify );
extern void		o_program_client_unregister(o_handle client );

/*
 * Useful macros to exploit the values associated with 
 * the CAT_INVALIDATE notification.
 */
#define GET_ONID_FROM_TRANSPONDER(_tspnd)	(((_tspnd) >> 16) & 0x0000FFFF)
#define GET_TSID_FROM_TRANSPONDER(_tspnd)	((_tspnd) & 0x0000FFFF)
#define IS_A_CONNECTION_BY_DELIVERY(_tspnd)	(GET_ONID_FROM_TRANSPONDER(_tspnd) == 0)


typedef enum
{
	STREAM_ERROR = 0,			/* When a stream is not usable */
	STREAM_WAITING,				/* When CA is still working  */
	STREAM_RUNNING,				/* When a stream may be used */
	DOWNLINK_ERROR				/* When the transport is interrupted */
	
} o_stream_cond;

extern void _prginfo_stream_notify( o_stream_cond cond,
										o_stream_t type, unsigned long track );

#ifdef CA_HOOK
extern void o_program_info_stream_notify( o_stream_cond cond,
								o_stream_t type, unsigned long track );
#else
#define o_program_info_stream_notify _prginfo_stream_notify
#endif /* CA_HOOK */

typedef u_int8 MPEG2_psi_tag;

extern int o_cat_get_num_descs( MPEG2_psi_tag desc_tag, size_t *ndescs );
extern int o_pmt_get_num_descs( MPEG2_psi_tag desc_tag, size_t *ndescs,
								o_stream_t type, unsigned long track );

extern 	int o_pmt_get_stream_info( o_psi_stream_info *info,
								o_stream_t type, unsigned long track );

extern int o_cat_parse_descs( MPEG2_psi_tag tag, void *local,
							o_desc_fct parsing_fct );
extern int o_pmt_parse_descs( MPEG2_psi_tag tag, void *local,
							o_desc_fct parsing_fct,
							o_stream_t type, unsigned long track );
typedef bool (*time_table_notify_fct_t)( u_int8 * section );

typedef struct
{
	size_t	priority,				/* of the cstack task for this network. */
			stack_size,				/* of the cstack task for this network. */
			queue_size;				/* of the cstack for this network. */
	size_t	max_network_clients;	/* maximum number of clients for this
										Network name server. */

} network_config;


typedef struct
{
	size_t					nb_providers;	/* array of provider tags */
											/* for the default stream checking */
	u_int32					*provider_tags;	/* array of tags of providers */
	enum time_table_enum	time_table_selector;	/* time table to filter */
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

typedef struct _ns_service_t
{
	u_int16		onid, tsid, svcid;
} ns_service_t;

extern bool o_dvb_name_current_service_get_ids(ns_service_t *service);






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


extern int o_dvb_name_use_svl(u_int16 svl_id);
extern int o_dvb_name_free_svl(void);
extern u_int16 o_dvb_name_get_svl_id(void);

/*******************************************************************
 *
 * Name server track tag data base access
 *
 ******************************************************************/

#define O_NMSRV_OK				(0)		/* Function executed successfully */
#define O_NMSRV_NOT_INUSE		(-10) 	/* The name server must be connected to a program */
#define O_NMSRV_NOT_DVB			(-20)	/* The program doesn't refer to the DVB name server 
										   or the [rpgram is ILLEGAL */
#define O_NMSRV_OUT_OF_MEMORY	(-30) 	/* The function has been aborted for lack of memory */
#define O_NMSRV_NO_RIGHTS		(-40)	/* The application doesn't have the authorization 
										   to change the name server setup */

typedef int o_bitmask_t;

typedef struct _o_track_info_t {
	unsigned long	tag;
	o_stream_t		type;
	unsigned char	isdefault;
}o_track_info_t;

extern int o_dvb_name_get_track_nbs(program_h program, o_bitmask_t what);
extern int o_dvb_name_get_tracks(program_h program, o_bitmask_t *what, 
						  o_track_info_t *buffer, int nb_tracks);

extern program_h o_program_get_current_handle (void);



#define ILLEGAL_HANDLE 0
#define O_SI_SEARCH_RETRY_NOW O_SI_OBJECT_FIND_RETRY_NOW

#define SVL_ENTRY_INFO  \
    u_int16      channel_key;  \
    size_t       data_length;  \
    void         *private_data

typedef struct  {
    SVL_ENTRY_INFO;
}  o_svl_search_entry_t;

typedef unsigned long o_svl_tag;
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

extern o_si_cond o_svl_get_handle(o_svl_handle svl_handle, int svc_index,
    o_svl_si_tag tag, o_si_handle_info *svc_handle_info);

extern o_si_cond o_svl_get_ids(o_svl_handle svl_handle, int svc_index,
    u_int16 *svid, u_int16 *tsid, u_int16 *onid, 
    o_svl_error_cond *error);

extern o_si_cond o_svl_get_num_services(o_svl_handle svl_handle,
    int *nb_services);

extern o_si_cond o_svl_get_service_info(o_svl_handle svl_handle,
    int svc_index, o_svl_service_info *svc_info, 
    void *private_data, size_t *data_length,
    o_svl_error_cond *error);

extern o_si_cond o_svl_insert_entry(o_svl_handle svl_handle,
    o_svl_service_info *service_info, void *private_data, size_t data_length,
    int svc_index, o_svl_error_cond *error);

extern o_si_cond o_svl_reallocate(o_svl_handle svl_handle,
    size_t max_nb_entries);

extern o_si_cond o_svl_remove_entry(o_svl_handle svl_handle, int svc_index,
    o_svl_error_cond *error );

extern o_si_cond o_svl_search(o_svl_handle svl_handle,
    int current_svc_index, o_svl_search_direction direction,
    u_int32 svc_flags, int fcn_index,  void *filter,
    o_svl_search_svc_info *info);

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
    o_svl_service_info *service_info, void *private_data, size_t data_length,
    int svc_index, o_svl_error_cond *error);

extern o_si_cond o_svl_retrieve_by_id(o_handle client_handle, u_int16 list_id,
    o_svl_tag tag, ot_mode permissions, date_t expiration, 
    o_si_handle_info *app_handle_and_state);

extern o_si_cond o_svl_retrieve_by_name(o_handle client_handle, char *name,
    o_svl_tag tag, ot_mode permissions, date_t expiration, 
    o_si_handle_info *app_handle_and_state);

extern u_int16 o_svl_get_list_id(o_svl_handle svl_handle);




/*********************************************************************
 * Exported constants and data types
 *********************************************************************/
/* EIT-Schedule handle conditions */

/* SLK Aug-10-00 PR2004992 Cache Memory Full Notification */
#define O_SI_EITS_OUT_OF_CACHE_MEMORY     ((o_si_cond)  -9)

#define O_SI_EITS_SORT_ABORTED            ((o_si_cond)  -8)
#define O_SI_EITS_OUT_OF_RESOURCES        ((o_si_cond)  -7)
#define O_SI_EITS_INV_ARG                 ((o_si_cond)  -6)
#define O_SI_EITS_SUCCESSFUL              ((o_si_cond) 110)
#define O_SI_EITS_MORE_INFO_AVAIL         ((o_si_cond) 111)
#define O_SI_EITS_CACHE_CONTROL_RELEASED  ((o_si_cond) 112)
#define O_SI_EITS_SCHEDULE_EVT_RECEIVED   ((o_si_cond) 113)
#define O_SI_EITS_MONITOR_WND_HAS_CHANGED ((o_si_cond) 114)

/* Return values from sort hook's */
#define SORT_ABORT      ((int) -2)
#define SORT_1_BEFORE_2 ((int) -1)
#define SORT_1_EQUAL_2  ((int)  0)
#define SORT_1_AFTER_2  ((int)  1)


/* Service tripplet definition */
typedef struct
{
   u_int16 transport_stream_id;
   u_int16 original_network_id;
   u_int16 service_id;
}  o_si_svc_id;

/* Service entry used by sort */
typedef struct
{
   o_svl_service_info svc_info;

   o_handle svc_handle;
   
   const void* private;
   size_t      length;
}  o_si_svc_entry;


/* Service sort */
typedef int (*o_si_sort_svc) (const o_si_svc_entry* svc_1,
                              const o_si_svc_entry* svc_2);


/*********************************************************************
 * Prototypes
 *********************************************************************/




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


/* 
 * Orbital positions to be passed at o_svl_manage time 
 * to the Astra Manager     
 */
#define  ORB_19_2E_O  1
#define  ORB_19_2E_V  5
#define  ORB_28_2E_O  2
#define  ORB_28_2E_V  6

#define ASTRA_SVL_REFRESH   0x01    /* Control command to refresh list */
#define ASTRA_SVL_REMOVE    0x02     /* Control Command to Remove list */
#define ASTRA_SVL_CREATE    0x03

typedef struct  {
    unsigned char cmd;
    unsigned char orbital_pos_type;
}  astra_sdt_control_cmd_t;    /* Defines args passed to o_svl_control */


typedef struct  {
    u_int8 dvb_svc_type;
    char service_name[MAX_SI_NAME + 1];
}  astra_sdt_private_t;

extern void o_astra_sdt_svl_mgr_init(void);





/* Globals to verify actual usage level of nodes and leafs */
#ifndef NDEBUG
extern u_int16  subtbl_allocated_nodes;     /* Nodes actually allocated */
extern u_int16  subtbl_allocated_subtbls;   /* Leafs actually allocated */
extern u_int16  subtbl_nodes_peak;          /* Reached peak for Nodes   */
extern u_int16  subtbl_subtbls_peak;        /* Reached peak for Leafs   */

/* Peaks reset to actual */
#define NODE_PEAK       0x00
#define SUBTBL_PEAK     0x01
#define BOTH_PEAKS      0xff

extern  void     subtbl_peak_reset( u_int8 peak_type );
#endif





/*
 * NOTE: module numbering MUST follow the oerror.h definition.
 */

#define OTVDEB_MAX_MOD  254              

#define OTV_ALL         -1

#define _DEB_DEF_MODULE      0
#define _DEB_FIRST_USER_MODULE 0xC0
#define _DEB_LAST_USER_MODULE  0xF0

/*
 * Some pre-defined debug levels...
 */
#define DEB_LEV1       10
#define DEB_LEV2       20
#define DEB_LEV3       30

#ifdef NDEBUG        

/***** remove everything for manufactory builds ......*****/

#define OTV_DEB_INIT
#define OTV_DEB_DUMP
#define OTV_DEB_PRINT
#define OTV_DEB_ENABLE         
#define OTV_DEB_TRACE
#define OTV_DEB_DISABLE           

#else /* NDEBUG */


/*
 * In case a file does not have the file number definition, the default 0
 * is used
 */
#ifndef ___FILENO___
#define ___FILENO___  _DEB_DEF_MODULE
#endif

#define OTV_DEB_INIT( _o, _f, _b, _s )   otv_debinit( _o, _f,  _b, _s )
#define OTV_DEB_DUMP( _m, _o )           otv_debdump( _m, _o )
#define OTV_DEB_DISABLE( _m )         otv_debdisable( _m, (( _m << 24) | ( ___FILENO___ << 16 ) | ( __LINE__)))
#define OTV_DEB_ENABLE( _m, _l)       otv_debenable( _m, _l, (( _m << 24) | ( ___FILENO___ << 16 ) | ( __LINE__)))

typedef enum
{
    MEMORY = 0,
    O_PRINT,
    CUSTOM
}deb_mode_t;

#ifndef OPENTV_DEBUG

#define OTV_DEB_TRACE( _m, _l, _s, _v )  otv_debtrace(_m, _l, ((_m << 24) | (___FILENO___ << 16) | __LINE__ ),  _v )

void otv_debtrace( unsigned long module,
                   unsigned long level,
                   unsigned long file_and_line,
                   unsigned long valuem);

typedef int (*custom_fct) (unsigned long,  unsigned long  val);

void otv_debinit( deb_mode_t   mode,
                  custom_fct   c_function,
                  void        *bufptr,
                  unsigned int bufsize
                  );
 
#endif /* OPENTV_DEBUG */

void otv_debdump( unsigned long module, deb_mode_t mode );
void otv_debenable( unsigned long module,
                    unsigned long level,
                    unsigned long file_and_line);
void otv_debdisable(unsigned long module, unsigned long file_and_line );



#endif /* NDEBUG  */
 
#endif /* __OPTVX_H__ */
