/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: psc using ca (rental) functions

  ===========================================================================
  VSS file:    $Workfile: PSCCA.h $    $Revision: 22 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:22p $

\*****************************************************************************/

#ifndef PSCCA_H
#define PSCCA_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* MULTI CLIENT */
#define PSCCA_VIEWED_PPV_PRIORITY (E_XPRIORITY_HIGH+1)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Init (void);
/*!<
  \Description: Initialize PSCCA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Term (void);
/*!<
  \Description: Terminate PSCCA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_ReceiveMessage(XMSG *msg);
/*!<
  \Description: Handle messages relevant to CA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Run (void);
/*!<
  \Description: init and run PSCCA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Play  (XCATHANDLE cat_handle,
							XPROGHANDLE prog_handle,
							XCONNECTION play_xcon,
							XBOOL is_start);
/*!<
  \Description: set ca when play starts and stops
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_AddItem (XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle,
							   XCA_HANDLE_TYPE xcaHandle);
/*!<
  \Description: Do CA stuff related to adding events
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_DeleteItem(XCATHANDLE cat_handle,
								 XPROGHANDLE prog_handle,
								 XBOOL is_ca_delete);
/*!<
  \Description: Do CA stuff related to removing events
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetExpirationDate (XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XTIME *xtime);
/*!<
  \Description: get ca expiration time
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetViewedBit (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL *viewed);
/*!<
  \Description: get ca viewed bit from data
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetCaHandle (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XDATA *xcaHandle);
/*!<
  \Description: get ca handle
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetNumSameItems (XCATHANDLE cat_handle,
                                   XPROGHANDLE prog_handle,
                                   XULONG *pNumSame);
/*!<
  \Description: get number of PPV items with the same CA service id as the given program.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsXTVEntitled(_out_ XBOOL *is_entitled);
/*!<
  \Description: Is user entitled to XTV services
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsPaired(_out_ XBOOL *is_paired);
/*!<
  \Description: Is card paired to the box
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_TimeArrived (void);
/*!<
  \Description: Notify Time Arrived
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsCaPropInitialized(XCATHANDLE catHandle,
										  XPROGHANDLE progHandle,
										  XCATALOG_PROP propNum,XBOOL *val);
/*!<
  \Description: Is CA property initialized
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsValid (XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle,
							   XBOOL* pIsValid);
/*!<
  \Description: checks whether the given program is valid in the PPVMAN DB or not
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- pIsValid : XTRUE if the program is valid, XFALSE in the another case
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
								   _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
								   _in_ XULONG tag);
/*!<
  \Description: Start specific mode in pscca
  \Parameters:
      \- mode : The required mode to start
      \- action : The required action
      \- cb : A callback function to call at completetion, in case this EnterMode function is asynchronous.
      \- tag : Should be sent as a parameter to the above cb. For the caller-use.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag);
/*!<
  \Description: Stop activity on a specific device
  \Parameters:
      \- hDevice : The stopped device
      \- reason : The reason for stopping the device
      \- cb_func : A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
      \- compTag : Should be sent as a parameter to the above cb. For the caller-use.
  \Returns:
\*===========================================================================*/


#endif
