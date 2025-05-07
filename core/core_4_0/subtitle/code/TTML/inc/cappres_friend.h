#ifndef CAPPRES_INIT_H_
#define CAPPRES_INIT_H_


/* to print CAPPRES traces using the diag API*/
#if !defined (MH_CORE_4_0_TTXT) && !defined (ENABLE_TTML_SUBTITLES)
#include "diag_log.h"
#include "cappres_config.h"
#endif

#ifdef ENABLE_TTML_SUBTITLES
#include "diag_log.h"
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

void *cappres_Malloc (uint32_t aSize);

SYSTEM_STATUS cappres_Free (void *aPtr);

extern SYSTEM_STATUS CAPPRES_Init( void );
extern SYSTEM_STATUS CAPPRES_Term( void );

/* Private variables */
extern SYSTEMUTIL_THR_Mutex_t   cappres_api_mutex;   /* The mutex for the API calls */
extern bool                     cappres_is_initialized;

typedef enum
{
  CAPPRES_PLAYER_EventAlarmCancel,
  CAPPRES_PLAYER_EventAlarmSet,

  CAPPRES_PLAYER_EventSubtTimeoutAlarmCancel,
  CAPPRES_PLAYER_EventSubtTimeoutAlarmSet

}CAPPRES_PLAYER_EventType;

#define CAPPRES_INVALID_PLAYER_INSTANCE NULL
#define CAPPRES_INVALID_READER_INSTANCE NULL


/* 
 * This is used to identify the type of player instance used in CAPPRES.
 * If we support the new caption type we need to add the appropriatae enum below
 * eg., if we support the webvtt we need to add corresponding enum...Otherwise
 * instance of player wont be created.....
 */
typedef enum
{
  CAPPRES_PLAYER_INSTANCE_DVB = 1U,
  CAPPRES_PLAYER_INSTANCE_HORIZONTAL_SUBT_SRT,
  CAPPRES_PLAYER_INSTANCE_HORIZONTAL_SUBT_TTML,
  CAPPRES_PLAYER_INSTANCE_CC,
  CAPPRES_PLAYER_INSTANCE_TELETEXT,
  CAPPRES_PLAYER_INSTANCE_TELETEXT_LEGACY,
  CAPPRES_PLAYER_INSTANCE_TYPE_INVALID

}CAPPRES_PLAYER_IstanceType;


typedef struct CAPPRES_PlayerInstanceTag
{
  void* player;
  void* reader;
  uint32_t  instance;
  uint32_t  instance_type;
  uint8_t   free_flag;

}CAPPRES_PLAYER_INSTANCE;

typedef CAPPRES_PLAYER_INSTANCE* CAPPRES_PLAYER_Handle;

void CAPPRES_ResetPlayerInstance(CAPPRES_PLAYER_Handle aPlayer);
SYSTEM_STATUS CAPPRES_InitPlayerInstance(void);
SYSTEM_STATUS CAPPRES_TermPlayerInstance(void);
SYSTEM_STATUS CAPPRES_GetPlayerUsingInstanceTag(void **Player, uint32_t instanceTag);
SYSTEM_STATUS CAPPRES_GetReaderUsingInstanceTag(void **Reader, uint32_t instanceTag);
SYSTEM_STATUS CAPPRES_GetInstanceTagUsingReader(const void* Reader, uint32_t* instanceTag);
SYSTEM_STATUS CAPPRES_GetInstanceTagUsingPlayer(const void* Player, uint32_t* instanceTag);
SYSTEM_STATUS CAPPRES_SetPlayerInstance(void* aPlayer, void* aReader, uint32_t instanceType);
SYSTEM_STATUS CAPPRES_DeletePlayerInstance(const void* Player);

#define CAPPRES_PLAYER_THREAD                      "CAPPRES_Player_Thread"

#endif   /*CAPPRES_INIT_H_*/
