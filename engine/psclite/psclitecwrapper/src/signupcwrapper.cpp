/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  SignupCWrapper.cpp
*  Author              :  sbaryaak
*  Originated          :  2005/08/23  9:03:11 GMT
*
******************************************************************************/

extern "C"
{
  #include "xtvtypes.h"
  #include "tv_core.h"
  #include "xtv1_037.h"
  #include "xsignup.h"

}

extern bool returnRealResult;

//#include "SignupEngine.hpp"
//#include "CatalogEngine.hpp"

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetBestEventFunc (XSIGNUP_BEST_EVENT_FUNC func)
/*!<
  \Description: Set system best event func
  \Parameters:
      \- func-func for finding best event in system
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->SetBestEventFunc(func);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetSeriesFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC func)
/*!<
  \Description: Set series filter func
  \Parameters:
      \- func-filter func for series type
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*==========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->SetSeriesFilterFunc(func);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle, _in_ XSTRING app_name)
/*!<
  \Description: Opens new signup list context
  \Parameters:
      \- psignup_list_handle : The handle for the new signup list
      \- name : A name for the new signup list (can be application name)- for debug purposes only.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->Open(signup_list_handle, app_name);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Close ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: Closes a signup list context
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->Close(signup_list_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_StartProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle)
/*!<
  \Description: Startprocessing changes made to a signup.
                Should be called when an item is changed.
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
      \- signup_handle: IN      Handle of the item changed
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->StartProcess(signup_list_handle, signup_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FinishProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle,
										_in_ XBOOL do_commit)
/*!<
  \Description: Finish processing changes made to a signup.
                Should be called when an item is added/changed.
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
      \- signup_handle: IN      Handle of the item changed
	  \- do_commit: IN      commit change into db , or cancell action

  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->FinishProcess(signup_list_handle, signup_handle, do_commit);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FilterSortType(
            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
            _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
            _in_ XSIGNUP_SORT_FUNC_TYPE   sort_type)
/*!<
  \Description: Filter the items in the PSC to create a smaller
                signup list handle and sort the contents of it.

          NOTE: This function modifies the context of the signup list handle.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- filter_type: IN   How to filter the signup list items
      \- sort_type  : IN   How to sort the signup list items
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->FilterSortType(signup_list_handle, filter_type, sort_type);
  */
  return XSTATUS_OK;
}

/*****************************************************************************/
/* XSIGNUP find functions */

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindFirst (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _out_ XSIGNUP_HANDLE   *pSignup_handle)
/*!<
  \Description: Search through the items in the signup list and find the
                first item that would appear in the specific list view
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The first item in the signup list.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->FindFirst(signup_list_handle, pSignup_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindNext (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _in_  XSIGNUP_HANDLE   signup_old,
            _out_ XSIGNUP_HANDLE   *pSignup_new)
/*!<
  \Description: Search through the items in the signup list and find the
                next item that would appear in specific list view.
  \Parameters:
      \- signup_list_handle: IN   The handle for the signup list
      \- signup_old  : IN   The previous item in the sort order
      \- pSignup_new : OUT  The next item in the sort order
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->FindNext(signup_list_handle, signup_old, pSignup_new);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Add (
								  _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                  _in_ XPUSH_CRID				*crid,
                                  _out_ XSIGNUP_HANDLE 	*pSignup_handle)
/*!<
  \Description: add new signup to signup db
  \Parameters:
	\- signup_list_handle -handle to signup list
    \- crid : crid added
    \- signup_policy : signup policy-if null use default
    \- expiry date : expiray date- if
    \- private_data : signup private data , to be used by application
    \- signup_handle : unique signup id in db
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->Add(signup_list_handle, crid, pSignup_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindById ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                   _out_ XSIGNUP_HANDLE *pSignup_handle,
                                   _in_  XSIGNUP_ID    id)
/*!<
  \Description: Get the handle for the given signupID
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The handle of the item specified
      \- id          : IN   The signupID to find.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->FindById(signup_list_handle, pSignup_handle, id);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindByCrid (
        _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
        _out_ XSIGNUP_HANDLE	*pSignup_handle,
        _in_  XPUSH_CRID          *crid)

/*!<
  \Description: Get the handle for the given signup
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The handle of the item specified
      \- pCrid       : IN   The signup crid
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->FindByCrid(signup_list_handle, pSignup_handle, crid);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropData(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _in_ XDATA         *data)
/*!<
  \Description: Set a data property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- pData      : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->SetPropData(signup_list_handle, signup_handle, prop_num, data);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropString(
            _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _in_ XSTRING				str)
/*!<
  \Description: Set a string property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- str        : IN   The new data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->SetPropString(signup_list_handle, signup_handle, prop_num, str);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropNumber(
        _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XULONG					val)
/*!<
  \Description: Set a number property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  XSTATUS result=XSTATUS_OK;
  result = tSignupEngine::Instance()->SetPropNumber(signup_list_handle, signup_handle, prop_num, val);
  return (returnRealResult || result!=XCATALOG_WARN_NOT_SUPPORTED) ? result : XSTATUS_OK;
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropBool(
        _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XBOOL					val)
/*!<
  \Description: Set a bool property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->SetPropBool(signup_list_handle, signup_handle, prop_num, val);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropData(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE			signup_handle,
            _in_  E_XSIGNUP_PROP    prop_num,
            _out_ XDATA					*pData)
/*!<
  \Description: Get a data property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pData      : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->GetPropData(signup_list_handle, signup_handle, prop_num, pData);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropString(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str)
/*!<
  \Description: Get a string property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->GetPropString(signup_list_handle, signup_handle, prop_num, str);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropNumber(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         *pVal)
/*!<
  \Description: Get a number property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->GetPropNumber(signup_list_handle, signup_handle, prop_num, pVal);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropBool(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL         *pVal)
/*!<
  \Description: Get a bool property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->GetPropBool(signup_list_handle, signup_handle, prop_num, pVal);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_IsPropInitilized(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL          *pVal)
/*!<
  \Description: Find out if proprty has been set for a given signup
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to check.
      \- pVal       : OUT  XTRUE if the property has been set.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->IsPropInitilized(signup_list_handle, signup_handle, prop_num, pVal);
  */
  return XSTATUS_OK;
}

/*****************************************************************************/
/* XSIGNUP deletion */

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_CommitDeleteItem(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE signup_handle)
/*!<
  \Description: Really delete a signup from the signup list. This will
                remove the CATALOG entry and delete the video too.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be deleted.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->CommitDeleteItem(signup_list_handle, signup_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DeleteAll (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: Really delete all of the signups in this signup list.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->DeleteAll(signup_list_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Cleanup (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: Delete all temporarily items from signup list.
				NOTE: If signups bookings aren't made under a locked session
				(i.e. write lock add ... finish process write unlock)
				Calling this function may ruin a signup booking.

  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->Cleanup (signup_list_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropertyInfo (
								_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ E_XSIGNUP_PROP prop_num,
								_out_ XUSHORT *pNum_items,
								_out_ XPROP_TYPE *pProp_type)
/*!<
  \Description: Return the size and type of a specific property.
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- prop_num    : IN   The property for which information is requested
      \- pNum_items  : OUT  Number of items the property contains
			NOTE: for regular numeric properties the number will be one,
				  for array properties the number will be the array size and the type will be numeric,
				  for string properties the number will be maximum number of characters in the string.
      \- pProp_type  : OUT  type of property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->GetPropertyInfo (signup_list_handle,prop_num,pNum_items,pProp_type);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_PropagateProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ E_XSIGNUP_PROP prop)

//#define XSIGNUP_PropogateProperty XSIGNUP_PropagateProperty
/*!<
  \Description: change properties of programs which belong to signup
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
     \- cat_handle  : IN   The handle for the catalog
     \- signup_handle  : IN   The handle for specific signup
     \- prop  : IN   The specific property to change

  \Returns:
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->PropagateProperty (signup_list_handle,
										   cat_handle,
										   signup_handle,
										   prop);
										   */
   return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_PropagatePriorities (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle)

//#define XSIGNUP_PropogatePriorities XSIGNUP_PropagatePriorities
/*!<
  \Description: change catalog priorities upon signups
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
     \- cat_handle  : IN   The handle for the catalog

  \Returns:
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->PropagatePriorities (signup_list_handle,cat_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_OverrideBooking (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: steal series events when series is booked as a signup
  \Parameters:
      \- signup_list_handle : signup view
      \- cat_handle : catalog handle
      \- signup_handle : signup handle of series
	  \-prog handle: handle for program
      \- ser_id : series id to steal
  \Returns:
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->OverrideBooking (signup_list_handle,
										   cat_handle,
										   signup_handle,
										   prog_handle);*/
    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetNumItems ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
									 _out_ XULONG *pNum)
/*!<
  \Description: return num of items in current view
  \Parameters:
      \- signup_list_handle : handle to view
      \- pNum : number of items in view
  \Returns:
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->GetNumItems (signup_list_handle,pNum);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_CheckContentConflict (
									_in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE new_prog_handle,
									_in_ XPUSH_UCRID new_ucrid,
									_out_ XBOOL *is_conf)

/*!<
  \Description: check if there is a contnent conflcit and delete lower content
  \Parameters:
  \signup_list_handle-handle to view
  \cat_handle-catalog handle
  \new_prog_handle-new program to check if conflicting
  \new_ucrid - ucrid of new program
  \is_conf-return true if there were higher programs which conflicted with this program
  \Returns:
\*===========================================================================*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->CheckContentConflict (
									signup_list_handle,
									cat_handle,
									new_prog_handle,
									new_ucrid,
									is_conf);*/
 	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DelContentConflict (
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE new_prog_handle,
			                        _in_ XPUSH_UCRID new_ucrid)

/*!<
  \Description: delete lower content
  \Parameters:
  \cat_handle-catalog handle
  \new_prog_handle-new program to check if conflicting
  \new_ucrid - ucrid of new program
  \Returns:
\*---------------------------------------------------------------------------*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->DelContentConflict (
									cat_handle,
									new_prog_handle,
			            new_ucrid);
			            */
			            return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_LockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)

/*!<
  \Description: lock signup database
  \Parameters:
      \- signup_list_handle : The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->LockDB (signup_list_handle);
  */
  return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_UnlockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: unlock signup database
  \Parameters:
      \- psignup_list_handle : The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
/*
  tSemaphoreGuard lock(tCatalogEngine::Instance()->semaphore_);
  return tSignupEngine::Instance()->UnlockDB (signup_list_handle);
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetReadyFunc (XSIGNUP_READY_FUNC func
													/* \XRPC CALLBACK(300) */ )
/*!<
  \Description: Set ready func
  \Parameters:
      \- func- a callback function initiated when XPUSH finish it initialization.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetServiceInfoFunc (XSIGNUP_GET_SERVICE_INFO_FUNC func)
/*!<
  \Description: Set the callback func to get the service informtion for the signup in manual recording
  \Parameters:
      \-  func- the callback function to EPGE
      \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

{
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XSIGNUP_PropagatePropertyEx(_in_ XCHAR *handle_buffer,
    _in_  XCHAR *prop_name_value,
    _in_ XBOOL consider_explicit_bookings,
    _in_ XUSHORT typeof_events)
{
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XSIGNUP_CommitDeleteItemEx(_in_ XCHAR *handle_buffer,
    _in_  E_XSIGNUP_DELETION_ACTION signup_deletion_action,
    _in_  XBOOL consider_explicit_bookings,
    _in_ void * contextPtr)
{
    return XSTATUS_OK;
}

PUBFUNC XSTATUS XSIGNUP_GetGroupLockStatus (_in_ XCHAR *handle_buffer,
                                            _in_ XBOOL if_any_event_locked, 
                                            _out_ XBOOL *pNum)
{
    return XSTATUS_OK;
}

