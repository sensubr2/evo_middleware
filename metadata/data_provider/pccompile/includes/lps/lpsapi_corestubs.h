/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_corestubs.c
 *  \brief CORE STUBS.
 *
 *  Interfaces to access the XMW util apis related to XLOCATOR
 *  This interface can be moved to common util under MW SERVICES/CORE to use
 *  across the components(like AppEngine/LPS)
 *
 *  $$Author: $
 *
 */

#ifndef _LPSAPI_CORESTUBS_H_
#define _LPSAPI_CORESTUBS_H_

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

/******************************************************************************
 *                            Typedef Structures                              *
 ******************************************************************************/

/*******************************************************************************
 *                          Public Function Prototypes                         *
 *******************************************************************************/
/*! brief Gets the Xlocator ip event from given ip event locator
  *
  * \param[in] : ip_event_loc
  * \param[out] : *ip_prog_loc
  *
  * \retVal : STATUS - OK
  */
STATUS APIXLocatorIPEventMake(_in_ IP_EVENT_LOC ip_event_loc, _out_ XLOCATOR_IP_PROGRAM* ip_prog_loc);

/*! brief Gets the Xlocator ip event from given ip event locator
  *
  * \param[in] : ip_event_loc
  * \param[out] : *ip_prog_loc
  *
  * \retVal : STATUS - OK
  */
STATUS APIXLocatorEventRead(_in_ const XLOCATOR_EVENT *p_xloc_event, XBOOL *p_valid_event_id,
    _out_ DVB_EVENT_REF *p_dvb_event_ref);

#ifdef FEATURE_IP_PDL
/*! brief Gets the ip event locator from given Xlocator ip event
  *
  * \param[in] : ip_prog_loc
  * \param[out] : *ip_event_loc
  *
  * \retVal : STATUS - OK
  */
STATUS APIXLocatorIPProgramRead(_in_ XLOCATOR_IP_PROGRAM* ip_prog_loc,
    _out_ IP_EVENT_LOC* ip_event_loc);
#endif /*FEATURE_IP_PDL*/

/*! brief Makes XLOCATOR event for given event ref
  *
  * \param[in] : valid_event_id
  * \param[in] : *p_dvb_event_ref
  * \param[in] : *p_xloc_event
  *
  * \retVal : STATUS - OK
  */
STATUS APIXLocatorEventMake(_in_ XBOOL valid_event_id, _in_ const DVB_EVENT_REF *p_dvb_event_ref,
    _out_ XLOCATOR_EVENT *p_xloc_event);
#endif /* _LPSAPI_CORESTUBS_H_ */

