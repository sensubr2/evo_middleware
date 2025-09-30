
#include <diag_log.h>
#include <memman_api.h>
#include <systemtime.h>
#include <systemutil_thread.h>
#include <systemutil_ctx.h>
#include <systemconfig.h>
#include <ssl_api.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/crypto.h>

#define K_SSL_STRING_NAME               "SSL"
#define K_SSL_CONFIG_FILE_NAME          "ssl.cfg"
#define K_MEMORY_POOL_SECTION_NAME      "MEMORY_CONFIGURATION"

#define ENABLE_MULTI_THREAD_SUPPORT 
#define SSL_USE_MALLOC

static void * ssl_malloc(size_t size);
static void *ssl_realloc(void *ptr, size_t size);
static void ssl_free(void * ptr);
static int SSL_PrintMsg (char *aMsg);
static int SSL_PrintError (char *aMsg);

SYSTEM_STATUS SSL_API_Term(void);
SYSTEM_STATUS SSL_API_Init(void);



#ifdef ENABLE_MULTI_THREAD_SUPPORT
static SYSTEMUTIL_CTX_Context       SSl_systemutil_context = NULL; /* A general SYSTEMUTIL context for threads */
static SYSTEMUTIL_THR_Mutex_t       *g_ssl_crypto_mutex = NULL;
static long *lock_count = NULL;
#endif /*ENABLE_MULTI_THREAD_SUPPORT*/

DIAG_LOG_uiSegmentId_t                  g_ssl_seg_id;
MEMMAN_API_MemoryPoolHandle             *g_ssl_pool=NULL;
static SYSTEMUTIL_THR_Mutex_t           g_ssl_init_mutex =SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static uint32_t g_ssl_init_counter = 0U;

#ifdef ENABLE_MULTI_THREAD_SUPPORT
SYSTEM_STATUS   SSL_Thread_Setup(void);
void            SSL_Thread_Cleanup(int num_locks);
void            SSL_Crypto_Lock_CB(int mode, int type, const char *file,int line);
unsigned long   SSL_Get_ThreadID_CB(void);
int             SSL_PrintMsg (char *aMsg) ;
int             SSL_PrintError (char *aMsg) ;
#endif /*ENABLE_MULTI_THREAD_SUPPORT*/


int g_count=0;
int g_size=0;
int nb_size[6] = {0,0,0,0,0,0};
int g_categ[6]= {10,100,1000,10000,100000,1000000};


#ifndef SSL_USE_MALLOC
static SYSTEM_STATUS ssl_pool_init(void)
{
    char                    l_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t                l_pool_name_len = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t                l_pool_size = 0U;
    uint32_t                l_pool_flags = 0U;
    SYSTEMCONFIG_HANDLE     l_handle;
    SYSTEM_STATUS           l_st = SSL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("ssl_pool_init");
    
    if (SYSTEMCONFIG_OpenFile(K_SSL_CONFIG_FILE_NAME, &l_handle)
            != SYSTEMCONFIG_STATUS_OK)
    {
        DIAG_LOG_FATAL(g_ssl_seg_id, ("Cannot open config file"));
    }
    else
    {
        if (SYSTEMCONFIG_GetStringValue(
                l_handle,
                K_MEMORY_POOL_SECTION_NAME,
                "POOL_NAME",
                &l_pool_name_len,
                l_pool_name) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_ssl_seg_id, ("Cannot read pool name"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(
                l_handle,
                K_MEMORY_POOL_SECTION_NAME,
                "POOL_SIZE",
                &l_pool_size ) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_ssl_seg_id, ("Cannot read pool size"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(
                l_handle,
                K_MEMORY_POOL_SECTION_NAME,
                "POOL_FLAGS",
                &l_pool_flags ) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_ssl_seg_id, ("Cannot read pool flags"));
        }
        else if (SYSTEMCONFIG_CloseFile(l_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_FATAL(g_ssl_seg_id, ("Cannot close config file"));
        }
        else
        {
            (void)MEMMAN_API_Init();
            
            if (MEMMAN_API_MemoryPoolCreateP(
                            &g_ssl_pool,
                            l_pool_name,
                            l_pool_flags,
                            NULL,
                            l_pool_size,
                            MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                            0U )!= MEMMAN_API_STATUS_OK)
            {
                DIAG_LOG_FATAL(g_ssl_seg_id,("SSL_API_Init NOK, MEMMAN pb"));
            }
            else
            {
                l_st = SSL_API_STATUS_OK;
            }
        }
    }   

    return l_st;
}

#endif

static void * ssl_malloc(size_t size)
{
#ifdef SSL_USE_MALLOC
	return malloc(size);
#else
    int l_i;
    g_count++;
    for(l_i=0;l_i<6;l_i++)
    {
        if (size<=g_categ[l_i])
        {
            nb_size[l_i]++;
            if (l_i>=3)
            {
                printf("BIG SIZE =%d\n",size);
            }
            break;
        }
    }
    /*return malloc(size);*/
    g_size +=size;
    if (g_count % 50 == 49 )
    {
        for(l_i=0;l_i<6;l_i++)
        {
            printf("categ[%d]=%d ",l_i,nb_size[l_i]);
        }
        printf("\ntotal=%d (count=%d)\n",g_size,g_count);
    printf(
        "00.MEMMAN_API_MemInfoPoolFreeSize=%d\n",
        MEMMAN_API_GetMemorySizeP( g_ssl_pool, MEMMAN_API_MemInfoPoolFreeSize ) );

        }
	return MEMMAN_API_AllocStaticP( g_ssl_pool, (uint32_t) size );
#endif   

    
}

static void *ssl_realloc(void *ptr, size_t size)
{

#ifdef SSL_USE_MALLOC
    return realloc(ptr,size);
#else 
    return MEMMAN_API_ReallocStaticP( g_ssl_pool, ptr, (uint32_t) size);
#endif 
}

static void ssl_free(void * ptr)
{
#ifdef SSL_USE_MALLOC
    free(ptr);
    return;
#else	
	if (ptr != NULL)
	{
		(void)MEMMAN_API_FreeStaticP( g_ssl_pool, ptr);
	}
#endif 
}

/*-------------------------------------------------------*/
static int SSL_PrintMsg (char *aMsg) 
{

  DIAG_DECLARE_FUNCTION("SSL_PrintMsg");

  DIAG_LOG_INFO (g_ssl_seg_id,("%s", aMsg));
  return 0;
}

/*-------------------------------------------------------*/
static int SSL_PrintError (char *aMsg) 
{
  DIAG_DECLARE_FUNCTION("SSL_PrintError");

  DIAG_LOG_ERROR (g_ssl_seg_id,("%s", aMsg));

  return 0;
}


#ifdef ENABLE_MULTI_THREAD_SUPPORT

void SSL_Crypto_Lock_CB(int mode, int type, const char *file,int line)
{
    DIAG_DECLARE_FUNCTION("SSL_Crypto_Lock_CB");


#if 0
    DIAG_LOG_INFO(g_ssl_seg_id,("SSL_Crypto_Lock_CB Thread:[%4d] LOCK_Type:[%s] Lock:[%s] mode:[%s] File:[%s] Line:[%d]"
		, CRYPTO_thread_id()
		, CRYPTO_get_lock_name(type)
		, (mode&CRYPTO_LOCK)?"LOCK":"UNLOCK"
		, (mode&CRYPTO_READ)?"READ":"WRITE"
		, file
		,line));


    printf ("\n SSL_Crypto_Lock_CB Thread:[%4d] LOCK_Type:[%s] Lock:[%s] mode:[%s] File:[%s] Line:[%d]"
		, CRYPTO_thread_id()
		, CRYPTO_get_lock_name(type)
		, (mode&CRYPTO_LOCK)?"LOCK":"UNLOCK"
		, (mode&CRYPTO_READ)?"READ":"WRITE"
		, file
		,line);
#endif 

	if (mode & CRYPTO_LOCK)
	{
		(void)SYSTEMUTIL_THR_MutexLock(&(g_ssl_crypto_mutex[type]));
		lock_count[type]++;
	}
	else
	{
       (void)SYSTEMUTIL_THR_MutexUnlock(&(g_ssl_crypto_mutex[type]));
		if (lock_count[type])
		{
			lock_count[type]--;
		}
	}
}

	

unsigned long SSL_Get_ThreadID_CB(void)
{
	unsigned long ThreadID;
    DIAG_DECLARE_FUNCTION("SSL_Get_ThreadID_CB");

	ThreadID=(unsigned long)SYSTEMUTIL_THR_GetTid();
#if 0

    DIAG_LOG_INFO(g_ssl_seg_id,("SSL_Get_ThreadID_CB TID[%lu]", ThreadID));

    printf("\nSSL_Get_ThreadID_CB TID[%lu]", ThreadID);
#endif 

	return(ThreadID);
}


void SSL_Thread_Cleanup(int num_locks)
{
	int i;

    DIAG_DECLARE_FUNCTION("SSL_Thread_Cleanup");

	CRYPTO_set_locking_callback(NULL);
	CRYPTO_set_id_callback(NULL);

	for (i=0; i<num_locks; i++)
	{
		SYSTEMUTIL_THR_MutexDestroy(&(g_ssl_crypto_mutex[i]));
   	    DIAG_LOG_INFO(g_ssl_seg_id,("SSL_Thread_Cleanup MutexDestroy[%d] Lock_count[%8ld]:Lock_Type[%s]",i ,lock_count[i] ,CRYPTO_get_lock_name(i) ));
	}

	if (g_ssl_crypto_mutex)
	{
		OPENSSL_free(g_ssl_crypto_mutex);
		g_ssl_crypto_mutex = NULL;
	}

	if (lock_count)
	{
		OPENSSL_free(lock_count);
		lock_count = NULL;
	}
}



SYSTEM_STATUS SSL_Thread_Setup(void)
{
	int i = 0;
	SYSTEM_STATUS status = SSL_API_STATUS_OK;
	int Crypto_num_lock =0;

    DIAG_DECLARE_FUNCTION("SSL_Thread_Setup");

	Crypto_num_lock= CRYPTO_num_locks();

    DIAG_LOG_INFO(g_ssl_seg_id,("SSL_Thread_Setup INFO: Crypto_num_lock:[%d]", Crypto_num_lock));

	g_ssl_crypto_mutex=OPENSSL_malloc(Crypto_num_lock * sizeof(SYSTEMUTIL_THR_Mutex_t));
	if (g_ssl_crypto_mutex == NULL)
	{
    	DIAG_LOG_ERROR(g_ssl_seg_id,("SSL_Thread_Setup NOK: MALLOC FAILS for ssl_crypto_mutex"));
		status = SSL_API_STATUS_FAILURE;
	}
	else 
	{
		lock_count = OPENSSL_malloc(Crypto_num_lock * sizeof(long));
		if (lock_count == NULL)
		{
	    	DIAG_LOG_ERROR(g_ssl_seg_id,("SSL_Thread_Setup NOK: MALLOC FAILS for lock_count"));
			status = SSL_API_STATUS_FAILURE;
		}
		else
		{
			for (i=0; i<Crypto_num_lock; i++)
			{
				SYSTEM_STATUS l_status = SSL_API_STATUS_OK;

				lock_count[i]=0;

				l_status = SYSTEMUTIL_THR_MutexInit (&(g_ssl_crypto_mutex[i]),NULL, SSl_systemutil_context);
				if (l_status!= SYSTEMUTIL_STATUS_OK)
				{
		            DIAG_LOG_ERROR(g_ssl_seg_id,("SSL_Thread_Setup NOK, SYSTEMUTIL_THR_MutexInit[%d] FAILS for Crypto_num_lock:[%d] ret_status:[%x]", i, Crypto_num_lock, status));

					status = SSL_API_STATUS_FAILURE;
					break;
				}
				else
				{
		            DIAG_LOG_INFO(g_ssl_seg_id,("SSL_Thread_Setup NOK, SYSTEMUTIL_THR_MutexInit[%d] SUCCESS for Crypto_num_lock:[%d] ret_status:[%x]", i, Crypto_num_lock, status));
				}

			}

			if (status == SSL_API_STATUS_OK)
			{
			    DIAG_LOG_INFO(g_ssl_seg_id,("SSL_Thread_Setup INFO: SSL_Thread_Setup OK"));

				CRYPTO_set_id_callback(SSL_Get_ThreadID_CB);
				CRYPTO_set_locking_callback(SSL_Crypto_Lock_CB);
			}
		}
	}

	if (status == SSL_API_STATUS_FAILURE)
	{
	    DIAG_LOG_ERROR(g_ssl_seg_id,("SSL_Thread_Setup NOK: SSL_Thread_Cleanup"));

		SSL_Thread_Cleanup(i); /* SSL_Thread_Setup fails - Free Resource & Destroy created locks (i) */
	}

	return status;
}


#endif /* ENABLE_MULTI_THREAD_SUPPORT */


SYSTEM_STATUS SSL_API_Init(void)
{
    SYSTEM_STATUS               l_st;
    SYSTEM_STATUS               return_status = SSL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("SSL_API_Init");

     (void)SYSTEMUTIL_THR_MutexLock(&g_ssl_init_mutex);

    if (g_ssl_init_counter == 0U)
    {
         l_st = DIAG_LOG_Init();
        l_st = DIAG_LOG_RegisterTraceSegment("SSL",3,(DIAG_CMN_tRPCTable_t*)NULL,&g_ssl_seg_id);
        l_st = DIAG_LOG_FormatTraceSegment(g_ssl_seg_id, "SSL", "API", "%a %x");

#ifndef SSL_USE_MALLOC
        if ( ssl_pool_init() != SSL_API_STATUS_OK )
        {
            DIAG_LOG_FATAL(g_ssl_seg_id,("SSL_API_Init NOK, ssl_pool_init pb"));
       }
#endif		
        if ( !CRYPTO_set_mem_functions(
                ssl_malloc,
                ssl_realloc,
                ssl_free ) )
        {
            DIAG_LOG_WARN(g_ssl_seg_id,("SSL_API_Init NOK, CRYPTO_set_mem_functions pb (Not necessary an error)"));
        }
		else
		{
	        l_st = l_st; /* to avoid warnings */

	        {
	           SSL_load_error_strings();
	            (void)SSL_library_init();
	        }

#ifdef ENABLE_MULTI_THREAD_SUPPORT
            l_st = SYSTEMUTIL_CTX_ContextCreate (&SSl_systemutil_context,
	                                                           ssl_malloc, (SYSTEM_STATUS (*)(void*))ssl_free, SSL_PrintMsg, SSL_PrintError);
	        if (!SYSTEM_STATUS_IS_OK (l_st)) 
			{
		            DIAG_LOG_FATAL(g_ssl_seg_id,("SSL_API_Init NOK, SYSTEMUTIL_CTX_ContextCreate FAILS status:[%x]", l_st));
			}
			else if (!SYSTEM_STATUS_IS_OK (SSL_Thread_Setup()))
			{
		            DIAG_LOG_FATAL(g_ssl_seg_id,("SSL_API_Init NOK, SSL_Thread_Setup FAILS"));
			}
			else
#endif 

			{
				return_status = SSL_API_STATUS_OK;
			}
		}

		if (return_status!= SSL_API_STATUS_OK)
		{
#ifdef ENABLE_MULTI_THREAD_SUPPORT
			if (SSl_systemutil_context)
			{
				(void)SYSTEMUTIL_CTX_ContextDestroy(SSl_systemutil_context);
			}
#endif 

            		ERR_free_strings();
					
 #ifndef SSL_USE_MALLOC
			if (g_ssl_pool)
			{
			       (void)MEMMAN_API_MemoryPoolDestroyP(g_ssl_pool);
				(void) MEMMAN_API_Term ();
			}
#endif 			
		}
    }
	else
	{
		return_status = SSL_API_STATUS_OK;
	}

	if (return_status == SSL_API_STATUS_OK)
	{
	    g_ssl_init_counter++;
	}

    
    (void)SYSTEMUTIL_THR_MutexUnlock(&g_ssl_init_mutex);
    
    return return_status;
}


SYSTEM_STATUS SSL_API_Term(void)
{
    SYSTEM_STATUS               l_st;
    
    DIAG_DECLARE_FUNCTION("SSL_API_Term");
    (void)SYSTEMUTIL_THR_MutexLock(&g_ssl_init_mutex);

    if (g_ssl_init_counter > 0U)
    {
        g_ssl_init_counter--;
       
        if (g_ssl_init_counter == 0U)
        {

#ifdef ENABLE_MULTI_THREAD_SUPPORT
			SSL_Thread_Cleanup(CRYPTO_num_locks()); /* destroy all mutex*/
			(void)SYSTEMUTIL_CTX_ContextDestroy(SSl_systemutil_context);
#endif /* ENABLE_MULTI_THREAD_SUPPORT */

            ERR_free_strings();
#ifndef SSL_USE_MALLOC			
            l_st = MEMMAN_API_MemoryPoolDestroyP(g_ssl_pool);
            if (l_st != MEMMAN_API_STATUS_OK )
            {
                DIAG_LOG_FATAL(g_ssl_seg_id,("SSL_API_Term NOK, MEMMAN pb"));
                (void)SYSTEMUTIL_THR_MutexUnlock(&g_ssl_init_mutex);
                return SSL_API_STATUS_FAILURE;
            }
		(void) MEMMAN_API_Term ();
#endif		
        }
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&g_ssl_init_mutex);

    return SSL_API_STATUS_OK;
}


