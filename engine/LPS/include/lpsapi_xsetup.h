/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_xsetup.h
 *  \brief LPS XSETUP.
 *
 *  Interfaces for providing the XSETUP services to clients
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_XSETUP_H_
#define _LPSAPI_XSETUP_H_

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
/*! \brief With XTV, sets the duration on before user has to notified
 *
 * \param : duration
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XSETUPSetReminderNotificationTime(_in_ XUSHORT duration);

/*! \brief Sets the Numbers of allowed booking
 *
 * \param : num_of_bookings
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetNumberOfAllowedBookings(_in_ USHORT num_of_bookings);

/*! \brief To shutdown the xtv
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XTVShutDown(void);

/*! \brief Gets the Fatal error status from XUTIL
 *
  * \param[in_out] : pFatal_error_status - returns the fatal error from XUTIL
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetFatalErrorStatus(_in_out_ XDATA* pFatal_error_status);

#endif /*_LPSAPI_XSETUP_H_*/

