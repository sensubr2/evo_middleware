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
#include <pthread.h>

typedef pthread_t 			osport_thread_t;
typedef pthread_mutex_t 	osport_mutex_t;
typedef pthread_cond_t 		osport_cond_t;

extern int 	osport_init( void );
extern void osport_term( void );

extern int osport_mutex_init( osport_mutex_t* t, void* not_used );
extern int osport_mutex_destroy( osport_mutex_t* t );
extern int osport_mutex_lock( osport_mutex_t* t );
extern int osport_mutex_unlock( osport_mutex_t* t );

extern int osport_cond_init( osport_cond_t* t, void* not_used );
extern int osport_cond_destroy( osport_cond_t* cond );
extern int osport_cond_wait( osport_cond_t* cond, osport_mutex_t* mutex );
extern int osport_cond_timedwait( osport_cond_t* cond, osport_mutex_t* mutex, const struct timespec* t );
extern int osport_cond_signal( osport_cond_t* cond );
extern int osport_cond_broadcast( osport_cond_t* cond );

extern osport_thread_t osport_pthread_self( void );
extern int osport_pthread_create( osport_thread_t* p_thread, void* not_used, void*(*start_routine)(void* arg), void* param );
extern int osport_pthread_detach( osport_thread_t thread );

extern unsigned int osport_sleep( unsigned int seconds );
extern int osport_usleep( unsigned int useconds );

extern void osport_diag( const char* filename, int lineno, const char* fmt, va_list args );

#endif

