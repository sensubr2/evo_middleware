#ifndef __OPEVTV_SSPFUNC_H
#define __OPEVTV_SSPFUNC_H
#include <stddef.h>


extern "C" {
	typedef signed char		int8;
	typedef signed short	int16;
	typedef signed long		int32;

	typedef unsigned char	u_int8;
	typedef unsigned short	u_int16;
	typedef unsigned long	u_int32;
	typedef u_int32 o_pipe_tag_t;
	typedef struct _system_timer	system_timer;
	typedef unsigned long	opentv_pid_t;
	typedef	u_int32	date_t;
	typedef struct {
		int32 	standard;	/* seconds from Jan 1, 00:00:00, 1970 GMT 
							NOTE: this field could be negative */ 
		u_int32 	msec;	/* extra millisecond field for more accurate use 
							NOTE: This field is always positive!!
							so actual offset is
							standard + msec */
	} time_o;  				/* structure of OpenTV Time */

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

	extern date_t o_date_get( void );
	extern void o_time_get( time_o* time );
	extern void o_time_to_gmt_tm(time_o* standardtime, o_tm * gm_time);
	extern opentv_pid_t	process_create( void (*entry_point)(void *), void *arg, void *stack, size_t stack_size, int prio );
	extern o_pipe_tag_t o_pipe_get_tag (const char* pipe_name);
	extern int system_timer_start( system_timer * timer, long time );
	extern int system_timer_stop( system_timer * timer );
	extern void user_queue_wait_data( void * data );
	extern int	system_queue_put_data( opentv_pid_t pid, size_t len, const void * data );
	/* defined to maintain ANSI compatibility */
	extern opentv_pid_t	(system_process_create)(void (*fct)(void * arg), void * arg,
		int prio, size_t stack_size,
		size_t msg_number,size_t msg_size );

	extern system_timer	*system_timer_callback_new(	void (*callback_function)
		(unsigned long tag),
		unsigned long tag );
	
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


	extern void o_time_to_local_tm(time_o standardtime, o_tm lc_time);
	typedef u_int16 o_handle;
	typedef unsigned short	hash_handle;
	typedef hash_handle		program_h;	
	typedef void (*program_notify_fct) (o_program_cond cond,int arg_1,int arg_2);

	extern o_handle o_program_client_register (program_notify_fct notify );
	typedef struct _ns_service_t
	{
		u_int16		onid, tsid, svcid;
	} ns_service_t;

	extern bool o_dvb_name_current_service_get_ids(ns_service_t *service);


	extern int o_printf (const char *format, ...);
	extern int o_sprintf (char *buffer, const char *format, ...);
	extern size_t	o_strlen(const char *str_a);
	extern void * o_memset(void * str_a, int ch, size_t count );
	extern void * o_memchr( const void * str, int ch, size_t count );
	extern void * o_memmove( void * dest, const void * src, size_t size );
	extern int    o_memcmp( const void * str_a, const void * str_b, size_t count );
	#define		o_memcpy(_A, _B, _C)	o_memmove(_A, _B, _C)

}
#endif
