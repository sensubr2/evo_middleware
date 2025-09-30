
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

#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>

#include "system_common.h"

#include "memman.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "osport.h"
#include "upnp_logs.h"
#include "upnpapi.h"

LINT_ERRORS_ONLY /* Exclude function with variable number of arguments (due to legacy code) from lint checking */
#include "ThreadPool.h"
LINT_RESTORE

/* ************************************************************************************************************************* 
 *
 * Globals
 *
 * *********************************************************************************************************************** */


/** 
 * \brief	Memory pool for this component 
 */
static MEMMAN_API_MemoryPoolHandle*		gUpnp_memory_pool = NULL;

/**
 * \brief	Fusion thread priority field (from .cfg)
 */
static uint32_t gThreadPriority = 5U;

/**
 * \brief   Start/stop osport counter
 */
static uint32_t 						init_count = 0u;
static SYSTEMUTIL_THR_Mutex_t			mutex_init_count = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* static methods used for SYSTEMUTIL*/
static int UPNP_Thread_PrintMsg(char *msg);
static int UPNP_Thread_PrintError(char *msg);

/* int type return code for SYSTEMUTIL functions */
static int osport_code_ret(const char * funcName, const SYSTEM_STATUS returnCode);

/* other static methods */
static void init_filter_params(UpnpFilterParams * filter_params);
static SYSTEM_STATUS osport_retrieve_threadpool_params( const SYSTEMCONFIG_HANDLE * cfg_file_handle);
static SYSTEM_STATUS osport_fill_tp_struct( const SYSTEMCONFIG_HANDLE * cfg_file_handle, char *pattern, ThreadPool * tp, uint32_t stacksize);

/*Fusion SYSTEMUTIL context*/
SYSTEMUTIL_CTX_Context g_UPNP_context = NULL;

/* NDS: CQ944700: start: UPNP product name filtering */
UpnpConfigFileData gConfFileData;
/* NDS: CQ944700: end */

/* ************************************************************************************************************************* 
 *
 * SYSTEMUTIL context
 *
 * *********************************************************************************************************************** */


/**  @brief DIAG function passed to SYSTEMUTIL for thread related messages.
 *   @param[in] msg.
 *   @return 0
 *
 */
static int UPNP_Thread_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("UPNP_Thread_PrintMsg");

    /* Keep lint happy */
    msg = msg;

    DIAG_LOG_INFO(diag_upnp, ("%s", msg));
    return 0;
}

/**  @brief DIAG function passed to SYSTEMUTIL for thread related error messages.
 *   @param[in] msg.
 *   @return 0
 *
 */
static int UPNP_Thread_PrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("UPNP_Thread_PrintError");

    /* Keep lint happy */
    msg = msg;

    DIAG_LOG_ERROR(diag_upnp, ("%s", msg));
    return 0;
}

/* *************************************************************************************************************************
 *
 * Heap
 *
 * *********************************************************************************************************************** */

/* As per POSIX malloc() - uses Fusion heap pool for this component */
void* osport_malloc( size_t size )
{
	return MEMMAN_API_AllocStaticP(gUpnp_memory_pool, (uint32_t)size );

}

/* As per POSIX calloc() - uses Fusion heap pool for this component */
void* osport_calloc( size_t nbelem, size_t size )
{
    return MEMMAN_API_CallocStaticP(gUpnp_memory_pool, (uint32_t)nbelem, (uint32_t) size);
}

/* As per POSIX realloc() - uses Fusion heap pool for this component */
void* osport_realloc( void* orig, size_t new_size )
{
	return MEMMAN_API_ReallocStaticP(gUpnp_memory_pool, orig, (uint32_t)new_size );
}

/* As per POSIX free() - uses Fusion heap pool for this component */
void osport_free( void* ptr )
{
	(void)MEMMAN_API_FreeStaticP( gUpnp_memory_pool, ptr );
	return;

}

/* As per POSIX strdup() - uses Fusion heap pool for this component */
char* osport_strdup( const char* s )
{
	char* rc = NULL;
	size_t len = 0U;


	if ( NULL != s )
	{
		len = strlen( s );

		rc = osport_malloc( len + 1U );
		if ( rc != NULL )
		{
			(void)strncpy( rc, s , len + 1U);
		}
	}
	return rc;
}


#if 0   /* NDS: CQ1045174: removed for CMC. */
/*get the size of unallocated memory in the pool*/
uint32_t osport_get_free_pool_size(void)
{
	uint32_t memsize = MEMMAN_API_GetMemorySizeP(gUpnp_memory_pool, MEMMAN_API_MemInfoPoolFreeSize);
	return memsize;
}
#endif


/* ************************************************************************************************************************* 
 *
 * Debug Console
 *
 * *********************************************************************************************************************** */

/**
 * \brief	Write a debug line to the console.
 */
void osport_diag( Upnp_LogLevel DLevel, const char* filename, int lineno, const char* fmt, va_list args )
{
#ifndef DIAG_RELEASE
	void* buff;
	DIAG_DECLARE_FUNCTION("osport_diag");

	buff = osport_malloc( 4096U );
	if ( buff != NULL )
	{
		(void)vsnprintf( buff, 4096U , fmt, args );

		switch(DLevel)
		{
		case UPNP_ALL:
		case UPNP_INFO:
			DIAG_LOG_INFO(diag_upnp,("%s:%d ] %s", filename, lineno, buff ));
			break;
		case UPNP_ERROR:
			DIAG_LOG_ERROR(diag_upnp,("%s:%d ] %s", filename, lineno, buff ));
			break;
		case UPNP_WARN:
			DIAG_LOG_WARN(diag_upnp,("%s:%d ] %s", filename, lineno, buff ));
			break;
		case UPNP_PARAMS:
			DIAG_LOG_PARAMS(diag_upnp,("%s:%d ] %s", filename, lineno, buff ));
			break;
		case UPNP_PACKET:
		case UPNP_EVENT:
			DIAG_LOG_EVENT(diag_upnp,("%s:%d ] %s", filename, lineno, buff ));
			break;
		case UPNP_CRITICAL:
			DIAG_LOG_FATAL(diag_upnp,("%s:%d ] %s", filename, lineno, buff ));
			break;
		}
		osport_free( buff );
	}
#else
	/* MISRA happy*/
	args = args;
#endif
}

/**
 * \brief	int type return code for SYSTEMUTIL functions
 */
int osport_code_ret(const char * funcName, const SYSTEM_STATUS returnCode)
{
	DIAG_DECLARE_FUNCTION(("osport_code_ret"));

	if(SYSTEM_STATUS_IS_OK(returnCode))
	{
		return 0;
	}
	else
	{
		UPNP_LOG_ERROR(("%s failed with:-%x-",funcName,returnCode));
		return -1;
	}

}

/* ************************************************************************************************************************* 
 *
 * Mutexes
 *
 * *********************************************************************************************************************** */

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexLock() */
int osport_mutex_lock( osport_mutex_t* t )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

	DIAG_DECLARE_FUNCTION(("osport_mutex_lock"));

	l_ret = SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)t );

	return osport_code_ret("SYSTEMUTIL_THR_MutexLock",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexUnlock() */
int osport_mutex_unlock( osport_mutex_t* t )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

	DIAG_DECLARE_FUNCTION(("osport_mutex_unlock"));

	l_ret = SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)t );

	return osport_code_ret("SYSTEMUTIL_THR_MutexUnlock",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexInit() */
int osport_mutex_init( osport_mutex_t* t, const SYSTEMUTIL_THR_MutexAttr_t *attr, SYSTEMUTIL_CTX_Context ctx)
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_MutexInit( (SYSTEMUTIL_THR_Mutex_t*)t, NULL, ctx);

	return osport_code_ret("SYSTEMUTIL_THR_MutexInit",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexDestroy() */
int osport_mutex_destroy( osport_mutex_t* t )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_MutexDestroy( (SYSTEMUTIL_THR_Mutex_t*)t );

	return osport_code_ret("SYSTEMUTIL_THR_MutexDestroy",l_ret);
}

/* *************************************************************************************************************************
 *
 * R/W mutexes (needs to be changed cf SYSTEMUTIL)
 *
 * *********************************************************************************************************************** */

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexLock() */
int osport_rwlock_rdlock( osport_rwlock_t* t )
{
    /*modify it when possible to allow multiple access for reading*/
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;
	DIAG_DECLARE_FUNCTION(("osport_rwlock_rdlock"));

	l_ret = SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)t );

	return osport_code_ret("SYSTEMUTIL_THR_MutexLock",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexLock() */
int osport_rwlock_wrlock( osport_rwlock_t* t )
{
    /*modify it when possible to allow multiple access for reading*/
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

	DIAG_DECLARE_FUNCTION(("osport_rwlock_wrlock"));

	l_ret = SYSTEMUTIL_THR_MutexLock( (SYSTEMUTIL_THR_Mutex_t *)t );

	return osport_code_ret("SYSTEMUTIL_THR_MutexLock",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexUnlock() */
int osport_rwlock_unlock( osport_rwlock_t* t )
{
    /*modify it when possible to allow multiple access for reading*/
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

	DIAG_DECLARE_FUNCTION(("osport_rwlock_unlock"));

	l_ret = SYSTEMUTIL_THR_MutexUnlock( (SYSTEMUTIL_THR_Mutex_t *)t );

	UPNP_LOG_FN_EXIT(l_ret);
	return osport_code_ret("SYSTEMUTIL_THR_MutexUnlock",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexInit() */
int osport_rwlock_init( osport_rwlock_t* t, const void* not_used , SYSTEMUTIL_CTX_Context ctx )
{
    /*modify it when possible to allow multiple access for reading*/
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_MutexInit( (SYSTEMUTIL_THR_Mutex_t*)t, NULL, ctx);

	return osport_code_ret("SYSTEMUTIL_THR_MutexInit",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_MutexDestroy() */
int osport_rwlock_destroy( osport_rwlock_t* t )
{
    /*modify it when possible to allow multiple access for reading*/
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_MutexDestroy( (SYSTEMUTIL_THR_Mutex_t*)t );

	return osport_code_ret("SYSTEMUTIL_THR_MutexDestroy",l_ret);
}

/* *************************************************************************************************************************
 *
 * Conditional Vars
 *
 * *********************************************************************************************************************** */

/* As per SYSTEMUTIL SYSTEMUTIL_THR_CondInit() */
int osport_cond_init( osport_cond_t* t, const void* not_used )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_CondInit( (SYSTEMUTIL_THR_Cond_t *)t, NULL );

	return osport_code_ret("SYSTEMUTIL_THR_CondInit",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_CondDestroy() */
int osport_cond_destroy( osport_cond_t* cond )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_CondDestroy( (SYSTEMUTIL_THR_Cond_t*)cond );

	return osport_code_ret("SYSTEMUTIL_THR_CondDestroy",l_ret);

}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_CondWait() */
int osport_cond_wait( osport_cond_t* cond, osport_mutex_t* mutex )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

	UPNP_LOG_FN_ENTRY("osport_cond_wait");

	l_ret = SYSTEMUTIL_THR_CondWait( (SYSTEMUTIL_THR_Cond_t*)cond, (SYSTEMUTIL_THR_Mutex_t*)mutex );

	UPNP_LOG_FN_EXIT(l_ret);
	return osport_code_ret("SYSTEMUTIL_THR_CondWait",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_CondTimedWait() */
int osport_cond_timedwait( osport_cond_t* cond, osport_mutex_t* mutex, const struct timespec* t )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;
	int ret = 0;

	/* MISRA */
	ret = ret;

	l_ret = SYSTEMUTIL_THR_CondTimedWait( (SYSTEMUTIL_THR_Cond_t *)cond, (SYSTEMUTIL_THR_Mutex_t*)mutex, t );

	ret = ((l_ret == SYSTEMUTIL_STATUS_OK)? 0 : -1);
	return ret;
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_CondSignal() */
int osport_cond_signal( osport_cond_t* cond )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;
	UPNP_LOG_FN_ENTRY("osport_cond_signal");

	l_ret = SYSTEMUTIL_THR_CondSignal( (SYSTEMUTIL_THR_Cond_t *)cond );

	UPNP_LOG_FN_EXIT(l_ret);
	return osport_code_ret("SYSTEMUTIL_THR_CondSignal",l_ret);
}

/* As per SYSTEMUTIL SYSTEMUTIL_THR_CondBroadcast() */
int osport_cond_broadcast( osport_cond_t* cond )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;
	UPNP_LOG_FN_ENTRY("osport_cond_broadcast");

	l_ret = SYSTEMUTIL_THR_CondBroadcast( (SYSTEMUTIL_THR_Cond_t *)cond );

	UPNP_LOG_FN_EXIT(l_ret);
	return osport_code_ret("SYSTEMUTIL_THR_CondBroadcast",l_ret);
}

/* ************************************************************************************************************************* 
 *
 * Threads
 *
 * *********************************************************************************************************************** */

/* As per POSIX pthread_self() */
osport_thread_t osport_pthread_self( void )
{
	return SYSTEMUTIL_THR_Self();
}

/* Initialize a thread attributes object with default values */
int osport_attr_init(osport_thread_t * thread)
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_InitThreadParam((SYSTEMUTIL_THR_Thread_t *) thread);
	return osport_code_ret("osport_init_thread_params", l_ret);
}


#ifndef STBS
int osport_attr_setstacksize (osport_thread_t *thread, uint32_t stack_size)
{

	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_SetStackSize( (osport_thread_t *) thread, stack_size);

	return osport_code_ret("SYSTEMUTIL_THR_SetStackSize",l_ret);

}
#endif


int osport_thread_create( osport_thread_t* thread, uint32_t stacksize, char *threadName, start_routine Fun, void* param )
{
    static int l_j = 0;
    char threadFullName[255]="";
    SYSTEM_STATUS l_ret = SYSTEMUTIL_STATUS_OK;

	UPNP_LOG_FN_ENTRY("osport_thread_create");

	/* set the priority and stacksize */
	thread->prio = gThreadPriority;
	thread->stacksize = stacksize;

	(void)snprintf(threadFullName, sizeof(threadFullName), "%s_%d", threadName, ++l_j);

    UPNP_LOG_INFO(("thread to be created = %#x thrName = %s", thread, threadFullName ));


	l_ret = SYSTEMUTIL_THR_Create( thread, threadFullName, Fun, param, g_UPNP_context);
	if (l_ret != SYSTEMUTIL_STATUS_OK)
	{
		UPNP_LOG_FATAL(("Thread cannot be created, error code = %d", l_ret));
	}


	return osport_code_ret("osport_thread_create",l_ret);
}

/* As per POSIX pthread_detach() */
int osport_thread_set_joinable_state( osport_thread_t * thread )
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_SetDetachState( thread, SYSTEMUTIL_THR_STATE_JOINABLE);
	return osport_code_ret("osport_thread_set_joinable_state", l_ret);
}

/* As per POSIX pthread_join() */
int osport_thread_join( osport_thread_t * thread, void **thread_return)
{
	SYSTEM_STATUS l_ret = SYSTEMUTIL_THR_Join( thread, (void **)thread_return);
	return osport_code_ret("SYSTEMUTIL_THR_Join", l_ret);
}

int osport_initialize_thread(void)
{
    int ret = 0;

#if defined(WIN32_OLD) && defined(PTW32_STATIC_LIB)
    ret = !pthread_win32_thread_attach_np();
#endif

    return ret;
}

int g_thread_status = 0;

int osport_cleanup_thread(void)
{
    int ret = 0;

#if defined(WIN32_OLD) && defined(PTW32_STATIC_LIB)
    ret = !pthread_win32_thread_detach_np();
#endif

    SYSTEMUTIL_THR_Exit((void*)&g_thread_status);

    return ret;
}


#if 0
/* ************************************************************************************************************************* 
 *
 * Time
 *
 * *********************************************************************************************************************** */

int osport_ftime(struct osport_timeb *tp)
{
	memset(tp , 0, sizeof(*tp));
	return 0;
}
#endif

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
	char					pool_name[ 32 ];
	uint32_t				pool_name_len;
	uint32_t				pool_size = 0u;
	uint32_t				pool_flags = 0u;
	SYSTEMCONFIG_HANDLE     cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	int                     rc = -1;
	SYSTEM_STATUS           ret = SYSTEMUTIL_STATUS_OK;

	DIAG_DECLARE_FUNCTION("osport_init");

	SYSTEMUTIL_THR_MutexLock(&mutex_init_count);
	/* if it's the first init */
	if (init_count != 0u)
	{
		/* we need to count how many "client" we have */
		init_count++;
		SYSTEMUTIL_THR_MutexUnlock(&mutex_init_count);
		return 0;
	}
	SYSTEMUTIL_THR_MutexUnlock(&mutex_init_count);

	/* Setup DIAG */
	ret = DIAG_LOG_Init();
	if (!SYSTEM_STATUS_IS_OK(ret))
	{
		DIAG_LOG_FN_ENTRY(diag_upnp);
		DIAG_LOG_FATAL( diag_upnp, ("Failed to initialized DIAG: %#x.", ret));
		return -1;
	}

#ifndef DIAG_RELEASE
	ret = DIAG_LOG_RegisterTraceSegment( "UPNP", (uint32_t)strlen("UPNP"), NULL, &diag_upnp );
#endif

	if( (ret == DIAG_LOG_STATUS_AEXIST_FAILURE)  ||
		(ret == DIAG_LOG_STATUS_VERSION_FAILURE) ||
		(ret == DIAG_LOG_STATUS_ADONE_FAILURE) )
	{
		/* Success */
		DIAG_LOG_FN_ENTRY(diag_upnp);
		DIAG_LOG_WARN( diag_upnp, ("DIAG is working in UPNP : %#x.", ret));
	}
	else if (ret == DIAG_LOG_STATUS_SUCCESS)
	{
		DIAG_LOG_FN_ENTRY(diag_upnp);
		/* Success */
		DIAG_LOG_INFO(diag_upnp,("DIAG is correctly working in UPNP."));
	}
	else
	{
		printf("Failed to initialized DIAG: %#x.", ret);
		return -1;
	}

	ret = DIAG_LOG_SetTraceSettings( diag_upnp, (
			(uint32_t)DIAG_CMN_TRACE_FATAL	   | \
			(uint32_t)DIAG_CMN_TRACE_ERROR     | \
			(uint32_t)DIAG_CMN_TRACE_INFO      | \
			(uint32_t)DIAG_CMN_TRACE_WARN      | \
			(uint32_t)DIAG_CMN_TRACE_FN_ENTRY  | \
			(uint32_t)DIAG_CMN_TRACE_FN_EXIT   | \
			(uint32_t)DIAG_CMN_TRACE_EVENT     | \
			(uint32_t)DIAG_CMN_TRACE_PARAMS    | \
			(uint32_t)DIAG_CMN_TRACE_RETURN   ) );
	if (!SYSTEM_STATUS_IS_OK(ret))
	{
		printf("Failed to set the trace setting of DIAG: %#x.", ret);
	}

	/* Read config file */
	ret = SYSTEMCONFIG_Init();
	if (!SYSTEM_STATUS_IS_OK( ret ))
	{
		UPNP_LOG_FATAL(("Cannot init SYSTEMCONFIG: %#x", ret));
		UPNP_LOG_FN_EXIT(-1);
		return -1;
	}

	if( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_OpenFile( CONFIG_FILE, &cfg_file_handle) ) )
	{
		UPNP_LOG_ERROR(("Cannot open config file"));
		cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
		goto end;
	}

	init_filter_params(&gConfFileData.filter_params);

	pool_name_len = sizeof(pool_name);
	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue(	cfg_file_handle,
			"MEMORY_CONFIGURATION",
			"POOL_NAME",
			&pool_name_len,
			pool_name ) ) )
	{
		UPNP_LOG_ERROR(("Failed to get memory configuration pool name"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
			"MEMORY_CONFIGURATION",
			"POOL_SIZE",
			&pool_size ) ) )
	{
		UPNP_LOG_ERROR(("Failed to get memory configuration pool size"));
		goto end;
	}

	if( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
			"MEMORY_CONFIGURATION",
			"POOL_FLAGS",
			&pool_flags ) ) )
	{
		UPNP_LOG_ERROR(("Failed to get memory configuration pool flags"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( osport_retrieve_threadpool_params( &cfg_file_handle) ) )
	{
		UPNP_LOG_ERROR(("Failed to get threadpool config"));
		goto end;
	}

	if( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetBooleanValue( cfg_file_handle,
			"PRODUCTNAME_FILTERING",
			"FILTERING_ENABLED",
			&gConfFileData.filter_params.enabled) ) )
	{
		UPNP_LOG_ERROR(("Failed to get Filtering boolean"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue(	cfg_file_handle,
			"PRODUCTNAME_FILTERING",
			"PRODUCTNAME_FILTER",
			&gConfFileData.filter_params.filter_length,
			gConfFileData.filter_params.filter_name) ) )
	{
		UPNP_LOG_ERROR(("Failed to get PRODUCTNAME_FILTER from config file"));
		goto end;
	}

	/* filter name should be null-terminated string */
	if(gConfFileData.filter_params.filter_length < sizeof(gConfFileData.filter_params.filter_name))
	{
		gConfFileData.filter_params.filter_name[gConfFileData.filter_params.filter_length] = '\0';
	}

	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue(	cfg_file_handle,
			"PRODUCTNAME_FILTERING",
			"PRODUCTNAME",
			&gConfFileData.filter_params.productname_length,
			gConfFileData.filter_params.productname) ) )
	{
		UPNP_LOG_ERROR(("Failed to get PRODUCTNAME from config file"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
			"PORT_CONFIGURATION",
			"UPNP_PORT_NO",
			&gConfFileData.miniserver_port) ) )
	{
		UPNP_LOG_ERROR(("Failed to get UPNP_PORT_NO from config file"));
		goto end;
	}
	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
			"PORT_CONFIGURATION",
			"UPNP_DISC_PORT_NO",
			&gConfFileData.ssdp_port) ) )
	{
		UPNP_LOG_ERROR(("Failed to get from UPNP_DISC_PORT_NO config file"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
			"TIMEOUTS",
			"HTTP_DOWNLOAD_TIMEOUT",
			&gConfFileData.http_download_timeout) ) )
	{
		UPNP_LOG_ERROR(("Failed to get HTTP_DOWNLOAD_TIMEOUT from config file"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
	{
		UPNP_LOG_ERROR(("Failed to close config file"));
		goto end;
	}

	/* Create heap pool */
	if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_Init() ) )
	{
		UPNP_LOG_ERROR(("Failed to init memman api"));
		goto end;
	}

	if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_MemoryPoolCreateP( &gUpnp_memory_pool,
			pool_name,
			pool_flags,
			NULL,
			pool_size,
			MEMMAN_API_MEMORY_POOL_NO_CHUNK,
			0U ) ) )
	{
		UPNP_LOG_ERROR(("Failed to init memory pool"));
		goto end;
	}

	if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&g_UPNP_context,
			(SYSTEMUTIL_CTX_AllocMemFunc)osport_malloc,
			(SYSTEMUTIL_CTX_FreeMemFunc)osport_free,
			(SYSTEMUTIL_CTX_PrintMsgFunc)UPNP_Thread_PrintMsg,
			(SYSTEMUTIL_CTX_PrintErrFunc)UPNP_Thread_PrintError)) )
	{
		UPNP_LOG_ERROR(("Failed in SYSTEMUTIL_CTX_ContextCreate"));
	}
	else
	{
		UPNP_LOG_INFO(("Created heap pool and SYSTEMUTIL context"));
		SYSTEMUTIL_THR_MutexLock(&mutex_init_count);
		init_count++;
		SYSTEMUTIL_THR_MutexUnlock(&mutex_init_count);
		rc = 0;
	}

end:
	/*misra*/
	diag_upnp = diag_upnp;

	/*if an error happened in the sequence */
	if(rc == -1)
	{
		(void) SYSTEMUTIL_CTX_ContextDestroy(g_UPNP_context);
		(void) MEMMAN_API_MemoryPoolDestroyP(gUpnp_memory_pool);
		(void) DIAG_LOG_UnregisterTraceSegment(diag_upnp);
		(void) DIAG_LOG_Term();

		if(cfg_file_handle != SYSTEMCONFIG_HANDLE_INVALID)
		{
			(void)SYSTEMCONFIG_CloseFile( cfg_file_handle);
		}

		(void) SYSTEMCONFIG_Term();
	}

	UPNP_LOG_FN_EXIT(rc);
	return rc;
}

/**
 * \brief	Terminate porting layer
 *
 * Terminate diag, destroy heap pool. etc.
 *
 */
void osport_term( void )
{
	SYSTEMUTIL_THR_MutexLock(&mutex_init_count);
	if (init_count == 0u)
	{
		/* do nothing, term already called */
		SYSTEMUTIL_THR_MutexUnlock(&mutex_init_count);
		return;
	}

	if (init_count == 1u)
	{
		(void)DIAG_LOG_UnregisterTraceSegment(diag_upnp);

		(void)DIAG_LOG_Term();

		(void)SYSTEMUTIL_CTX_ContextDestroy(g_UPNP_context);

		(void)SYSTEMCONFIG_Term();

		(void)MEMMAN_API_MemoryPoolDestroyP( gUpnp_memory_pool );

		(void)MEMMAN_API_Term();

		init_count = 0u;
	}
	else
	{
		init_count--;
	}
	SYSTEMUTIL_THR_MutexUnlock(&mutex_init_count);
}

bool osport_isInitialized(void)
{
    bool isOsPortInitilized = FALSE;
    if(init_count > 0)
    {
        isOsPortInitilized = TRUE;
    }
    return isOsPortInitilized;
}

static void init_filter_params(UpnpFilterParams * filter_params)
{
	/* initialise the filter params */
	filter_params->filter_length = sizeof(filter_params->filter_name);
	(void)memset(filter_params->filter_name, 0, (size_t) filter_params->filter_length);

	/* initialise the productname params */
	filter_params->productname_length = sizeof(filter_params->productname);
	(void)memset(filter_params->productname, 0, (size_t) filter_params->productname_length);
}

static SYSTEM_STATUS osport_retrieve_threadpool_params( const SYSTEMCONFIG_HANDLE * cfg_file_handle)
{
	uint32_t l_stacksize = 0U;
	char pattern[3][50];
	SYSTEM_STATUS l_ret = SYSTEMCONFIG_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("osport_retrieve_threadpool_params");

	(void)snprintf(pattern[0], sizeof(pattern[0]), "UPNP_SENDPOOL");
	(void)snprintf(pattern[1], sizeof(pattern[1]), "UPNP_RECVPOOL");
	(void)snprintf(pattern[2], sizeof(pattern[2]), "UPNP_MINISERVERPOOL");


	l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle,"SYSTEMUTIL_THREAD", "UPNP_THREAD_STACKSIZE", &l_stacksize);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("Failed to get stack size flags"));
		goto end;
	}

	l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle,"SYSTEMUTIL_THREAD", "UPNP_THREAD_PRIO", &gThreadPriority);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("Failed to get thread priority flags"));
		goto end;
	}

	l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle,"SYSTEMUTIL_THREAD", "UPNP_DEFAULT_MAX_JOBS_TOTAL", &gDefaultMaxJobsTotal);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("Failed to get default max jobs total flags"));
		goto end;
	}

	l_ret = osport_fill_tp_struct(cfg_file_handle, pattern[0], &gSendThreadPool, l_stacksize);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("can't get threading config for SendThreadPool"));
		goto end;
	}


	l_ret = osport_fill_tp_struct(cfg_file_handle, pattern[1], &gRecvThreadPool, l_stacksize);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("can't get threading config for RecvThreadPool"));
		goto end;
	}


	l_ret = osport_fill_tp_struct(cfg_file_handle, pattern[2], &gMiniServerThreadPool, l_stacksize);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("can't get threading config for MiniserverThreadPool"));
		goto end;
	}

end:

	UPNP_LOG_FN_EXIT(l_ret);
	return l_ret;
}


static SYSTEM_STATUS osport_fill_tp_struct( const SYSTEMCONFIG_HANDLE * cfg_file_handle, char *pattern, ThreadPool * tp, uint32_t stacksize)
{

	SYSTEM_STATUS l_ret = SYSTEMCONFIG_STATUS_NOT_OK;
	uint32_t integer = 0U;
	char string_name[ 32 ]="";
	char match_pattern[256]="";
	uint32_t string_len = 0U;

    DIAG_DECLARE_FUNCTION("osport_fill_tp_struct");


    /* first, clear the threadpool */
    (void)memset(tp,0, sizeof(ThreadPool));

    /* then, init the attributes */
    (void)TPAttrInit(&tp->attr);

	(void)snprintf(match_pattern, sizeof(match_pattern), "%s_THREAD_NAME", pattern);
	string_len = sizeof(string_name);


	l_ret = SYSTEMCONFIG_GetStringValue( *cfg_file_handle, "SYSTEMUTIL_THREAD", match_pattern, &string_len, string_name);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("Failed to get thread name"));
		goto end;
	}
	(void)NDS_TPAttrSetThreadName(&tp->attr, string_name);

	(void)snprintf(match_pattern, sizeof(match_pattern), "%s_JOBS_PER_THREAD", pattern);

	l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle, "SYSTEMUTIL_THREAD", match_pattern, &integer);
	if( !SYSTEM_STATUS_IS_OK(l_ret))
	{
		UPNP_LOG_ERROR(("Failed to get jobs_per_threads value"));
		goto end;
	}

	(void)TPAttrSetJobsPerThread(&tp->attr, (int) integer);

	UPNP_LOG_INFO(("for tp %s, jobsperthread = %d", tp->name, tp->attr.jobsPerThread));


	(void)snprintf(match_pattern, sizeof(match_pattern), "%s_THREAD_NUMBER", pattern);

	l_ret = SYSTEMCONFIG_GetIntegerValue( *cfg_file_handle, "SYSTEMUTIL_THREAD", match_pattern, &integer);
	if( !SYSTEM_STATUS_IS_OK(l_ret) )
	{
		UPNP_LOG_ERROR(("Failed to get the number of threads"));
		goto end;
	}

	(void)TPAttrSetMaxThreads(&tp->attr, (int) integer);

	UPNP_LOG_INFO(("for tp %s, maxthread = %d", tp->name, tp->attr.maxThreads));

	/* copy the stacksize */
	(void)TPAttrSetStackSize(&tp->attr, (size_t)stacksize);

end:

	UPNP_LOG_FN_EXIT(l_ret);
	return l_ret;

}


/* ************************************************************************************************************************* 
 *
 * *********************************************************************************************************************** */



