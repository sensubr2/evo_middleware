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
*************************************************************************************
*                                                                               
*   Project Name        :  AppEngine
*   Task/Module Name    :  UserMonitoring                                 
*   File Name           :  usermonitoring.c                                      
*   Author              :  Ravichandranr
*   Originated          :                                                        
*   Description         :  Interface to deal with UserMonitoring Module     
*     
*************************************************************************************
*                                                                               
*   Modification History 
*   ---------------------
*   $Revision:               $$Author:                       $$Date:                 $                  
*                                                                               
*************************************************************************************/

#include "type.h"
#include "string.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apievent.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apimodem.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "istorage.h"
#include "blocked.h"
#include "favourites.h"
#include "stream.h"
#include "usermonitoring.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

/* generalizing the debug macro for this file */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)    EPGE_USERMONITORING_DBG(params) 
#else
    #define EPGE_DBG(params)
#endif


#define HOURS_PER_WEEK              (168)


/*User monitoring event for notification */
typedef enum _USER_MONITORING_NOTIFY_STATUS
{
    USER_MONITORING_TIMER_EXPIRED   = 1,
    USER_MONITORING_EMM_ARRIVED     = 2
}USER_MONITORING_NOTIFY_STATUS;  


/* Possible User monitoring states */

typedef enum _USER_MONITORING_STATE
{
    USER_MONITORING_DISABLED_STATE          = 0,  /* UserMonitoring feature is disabled */
    USER_MONITORING_INIT_STATE              = 1,  /* Initial state of User Monitoring   */
    USER_MONITORING_ACCESS_DENIED_STATE     = 2,  /* User Monitoring blocked mode       */
    USER_MONITORING_ACCESS_ALLOWED_STATE    = 3,  /* User Monitoring allowed mode       */
    USER_MONITORING_INVALID_STATE           = 4   /* User Monitoring invalid mode       */
    
}USER_MONITORING_STATE;

/*below structure controls the state transition */
typedef struct _USER_MONITORING_CONTROL
{
    USERMONITORING_CALLBACK usermonitoring_callback;        /* callback function to application */ 
    USER_MONITORING_STATE   current_state;                  /* User Monitoring current state */
    USER_MONITORING_STATE   previous_state;                 /* User Monitoring previous state */
    SERVICE_STATUS          service_status;                 /* current service status */
    USHORT                  target_timer_duration;          /* targer time duration for User Monitoring */
    USHORT                  elapsed_time_duration;          /* expired time duration for User Monitoring */
    USHORT                  nvram_write_intervel;           /* the time intervel in minutes for updating data into nvram */
    USHORT                  last_tuned_scrambled_service;   /* used to store last tuned broadcaster scrambled service */
    UBYTE                   card_status;                    /* card status */
    BOOLEAN                 timer_running;                  /* timer running status */
    BOOLEAN                 nvram_update_done;              /* restore setting status from nvram */       

}USER_MONITORING_CONTROL;

/* payload for epg service blocked status*/
typedef struct _USER_MONITORING_SERVICE_BLOCKING_PAYLOAD
{
    UBYTE desriptor_tag;            /* EMM Event descriptor tag     */
    UBYTE desriptor_length;         /* EMM Event descriptor length  */  
    UBYTE action_type;              /* Sub-type =0x92 for EPG A/V Service Blocking */           
    UBYTE data_length;              /* payload data length          */ 
    UBYTE blocked_data;             /* Reset A/V Blocking State     */
    
}USER_MONITORING_SERVICE_BLOCKING_PAYLOAD;


/* Below function pointer is used to handle the state transition */
typedef STATUS(*STATE_CHANGE_EVENT_HANDLER)(void);

/* list of internal function related to UserMonitoring state transition */                      
static STATUS DisabledState_Handler(void);
static STATUS InitState_Handler(void);
static STATUS AccessDeniedState_Handler(void);
static STATUS AccessAllowedState_Handler(void);
static STATUS ChangeState_Handler(UBYTE change_state);

/*Timer related Internal functions */                      
static STATUS StopUserMonitoringTimer(void);
static STATUS StartUserMonitoringTimer(ULONG duration);
static STATUS TimerCallback(TIMEUTIL_TIMER *timer);
static USHORT ConvertHourToMinutes(USHORT no_of_hours);
static USHORT ConvertMinutesToSeconds(USHORT no_of_minutes);    

/* Internal functions */
static STATUS ValidateUserMonitoringSettings(void);
static STATUS ServiceHandler(void);
static STATUS SetUserMonitoringSettings(void);
static STATUS StatusNotification(USER_MONITORING_NOTIFY_STATUS notify_status);

static void UpdateCurrentlyTunedScrambledChannelNo(void);


/* The array of state handlers,the order of these handlers should be same 
as states defined in _USER_MONITORING_STATE */ 

static STATE_CHANGE_EVENT_HANDLER f_user_monitoring_state_handlers[] = {
                    DisabledState_Handler,
                    InitState_Handler,
                    AccessDeniedState_Handler,
                    AccessAllowedState_Handler
                    };

/* UserMonitoring timer handle */
static TIMEUTIL_TIMER f_user_monitor_timer = {0, NULL, NULL};

/* UserMonitoring timer start time */
static NDS_TIME f_timer_start_time = {0};

/* operating mode status */
static OPERATING_MODES f_standby_mode = NORMAL_MODE;

/* Initialize the User monitoring control with default value*/
static USER_MONITORING_CONTROL f_user_monitoring_control ={
                                            NULL,
                                            USER_MONITORING_DISABLED_STATE,
                                            USER_MONITORING_INVALID_STATE,    
                                            SS_STARTUP,
                                            0,
                                            0,
                                            0,
                                            ILLEGAL_CHANNEL_NUMBER,                                            
                                            CA_CARD_INVALID,
                                            FALSE,
                                            FALSE                                          
                                            };

       
/*********************External Functions Exposed*****************************/   

void ENGAPIUserMonitoringRegisterCallbackHandler(_in_ USERMONITORING_CALLBACK handler)
{    
    EPGE_ENTRY_DBG(("ENGAPIBlockedUserRegisterBlockedUserHandler"));
    
    f_user_monitoring_control.usermonitoring_callback = handler;    
    
    EPGE_EXIT_DBG(("ENGAPIBlockedUserRegisterBlockedUserHandler"));   
}

STATUS ENGAPIUserMonitoringSetOperatingMode(_in_ UBYTE operating_mode)
{
    STATUS status = ERROR;
    
    EPGE_ENTRY_DBG(("ENGAPIUserMonitoringSetOperatingMode"));
    EPGE_DBG(("ENGAPIUserMonitoringSetOperatingMode: input mode: %u", operating_mode));
    
    switch (operating_mode)
    {
        case USER_MONITORING_DISABLED_STATE:
            status = ChangeState_Handler(USER_MONITORING_DISABLED_STATE);             
            break;               
              
        case USER_MONITORING_INIT_STATE:
            status = ChangeState_Handler(USER_MONITORING_INIT_STATE);                          
            break;       
                
        default:
            break;        
    }
    if(status != OK)
    {
        EPGE_ERROR_DBG(("UserMonitoringSetMode is failed status[%d]",status));
    }      

    EPGE_DBG(("ENGAPIUserMonitoringSetOperatingMode: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIUserMonitoringSetOperatingMode"));

    return status;
}

STATUS ENGAPIUserMonitoringGetOperatingMode(_out_ USHORT* mode)
{
    STATUS status = ERROR;   
    
    EPGE_ENTRY_DBG(("ENGAPIUserMonitoringGetOperatingMode"));
    EPGE_DBG(("ENGAPIUserMonitoringGetOperatingMode: mode: %p", mode));
    
    if( (f_user_monitoring_control.nvram_update_done == TRUE) && (mode != NULL)) 
    {
        *mode = (USHORT)f_user_monitoring_control.current_state ;
        status = OK;
    }    
    else
    {
        EPGE_DBG(("UserMonitoring: nvram settings not updated or input NULL"));
    }
    
    EPGE_DBG(("ENGAPIUserMonitoringGetOperatingMode status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIUserMonitoringGetOperatingMode"));
    
    return status;

}

/****************Functions Internal To AppEngine ******************************/

STATUS 
    USERMONITORING_HandleStandby(_in_ OPERATING_MODES mode)
    {

        STATUS      status = ERROR;        
        ULONG       timer_start_time	= 0;
        ULONG       timer_current_time	= 0;        
            
        EPGE_ENTRY_DBG(("USERMONITORING_HandleStandby"));       
        EPGE_DBG(("USERMONITORING_HandleStandby: mode: %d", mode));
        
        /* updates the operating mode status*/ 
        f_standby_mode = mode;

        /* Standby mode will be handled,if current 
           state is an USER_MONITORING_ACCESS_ALLOWED_STATE, Otherwise not */
        if( f_user_monitoring_control.current_state == USER_MONITORING_ACCESS_ALLOWED_STATE)
        {
            EPGE_DBG(("USERMONITORING_HandleStandby: state change handled"));
            
            if( STANDBY_MODE == f_standby_mode )
            {
                EPGE_DBG(("USERMONITORING_HandleStandby OPERATING_MODES: STANDBY_MODE"));
                if(f_user_monitoring_control.timer_running == TRUE)
                {
                    status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&timer_current_time);
                    EPGE_DBG(("ENGAPIAppBaseGetCurrentUTCTimeAsLong() returned: status %u", status));
                    
                    status |= APINdsTimeToAnsiTimeType(&f_timer_start_time,&timer_start_time);
                    EPGE_DBG(("APINdsTimeToAnsiTimeType() returned: status %u", status));
                    
                    if(status == OK)
                    {
                        f_user_monitoring_control.elapsed_time_duration += (USHORT)((timer_current_time - timer_start_time)/SECONDS_PER_MINUTE);                    
                        status = SetUserMonitoringSettings();                         
                    }
                }    
                status = StopUserMonitoringTimer();            
            }
            else if( (f_user_monitoring_control.card_status == CA_CARD_READY) 
                        && (f_user_monitoring_control.service_status == SS_SERVICE_RUNNING) )  
            {
                EPGE_DBG(("USERMONITORING_HandleStandby OPERATING_MODES: NORMAL_MODE"));
                status = ServiceHandler();
            }
        }
        else
        {
        	EPGE_DBG(("USERMONITORING_HandleStandby: state change not handled"));
        }
        EPGE_DBG(("USERMONITORING_HandleStandby: Return status[%d]",status));
        EPGE_EXIT_DBG(("USERMONITORING_HandleStandby"));
    
        return status;
    }

STATUS
    USERMONITORING_HandleServiceStatus(_in_ ULONG event)
    {        
        STATUS status = ERROR;        
        
        EPGE_ENTRY_DBG(("USERMONITORING_HandleServiceStatus"));  
        EPGE_DBG(("USERMONITORING_HandleServiceStatus: ServiceStatus: %u", event));

        /* updates the current service status*/
        f_user_monitoring_control.service_status = (SERVICE_STATUS)event;
        
        
        /* Service change status will not be handled,if current 
           state is not an USER_MONITORING_ACCESS_ALLOWED_STATE */        
        if( f_user_monitoring_control.current_state == USER_MONITORING_ACCESS_ALLOWED_STATE )
        {
            EPGE_DBG(("USERMONITORING_HandleServiceStatus: state change handled"));
            
            switch(event)
            {
                case SS_NO_SIGNAL_LOCK:
                case SS_AWAITING_SIGNAL_LOCK:
                case SS_NO_SERVICE_SELECTED:
                case SS_SERVICE_UNAVAILABLE:
                case SS_AWAITING_SERVICE_INFORMATION:
                    status = StopUserMonitoringTimer();                
                    break;    
                
                case SS_SERVICE_RUNNING:
                    EPGE_DBG(("USERMONITORING_HandleServiceStatus Status: RUNNING"));                    
                    /* Checks whether the box in standby mode or not */
                    if( f_standby_mode == NORMAL_MODE )
                    {
                        status = ServiceHandler();                                                      
                    }
                    break;           

                default:
                    break;
            }
        }
        else
        {
            EPGE_DBG(("USERMONITORING_HandleServiceStatus: state change not handled"));
        }
        
        EPGE_DBG(("USERMONITORING_HandleServiceStatus: Return status[%d]",status));
        EPGE_EXIT_DBG(("USERMONITORING_HandleServiceStatus"));
        
        return status;        
    }

STATUS
    USERMONITORING_CardStatusHandler(_in_ PL_CA_CARD_STATUS *pl_card_status)
    {
        EPGE_ENTRY_DBG(("USERMONITORING_CardStatusHandler "));
        EPGE_DBG(("USERMONITORING_CardStatusHandler: pl_card_status: %p", pl_card_status));
        
        /* updates the card current status */
        f_user_monitoring_control.card_status = (UBYTE)pl_card_status->card_status ;

        if( f_user_monitoring_control.current_state == USER_MONITORING_ACCESS_ALLOWED_STATE )
        {
        	EPGE_DBG(("USERMONITORING_CardStatusHandler: state change handled"));
             /* card status will not be handled, if current state is 
             not an USER_MONITORING_ACCESS_ALLOWED_STATE */
            switch (pl_card_status->card_status)
            {
                case CA_CARD_FAILURE:                                 
                case CA_CARD_INVALID:                         
                case CA_CARD_REMOVED:                     
                    if( f_standby_mode == NORMAL_MODE )
                    {
                            StopUserMonitoringTimer();              
                    }            
                    break;    

                case CA_CARD_READY:                                
                    EPGE_DBG(("USERMONITORING_CardStatusHandler CardStatus:READY"));
                    if( (f_standby_mode == NORMAL_MODE) 
                            && (f_user_monitoring_control.service_status == SS_SERVICE_RUNNING) )
                    {
                        ServiceHandler();                                                                  
                    }            
                    break;
                    
                default:
                    break;
            }            
        }    
        else
        {
        	EPGE_DBG(("USERMONITORING_CardStatusHandler: state change not handled"));
        }
        
        EPGE_EXIT_DBG(("USERMONITORING_CardStatusHandler "));
        
        return STATUS_CONTINUE;
    }
        
STATUS 
    USERMONITORING_UpdateUserMonitoringControl(void)
    {
        
        STATUS status                                       = ERROR;   
        NVRAM_USER_MONITORING_DATA   user_monitoring_data   = {0}; 
        USHORT timer_duration                               = 0;
        USHORT nvram_update_interval                        = 0;

        EPGE_ENTRY_DBG(("USERMONITORING_UpdateUserMonitoringControl"));

        /*  Gets the time duration from client configuration */
        status = CLIENT_GetUserMonitoringSettings(&timer_duration, &nvram_update_interval);        
        EPGE_DBG(("CLIENT_GetUserMonitoringSettings() returned: status %u", status));
        
        if(status == OK)
        {
            f_user_monitoring_control.target_timer_duration     = ConvertHourToMinutes(timer_duration);    
            f_user_monitoring_control.nvram_write_intervel      = nvram_update_interval;
        }
        /* On box bootup intialize the system operating mode */
        if(APIGetStartupOperatingMode( &f_standby_mode ) != OK) 
        {
            f_standby_mode = NORMAL_MODE;
        }        
        /*  Gets the UserMonitoring Settings from NVRAM  */
        status |= STORAGE_GetUserMonitoringSettings(&user_monitoring_data);
        EPGE_DBG(("STORAGE_GetUserMonitoringSettings() returned: status: %u, duration: %u, state: %u, channel: %u",
        												status,
        												user_monitoring_data.time_duration,
        												user_monitoring_data.user_monitoring_state,
        												user_monitoring_data.last_tuned_scrambled_ch));
        if(status == OK)
        {
            f_user_monitoring_control.elapsed_time_duration         = user_monitoring_data.time_duration;        
            f_user_monitoring_control.current_state                 = user_monitoring_data.user_monitoring_state;
            f_user_monitoring_control.last_tuned_scrambled_service  = user_monitoring_data.last_tuned_scrambled_ch;
            f_user_monitoring_control.nvram_update_done             = TRUE;         
        }
        if(status != OK )
        {
            EPGE_FATAL_DBG(("USERMONITORING_UpdateUserMonitoringControl failed status[%d]",status));
        }  
        
        EPGE_DBG(("USERMONITORING_UpdateUserMonitoringControl: Returned status: %u", status));
        EPGE_EXIT_DBG(("USERMONITORING_UpdateUserMonitoringControl"));
        
        return status;
    }

STATUS
    USERMONITORING_ServiceBlockEMMHandler(_in_ void* payload)
    {
        STATUS status =ERROR;
        USER_MONITORING_SERVICE_BLOCKING_PAYLOAD *payload_data = (USER_MONITORING_SERVICE_BLOCKING_PAYLOAD*) payload;
        
        EPGE_ENTRY_DBG(("USERMONITORING_ServiceBlockEMMHandler"));
        EPGE_DBG(("USERMONITORING_ServiceBlockEMMHandler: payload: %p", payload));
        
        if( (f_user_monitoring_control.current_state == USER_MONITORING_ACCESS_DENIED_STATE) 
                && (payload_data != NULL ) )
        {
        	EPGE_DBG(("USERMONITORING_ServiceBlockEMMHandler: Block EMM notification handled"));
            if( (payload_data->blocked_data) == TRUE )
            {
                /* Resets the usermonitoring settings and notify the EMM service 
                   blocked status to application */
            status = ChangeState_Handler(USER_MONITORING_DISABLED_STATE);
                status |= StatusNotification(USER_MONITORING_EMM_ARRIVED);           
            }
         }
         else
         {
         	EPGE_DBG(("USERMONITORING_ServiceBlockEMMHandler: Block EMM notification not handled"));
         }
         
         if(status != OK )
         {
            EPGE_ERROR_DBG(("USERMONITORING_ServiceBlockEMMHandler status[%d]",status));
         } 

         EPGE_DBG(("USERMONITORING_ServiceBlockEMMHandler: Return status: %u", status));
         EPGE_EXIT_DBG(("USERMONITORING_ServiceBlockEMMHandler"));
         
         return status;
    }   
/* This function is used to start/stop the usermonitoring timer based on stream type */ 
STATUS
    USERMONITORING_HandleStreamType(_in_ STREAM_TYPE  stream_type)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("USERMONITORING_HandleStreamType"));
        EPGE_DBG(("USERMONITORING_HandleStreamType: stream_type: %d", stream_type));
        if (f_user_monitoring_control.current_state == USER_MONITORING_ACCESS_ALLOWED_STATE)
        {            
            if (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
            {
                if (f_user_monitoring_control.timer_running != TRUE)        
                {
                    status = ServiceHandler();
                }                
            }
            else if (stream_type == STREAM_TYPE_PLAYBACK)
            {
                if (f_user_monitoring_control.timer_running == TRUE)        
                {
                    status = StopUserMonitoringTimer();     
                }                
                        
            }
        }
        EPGE_DBG(("USERMONITORING_HandleStreamType: status: %d", status));
        EPGE_EXIT_DBG(("USERMONITORING_HandleStreamType"));
        return status;

    }
/********************************Internal static function **************************************/

/****************Internal functions related to UserMonitoring state transition******************/  

static STATUS 
    ServiceHandler(void)
    {
        STATUS              status          = ERROR;
        LOCATOR             current_locator = {0};
        DVB_SERVICE_INFO    service_info    = {0};

        EPGE_DBG(("ServiceHandler"));

        /* gets the current locator */
        status = STREAMSTATE_GetCurrentLiveLocator(&current_locator );
        EPGE_DBG(("STREAM_GetCurrentLiveLocator() returned: status: %u, service type: %u",
        									status,
        									current_locator.extra_info.cache_info.cache_type));

        if(status == OK) 
        {
            switch( current_locator.extra_info.cache_info.cache_type )
            {               
                case LOCATOR_CACHE_TYPE_DVB_SI:

                    EPGE_DBG(("ServiceHandler:Current service type-DVB_SI"));                    
                    status = DVBSIM_getDVBServiceInfo( &current_locator, &service_info );
                    if(status == OK)
                    {
                        /* Checks the scrambiling status of the current service */
                        if(service_info.serv_info.free_ca_mode == TRUE)                            
                        {
                            EPGE_DBG(("ServiceHandler:Current service is scrambled"));                    
                            /* Checks whether the given channel is already tuned */
                            if( f_user_monitoring_control.last_tuned_scrambled_service == service_info.pseudo_ch)
                            {
                                status = ChangeState_Handler(USER_MONITORING_ACCESS_ALLOWED_STATE);
                            }
                            else
                            {
                                 /* Resets the UserMonitoring Timer */        
                                f_user_monitoring_control.elapsed_time_duration         = 0;   
                                f_user_monitoring_control.last_tuned_scrambled_service  = service_info.pseudo_ch;
                                status = StopUserMonitoringTimer();
                                status = ChangeState_Handler(USER_MONITORING_ACCESS_ALLOWED_STATE);
                            }
                        }
                        else
                        {
                            EPGE_DBG(("ServiceHandler:Current service is not scrambled"));                    
                            f_user_monitoring_control.elapsed_time_duration = 0;  
                            status = SetUserMonitoringSettings(); 
                            status = StopUserMonitoringTimer();                        
                            
                        }  
                    }                 
                    break;

                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED: 

                    EPGE_DBG(("ServiceHandler:Current service type-DVB_FTA_STORED"));                    
                    /* Resets the UserMonitoring Timer */        
                    f_user_monitoring_control.elapsed_time_duration = 0;   
                    status = StopUserMonitoringTimer();                    
                    status = SetUserMonitoringSettings();                                            
                    break;

                default:                
                    break;
            }
        }         
        
        EPGE_DBG(("ServiceHandler: Return status: %u", status));
        
        return status;
    }        

static STATUS 
    DisabledState_Handler(void)
    {
        STATUS status = ERROR;
        
        EPGE_DBG(("DisabledState_Handler"));                    

        status = STORAGE_ResetUserMonitoring();   
        EPGE_DBG(("STORAGE_ResetUserMonitoring() returned: status: %u", status));

        status |= USERMONITORING_UpdateUserMonitoringControl();
        if(f_user_monitoring_control.timer_running == TRUE)
        {
            status |= StopUserMonitoringTimer();        
        }        

        EPGE_DBG(("DisabledState_Handler: Return status: %u", status));                    
        
        return status;  
    }

static STATUS 
    InitState_Handler(void)
    {
    
        STATUS status = ERROR;    
        USER_MONITORING_STATE next_state = USER_MONITORING_DISABLED_STATE; 

        EPGE_DBG(("InitState_Handler"));
        
        if(OK == ValidateUserMonitoringSettings())
        {
            /* Initially state transits from DISABLED_STATE to ALLOWED_STATE*/
            if( f_user_monitoring_control.previous_state == USER_MONITORING_DISABLED_STATE )
            {
                UpdateCurrentlyTunedScrambledChannelNo();
                next_state = USER_MONITORING_ACCESS_ALLOWED_STATE;            
            }
            else
            {
                /*after power-off it remains in previous state */            
                next_state = f_user_monitoring_control.previous_state;
            }
            status = ChangeState_Handler(next_state);       
        }
        else
        {
            EPGE_ERROR_DBG(("UserMonitoringSetting values are invalid"));
        }        

        EPGE_DBG(("InitState_Handler: Return status: %u", status));
        
        return status; 
    }

static STATUS 
    AccessDeniedState_Handler(void)
    {   
        STATUS status = ERROR;   
        
        EPGE_DBG(("AccessDeniedState_Handler"));
        
        status  = SetUserMonitoringSettings();                    
        status |= StopUserMonitoringTimer();    
        status |= StatusNotification(USER_MONITORING_TIMER_EXPIRED);
      
        EPGE_DBG(("AccessDeniedState_Handler: Return status: %u", status));
      
        return status; 
    }

static STATUS 
    AccessAllowedState_Handler(void)
    {
        STATUS status = ERROR;    
        
        EPGE_DBG(("AccessAllowedState_Handler"));
        
        status = SetUserMonitoringSettings();                    
        if( (f_user_monitoring_control.card_status == CA_CARD_READY) 
                && (f_user_monitoring_control.service_status == SS_SERVICE_RUNNING) ) 
        {
            if( f_standby_mode == NORMAL_MODE )
            {
                status |= StartUserMonitoringTimer(ConvertMinutesToSeconds(f_user_monitoring_control.nvram_write_intervel));         
            }
        }
        if( status != OK)
        {
            EPGE_ERROR_DBG(("UserMonitoring Timer is not started"));     
        }

        EPGE_DBG(("AccessAllowedState_Handler: Return status: %u", status));
        
        return status; 
    }

/* Method to change the User Monitoring state */
static STATUS 
    ChangeState_Handler(UBYTE new_state)
    {
        STATUS status = ERROR;            

        EPGE_DBG(("ChangeState_Handler"));
        
        f_user_monitoring_control.previous_state = f_user_monitoring_control.current_state;
        f_user_monitoring_control.current_state = new_state;
        
        EPGE_DBG(("ChangeState_Handler: prev state: %d, current state: %d",
        									f_user_monitoring_control.previous_state,
        									f_user_monitoring_control.current_state));
        
        if( USER_MONITORING_INVALID_STATE > new_state)
        {            
            status = (*f_user_monitoring_state_handlers[new_state])();                 
        }       

        EPGE_DBG(("ChangeState_Handler: Return status: %u", status));
        
        return status;
    }

/* Method to set usermonitoring settings into NVRAM*/
static STATUS 
    SetUserMonitoringSettings(void)
    {
        STATUS status                                   = ERROR;    
        NVRAM_USER_MONITORING_DATA user_monitoring_data = {0};
        
        EPGE_DBG(("SetUserMonitoringSettings"));
        
        user_monitoring_data.time_duration            = f_user_monitoring_control.elapsed_time_duration;        
        user_monitoring_data.user_monitoring_state    = f_user_monitoring_control.current_state;
        user_monitoring_data.last_tuned_scrambled_ch  = f_user_monitoring_control.last_tuned_scrambled_service;
        
        status = STORAGE_PutUserMonitoringSettings(&user_monitoring_data); 
        if(status != OK )
        {
            EPGE_FATAL_DBG(("SetUserMonitoringSettings status[%d]",status));
        } 

        EPGE_DBG(("SetUserMonitoringSettings: Return status: %u", status));
        
        return status;
    }


static STATUS 
    StatusNotification(USER_MONITORING_NOTIFY_STATUS notify_status)
    {
        STATUS status = ERROR;
        ULONG  itv_exit_event = EV_NONE;
        
        EPGE_DBG(("StatusNotification: notify status: %d", notify_status));
        
        /* if interactive is running, exit it & reload EPG*/
        if(ENGAPIStatesGetApplicationType() == A_ITV)
        {
            EPGE_DBG(("StatusNotification: ITV is active")); 
            
            if( notify_status == USER_MONITORING_TIMER_EXPIRED)
            {
                itv_exit_event = AP_EV_ITV_USER_MONITORING_TIMER_EXPIRED;                
            }
            else if( notify_status == USER_MONITORING_EMM_ARRIVED)
            {
                itv_exit_event = AP_EV_ITV_USER_MONITORING_EMM_RECEIVED;               
            }
            
            ENGAPIAppStateSetLastITVExitEvent(itv_exit_event);        
            status = ApplicationExitInteractive();
            if( status == OK)
            {
                EPGE_DBG(("ITV exit reason code is updated"));    
            }
        }   
        else if( (f_user_monitoring_control.usermonitoring_callback!= NULL))
        {
            (*f_user_monitoring_control.usermonitoring_callback)(notify_status); 
            EPGE_DBG(("Usermonitoring status is notified to EPGENative ")); 
            status = OK;
        }
        if( status != OK)
        {
            EPGE_ERROR_DBG(("Usermonitoirng notification is failed"));    
        }

        EPGE_DBG(("StatusNotification: Return status: %d", status));
        
        return status;
    }     

/** 
* Method to start the User Monitoring Timer 
**/
static STATUS 
    StartUserMonitoringTimer(ULONG duration)
    {
        STATUS status         = ERROR;
   
        EPGE_DBG(("StartUserMonitoringTimer: duration: %u", duration));
   
        /* gets the current timer ,f_timer_start_time is used to calculated 
           elapsed time */
        TIMEUTIL_GetUtcNdsCurrentTime(&f_timer_start_time);

        /* clears the existing timer before starting new timer*/
        TIMEUTIL_ClearTimer(&f_user_monitor_timer);
      
        f_user_monitor_timer.delay       = duration;
        f_user_monitor_timer.timer_proc = TimerCallback;
        f_user_monitor_timer.userdata   = NULL;
    
        status = TIMEUTIL_SetTimer(&f_user_monitor_timer);
        EPGE_DBG(("TIMEUTIL_SetTimer() returned: status: %u", status));

        if(status == OK)
        {
            f_user_monitoring_control.timer_running = TRUE;
            EPGE_DBG(("UserMonitoring Timer is started"));
        }

        EPGE_DBG(("StartUserMonitoringTimer: Return status: %u", status));
        return status;
    }

/**
* Method to stop the User Monitoring Timer ,if the timer is running. 
*/
static STATUS 
    StopUserMonitoringTimer(void)
    {       
        STATUS status = ERROR;
        
        EPGE_DBG(("StopUserMonitoringTimer"));
        
        if(f_user_monitoring_control.timer_running == TRUE )
        {
            TIMEUTIL_ClearTimer(&f_user_monitor_timer);         
            f_user_monitoring_control.timer_running = FALSE;
            EPGE_DBG(("UserMonitoring Timer is stopped")); 
            status = OK;
        }

        EPGE_DBG(("StopUserMonitoringTimer: Return status: %u", status));
        
        return status;
    }

/**
* Callback method for User Monitoring Timer Handle 
**/
static STATUS 
    TimerCallback(TIMEUTIL_TIMER * timer)
    {       
        STATUS status                           = ERROR;    
        USER_MONITORING_STATE next_state        = USER_MONITORING_ACCESS_ALLOWED_STATE; 

        EPGE_DBG(("TimerCallback"));

        /* updates elapsed Time duration */
        f_user_monitoring_control.elapsed_time_duration += f_user_monitoring_control.nvram_write_intervel;         
        EPGE_DBG(("UserMonitoring elapsed time duration =%u",f_user_monitoring_control.elapsed_time_duration));
        
        /* updates the timer running status*/
        f_user_monitoring_control.timer_running = FALSE; 
        
        if( f_user_monitoring_control.elapsed_time_duration >= 
            f_user_monitoring_control.target_timer_duration )
        {
            next_state = USER_MONITORING_ACCESS_DENIED_STATE;             
        }
        else
        {  
            next_state = USER_MONITORING_ACCESS_ALLOWED_STATE;                      
        }        
        ChangeState_Handler(next_state);        

        EPGE_DBG(("TimerCallback: Return status: %u", status));
        
        return status;    
    }

/* Method to validate UserMonitoringSettings value */
static STATUS 
    ValidateUserMonitoringSettings(void)
    {
        STATUS status = OK;
    
        EPGE_DBG(("ValidateUserMonitoringSettings"));
    
        if(f_user_monitoring_control.nvram_update_done == FALSE)
        {
            EPGE_FATAL_DBG(("ValidateUserMonitoringSettings:nvram update is not done"));
            status = ERROR;             
        }
        else if(f_user_monitoring_control.current_state > (USER_MONITORING_ACCESS_ALLOWED_STATE))
        {
            EPGE_ERROR_DBG(("ValidateUserMonitoringSettings:Invalid Current state"));
            status = ERROR;             
        }       
        else if(f_user_monitoring_control.target_timer_duration == 0)
        {
            EPGE_ERROR_DBG(("ValidateUserMonitoringSettings:Invalid Target timer duration"));
            status = ERROR;
        }        

        EPGE_DBG(("ValidateUserMonitoringSettings: Return status: %u", status));
        
        return status;
    }

/**
* Method to convert from Hour to Minutes
*/
static USHORT 
    ConvertHourToMinutes(USHORT no_of_hours)
    {
        /** if the input hour value is zero or greater than one week 
        (168 Hours),the input hour value will be truncated to no of 
        minutes in a week. 
        **/
        EPGE_DBG(("ConvertHourToMinutes: hours: %u", no_of_hours));
        
        if( (no_of_hours > HOURS_PER_WEEK) || (no_of_hours == 0))
        {   
            no_of_hours = (USHORT)(HOURS_PER_WEEK);         
        }
        return ( no_of_hours * (USHORT)(MINUTES_PER_HOUR));     
    }

/**
* Method to convert from Minutes to Seconds
*/
static USHORT 
    ConvertMinutesToSeconds(USHORT no_of_minutes)
    {
        EPGE_DBG(("ConvertMinutesToSeconds: minutes: %u", no_of_minutes));
        
        if(no_of_minutes > f_user_monitoring_control.target_timer_duration)
        {
            no_of_minutes = f_user_monitoring_control.target_timer_duration;     
        }               
        return(no_of_minutes * (USHORT)(SECONDS_PER_MINUTE));         
    }

static void UpdateCurrentlyTunedScrambledChannelNo(void)
{
	STATUS              status          = ERROR;
	LOCATOR             current_locator = {0};
	DVB_SERVICE_INFO    service_info    = {0};

	EPGE_DBG(("UpdateCurrentlyTunedScrambledChannelNo: last scramble Channel No: %d", f_user_monitoring_control.last_tuned_scrambled_service));

	if(f_user_monitoring_control.last_tuned_scrambled_service == ILLEGAL_CHANNEL_NUMBER)
	{
            status = STREAMSTATE_GetCurrentLiveLocator(&current_locator );
            EPGE_DBG(("UpdateCurrentlyTunedScrambledChannelNo:STREAM_GetCurrentLiveLocator() returned: status: %u, cache type: %u",
                                                                status, current_locator.extra_info.cache_info.cache_type));

		if((status == OK) && (current_locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI)) 
		{                
			EPGE_DBG(("UpdateCurrentlyTunedScrambledChannelNo:Current service type-DVB_SI"));                    
			status = DVBSIM_getDVBServiceInfo( &current_locator, &service_info );

			if((status == OK) && (service_info.serv_info.free_ca_mode == TRUE))
			{
				f_user_monitoring_control.last_tuned_scrambled_service = service_info.pseudo_ch;
				EPGE_DBG(("UpdateCurrentlyTunedScrambledChannelNo: updated channel No:%d", f_user_monitoring_control.last_tuned_scrambled_service)); 
            
			}                             
		}
	}
}

