/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Event Manager
*  Task/Module Name    :
*  File Name           :  appmgrevent.c
*  Author              :  SHIV KEDIA
*  Originated          :
*  Description         :  This module will handle all the events nofification from m/w.
*                         It also detects long and repeat key if requested from application.
*
******************************************************************************/
/* General includes */
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apievent.h"
#include "apigui.h"
#include "apixdbg.h"
#include "apiusrio.h"
#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
/* Intermodule includes */
#include "coredbg.h"
/* Interactive header includes */
#include "appmgrevent.h"
#include "applog.h"
#include "appmgr.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#ifdef FEATURE_MULTI_PROC_SYSTEM
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr_rpc.h"
#endif /* FEATURE_MULTI_PROC_SYSTEM */
#include "appmgr_mutex.h"

#include "memcfg.h"

#ifdef FEATURE_LUMINOSITY_CONTROL
#include "luminosity.h"
#endif
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
#include "string.h"
#include "type.h"
#include "apitype.h"
#include "api_ffs.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#endif
#endif

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_APPMGREVENT_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
typedef enum _ENHANCED_KEY_ATTR{
    ENKEY_ATTR_NONE,
    ENKEY_ATTR_TYPE,
    ENKEY_ATTR_LATENCY,
    ENKEY_ATTR_DURATION
} ENHANCED_KEY_ATTR;
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */
/* The type of jAVA Application */
typedef enum
{
    APP_NONE  = 0,
    APP_EPG   = 1,
    APP_ITV   = 2
} APP_TYPE;
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
/*Local macro used for Timer id*/
#define INVALID_TIMER_ID 0xFF

/* Timer used in enhanced key handling mode.[Long/Repeat key]*/
static ULONG f_enhance_key_timer = INVALID_TIMER_ID;

/* Used to find if legacy key event notification need to be given to IAPP or not
This value is retrieved from cleint.h. Also it holds the legacy repeat and latancy duration. */
static APPMGR_CB_IAPP_LEGACY_KEY_HANDLING_INFO f_legacy_iapp_key_handling_info = {0};
#endif

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
/* Static data structure used for press and hold key[FEATURE_LONG_REPEAT_KEY_SUPPORT].*/
static PRESS_AND_HOLD_KEY_DATA f_key_data = {0, FALSE,
                                             KEY_EVENT_TYPE_NONE, KEY_TIMER_TYPE_NONE,
                                             APPMGR_KEY_NONE, APPMGR_UNKNOWN_SRC};

/*static global table contains key config (Key Code, key type, key duration,
  key latency) for all enhanced keys defined in client header*/
static APPMGR_ENHANCE_KEY_CONFIG f_enhanced_keys_config[EPGE_MAX_ENHANCED_KEY_MAP_COUNT];

#endif

#if ((defined AVOID_DOWN_UP_NOTIFICATION_ON_LONG_PRESS) && ((defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)||(defined FEATURE_LONG_REPEAT_KEY_SUPPORT)))
/* This FD shall be enabled only if FEATURE_LONG_REPEAT_KEY_SUPPORT or FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR is enabled */
static USHORT f_long_notified = 0;
#endif

static const EVENTHDL *handler_list;
static const EVENTHDL *default_handler_list;
/*Application controllable Enhanced key handling*/
static BOOLEAN is_enhanced_key_enable = FALSE;

#ifdef FEATURE_SECURE_NVRAM_CLEAR
static BOOLEAN f_enable_secure_nvram_clear_key_listening = FALSE;
static UBYTE f_num_of_keys_for_secure_nvm_clear;
static ULONG *f_secure_nvram_clear_key_combination;
#endif
/*Queue - handles event notifications */
typedef struct _APPMGR_EVENT_QUEUE
{
    APPMGR_CB_SYSTEM_EVENT_INFO     event_array[MAX_ALLOWED_INTERNAL_QUEUE_SIZE] ;
    SHORT                   queue_rear  ;
    SHORT                   queue_front ;
} APPMGR_EVENT_QUEUE;

/*event to handler callback mapping structure*/
typedef struct _APPMGR_EVENT_LIST
{
    ULONG                   event;
    APPMGR_EVENT_HANDLER                  event_handler;
} APPMGR_EVENT_LIST;

static  APPMGR_EVENT_QUEUE      f_event_queue;  /* stores the events to handle */

static  APPMGR_EVENT_LIST           f_event_list [MAX_ALLOWED_INTERNAL_QUEUE_EVENTS] ; /*has event type and corresponding handler*/

#ifdef ENABLE_LP64_SUPPORT
STATUS APPMGRGetNumberOfFreeSlotsInEventQueue(ULONG *n_slots);
#endif

extern BOOLEAN ENGAPIClientIsKeyMappingRequired(void);
extern ULONG ENGAPIClientGetRemappedKey(ULONG key_event);
#ifdef FEATURE_SECURE_NVRAM_CLEAR
extern STATUS ENGAPIClientGetLEDInfoforSecureNVRAMClear(UBYTE *num_of_leds, UBYTE **led_info);
#endif /* FEATURE_SECURE_NVRAM_CLEAR */
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
/*Static press and hold key functions.*/
static STATUS StartEnhancedKeyTimer(_in_ ULONG time_out);
static STATUS StopEnhancedKeyTimer(void);
static STATUS ProcessEnhancedKeyOnTimerExpire(void);
static BOOLEAN FindPressAndHoldKeyIndex(_in_ ULONG event, _out_ ULONG *key_type);
static BOOLEAN IsEnhancedKey(_in_ ULONG event);
static STATUS PreProcessEnhancedKey(_in_ void *payload, _out_ BOOLEAN *notify_app);
static STATUS PostProcessEnhancedKey(_in_ ULONG event);
static void HandleHCIKeyEvent(_in_out_ ULONG *event, _in_ void **payload,
				_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
				_out_ BOOLEAN *notify_app);
static void ConvertHCIKeyPayloadToAppmgrPayload(_in_out_ ULONG *event,
			_in_out_ void **payload, _out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld);
#elif defined (FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
static STATUS CheckAndUpdateLongKey(_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld);
static void HandleAdvanceKeyEvent(_in_ ULONG * event,_in_ void **payload,
				_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
				_out_ BOOLEAN *notify_app);
static void HandleFirstKeyPress(_in_ ULONG key_type,
				_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
				_out_ BOOLEAN *notify_app);
static void HandleSubsequentKeyPress(_in_ ULONG key_type,
		        _in_ KEY_PAYLOAD_TYPE pl_type,
        		_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
		        _out_ BOOLEAN *notify_app);
static STATUS ConvertAdvanceKeyPayloadToAppmgrPayload(_in_out_ ULONG *event,
                _in_out_ void **payload, _out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld);
#else
static void HandleLegacyKeyEvent(_in_ ULONG event, _in_ void **payload,
				_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld);
#endif

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
static ULONG  MapEngineKeyTypeToApp(_in_ KEY_EVENT_TYPE key_type);
static KEY_EVENT_TYPE  MapAppKeyTypeToEngine(_in_ ULONG key_type);
static BOOLEAN IsKeyAlreadyPressed(_in_ ULONG button_pressed);
static USHORT GetIndexOfEnhancedKeyConfig(_in_ ULONG event, _out_ USHORT *key_index);
static STATUS GetEnhanceKeyAttribute(_in_ ULONG event, _in_ ENHANCED_KEY_ATTR attr_type,  _out_ ULONG* attr);
#endif

/*static internal queue implementation functions */
static void DeleteEventFromEventQueue(void);
static void  ProcessEventsFromQueue(void);
static STATUS AddEventToEventQueue(ULONG event, void *payload, USHORT payload_length);
#ifdef FEATURE_SECURE_NVRAM_CLEAR
static void ProcessKeysForSecureNVRAMClear(ULONG event);
#endif

#if ((defined AVOID_DOWN_UP_NOTIFICATION_ON_LONG_PRESS) && ((defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)||(defined FEATURE_LONG_REPEAT_KEY_SUPPORT)))
static STATUS PreProcessForLongNotification(void * payload, USHORT *notify_app);
#endif

/*****************************************************************************************/

STATUS APPMGREvent_InitEnhancedKeyConfigMap(void)
{
    STATUS status = ERROR;
#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
        /*load the static table from client to global structure*/
    status = APPMGRInvokeOperation(APPMGR_CB_GET_ENHANCED_KEY_CONFIG,
                                         (void *)f_enhanced_keys_config);
#endif /*FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT)
    status |= APPMGRInvokeOperation(APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO,
                                   (void *)&f_legacy_iapp_key_handling_info);
    APPMGR_DBG(("APPMGREvent_InitEnhancedKeyConfigMap [hold_time = %d, repeat_period = %d]", f_legacy_iapp_key_handling_info.hold_time, f_legacy_iapp_key_handling_info.repeat_period));
    APPMGR_DBG(("APPMGREvent_InitEnhancedKeyConfigMap [is enabled = %d, ] [is_release_key_req: %d] ", f_legacy_iapp_key_handling_info.is_enabled, f_legacy_iapp_key_handling_info.is_key_release_req));
#endif /*FEATURE_LONG_REPEAT_KEY_SUPPORT*/
    return status;
}

/*Get the attributes of enhanced key i.e. latency, delay time of repeat key and long keys */
/*Function returns ERROR only when output parameter config is NULL*/
STATUS APPMGREvent_GetEnhancedKeyConfig( _in_out_ APPMGR_ENHANCE_KEY_CONFIG* config)
{
    STATUS status = ERROR;
#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    USHORT key_index = 0;

    if ( NULL != config )
    {
        status = GetIndexOfEnhancedKeyConfig(config->key_code, &key_index);
        if (OK == status)
        {
            config->key_type = MapEngineKeyTypeToApp(f_enhanced_keys_config[key_index].key_type);
            config->key_duration = f_enhanced_keys_config[key_index].key_duration;
            config->key_latency = f_enhanced_keys_config[key_index].key_latency;
        }else{
            /*If requested key is not found in enhanced key table then return key type as KEY_EVENT_TYPE_NONE*/
            config->key_type = APPMGR_KEY_NONE;
        }
        status = OK;
    }
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)*/

    APPMGR_DBG(("APPMGREvent_GetEnhancedKeyConfig status = %d", status));

    return status;
}

/*To change the attributes of enhanced key ie. latency, delay time of repeat key and long keys */
STATUS APPMGREvent_SetEnhancedKeyConfig(_in_ APPMGR_ENHANCE_KEY_CONFIG* key_config)
{
    STATUS status = ERROR;
#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    USHORT key_index =0;

    if (NULL != key_config)
    {
        if ((FALSE == IsKeyAlreadyPressed(key_config->key_code)) && (OK == GetIndexOfEnhancedKeyConfig(key_config->key_code, &key_index)))
        {
            /*Change the attributes of keys as per requested */
            f_enhanced_keys_config[key_index].key_type = MapAppKeyTypeToEngine(key_config->key_type);
            f_enhanced_keys_config[key_index].key_latency = key_config->key_latency;
            f_enhanced_keys_config[key_index].key_duration = key_config->key_duration;
            status = OK;
        }
    }
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

    APPMGR_DBG(("APPMGREvent_SetEnhancedKeyConfig status = %d", status));

	return status;
}

/***********************************************************************/
/* Function: APPMGREnableEnhancedKeyHandling                            */
/*                                                                     */
/* Description:  Enable/Disable the Enhanced key handling.If Enhannced */
/* key handling is enable and FEATURE_LONG_REPEAT_KEY_SUPPORT is       */
/* supported then application will get KEY DOWNA and KEY UP            */
/* notification for each key press/release respectively.               */
/* if FEATURE_LONG_REPEAT_KEY_SUPPORT is supported but enhanced key    */
/* handling is disable, application will not get UP notification for   */
/* any key event.                                                      */
/*                                                                     */
/* Parameter:                                                          */
/*      BOOLEAN: enable                                                */
/* Returns:                                                            */
/*      STATUS                                                         */
/***********************************************************************/
STATUS APPMGREnableEnhancedKeyHandling(_in_ BOOLEAN enable)
{

    APPMGR_ENTRY_DBG((" APPMGREnableEnhancedKeyHandling"));
    APPMGR_DBG(("APPMGREnableEnhancedKeyHandling enable status = %d", enable));
    is_enhanced_key_enable = enable;
    APPMGR_EXIT_DBG((APPMGREnableEnhancedKeyHandling));
    return OK;
}

#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
/* Checking if long period has elapsed. If yes will notify EPG the key state
   as LONG */
static STATUS CheckAndUpdateLongKey(_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld)
{
    STATUS status = ERROR;
    ULONG long_count = 0;

    status = GetEnhanceKeyAttribute(appmgr_key_pld->key_code,
                            ENKEY_ATTR_DURATION, &long_count);

    APPMGR_DBG(("CheckAndUpdateLongKey long_count:[%ld], total_repeat:[%ld]",
            long_count,  appmgr_key_pld->total_repeat));

    if (status == OK)
    {
        if (long_count <= appmgr_key_pld->total_repeat)
        {
            appmgr_key_pld->state = APPMGR_KEY_LONG;
            f_key_data.long_notified_to_app = TRUE;
        }
    }
    else
    {   /* This scenario should never happen. If happens its problem
           with the client defnition of key map table */
        APPMGR_ERROR_DBG(("CheckAndUpdateLongKey long key duration not set"));
    }

    APPMGR_DBG(("CheckAndUpdateLongKey status:[%ld]", status));

    return status;
}

/* When ever a key is pressed first, the info is cached to generate
   the repeat key. Also this function need to check whether already
   the long key duration has expired or not for collapsed key event */
static void HandleFirstKeyPress(_in_ ULONG key_type,
				_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
				_out_ BOOLEAN *notify_app)
{
    APPMGR_DBG(("HandleFirstKeyPress first time press"));
    *notify_app = TRUE;
    f_key_data.key_code = appmgr_key_pld->key_code;
    f_key_data.key_event_type = key_type;

    if (key_type == KEY_EVENT_TYPE_LONG)
    {
        CheckAndUpdateLongKey(appmgr_key_pld);
    }
}

/* If the key is already pressed generate the repeat/long key according
   to the defines in key map table */
static void HandleSubsequentKeyPress(_in_ ULONG key_type,
      			_in_ KEY_PAYLOAD_TYPE pl_type,
       			_in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
	       		_out_ BOOLEAN *notify_app)
{
    /* Need to notify APP and no need to check for LONG key press if
        1. multiple press & release even if key is of type LONG.
        2. If key not long key. */
    if ((key_type != KEY_EVENT_TYPE_LONG) ||
        ((appmgr_key_pld->repeat_pending == 0 &&
        pl_type == KEY_PAYLOAD_TYPE_KEY_COLLAPSED)))
    {
        *notify_app = TRUE;
    }
    else
    {
        APPMGR_DBG(("HandleSubsequentKeyPress key already pressed "\
        "long_notified_to_app:[%ld]", f_key_data.long_notified_to_app));
        /* If long duration has not yet elapsed check for LONG */
        if (f_key_data.long_notified_to_app == FALSE)
        {
            CheckAndUpdateLongKey(appmgr_key_pld);

            APPMGR_DBG(("HandleSubsequentKeyPress key already pressed "\
            "state:[%ld]", appmgr_key_pld->state));

            /* if Key is in long key mode then notify lese donet notify APP */
            if (appmgr_key_pld->state == APPMGR_KEY_LONG)
            {
                *notify_app = TRUE;
            }
        }
    }

    APPMGR_DBG(("HandleSubsequentKeyPress key already pressed "\
        "is_released:[%ld], state:[%ld]", appmgr_key_pld->is_released,
        appmgr_key_pld->state));

    /* The priority of the event states is LONG > PRESSED > RELASED > REPEAT.
        Hence if LONG and release happens together LONG need to be notified */
    if (appmgr_key_pld->state != APPMGR_KEY_LONG)
    {
        if(appmgr_key_pld->is_released == TRUE)
        {
                appmgr_key_pld->state = APPMGR_KEY_UP;
        }
        else
        {
            /* is_repeat should be made false only if key pressed
            is notified atleast once to APP and release didnt happened.
            */
            appmgr_key_pld->state = APPMGR_KEY_REPEAT;
        }
    }
}

/* Copy the Collapsed key & uncollapsed key payload in to generic Engine
   structure APPMGR_KEY_PAYLOAD & modify the payload to point to
   APPMGR_KEY_PAYLOAD */
static STATUS ConvertAdvanceKeyPayloadToAppmgrPayload(_in_out_ ULONG *event,
			_in_out_ void **payload, _out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld)
{
    STATUS status = ERROR;
    KEY_QUALIFIER kq = {0};
    KEY_HANDLING_MODE handling_mode = KEY_HANDLING_MODE_NONE;
    PL_KEY_UNCOLLAPSED *uncollapsed_key_pl = NULL;
    KEY_PAYLOAD_TYPE pl_type = KEY_PAYLOAD_TYPE_NONE;

    handling_mode = APIGetCurrentKeyHandlingMode();
    pl_type = ((PL_KEY_ADVANCE*)*payload)->pl_type;
    APPMGR_DBG(("ConvertAdvanceKeyPayloadToAppmgrPayload new FD, handling_mode:[%ld], pl_type:[%ld]",
                handling_mode, pl_type));

    /* Ignore the collpased key events if the key handling mode is uncollapsed
       This can happen is the collapsed key evnts are buffered in the APP queue
       when the mode was changed */
    if ((pl_type == KEY_PAYLOAD_TYPE_KEY_COLLAPSED)
        && (KEY_HANDLING_MODE_COLLAPSED == handling_mode))
    {
        status = APIGetKeyInfoFromHandle(((PL_KEY_ADVANCE*)*payload)->key_info.pl_key_collapsed.kq_handle, &kq);

        if (status == OK)
        {
            appmgr_key_pld->key_code = kq.keycode;
            appmgr_key_pld->input_source = kq.keySource;
            appmgr_key_pld->repeat_pending = kq.keyRepeatPending;
            appmgr_key_pld->total_repeat = kq.keyTotalRepeat;
            appmgr_key_pld->pressed_count = kq.keyPressedCount;
            appmgr_key_pld->report_time = kq.keyReportTime;
            appmgr_key_pld->last_report_time = kq.keyLastReportTime;
            appmgr_key_pld->is_released = kq.isKeyReleased;
            appmgr_key_pld->state = APPMGR_KEY_NONE;
            *event = kq.keycode;
            *payload = (void*)appmgr_key_pld;
        }
    }
    /* All APP that handles collapsed key will be capable of handling
       uncollapsed key also. Hence no need to check for the current key
       handling mode */
    else if (pl_type == KEY_PAYLOAD_TYPE_KEY_UNCOLLAPSED)
    {
        uncollapsed_key_pl = (PL_KEY_UNCOLLAPSED*)&(((PL_KEY_ADVANCE*)*payload)->key_info.pl_key_uncollapsed);

        /* In uncollapsed mode key up need not be notified to APP as it
           should be same as legacy behaviour */
        if (uncollapsed_key_pl->key_state != KEY_UP)
        {
            appmgr_key_pld->key_code = uncollapsed_key_pl->key_event;
            appmgr_key_pld->input_source = uncollapsed_key_pl->input_source;
            appmgr_key_pld->total_repeat = uncollapsed_key_pl->no_of_repeats;
            appmgr_key_pld->last_report_time = uncollapsed_key_pl->time;
            appmgr_key_pld->state = uncollapsed_key_pl->key_state;
            *event = appmgr_key_pld->key_code;
            status = OK;
            *payload = (void*)appmgr_key_pld;
        }
        else
        {   /* Clearing the key cache as release has happened */
              APPMGREvent_ClearEnhanceKeyData();
        }
    }
    /* When advanced key feature is enabled FP group event payload is part
       of PL_KEY_ADVANCE. Hence making the payload to pointot actual
       PL_FP_KEY_MULTI structure */
    else if (pl_type == KEY_PAYLOAD_TYPE_KEY_FP_GROUP)
    {
        *payload = (void*)(&(((PL_KEY_ADVANCE*)*payload)->key_info.pl_key_fp_multi));

        APPMGR_DBG(("ConvertAdvanceKeyPayloadToAppmgrPayload FP KEy time:[%ld], num_keys:[%ld]",
            ((PL_FP_KEY_MULTI*)*payload)->time, ((PL_FP_KEY_MULTI*)*payload)->num_keys));

        status = OK;
    }

    APPMGR_DBG(("ConvertAdvanceKeyPayloadToAppmgrPayload key_code:[%ld] repeat_pending:[%ld], total_repeat:[%ld]",
            appmgr_key_pld->key_code, appmgr_key_pld->repeat_pending, appmgr_key_pld->total_repeat));
    APPMGR_DBG(("ConvertAdvanceKeyPayloadToAppmgrPayload pressed_count:[%ld] is_released:[%d]", \
                appmgr_key_pld->pressed_count, appmgr_key_pld->is_released));
    APPMGR_DBG(("ConvertAdvanceKeyPayloadToAppmgrPayload state:[%ld], *event :[%d]",
                appmgr_key_pld->state, *event ));

    return status;
}

static void HandleAdvanceKeyEvent(_in_ ULONG * event,_in_ void **payload,
    _in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld, _out_ BOOLEAN *notify_app)
{
    KEY_PAYLOAD_TYPE pl_type = KEY_PAYLOAD_TYPE_NONE;
    ULONG key_type = 0;
    STATUS status = ERROR;
    APP_TYPE app_type = APP_NONE;
    BOOLEAN is_enabled = FALSE;

    /* Setting notify to APP as false internaly if required to notify this
       will be updated */
    *notify_app = FALSE;
    pl_type = ((PL_KEY_ADVANCE*)*payload)->pl_type;

    APPMGR_DBG(("HandleAdvanceKeyEvent *event:[%ld], pl_type:[%ld]",
        *event, pl_type));

    /* check the event coming from core */
    if (ConvertAdvanceKeyPayloadToAppmgrPayload(event, payload, appmgr_key_pld) == OK)
    {
        if (((*event & EV_KEY_MASK ) == EV_KEY) && (*event != EV_FP_KEY_MULTI))
        {
            /* For the first notification received by Engine if key is
               already pressed and released. Key state should be PRESSED and
               is_releassed will be true. */
            appmgr_key_pld->state = APPMGR_KEY_DOWN;

            GetEnhanceKeyAttribute(appmgr_key_pld->key_code,
                                            ENKEY_ATTR_TYPE, &key_type);

            APPMGR_DBG(("HandleAdvanceKeyEvent key_type:[%ld]", key_type));

            if (IsKeyAlreadyPressed(appmgr_key_pld->key_code) == FALSE)
            {
                HandleFirstKeyPress(key_type, appmgr_key_pld, notify_app);
            }
            else
            {
                HandleSubsequentKeyPress(key_type, pl_type,
                                    appmgr_key_pld, notify_app);
            }

            /* if Key is in long key mode then trigger appengine handler. */
            if (appmgr_key_pld->state == APPMGR_KEY_LONG)
            {
                /* Before sending the key to application check whether any post processing need to be done */
                status = APPMGRInvokeOperation(APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS, (void *)appmgr_key_pld);
                if (OK != status)
                {
                    APPMGR_ERROR_DBG(("HandleAdvanceKeyEvent not successful status %d ", status));
                }
            }

            /* On enabling advance key feature, double key press issue observed on interactive applications as
             ITV applications treated key down and up for single key as two diff keys. To avoid this used the old
             legacy macro(CLIENT_IAPP_LEGACY_KEY_HANDLING_ENABLED) to disable the posting of two events to itv appln */
            if(appmgr_key_pld->is_released == TRUE)
            {
                APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, (void*)&app_type);
                CLIENT_IsIAppLegacyKeyHandlingEnabled(&(is_enabled));
                if ((app_type != APP_EPG) && (is_enabled == TRUE))
                {
                      *notify_app = FALSE;
                }
                else
                {
                    APPMGR_DBG(("HandleAdvanceKeyEvent notify app and"\
                                "clearing as release happened"));
                    *notify_app = TRUE;
                }

                APPMGREvent_ClearEnhanceKeyData();
            }
        }
        else if (*event == EV_FP_KEY_MULTI)
        {
            *notify_app = TRUE;
        }
    }
    else
    {
        APPMGR_DBG(("HandleAdvanceKeyEvent error"));
    }
}

#elif defined (FEATURE_LONG_REPEAT_KEY_SUPPORT)

/* Copy the payload type EV_KEY_HCI to generic Engine structure
   APPMGR_KEY_PAYLOAD & modify the payload to point to APPMGR_KEY_PAYLOAD */
static void ConvertHCIKeyPayloadToAppmgrPayload(_in_out_ ULONG *event,
			_in_out_ void **payload, _out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld)
{
    PL_KEY_HCI *pl_key_hci = NULL;

    pl_key_hci = (PL_KEY_HCI*)*payload;
    appmgr_key_pld->input_source = pl_key_hci->input_source;
    appmgr_key_pld->key_code= pl_key_hci->key_event;
    appmgr_key_pld->state = pl_key_hci->key_state;
    appmgr_key_pld->last_report_time = pl_key_hci->time;
    /*Change the EV_KEY_HCI to proper EV_KEY event like EV_IR_KEY_ONE.*/
    *event = appmgr_key_pld->key_code;
    *payload = (void*)appmgr_key_pld;

    APPMGR_DBG(("ConvertHCIKeyPayloadToAppmgrPayload key_code:[%ld] repeat_pending:[%ld], total_repeat:[%ld]",
            appmgr_key_pld->key_code, appmgr_key_pld->repeat_pending, appmgr_key_pld->total_repeat));
    APPMGR_DBG(("ConvertHCIKeyPayloadToAppmgrPayload pressed_count:[%ld] is_released:[%d]", \
                appmgr_key_pld->pressed_count, appmgr_key_pld->is_released));
    APPMGR_DBG(("ConvertHCIKeyPayloadToAppmgrPayload state:[%ld], *event :[%d]",
                appmgr_key_pld->state, *event ));
}

static void HandleHCIKeyEvent(_in_out_ ULONG *event, _in_ void **payload,
                _in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld,
                _out_ BOOLEAN *notify_app)
{
    APP_TYPE app_type = APP_NONE;

    ConvertHCIKeyPayloadToAppmgrPayload(event, payload, appmgr_key_pld);

    APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, (void*)&app_type);
    APPMGR_DBG(("HandleHCIKeyEvent app_type = %d", app_type));

    if ((is_enhanced_key_enable == TRUE && app_type == APP_EPG) ||
        (app_type != APP_EPG && f_legacy_iapp_key_handling_info.is_enabled == TRUE))
    {
        PreProcessEnhancedKey(appmgr_key_pld, notify_app);

        /* Post processing long repeat key i.e., repeat key timer for next
        key should start before sending key to EPG*/
        PostProcessEnhancedKey(appmgr_key_pld->key_code);

        if (f_legacy_iapp_key_handling_info.is_enabled == TRUE &&
            f_legacy_iapp_key_handling_info.is_key_release_req == FALSE &&
            app_type != APP_EPG && appmgr_key_pld->state== KEY_UP)
        {
            *notify_app = FALSE; 
        }
    }
    #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
    else if (is_enhanced_key_enable == TRUE && app_type == APP_ITV)
    {
        PreProcessEnhancedKey(appmgr_key_pld, notify_app);
    }
    #endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
    else
    {
        /* As application is not requested for enhanced key handling
       so don't notify UP key event. This is to keep the behaviour
       same as legacy for IAPP scenarios */
    if (appmgr_key_pld->state== KEY_UP)
        {
            *notify_app = FALSE;
        }
    }

    APPMGR_DBG(("HandleHCIKeyEvent *event:[%ld]", *event));
}
#else

/* Copy the EV_KEY payload in to generic Engine structure APPMGR_KEY_PAYLOAD
   & modify the payload to point to APPMGR_KEY_PAYLOAD */
static void HandleLegacyKeyEvent(_in_ ULONG event, _in_ void **payload,
                _in_out_ APPMGR_KEY_PAYLOAD *appmgr_key_pld)
{
    APP_TYPE app_type = APP_NONE;
    if(TRUE == ENGAPIClientIsKeyMappingRequired())
    {
		APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, (void*)&app_type);
    	if(app_type == APP_ITV)
    	{
			APPMGR_DBG(("ENGAPIClientGetRemappedKey -> key = %d, ", event));
    		event = ENGAPIClientGetRemappedKey(event);
			APPMGR_DBG(("remapped key = %d\n", event));
    	}
    }

    /* create dummy APPMGR_KEY_PAYLOAD payload.*/
    appmgr_key_pld->key_code = event;
    appmgr_key_pld->state = APPMGR_KEY_DOWN;
    appmgr_key_pld->last_report_time = ((PL_KEY*)(*payload))->time;
    appmgr_key_pld->input_source = APPMGR_UNKNOWN_SRC;
    *payload = appmgr_key_pld;

    APPMGR_DBG(("ConvertCoreKeyPayloadToEnginePayload key_code:[%ld]",
                           appmgr_key_pld->key_code));
    APPMGR_DBG(("ConvertCoreKeyPayloadToEnginePayload state:[%ld], *event :[%d]",
                           appmgr_key_pld->state, event ));
}
#endif
#ifdef FEATURE_SECURE_NVRAM_CLEAR
static void ProcessKeysForSecureNVRAMClear(ULONG event)
{
    static UBYTE key_index = 0;
    UBYTE num_of_leds = 0;
    UBYTE loop_count = 0;
    STATUS status = ERROR;
    UBYTE *led_info = NULL;
    if (key_index < f_num_of_keys_for_secure_nvm_clear)
    {
        if (event == f_secure_nvram_clear_key_combination[key_index])
        {
            ENGAPIAppStateCancelAlarmforNVMClear();
            ENGAPIAppStateSetAlarmforNVMClear();
            if (key_index == 0)
            {
                status = ENGAPIClientGetLEDInfoforSecureNVRAMClear(&num_of_leds, &led_info);
                if (OK == status)
                {
                    for (loop_count = 0; loop_count < num_of_leds; loop_count++)
                    {
                        APISetFrontPanelIndicator(*(led_info+ loop_count) , FALSE);
                    }
                }
            }
            key_index++;
            if (key_index == f_num_of_keys_for_secure_nvm_clear)
            {
                ENGAPIAppStateCancelAlarmforNVMClear();
                ENGAPISystemSecureNvramClear();
            }
        }
        else
        {
            f_enable_secure_nvram_clear_key_listening = FALSE;
        }
    }
}
void APPMGREnableSecureNVRAMKeyProcessing(_in_ UBYTE num_of_keys, _in_ ULONG *key_info)
{
    f_num_of_keys_for_secure_nvm_clear = num_of_keys;
    f_secure_nvram_clear_key_combination = (ULONG *)APIMalloc(num_of_keys * sizeof(ULONG));
    memset(f_secure_nvram_clear_key_combination, 0 , (num_of_keys * sizeof(ULONG)));
    memcpy(f_secure_nvram_clear_key_combination, key_info, (num_of_keys * sizeof(ULONG)));
    f_enable_secure_nvram_clear_key_listening = TRUE;
}
void APPMGRDisableSecureNVRAMKeyProcessing()
{
    APIFree(f_secure_nvram_clear_key_combination);
    f_enable_secure_nvram_clear_key_listening = FALSE;
}
#endif /* FEATURE_SECURE_NVRAM_CLEAR */

#if ((defined AVOID_DOWN_UP_NOTIFICATION_ON_LONG_PRESS) && ((defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)||(defined FEATURE_LONG_REPEAT_KEY_SUPPORT)))
/* With this implementation We are delaying the DOWN event for long configured keys
so that DOWN will be notified to APP when core notfies UP key for short key press.
And only LONG event on long key press.

As UP event is suppressed in both long and short key press case for long configured key with this FD,
keys used for clearing the NVRAM should not be part of the long configured keys
if the AVOID_DOWN_UP_NOTIFICATION_ON_LONG_PRESS FD is defined
*/
static STATUS PreProcessForLongNotification(void * payload, USHORT *notify_app)
{
    ULONG key_type = 0;
    APPMGR_KEY_PAYLOAD * appmgr_pl = payload;
    APP_TYPE app_type = APP_NONE;

    /*CSCvp45640 - Fix for posting orange key from voice app(companion device) */
    if ((TRUE == appmgr_pl->is_released) && (APPMGR_KEY_DOWN == appmgr_pl->state))
    {
        APPMGR_DBG(("PreProcessForLongNotification : Not a long key press key_code:[%ld]", appmgr_pl->key_code));
        return OK;
    }

    APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, (void*)&app_type);

    if (app_type == APP_EPG)
    {
        GetEnhanceKeyAttribute(appmgr_pl->key_code,
                                        ENKEY_ATTR_TYPE, &key_type);

        if (key_type == KEY_EVENT_TYPE_LONG)
        {
            APPMGR_DBG(("PreProcessForLongNotification :  state:[%ld]", appmgr_pl->key_code));

            if ((appmgr_pl->state == APPMGR_KEY_DOWN) || ((f_long_notified == TRUE) && (appmgr_pl->state == APPMGR_KEY_UP)))
            {
                /* Prevent First Down event notification to App */

                APPMGR_DBG(("PreProcessForLongNotification : Prevent First Down event nitification to App \n"));
                f_long_notified = 0;

                *notify_app = FALSE;
            }
            else if ((f_long_notified == FALSE) && (appmgr_pl->state == APPMGR_KEY_UP))
            {
                /* Simulate Down Event when actual UP event comes */
                APPMGR_DBG(("PreProcessForLongNotification : Simulate Down Event when actual UP event comes\n"));

                appmgr_pl->state = APPMGR_KEY_DOWN;
            }
            else if (appmgr_pl->state == APPMGR_KEY_LONG)
            {
                /* Notify Long event to Application */
                f_long_notified = TRUE;
            }
        }
    }
    return OK;
}
#endif

/** @brief Function decide event need to posted to default handler or application handler.
  * @parm [in]      [ULONG]event posted from application queue.
  * @param[in]      [void *]payload ,additional information about event.
  *
  * @return         STATUS
  * @ingroup        Application Manager
  */
#ifdef FEATURE_MULTI_PROC_SYSTEM
STATUS APPMGR_SendCoreEventToApplication(ULONG event, void *payload, USHORT payload_len)
#else
STATUS APPMGR_SendCoreEventToApplication(ULONG event, void *payload)
#endif
{
#ifdef FEATURE_MULTI_PROC_SYSTEM
    APPTAG tag = NULL;
#endif /* FEATURE_MULTI_PROC_SYSTEM */
    const EVENTHDL *h;
    BOOLEAN found_handler = FALSE;
    STATUS status = STATUS_NOT_HANDLED; /* default response if no event handler is found */
    APPMGR_KEY_PAYLOAD appmgr_key_pld = {0};
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
    APP_TYPE app_type = APP_NONE;
    #endif
    ULONG actual_event = 0;
    BOOLEAN notify_app = TRUE;
#elif defined (FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    BOOLEAN notify_app = TRUE;
#endif

    /* CQ1937687 - Process the events posted in the internal queue first.
      NOTE : This should always be the first operation in this function */
    /*excutes the application event notifications which are posted to internal queue*/
    ProcessEventsFromQueue();

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    if (event == EV_KEY_HCI)
    {
        actual_event = event;
        HandleHCIKeyEvent(&event, &payload,
                            &appmgr_key_pld, &notify_app);
    }
#elif defined (FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    if ((event & EV_KEY_MASK ) == EV_KEY)
    {
        HandleAdvanceKeyEvent(&event, &payload,
                            &appmgr_key_pld, &notify_app);
    }
#else
    if (((event & EV_KEY_MASK ) == EV_KEY) && (event != EV_FP_KEY_MULTI))
    {
        HandleLegacyKeyEvent(event, &payload, &appmgr_key_pld);
        event = appmgr_key_pld.key_code;
    }
#endif

#if ((defined AVOID_DOWN_UP_NOTIFICATION_ON_LONG_PRESS) && ((defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)||(defined FEATURE_LONG_REPEAT_KEY_SUPPORT)))
    if (((event & EV_KEY_MASK ) == EV_KEY))
    {
         PreProcessForLongNotification(payload, &notify_app);
    }
#endif

#ifdef FEATURE_SECURE_NVRAM_CLEAR
    if ((f_enable_secure_nvram_clear_key_listening == TRUE) && (event & EV_KEY_MASK ) == EV_KEY)
    {
#ifdef FEATURE_USB_CAM   /*For TATAPLAY IVY box, KEY_UP is not getting processed due to task issue*/
        if(appmgr_key_pld.state == KEY_DOWN)
#else
        if(appmgr_key_pld.state == KEY_UP)
#endif 
		{
            ProcessKeysForSecureNVRAMClear(event);
        }
    }
#endif /* FEATURE_SECURE_NVRAM_CLEAR */

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
    if (notify_app == FALSE)
    {
        return OK;
    }
#endif

#ifdef FEATURE_LUMINOSITY_CONTROL
    if ((event & EV_KEY_MASK) == EV_KEY)
    {
        ENGAPILuminosity_HandleKey(event);
    }
#endif

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
    if((event & EV_KEY_MASK) == EV_KEY)
    {
        APPMGR_DBG(("APPMGR_SendCoreEventToApplication-->Its a KEY..!!\n"));
        ApplicationInfo * appInfo = NULL;
        UBYTE *extraInfo = NULL;
        APPMGR_GetHotKeyApplication(event, &appInfo, &extraInfo);
        if(appInfo)
        {
            printAppInfo(appInfo);
            APPMGR_APPDB_ShowApplication(appInfo, extraInfo);
            AppInfo_Destroy(appInfo);
            found_handler = TRUE;/*No need to fall back to default handler..!*/
        }
        else
        {
            APPMGR_DBG(("APPMGR_SendCoreEventToApplication-> No HotKey application Found..!\n"));
        }
    }
#endif
#endif
#ifdef FEATURE_MULTI_PROC_SYSTEM
    tag = AppMgrGetExternalEngineTAG();
    if(tag != NULL)
    {
        IPCUtil_Message msg = {0};
        USHORT msg_len = 0;
        USHORT out_len = 0;
        UBYTE *args = NULL;

        msg_len += sizeof(ULONG);/*for event id*/
        msg_len += sizeof(USHORT);/*for payload_len*/
        msg_len += payload_len;/*for payload buffer*/

        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_EVENT;

        IPCUtil_SerializeUint32(&msg, event);
        IPCUtil_SerializeUint16(&msg, payload_len);
        if(payload_len != 0)
        {
            IPCUtil_SerializeData(&msg, payload, payload_len);
        }

        status = APISendMsgToClient(tag, &msg, IPC_MSG_TYPE_SYNC);
        IPCUtil_FreeMessage(&msg);

        /* On enabling Overlay feature along with multiprocess, the keys configured for application
         * should not be consumed further by EPG
         */
        if( (status == OK) && (AppMgrIsOverlay() == TRUE))
        {
            if(!((event & EV_KEY_MASK ) == EV_KEY))
            {
                APPMGR_CB_SYSTEM_EVENT_INFO data = {0};
                data.event = event;
                data.payload = payload;
                APPMGRInvokeOperation(APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO, (void *) &data);
            }
            found_handler = TRUE;
        }
        else if( (status == OK) && (AppMgrIsOverlay() == FALSE) )
        {
            found_handler = TRUE;
        }
    }

#endif /* FEATURE_MULTI_PROC_SYSTEM */
    if ((handler_list) && (!found_handler))
    {
        h = handler_list;
        while (h->Handler)
        {
            if ((event & h->event_mask) == h->event)  /* found handler */
            {
                /* Used for event profiling */
                EVENT_TRACE_SET_IN_TIME(app_event_profile, event);

                found_handler = TRUE;
                status = (*h->Handler)(event, payload);
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#ifndef WIN32
                    if (status != OK)
                    {
                        APPMGR_ERROR_DBG(("App Manager ERROR : iAPP is supposed to consume all the events that occur - marking event as consumed since no handler found"));
                    }
                    status = OK; /* Marking event as consumed since no handler found*/
                    break;
#endif
#endif
                /* Used for event profiling */
                EVENT_TRACE_SET_OUT_TIME(app_event_profile);
                if (status == STATUS_DEFER_DEFAULT)
                {
                    found_handler = FALSE;
                    break;
                }
                else if (status == STATUS_CONTINUE)
                {
                    h++;
                    /* continue in loop */
                }
                else
                {
                    break; /* from while loop */
                }
            }
            else
            {
                h++; /* try next handler */
            }
        }
    }
#if defined(ENABLE_CMAF_LOGS)
    if ((event == EV_KEY_HCI) || ((event & EV_KEY_MASK) == EV_KEY) )
    {
        syslog(LOG_INFO, "appmgrevent handler_list returns status 0x:%X found_handler:%d event 0x:%X ",status, found_handler,event);
    }
#endif


    if ((default_handler_list) && (!found_handler))
    {
        h = default_handler_list;
        while (h->Handler)
        {
            if ((event & h->event_mask) == h->event)  /* found handler */
            {
                /* Used for event profiling */
                EVENT_TRACE_SET_IN_TIME(app_event_profile, event);

                found_handler = TRUE;
                status = (*h->Handler)(event, payload);
                /* defer to default is ignored as already in default */

                /* Used for event profiling */
                EVENT_TRACE_SET_OUT_TIME(app_event_profile);

                if (status == STATUS_CONTINUE)
                {
                    h++;
                    /* continue in loop */
                }
                else
                {
                    break; /* from while loop */
                }
            }
            else
            {
                h++; /* try next handler */
            }
        }
    }
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    if (actual_event == EV_KEY_HCI)
    {
        #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
         APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, (void*)&app_type);
        if (is_enhanced_key_enable == TRUE && app_type == APP_ITV)
        {
             PostProcessEnhancedKey(event);
        }
        #endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
    }
#endif

#if defined(ENABLE_CMAF_LOGS)
        if ((event == EV_KEY_HCI) || ((event & EV_KEY_MASK) == EV_KEY) )
        {
            syslog(LOG_INFO, "appmgrevent default_handler_list returns status 0x:%X found_handler:%d event 0x:%X ",status, found_handler,event);
        }
#endif

    return (status);
}

STATUS APPMGRGetNumberOfFreeSlotsInEventQueue(ULONG *n_slots)
{
	*n_slots = (MAX_ALLOWED_INTERNAL_QUEUE_SIZE - 1 - f_event_queue.queue_rear);
	return OK;
}

/*This funtion will register the event to notify from the App Mgr Internal Queu*/
STATUS APPMGRRegisterForEventNotify(ULONG event, APPMGR_EVENT_HANDLER event_handler)
{
    static  BOOLEAN is_memory_initialized = FALSE;
    STATUS          ret = OK;
    UBYTE       event_list_index = 0 ;
    APPMGR_ENTRY_DBG((" APPMGRRegisterForEventNotify "));

    if (!is_memory_initialized)
    {
        is_memory_initialized = TRUE;
        memset( &f_event_queue, 0, sizeof(APPMGR_EVENT_QUEUE));
    }

    if (event_handler == NULL || event > APPMGR_EV_APPLICATION_END_EVENT_RANGE || event < APPMGR_EV_APPLICATION_START_EVENT_RANGE)
    {
        ret = ILLEGAL_PARAMETER;
    }
    else
    {
        for (event_list_index = 0 ; event_list_index < MAX_ALLOWED_INTERNAL_QUEUE_EVENTS; event_list_index ++ )
        {
            /*If the event is zero then it represents empty slot,you can fill it with event*/
            if (f_event_list[event_list_index].event == 0 )
            {
                APPMGR_DBG(("APPMGRRegisterForEventNotify -> event = %d event_handler = %s", event, event_handler));
                f_event_list[event_list_index].event_handler = event_handler;
                f_event_list[event_list_index].event  = event;
                break;
            }
            else if (event_list_index == MAX_ALLOWED_INTERNAL_QUEUE_EVENTS - 1)
            {
                ret = ERROR;
                APPMGR_ERROR_DBG((" APPMGRRegisterForEventNotify -- No Slot to register event"));
            }
        }
    }
    APPMGR_EXIT_DBG(("APPMGRRegisterForEventNotify"));
    return ret;
}

/*This funtion will register the event to notify from the App Mgr Internal Queu*/
STATUS APPMGRUnRegisterEventNotify(APPMGR_EVENT_HANDLER event_handler)
{
    STATUS          ret = OK;
    UBYTE       event_list_index = 0 ;
    APPMGR_ENTRY_DBG((" APPMGRUnRegisterEventNotify "));

    if (event_handler == NULL)
    {
        ret = ILLEGAL_PARAMETER;
    }
    else
    {
        for (event_list_index = 0 ; event_list_index < MAX_ALLOWED_INTERNAL_QUEUE_EVENTS; event_list_index ++ )
        {
            if (f_event_list[event_list_index].event  != 0 && f_event_list[event_list_index].event_handler == event_handler)
            {
                APPMGR_DBG(("APPMGRUnRegisterEventNotify -> event = %d event_handler = %s", f_event_list[event_list_index].event, f_event_list[event_list_index].event_handler ));
                f_event_list[event_list_index].event_handler  = NULL;
                f_event_list[event_list_index].event  = 0;
            }
        }
    }
    APPMGR_EXIT_DBG(("APPMGRRegisterForEventNotify"));
    return ret;
}

/*This funtion will post an event to Application Manager internal Queue.  */
STATUS APPMGRPostSelfEvent(ULONG event, void *payload, USHORT payload_length)
{
    STATUS status = ERROR;
    UBYTE  event_list_index  = 0 ;

    APPMGR_ENTRY_DBG(("APPMGRPostSelfEvent"));
    if (payload  != NULL)
    {
        for (event_list_index = 0 ; event_list_index < MAX_ALLOWED_INTERNAL_QUEUE_EVENTS ; event_list_index ++)
        {
            if (f_event_list[event_list_index].event == event)
            {
                status = AddEventToEventQueue(event, payload, payload_length);
                break;
            }
        }
    }
    APPMGR_EXIT_DBG(("APPMGRPostSelfEvent"));

    return status;
}

STATUS APPMGR_SetHandlerList(const EVENTHDL *h)
{
    handler_list = h;
    return (APISetHandlerList(handler_list));
 }

STATUS APPMGR_SetDefaultHandlerList(const EVENTHDL *h)
{
    default_handler_list = h;
    return (APISetDefaultHandlerList(default_handler_list));
}

STATUS APPMGR_InitHandlerList(const EVENTHDL *initial_handler)
{
    handler_list = initial_handler;
    return (InitHandlerList(handler_list));
}

/* This function Registers the Alarm client */
STATUS APPMGRRegisterForAlarmEvent(UBYTE client_id, APPMGR_ALARM_EVENT_HANDLER event_handler,ULONG *client_handle)
{
    STATUS          ret = OK;
    APPMGR_ALARM_CLIENT alarm_client = {0,NULL,NULL,0};

    APPMGR_ENTRY_DBG((" APPMGRRegisterForAlarmEvent "));

    if (event_handler == NULL || client_handle == NULL)
    {
        ret = ILLEGAL_PARAMETER;
    }
    else
    {
        alarm_client.client_id = client_id;
        alarm_client.handler = event_handler;
		alarm_client.client_handle = client_handle;

        /* Call for app manager hook */
        ret = APPMGRInvokeOperation(APPMGR_CB_REGISTER_ALARM_CLIENT, (void* )&alarm_client);
    }
    APPMGR_EXIT_DBG(("APPMGRRegisterForAlarmEvent"));
    return ret;
}

/* This function UnRegisters the Alarm client */
STATUS APPMGRUnRegisterForAlarmEvent(ULONG client_handle)
{
    STATUS          ret = OK;
    APPMGR_ALARM_CLIENT alarm_client = {0,NULL,NULL,0};

    APPMGR_ENTRY_DBG((" APPMGRRegisterForAlarmEvent "));

    alarm_client.client_handle = &client_handle;
    alarm_client.handler = NULL;

    /* Call for app manager hook */
    ret = APPMGRInvokeOperation(APPMGR_CB_REGISTER_ALARM_CLIENT, (void* )&alarm_client);

    APPMGR_EXIT_DBG(("APPMGRRegisterForAlarmEvent"));
    return ret;
}


/* APPMGRSetAlarmCall: Sets the alram for multiple clients
*/
STATUS APPMGRSetAlarmCall(ULONG client_handle, ULONG duration)
{
    STATUS          ret = OK;
    APPMGR_ALARM_CLIENT alarm_client = {0,NULL,NULL,0};
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGRSetAlarmCall "));

	alarm_client.client_handle = &client_handle;
    alarm_client.duration = duration;

    /* Call for app manager hook */
    ret = APPMGRInvokeOperation(APPMGR_CB_SET_ALARM_CALL, (void* )&alarm_client);

    APPMGR_EXIT_DBG(("APPMGRSetAlarmCall"));
	UNLOCK_APPMGR_MUTEX;
    return ret;
}

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT

/** @brief Decide whether a key has been pressed long enough to be treated
  *                 as Long or repeat key.
  * @param[in]      [void *]payload ,additional information about the key press like
  *                                 the state of the key and when it was pressed
  *
  * @return         STATUS
  * @retval         STATUS_CONTINUE ,non press and hold key
  * @retval         OK , press and hold key
  * @ingroup        Application Manager
  *
  * Each time when a key is pressed and  if the pressed key is a press and hold key then
  * the state of the key is checked if the state is KEY_NOTIFY_UP and no action has been taken yet
  * then single key press if fired. if the state is KEY_NOTIFY_REPEAT
  * then press and hold key is fired.
  */
static STATUS PreProcessEnhancedKey(_in_ void *payload, _out_ BOOLEAN *notify_app)
{
    STATUS status = OK;
    APPMGR_KEY_PAYLOAD *appmgr_key_pl = (APPMGR_KEY_PAYLOAD*)payload;

    APPMGR_ENTRY_DBG(("PreProcessEnhancedKey"));

    APPMGR_DBG((" PreProcessEnhancedKey button_state= %u botton_pressed = 0x%x input_source= %u",
        appmgr_key_pl->state, appmgr_key_pl->key_code, appmgr_key_pl->input_source));

    /* Check if key already in hold state OR key reqested for long or repeat key
       detection */
    if (IsKeyAlreadyPressed(appmgr_key_pl->key_code) || IsEnhancedKey(appmgr_key_pl->key_code))
    {
        APPMGR_DBG(("KEY is requested for f_key_data.key_event_type = %u",
            f_key_data.key_event_type));
        f_key_data.key_source = appmgr_key_pl->input_source;

        switch (appmgr_key_pl->state)
        {
        case KEY_DOWN:
            if (f_key_data.key_event_type == KEY_EVENT_TYPE_LONG ||
                f_key_data.key_event_type == KEY_EVENT_TYPE_REPEAT)
            {
                f_key_data.key_state         = APPMGR_KEY_DOWN;
                f_key_data.process_further   = TRUE;
            }
            else
            {
                APPMGR_ERROR_DBG(("Unknown key_type"));
                status = ERROR;
            }
            break;
        case KEY_UP:
            StopEnhancedKeyTimer();
            APPMGREvent_ClearEnhanceKeyData();
            break;

            /*below both two states will be notified by apptask using self event posting.
            IsKeyAlreadyPressed() == TRUE*/
        case APPMGR_KEY_REPEAT:
            /*set the machine for next repeat key detection*/
            if (f_key_data.key_state != APPMGR_KEY_NONE)
            {
                f_key_data.key_state         = APPMGR_KEY_REPEAT;
                f_key_data.process_further   = TRUE;
            }
            else
            {
                  APPMGREvent_ClearEnhanceKeyData();
                  /*don't notify KEY_REPEAT to EPG if KEY_UP is already received*/
                  APPMGR_ERROR_DBG(("Don't notify Key Repeat to EPG"));
                  *notify_app = FALSE;
            }
            break;

        case APPMGR_KEY_LONG:
            /*Long key reported . don't do any thing jsut wait for UP notification*/
            f_key_data.key_event_type    = KEY_EVENT_TYPE_NONE;
            f_key_data.process_further   = FALSE;
            f_key_data.key_state         = APPMGR_KEY_NONE;
            break;

        default:
            APPMGR_ERROR_DBG(("Unknown button_state"));
            status = ERROR;
            break;
        }
    }
    else
    {
        status = STATUS_CONTINUE;
    }
    APPMGR_DBG(("PreProcessEnhancedKey status = %d", status));
    APPMGR_EXIT_DBG(("PreProcessEnhancedKey"));
    return status;
}

/* Take the action after notifying the key event to application */
static STATUS PostProcessEnhancedKey(_in_ ULONG event)
{
    STATUS status = ERROR;
    APPMGR_CB_KEY_DURATION_INFO data = {KEY_DURATION_NONE,0};
    APPMGR_ENTRY_DBG(("PostProcessEnhancedKey"));

    if ((f_key_data.key_code == event) && f_key_data.process_further)
    {
        APPMGR_DBG(("PostProcessEnhancedKeyevent = 0x%x", event));
        switch (f_key_data.key_event_type)
        {
        case KEY_EVENT_TYPE_LONG:
            if (f_key_data.key_state == APPMGR_KEY_DOWN)
            {
                f_key_data.timer_type = KEY_TIMER_TYPE_LONG;
                status = GetEnhanceKeyAttribute(event, ENKEY_ATTR_DURATION, &data.key_duration);
                status = StartEnhancedKeyTimer(data.key_duration);
            }
            break;
        case KEY_EVENT_TYPE_REPEAT:
            if (f_key_data.key_state == APPMGR_KEY_DOWN)
            {
                f_key_data.timer_type = KEY_TIMER_TYPE_REPEAT;
                /*This means key is requested for repeat key notification.
                and it is key down so wait till repeat key latency duration
                to trigger the first repeat notification.*/
                GetEnhanceKeyAttribute(event, ENKEY_ATTR_LATENCY, &data.key_duration);
                status = StartEnhancedKeyTimer(data.key_duration);
            }
            else if (f_key_data.key_state == APPMGR_KEY_REPEAT)
            {
                f_key_data.timer_type = KEY_TIMER_TYPE_REPEAT;
                /*This means key is repeat key and it is after First key repeat notification*/
                /* trigger repeat key notification after every repeat key duration.*/
                status = GetEnhanceKeyAttribute(event, ENKEY_ATTR_DURATION, &data.key_duration);
                status = StartEnhancedKeyTimer(data.key_duration);
            }
            break;
        default:
            APPMGR_ERROR_DBG(("Unknown f_key_data.reason"));
            status = ERROR;
            break;
        }
    }
    else
    {
        status = STATUS_CONTINUE;
    }
    APPMGR_EXIT_DBG(("PostProcessEnhancedKey"));
    return status;
}

/** @brief      Determine whether the passed key is configured as LONG/REPEAT key.
  * @param[in]  [ULONG]event ,the key pressed by user
  * @return     BOOLEAN
  * @retval     TRUE , if the key is configured
  * @retval     FALSE
  *
  */
static BOOLEAN IsEnhancedKey(_in_ ULONG event)
{
    BOOLEAN ret = FALSE;
    ULONG key_type = KEY_EVENT_TYPE_NONE;

    if (TRUE == FindPressAndHoldKeyIndex(event, &key_type))
    {
        f_key_data.key_code = event;
        f_key_data.key_event_type = key_type;
        ret = TRUE;
    }
    APPMGR_DBG(("IsEnhancedKey ret=%d", ret));
    return ret;
}

/** @brief      Finds the index of the keycode in the key tabe configuration.
  * @param[in]  [ULONG]keycode ,the key user has pressed
  * @param[in]  [ENHANCED_KEY_INFO]key info from static configuration.
  * @return     USHORT, index within static key table.
  */
static BOOLEAN FindPressAndHoldKeyIndex(_in_ ULONG event, _out_ ULONG *key_type)
{
    BOOLEAN found = FALSE;

    if (OK == GetEnhanceKeyAttribute(event, ENKEY_ATTR_TYPE, key_type ))
    {
        found = TRUE;
    }
    APPMGR_DBG(("FindPressAndHoldKeyIndex Key_code = %d found = %d key_type = %d", event, found, *key_type));

   return found;
}

#endif /* #ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT */

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
static BOOLEAN IsKeyAlreadyPressed(_in_ ULONG button_pressed)
{
    BOOLEAN is_key_hold = FALSE;

    if (f_key_data.key_code == button_pressed)
    {
        is_key_hold = TRUE;
    }
    APPMGR_DBG(("IsKeyAlreadyPressed is_key_hold = %d", is_key_hold));
    return is_key_hold;
}
#endif /* #if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)) */

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
/* Notification for Long and repeat key timer */
static STATUS ProcessEnhancedKeyOnTimerExpire(void)
{
    STATUS status = ERROR;
    PL_KEY_HCI pl_key_hci;
    PL_KEY_HCI *payload = NULL;
    APPMGR_KEY_PAYLOAD appmgr_key_pld = {0};
    ULONG event = 0;

    APPMGR_DBG((" ProcessEnhancedKeyOnTimerExpire f_key_data.timer_type = %d "
        "f_enhance_key_timer= %u", f_key_data.timer_type, f_enhance_key_timer));
    switch (f_key_data.timer_type)
    {
    case KEY_TIMER_TYPE_LONG:
        pl_key_hci.key_state= APPMGR_KEY_LONG;
        status = OK;
        break;

    case KEY_TIMER_TYPE_REPEAT:
        pl_key_hci.key_state = APPMGR_KEY_REPEAT;
        status = OK;
        break;

    default:
        APPMGR_ERROR_DBG(("Unknown Enhanced key Timer Type"));
        break;
    }

    if (status == OK)
    {
        f_enhance_key_timer     = INVALID_TIMER_ID;/*Reset the timer ID*/
        pl_key_hci.key_event    = f_key_data.key_code;
        pl_key_hci.input_source = f_key_data.key_source;
        APPMGR_DBG(("ProcessEnhancedKeyOnTimerExpire post pl_key_hci.button_pressed "
            "= 0x%x and pl_key_hci.button_state = %u input_source=%u ",
            pl_key_hci.key_event, pl_key_hci.key_state, pl_key_hci.input_source));

        payload = &pl_key_hci;
        ConvertHCIKeyPayloadToAppmgrPayload(&event, (void **)&payload, &appmgr_key_pld);

        /* Before sending the key to application check whether any post processing need to be done */
        status = APPMGRInvokeOperation(APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS, (void *)&appmgr_key_pld);
        if (OK == status)
        {
            /* for avoiding one more self post here. */
#ifdef FEATURE_MULTI_PROC_SYSTEM
            APPMGR_SendCoreEventToApplication(EV_KEY_HCI, &pl_key_hci, sizeof(pl_key_hci));
#else
            APPMGR_SendCoreEventToApplication(EV_KEY_HCI, &pl_key_hci);
#endif
        }
    }
    return OK;
}

/* Start Timer for Long key handling */
static STATUS StartEnhancedKeyTimer(_in_ ULONG time_out)
{
    STATUS status = ERROR;
    APPMGR_CB_START_TIMER_INFO timer_info = {NULL,0,NULL};
    APPMGR_CB_STOP_TIMER_INFO stop_timer_info = {0};

    if (time_out > 0)
    {
        if (f_enhance_key_timer != INVALID_TIMER_ID)
        {
            /* Clear the current timer if it is not expired */
            stop_timer_info.timer_id = f_enhance_key_timer;
            APPMGRInvokeOperation(APPMGR_CB_STOP_TIMER,(void *)&stop_timer_info);
            f_enhance_key_timer = INVALID_TIMER_ID;
        }
        APPMGR_DBG(("StartEnhancedKeyTimer for time_out=%u ", time_out));
        timer_info.timer_id = &f_enhance_key_timer;
        timer_info.delay    = time_out;
        timer_info.timer_callback =
            (APPMGR_TIMER_CALLBACK)ProcessEnhancedKeyOnTimerExpire;
        status = APPMGRInvokeOperation(APPMGR_CB_START_TIMER, (void *)&timer_info);
        APPMGR_DBG(("APPMGRInvokeOperation APPMGR_CB_START_TIMER status = %d", status));
        APPMGR_DBG(("f_enhance_key_timer = %d", f_enhance_key_timer));
    }
    return OK;
}

/* Start Timer for Long key handling */
static STATUS StopEnhancedKeyTimer(void)
{
    STATUS status = ERROR;
    APPMGR_CB_STOP_TIMER_INFO timer_info = {0};

    if (f_enhance_key_timer != INVALID_TIMER_ID)
    {
        APPMGR_DBG(("StopEnhancedKeyTimer = %u", f_enhance_key_timer));
        timer_info.timer_id = f_enhance_key_timer;
        status = APPMGRInvokeOperation(APPMGR_CB_STOP_TIMER, (void *)&timer_info);
        APPMGR_DBG(("APPMGRInvokeOperation APPMGR_CB_STOP_TIMER status = %d ", status));
    }
    if (status == OK)
    {
        f_enhance_key_timer = INVALID_TIMER_ID;
    }
    return OK;
}
#endif /*FEATURE_LONG_REPEAT_KEY_SUPPORT*/

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
void APPMGREvent_ClearEnhanceKeyData(void)
{
    APPMGR_DBG(("APPMGREvent_ClearEnhanceKeyData"));
    f_key_data.key_code        = 0;
    f_key_data.process_further = FALSE;
    f_key_data.key_event_type  = KEY_EVENT_TYPE_NONE;
    f_key_data.timer_type      = KEY_TIMER_TYPE_NONE;
    f_key_data.key_state       = APPMGR_KEY_NONE;
    f_key_data.key_source      = APPMGR_UNKNOWN_SRC;
	f_key_data.long_notified_to_app = FALSE;
}
#endif /* #if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)) */

void APPMGREvent_Shutdown(void)
{
    APPMGR_DBG(("APPMGREvent_Shutdown"));
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
      APPMGREvent_ClearEnhanceKeyData();
#endif
    APPMGREnableEnhancedKeyHandling(FALSE);
}

/*Adding Event to the queue */
static STATUS AddEventToEventQueue(ULONG event, void *payload, USHORT payload_length)
{
    STATUS status = ERROR;
    if (f_event_queue.queue_rear < MAX_ALLOWED_INTERNAL_QUEUE_SIZE - 1)
    {
        APPMGR_DBG(("AddEventToEventQueue : internalQueueFront --> %d  internalQueueRear -->%d ", f_event_queue.queue_front, f_event_queue.queue_rear));
        f_event_queue.event_array[f_event_queue.queue_rear].event = event;
        f_event_queue.event_array[f_event_queue.queue_rear].payload = APIMalloc(payload_length);
        memcpy(f_event_queue.event_array[f_event_queue.queue_rear].payload, payload, payload_length);
        f_event_queue.queue_rear ++;

        status = OK;
    }
    return status;
}

/*After excution of events delete them from the queue*/
static void DeleteEventFromEventQueue(void)
{
    APIFree(f_event_queue.event_array[f_event_queue.queue_front].payload);
    f_event_queue.queue_front++;
    if (f_event_queue.queue_front == f_event_queue.queue_rear)
    {
        f_event_queue.queue_front = 0;
        f_event_queue.queue_rear = 0;
    }
    return;
}

/*Excutes the internal queue events */
static void ProcessEventsFromQueue(void)
{
    UBYTE       current_event = 0;
    UBYTE       event_list_index    =    0;
    APPMGR_EVENT_HANDLER         event_handler = NULL;

    for (current_event = f_event_queue.queue_front ; current_event < f_event_queue.queue_rear; current_event++)
    {
        for (event_list_index = 0 ; event_list_index < MAX_ALLOWED_INTERNAL_QUEUE_EVENTS ; event_list_index ++)
        {
            if (f_event_queue.event_array[current_event].event == f_event_list[event_list_index].event)
            {
                APPMGR_DBG(("ProcessEventsFromQueue-> event = %d , excuteEvent-> event_handler %s ", f_event_queue.event_array[current_event].event,  f_event_list[current_event].event_handler));
                event_handler = f_event_list[event_list_index].event_handler;
                break;
            }
        }
        if (event_handler != NULL)
        {
            event_handler(f_event_queue.event_array[current_event].event, f_event_queue.event_array[current_event].payload);
        }
        else
        {
            /* interface is not defined or not registered */
            APPMGR_DBG(("ProcessEventsFromQueue -> No handler Registerd for this event = %d", f_event_queue.event_array[current_event].event));
        }
        DeleteEventFromEventQueue();
    }
}

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
/** @brief      Finds the index of the keycode in the key tabe configuration.
  * @param[in]  [ULONG]keyevent ,the key user has pressed
  * @param[out]  [key_index] key index in static configuration table.
  * @return     STATUS,  OK if success  ERROR if failure
  */
static STATUS GetIndexOfEnhancedKeyConfig(_in_ ULONG event, _out_ USHORT *key_index)
{
    STATUS status = ERROR;
    USHORT num_index =0;

    for (num_index = 0; num_index < EPGE_MAX_ENHANCED_KEY_MAP_COUNT; num_index++ )
    {
        if (event == f_enhanced_keys_config[num_index].key_code)
        {
            *key_index = num_index;
            status = OK;
            break;
        }
    }
    return status;
}

/** @brief      To get key attribute of any enhanced key defined in static key tabe configuration.
  * @param[in]  [ULONG]keyevent ,the key user has pressed
  * @param[in]  [ENHANCED_KEY_ATTR] type of attribute [KeyType/Duration/Latency]
  * @param [out] [attr] ULONG pointer
  * @return     STATUS,  OK if success  ERROR if failure
  */
static STATUS GetEnhanceKeyAttribute(_in_ ULONG event, _in_ ENHANCED_KEY_ATTR attr_type, _out_ ULONG* attr)
{
    USHORT key_index = 0;
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    APP_TYPE app_type = APP_NONE;
#endif

    APPMGR_DBG(("GetEnhanceKeyAttribute "));

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, (void*)&app_type);
    APPMGR_DBG(("GetEnhanceKeyAttribute app_type = %d", app_type));

    if (is_enhanced_key_enable == TRUE && app_type == APP_EPG)
    {
#endif
        if (OK != GetIndexOfEnhancedKeyConfig(event, &key_index))
        {
                APPMGR_DBG(("GetEnhanceKeyAttribute ERROR"));
            return ERROR;
        }

        APPMGR_DBG(("GetEnhanceKeyAttribute default"));

        switch (attr_type)
        {
            case ENKEY_ATTR_TYPE:
                *attr = f_enhanced_keys_config[key_index].key_type;
                break;
            case ENKEY_ATTR_DURATION:
                *attr = f_enhanced_keys_config[key_index].key_duration;
                break;
            case ENKEY_ATTR_LATENCY:
                *attr = f_enhanced_keys_config[key_index].key_latency;
                break;
            default:
                EPGE_ERROR_DBG((" GetEnhanceKeyAttribute :- Unexpected Default case!!"));
                break;
        }
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    }
    else if (app_type != APP_EPG &&
            f_legacy_iapp_key_handling_info.is_enabled == TRUE)
    {
        APPMGR_DBG(("GetEnhanceKeyAttribute IAPP"));
        switch (attr_type)
        {
            case ENKEY_ATTR_TYPE:
                *attr = KEY_EVENT_TYPE_REPEAT;
                break;
            case ENKEY_ATTR_DURATION:
                *attr = f_legacy_iapp_key_handling_info.repeat_period;
                break;
            case ENKEY_ATTR_LATENCY:
                *attr = f_legacy_iapp_key_handling_info.hold_time;
                break;
            default:
                EPGE_ERROR_DBG((" GetEnhanceKeyAttribute :- Unexpected Default case!!"));
                break;
        }
        APPMGR_DBG(("GetEnhanceKeyAttribute *attr: %d",*attr));
    }
    else
    {
        return ERROR;
    }
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

    return OK;
}

/** @brief      Function maps the engine defined key type to application defined key states
*                   This maps the key type defined in engine to the application in which key type
*                    constant differs from engine key types.
  * @param[in]  [KEY_EVENT_TYPE] key type defined in engine
  * @return     ULONG key type defined in application
  */
static ULONG  MapEngineKeyTypeToApp(KEY_EVENT_TYPE key_type)
{
    ULONG app_key_type = APPMGR_KEY_NONE;

    switch (key_type)
    {
        case KEY_EVENT_TYPE_NONE:
            app_key_type = APPMGR_KEY_NONE;
            break;
        case KEY_EVENT_TYPE_LONG:
            app_key_type = APPMGR_KEY_LONG;
            break;
        case KEY_EVENT_TYPE_REPEAT:
            app_key_type = APPMGR_KEY_REPEAT;
            break;
        default:
            app_key_type =APPMGR_KEY_NONE;
            break;
    }
    return app_key_type;
}

/** @brief      Function maps the application defined key states to engine defined key types
*                   This maps the key type defined in application to the engine in which key type
                     differs from engine key types.
  * @param[in]  [ULONG] key states defined in application
  * @return     [KEY_EVENT_TYPE] key type defined in engine
  */
static KEY_EVENT_TYPE  MapAppKeyTypeToEngine(ULONG app_key_type)
{
    KEY_EVENT_TYPE  key_type = KEY_EVENT_TYPE_NONE;

    switch (app_key_type)
    {
        case APPMGR_KEY_NONE:
            key_type = KEY_EVENT_TYPE_NONE;
            break;
        case APPMGR_KEY_LONG:
            key_type = KEY_EVENT_TYPE_LONG;
            break;
        case APPMGR_KEY_REPEAT:
            key_type = KEY_EVENT_TYPE_REPEAT;
            break;
        default:
            key_type =KEY_EVENT_TYPE_NONE;
            break;
    }
    return key_type;
}
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

