/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvr_setup.h
 *  \brief DVR Setup.
 *
 *  Interfaces to setup for DVR lite.
 *
 *  \author pranayj
 *  $Revision:   1.0  $$Date:   Aug 14 2009 16:01:58  $
 *
 */

#ifndef _DVR_SETUP_H_
#define _DVR_SETUP_H_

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
 PUBFUNC XSTATUS DVR_SETUP_SetTimeBeforeReminder(_in_ XDURATION duration);

PUBFUNC XSTATUS DVR_SETUP_GetTimeBeforeReminder(_out_ XDURATION *pDuration);

PUBFUNC XSTATUS DVR_UTIL_GetFatalErrorStatus(_in_out_ XDATA* pFatal_error_status);

PUBFUNC XSTATUS DVR_INIT_XTV_Shutdown(void);

PUBFUNC XSTATUS DVR_SCHED_GetNextRecordingInfo(_in_ XCATHANDLE hCatalog,
		 _out_ XPROGRAM_ID *pNextProgID, _out_ XTIME *pNextTriggerTime);
	 

#endif /* _DVR_SETUP_H_ */

