/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
   

  
  ===========================================================================
   File name: xapp_push.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#if !defined (PROJECT_WITHOUT_XPUSH)
#include <stdlib.h> 

#include "xapp.h"
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XSIGNUP_LIST_HANDLE   xapp_signup_list_handle =XSIGNUP_LIST_ILLEGAL ;
XCATHANDLE			  xapp_push_cat_handle = XCATHANDLE_ILLEGAL ;
XCLIENT_ID			  xapp_push_client_id = XCLIENT_ILLEGAL_ID ;
XBOOL				  xapp_push_ready = XFALSE ;

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/

XSTATUS XAPP_ReadyFunc ( void ) ;

/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/


/*===========================================================================*/
/* push functions section */

/*===========================================================================*/
XSTATUS XAPP_PUSH_Init ( void ) 
/*!<
  \Description: Initializes the XAPP_PUSH module: Finds the xpush client id, 
				opens a catalog, and sets the XPUSH client to be its' client.
				The catalog's filter is set to be E_XFILTER_CLIENT, so that the 
				events viewed in it are only XPUSH events.
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	xapp_signup_list_handle = XSIGNUP_LIST_ILLEGAL ;
	xapp_push_cat_handle = XCATHANDLE_ILLEGAL ;
	xapp_push_client_id = XCLIENT_ILLEGAL_ID ;
	xapp_push_ready = XFALSE ;
	
	status = XAPP_PUSH_SetReadyFunc ( XAPP_ReadyFunc ) ;

	/* TODO:: find out the name of the XPUSH client */
	status = XCLIENT_FindByName ( "XPUSH", &xapp_push_client_id ) ;
	XAPP_Debug ( status, "XCLIENT_FindByName: name [XPUSH], client id [%d], returned status [%d] ", xapp_push_client_id,  status ) ;		   
	
	status = XCATALOG_Open ( &xapp_push_cat_handle, "xapp_xpush_catalog" ) ;
	XAPP_Debug ( status, "XCATALOG_Open: xpush cat hanle [0x%x], name [xapp_xpush_catalog], returned status [%d]", xapp_push_cat_handle, status ) ; 

	status = XCATALOG_SetClient ( xapp_push_cat_handle, xapp_push_client_id  ) ;
	XAPP_Debug ( status, "XCATALOG_SetClient: xpush cat hanle [0x%x], xapp_push_client_id  [%d], returned status [%d]", xapp_push_cat_handle, xapp_push_client_id , status) ; 

	status = XCATALOG_FilterSortType ( xapp_push_cat_handle, E_XFILTER_CLIENT, E_XSORT_TIME ) ;   
	XAPP_Debug ( status, "XCATALOG_SetClient: xpush cat hanle [0x%x], filter [E_XFILTER_CLIENT], sort [E_XSORT_TIME], returned status [%d]", xapp_push_cat_handle, xapp_push_client_id, status ) ; 

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupOpen ( _in_  XUCHAR * app_name ) 
/*!<
  \Description: 
  \Parameters:
      \- app_name 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_PUSH_SignupOpen (&is_main,app_name);

	if ( !xapp_push_ready )
	{
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_NOT_AVAILABLE ;
	}

	status = XSIGNUP_Open ( &xapp_signup_list_handle , app_name ) ;							
	XAPP_Debug ( status, "XSIGNUP_Open: signup list handle [%d], app name [%s], returned status [%d]", xapp_signup_list_handle , app_name , status) ;

	 XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_RegisterPVOD ( _in_  XPUSH_XSIGNUP_INFO	 * signup_info ,
								   _out_ XSIGNUP_HANDLE      * signup_handle ) 
/*!<
  \Description:  
  \Parameters:
      \- signup_info 
	  \- signup_handle 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_PUSH_RegisterPVOD (&is_main,signup_info,signup_handle);

	if ( !xapp_push_ready )
	{
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_NOT_AVAILABLE ;
	}

	status = XSIGNUP_RegisterPVOD ( xapp_signup_list_handle, signup_info, signup_handle ) ;
	XAPP_Debug ( status, "XSIGNUP_RegisterPVOD: signup list handle [%x], signup info [%d], signup handle [%d], returned status [%d]", xapp_signup_list_handle, signup_info, signup_handle , status) ;

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_UnRegisterPVOD ( _in_ XPUSH_CRID      crid ) 
/*!<
  \Description:  
  \Parameters:
	  \- crid
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XSIGNUP_HANDLE	signup_handle ;
    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_PUSH_UnRegisterPVOD (&is_main,crid);

	if ( !xapp_push_ready )
	{
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_NOT_AVAILABLE ;
	}

	status = XAPP_PUSH_FilterSortType ( XSIGNUP_FILTER_NON_DEL, XSIGNUP_SORT_PRIORITY ) ;

	status = XSIGNUP_FindByCrid ( xapp_signup_list_handle, &signup_handle, &crid ) ;
	XAPP_Debug ( status, "XSIGNUP_FindByCrid: signup list handle [%x], signup handle:Id [%d] signup handle:Row [%d], crid [%s], returned status [%d]", xapp_signup_list_handle, signup_handle.id,signup_handle.row, crid.buf, status ) ;
	/* TODO:: check if we have to check the handle */
        /* if there is no such crid in the DB, return */
	if(status != XSTATUS_OK )
		return status;
	
	status = XSIGNUP_UnRegisterPVOD ( xapp_signup_list_handle, signup_handle ) ;
	XAPP_Debug ( status, "XSIGNUP_UnRegisterPVOD: signup list handle [%x], signup handle [%d], returned status [%d]", xapp_signup_list_handle, signup_handle, status) ;

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PUSH_PropagateProperty (_in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ E_XSIGNUP_PROP prop)
/*!<
  \Description:  
  \Parameters:
      \- func
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;

	
	status = XSIGNUP_PropagateProperty ( xapp_signup_list_handle, cat_handle, signup_handle,prop) ;
	XAPP_Debug ( status, "XSIGNUP_PropagateProperty: signup list handle [%x],cat_handle [0x%x], signup_handle[%x] ,prop [%d], returned status [%d]", xapp_signup_list_handle, cat_handle, signup_handle ,prop ,  status ) ;

	return status ;	
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_SetReadyFunc ( _in_ XSIGNUP_READY_FUNC func ) 
/*!<
  \Description:  
  \Parameters:
      \- func
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	
	status = XSIGNUP_SetReadyFunc ( func ) ;
	XAPP_Debug (status, "XSIGNUP_SetReadyFunc" ) ;
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_FilterSortType (  _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type ,
									_in_ XSIGNUP_SORT_FUNC_TYPE   sort_type ) 
/*!<
  \Description:  
  \Parameters:
      \- filter_type 
	  \- sort_type 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_FilterSortType ( xapp_signup_list_handle, filter_type, sort_type ) ;
	XAPP_Debug ( status, "XSIGNUP_FilterSortType: signup list handle [%x], filter [%d], type [%d], returned status [%d]", xapp_signup_list_handle, filter_type, sort_type, status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_GetProgram (  _in_  int			index ,
						        _out_ XPROGHANDLE * prog_handle ) 
/*!<
  \Description:  Gets a PVOD program in the catalog according to index
  \Parameters:
      \- index
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XCATALOG_GetItem ( xapp_push_cat_handle, prog_handle, index ) ;
	XAPP_Debug ( status, "XCATALOG_GetItem: xapp_push_cat_handle [%x], prog_handle [%d], index [%d], returned status [%d]", xapp_push_cat_handle, *prog_handle, index,  status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_GetNumItems ( _out_ XULONG * num_items ) 
/*!<
  \Description:  Retrieves the number of PUSH events that are currently in the catalog,
				 by setting a filter of E_XFILTER_CLIENT of the PUSH catalog handle
  \Parameters:
      \- num_items 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XCATALOG_GetNumItems ( xapp_push_cat_handle, num_items ) ;
	XAPP_Debug ( status, "XCATALOG_GetNumItems: xapp_push_cat_handle [%x], num_items [%d], returned status [%d]", xapp_push_cat_handle, *num_items, status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SaveEvent ( _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description:  Sets the given program to be saved if it is indeed a PUSH entry			 
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XULONG		planner_flags ;
	XULONG		expiration_policy ;
	XULONG		xpush_bits ;
	XBOOL		is_pvod ;
	
	/* check if the given program is really a PUSH event */
	status = XAPP_PUSH_IsPvodEntry ( prog_handle, &is_pvod ) ;

	if ( !is_pvod )
		return XSTATUS_OK ;

	status = XAPP_CTLG_Lock () ;

	status = XAPP_CTLG_SetPropNumber ( prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG) XQUOTA_ID_USER ) ;
			
	status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags ) ;
	planner_flags |= F_XPLANNER_FLAGS_PLANNER ;
	status = XAPP_CTLG_SetPropNumber ( prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags ) ;	

	status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_EXPIRATION_POLICY, &expiration_policy ) ;
	planner_flags |= F_XPLANNER_FLAGS_PLANNER ;
	status = XAPP_CTLG_SetPropNumber ( prog_handle, E_XCATALOG_PROP_EXPIRATION_POLICY, expiration_policy ) ;
	
	status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_XPUSH_BITS, &xpush_bits ) ;
	xpush_bits |= F_XPUSH_CATALOG_BITS_SAVED ;
	status = XAPP_CTLG_SetPropNumber ( prog_handle, E_XCATALOG_PROP_XPUSH_BITS, xpush_bits ) ;

	XAPP_CTLG_Unlock () ;

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_PUSH_GetCatalog ( _out_ XCATHANDLE * cat_handle ) 
/*!<
  \Description: Get the catalog handle of the xapp_push sub-component
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status = XSTATUS_OK;
	*cat_handle = xapp_push_cat_handle ;
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_PUSH_Term ( void ) 
/*!<
  \Description: End the XAPP_PUSH (close its catalog)
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status=XSTATUS_OK ;

	if ( xapp_push_cat_handle != XCATHANDLE_ILLEGAL )
	{
		status = XCATALOG_Close ( xapp_push_cat_handle ) ; 
		XAPP_Debug ( status, "XCATALOG_Close: cat handle [0x%x], returned status [%d]", xapp_push_cat_handle,  status ) ; 
	}

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupFindById ( _out_ XSIGNUP_HANDLE * signup_handle ,
                                   _in_  XSIGNUP_ID    id ) 
/*!<
  \Description: End the XAPP_PUSH (close its catalog)
  \Parameters:
      \- signup_handle 
	  \- id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_FindById ( xapp_signup_list_handle, signup_handle, id ) ;
	XAPP_Debug ( status, "XSIGNUP_FindById: signup list handle [%x], signup handle [%d], id [%d], returned status [%d]", xapp_signup_list_handle, *signup_handle, id, status ) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupCommitDeleteItem ( XSIGNUP_HANDLE signup_handle ) 
/*!<
  \Description: End the XAPP_PUSH (close its catalog)
  \Parameters:
      \- signup_handle 	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_CommitDeleteItem ( xapp_signup_list_handle, signup_handle ) ;
	XAPP_Debug ( status, "XSIGNUP_CommitDeleteItem: signup list handle [%x], signup handle [%d] , returned status [%d]", xapp_signup_list_handle, signup_handle,  status ) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupDeleteAll ( void ) 
/*!<
  \Description: End the XAPP_PUSH (close its catalog)
  \Parameters:
      \- signup_handle 	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status =  XSIGNUP_DeleteAll ( xapp_signup_list_handle ) ;
	XAPP_Debug ( status, "XSIGNUP_DeleteAll: signup list handle [%x], returned status [%d]", xapp_signup_list_handle, status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupClose ( void )
/*!<
  \Description: 
  \Parameters:
      \- None 	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status =  XSIGNUP_Close ( xapp_signup_list_handle ) ;
	XAPP_Debug ( status, "XSIGNUP_Close: signup list handle [%x] , status [%d], returned status [%d]", xapp_signup_list_handle , status,  status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_IsPvodEntry ( _in_ XPROGHANDLE	prog_handle , 
							    _out_ XBOOL		  * is_pvod ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle	
	  \- is_pvod
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	int		index ;

	status = XCATALOG_GetIndex ( xapp_push_cat_handle, prog_handle, &index ) ;
	XAPP_Debug ( status, "XCATALOG_GetIndex: cat handle [%d], prog handle [%d], index [%d], returned status [%d]", xapp_push_cat_handle, prog_handle, index, status ) ;

	if ( index >= 0 )
		*is_pvod = XTRUE ;
	else
		*is_pvod = XFALSE ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_GetPropertyInfo (
								_in_ E_XSIGNUP_PROP prop_num,
								_out_ XUSHORT *num_items ,                                                         
								_out_ XPROP_TYPE *prop_type )
/*!<
  \Description: Return the size and type of a specific property.
  \Parameters:
      \- prop_num    : IN   The property for which information is requested
      \- num_items  : OUT  Number of items the property contains
      \- prop_type  : OUT  type of property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

{
		XSTATUS status ;

		status = XSIGNUP_GetPropertyInfo (xapp_signup_list_handle, prop_num,num_items, prop_type );

		XAPP_Debug ( status, "XSIGNUP_GetPropertyInfo: signup list handle [%x] ,prop_num [%d],num_items [%d],prop_type [%d] , returned status [%d]", xapp_signup_list_handle,prop_num,*num_items ,*prop_type, status ) ;

		return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_FindFirst ( _out_ XSIGNUP_HANDLE   *signup_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The first item in the signup list.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_FindFirst( xapp_signup_list_handle, signup_handle);

	XAPP_Debug ( status, "XSIGNUP_FindFirst: signup list handle [%x] , returned status [%d] ", xapp_signup_list_handle, status ) ;

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_FindNext (
            _in_  XSIGNUP_HANDLE   signup_old,
            _out_ XSIGNUP_HANDLE   *signup_new )
/*!<
  \Description: 
  \Parameters:
       \- signup_old  : IN   The previous item in the sort order
      \- pSignup_new : OUT  The next item in the sort order
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_FindNext(xapp_signup_list_handle, signup_old, signup_new );

	XAPP_Debug ( status, "XSIGNUP_FindNext: signup list handle [%x],signup_old [%d],signup_new [%d], returned status [%d]  ", xapp_signup_list_handle,signup_old,*signup_new, status ) ;

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetNumItems ( _out_ XULONG * num_items ) 
/*!<
  \Description: 
  \Parameters:
      \- num_items 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_GetNumItems (xapp_signup_list_handle, num_items ) ;

	XAPP_Debug ( status, "XSIGNUP_GetNumItems:signup list handle [%x] num_items [%d], returned status [%d]  ",xapp_signup_list_handle, num_items,  status) ;

	return status ;
}
/*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetPropBool(
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL         *val)
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- val       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_GetPropBool (xapp_signup_list_handle ,signup_handle, prop_num, val ); 

	XAPP_Debug ( status, "XSIGNUP_GetPropBool:signup list handle [%x] signup_handle:Id [%d] signup_handle:Row [%d] prop_num [%d] val [%d] , returned status [%d]",xapp_signup_list_handle, signup_handle.id,signup_handle.row,prop_num, val ,  status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetPropString(
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str       )
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_GetPropString (xapp_signup_list_handle ,signup_handle, prop_num, str ); 

	XAPP_Debug ( status, "XSIGNUP_GetPropString:signup list handle [%x] signup_handle [%d] prop_num [%d] str [%s] , returned status [%d]",xapp_signup_list_handle,/* signup_handle*/7,prop_num, str , status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetPropNumber(
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         *val  )
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_GetPropNumber (xapp_signup_list_handle ,signup_handle, prop_num, val ); 

	XAPP_Debug ( status, "XSIGNUP_GetPropNumber:signup list handle [%x] signup_handle [%d] prop_num [%d] val [%d] , returned status [%d]",xapp_signup_list_handle, signup_handle,prop_num, val,  status ) ;

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_Signup_Add (
                                  _in_ XPUSH_CRID				*crid,
                                  _out_ XSIGNUP_HANDLE 	*signup_handle
)
/*!<
  \Description: 
  \Parameters:
    \- crid : crid added
    \- signup_policy : signup policy-if null use default
    \- expiry date : expiray date- if 
    \- private_data : signup private data , to be used by application
    \- signup_handle : unique signup id in db
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_Add (xapp_signup_list_handle ,crid, signup_handle ); 

	XAPP_Debug ( status, "XSIGNUP_Add:signup list handle [%x]crid[%s] signup_handle [%d] , returned status [%d] ",xapp_signup_list_handle,crid, signup_handle , status ) ;

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupSetPropBool(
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
	XSTATUS status ;

	status = XSIGNUP_SetPropBool (xapp_signup_list_handle ,signup_handle, prop_num, val ); 

	XAPP_Debug ( status, "XSIGNUP_SetPropBool:signup list handle [%x] signup_handle:Id [%d] signup_handle:Row [%d] prop_num [%d] val [%d] , returned status [%d]",xapp_signup_list_handle, signup_handle.id,signup_handle.row,prop_num, val , status) ;

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupSetPropString(
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str       )
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_SetPropString (xapp_signup_list_handle ,signup_handle, prop_num, str ); 

	XAPP_Debug ( status, "XSIGNUP_SetPropString:signup list handle [%x] signup_handle [%d] prop_num [%d] str [%s], returned status [%d] ",xapp_signup_list_handle,/* signup_handle*/7,prop_num, str ,  status) ;

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupSetPropNumber(
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         val  )
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- val       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
{
	XSTATUS status ;

	status = XSIGNUP_SetPropNumber (xapp_signup_list_handle ,signup_handle, prop_num, val ); 

	XAPP_Debug ( status, "XSIGNUP_SetPropNumber:signup list handle [%x] signup_handle [%d] prop_num [%d] val [%d], returned status [%d] ",xapp_signup_list_handle, signup_handle,prop_num, val,  status ) ;

	return status ;
}
/*****************************************************************************\
  \Private Functions Implementation
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XAPP_ReadyFunc ( void )
/*!<
  \Description: Callback function for XPUSH_SetReadyFunc. called when XPUSH is ready.
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS status = XSTATUS_OK ;
	xapp_push_ready = XTRUE ;

	return status ;
}

#endif
