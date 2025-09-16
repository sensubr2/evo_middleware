/*****************************************************************************
 *  Copyright (c) 2013  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_local_agent_param_util.h
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPS Local Agent param mapping (LPS to PPM and vice versa)
 *                        implementation.
 *
 ******************************************************************************/

#ifndef _PPM_LOCAL_AGENT_PARAM_UTIL_
#define _PPM_LOCAL_AGENT_PARAM_UTIL_

typedef enum {
    PPM_LA_MAP_INPUT_TYPE_NONE,
    PPM_LA_MAP_INPUT_TYPE_MSP_STATUS,
    PPM_LA_MAP_INPUT_TYPE_LAST
} PPM_LA_MAP_INPUT_TYPE;

typedef PPM_INT_STATUS (*PPM_LA_INT_STATUS_MAPPER) (uint32_t input);

typedef struct
{
    PPM_LA_MAP_INPUT_TYPE           input_type;
    PPM_LA_INT_STATUS_MAPPER        mapper_func;
} PPM_LA_INT_STATUS_MAPPER_TABLE;

/* @brief : Maps XTV record type to PPM reminder type */
PPM_API_RECORD_NOTIFICATION_TYPE PPM_LA_MAP2_PPMRecordNotificationType(
                                XULONG                          record_type);

PPM_API_RECORD_REASON PPM_LA_MAP2_PPMRecordReasonType(
                                XULONG                          xrec_reason);

/* @brief : Maps XTV reminder type to PPM reminder type */
PPM_API_REMINDER_NOTIFICATION_TYPE PPM_LA_MAP2_PPMReminderNotificationType(
                                XULONG                          reminder_type);

/* @brief : Maps LPS planner property changed notification, to PPM type */
PPM_API_PROPERTY_CHANGED PPM_LA_MAP2_PPMPropertyChangedNotificationType(
                                XULONG                          property_changed);

/* @brief : Maps XTV update type to PPM update type */
PPM_API_UPDATE_NOTIFICATION_TYPE PPM_LA_MAP2_PPMUpdateNotificationType(
                                XULONG                          update_type);

/* @brief : PPM_LA_MAP2_PPMRequestStatus */
PPM_INT_STATUS PPM_LA_MAP2_PPMRequestStatus(
                                XTV_BOOKING_STATUS              booking_status);

/* @brief : Map XTV Booking status to PPM request status */
PPM_INT_STATUS PPM_LA_GetXTVBookingType(
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE               *xtv_booking_type);

/* @brief : Map XTV Booking type to PPM booking type */
PPM_API_BOOKING_TYPE PPM_LA_MAP2_PPMBookingType(
                                XTV_BOOKING_TYPE                xtv_booking_type);

/* @brief : Map XTV Booking type to PPM booking strategy */
PPM_API_BOOKING_STRATEGY PPM_LA_MAP2_PPMBookingStrategy(
                                XTV_BOOKING_TYPE                xtv_booking_type);

/* @brief : Map XTV Booking type to PPM booking recurrence */
PPM_API_BOOKING_RECURRENCE PPM_LA_MAP2_PPMBookingRecurrence(
                                XTV_BOOKING_TYPE                xtv_booking_type);

/* @brief : Maps PPM Caqncellation type to XTV cancellation type */
XTV_EVENT_CANCEL_OPTION PPM_LA_MAP2_XTVCancelOption(
                                PPM_API_CANCELLATION_TYPE       ppm_cancel_type);

PPM_INT_STATUS PPM_LA_MAP2_PPMIntStatus(
                                PPM_LA_MAP_INPUT_TYPE           input_type,
                                uint32_t                        input_value);

MEDIA_SESSION_TYPE PPM_LA_MAP2_MSPSessionType(
                                PPM_API_SESSION_TYPE   ppm_session_type, PPM_INT_PARAMS *init_params);

uint32_t PPM_LA_MAP2_MSPConfigInfo(
                                PPM_API_SESSION_CONFIG_INFO     ppm_config_info);

PPM_API_SESSION_START_TYPE PPM_LA_MAP2_MSPSessionStartType(
                                PPM_API_SESSION_START_TYPE      ppm_session_start_type);

MEDIA_SESSION_QUEUE_OPTION PPM_LA_MAP2_MSPQueueOptionType(
                                PPM_API_SESSION_QUEUE_OPTION    ppm_queue_option);

PPM_INT_STATUS PPM_LA_INT_MAP_MSPStatus(MSP_STATUS msp_status);

#endif /* _PPM_LOCAL_AGENT_PARAM_UTIL_ */
