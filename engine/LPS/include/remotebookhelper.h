/*******************************************************************************
 *            Copyright (c) 2014       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file remotebookhelper.h
 *  \brief Remote Booking module.
 *
 *  to deal with LPS book module for booking requests from remote sources,
 * currently EMM and Companion Device
 *
 *  \author Chinnusamy R
 *
 */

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
#define MAX_XTV_BOOKING_TYPE (XTV_BOOKING_TYPE_MAX)

/***********Enums**************************************************************/
typedef enum _REMOTE_BOOKING_SOURCE
{
    REMOTE_BOOKING_SOURCE_NONE,
    REMOTE_BOOKING_SOURCE_EMMG,
    REMOTE_BOOKING_SOURCE_COMPANION_DEVICE
} REMOTE_BOOKING_SOURCE;

/***********Structures*********************************************************/

/*
  * Introduced to handle remote booking requests based on project specific requirements
  *
  * For Example, Booking of IPPV event may be required for SRS requests and may not be required
  * for EMM booking requests
  */
typedef struct _REMOTE_BOOKING_CONFIG_PARAMS
{
    REMOTE_BOOKING_SOURCE   booking_source;
    USHORT                  xtv_commit_option;
    UBYTE                   ppv_event_allowed;
}REMOTE_BOOKING_CONFIG_PARAMS;

typedef struct _REMOTE_BOOKING_INFO
{
    XTV_BOOKABLE_EVENT *bookable_event;
    XTV_EVENT_BOOKING_OPTION *booking_option;
    REMOTE_BOOKING_CONFIG_PARAMS *config_params;
    /* series id needs to assign properly for validation to do series booking
     */
    USHORT  series_id;
}REMOTE_BOOKING_INFO;

typedef enum _REMOTE_DELETION_FAILURE_REASON
{
    REMOTE_DELETION_FAILURE_REASON_NONE                     = 0, /*Reason None*/
    REMOTE_DELETION_FAILURE_REASON_ITEM_LOCKED              = 1, /*Reason item currently locked by user*/
    REMOTE_DELETION_FAILURE_REASON_ITEM_CURRENTLY_PLAYING   = 2, /*Reason Item currently being played by user*/
    REMOTE_DELETION_FAILURE_REASON_ITEM_NOT_ALLOWED         = 3  /*Reason item not allowed by the system*/
}REMOTE_DELETION_FAILURE_REASON;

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
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option,
    _out_ REMOTE_DELETION_FAILURE_REASON *reason_code);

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
        _in_ BOOLEAN is_lock_check_required,
        _out_ REMOTE_DELETION_FAILURE_REASON *reason_code);

/*******************************************************************************
 *  Function Name   : REMOTEBOOKHELPER_IsCAPersonalBitSet
 *  Description     : This function is used to check if CA personla bit is set
 *
 *  Parameters      : _in_ region_block_index
 *                    _in_ region_bit_location
 *
 *  Returns         : Returns BOOLEAN
 ******************************************************************************/
BOOLEAN REMOTEBOOKHELPER_IsCAPersonalBitSet(_in_ UBYTE region_block_index,
                                            _in_ USHORT region_bit_location);

#endif /* _REMOTEBOOKHELPER_H */

