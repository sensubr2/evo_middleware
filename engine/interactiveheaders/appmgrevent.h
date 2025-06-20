/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Application Event manager public interface
*  Task/Module Name    :  Application Event manager
*  File Name           :  appmgrevent.h
*  Author              :  SHIV KEDIA
*
*  Description         :  Interface for application event manager. Used by both the
*                         IPG and iTV Engines.
*
*
******************************************************************************/

#ifndef _APPMGREVENT_H
#define _APPMGREVENT_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*Logic used for FEATURE_LONG_REPEAT_KEY_SUPPORT */
/*
Key Down
|
|                   First repet Key         Repeat              Repeat              UP
|                       ^                   ^                   ^                   ^
|                       |                   |                   |                   |
|                       |                   |                   |                   |
|<-Repeat KeyLetancy--> |<-Repeat duration->|<-Repeat duration->|...post Repeat     |
|                       |                   |                   | after each repeat |
|                       |                   |                   | duration utill UP.|
------------------------------------------------------------------------------------'
    [Handling of Repeat key]
*/
/*
Key Down
^
|
|                   Long Key                                                    UP
|                       ^                                                        ^
|                       |                                                        |
|                       |                                                        |
|<-Long Key Duration--> |                                                        |
|                       |                                                        |
|                       |                                                        |
---------------------------------------------------------------------------------'
    [Handling of Long key]
*/

typedef STATUS (*APPMGR_TIMER_CALLBACK)( TAG user_data);


/*! \brief   Input Source */
typedef enum _APPMGR_INPUT_SRC
{
    APPMGR_RF_REMOTE,
    APPMGR_IR_REMOTE,
    APPMGR_FRONT_PANEL,
    APPMGR_IR_KEYBOARD,
    APPMGR_IR_REMOTE_EYE,
    APPMGR_UNKNOWN_SRC
}APPMGR_INPUT_SRC;
/*! @} */

/*! \brief   Button state */
typedef enum _APPMGR_STATE_OF_BUTTON
{
    APPMGR_KEY_UP,
    APPMGR_KEY_DOWN,
    APPMGR_KEY_REPEAT,
    APPMGR_KEY_LONG,
    APPMGR_KEY_NONE
} APPMGR_STATE_OF_BUTTON;
/*! @} */

/*! \brief   Payload for key stroke */
typedef struct _APPMGR_APPMGR_KEY_PAYLOAD
{
    APPMGR_STATE_OF_BUTTON state; /*Current button state:PRESSED, RELEASED, REPEAT or LONG*/
    APPMGR_INPUT_SRC input_source; /* Input source of the key event: IR, Front pannel or keyboard */
    ULONG key_code; /* To identify which key is pressed: EV_FP_KEY_ONE */
    ULONG repeat_pending; /* Repeat count that are yet to be processed by APP */
    ULONG total_repeat; /* Total repeats happened after the key was pressed */
    ULONG pressed_count; /* Total key press count. This will be incremented when ever the key is
                            pressed. If the same key is pressed and released 10 times, this count
                            will be 10. */
    ULONG report_time; /* Time when this key press was first reported. ie time when key was pressed
                          first */
    ULONG last_report_time; /* Will be set to true if the key is in released state, else false */
    BOOLEAN is_released;
} APPMGR_KEY_PAYLOAD;

/*Key event type for press and hold key*/
typedef enum _KEY_EVENT_TYPE
{
    KEY_EVENT_TYPE_NONE    = 0x00,
    KEY_EVENT_TYPE_NORMAL  = 0x01,
    KEY_EVENT_TYPE_LONG    = 0x02,
    KEY_EVENT_TYPE_REPEAT  = 0x03
}KEY_EVENT_TYPE;

/* key time type for press and hold key*/
typedef enum _KEY_TIMER_TYPE
{
    KEY_TIMER_TYPE_NONE     = 0x00,
    KEY_TIMER_TYPE_LONG     = 0x01,
    KEY_TIMER_TYPE_REPEAT   = 0x02
}KEY_TIMER_TYPE;

/* Press and hold key transition structure */
typedef struct _PRESS_AND_HOLD_KEY_DATA
{
    ULONG             key_code;
    BOOLEAN           process_further;
    KEY_EVENT_TYPE    key_event_type;
    KEY_TIMER_TYPE    timer_type;
    APPMGR_STATE_OF_BUTTON key_state;
    APPMGR_INPUT_SRC       key_source;
    BOOLEAN long_notified_to_app; /* Used only for collapsed key handling */
}PRESS_AND_HOLD_KEY_DATA;

/*AppManager payload information for start timer callback*/
typedef struct _APPMGR_CB_START_TIMER_INFO
{
   ULONG  *timer_id; /* _out_ Timer ID*/
   ULONG  delay;     /* _in_ Delay in ms*/
   APPMGR_TIMER_CALLBACK timer_callback;  /* _in_ timer_callback function pointer*/
   TAG user_data; /*_in_ user data */
}APPMGR_CB_START_TIMER_INFO;

/*AppManager payload information for stop timer callback*/
typedef struct _APPMGR_CB_STOP_TIMER_INFO
{
   ULONG  timer_id; /* _in_ Timer ID*/
}APPMGR_CB_STOP_TIMER_INFO;

/*AppManager payload information to get number of enhanced key support from
static configuration*/
typedef struct _APPMGR_CB_ENHANCED_KEY_NUM
{
   USHORT  num_of_enhanced_key; /* _out_ Number of enhanced key supported*/
}APPMGR_CB_ENHANCED_KEY_NUM;

/*AppManager payload information to get the enhanced keys information from
static configuration*/
typedef struct _APPMGR_CB_ENHANCED_KEY_INFO
{
   USHORT  key_table_index; /* _in_ key table index*/
   ULONG   key_code;       /* _out_ key event code*/
   ULONG   *key_type;       /* _out_ key type*/
}APPMGR_CB_ENHANCED_KEY_INFO;

/* Type of key durations*/
typedef enum _KEY_DURATION_TYPE
{
    KEY_DURATION_NONE   = 0,
    LONG_KEY_DURATION   = 1,
    REPEAT_KEY_LATENCY  = 2,
    REPEAT_KEY_DURATION = 3
}KEY_DURATION_TYPE;

/*AppManager payload information to get the key duration information from
static configuration*/
typedef struct _APPMGR_CB_KEY_DURATION_INFO
{
   KEY_DURATION_TYPE duration_ype; /*_in_ duration type*/
   ULONG   key_duration; /* _out_ key duration*/
   /* Incase of repeat keys, key_duration will be repeat key duration in millisecs ;
                         * in case of long key -
                         *  a. for long repeat feature, it is long key duration in millisecs;
                         *  b. for advance key feature, its a unit in terms of
                         *     ((long key duration in millisecs/10)/repeat period) */
}APPMGR_CB_KEY_DURATION_INFO;

typedef struct _APPMGR_CB_IAPP_LEGACY_KEY_HANDLING_INFO
{
   BOOLEAN is_enabled;
   BOOLEAN is_key_release_req;
   ULONG hold_time;
   ULONG repeat_period; /* key repeat period */
} APPMGR_CB_IAPP_LEGACY_KEY_HANDLING_INFO;

/*AppManager payload information topropagate the system event information to Appengine module. */
typedef struct _APPMGR_CB_SYSTEM_EVENT_INFO
{
   ULONG event;
   void *payload;
}APPMGR_CB_SYSTEM_EVENT_INFO;

struct _APPMGR_CB_TIMER_UTIL_INFO;

typedef STATUS (*APPMGR_TIMEUTIL_TIMER_PROC)(struct _APPMGR_CB_TIMER_UTIL_INFO *timer);

/*AppManager payload information for set and clear timer callback. */
typedef struct _APPMGR_CB_TIMER_UTIL_INFO
{
   ULONG delay;
   APPMGR_TIMEUTIL_TIMER_PROC timer_proc;
   void *userdata;
}APPMGR_CB_TIMER_UTIL_INFO;


/**
 * @brief  The max allowed size of the internal event queue
 *
 */
#ifndef MAX_ALLOWED_INTERNAL_QUEUE_SIZE
    #define         MAX_ALLOWED_INTERNAL_QUEUE_SIZE     (20)
#endif

#ifndef MAX_ALLOWED_INTERNAL_QUEUE_EVENTS
    #define         MAX_ALLOWED_INTERNAL_QUEUE_EVENTS       (17) /*	MAX_ALLOWED_INTERNAL_QUEUE_EVENTS increased to 15 as we need to have 15 slots to register the events specified below*/
#endif

/**
 * @brief  The application manager event group for all application state change notifications
 *
 */
#define APPMGR_EV_APPLICATION_START_EVENT_RANGE (1000)
#define APPMGR_EV_APPLICATION_STATE_TRANSITION  (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 1)
#define APPMGR_EV_APPLICATION_ITV_START         (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 2)
#define APPMGR_EV_APPLICATION_PROPERTY_CHANGE   (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 3)
#define APPMGR_EV_APPLICATION_HIDE              (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 4)
#define APPMGR_EV_APPLICATION_START             (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 5)
#define APPMGR_EV_APPLICATION_FINISHED          (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 6)
#define APPMGR_EV_APPLICATION_HIDE_COMPLETE     (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 7)
#define APPMGR_EV_APPLICATION_ENGINE_STOPPED    (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 8)
#define APPMGR_EV_APPLICATION_LAUNCH            (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 9)
/*For CMAF*/
#define APPMGR_EV_WEBINTENT_SEND	            (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 10)
#define APPMGR_EV_WEBINTENT_SEND_RESULT         (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 11)
#define APPMGR_EV_WEBINTENT_CLEANUP_LIST		(APPMGR_EV_APPLICATION_START_EVENT_RANGE + 12)
/* CSCux37991: In order to handle the Multi XTV Event deletion, this constant is added. */
#define APPMGR_EV_APPLICATION_MULTI_DELETION    (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 13)
#define APPMGR_EV_APPLICATION_REGISTER_GRAPHICS_CALLBACK    (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 14)
#define APPMGR_EV_APPLICATION_GRAPHICS_PLANE_VISIBILITY_CHANGE    (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 15)
#define APPMGR_EV_APPLICATION_LAUNCH_EVOJVM_APP    (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 16)
#define APPMGR_EV_APPLICATION_HIDE_EVOJVM_APP    (APPMGR_EV_APPLICATION_START_EVENT_RANGE + 17)
#define APPMGR_EV_APPLICATION_END_EVENT_RANGE   (1018)


/* ************** APPMGR ALARM Defines - Start */
/**
 * @brief  prototype for the Max number of allowed alarm clients.
 * The Max allowed clients is equivalent to number of Engines running at same time.
 *
 */
#ifdef FEATURE_OVERLAY_APP
    #ifdef FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT
        #define APPMGR_MAX_ALARM_CLIENTS   (3)
    #else
        #define APPMGR_MAX_ALARM_CLIENTS   (2)
    #endif
#else
    #define APPMGR_MAX_ALARM_CLIENTS   (1)
#endif


/**
 * @brief  prototype for the App manager Alarm handler
 *
 */
typedef STATUS (* APPMGR_ALARM_EVENT_HANDLER ) (void);

typedef struct _APPMGR_ALARM_CLIENT
{
    ULONG duration;
    APPMGR_ALARM_EVENT_HANDLER handler;
	ULONG *client_handle;
    UBYTE client_id;
} APPMGR_ALARM_CLIENT;

/* ****************** APPMGR ALARM Defines - End */

/*Enhanced key (Long/repeat keys) configuration */
typedef struct _APPMGR_ENHANCE_KEY_CONFIG{
    ULONG key_code;
    ULONG key_latency;
    ULONG key_duration; /* Incase of repeat keys, this will be repeat key duration in millisecs ;
                         * in case of long key -
                         *  a. for long repeat feature, it is long key duration in millisecs;
                         *  b. for advance key feature, its a unit in terms of
                         *     ((long key duration in millisecs/10)/repeat period) */
    KEY_EVENT_TYPE key_type;
}APPMGR_ENHANCE_KEY_CONFIG;

/**
 * @brief  prototype for the App manager Event handler function
 *
 */
typedef STATUS (* APPMGR_EVENT_HANDLER ) (ULONG event, void *payload);


/** @brief This funtion will register the event to notify from the App Mgr Internal Queue.
 *
 *  @param[in] ULONG    The event to be registered
 *  @param[in] APPMGR_EVENT_HANDLER     the handler to be registered for receving the event
 *
 *  @retval #STATUS_OK if successful.
 *  @retval #ILLEGAL_PARAMETER if event_handler is NULL.
 *  @retval #NOT_OK in case of error.
 */
STATUS APPMGRRegisterForEventNotify(ULONG event, APPMGR_EVENT_HANDLER event_handler);

/** @brief This funtion will Unregister the given handler from App Mgr handlerlist.
 *
 *  @param[in] APPMGR_EVENT_HANDLER The handler to be Unregistered.
 *
 *  @retval #STATUS_OK if successful.
 *  @retval #ILLEGAL_PARAMETER if event_handler is NULL.
 *  @retval #NOT_OK in case of error.
 */
STATUS APPMGRUnRegisterEventNotify(APPMGR_EVENT_HANDLER event_handler);


/** @brief This funtion will post an event to Application Manager internal Queue.
 * The events from this Queue will be processed before handling any event from the application
 * task queue.
 *
 *  @param[in] event                The event to be posted
 *  @param[in] *payload                  Pointer to payload
 *  @param[in] payload_length        Length of payload.
 *
 *  @retval #STATUS_OK if successful.
 *  @retval #ILLEGAL_PARAMETER if payload is NULL.
 *  @retval #NOT_OK in case of error.
 */
STATUS APPMGRPostSelfEvent(ULONG event, void *payload, USHORT payload_length);

/*****************************************************************************
*
* Function Name : APPMGREnableEnhancedKeyHandling
* Description   : Set the enhanced key handling status.
*                 This api can be used to enable the enhanced key handling.
*                 If Enhanced key handling is enable application will get
*                 proper key type along with key code otherwise always it
*                 will be key down for each key press and release.
*
* Parameters    : IN : enable - True/False
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGREnableEnhancedKeyHandling(_in_ BOOLEAN enable);

STATUS APPMGR_InitHandlerList(_in_ const EVENTHDL *initial_handler);

STATUS APPMGR_SetHandlerList(_in_ const EVENTHDL *h);

STATUS APPMGR_SetDefaultHandlerList(_in_ const EVENTHDL *h);
#ifdef FEATURE_MULTI_PROC_SYSTEM
STATUS APPMGR_SendCoreEventToApplication(_in_ ULONG event, _in_ void *payload, USHORT _in_ payload_len);
#else
STATUS APPMGR_SendCoreEventToApplication(_in_ ULONG event, _in_ void *payload);
#endif

void APPMGREvent_Shutdown(void);

/** @brief This function Registers  the Alarm client.
 *
 *  @param[in] client_id - the client identification
 *  @param[in] event_handler - The handler to be registered/unregistered
 *  @param[out] client_handle - The client identification handle
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPMGRRegisterForAlarmEvent(UBYTE client_id, APPMGR_ALARM_EVENT_HANDLER event_handler,ULONG *client_handle);

/** @brief This function UnRegisters  the Alarm client.
 *
 *  @param[in] client_handle - the client indentification handle
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPMGRUnRegisterForAlarmEvent(ULONG client_handle);


/** @brief This function Sets the alarm for multiple clients.
 *
 *  @param[in] client_handle - the client indentification handle
 *  @param[in] duration - Alarm duration to set
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPMGRSetAlarmCall(ULONG client_handle, ULONG duration);

/** @brief This function loads the default key config to local cache.
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPMGREvent_InitEnhancedKeyConfigMap(void);

/*****************************************************************************
*
* Function Name : APPMGREvent_GetEnhancedKeyConfig
* Description   : Get the enhanced key config.
*This api can be used to get the enhanced key config provided key code as an input.
*Application can query any enhance key config(KEY TYPE, Delay Duration, Latency)
*by calling this API
* Parameters    : -IN OUT-: config  pointer to config structure
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGREvent_GetEnhancedKeyConfig( _in_out_ APPMGR_ENHANCE_KEY_CONFIG* config);

/*****************************************************************************
*
* Function Name : APPMGREvent_SetEnhancedKeyConfig
* Description   : Set the enhanced key config.
*This api can be used to set the enhanced key config provided key code as an input.
*Application can set any enhance key config(KEY TYPE, Delay Duration, Latency) at run time
*by calling this API
* Parameters    : -IN : config  pointer to config structure
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGREvent_SetEnhancedKeyConfig(_in_ APPMGR_ENHANCE_KEY_CONFIG* key_config);

/*****************************************************************************
*
* Function Name : APPMGREvent_ClearEnhanceKeyData
* Description   : Clears the Press and hold key transition cache.
*                 This api can be used to clear the Press and hold key transition cache.
* Parameters    : -IN/ OUT : void
*
* Returns       : none
*
*****************************************************************************/
#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
void APPMGREvent_ClearEnhanceKeyData(void);
#endif /* #if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)) */

#endif/*_APPMGREVENT_H*/
