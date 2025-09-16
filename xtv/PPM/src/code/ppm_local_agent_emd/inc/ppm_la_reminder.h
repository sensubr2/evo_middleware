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
 *       File Name    : ppm_la_reminder.h
 *       Author       : ChinnuR,
 *       Created      : 19/10/2014 12:24:20 PM
 *       Originated   :
 *       Description  : Reminder Notification handling
 *
 *******************************************************************************/

#ifndef __PPM_LA_REMINDER_H__
#define __PPM_LA_REMINDER_H__

/* Slot number for Reminder Cache list maintainting in PPM */
#define INVALID_SLOT_NUMBER (0xFF)

PPM_INT_STATUS PPM_LA_REMINDER_CreateReminderListToNotify(void);

/* Sets the auto tune timer for the reminder */
PPM_INT_STATUS PPM_LA_REMINER_SetXTVEventReminderInfo(ULONG program_id);

void PPM_LA_REMINDER_ClearAutoTuneInformation(ULONG program_id);

PPM_INT_STATUS PPM_LA_REMINDER_UpdateReminders(void);

PPM_INT_STATUS PPM_LA_REMINDER_SecondHandler(void);

void PPM_LA_REMINDER_NotifyReminders(void);

void PPM_LA_REMINDER_ClearReminderInformation(ULONG program_id);

PPM_INT_STATUS PPM_LA_REMINDER_CheckForReminderNotification(ULONG prog_id);

void PPM_LA_REMINDER_handleXTVReminderNotification(ULONG prog_id);

void PPM_LA_REMINDER_UpdateNextReminderEvent(void);

void PPM_LA_REMINDER_HandleSynchronization(ULONG psc_prog_id, ULONG x_prog_id);

void PPM_LA_REMINDER_ResendReminderNotification(void);

/* Completely clears the reminder list which has to be notified soon */
void PPM_LA_REMINDER_ClearReminderListToNotify(void);

#ifdef ACCEPT_REMINDER_BY_DEFAULT
PPM_INT_STATUS PPM_LA_REMINDER_HandleReminderAutoAcceptance(ULONG program_id);
#endif

/* @brief : Checks whether given program is already added into reminder list cache or not.  */
BOOLEAN PPM_LA_REMINDER_IsEventExistsInCache(ULONG program_id,USHORT *freeslot);

#endif /* __PPM_LA_REMINDER_H__ */

