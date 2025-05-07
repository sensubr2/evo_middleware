/* ANSI includes */
#include <string.h>


#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif
#include "cappres_magazine_friend.h"
#include "cappres_magazine.h"
#include "cappres_friend.h"
#include "ttx_idp_main.h"
#include "ttx_idp_page.h"
#include "tlt_idp.h"

#ifdef MH_CORE_4_0_TTXT
#include "coretask.h"
#include "apievent.h"
#include "apitype.h"
#include "apirtc.h"
#include "rtc.h"

static  ULONG  timer_id_teletext=0;

static struct CAPPRES_MAGAZINE_Player_Tag_ stPlayer = {0};
#endif

SYSTEMUTIL_THR_Mutex_t     cappres_idp_mutex      = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
SYSTEMUTIL_THR_Mutex_t     cappres_MagDispatcher_mutex      = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#ifdef MH_CORE_4_0_TTXT
OS_EVENT *     player_stop_mutex      = NULL;
OS_EVENT *     player_kick_off_sem = NULL;
#endif

#define   DEFAULT_INITIAL_PAGE    100

/* Local functions */
#ifdef MH_CORE_4_0_TTXT
static uint16_t GetCurrentPageNum(void);
#endif

/*----------------------------------------------------------------------------*/

static void* MagazinePlayerCallbackDispatcher (void *data)
{
    SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
#ifdef MH_CORE_4_0_TTXT
    CAPPRES_MAGAZINE_Player     player = &stPlayer;
    UBYTE err;
#else
    CAPPRES_MAGAZINE_Player     player =(CAPPRES_MAGAZINE_Player)data ;
#endif
    CAPPRES_Event    event;
    bool                        has;


    CAPPRES_PRINT_FN_ENTRY("MagazinePlayerCallbackDispatcher");

#ifdef MH_CORE_4_0_TTXT
    OSSemPend(task_sync_sem, 0, &err);
    OSSemPost(task_sync_sem);

    status = SYSTEMUTIL_THR_MutexInit(&cappres_MagDispatcher_mutex, NULL, NULL);

    if (NULL == player_kick_off_sem )
    {
        player_kick_off_sem = TTXT_IF_OSSemCreate(0);
    }

#endif

#ifdef MH_CORE_4_0_TTXT
  /* MH CORE doesn't allow the task control function to exit.
     It should run for ever, so we use indefinite loop */
    while(true)
#endif
    {
#ifdef MH_CORE_4_0_TTXT
       /* removed the delay and used semaphore to have task synchronisation.
        * It is found that Magazine player hangs if STOP, START and STOP are
        * called within just 10 ticks (which is the sleep time  we used earlier).
        * Change made for CQ644473.
        */
        status = TTXT_IF_OSSemPend(&player_kick_off_sem);
#endif
        while(player->isRunning)
        {

            status = CAPPRES_EVENTBUFFER_WaitForEvent(player->driver->eventBuffer);
            if (SYSTEM_STATUS_IS_OK (status) && player->isRunning)
            {
                status = CAPPRES_EVENTBUFFER_GetEvent (player->driver->eventBuffer,&event);
                if (!(SYSTEM_STATUS_IS_OK (status)))
                {
                    CAPPRES_PRINT_E(("Can't get event from event buffer"));
                    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
                }
                else
                {
                    (void)SYSTEMUTIL_THR_MutexLock(&cappres_MagDispatcher_mutex);

                    switch (event.type)
                    {
                        /* Reception du driver teletext */
                        case CAPPRES_MAG_NEW_PAGE         :
                            CAPPRES_PRINT_I(("DRIVER sends a NEW_PAGE message to IDP"));
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                N_TLTNUM_Reponse_TLTX(player->idpPlayer,(uint32_t)MSG_TYPE_TLTXT_NEW_PAGE,(uint32_t)299,(uint32_t)event.data);
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                            (void)CAPPRES_Free(event.data);
                            break ;

                        case CAPPRES_MAG_NEW_PACKET:
                            CAPPRES_PRINT_I(("DRIVER sends a NEW_PACKET message to IDP"));
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                N_TLTNUM_Reponse_TLTX(player->idpPlayer,(uint32_t)MSG_TYPE_TLTXT_NEW_PACKET,(uint32_t)0x01,(uint32_t)event.data);
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                            (void)CAPPRES_Free(event.data);
                            break;

                        case CAPPRES_MAG_EVENT_SET_ALARM:
                            CAPPRES_PRINT_I(("DRIVER sends SET_ALARM event"));
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                status = SYSTEMALARM_Set(&player->idpPlayer->flashTimerInfo,&player->idpPlayer->flashTimerId);
                                if (!(SYSTEM_STATUS_IS_OK (status)))
                                {
                                    CAPPRES_PRINT_E(("Can't set the Alarm"));
                                    status = CAPPRES_STATUS_ERROR;
                                }
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                            break;

                        case CAPPRES_MAG_EVENT_CANCEL_ALARM:
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                status = SYSTEMALARM_Cancel(player->idpPlayer->flashTimerId);
                                player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                                CAPPRES_PRINT_I(("DRIVER sends CANCEL_ALARM event"));
                                if (!(SYSTEM_STATUS_IS_OK (status)))
                                {
                                    CAPPRES_PRINT_E(("Can't Cancel the Alarm"));
                                    status = CAPPRES_STATUS_ERROR;
                                }
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                            break;

                        case CAPPRES_MAG_EVENT_BLINK_PAGE:
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                CLA_tltxt_page_flash(player->idpPlayer);
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                            break;

                        case CAPPRES_MAG_EVENT_SUB_ALARM_SET:
                          {
                            CAPPRES_MAGZINE_PRINT_I(("MagazinePlayerCallbackDispatcher : Sub Alarm Set Event"));
                            status = SYSTEMALARM_Set(&player->idpPlayer->subAlarmInfo,&player->idpPlayer->subDisplayTimerId);
                            if (!(SYSTEM_STATUS_IS_OK (status)))
                            {
                                CAPPRES_MAGZINE_PRINT_E(("Can't set the Alarm"));
                                status = CAPPRES_STATUS_ERROR;
                            }
                          }
                            break;

                        case CAPPRES_MAG_EVENT_SUB_ALARM_CANCEL:
                          {
                            CAPPRES_MAGZINE_PRINT_I(("MagazinePlayerCallbackDispatcher : Sub Alarm Cancel Event"));
                            if(player->idpPlayer->subDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
                            {
                                status = SYSTEMALARM_Cancel(player->idpPlayer->subDisplayTimerId);
                                if (!(SYSTEM_STATUS_IS_OK (status)))
                                {
                                    CAPPRES_MAGZINE_PRINT_E(("MagazinePlayerCallbackDispatcher : Can't Cancel the Sub Alarm"));
                                    status = CAPPRES_STATUS_ERROR;
                                }
                                player->idpPlayer->subDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                            }
                          }
                            break;

                        case CAPPRES_MAG_EVENT_SUB_DISPLAY:
                          {
                            CAPPRES_MAGZINE_PRINT_I(("IDPPlayerCallbackDispatcher : Alarm Subtitle Display Event"));
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                (void)IDPPlayerSubDisplay(player->idpPlayer);
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                           }
                            break;

                        case CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_SET:
                          {
                            CAPPRES_MAGZINE_PRINT_I(("MagazinePlayerCallbackDispatcher : Timeout Sub Alarm Set Event"));
                            status = SYSTEMALARM_Set(&player->idpPlayer->timeoutSubAlarmInfo,&player->idpPlayer->timeoutSubDisplayTimerId);
                            if (!(SYSTEM_STATUS_IS_OK (status)))
                            {
                                CAPPRES_MAGZINE_PRINT_E(("Can't set the Alarm"));
                                status = CAPPRES_STATUS_ERROR;
                            }
                          }
                            break;

                        case CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_CANCEL:
                          {
                            CAPPRES_MAGZINE_PRINT_I(("MagazinePlayerCallbackDispatcher : Timeout Sub Alarm Cancel Event"));
                            if(player->idpPlayer->timeoutSubDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
                            {
                                status = SYSTEMALARM_Cancel(player->idpPlayer->timeoutSubDisplayTimerId);
                                if (!(SYSTEM_STATUS_IS_OK (status)))
                                {
                                    CAPPRES_MAGZINE_PRINT_E(("MagazinePlayerCallbackDispatcher : Can't Cancel the Sub Alarm"));
                                    status = CAPPRES_STATUS_ERROR;
                                }
                                player->idpPlayer->timeoutSubDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                            }
                          }
                            break;

                        case CAPPRES_MAG_EVENT_TIMEOUT_SUB_CLEAR:
                          {
                            CAPPRES_MAGZINE_PRINT_I(("IDPPlayerCallbackDispatcher : Timeout Alarm Subtitle Clear Event"));
                            status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                            if (SYSTEM_STATUS_IS_OK (status))
                            {
                                (void)IDPPlayerSubClear(player->idpPlayer);
                                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                            }
                          }
                            break;

#ifdef MH_CORE_4_0_TTXT
                        case TTXT_EV_PAGE_NUMBER_TIME_OUT:
                            Ttxt_Select_page(player,TTXT_EV_PAGE_NUMBER_TIME_OUT);
                            break;
#endif
                        default :
                            CAPPRES_PRINT_E(("MagazinePlayerCallbackDispatcher Unknown event type"));
                            break;
                    }
                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_MagDispatcher_mutex);
                }
            }
        }

        has  = false;

        (void) CAPPRES_EVENTBUFFER_HasEvents ( player->driver->eventBuffer,&has);
        while (has)
        {

            status = CAPPRES_EVENTBUFFER_GetEvent ( player->driver->eventBuffer,&event);

            if (SYSTEM_STATUS_IS_OK (status))
            {
                switch (event.type)
                {
                    /* Reception du driver teletext */
                    case CAPPRES_MAG_NEW_PAGE:
                        CAPPRES_PRINT_I(("DRIVER sends a NEW_PAGE message to IDP"));
                        (void)CAPPRES_Free(event.data);
                        break;

                    case CAPPRES_MAG_NEW_PACKET:
                        CAPPRES_PRINT_I(("DRIVER sends a NEW_PACKET message to IDP"));
                        (void)CAPPRES_Free(event.data);
                        break;
                    case CAPPRES_MAG_EVENT_SET_ALARM:
                        CAPPRES_PRINT_I(("DRIVER sends SET_ALARM event"));
                        break;
                    case CAPPRES_MAG_EVENT_CANCEL_ALARM:
                        status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                        status = SYSTEMALARM_Cancel(player->idpPlayer->flashTimerId);
                        player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                        CAPPRES_PRINT_I(("DRIVER sends CANCEL_ALARM event"));
                        if (!(SYSTEM_STATUS_IS_OK (status)))
                        {
                            CAPPRES_PRINT_E(("Can't Cancel the Alarm"));
                            status = CAPPRES_STATUS_ERROR;
                        }
                        break;
                    case CAPPRES_MAG_EVENT_BLINK_PAGE:
                        CAPPRES_PRINT_I(("DRIVER sends a Blink message to IDP"));
                        break;
                    case CAPPRES_MAG_EVENT_SUB_ALARM_SET:
                        CAPPRES_PRINT_I(("DRIVER sends a SUB Alarm Set message"));
                        break;
                    case CAPPRES_MAG_EVENT_SUB_ALARM_CANCEL:
                        CAPPRES_MAGZINE_PRINT_I(("MagazinePlayerCallbackDispatcher : Alarm Cancel Event"));
                        if(player->idpPlayer->subDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
                        {
                            status = SYSTEMALARM_Cancel(player->idpPlayer->subDisplayTimerId);
                            if (!(SYSTEM_STATUS_IS_OK (status)))
                            {
                                CAPPRES_MAGZINE_PRINT_E(("MagazinePlayerCallbackDispatcher : Can't Cancel the Alarm"));
                                status = CAPPRES_STATUS_ERROR;
                            }
                            player->idpPlayer->subDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                        }
                        break;
                    case CAPPRES_MAG_EVENT_SUB_DISPLAY:
                        break;
                    case CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_SET:
                        break ;
                    case CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_CANCEL:
                      {
                        CAPPRES_MAGZINE_PRINT_I(("MagazinePlayerCallbackDispatcher : Timeout Sub Alarm Cancel Event"));
                        if(player->idpPlayer->timeoutSubDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
                        {
                            status = SYSTEMALARM_Cancel(player->idpPlayer->timeoutSubDisplayTimerId);
                            if (!(SYSTEM_STATUS_IS_OK (status))){status = CAPPRES_STATUS_ERROR;}
                            player->idpPlayer->timeoutSubDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                        }
                      }
                        break;
                    case CAPPRES_MAG_EVENT_TIMEOUT_SUB_CLEAR:
                      {
                        CAPPRES_MAGZINE_PRINT_I(("IDPPlayerCallbackDispatcher : Timeout Alarm Subtitle Clear Event"));
                        status=SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                        if (SYSTEM_STATUS_IS_OK (status))
                        {
                            (void)IDPPlayerSubClear(player->idpPlayer);
                            (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                        }
                      }
                        break;
                    default :
                        CAPPRES_PRINT_E((" MagazinePlayerCallbackDispatcher Unknown event type"));
                        break;
                }
            }
            (void)CAPPRES_EVENTBUFFER_HasEvents (player->driver->eventBuffer,&has);
        }
#ifdef MH_CORE_4_0_TTXT
 /* It releases the mutex so that the CAPPRES_MAGAZINE_PLAYER_Stop_p call
    proceeds further to stop the driver and releases the resources allocated */
        status = TTXT_IF_OSSemPost(&player_stop_mutex);
#endif
    }

    CAPPRES_PRINT_FN_EXIT(CAPPRES_TELETEXT_MAGAZINE_STATUS_OK);
    return (void *) NULL;
}

#ifdef MH_CORE_4_0_TTXT
static void CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback (void *aCallbackData)
#else
static void CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData)
#endif
{

#ifdef MH_CORE_4_0_TTXT
  CAPPRES_MAGAZINE_Player     player =&stPlayer;
#else
  CAPPRES_MAGAZINE_Player     player =(CAPPRES_MAGAZINE_Player)aCallbackData ;
#endif
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_Event               event;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback");

  event.data  =    player;
  event.type =     (int32_t)CAPPRES_MAG_EVENT_BLINK_PAGE;

#ifdef MH_CORE_4_0_TTXT
  /* Since the flash timer is expired, blink_alarm_handle has to be set NULL */
  ClearAlarm(player->idpPlayer->flashTimerInfo.alarm_id);
#endif

  status = CAPPRES_EVENTBUFFER_PostEvent(player->driver->eventBuffer,&event);
  if(!SYSTEM_STATUS_IS_OK(status))
  {
    CAPPRES_MAGZINE_PRINT_E(("Can't Post Event Blink page\n"));
  }

  CAPPRES_PRINT_FN_EXIT(CAPPRES_TELETEXT_MAGAZINE_STATUS_OK);

  return;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandle_p(uint32_t                          aStreamHandle,
                                                GFX_PixelFormat                   aPixelFormat,
                                                CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                                CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_MAGAZINE_Player     player;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartWithLocator_p");
  (void)aDisplay;
  *aPlayer = NULL;

  player = (CAPPRES_MAGAZINE_Player)CAPPRES_Alloc(sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  if (player == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine player"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step0;
  }

  (void)memset(player, 0, sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  player->display[0] = *aDisplay;
  player->pixelFormat = aPixelFormat;

  status = CAPPRES_DRIVER_Create (&player->driver);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create a magazine driver"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step1;
  }

  player->driver->withStreamHandle = true;
  player->driver->streamHandle = aStreamHandle;
#ifdef MH_CORE_4_0_TTXT
  player->driver->subPageDisplayDelay = SUBT_PAGE_DISPLAY_DELAY;
 #else
  player->driver->subPageDisplayDelay = g_cappresConfig.MagDisplayDelay;
 #endif
  player->idpPlayer = (IDP_Player)CAPPRES_Alloc(sizeof(struct IDP_Player_Tag_));

  if (player->idpPlayer == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine idpPlayer"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step2;
  }

  (void)memset(player->idpPlayer, 0, sizeof(struct IDP_Player_Tag_));

#ifdef MH_CORE_4_0_TTXT
  player->idpPlayer->subPageTimeoutDelay  =  SUBT_PAGE_TIMEOUT_DELAY;
  player->idpPlayer->subIgnoreEmptyPages  =  SUBT_IGNORE_EMPTY_PAGES;
#else
  player->idpPlayer->subPageTimeoutDelay  =  g_cappresConfig.MagTimeoutDelay;
  player->idpPlayer->subIgnoreEmptyPages  =  g_cappresConfig.MagIgnoreEmptyPages;
#endif

  player->idpPlayer->capDisplay[0] =  player->display[0];
  player->idpPlayer->capDriver  =  player->driver;
  player->idpPlayer->pixelFormat  =  aPixelFormat;
  /* below are not needed for core for setting timer */
#ifndef MH_CORE_4_0_TTXT
  player->idpPlayer->flashTimerInfo.is_absolute = false;
#ifdef ENABLE_LP64_SUPPORT
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uintptr_t) player;
#else
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uint32_t) player;
#endif /* ENABLE_LP64_SUPPORT */
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.callback = CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.timeout = (uint32_t) BLINKING_TIME;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.is_repeating =  false;
#endif
  player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;

  (void)N_TTX_InitTELETEXT_TYPE(player->idpPlayer);
  (void)N_TTX_InitTltnum(player->idpPlayer,DEFAULT_INITIAL_PAGE);

  /*start a player event dispatcher*/
  status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (&player->thread, CAPPRES_CONFIG_FILE_NAME, CAPPRES_MAGAZINE_PLAYER_THREAD);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Init thread from config file"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  status = SYSTEMUTIL_THR_SetDetachState (&player->thread, SYSTEMUTIL_THR_STATE_JOINABLE);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Set Thread State"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }
  player->isRunning=true;
  status = SYSTEMUTIL_THR_Create (&player->thread, CAPPRES_MAGAZINE_PLAYER_THREAD, MagazinePlayerCallbackDispatcher, (void*) player, cappres_player_systemutil_context);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create the player thread"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  *aPlayer = player;
   goto player_step0;

player_step3 :
  N_TTX_QuitTltnum(player->idpPlayer);
  N_TTX_QuitTELETEXT_TYPE(player->idpPlayer);
  (void) CAPPRES_Free(player->idpPlayer);
player_step2 :
  (void)CAPPRES_DRIVER_Term(player->driver);
player_step1 :
  (void)CAPPRES_Free(player);
player_step0 :
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartWithLocator_p");
  return status;
}

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage_p( uint32_t                          aStreamHandle,
                                                          GFX_PixelFormat                   aPixelFormat,
                                                          CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                                          int32_t                            aPageNumber,
                                                          int32_t                            aMagNumber,
                                                          CAPPRES_MAGAZINE_Player           *aPlayer)

{
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_MAGAZINE_Player     player;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage_p");
  (void)aDisplay;
  *aPlayer = NULL;

  player = (CAPPRES_MAGAZINE_Player)CAPPRES_Alloc(sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  if (player == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine player"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step0;
  }

  (void)memset(player, 0, sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  player->display[0] = *aDisplay;
  player->pixelFormat = aPixelFormat;

  status = CAPPRES_DRIVER_Create (&player->driver);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create a magazine driver"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step1;
  }

  player->driver->withStreamHandle = true;
  player->driver->streamHandle = aStreamHandle;
#ifdef MH_CORE_4_0_TTXT
  player->driver->subPageDisplayDelay = SUBT_PAGE_DISPLAY_DELAY;
#else
  player->driver->subPageDisplayDelay = g_cappresConfig.MagDisplayDelay;
#endif


  player->idpPlayer = (IDP_Player)CAPPRES_Alloc(sizeof(struct IDP_Player_Tag_));

  if (player->idpPlayer == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine idpPlayer"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step2;
  }

  (void)memset(player->idpPlayer, 0, sizeof(struct IDP_Player_Tag_));

#ifdef MH_CORE_4_0_TTXT
  player->idpPlayer->subPageTimeoutDelay  =  SUBT_PAGE_TIMEOUT_DELAY;
  player->idpPlayer->subIgnoreEmptyPages  =  SUBT_IGNORE_EMPTY_PAGES;
#else
  player->idpPlayer->subPageTimeoutDelay  =  g_cappresConfig.MagTimeoutDelay;
  player->idpPlayer->subIgnoreEmptyPages  =  g_cappresConfig.MagIgnoreEmptyPages;
#endif


  player->idpPlayer->capDisplay[0] =  player->display[0];
  player->idpPlayer->capDriver  =  player->driver;
  player->idpPlayer->pixelFormat  =  aPixelFormat;
#ifndef MH_CORE_4_0_TTXT
  player->idpPlayer->flashTimerInfo.is_absolute = false;
#ifdef ENABLE_LP64_SUPPORT
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uintptr_t) player;
#else
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uint32_t) player;
#endif /* ENABLE_LP64_SUPPORT */
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.callback = CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.timeout = (uint32_t) BLINKING_TIME;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.is_repeating =  false;
#endif
  player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;

  (void)N_TTX_InitTELETEXT_TYPE(player->idpPlayer);
  (void)N_TTX_InitTltnum(player->idpPlayer,(uint16_t)((aMagNumber*100)+aPageNumber));

  /*start a player event dispatcher*/
  status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (&player->thread, CAPPRES_CONFIG_FILE_NAME, CAPPRES_MAGAZINE_PLAYER_THREAD);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Init thread from config file"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  status = SYSTEMUTIL_THR_SetDetachState (&player->thread, SYSTEMUTIL_THR_STATE_JOINABLE);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Set Thread State"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }
  player->isRunning=true;
  status = SYSTEMUTIL_THR_Create (&player->thread, CAPPRES_MAGAZINE_PLAYER_THREAD, MagazinePlayerCallbackDispatcher, (void*) player, cappres_player_systemutil_context);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create the player thread"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  *aPlayer = player;
   goto player_step0;

player_step3 :
  N_TTX_QuitTltnum(player->idpPlayer);
  N_TTX_QuitTELETEXT_TYPE(player->idpPlayer);
  (void) CAPPRES_Free(player->idpPlayer);
player_step2 :
  (void)CAPPRES_DRIVER_Term(player->driver);
player_step1 :
  (void)CAPPRES_Free(player);
player_step0 :
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage_p");
  return status;
}

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithStreamHandle_p( uint32_t                          aStreamHandle,
                                                               GFX_PixelFormat                   aPixelFormat,
                                                               CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                                               int32_t                           aPageNumber,
                                                               int32_t                           aMagNumber,
                                                               CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_MAGAZINE_Player     player;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithLocator_p");
  (void)aDisplay;
  *aPlayer = NULL;

  player = (CAPPRES_MAGAZINE_Player)CAPPRES_Alloc(sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  if (player == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine player"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step0;
  }

  (void)memset(player, 0, sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  player->display[0] = *aDisplay;
  player->pixelFormat = aPixelFormat;

  status = CAPPRES_DRIVER_Create (&player->driver);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create a magazine driver"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step1;
  }

  player->driver->withStreamHandle = true;
  player->driver->streamHandle = aStreamHandle;
#ifdef MH_CORE_4_0_TTXT
  player->driver->subPageDisplayDelay = SUBT_PAGE_DISPLAY_DELAY;
#else
  player->driver->subPageDisplayDelay = g_cappresConfig.MagDisplayDelay;
#endif

  player->idpPlayer = (IDP_Player)CAPPRES_Alloc(sizeof(struct IDP_Player_Tag_));

  if (player->idpPlayer == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine idpPlayer"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step2;
  }

  (void)memset(player->idpPlayer, 0, sizeof(struct IDP_Player_Tag_));

#ifdef MH_CORE_4_0_TTXT
  player->idpPlayer->subPageTimeoutDelay  =  SUBT_PAGE_TIMEOUT_DELAY;
  player->idpPlayer->subIgnoreEmptyPages  =  SUBT_IGNORE_EMPTY_PAGES;
#else
  player->idpPlayer->subPageTimeoutDelay  =  g_cappresConfig.MagTimeoutDelay;
  player->idpPlayer->subIgnoreEmptyPages  =  g_cappresConfig.MagIgnoreEmptyPages;
#endif

  player->idpPlayer->capDisplay[0] =  player->display[0];
  player->idpPlayer->capDriver  =  player->driver;
  player->idpPlayer->pixelFormat  =  aPixelFormat;
  /* below are not needed for core for setting timer */
#ifndef MH_CORE_4_0_TTXT
  player->idpPlayer->flashTimerInfo.is_absolute = false;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uint32_t) player;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.callback = CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.timeout = (uint32_t) BLINKING_TIME;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.is_repeating =  false;
#endif
  player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;

  (void)N_TTX_InitTELETEXT_TYPE(player->idpPlayer);
  (void)N_TTX_Init_SUBTITLE_TYPE(player->idpPlayer,(aMagNumber*100)+aPageNumber);

  /*start a player event dispatcher*/
  status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (&player->thread, CAPPRES_CONFIG_FILE_NAME, CAPPRES_MAGAZINE_PLAYER_THREAD);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Init thread from config file"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  status = SYSTEMUTIL_THR_SetDetachState (&player->thread, SYSTEMUTIL_THR_STATE_JOINABLE);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Set Thread State"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }
  player->isRunning=true;
  status = SYSTEMUTIL_THR_Create (&player->thread, CAPPRES_MAGAZINE_PLAYER_THREAD, MagazinePlayerCallbackDispatcher, (void*) player, cappres_player_systemutil_context);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create the player thread"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  *aPlayer = player;
   goto player_step0;

player_step3 :
  N_TTX_Quit_SUBTITLE_TYPE(player->idpPlayer);
  N_TTX_QuitTELETEXT_TYPE(player->idpPlayer);
  (void) CAPPRES_Free(player->idpPlayer);
player_step2 :
  (void)CAPPRES_DRIVER_Term(player->driver);
player_step1 :
  (void)CAPPRES_Free(player);
player_step0 :
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithLocator_p");
  return status;
}




SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_Start_p(GFX_PixelFormat                   aPixelFormat,
                                CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_MAGAZINE_Player     player;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_Start_p");
  (void)aDisplay;
  *aPlayer = NULL;

   /* commented since the pointer "payer" is made as global and pointed to a global object */
#ifndef MH_CORE_4_0_TTXT
  player = (CAPPRES_MAGAZINE_Player)CAPPRES_Alloc(sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  if (player == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine player"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step0;
  }
#else
  player = &stPlayer;

  status = SYSTEMUTIL_THR_MutexInit(&cappres_idp_mutex, NULL, NULL);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Initialise IDP Mutex"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step0;
  }

  if (NULL == player_stop_mutex)
  {
    player_stop_mutex = TTXT_IF_OSSemCreate(0);
  }
#endif

  (void)memset(player, 0, sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  player->display[0] = *aDisplay;
  player->pixelFormat = aPixelFormat;

  status = CAPPRES_DRIVER_Create (&player->driver);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create a magazine driver"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step1;
  }

#ifdef MH_CORE_4_0_TTXT
  player->driver->subPageDisplayDelay = SUBT_PAGE_DISPLAY_DELAY;
#else
  player->driver->subPageDisplayDelay = g_cappresConfig.MagDisplayDelay;
#endif

  player->idpPlayer = (IDP_Player)CAPPRES_Alloc(sizeof(struct IDP_Player_Tag_));

  if (player->idpPlayer == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine idpPlayer"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step2;
  }

  (void)memset(player->idpPlayer, 0, sizeof(struct IDP_Player_Tag_));

#ifdef MH_CORE_4_0_TTXT
  player->idpPlayer->subPageTimeoutDelay  =  SUBT_PAGE_TIMEOUT_DELAY;
  player->idpPlayer->subIgnoreEmptyPages  =  SUBT_IGNORE_EMPTY_PAGES;
#else
  player->idpPlayer->subPageTimeoutDelay  =  g_cappresConfig.MagTimeoutDelay;
  player->idpPlayer->subIgnoreEmptyPages  =  g_cappresConfig.MagIgnoreEmptyPages;
#endif

  player->idpPlayer->capDisplay[0] =  player->display[0];
  player->idpPlayer->capDriver  =  player->driver;
  player->idpPlayer->pixelFormat  =  aPixelFormat;

#ifdef MH_CORE_4_0_TTXT
  player->idpPlayer->flashTimerInfo.AlarmCallback = CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback;
  player->idpPlayer->flashTimerInfo.alarm_id = BLINKING_ALARM_ID;
  player->idpPlayer->flashTimerInfo.alarm_duration = BLINKING_TIME;
#else
  player->idpPlayer->flashTimerInfo.is_absolute = false;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uint32_t) player;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.callback = CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.timeout = (uint32_t) BLINKING_TIME;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.is_repeating =  false;
#endif
  player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;

  (void)N_TTX_InitTELETEXT_TYPE(player->idpPlayer);
  (void)N_TTX_InitTltnum(player->idpPlayer,DEFAULT_INITIAL_PAGE);

  /*start a player event dispatcher*/
  status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (&player->thread, CAPPRES_CONFIG_FILE_NAME, CAPPRES_MAGAZINE_PLAYER_THREAD);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Init thread from config file"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  status = SYSTEMUTIL_THR_SetDetachState (&player->thread, SYSTEMUTIL_THR_STATE_JOINABLE);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Set Thread State"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  player->isRunning = true;
  /* kick the magazine player task */
  status = TTXT_IF_OSSemPost(&player_kick_off_sem);

  status = SYSTEMUTIL_THR_Create (&player->thread, CAPPRES_MAGAZINE_PLAYER_THREAD, MagazinePlayerCallbackDispatcher, (void*) player, cappres_player_systemutil_context);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create the player thread"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  *aPlayer = player;
   goto player_step0;

player_step3 :
  N_TTX_QuitTltnum(player->idpPlayer);
  N_TTX_QuitTELETEXT_TYPE(player->idpPlayer);
  (void) CAPPRES_Free(player->idpPlayer);
player_step2 :
  (void)CAPPRES_DRIVER_Term(player->driver);
player_step1 :
/* VERY IMPORTANT: commented since we made the player as global */
#ifndef MH_CORE_4_0_TTXT
  (void)CAPPRES_Free(player);
#endif
player_step0 :
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_Start_p");
  return status;
}

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode_p(GFX_PixelFormat                   aPixelFormat,
                                              CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                              int32_t                           aPageNumber,
                                              int32_t                           aMagNumber,
                                              CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_MAGAZINE_Player     player;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode_p");
  (void)aDisplay;
  *aPlayer = NULL;

  player = (CAPPRES_MAGAZINE_Player)CAPPRES_Alloc(sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  if (player == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine player"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step0;
  }

  (void)memset(player, 0, sizeof(struct CAPPRES_MAGAZINE_Player_Tag_));

  player->display[0] = *aDisplay;
  player->pixelFormat = aPixelFormat;

  status = CAPPRES_DRIVER_Create (&player->driver);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create a magazine driver"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step1;
  }

#ifdef MH_CORE_4_0_TTXT
  player->driver->subPageDisplayDelay = SUBT_PAGE_DISPLAY_DELAY;
#else
  player->driver->subPageDisplayDelay = g_cappresConfig.MagDisplayDelay;
#endif

  player->idpPlayer = (IDP_Player)CAPPRES_Alloc(sizeof(struct IDP_Player_Tag_));

  if (player->idpPlayer == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine idpPlayer"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   goto player_step2;
  }

  (void)memset(player->idpPlayer, 0, sizeof(struct IDP_Player_Tag_));

#ifdef MH_CORE_4_0_TTXT
  player->idpPlayer->subPageTimeoutDelay  =  SUBT_PAGE_TIMEOUT_DELAY;
  player->idpPlayer->subIgnoreEmptyPages  =  SUBT_IGNORE_EMPTY_PAGES;
#else
  player->idpPlayer->subPageTimeoutDelay  =  g_cappresConfig.MagTimeoutDelay;
  player->idpPlayer->subIgnoreEmptyPages  =  g_cappresConfig.MagIgnoreEmptyPages;
#endif

  player->idpPlayer->capDisplay[0] =  player->display[0];
  player->idpPlayer->capDriver  =  player->driver;
  player->idpPlayer->pixelFormat  =  aPixelFormat;

  /* below are not needed for core for setting timer */
#ifndef MH_CORE_4_0_TTXT
  player->idpPlayer->flashTimerInfo.is_absolute = false;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.user_data = (uint32_t) player;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.callback = CAPPRES_MAGAZINE_PLAYER_BlinkTimerCallback;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.timeout = (uint32_t) BLINKING_TIME;
  player->idpPlayer->flashTimerInfo.alarm_data.rel_info.is_repeating =  true;
#endif
  player->idpPlayer->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;

  (void)N_TTX_InitTELETEXT_TYPE(player->idpPlayer);
  (void)N_TTX_Init_SUBTITLE_TYPE(player->idpPlayer,(aMagNumber*100)+aPageNumber);

  /*start a player event dispatcher*/
  status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (&player->thread, CAPPRES_CONFIG_FILE_NAME, CAPPRES_MAGAZINE_PLAYER_THREAD);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Init thread from config file"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  status = SYSTEMUTIL_THR_SetDetachState (&player->thread, SYSTEMUTIL_THR_STATE_JOINABLE);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't Set Thread State"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }
  player->isRunning = true;
  status = SYSTEMUTIL_THR_Create (&player->thread, CAPPRES_MAGAZINE_PLAYER_THREAD, MagazinePlayerCallbackDispatcher, (void*) player, cappres_player_systemutil_context);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create the player thread"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    goto player_step3;
  }

  *aPlayer = player;
   goto player_step0;

player_step3 :
  N_TTX_Quit_SUBTITLE_TYPE(player->idpPlayer);
  N_TTX_QuitTELETEXT_TYPE(player->idpPlayer);
  (void) CAPPRES_Free(player->idpPlayer);
player_step2 :
  (void)CAPPRES_DRIVER_Term(player->driver);
player_step1 :
  (void)CAPPRES_Free(player);
player_step0 :
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode_p");
  return status;
}

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_Stop_p(CAPPRES_MAGAZINE_Player  aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_Event    event;
  void *returnCode;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_Stop_p");

  if (aPlayer == NULL)
  {
    CAPPRES_PRINT_E(("Try to stop a NULL player"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    return status;
  }

  event.data = aPlayer;

  event.type = (int32_t)CAPPRES_MAG_EVENT_CANCEL_ALARM;
  status = CAPPRES_EVENTBUFFER_PostEvent(aPlayer->driver->eventBuffer,&event);

  event.type = (int32_t)CAPPRES_MAG_EVENT_SUB_ALARM_CANCEL;
  status = CAPPRES_EVENTBUFFER_PostEvent(aPlayer->driver->eventBuffer,&event);
  
  event.type = (int32_t)CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_CANCEL;
  status = CAPPRES_EVENTBUFFER_PostEvent(aPlayer->driver->eventBuffer,&event);
  
  /* Waiting for the end of the dispatcher thread */
  status = SYSTEMUTIL_THR_Join(&aPlayer->thread , &returnCode);

#ifdef MH_CORE_4_0_TTXT
  Ttxt_Select_page(aPlayer, TTXT_EV_MAGAZINE_PLAYER_STOP);

  /* Signal to the dispatcher thread to stop  */
  aPlayer->isRunning = false;

  /* It should wait untill all the messages in the Teletext queue are processed */
  status = TTXT_IF_OSSemPend(&player_stop_mutex);
#endif

  /* to clear the OSD area */
  Nettoie_OSD(aPlayer->idpPlayer);

  /* Page requests should be cleared from driver's request array before
     freeing the allcoated memory of driver */
  N_TTX_QuitTltnum(aPlayer->idpPlayer);
  N_TTX_Quit_SUBTITLE_TYPE(aPlayer->idpPlayer);
  N_TTX_QuitTELETEXT_TYPE(aPlayer->idpPlayer);

  (void)CAPPRES_Free (aPlayer->idpPlayer);

  status = CAPPRES_DRIVER_Term(aPlayer->driver);

  /* VERY IMPORTANT: commented since we made the player as global */
#ifndef MH_CORE_4_0_TTXT
  (void)CAPPRES_Free (aPlayer);
#else
  (void)SYSTEMUTIL_THR_MutexDestroy(&cappres_idp_mutex);
#endif

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_Stop_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SendPES_p(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t*   aPes,uint8_t*   aPesLimit,ClockValue  aCurrent_STC)
{
  SYSTEM_STATUS         status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  Int64                 stc,driver_stc;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SendPES_p");
  (void)aPlayer;
  (void)aPes;
  (void)aPesLimit;
  if (aPlayer->driver)
  {
    #if 1
    stc.high = (Int32)aCurrent_STC.high;
    stc.low =  aCurrent_STC.low;

    driver_stc.high = (aPlayer->driver->stc).high;
    driver_stc.low = (aPlayer->driver->stc).low;

    if(ll_gt(stc, driver_stc))
    {
      aPlayer->driver->stc =  aCurrent_STC;
    }
    #else
    aPlayer->driver->stc =  aCurrent_STC;
    #endif
    }
    (void)CAPPRES_DRIVER_SendPes(aPlayer->driver,aPes,aPesLimit);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SendPES_p");
  return status;
}




SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SelectPage_p(CAPPRES_MAGAZINE_Player  aPlayer,int32_t   aPage)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SelectPage_p");

  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);

  /* If we are in teletext subtitle page and trying to select teletext magazine page then
     background area(which will be in transparent mode) has to be set to opaque mode and
     Efface_OSD() should be called to display the page in opaque background */
  if (aPlayer->idpPlayer->N_TLTNUM_background_fill == TRANSPARENT)
  {
      aPlayer->idpPlayer->N_TLTNUM_background_fill = (uint32_t)IDP_BLACK;
      Efface_OSD(aPlayer->idpPlayer);
  }

  /* All alarms of the last selected subtitle page has to be cancelled before selecting
     a new subtitle page. Earlier events were posted to cancel the alarms. Sometimes the
     newly selected subtitle page received before the cancel alarm events received. In
     that case, the cancel alarm event will erase the timer for the new subtitle page.
     This leads to subtitle missing */
  TeletextMagazineAlarmCancelAll(aPlayer->idpPlayer);

  /* when a new subtitle page is selected, display array of the last selected subtitle
     page has to be removed. This prevents adding of newly selected subtitle page data
     after all inserted elements of last page */
  if(aPlayer->idpPlayer->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE)
  {
     RemoveAllDisplayElements(aPlayer->idpPlayer);
  }

  N_TLTNUM_New_page(aPlayer->idpPlayer,(uint32_t)aPage);

  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SelectPage_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage_p(CAPPRES_MAGAZINE_Player  aPlayer,int32_t   aPageNumber,int32_t   aMagNumber)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage_p");
  (void)aPlayer;
  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
  N_TLTNUM_New_page((IDP_Player)aPlayer->idpPlayer,((uint32_t)aMagNumber*(uint32_t)100) + (uint32_t)aPageNumber);
  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_ActivateDisplay_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;


  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_ActivateDisplay_p");
  (void)aPlayer;
  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
  if (aFlag)
  {
    N_TLTNUM_Display(aPlayer->idpPlayer);
  }
  else
  {
    N_TLTNUM_Undisplay(aPlayer->idpPlayer);
  }
  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_ActivateDisplay_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_NavigatePage_p(CAPPRES_MAGAZINE_Player  aPlayer,CAPPRES_MAGAZINE_Navigation   aNav)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_NavigatePage_p");
  (void)aPlayer;
  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);

  /* If we are in teletext subtitle page and trying to select teletext magazine page then
     background area(which will be in transparent mode) has to be set to opaque mode and
     Efface_OSD() should be called to display the page in opaque background. We should only
     set the black background when we are in subtitle page and trying to access the next
     or previous page */
  if ((aPlayer->idpPlayer->N_TLTNUM_background_fill == TRANSPARENT)
      &&((aNav == CAPPRES_MAGAZINE_NavigationNextPage)||(aNav == CAPPRES_MAGAZINE_NavigationPreviousPage)))
  {
      aPlayer->idpPlayer->N_TLTNUM_background_fill = (uint32_t)IDP_BLACK;
      Efface_OSD(aPlayer->idpPlayer);
  }

  /* All alarms of the last selected subtitle page has to be cancelled before selecting
     a new subtitle page. Earlier events were posted to cancel the alarms. Sometimes the
     newly selected subtitle page received before the cancel alarm events received. In
     that case, the cancel alarm event will erase the timer for the new subtitle page.
     This leads to subtitle missing */
  TeletextMagazineAlarmCancelAll(aPlayer->idpPlayer);

  /* when a new subtitle page is selected, display array of the last selected subtitle
     page has to be removed. This prevents adding of newly selected subtitle page data
     after all inserted elements of last page */
  if(aPlayer->idpPlayer->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE)
  {
     RemoveAllDisplayElements(aPlayer->idpPlayer);
  }

  switch (aNav)
  {
   case CAPPRES_MAGAZINE_NavigationNextPage: N_TLTNUM_Select_next_page(aPlayer->idpPlayer); break;
   case CAPPRES_MAGAZINE_NavigationPreviousPage: N_TLTNUM_Select_previous_page(aPlayer->idpPlayer); break;
   case CAPPRES_MAGAZINE_NavigationNextSubPage: N_TLTNUM_Next_sub_page(aPlayer->idpPlayer); break;
   case CAPPRES_MAGAZINE_NavigationPreviousSubPage: N_TLTNUM_Previous_sub_page(aPlayer->idpPlayer);break;
   case CAPPRES_MAGAZINE_NavigationRed: N_TLTNUM_Fasttext(aPlayer->idpPlayer,TLT_RED); break;
   case CAPPRES_MAGAZINE_NavigationGreen: N_TLTNUM_Fasttext(aPlayer->idpPlayer,TLT_GREEN); break;
   case CAPPRES_MAGAZINE_NavigationYellow: N_TLTNUM_Fasttext(aPlayer->idpPlayer,TLT_YELLOW); break;
   case CAPPRES_MAGAZINE_NavigationBlue: N_TLTNUM_Fasttext(aPlayer->idpPlayer,TLT_BLUE); break;

   default: CAPPRES_PRINT_E(("Unknown navigation mode"));
  }
  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_NavigatePage_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetRolling_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SetRolling_p");
  (void)aPlayer;
  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
  if ( aFlag)
  {
    N_TLTNUM_Rolling_start (aPlayer->idpPlayer);
  }
  else
  {
    N_TLTNUM_Rolling_stop(aPlayer->idpPlayer);
  }
  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SetRolling_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetConceal_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SetConceal_p");
  (void)aPlayer;
  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
  if ( aFlag)
  {
    N_TLTNUM_Conceal(aPlayer->idpPlayer);
  }
  else
  {
    N_TLTNUM_Reveal(aPlayer->idpPlayer);
  }
  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SetConceal_p");
  return status;
}


SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground_p");
  (void)aPlayer;
  (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
  if ( aFlag)
  {
   N_TLTNUM_Transparent_mode(aPlayer->idpPlayer);
  }
  else
  {
   N_TLTNUM_Opaque_mode(aPlayer->idpPlayer);
  }
  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground_p");
  return status;
}

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_DisplayPageNum_p(CAPPRES_MAGAZINE_Player  aPlayer,const char * aPageNum)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  char str[5];

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_DisplayPageNum_p");
  (void)aPlayer;
  sprintf( str,"%c",(aPlayer->idpPlayer->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL);
  (void)strncat(str,aPageNum,3);

  sprintf( aPlayer->idpPlayer->N_TLTNUM_ligne_0, str);
  aPlayer->idpPlayer->N_TLTNUM_ligne_0 [4]= ' ';
  CLA_tltxt_packet_X0_decode(aPlayer->idpPlayer);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_DisplayPageNum_p");
  return status;
}
/* BELOW ARE THE APIs IMPLEMENTED FOR PORTING TTXT MAGAZINE PLAYER INTO MH CORE 4.0 */
#ifdef MH_CORE_4_0_TTXT
/***************************************************************************
 Function Name  : TeletextTask
 Description    : Teletext Decoder task
 Parameters:    : void *data
 Changes : None
 Returns:       : None
 ***************************************************************************/
void TeletextTask(void *data)
{
  MagazinePlayerCallbackDispatcher (data);
}

/***************************************************************************
 Function Name  : ClearOSDAndDrawCurrentPage
 Description    : A function to re-draw the currently displayed magazine page
 Parameters    :    IN: CAPPRES_MAGAZINE_Player
 Changes : None
 Returns:       : SYSTEM_STATUS
 ***************************************************************************/
SYSTEM_STATUS
ClearOSDAndDrawCurrentPage(CAPPRES_MAGAZINE_Player  aPlayer )
{
    SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
    void Efface_OSD(IDP_Player player);
    uint16_t ui16CurrentlyEnteredPage;

    CAPPRES_PRINT_FN_ENTRY("ClearOSDAndDrawCurrentPage");

    /* First reset the page entry flags by passing the below Event */
    Ttxt_Select_page(aPlayer, TTXT_EV_STOP_PAGE_ENTRY);

    (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
    /* to fille the OSD area */
    Efface_OSD(aPlayer->idpPlayer);
    ui16CurrentlyEnteredPage = (NO_PAGE == aPlayer->idpPlayer->N_TLTNUM_curr_page_number_entree)?FIRST_POSSIBLE_PAGE_NUMBER:aPlayer->idpPlayer->N_TLTNUM_curr_page_number_entree;
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

    status = CAPPRES_MAGAZINE_PLAYER_SelectPage_p(aPlayer, ui16CurrentlyEnteredPage);

    CAPPRES_PRINT_FN_EXIT("ClearOSDAndDrawCurrentPage");

    return status;
}

/***************************************************************************
 Function Name  : GetCurrentPageNum
 Description    : A function to  return the currntly entered page number by the user
 Parameters:    : None
 Changes : None
 Returns:       : uint16_t
 ***************************************************************************/
static uint16_t GetCurrentPageNum(void)
{
    uint16_t ui16CurrentlyEnteredPage;
    CAPPRES_MAGAZINE_Player player = &stPlayer;

    (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
    ui16CurrentlyEnteredPage = player->idpPlayer->N_TLTNUM_curr_page_number_entree;
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
    return (ui16CurrentlyEnteredPage);
}

/***************************************************************************
 Function Name  : Ttxt_Select_page
 Description    : A function to start teletext navigation.
 Parameters     : IN : CAPPRES_MAGAZINE_Player
                  IN : ULONG - one of the digits of a teletext page number
 Changes : None
 Returns:       : SYSTEM_STATUS
 ***************************************************************************/
void Ttxt_Select_page(CAPPRES_MAGAZINE_Player cappres_magazine_player, ULONG event)
{
    static int ttxtpage =0;
    static int ttxcount = 0;

    /*
     * The below NULL check is required to prevent the processing any key(page up/down)
     * sent by application even before the teletext magazine is initialised.
     * The case arises as a timing issue since the initialisation of the magazine
     * happens from the SDF task, but the page change request asynchronously comes
     * from Application.
     */

    if ( cappres_magazine_player != NULL )
    {
        switch (event)
        {
            case EV_IR_KEY_ZERO:
            case EV_IR_KEY_ONE:
            case EV_IR_KEY_TWO:
            case EV_IR_KEY_THREE:
            case EV_IR_KEY_FOUR:
            case EV_IR_KEY_FIVE:
            case EV_IR_KEY_SIX:
            case EV_IR_KEY_SEVEN:
            case EV_IR_KEY_EIGHT:
            case EV_IR_KEY_NINE:
             event = event - EV_IR_KEY_ZERO;
             CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);

            if ( ttxtpage == 0 )
            {
                if ( (0 != event)  && ( 9 != event) )
                {
                    ttxtpage = event;
                    (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                    sprintf( cappres_magazine_player->idpPlayer->N_TLTNUM_ligne_0, "%c%d--",(cappres_magazine_player->idpPlayer->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL,  ttxtpage);
                    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                    (void)TimerSetTimerEx(&timer_id_teletext, NUMBER_OF_SECS_TTXT_PAGE_TIMEOUT*NUMBER_OF_OS_TICKS_PER_SECOND, TTXT_EV_QUEUE,TTXT_TASK,TTXT_TASK, TTXT_EV_PAGE_NUMBER_TIME_OUT);
                    ttxcount++;
                }
            }
            else if ( ttxtpage < 10 )
            {
                ttxtpage = ttxtpage * 10 + event;
                (void)TimerClearTimerEx(TTXT_TASK, timer_id_teletext);
                (void)TimerSetTimerEx(&timer_id_teletext, NUMBER_OF_SECS_TTXT_PAGE_TIMEOUT*NUMBER_OF_OS_TICKS_PER_SECOND, TTXT_EV_QUEUE,TTXT_TASK,TTXT_TASK, TTXT_EV_PAGE_NUMBER_TIME_OUT);
                (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                sprintf( cappres_magazine_player->idpPlayer->N_TLTNUM_ligne_0, "%c%d-", (cappres_magazine_player->idpPlayer->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL,  ttxtpage);
                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                ttxcount++;
            }
            else if ( ttxtpage < 99 )
            {
                ttxtpage = ttxtpage * 10 + event;
                (void)TimerClearTimerEx(TTXT_TASK, timer_id_teletext);
                (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                sprintf( cappres_magazine_player->idpPlayer->N_TLTNUM_ligne_0, "%c%d", (cappres_magazine_player->idpPlayer->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL,  ttxtpage);
                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);
                ttxcount++;
            }
            (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
            cappres_magazine_player->idpPlayer->N_TLTNUM_ligne_0 [4]= ' ';
            CLA_tltxt_packet_X0_decode(cappres_magazine_player->idpPlayer);
            (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

            if (3 == ttxcount )
            {
                CAPPRES_MAGAZINE_PLAYER_SelectPage(cappres_magazine_player,ttxtpage);
                ttxtpage = ttxcount = 0;
            }
            break;

            case TTXT_EV_PAGE_NUMBER_TIME_OUT:
            {
                uint16_t    ui16PageNo = GetCurrentPageNum( );

                if (NO_PAGE == ui16PageNo )
                {
                    (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                    ui16PageNo = cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_request;
                    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

                    if ((  ui16PageNo <100 ) || ( ui16PageNo > 899))
                   {
                      ui16PageNo = 100;
                   }
                }

                (void) SYSTEMUTIL_THR_MutexLock(&cappres_idp_mutex);
                sprintf( cappres_magazine_player->idpPlayer->N_TLTNUM_ligne_0, "%c%d",(cappres_magazine_player->idpPlayer->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL,  ui16PageNo );
                cappres_magazine_player->idpPlayer->N_TLTNUM_ligne_0 [4]= ' ';
                CLA_tltxt_packet_X0_decode(cappres_magazine_player->idpPlayer);
                (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_idp_mutex);

                ttxtpage = ttxcount = 0;
            }
            break;

            case TTXT_EV_MAGAZINE_PLAYER_STOP:
                ttxtpage = ttxcount = 0;  /* reset the count and page number when magazine player is stopped */
                break;

            case TTXT_EV_STOP_PAGE_ENTRY:
                ttxtpage = ttxcount = 0;  /* reset the count and page number when this event is received */
                break;

            case EV_IR_KEY_TTXT_PREV_PAGE:
                ttxtpage = ttxcount = 0;
                CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);
                CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationPreviousPage);
                break;

            case EV_IR_KEY_TTXT_NEXT_PAGE:
                ttxtpage = ttxcount = 0;
                CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);
                CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationNextPage);
                break;

            case EV_IR_KEY_TTXT_PREV_SUB_PAGE:
                ttxtpage = ttxcount = 0;
                if((cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number == cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_entree)
                    && (cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number != NO_PAGE))
                {
                    CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,false);
                    CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationPreviousSubPage);
                }
                break;

            case EV_IR_KEY_TTXT_NEXT_SUB_PAGE:
                ttxtpage = ttxcount = 0;
                if((cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number == cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_entree)
                    && (cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number != NO_PAGE))

                {
                    CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,false);
                    CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationNextSubPage);
                }
                break;

            case EV_IR_KEY_RED:
                ttxtpage = ttxcount = 0;

                if(cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number == cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_entree)
                {
                    CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);
                    CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationRed);
                }
                break;

            case EV_IR_KEY_GREEN:
                ttxtpage = ttxcount = 0;

                if(cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number == cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_entree)
                {
                    CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);
                    CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationGreen);
                }
                break;

            case EV_IR_KEY_YELLOW:
                ttxtpage = ttxcount = 0;

                if(cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number == cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_entree)
                {
                    CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);
                    CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationYellow);
                }
                break;

            case EV_IR_KEY_BLUE:
                ttxtpage = ttxcount = 0;

                if(cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number == cappres_magazine_player->idpPlayer->N_TLTNUM_curr_page_number_entree)
                {
                    CAPPRES_MAGAZINE_PLAYER_SetRolling(cappres_magazine_player,true);
                    CAPPRES_MAGAZINE_PLAYER_NavigatePage(cappres_magazine_player,CAPPRES_MAGAZINE_NavigationBlue);
                }
                break;

             default:
                break;
        }
    }
}

CAPPRES_MAGAZINE_Player GetMagazinePlayer( void )
{
    return &stPlayer;
}

#endif
