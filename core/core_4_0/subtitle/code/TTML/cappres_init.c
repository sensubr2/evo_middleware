#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include <stdint.h>
#include <string.h>
#include <pthread.h>

#include "cappres_common.h"
#include "cappres_friend.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_config.h"
#endif

#include "system_common.h"
//#ifndef ENABLE_TTML_SUBTITLES
#include "diag_log.h"
//#endif
#include "systemalarm.h"
#include "systemutil.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "capproc_deliver.h"
#endif

#include "systemutil_dlist.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "systemutil_rbtree.h"
#include "gfx_image.h"

#ifdef TELETEXT_SUBTITLES
#include "gfx_clut.h"
#endif
#endif /* ENABLE_TTML_SUBTITLES end */


/******************************************************************************/
/*                          Library management                                **/
/******************************************************************************/


SYSTEMUTIL_THR_Mutex_t     cappres_api_mutex      = SYSTEMUTIL_THR_MUTEX_INITIALIZER;   /* The mutex for the API calls */
SYSTEMUTIL_THR_Mutex_t     cappres_init_mutex     = SYSTEMUTIL_THR_MUTEX_INITIALIZER;   /* The mutex for the initialization calls */
SYSTEMUTIL_THR_Mutex_t     cappres_instance_mutex     = SYSTEMUTIL_THR_MUTEX_INITIALIZER;   /* The mutex for the instance calls */
bool                       cappres_is_initialized = false;
//#ifndef ENABLE_TTML_SUBTITLES
static uint32_t            cappres_init_counter   = (uint32_t)0;                           /* A counter of library's initializations */
//#endif
SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context;  /* A general SYSTEMUTIL context for threads */

CAPPRES_PLAYER_Handle playerInstance = NULL;
static uint32_t playerInstanceTag = 1;
static uint32_t playerInstanceCount = 0;


/*-------------------------------------------------------*/
void *cappres_Malloc (uint32_t aSize)
{
  void *ret = NULL;

  ret = CAPPRES_Alloc(aSize);

  return ret;
}
/*-------------------------------------------------------*/

SYSTEM_STATUS cappres_Free (void *aPtr)
{
#ifndef ENABLE_TTML_SUBTITLES
  return CAPPRES_Free(aPtr);
#else
  CAPPRES_Free(aPtr);
  return OK;
#endif
}
/*-------------------------------------------------------*/
static int cappres_PrintMsg (char *aMsg) {
  CAPPRES_PRINT_FN_ENTRY ("cappres_PrintMsg");
  CAPPRES_PRINT_I (("%s", aMsg));
  (void) aMsg;
  CAPPRES_PRINT_FN_EXIT (0);
  return 0;
}
/*-------------------------------------------------------*/
static int cappres_PrintError (char *aMsg) {

  char *str1 = NULL;
  char *str2 = NULL;
  
  CAPPRES_PRINT_FN_ENTRY ("cappres_PrintMsg");

  str1 = strstr(aMsg, "SYSTEMUTIL_STATUS_FULL");
  str2 = strstr(aMsg, "RBTREE_Insert");
  if((NULL != str1) && (NULL != str2))
  {
      CAPPRES_PRINT_W (("%s", aMsg));
  }
  else
  {
      CAPPRES_PRINT_E (("%s", aMsg));
  }
  (void) aMsg;
  return 0;
}

#if 1
void Fct_Calling_previous_Fcts_To_BCov_cappres_init(void);
void Fct_Calling_previous_Fcts_To_BCov_cappres_init(void)
{
    (void)cappres_PrintMsg ("CAP");
    (void)cappres_PrintError("CAP");
}
#endif
/*****************************************************************************/

SYSTEM_STATUS CAPPRES_Init( void )
{
  SYSTEM_STATUS status = CAPPRES_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY ("CAPPRES_Init");

  status = SYSTEMUTIL_THR_Init();
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = SYSTEMUTIL_THR_MutexLock (&cappres_init_mutex);
    if (SYSTEM_STATUS_IS_OK (status))
    {
      if (cappres_init_counter == (uint32_t)0)
      {
#ifndef ENABLE_TTML_SUBTITLES
        status = GFX_IMAGE_Init();          if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_gfx_image_init;}
#ifdef TELETEXT_SUBTITLES
          status = GFX_CLUT_Init();         if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_gfx_clut_init;}
#endif
#endif
          status = SYSTEMUTIL_THR_Init();   if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_systemutil_thr_init;}
#ifndef ENABLE_TTML_SUBTITLES
#ifdef TELETEXT_MAGAZINE
          status = SYSTEMUTIL_RBTREE_Init();if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_systemutil_rbtree_init;}
#endif
#endif
          status = DIAG_LOG_Init ();        if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_diag_log_init;}
          status = SYSTEMALARM_Init();      if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_system_alarm_init;}
#ifndef ENABLE_TTML_SUBTITLES
          status = CAPPROC_DELIVER_Init();  if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_capproc_delivery_init;}
          status = CAPPRES_CONFIG_Init();   if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_cappres_config_init;}
#endif
          status = SYSTEMUTIL_DLIST_Init();   if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_systemutil_dlist_init;}

          status = SYSTEMUTIL_CTX_ContextCreate ( &cappres_player_systemutil_context,
                                                  cappres_Malloc,
                                                  cappres_Free,
                                                  cappres_PrintMsg,
                                                  cappres_PrintError);
          if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_system_util_context_init;}

          status = CAPPRES_InitPlayerInstance();  if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_cappres_instance_init;}


          cappres_is_initialized = true;
      }

      if (SYSTEM_STATUS_IS_OK (status)) {
        /* Counter is incremented only if initialization was successful the first time */
        cappres_init_counter++;
      }

      goto init_ok;

failed_cappres_instance_init:
          (void) SYSTEMUTIL_CTX_ContextDestroy (cappres_player_systemutil_context);
failed_system_util_context_init:
          (void) SYSTEMUTIL_DLIST_Term ();
failed_systemutil_dlist_init:
#ifndef ENABLE_TTML_SUBTITLES
          (void) CAPPRES_CONFIG_Term ();
failed_cappres_config_init:
          (void) CAPPROC_DELIVER_Term ();
failed_capproc_delivery_init:
#endif
          (void) SYSTEMALARM_Term ();
failed_system_alarm_init:
           if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Term ()))
           {
              /*Error*/
           }

failed_diag_log_init:
#ifndef ENABLE_TTML_SUBTITLES
#ifdef TELETEXT_MAGAZINE
          (void) SYSTEMUTIL_RBTREE_Term;
failed_systemutil_rbtree_init:
#endif
#endif
          (void) SYSTEMUTIL_THR_Term ();
failed_systemutil_thr_init:
#ifndef ENABLE_TTML_SUBTITLES
#ifdef TELETEXT_SUBTITLES
          (void) GFX_CLUT_Term();
failed_gfx_clut_init:
#endif

        (void) GFX_IMAGE_Term();
failed_gfx_image_init:
#endif


init_ok:
      (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_init_mutex);
    }

    (void)SYSTEMUTIL_THR_Term();
  }

  CAPPRES_PRINT_FN_EXIT ("CAPPRES_Init");

  return status;
}


/*****************************************************************************/
SYSTEM_STATUS CAPPRES_Term( void )
{
//#ifndef ENABLE_TTML_SUBTITLES
   SYSTEM_STATUS status = CAPPRES_STATUS_OK;

  status = SYSTEMUTIL_THR_MutexLock (&cappres_init_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {

    if (cappres_init_counter > (uint32_t)0)
    {
      cappres_init_counter--;
      if (cappres_init_counter == (uint32_t)0)
      {
          cappres_is_initialized = false;
          (void) CAPPRES_TermPlayerInstance();
          (void) SYSTEMUTIL_DLIST_Term ();
#ifndef ENABLE_TTML_SUBTITLES
          (void) CAPPRES_CONFIG_Term ();
          (void) CAPPROC_DELIVER_Term ();
#endif
          (void) SYSTEMALARM_Term ();
         if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Term ()))
         {
            /*Error*/
         }

#ifndef ENABLE_TTML_SUBTITLES
#ifdef TELETEXT_SUBTITLES
          (void) GFX_CLUT_Term();
#endif
           (void) GFX_IMAGE_Term();
#endif
          (void) SYSTEMUTIL_CTX_ContextDestroy (cappres_player_systemutil_context);
#ifndef ENABLE_TTML_SUBTITLES
          (void) SYSTEMUTIL_RBTREE_Term ();
#endif
          (void) SYSTEMUTIL_THR_Term ();
      }
    }
    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_init_mutex);
  }

  return status;
//#else
#if 0
  if (cappres_is_initialized)
  {
      cappres_is_initialized = false;
      (void) SYSTEMUTIL_THR_MutexDestroy(&cappres_api_mutex);
      (void) SYSTEMUTIL_CTX_ContextDestroy (cappres_player_systemutil_context);
  }

  return OK;
#endif
}

SYSTEM_STATUS CAPPRES_GetPlayerUsingInstanceTag(void **Player, uint32_t instanceTag)
{
  uint8_t index_count;
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_GetPlayerUsingInstanceTag");

  if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
  {
    if (playerInstance != NULL)
    {
#ifdef ENABLE_TTML_SUBTITLES
      for(index_count = 0U; index_count < NUMBER_OF_PLAYER_INSTANCE; index_count++)
#else
      for(index_count = 0U; index_count < g_cappresConfig.no_of_player_instance; index_count++)
#endif
      {
          if((playerInstance[index_count].instance == instanceTag) && (playerInstance[index_count].free_flag == false))
          {
            *Player = playerInstance[index_count].player;

            status = CAPPRES_STATUS_OK;

            break;
          }
      }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_GetPlayerUsingInstanceTag");

  return status;
}

SYSTEM_STATUS CAPPRES_GetReaderUsingInstanceTag(void **Reader, uint32_t instanceTag)
{
  uint8_t index_count;
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_GetReaderUsingInstanceTag");

  if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
  {
    if (playerInstance != NULL)
    {
#ifdef ENABLE_TTML_SUBTITLES
      for(index_count = 0U; index_count < NUMBER_OF_PLAYER_INSTANCE; index_count++)
#else
      for(index_count = 0U; index_count < g_cappresConfig.no_of_player_instance; index_count++)
#endif
      {
          if((playerInstance[index_count].instance == instanceTag) && (playerInstance[index_count].free_flag == false))
          {
            *Reader = playerInstance[index_count].reader;
            status = CAPPRES_STATUS_OK;
            break;
          }
      }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_GetReaderUsingInstanceTag");

  return status;
}

SYSTEM_STATUS CAPPRES_GetInstanceTagUsingReader(const void* Reader, uint32_t* instanceTag)
{
  uint8_t index_count;
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_GetInstanceTagUsingReader");

  if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
  {
    if (playerInstance != NULL)
    {
#ifdef ENABLE_TTML_SUBTITLES
      for(index_count = 0U; index_count < NUMBER_OF_PLAYER_INSTANCE; index_count++)
#else
      for(index_count = 0U; index_count < g_cappresConfig.no_of_player_instance; index_count++)
#endif
      {
          if((playerInstance[index_count].reader == Reader) && (playerInstance[index_count].free_flag == false))
          {
            *instanceTag = playerInstance[index_count].instance;
            status = CAPPRES_STATUS_OK;
            break;
          }
      }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_GetInstanceTagUsingReader");

  return status;
}

SYSTEM_STATUS CAPPRES_GetInstanceTagUsingPlayer(const void* Player, uint32_t* instanceTag)
{
  uint8_t index_count;
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_GetInstanceTagUsingPlayer");

  if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
  {
    if (playerInstance != NULL)
    {
#ifdef ENABLE_TTML_SUBTITLES
      for(index_count = 0U; index_count < NUMBER_OF_PLAYER_INSTANCE; index_count++)
#else
      for(index_count = 0U; index_count < g_cappresConfig.no_of_player_instance; index_count++)
#endif
      {
          if((playerInstance[index_count].player == Player) && (playerInstance[index_count].free_flag == false))
          {
            *instanceTag = playerInstance[index_count].instance;
            status = CAPPRES_STATUS_OK;
            break;
          }
      }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_GetInstanceTagUsingPlayer");

  return status;
}


SYSTEM_STATUS CAPPRES_InitPlayerInstance(void)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;
    uint8_t instance_index;
    uint32_t instance_array_size;

    CAPPRES_PRINT_FN_ENTRY ("CAPPRES_InitPlayerInstance");

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
    {
#ifdef ENABLE_TTML_SUBTITLES
        instance_array_size = sizeof(CAPPRES_PLAYER_INSTANCE) * NUMBER_OF_PLAYER_INSTANCE;
#else
        instance_array_size = sizeof(CAPPRES_PLAYER_INSTANCE) * g_cappresConfig.no_of_player_instance;
#endif

        if (playerInstance == NULL)
        {
            if ((playerInstance = (CAPPRES_PLAYER_Handle)CAPPRES_Alloc(instance_array_size)) != NULL)
            {
#ifdef ENABLE_TTML_SUBTITLES
                for(instance_index = 0U; instance_index < NUMBER_OF_PLAYER_INSTANCE; instance_index++)
#else
                for(instance_index = 0U; instance_index < g_cappresConfig.no_of_player_instance; instance_index++)
#endif
                {
                    /* Initialise the job */
                    CAPPRES_ResetPlayerInstance(&playerInstance[instance_index]);
                }

                status = CAPPRES_STATUS_OK;
            }
            else
            {
                CAPPRES_PRINT_E(("Error in Allocating the memory for the Player Instance"));
            }
        }
        else
        {
            CAPPRES_PRINT_E(("Already memory is allocated for the player instance"));
        }

        (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
    }

    CAPPRES_PRINT_FN_EXIT ("CAPPRES_InitPlayerInstance");

    return status;
}

SYSTEM_STATUS CAPPRES_TermPlayerInstance(void)
{
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

  CAPPRES_PRINT_FN_ENTRY ("CAPPRES_TermPlayerInstance");

  if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
  {
    if (playerInstance != NULL)
    {
      (void) CAPPRES_Free(playerInstance);

      playerInstance = NULL;

      status = CAPPRES_STATUS_OK;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
  }

  CAPPRES_PRINT_FN_EXIT ("CAPPRES_TermPlayerInstance");

  return status;
}


void CAPPRES_ResetPlayerInstance(CAPPRES_PLAYER_Handle aPlayer)
{
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_ResetPlayerInstance");

  aPlayer->player           = CAPPRES_INVALID_PLAYER_INSTANCE;
  aPlayer->reader           = CAPPRES_INVALID_PLAYER_INSTANCE;
  aPlayer->instance         = 0U;
  aPlayer->free_flag        = true;
  aPlayer->instance_type    = CAPPRES_PLAYER_INSTANCE_TYPE_INVALID;

  CAPPRES_PRINT_FN_EXIT("CAPPRES_ResetPlayerInstance");
}

SYSTEM_STATUS CAPPRES_SetPlayerInstance(void* aPlayer, void* aReader, uint32_t instanceType)
{
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;
  uint8_t instance_index;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_SetPlayerInstance");

  if ((aPlayer != NULL)||(aReader != NULL))
  {
    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
    {

      if (playerInstanceCount > 0)
      {
          CAPPRES_PRINT_W(("Should Not Happen!!! - Creating more than 1 CAPPRES instance - CAPPRES_MEMORY_POOL scarcity may occur"));                            

#ifdef ENABLE_TTML_SUBTITLES
          for (instance_index = 0; instance_index < NUMBER_OF_PLAYER_INSTANCE; ++instance_index)
#else
          for (instance_index = 0; instance_index < g_cappresConfig.no_of_player_instance; ++instance_index)
#endif
          {
            if (playerInstance[instance_index].free_flag == false)
            {
                CAPPRES_PRINT_W(("Existing InstanceType[%d] instance_index[%d]  New InstanceType[%d]", 
                                        playerInstance[instance_index].instance_type, 
                                        instance_index,
                                        instanceType));            
            }
          }
      }
      

#ifdef ENABLE_TTML_SUBTITLES
      for (instance_index = 0; instance_index < NUMBER_OF_PLAYER_INSTANCE; ++instance_index)
#else
      for (instance_index = 0; instance_index < g_cappresConfig.no_of_player_instance; ++instance_index)
#endif
      {
        if (playerInstance[instance_index].free_flag == true)
        {
            /*Store the player instance in the array*/
            playerInstance[instance_index].player           = aPlayer;
            playerInstance[instance_index].reader           = aReader;
            playerInstance[instance_index].instance         = playerInstanceTag;
            playerInstance[instance_index].free_flag        = false;
            playerInstance[instance_index].instance_type    = instanceType;
            
            /*Increment the instance count*/
            ++playerInstanceTag;
            ++playerInstanceCount;

            status = CAPPRES_STATUS_OK;

            break;
        }
      }

      (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
    }
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_SetPlayerInstance");

  return status;
}


SYSTEM_STATUS CAPPRES_DeletePlayerInstance(const void* Player)
{
  SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;
  uint8_t index_count;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DeletePlayerInstance");

  if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock (&cappres_instance_mutex)))
  {
    if (playerInstance != NULL)
    {
#ifdef ENABLE_TTML_SUBTITLES
      for(index_count = 0U; index_count < NUMBER_OF_PLAYER_INSTANCE; index_count++)
#else
      for(index_count = 0U; index_count < g_cappresConfig.no_of_player_instance; index_count++)
#endif
      {
          if((playerInstance[index_count].player == Player) && (playerInstance[index_count].free_flag == false))
          {
            CAPPRES_ResetPlayerInstance(&playerInstance[index_count]);
            status = CAPPRES_STATUS_OK;
            --playerInstanceCount;
            break;
          }
      }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock (&cappres_instance_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_DeletePlayerInstance");

  return status;
}

