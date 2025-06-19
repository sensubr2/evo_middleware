/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_manrec.h
 *  \brief LPS Manual recording.
 *
 *  Internal interfaces to LPS manual recording Module
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_MANREC_H_
#define _LPS_MANREC_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
 
/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define INVALID_UTC_BOOKING_TIME_OFFSET (0x7FFFFFFFL)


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

/*********************************************************************/
/* Function: LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid      */
/*                                                                   */
/* Description: function will return the Frequency of manual Record  */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS    :  XSTATUS_OK  if success fully get                  */
/*                 the manual recordfreequency                       */
/*                                                                   */
/* Parameters:                                                       */
/*             _in_ XSIGNUP_HANDLE xsignup_handle                    */
/*             _out_ XULONG *manual_record_frequency                 */
/*                                                                   */
/*********************************************************************/
XSTATUS LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid(
    _in_ XSIGNUP_HANDLE xsignup_handle, _out_ XULONG *manual_record_frequency);

/*********************************************************************/
/* Function: LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid */
/*                                                                   */
/* Description: function will return service loc of manual Record    */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS    :  XSTATUS_OK  if success fully get                  */
/*                 the manual recordfreequency                       */
/*                                                                   */
/* Parameters:                                                       */
/*             _in_ XSIGNUP_HANDLE xsignup_handle                    */
/*             _out_ XULONG *manual_record_frequency                 */
/*                                                                   */
/*********************************************************************/
XSTATUS LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid(
    _in_ XSIGNUP_HANDLE *xsignup_handle, _out_ LOCATOR *srv_loc);

#endif /* _LPS_MANREC_H_ */

