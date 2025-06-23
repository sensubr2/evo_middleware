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
*  Task/Module Name    :  Swicth back Mdodule                                   *
*  File Name           :  Switchback.c                                          *
*  Author              :  Kunal Kishor                                          *
*  Description         :  Switch back module. Blackout is the feature where     *
                          broadcast will block the event for a certain region.  *
                          And Box tunes to alternate service during black out.  *
                          Once blackout period is over, Box tunes back to       *
                          original service. This is known as Switch Back        *
********************************************************************************/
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

/* Middleware specific headers */
#include "istorage.h"
#include "context.h"
#include "dvbsim.h"
#include "stream.h"
#include "onsim.h"
#include "dvbeim.h"
#include "streamstate.h"
#include "appevent.h"
#include "appenglog.h"
#include "switchback.h"

#include "appbase.h"
#include "parental.h"
#include "remotebook.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "system.h"
#include "housekeeping.h"
#include "dlna.h"
#include "epgads.h"
#include "gimtypes.h"
#include "clientdef.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SWITCHBACK_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/* Macros and constants */
#define IS_INVALID_SERV_LOCATOR(locator) \
            ((locator.loc_type  != LOCATOR_TYPE_DVB_SERVICE)\
            &&(locator.loc.srv_ref.service_id ==0)\
            &&(locator.loc.srv_ref.transport_stream_id == 0)\
            &&(locator.loc.srv_ref.original_network_id == 0))

/*Modes for switch Bcak*/
typedef enum _SWITCH_BACK_MODE
{
    SWITCH_BACK_MODE_NONE,
    SWITCH_BACK_MODE_TIMER_ACTIVE,
    SWITCH_BACK_MODE_TIMER_INACTIVE,
}SWITCH_BACK_MODE;

/*Structure for switch Back info */
typedef struct _SWITCH_BACK_INFO
{
    SWITCH_BACK_MODE mode;
    CONTEXT_ID context_id;
    LOCATOR switch_back_srv;
    LOCATOR switch_over_srv;
    TIMEUTIL_TIMER switch_back_timer;
}SWITCH_BACK_INFO;

/* static function */
static SwitchBackHandler f_switch_back_clbkFunc = NULL;
static STATUS SwitchBackTimerProc(_in_ TIMEUTIL_TIMER *timer);
static STATUS StartSwitchBackTimer(_in_ UBYTE sb_idx, _in_ ULONG delay);
static void NotifySwitchBack(_in_ CONTEXT_ID context_id);
static void ClearSwitchBackTimer(_in_ TIMEUTIL_TIMER *timer);
static void RefreshCacheService(_in_ LOCATOR *loc);
static STATUS GetSwitchBackIndexFromContextId(_in_ CONTEXT_ID context_id, _out_ UBYTE *sb_idx);
static void HandleSwitchBackLiveTransion(UBYTE sb_idx);
static STATUS GetSwitchOverTimeDuration(_in_ LOCATOR *serv_loc,_out_ LONG *time_duration);

static SWITCH_BACK_INFO f_switch_back_info[EPGE_MAX_NUMBER_OF_CONTEXTS] ={{0}};

/*********************External Functions exposed*****************************/

/* Notification Registration Functions */
void ENGAPISwitchBackRegisterSwitchBackHandler(_in_ SwitchBackHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISwitchBackRegisterSwitchBackHandler"));

    f_switch_back_clbkFunc = handler;

    EPGE_DBG((" ENGAPISwitchBackRegisterSwitchBackHandler: "));
    EPGE_EXIT_DBG(("ENGAPISwitchBackRegisterSwitchBackHandler"));
}

BOOLEAN ENGAPISwitchBackIsValid(_in_ CONTEXT_ID context_id)
{
    BOOLEAN is_valid = FALSE;
    STATUS status = ERROR;
    UBYTE sb_idx = 0;

    EPGE_ENTRY_DBG(("ENGAPISwitchBackIsValid"));

    status = GetSwitchBackIndexFromContextId(context_id, &sb_idx);
    if (status == OK) 
    {
        if ((f_switch_back_info[sb_idx].mode == SWITCH_BACK_MODE_TIMER_ACTIVE) ||
            (f_switch_back_info[sb_idx].mode == SWITCH_BACK_MODE_TIMER_INACTIVE))
         {
            is_valid = TRUE;
         }
    }

    EPGE_EXIT_DBG(("ENGAPISwitchBackIsValid"));
    EPGE_DBG((" ENGAPISwitchBackIsValid: is_valid [%s]", is_valid ? "TRUE" : "FALSE"));
    return is_valid;
}


STATUS ENGAPISwitchBackGetService(_in_ CONTEXT_ID context_id,
    _in_ SWITCH_BACK_SERVICE_TYPE serv_type, _out_ LOCATOR *loc)
{
    STATUS status = ERROR;
    UBYTE sb_idx = 0;

    EPGE_ENTRY_DBG(("ENGAPISwitchBackGetService "));

    if (loc == NULL)
    {
        EPGE_ERROR_DBG((" ENGAPISwitchBackGetService: loc is null"));
        EPGE_EXIT_DBG((" ENGAPISwitchBackGetService"));
        return status;
    }
    EPGE_DBG((" SWITCHBACK_HandleStreamChange: context_id [%d] serv_type[%d]",
        context_id, serv_type));

    status = GetSwitchBackIndexFromContextId(context_id, &sb_idx);
    if (status == OK)
    {
       if (f_switch_back_info[sb_idx].mode != SWITCH_BACK_MODE_NONE)
       {
            switch (serv_type)
            {
            case SWITCH_BACK_SERVICE_TYPE_ORIGINAL:
                *loc = f_switch_back_info[sb_idx].switch_back_srv;
                break;
           case SWITCH_BACK_SERVICE_TYPE_ALTERNATE:
                *loc = f_switch_back_info[sb_idx].switch_over_srv;
                break;
            default:
                EPGE_DBG((" Wrong service Type "));
                status = ERROR;
                break;
            }
       }
    }

    EPGE_DBG((" ENGAPISwitchBackGetService: status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPISwitchBackGetService"));
    return status;
}

STATUS ENGAPISwitchBackSetParams(_in_ CONTEXT_ID context_id, _in_ LOCATOR *so_loc,
    _in_ SWITCH_BACK_ATTRIBUTE *switch_back_attribute)
{

    UBYTE sb_idx = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISwitchBackSetParams "));

    if ((switch_back_attribute == NULL) || (so_loc == NULL))
    {
        EPGE_ERROR_DBG((" ENGAPISwitchBackSetParams: Input is null"));
        EPGE_EXIT_DBG((" ENGAPISwitchBackSetParams"));
        return status;
    }

   status = GetSwitchBackIndexFromContextId(context_id, &sb_idx);
   if (status == OK)
   {
        f_switch_back_info[sb_idx].mode = SWITCH_BACK_MODE_NONE;
        /*Cache the passed service blindly*/
        f_switch_back_info[sb_idx].switch_over_srv = *so_loc;
        /*Cache the currently tuned Service */
        f_switch_back_info[sb_idx].switch_back_srv = switch_back_attribute->src_loc;
    }

    EPGE_DBG((" ENGAPISwitchBackSetParams: status[%d] ", status));
    EPGE_EXIT_DBG(("ENGAPISwitchBackSetParams"));

    return status;
}

void SWITCHBACK_Init(void)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT sb_idx = 0;

    EPGE_ENTRY_DBG(("SWITCHBACK_Init "));

    status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
    if (OK == status)
    {
        for (sb_idx = 0; sb_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; sb_idx++)
        {
            memset(&f_switch_back_info[sb_idx],0x00, sizeof(SWITCH_BACK_INFO));
            f_switch_back_info[sb_idx].context_id = context_id_list[sb_idx];
        }
    }

    EPGE_DBG((" SWITCHBACK_Init: status[%d] ", status));
    EPGE_EXIT_DBG(("SWITCHBACK_Init"));
}

void SWITCHBACK_HandleTransition(_in_ CONTEXT_ID context_id,_in_ STREAM_TYPE stream_type)
{
    STATUS status = ERROR;
    UBYTE sb_idx = 0;

    EPGE_ENTRY_DBG(("SWITCHBACK_HandleTransition"));
    EPGE_DBG((" SWITCHBACK_HandleTransition: stream_type [%d]", stream_type));

    status = GetSwitchBackIndexFromContextId(context_id, &sb_idx);
    if (status == OK)
    {
        switch (stream_type)
        {
        case STREAM_TYPE_LIVE:
            HandleSwitchBackLiveTransion(sb_idx);
            break;
        case STREAM_TYPE_REVIEWBUFFER:
        case STREAM_TYPE_PLAYBACK:                /*fall through loop*/
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK :  /*fall through loop*/
        case STREAM_TYPE_HTTP_PLAYBACK:           /*fall through loop*/
        if (f_switch_back_info[sb_idx].mode == SWITCH_BACK_MODE_TIMER_ACTIVE)
        {
           ClearSwitchBackTimer(&(f_switch_back_info[sb_idx].switch_back_timer));
           f_switch_back_info[sb_idx].mode = SWITCH_BACK_MODE_TIMER_INACTIVE;
        }
        break;
        default :
            break;
        }
    }
   EPGE_EXIT_DBG(("SWITCHBACK_HandleTransition mode [%d]", f_switch_back_info[sb_idx].mode));
}

/* Below events are called system because In case PIP . PIP will exit and timer 
    will stop for the all the context.
1. ITV Exit
2. Standby Exit 
*/
void SWITCHBACK_HandleSystemEvent(void)
{
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT list_idx = 0;

    EPGE_ENTRY_DBG(("SWITCHBACK_HandleSystemEvent "));

    if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts))
    {
        for (list_idx = 0; list_idx < used_no_contexts; list_idx++)
        {
            SWITCHBACK_HandleStreamStop(context_id_list[list_idx]);
        }
     }
    EPGE_DBG((" SWITCHBACK_HandleSystemEvent "));
    EPGE_EXIT_DBG(("SWITCHBACK_HandleSystemEvent"));
}

void SWITCHBACK_HandleEITPFNotification(_in_ CONTEXT_ID context_id, _in_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    UBYTE sb_idx = 0;
    LONG time_duration = 0;
    BOOLEAN is_equal = FALSE;

    EPGE_ENTRY_DBG(("SWITCHBACK_HandleEITPFNotification "));

    if (serv_loc == NULL)
    {
        EPGE_ERROR_DBG((" SWITCHBACK_HandleEITPFNotification: Input is null"));
        EPGE_EXIT_DBG((" SWITCHBACK_HandleEITPFNotification"));
        return;
    }

    status = GetSwitchBackIndexFromContextId(context_id, &sb_idx);
    if (status == OK)
    {
          status = ENGAPIAppBaseEqualLocator(&(f_switch_back_info[sb_idx].switch_over_srv),
            serv_loc, &is_equal);
        /* Need to verified the timer is running  respective service is already 
            has been started or not. If the timer is started , further PF 
            update is not cosidered*/
        if ((status == OK) && (is_equal == TRUE) && 
            (!TIMEUTIL_IsTimerRunning(&f_switch_back_info[sb_idx].switch_back_timer)))
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }

   EPGE_DBG((" SWITCHBACK_HandleEITPFNotification: status [%d]", status));
   if (status == OK)
   {
       status = GetSwitchOverTimeDuration(serv_loc, &time_duration);
        if ((status == OK) && (time_duration > 0))
        {
            status = StartSwitchBackTimer( sb_idx, (ULONG)time_duration);
        }
    }

   EPGE_DBG((" SWITCHBACK_HandleEITPFNotification: Exit status [%d]", status));
   EPGE_EXIT_DBG(("SWITCHBACK_HandleEITPFNotification"));
}

void SWITCHBACK_HandleStreamStop(_in_ CONTEXT_ID context_id)
{
    STATUS status = ERROR;
    UBYTE sb_idx = 0;

    EPGE_ENTRY_DBG(("SWITCHBACK_HandleStreamStop"));
    EPGE_DBG((" SWITCHBACK_HandleStreamStop: context_id [%d]", context_id));

    status = GetSwitchBackIndexFromContextId(context_id, &sb_idx);
    if ((status == OK) && (f_switch_back_info[sb_idx].mode == SWITCH_BACK_MODE_TIMER_ACTIVE))
    {
        ClearSwitchBackTimer(&(f_switch_back_info[sb_idx].switch_back_timer));
        f_switch_back_info[sb_idx].mode = SWITCH_BACK_MODE_TIMER_INACTIVE;
    }

    EPGE_DBG((" SWITCHBACK_HandleStreamStop: f_switch_back_info[sb_idx].mode [%d]",
        f_switch_back_info[sb_idx].mode));
}

void SWITCHBACK_RefreshService(void)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT list_idx = 0;
    UBYTE sb_idx = 0;

    EPGE_ENTRY_DBG(("SWITCHBACK_RefreshService "));

    if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts))
    {
        for (list_idx = 0; list_idx < used_no_contexts; list_idx++)
        {
            status = GetSwitchBackIndexFromContextId(context_id_list[list_idx], &sb_idx);
            if (status == OK)
            {
                RefreshCacheService(&f_switch_back_info[sb_idx].switch_back_srv);
            }
        }
     }
    EPGE_EXIT_DBG(("SWITCHBACK_RefreshService"));
}

/*************************static Function****************************************/

static STATUS StartSwitchBackTimer(_in_ UBYTE sb_idx, _in_ ULONG delay)
{

    STATUS status = ERROR;

    EPGE_DBG((" StartSwitchBackTimer: delay [%d]", delay));

    f_switch_back_info[sb_idx].switch_back_timer.delay = delay;
    f_switch_back_info[sb_idx].switch_back_timer.timer_proc = SwitchBackTimerProc;
    f_switch_back_info[sb_idx].switch_back_timer.userdata = (TAG)
        (ULONG)f_switch_back_info[sb_idx].context_id;
    status = TIMEUTIL_SetTimer(&(f_switch_back_info[sb_idx].switch_back_timer));
    if (status == OK)
    {
        f_switch_back_info[sb_idx].mode = SWITCH_BACK_MODE_TIMER_ACTIVE;
    }
    else
    {
        EPGE_ERROR_DBG((" Failed to set Switch Back Timer "));
    }
    EPGE_DBG((" StartSwitchBackTimer: status [%d]", status));
    return status;
}

static STATUS SwitchBackTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;
    UBYTE sb_idx = 0;

    EPGE_DBG((" SwitchBackTimerProc: call back recieved"));

    status = GetSwitchBackIndexFromContextId((CONTEXT_ID)(ULONG)timer->userdata, &sb_idx);
    if (status == OK)
    {
        NotifySwitchBack(f_switch_back_info[sb_idx].context_id);
        f_switch_back_info[sb_idx].mode = SWITCH_BACK_MODE_TIMER_INACTIVE;
    }
    EPGE_DBG((" SwitchBackTimerProc: status [%d]", status));
    return status;
}

static void NotifySwitchBack(_in_ CONTEXT_ID context_id)
{

    if (f_switch_back_clbkFunc != NULL)
    {
        f_switch_back_clbkFunc();
        EPGE_DBG((" NotifySwitchBack: Notify to Appllication "));
    }

    CONTEXT_NotifyApplicationStatusChange(context_id,
        EVENT_TYPE_SWITCH_BACK);
    EPGE_DBG((" NotifySwitchBack: "));
}

static void ClearSwitchBackTimer(_in_ TIMEUTIL_TIMER *timer)
{
    if (TIMEUTIL_IsTimerRunning(timer))
    {
        TIMEUTIL_ClearTimer(timer);
    }
    EPGE_DBG((" ClearSwitchBackTimer: Timer cleared"));
}

static void RefreshCacheService(_in_ LOCATOR *loc)
{
    STATUS status = ERROR;
    BOOLEAN serv_found = FALSE;
    USHORT serv_index = 0;

    switch (loc->extra_info.cache_info.cache_type)
    {
    case LOCATOR_CACHE_TYPE_DVB_SI:
        status = DVBSIM_CheckIfServRefIsInTable(loc, &serv_found, &serv_index);
        if ((status == OK) && (!serv_found ))
        {
            memset(loc, 0x00, sizeof(LOCATOR));
        }
        break;

    case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
    case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
        status =  ONSIM_CheckIfServiceLocatorIsInTable(loc, &serv_found, &serv_index);
        if ((status == OK) && (!serv_found ))
        {
            memset(loc, 0x00 , sizeof(LOCATOR));
        }
        break;
        default:
        break;
   }
}

static STATUS GetSwitchBackIndexFromContextId(_in_ CONTEXT_ID context_id, _out_ UBYTE *sb_idx)
{
    STATUS status = ERROR;
    USHORT state_idx = 0;

    for (state_idx = 0; state_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; state_idx++)
    {
        if ( f_switch_back_info[state_idx].context_id ==  context_id)
        {
            *sb_idx = state_idx;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetSwitchBackIndexFromContextId: status = %d context_id =%d *sb_idx = %d",
        status, context_id, *sb_idx));
    return status;
}

static void HandleSwitchBackLiveTransion(_in_ UBYTE sb_idx)
{
    if (IS_INVALID_SERV_LOCATOR(f_switch_back_info[sb_idx].switch_back_srv))
    {
        ClearSwitchBackTimer(&(f_switch_back_info[sb_idx].switch_back_timer));
        memset(&(f_switch_back_info[sb_idx].switch_back_srv), 0x00, sizeof(LOCATOR));
        memset(&(f_switch_back_info[sb_idx].switch_over_srv), 0x00, sizeof(LOCATOR));
        f_switch_back_info[sb_idx].mode = SWITCH_BACK_MODE_NONE;
        EPGE_DBG((" HandleSwitchBackLiveTransion: Tune to normal service "));
    }
    else
    {
        EPGE_DBG((" HandleSwitchBackLiveTransion: Tune to Switch Over service "));
    }
}

static STATUS GetSwitchOverTimeDuration(_in_ LOCATOR *serv_loc,_out_ LONG *time_duration)
{
    STATUS status = ERROR;
    ULONG evt_time = {0};
    ULONG cur_time = {0};
    SERVICE_REF serv_ref = {0};

    status = APPBASE_GetServiceReferenceFromLocator(serv_loc, &serv_ref);
    EPGE_DBG((" GetSwitchOverTimeDuration: APPBASE_GetServiceReferenceFromLocator"
        " status [%d]", status));
    
    if (status == OK)
    {
        status = DVBEIM_GetPFEvent(&serv_ref, NULL, &evt_time);
        EPGE_DBG((" GetSwitchOverTimeDuration: DVBEIM_GetPFEvent [%d]", status));
        status |= ENGAPIAppBaseGetCurrentUTCTimeAsLong(&cur_time);
        if (status == OK)
        {
            *time_duration = (LONG)evt_time - (LONG)cur_time + CLIENT_SwitchbackTime();
        }
        EPGE_DBG((" GetSwitchOverTimeDuration : cur_time [%d] evt_time [%d] diff [%d]",
            cur_time, evt_time, *time_duration));
    }

    EPGE_DBG((" GetSwitchOverTimeDuration:  status [%d]", status));
    return status;
}

