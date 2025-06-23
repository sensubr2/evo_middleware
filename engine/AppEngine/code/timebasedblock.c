/********************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems               *
*                                                                               *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                *
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         *
* without whose prior written permission its contents must not be published,    *
* adapted or reproduced in any form or disclosed or issued to any third party.  *
*********************************************************************************
*                                                                               *
*  Project Name        :  AppEngine                                             *
*  Task/Module Name    :  Timeb Based Blocked Mdodule                           *
*  File Name           :  Timebaseblock.c                                       *
*  Author              :  Kunal Kishor                                          *
*                                                                               *
*  Description         :  This module enables the viewer to block all the       *
*                         services from normal viewing and playback of recorded *
*                      :  contents, for specified time period .State could be   *
*                         overided by entering the pin                          *
*******************************************************************************/

#include <time.h>
#include <string.h>

#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apievent.h"
#include "apidlddg.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidbm.h"
#include "api_upnp.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "istorage.h"
#include "context.h"
#include "dvbsim.h"
#include "stream.h"
#include "appevent.h"
#include "appenglog.h"
#include "context.h"
#include "blocked.h"
#include "timebasedblock.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_TIMEBASEDBLOCK_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* TIME_BASED_BLOCKED_ERROR enum values should be in synch with 
   constants defined in IllegalArgumentException.java
   Note : Invalid mode is not exposed to Java Interface .Because in Java interface, mode is defines as 
   boolean either true /fase*/
typedef enum _TIME_BASED_BLOCKED_ERROR
{
    TIME_BASED_BLOCKED_INVALID_MODE = 1,
    TIME_BASED_BLOCKED_INVALID_START_TIME,
    TIME_BASED_BLOCKED_INVALID_DURATION,
}TIME_BASED_BLOCKED_ERROR;

/*Inner Time based State event :External event is mapped internal event since 
Internal state machine trasistion is based internal events */

#define EV_BLOCK             (0x01)      /*Event posted to move system in block state*/
#define EV_UNBLOCK           (0x02)      /*Event posted to move system in un block state*/
#define EV_UPDATE_TIME       (0x04)      /*Event posted to update timer duration but there is 
                                             no change in time block state */

#define DAY_MASK(day) (1<<day)

#define IS_BLOCKED_DAY(blocked_days,curr_day) (blocked_days&curr_day)?TRUE:FALSE

/*State Machine Structure */
typedef struct _STATE_TRANSITION_TABLE {
    TIME_BASED_BLOCKED_STATE from_state;   /* Current state of state machine */
    TIME_BASED_BLOCKED_STATE to_state;     /* Next state of the state machine */
    UBYTE event;                           /* Event which results in transition of state */
    STATUS (*StateProc)(void);             /* Event handler function */
}STATE_TRANSITION_TABLE;

typedef struct _TIME_BASED_BLOCKED_CONTROL{
    TIME_BASED_BLOCKED_STATE curr_state;     /* Current state of state machine */
    TIMEUTIL_TIMER timer;                                  /* Common timer for block & unblock mode*/
}TIME_BASED_BLOCKED_CONTROL;

/*static function */
static STATUS StartTimeBasedBlockTimer(_in_ ULONG delay);
static STATUS TimeBasedBlockTimerProc(_in_ TIMEUTIL_TIMER *timer);
static STATUS HandleStateTansitionForMultipleContext(_in_ TIME_BASED_BLOCKED_STATE state);
static STATUS HandleAVComponents(_in_ CONTEXT_ID context_id, 
    _in_ TIME_BASED_BLOCKED_STATE state);
static void NotifyVideoguard(void);
static void ClearTimeBasedBlockTimer(void);
static void HandleChannelChange(void);
static STATUS ProcessTimeBasedBlock(void);
static UBYTE GetNextOccurenceDay(BOOLEAN blocked,UBYTE from_day,UBYTE blocked_day_mask);
/*state machine function*/
/***********************************************************************/
static STATUS UpdateResumePeriod(void);
static STATUS UpdateSuspendPeriod(void);
static STATUS SuspendServices(void);
static STATUS ResumeServices(void);
static STATUS StateTransitionHandler(_in_ UBYTE event);
/*************************************************************************/

/**************************************************************************

    |---------------|..............................|--------------------|
    |    Blocked state   |---------------->|......Unblock State.........|
    |---------------| <--------------- |------------------- |

*****************************************************************************/

/*Below are state machine transition table */
/*current state*/                         /*next state*/             /* processing event*/  /*state Handler*/ 
static const STATE_TRANSITION_TABLE f_tbb_transition_table[] = {
{TIME_BASED_BLOCKED_STATE_BLOCKED,   TIME_BASED_BLOCKED_STATE_UNBLOCKED, EV_UNBLOCK, ResumeServices},
{TIME_BASED_BLOCKED_STATE_BLOCKED,   TIME_BASED_BLOCKED_STATE_BLOCKED,   EV_UPDATE_TIME,UpdateSuspendPeriod},
{TIME_BASED_BLOCKED_STATE_UNBLOCKED, TIME_BASED_BLOCKED_STATE_BLOCKED,   EV_BLOCK ,     SuspendServices},
{TIME_BASED_BLOCKED_STATE_UNBLOCKED, TIME_BASED_BLOCKED_STATE_UNBLOCKED, EV_UPDATE_TIME,UpdateResumePeriod},
};

static TIME_BASED_BLOCKED_CONTROL f_time_based_block_control = {0};

/*********************External Functions exposed*****************************/

BOOLEAN ENGAPITimeBasedBlockOverrideBlocking(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPITimeBasedBlockOverrideBlocking"));

    if (f_time_based_block_control.curr_state == TIME_BASED_BLOCKED_STATE_BLOCKED)
    {
        status = StateTransitionHandler(EV_UNBLOCK);
        ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT_OVERRIDE_BLOCKING_ON_MASTER_LOCK_OVERRIDE);
    }
    
    EPGE_DBG(("ENGAPITimeBasedBlockOverrideBlocking: : over riding state : %s",
        (status == OK) ? " TRUE" :" FALSE"));

    EPGE_EXIT_DBG(("ENGAPITimeBasedBlockOverrideBlocking"));
    return ((status == OK)? TRUE : FALSE);

}

TIME_BASED_BLOCKED_STATE ENGAPITimeBasedBlockGetCurrentState(void)
{
    EPGE_DBG(("ENGAPITimeBasedBlockGetCurrentState: current state [%d]",
        f_time_based_block_control.curr_state));
    return f_time_based_block_control.curr_state;
}

/****************Functions Internal To AppEngine ******************************/

void TIMEBASEDBLOCK_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("TIMEBASEDBLOCK_InitGlobals"));

    memset((void *)&f_time_based_block_control, 0x00, sizeof(TIME_BASED_BLOCKED_CONTROL));

    EPGE_EXIT_DBG(("TIMEBASEDBLOCK_InitGlobals"));
}

void TIMEBASEDBLOCK_EventHandler(_in_ TIME_BASED_BLOCK_EVENT event)
{
    EPGE_ENTRY_DBG(("TIMEBASEDBLOCK_EventHandler"));

    EPGE_DBG(("TIMEBASEDBLOCK_EventHandler: current state [%d] event [%d]",
        f_time_based_block_control.curr_state, event));

    switch(event)
    {
        case TIME_BASED_BLOCK_EV_INIT:
        case TIME_BASED_BLOCK_EV_STANDBY_EXIT :     /*NoBreak - Fall Through*/
        case TIME_BASED_BLOCK_EV_SC_INSERTED :      /*NoBreak - Fall Through*/
        case TIME_BASED_BLOCK_EV_CONFIG_CHANGE:
            ProcessTimeBasedBlock();
            break;

        case TIME_BASED_BLOCK_EV_CHANNEL_CHANGE :
            HandleChannelChange();
            break;

        default :
            EPGE_DBG(("TIMEBASEDBLOCK_EventHandler: unhandled event [%d]", event));
    }
    EPGE_DBG(("TIMEBASEDBLOCK_EventHandler: next state [%d]",
        f_time_based_block_control.curr_state));
}

/*Validates the Box is in time based block period or not .
if system time is not avaiable , This function will return false */
BOOLEAN TIMEBASEDBLOCK_IsBoxInBlockPeriod(TIME_BASED_BLOCKED_MODE mode)
{
    BOOLEAN in_range = FALSE;
    STATUS status = ERROR;
    ULONG curr_time_long = 0;
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config = {0};
    ANSI_TIME curr_time_ansi_tm = {0};
    ULONG current_time =  0;
    ULONG lock_end_time = 0;
    ULONG lock_start_time = 0;
    status = STORAGE_GetTimeBasedBlockConfig(&time_based_block_config,mode);
    if ((status == OK) && (time_based_block_config.enabled == TRUE))
    {
        if(TRUE == APPBASE_IsSystemTimeAvailable())
        {           
            ENGAPIAppBaseGetCurrentLocalTimeAsLong(&curr_time_long);			
            EPGE_DBG(("IsBoxInTimeBasedBlockPeriod: recurrence_mode [%d] curr_time_long [%d]"
            " time_based_block_config.start_time [%d] time_based_block_config.end_time [%d]",
            time_based_block_config.recurrence_mode,curr_time_long, time_based_block_config.start_time,
            time_based_block_config.end_time ));

            if(time_based_block_config.recurrence_mode == TIME_BASED_RECURRENCE_MODE_ONCE)
            {
               if((curr_time_long >=time_based_block_config.start_time) && (curr_time_long < time_based_block_config.end_time))
               {
                 in_range = TRUE;
               }
            }
            else
            {
               /*All times are in seconds from midnight*/
               lock_start_time = time_based_block_config.start_time;
               lock_end_time = time_based_block_config.end_time;
               current_time = curr_time_long%SECONDS_PER_DAY;

               if(lock_start_time >= lock_end_time)/* if days overlapping below code executes */
               {
                  if(current_time < lock_end_time)
                  {
                     current_time+=SECONDS_PER_DAY;
                  }
                  lock_end_time+=SECONDS_PER_DAY;//adding end time value to next day 
               }

               if((current_time >=lock_start_time) && (current_time < lock_end_time))
               {
                  ENGAPIAppBaseConvertAnsiTimeToAnsiTM(curr_time_long,&curr_time_ansi_tm);					
                  in_range = IS_BLOCKED_DAY(time_based_block_config.repeat_days,DAY_MASK(curr_time_ansi_tm.tm_wday));								
               }
            }
        }
        else
        {
           in_range = TRUE;
        }
    }
    EPGE_DBG(("IsBoxInBlockPeriod: Return in_range : %s", (in_range == TRUE)
    ? " TRUE":" FALSE"));
    return in_range;
}

STATUS TIMEBASEDBLOCK_CalculateWaitDuration(TIME_BASED_BLOCKED_MODE mode,TIME_BASED_BLOCKED_STATE to_state,ULONG *duration)
{
    STATUS status = ERROR;
    ULONG current_time = 0;
    ULONG target_time = 0 ;    
    ULONG curr_time_long = 0;      
    ANSI_TIME curr_time_ansi_tm = {0};	
    ANSI_TIME ansi_target_tm = {0};
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config = {0};

    status = STORAGE_GetTimeBasedBlockConfig(&time_based_block_config,mode);
    if ((status == OK) && (time_based_block_config.enabled == TRUE) && (TRUE == APPBASE_IsSystemTimeAvailable()))
    {
        /* Get the current time */
        ENGAPIAppBaseGetCurrentLocalTimeAsLong(&curr_time_long);		
        current_time = curr_time_long%SECONDS_PER_DAY;		
        target_time = (to_state == TIME_BASED_BLOCKED_STATE_UNBLOCKED) ?
        time_based_block_config.end_time : time_based_block_config.start_time;
        /* Calculate the time diff. b/w current time and end time */
        if(time_based_block_config.recurrence_mode == TIME_BASED_RECURRENCE_MODE_ONCE)
        {
           if(curr_time_long < time_based_block_config.end_time)
           {
               *duration = target_time - curr_time_long;
           }
           else /* if current time is greater or equal to end time no need to start timer*/
           {
              *duration = 0;
           }
        }
        else if(time_based_block_config.start_time == time_based_block_config.end_time) /* Blocked for full day for 24 hrs*/
        {
            ENGAPIAppBaseConvertAnsiTimeToAnsiTM(curr_time_long,&curr_time_ansi_tm);
            if(time_based_block_config.repeat_days == 0x7F) /* Blocked Daily for all 7 days*/
            {
               *duration = 0;
            }
            else
            {
               if(to_state == TIME_BASED_BLOCKED_STATE_UNBLOCKED)
               {
                   *duration = GetNextOccurenceDay(FALSE,curr_time_ansi_tm.tm_wday,time_based_block_config.repeat_days)*SECONDS_PER_DAY - current_time;
               }
               else
               {
                   *duration = GetNextOccurenceDay(TRUE,curr_time_ansi_tm.tm_wday,time_based_block_config.repeat_days)*SECONDS_PER_DAY - current_time;
               }
            }
        }
        else
        {
            if(to_state == TIME_BASED_BLOCKED_STATE_UNBLOCKED)
            {
                if(time_based_block_config.start_time > time_based_block_config.end_time)/* if days overlapping below code executes */
                {
                    if(current_time < target_time)
                    {
                        current_time+=SECONDS_PER_DAY;
                    }
                    target_time+=SECONDS_PER_DAY;
                }
            }

            if(current_time < target_time)
            {
                *duration = target_time - current_time;
            }
            else
            {
                *duration = (SECONDS_PER_DAY - current_time) + target_time;	
            }

            status = ENGAPIAppBaseConvertAnsiTimeToAnsiTM((curr_time_long+(*duration)),&ansi_target_tm);			
            if(status == OK)
            {
                if(FALSE == IS_BLOCKED_DAY(time_based_block_config.repeat_days,DAY_MASK(ansi_target_tm.tm_wday)))/* check target day is blocked day or not and if it is not blocked day then only below code executes*/
                {
                    if(to_state == TIME_BASED_BLOCKED_STATE_UNBLOCKED)
                    {
                        *duration = SECONDS_PER_DAY - current_time;					
                    }
                    else
                    {
                        *duration += GetNextOccurenceDay(TRUE,ansi_target_tm.tm_wday,time_based_block_config.repeat_days)*SECONDS_PER_DAY;			
                    }
                }
            }
            else
            {
                *duration=0;
            }
        }
        EPGE_DBG(("CalculateWaitDuration: current_time [%d] time_diff[%d]",current_time, *duration));
    }
    else
    {
       *duration=0;
    }

    return status;
}

/********************* Static methods   ***********************/

/* On getting event , comparison is done with the current state and input event with
the state transion table, If the current state and event mached in the transion
state table , the next state and respective handler is executed */

static STATUS StateTransitionHandler(_in_ UBYTE event)
{
    UBYTE state_index = 0;
    UBYTE max_tables = NELEMENTS(f_tbb_transition_table);
    STATUS status = ERROR;

    EPGE_DBG(("StateTransitionHandler event [%d] from_state [%s] ", event,
        (TIME_BASED_BLOCKED_STATE_BLOCKED == f_time_based_block_control.curr_state) ?
        " TIME_BASED_BLOCKED_STATE_BLOCKED": " TIME_BASED_BLOCKED_STATE_UNBLOCKED"));

    for (state_index = 0; state_index < max_tables ; state_index++)
    {
        if ((f_tbb_transition_table[state_index].from_state == f_time_based_block_control.curr_state)
            && ((f_tbb_transition_table[state_index].event & event) == event))
        {
            status = f_tbb_transition_table[state_index].StateProc();
            if (OK == status)
            {
                f_time_based_block_control.curr_state = f_tbb_transition_table[state_index].to_state;
            }
            break;
        }
    }
    EPGE_DBG(("StateTransitionHandler status [%d] from_state [%s]", status,
        (TIME_BASED_BLOCKED_STATE_BLOCKED == f_time_based_block_control.curr_state) ?
        "TIME_BASED_BLOCKED_STATE_BLOCKED":"TIME_BASED_BLOCKED_STATE_UNBLOCKED"));
    return status;
}

static STATUS SuspendServices(void)
{
    STATUS status = ERROR;

    EPGE_DBG(("SuspendServices:"));
    status = UpdateSuspendPeriod();

    /* Block audio vedio for all the context*/
    status |= HandleStateTansitionForMultipleContext(TIME_BASED_BLOCKED_STATE_BLOCKED);

    /*Post the block notification to Application through videoguard module*/
    NotifyVideoguard();

    EPGE_DBG(("SuspendServices status %d", status));
    return status;
}

static STATUS UpdateResumePeriod(void)
{
    STATUS status = ERROR;
    ULONG wait_dur = 0;

    EPGE_DBG(("UpdateResumePeriod:"));
    status = TIMEBASEDBLOCK_CalculateWaitDuration(TIME_BASED_BLOCKED_MODE_MASTER_LOCK,TIME_BASED_BLOCKED_STATE_BLOCKED,&wait_dur);
    if(status == OK)
    {
        ClearTimeBasedBlockTimer();
        StartTimeBasedBlockTimer(wait_dur);
    }

    EPGE_DBG(("UpdateResumePeriod status %d", status));
    return status;
}

static STATUS UpdateSuspendPeriod(void)
{
    STATUS status = ERROR;
    ULONG wait_dur = 0;

    EPGE_DBG(("UpdateSuspendPeriod"));

    status = TIMEBASEDBLOCK_CalculateWaitDuration(TIME_BASED_BLOCKED_MODE_MASTER_LOCK,TIME_BASED_BLOCKED_STATE_UNBLOCKED,&wait_dur);
    if(status == OK)
    {
        ClearTimeBasedBlockTimer();
        StartTimeBasedBlockTimer(wait_dur);
    }

    EPGE_DBG(("UpdateSuspendPeriod status [%d]", status));
    return status;
}

static STATUS ResumeServices(void)
{
    STATUS status = ERROR;

   EPGE_DBG(("ResumeServices: "));

    status = UpdateResumePeriod();

    /* Un Block audio vedio for all the context*/
    status |= HandleStateTansitionForMultipleContext(TIME_BASED_BLOCKED_STATE_UNBLOCKED);

    /*Post the block notification to Application through videoguard module*/
    NotifyVideoguard();

   EPGE_DBG(("ResumeServices: status [%d] ", status));
   return status;

}

static STATUS ProcessTimeBasedBlock(void)
{
    STATUS status = ERROR;
    UBYTE time_based_event = EV_UNBLOCK;
    STATUS ret_status = ERROR;
    USHORT used_no_contexts = 0;
    USHORT list_index = 0;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    PL_BLOCKED_EVENT    blocked_event_payload = {{0},{0}};
  TIME_BASED_BLOCKED_STATE to_state=TIME_BASED_BLOCKED_STATE_UNBLOCKED;
    if (TRUE == TIMEBASEDBLOCK_IsBoxInBlockPeriod(TIME_BASED_BLOCKED_MODE_MASTER_LOCK))
    {
        time_based_event = EV_BLOCK;
        to_state = TIME_BASED_BLOCKED_STATE_BLOCKED;
    }

    if(f_time_based_block_control.curr_state == to_state)
    {
       time_based_event = EV_UPDATE_TIME;
    }
    status = StateTransitionHandler(time_based_event);

    if(f_time_based_block_control.curr_state== TIME_BASED_BLOCKED_STATE_UNBLOCKED)
   {
         ret_status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
         if (OK == ret_status)
        {
             for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
             {
                     blocked_event_payload.private_data = (TAG)(ULONG)context_id_list[list_index];
                     blocked_event_payload.before_tune = FALSE;
                      /* send event to blocked channel module as well */
                      BLOCKED_Handler(BLOCKED_EVENT_ENABLE_BLOCKING_ON_MASTER_LOCK_UNBLOCK, &blocked_event_payload); /* No Payload	 */
              }
        }
    }
    EPGE_DBG(("ProcessTimeBasedBlock: time_based_event: %u status %d",
        time_based_event, status));
  
    return status;
}

static STATUS StartTimeBasedBlockTimer(ULONG delay)
{
    STATUS status = ERROR;

    EPGE_DBG((" StartTimeBasedBlockTimer delay [%d]", delay));

    if(delay > 0)
    {
        f_time_based_block_control.timer.delay = delay;
        f_time_based_block_control.timer.timer_proc = TimeBasedBlockTimerProc;
        status = TIMEUTIL_SetTimer(&f_time_based_block_control.timer);

        if (status != OK)
        {
            EPGE_ERROR_DBG((" Failed to Set State Machine Timer "));
        }
    }

    EPGE_DBG((" StartTimeBasedBlockTimer status ", status));
    return status;
}

static STATUS TimeBasedBlockTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    EPGE_DBG((" TimeBasedBlockTimerProc received "));

    return ProcessTimeBasedBlock();  
}

static void HandleChannelChange(void)
{
    if (f_time_based_block_control.curr_state == TIME_BASED_BLOCKED_STATE_BLOCKED)
    {
        HandleStateTansitionForMultipleContext(TIME_BASED_BLOCKED_STATE_BLOCKED);
        NotifyVideoguard();
    }
    else
    {
        HandleStateTansitionForMultipleContext(TIME_BASED_BLOCKED_STATE_UNBLOCKED);
     }

    EPGE_DBG(("HandleChannelChange: state: %u", f_time_based_block_control.curr_state));
}

static STATUS HandleStateTansitionForMultipleContext(_in_ TIME_BASED_BLOCKED_STATE state)
{
    STATUS status = ERROR;
    USHORT used_no_contexts = 0;
    USHORT list_index = 0;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};

    status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
    if (OK == status)
    {
        for (list_index= 0; (list_index < EPGE_MAX_NUMBER_OF_CONTEXTS) &&
            (list_index < used_no_contexts); list_index++)
        {
            status |= HandleAVComponents(context_id_list[list_index], state);
        }
    }

    EPGE_DBG(("HandleStateTansitionForMultipleContext: Return status: %d", status));
    return status;
}

static STATUS HandleAVComponents(_in_ CONTEXT_ID context_id,
    _in_ TIME_BASED_BLOCKED_STATE state)
{
    STATUS status = ERROR;
    BOOLEAN hide = FALSE;

    EPGE_DBG(("HandleAVComponents: context_id %d in state: %d", context_id, state));

    hide = (state == TIME_BASED_BLOCKED_STATE_BLOCKED) ? TRUE : FALSE;

    EPGE_DBG(("HandleAVComponents: %s", (state == TIME_BASED_BLOCKED_STATE_BLOCKED) ? 
        " Unauthorisation problem for AV Time based block Module stopping AV decoding." :
        " The component have authorisation to watch.Time based Module allows to start AV decoding."));

    status = STREAM_HideAVComponents((TAG)(ULONG)context_id,
        AV_BLOCK_REQ_MODULE_TIME_BASED_BLOCK, hide);

    EPGE_DBG(("HandleAVComponents: Return status: %d", status));
    return status;
}

static void NotifyVideoguard(void)
{
    STATUS status = ERROR;
    PL_TIME_BASED_BLOCKED_STATUS payload = {0};

    /*Time based block notification is notified only to primary context
      not the pip context . Since Primary context is system context */
    status = ENGAPIContextGetPrimaryContextID(&payload.context_id);
    if (status == OK)
    {
        status = APISendSelfEvent(AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED, &payload,
            sizeof(PL_TIME_BASED_BLOCKED_STATUS));
        EPGE_DBG(("NotifyVideoguard() APISendSelfEvent status[%d]", status));
    }
}

static void ClearTimeBasedBlockTimer(void)
{
    if (TIMEUTIL_IsTimerRunning(&f_time_based_block_control.timer))
    {
        TIMEUTIL_ClearTimer(&f_time_based_block_control.timer);
    }
}

static UBYTE GetNextOccurenceDay(BOOLEAN blocked,UBYTE from_day,UBYTE blocked_day_mask)
{
    int noofdays=0;
    int day=from_day;
    while(noofdays<=7)
    {
      noofdays++;
      day++;
      if(day>6)
      {
         day=0;
      }
      if(IS_BLOCKED_DAY(blocked_day_mask,DAY_MASK(day)) == blocked)
      {
         break;
      }
    }
    if(noofdays>7)
    {
       noofdays = 0;
    }
    return noofdays;
}
