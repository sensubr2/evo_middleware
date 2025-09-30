/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*===========================================================================*\
	Fusion OS to MHA OS porting layer implementation
\*===========================================================================*/

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <string.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>

#include "pan_common.h"
#include "memman_api.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "panmw.h"
#include "systemtime.h"
#include "sqlite3.h"
#include "dbengine_api.h"
#include "MhwClock.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  Functions implementation
\*****************************************************************************/

/*****************************************************************************\
  Memory management API
\*****************************************************************************/

extern void *MhwMemAllocStatic(unsigned int size);
extern void *MhwMemReallocStatic(void *ptr, unsigned int askedSize);
extern int MhwMemFreeStatic(void *ptr);
extern void * MhwMemAllocStaticAlign(unsigned int size, unsigned int align);
extern void *MhwMemCAllocStatic(unsigned int nbElem, unsigned int elemSize);
extern char *MhwMemStrdupStatic(const char *s);
extern char *MhwMemStrndupStatic(const char *s, unsigned int n);
extern void mhap_printf(const char *fmt, ...);

void SystemTimeListener(unsigned char* section, int length, int64_t timeDifference, void* ctx);
/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_Init(void)
{
	return MEMMAN_API_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_Term(void)
{
	return MEMMAN_API_STATUS_OK;
}

/*-----------------------------------------------------------------*/
void * MEMMAN_API_AllocStatic (uint32_t size)
{
    return MhwMemCAllocStatic (1U, (unsigned int) size);
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_FreeStatic (void * ptr)
{
	int int_stat;
	SYSTEM_STATUS stat;

	int_stat = MhwMemFreeStatic (ptr);

	if (!int_stat)
	{
		stat = MEMMAN_API_STATUS_FAILURE;
	}
	else {
		stat = MEMMAN_API_STATUS_OK;
	}

	return stat;
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_ReallocStatic(void *ptr, uint32_t askedSize)
{
	return MhwMemReallocStatic(ptr, askedSize);
}

void *MEMMAN_API_ReallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize)
{
	return MEMMAN_API_ReallocStatic(ptr, askedSize);
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size)
{
	return (MEMMAN_API_AllocStatic(size));
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_CallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t nbElem, uint32_t size)
{
	void * rv = MEMMAN_API_AllocStatic(size*nbElem);
	if(rv)
	{
	memset(rv, 0, size*nbElem);
	}
	return rv;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr)
{
	return (MEMMAN_API_FreeStatic(ptr));
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool,
										   char *name, uint32_t flags, void *baseAddr,
										   uint32_t initialSize, uint32_t chunkSize,
										   uint32_t maxSize)
{
	return MEMMAN_API_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(MEMMAN_API_MemoryPoolHandle *pool)
{
	return MEMMAN_API_STATUS_OK;
}

/*****************************************************************************\
 Thread API
\*****************************************************************************/


/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context * context,
				SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
				SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
				SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
				SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context  context)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
int MHA_pthread_mutexattr_init(pthread_mutexattr_t *attr);
int MHA_pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
	return 0;
}

/*-----------------------------------------------------------------*/
int MHA_pthread_mutexattr_settype (pthread_mutexattr_t *attr, int type);
int MHA_pthread_mutexattr_settype (pthread_mutexattr_t *attr, int type)
{
	return 0;
}

/*****************************************************************************\
 Miscellaneous APIs
\*****************************************************************************/

typedef struct SYSTEMUTIL_STUB_THR_INIT_Tag{
	sem_t sem;
	SYSTEMUTIL_THR_Thread_t * thread;
	void *(*start_routine) (void *arg);
	void *arg;
}SYSTEMUTIL_STUB_THR_INIT_t;

/*-----------------------------------------------------------------*/
extern int mhap_sleep(unsigned int ms);
SYSTEM_STATUS SYSTEMUTIL_THR_Sleep (uint32_t sleep_time_in_ms );
SYSTEM_STATUS SYSTEMUTIL_THR_Sleep (uint32_t sleep_time_in_ms )
{
	int int_stat;
	SYSTEM_STATUS stat;

	int_stat = mhap_sleep((unsigned int)sleep_time_in_ms);

	if (int_stat)
	{
		stat = SYSTEMUTIL_STATUS_FAILED;
	}
	else
	{
		stat = SYSTEMUTIL_STATUS_OK;
	}

	return stat;
}
/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Init(void)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Term(void)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParam(SYSTEMUTIL_THR_Thread_t * thread)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetDetachState(SYSTEMUTIL_THR_Thread_t * thread,
													   uint32_t state)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetPriority(SYSTEMUTIL_THR_Thread_t * thread,
													uint32_t priority)
{
	thread->prio = priority;
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetStackSize(SYSTEMUTIL_THR_Thread_t * thread,
													 uint32_t stacksize)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
extern void mhap_thread_create(const char *name, uint32_t prio, void *(*start_routine) (void *arg), void *arg);

static void* SYSTEMUTIL_STUB_ThrInitFunc(void* arg){
	SYSTEMUTIL_STUB_THR_INIT_t initStruct;
	/* by copying the struct, we don't need to bother about validity of data after
	   the semaphore is signaled */
	memcpy(&initStruct, arg, sizeof(initStruct));
	initStruct.thread->oThreadId = pthread_self();
	sem_post(&((SYSTEMUTIL_STUB_THR_INIT_t*)arg)->sem);
	return initStruct.start_routine(initStruct.arg);
}

SYSTEM_STATUS SYSTEMUTIL_THR_Create(SYSTEMUTIL_THR_Thread_t * thread,
									const char *thread_name,
									void *(*start_routine) (void *arg), void *arg,
									SYSTEMUTIL_CTX_Context ctx)
{
	  SYSTEMUTIL_STUB_THR_INIT_t initStruct;
	  initStruct.thread = thread;
	  initStruct.start_routine = start_routine;
	  initStruct.arg = arg;
	  sem_init(&initStruct.sem, 0, 0);
	  mhap_thread_create(thread_name , thread->prio, SYSTEMUTIL_STUB_ThrInitFunc, &initStruct);
	  sem_wait(&initStruct.sem);
	  sem_destroy(&initStruct.sem);
	  return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Join(SYSTEMUTIL_THR_Thread_t * thread,
											 void **thread_return)
{
	pthread_join(thread->oThreadId, thread_return);
	return SYSTEMUTIL_STATUS_OK;
}

SYSTEMUTIL_THR_Thread_t SYSTEMUTIL_THR_Self(void)
{
	SYSTEMUTIL_THR_Thread_t tmp;
	tmp.oThreadId=pthread_self();
	return tmp;
}

SYSTEM_STATUS SYSTEMUTIL_THR_Equal(SYSTEMUTIL_THR_Thread_t *left, SYSTEMUTIL_THR_Thread_t *right)
{
    if (left->oThreadId==right->oThreadId)
    {
        return SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        return SYSTEMUTIL_STATUS_FAILED;
    }
}

void SYSTEMUTIL_THR_Exit(void * ret_val){
    while(1)
    {
	mhap_printf("PANORAMA DEACTIVATED!!!\n");
	sleep(30);
    }
    
    pthread_exit(ret_val);
}

/***********************************************************************************/
/*To be called by MW when time synched with the stream*/
/************************************************************************************/
SYSTEMTIME_TIME_LISTENER pan_systemTimelistener;

void SystemTimeListener(unsigned char* section, int length, int64_t timeDifference, void* ctx)
{
    PANOS_DECLARE_FUNCTION("SystemTimeListener");
    PANOS_LOG_INFO("SystemTime received time sync callback, current time: %d", PANOS_TIME_GetTime());
    pan_systemTimelistener(PANOS_TIME_GetTime(), 0);
    return;
}

/********************************************************************************/
SYSTEM_STATUS SYSTEMTIME_Init()
{
    return SYSTEMTIME_STATUS_OK;
}

SYSTEM_STATUS SYSTEMTIME_Term()
{
    return SYSTEMTIME_STATUS_OK;
}

SYSTEM_STATUS SYSTEMTIME_RegisterTimeListener(SYSTEMTIME_TIME_LISTENER listener,
                                              uint32_t user_tag)
{
    PANOS_DECLARE_FUNCTION("RegisterTimeListener");
    pan_systemTimelistener = listener;
    MhwClockRegisterTOTCallBack(SystemTimeListener, NULL);
    /*check whether the time was already synced:*/
    if (MhwClockIsTimeFromStream())
    {
        PANOS_LOG_INFO("On init time is already from stream %d", PANOS_TIME_GetTime());
        listener(PANOS_TIME_GetTime(), user_tag);
    }
    return SYSTEMTIME_STATUS_OK;
}

SYSTEM_STATUS SYSTEMTIME_UnregisterTimeListener(SYSTEMTIME_TIME_LISTENER listener)
{
    MhwClockRemoveTOTCallBack(SystemTimeListener);
    return SYSTEMTIME_STATUS_OK;
}

SYSTEM_STATUS SYSTEMTIME_GetTime(SYSTEMTIME_TIMEDATE *systemtime)
{
    MhwClockGmtime((time_t*)systemtime, NULL);
    return SYSTEMTIME_STATUS_OK;
}

SYSTEM_STATUS SYSTEMTIME_SetTime(const SYSTEMTIME_CLOCK_CALENDAR *utc_time,
                                 int32_t local_offset)
{
    return SYSTEMTIME_STATUS_OK;
}

#ifdef DIAG_DEBUG

#define DIAG_BUF_LEN (256)
static char diagBuf[DIAG_BUF_LEN];

bool __DIAG_LOG_ValidTrace(DIAG_LOG_uiSegmentId_t uiSegmentId, DIAG_CMN_eTraceLevel_t eLevel)
{
	return uiSegmentId ? true : false;
}

static pthread_mutex_t diagMutex = PTHREAD_MUTEX_INITIALIZER;

uint32_t __DIAG_LOG_GetExpandedTraceBufferIdx(const char * puiTraceBuffer, ...)
{
	va_list args;
	va_start (args, puiTraceBuffer);
	pthread_mutex_lock(&diagMutex);
	diagBuf[0] = '\0';
	vsnprintf(diagBuf, sizeof(diagBuf), puiTraceBuffer, args);
	va_end (args);
	return 1;
}

extern void mhap_printf(const char *fmt, ...);
void __DIAG_LOG_FormatAndLogTraceBuffer(DIAG_LOG_uiSegmentId_t uiSegmentId, char * pFileName, char * pFunction, uint32_t uiLine, DIAG_CMN_eTraceLevel_t eTraceLevel, uint32_t uiBufferIndex)
{
	struct timespec cur_time;
	uint32_t okLevels = DIAG_CMN_TRACE_FATAL|DIAG_CMN_TRACE_ERROR|DIAG_CMN_TRACE_INFO|DIAG_CMN_TRACE_EVENT|DIAG_CMN_TRACE_ASSERT|DIAG_CMN_TRACE_WARN;

	if(uiSegmentId && (eTraceLevel&okLevels)) {
		PANOS_TIME_GetRTC(&cur_time);
		mhap_printf("[PAN ^%.10u.%.6u][thr=0x%x][%s:%u:%s] %s\n", cur_time.tv_sec, (cur_time.tv_nsec)/1000, pthread_self(), pFileName, uiLine, pFunction, diagBuf);
	}

	pthread_mutex_unlock(&diagMutex);

}

SYSTEM_STATUS	__DIAG_LOG_RegisterTraceSegment(const char * pSegmentName, uint32_t uiSegmentLength, DIAG_CMN_tRPCTable_t * ptRPCTable, DIAG_LOG_uiSegmentId_t * SegmentId)
{
	if(!strcmp(pSegmentName, "PAN"))
	{
	mhap_printf("[PAN_DIAG] segment %s is ON\n", pSegmentName);
	*SegmentId = 1;
	}
	else if(!strcmp(pSegmentName, "PAN_TEST"))
	{
	mhap_printf("[PAN_DIAG] segment %s is ON\n", pSegmentName);
	*SegmentId = 2;
	}
	else if(!strcmp(pSegmentName, "HTTP2CURL"))
	{
	mhap_printf("[PAN_DIAG] segment %s is ON\n", pSegmentName);
	*SegmentId = 3;
	}	
	else{
	mhap_printf("[PAN_DIAG] segment %s is OFF\n", pSegmentName);
	*SegmentId = 0;
	}
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_Init(void)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_Term(void)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId, uint32_t uiTraceBitPattern)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

#endif

#define DBE_int2stat(i) (i==SQLITE_DONE) ? DBENGINE_API_STATUS_DONE : (i ? DBENGINE_API_STATUS_ERROR : DBENGINE_API_STATUS_OK)
SYSTEM_STATUS DBENGINE_API_BindText(DBENGINE_API_Stmt* stmt, int paramIndex, const char* string, int stringLen)
{
    int rv = sqlite3_bind_text((sqlite3_stmt *)stmt, paramIndex,string, stringLen,SQLITE_STATIC);
    PANOS_DECLARE_FUNCTION("DBENGINE_API_BindText");
    PANOS_LOG_INFO("status = %d", rv);
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Close(DBENGINE_API_DbContext *dbContext)
{
    PANOS_DECLARE_FUNCTION("DBENGINE_API_Close");
    PANOS_LOG_INFO("handle=%x", dbContext);
    int rv = sqlite3_close((sqlite3 *)dbContext);
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Exec(
    DBENGINE_API_DbContext *dbContext,                     /* !< An open database. */
    const char *sql,              /* !< SQL to be executed. */
    DBENGINE_API_Callback callback,             /* !<Callback function. */
    void *arg,                       /* !< 1st argument to callback function. */
    char **errmsg                 /* !< Error msg written here. */
    )

{
    char *local_errmsg = NULL;
    static char errmsg_buf[64];
    int rv = sqlite3_exec((sqlite3 *)dbContext,sql,callback,arg,&local_errmsg);
    PANOS_DECLARE_FUNCTION("DBENGINE_API_Exec");
    PANOS_LOG_INFO("DBEngine_API_Exec: sql=%s, status = %d", sql, rv);
    errmsg_buf[0] = '\0';
    if (errmsg != NULL)
    {
        *errmsg = errmsg_buf;
    }
    if(rv)
    {
	strncpy(errmsg_buf, local_errmsg, sizeof(errmsg_buf));
	sqlite3_free(local_errmsg);
    }
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pStmt)
{
    int rv = sqlite3_finalize((sqlite3_stmt *)pStmt);
    PANOS_DECLARE_FUNCTION("DBENGINE_API_Finalize");
    PANOS_LOG_INFO("status = %d", rv);
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Init(void)
{
    int rv = sqlite3_initialize();
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Terminate(void)
{
   int rv = sqlite3_shutdown();
   return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Open(
    const char *databaseName ,   /* Database name (UTF-8) */
    DBENGINE_API_DbContext **pDbContext          /* OUT: Db Context */
    )
{
    int rv = sqlite3_open( databaseName, (sqlite3 **)pDbContext);
    PANOS_DECLARE_FUNCTION("DBENGINE_API_Open");
    PANOS_LOG_INFO("dbName=%s, status = %d, handle=%x", databaseName, rv, *pDbContext);
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Prepare(
		DBENGINE_API_DbContext *db,            /* Database handle */
		const char *zSql,       /* SQL statement, UTF-8 encoded */
		int nBytes,             /* Length of zSql in bytes. */
		DBENGINE_API_Stmt **ppStmt,  /* OUT: Statement handle */
		const char **pzTail     /* OUT: Pointer to unused portion of zSql */
		)
{
    int rv = sqlite3_prepare_v2((sqlite3 *)db, zSql, nBytes,(sqlite3_stmt **)ppStmt, pzTail);
    PANOS_DECLARE_FUNCTION("DBENGINE_API_Prepare");
    PANOS_LOG_INFO("zSql=%s, nBytes=%d, status = %d", zSql, nBytes, rv);
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt* stmt)
{
    int rv = sqlite3_step((sqlite3_stmt*)stmt);
    PANOS_DECLARE_FUNCTION("DBENGINE_API_Step");
    PANOS_LOG_INFO("status = %d", rv);
    return  DBE_int2stat(rv);
}

SYSTEM_STATUS DBENGINE_API_ColumnInt(DBENGINE_API_Stmt* stmt, int iCol, int32_t *ivalue)
{
	*ivalue = (int32_t)sqlite3_column_int((sqlite3_stmt *)stmt, iCol);
	return DBENGINE_API_STATUS_OK;
}


SYSTEM_STATUS DBENGINE_API_ColumnText(DBENGINE_API_Stmt* stmt, int iCol,char ** text)
{
	*text= (char *)sqlite3_column_text((sqlite3_stmt *)stmt, iCol);
	return DBENGINE_API_STATUS_OK;
}

SYSTEM_STATUS DBENGINE_API_Free(char* str)
{
    return DBENGINE_API_STATUS_OK;
}

SYSTEM_STATUS DBENGINE_API_BindInt(DBENGINE_API_Stmt* stmt, int paramIndex, int ivalue)
{
	int sql_status;

	sql_status=sqlite3_bind_int((sqlite3_stmt *)stmt, paramIndex, ivalue);
	return DBE_int2stat(sql_status);
}

SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pStmt)
{
	int sql_status;

	sql_status = sqlite3_reset((sqlite3_stmt *)pStmt);
	return DBE_int2stat(sql_status);
}
