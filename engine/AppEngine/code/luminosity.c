/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : Evolution MOR
*  Task/Module Name : Luminosity
*  File Name        : luminosity.c
*  Author           : Asha Thampi
*  Originated       : 22/02/2013
*
*  Description      : Controls the luminosity of the front panel display
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.1  $$Author:     $$Date:   Month Date Year Time  $
*
******************************************************************************/
/* ANSI includes */
#include "string.h"
#include<sys/stat.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apievent.h"
#include "apitype.h"
#include "apiusrio.h"
#include "apigui.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apisvm.h"

#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apidld.h"
#include "apicagen.h"
#include "apicontext.h"
#include "tv_core.h"
#include "apimodem.h"

#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "elog.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "appbase.h"
#include "frontpanel.h"
#include "dvbsim.h"
#include "parental.h"
#include "videoguard.h"
#include "transportstream.h"
#include "networksearch.h"
#include "onsim.h"
#include "remotebook.h"
#include "streamstate.h"
#include "dlna.h"
#include "system.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "epgads.h"
#include "luminosity.h"
#include "clientdef.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_LUMINOSITY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static TIMEUTIL_TIMER f_timer = {0};
static STATUS StartMonitoring(MONITORING_MODE mode);
static STATUS StopMonitoring(void);
static STATUS StartTimer(ULONG seconds);
static STATUS StopTimer(void);
static STATUS TimerUpCallBack(TIMEUTIL_TIMER* timer);
static void ApplyLuminosity(LUMINOSITY_LEVEL luminosity);
static ULONG LuminosityForInactiveMode(void);
static ULONG LuminosityForActiveMode(void);


void LUMINOSITY_Control()
{
    OPERATING_MODES mode;
    NVRAM_GENERAL_SETTINGS_EX settings = {0};

    EPGE_DBG (("LUMINOSITY_Control"));

    STORAGE_API_GetGeneralSettingsEx(&settings);
    EPGE_DBG (("frontpanel_config : %d ", settings.frontpanel_config));
 
    APIGetSTBOperatingMode(&mode);
    EPGE_DBG (("STB OperatingMode : APIGetSTBOperatingMode %d ", mode));

    /* In the normal mode , set the luminosity to high and start monitoring for user activity */
    if (mode == NORMAL_MODE)
    {   
        EPGE_DBG (("LUMINOSITY_Control : Setting to HIGH in normal mode"));
        ApplyLuminosity(LuminosityForActiveMode());
        EPGE_DBG (("LUMINOSITY_Control : StartMonitoring"));
        StartMonitoring(MONITORING_TO_DECREASE_LUMINOSITY);
    }
    else if (mode == STANDBY_MODE)
    {
        /* If the stb is in standby, lower the luminosity */
        if (settings.frontpanel_config) //changed to !
        {
            EPGE_DBG (("LUMINOSITY_Control : Setting in standby mode (client cfg)- nvram set"));
            ApplyLuminosity(CLIENT_GetStandbyModeLuminosity());
        }
        else
        {
            EPGE_DBG (("LUMINOSITY_Control : Setting to OFF in standby - nvram not set"));
			LEDFrontPanel_DisplayBlank();
        } 
        StopMonitoring();
    }
}

STATUS ENGAPILuminosity_HandleKey(ULONG event)
{
    LUMINOSITY_LEVEL luminosity;
    OPERATING_MODES mode;
    STATUS status = ERROR;
    
    APIGetSTBOperatingMode(&mode);
    EPGE_DBG(("Luminosity_HandleKey in %d mode ",mode));
    /* Apply luminosty for keys in normal mode other than standby key. 
       Standby keys will be handled via standby handler */
    if (((event != EV_IR_KEY_STANDBY) && (event != EV_FP_KEY_STANDBY))
         && (mode == NORMAL_MODE))
    {
        status = APIGetLuminosityLevel(&luminosity);
        EPGE_DBG(("APIGetLuminosityLevel is %d ", luminosity));
        /* A key was pressed  when the user was inactive and led was low.
           So increase the luminosity as the inactive period is broken.
           If a key was pressed within the time period, do nothing - start the timer again*/
        if (luminosity == LuminosityForInactiveMode())
        {
            EPGE_DBG (("Luminosity_HandleKey : Setting to HIGH in normal mode"));
            ApplyLuminosity(LuminosityForActiveMode());
			status = StartMonitoring(MONITORING_TO_DECREASE_LUMINOSITY);
        }
        else if (luminosity == LuminosityForActiveMode())
        {
            EPGE_DBG (("Luminosity_HandleKey : StartMonitoring"));
            status = StartMonitoring(MONITORING_TO_DECREASE_LUMINOSITY);
        }
    
    }
     EPGE_DBG(("ENGAPILuminosity_HandleKey status is %d ", status));
    return status;
}

static STATUS StartMonitoring(MONITORING_MODE mode)
{
    STATUS status = OK;
    EPGE_DBG (("StartMonitoring - starting timer" ));
    status = StartTimer(CLIENT_GetUserInactiveTime());
    EPGE_DBG (("StartMonitoring - status %d", status ));    
    return status;
}

static STATUS StartTimer(ULONG seconds)
{
    STATUS status = ERROR;
    EPGE_DBG(("StartTimer"));
    
    f_timer.delay = seconds;
    f_timer.timer_proc = TimerUpCallBack;
    f_timer.userdata = NULL;

    status = TIMEUTIL_SetTimer(&f_timer);

    EPGE_DBG(("Timer Set for %d seconds Status %d ",seconds,status));    
    return status;
}
static STATUS TimerUpCallBack(TIMEUTIL_TIMER *timer)
{

    ULONG ticks = 0;
    ULONG seconds = 0;
    OPERATING_MODES mode;
    ULONG timeout = 0;
    ULONG luminosity = 0;
    STATUS status = OK;
	
    EPGE_DBG(("TimerUpCallBack - Timer has run for set duration!"));
    APIGetSTBOperatingMode(&mode);
    if (mode == NORMAL_MODE)
    {
        /* The time since a key was last pressed */
        APIGetTicksSinceLastKeyPress(&ticks);
        /* Time in seconds : 100 ticks = 1 sec */
        seconds = ticks / 100;
        
        EPGE_DBG(("APIGetTicksSinceLastKeyPress : seconds is %d ", seconds));

        /*If the last key was pressed after the timer started and before the duration, run the timer
          for the rest of the time */
        timeout = CLIENT_GetUserInactiveTime();
        if (seconds < timeout)
        {
            status = StartTimer(timeout - seconds);
        }
        else
        {
            luminosity = LuminosityForInactiveMode();
            ApplyLuminosity(luminosity);
            
        }
    }
     EPGE_DBG(("TimerUpCallBack status is %d ", status));
     return status;
}

static STATUS StopMonitoring(void)
{
    STATUS status = ERROR;
    EPGE_DBG (("StopMonitoring" ));
    
    if (TRUE == TIMEUTIL_IsTimerRunning(&f_timer))
    {
        status = StopTimer();
    }
    
    EPGE_DBG (("StopMonitoring status %d",status));
    return status;
}

static STATUS StopTimer(void)
{
    STATUS status = ERROR;
    status = TIMEUTIL_ClearTimer(&f_timer);
    EPGE_DBG(("Timer Stopped Status %d ",status));    
    return status;
}


static void ApplyLuminosity(LUMINOSITY_LEVEL luminosity)
{   
    if (LED_FRONT_PANEL == CLIENT_GetFrontPanelDisplayType())
    {
        APISetLuminosityLevel(luminosity);
    }
    else
    {
        EPGE_DBG(("FRONT PANEL is not Seven Segment Display Type"));
    }
}

static ULONG LuminosityForInactiveMode(void)
 {
    return CLIENT_GetInactiveModeLuminosity();
 }

static ULONG LuminosityForActiveMode(void)
 {
    return CLIENT_GetActiveModeLuminosity();
 }

 
