#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif


#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_ttx_hamming.h"
#endif

#include "cappres_friend.h"

#ifdef ENABLE_TTML_SUBTITLES
#include "longlong.h"
#else
#include "LongLong.h"
#endif
#include "cappres_horizontal_subt_common.h"
#include "cappres_horizontal_subt_profile_manager.h"

#ifdef ENABLE_TTML_SUBTITLES
#include "coretask.h"
#endif

#define   CAPPRES_READER_PRINT_I(MESSAGE)                       CAPPRES_PRINT_I(MESSAGE)
#define   CAPPRES_READER_PRINT_FN_DECLARE(aFunctionName)        CAPPRES_PRINT_FN_DECLARE (aFunctionName);
#define   CAPPRES_READER_PRINT_W(MESSAGE)                       CAPPRES_PRINT_W(MESSAGE)


SYSTEMUTIL_THR_Mutex_t   cappres_horizon_subt_reader_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;  /* The mutex for the display calls */

#ifdef ENABLE_TTML_SUBTITLES
extern SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context;
#endif

/**************************************************************************************/


/**************************************************************************************/

void CAPPRES_HORI_SUBT_reader_DisplayTimeoutCallback (SYSTEMALARM_ALARM_HANDLE handle, uint32_t aCallbackData)
{
    CAPPRES_HORI_SUBT_EventManager EventManager = NULL;
    CAPPRES_Event                       event;
    SYSTEM_STATUS                      status;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_reader_DisplayTimeoutCallback");

    if (!SYSTEM_STATUS_IS_OK(CAPPRES_GetReaderUsingInstanceTag((void**)&EventManager, aCallbackData)))
    {
      CAPPRES_PRINT_E(("ERROR in Getting the Reader[%p] using Tag[%d] !", EventManager, aCallbackData));
    }
    else
    {
        if (EventManager== NULL)
        {
            CAPPRES_PRINT_E(("Got NULL Reader instance, dropping TimeoutAlarm Event!"));
        }
        else
        {
            event.data  =  (void *)EventManager->reader;
            event.key  =    handle;
            event.type =   (int)CAPPRES_HORI_PLAYER_EventTimeoutAlarm;

            status = CAPPRES_EVENTBUFFER_PostEvent(EventManager->eventBuffer,&event);

            if(!SYSTEM_STATUS_IS_OK(status))
            {
                CAPPRES_PRINT_W((" Can't Post TimeoutAlarm Event for handle:[%d] ", handle));
            }
            else
            {
                CAPPRES_PRINT_I((" Post TimeoutAlarm Event for handle:[%d] ", handle));
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_reader_DisplayTimeoutCallback");
    return;
}

void CAPPRES_HORI_SUBT_reader_TimerCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData)
{
    CAPPRES_HORI_SUBT_EventManager EventManager = NULL;
    CAPPRES_Event                       event;
    SYSTEM_STATUS                      status;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_reader_TimerCallback");

    if (!SYSTEM_STATUS_IS_OK(CAPPRES_GetReaderUsingInstanceTag((void**)&EventManager, aCallbackData)))
    {
      CAPPRES_PRINT_W(("Error in getting the Reader[%p] by using Tag[%d]", EventManager, aCallbackData));
    }
    else
    {
        if (EventManager== NULL)
        {
            CAPPRES_PRINT_E(("Got NULL Reader instance, dropping TimerAlarm Event!"));
        }
        else
        {
            event.data  =   (void*)EventManager->reader;
            event.key  =    handle;
            event.type =   (int)CAPPRES_HORI_PLAYER_EventDisplayTimerAlarm;

            status = CAPPRES_EVENTBUFFER_PostEvent(EventManager->eventBuffer,&event);

            if(!SYSTEM_STATUS_IS_OK(status))
            {
                CAPPRES_PRINT_W((" Can't Post Display TimerAlarm Event for handle:[%d] ", handle));
            }
            else
            {
                CAPPRES_PRINT_I((" Post Display TimerAlarm Event for handle:[%d] ", handle));
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_reader_TimerCallback");
    return;
}



/**************************************************************************************/
static void* ReaderCallbackDispatcher (void *data)
{
    SYSTEM_STATUS               status = CAPPRES_STATUS_OK;
    CAPPRES_HORI_SUBT_EventManager   EventManager =(CAPPRES_HORI_SUBT_EventManager)data ;
    CAPPRES_Event               event;
    bool is_sub_paused = FALSE;


    CAPPRES_PRINT_FN_ENTRY("ReaderCallbackDispatcher");

    while(EventManager->isRunning)
    {
        status = CAPPRES_EVENTBUFFER_WaitForEvent(EventManager->eventBuffer);
        if (SYSTEM_STATUS_IS_OK (status))
        {
            status = CAPPRES_EVENTBUFFER_GetEvent (EventManager->eventBuffer,&event);
            if (!(SYSTEM_STATUS_IS_OK (status)))
            {
                CAPPRES_PRINT_E(("Can't get event from event buffer"));
                status = CAPPRES_STATUS_ERROR;
            }
            else
            {
                switch (event.type)
                {
                    case CAPPRES_HORI_PLAYER_EventFirstPage:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : readerHandleFirstPageEvent"));

                        if(FALSE == is_sub_paused)
                        {
                            EventManager->readerHandleFirstPageEvent (EventManager->reader);
                        }
                        else
                        {
                            CAPPRES_PRINT_W(("ReaderCallbackDispatcher : readerHandleFirstPageEvent when subtitle is in paused state. Setting EventManager->PTS_timer_active = TRUE to process this event when subtitle display is resumed."));

                            /* If first page event is received when the subtitle is in paused state,
                            just set TTML_EventManager->PTS_timer_active = TRUE, so that,
                            subtitle display will not happen in pause state and resume will
                            automatically set the timer and display will happen at that time. */
                            EventManager->PTS_timer_active = TRUE;
                        }
                    }
                    break ;

                    case CAPPRES_HORI_PLAYER_EventTimeoutAlarm:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventTimeoutAlarm ID:[%u]", event.key));

                        /* If paused previously ignore this event */
                        if (TRUE == is_sub_paused)
                        {
                            CAPPRES_PRINT_W(("ReaderCallbackDispatcher : Got CAPPRES_HORI_PLAYER_EventTimeoutAlarm while subtitle is in PAUSE state. Should not happen!!! Clearing timer and ignoring this event"));
                            cappres_ClearTimer(EventManager->reader);
                        }
                        else
                        {
                            EventManager->readerHandleTimeOutCBEvent(event.key, EventManager->reader);
                        }
                    }
                    break ;

                    case CAPPRES_HORI_PLAYER_EventDisplayTimerAlarm:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventDisplayTimerAlarm ID:[%u]",event.key));
                        /* If paused previously ignore this event */
                        if (TRUE == is_sub_paused)
                        {
                            CAPPRES_PRINT_W(("ReaderCallbackDispatcher : Got CAPPRES_HORI_PLAYER_EventDisplayTimerAlarm while subtitle is in PAUSE state. Should not happen!!! Clearing timer and ignoring this event"));
                            cappres_ClearTimer(EventManager->reader);
                        }
                        else
                        {
                            EventManager->readerHandleTimerCBEvent(event.key, EventManager->reader);
                        }
                    }
                    break ;

                    case CAPPRES_HORI_PLAYER_EventExitReaderDisaptcher:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventExitReaderDisaptcher"));
                    }
                    break ;

                    case CAPPRES_HORI_PLAYER_EventStartSubtitles:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventStartSubtitles"));
                        if(TRUE == is_sub_paused)
                        {
                            is_sub_paused = FALSE;
                            EventManager->readerHandlePauseResumeSubtitles(is_sub_paused, EventManager->reader);
                        }
                    }
                    break ;
                    case CAPPRES_HORI_PLAYER_EventStopSubtitles:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventStopSubtitles"));
                        if(FALSE == is_sub_paused)
                        {
                            is_sub_paused = TRUE;
                            EventManager->readerHandlePauseResumeSubtitles(is_sub_paused, EventManager->reader);
                        }
                    }
                    break ;

                    case CAPPRES_HORI_PLAYER_EventHandleUnderflow:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventHandleUnderflow"));
                        EventManager->is_buffered_status_underflow = TRUE;
                    }
                    break;

                    case CAPPRES_HORI_PLAYER_EventHandleUnderflowRecovery:
                    {
                        CAPPRES_PRINT_I(("ReaderCallbackDispatcher : CAPPRES_HORI_PLAYER_EventHandleUnderflowRecovery"));
                        EventManager->is_buffered_status_underflow = FALSE;
                    }
                    break;

                    default :
                    {
                        CAPPRES_PRINT_W(("Unknown event type"));
                        break;
                    }
                }
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT(CAPPRES_STATUS_OK);
    return (void *) NULL;
}

#ifdef ENABLE_TTML_SUBTITLES
static uint32_t TaskTtmlStack[1];
#endif
/**************************************************************************************/
SYSTEM_STATUS CAPPRES_HORI_SUBT_reader_EventManagerInit(CAPPRES_HORI_SUBT_EventManager   EventManager, CAPPRES_SUBT_TRACK_STREAM_TYPE streamType)
{
    SYSTEM_STATUS             status =  CAPPRES_STATUS_OK;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_EventManagerInit");

    EventManager->Pending_TimerId= SYSTEMALARM_HANDLE_ILLEGAL;

#ifdef ENABLE_TTML_SUBTITLES
    /* Event manager init. So clear the flags associated with Timer */
    CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_reader_EventManagerInit(): Clearing the PTS and page timer flags. Set all to 0"));
    EventManager->PTS_timer_active = 0;
    EventManager->page_timer_active = 0;
#endif

    EventManager->streamType = streamType;

    status = CAPPRES_EVENTBUFFER_Create(&EventManager->eventBuffer);
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_PRINT_E(("Can't create reader alarm event buffer\n"));
      status = CAPPRES_STATUS_ERROR;
    }
#ifdef ENABLE_TTML_SUBTITLES
    EventManager->eventBuffer = TTML_EV_QUEUE;
#endif
    /* Start a player event dispatcher*/
    status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (&EventManager->thread, COMPONENT_CONFIG_FILE_NAME, CAPPRES_PLAYER_THREAD); //TTML:this function is stubbed in fusion2core.h. So thread param will not be inited.
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_PRINT_E(("Can't Init reader thread from config file"));
      status = CAPPRES_STATUS_ERROR;
    }

    status = SYSTEMUTIL_THR_SetDetachState (&EventManager->thread, SYSTEMUTIL_THR_STATE_JOINABLE);
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_PRINT_E(("Can't Set Reader Thread State"));
      status = CAPPRES_STATUS_ERROR;
    }

    EventManager->isRunning = true;

    EventManager->is_buffered_status_underflow = false;
    EventManager->is_first_page_after_underflow_recovery = false;

#ifdef ENABLE_TTML_SUBTITLES
    EventManager->thread.oThreadId = TTML_TASK;
    EventManager->thread.prio = TTML_PRIORITY; 
    EventManager->thread.stackbase = TaskTtmlStack;
    EventManager->thread.stacksize = TTML_STACK_SIZE;
#endif
    status = SYSTEMUTIL_THR_Create (&EventManager->thread, CAPPRES_PLAYER_THREAD, ReaderCallbackDispatcher, (void*) EventManager, cappres_player_systemutil_context);
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_PRINT_E(("Can't create the reader thread"));
      status = CAPPRES_STATUS_ERROR;
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_EventManagerInit");

    return status;
}



/**************************************************************************************/
void CAPPRES_HORI_SUBT_EventManagerEnd(CAPPRES_HORI_SUBT_EventManager   EventManager)
{
  SYSTEM_STATUS               status    = CAPPRES_STATUS_OK;
  void                        *returnCode = NULL;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_EventManagerEnd");

  status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);
  if(SYSTEM_STATUS_IS_OK (status))
  {
    EventManager->isRunning = false;
    {
        CAPPRES_Event    event;
        event.data  =    EventManager;
        event.key = SYSTEMALARM_HANDLE_ILLEGAL;
        event.type =     (int)CAPPRES_HORI_PLAYER_EventExitReaderDisaptcher;
        status = CAPPRES_EVENTBUFFER_PostEvent(EventManager->eventBuffer,&event);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            CAPPRES_PRINT_I((" Can't Post CAPPRES_HORI_PLAYER_EventExitReaderDisaptcher"));
        }
        else
        {
            CAPPRES_PRINT_I(("Post CAPPRES_HORI_PLAYER_EventExitReaderDisaptcher"));
        }
    }

    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);

    /* Wait for the end of eventdispatcher thread */
    (void) SYSTEMUTIL_THR_Join (&EventManager->thread, &returnCode);

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);
    if(SYSTEM_STATUS_IS_OK (status))
    {
        if (EventManager->Pending_TimerId != SYSTEMALARM_HANDLE_ILLEGAL)
        {
              status = SYSTEMALARM_Cancel(EventManager->Pending_TimerId);
              if (!(SYSTEM_STATUS_IS_OK (status)))
              {
                CAPPRES_PRINT_W(("Can't Cancel PREV Alarm:[%u]", EventManager->Pending_TimerId));
              }
              else
              {
                CAPPRES_PRINT_I(("Cancelled the PREV Alarm:[%u]", EventManager->Pending_TimerId));

              }

              EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;

#ifdef ENABLE_TTML_SUBTITLES
              /* Timer is cancelled. So clear the flags associated with Timer */
              CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_EventManagerEnd(): Clearing the PTS and page timer flags. Set all to 0"));
              EventManager->PTS_timer_active = 0;
              EventManager->page_timer_active = 0;
#endif//End: Timer is cancelled. So clear the flags associated with Timer
        }

        (void) CAPPRES_EVENTBUFFER_Destroy(EventManager->eventBuffer);

        (void) CAPPRES_HORI_SUBT_CWB_Delete(EventManager);

        (void) CWB_arrayDelete(EventManager->subCache);

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
    }
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_EventManagerEnd");

  return;
}

void CAPPRES_HORI_SUBT_EventManagerReset(CAPPRES_HORI_SUBT_EventManager EventManager)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;
    bool has = false;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_EventManagerReset");

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);

    if(SYSTEM_STATUS_IS_OK (status))
    {
        /*cancel alarams*/
        if(EventManager->Pending_TimerId != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            status = SYSTEMALARM_Cancel(EventManager->Pending_TimerId);
            if (!(SYSTEM_STATUS_IS_OK (status)))
            {
                CAPPRES_PRINT_W(("Can't Cancel PREV Alarm:[%u]", EventManager->Pending_TimerId));
            }
            else
            {
                CAPPRES_PRINT_I(("Cancelled the PREV Alarm:[%u]", EventManager->Pending_TimerId));
            }

            EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;

#ifdef ENABLE_TTML_SUBTITLES
            /* Timer is cancelled. So clear the flags associated with Timer */
            CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_EventManagerReset(): Clearing the PTS and page timer flags. Set all to 0"));
            EventManager->PTS_timer_active = 0;
            EventManager->page_timer_active = 0;
#endif//End: Timer is cancelled. So clear the flags associated with Timer
        }

        /*remove events*/
        (void) CAPPRES_EVENTBUFFER_HasEvents(EventManager->eventBuffer,&has);
        while (has)
        {
            CAPPRES_Event        event;
            (void)CAPPRES_EVENTBUFFER_GetEvent ( EventManager->eventBuffer,&event);
            (void)CAPPRES_EVENTBUFFER_HasEvents (EventManager->eventBuffer,&has);
        }

        /*remove CWB  pages*/
        (void)CAPPRES_HORI_SUBT_CWB_Delete(EventManager);

        /* Reset/Clear PES buffer */
        (void)CAPPRES_HORI_SUBT_PESBuffer_Reset(EventManager);

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
    }
    else
    {
        CAPPRES_PRINT_E(("SYSTEMUTIL_THR_MutexLock FAILED"));
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_EventManagerReset");

    return;
}
/**************************************************************************************/



