/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_dp.h
 *       Author       : chinnur,
 *       Created      : 10/14/2014 02:50:07 PM
 *       Originated   :
 *       Description  : Query module for DB Planner
 *
 **************************************************************************************/

#ifndef _PPM_DP_H_
#define _PPM_DP_H_

/* Number of DP property mappings */
#define PPM_DP_PROCESS_TWO_PROP                             (2)
#define PPM_DP_PROCESS_THREE_PROP                           (3)
#define PPM_DP_PROCESS_FOUR_PROP                            (4)
#define PPM_DP_PROCESS_FIVE_PROP                            (5)

#define PPM_DP_WHERE_QUERY_BUFFER_LENGTH                    256

/*!
 *  To convert STATUS from one component to other component STATUS
 */
#define SYSTEM_STATUS_TO_PPM_INT_STATUS(_X_) \
            SYSTEM_STATUS_IS_OK(_X_) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK

#define IS_LOCATOR_TYPE_DVB_EVENT(loc_type)    ((loc_type == LOCATOR_TYPE_DVB_EVENT) \
                                                || (loc_type == LOCATOR_TYPE_DVB_REF_EVENT) \
                                                || (loc_type == LOCATOR_TYPE_DVB_TS_EVENT))

#define IS_LOCATOR_TYPE_XTV_EVENT(loc_type)    ((loc_type == LOCATOR_TYPE_XTV_EVENT))

typedef struct _PPM_REMINDER_CONTENT_BASIC_PROPS
{
    ULONG reminde_status; /* EMD_PLANNER_PROP_XTV_EVENT_STATUS */
    ULONG booking_type; /* EMD_PLANNER_PROP_BOOKING_TYPE */
    ULONG start_time; /* EMD_PLANNER_PROP_EVENT_START_TIME */
    ULONG duration; /* EMD_PLANNER_PROP_DURATION */
    BOOLEAN is_reminder_shown; /* EMD_PLANNER_PROP_IS_REMINDER_SHOWN */
    BOOLEAN reminder_strategy; /* EMD_PLANNER_PROP_STRATEGY_REMIND */
    BOOLEAN is_auto_tune; /* EMD_PLANNER_PROP_IS_AUTO_TUNE */
}PPM_REMINDER_CONTENT_BASIC_PROPS;

/* \brief Retrieves PPM booking type for given program id */
PPM_INT_STATUS PPM_DP_GetBookingTypeByProgID(ULONG prog_id, PPM_API_BOOKING_TYPE *booking_type,
    PPM_API_BOOKING_STRATEGY *booking_strategy, PPM_API_BOOKING_RECURRENCE *recurrence);

/* \brief Retrieves ScheduleInstance ID for given program id */
PPM_INT_STATUS PPM_DP_GetScheduleInstanceIdByProgID(ULONG prog_id, uint8_t *content_identifier);

/* \brief Gives reminder content basic properties from EvoDB */
PPM_INT_STATUS PPM_DP_GetReminderContentBasicProps(ULONG prog_id,
    PPM_REMINDER_CONTENT_BASIC_PROPS *rem_basic_props);

/* \brief To check the event is RB */
PPM_INT_STATUS PPM_DP_IsRBEvent(ULONG prog_id, BOOLEAN *is_rb_event);

/* \brief Updates content properties in EvoDB and in local target if requires */
PPM_INT_STATUS PPM_DP_UpdateContentProperties(ULONG program_id, DBP_CONTENT_PROPERTY *update_prop,
    ULONG num_of_properties, PPM_API_TARGET_TYPE ppm_target_type);

/* \brief Gives program id for given Event locator */
PPM_INT_STATUS PPM_DP_GetProgIDFromDVBLocator(LOCATOR *dvb_event_locator,
    uint32_t *prog_id);

/* \brief Gives program id for given PPM pamars (internally uses event locator & start time) */
PPM_INT_STATUS PPM_DP_GetProgIDFromReqParams(PPM_INT_PARAMS *int_params,
    uint32_t *prog_id);

/* \brief Gives program id for which reminder should be notified firt to application */
PPM_INT_STATUS PPM_DP_GetFirstValidReminder(ULONG *program_id);

/* \brief Gives program id for which reminder should be deleted immediately from planner after expiry */
PPM_INT_STATUS PPM_DP_GetFirstExpiredEvent(ULONG *program_id);

/* brief updating the show or hide event from the planner according to the property update*/
PPM_INT_STATUS PPM_DP_SetPlannerShowProp(
                                DBP_CONTENT_ELEMENT            *content_element,
                                uint32_t                        show);

/* brief Gives number value (i.e.,prog id) for the filters event ref and start time */
PPM_INT_STATUS PPM_DP_GetNumberPropertiesByEvtRefAndTime(
                                            _in_ LOCATOR                        *dvb_loc,
                                            _in_ ULONG                          time_val,
                                            _in_ EMD_PLANNER_PROP               *pvr_prop_list,
                                            _in_ USHORT                         *no_of_properties,
                                            _out_ ULONG                         *int_result_list);

/* \brief Get content identifier given the prog_id */
PPM_INT_STATUS PPM_DP_GetPVRContentIdentifier(
                                uint32_t                        prog_id,
                                uint8_t                        *content_identifier);

/* \brief Get cache db prog id given the PPS uri */
PPM_INT_STATUS PPM_DP_GetProgIDFromPPSUri(
                                _in_ uint8_t                   *uri,
                                _out_ uint32_t                 *prog_id);


#endif

