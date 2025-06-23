/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_event.h
 *  \brief LPS events.
 *
 *  Interfaces to expose LPS events and payload corresponding to those events
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_EVENT_H_
#define _LPSAPI_EVENT_H_

#ifdef FEATURE_PPVR_SUPPORT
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
#define LPS_EVENT_MASK_ALL       (  (LPS_EV_XCONFLICT_NOTIFY)|(LPS_EV_XCATALOG_NOTIFY_PROGRAM)|\
                                    (LPS_EV_XCATALOG_NOTIFY_RECORD)|(LPS_EV_XCATALOG_NOTIFY_REMIND))

#define LPS_INVALID_CLIENT_ID    0x00000000UL

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */
/*! \brief Function pointer for the handler to handle XTV notifications from the
 *  context the component(AppEngine/PPM) who is interested in LPS services
 *
 *  \param payload Payload information.
 *  \retval OK if event handle as expected else ERROR
 */
typedef STATUS (* LPS_XTVNOTIFICATIONHANDLER)(void *payload, BOOLEAN is_propagate);
typedef ULONG LPS_CLIENT_ID;

/*******************************************************************************
 *                            Typedef Enums                                    *
 ***************************************************************************** */
/*! \brief Source and group for which notification triggered from XTV
 */
typedef enum _LPS_XTV_NOTIFICATION_SOURCE
{
    NOTIFICATION_SOURCE_XCATALOG_PROGRAM = 0,
    NOTIFICATION_SOURCE_XCATALOG_RECORD = 1,
    NOTIFICATION_SOURCE_XCATALOG_REMINDER = 2,
    NOTIFICATION_SOURCE_XCONFLICT = 3,
    NOTIFICATION_SOURCE_XSIGNUP = 4
}LPS_XTV_NOTIFICATION_SOURCE;

/*! \brief LPS Events are generated after processing the XCATALOG/XRCM notifiations
 * in handler function, those events will be identified in client(AppEngine/PPM)
 * for further processing if required.
 * The possible LPS Events are identified as below
 */
typedef enum _LPS_EVENT
{
    LPS_EV_NONE = 0,
    /*To idenify conflicts with payload LPS_NOTIFY_CONFLICT_PAYLOAD*/
    LPS_EV_XCONFLICT_NOTIFY = 0x00000001,
    /*To idenify updates in catalog item with payload LPS_NOTIFY_PROGRAM_PAYLOAD*/
    LPS_EV_XCATALOG_NOTIFY_PROGRAM = 0x00000002,
    /*To idenify Recording events with payload LPS_NOTIFY_RECORD_PAYLOAD*/
    LPS_EV_XCATALOG_NOTIFY_RECORD =  0x00000004,
    /*To idenify reminder events with payload LPS_NOTIFY_REMINDER_PAYLOAD*/
    LPS_EV_XCATALOG_NOTIFY_REMIND = 0x00000008
}LPS_EVENT;


/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */
/*! \brief Structrue for payload to notify the XTV RCM events to the component
 * (AppEngine/PPM)who is registered callback for getting
 */
typedef struct _LPS_XRCM_NOTIFICATION_PAYLOAD
{
    XNOTIFY_PAYLOAD xtv_payload;
    XRCM_CONFLICT_TYPE conflict_type;
}LPS_XRCM_NOTIFICATION_PAYLOAD;

/*! \brief Structrue for payload to notify the XTV events as it is addiionally
 * with LPS handler to the component(AppEngine/PPM)who is registered callback
 * for getting
 *
 * \note this notification mainly required for getting the context of the component
 * who is interested in LPS services
 */
#ifdef FEATURE_PPVR_SUPPORT

typedef struct _LPS_XTV_NOTIFY_PARAMS
{
    /*this handler shall invoke from the context of component who is interested
     * in LPS services */
    LPS_XTV_NOTIFICATION_SOURCE notification_source;
    union
    {
        /* notify params as it is from PVR DB */
        DBP_NOTIFY_PL pl;
        LPS_XRCM_NOTIFICATION_PAYLOAD conflict_payload;
    }payload;
    /*this handler shall invoke from the context of component who is interested
     * in LPS services */
    ULONG extra_data[1]; /*Space for extra data. For now this will be used to carry transcode_id for transcode notifications*/
    LPS_XTVNOTIFICATIONHANDLER handlerFunc;
}LPS_XTV_NOTIFY_PARAMS;

#else

typedef struct _LPS_XTV_NOTIFY_PARAMS
{
    /*this handler shall invoke from the context of component who is interested
     * in LPS services */
    LPS_XTV_NOTIFICATION_SOURCE notification_source;
    union
    {
        /*notify params as it is from XTV*/
        XNOTIFY_PAYLOAD xtv_payload;
        LPS_XRCM_NOTIFICATION_PAYLOAD conflict_payload;
    }payload;
    /*this handler shall invoke from the context of component who is interested
     * in LPS services */
    ULONG extra_data[1]; /*Space for extra data. For now this will be used to carry transcode_id for transcode notifications*/
    LPS_XTVNOTIFICATIONHANDLER handlerFunc;
}LPS_XTV_NOTIFY_PARAMS;

#endif /* FEATURE_PPVR_SUPPORT */

/*! \brief Structrue for payload generated after processing
 * E_XRCM_NOTIFY_CONFLICT_xxxx events of XTV
 */
typedef struct  _LPS_NOTIFY_CONFLICT_PAYLOAD
{
    XNOTIFY_TYPE notify_type;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XTV_CONFLICT_TYPE conflict_type;
    XULONG conflict_reason;
}LPS_NOTIFY_CONFLICT_PAYLOAD;

/*! \brief Structrue for payload generated after processing
 * E_XCATALOG_NOTIFY_PROGRAM_xxxx (ADDED/DELETED/UPDATED) events of XTV
 */
typedef struct _LPS_NOTIFY_PROGRAM_PAYLOAD
{
    LOCATOR xtv_locator;
    XULONG notification_reason;
    XULONG pl_extra_data[1];
    union
    {
        XTV_BOOKING_TYPE booking_type;
        XULONG xproperty_type;
    }extra_data;
}LPS_NOTIFY_PROGRAM_PAYLOAD;

/*! \brief Structrue for payload generated after processing
 * E_XCATALOG_NOTIFY_PROGRAM_RECORD_xxxx events of XTV
 */
typedef struct _LPS_NOTIFY_RECORD_PAYLOAD
{
    LOCATOR xtv_locator;
    XULONG notification_reason;
    union
    {
        XULONG record_failure_reason;
    }extra_data;
}LPS_NOTIFY_RECORD_PAYLOAD;

/*! \brief Structrue for payload generated after processing
 * E_XCATALOG_NOTIFY_PROGRAM_REMINDER events of XTV
 */
typedef struct _LPS_NOTIFY_REMINDER_PAYLOAD
{
    LOCATOR xtv_locator;
    XULONG reminder_type;
}LPS_NOTIFY_REMINDER_PAYLOAD;

/*! \brief Structrue for payload generated after processing
 * E_XCATALOG_NOTIFY_PROGRAM_xxxx (ADDED/DELETED/UPDATED) events of XTV
 */
typedef struct _LPS_EVENT_NOTIFY_PAYLOAD
{
    LPS_EVENT lps_event_id;
    union
    {
        LPS_NOTIFY_CONFLICT_PAYLOAD conflict_payload;
        LPS_NOTIFY_PROGRAM_PAYLOAD prog_payload;
        LPS_NOTIFY_RECORD_PAYLOAD rec_payload;
        LPS_NOTIFY_REMINDER_PAYLOAD rem_payload;
    }payload;
}LPS_EVENT_NOTIFY_PAYLOAD;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */


/*! \brief Function pointer for callback to notify XTV notifications to component
 * (AppEngine/PPM) who is interested in LPS services
 *
 *  \param notify_params: payload informaion with LPS handler
 *  \retval OK if self posting done successfully else ERROR
 */
typedef STATUS (* LPS_XTVNotificationFun) (LPS_XTV_NOTIFY_PARAMS *notify_params);

/*! \brief memorizes the callback funtion to notify the XTV notifications when
 *  received from XTV
 *
 *  \param clbkFunc: function pointer for the callback
 *  \retval OK if success else ERROR
 */
void LPS_API_RegisterXTVEventNotificationClBk (_in_ LPS_XTVNotificationFun clbkFunc);

/*! \brief Function pointer for callback to notify LPS events to component
 * (AppEngine/PPM) who is interested in LPS services
 *
 *  \param lps_client_id: The id of the client to whom event notified
 *  \param event: any of the values from LPS_EVENT
 *  \param payload: payload informaions based on the event
 *  \retval OK if success else ERROR
 */
typedef STATUS (*LPS_NotifyLPSEventFun)(_in_ LPS_CLIENT_ID lps_client_id,
    _in_ LPS_EVENT_NOTIFY_PAYLOAD *payload, _in_ BOOLEAN is_propagate);

/*! \brief memorizes the callback funtion to notify the newly generated LPS
 *  notifications after processing the XTV notifications
 *
 *  \param clbkFunc: function pointer for the callback
 *  \param lps_client_id: client ID with which with callback function has to be
 *                        registeredClientList
 *  \param event_mask: event_mask for which callback function has to be triggered.
 *  \retval OK if success else ERROR
 */
void LPS_API_RegisterLPSEventNotificationClBk(_in_ LPS_CLIENT_ID lps_client_id,
    _in_ ULONG event_mask, _in_ LPS_NotifyLPSEventFun clbkFunc);

/*! \brief Adds new client in list. Generates & returns the unique client identifier to user
 *  \param client_name: client's unique name
 *  \param lps_client_id: reference of client_id which will be generated  and returned by LPS
 *  \retval OK if success else ERROR
 */
STATUS LPS_API_AddClient (_in_ UBYTE *client_name, _out_ LPS_CLIENT_ID *lps_client_id);

/*! \brief Removes the client from list.
 *  \param lps_client_id: The id of client to delete
 *  \retval OK if success else ERROR
 */
STATUS LPS_API_RemoveClient (_in_ LPS_CLIENT_ID lps_client_id);

#ifdef FEATURE_PPVR_SUPPORT

void PVRDBPNotificationClBk(DBC_CLIENT_HANDLE   client_handle,
                            uint32_t            event,
                            void *              payload);

#endif /* FEATURE_PPVR_SUPPORT */


/*! \brief Resend all active reminder notifications to application.
 *  \param start_monitor: TRUE to Resend the active notification
 *                        FALSE is currently not handled, as the application is not active
 *  \retval OK if success else ERROR
 */
STATUS LPS_API_MonitorReminderNotification(_in_ BOOLEAN start_monitor);

#endif /* _LPSAPI_EVENT_H_ */

