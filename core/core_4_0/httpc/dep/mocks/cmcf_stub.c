//#include "systemutil_dlist.h"
//#include "systemutil_dlist_private.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_ctx_private.h"
#include "systemutil_thread.h"
#include "memman_api.h"
#include "stdlib.h"
#include "systemstring.h"
#include "systemutil_handle.h"
//#include "diag_log.h"

#include <string.h>






//todo this file is growing. Now i need to split this into multiple files..



//This is rubbish, an global variable should have proper interface to access from a single file..
struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];
//Hate these global variables
SYSTEMUTIL_THR_Mutex_t xml_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
SYSTEMUTIL_THR_Mutex_t SYSTEMLOCATOR_criticalSessionMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
typedef uint32_t DIAG_LOG_uiSegmentId_t;
typedef void DIAG_CMN_tRPCTable_t;

SYSTEM_STATUS SYSTEMUTIL_HDL_UnlockHandle(SYSTEMUTIL_HDL_Handle_t handle)
{

    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_LockHandle(SYSTEMUTIL_HDL_Handle_t handle, void **object)
{
    return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_HDL_Create(SYSTEMUTIL_HDL_ClientID_t client_id, void *object,
                                    SYSTEMUTIL_HDL_Handle_t * handle)
{
       
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_Destroy(SYSTEMUTIL_HDL_Handle_t handle)
{
  return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS MEMMAN_API_Init(void)
{
    return MEMMAN_API_STATUS_OK;
}
#if 0
SYSTEM_STATUS SYSTEMUTIL_HDL_Destroy(SYSTEMUTIL_HDL_Handle_t handle)
{
  
    return SYSTEMUTIL_STATUS_OK;
}
#endif

SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment ( char * pSegmentName,
                            uint32_t uiSegmentLength,
                            DIAG_CMN_tRPCTable_t * ptRPCTable,
                            DIAG_LOG_uiSegmentId_t * SegmentId )
{
 
	return 0;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(
                        SYSTEMUTIL_CTX_Context *context,
                        SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                        SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                        SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                        SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	*context = (SYSTEMUTIL_CTX_Context)malloc(sizeof(struct SYSTEMUTIL_CTX_ContextTag));
	(*context)->magic = 0x01;
	(*context)->allocFn	= allocMemFunc;
    (*context)->freeFn		= freeMemFunc;
    (*context)->printMsgFn	= printMsgFunc;
    (*context)->printErrFn	= printErrFunc;
	
	return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context  context)
{
    free(context);
    return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            uint32_t maxSize)
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(
                        MEMMAN_API_MemoryPoolHandle *pool)
{
	return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS DIAG_LOG_Term(void)
{
    return (0x0U);
}

SYSTEM_STATUS MEMMAN_API_Term(void)
{
    return MEMMAN_API_STATUS_OK;
}

void* MEMMAN_API_AllocStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            uint32_t size )
{
	return malloc(size);
}

SYSTEM_STATUS MEMMAN_API_FreeStaticP(
                        MEMMAN_API_MemoryPoolHandle *pool,
                        void* ptr)
{
	free(ptr);
	return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit ( SYSTEMUTIL_THR_Mutex_t* pmutex,
                                         SYSTEMUTIL_THR_MutexAttr_t* pmutex_attr,
                                         SYSTEMUTIL_CTX_Context ctx )
{
    

    return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************
 * @brief       This function shall destroy the mutex object referenced by mutex;
 *              the mutex object becomes, in effect, uninitialized.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexDestroy( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
    

    return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************
 * @brief       The  mutex  object referenced by mutex shall be locked by this function.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock ( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
 

    return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************
 * @brief       This function shall release the mutex object referenced by mutex.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock ( SYSTEMUTIL_THR_Mutex_t* pmutex )
{
   

    return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************
 * @brief       This function shall be equivalent to pthread_mutex_lock(), except
 *              that if the mutex object referenced by mutex is currently locked
 *              (by any thread, including current thread), the call shall return
 *              immediately.
 *
 * @param[in]   SYSTEMUTIL_THR_Mutex_t* pmutex: Pointer to the Mutex object
 *
 *
 * @return      SYSTEMUTIL_STATUS_OK    : Operation completed successfully
 *              SYSTEMUTIL_STATUS_FAILED: Failed to perform the given operation
 *              SYSTEMUTIL_STATUS_NULL_POINTER: Given function argument is NULL
 ******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_THR_MutexTrylock( SYSTEMUTIL_THR_Mutex_t * pmutex )
{
  
    return SYSTEMUTIL_STATUS_OK ;
}
//this is the simplest implementation for system string stub function
//create and destroy.
//just allocate memory and copy and return the pointer as handle.
//while free just call delete.
SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t *encodedString,
        uint8_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle)
{
	void *ptr=	malloc(byteLength+1);
	memcpy(ptr,encodedString,byteLength);
	handle = (SYSTEMSTRING_Handle *)ptr;

	return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{

	void *ptf = (void*)handle;
	free(ptf);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_GetObject(SYSTEMUTIL_HDL_Handle_t handle, void **object)
{
  
    return SYSTEMUTIL_STATUS_OK;
}
SYSTEM_STATUS SYSTEMUTIL_THR_Create ( SYSTEMUTIL_THR_Thread_t* thread,
                                      const char* thread_name,
                                      void* (*start_routine) (void* arg),
                                      void* arg,
                                      SYSTEMUTIL_CTX_Context ctx )
{
	return SYSTEMUTIL_STATUS_OK;
}

