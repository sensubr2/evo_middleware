/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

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


#ifndef _XPUSHDEF_H_
#define _XPUSHDEF_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#if defined (XTVSER_FEATURE_BDL) ||( XTVSER_FEATURE_XADS)
#include "xpush_types.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DEF_PRIVATE_DATA_RAM	"0"
#define DEF_PRIVATE_DATA_DISK	"0000"
#define DEF_CLIENT_DATA_RAM		"NONE"


#ifdef XPUSH_CONFIG_PVOD
typedef struct _XPUSH_PROJECT_EVENT_DATA
{
	XTIME     win_exp_time;
	XTIME     exp_time;
	XULONG    trailer_duration;
} XPUSH_PROJECT_EVENT_DATA;

#elif defined XPUSH_CONFIG_DIRECTTV_FAMILY
typedef struct _XPUSH_PROJECT_EVENT_DATA
{			
	XULONG	  branding_id;
	XUSHORT   display_order;              
	XUSHORT	  sub_group_order;			
	XUSHORT	  material_id;			    
	XUCHAR    version;
} XPUSH_PROJECT_EVENT_DATA;

#elif defined XPUSH_CONFIG_MOR_FAMILY
typedef struct _XPUSH_PROJECT_EVENT_DATA
{
	XUSHORT   display_order;
	#ifdef XTVSER_FEATURE_BDL
	XBOOL is_bdl;                           /*indicate whether if this is a BDL event or a regular one*/
    	XULONG bdl_ce_position_in_te;           /*The position in broadcast order of CE within TE, 0 will be the first CE*/
    	XULONG bdl_content_size_msword;         /*expect size of a BDL content in units of 1024*/
    	XULONG bdl_content_size_lsword;         /*expect size of a BDL content in bytes modulo 1024*/
		XULONG bdl_content_last_transmission_time ;       /* time in UTC till when the content can be transmitted */
		XULONG bdl_asset_exp_time;
	#endif
	#ifdef XTVSER_FEATURE_XADS
	XBOOL       is_xad;                     /*indicate whether this an ad event - added for Dynamic*/
    	XAD_INFO    ad_info;                    /*Ad information - added for Dynamic*/
	#endif
} XPUSH_PROJECT_EVENT_DATA;


#endif /*XTVSER_CONFIG_PROJECT*/


typedef struct _XPUSH_EVENT_DATA{
	XTIME					 start_time;					
	XDURATION				 duration;			
XTIME visibility_time;
XPUSH_PROJECT_EVENT_DATA project;
} XPUSH_EVENT_DATA;


typedef XSTATUS (*XPUSH_GET_FILTER_BY_TYPE) (_in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
											_out_ XSIGNUP_LIST_FILTER_FUNC *pFilter);

typedef XSTATUS (*XPUSH_GET_SORT_BY_TYPE) (_in_ XSIGNUP_SORT_FUNC_TYPE sort_type,
											_out_ XSIGNUP_LIST_SORT_FUNC *pSort);


typedef XSTATUS (*XPUSH_PROCESS_CRID_FUNC) (_in_ XSIGNUP_LIST_HANDLE	 signup_list_handle,
										_in_ XCATHANDLE					 cat_handle,
										_in_ XRESOLVE_INFO				 *resolve_info,
										_out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/* init signup default props*/
typedef XSTATUS (*XPUSH_DEF_PROPS_FUNC) (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle);

/* init signup default props*/
typedef XSTATUS (*XPUSH_COPY_PROPS_FUNC) (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle);

typedef XSTATUS (*XPUSH_CREATE_EVENT_INFO_FUNC) (_in_ XRESOLVE_INFO *info,
											  _in_ int best,
											  _out_ XPUSH_EVENT_DATA *event_data );
/* init default props in catalog*/
typedef XSTATUS (*XPUSH_SET_DEF_INFO_FUNC) (_in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle);


/* copy resolution data props*/
typedef XSTATUS (*XPUSH_COPY_INFO_FUNC) (_in_ XPUSH_CONTENT_REF *content_ref,
										   _in_ XPUSH_EVENT_DATA *event_data,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle);


typedef XSTATUS (*XPUSH_HANDLE_EXIST_UCRID_FUNC) (_in_ XRESOLVE_INFO *info,
											 _in_ XPUSH_CONTENT_REF *content_ref,
											 _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                             _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XBOOL *pTo_continue);

typedef XSTATUS (*XPUSH_HANDLE_LOCATOR_FUNC) (_in_ XCATHANDLE cat_handle,
											 _in_ XPROGHANDLE prog_handle,
											 _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);

typedef XSTATUS (*XPUSH_HANDLE_BOOKED_LOCATOR_BY_SIGNUP_FUNC) (_in_ XCATHANDLE   cat_handle,
															_in_ XSIGNUP_HANDLE  signup_handle,
															_in_ XPUSH_CONTENT_REF   *content_ref,
															_in_ XLOCATOR_INFO	 *locator_info,
															_out_ XBOOL			 *to_continue);
typedef XSTATUS (*XPUSH_SHOULD_PROGRAM_DELETE_BY_POLICY_FUNC) (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
			                                     _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete) ;



typedef XBOOL (*XPUSH_IS_PROGRAM_PARTIAL_FUNC) (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle) ;

typedef XBOOL (*XPUSH_IS_PROGRAM_XPUSH_PARTIAL_FUNC) (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle) ;

typedef XSTATUS (*XPUSH_BOOKING_FINISHED_FUNC) (void) ;


typedef XSTATUS (*XPUSH_HANDLE_START_OF_RECORDING_FUNC) ( _in_ XCATHANDLE cat_handle,
                                                        _in_ XPROGHANDLE prog_handle,
                                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                        _in_ XSIGNUP_HANDLE signup_handle) ;

typedef XSTATUS (*XPUSH_HANDLE_END_OF_RECORDING_FUNC) ( _in_ XCATHANDLE cat_handle,
                                                        _in_ XPROGHANDLE prog_handle,
                                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                        _in_ XSIGNUP_HANDLE signup_handle) ;

typedef XSTATUS (*XPUSH_HANDLE_SUCCESS_END_OF_RECORDING_FUNC) ( _in_ XCATHANDLE cat_handle,
                                                        _in_ XPROGHANDLE prog_handle,
                                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                        _in_ XSIGNUP_HANDLE signup_handle) ;

typedef XBOOL (*XPUSH_IS_XPUSH_MESSAGE_FUNC) (_in_ XMSG *msg) ;

typedef XSTATUS (*XPUSH_HANDLE_XPUSH_MESSAGE_FUNC) (_in_ XMSG *msg) ;

typedef XSTATUS (*XPUSH_SCHEMA_CHANGE_FUNC)(_in_ XULONG new_version,_in_ XULONG old_version);

typedef XSTATUS (*XSIGNUP_INTERNAL_READY_FUNC) (void);

typedef XSTATUS (*XPUSH_DEL_PROG_BY_REASON_FUNC)(_in_ XCATHANDLE cat_handle,
                                                 _in_ XPROGHANDLE prog_handle,
												 _in_ E_XSIGNUP_DELETION_REASON del_reason);

typedef XSTATUS (*XPUSH_HANDLE_DISK_CONFLICT_FUNC) (_in_ XMSG *msg,
	                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	                                            _in_ XCATHANDLE cat_handle,
	                                            _in_ XPROGHANDLE prog_handle);


typedef struct XSIGNUP_FUNC_TABLE {
    XSIGNUP_READY_FUNC                          ready_func;             /*xsignup ready func*/
    XSIGNUP_INTERNAL_READY_FUNC                 internal_ready_func;    /*internal push ready func*/
	XSIGNUP_RESOLVE_FILTER_FUNC					resolve_filter_func;	/*filter for series*/
	XSIGNUP_BEST_EVENT_FUNC						best_func;				/*best event system func*/
	XPUSH_GET_FILTER_BY_TYPE					get_filter_func;
	XPUSH_GET_SORT_BY_TYPE						get_sort_func;
	XPUSH_PROCESS_CRID_FUNC						process_crid_func;
	XPUSH_DEF_PROPS_FUNC						def_props_func;
	XPUSH_COPY_PROPS_FUNC						copy_props_func;
	XPUSH_CREATE_EVENT_INFO_FUNC				create_event_info_func;
	XPUSH_SET_DEF_INFO_FUNC						set_def_info_func;
	XPUSH_COPY_INFO_FUNC						copy_info_func;
	XPUSH_HANDLE_EXIST_UCRID_FUNC				handle_exist_ucrid_func;
	XPUSH_HANDLE_LOCATOR_FUNC					handle_booked_locator_func;
	XPUSH_HANDLE_LOCATOR_FUNC					handle_new_locator_func;
	XPUSH_HANDLE_BOOKED_LOCATOR_BY_SIGNUP_FUNC	handle_booked_locator_by_signup_func;
	XPUSH_SHOULD_PROGRAM_DELETE_BY_POLICY_FUNC	should_program_delete_func;
	XPUSH_IS_PROGRAM_PARTIAL_FUNC				is_program_partial_func;
    XPUSH_BOOKING_FINISHED_FUNC                 booking_finished_func;
    XPUSH_HANDLE_START_OF_RECORDING_FUNC        handle_start_of_recording_func;
    XPUSH_HANDLE_END_OF_RECORDING_FUNC          handle_end_of_recording_func;
    XPUSH_HANDLE_SUCCESS_END_OF_RECORDING_FUNC  handle_success_end_of_recording_func;
    XPUSH_IS_XPUSH_MESSAGE_FUNC                 is_xpush_msg_func;
    XPUSH_HANDLE_XPUSH_MESSAGE_FUNC             handle_xpush_msg_func;
    XPUSH_SCHEMA_CHANGE_FUNC					schema_change_func;
    XPUSH_DEL_PROG_BY_REASON_FUNC				del_prog_by_reason_func;
    XPUSH_HANDLE_DISK_CONFLICT_FUNC             handle_disk_conflict_func;
    XSIGNUP_GET_SERVICE_INFO_FUNC			get_service_info_func;	/*callback to get the LCN and channel name from EPGE func*/	

}XSIGNUP_FUNC_TABLE;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_Ready (void);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_InternalReady (void);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_BestEvent (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XRESOLVE_INFO *info,
											_in_ XPROGRAM_ID prog_id,
											_in_ XBOOL *continue_array,
											_in_ XULONG array_size,
											_out_ XULONG *pBestEventIndex);
/*!<
  \Description: stub of best event-choose psc if exist
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- info :
      \- prog_id :
      \- continue_array :
      \- array_size :
      \- pBestEventIndex :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_ResolveFilter (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XRESOLVE_INFO *info,
										_in_out_ XBOOL *pContinue_array,
										_in_ XULONG array_size);
/*!<
  \Description: series filter which take all locators
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
      \- info : info from cridres
      \- pContinue_array : which locators should continue
      \- array_size : size of continuie array
  \Returns:
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_SetDefFunctions  (void);
/*!<
  \Description: set def function table
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_SetProjectFunctions  (_in_ XSIGNUP_FUNC_TABLE* table);
/*!<
  \Description: set project function table
  \Parameters:
      \- table : project function table
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_GetFilterByType (_in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
										_out_ XSIGNUP_LIST_FILTER_FUNC *pFilter);
/*!<
  \Description: find filter function by type
  \Parameters:
      \- filter_type : type of filter func
      \- filter : function
  \Returns:
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_GetSortByType (_in_ XSIGNUP_SORT_FUNC_TYPE sort_type,
										_out_ XSIGNUP_LIST_SORT_FUNC *pSort);
/*!<
  \Description: find sort function by type
  \Parameters:
      \- sort_type : type of sort func
      \- sort : function
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_ProcessCrid  (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
									   _in_ XCATHANDLE cat_handle,
									   _in_ XRESOLVE_INFO *resolve_info,
									   _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/*!<
  \Description: use a resolved crid
  \Parameters:
	\db_handle-signup db handle
	\time- signup expire time
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: set signup default properties
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle);
/*!<
  \Description: set signup default properties
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_CreateEventInfo (XRESOLVE_INFO *info, int best, XPUSH_EVENT_DATA *event_data );
/*!<
  \Description:
  \Parameters:
      \- info : cridres info
      \- best : index of best event
      \- event_data : event data
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_SetDefInfo (XCATHANDLE cat_handle,XPROGHANDLE prog_handle);
/*!<
  \Description: set default properties to psc
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_CopyInfo (XPUSH_CONTENT_REF *content_ref,XPUSH_EVENT_DATA *event_data,
							XCATHANDLE cat_handle,XPROGHANDLE prog_handle);
/*!<
  \Description: copy info from resolution to psc
  \Parameters:
      \- content_ref :
      \- event_data :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_HandleExistUcrid (_in_ XRESOLVE_INFO *info,
											 _in_ XPUSH_CONTENT_REF *content_ref,
											 _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                             _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XBOOL *pTo_continue);
/*!<
  \Description:
  \Parameters:
      \- info :
      \- content_ref :
      \- signup_list_handle :
      \- cat_handle :
      \- pTo_continue :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_HandleBookedLocator (_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE prog_handle,
											  _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/*!<
  \Description: handle special cases of booked locator
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_HandleNewLocator (_in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle,
										   _out_ E_XSIGNUP_REJECTION_REASON *reject_reason);
/*!<
  \Description: handle special cases of new locator
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_HandleBookedLocatorBySignup(_in_ XCATHANDLE cat_handle,
													_in_ XSIGNUP_HANDLE signup_handle,
													_in_ XPUSH_CONTENT_REF *content_ref,
													_in_ XLOCATOR_INFO *locator_info,
													_out_ XBOOL *to_continue);
/*!<
\Description: handle special cases of booked locator
\Parameters: 
\- cat_handle : 
\- prog_handle : 
\Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_ShouldProgramDeleteByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
			                                     _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete);
/*!<
  \Description: delete a program based on signup policy
  \Parameters:
	\cat_handle-catalog_handle
	\prog_handle-program handle
	\should_delete-should program be deleted
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL XPUSHDEF_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: is program should be considered partial
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_BookingFinished (void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS XPUSHDEF_HandleStartOfRecording ( _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XSTATUS XPUSHDEF_HandleEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XSTATUS XPUSHDEF_HandleSuccessEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL XPUSHDEF_IsMsg (_in_ XMSG *msg);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleMsg (_in_ XMSG *msg);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_DelProgByReason(_in_ XCATHANDLE  cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
										 _in_ E_XSIGNUP_DELETION_REASON del_reason);
/*!<
 \Description: delete program by reason. Either delete it completely or remove 
               to history.
 \Parameters: 
 \Returns: 
\*---------------------------------------------------------------------------*/


PKGFUNC XSTATUS XPUSHDEF_SchemaChange (_in_ XULONG new_version ,_in_ XULONG old_version );
/*!<
\Description: rollback / roll forward support. The default schema change function
              is a stub function and it is the responsibility of each project to 
			  provide a project specific implementation to the function upon 
			  database change.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XPUSHDEF_HandleDiskConflict (_in_ XMSG *msg,
	                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	                                        _in_ XCATHANDLE cat_handle,
	                                        _in_ XPROGHANDLE prog_handle);
/*!<
\Description: Handle the disk conflict notification if needed.
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PKGFUNC XSTATUS XPUSHDEF_GetFilterType( _in_ XSIGNUP_LIST_FILTER_FUNC Filter,
										_out_ XSIGNUP_FILTER_FUNC_TYPE *filter_type);
XSTATUS XPUSHDEF_GetFilterByfunction (_in_ XSIGNUP_FILTER_FUNC_TYPE* filter_type,
										XSIGNUP_LIST_FILTER_FUNC pFilter);
#endif
#endif /* _XPUSHDEF_H_ */
