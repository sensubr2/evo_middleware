#ifndef __DIAGOUT_H__
#define __DIAGOUT_H__

UBYTE nexus_shim_compId;

/* these are Xdebug severity levels */
#define SEVERITY_FATAL         ((ULONG)(0x0)) /* Anything from which the STB cannot recover */
#define SEVERITY_CRITICAL      ((ULONG)(0x1)) /* Critical errors from which there is no recovery code */
#define SEVERITY_WARNING       ((ULONG)(0x2)) /* Intended for errors from which the component can recover */
#define SEVERITY_LOW_REPORT    ((ULONG)(0x5)) /* For normal trace messages (this is called DEBUG) */

#define COMP_ID        nexus_shim_compId
#define INS_LOCAL    __FILE__,__FUNCTION__,__LINE__

unsigned int APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...);

#define NEXUS_SHIM_MSG(X)     APIDebug X
#define NEXUS_SHIM_WRN(X)     APIDebug X
#define NEXUS_SHIM_ERR(X)     APIDebug X


#include "ucos.h"
#include "ucos.h"

typedef void *(*CTX_AllocMemFunc) (unsigned int size);

typedef unsigned int(*CTX_FreeMemFunc) (void *ptr);

typedef int (*CTX_PrintMsgFunc) (char *msg);

typedef int (*CTX_PrintErrFunc) (char *msg);

#define INVALID_TASK    0xFF

typedef struct _ContextTag
{
    unsigned int        magic;
    CTX_AllocMemFunc    allocFn;
    CTX_FreeMemFunc     freeFn;
    CTX_PrintMsgFunc    printMsgFn;
    CTX_PrintErrFunc    printErrFn;

}Context;

#define ENABLE_MUTEX_TRACE

#define MAX_DBG_NAME_LENGTH 128

#ifdef ENABLE_MUTEX_TRACE
typedef struct _Mutexlock_info_t
{
    struct _Mutexlock_info_t    *pst_next;
    unsigned int                lock_line_no;
    unsigned char               lock_file[MAX_DBG_NAME_LENGTH + 2];

}Mutexlock_info_t;
#endif //ENABLE_MUTEX_TRACE

typedef struct _Mutexinfo_t
{
    OS_EVENT            *os_event;
    unsigned char       task_id;
    unsigned char       locked_count;

#ifdef ENABLE_MUTEX_TRACE
    unsigned int        init_line_no;
    unsigned char       init_file[MAX_DBG_NAME_LENGTH + 2];
    Mutexlock_info_t    *pst_lock_info;
#endif //ENABLE_MUTEX_TRACE

}Mutex_t;

#ifdef ENABLE_MUTEX_TRACE
unsigned int Mutex_Init_dbg(Mutex_t **pmutex, Context *ctx, unsigned int line, unsigned char *file);
unsigned int Mutex_Lock_dbg(Mutex_t* MutexInfo, unsigned int line, unsigned char *file);
unsigned int Mutex_Unlock_dbg(Mutex_t* MutexInfo, unsigned int line, unsigned char *file);

#define Mutex_Init(_X_, _Y_)    Mutex_Init_dbg(_X_, _Y_, __LINE__, __FILE__)
#define Mutex_Lock(_X_)         Mutex_Lock_dbg(_X_, __LINE__, __FILE__)
#define Mutex_Unlock(_X_)       Mutex_Unlock_dbg(_X_, __LINE__, __FILE__)
#else
unsigned int Mutex_Init(Mutex_t **pmutex, Context *ctx);
unsigned int Mutex_Lock(Mutex_t* MutexInfo);
unsigned int Mutex_Unlock(Mutex_t* MutexInfo);
#endif //ENABLE_MUTEX_TRACE

#define ENABLE_MEMORY_TRACE

#ifdef ENABLE_MEMORY_TRACE
void* shim_memory_alloc_dbg(unsigned int req_size, unsigned int line, unsigned char *file);
void shim_memory_free_dbg(void *ptr_free, unsigned int line, unsigned char *file);

#define shim_memory_alloc(_X_)  shim_memory_alloc_dbg(_X_, __LINE__, __FUNCTION__)
#define shim_memory_free(_X_)   shim_memory_free_dbg(_X_, __LINE__, __FUNCTION__)
#else
void* shim_memory_alloc(unsigned int req_size);
void shim_memory_free(void *ptr_free);
#endif //ENABLE_MEMORY_TRACE

#endif /* __DIAGOUT_H__ */

