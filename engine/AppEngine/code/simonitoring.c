/************************************************************************************
*
*   Copyright (c) 2006       : NDS - News Digital Systems
*
*   P R O P R I E T A R Y       C O N F I D E N T I A L
*
*   The copyright of this document is vested in News Digital Systems Ltd.without
*   whose prior written permission its contents must not be published,adapted
*   or reproduced in any form or disclosed or issued to any third party.
*
**************************************************************************************
*
*   Project Name        :  AppEngine
*   Task/Module Name    :  simonitoring
*   File Name           :  simonitoring.c
*   Author              :  Ravichandranr
*   Originated          :
*   Description         :  This module is used to deal with SIMonitoring Feature
*
*************************************************************************************
*
*   Modification History
*   ---------------------
*   $Revision:               $$Author:                       $$Date:                 $
*
*************************************************************************************/

#include "type.h"
#ifdef FEATURE_SI_MONITORING
#include <time.h>
#include "xtv1_037.h"
#include "string.h"
#include "device.h"
#include "apievent.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apidld.h"
#include "apimodem.h"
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

/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "states.h"
#include "simonitoring.h"
#include "appevent.h"
#include "streamstate.h"
#include "transportstream.h"
#include "networksearch.h"
#include "onsim.h"
#include "system.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"


/******************** Generalizing the debug macro for this file******************/
#if( defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SIMONITORING_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* SIMonitoring Events are defined*/
typedef enum
    _SI_MONITORING_EVENT_INFO
    {
        SI_MONITORING_STARTED_EVENT                 =   0,  /* Notified from core whenever STB is able to schedules SI & EMM table */
        SI_MONITORING_STOPPED_EVENT                 =   1,  /* Notified from core whenever STB is not able to schedules SI & EMM table */
        SI_MONITORING_MAX_EVENT                     =   2   /* Undefined (or) MAX event of SIMonitoring */

    }SI_MONITORING_EVENT_INFO;

/*si monitoring status for notification */
typedef enum
    _SI_MONITORING_NOTIFY_STATUS
    {
        SI_MONITORING_TIMER_EXPIRED   = 1

    }SI_MONITORING_NOTIFY_STATUS;

/* Function pointer used to transit the SIMonitroing state */
typedef struct _SI_STATE_HANDLE
    {
        STATUS(*on_state_handler)(void);
        STATUS(*off_state_handler)(void);
    }SI_STATE_HANDLE;

/* Below Data Structure is used to control the SIMonitoring State Transition */
typedef struct
    _SI_MONITORING_CONTROL
    {
        SI_MONITORING_CALLBACK                  callback_handler;               /* function pointer is used to notify the SIMonitoring status */
        SI_MONITORING_EVENT_INFO                current_event_info;             /* It defines the SIMonitoring Event payload status     */
        SI_MONITORING_STATE                     current_state;                  /* Current state of SIMonitoring */
        ULONG                                   operating_period_start_time;    /* Start time of SIMonitoring Operating period */
        ULONG                                   operating_period_end_time;      /* End time of SIMonitoring Operating period */
        ULONG                                   target_time_duration;           /* Target timer duration of SIMonitoring */
        UBYTE                                   timer_running_status;           /* Current timer running status */
        UBYTE                                   settings_update_status;         /* It shows settings has valid data or not*/
        BOOLEAN                                 is_feature_enabled;             /* This variable is updated by application */
    }SI_MONITORING_CONTROL;

/************************** List of Internal function **************************/
static STATUS ValidateSIMonitoringSettings(SIMONITORING_CONFIG_PARAMS* config_params);
static BOOLEAN IsValidTime(ULONG current_time);
static ULONG ConvertHoursToSeconds(ULONG current_time);
static STATUS TimerCallback(TIMEUTIL_TIMER * timer);
static BOOLEAN IsCurrentTimeWithInOperatingPeriod(void);
static ULONG GetWaitingDurationToReachOperatingPeriod(void);

/** List of internal functions used for StateMachine transition **/
static STATUS ProcessSiStartInitState(void);
static STATUS ProcessSiStopInitState(void);
static STATUS ProcessSiStartRunningState(void);
static STATUS ProcessSiStopRunningState(void);
static STATUS ProcessSiStartStoppedState(void);
static STATUS ProcessSiStopStoppedState(void);
static STATUS ProcessSiStartExpiredState(void);
static STATUS ProcessSiStopExpiredState(void);
static STATUS ChangeStateHandler(SI_MONITORING_STATE new_state);
static STATUS StartSiMonitoringTimer(ULONG duration);
static STATUS StopSiMonitoringTimer(void);

/****Initialization of data structure for SIMonitoring module****/

static SI_MONITORING_CONTROL f_si_monitoring_control = { NULL, SI_MONITORING_MAX_EVENT, SI_MONITORING_MAX_STATE, 0, 0, 0,FALSE, FALSE, TRUE};

/************* Timer Handler for SIMonitoring Module ****************/

static TIMEUTIL_TIMER   f_si_monitoring_timer = {0, NULL, NULL};

/******** Array of function pointer used to transit the SIMonitroing state ********/
static const SI_STATE_HANDLE f_si_monitoring_state_table[SI_MONITORING_MAX_STATE] = {

    {   ProcessSiStartInitState     , ProcessSiStopInitState        },/* Functions that handles SIStartEvent & SISTOPEvent on Init-State   */
    {   ProcessSiStartRunningState  , ProcessSiStopRunningState     },/* Functions that handles SIStartEvent & SISTOPEvent on Running-State*/
    {   ProcessSiStartStoppedState  , ProcessSiStopStoppedState     },/* Functions that handles SIStartEvent & SISTOPEvent on Stopped-State*/
    {   ProcessSiStartExpiredState  , ProcessSiStopExpiredState     } /* Functions that handles SIStartEvent & SISTOPEvent on Expired-State*/
};

/******************* Function External to AppEngine ***********************/
void
    ENGAPISIMonitoringRegisterHandler(_in_ SI_MONITORING_CALLBACK callback_handler)
    {
        EPGE_ENTRY_DBG(("ENGAPISIMonitoringRegisterHandler"));
        EPGE_DBG(("ENGAPISIMonitoringRegisterHandler:Callback Handler Address = 0x%p",callback_handler));

        f_si_monitoring_control.callback_handler = callback_handler;

        EPGE_EXIT_DBG(("ENGAPISIMonitoringRegisterHandler"));
    }

void
    ENGAPISIMonitoringSetMode(_in_ BOOLEAN enable)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPISIMonitoringSetMode"));
        EPGE_DBG(("ENGAPISIMonitoringSetMode: enable[%d]", enable));

        f_si_monitoring_control.is_feature_enabled = enable;

        if (enable == TRUE)
        {
            if (f_si_monitoring_control.current_state == SI_MONITORING_STOPPED_STATE)
            {
                status = StartSiMonitoringTimer(f_si_monitoring_control.target_time_duration);
            }
        }
        else
        {
            status = StopSiMonitoringTimer();
        }
        EPGE_EXIT_DBG(("ENGAPISIMonitoringSetMode"));
    }

/******************* Function Internal to AppEngine ***********************/

/**
* Method is used to initialise the Simonitoring Settings **/
STATUS
    SIMONITORING_Init(void)
    {
        STATUS status = ERROR;
        SIMONITORING_CONFIG_PARAMS config_params={0};
        EPGE_ENTRY_DBG(("SIMONITORING_Init"));
        status = CLIENT_GetSIMonitoringSettings(&config_params);
        if( (OK == status) && (OK == ValidateSIMonitoringSettings(&config_params)) )
        {
            f_si_monitoring_control.operating_period_start_time     = ConvertHoursToSeconds(config_params.operating_start_time);
            f_si_monitoring_control.operating_period_end_time       = ConvertHoursToSeconds(config_params.operating_end_time);
            f_si_monitoring_control.target_time_duration            = ConvertHoursToSeconds(config_params.simonitoring_target_time);
            f_si_monitoring_control.current_state                   = config_params.simonitoring_current_state;
            f_si_monitoring_control.settings_update_status          = TRUE;
        }
        else
        {
            EPGE_ERROR_DBG((" In-Valid SIMonitoringSettings  status= %d",status));
        }
        EPGE_DBG(("SIMONITORING_Init:Status=%d",status));
        EPGE_EXIT_DBG(("SIMONITORING_Init"));
        return status;
    }

/**
 *This is a main Handler for Simontoring to process the core event and also responsible for
  changing from current state to new state **/
STATUS
    SIMONITORING_Handler(_in_ ULONG  event,_in_ void *payload)
    {
        STATUS status = ERROR;
        PL_HOME_TS_MONITORING_STATUS* monitoring_status = NULL;
        SI_MONITORING_EVENT_INFO current_event = SI_MONITORING_MAX_EVENT;
        SI_MONITORING_STATE  current_state = f_si_monitoring_control.current_state;

        EPGE_ENTRY_DBG(("SIMONITORING_Handler"));

        if( (payload != NULL) &&
            (EV_HOME_TS_MONITORING_STATUS == event)&&
            (f_si_monitoring_control.settings_update_status == TRUE))
        {
            monitoring_status= (PL_HOME_TS_MONITORING_STATUS*) payload;
            current_event = (SI_MONITORING_EVENT_INFO)monitoring_status->home_ts_tune_status;
			EPGE_DBG(("SIMONITORING_Handler:current_event=%d,current_state=%d",current_event,current_event));

            if( (current_event < SI_MONITORING_MAX_EVENT) && (current_state < SI_MONITORING_MAX_STATE))
            {
                f_si_monitoring_control.current_event_info = current_event;
                if(current_event == SI_MONITORING_STARTED_EVENT)
                {
                    status = (*f_si_monitoring_state_table[current_state].on_state_handler)();
                }
                else if(current_event == SI_MONITORING_STOPPED_EVENT )
                {
                    status = (*f_si_monitoring_state_table[current_state].off_state_handler)();
                }
            }
        }
        EPGE_DBG(("SIMONITORING_Handler:Status=%d",status));
        EPGE_EXIT_DBG(("SIMONITORING_Handler"));
        return status;
    }

/*********************** Static Internal Function ***********************/
static
    STATUS ValidateSIMonitoringSettings(SIMONITORING_CONFIG_PARAMS* config_params)
    {
        STATUS status = OK;

        if(0 == config_params->simonitoring_target_time)
        {
            EPGE_ERROR_DBG(("ValidateSIMonitoringSettings:Invalid Target Time Duration"));
            status = ERROR;
        }
        else if( !IsValidTime(config_params->operating_start_time) )
        {
            EPGE_ERROR_DBG(("ValidateSIMonitoringSettings:Invalid Operating Start Time"));
            status = ERROR;
        }
        else if( !IsValidTime(config_params->operating_end_time) )
        {
            EPGE_ERROR_DBG(("ValidateSIMonitoringSettings:Invalid Operating End Time"));
            status = ERROR;
        }
        return status;
    }

static
    STATUS ProcessSiStartInitState(void)
    {
        STATUS status = OK;

        /* Current state is changed to SI_MONITORING_RUNNING_STATE
        because si information is acquired in this scenario */
        status |= ChangeStateHandler(SI_MONITORING_RUNNING_STATE);
        return status;
    }

static
    STATUS ProcessSiStopInitState(void)
    {
        STATUS status = OK;

        /* Current state is changed to SI_MONITORING_STOPPED_STATE and SIMonitoring Timer
        is started,because the si information is not acquired in this scenario*/
        status |= ChangeStateHandler(SI_MONITORING_STOPPED_STATE);
        status |= StartSiMonitoringTimer(f_si_monitoring_control.target_time_duration);
        return status;
    }

static
    STATUS ProcessSiStartRunningState(void)
    {
        /* There is no change in current state.
        because SI information is acquired on  SI_MONITORING_RUNNING_STATE*/
        return OK;
    }

static
    STATUS ProcessSiStopRunningState(void)
    {
        STATUS status = OK;

        /* Current state is changed to SI_MONITORING_STOPPED_STATE and SIMonitoring Timer
        is started,because the si information is not acquired in this scenario*/
        status |= ChangeStateHandler(SI_MONITORING_STOPPED_STATE);
        status |= StartSiMonitoringTimer(f_si_monitoring_control.target_time_duration);

        return status;
    }

static
    STATUS ProcessSiStartStoppedState(void)
    {
        STATUS status = OK;

        /* Current state is changed to SI_MONITORING_RUNNING_STATE and Currently Running timer
        is stopped because si information is acquired in this scenario */
        status |= ChangeStateHandler(SI_MONITORING_RUNNING_STATE);
        status |= StopSiMonitoringTimer();
        return status;
    }

static
    STATUS ProcessSiStopStoppedState(void)
    {
        /* There is no change in current state.because already timer is started on
        SI_MONITORING_STOPPED state */
        return OK;
    }

static
    STATUS ProcessSiStartExpiredState(void)
    {
        STATUS status = OK;
        /* Current state is changed to SI_MONITORING_RUNNING_STATE
        because si information is acquired in this scenario */
        status |= ChangeStateHandler(SI_MONITORING_RUNNING_STATE);

        return status;
    }
static
    STATUS ProcessSiStopExpiredState(void)
    {
        STATUS status = OK;

        /* Current state is changed to SI_MONITORING_STOPPED_STATE and SIMonitoring Timer
        is started,because the si information is not acquired in this scenario*/
        status |= ChangeStateHandler(SI_MONITORING_STOPPED_STATE);
        status |= StartSiMonitoringTimer(f_si_monitoring_control.target_time_duration);

        return status;
    }

static
    STATUS ChangeStateHandler(SI_MONITORING_STATE new_state)
    {
        STATUS status = ERROR;
        if(new_state < SI_MONITORING_MAX_STATE)
        {
            /* Change the current state */
            f_si_monitoring_control.current_state = new_state;
            EPGE_DBG(("SIMonitoring:ChangeStateHandler newstate = %d",f_si_monitoring_control.current_state));
            status = OK;
        }
        return status;
    }

/**
  *Method to start the SiMonitoring timer **/
static
    STATUS StartSiMonitoringTimer(ULONG duration)
    {
        STATUS status = ERROR;

        if(duration != 0)
        {
            if(f_si_monitoring_control.is_feature_enabled == TRUE)
            {
                /* Clear the existing timer before start the new timer*/
                TIMEUTIL_ClearTimer(&f_si_monitoring_timer);

                f_si_monitoring_timer.delay         = duration;
                f_si_monitoring_timer.userdata      = NULL;
                f_si_monitoring_timer.timer_proc    = TimerCallback;

                /* Starts the timer to reach the Operating Period */
                status = TIMEUTIL_SetTimer(&f_si_monitoring_timer);
                if(status == OK)
                {
                    /* Change the current running timer status of SIMonitoring*/
                    f_si_monitoring_control.timer_running_status = TRUE;
                    EPGE_DBG(("SIMonitoring Timer is started"));
                }
                else
                {
                    EPGE_ERROR_DBG((" SIMonitoring Timer is not started"));
                }
            }
            else
            {
                EPGE_ERROR_DBG((" SIMonitoring feature is not enabled"));
            }
        }
        return status;
    }

/**
 *Callback method for SI Monitoring Timer **/
static
    STATUS TimerCallback(TIMEUTIL_TIMER * timer)
    {
        STATUS status = OK;

        /* Change the current running timer status as FLASE.Because the timer is expired*/
        f_si_monitoring_control.timer_running_status = FALSE;

            /* Check the Current time is in Operating period(between Midnight and 7 a.m)(or) Not */
            if(IsCurrentTimeWithInOperatingPeriod())
            {
				EPGE_DBG(("SIMonitoring current Time is with in OperatingPeriod"));
				/*Current state is changed to SI_MONITORING_EXPIRED_STATE
                Because timer is expired on Operating period */
                status |= ChangeStateHandler(SI_MONITORING_EXPIRED_STATE);

                /* if interactive is running, exit it & reload EPG*/
                if(ENGAPIStatesGetApplicationType() == A_ITV)
                {
                    ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_SI_MONITORING_TIMER_EXPIRED);
                    status |= ApplicationExitInteractive();
                    EPGE_DBG(("ITV exit reason code is updated"));
                }
                else
                {
                    /* sends the notifiction to Application*/
                    if(f_si_monitoring_control.callback_handler != NULL)
                    {
                        f_si_monitoring_control.callback_handler(SI_MONITORING_TIMER_EXPIRED);
                        EPGE_DBG(("SIMonitoirng notification is called"));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("Invalid SIMonitoirng notification handler"));
                    }

                }
            }
            else
            {
                /*If the Current time isn't in Operating period.Notify timer will be started
                to reach the Operating period.There is no change in the state*/
                status |= StartSiMonitoringTimer(GetWaitingDurationToReachOperatingPeriod());
                EPGE_DBG(("Notify Timer is started to reach the Operating period"));
            }
        return status;
    }

/**
 *Checks the current time is within the given Simonitoring operating period or not **/
static
    BOOLEAN IsCurrentTimeWithInOperatingPeriod()
    {
        BOOLEAN is_operating_period = FALSE;
        NDS_TIME current_time = {0};
        ULONG start_time = f_si_monitoring_control.operating_period_start_time;
        ULONG end_time = f_si_monitoring_control.operating_period_end_time;

        /* Gets the NDS Current time */
        APIGetLocalNdsCurrentTime(&current_time);

        if(start_time > end_time)
        {
            if(current_time.mutc <= end_time)
            {
                is_operating_period = TRUE;
            }
            else if(current_time.mutc >= start_time)
            {
                is_operating_period = TRUE;
            }
        }
        else
        {
        	/* Check Current time is between operating start time and operating End time */
            if(( current_time.mutc >=start_time ) && (current_time.mutc <= end_time))
            {
                is_operating_period = TRUE;
            }
        }

        return is_operating_period;
    }

/**
 *Method to get the waiting duration in seconds to reach the operating period in 24 hours format**/
static
    ULONG GetWaitingDurationToReachOperatingPeriod()
    {
        STATUS      status                      = OK;
        ULONG       waiting_duration            = NUM_SECONDS_IN_A_DAY;
        NDS_TIME    current_time                = {0};

        status |= APIGetLocalNdsCurrentTime(&current_time);
        if(status == OK)
        {
            if(current_time.mutc < f_si_monitoring_control.operating_period_start_time)
            {
                /*  Calculate the waiting duration to reach the Operating Period.If the current time is lesser
                than operating period start time
                EX: 5 Hours (waiting duration) = 23pm(OperatingPeriodStartTime)-18pm(currenttime);
                */
                waiting_duration = f_si_monitoring_control.operating_period_start_time - current_time.mutc;

            }
            else
            {
                /*  Calculate the waiting duration to reach the Operating Period.If the current time is greater
                than operating period start time in 24 hours format
                EX: 4 Hours (waiting duration) = (24(No of Hours in a day) - 23pm(currenttime))+ 3am(OperatingPeriodStartTime)*/
				waiting_duration = (NUM_SECONDS_IN_A_DAY - current_time.mutc) + f_si_monitoring_control.operating_period_start_time ;
            }
			EPGE_DBG(("SIMonitoring:: waiting duration to reach Operating period = %luhh:%lumm",
					  (waiting_duration/SECONDS_PER_HOUR), (waiting_duration%SECONDS_PER_HOUR)/SECONDS_PER_MINUTE));
        }
        return waiting_duration;
    }

/**
 *Method to stop the current running timer **/
static
    STATUS StopSiMonitoringTimer()
    {
        STATUS status = ERROR;
        if(f_si_monitoring_control.timer_running_status == TRUE )
        {
            status = TIMEUTIL_ClearTimer(&f_si_monitoring_timer);
            if( status == OK)
            {
                f_si_monitoring_control.timer_running_status = FALSE;
				EPGE_DBG((" SIMonitoring Timer is stopped"));
            }
        }
        return status;
    }

/**
 *Method to convert the given time (Hours::Minutes format) to seconds **/
static
    ULONG ConvertHoursToSeconds(ULONG current_time)
    {
        ULONG seconds = 0;

        seconds = (current_time/100) * SECONDS_PER_HOUR;
        seconds += (current_time%100) * SECONDS_PER_MINUTE;

        return seconds;
    }

/**
 *Checks the given time is valid or not **/
static
    BOOLEAN IsValidTime(ULONG current_time)
    {
        BOOLEAN status          = TRUE;
        ULONG   time_hours      = current_time/100;
        ULONG   time_minutes    = current_time%100;

        if( (time_hours >= HOURS_PER_DAY) || (time_minutes >= MINUTES_PER_HOUR))
        {
            status = FALSE;
        }
       return status;
    }
#endif /* FEATURE_SI_MONITORING */

