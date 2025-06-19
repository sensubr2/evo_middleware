/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_cse.h
 *  \brief LPS PRIME(CSE) RECORD MODULE.
 *
 *  Interfaces for accessing the PRIME Record module
 *
 *  \author Anto Pradiph
 *
 */

#ifndef _LPSAPI_CSE_H_
#define _LPSAPI_CSE_H_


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

  /*! \brief To Set the explicit booking property to PRIME Event
  *
  *  \param[in] *event_locator
  *
  *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
  */
XSTATUS LPS_API_CSE_SetExplictBooking(_in_ LOCATOR *event_locator);

 /*! \brief To Book the PRIME Record
 *
 *  \param[in] *service_locator
 *  \param[in] *xtv_booking_option
 *  \param[out] *booking_state
 *  \param[out] *xtv_collection_info
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_CSE_BookRecord(_in_ LOCATOR* service_locator,
      _in_ XTV_EVENT_BOOKING_OPTION*   xtv_booking_option, 
	  _out_ XTV_BOOKING_STATUS* booking_state, 
	  _out_ XTV_COLLECTION_INFO* xtv_collection_info);
	  
/*! \brief To delete the PRIME Record
 *
 *  \param[in] signup_id
 *  \param[in] cancel_option type : enum XTV_EVENT_CANCEL_OPTION
 
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */	  
XSTATUS LPS_API_CSE_DeleteRecord(_in_ XSIGNUP_ID signup_id,
      _in_ XTV_EVENT_CANCEL_OPTION cancel_option);	  
	  
/*! \brief To Update the PRIME Slot
 *
 *  \param[in] xtv_collection_info->signup_id
 *  \param[in] xtv_collection_info->SERVICE_REF
 *  \param[in] xtv_collection_info->start_time
 *  \param[in] xtv_collection_info->duration
 *  \param[in] xtv_collection_info->start_extension 
 *  \param[in] xtv_collection_info->end_extension  
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */	  
XSTATUS LPS_API_CSE_UpdateSignupCridStr( _in_out_ XTV_COLLECTION_INFO*       xtv_collection_info);
	  
#endif /* _LPSAPI_CSE_H_*/

