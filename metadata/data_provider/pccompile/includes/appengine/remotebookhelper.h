/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Remote Booking module                               *
*  File Name           :  Remotebookhelper.h                                  *
*  Author              :  ChinnusamyR                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  to deal with XTVEIM AppEngine for booking requests  *
*                         from remote sources, currently EMM and              *
*                         Companion Device                                    *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#ifndef _REMOTEBOOKHELPER_H
#define _REMOTEBOOKHELPER_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/***********Defines************************************************************/
/* Max Booking Event Type Including XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD*/
#define MAX_XTV_BOOKING_TYPE (XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD + 1)

/***********Enums**************************************************************/

/***********Structures*********************************************************/

typedef struct _REMOTE_BOOKING_INFO
{
    XTV_BOOKABLE_EVENT *bookable_event;
    XTV_EVENT_BOOKING_OPTION *booking_option;
    REMOTE_BOOKING_CONFIG_PARAMS *config_params;
    /* series id needs to assign properly for validation to do series booking
     */
    USHORT  series_id;
}REMOTE_BOOKING_INFO;

/*********************External Functions declarations**************************/

/*******************************************************************************
 *  Function Name   : REMOTEBOOKHELPER_EventBooking
 *  Description     : To do the common functionalities for the booking requests
 *                    from remotely
 *
 *  Parameters      : _in_ rem_book_info
 *                    _out_ remote_booking_status: status with specified reason
 *                    _out_ booked_xtv_event_loc
 *
 *  Returns         : Returns XSTATUS as it is from XTVEIM for booking request
 ******************************************************************************/
XSTATUS REMOTEBOOKHELPER_EventBooking(_in_ REMOTE_BOOKING_INFO *rem_book_info,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status,
    _out_ LOCATOR *booked_xtv_event_loc);

/*******************************************************************************
 *  Function Name   : REMOTEBOOKHELPER_CancelBooking
 *  Description     : To do the common functionalities for cancelling the booking
 *                    from remotely
 *
 *  Parameters      : _in_ *xtv_event_locator
 *                    _in_ cancel_option
 *
 *  Returns         : Returns XSTATUS as it is from XTVEIM for cancelling request
 ******************************************************************************/
XSTATUS REMOTEBOOKHELPER_CancelBooking(_in_ LOCATOR *xtv_event_locator,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option);

/*******************************************************************************
 *  Function Name   : REMOTEBOOKHELPER_CheckRemoteDeletionAllowed
 *  Description     : This function is used to validate the given event to be
 *                    deleted or not from remotely
 *
 *  Parameters      : _in_ *xtv_event_locator
 *                    _in_ is_lock_check_required
 *
 *  Returns         : Returns XSTATUS
 ******************************************************************************/
XSTATUS REMOTEBOOKHELPER_CheckRemoteDeletionAllowed (_in_ LOCATOR *xtv_event_loc,
    _in_ BOOLEAN is_lock_check_required);

#endif /* _REMOTEBOOKHELPER_H */

