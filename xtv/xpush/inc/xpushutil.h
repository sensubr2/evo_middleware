/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: xpush utilities functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/



#ifndef XPUSHUTIL_H
#define XPUSHUTIL_H

/*===============================
managing crids and xpids
=========================*/
#define E_CRID_INVALID 131

#define CRID_STR_SIZE		CRID_BUF_HE_SIZE /*for hexa decimal of xulong + null termintaion*/
#define ILLEGAL_CRID_ID		0

#define MAX_CRID_SIZE_FOR_DEBUG 180 /*maximum size of priniting crid*/

#define XSIGNUP_INFOTYPE_SIGNUP_HANDLE  1
#define XSIGNUP_INFOTYPE_SERIES_ID  	2
#define XSIGNUP_MIN_SIGNUP_INFO_STRING  16 /* minimum string type series_id:///[1]*/
#define XSIGNUP_CRID_SERIES_START       "CRID:///SERIES/"  /* this format is defined as defined by Engine(LPS_signup.c) */

/* If project supports Bulk delete Series, then they can define this FD value from project config */
#ifdef MAX_XSIGNUP_BULK_DELETE_COUNT
#define XSIGNUP_DEL_LIST_MAX 			MAX_XSIGNUP_BULK_DELETE_COUNT
#else
#define XSIGNUP_DEL_LIST_MAX 			5
#endif

typedef union {
	  XULONG signup_series_id;
	  XSIGNUP_HANDLE signup_handle ;
	  }signupinfovalue;

typedef struct {
  XUCHAR signup_info_type ;
  signupinfovalue signup_info_value ;
}signup_info ;

/* The below structure is defined to store the  asynchronous
deletion requests from API XSIGNUP_AsynchDeleteItemEx
*/
typedef struct {
	XBOOL is_allocated ;
	XBOOL consider_explicit_booking;
	E_XSIGNUP_DELETION_ACTION del_action ;
	signup_info signupinfo;
	void *contextPtr ;
} signup_instance;
/*===========================================================================*/
PKGFUNC XSTATUS XPUSHUTIL_CridToUpperCase  (XPUSH_CRID *crid1 _in_,XPUSH_CRID *crid2 _out_);
/*!<
  \Description: convert crid from buffer
  \Parameters:
    \- crid1: crid base
	\- crid2: crid uppercase
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XPUSHUTIL_CridToLowerCase  (XPUSH_CRID *crid1 _in_,XPUSH_CRID *crid2 _out_);
/*!<
  \Description: convert crid from buffer
  \Parameters:
    \- crid1: crid base
	\- crid2: crid uppercase
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XBOOL XPUSHUTIL_UcridIsEqual  (_in_ XPUSH_UCRID target ,_in_ XPUSH_UCRID source );
/*!<
  \Description: compare between ucrids
  \Parameters:
    \- target: target ucrid
	\- source: source ucrid
  \Returns: the diff between ucrids
\*===========================================================================*/


/*===========================================================================*/
/* [Sternbach Yaron, 30/06/05] Added for SkyLA */
PKGFUNC XBOOL XPUSHUTIL_ContentRefIsEqual  (_in_ XPUSH_CONTENT_REF *target,
										   _in_ XPUSH_CONTENT_REF *source);
/*!<
  \Description: compare between content_ref
  \Parameters:
    \- target: target content ref
	\- source: source content ref
  \Returns: XTRUE if crefs are equal, otherwise XFALSE
\*===========================================================================*/

/*===========================================================================*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PKGFUNC XSTATUS XPUSHUTIL_MakeContentRefFromContentInfo (_in_  XCONTENT_INFO     *info,
													 _in_  int				 loc_index,
													 _out_ XPUSH_CONTENT_REF *content_ref);
/*!<
\Description:
\Parameters:
	\- info:
	\- loc_info:
\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PKGFUNC XSTATUS XPUSHUTIL_MakeContentRefFromUCRID (_in_  XPUSH_UCRID       ucrid,
											   _out_ XPUSH_CONTENT_REF *content_ref);
/*!<
\Description:
\Parameters:
	\- ucrid:
\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

#ifdef XPUSH_CONFIG_RESTORE_UCRIDS
/*===========================================================================*/
/* [Sternbach Yaron, 30/06/05] Added for SkyLA */
PKGFUNC XSTATUS XPUSHUTIL_RestoreUCRID (_in_out_ XPUSH_UCRID *ucrid1,
								    _in_out_ XPUSH_UCRID *ucrid2);
/*!<
\Description: Update the ucrid field of the given crefs. This function shall be called
for two equal crefs. If at least one of the crefs contain a valid ucrid,
we update the other to contain this value.
\Parameters:
	\- cref1:
	\- cref2:
\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/
#endif /* XPUSH_CONFIG_RESTORE_UCRIDS */

/*===========================================================================*/
/* [Sternbach Yaron, 30/06/05] Added for SkyLA */
PKGFUNC XTIME *XPUSHUTIL_GetMaxTimeValue (_out_ XTIME *max_time);
/*!<
\Description: Get the max time value in XTIME structure
\Parameters:
	\- max_time:
\Returns: The max time value in XTIME structure
\*===========================================================================*/

/*===========================================================================*/
#ifdef XPUSH_CONFIG_DEBUG_ON
PKGFUNC XSTATUS XPUSHUTIL_CutCrid(XPUSH_CRID * crid _in_, XUCHAR * partial_crid _out_);
/*!<
\Description: prints out the given crid. For debug purposes.
Only 32 first bytes of the CRID are printed out in debug trace level 1,
and whole its 256 bytes are printed in debug trace level 3.
If CRID size > 256, the rest are not printed out due xdebug limitation.
\Parameters:
\- crid: crid to print.
\Returns:
\*===========================================================================*/
#else
#define XPUSHUTIL_CutCrid(x,y)
#endif /*XPUSH_CONFIG_DEBUG_ON*/

#if defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)
/*===========================================================================*/
PKGFUNC XSTATUS XPUSHUTIL_GetDelReason (_in_ E_XSIGNUP_DELETION_REASON del_reason,
										_out_ XUCHAR *reason_str);

/*!<
\Description: Get deletion reason string representation
\Parameters:
	\- del_reason:
	\- reason_str:
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHUTIL_GetRejectReason (_in_ E_XSIGNUP_REJECTION_REASON reject_reason,
										   _out_ XUCHAR *reason_str);
/*!<
\Description: Get reject reason string representation
\Parameters:
	\- reject_reason:
	\- reason_str:
\Returns:
\*===========================================================================*/
#else
#define XPUSHUTIL_GetDelReason(x,y)
#define XPUSHUTIL_GetRejectReason(x,y)
#endif /*defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)*/

PUBFUNC XSTATUS XPUSHUTIL_GetSeriesidFromCrid( _in_ XCHAR * signup_buffer,_out_ XULONG * series_id);
/*!<
\Description: Get the series id from the i/p string array
\Parameters:
	\-_in_ XCHAR * signup_buffer
	   _out_XULONG * series_id
	\
\Returns:
\*===========================================================================*/

PUBFUNC XSTATUS XPUSHUTIL_GetSignupInfo( _in_ XCHAR * signup_buffer,_out_ signup_info * signupInfo);
/*!<
\Description: Get the signup information of the signup provided in string array
\Parameters:
	\- _in_   XCHAR * signup_buffer
	    _out_ signup_info * signupInfo
	\-
\Returns:
\*===========================================================================*/
PUBFUNC	XSTATUS XPUSHUTIL_GetPropgateProp(_in_ const XCHAR * propbuffer ,_out_ E_XSIGNUP_PROP *prop_num,_out_ XULONG *prop_value);
/*!<
\Description: Get Property Name  & value
\Parameters:
	\- _in_   XCHAR * propbuffer
          _out_  E_XSIGNUP_PROP *prop_num: Property name
          _out_  XULONG *prop_value Value
	\-
\Returns:
\*===========================================================================*/

XSTATUS XPUSHUTIL_AddEntryIntoSuppressionDB(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE prog_handle,
    _in_ E_XSIGNUP_DELETION_ACTION del_action);
/*!<
\Description: Add Entry into Suppression DB
\Parameters:
	\- _in_   XCATHANDLE cat_handle
           _in_  XPROGHANDLE prog_handle
           _in_ E_XSIGNUP_DELETION_ACTION del_action
	\-
\Returns:
\*===========================================================================*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PUBFUNC XSTATUS XPUSHUTIL_InitDelProfileList();
/*!<
\Description: initialise the to del profile list
\Parameters:
\- _in_ None
\-
\Returns:
\*===========================================================================*/

PUBFUNC XSTATUS XPUSHUTIL_GroupTranscodeProfileDel(XUCHAR ctlg_profileID);
/*!<
\Description: Get the signup information of the signup provided in string array
\Parameters:
\- _in_ signup_handle
    _in_ ctlg_profileID: Transcode  profile Id
\-
\Returns:
\*===========================================================================*/

XSTATUS XPUSHUTIL_NotifyDelProfiles(XSIGNUP_HANDLE signup_handle);
/*!<
\Description: Notify the profiles deleted
\Parameters:
\- _in_ signup_handle
\-
\Returns:
\*===========================================================================*/

#endif

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
	PUBFUNC XSTATUS XPUSHUTIL_SuppressEventsInfo(_in_ _out_ char* data,int max_entries);
	/*
		Returns ucrid and Expiration time from Suppression DB for 250 events in data buffer.
	*/
	PUBFUNC XSTATUS XPUSHUTIL_PushEventsInfo(_in_ _out_ char *data,XUSHORT *bytes_written,XULONG type,int max_entries);
	/*
		Returns Series/xpush Name,No.of Bookings,No.of Recordings and Expiration time for signup events.
		If series, info about 75 events are returned
		If push, info about 25 events are returned
	*/
#endif

#endif

