/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file xwrap_setup.h
 *  \brief XWRAP setup.
 *
 *  Wrapper Interfaces to XTV setup module
 *
 *  $$Author: pranayj $
 *  $Revision:   1.0  $$Author:   pranayj  $$Date:   Aug 13 2009 16:01:58  $
 *
 */

#ifndef _XWRAP_SETUP_H_
#define _XWRAP_SETUP_H_


/*******************************************************************************
 *                               Includes                                      *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#if ((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM)) || (defined FEATURE_DAI_ZAPPER)

/* Setup Related wrappers. */
#define XWRAP_SETUP_SetTimeBeforeReminder DVR_SETUP_SetTimeBeforeReminder
#define XWRAP_SETUP_GetTimeBeforeReminder DVR_SETUP_GetTimeBeforeReminder

/* UTILS related status. */
#define XWRAP_UTIL_GetFatalErrorStatus DVR_UTIL_GetFatalErrorStatus

/* Init Related wrappers. */
#define XWRAP_INIT_XTV_Shutdown DVR_INIT_XTV_Shutdown

#else

/* Setup Related wrappers. */
#define XWRAP_SETUP_SetTimeBeforeReminder XSETUP_SetTimeBeforeReminder
#define XWRAP_SETUP_GetTimeBeforeReminder XSETUP_GetTimeBeforeReminder

/* UTILS related status. */
#define XWRAP_UTIL_GetFatalErrorStatus XUTIL_GetFatalErrorStatus

/* Init Related wrappers. */
#define XWRAP_INIT_XTV_Shutdown XINIT_XTV_Shutdown

#endif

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
#endif /* _XWRAP_SETUP_H_ */

