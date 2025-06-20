/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_event.h
 *  \brief LPS event handling.
 *
 *  Internal interfaces to event handling services of LPS
 *
 *  \author
 *
 */

#ifndef _LPS_EVENT_H_
#define _LPS_EVENT_H_

#ifdef FEATURE_PPVR_SUPPORT
#include "stdint.h"
#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
/* Currently AppEngine is the only one client to LPS, even PPM comes then
 * PPM only the client to LPS as of now
 */
#ifdef FEATURE_REMOTEDIAG_PANORAMA

#define LPS_MAX_CLIENTS               (2)

#else

#define LPS_MAX_CLIENTS               (2)

#endif

#define LPS_CLIENT_NAME_MAX_LENGTH    (16)


/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */
typedef struct {
    LPS_CLIENT_ID client_id;
    UBYTE client_name[LPS_CLIENT_NAME_MAX_LENGTH];
    ULONG event_mask;
    LPS_NotifyLPSEventFun f_notifyLPSEvents;
} LPS_CLIENT_t;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
STATUS LPSEVENT_XCatalogEventHandler(void *payload, BOOLEAN is_propagate_to_app);
STATUS LPSEVENT_XRCMEventHandler(void *payload, BOOLEAN is_propagate_to_app);
void LPSEVENT_NotifyLPSProgramEvents(LOCATOR *loc, XULONG notification_reason,
    XULONG extra_data, XULONG prop_type, BOOLEAN is_propagate);
void LPSEVENT_NotifyLPSRecordEvents(LOCATOR *loc, XULONG notification_reason,
    XULONG exra_data, BOOLEAN is_propagate, BOOLEAN is_push_srv);
STATUS LPSEVENT_NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *payload);
XSTATUS LPSEVENT_PSCServerNotificationClBk(_in_ XCLIENT_ID client_id,
    _in_ XCLIENT_notifyParams *notification_payload);
void LPSEVENT_ResetDeleteNotifiedToEPGFlag(void);

/*********************************************************************/
/* Function     : LPSEVENT_ResetUpdatedNotifiedToEPGFlag             */
/*                                                                   */
/* Description  : This function is to reset the flag which used to   */
/*                notify EPG when the first event updated of series  */
/*                                                                   */
/* Returns      : NONE                                               */
/*                                                                   */
/* Parameters   : NONE                                               */
/*                                                                   */
/*********************************************************************/
void LPSEVENT_ResetUpdatedNotifiedToEPGFlag(void);

void LPSEVENT_GetXTVLastDeletedEventInfo(_out_ XPROGRAM_ID *deleted_event_prog_id,
    _out_ LONG *deleted_event_booking_type);
STATUS LPSEVENT_SignupDBReadyClbk(void);

#ifdef FEATURE_PPVR_SUPPORT
STATUS LPSEVENT_NotifyXTVReminderToApp(DBP_NOTIFY_PL *pl);
#else
STATUS LPSEVENT_NotifyXTVReminderToApp(XNOTIFY_PAYLOAD *xtv_payload);
#endif

#endif /* _LPS_EVENT_H_ */

