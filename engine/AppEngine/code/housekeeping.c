/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
**********************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  House Keeping Module
*  File Name           :  housekeeping.c
*  Author              :  Amit Goel
*  Originated          :
*
*  Description         :   HouseKeeping is a set of activities that need to
* perform at different predefined scenario for e.g. every day 4AM or on every stand
* by only if last scan time is greater then pre configured time). Engine will
* initiates housekeeping activities at customized predefined time (for e.g. every
* day at 4AM) and in a predefined sequence.If some activity required application
* operations then below intefcae will use to notify the sub task id to application
*
*
*********************************************************************/

#include <time.h>
#include "type.h"
#include "device.h"

#ifdef FEATURE_HOUSEKEEPING

#include "xtv1_037.h"

/* Core Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apievent.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidld.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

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

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "appbase.h"
#include "appevent.h"
#include "purchase.h"
#include "xtvsim.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "corestubs.h"
#include "eitschscanstore.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "pmm.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
#include "appmgr.h"
#include "appvod.h"
#endif
#include "clientdef.h"

/* For Logging */
#include "applog.h"



/* generalizing the debug macro for this file */
#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params)  EPGE_HOUSEKEEPING_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

typedef enum _HK_NOTIFICATION_EVENT
{
    EV_NOTIFY_NONE,
    EV_NOTIFY_HK_STATUS,
    EV_NOTIFY_HK_ACTIVITY_STATUS
}HK_NOTIFICATION_EVENT;

typedef struct _PL_HOUSE_KEEPING_ACTIVITY
{
    HK_NOTIFICATION_EVENT notify;
    ULONG activity_id;
    union
    {
        ACTIVITY_STATE hk_act_state;
        HOUSE_KEEPING_STATE hk_state;
    }state;
}PL_HOUSE_KEEPING_ACTIVITY;

 /* Infrastructure callback function declaration for native layer */
static HouseKeepingStatusCB f_hk_cb = NULL;
static HouseKeepingActivityCB f_hk_handler = NULL;
static HouseKeepingStatusCB f_hk_status_cb = NULL;

static HOUSE_KEEPING_ACTIVITY_SET f_hk_set_list[EPGE_MAX_HOUSE_KEEPING_ACTIVITY_SET];

static HOUSE_KEEPING_REASON f_hk_reason;
static UBYTE f_cur_set = 0;
static USHORT f_activity_index = 0;
static UBYTE f_num_of_activity_sets = 0;
static HOUSE_KEEPING_STATE f_hk_state = 0;
static TIMEUTIL_TIMER f_hk_activity_timer;
static BOOLEAN f_is_hk_cancel_requested = FALSE;

static void InitializeSetList(void);
static void SwitchOnHDDPower(_in_ HOUSE_KEEPING_STATE hk_end_state);
static STATUS GetHouseKeepingConfiguration(void);
static void SetActivityState(_in_ ULONG activity_id, _in_ ACTIVITY_STATE state);
static void NotifyHouseKeeping(_in_ ULONG activity_id, _in_ ACTIVITY_STATE state);
static void NotifyHouseKeepingStatus(HOUSE_KEEPING_STATE state);
static STATUS StartProcess(void);
static STATUS ProcessActivityList(_in_ UBYTE *sch_activity_set,
    _out_ BOOLEAN *is_sch_activity, _in_ BOOLEAN notify);
static STATUS ProcessActivity(_out_ BOOLEAN *is_sch_activity, _in_ BOOLEAN notify);
static void DestroyActivityList(void);
static BOOLEAN IsPVRActivityScheduled(_in_ ULONG duration);
static void GetEarliestScheduledActivity(_out_ UBYTE *sch_activity_set,
    _out_ ULONG *time_to_start);
static ULONG GetActivitySetTimeToStart(_in_ ULONG activity_wake_up_time);
static void GetHKActivitySetDuration(_in_ UBYTE activity_set, _out_ ULONG *duration);
static BOOLEAN IsUpdateTaskPerformedToday(_in_ NDS_TIME last_hk_time);
static void SelfPostHouseKeepingStatus(_in_ HOUSE_KEEPING_STATE state);
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static BOOLEAN IsNITVersionChangedSinceMFNScan(void);
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
static BOOLEAN IsValidReasonForActivity(_in_ HOUSE_KEEPING_REASON reason, _in_ ULONG id);
static STATUS ProcessHouseKeepingActivityThresholdTimerProc(_in_ TIMEUTIL_TIMER *timer);
static BOOLEAN IsCurrentTimeAvailable(void);
static BOOLEAN VerifyRule(_in_ UBYTE set_index, _in_ ULONG rule_mask_to_start);
static BOOLEAN IsActivityCompleted(_in_ ULONG activity_id);
static BOOLEAN IsCurrentTimeWithInActivityBoundary(_in_ UBYTE activity_set_index);

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
static BOOLEAN IsNITVersionChangedSinceLastSGD(void);
#endif

#ifdef FEATURE_GENIE_SUPPORT

#define EPGE_MAX_GENIE_HOUSE_KEEPING_ACTIVITY_SET 1

#endif

/*********************External Functions Exposed*****************************/

void ENGAPIHouseKeepingRegisterCallbackHandler(HouseKeepingActivityCB callback)
{
     EPGE_ENTRY_DBG(("ENGAPIHouseKeepingRegisterCallbackHandler"));
     f_hk_handler = callback;
     EPGE_EXIT_DBG(("ENGAPIHouseKeepingRegisterCallbackHandler"));
}

void ENGAPIHouseKeepingRegisterStatusCallbackHandler(_in_ HouseKeepingStatusCB callback)
{
    f_hk_cb = callback;
    EPGE_DBG(("ENGAPIHouseKeepingRegisterStatusCallbackHandler"));
}

STATUS ENGAPIHouseKeepingStartActivity(ULONG activity_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingStartActivity"));

    if (activity_id == f_hk_set_list[f_cur_set].activity[f_activity_index].id)
    {
        SetActivityState(activity_id, ACTIVITY_STARTED);

        EPGE_DBG(("[HK] Activity[%d] Started", activity_id));
    }
    else
    {
        status = ERROR;
        EPGE_DBG(("[HK] Invalid Activity ID = %d", activity_id));
    }

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingStartActivity"));
    return status;
}

STATUS ENGAPIHouseKeepingCancelActivity(ULONG activity_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingCancelActivity"));

    if (activity_id == f_hk_set_list[f_cur_set].activity[f_activity_index].id)
    {
        SetActivityState(activity_id, ACTIVITY_CANCELLED);
        if (f_hk_set_list[f_cur_set].activity[f_activity_index].reason != REASON_TIME_OUT)
            f_hk_set_list[f_cur_set].activity[f_activity_index].reason = REASON_APP_REQ;
        EPGE_DBG(("[HK] Activity[%d] Cancelled: Stopping Activity timer", activity_id));
        TIMEUTIL_ClearTimer(&f_hk_activity_timer);
        status = StartProcess();
    }
    else
    {
        status = ERROR;
        EPGE_DBG(("[HK] Invalid Activity ID = %d", activity_id));
    }

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingCancelActivity"));
    return status;
}

void ENGAPIHouseKeepingCancelAllActivities()
{
    USHORT element_index = 0;
    HOUSE_KEEPING_ACTIVITY_SET *cur_set = &f_hk_set_list[f_cur_set];

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingCancelAllActivities"));
    f_is_hk_cancel_requested = TRUE;

    for (element_index = 0; element_index < cur_set->num_activities; element_index++)
    {
        cur_set->activity[element_index].state = ACTIVITY_CANCELLED;
        cur_set->activity[f_activity_index].reason = REASON_APP_REQ;
    }

    EPGE_DBG(("[HK] All Activities Cancelled: Stopping Activity timer"));

    TIMEUTIL_ClearTimer(&f_hk_activity_timer);

    /* Now, we need to set the activity state to DESTROYED to stream line
     * the state transition.
     */
    DestroyActivityList();
    SwitchOnHDDPower(HK_CANCELLED);

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingCancelAllActivities"));
}

STATUS ENGAPIHouseKeepingFinishActivity(ULONG activity_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingFinishActivity"));

    if (activity_id == f_hk_set_list[f_cur_set].activity[f_activity_index].id)
    {
        SetActivityState(activity_id, ACTIVITY_FINISHED);
        EPGE_DBG(("[HK] Activity[%d] Finished: Stopping Activity timer", activity_id));
        TIMEUTIL_ClearTimer(&f_hk_activity_timer);
        status = StartProcess();
    }
    else
    {
        status = ERROR;
        EPGE_DBG(("[HK] Invalid Activity ID = %d", activity_id));
    }

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingFinishActivity"));
    return status;
}

STATUS ENGAPIHouseKeepingDestroyActivity(ULONG activity_id)
{
    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingDestroyedActivity"));

    SetActivityState(activity_id, ACTIVITY_DESTROYED);

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingDestroyedActivity"));
    return OK;
}

STATUS ENGAPIHouseKeepingGetCurrentState(ULONG activity_id, ACTIVITY_STATE *state)
{
    STATUS status = ERROR;
    ULONG element_index;

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingGetCurrentState"));

    for (element_index = 0; element_index < f_hk_set_list[f_cur_set].num_activities;
        element_index++)
    {
        if (activity_id == f_hk_set_list[f_cur_set].activity[element_index].id)
        {
            *state = f_hk_set_list[f_cur_set].activity[element_index].state;
            status = OK;
            break;
        }
    }
    EPGE_DBG(("[HK] ENGAPIHouseKeepingGetCurrentState: Status:%d, State=%d",
        status, *state));

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingGetCurrentState"));
    return status;
}

STATUS HOUSEKEEPING_InitGlobals(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingInitGlobals"));

    status = GetHouseKeepingConfiguration();

    EPGE_DBG(("[HK] HouseKeeping: client configuration status =%d", status));

    InitializeSetList();

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingInitGlobals"));

    return status;
}

STATUS HOUSEKEEPING_Schedule(_in_ HOUSE_KEEPING_REASON reason,
    _in_ UBYTE activity_set_index)
{
    STATUS status = ERROR;
    BOOLEAN run_hk = TRUE;
    BOOLEAN is_sch_activity = FALSE;

    InitializeSetList();
    f_hk_reason = reason;
    f_hk_state = HK_CREATED;
    f_is_hk_cancel_requested = FALSE;

    SelfPostHouseKeepingStatus(f_hk_state);

    f_cur_set = activity_set_index;
    EPGE_DBG(("[HK] HOUSEKEEPING_Schedule: f_cur_set[%d] f_hk_reason[%d] ", f_cur_set,
        f_hk_reason));
    /*For other reasons, we have already verified the rule before arriving here*/
    if (f_hk_reason == STB_WAKEUP_BY_ALARM)
    {
        run_hk = VerifyRule(f_cur_set, f_hk_set_list[f_cur_set].rule_mask_to_start);
    }

    if (run_hk)
    {
        if (TRUE == CLIENT_IsHDDSpinDownReqdWhileHousekeeping())
        {
            /*
             * check whether any activity is scheduled now. If scheduled, switch
             * off hdd, wait for notification and then start that activity.
             */
            status = ProcessActivityList(&f_cur_set, &is_sch_activity, FALSE);

            if (TRUE == is_sch_activity)
            {
                if (OK == PMM_SetHDDPowerNeed(XFALSE))
                {
                    /* send request for hdd switch off and wait for callback */
                    f_hk_state = HK_WAITING_FOR_HDD_OFF;
                    PMM_StartHDDPowerReqResponseTimer(HOUSEKEEPING_HandleHDDState);
                    EPGE_DBG(("HOUSEKEEPING_Schedule: HK state goes to HK_WAITING_FOR_HDD_OFF"));
                }
                else
                {
                    status = StartProcess();
                }
                status = OK;
            }
            else
            {
                f_hk_state = HK_FINISHED;
                status = OK;
                EPGE_DBG(("HOUSEKEEPING_Schedule: HK finished"));
            }
        }
        else
        {
            status = StartProcess();
        }
    }
    else
    {
        EPGE_DBG(("[HK] HOUSEKEEPING_Schedule:Not running HK activities"));
        f_hk_state = HK_FINISHED;
        status = OK;
    }

    EPGE_DBG(("[HK] HOUSEKEEPING_Schedule: status =%d", status));
    SelfPostHouseKeepingStatus(f_hk_state);

    return status;
}

STATUS HOUSEKEEPING_Handler(_in_ ULONG event, _in_ void *payload)
{
    PL_HOUSE_KEEPING_ACTIVITY *pl = (PL_HOUSE_KEEPING_ACTIVITY*)payload;

    if (pl != NULL)
    {
        switch (pl->notify)
        {
        case EV_NOTIFY_HK_STATUS:
            EPGE_DBG(("[HK] HOUSEKEEPING_Handler:EV_NOTIFY_HK_STATUS"));
            NotifyHouseKeepingStatus(pl->state.hk_state);
            break;

        case EV_NOTIFY_HK_ACTIVITY_STATUS:
            EPGE_DBG(("[HK] HOUSEKEEPING_Handler:EV_NOTIFY_HK_ACTIVITY_STATUS"));
            EPGE_DBG(("[HK] HouseKeeping_Handler: activity_id=%d, state=%d",
                pl->activity_id, pl->state.hk_act_state));
            if (f_hk_set_list[f_cur_set].activity[f_activity_index].state == pl->state.hk_act_state)
            {
                EPGE_DBG(("[HK] HouseKeeping_Handler: notifying EPG: activity_id=%d",
                pl->activity_id));
                NotifyHouseKeeping(pl->activity_id, pl->state.hk_act_state);
            }
            else
            {
                EPGE_DBG(("[HK] HouseKeeping_Handler: Invalid Activity State "
                "payload activity_id=%d, state=%d", pl->activity_id, pl->state.hk_act_state));
            }
            break;

        default:
            break;
        }
    }
    else
    {
        EPGE_DBG(("[HK] HouseKeeping Activity Payload is NULL"));
    }

    return OK;
}

void HOUSEKEEPING_SetStatusCallback(_in_ HouseKeepingStatusCB callback)
{
    f_hk_status_cb = callback;
    EPGE_DBG(("[HK] HOUSEKEEPING_SetStatusCallback"));
}

STATUS HOUSEKEEPING_HandleHDDState(_in_ ENGINE_HDD_STATE hdd_state)
{
    STATUS status = OK;
    BOOLEAN notify = FALSE;

    EPGE_DBG(("[HK] HOUSEKEEPING_HandleHDDState: status[%d] hk_status[%d]",
        hdd_state, f_hk_state));

    if (ENGINE_HDD_STATE_NONE != hdd_state)
    {
        PMM_StopHDDPowerReqResponseTimer();
         /* validate the housekeeping state */
        if (f_hk_state == HK_WAITING_FOR_HDD_OFF &&
            (hdd_state == ENGINE_HDD_STATE_OFF || hdd_state == ENGINE_HDD_STATE_REQ_TIMEOUT))
        {
            EPGE_DBG(("[HK] HOUSEKEEPING_HandleHDDState: HDD Power has switched-off"));

            if (f_is_hk_cancel_requested)
            {
                /*a cancel requested before starting HK */
                f_hk_state = HK_WAITING_FOR_HDD_ON;
                SwitchOnHDDPower(HK_CANCELLED);
            }
            else
            {
                status = StartProcess();
                notify = TRUE;
            }
        }
        else if (f_hk_state == HK_WAITING_FOR_HDD_ON &&
                (hdd_state == ENGINE_HDD_STATE_ON  || hdd_state == ENGINE_HDD_STATE_REQ_TIMEOUT))
        {
            EPGE_DBG(("[HK] HOUSEKEEPING_HandleHDDState: HDD Power has switched-on"));
            f_hk_state = (f_is_hk_cancel_requested == TRUE)? HK_CANCELLED: HK_FINISHED;
            notify = TRUE;
        }

        if (TRUE == notify)
        {
            SelfPostHouseKeepingStatus(f_hk_state);
        }
    }
    EPGE_DBG(("[HK] HOUSEKEEPING_HandleHDDState : return status[%d]",
        status));

    return status;
}

void HOUSEKEEPING_GetActivitySet(_in_ HOUSE_KEEPING_REASON reason,
    _in_out_ UBYTE *activity_set_index, _out_ ULONG *time_to_start )
{
    UBYTE set_index = 0;

    /*start checking from the given index*/
    set_index = *activity_set_index;
    *activity_set_index = INVALID_ACTIVITY_INDEX;

    EPGE_DBG(("[HK] HOUSEKEEPING_GetActivitySet:reason[%d]", reason));

    if (!IsCurrentTimeAvailable())
    {
        EPGE_DBG(("[HK] HOUSEKEEPING_GetActivitySet Current Time is not available"));

        /*TDT might be unavailable as the Home TS might have changed/down/RF not
        * connected, but still start Housekeeping activity which shall start with
        * service scan, so that there is a chance to get locked to new Home TS.
        */

        while (set_index < f_num_of_activity_sets)
        {
            /*Check here whether for same reason, there is atleast one activity
            * set is valid
            */
            if (reason == f_hk_set_list[set_index].hk_reason)
            {

                if (VerifyRule(set_index, f_hk_set_list[set_index].rule_mask_to_start))
                {
                        *time_to_start = 0;
                        *activity_set_index = set_index;
                }
            }
            set_index++;
        }
    }
    else
    {
        while (set_index < f_num_of_activity_sets)
        {
            /*Check here whether for same reason, there is atleast one activity
            * set is valid
            */
            if (reason == f_hk_set_list[set_index].hk_reason)
            {
                switch (reason)
                {
                case STB_ENTER_STANDBY:
                case STB_RECEIVED_NIT_UPDATE:
                    if (VerifyRule(set_index, f_hk_set_list[set_index].rule_mask_to_start))
                    {
                        *time_to_start = 0;
                        *activity_set_index = set_index;
                    }
                    break;
                case STB_WAKEUP_BY_ALARM:
                    GetEarliestScheduledActivity(activity_set_index, time_to_start);
                    break;
                default:
                    EPGE_DBG(("[HK] Invalid reason"));
                    break;
                }
            }
            if (*activity_set_index != INVALID_ACTIVITY_INDEX)
            {
                /*break the loop here if we have already found a activity set*/
                break;
            }
            set_index++;
        }
    }

    EPGE_DBG(("[HK] HOUSEKEEPING_GetActivitySet:activity_set_index[%d]"
        "*time_to_start [%lu]", *activity_set_index, *time_to_start));
}

/*********************STATIC FUNCTION USED*****************************/
static void InitializeSetList(void)
{
    UBYTE set_index;
    USHORT element_index;

    EPGE_DBG(("[HK] InitializeSetList"));

    f_activity_index = 0;

    for (set_index = 0; set_index < f_num_of_activity_sets; set_index++)
    {
        for (element_index = 0; element_index < f_hk_set_list[set_index].num_activities;
            element_index++)
        {
            f_hk_set_list[set_index].activity[element_index].state = ACTIVITY_INVALID;
            f_hk_set_list[set_index].activity[element_index].reason = REASON_NONE;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingInitializeSetList"));
}

#ifdef FEATURE_GENIE_SUPPORT


STATUS HOUSEKEEPING_SetHouseKeepingConfiguration(ULONG start_time,ULONG end_time,ULONG rule_mask,HOUSE_KEEPING_REASON hk_reason,ULONG threshold_time)
{
   
    UBYTE set_index = 0;
    UBYTE element_index = 0;
    STATUS status = ERROR;

    f_num_of_activity_sets = EPGE_MAX_GENIE_HOUSE_KEEPING_ACTIVITY_SET; 

    EPGE_DBG(("[HK] HOUSEKEEPING_SetHouseKeepingConfiguration : f_num_of_activity_sets=%d",
             f_num_of_activity_sets));

   for (set_index = 0; set_index < f_num_of_activity_sets; set_index++)
   {
       status = CLIENT_GetHouseKeepingConfiguration(set_index,
               &(f_hk_set_list[set_index]));
       if(status == OK)
       {
          f_hk_set_list[set_index].start_time = start_time;
          f_hk_set_list[set_index].end_time = end_time;
          f_hk_set_list[set_index].rule_mask_to_start=rule_mask;
          f_hk_set_list[set_index].hk_reason= hk_reason;

          for(element_index = 0 ;element_index < f_hk_set_list[set_index].num_activities;element_index++)
              f_hk_set_list[set_index].activity[element_index].threshold_time = threshold_time;

          EPGE_DBG(("[HK] Client Config: Index[%d] StartTime[%u] Endtime [%u] NumActivity[%d] Reason[%d] rulemask [ %d]",
                  set_index, f_hk_set_list[set_index].start_time,f_hk_set_list[set_index].end_time,
                  f_hk_set_list[set_index].num_activities,f_hk_set_list[set_index].hk_reason,f_hk_set_list[set_index].rule_mask_to_start));
       }
       else
       {
           EPGE_DBG(("[HK]:HOUSEKEEPING_SetHouseKeepingConfiguration House Keeping is not enabled"));
       }
   }
   
   return status;
}
#endif

static STATUS GetHouseKeepingConfiguration(void)
{
    STATUS status = ERROR;
    UBYTE set_index;

    f_num_of_activity_sets = CLIENT_GetNumOfHouseKeepingActivitySets();

    if (f_num_of_activity_sets > EPGE_MAX_HOUSE_KEEPING_ACTIVITY_SET)
    {
        f_num_of_activity_sets = EPGE_MAX_HOUSE_KEEPING_ACTIVITY_SET;
    }
    EPGE_DBG(("[HK] GetHouseKeepingConfiguration : f_num_of_activity_sets=%d",
        f_num_of_activity_sets));
    for (set_index = 0; set_index < f_num_of_activity_sets; set_index++)
    {
        status = CLIENT_GetHouseKeepingConfiguration(set_index,
            &(f_hk_set_list[set_index]));

        EPGE_DBG(("[HK] Client Config: Index[%d] StartTime[%u] NumActivity[%d]",
            set_index, f_hk_set_list[set_index].start_time,
            f_hk_set_list[set_index].num_activities));
        if (status != OK)
        {
            break;
        }
    }

    return status;
}

static STATUS ProcessHouseKeepingActivityThresholdTimerProc(TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;
    PL_HOUSE_KEEPING_ACTIVITY payload = {0,0};
    HOUSE_KEEPING_ACTIVITY_SET *cur_set = &f_hk_set_list[f_cur_set];

    EPGE_DBG(("[HK] Activity Threshold timer expired"));
    if (cur_set->activity[f_activity_index].state == ACTIVITY_CREATED ||
        cur_set->activity[f_activity_index].state == ACTIVITY_STARTED)
    {
        cur_set->activity[f_activity_index].state = ACTIVITY_CANCELLED;
        cur_set->activity[f_activity_index].reason = REASON_TIME_OUT;
        payload.activity_id = cur_set->activity[f_activity_index].id;
        payload.state.hk_act_state = cur_set->activity[f_activity_index].state;
        payload.notify = EV_NOTIFY_HK_ACTIVITY_STATUS;

        status = APISendSelfEvent(AP_EV_MISC_HOUSE_KEEPING_ACTIVITY, &payload,
            sizeof(PL_HOUSE_KEEPING_ACTIVITY));
    }

    return status;
}

static void SetActivityState(ULONG activity_id, ACTIVITY_STATE state)
{
    f_hk_set_list[f_cur_set].activity[f_activity_index].state = state;
}

static void NotifyHouseKeeping(ULONG activity_id, ACTIVITY_STATE state)
{
    if (f_hk_handler != NULL)
    {
        f_hk_handler(activity_id, state);
    }
}

static STATUS StartProcess(void)
{
    STATUS status = ERROR;
    BOOLEAN is_sch_activity = FALSE;
    ULONG start_time = 0;
    UBYTE activity_set_index = INVALID_ACTIVITY_INDEX;

    EPGE_DBG(("[HK] Starting House Keeping Immediately"));
    status = ProcessActivityList(&f_cur_set, &is_sch_activity, TRUE);

    if (FALSE == is_sch_activity)
    {
        if (f_hk_reason != STB_WAKEUP_BY_ALARM)
        {
            EPGE_DBG(("[HK] StartProcess: Check for any other activity scheduled"
                " for the same reason"));
            /*start check from next activity set*/
            activity_set_index = f_cur_set + 1;
            while (activity_set_index < f_num_of_activity_sets)
            {
                HOUSEKEEPING_GetActivitySet(f_hk_reason, &activity_set_index,
                    &start_time);

                if (activity_set_index == f_cur_set)
                {
                    /*This should happen only incase if STB don't have time info.
                    * Since HK is already completed when time is unavailable,
                    * don't start again */
                    activity_set_index = INVALID_ACTIVITY_INDEX;
                }

                if (activity_set_index != INVALID_ACTIVITY_INDEX)
                {
                    f_cur_set = activity_set_index;
                    f_activity_index = 0;
                    status = ProcessActivityList(&f_cur_set, &is_sch_activity, TRUE);
                }
                /*Need to check the entire list of activity set incase not able
                * to start activities in a activity set, because the rule check to
                * consider activity set might have passed but the rule to start
                * activity might have failed, so check for the next available
                * activity set for this reason*/
                if (is_sch_activity)
                    break;
                else if (activity_set_index != INVALID_ACTIVITY_INDEX)
                    activity_set_index++;
            }
        }
        if (activity_set_index == INVALID_ACTIVITY_INDEX || FALSE == is_sch_activity)
        {
           EPGE_DBG(("[HK] House Keeping Activities Finished"));
           SwitchOnHDDPower(HK_FINISHED);
        }
    }
    else
    {
        EPGE_DBG(("[HK] House Keeping Activity Pending"));
        f_hk_state = HK_INPROGRESS;
    }

    return status;
}

static BOOLEAN IsValidReasonForActivity(_in_ HOUSE_KEEPING_REASON reason, _in_ ULONG id)
{
    BOOLEAN is_valid = FALSE;

    switch (reason)
    {
    case STB_RECEIVED_NIT_UPDATE:
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        if (id == MFN_SCAN)
        {
            is_valid = TRUE;
        }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
        break;
    default:
        /* All other reasons are valid for all activities */
        is_valid = TRUE;
        break;
    }
    return is_valid;
}

static STATUS ProcessActivityList(UBYTE *sch_activity_set, BOOLEAN *is_sch_activity, BOOLEAN notify)
{
    STATUS status = OK;
    BOOLEAN is_valid_reason = FALSE;
    HOUSE_KEEPING_ACTIVITY_SET *cur_set = &f_hk_set_list[f_cur_set];

    EPGE_DBG(("[HK] ProcessActivityList f_cur_set=%d, f_activity_index=%d, "
        "num_of_activities=%d", f_cur_set, f_activity_index, cur_set->num_activities));

    while (f_activity_index < cur_set->num_activities)
    {
        if (cur_set->activity[f_activity_index].state == ACTIVITY_INVALID)
        {
            is_valid_reason = IsValidReasonForActivity(f_hk_reason,
                f_hk_set_list[f_cur_set].activity[f_activity_index].id);
            if (is_valid_reason == TRUE)
            {
                status = ProcessActivity(is_sch_activity, notify);
            }

            EPGE_DBG(("[HK] ProcessActivityList: is_sch_activity=%d",
                *is_sch_activity));

            if (TRUE == *is_sch_activity)
            {
                EPGE_DBG(("[HK] breaking from activity list loop"));
                break;
            }
            else
            {
                f_activity_index++;
            }
        }
        else if (cur_set->activity[f_activity_index].state == ACTIVITY_CANCELLED)
        {
            EPGE_DBG(("[HK] Destroying activity in process list"));

            status = ENGAPIHouseKeepingDestroyActivity(cur_set->activity[f_activity_index].id);
            f_activity_index++;
        }
        else
        {
            EPGE_DBG(("[HK] Activitiy list incrementing index"));
            f_activity_index++;
        }
    }

    return status;
}

static STATUS ProcessActivity(BOOLEAN *is_sch_activity, BOOLEAN notify_activity_status)
{
    STATUS status = ERROR;
    BOOLEAN is_valid = FALSE;
    PL_HOUSE_KEEPING_ACTIVITY payload = {0,0};
    HOUSE_KEEPING_ACTIVITY_SET *cur_set;

    cur_set = &f_hk_set_list[f_cur_set];

    EPGE_DBG(("[HK] ProcessActivity: f_activity_index=%d , activity id=%u",
        f_activity_index, cur_set->activity[f_activity_index].id));

    switch (cur_set->activity[f_activity_index].id)
    {
        case SERVICE_SCAN_AND_STORE:
        case EIT_SCAN:
        case EMM_MONITORING:
        case EIT_STORE:
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        case MFN_SCAN:
#endif
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
        case SERVICE_GROUP_DISCVRY:
#endif
        case APPLICATION_STORAGE:
            is_valid = VerifyRule(f_cur_set,
                f_hk_set_list[f_cur_set].activity[f_activity_index].rule_mask_to_start);
            break;
        default:
            break;
    }

    if (TRUE == is_valid)
    {
        *is_sch_activity = TRUE;

        if (f_hk_state == HK_CREATED)
        {
            f_hk_state = HK_STARTED;
            SelfPostHouseKeepingStatus(f_hk_state);
        }

        /*
        * suppose if you want to findout whether any activity is scheduled during
        * this session, we can use this interface with notification flag as
        * false. if this flag is false, it will not start the activity and will
        * give the schedule info.
        */
        if (TRUE == notify_activity_status)
        {

            /* Set the activity state to CREATED    */
            EPGE_DBG(("[HK] ProcessActivity: f_activity_index=%d", f_activity_index));
            cur_set->activity[f_activity_index].state = ACTIVITY_CREATED;

            f_hk_activity_timer.delay = ((cur_set->activity[f_activity_index].threshold_time) * 60);
            f_hk_activity_timer.timer_proc = ProcessHouseKeepingActivityThresholdTimerProc;
            EPGE_DBG(("[HK] ProcessActivity: Activity Timer Started. Time:%d",
                cur_set->activity[f_activity_index].threshold_time));
            TIMEUTIL_SetTimer(&f_hk_activity_timer);


            payload.activity_id = cur_set->activity[f_activity_index].id;
            payload.state.hk_act_state = cur_set->activity[f_activity_index].state;
            payload.notify = EV_NOTIFY_HK_ACTIVITY_STATUS;
            status = APISendSelfEvent(AP_EV_MISC_HOUSE_KEEPING_ACTIVITY, &payload,
                    sizeof(PL_HOUSE_KEEPING_ACTIVITY));

#ifdef _DEBUG
            switch (cur_set->activity[f_activity_index].id)
            {
            case SERVICE_SCAN_AND_STORE:
                EPGE_DBG(("[HK] ProcessActivity: SERVICE_SCAN_AND_STORE Notified to Start"));
                break;
            case EIT_SCAN:
                EPGE_DBG(("[HK] ProcessActivity: EIT_SCAN Notified to Start"));
                break;
            case EMM_MONITORING:
                EPGE_DBG(("[HK] ProcessActivity: EMM_MONITORING Notified to Start"));
                break;
            case EIT_STORE:
                EPGE_DBG(("[HK] ProcessActivity: EIT_STORE Notified to Start"));
                break;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            case MFN_SCAN:
                EPGE_DBG(("[HK] ProcessActivity: MFN_SCAN Notified to Start"));
                break;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
            case SERVICE_GROUP_DISCVRY:
                EPGE_DBG(("[HK] ProcessActivity: SERVICE_GROUP_DISCVRY Notified to Start"));
                break;
#endif
            case APPLICATION_STORAGE:
                EPGE_DBG(("[HK] ProcessActivity: APPLICATION_STORAGE Notified to Start"));
                break;

            default:
                break;
            }
#endif/*_DEBUG*/
        }
    }
    else
    {
        EPGE_DBG(("[HK] ProcessActivity: Move to next activity"));
    }

    return status;
}

void DestroyActivityList(void)
{
    USHORT element_index;

    EPGE_ENTRY_DBG(("ENGAPIHouseKeepingDestroyActivityList"));

    for (element_index = 0; element_index < f_hk_set_list[f_cur_set].num_activities;
        element_index++)
    {
        f_hk_set_list[f_cur_set].activity[element_index].state = ACTIVITY_INVALID;
    }

    f_activity_index = 0;
    f_cur_set = INVALID_ACTIVITY_INDEX;

    EPGE_EXIT_DBG(("ENGAPIHouseKeepingDestroyActivityList"));
}

static BOOLEAN VerifyRule(_in_ UBYTE set_index, _in_ ULONG rule_mask_to_start)
{
    STATUS status = ERROR;
    ULONG last_scan_time_in_sec = 0;
    NDS_TIME last_scan_time = {0};
    BOOLEAN pass = TRUE;
    ULONG duration = 0;

    EPGE_DBG(("[HK] VerifyRule: mask[0x%x]", rule_mask_to_start));

    if ((TRUE == pass) && (rule_mask_to_start & CHECK_DAILY_EIT_SCAN_PENDING))
    {
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        status = EITSCHSCANSTORE_GetLastStorageTime(&last_scan_time);
#endif
        if (status == OK)
        {
            pass = !IsUpdateTaskPerformedToday(last_scan_time);
        }
        else
        {
            EPGE_DBG(("[HK] VerifyRule: Failed to get last EIT Scan info"));
        }
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_DAILY_SERVICE_SCAN_PENDING))
    {
        status = ONSIM_GetOtherNetworkServiceLastStorageTime(&last_scan_time_in_sec);
        status |= APIAnsiTimeTypeToNdsTime(&last_scan_time_in_sec, &last_scan_time);
        if (status == OK)
        {
            pass = !IsUpdateTaskPerformedToday(last_scan_time);
        }
        else
        {
            EPGE_DBG(("[HK] VerifyRule: Failed to get last Service Scan info"));
        }
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_NO_PVR_ACTIVITY_SCHEDULED))
    {
        GetHKActivitySetDuration(set_index, &duration);
        pass = !IsPVRActivityScheduled(duration);
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_SERVICE_SCAN_COMPLETION))
    {
        pass = IsActivityCompleted(SERVICE_SCAN_AND_STORE);
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_EIT_SCAN_COMPLETION))
    {
        pass = IsActivityCompleted(EIT_SCAN);
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_EIT_STORAGE_COMPLETION))
    {
        pass = IsActivityCompleted(EIT_STORE);
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_ACTIVITYSET_TIME_BOUNDARY))
    {
        pass = IsCurrentTimeWithInActivityBoundary(set_index);
    }
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_NIT_UPDATE_FOR_MFN))
    {
        pass = IsNITVersionChangedSinceMFNScan();
    }
#endif
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_NIT_UPDATE_FOR_SGD))
    {
        pass = IsNITVersionChangedSinceLastSGD();
    }
#endif
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_NONE))
    {
        pass = TRUE;
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_HARD_CODED_RULE))
    {
        /*Use project specific hard coded rules. To be used if the conditional check
            are complicated to seperate and define*/
        pass = TRUE;
    }
    if ((TRUE == pass) && (rule_mask_to_start & CHECK_TDT_ACQUIRED))
    {
        pass = IsCurrentTimeAvailable();
    }

    EPGE_DBG(("[HK] VerifyRule: pass[%d]", pass));

    return pass;
}

/*checking of activity finished is applicable for current activity set only*/
static BOOLEAN IsActivityCompleted(_in_ ULONG activity_id)
{
    USHORT element_index;
    BOOLEAN is_finished = FALSE;
    HOUSE_KEEPING_ACTIVITY_SET *cur_set = &f_hk_set_list[f_cur_set];

    for (element_index = 0; element_index < f_activity_index; element_index++)
    {
        if (cur_set->activity[element_index].id == activity_id)
        {
            switch (activity_id)
            {
            case SERVICE_SCAN_AND_STORE:
            case EIT_STORE:
                is_finished = (cur_set->activity[element_index].state == ACTIVITY_FINISHED)?TRUE:FALSE;
                break;
            case EIT_SCAN:
                if (cur_set->activity[element_index].state == ACTIVITY_FINISHED ||
                    cur_set->activity[element_index].reason == REASON_TIME_OUT)
                {
                    is_finished = TRUE;
                }
                break;
            default:
                break;
            }
            /*break loop*/
            break;
        }
     }

    return is_finished;
}

static BOOLEAN IsPVRActivityScheduled(ULONG duration)
{
    BOOLEAN is_scheduled = FALSE;
    ULONG duration_sec = duration * 60;

    EPGE_DBG(("[HK] CheckPVRActivityScheduled duration=%d Min", duration));

    ENGAPIXtvEimIsUserRecordingScheduled(duration_sec, &is_scheduled);
    EPGE_DBG(("[HK] CheckPVRActivityScheduled: is recording scheduled=%d",
        is_scheduled));

    if (FALSE == is_scheduled)
    {
        /* TBD: Needs to use proper XPUSH filter once XTV implements it. */
        /*ENGAPIXtvEimIsXPushRecordingScheduled(duration_sec, &is_scheduled);*/
        if (FALSE == is_scheduled && TRUE == CLIENT_ConsiderReminderInStandby())
        {
            ENGAPIXtvEimIsUserReminderScheduled(duration_sec, &is_scheduled);
            EPGE_DBG(("[HK] CheckPVRActivityScheduled: is reminder scheduled=%d",
                is_scheduled));
        }
    }

    return is_scheduled;
}

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static BOOLEAN IsNITVersionChangedSinceMFNScan(void)
{
    BOOLEAN nit_table_loaded = FALSE;
    BOOLEAN bat_table_loaded = FALSE;
    BOOLEAN changed = FALSE;

    ENGAPIDvbSimGetSITableLoadStatus(NIT_TABLE_ID, &nit_table_loaded);
    ENGAPIDvbSimGetSITableLoadStatus(BAT_TABLE_ID, &bat_table_loaded);

    if ((nit_table_loaded == TRUE) && (bat_table_loaded == TRUE))
    {
        changed = ONSIM_IsNitVerChangedForMFN();
    }

    EPGE_DBG(("[HK] IsNITVersionChangedSinceMFNScan: changed[%d] ", changed));

    return changed;
}

#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

static BOOLEAN IsCurrentTimeWithInActivityBoundary(_in_ UBYTE activity_set_index)
{
    struct tm current_tm;
    ULONG activity_start_hour = 0;
    ULONG activity_start_min = 0;
    ULONG activity_end_hour = 0;
    ULONG activity_end_min = 0;
    ULONG current_time = 0;
    BOOLEAN in_boundary = FALSE;
    STATUS status = OK;

    /* Keeping hour & mins separately helps in easy debugging */
    activity_start_hour = f_hk_set_list[activity_set_index].start_time / 100;
    activity_start_min = f_hk_set_list[activity_set_index].start_time % 100;

    activity_end_hour = f_hk_set_list[activity_set_index].end_time / 100;
    activity_end_min = f_hk_set_list[activity_set_index].end_time % 100;

    status = ENGAPIAppBaseGetCurrentLocalTimeAsLong(&current_time);
    if (status == OK)
    {
        status = ENGAPIAppBaseConvertAnsiTimeToAnsiTM(current_time, &current_tm);
    }

    EPGE_DBG(("[HK] IsCurrentTimeWithInActivityBoundary: current hour min [%d:%d]"
        " activity start hour min [%d:%d] activity end hour min[%d: %d]",
        current_tm.tm_hour, current_tm.tm_min, activity_start_hour,
        activity_start_min, activity_end_hour, activity_end_min));
    if (status == OK)
    {
        if ((current_tm.tm_hour > activity_start_hour) ||
           ((current_tm.tm_hour == activity_start_hour) && (current_tm.tm_min >= activity_start_min)))
        {
            if ((current_tm.tm_hour < activity_end_hour) ||
               ((current_tm.tm_hour == activity_end_hour)&& (current_tm.tm_min < activity_end_min)))
                {
                    in_boundary = TRUE;
                }
            }
        }

    return in_boundary;
}

static BOOLEAN IsUpdateTaskPerformedToday(_in_ NDS_TIME last_hk_time)
{
    NDS_TIME curr_nds_t = {0};
    NDS_TIME activity_nds_t = {0};
    ULONG curr_ansi_t = 0;
    ULONG activity_ansi_t = 0;
    ULONG hk_ansi_t = 0;
    ULONG activity_start_hour = 0;
    ULONG activity_start_min = 0;
    ULONG time_to_start = 0;
    BOOLEAN performed = FALSE;
    UBYTE activity_set_index = 0;

    /*If current time info is not available, assume HK not done today and
    * start HK activities*/
    if (!IsCurrentTimeAvailable())
    {
        EPGE_DBG(("[HK] IsUpdateTaskPerformedToday: Time not available. Perform"
            "Update task anyways."));
        return performed;
    }

    /* Getting Current Time (Local) in ULONG */
    APIGetLocalNdsCurrentTime(&curr_nds_t);
    APINdsTimeToAnsiTimeType(&curr_nds_t, &curr_ansi_t);

    /* Getting HK Time (Local) in ULONG */
    APIConvertUtcTimeToLocalTime(&last_hk_time);
    APINdsTimeToAnsiTimeType(&last_hk_time, &hk_ansi_t);

    /* Getting Today's Activity Time. */
    HOUSEKEEPING_GetActivitySet(STB_WAKEUP_BY_ALARM, &activity_set_index,
        &time_to_start);

    activity_start_hour = f_hk_set_list[activity_set_index].start_time / 100;
    activity_start_min = f_hk_set_list[activity_set_index].start_time % 100;

    activity_nds_t.mjd = curr_nds_t.mjd;
    activity_nds_t.mutc = activity_start_hour * SECONDS_PER_HOUR + activity_start_min * SECONDS_PER_MINUTE;
    APINdsTimeToAnsiTimeType(&activity_nds_t, &activity_ansi_t);

    EPGE_DBG((" curr_ansi_t = %u  activity_ansi_t = %u hk_ansi_t = %u",
            curr_ansi_t, activity_ansi_t, hk_ansi_t));

    if (curr_ansi_t < activity_ansi_t)
    {    /*Check whether HK performed in last 24hrs or not*/
        if (hk_ansi_t >= (activity_ansi_t - SECONDS_PER_DAY))
            performed = TRUE;
        else
            performed = FALSE;
    }
    else
    {
        if (hk_ansi_t >= activity_ansi_t)
            performed = TRUE;
        else
            performed = FALSE;
    }
    EPGE_DBG(("IsUpdateTaskPerformedToday performed = %d",performed));

    return performed;
}

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
static BOOLEAN IsNITVersionChangedSinceLastSGD(void)
{
    UBYTE cur_nit_version = 0;
    UBYTE sgd_nit_version =0;
    BOOLEAN nit_table_loaded = FALSE;
    BOOLEAN bat_table_loaded = FALSE;
    BOOLEAN changed = FALSE;
    STATUS status = ERROR;

    ENGAPIDvbSimGetSITableLoadStatus(NIT_TABLE_ID, &nit_table_loaded);
    ENGAPIDvbSimGetSITableLoadStatus(BAT_TABLE_ID, &bat_table_loaded);

    if ((nit_table_loaded == TRUE) && (bat_table_loaded == TRUE))
    {
        status = DVBSIM_GetCurrentTableVersion(NIT, &cur_nit_version);
        if (status == OK)
        {
             ENGAPIVodGetLastSGDNITVersion(&sgd_nit_version);
            if (sgd_nit_version != cur_nit_version)
            {
                changed = TRUE;
            }
        }
        EPGE_DBG(("[HK] IsNITVersionChangedSinceLastSGD: cur_nit_version[%d] f_sgd_nit_version[%d] "
            "changed[%d] status[%d]", cur_nit_version, sgd_nit_version, changed, status));
    }

    return changed;
}
#endif

static void GetHKActivitySetDuration(_in_ UBYTE activity_set, _out_ ULONG *duration)
{
    USHORT element_index = 0;

    *duration = 0;
    for (element_index = 0; element_index <  f_hk_set_list[activity_set].num_activities;
        element_index++)
    {
        *duration += f_hk_set_list[activity_set].activity[element_index].threshold_time;
    }
    EPGE_DBG(("[HK] GetHKActivitySetDuration:activity_set[%d] *duration[%u] Min",
        activity_set, *duration));
}

static void NotifyHouseKeepingStatus(HOUSE_KEEPING_STATE state)
{
    if (f_hk_cb)
    {
        EPGE_DBG(("[HK] NotifyHouseKeepingStatus: Notifing EPG: HK state[%d]", state));
        f_hk_cb(state);
    }

    if (f_hk_status_cb != NULL)
    {
        f_hk_status_cb(state);
    }
}

static void SelfPostHouseKeepingStatus(HOUSE_KEEPING_STATE hk_state)
{
    PL_HOUSE_KEEPING_ACTIVITY payload = {0};

    payload.state.hk_state = hk_state;
    payload.notify = EV_NOTIFY_HK_STATUS;

    APISendSelfEvent(AP_EV_MISC_HOUSE_KEEPING_ACTIVITY, &payload,
            sizeof(PL_HOUSE_KEEPING_ACTIVITY));
}

static void GetEarliestScheduledActivity(_out_ UBYTE *sch_activity_set,
    _out_ ULONG *time_to_start)
{
    UBYTE set_index;
    ULONG shortest_time_to_start = 0;


    for (set_index = 0; set_index < f_num_of_activity_sets; set_index++)
    {
        if ((f_hk_set_list[set_index].hk_reason == STB_WAKEUP_BY_ALARM) &&
            (f_hk_set_list[set_index].start_time > 0))
        {
            EPGE_DBG(("[HK] GetEarliestScheduledActivity set_index=%d, activity_start_time=%lu",
                set_index, (f_hk_set_list[set_index].start_time)));

            *time_to_start = GetActivitySetTimeToStart(f_hk_set_list[set_index].start_time);
            if (shortest_time_to_start > 0)
            {
                if (*time_to_start > 0)
                {
                    if (shortest_time_to_start < *time_to_start)
                    {
                        *time_to_start = shortest_time_to_start;
                        *sch_activity_set = set_index;
                    }
                    else
                    {
                        shortest_time_to_start = *time_to_start;
                    }
                }
                else
                {
                    *time_to_start = shortest_time_to_start;
                    *sch_activity_set = set_index;
                }
            }
            else
            {
                shortest_time_to_start = *time_to_start;
                *sch_activity_set = set_index;
            }
        }
    }
    EPGE_DBG(("[HK] GetEarliestScheduledActivity result: sch_activity_set=%d,"
        " time_to_start=%lu sec", *sch_activity_set, *time_to_start));
}

static ULONG GetActivitySetTimeToStart(ULONG activity_start_time)
{
    struct tm current_tm;
    ULONG ansi_local_time = 0;
    ULONG activity_start_hour = 0;
    ULONG activity_start_min = 0;
    ULONG hour_diff = 0;
    ULONG min_diff = 0;
    ULONG time_to_start = 0;
    ULONG activity_utc_time = 0;
    ULONG activity_ansi_time = 0;
    ULONG cur_utc_time = 0;

    ENGAPIAppBaseGetCurrentLocalTimeAsLong(&ansi_local_time);
    ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_local_time, &current_tm);

    activity_start_hour = activity_start_time / 100;
    activity_start_min = activity_start_time % 100;

    EPGE_DBG(("[HK] GetActivitySetTimeToStart : activity scheduled @ %02d:%02d ",
        activity_start_hour, activity_start_min));
    EPGE_DBG(("[HK] GetActivitySetTimeToStart : Curr Time=%02d:%02d",
        (ULONG)current_tm.tm_hour, (ULONG)current_tm.tm_min));

    if (current_tm.tm_hour > activity_start_hour)
    {
        if (current_tm.tm_min > activity_start_min)
        {
            hour_diff = (24 - (ULONG)(current_tm.tm_hour+1)) + activity_start_hour;
            min_diff = (60 - (ULONG)current_tm.tm_min) + activity_start_min;
        }
        else
        {
            hour_diff = (24 - (ULONG)current_tm.tm_hour) + activity_start_hour;
            min_diff = activity_start_min - current_tm.tm_min;
        }
    }
    else if (current_tm.tm_hour < activity_start_hour)
    {
         if (current_tm.tm_min > activity_start_min)
        {
            hour_diff = (activity_start_hour - current_tm.tm_hour) - 1;
            min_diff = (60 - (ULONG)current_tm.tm_min) + activity_start_min;
        }
        else
        {
            hour_diff = (activity_start_hour - current_tm.tm_hour);
            min_diff = activity_start_min - current_tm.tm_min;
        }
    }
    else
    {
         if (current_tm.tm_min < activity_start_min)
        {
            min_diff = activity_start_min - current_tm.tm_min;
        }
        else
        {
            hour_diff = (24 - (ULONG)current_tm.tm_hour) + (activity_start_hour - 1);
            min_diff = 60 - (current_tm.tm_min - activity_start_min);
        }
    }

    time_to_start = (hour_diff * 60 * 60) + (min_diff * 60);

    activity_ansi_time = ansi_local_time + time_to_start;
    /*activity scheduled time mentioned in client macro is local time, so
    * need to convert in to UTC format and calculate the time difference between
    * current UTC time and UTC start time of activity.
    */
    ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong(activity_ansi_time,
        &activity_utc_time);
    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&cur_utc_time);

    time_to_start = activity_utc_time - cur_utc_time;


    EPGE_DBG(("[HK] GetActivitySetTimeToStart Result: time_to_start =%lu",
        time_to_start));

    return time_to_start;
}

static BOOLEAN IsCurrentTimeAvailable(void)
{
    BOOLEAN is_loaded = FALSE;

    ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_loaded);
    return is_loaded;
}

static void SwitchOnHDDPower(_in_ HOUSE_KEEPING_STATE hk_end_state)
{
    STATUS status = OK;
    XSTATUS  xstatus  = XSTATUS_ERROR;
    BOOLEAN notify = FALSE;
    DEVICEMAN_POWER_STATE   power_state  =  E_DEVICEMAN_POWER_STATE_UNDEF;


    EPGE_DBG(("SwitchOnHDDPower: HOUSE_KEEPING_STATE  [%d]",hk_end_state));

    if ((TRUE == CLIENT_IsHDDSpinDownReqdWhileHousekeeping()) &&
         ((HK_FINISHED == hk_end_state) || (HK_CANCELLED == hk_end_state)))
    {
        /*
         * In case, housekeeping is waiting for hdd spin down and application
         * tries to cancel all the activities, we should defer processing the
         * cancel request till hdd spin down is completed.
         */
        if (f_hk_state != HK_WAITING_FOR_HDD_OFF)
        {
            /*Get the present HDD state from Device manager*/
            xstatus = XTVSIM_GetHDDPowerState (CLIENT_GetHDDSpinDownDeviceID (), (ULONG*)&power_state);
            EPGE_DBG(("SwitchOnHDDPower: [HK] XTVSIM_GetHDDPowerState [%d] returns [%d]", power_state, xstatus));

            /*ULive00995269-if HDD is in same state engine is not starting the timer and
              not waiting for the callback.Engine explicitly calls the handler with the same state*/

            /* send the request for hdd switch on and wait for callback if HDD is not in ON state*/
            status = PMM_SetHDDPowerNeed(XTRUE);
            if ((OK == status) && (XSTATUS_OK == xstatus) && (E_DEVICEMAN_POWER_STATE_ON != power_state))
            {
                f_hk_state = HK_WAITING_FOR_HDD_ON;
                PMM_StartHDDPowerReqResponseTimer(HOUSEKEEPING_HandleHDDState);
                EPGE_DBG(("SwitchOnHDDPower: [HK] state goes to HK_WAITING_FOR_HDD_ON"));
            }
            else
            {
                EPGE_DBG(("SwitchOnHDDPower: [HK] Since HDD is in ON state , update the hk state and notifying EPG"));
                f_hk_state = hk_end_state;
            }
            notify = TRUE;
        }
        else
        {
            EPGE_DBG(("SwitchOnHDDPower: [HK] Engine is waiting for HDD switch-off."
                     "Will process [%d] HK state after the HDD switch-off", hk_end_state));
        }
    }
    else
    {
        f_hk_state = hk_end_state;
        notify = TRUE;
    }

    if (TRUE == notify)
    {
        SelfPostHouseKeepingStatus(f_hk_state);
    }
}

#endif /* FEATURE_HOUSEKEEPING */

