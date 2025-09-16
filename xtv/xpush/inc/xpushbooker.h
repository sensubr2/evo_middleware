/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: resolution processing

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef _XPUSH_BOOKER_H_
#define _XPUSH_BOOKER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHBOOKER_ProcessCrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XCATHANDLE cat_handle,
									  _in_ XCRIDRES_HANDLE handle);

/*!<
  \Description: process crid resolution
  \Parameters: 
      \- signup_list_handle : db view
      \- cat_handle : catalog handle
      \- handle : 
  \Returns: 
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CheckFlags (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle,
									_out_ XBOOL *pTo_continue);
/*!<
  \Description: check signup flags to see if resolution needs to be made
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
      \- pTo_continue : 
  \Returns: 
\*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XPUSHBOOKER_HandleExistUcrid (_in_ XRESOLVE_INFO *info,
											 _in_ XPUSH_CONTENT_REF *content_ref,
											 _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XBOOL *pTo_continue);
/*!<
  \Description: check if booked ucrid should be handled
  \Parameters: 
      \- info : 
      \- content_ref : 
      \- signup_list_handle : 
      \- cat_handle : 
      \- pTo_continue : 
  \Returns: 
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_IsLocatorBookedBySignup(_in_ XCATHANDLE      cat_handle,
												 _in_  XSIGNUP_HANDLE      signup_handle,
												 _in_ XLOCATOR_INFO	 *locator_info,
												 _in_out_ XPROGHANDLE    *prog_handle,
												 _out_ XBOOL		 *is_booked);
 /*Description: checks if the locator was booked by this signup. If so, set is_booked
				flag to XTRUE. 
	\Parameters: 
	\cat_handle:   - cat_handle
	\signup_handle - handle for signup
	\locator_info  - contains the 'best' locator to be resolved
	\prog_handle   - the program handle of the resolved locator
	\is_booked     - XTRUE if locator was booked by this signup, XFALSE otherwise
	\Returns: X_OK if command was successfully processed, otherwise error.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XPUSHBOOKER_HandleBookedLocatorBySignup(_in_ XCATHANDLE cat_handle,
													_in_ XSIGNUP_HANDLE signup_handle,
													_in_ XPUSH_CONTENT_REF *cref,
													_in_ XLOCATOR_INFO *locator_info,
													_out_ XBOOL *to_continue);
/*!<
\Description: handle special cases of booked locator
\Parameters: 
\- cat_handle : 
\- prog_handle : 
\Returns: 

\*---------------------------------------------------------------------------*/

#ifdef XTVSER_CONFIG_SUPPRESS_ON
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CheckSuppress (XSIGNUP_LIST_HANDLE     signup_list_handle,
										   XSIGNUP_HANDLE          signup_handle,
										   XPUSH_CONTENT_REF       *pContent_ref,
										   XBOOL                   *is_suppressed);
/*!<
\Description: check if the ucrid is suppressed (found in the suppression database). 
 If so and the signup's policy is to check for suppression before processing the UCRID,
 then is_suppressed is XTRUE.
  \Parameters: 
   \- signup_list_handle : a handle to the signup database
   \- signup_handle : a handle to the signup
   \- pContent_ref : contains the ucrid to check for suppression
   \- is_suppressed : XTRUE if the ucrid is suppressed. 
  \Returns: 
\*---------------------------------------------------------------------------*/
#endif /*XTVSER_CONFIG_SUPPRESS_ON*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_ApplyFilter (XSIGNUP_LIST_HANDLE signup_list_handle,
										XSIGNUP_HANDLE signup_handle,
										XRESOLVE_INFO *info,
										_out_ XBOOL *list_of_filtered,
										_in_  XULONG list_size,
										_out_ XBOOL *pTo_continue);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_SelectBest (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle,
							_in_ XRESOLVE_INFO *info,
							_in_ XPROGRAM_ID prog_id,
							_in_ XBOOL *list_of_filtered,
							_in_ XULONG list_size,
							_out_ XULONG *pBest);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_FindSignupUcrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle,
								_in_ XPUSH_UCRID ucrid,
								_in_ XCATHANDLE cat_handle,
								_out_ XPROGHANDLE *old_prog_handle);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleBookedLocator (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
												 _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/*!<
  \Description: handle special cases of booked locator
  \Parameters: 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_DeleteDisappearedUcrid(_in_ XCATHANDLE  cat_handle,
												  _in_ XPUSH_UCRID ucrid);
/*!<
  \Description: deletes nay disappeard instance of the given ucrid
  \Parameters: 
      \- cat_handle : 
      \- ucrid : 
  \Returns: 
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleNewLocator (_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE prog_handle, 
											  _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/*!<
  \Description: handle special cases of booked locator
  \Parameters: 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_SetDefInfo (XCATHANDLE cat_handle,XPROGHANDLE prog_handle);
/*!<
  \Description: set default properties
  \Parameters: 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/



/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_BookEvent (_in_ XSIGNUP_LIST_HANDLE			signup_list_handle,
									   _in_ XSIGNUP_HANDLE				signup_handle,
									   _in_ XPUSH_CONTENT_REF		    *cref,
									   _in_ XPUSH_EVENT_DATA			*event_data,
									   _in_ XCATHANDLE					cat_handle,								
									   _in_ XBOOL						handle_content_conflict,
									   #ifdef XTVSER_FEATURE_XADS
									   _in_ XPUSH_DAM_AD_ID             *ad_id,
									   #endif
									   _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/*!<
  \Description: book new event
  \Parameters: 
  \signup_list_handle-list to signup db
  \signup_handle-handle for signup
  \locator-locator of event
  \time-time of event
  \duration -duration of event
  \content_ref-content_ref of event
  \event_data -event data
  \cat_handle-catalog handle
  \handle_contnent_conflict-should content conflict be handled
  \Returns: 
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_InContentFilter (_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle,
										_in_ XPUSH_CONTENT_REF *new_content_ref,
										_out_ XBOOL *pIn_Filter);
/*!<
  \Description: check if program should be in content conflict
  \Parameters: 
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- new_ucrid : new ucrid to compare too
      \- pIn_Filter : is in filter or not
  \Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CreateEventInfo (XRESOLVE_INFO *info, int best, XPUSH_EVENT_DATA *event_data );
/*!<
  \Description: 
  \Parameters: 
      \- info : cridres info
      \- best : index of best event
      \- event_data : event data
  \Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CopyInfo (XPUSH_CONTENT_REF *content_ref,XPUSH_EVENT_DATA *event_data,
								  XCATHANDLE cat_handle,XPROGHANDLE prog_handle);
/*!<
  \Description: copy info from resolution to psc
  \Parameters: 
      \- content_ref : contnent ref
      \- event_data : event data
      \- cat_handle : catalog handle
      \- prog_handle : program handle
  \Returns: 
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PKGFUNC  XSTATUS XPUSHBOOKER_CopyProps	(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle,
								_in_ XCATHANDLE cat_handle,	
								_in_ XPROGHANDLE prog_handle);
/*!<
  \Description: copy proerties from signup to psc
  \Parameters: 
      \- signup_list_handle : view of signup db
      \- signup_handle : signup to copy from
      \- cat_handle : view of psc db
      \- prog_handle : program to copy to
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS XPUSHBOOKER_ToBeDelByCriteria (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									   _in_ XSIGNUP_HANDLE signup_handle,
									   _in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle,
										_out_ XBOOL *to_be_del);
/*!<
  \Description: check if program is to be del by criteria
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
      \- cat_handle : 
      \- prog_handle : 
      \- to_be_del : 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XPUSHBOOKER_DelContentConflictEx (	_in_ XCATHANDLE cat_handle, 
											  _in_ XPROGHANDLE new_prog_handle,
											  _in_ XPUSH_CONTENT_REF *new_content_ref);
/*!<
\Description: delete lower content
\Parameters: 
\-cat_handle-catalog handle
\-new_prog_handle-new program to check if conflicting
\-new_content_ref - content_ref structure that contains ucrid of new program
\Returns: 
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleCRIDExpiration(
						_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
						_in_ XSIGNUP_HANDLE      signup_handle,
						_in_ XCRID_INFO		     *crid_info,
						_out_ XBOOL			     *to_continue);
/*!<
\Description: check if the CRID has expired. If so, reject any further bookings
			  for this CRID. If CRID has an expiration date, then override
			  its previous value in the signup database.
\Parameters: 
  \- signup_list_handle : a view to the signup database
  \- signup_handle : a handle to the resolved signup
  \- crid_info : the crid info containing its expiration date
  \- to_continue : XTURE if signup has not expired and we shall continue 
				   the booking. otherwise, XFLASE. 
\Returns: 
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHBOOKER_CheckContentConflictEx (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
												_in_ XCATHANDLE cat_handle, 
												_in_ XPROGHANDLE new_prog_handle,
												_in_ XPUSH_CONTENT_REF *new_content_ref,
												_out_ XBOOL *is_conf);
/*!<
\Description: check if there is a contnent conflcit and delete lower content
\Parameters: 
\-signup_list_handle-handle to view
\-cat_handle-catalog handle
\-new_prog_handle-new program to check if conflicting
\-new_content_ref - content_ref structure that contains ucrid of new program
\-is_conf-return true if there were higher programs which conflicted with this program
\Returns: 
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_RemoveToHistory(_in_ XCATHANDLE cat_handle,
										    _in_ XPROGHANDLE existing_prog_handle);
/*!<
\Description: remove a program to the HISTORY screen
\Parameters: 
\- cat_handle : catalog handle
\- prog_handle : program handle
\Returns: 
\*---------------------------------------------------------------------------*/

#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
/*===========================================================================*/
PKGFUNC XSTATUS XPUSHBOOKER_MakeSpaceinToDo(_in_ XULONG max_todo_size);
/*!<
  \Description: Is there room in the TODO list for more XPUSH events to be added
  \Parameters:
	\- max_todo_size : the max size of the todo list after calling this function
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_LimitFutureBookings (XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef XPUSH_CONFIG_SCHEDDEPTH_SUPPORT
PKGFUNC XSTATUS XPUSHBOOKER_UpdateScheduleDepthThreshold(_in_ XBOOL brute_force);
/*!<
\Description: Set the schedule depth threshold. This function is called 
			  every 10 minutes, to check if there is any need to set a new value for 
			  the schedule depth threshold.
\Parameters: 
	\- brute_force - update the threshold regardless if the updated value is the 
	   same as the existing threshold. This is done as a defensive code for possible
	   race conditions.
\Returns: 
\*---------------------------------------------------------------------------*/
#endif /*XPUSH_CONFIG_SCHEDDEPTH_SUPPORT*/

#endif /*XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PKGFUNC XSTATUS XPUSHBOOKER_PPVR_CheckFlags (XSIGNUP_LIST_HANDLE signup_list_handle,XSIGNUP_HANDLE signup_handle,XBOOL *pTo_continue);
#endif
#endif /* _XPUSH_BOOKER_H_ */
