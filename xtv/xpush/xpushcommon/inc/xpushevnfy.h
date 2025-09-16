/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 
	xpush event notification layar
	Handles psc notifications for events
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef _XPUSH_ENL_H_
#define _XPUSH_ENL_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*===========================================================================*/
PKGFUNC XBOOL XPUSHEVNFY_IsPvrMsg (XMSG *msg);
/*!<
  \Description: is pvr msg belongs to enl
  \Parameters: 
      \- msg : message
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHEVNFY_PvrMsg (XMSG *msg);
/*!<
  \Description: deal with pvr message
  \Parameters: 
      \- msg : message
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS XPUSHEVNFY_PvrNotify (XULONG client_id,XCLIENT_notifyParams *params);
/*!<
  \Description: callback function from psd about notifications
  \Parameters: 
      \- client_id : client id that got notification
      \- params : parameters of notification
  \Returns: 
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RefreshUcrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										 _in_ XSIGNUP_HANDLE signup_handle,
									   _in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleDeleted (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleRecord (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleUpdated (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandlePlayback (_in_ XMSG *msg,
										_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordStarted (XSIGNUP_LIST_HANDLE signup_list_handle,
									  XSIGNUP_HANDLE signup_handle,
									  XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordStopped (XSIGNUP_LIST_HANDLE signup_list_handle,
									  XSIGNUP_HANDLE signup_handle,
									  XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordPartialStopped (XSIGNUP_LIST_HANDLE signup_list_handle,
											 XSIGNUP_HANDLE signup_handle,
									  XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordXpushPartialStopped (XSIGNUP_LIST_HANDLE signup_list_handle,
									 XSIGNUP_HANDLE signup_handle,
									  XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle);

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordFailed (XSIGNUP_LIST_HANDLE signup_list_handle,
									 XSIGNUP_HANDLE signup_handle,
									  XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleDelCriteria (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									   _in_ XSIGNUP_HANDLE signup_handle,
									   _in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle,
										_in_ F_XSIGNUP_BOOKING_DELETION_CRITERIA state_criteria,
										_out_ XBOOL *is_del);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



#endif /* _XPUSH_ENL_H_ */
