/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Util interfaces prototypes
*  File Name           : local_agent_param_map.h
*  Author              : Ashwin Nagaraja
*  Originated          :
*
*  Description         : PPM LPS agent interface
*
******************************************************************************/

#ifndef _PPM_LOCAL_AGENT_PARAM_MAP_H_
#define _PPM_LOCAL_AGENT_PARAM_MAP_H_

/* @brief : PPM Local Agent internal structure to hold booking info for */
/*          dvb event, and ip event booking.                            */
typedef struct _PPM_LOCAL_AGENT_EVENT_BOOKING_INFO
{
    XTV_EVENT_BOOKING_OPTION xtv_booking_option;
    union
    {
        XTV_BOOKABLE_EVENT      dvb_event_info;
        IP_EVENT                ip_event_info;
    } info;
} PPM_LOCAL_AGENT_EVENT_BOOKING_INFO;

/* @brief : PPM Local Agent internal structure to hold planner item     */
/*          planner item could be booked event / booked group event.    */
typedef struct _PPM_LOCAL_CONTENT
{
    /*transcode_id is depricated beacause instead of using the transcode_id,
    now onwards using the transcode content identifier as content_identifier*/
    uint32_t transcode_id;
    LOCATOR_TYPE locator_type;
    union
    {
        LOCATOR                 locator;
        XSIGNUP_ID              signup_id;
    } identifier;
} PPM_LOCAL_CONTENT;

/* @brief : PPM Local Agent internal structure to hold planner item     */
/*          KEEP property update info.                                  */
typedef struct _PPM_LOCAL_AGENT_UPDATE_INFO
{
    PPM_LOCAL_CONTENT           local_content;
    BOOLEAN                     lock_option;
} PPM_LOCAL_AGENT_UPDATE_INFO;

/* @brief : PPM Local Agent internal structure to hold planner item     */
/*          cancel / delete info.                                       */
typedef struct _PPM_LOCAL_AGENT_CANCEL_INFO
{
    PPM_LOCAL_CONTENT           local_content;
    XTV_EVENT_CANCEL_OPTION     xtv_event_cancel_option;
} PPM_LOCAL_AGENT_CANCEL_INFO;

/* @brief : Get booking info from PPM request params. */
PPM_INT_STATUS LocalAgent_GetBookingParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_AGENT_EVENT_BOOKING_INFO  *booking_info);

/* @brief : Get session start / create info params from PPM request params. */
PPM_INT_STATUS LocalAgent_GetSessionParams(
                                PPM_INT_PARAMS                 *int_params,
                                XPROGRAM_ID                     xprogram_id,
                                void                           *session_init_info);     /* SESSION_INIT_INFO */

/* @brief : Get XTV event cancellation info from PPM request params. */
PPM_INT_STATUS LocalAgent_GetXTVEvent_CancellationParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_AGENT_CANCEL_INFO    *cancel_info);

/* @brief : Get UPDATE booking type / strategy change info from PPM request params. */
PPM_INT_STATUS LocalAgent_GetUpdateBookingStrategyChangeParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_UPDATE_TYPE    *update_type);

/* @brief : Get KEEP property update info from PPM request params. */
PPM_INT_STATUS LocalAgent_GetUpdateKeepPropParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_AGENT_UPDATE_INFO    *update_info);

/* @brief : Get planner event fully viewed update info from PPM request params */
PPM_INT_STATUS LocalAgent_GetUpdateViewStatusParams(
                                PPM_INT_PARAMS                 *int_params,
                                LOCATOR                        *xtv_event_loc,
                                XBOOL                          *view_status);

/* @brief : Get last viewed position update info from PPM request params */
PPM_INT_STATUS LocalAgent_GetUpdateViewPositionParams(
                                PPM_INT_PARAMS                 *int_params,
                                LOCATOR                        *xtv_event_loc,
                                XULONG                         *playback_position);

/* @brief : Get Auto tune options info from PPM request params */
PPM_INT_STATUS LocalAgent_GetAutoTuneOptionParams(
                                PPM_INT_PARAMS                 *int_params,
                                LOCATOR                        *locator,
                                bool                           *is_auto_tune);

/* @brief : Get reminder accpeted info from PPM request params */
PPM_INT_STATUS LocalAgent_GetReminderAcceptedParams(
                                    PPM_INT_PARAMS      *int_params,
                                    LOCATOR             *locator,
                                    bool                *is_reminder_accepted);

/* @brief : Get collection title / series name update info from PPM request params */
PPM_INT_STATUS LocalAgent_GetUpdateCollectionTitleParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_CONTENT              *local_content,
                                XUCHAR                         *series_name);

/* @brief : Get max collection events (count) update info from PPM request params */
PPM_INT_STATUS LocalAgent_GetUpdateMaxEventsParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_CONTENT              *local_content,
                                ULONG                          *max_events);

PPM_INT_STATUS LocalAgent_GetBookmarkParams(
                                PPM_INT_PARAMS                   *int_params,
                                PPM_LOCAL_CONTENT                *local_content,
                                PPM_API_BOOKMARK_OPERATION_INFO  *bookmark_info);

/* @brief : Check if given planner event is a part of recurrence TBR. */
PPM_INT_STATUS LocalAgent_IsManualRecurrenceRecordEvent(
                                LOCATOR                        *xtv_locator,
                                XSIGNUP_ID                     *signup_id);

/* @brief : Gets the xtv event locator for the given content identifier */
PPM_INT_STATUS LocalAgent_GetXTVLocatorFromContentIdentifier(
                                unsigned char                  *content_identifier,
                                LOCATOR                        *locator);

/*@brief : Get the xtv event locator for the given content identifier for the case save from RB,
 * Created a separate interface to fetch the locator information during the RB playback where we should 
 * refer only EVENT_REF,START_TIME,TEMP_BOOK,IS_DELET & not depends on IS_SHOW
 */
PPM_INT_STATUS LocalAgent_GetXTVLocatorFromContentIdentifierForSFRB(
                                unsigned char                  *content_identifier,
                                LOCATOR                        *locator);

/* @brief : Get purchase info from PPM request params */
PPM_INT_STATUS LocalAgent_GetPurchaseInfo(
                    PPM_INT_PARAMS                 *int_params,
                    LPS_BOOKING_PURCHASE_INFO      *purchase_info);

/* @brief : Get purchase auxiliary data from PPM request params */
PPM_INT_STATUS LocalAgent_GetPurchaseAuxiliaryData(
                    PPM_INT_PARAMS                 *int_params,
                    LPS_BOOKING_PURCHASE_INFO      *purchase_info);

/* @brief : Get DVB Service/Event/IP locator from content identifier */
PPM_INT_STATUS PPM_LA_GetSourceLocatorFromCI(
                                unsigned char                  *content_identifier,
                                LOCATOR                        *locator);

/* @brief : Get Series Transcode Signup Id from Transcode Id */
PPM_INT_STATUS LocalAgent_GetSeriesTranscodeSignupId(
                                _in_ XULONG transcode_id,
                                _out_ XSIGNUP_ID *trans_signup_id);

#endif /* _PPM_LOCAL_AGENT_PARAM_MAP_H_ */

