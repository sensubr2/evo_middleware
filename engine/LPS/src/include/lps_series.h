/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_series.h
 *  \brief LPS Series booking module.
 *
 *  This module is responsible for booking & cancelling the series record booking
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_SERIES_H_
#define _LPS_SERIES_H_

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

/*******************************************************************************/
/* Function: LPSXSERIES_SuppressEvent                                          */
/*                                                                             */
/* Description: API to add the event to the XTV suppression database           */
/*                                                                             */
/* Returns:     XSTATUS_OK                                                     */
/*                                                                             */
/* Parameters:      _in_ LOCATOR *event_locator                                */
/*******************************************************************************/
XSTATUS LPSXSERIES_SuppressEvent(_in_ LOCATOR *event_locator);

#endif /* _LPS_SERIES_H_ */

