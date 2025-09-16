/*****************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_la_msp_param_util.h
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent param mapping (MSP to PPM and vice versa)
 *                        implementation.
 *
 ******************************************************************************/
#ifndef __PPM_LA_MSP_PARAM_UTIL_H__
#define __PPM_LA_MSP_PARAM_UTIL_H__

typedef enum {
    PPM_LA_MAP_INPUT_TYPE_NONE,
    PPM_LA_MAP_INPUT_TYPE_MSP_STATUS,
    PPM_LA_MAP_INPUT_TYPE_LAST
} PPM_LA_MAP_INPUT_TYPE;


/* @brief : Get Session control params from ppm internal param */
PPM_INT_STATUS PPM_LA_MSP_UTIL_GetSessionControlParam(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_SESSION_CONTROL_DATA   *session_control);

PPM_INT_STATUS PPM_LA_MSP_UTIL_GetSessionHandle(
                                unsigned char                  *content_identifier,
                                MEDIA_SESSION_HANDLE           *session_handle);

/* @brief : Map PPM Session type to MSP Session type */
MEDIA_SESSION_TYPE PPM_LA_MAP2_MSPSessionType(
                                PPM_API_SESSION_TYPE            ppm_session_type);

PPM_API_SESSION_TYPE PPM_LA_MAP2_PPMSessionType(
                                MEDIA_SESSION_TYPE              msp_session_type);

/* @brief : Map PPM Session config info to MSP Session config info */
uint32_t PPM_LA_MAP2_MSPConfigInfo(
                                PPM_API_SESSION_CONFIG_INFO     ppm_config_info);

/* @brief : Map PPM Session config info to MSP Session config info */
uint32_t PPM_LA_MAP2_MSPSessionStartType(
                                PPM_API_SESSION_START_TYPE      ppm_session_start_type);

/* @brief : Map PPM Session queue option to MSP Session queue option */
MEDIA_SESSION_QUEUE_OPTION PPM_LA_MAP2_MSPQueueOptionType(
                                PPM_API_SESSION_QUEUE_OPTION    ppm_queue_option);

/* @brief : Map MSP Session notification reason to PPM Session notification reason */
PPM_API_SESSION_NOTIFICATION_REASON PPM_LA_MAP2_PPMSessionNotificationType(
                                MSP_NOTIFY_REASON               msp_notification_reason);

MEDIA_SESSION_START_OPTION PPM_LA_MSP_UTIL_MAP2_MSPStartOption(
                                PPM_API_SESSION_START_OPTION    ppm_start_option);

MEDIA_SESSION_SUSPEND_REASON PPM_LA_MSP_UTIL_MAP2_MSPSuspendReason(
                                PPM_API_SESSION_SUSPEND_REASON  ppm_suspend_reason);

MEDIA_SESSION_DESTROY_OPTION PPM_LA_MSP_UTIL_MAP2_MSPDestroyOption(
                                PPM_API_SESSION_STOP_OPTION     ppm_stop_option);
PPM_INT_STATUS PPM_LA_INT_MAP_MSPStatus(MSP_STATUS msp_status);

#endif
