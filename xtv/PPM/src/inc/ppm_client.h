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
*  Task/Module Name    : PPM request handling file.
*  File Name           : ppm_client.h
*  Author              : ShrinivasK
*  Originated          :
*
*  Description         : PPM client event notification interfaces.
*
******************************************************************************/

#ifndef _PPM_CLIENT_H_
#define _PPM_CLIENT_H_


/* @brief : Notify planner record event to all registered PPM clients. */
void PPM_NotifyRecordEvent(unsigned char                       *content_identifier,
                           PPM_API_RECORD_NOTIFICATION_TYPE     rec_notification_type,
                           PPM_API_RECORD_REASON                rec_reason);

/* @brief : Notify planner update event to all registered PPM clients. */
void PPM_NotifyUpdateEvent(
                        unsigned char                          *content_identifier,
                        PPM_API_UPDATE_NOTIFICATION_INFO       *event_notification_info);

/* @brief : Notify planner reminder to all registered PPM clients. */
void PPM_NotifyReminderEvent(
                        unsigned char                          *content_identifier,
                        PPM_API_REMINDER_NOTIFICATION_TYPE      rem_notification_type);

/* @brief : Notify session events to all registered PPM clients */
void PPM_NotifySessionEvent(
                        PPM_API_SESSION_STATUS_PAYLOAD         *session_payload);

#endif
