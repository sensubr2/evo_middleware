/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_xclient.h
 *  \brief LPS XCLIENT SERVICES.
 *
 *  This module is responsible for providing the services of XCLIENT modules
 *
 *  $$Author: $
 */

#ifndef _LPS_XCLIENT_H_
#define _LPS_XCLIENT_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
 
/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
 
 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
XSTATUS LPSXCLIENT_Add(_in_ XUCHAR * xtv_client_name,
    _out_ XCLIENT_ID *lps_xtv_client_id);

XSTATUS LPSXCLIENT_Delete(_in_ XCLIENT_ID lps_xtv_client_id);

XSTATUS LPSXCLIENT_Open(_in_ XCLIENT_ID lps_xtv_clientid,
        _in_ XCLIENT_NOTIFY_TYPE lps_xtv_client_notification_type,
        _in_ XCLIENT_notifyFUNC lps_xtv_client_notification_function);

XSTATUS LPSXCLIENT_Close(_in_ XCLIENT_ID lps_xtv_client_id);

XSTATUS LPSXCLIENT_IsOpen(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XBOOL *lps_xtv_client_is_open);

XSTATUS LPSXCLIENT_GetName(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XUCHAR *lps_xtv_client_name);

XSTATUS LPSXCLIENT_GetIdFromName(_in_ XUCHAR *lps_xtv_client_name,
        _out_ XCLIENT_ID *lps_xtv_client_id);

XSTATUS LPSXCLIENT_GetVersion(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XULONG *lps_xtv_client_version);

XSTATUS LPSXCLIENT_SetDefaultBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XULONG default_event_booking_priority);

XSTATUS LPSXCLIENT_GetDefaultBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *default_event_booking_priority);

XSTATUS LPSXCLIENT_SetMinBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _in_ XULONG min_event_booking_priority);

XSTATUS LPSXCLIENT_GetMinBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *min_event_booking_priority);

XSTATUS LPSXCLIENT_SetMaxBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XULONG max_event_booking_priority);

XSTATUS LPSXCLIENT_GetMaxBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *max_event_booking_priority);

XSTATUS LPSXCLIENT_SetGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _in_ XULONG xtv_notification_mask);

XSTATUS LPSXCLIENT_GetGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *xtv_notification_mask);

XSTATUS LPSXCLIENT_SetPrivateGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _in_ XULONG xtv_notification_mask);

XSTATUS LPSXCLIENT_GetPrivateGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *xtv_notification_mask);

XSTATUS LPSXCLIENT_SetDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XCDATA *xtv_app_data_cache);

XSTATUS LPSXCLIENT_GetDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XCDATA *xtv_app_data_cache);

XSTATUS LPSXCLIENT_SetExtendedDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XCDATA *xtv_app_data_cache);

XSTATUS LPSXCLIENT_GetExtendedDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XCDATA *xtv_app_data_cache);


#endif /* _LPS_XCLIENT_H_ */


