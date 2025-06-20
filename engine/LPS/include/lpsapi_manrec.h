/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_manrec.h
 *  \brief LPS MANUAL RECORD MODULE.
 *
 *  Interfaces for accessing the manual record module
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_MANREC_H_
#define _LPSAPI_MANREC_H_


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

typedef enum _MANUAL_RECORD_FREQUENCY
{
    MANUAL_RECORD_FREQUENCY_ONCE                = 0,
    MANUAL_RECORD_FREQUENCY_WEEKLY              = 1,
    MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY    = 2,
    MANUAL_RECORD_FREQUENCY_SUNDAY_TO_THURSDAY  = 3,
    MANUAL_RECORD_FREQUENCY_DAILY               = 4,
    MANUAL_RECORD_FREQUENCY_WEEKEND             = 5,
    MANUAL_RECORD_FREQUENCY_SELECT_DAYS         = 6
} MANUAL_RECORD_FREQUENCY;

typedef enum _MANUAL_RECORD_FREQUENCY_WEEKLY_DAY
{
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SUNDAY       = 0,
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_MONDAY       = 1,
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_TUESDAY      = 2,
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_WEDNESDAY    = 3,
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_THURSDAY     = 4,
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_FRIDAY       = 5,
    MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SATURDAY     = 6
} MANUAL_RECORD_FREQUENCY_WEEKLY_DAY ;

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/*! \brief To Book the Once Manual Record
 *
 *  \param[in] *bookable_info
 *  \param[in] *xtv_booking_option
 *  \param[out] *xtv_event_loc
 *  \param[out] *booking_state
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_ManrecBookOnceManualRecord(_in_ XTV_BOOKABLE_EVENT *bookable_info,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ LOCATOR *xtv_event_loc,
    _out_ XTV_BOOKING_STATUS *booking_state);

/*! \brief To Book the Recurrance Manual Record
 *
 *  \param[in] *service_locator
 *  \param[in] *xtv_booking_option
 *  \param[out] *booking_state
 *  \param[out] *xtv_collection_info
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_ManrecBookRecurranceManualRecord(_in_ LOCATOR *service_locator,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ XTV_BOOKING_STATUS *booking_state,
    _out_ XTV_COLLECTION_INFO  *xtv_collection_info);

/*! \brief API will return the Frequency of manual Record from crid
 *
 *  \param[in] *crid
 *  \param[out] *manual_record_frequency
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_ManrecGetManualRecordFrequency(_in_ UBYTE *crid,
    _out_ XULONG *manual_record_frequency);

#endif /* _LPSAPI_MANREC_H_*/

