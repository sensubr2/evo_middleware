/*****************************************************************************
 *  Copyright (c) 2013  : CISCO Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_util.h
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPS NPVR Agent Util interface prototypes.
 *
 ******************************************************************************/

#ifndef _PPM_NPVR_AGENT_UTIL_
#define _PPM_NPVR_AGENT_UTIL_

#define PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_PROPERTY_STR_LENGTH     32
#define PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_TIME_STR_LENGTH         32
#define SECONDS_PER_HOUR        (60 * 60)
#define SECONDS_PER_MINUTE      (60)
#define JSON_CTLGITEM_PPSC_TIME_SCAN_STRING           "%u-%u-%uT%u:%u:%uZ" /* Scan String for PPSC Time related properties. */
#define JSON_CTLGITEM_PPSC_DURATION_SCAN_STRING       "%u:%u:%u"           /* Scan String for PPSC Duration related properties. */
#define JSON_CTLGITEM_INVALID_STRING_LENGTH           0                    /* Invalid String length value for Catalog items. */
#define SECONDS_TO_MILLISECONDS(sec)                            ((sec) * 1000)

/*!
 *  @brief  This enumerates the various TMS event notifications object type
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS_OBJECT_TYPE_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_START                       = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_LINEAR_RECORDING            = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_REMINDER                    = 2,
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_VOD_ASSET                   = 3,
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_PDL                         = 4,
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_RECOMMENDATION              = 5,
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_PVR                         = 6,

    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_END                         = 7
} PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE;

/*!
 *  @brief  This enumerates the various TMS event notifications event type
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_START                        = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_ADDED                        = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_DELETED                      = 2,
    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_UPDATED                      = 3,

    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_END                          = 4
} PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE;

/*!
 *  @brief  This enumerates the various event notifications update value property
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_START                           = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE                           = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_START_TIME               = 2,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_DURATION                 = 3,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE                      = 4,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_START_GAURD_TIME                = 5,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END_GAURD_TIME                  = 6,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_PRIORITY                        = 7,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_AUTO_DELETE_DAYS                = 8,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORDINGS_TO_KEEP              = 9,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_TYPE               = 10,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_TYPE               = 11,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_IS_SYNCHRONISED                 = 12,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_KEEP                            = 13,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LOCK                            = 14,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_PLAYABLE                        = 15,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_BOOKING_PENDING                 = 16,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END_AVAILABILITY                = 17,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_ASSET_EXPIRATION                = 18,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_IS_VIEWED                       = 19,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END                             = 20
} PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY;

/*!
 *  @brief  This enumerates the various event notifications update value recurrence property
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_VALUE_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_START                   = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_NONE                    = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_SERIES                  = 2,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_SHOW                    = 3,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_DAILY                   = 4,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_WEEKLY                  = 5,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_WEEKDAY                 = 6,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_WEEKEND                 = 7,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_END                     = 8
} PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_VALUE;

/*!
 *  @brief  This enumerates the various event notifications update value link episode property
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_VALUE_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_START                   = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_ANY                     = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_EPISODE_ONLY            = 2,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_END                     = 3
} PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_VALUE;

/*!
 *  @brief  This enumerates the various event notifications update value link channel property
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_START                   = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_ALL                     = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_ORIGINAL                = 2,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_END                     = 3
} PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE;

/*!
 *  @brief  This enumerates the various event notifications update value state property
 */
typedef enum PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_VALUE_
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_START                     = 0,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_BOOKED                    = 1,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_RECORDING                 = 2,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_RECORDED                  = 3,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_DOWNLOADING               = 4,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_DOWNLOADED                = 5,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_FAILED                    = 6,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_DELETED                   = 7,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_EXPIRED                   = 8,
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_ACTIVE                    = 9,

    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_END                       = 10
} PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_VALUE;

/*!
 * @brief event notifications update structure
 */
typedef struct PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY property;
    union
    {
        SYSTEMTIME_TIMEDATE                                                 start_time;
        SYSTEMTIME_TIMEDATE                                                 start_gaurd_time;
        SYSTEMTIME_TIMEDATE                                                 end_gaurd_time;
        SYSTEMTIME_TIMEDATE                                                 end_availability;
        SYSTEMTIME_TIMEDATE                                                 assset_expiration;
        uint32_t                                                            duration;
        uint32_t                                                            priority;
        uint32_t                                                            auto_delete_days;
        uint32_t                                                            recordings_to_keep;
        PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_VALUE         recurrence;
        PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_VALUE       link_episode_type;
        PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE       link_channel_type;
        PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_VALUE              state;
        bool                                                                keep;
        bool                                                                lock;
        bool                                                                playable;
        bool                                                                booking_pending;
        bool                                                                is_synchronised;
        bool                                                                is_viewed;
    } value;
} PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE;

/*! @brief event notifications properties based on event type */
typedef struct PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE  event_type;
    union
    {
        /*!< @brief This will be populated only if event type = PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_UPDATED*/
        PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE      update;
    } event_info;
}PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT;

/*! @brief event notifications structure */
typedef struct PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS
{
    JSON_STRING_OBJECT                      notification_handle ;        /*!< @brief Notification handle. */
    SYSTEMTIME_TIMEDATE                     event_time;                  /*!< @brief event time */
    PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE object_type;
    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT       event;
}PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS;

/*Structure to fill event notifications object*/
typedef struct JSON_TMS_EVENT_NOTIFICATIONS_
{
    JSON_STRING_OBJECT      notification_handle;
    JSON_STRING_OBJECT      event_time;
    JSON_STRING_OBJECT      object_type;
    JSON_STRING_OBJECT      event_type;
    JSON_STRING_OBJECT      property;
    JSON_STRING_OBJECT      string_value;
    xint64_t                int_value;
    JPU_API_BOOLEAN         bool_value;
} JSON_TMS_EVENT_NOTIFICATIONS;

PPM_INT_STATUS PPM_nPVRAgent_DestroyPPSCReqparams(PPSC_API_REQUEST_PARAMETERS *p_ppsc_req_params);

PPM_INT_STATUS PPM_nPVRAgent_SetPPSContentIdentifierList(unsigned char *content_identifier,
                                                         PPSC_API_REQUEST_PARAM *p_request_param);

uint32_t PPM_nPVRAgent_SetPPSCParamsFromCommonParams(PPM_INT_PARAMS *p_int_params,
                                                     PPSC_API_REQUEST_PARAM *p_req_param);

uint32_t PPM_nPVRAgent_SetPPSCParamsFromTBRInfo(PPM_ADD_REQUEST_PARAMS *p_add_params,
                                                PPSC_API_REQUEST_PARAM *p_request_param);

PPM_INT_STATUS PPM_nPVRAgent_SetPPSRecurrenceType(PPM_INT_PARAMS *p_int_params,
                                                     PPSC_API_REQUEST_PARAM *p_req_param);

PPM_INT_STATUS PPM_nPVRAgent_convertToPPSURI(PPM_INT_PARAMS *int_params);

PPM_INT_STATUS PPM_nPVRAgent_ParseTMSEventNotificationsPayload(void  *event_msg1,
                                                               uint32_t  msg_length,
                                                               PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *event_notifications);

#endif /* _PPM_NPVR_AGENT_CANCEL_ */
