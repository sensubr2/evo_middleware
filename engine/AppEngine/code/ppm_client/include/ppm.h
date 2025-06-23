/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner                                     *
*  Task/Module Name    :  Native part for PPM Module                          *
*  File Name           :  ppm.h                                               *
*  Author              :  ShrinivasK                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
******************************************************************************/
#ifndef _PPM_H_
#define _PPM_H_

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT

/* Below macro is used for the number of extra data used in the
   PLANNER_EVENT_DATA structure */
#define PPM_EXTRA_DATA_SIZE (5)

typedef struct _PPM_REQUEST_INFO
{
    USHORT no_of_params;
    PPM_API_PARAMETER *config_params;
} PPM_REQUEST_INFO;

typedef enum _PPM_EVENT
{
    PPM_EV_INVALID              = 0,
    PPM_EV_REMINDER             = 1,
    PPM_EV_RECORD               = 2,
    PPM_EV_UPDATE               = 3,
    PPM_EV_SESSION              = 4,
    PPM_EV_PLANNER_REQUEST      = 5,
    PPM_EV_PLANNER_MAX
} PPM_EVENT;

typedef enum _PPM_EVENT_TYPE
{
    PPM_EVENT_TYPE_NONE                 = 0x0000,
    PPM_EVENT_TYPE_BOOKED               = 0x0001,
    PPM_EVENT_TYPE_CANCELLED            = 0x0002,
    PPM_EVENT_TYPE_PROPERTY_CHANGED     = 0x0004,
    PPM_EVENT_TYPE_RECORD               = 0x0008,
    PPM_EVENT_TYPE_REMIND               = 0x0010,
    PPM_EVENT_TYPE_SESSION_STATUS       = 0x0020
} PPM_EVENT_TYPE;

/* Payload, for reminder event notifications */
typedef struct _ENG_REMINDER_PAYLOAD
{
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH];
    LOCATOR_TYPE loc_type;
    PPM_API_REMINDER_NOTIFICATION_TYPE rem_notification_type;
} ENG_REMINDER_PAYLOAD;

/* Payload, for record event notifications */
typedef struct _ENG_RECORD_PAYLOAD
{
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH];
    LOCATOR_TYPE loc_type;
    PPM_API_RECORD_NOTIFICATION_TYPE rec_notification_type;
    PPM_API_RECORD_REASON rec_reason;
} ENG_RECORD_PAYLOAD;

/* Payload, for planner update notifications */
typedef struct _ENG_UPDATE_PAYLOAD
{
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH];
    LOCATOR_TYPE loc_type;
    PPM_API_UPDATE_NOTIFICATION_INFO event_notification_info;
} ENG_UPDATE_PAYLOAD;

/* Payload, for planner session event notifications */
typedef struct _ENG_SESSION_PAYLOAD
{
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH];
    LOCATOR_TYPE loc_type;
    PPM_API_SESSION_TYPE type;
    PPM_API_SESSION_NOTIFICATION_REASON reason;
    PPM_API_SESSION_ERROR last_error; /* Gives the last session error from MSP */
    ULONG session_handle;
    ULONG data1; /* To be interprated based on various session status */
    ULONG data2; /* Applicable only for PPM_API_SESSION_STATUS_PROGRESS */
} ENG_SESSION_PAYLOAD;

/* Planner event payload which will be sent to JNI. Contains
   reminder, record, updater or session related data */
typedef struct _PLANNER_EVENT_DATA
{
    UBYTE *content_identifier;
    LOCATOR_TYPE loc_type;
    PPM_EVENT_TYPE event_type;
    ULONG extra_data[PPM_EXTRA_DATA_SIZE]; /*The interpretation of extra data varies based
                                             on event type,refer the API's which forms this
                                             payload during event notifications */
} PLANNER_EVENT_DATA;

/* Extra info for planner response, contains conflict mask or destination identifier */
typedef struct _PLANNER_RESPONSE_EXTRA_INFO
{
    PPM_API_RESPONSE_EXTRA_INFO_TYPE type;
    union
    {
        UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH];      /* Destination identifier formed as resultant from booking request */
        ULONG conflict_mask;                                        /* Conflict mask for booking request */
        PPM_API_DISK_DETAILS disk_details;                          /*!< Dik details for get disk data request*/
    } info;
} PLANNER_RESPONSE_EXTRA_INFO;

/* Payload, for planner request response notification */
typedef struct _ENG_PLANNER_REQUEST_PAYLOAD
{
    PPM_API_REQUEST_HANDLE request_handle;
    PPM_API_REQUEST_STATUS status;
    PLANNER_RESPONSE_EXTRA_INFO extra_info;
} ENG_PLANNER_REQUEST_PAYLOAD;

/* Payload for PPM module self posted notifications. */
typedef struct _AP_PL_UNIFIED_PLANNER_EVENT
{
    PPM_EVENT event;
    union
    {
        ENG_REMINDER_PAYLOAD reminder_pl;
        ENG_RECORD_PAYLOAD record_pl;
        ENG_UPDATE_PAYLOAD update_pl;
        ENG_SESSION_PAYLOAD session_pl;
        ENG_PLANNER_REQUEST_PAYLOAD planner_req_pl;
    } data;
} AP_PL_UNIFIED_PLANNER_EVENT;

typedef enum
{
    PPM_NONE,
    PPM_PLANNER_EVENT,
    PPM_PLANNER_REQUEST
} PPM_NOTIFICATION_TYPES;

/* Engine PPM status */
typedef enum _PPM_STATUS
{
    PPM_STATUS_OK                           = 0,
    PPM_STATUS_NOT_OK                       = 1,
    PPM_STATUS_INVALID_PARAM                = 2,
    PPM_STATUS_RESOURCE_UNAVAILABLE         = 3,
    PPM_STATUS_ILLEGAL_OPERATION            = 4,
    PPM_STATUS_CONFLICT_ALREADY_RESOLVED    = 5,
    PPM_STATUS_CONFLICT_STILL_EXISTS        = 6,
    PPM_STATUS_MAX_REQUEST                  = 7
} PPM_STATUS;

/* Application handler for self posted planner events */
typedef void (*PPMPlannerEventCbHandler)(_in_ PLANNER_EVENT_DATA *planner_event_data);

/* Application handler for self posted PPM response */
typedef void (*PPMRequestResponseCbHandler)(_in_ ULONG request_handle, _in_ PPM_API_REQUEST_STATUS ppm_status,
                                            _in_ PLANNER_RESPONSE_EXTRA_INFO *extra_info);

/*****************************************************************************
*
* Function Name :   PPMAPP_Init
* Description   :   PPM initialize. Register AppEngine as PPM client,register
*                   callbacks with PPM.
* Parameters    :   None.
*
* Returns       :   None.
*
*****************************************************************************/
void PPMAPP_Init(void);

/*****************************************************************************
*
* Function Name :   PPM_EventHandler
* Description   :   Handler EPGE Self-posted notifications in PPM module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PPM_EventHandler(_in_ ULONG event, _in_ void* payload);

/*****************************************************************************
*
* Function Name :   ENGAPIPPMRegisterNotificationHandler
* Description   :   Register a PPM Notification handler for recieving the
*                   PPM response and planner events. Application will be notified
*                   of PPM response / Planner events only if this is registered.
* Parameters    :   type - PPM_PLANNER_EVENT if handler to be registerd is for
*                          planner events
*                          PPM_PLANNER_REQUEST if handler to be registered is for
*                          PPM response.
*
* Returns       :   PPM_STATUS -
*
*****************************************************************************/
PPM_STATUS ENGAPIPPMRegisterNotificationHandler(_in_ PPM_NOTIFICATION_TYPES type,
    _in_ void *handler);

/*****************************************************************************
*
* Function Name :   ENGAPIPPMCreateStringParameter
* Description   :   Create PPM param of type PPM API String.
* Parameters    :   string_data - resultant PPM API String.
*                   string - input string for which PPM API String is to be created.
*                   str_len - length of input string.
* Returns       :
*
*****************************************************************************/
PPM_STATUS ENGAPIPPMCreateStringParameter(_out_ PPM_API_STRING **string_data,
    _in_ UBYTE *string, _in_ USHORT str_len);

/*****************************************************************************
*
* Function Name :   ENGAPIPPMCreateStringParameter
* Description   :   Create PPM param of type PPM API String.
* Parameters    :   string_data - resultant PPM API String.
*                   string - input string for which PPM API String is to be created.
*                   str_len - length of input string.
*
* Returns       :   PPM_STATUS
*
*****************************************************************************/
PPM_STATUS ENGAPIPPMCreateStringParameterEx(_out_ PPM_API_STRING *string_data,    
    _in_ UBYTE *string, _in_ USHORT str_len);

/*****************************************************************************
*
* Function Name :   ENGAPIPPMCreateRequest
* Description   :   Create a PPM request.
* Parameters    :   request_type - Planner operation type for which request is to
*                                  be created (ADD / UPDATE/ CANCEL).
*                   ppm_request_info - Request params for the request.
*                   request_handle - resultant request handle, corresponding to
*                                    the request.
* Returns       :   PPM_STATUS_OK - successful any othe PPM_STATUS if request
*                                   creation failed.
*
*****************************************************************************/
PPM_STATUS ENGAPIPPMCreateRequest(_in_ PPM_API_REQUEST_OPERATION_TYPE request_type,
    _in_ PPM_REQUEST_INFO *ppm_request_info, _out_ PPM_API_REQUEST_HANDLE *request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIPPMExecuteRequest
* Description   :   Execute PPM request that was earlier created with
*                   ENGAPIPPMCreateRequest
* Parameters    :   request_handle - request handle corresponding to the request
*
* Returns       :   PPM_STATUS_OK - request execution is successfull, any other
*                                   PPM_STATUS if request execution failed.
*
*****************************************************************************/
PPM_STATUS ENGAPIPPMExecuteRequest(_in_ PPM_API_REQUEST_HANDLE request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIPPMDestroyRequest
* Description   :   Destroy PPM request that was previously created with
*                   ENGAPIPPMCreateRequest
* Parameters    :   request_handle - request handle corresponding to the request
*
* Returns       :   PPM_STATUS_OK - request destrpoy is successfull, any other
*                                   PPM_STATUS if request destroy failed.
*
*****************************************************************************/
PPM_STATUS ENGAPIPPMDestroyRequest(_in_ PPM_API_REQUEST_HANDLE request_handle);

/******************************************************************************
* Function      :   PPM_GetCurrentRecordingXTVEventFromService
*
* Description   :   Get the XTV event locator of the current recording event on the
*                   given service reference.
*
* Parameters    :   [IN]SERVICE_REF - Idetentifer to the service
*                   [OUT]LOCATOR - Xtv prog id of the current recording event
*
* Returns       :   STATUS
******************************************************************************/
XSTATUS PPM_GetCurrentRecordingXTVEventFromService( _in_ SERVICE_REF *service_ref,
    _out_ LOCATOR *xtv_locator);

/******************************************************************************
* Function      :   PPM_IsAnyRecordingGoingOn                            
*                                                                   
* Description   :   It returns true if any recording going on (no considering RB)
*                   otherwise false                                    
*
* Parameters    :   [OUT] *is_rec_going - TRUE if recording, else FALSE
*                                                                
* Returns       :   void
*******************************************************************************/
void PPM_IsAnyRecordingGoingOn(_out_ BOOLEAN *is_rec_going);

#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */

#endif /* _PPM_H_ */
