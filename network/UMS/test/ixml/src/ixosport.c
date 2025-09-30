/* *************************************************************************************************************************
 *
 *  Copyright (c) 2008 -- 2009  : NDS Americas Inc.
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
 *  File Name			   : osport.c
 *  Author				   : Harry
 *  Originated			   : Harry, Sweet Home Alabama.
 *
 * *********************************************************************************************************************** */
#if 0
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#endif
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#ifndef WIN32
#include <strings.h> /* strncasecmp prototype */
#endif

#ifdef UMS_MEMWATCH
#include "memwatch.h"
#endif

#if 0
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "osport.h"
#endif

/* We implement these functions here as the following platforms do not have
   native support for them.
 */
#if (defined(PLATFORM_NDS_INTEL_X86_WIN_STBS_01) || \
       defined(PLATFORM_NDS_INTEL_X86_WIN_STBS_02))

#ifdef WIN32
 #define strncasecmp strnicmp
#endif

char *strdup(const char *str)
{
    char *copy;
    copy = malloc(strlen(str) + 1);
    if (copy == NULL)
    {
        return (NULL);
    }
    strcpy(copy, str);
    return (copy);
}

int strncasecmp(const char *s1, const char *s2,size_t n)
{
    unsigned char c1 = 0u;
    unsigned char c2 = 0u;

    while (n > 0)
    {
        c1 = (unsigned char) tolower(*s1);
        c2 = (unsigned char) tolower(*s2);

        if ((c1 == 0u) ||   /* Null terminated */
            (c1 != c2))     /* Difference */
        {
            break;
        }

        s1++;
        s2++;
        n--;
    }
    return (int) (c1 - c2);
}
#endif

/* The following is unused code as we don't want the unit test to be dependant
   upon memman/diag/et al
 */

#if 0
/* *************************************************************************************************************************
 *
 * Globals
 *
 * *********************************************************************************************************************** */

/**
 * \brief		Config file name
 */
#define	CONFIG_FILE						"libupnp.cfg"

/**
 * \brief		Diag segment for all messages in this component library.
 */
static DIAG_LOG_uiSegmentId_t 			diag;

/**
 * \brief	Memory pool for this component
 */
static MEMMAN_API_MemoryPoolHandle*		memory_pool;

/**
 * \brief	Fusion thread priority field (from .cfg)
 */
static uint32_t							thread_priority;

/* *************************************************************************************************************************
 *
 * Heap
 *
 * *********************************************************************************************************************** */

/* As per POSIX malloc() - uses Fusion heap pool for this component */
void* osport_malloc( size_t size )
{
	void* rc;

    DIAG_DECLARE_FUNCTION("osport_malloc");

	rc = MEMMAN_API_AllocStaticP( memory_pool, size );

	if ( rc == NULL )
	{
		DIAG_LOG_WARN( diag, ( "Out of memory in static pool" ) );
	}
	return rc;
}

/* As per POSIX realloc() - uses Fusion heap pool for this component */
void* osport_realloc( void* orig, size_t new_size )
{
	void* rc;

    DIAG_DECLARE_FUNCTION("osport_realloc");

	rc = MEMMAN_API_ReallocStaticP( memory_pool, orig, new_size );

	if ( rc == NULL )
	{
		DIAG_LOG_WARN( diag, ( "Out of memory in static pool" ) );
	}
	return rc;
}

/* As per POSIX free() - uses Fusion heap pool for this component */
void osport_free( void* ptr )
{
	SYSTEM_STATUS rc;
	rc = MEMMAN_API_FreeStaticP( memory_pool, ptr );
}

/* As per POSIX strdup() - uses Fusion heap pool for this component */
char* osport_strdup( const char* s )
{
	char* rc;
	if ( s == NULL )
	{
		rc = NULL;
	}
	else
	{
		uint32_t len;

		len = (uint32_t)strlen( s );

		rc = osport_malloc( len + 1 );
		if ( rc != NULL )
		{
			strcpy( rc, s );
		}
	}
	return rc;
}

/* *************************************************************************************************************************
 *
 * Debug Console
 *
 * *********************************************************************************************************************** */

/**
 * \brief	Write a debug line to the console.
 */
void osport_diag( const char* filename, int lineno, const char* fmt, va_list args )
{
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
	void* buff;
	DIAG_DECLARE_FUNCTION("osport_diag");

	buff = osport_malloc( 4096 );
	if ( buff != NULL )
	{
		vsnprintf( buff, 4096, fmt, args );
		DIAG_LOG_INFO( diag, ("%s:%d ] %s", filename, lineno, buff ) );
		free( buff );
	}
#endif
}

/* *************************************************************************************************************************
 *
 * Mutexes
 *
 * *********************************************************************************************************************** */

/* As per POSIX pthread_mutex_lock() */
int osport_mutex_lock( osport_mutex_t* t )
{
	return pthread_mutex_lock( (pthread_mutex_t*)t );
}

/* As per POSIX pthread_mutex_unlock() */
int osport_mutex_unlock( osport_mutex_t* t )
{
	return pthread_mutex_unlock( (pthread_mutex_t*)t );
}

/* As per POSIX pthread_mutex_init() */
int osport_mutex_init( osport_mutex_t* t, void* not_used )
{
	return pthread_mutex_init( (pthread_mutex_t*)t, NULL );
}

/* As per POSIX pthread_mutex_destroy() */
int osport_mutex_destroy( osport_mutex_t* t )
{
	return pthread_mutex_destroy( (pthread_mutex_t*)t );
}

/* *************************************************************************************************************************
 *
 * Conditional Vars
 *
 * *********************************************************************************************************************** */

/* As per POSIX pthread_cond_init() */
int osport_cond_init( osport_cond_t* t, void* not_used )
{
	return pthread_cond_init( (pthread_cond_t*)t, NULL );
}

/* As per POSIX pthread_cond_destroy() */
int osport_cond_destroy( osport_cond_t* cond )
{
	return pthread_cond_destroy( (pthread_cond_t*)cond );
}

/* As per POSIX pthread_cond_wait() */
int osport_cond_wait( osport_cond_t* cond, osport_mutex_t* mutex )
{
	return pthread_cond_wait( (pthread_cond_t*)cond, (pthread_mutex_t*)mutex );
}

/* As per POSIX pthread_cond_timedwait() */
int osport_cond_timedwait( osport_cond_t* cond, osport_mutex_t* mutex, const struct timespec* t )
{
	return pthread_cond_timedwait( (pthread_cond_t*)cond, (pthread_mutex_t*)mutex, t );
}

/* As per POSIX pthread_cond_signal() */
int osport_cond_signal( osport_cond_t* cond )
{
	return pthread_cond_signal( (pthread_cond_t*)cond );
}

/* As per POSIX pthread_cond_broadcast() */
int osport_cond_broadcast( osport_cond_t* cond )
{
	return pthread_cond_broadcast( (pthread_cond_t*)cond );
}

/* *************************************************************************************************************************
 *
 * Threads
 *
 * *********************************************************************************************************************** */

/* As per POSIX pthread_self() */
osport_thread_t osport_pthread_self( void )
{
	return (osport_thread_t)pthread_self();
}

/* As per POSIX pthread_create, except schedular is always SCHED_RR, priority comes from config file, scope is always
 * SYSTEM, and attributes are not supported */
int osport_pthread_create( osport_thread_t* p_thread, void* not_used, void*(*start_routine)(void* arg), void* param )
{
    pthread_attr_t th_attr;
    struct sched_param s_param;

    pthread_attr_init(&th_attr);
    pthread_attr_setschedpolicy(&th_attr, SCHED_RR );

    if ( thread_priority < 9U)
    {
		s_param.sched_priority = (sched_get_priority_min( SCHED_RR ) + (int32_t) thread_priority );
    }
    else
    {
		s_param.sched_priority = (sched_get_priority_max( SCHED_RR ) + ((int32_t) thread_priority - 24));
    }

    pthread_attr_setschedparam(&th_attr, &s_param);
    pthread_attr_setscope(&th_attr, PTHREAD_SCOPE_SYSTEM );

	return pthread_create( (pthread_t*)p_thread, &th_attr, start_routine, param );
}

/* As per POSIX pthread_detach() */
int osport_pthread_detach( osport_thread_t thread )
{
	return pthread_detach( (pthread_t*)thread );
}

/* *************************************************************************************************************************
 *
 * Sleeping
 *
 * *********************************************************************************************************************** */

/* As per POSIX sleep() */
unsigned int osport_sleep( unsigned int seconds )
{
	return sleep( seconds );
}

/* As per POSIX usleep() */
int osport_usleep( unsigned int useconds )
{
	return usleep( useconds );
}

/* *************************************************************************************************************************
 *
 * Startup/Shutdown
 *
 * *********************************************************************************************************************** */

/**
 * \brief	Initialize porting layer
 *
 * Read config file, setup diag, create heap pool. etc.
 *
 * \return	 -1 error, 0 okay
 */
int osport_init( void )
{
    char                    pool_name[ 32 ];
	uint32_t				pool_name_len;
	uint32_t				pool_size;
	uint32_t				pool_flags;
    SYSTEMCONFIG_HANDLE     cfg_file_handle;
    SYSTEM_STATUS           rc;

    DIAG_DECLARE_FUNCTION("osport_init");

	/* Setup DIAG */
	(void)DIAG_LOG_RegisterTraceSegment( "libupnp", 1024, NULL, &diag );
	//(void)DIAG_LOG_SetTraceSettings( diag, 0xFFFFFFFFU );
	rc = 0;

	/* Read config file */
	if ( rc == 0 )
	{
 	    if( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_OpenFile( CONFIG_FILE, &cfg_file_handle) ) )
	    {
			DIAG_LOG_ERROR( diag, ("Cannot open config file") );
			rc = -1;
		}
		else
		{
			pool_name_len = sizeof(pool_name);
			if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue(	cfg_file_handle,
																	"MEMORY_CONFIGURATION",
																	"POOL_NAME",
																	&pool_name_len,
																	pool_name ) ) )
			{
				DIAG_LOG_ERROR( diag, ("Failed to get memory configuration pool name") );
				rc = -1;
			}
			else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue(	cfg_file_handle,
																			"MEMORY_CONFIGURATION",
																			"POOL_SIZE",
																			&pool_size ) ) )
			{
				DIAG_LOG_ERROR( diag, ("Failed to get memory configuration pool size") );
				rc = -1;
			}
			else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue(	cfg_file_handle,
																			"MEMORY_CONFIGURATION",
																			"POOL_FLAGS",
																			&pool_flags ) ) )
			{
				DIAG_LOG_ERROR( diag, ("Failed to get memory configuration pool flags") );
				rc = -1;
			}
			else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue(	cfg_file_handle,
																			"THREAD_CONFIGURATION",
																			"PRIORITY",
																			&thread_priority ) ) )
			{
				DIAG_LOG_ERROR( diag, ("Failed to get thread priority flags") );
				rc = -1;
			}
			else
			{
				DIAG_LOG_INFO( diag, ("Finished reading configuration file") );
				rc = 0;
			}

			if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
			{
				DIAG_LOG_WARN( diag, ("Failed to close config file" ) );
				rc = -1;
			}
		}
	}

	/* Create heap pool */
	if ( rc == 0 )
	{
		if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_Init() ) )
		{
			DIAG_LOG_ERROR( diag, ("Failed to init memman api") );
			rc = -1;
		}
		else if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_MemoryPoolCreateP(	&memory_pool,
																		pool_name,
																		pool_flags,
																		NULL,
																		pool_size,
																		MEMMAN_API_MEMORY_POOL_NO_CHUNK,
																		0U ) ) )
		{
			DIAG_LOG_ERROR( diag, ("Failed to init memory pool") );
			rc = -1;
		}
		else
		{
			DIAG_LOG_INFO( diag, ("Created heap pool") );
			rc = 0;
		}
	}

	DIAG_LOG_INFO( diag, ("init rc = %d", rc) );
	return rc;
}

/**
 * \bug	not implemented
 */
void osport_term( void )
{
	DIAG_DECLARE_FUNCTION("osport_term");
	DIAG_LOG_ASSERT( diag, NULL );
}

/* *************************************************************************************************************************
 *
 * *********************************************************************************************************************** */


#endif
