/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
  This is xpush default functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"
#include "xinfo.h"
#include "ctlg.h"

#ifdef XPUSH_CONFIG_MOR_FAMILY 
#include "pvr.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)


/*****************************************************************************\
  \Constants
\*****************************************************************************/
 

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XULONG version_features_bitmask=E_XPUSH_FEATURES_BASIC;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
typedef struct _SIGNUP_FILTER
{
   XUCHAR	filter_type;
   XDB_FILTER filter_func;			
} SIGNUP_FILTER;


/* Mapping between filter type and filter function */ 
/* Note: The last entry shoule be for XSIGNUP_FILTER_NONE */
SIGNUP_FILTER signup_filters[] =
{
		 {  XSIGNUP_FILTER_PRIORITIZER,(XDB_FILTER)XPUSHFILTER_Prioritizer  },
		 {  XSIGNUP_FILTER_MANUAL_REC,(XDB_FILTER)XPUSHFILTER_Manrec  },
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER 
		 {  XSIGNUP_FILTER_NON_EXPLICIT_DEL,(XDB_FILTER)XPUSHFILTER_NonExplicitDel  },
#endif
		 {  XSIGNUP_FILTER_PUSH,(XDB_FILTER)XPUSHFILTER_Push  },
		 {  XSIGNUP_FILTER_NON_DEL,(XDB_FILTER)XPUSHFILTER_NonDel  },
		 {  XSIGNUP_FILTER_ACTIVE_SIGNUPS,(XDB_FILTER)XPUSHFILTER_FilterActiveSignups  },
		 {  XSIGNUP_FILTER_DYNAMIC,(XDB_FILTER)XPUSHFILTER_FilterDynamic },
		 {  XSIGNUP_FILTER_NONE,(XDB_FILTER) XPUSHFILTER_None},
};

#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XPUSHDEF_RollfwdV5 (XULONG old_version);
PRVFUNC XSTATUS XPUSHDEF_Rollback (XULONG old_version);
PRVFUNC XSTATUS XPUSHDEF_XpushPriorityRollfwd (void);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PKGFUNC XSTATUS XPUSHDEF_PPVRCopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle);
#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PKGFUNC XSTATUS XPUSHDEF_Ready (void){
	XDEBUG_DEFINE_FUNC(XPUSHDEF_Ready)	XSTATUS stat=X_OK;
	XDEBUG_LOW_REPORT_0(0u, "doing nothing\n");
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_InternalReady (void){
    XDEBUG_DEFINE_FUNC(XPUSHDEF_InternalReady)	XSTATUS stat=X_OK;
	XDEBUG_LOW_REPORT_0(0u, "doing nothing\n");
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_BestEvent (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XRESOLVE_INFO *info,
											_in_ XPROGRAM_ID prog_id,
											_in_ XBOOL *continue_array,
											_in_ XULONG array_size,
											_out_ XULONG *pBestEventIndex){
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
XDEBUG_DEFINE_FUNC(XPUSHDEF_BestEvent)
	XSTATUS stat=X_OK;

	if (prog_id !=XPROGRAM_ID_ILLEGAL){
		*pBestEventIndex=BEST_EVENT_IS_PROGRAM_ID;
	}
	else {
		*pBestEventIndex=XPUSH_RESULT_FIRST_LOCATOR ;
	}
	XDEBUG_HIGH_REPORT_1(0u, "prefer psc if exist:%d\n",(*pBestEventIndex));
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_ResolveFilter (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XRESOLVE_INFO *info,
										_in_out_ XBOOL *pContinue_array,
										_in_ XULONG array_size){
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

	XDEBUG_DEFINE_FUNC(XPUSHDEF_ResolveFilter)
	XSTATUS stat=X_OK;
	XULONG i;

	if (stat==X_OK){
		for (i=0;i<array_size;i++){
			//(*pContinue_array) [i]=XTRUE;
			pContinue_array [i]=XTRUE;
		}
	}
	XDEBUG_HIGH_REPORT_0(0u, "set all to true\n");

	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_SetDefFunctions  (void){
/*!<
  \Description: set project function table
  \Parameters:
      \- table : project function table
  \Returns:
\*===========================================================================*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_SetDefFunctions)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ *this;							/*this object*/

	
#ifdef XPUSH_CONFIG_MANREC
	version_features_bitmask=version_features_bitmask | E_XPUSH_FEATURES_MANREC ;
	XDEBUG_LOW_REPORT_0(0u, "supports:E_XPUSH_FEATURES_MANREC\n");
#endif /*XPUSH_CONFIG_MANREC*/


	this = XSIGNUP_GetThis ();
	this->table.ready_func = XPUSHDEF_Ready;
	this->table.internal_ready_func = XPUSHDEF_InternalReady;
	this->table.best_func = XPUSHDEF_BestEvent;
	this->table.resolve_filter_func = XPUSHDEF_ResolveFilter;
	this->table.get_filter_func = XPUSHDEF_GetFilterByType;
	this->table.get_sort_func = XPUSHDEF_GetSortByType;
	this->table.process_crid_func = XPUSHDEF_ProcessCrid;
	this->table.def_props_func = XPUSHDEF_DefProps;
#ifndef XTVSER_FEATURE_EMD_SUPPORT
	this->table.copy_props_func = XPUSHDEF_CopyProps;
#else
	this->table.copy_props_func = XPUSHDEF_PPVRCopyProps;
#endif

	this->table.create_event_info_func = XPUSHDEF_CreateEventInfo;
	this->table.set_def_info_func = XPUSHDEF_SetDefInfo;
	this->table.copy_info_func = XPUSHDEF_CopyInfo;
	this->table.handle_exist_ucrid_func = XPUSHDEF_HandleExistUcrid;
	this->table.handle_booked_locator_func = XPUSHDEF_HandleBookedLocator;
	this->table.handle_new_locator_func = XPUSHDEF_HandleNewLocator;
	this->table.handle_booked_locator_by_signup_func = XPUSHDEF_HandleBookedLocatorBySignup;
	this->table.should_program_delete_func = XPUSHDEF_ShouldProgramDeleteByPolicy;
	this->table.is_program_partial_func = XPUSHDEF_IsProgramPartial;
	this->table.booking_finished_func = XPUSHDEF_BookingFinished;
	this->table.handle_start_of_recording_func = XPUSHDEF_HandleStartOfRecording;
	this->table.handle_end_of_recording_func = XPUSHDEF_HandleEndOfRecording;
	this->table.handle_success_end_of_recording_func = XPUSHDEF_HandleSuccessEndOfRecording;
	this->table.is_xpush_msg_func = XPUSHDEF_IsMsg;
	this->table.handle_xpush_msg_func = XPUSHDEF_HandleMsg;
	this->table.schema_change_func         = XPUSHDEF_SchemaChange;
	this->table.del_prog_by_reason_func    = XPUSHDEF_DelProgByReason;
	this->table.get_service_info_func = XNULL;
	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_SetProjectFunctions  (_in_ XSIGNUP_FUNC_TABLE* table){
/*!<
  \Description: set def function table
  \Parameters:
  \Returns:
\*===========================================================================*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_SetProjectFunctions)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ *this;							/*this object*/

	this=XSIGNUP_GetThis ();

	if (table->ready_func !=XNULL){
		this->table.ready_func=table->ready_func;
		XDEBUG_LOW_REPORT_0(0u, "ready was set\n");
	}
    if (table->internal_ready_func !=XNULL){
        this->table.internal_ready_func=table->internal_ready_func;
        XDEBUG_LOW_REPORT_0(0u, "internal_ready was set\n");
	}
	if (table->best_func !=XNULL){
		this->table.best_func=table->best_func;
		XDEBUG_LOW_REPORT_0(0u, "best_func was set\n");
	}
	if (table->resolve_filter_func !=XNULL){
		this->table.resolve_filter_func=table->resolve_filter_func;
		XDEBUG_LOW_REPORT_0(0u, "resolve_filter_func was set\n");
	}
	if (table->get_filter_func !=XNULL){
		this->table.get_filter_func=table->get_filter_func;
		XDEBUG_LOW_REPORT_0(0u, "get_filter_func was set\n");
	}
	if (table->get_sort_func !=XNULL){
		this->table.get_sort_func=table->get_sort_func;
		XDEBUG_LOW_REPORT_0(0u, "get_sort_func was set\n");
	}
	if (table->def_props_func !=XNULL){
		this->table.def_props_func=table->def_props_func;
		XDEBUG_LOW_REPORT_0(0u, "def_props_func was set\n");
	}
	if (table->copy_props_func !=XNULL){
		this->table.copy_props_func=table->copy_props_func;
		XDEBUG_LOW_REPORT_0(0u, "copy_props_func was set\n");
	}
	if (table->create_event_info_func !=XNULL){
		this->table.create_event_info_func=table->create_event_info_func;
		XDEBUG_LOW_REPORT_0(0u, "create_event_info_func was set\n");
	}
	if (table->set_def_info_func !=XNULL){
		this->table.set_def_info_func=table->set_def_info_func;
		XDEBUG_LOW_REPORT_0(0u, "set_def_info_func was set\n");
	}
	if (table->copy_info_func !=XNULL){
		this->table.copy_info_func=table->copy_info_func;
		XDEBUG_LOW_REPORT_0(0u, "copy_info_func was set\n");
	}
	if (table->handle_exist_ucrid_func!=XNULL){
		this->table.handle_exist_ucrid_func=table->handle_exist_ucrid_func;
		XDEBUG_LOW_REPORT_0(0u, "handle_exist_ucrid_func was set\n");
	}
	if (table->handle_booked_locator_func!=XNULL){
		this->table.handle_booked_locator_func=table->handle_booked_locator_func;
		XDEBUG_LOW_REPORT_0(0u, "handle_booked_locator_func was set\n");
	}
	if (table->handle_new_locator_func!=XNULL){
		this->table.handle_new_locator_func=table->handle_new_locator_func;
		XDEBUG_LOW_REPORT_0(0u, "handle_new_locator_func was set\n");
	}
	if (table->handle_booked_locator_by_signup_func!=XNULL){
		this->table.handle_booked_locator_by_signup_func=table->handle_booked_locator_by_signup_func;
		XDEBUG_LOW_REPORT_0(0u, "handle_booked_locator_by_signup_func was set\n");
	}
	if (table->should_program_delete_func!=XNULL){
		this->table.should_program_delete_func=table->should_program_delete_func;
		XDEBUG_LOW_REPORT_0(0u, "should_program_delete_func was set\n");
	}

	if (table->is_program_partial_func!=XNULL){
		this->table.is_program_partial_func=table->is_program_partial_func;
		XDEBUG_LOW_REPORT_0(0u, "is_program_partial_func was set\n");
	}

    if (table->booking_finished_func!=XNULL){
        this->table.booking_finished_func=table->booking_finished_func;
        XDEBUG_LOW_REPORT_0(0u, "booking_finished_func was set\n");
	}
	if (table->handle_start_of_recording_func!=XNULL){
        this->table.handle_start_of_recording_func=table->handle_start_of_recording_func;
        XDEBUG_LOW_REPORT_0(0u, "handle_start_of_recording_func was set\n");
	}

    if (table->handle_end_of_recording_func!=XNULL){
        this->table.handle_end_of_recording_func=table->handle_end_of_recording_func;
        XDEBUG_LOW_REPORT_0(0u, "handle_end_of_recording_func was set\n");
	}

	if (table->handle_success_end_of_recording_func!=XNULL){
        this->table.handle_success_end_of_recording_func=table->handle_success_end_of_recording_func;
        XDEBUG_LOW_REPORT_0(0u, "handle_success_end_of_recording_func was set\n");
	}

    if (table->is_xpush_msg_func!=XNULL){
        this->table.is_xpush_msg_func=table->is_xpush_msg_func;
        XDEBUG_LOW_REPORT_0(0u, "is_xpush_msg_func was set\n");
	}

    if (table->handle_xpush_msg_func!=XNULL){
        this->table.handle_xpush_msg_func=table->handle_xpush_msg_func;
        XDEBUG_LOW_REPORT_0(0u, "handle_xpush_msg_func was set\n");
	}
	if (table->schema_change_func!=XNULL){
        this->table.schema_change_func=table->schema_change_func;
        XDEBUG_LOW_REPORT_0(0u, "schema_change_func was set\n");
	}
	if (table->del_prog_by_reason_func!=XNULL){
		this->table.del_prog_by_reason_func = table->del_prog_by_reason_func;
        XDEBUG_LOW_REPORT_0(0u, "del_prog_by_reason_func was set\n");
	}
    if (table->handle_disk_conflict_func!=XNULL){
		this->table.handle_disk_conflict_func = table->handle_disk_conflict_func;
        XDEBUG_LOW_REPORT_0(0u, "handle_disk_conflict_func was set\n");
	}
    if (table->get_service_info_func != XNULL){
		this->table.get_service_info_func = table->get_service_info_func;
		XDEBUG_LOW_REPORT_0(0u, "get_service_info_func was set\n");
	}	
    return stat;
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PKGFUNC XSTATUS XPUSHDEF_GetFilterType( _in_ XSIGNUP_LIST_FILTER_FUNC Filter,_out_ XSIGNUP_FILTER_FUNC_TYPE *filter_type)
{

	int i        = 0;
	XSTATUS stat = XSTATUS_ERROR ;
	for (i = 0; signup_filters[i].filter_type!= XSIGNUP_FILTER_NONE; i++) {
		/* code */
		/* code */
		if (signup_filters[i].filter_func == Filter)
		{
			*filter_type =signup_filters[i].filter_type ;
			stat = XSTATUS_OK;
			break;
		}

	}
	return stat;
}
#endif
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_GetFilterByType (_in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
										_out_ XSIGNUP_LIST_FILTER_FUNC *pFilter){
/*!<
  \Description: find filter function by type
  \Parameters:
      \- filter_type : type of filter func
      \- filter : function
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_GetFilterByType)
	XSTATUS stat=X_OK;

	 if (stat==X_OK){
	    /*switch filter*/
		switch (filter_type){
		case 	XSIGNUP_FILTER_NONE:
			*pFilter=(XDB_FILTER)XPUSHFILTER_None ;
		break;
		case XSIGNUP_FILTER_PRIORITIZER:
			*pFilter=(XDB_FILTER)XPUSHFILTER_Prioritizer;
		break;
		case XSIGNUP_FILTER_MANUAL_REC:
			*pFilter=(XDB_FILTER)XPUSHFILTER_Manrec;
		break;
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
		case XSIGNUP_FILTER_NON_EXPLICIT_DEL:
			*pFilter=(XDB_FILTER)XPUSHFILTER_NonExplicitDel;
		break;
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/
		case XSIGNUP_FILTER_PUSH:
			*pFilter=(XDB_FILTER)XPUSHFILTER_Push;
		break;
		case XSIGNUP_FILTER_NON_DEL:
			*pFilter=(XDB_FILTER)XPUSHFILTER_NonDel;
		break;
		case XSIGNUP_FILTER_ACTIVE_SIGNUPS:
			*pFilter=(XDB_FILTER)XPUSHFILTER_FilterActiveSignups;
		break;
		case XSIGNUP_FILTER_DYNAMIC:
			*pFilter=(XDB_FILTER)XPUSHFILTER_FilterDynamic;
			break;
		default:
			*pFilter=XNULL;
			break;
		}
	 }
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_GetSortByType (_in_ XSIGNUP_SORT_FUNC_TYPE sort_type,
										_out_ XSIGNUP_LIST_SORT_FUNC *pSort){
/*!<
  \Description: find filter function by type
  \Parameters:
      \- filter_type : type of filter func
      \- filter : function
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_GetSortByType)
	XSTATUS stat=X_OK;

	 if (stat==X_OK){
		/*switch sort*/
		switch (sort_type){
		case XSIGNUP_SORT_PRIORITY:
			*pSort=(XDB_SORT)XPUSHSORT_Priority;
		break;
		case XSIGNUP_SORT_EXPIRATION_TIME:
			*pSort=(XDB_SORT)XPUSHSORT_ExpirationTime;
		break;
		case XSIGNUP_SORT_NAME:
			*pSort=(XDB_SORT)XPUSHSORT_Name;
		break;
		/* [SY@NDS, 30/06/05] Added for SkyLA */
		case XSIGNUP_SORT_BOOKING_TIME:
			*pSort=(XDB_SORT)XPUSHSORT_BookingTime;
		break;
		/* -- End of change -- */
		case XSIGNUP_SORT_BOOKING_TIME_REVERSE:
			*pSort=(XDB_SORT)XPUSHSORT_BookingTime_Reverse;
		break;
		default:
			*pSort=XNULL;
			break;
		}
	 }
	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_ProcessCrid  (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
									   _in_ XCATHANDLE cat_handle,
									   _in_ XRESOLVE_INFO *info,
									   _out_ E_XSIGNUP_REJECTION_REASON *reject_reason){
/*!<
  \Description: use a resolved crid
  \Parameters:
	\db_handle-signup db handle
	\time- signup expire time
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_ProcessCrid)
	XSTATUS		   stat=X_OK;								 /*function status*/
	XSTATUS		   signup_lock_stat=X_ERROR;				 /*signup db lock stat -lock is doen outside of func*/
	XSTATUS		   cat_lock_stat=X_ERROR;					 /*catalog lock stat-lock is done outside of func*/
	XSIGNUP_HANDLE signup_handle;							 /*signup entry*/
	XBOOL		   to_continue=XTRUE;						 /*should function continue*/
	XBOOL		   list_of_filtered [MAX_LOCATORS_PER_UCRID];/*did handler made booking, so we need to increase counter*/
	XPROGHANDLE	   old_prog_handle=XPROGHANDLE_ILLEGAL;		 /*old prog handle*/
	XPROGRAM_ID    old_prog_id=XPROGRAM_ID_ILLEGAL;			 /*program id of old program*/
	XULONG		   best;									 /*best event index*/
	XPUSH_CONTENT_REF content_ref;
	XPUSH_EVENT_DATA  event_data;							 /*event meta data*/
	XUCHAR			  type_str [8];						     /*debug purpuse    */
	XSIGNUP_OBJ *this;										 /*this object*/
	#ifdef XTVSER_FEATURE_XADS
	XPUSH_DAM_AD_ID ad_id;     
	#endif
#ifdef XTVSER_CONFIG_SUPPRESS_ON
	XBOOL		    is_suppressed    = XFALSE;			     /*XTRUE if UCRID is suppressed */
#endif /*XTVSER_CONFIG_SUPPRESS_ON*/
	signup_handle=info->crid.handle;

       XDEBUG_LOW_REPORT_1(0u,"PRIME:: XPUSHDEF_ProcessCrid[ENTER]: signup_list_handle[0x%x]\n", signup_list_handle);
	stat=XSIGNUP_GetFatalError ();
	this = XSIGNUP_GetThis();
#ifdef XTVSER_FEATURE_XADS
	memset(&ad_id,0,sizeof(XPUSH_DAM_AD_ID));
	/*Filter for XAD - must be without locking the DB*/
     if( (info->result.loc_info[0].is_xad == XTRUE)&&(this->is_booking_cb != XNULL) )
     {
             to_continue = this->is_booking_cb(info->result.ucrid_info.ucrid,&ad_id,&(info->result.loc_info[0].ad_info));
         
         if(to_continue == XFALSE)
         {
             /*We exit here as we don't want to lock the DB for free or instead put everything under "if" statement*/
             return stat;
         }
     }
    
#endif

	/*write lock db, as this function may change signup expiration time*/
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	XDEBUG_LOW_REPORT_1(0u, "signup lock:%x\n",stat);

	/*lock psc*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	XDEBUG_LOW_REPORT_1(0u, "catalog lock:%x\n",stat);

	/*check if the signup is not expired. If it is, then reject any related booking*/
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	if(stat == X_OK)
	{
		stat = XPUSHBOOKER_HandleCSEEvent(signup_list_handle, signup_handle, cat_handle,info, &to_continue, reject_reason);

		if(!to_continue)
		{
			XDEBUG_LOW_REPORT_0(0u,"PRIME:: XPUSHDEF_ProcessCrid: CSE Event Handled\n");
			*reject_reason = E_XSIGNUP_REJECTION_REASON_NONE;
		}
	}
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

   /*check if the signup is not expired. If it is, then reject any related booking*/
   if(stat == X_OK && (to_continue == XTRUE))
   {
      stat = XPUSHBOOKER_HandleCRIDExpiration(signup_list_handle, signup_handle, &(info->crid), &to_continue);

      if(!to_continue)
      {
	    XDEBUG_LOW_REPORT_0(0u,"PRIME:: XPUSHDEF_ProcessCrid: CRID expired\n");
           *reject_reason = E_XSIGNUP_REJECTION_REASON_CRID_EXP;
      }
   }
	
   /*check resolve,del,temp*/
   if((stat == X_OK) && (to_continue == XTRUE))
   {
#ifndef XTVSER_FEATURE_EMD_SUPPORT
		stat=XPUSHBOOKER_CheckFlags (signup_list_handle,signup_handle,&to_continue);
#else
		stat=XPUSHBOOKER_PPVR_CheckFlags (signup_list_handle,signup_handle,&to_continue);
#endif

      if(!to_continue)
      {
	   XDEBUG_LOW_REPORT_0(0u,"PRIME:: XPUSHDEF_ProcessCrid: Failed \n");
          *reject_reason = E_XSIGNUP_REJECTION_REASON_CRID_FLAGS;
      }
   }

   /*make contnent ref*/
   if((stat == X_OK) && (to_continue == XTRUE))
   {
      stat = XPUSHUTIL_MakeContentRefFromContentInfo(&(info->result), XPUSH_RESULT_FIRST_LOCATOR, &content_ref);
   }

   /*handle case of booked ucrid*/
   if((stat == X_OK) && (to_continue == XTRUE))
   {
      stat = XPUSHBOOKER_HandleExistUcrid(info, &content_ref, signup_list_handle, cat_handle, &to_continue);

      if(!to_continue)
      {
	   XDEBUG_LOW_REPORT_0(0u,"PRIME::XPUSHDEF_ProcessCrid: UCRID exists\n");
          *reject_reason = E_XSIGNUP_REJECTION_REASON_UCRID_EXIST;
      }
   }
#ifdef XTVSER_CONFIG_SUPPRESS_ON
   if((stat == X_OK) && (to_continue == XTRUE))
   {
      stat = XPUSHBOOKER_CheckSuppress(signup_list_handle, signup_handle, &content_ref, &is_suppressed);
      to_continue = (is_suppressed) ? XFALSE : XTRUE;
      if(!to_continue)
      {
	    XDEBUG_LOW_REPORT_0(0u,"PRIME::XPUSHDEF_ProcessCrid: Suppressed\n");
           *reject_reason = E_XSIGNUP_REJECTION_REASON_SUPPRESSED;
      }
   }
#endif /*XTVSER_CONFIG_SUPPRESS_ON*/

    /*check filter*/
   if((stat == X_OK) && (to_continue == XTRUE))
   {
      stat = XPUSHBOOKER_ApplyFilter(signup_list_handle, signup_handle, info, list_of_filtered, info->result.loc_info_size, &to_continue);

      if(!to_continue)
      {
	   XDEBUG_LOW_REPORT_0(0u,"PRIME::XPUSHDEF_ProcessCrid: Series Filter\n");
          *reject_reason = E_XSIGNUP_REJECTION_REASON_SERIES_FILTER;
      }
   }

	/* [YS@NDS, 13/02/06] Mutual Deletion Fix */
	/* Check if the best locator was already booked by this signup.
	 * If so, terminate the booking.
	 * We restored the initial state where same signup resolution is handled within
	 * BestEvent and cross signup resolution is handled in ContentConflict. 
	 * If the event has changed from a place holder to a real event, the place holder
	 * is deleted and the new one will be booked. 
	 */
	if ( (stat == X_OK) && (to_continue == XTRUE) )
	{
		stat = XPUSHBOOKER_HandleBookedLocatorBySignup(cat_handle,
													signup_handle,
													&content_ref,
													&(info->result.loc_info[XPUSH_RESULT_FIRST_LOCATOR]),
													&to_continue);
		if (!to_continue){
			*reject_reason = E_XSIGNUP_REJECTION_REASON_ALREADY_BOOKED;
		}
	}
	if ( (stat == X_OK) && (to_continue == XTRUE) )
	{
		if(content_ref.ucrid!=XPUSH_NO_UCRID) /*NA@NDS add ESPN series support 7/8/2005*/
		{
			/*check if ucrid booked for this signup*/
		    stat=XPUSHBOOKER_FindSignupUcrid ( signup_list_handle,
										    signup_handle,
										    content_ref.ucrid, /* [SY@NDS, 30/06/05] SkyLA customization */
										    cat_handle,
										    &old_prog_handle);

			if ( (stat == X_OK) && (to_continue == XTRUE) && (old_prog_handle != XPROGHANDLE_ILLEGAL))
			{
			    stat=XCATALOG_GetPropNumber (cat_handle,old_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&old_prog_id);
			}
			/*XDEBUG_LOW_REPORT_6(0u, "findUcrid:%d,old=%d,%d[%d,%d]%x\n",to_continue,old_prog_handle,old_prog_id,info->crid.handle.id,info->crid.handle.row,stat);*/

			if ( (stat == X_OK) && (to_continue == XTRUE) )
			{
				stat=XPUSHBOOKER_SelectBest	(signup_list_handle,
										    signup_handle,
										    info,
										    old_prog_id,
										    list_of_filtered,
										    info->result.loc_info_size,
										    (XULONG*)&best);
			}
			/*XDEBUG_LOW_REPORT_6(0u, "%d,best:%d,old:%d,[%d,%d]%x\n",to_continue,best,old_prog_id,info->crid.handle.id,info->crid.handle.row,stat);*/
		}
		else /*if the ucrid is invalid choose the first locator without calling the BestEvent function*/
		{
			best = XPUSH_RESULT_FIRST_LOCATOR ;
			XDEBUG_LOW_REPORT_5(0u, "No ucrid=> we will book the first locator:%d[%d,%d]ucrid=0x%x, stat=%x\n",to_continue,info->crid.handle.id,info->crid.handle.row,content_ref.ucrid,stat);
		}
		
		/*if best is program id , there is nothing todo for non-Bdl signups*/
		if (best == BEST_EVENT_IS_PROGRAM_ID)
		{
		XDEBUG_LOW_REPORT_0(0u,"Inside BEST_EVENT_IS_PROGRAM_ID");
#ifdef XTVSER_FEATURE_BDL 		
		XBOOL is_strategy_bdl = XFALSE;
		 stat = XCATALOG_GetPropBool(cat_handle, old_prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
		  if((stat==X_OK)&& (is_strategy_bdl == XFALSE ))
		  	{
#endif		  	
			to_continue=XFALSE;
			*reject_reason = E_XSIGNUP_REJECTION_REASON_OLD_IS_BEST;
#ifdef XTVSER_FEATURE_BDL 					
		  	}
		  else
		  	{   /*is_strategy_bdl == XTRUE
			  	 we reach here incase we find a BDL event in catalog in suspended state 
			  	   and the event End time has passed
			  	   need to continue recording the missing chunks
			  	*/
			  	XEVENT_STATUS	event_status = E_XEVENT_STAT_ILLEGAL;
				XTIME current_time ={0,0};
				stat=TDATE_GetCurrent (&current_time);
				if((stat == X_OK)&& (current_time.time > content_ref.bdl_content_last_transmission_time))
				{
				  to_continue = XFALSE;
				  *reject_reason = E_XSIGNUP_REJECTION_REASON_OLD_BDL_BEST ;
				  XDEBUG_LOW_REPORT_2(0u,"current time [%u] Asset LTT [%u]",current_time.time,content_ref.bdl_content_last_transmission_time);
    			  XDEBUG_ASSERT_ZERO(" Headend bug:UCRID booking call back is recieved by the box after last transmission time ");	
				}
				else
				{
				 if (stat == X_OK)
				 {
				  stat = XCATALOG_GetPropNumber (cat_handle,old_prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
				  if ( (stat == X_OK) && (event_status == E_XEVENT_STAT_SUSPENDED_RECORDING) )
				  {

						XBOOL			  valid_event_id      = XFALSE;				 /* is event valid, when converting locator */	
						MW_EVENT_REF	  mw_event;									 /* middleware event ref*/
						XLOCATOR_EVENT	  loc_event;								 /* locator event       */
						XDATA data;
						E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE; /*record status*/
#ifdef XTVSER_DAI_BDL_DELIVERY
                        XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL ;
                        XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID ;
#endif

						stat = XCATALOG_GetPropNumber(cat_handle,old_prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
						if ((stat == X_OK) && ( rec_stat != E_INTERNAL_REC_TO_RECORD )&& ( rec_stat != E_INTERNAL_REC_START_REQ))
						{
						
							memset (&mw_event,0,sizeof (MW_EVENT_REF));
							stat = XMW_LOCATOR_ReadEvent(&(content_ref.locator),
				                                  &valid_event_id,
				                                   &mw_event);

							/*make locator*/
							if (stat==X_OK){
							memset (&loc_event,0,sizeof (XLOCATOR_EVENT));	
							stat=XMW_LOCATOR_EVENT_Make (valid_event_id,mw_event,&loc_event);
							}	

							data.data=(XUCHAR*)&loc_event;
							data.length=sizeof(loc_event);
							stat = XCATALOG_SetPropData(cat_handle,old_prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
							
							if (stat==X_OK){
								memset(&event_data,0,sizeof(XPUSH_EVENT_DATA)) ;
								stat=XPUSHBOOKER_CreateEventInfo (info,XPUSH_RESULT_FIRST_LOCATOR,&event_data);
							}
							if (stat==X_OK){
								stat = XCATALOG_SetPropNumber (cat_handle,old_prog_handle,E_XCATALOG_PROP_START_TIME,event_data.start_time.time);
							}	
							#ifdef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON
							if (stat == X_OK)
							{
								stat = XCATALOG_SetPropNumber (cat_handle,old_prog_handle,E_XCATALOG_PROP_UCRID_EXPIRY_DATE,content_ref.ucrid_exp.time);
							}
							#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON*/ 
							if (stat == X_OK)
							{
							 stat = XCATALOG_SetPropNumber(cat_handle,old_prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_TO_RECORD);
							    if (stat == X_OK)
							  	{
									/* The already booked BDL event(CE) is moved to TO_RECORD state for the scheduler to start recording for missing chunks*/		  
									 XDEBUG_LOW_REPORT_4(0u,"series[%d,%d] prog handle:%d, moved to E_INTERNAL_REC_TO_RECORD stat:%d\n",signup_handle.id,signup_handle.row,old_prog_handle,stat);
									 /* The catalog props for the booked UCRID are updated with new locator info */
									 to_continue=XFALSE;
									 *reject_reason = E_XSIGNUP_REJECTION_REASON_OLD_BDL_BEST ;
								}	
							}
							if (stat == X_OK) {
						        stat=CATALOG_RefreshProgram(cat_handle,old_prog_handle);
							}
								
#ifdef XTVSER_DAI_BDL_DELIVERY
                            if (stat == X_OK)
                            {
                                stat = XCATALOG_GetPropNumber (cat_handle,old_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);

                                if (stat == X_OK) {
                                    stat = XCATALOG_GetPropNumber (cat_handle,old_prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
                                    /* Send notification to initiate booking  of the next instance of this asset */
                                    if (stat == X_OK) {
                                        XDEBUG_LOW_REPORT_1(0u," Notify E_BDL_NOTIFY_SCHEDULE_UPDATED for prog_id [%d] \n",prog_id);
                                        XCLIENT_NotifyEvent(E_BDL_NOTIFY_SCHEDULE_UPDATED ,prog_id, 0,client_id);
                                    }
                                }
                            }
#endif

						}   /* rec_stat != E_INTERNAL_REC_TO_RECORD &  rec_stat != E_INTERNAL_REC_START_REQ */
						else
						{
						  /* E_XCATALOG_PROP_INTERNAL_RECORD_STATUS == E_INTERNAL_REC_START_REQ / E_INTERNAL_REC_TO_RECORD */
						  to_continue = XFALSE;
						  *reject_reason = E_XSIGNUP_REJECTION_REASON_OLD_BDL_BEST ;
						}

				  	}
				  	else
				  	{
				  	  /* event_status != E_XEVENT_STAT_SUSPENDED_RECORDING */
					  to_continue = XFALSE;
					  *reject_reason = E_XSIGNUP_REJECTION_REASON_OLD_BDL_BEST ;

				  	}
					
				  }    
		  	} /* else*/ /* current_time.time < content_ref.bdl_content_last_transmission_time */
				
		  	} /* else */ /* Event booking type is BDL */
#endif		  			  
		}/* if(best == BEST_EVENT_IS_PROGRAM_ID)*/
	}

	/*book new event*/
	if ((stat==X_OK)&&(to_continue==XTRUE))
	{
		if(best != XPUSH_RESULT_FIRST_LOCATOR ){
			stat = XPUSHUTIL_MakeContentRefFromContentInfo(&(info->result),(int)best,&content_ref);
		}
		if (stat==X_OK){
			memset(&event_data,0,sizeof(XPUSH_EVENT_DATA)) ;
			stat=XPUSHBOOKER_CreateEventInfo (info,(int)best,&event_data);
		}
		if (stat==X_OK){
			stat=XPUSHBOOKER_BookEvent (signup_list_handle,
									signup_handle,
									&content_ref,
									&event_data,
									cat_handle,
									XTRUE,
									#ifdef  XTVSER_FEATURE_XADS
									&ad_id,
									#endif
									reject_reason);
		}
		
#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
		if ((stat == X_OK)  && (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE)){
			stat=XPUSHBOOKER_LimitFutureBookings (signup_list_handle);
		}
#endif
		/* content conflict means there is something better for another signup, so the old 
		 * locator we found for this signup should be deleted anyway in favor of the other signup.
		 * this can happen in case of no ucrid event being updated with ucrid */
		if ((stat==X_OK) &&	
			(old_prog_handle != XPROGHANDLE_ILLEGAL) &&
			((*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE) || 
			 (*reject_reason == E_XSIGNUP_REJECTION_REASON_CONTENT_CONFLICT))) {

			XDEBUG_LOW_REPORT_3(0u, "del worst [%d,%d] due to best:0x%x\n",
				old_prog_id,old_prog_handle,stat);
			stat = this->table.del_prog_by_reason_func(cat_handle,old_prog_handle,E_XSIGNUP_DELETION_REASON_BEST_EVENT);
		}

		/* Implement YES CQ 125790: delete any catalog entries having the same ucrid if they are marked
            as disappeared; applies to cases where we booked the new event                                                                 */
		if ((stat == X_OK)  && (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE))
		{
			stat = XPUSHBOOKER_DeleteDisappearedUcrid(cat_handle,content_ref.ucrid);
		}
	}

	if ((stat == X_OK)  && (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE)){
		stat=XSIGNUP_GetBookingTypeName (signup_list_handle,signup_handle,type_str);

		XDEBUG_LOW_REPORT_5(0u, "book:%d:[%d,%d]%8s,%x",to_continue,info->crid.handle.id,info->crid.handle.row,type_str,stat);
	}

	/*handle has changed , we should ignore it*/
	if (stat==E_XSIGNUP_INVALID_HANDLE){
	    XDEBUG_HIGH_REPORT_2(0u, "handle has changed:%d,%d\n",signup_handle.id,signup_handle.row);
	    stat=X_OK;
	}
	/* might be tdate error-if error shouldn't stop recursion*/
	else if (stat !=X_OK){
		XDEBUG_ERROR_1(0u, "ERROR:stat=0x%x\n",stat);
		stat=X_OK;
	}

	/*lock psc*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock(cat_handle);
	}
	if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	XDEBUG_LOW_REPORT_3(0u, "cat unlock:[%d,%d]%x\n",info->crid.handle.id,info->crid.handle.row,stat);

	/*write lock db*/
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

	XDEBUG_LOW_REPORT_3(0u, "signup unlock:[%d,%d]%x\n",info->crid.handle.id,info->crid.handle.row,stat);


	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: set signup default properties
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
  \Returns:
\*---------------------------------------------------------------------------*/
	XSTATUS stat=X_OK;
	XDATA data;										/*data*/
	XULONG priority=XPUSH_MIN_PRIORITY;				/* signup def priority*/
	/*set default to resolve*/
	if (stat==X_OK){
	    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_RESOLVE,XTRUE);
	}
	/*set def private data*/
	if (stat==X_OK){
	    data.data= (XUCHAR *)DEF_PRIVATE_DATA_RAM;
		data.length=XSIGNUP_PRIV_RAM_SIZE;
		stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_PRIV_DATA_RAM,&data);
	}
	/*set private data disk*/
	if (stat==X_OK){
		data.data= (XUCHAR *)DEF_PRIVATE_DATA_DISK;
		data.length=XSIGNUP_PRIV_DISK_SIZE;
		stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_PRIV_DATA_DISK,&data);
	}
	/*set def values*/
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_START_EXT,0);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_END_EXT,0);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION,(E_XSIGNUP_DELETION_ACTION)E_XSIGNUP_DELETION_ACTION_BOOKED);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,(F_XSIGNUP_BOOKING_DELETION_CRITERIA)F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL_AND_FAILED);
	}
/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,(F_XSIGNUP_DELETION_FLAGS)F_XSIGNUP_DELETION_FLAGS_NONE);
	}
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/
/* -- End of change -- */
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,F_XPLANNER_FLAGS_SHOWINGS);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_SAVE,E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_STRATEGY,F_XBOOKING_STRATEGY_RECORD);
	}

	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DISK_QUOTA,XQUOTA_ID_DEFAULT);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_HISTORY_STATE,E_XHISTORY_STATE_UNDEF);
    }
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,(F_XSIGNUP_VISIBILITY_FLAGS)F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_PLANNER_VISIBILITY,E_XPLANNER_VISIBILITY_RECORD_SUCCESS);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,(F_XSIGNUP_DONT_BOOK_CRITERIA_FLAGS) F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_NUM_CONTENT,MAX_NUM_CONTENT_ALL);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,priority);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SUPPORTED_FEATURES,(XULONG) E_XPUSH_FEATURES_BASIC);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION_ON_ROLLBACK,E_XSIGNUP_DELETION_ACTION_ROLLBACK_SAME_AS_USUAL);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC,XFALSE);
	}
#ifdef XPUSH_CONFIG_MANREC
	
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,0);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_DURATION,0);
	}
#endif /*XPUSH_CONFIG_MANREC*/
	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle){
/*!<
  \Description: set signup default properties
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
      \- cat_handle : catalog handle
      \- _prog_handle : program handle

  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHDEF_CopyProps)

	XSTATUS stat=X_OK;
	XULONG temp_long;
	XULONG quota;
	E_XSIGNUP_BOOKING_SAVE save;				   /*whether to save signup*/
	XULONG  priority      = XPUSH_MIN_PRIORITY; /*priority      */

    #ifdef XTVSER_DAI_BDL_DELIVERY 
    XBOOL is_strategy_bdl = XFALSE;
    #endif

	/*set save */
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_SAVE,&temp_long);
		if (stat==X_OK){
			save=(E_XSIGNUP_BOOKING_SAVE)temp_long;
		}
	}

#ifdef XTVSER_DAI_BDL_DELIVERY
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
    if((stat==X_OK)&& (is_strategy_bdl != XTRUE ))
    {
#endif
    if ((stat==X_OK)&&(save==E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE)){
            stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XTRUE);
    }
        XDEBUG_LOW_REPORT_2(0u, "-1-keep[0x%x] 0x%x\n",save,stat);
#ifdef XTVSER_DAI_BDL_DELIVERY
    }
#endif


	/*set quota*/
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DISK_QUOTA,&quota);
	}

	if (stat==X_OK){
	   stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DISK_QUOTA_ID,quota);
	}
	XDEBUG_LOW_REPORT_2(0u, "-2-quota[0x%x] 0x%x\n",quota,stat);

	/*copy priority*/
	if (stat==X_OK){
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,&priority);
	}
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
	if (stat==X_OK){
        	stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,priority);
		XDEBUG_LOW_REPORT_2(0u, "-xpush priority[0x%x] 0x%x\n",priority,stat);
	}
	if (stat==X_OK){
        	stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,XPUSH_MIN_PRIORITY);
	}	
#else /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/
	if (stat == X_OK){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,priority);
		XDEBUG_LOW_REPORT_2(0u, "-no xpush priority[0x%x] 0x%x\n",priority,stat);
	}

#endif /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/
	XDEBUG_LOW_REPORT_2(0u, "-3-priority[0x%x] 0x%x\n",priority,stat);

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_CreateEventInfo (XRESOLVE_INFO *info, int best, XPUSH_EVENT_DATA *event_data ){
/*!<
  \Description:
  \Parameters:
      \- info : cridres info
      \- best : index of best event
      \- event_data : event data
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHDEF_CreateEventInfo)
	event_data->start_time		 = info->result.loc_info[best].start_time;
	event_data->duration		 = info->result.loc_info[best].duration;
	event_data->visibility_time  = info->result.loc_info[best].visibility_time;

	return X_OK;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_SetDefInfo (XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
/*!<
  \Description: set default properties to psc
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
	XSTATUS stat=X_OK;

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_CopyInfo (XPUSH_CONTENT_REF *content_ref,XPUSH_EVENT_DATA *event_data,XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
/*!<
  \Description:
  \Parameters:
      \- content_ref :
      \- event_data :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_CopyInfo)	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME,event_data->visibility_time.time);
	}

	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHDEF_HandleExistUcrid (_in_ XRESOLVE_INFO *info,
											 _in_ XPUSH_CONTENT_REF *content_ref,
											 _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                             _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XBOOL *pTo_continue){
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
XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleExistUcrid)	XSTATUS stat=X_OK;

	/*in dtv this should do cr 35*/
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleBookedLocator (_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE prog_handle,
											  _out_ E_XSIGNUP_REJECTION_REASON *reject_reason)
/*!<
  \Description: handle special cases of booked locator
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleBookedLocator)	XSTATUS stat=X_OK;
	XBOOL is_cancelled=XFALSE;
	XBOOL is_sfrb=XFALSE;
	F_XBOOKING_TYPE event_booking_type;


	if (stat==X_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
	}
	if ((stat==X_OK)&&(is_cancelled==XTRUE)){
		*reject_reason = E_XSIGNUP_REJECTION_REASON_CANCELED_LOCATOR;
	}
	if (stat==X_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_REVIEW_BUFFER,&is_sfrb);
	}
	if ((stat==X_OK)&&(is_sfrb==XTRUE)){
		*reject_reason = E_XSIGNUP_REJECTION_REASON_RB_LOCATOR;
	}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	if ((stat==X_OK)){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,&event_booking_type);
		if((stat == X_OK) && (event_booking_type == F_XBOOKING_TYPE_CSER)){
			 XDEBUG_LOW_REPORT_0(0u, "\n Event already booked as PRIME \n");
			*reject_reason = E_XSIGNUP_REJECTION_REASON_CSER_EVENT;
		}
	}
#endif

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleNewLocator (_in_  XCATHANDLE					cat_handle,
										   _in_  XPROGHANDLE			    prog_handle,
										   _out_ E_XSIGNUP_REJECTION_REASON *reject_reason)
/*!<
  \Description: handle special cases of booked locator
  \Parameters:
      \- cat_handle :
      \- prog_handle :
	  \- reject_reason :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XSTATUS stat = X_OK;
	XBOOL   is_rb = XFALSE;

	if (stat==X_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_REVIEW_BUFFER,&is_rb);
	}
	if ((stat==X_OK)&&(is_rb==XTRUE)){
		stat=XCATALOG_FinishProcess (cat_handle,prog_handle,XFALSE);
		if (stat==X_OK){
			*reject_reason = E_XSIGNUP_REJECTION_REASON_SFRB_LOCATOR;
		}
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleBookedLocatorBySignup(_in_ XCATHANDLE cat_handle,
													_in_ XSIGNUP_HANDLE signup_handle,
													_in_ XPUSH_CONTENT_REF *content_ref,
													_in_ XLOCATOR_INFO *locator_info,
													_out_ XBOOL *to_continue)
/*!<
\Description: handle special cases of booked locator
\Parameters: 
\- cat_handle : 
\- prog_handle : 
\Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleBookedLocatorBySignup)
	XSTATUS stat = X_OK;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_booked = XFALSE;

	stat = XPUSHBOOKER_IsLocatorBookedBySignup(cat_handle,
											signup_handle,locator_info,&prog_handle,&is_booked);
	if ( (stat == X_OK) && (is_booked == XTRUE) )
	{
		(*to_continue) = XFALSE;
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_ShouldProgramDeleteByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
			                                     _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete)
/*!<
  \Description: delete a program based on signup policy
  \Parameters:
	\cat_handle-catalog_handle
	\prog_handle-program handle
	\should_delete-should program be deleted
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_ShouldProgramDeleteByPolicy)
		
	XEVENT_STATUS event_status;							/*event status of program*/
	XSTATUS stat=X_OK;									/*function status*/
	*should_delete=XFALSE;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XTRANSCODE_BOOKING_STATUS trans_status = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
#endif	

	/*check event status*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
if((del_action != E_XSIGNUP_DELETION_ACTION_TRANSCODE_BOOKED) && (del_action != E_XSIGNUP_DELETION_ACTION_TRANSCODE_ALL))
{
#endif
	if(stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
}
#endif

    if (stat==X_OK){
        switch (del_action){
            /*don't delete*/
        case E_XSIGNUP_DELETION_ACTION_NONE:
            *should_delete=XFALSE;
            break;
            /*delete all booked*/
        case E_XSIGNUP_DELETION_ACTION_BOOKED:
            switch (event_status){
                case E_XEVENT_STAT_ILLEGAL:
                case E_XEVENT_STAT_RECORD:
                case E_XEVENT_STAT_REMIND:
                    *should_delete=XTRUE;
                break;
                default:
                    *should_delete=XFALSE;
                break;
            }
#ifdef XTVSER_FEATURE_BDL
            break;
            /*delete all suspended recording */
        case E_XSIGNUP_DELETION_ACTION_SUSPENDED:
            if (event_status == E_XEVENT_STAT_SUSPENDED_RECORDING ){
                    *should_delete=XTRUE;
            }
            else{
                    *should_delete=XFALSE;
            }   
#endif
            break;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            /*delete all booked*/
        case E_XSIGNUP_DELETION_ACTION_TRANSCODE_BOOKED:
            stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,(XULONG *)&trans_status);
            if((trans_status == E_XTRANSCODE_BOOKING_STATUS_ILLEGAL) || (trans_status == E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE))
                *should_delete=XTRUE;
            else
                *should_delete=XFALSE;
            break;
                
            /*delete all*/
        case E_XSIGNUP_DELETION_ACTION_TRANSCODE_ALL:
            *should_delete=XTRUE;
            break;

#endif
            /*delete all*/
        case E_XSIGNUP_DELETION_ACTION_ALL:
            *should_delete=XTRUE;
            break;
        case E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY:
            switch (event_status){
                case E_XEVENT_STAT_RECORDED:
                case E_XEVENT_STAT_PARTIAL_RECORDED:
                case E_XEVENT_STAT_PARTIAL_RECORDING:
                case E_XEVENT_STAT_RECORDING:
                /* Failed recordings in series group also should be deleted */
                case E_XEVENT_STAT_FAILED_RECORDING:
                    *should_delete=XTRUE;
                break;
                default:
                    *should_delete=XFALSE;
                break;
            }
            break;
        case E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP:
           /* this case is only to delete the booked events and an on-going record*/
            switch (event_status){
                case E_XEVENT_STAT_RECORDING:
                case E_XEVENT_STAT_ILLEGAL:
                case E_XEVENT_STAT_RECORD:
                case E_XEVENT_STAT_REMIND:
                case E_XEVENT_STAT_REMINDED:
                    *should_delete=XTRUE;
                break;
                default:
                    *should_delete=XFALSE;
                break;
                }
                break;

        default:
            *should_delete=XFALSE;
            break;
        }/*switch del action*/
    }/*if stat*/
    

	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL XPUSHDEF_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle){
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle : signup db view
      \- signup_handle : the signup
      \- cat_handle : catalog handle
      \- prog_handle : program handle
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHDEF_IsProgramPartial)
	XSTATUS stat=X_OK;
	XEVENT_STATUS event_status;
	XBOOL is_partial=XFALSE;

	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	}
	if (stat==X_OK){
		if ((event_status==E_XEVENT_STAT_PARTIAL_RECORDING)||
			(event_status==E_XEVENT_STAT_PARTIAL_RECORDED)){
			is_partial=XTRUE;
		}
		/*should we have here -else,
		if recording is missing 10 seconds, then its partial too?*/

	}
	return is_partial;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_BookingFinished (void)
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_BookingFinished)
    return X_OK;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleStartOfRecording ( _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle)
{
    XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleStartOfRecording)
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle)
{
    XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleEndOfRecording)
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleSuccessEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle)
{
    XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleSuccessEndOfRecording)
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL XPUSHDEF_IsMsg (_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_IsMsg)
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleMsg (_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_HandleMsg)
    return X_OK;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_SchemaChange (_in_ XULONG new_version ,_in_ XULONG old_version)
/*!<
  \Description: DB schema changed
  \Parameters: 
      \- version : version of old schema 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_SchemaChange)	XSTATUS stat = X_OK;
    XDEBUG_LOW_REPORT_2(0u, "version was:%d,now:%d\n",old_version,new_version);
	
	//move to TBR version 
#ifndef DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT
	if ((stat==X_OK)&&(old_version <5)&& (new_version>=5))
#else /*DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT	 defined*/
	/* XPUSHDEF_RollfwdV5  should be called ... So the change in if condition*/
	if ((stat==X_OK)&&(old_version <= 5)&&(new_version>5))
#endif		
	{
		stat=XPUSHDEF_RollfwdV5 (old_version);
	}
	if ((stat==X_OK)&& (old_version >new_version)){
		stat=XPUSHDEF_Rollback (old_version);
	}

#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY	   /* support xpush priority in catalog       */
	if (stat==X_OK){
		stat=XPUSHDEF_XpushPriorityRollfwd ();

#ifdef XPUSH_CONFIG_MOR_FAMILY
		if(stat == E_PSC_TIME_NOT_AVAILABLE)
		{
		   XDEBUG_LOW_REPORT_0(0u, "XPUSHDEF_XpushPriorityRollfwd Without Time Arrived!!! \n");
		   stat=X_OK ;
		}
#endif
		XDEBUG_LOW_REPORT_1(0u, "XPUSHDEF_XpushPriorityRollfwd ended-:0x%x\n",stat);
	}

#endif /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/
    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHDEF_Rollback (XULONG old_version)
/*!<
\Description: rollback feature , that deletes old signups, if they support future signups
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_Rollback)
	XSTATUS stat=X_OK;												/*function status*/
	XSTATUS lock_stat=X_ERROR;										/*lock status*/
	XBOOL is_del=XFALSE;											/*is signup deleted*/
	XBOOL is_temp=XFALSE;											/*is signup temporary*/
	XSIGNUP_LIST_HANDLE signup_list_handle = XSIGNUP_LIST_ILLEGAL;							/*signup view*/
	XSIGNUP_HANDLE new_handle=XSIGNUP_ILLEGAL_HANDLE;				/*current handle in loop*/
	XSIGNUP_HANDLE old_handle=XSIGNUP_ILLEGAL_HANDLE;				/*previous handle in loop*/
	XSIGNUP_OBJ *this;												/*this object*/
	int i=0;														/*counter*/
	XULONG xbit=0x0;												/*bit in bitmask*/
	XULONG features=0x0;											/*features supported by a specific signup*/
	E_XSIGNUP_DELETION_ACTION del_action=0;							/*deletion action to be used if deletion is required*/
	XULONG temp_long=0;												/*temp long*/							
	XBOOL is_last=XFALSE;
	

	this=XSIGNUP_GetThis ();
	stat=this->fatal_error;
	
	XDEBUG_LOW_REPORT_1(0u, "this version features:0x%x\n",version_features_bitmask);
			
	/*first-out of loop -can be locked*/
	if (stat==X_OK){
		signup_list_handle=this->internal_signup_handle;
		stat=XSIGNUP_FindFirst(signup_list_handle,&new_handle);
	}
	if (stat==W_XSIGNUP_NO_ITEM){
			stat=X_OK;
			is_last=XTRUE;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x\n",new_handle.id,new_handle.row,stat);
	}
	/*loop: each time we do write lock, check if handle is valid,and if so, check if needs to be deleted.
	after wards, skip to next handle and delete if needed*/
	while ((stat==X_OK) && (is_last==XFALSE)){
		is_del=XFALSE;
		is_temp=XFALSE;
		/*lock on every iteration*/
		if (stat==X_OK){
			lock_stat=XSIGNUP_WriteLock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
		/*find next*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
		if (stat==W_XSIGNUP_NO_ITEM){
			stat=X_OK;
			is_last=XTRUE;
		}
		/*check if signup handle is valid*/
		if (stat==X_OK){
			stat=XSIGNUP_DB_SetHandle (signup_list_handle,old_handle);
		}
		/*check if needs to be deleted by condition*/
		if (stat==X_OK){
			stat=XSIGNUP_IsDel (signup_list_handle,old_handle,&is_del);
		}
		/*check if needs to be deleted by condition*/
		if (stat==X_OK){
			stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,old_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
		}
		
		/*if not del needs to resolve*/
		if ((stat==X_OK)&&(is_del==XFALSE)&&(is_temp==XFALSE)){
			stat=XSIGNUP_GetPropNumberInternal(signup_list_handle,old_handle,E_XSIGNUP_PROP_SUPPORTED_FEATURES, &features);
			if (stat==X_OK){
				XDEBUG_LOW_REPORT_3(0u, "this signup [%d,%d] features:0x%x\n",old_handle.id,old_handle.row,features);	
				xbit=1;
				for (i=0;i<32;i++){
					if ((features & (xbit<<i)) && (! version_features_bitmask & (xbit<<i))){
						XDEBUG_LOW_REPORT_5(0u, "this feature:0x%x,is supported in signup [%d,%d] but not in version:0x%x,0x%x\n",
							(xbit<<i),old_handle.id,old_handle.row,features,version_features_bitmask);
						stat=XSIGNUP_GetPropNumber  (signup_list_handle,old_handle,E_XSIGNUP_PROP_DELETION_ACTION_ON_ROLLBACK, &temp_long);
						if (stat==X_OK){
							del_action=(E_XSIGNUP_DELETION_ACTION)temp_long;
						}
						/*if deletion action should be changed*/
						if ((stat==X_OK)&& (del_action !=E_XSIGNUP_DELETION_ACTION_ROLLBACK_SAME_AS_USUAL)){ 
							stat=XSIGNUP_SetPropNumber  (signup_list_handle,old_handle,E_XSIGNUP_PROP_DELETION_ACTION,del_action); 
						} 
						if (stat==X_OK){
							XDEBUG_LOW_REPORT_3(0u, "signup [%d,%d] is to be deleted due to feature diffrence with del action:0x%x\n",
							old_handle.id,old_handle.row,del_action);
						
							stat=XSIGNUP_CommitDeleteItem (signup_list_handle,old_handle);
						}
						break; /*signup is deleted already , nothing more to do here*/
					}/*(features & (xbit<<i)) && (! version_features_bitmask & (xbit<<i))*/
				}/*bits loop*/
			}/*if stat of features check*/
		}/*if stat for next signup*/
		
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x",old_handle.id,old_handle.row,stat);
		}
		
		/*unlock before loop iteration*/
		if (lock_stat==X_OK){
			lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
	}/*end of loop*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
	return stat;
}

/*===========================================================================*/
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
PRVFUNC XSTATUS XPUSHDEF_XpushPriorityRollfwd (){

	XDEBUG_DEFINE_FUNC(XPUSHDEF_XpushPriorityRollfwd)    
	XSTATUS stat=X_OK;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XSIGNUP_HANDLE signup_handle;
	XPROGHANDLE prog_handle;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;
	XCATHANDLE cat_handle;
	XSTATUS cat_lock_stat=X_ERROR;
	XULONG priority     = 0;		/*signup priority*/
	XULONG num=0;
	XLONG i=0;
	XPROGRAM_ID prog_id;
	XSTATUS change_stat = X_ERROR;

	TRACEMSG ("");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();
	signup_list_handle=this->internal_signup_handle;
  	cat_handle=this->pvr_xpush_client_handle;
    
	/*SIGNUP lock*/
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	
	/*cat lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*loop to find all related entries*/
	if (stat==X_OK){
		i=0;
		stat=XCATALOG_GetNumItems (cat_handle,&num);
	}
	if (stat==X_OK){
		i=(XLONG) num-1;
		XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
	}
	XDEBUG_LOW_REPORT_2(0u, "===num:%d===0x%x\n",num,stat);

	if (stat ==  X_OK)
		change_stat = CATALOG_SetChangesLoop (XTRUE);
	if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*loop*/
	while ((stat==X_OK)&&(i>=0)){
		signup_handle.id=XSIGNUP_ILLEGAL_ID;
		signup_handle.row=XSIGNUP_ILLEGAL_ROW;
		
		if (stat==X_OK){
			stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
		}
		if (stat==X_OK){

			stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
		}
		
		if (stat == X_OK) {
			    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,&priority);	
		}
		XDEBUG_LOW_REPORT_5(0u, "[%d]prog[%d,%d]xpush pri[0x%x]0x%x\n",i,prog_handle,prog_id,priority,stat);

		/*get signup priority and set if , if signup in prioritizer*/
		if ((stat==X_OK)&& (priority ==0)){
			/*check signup ref*/
			if (stat==X_OK){
				stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
			}
			if (stat==X_OK){
				stat=XSIGNUP_DB_CheckHandle (signup_handle);
			}
			if (stat==X_OK){
				stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,&priority);
			}
			if(stat == X_OK) {
			    stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,priority);	
			}
			if (stat == X_OK) {
			    stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,XPUSH_MIN_PRIORITY);	
			}
			XDEBUG_LOW_REPORT_7(0u, "[%d]prog[%d,%d]sign[%d,%d]pri[0x%x]0x%x\n",i,prog_handle,prog_id,signup_handle.id,signup_handle.row,priority,stat);
		}
		
		if (stat == E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
			stat=X_OK;
		}
		/*decrease i*/
		i--;
	}/*end of loop*/

	if (stat == X_OK)
        stat = CATALOG_ChangeLoopCommit (cat_handle);
    if (change_stat == X_OK)
        change_stat = CATALOG_SetChangesLoop (XFALSE);
    if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*catalog unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*SIGNUP lock*/
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	
	XDEBUG_LOW_REPORT_2(0u, "END:num:%d===0x%x\n",num,stat);

	return stat;
}
#endif /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHDEF_RollfwdV5 (XULONG old_version)
/*!<
\Description: init relevant properties
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHDEF_RollfwdV5)	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	//F_XBOOKING_TYPE type;
	XTIME exp_time;
	this=XSIGNUP_GetThis ();
	/*above version 3- delete everything which isn't series*/
	signup_list_handle=this->internal_signup_handle;
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*since we are in lock , we can change fatal error to ok*/
	if ((stat==X_OK)&&(this->fatal_error==W_XSIGNUP_NOT_READY_YET)){
		//this->fatal_error=X_OK;
	}
	/*find first*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&signup_handle);
	}
	if (stat==W_XSIGNUP_NO_ITEM){
		there_is_next=XFALSE;
		stat=X_OK;
	}
	/*loop*/
	while ((stat==X_OK)&&(there_is_next==XTRUE)){
		/*copy old exp time to new exp time*/
		if (stat==X_OK){
			exp_time.milli=0;
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,(XULONG *)&exp_time.time);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_EXPIRE_TIME,(XULONG)exp_time.time);
		}
		/*set defaults for exisiting signups*/
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SUPPORTED_FEATURES,E_XPUSH_FEATURES_BASIC);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION_ON_ROLLBACK,E_XSIGNUP_DELETION_ACTION_ROLLBACK_SAME_AS_USUAL);
		}
		/*get next*/
		if (stat==X_OK){
			stat=XSIGNUP_FindNextInternal (signup_list_handle,signup_handle,&new_signup_handle);
		}
		if (stat==W_XSIGNUP_NO_ITEM){
			there_is_next=XFALSE;
			stat=X_OK;
		}
		if (stat==X_OK){
			signup_handle=new_signup_handle;
		}/*type checking*/
	}/*while*/
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_DelProgByReason(_in_ XCATHANDLE  cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
										 _in_ E_XSIGNUP_DELETION_REASON del_reason)
/*!<
 \Description: delete program by reason. Either delete it completely or remove 
               to history.
 \Parameters: 
 \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	stat = XSIGNUP_DeleteProgram(cat_handle,prog_handle,E_XSIGNUP_DELETION_MANNER_COMPLETE,del_reason);
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHDEF_HandleDiskConflict (_in_ XMSG *msg,
	                                        _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	                                        _in_ XCATHANDLE cat_handle,
	                                        _in_ XPROGHANDLE prog_handle)
/*!<
\Description: Handle the disk conflict notification if needed.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	return X_OK;
}
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PKGFUNC XSTATUS XPUSHDEF_PPVRCopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle)
{



	XDEBUG_DEFINE_FUNC(XPUSHDEF_PPVRCopyProps)
	XSTATUS stat=X_OK;
	XULONG temp_long;
	XULONG quota;
	E_XSIGNUP_BOOKING_SAVE save;				   /*whether to save signup*/
	XULONG  priority      = XPUSH_MIN_PRIORITY; /*priority      */

	/* If emd is enabled, get the data from the sqlite db */

	/* XSTATUS stat=X_OK; */
	/* XULONG temp_long=0; */
	/* XULONG quota =0; */
	/* E_XSIGNUP_BOOKING_SAVE save;				   whether to save signup*/ 
	/* XULONG  priority      = XPUSH_MIN_PRIORITY; priority      */


	/* Need to query booking priority, save, and quota from the database */
	DBP_XTV_CONTENT_ELEMENT  content_element;
	DBP_XTV_CONTENT_PROPERTY prop_list[3];
	INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,3)  ;

	DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element, E_XSIGNUP_PROP_BOOKING_PRIORITY,content_element.num_of_properties) ; 
	DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element, E_XSIGNUP_PROP_BOOKING_SAVE,content_element.num_of_properties) ; 
	DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element, E_XSIGNUP_PROP_DISK_QUOTA,content_element.num_of_properties) ; 

	stat = SignupGetDataList(signup_list_handle, signup_handle.id, &content_element,NULL);
	/*printf(" XPUSHDEF_ppvrCopyProps SignupGetDataList stat =%d \n",stat);*/

	if(stat == XSTATUS_OK) 
	{
		stat|= SignupGetIntPropValue( &content_element,E_XSIGNUP_PROP_BOOKING_SAVE,&temp_long);
		save=(E_XSIGNUP_BOOKING_SAVE)temp_long;
		stat|= SignupGetIntPropValue( &content_element,E_XSIGNUP_PROP_DISK_QUOTA,&quota);
		stat|= SignupGetIntPropValue( &content_element,E_XSIGNUP_PROP_BOOKING_PRIORITY,&priority);
	}

	/*printf("Status after the SignupGetvalues %d \n",stat);*/
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DISK_QUOTA_ID,quota);
	}

	if ((stat==X_OK)&&(save==E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE)){
		stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XTRUE);
	}

#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,priority);
		XDEBUG_LOW_REPORT_2(0u, "-xpush priority[0x%x] 0x%x\n",priority,stat);
	}
	if (stat==X_OK){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,XPUSH_MIN_PRIORITY);
	}	
#else /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/
	if (stat == X_OK){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,priority);
		XDEBUG_LOW_REPORT_2(0u, "-no xpush priority[0x%x] 0x%x\n",priority,stat);
	}

#endif /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/


	return stat;

}
#endif
/*****************************************************************************
									EOF
 *****************************************************************************/
