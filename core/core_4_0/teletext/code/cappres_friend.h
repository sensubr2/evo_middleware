#ifndef CAPPRES_INIT_H_
#define CAPPRES_INIT_H_


/* to print CAPPRES traces using the diag API*/
#ifndef MH_CORE_4_0_TTXT
#include "diag_log.h"
#include "cappres_config.h"
#endif

extern DIAG_LOG_uiSegmentId_t CAPPRES_segId;

#define CAPPRES_PRINT_I(MESSAGE) DIAG_LOG_INFO(CAPPRES_segId, MESSAGE)
#define CAPPRES_PRINT_W(MESSAGE) DIAG_LOG_WARN(CAPPRES_segId, MESSAGE)
#define CAPPRES_PRINT_E(MESSAGE) DIAG_LOG_ERROR(CAPPRES_segId, MESSAGE)
#define CAPPRES_PRINT_F(MESSAGE) DIAG_LOG_FATAL(CAPPRES_segId, MESSAGE)

#define CAPPRES_PRINT_FN_DECLARE(aFunctionName)            DIAG_DECLARE_FUNCTION (aFunctionName)
#define CAPPRES_PRINT_FN_ENTRY(aFunctionName)              DIAG_DECLARE_FUNCTION (aFunctionName);\
                                                           DIAG_LOG_FN_ENTRY (CAPPRES_segId)
#define CAPPRES_PRINT_FN_EXIT(aStatus)                     DIAG_LOG_FN_EXIT (CAPPRES_segId, aStatus)
#define CAPPRES_PRINT_FN_MSG_ENTRY(aFunctionName,aMessage)             \
  DIAG_DECLARE_FUNCTION (aFunctionName);                                \
  DIAG_LOG_FN_ENTRY (CAPPRES_segId);                                   \
  DIAG_LOG_INFO (CAPPRES_segId, aMessage)
#define CAPPRES_PRINT_FN_MSG_EXIT(aMessage,aStatus)        \
  DIAG_LOG_INFO (CAPPRES_segId, aMessage);                 \
  DIAG_LOG_FN_EXIT (CAPPRES_segId, aStatus)


#define CAPPRES_Alloc(x)      MEMMAN_API_AllocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x) )
#define CAPPRES_Realloc(x,y)  MEMMAN_API_ReallocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x), (y) )
#define CAPPRES_Free(p)       MEMMAN_API_FreeStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (p) )
                              
/*Library Init Functions*/
extern SYSTEM_STATUS CAPPRES_Init( void );
extern SYSTEM_STATUS CAPPRES_Term( void );

/* Private variables */
extern SYSTEMUTIL_THR_Mutex_t   cappres_api_mutex;   /* The mutex for the API calls */
#ifndef MH_CORE_4_0_TTXT
extern bool                     cappres_is_initialized;
#endif

#endif   /*CAPPRES_INIT_H_*/
