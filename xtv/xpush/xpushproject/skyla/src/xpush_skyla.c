/*****************************************************************************\
Copyright (C) 2006  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: 

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpush_common.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

static XCATHANDLE skyla_cat_handle;

static XSIGNUP_FUNC_TABLE skyla_table;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							  _in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							   _in_ XSIGNUP_HANDLE signup_handle,
							   _in_ XCATHANDLE cat_handle,
							   _in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_CreateEventInfo (XRESOLVE_INFO *info, 
									 int best, 
									 XPUSH_EVENT_DATA *event_data );
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_CopyInfo (XPUSH_CONTENT_REF *content_ref,
							  XPUSH_EVENT_DATA *event_data,
							  XCATHANDLE cat_handle,
							  XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_HandleExistingUcrid(_in_ XRESOLVE_INFO *info,
											_in_ XPUSH_CONTENT_REF   *content_ref,
											_in_ XCATHANDLE cat_handle,
											_in_ XBOOL		*pTo_continue);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_HandleBookedLocator (XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_ShouldProgramDeleteByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
												 _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete);
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL SKYLA_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle,
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version);
/*---------------------------------------------------------------------------*/
/*****************************************************************************\
\Functions Bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSH_PROJECT_Init (void)
	/*!<
	\Description: init project
	\Parameters: 
	\- void : 
	\Returns: 
	\*---------------------------------------------------------------------------*/
{
		
	XDEBUG_DEFINE_FUNC(XPUSH_PROJECT_Init)
	
	XSTATUS stat = X_OK;
		
	XDEBUG_LOW_REPORT_0(0u, "PROJECT is ... for SKYLA \n");
		
	stat = XSIGNUP_GetFatalError();
	
	if (stat == X_OK)
	{
		stat=XCATALOG_Open(&skla_cat_handle,(XUCHAR *)"PROJ");
	}
	
	skyla_table.ready_func				   = XNULL;
	skyla_table.best_func				   = XNULL;
	skyla_table.resolve_filter_func		   = XNULL; /* a callback set be the EPGE */
	skyla_table.get_filter_func			   = XNULL; /* a callback set be the EPGE */
	skyla_table.get_sort_func			   = XNULL;
	skyla_table.def_props_func			   = XNULL;
	skyla_table.copy_props_func			   = XNULL/*SKYLA_CopyProps;*/
	skyla_table.create_event_info_func	   = XNULL/*SKYLA_CreateEventInfo;*/
	skyla_table.copy_info_func			   = XNULL/*SKYLA_CopyInfo;*/
	skyla_table.handle_exist_ucrid_func  = XNULL/*SKYLA_HandleExistingUcrid;*/
	skyla_table.handle_booked_locator_func = XNULL/*SKYLA_HandleBookedLocator;*/
	skyla_table.handle_booked_locator_by_signup_func = XNULL;
	skyla_table.handle_locator_func	   = XNULL
	skyla_table.should_program_delete_func = XNULL/*SKYLA_ShouldProgramDeleteByPolicy;*/
	skyla_table.is_program_partial_func	   = XNULL/*SKYLA_IsProgramPartial;*/
	skyla_table.handle_start_of_recording_func=XNULL;
	skyla_table.handle_end_of_recording_func=XNULL;
	skyla_table.handle_success_end_of_recording_func=XNULL;
	skyla_table.schema_change_func		   = SKYLA_SchemaChange;

	if (stat == X_OK)
	{
		stat = XPUSHDEF_SetProjectFunctions (&skyla_table);
	}

	
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
						      _in_ XSIGNUP_HANDLE signup_handle)
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle,
							_in_ XCATHANDLE cat_handle,
							_in_ XPROGHANDLE prog_handle)
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_CreateEventInfo (XRESOLVE_INFO *info, 
								 int best, 
								 XPUSH_EVENT_DATA *event_data )
/*!<
  \Description: 
  \Parameters: 
      \- info : 
      \- best : 
      \- event_data : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	/*mika added -check status */
    stat=XPUSHDEF_CreateEventInfo(info,best,event_data);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_CopyInfo (XPUSH_CONTENT_REF *content_ref,
						  XPUSH_EVENT_DATA *event_data,
						  XCATHANDLE cat_handle,
						  XPROGHANDLE prog_handle)
/*!<
  \Description: 
  \Parameters: 
      \- content_ref : 
      \- event_data : 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_HandleExistingUcrid(_in_ XRESOLVE_INFO *info,
											_in_ XPUSH_CONTENT_REF   *content_ref,
											_in_ XCATHANDLE cat_handle,
											_in_ XBOOL		*pTo_continue)
/*!<
  \Description: 
  \Parameters: 
      \- info : 
      \- content_ref : 
      \- signup_list_handle : 
      \- cat_handle : 
      \- pTo_continue : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_HandleBookedLocator (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
/*!<
  \Description: 
  \Parameters: 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_ShouldProgramDeleteByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
			                                     _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete) 
/*!<
  \Description: 
  \Parameters: 
      \- cat_handle : 
      \- prog_handle : 
      \- del_action : 
      \- should_delete : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL SKYLA_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
      \- cat_handle : 
      \- prog_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SKYLA_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version)
/*!<
\Description: 
\Parameters: 
\- version :
\Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	stat=XPUSHDEF_SchemaChange (new_version,old_version);
	return stat;
}
