/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_series.h
 *  \brief LPS Series booking module.
 *
 *  Interfaces to LPS Series booking Module
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_SERIES_H_
#define _LPSAPI_SERIES_H_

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

/*! \brief This API will do the series booking. The first event has to be booked explictly 
 *            and then pass the locator to this API, it will book the entire series.
 *
 *  \param[in] *xtv_event_locator
 *  \param[out] *signup_id - Once series booking done, signup will be returned
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSeriesBookSeries(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id);

/*! \brief Delete the series depending upon the cancel option
 *
 *  \param[in] signup_id or series_id
 *  \param[in] cancel_option
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option);

/*! \brief This APi merge the event to the series
 *
 *  \param[in] *xtv_evt_locator
 *  \param[in_out] *signup_id
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSeriesMergeEventToSignup (_in_ LOCATOR *xtv_evt_locator,
    _in_out_ XSIGNUP_ID *signup_id);

/*! \brief Delete the series depending upon the cancel option
 *
 *  \param[in] group_locator
 *  \param[in] cancel_option_info
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSeriesDeleteSeriesEx(_in_ LOCATOR *group_locator,
    _in_ XTV_CANCEL_OPTION_INFO *cancel_option_info);

#endif /* _LPSAPI_SERIES_H_ */

