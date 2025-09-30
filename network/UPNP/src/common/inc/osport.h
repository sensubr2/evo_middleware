/* ************************************************************************************************************************* 
 *
 *  Copyright (c) 2008  : NDS Americas Inc.
 *
 *  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without whose prior written permission its contents must not be 
 *  published, adapted or reproduced in any form or disclosed or issued to any third party.
 *
 * ************************************************************************************************************************* 
 *
 *  Project Name		   : Fusion Home Network Media Services
 *  Task/Module Name	   : UPnP Port
 *  File Name			   : osport.h
 *  Author				   : Harry
 *  Originated			   : Harry, Sweet Home Alabama.
 *
 * *********************************************************************************************************************** */

/**
 * \brief	This file is the header for an "OS Porting Layer" to build the Intel UPnP Stack.
 *
 * It is mostly a rehash of the ithread.h interface in the original code, this and its' companion file (osport.c) are most
 * if not all changes required.
 *
 * Currently this is implemented as a thin layer over POSIX types for thread/mutex/condvar/sleep and printf() operations, 
 * and using compile time #defines to override MALLOC/FREE/STRDUP etc.
 *
 * The os port implementation will use Fusion code for heap, diag etc. but is wrapped directory to POSIX for threads
 * since otherwise we end up writing a lot of code to emulate a tiny subset of pthread.h on SYSTEMUTIL which is based
 * again on a larger subset of pthread. 
 *
 * Specifically, the fact that pthreads ( and by extension this interface ) uses
 * a simple type to represent a thread, and that Fusion uses a structure, means having to allocate the Fusion structure,
 * represent it with a tag or index, and search for that tag when using other API's. Since we have a structure then, it 
 * is necessary to wrap the thread routine so that on exit we know the structure is released etc ..... complicated and
 * I don't have the time ;-)
 */
#ifndef __osport_h__
#define __osport_h__

#include <stdarg.h>
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "stdbool.h"
#include "non_posix_subset_functions.h"
#include "upnpdebug.h"


/******************************************************************************/
/****************** UPNP SYSTEMUTIL context ***********************************/
/******************************************************************************/

/*general SYSTEMUTIL context for UPnP*/
extern SYSTEMUTIL_CTX_Context g_UPNP_context;

/******************************************************************************/
/******************** filtering structures ************************************/
/******************************************************************************/

/* NDS: CQ944700: start: UPNP product name filtering */
typedef struct _UpnpFilterParams
{
	char filter_name[32];
	uint32_t filter_length;
	char productname[32];
	uint32_t productname_length;
	bool enabled;
}UpnpFilterParams;

/* NDS: CQ944700: end */

/******************************************************************************/
/************************ config file data ************************************/
/******************************************************************************/

/* NDS: WP786: port number retrieval via config file */
typedef struct _UpnpConfigFileData
{
	UpnpFilterParams filter_params;
	uint32_t ssdp_port;
	uint32_t miniserver_port;
	uint32_t http_download_timeout;
}UpnpConfigFileData;

extern UpnpConfigFileData gConfFileData;

/* NDS: WP786: end */

/******************************************************************************/
/*************** mutex/thread/CondVar prototypes ******************************/
/******************************************************************************/

typedef SYSTEMUTIL_THR_Thread_t 	 osport_thread_t;
typedef SYSTEMUTIL_THR_Mutex_t 	osport_mutex_t;
typedef SYSTEMUTIL_THR_Cond_t	osport_cond_t;

/*modify it when possible to allow multiple access for reading*/
typedef SYSTEMUTIL_THR_Mutex_t    osport_rwlock_t;


/******************************************************************************/
/************************ timer items *****************************************/
/******************************************************************************/

typedef SYSTEMALARM_ALARM_HANDLE osport_alarm_hdl_t;
typedef SYSTEMALARM_ALARM_INFO osport_alarm_info_t;

#define OSPORT_ALARM_ILLEGAL SYSTEMALARM_HANDLE_ILLEGAL

typedef void * (*start_routine) (void *arg);



/******************************************************************************/



/******************************************************************************/
/************************ init/term  ******************************************/
/******************************************************************************/

extern int 	osport_init( void );
extern void osport_term( void );
extern bool osport_isInitialized(void);

/******************************************************************************/
/************************ DIAG ************************************************/
/******************************************************************************/

extern void osport_diag( Upnp_LogLevel DLevel, const char* filename, int lineno, const char* fmt, va_list args );


/******************************************************************************/
/********************* mutexes functions **************************************/
/******************************************************************************/

extern int osport_mutex_init( osport_mutex_t* t, const SYSTEMUTIL_THR_MutexAttr_t *attr, SYSTEMUTIL_CTX_Context ctx);
extern int osport_mutex_destroy( osport_mutex_t* t );

extern int osport_mutex_lock( osport_mutex_t* t );
extern int osport_mutex_unlock( osport_mutex_t* t );

extern int osport_rwlock_init( osport_rwlock_t* t,const void* not_used , SYSTEMUTIL_CTX_Context ctx );
extern int osport_rwlock_destroy( osport_rwlock_t* t );
extern int osport_rwlock_rdlock( osport_rwlock_t* t );
extern int osport_rwlock_wrlock( osport_rwlock_t* t );
extern int osport_rwlock_unlock( osport_rwlock_t* t );


/******************************************************************************/
/********************* thread attributes **************************************/
/******************************************************************************/

extern int osport_attr_init(osport_thread_t *thread);

#ifndef STBS
extern int osport_attr_setstacksize(osport_thread_t * thread, uint32_t stack_size);
#endif


/******************************************************************************/
/***************** thread conditional variables *******************************/
/******************************************************************************/

extern int osport_cond_init( osport_cond_t* t, const void* not_used );
extern int osport_cond_destroy( osport_cond_t* cond );
extern int osport_cond_wait( osport_cond_t* cond, osport_mutex_t* mutex );
extern int osport_cond_timedwait( osport_cond_t* cond, osport_mutex_t* mutex, const struct timespec* t );
extern int osport_cond_signal( osport_cond_t* cond );
extern int osport_cond_broadcast( osport_cond_t* cond );


/******************************************************************************/
/************************ thread functions ************************************/
/******************************************************************************/

extern osport_thread_t osport_pthread_self( void );
extern int osport_thread_create( osport_thread_t* thread, uint32_t stacksize, char *threadName, start_routine Fun, void* param );
extern int osport_thread_join( osport_thread_t * thread, void **thread_return);
extern int osport_thread_set_joinable_state( osport_thread_t * thread );

extern int osport_initialize_thread(void);
extern int osport_cleanup_thread(void);


/******************************************************************************/
/************************ memory allocations **********************************/
/******************************************************************************/

extern void* osport_malloc( size_t size );
extern void* osport_calloc( size_t nbelem, size_t size );
extern void* osport_realloc( void* orig, size_t new_size );
extern void osport_free( void* ptr );
extern char* osport_strdup( const char* s );

/******************************************************************************/
/************************ timer functions *************************************/
/******************************************************************************/

extern SYSTEM_STATUS osport_alarm_init(void);
extern SYSTEM_STATUS osport_alarm_term(void);
extern SYSTEM_STATUS osport_alarm_set(const osport_alarm_info_t *info, osport_alarm_hdl_t *handle);
extern SYSTEM_STATUS osport_alarm_cancel(osport_alarm_hdl_t handle);


/******************************************************************************/
/************************ memory debugging purpose ****************************/
/******************************************************************************/

#if 0   /* NDS: CQ1045174: removed for CMC. */
extern uint32_t osport_get_free_pool_size(void);
#endif


/**
 * \brief		Config file name
 */
#define	CONFIG_FILE						"libupnp.cfg"

#endif

