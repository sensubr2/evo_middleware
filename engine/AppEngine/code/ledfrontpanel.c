/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  ledfrontpanel.c                                     *
*  Author              :  Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module that enables STB to use 7-segment display    *
*                         functionality                                       *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <string.h>
#include <time.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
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
#include "transportstream.h"
#include "istorage.h"
#include "sevensegmentdisplay.h"
#include "dvbsim.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "stream.h"
#include "frontpanel.h"
#include "ledfrontpanel.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "leddisplaycontroller.h"
#include "clientdef.h"

/*For Logger*/
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_LEDFP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define HOUR_ZERO 0
#define HOUR_TWELVE 12

static LED_FRONT_PANEL_DEV_INFO f_led_dev_info = {0};
static fpDisplayTransitionListenerCallBk NotifyLEDTransitionStateHandler = NULL;

extern STATUS Convert_Unicode_to_DVBString(UBYTE *ascii, USHORT *unicode,
    USHORT len);

static STATUS TimerProcLedDisplay(_in_ TIMEUTIL_TIMER *timer);
static void DisplayCurrentTime(void);
static void ResetFrontPanelInfo(void);
static void SetTransitionTimer(LONG time_out);

static STATUS LEDFrontPanel_SetFrontPanelIndicator(_in_ UBYTE indicator_type,
    _in_ BOOLEAN on);
static STATUS LEDFrontPanel_SetAlignment(_in_ UBYTE alignment);
static STATUS LEDFrontPanel_DisplayCurrentTime(_in_ TIME_FORMAT format);
static STATUS LEDFrontPanel_DisplayAlphaNumericString(_in_ USHORT *display_char,
    _in_ USHORT length);
static STATUS LEDFrontPanel_SetFrontPanelTransitionState(_in_ LONG time_out,
    _in_ USHORT next_state);
static STATUS LEDFrontPanel_SetAlhaNumbericTimeoutString(
    _in_ USHORT *display_char, USHORT length);

/*********************External Functions exposed*****************************/

void ENGAPILedDisplayTransitionStateListenerHandler(
    _in_ fpDisplayTransitionListenerCallBk clbkFunc)
{
    NotifyLEDTransitionStateHandler = clbkFunc;
}

/* Initialise the vfd display function pointer */
STATUS LEDFrontPanel_Init(_out_ FRONT_PANEL_FP *led_fp)
{
    BOOLEAN led_alignment = FALSE;

    EPGE_ENTRY_DBG(("LEDFrontPanel_Init"));

    /* Initialise the led front panel function */
    led_fp->setFrontPanelIndicator = LEDFrontPanel_SetFrontPanelIndicator;
    led_fp->setAlignment = LEDFrontPanel_SetAlignment;
    led_fp->displayBlank = LEDFrontPanel_DisplayBlank;
    led_fp->displayCurrentTime = LEDFrontPanel_DisplayCurrentTime;
    led_fp->displayAlphaNumericString = LEDFrontPanel_DisplayAlphaNumericString;
    led_fp->setFrontPanelTransitionState =
        LEDFrontPanel_SetFrontPanelTransitionState;
    led_fp->setAlphaNumbericTimeoutString =
        LEDFrontPanel_SetAlhaNumbericTimeoutString;

    /* initialise the device information */
    f_led_dev_info.alignment = ALIGN_LEFT;
    f_led_dev_info.time_format = (UBYTE)CLIENT_GetFrontPanelTimeDisplayFormat();
    f_led_dev_info.str_len = 0;
    f_led_dev_info.cur_state = FP_STATE_INVALID;
    f_led_dev_info.next_state = FP_STATE_INVALID;

    led_alignment = CLIENT_GetSSDFrontPanelDisplayAlignment();
    SevenSegmentDisplay_Init(led_alignment);

    EPGE_EXIT_DBG(("LEDFrontPanel_Init"));
    return OK;
}

static STATUS LEDFrontPanel_SetFrontPanelIndicator(_in_ UBYTE indicator_type,
    _in_ BOOLEAN on)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("LEDFrontPanel_SetFrontPanelIndicator"));
    status = APISetFrontPanelIndicator(indicator_type, on);
    EPGE_EXIT_DBG(("LEDFrontPanel_SetFrontPanelIndicator"));

    return status;
}

static STATUS LEDFrontPanel_SetAlignment(_in_ UBYTE alignment)
{
    BOOLEAN led_alignment = FALSE;

    EPGE_ENTRY_DBG(("LEDFrontPanel_SetAlignment"));
    if (alignment == ALIGN_RIGHT)
        led_alignment = TRUE;

    SevenSegmentDisplay_Init(led_alignment);

    EPGE_EXIT_DBG(("LEDFrontPanel_SetAlignment"));
    return OK;
}

/* clear the led front panel */
STATUS LEDFrontPanel_DisplayBlank(void)
{
    EPGE_ENTRY_DBG(("LEDFrontPanel_DisplayBlank"));
    ResetFrontPanelInfo();
    SevenSegmentDisplay_ClearDisplay();
    f_led_dev_info.cur_state = FP_STATE_BLANK;

    EPGE_EXIT_DBG(("LEDFrontPanel_DisplayBlank"));
    return OK;
}

static STATUS LEDFrontPanel_DisplayCurrentTime(_in_ TIME_FORMAT format)
{
    EPGE_ENTRY_DBG(("LEDFrontPanel_DisplayCurrentTime"));
    ResetFrontPanelInfo();
    f_led_dev_info.time_format = format;
    DisplayCurrentTime();
    f_led_dev_info.cur_state = FP_STATE_CURRENT_TIME;

    EPGE_EXIT_DBG(("LEDFrontPanel_DisplayCurrentTime"));
    return OK;
}

static STATUS LEDFrontPanel_DisplayAlphaNumericString(_in_ USHORT *display_char,
    _in_ USHORT length)
{
    STATUS status = OK;
    UBYTE dvbString[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH] = {0};

    EPGE_ENTRY_DBG(("LEDFrontPanel_DisplayAlphaNumericString"));

    ResetFrontPanelInfo();
#ifndef FEATURE_OPEN_APP_SUPPORT
    status = Convert_Unicode_to_DVBString(dvbString, display_char, length);

    if (status == OK)
    {
        SevenSegmentDisplay_WriteToDisplay(&dvbString[1]);
    }
    else
    {
        EPGE_DBG(("LEDFrontPanel_DisplayAlphaNumericString Conversion Failed"));
    }
#else
    SevenSegmentDisplay_WriteToDisplay(display_char);
#endif

    f_led_dev_info.cur_state = FP_STATE_ALPHANUMERIC;

    EPGE_EXIT_DBG(("LEDFrontPanel_DisplayAlphaNumericString"));
    return status;
}

static STATUS LEDFrontPanel_SetFrontPanelTransitionState(_in_ LONG time_out,
    _in_ USHORT next_state)
{
    EPGE_ENTRY_DBG(("LEDFrontPanel_SetFrontPanelTransitionState"));
    f_led_dev_info.next_state   = next_state;
    SetTransitionTimer(time_out);

    EPGE_EXIT_DBG(("LEDFrontPanel_SetFrontPanelTransitionState"));
    return OK;
}

static STATUS LEDFrontPanel_SetAlhaNumbericTimeoutString(
    _in_ USHORT *display_char, _in_ USHORT str_len)
{
    EPGE_ENTRY_DBG(("LEDFrontPanel_SetAlhaNumbericTimeoutString"));
    str_len = ((str_len * sizeof(USHORT)) < SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE)
    ? str_len:(SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE/sizeof(USHORT));
    memcpy((void*)f_led_dev_info.next_string, (void*)display_char,
        (str_len*sizeof(USHORT)));
    f_led_dev_info.str_len = str_len;

    EPGE_EXIT_DBG(("LEDFrontPanel_SetAlhaNumbericTimeoutString"));
    return OK;
}

STATUS LEDFrontPanel_Handler(_in_ ULONG event,_in_ void *payload)
{
    EPGE_ENTRY_DBG(("LEDFrontPanel_Handler"));
    if (f_led_dev_info.cur_state == FP_STATE_CURRENT_TIME)
        DisplayCurrentTime();

    EPGE_EXIT_DBG(("LEDFrontPanel_Handler"));
    return STATUS_CONTINUE;
}

STATUS LEDFrontPanel_DisplayTimeOnBootup(void)
{
    BOOLEAN is_fp_display_time_on_bootup = FALSE;
    EPGE_ENTRY_DBG(("LEDFrontPanel_DisplayTimeOnBootup"));
    CLIENT_IsFPDisplayTimeOnBootUp(&is_fp_display_time_on_bootup);
    if (is_fp_display_time_on_bootup)
    {
        LEDFrontPanel_DisplayCurrentTime(f_led_dev_info.time_format);
    }

    EPGE_EXIT_DBG(("LEDFrontPanel_DisplayTimeOnBootup"));
    return OK;
}

/**********************************static API******************************************/
static void SetTransitionTimer(LONG time_out)
{
    /* Timout should be always Positive Number just for unwanted scenario condition check  */
    if (time_out >= 0)
    {
        f_led_dev_info.led_timer.delay = (ULONG)time_out;
        f_led_dev_info.led_timer.timer_proc = TimerProcLedDisplay;
        TIMEUTIL_SetTimer(&f_led_dev_info.led_timer);
    }
}

static STATUS TimerProcLedDisplay(_in_ TIMEUTIL_TIMER *timer)
{
    FRONT_PANEL_STATE previous_state = f_led_dev_info.cur_state;

    switch (f_led_dev_info.next_state)
    {
    case FP_STATE_CURRENT_TIME:
        LEDFrontPanel_DisplayCurrentTime(f_led_dev_info.time_format);
        break;

    case FP_STATE_ALPHANUMERIC:
        LEDFrontPanel_DisplayAlphaNumericString(f_led_dev_info.next_string,f_led_dev_info.str_len);
        break;

    case FP_STATE_BLANK:
        LEDFrontPanel_DisplayBlank( );
        break;

    default:
        break;
    }

    if (NotifyLEDTransitionStateHandler)
    {
        NotifyLEDTransitionStateHandler(previous_state,
            f_led_dev_info.cur_state);
    }

    return OK;
}

static void  DisplayCurrentTime(void)
{
    STATUS status = OK;
    ANSI_TIME nds_ansi_tm = {0};
    ULONG ansi_time = 0;
    UBYTE display_string[SEVEN_SEGMENT_MAX_DISPLAY_SIZE + 1]  = {0};

    /* get the current time and display it */
    status = ENGAPIAppBaseGetCurrentLocalTimeAsLong(&ansi_time);
    status |= ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time,&nds_ansi_tm);
    if (status == OK)
    {
        if (f_led_dev_info.time_format == HOURS_FORMAT_12)
        {
            if (nds_ansi_tm.tm_hour > HOUR_TWELVE)
            {
                nds_ansi_tm.tm_hour -= HOUR_TWELVE;
            }
            else if (nds_ansi_tm.tm_hour == HOUR_ZERO)
            {
                nds_ansi_tm.tm_hour = HOUR_TWELVE;
            }
        }
        /* Hours */
        display_string[0] = (nds_ansi_tm.tm_hour / 10) + '0';
        display_string[1] = (nds_ansi_tm.tm_hour % 10) + '0';
        display_string[2] = ':';

        /* minutes */
        display_string[3] = (nds_ansi_tm.tm_min / 10) + '0';
        display_string[4] = (nds_ansi_tm.tm_min % 10) + '0';
        display_string[5] = '\0';

        SevenSegmentDisplay_WriteToDisplay(display_string);
    }
}

static void ResetFrontPanelInfo(void)
{
    TIMEUTIL_ClearTimer(&f_led_dev_info.led_timer);
    f_led_dev_info.next_state = FP_STATE_INVALID;
    f_led_dev_info.str_len = 0;
}


