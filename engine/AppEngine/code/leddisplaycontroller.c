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
*  File Name           :  LedDisplayController.c                              *
*  Author              :  Tarun Sant                                          *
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
*                                                                             *
******************************************************************************/
#include <time.h>
#include <string.h>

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

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "sevensegmentdisplay.h"
#include "leddisplaycontroller.h"
#include "dvbsim.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "system.h"
#include "remotebook.h"
#include "stream.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

static LEDDISPLAY_STATE     f_display_state            = DISPLAYING_BLANK;
static USHORT               f_display_timeout          = 0;
static LEDDISPLAY_STATE     f_pending_transition       = DISPLAYING_CURRENT_TIME;
static TIMEUTIL_TIMER       f_led_channel_timer;
static UBYTE                f_alphanumeric_display_char[SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE + 1] = {0};

#if (defined _DEBUG  || defined WIN32)
         #define EPGE_DBG(params)  EPGE_LEDDISPLAY_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/* Internal function prototypes */

static void DisplayChannelNumber(_in_ USHORT pseudo_channel);
static STATUS TimerProcSevenSegDisplay(_in_ TIMEUTIL_TIMER *timer);
static void DisplayCurrentTime(void);
static void SetTransitionTimer(void);
static STATUS GetChannelNumber(LOCATOR *service_locator , USHORT *pseudo_ch );
/*********************External Functions exposed*****************************/

/* Initializing the seven Segment DisplayDispaly */
void
    ENGAPILedDisplayControllerInit(_in_ BOOLEAN alignment)
    {

        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerInit "));
        EPGE_DBG(("ENGAPILedDisplayControllerInit[_in_ alignment =%d ]",alignment));

        SevenSegmentDisplay_Init(alignment);
        f_display_state = DISPLAYING_BLANK;

        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerInit"));
    }

/* Display Alphanumeric on LED display screen */
void
    ENGAPILedDisplayControllerAlphaNumericString(_in_ UBYTE *display_char)
    {
        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerAlphaNumericString "));
        SevenSegmentDisplay_ClearDisplay();
        SevenSegmentDisplay_WriteToDisplay(display_char);
        EPGE_DBG(("ENGAPILedDisplayControllerAlphaNumericString [f_display_timeout =%d]",f_display_timeout));
        if(f_display_timeout > 0)
        {
            SetTransitionTimer();
        }

        f_display_state = DISPLAYING_ALPHANUMERIC_NUM;
        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerAlphaNumericString"));
    }

/* Display Current Time on LED display screen */
void
    ENGAPILedDisplayControllerDisplayTime(void)
    {
        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerDisplayTime "));
        DisplayCurrentTime();

        f_display_state = DISPLAYING_CURRENT_TIME;

        if(f_display_timeout > 0)
        {
            SetTransitionTimer();
        }
        else
        {
            EPGE_DBG(("ENGAPILedDisplayControllerAlphaNumericNumberDepricated [f_display_timeout = 0]"));
        }
        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerDisplayTime"));
    }

/* Display Current Channel number on LED display screen */
void
    ENGAPILedDisplayControllerDisplayChannelNumber(_in_ LOCATOR *service_locator)
    {

        STATUS      status          = ERROR;
        USHORT      pseudo_ch       = 0;

        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerDisplayChannelNumber "));

        if(service_locator!=NULL)
        {
            status=GetChannelNumber(service_locator,&pseudo_ch);

            if(status == OK)
            {
                ENGAPILedDisplayControllerDisplayPseudoChannel(pseudo_ch);
            }
            else
            {
                EPGE_DBG(("ENGAPILedDisplayControllerDisplayChannelNumber [GetChannelNumber  status = %d] ",status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPILedDisplayControllerDisplayChannelNumber [service_locator = NULL]"));
        }
        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerDisplayChannelNumber"));
    }



/* Display Current Channel number on LED display screen */
void
    ENGAPILedDisplayControllerDisplayPseudoChannel(_in_ USHORT pseudo_channel)
    {
        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerDisplayPseudoChannel "));
        DisplayChannelNumber(pseudo_channel);
        f_display_state = DISPLAYING_CHANNEL_NUM;

        if(CLIENT_IsLEDEPGControlEnabled() == FALSE)
        {
            f_display_timeout = CLIENT_GetLedDisplayTimeout();
            f_pending_transition = DISPLAYING_CURRENT_TIME;
        }
        else
        {
            EPGE_DBG(("ENGAPILedDisplayControllerDisplayPseudoChannel [CLIENT_IsLEDEPGControlEnabled = TRUE]"));
        }
        EPGE_DBG(("ENGAPILedDisplayControllerDisplayPseudoChannel [f_display_timeout = %d]",f_display_timeout));
        if(f_display_timeout > 0)
        {
            SetTransitionTimer();
        }
        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerDisplayPseudoChannel"));
    }


void
    ENGAPILedDisplayControllerDisplayBlank(void)
    {
        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerDisplayBlank "));
        SevenSegmentDisplay_ClearDisplay();
        f_display_state = DISPLAYING_BLANK;

        if(CLIENT_IsLEDEPGControlEnabled() == TRUE)
        {
            if(f_display_timeout > 0)
            {
                SetTransitionTimer();
            }
        }
        else
        {
            EPGE_DBG(("ENGAPILedDisplayControllerDisplayBlank [CLIENT_IsLEDEPGControlEnabled = FALSE]"));
        }
        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerDisplayBlank"));
    }

void
    ENGAPILedDisplayControllerSetAlphanumeric(_in_ UBYTE *display_char)
    {
        STATUS status =ERROR;
        USHORT str_length = 0;
        EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerSetAlphanumeric"));

        if(display_char != NULL)
        {
            status = APIStrLen(display_char,&str_length);
            EPGE_DBG((" ENGAPILedDisplayControllerSetAlphanumeric[APIStrLen] status = %d",status));

            status = APIStrnCpy(f_alphanumeric_display_char,display_char,str_length);
            EPGE_DBG((" ENGAPILedDisplayControllerSetAlphanumeric[APIStrnCpy] status = %d",status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPILedDisplayControllerSetAlphanumeric[_in_ display_char = NULL]"));
        }
        EPGE_EXIT_DBG(("ENGAPILedDisplayControllerSetAlphanumeric"));
    }

/* Reads the timout_time and pending_transition as set by the EPG */
void
    ENGAPILedDisplayControllerSetTransition(_in_ LONG time_out_time, _in_ USHORT next_transitoin)
    {
            EPGE_ENTRY_DBG((" ENGAPILedDisplayControllerSetTransition "));
            EPGE_DBG((" ENGAPILedDisplayControllerSetAlphanumeric[ _in_ time_out_time = %d next_transitoin =%d ]",time_out_time,next_transitoin));
            f_pending_transition = next_transitoin;
            f_display_timeout = time_out_time;

            TIMEUTIL_ClearTimer(&f_led_channel_timer);
            EPGE_EXIT_DBG(("ENGAPILedDisplayControllerSetTransition"));
    }

/****************Functions Internal To AppEngine ******************************/

/* Callbk function for the event EV_TICK_MINUTE */

STATUS
    LedDisplayController_Handler(_in_ ULONG event,_in_ void *payload)
    {
        EPGE_DBG((" LedDisplayController_Handler [_in_ f_display_state = %d ] ",f_display_state));
        if(f_display_state == DISPLAYING_CURRENT_TIME)
        {
            DisplayCurrentTime();
        }
        return OK;
    }

/********************* Static methods   ***********************/

static STATUS
    TimerProcSevenSegDisplay(_in_ TIMEUTIL_TIMER *timer)
    {
        USHORT pseudo_channel       =0;
        LOCATOR service_locator     = {0};
        STATUS status               =ERROR;

        EPGE_DBG(("TimerProcSevenSegDisplay[Handling pending transition]"));
        switch(f_pending_transition){

            case DISPLAYING_CURRENT_TIME:
                EPGE_DBG((" TimerProcSevenSegDisplay [ DISPLAYING_CURRENT_TIME ]"));
                DisplayCurrentTime();
                f_display_state = DISPLAYING_CURRENT_TIME;

                break;

            case DISPLAYING_CHANNEL_NUM:
                EPGE_DBG((" TimerProcSevenSegDisplay [ DISPLAYING_CHANNEL_NUM ]"));
                if(STREAMSTATE_GetCurrentDecoderServiceLocator(&service_locator) == XSTATUS_OK)
                {
                    status=GetChannelNumber(&service_locator,&pseudo_channel);
                    if(status == OK)
                    {
                        DisplayChannelNumber(pseudo_channel);
                        f_display_state = DISPLAYING_CHANNEL_NUM;
                    }
                    else
                    {
                        EPGE_DBG((" TimerProcSevenSegDisplay [GetChannelNumber status = %d] ",status));
                    }
                }
                else
                {
                    EPGE_DBG((" TimerProcSevenSegDisplay [STREAM_GetCurrentDecoderServiceLocator status = ERROR] "));
                }
                break;

            case DISPLAYING_ALPHANUMERIC_NUM:
                EPGE_DBG((" TimerProcSevenSegDisplay[DISPLAYING_ALPHANUMERIC_NUM]"));
                SevenSegmentDisplay_ClearDisplay();
                SevenSegmentDisplay_WriteToDisplay(f_alphanumeric_display_char);
                f_display_state = DISPLAYING_ALPHANUMERIC_NUM;

                break;

            case DISPLAYING_BLANK:
                EPGE_DBG((" TimerProcSevenSegDisplay [DISPLAYING_BLANK]"));
                SevenSegmentDisplay_ClearDisplay();
                f_display_state = DISPLAYING_BLANK;

                break;

            default:
                EPGE_DBG((" TimerProcSevenSegDisplay [No transition pending]"));
                break;
        }
        f_pending_transition = INVALID_TRANSITION_STATE;
        return OK;
    }


/* Display Current Time */
static void
    DisplayCurrentTime(void)
    {
        STATUS          status                      = OK;
        ANSI_TIME       nds_ansi_tm                 = {0};
        ULONG           ansi_time                   = 0;
        UBYTE           display_string[SEVEN_SEGMENT_MAX_DISPLAY_SIZE + 1]  = {0};

        /* get the current time and display it */
         status = ENGAPIAppBaseGetCurrentLocalTimeAsLong(&ansi_time);
         EPGE_DBG((" DisplayCurrentTime [ENGAPIAppBaseGetCurrentLocalTimeAsLong status = %d] ",status));
         status |= ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time,&nds_ansi_tm);
         if (status == OK)
         {
             /* Hours */
             display_string[0]   = (nds_ansi_tm.tm_hour / 10) + '0';
             display_string[1]   = (nds_ansi_tm.tm_hour % 10) + '0';
             display_string[2]   = ':';

             /* minutes */
             display_string[3]   = (nds_ansi_tm.tm_min / 10) + '0';
             display_string[4]   = (nds_ansi_tm.tm_min % 10) + '0';
             display_string[5]   = '\0';

             SevenSegmentDisplay_WriteToDisplay(display_string);
         }
         else
         {
            EPGE_DBG((" DisplayCurrentTime [ENGAPIAppBaseConvertAnsiTimeToAnsiTM status = %d] ",status));
         }
    }


static void
    DisplayChannelNumber(_in_ USHORT pseudo_channel)
    {
        UBYTE       display_string[SEVEN_SEGMENT_NUM_DIGITS + 1]   = {0};
        USHORT      max_channels    =   1; /* This is to calculate the max number of channel number can be displayed
                                           by using the number of digits as specified by max_channel_digit */
        USHORT      max_channel_digit   = 0;
        UBYTE       digit_count         =0;

        SevenSegmentDisplay_ClearDisplay();

        max_channel_digit = Client_MaxDigitInChannelNumber();

        EPGE_DBG((" DisplayCurrentTime [Client_MaxDigitInChannelNumber max_channel_digit = %d] ",max_channel_digit));

        for(digit_count = 0; digit_count < max_channel_digit;digit_count++)
        {
            max_channels = max_channels *10;
        }

        if(pseudo_channel < max_channels)
        {
            for(digit_count = 0;digit_count<max_channel_digit;digit_count++)
            {
                max_channels = max_channels/10;
                display_string[digit_count]= pseudo_channel/max_channels + '0';
                pseudo_channel = pseudo_channel - (display_string[digit_count] - '0')*max_channels;

            }
            if(digit_count <= SEVEN_SEGMENT_NUM_DIGITS )
            {
                for(;digit_count<=SEVEN_SEGMENT_NUM_DIGITS;digit_count++)
                {
                    display_string[digit_count] = '\0';
                }
            }
        }
        else
        {
            display_string[0] = (pseudo_channel/1000) + '0';
            pseudo_channel %= 1000;
            display_string[1] = (pseudo_channel / 100) + '0';
            display_string[2] = ((pseudo_channel / 10) % 10) + '0';
            display_string[3] = (pseudo_channel % 10) + '0';
            display_string[4] = '\0';
        }
        SevenSegmentDisplay_WriteToDisplay(display_string);
    }

static void
    SetTransitionTimer()
    {
        EPGE_DBG((" SetTransitionTimer [f_display_timeout = %d] ",f_display_timeout));

        f_led_channel_timer.delay       = (ULONG)f_display_timeout;
        f_led_channel_timer.timer_proc  = TimerProcSevenSegDisplay;
        TIMEUTIL_SetTimer(&f_led_channel_timer);
    }

static STATUS
    GetChannelNumber(LOCATOR *service_locator , USHORT *pseudo_ch )
    {
        DVB_SERVICE_INFO    service_info    = {0};
        STATUS              status          = ERROR;

        switch(service_locator->extra_info.cache_info.cache_type)
        {

            case LOCATOR_CACHE_TYPE_DVB_SI:
                status = ENGAPIDvbSimGetServiceInfo(service_locator, &service_info);
                EPGE_DBG((" GetChannelNumber [ENGAPIDvbSimGetServiceInfo status = %d] ",status));
                break;

            case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
            case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                status = ENGAPIOnSimGetServiceInfo(service_locator, &service_info);
                EPGE_DBG((" GetChannelNumber [ENGAPIOnSimGetServiceInfo status = %d] ",status));
                break;

            default:
                EPGE_DBG((" GetChannelNumber [ invalid service_locator->extra_info.cache_info.cache_type = %d] ",service_locator->extra_info.cache_info.cache_type));
                break;
        }

        if(status == OK)
        {
            *pseudo_ch = service_info.pseudo_ch;
            EPGE_DBG((" GetChannelNumber [service_info.pseudo_ch = %d] ",service_info.pseudo_ch));
        }

        return status;
    }

