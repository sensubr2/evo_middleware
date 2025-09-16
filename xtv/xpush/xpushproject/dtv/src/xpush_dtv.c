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

/*---------------------------------------------------------------------------*/
static XCATHANDLE dtv_cat_handle;
/*---------------------------------------------------------------------------*/
static XSIGNUP_FUNC_TABLE dtv_table;
/*---------------------------------------------------------------------------*/
#define XPUSH_MAX_MID_VERSION			(255) /* max material_id version     */
#define XPUSH_SW_LOWER_BOUND			(30)  /* shifting window lower bound */
#define XPUSH_SW_UPPER_BOUND			(220) /* shifting window upper bound */
/*---------------------------------------------------------------------------*/
/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							   _in_ XSIGNUP_HANDLE signup_handle,
							   _in_ XCATHANDLE cat_handle,
							   _in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_CreateEventInfo (XRESOLVE_INFO *info, 
									 int best, 
									 XPUSH_EVENT_DATA *event_data );
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_CopyInfo (XPUSH_CONTENT_REF *content_ref,
							  XPUSH_EVENT_DATA *event_data,
							  XCATHANDLE cat_handle,
							  XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleExistUcrid (_in_ XRESOLVE_INFO		*info,
										   _in_ XPUSH_CONTENT_REF   *content_ref,
										   _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XSIGNUP_HANDLE      signup_handle,
										   _in_ XCATHANDLE			cat_handle,
										   _in_ XBOOL				*pTo_continue);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleBookedLocatorBySignup(_in_ XCATHANDLE  cat_handle,
												_in_ XSIGNUP_HANDLE  signup_handle,
												_in_ XPUSH_CONTENT_REF *cref,
												_in_ XLOCATOR_INFO	 *locator_info,
												_out_ XBOOL			 *to_continue);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleBookedLocator(_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_IsUpdatedEvent(_in_ XCATHANDLE  cat_handle,
								   _in_ XPROGHANDLE prog_handle,
								   _in_ XPUSH_UCRID	ucrid,	
								   _out_ XBOOL   	*is_updated_event);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_DeleteMIDVersion(_in_ XSIGNUP_HANDLE signup_handle,
									 _in_ XUSHORT material_id,
									 _in_ XUCHAR version,
									 _in_ XCATHANDLE cat_handle,
									 _in_ XBOOL *to_continue);
/*---------------------------------------------------------------------------*/
PRVFUNC int DTV_MIDVersionCmp (_in_ XUCHAR  new_version,
							   _in_ XUCHAR  old_version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_Rollback(_in_ XULONG  old_version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_RollForward(_in_ XULONG  old_version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_DelProgByReason(_in_ XCATHANDLE  cat_handle,
                                    _in_ XPROGHANDLE prog_handle,
							   	    _in_ E_XSIGNUP_DELETION_REASON del_reason);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_DeprecateBrandingID( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle);


#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleDiskConflict (_in_ XMSG *msg,
	                                    _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	                                    _in_ XCATHANDLE cat_handle,
	                                    _in_ XPROGHANDLE prog_handle);
#endif
/*****************************************************************************\
\Functions Bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSH_PROJECT_Init (void)
/*!<
 \Description: init project
 \Parameters: 
   \- : 
 \Returns: 
\*---------------------------------------------------------------------------*/
{
		
	XDEBUG_DEFINE_FUNC(XPUSH_PROJECT_Init)
	
	XSTATUS stat = X_OK;
		
	XDEBUG_LOW_REPORT_0(0u, "R15 for DirecTV\n");
		
	stat = XSIGNUP_GetFatalError();
	
	if (stat == X_OK)
	{
		stat = XCATALOG_Open(&dtv_cat_handle,(XUCHAR *)"PROJ");
	}
	
	dtv_table.ready_func				 = XNULL;
	dtv_table.best_func					 = XNULL; /* a callback set by the EPGE */
	dtv_table.resolve_filter_func		 = XNULL; /* a callback set by the EPGE */
	dtv_table.get_filter_func			 = XNULL; 
	dtv_table.get_sort_func				 = XNULL;
	dtv_table.def_props_func			 = XNULL; /*DTV_DefProps;*/
	dtv_table.should_program_delete_func = XNULL;
	dtv_table.is_program_partial_func	 = XNULL;
	dtv_table.handle_start_of_recording_func=XNULL;
	dtv_table.handle_end_of_recording_func=XNULL;
	dtv_table.handle_success_end_of_recording_func=XNULL;
	dtv_table.copy_props_func			           = DTV_CopyProps;
	dtv_table.create_event_info_func	           = DTV_CreateEventInfo;
	dtv_table.copy_info_func			           = DTV_CopyInfo;
	dtv_table.handle_exist_ucrid_func	           = DTV_HandleExistUcrid;
	dtv_table.handle_booked_locator_func           = DTV_HandleBookedLocator;
	dtv_table.handle_booked_locator_by_signup_func = DTV_HandleBookedLocatorBySignup;
	dtv_table.schema_change_func		           = DTV_SchemaChange;
	dtv_table.del_prog_by_reason_func              = DTV_DelProgByReason;

	#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
    dtv_table.handle_disk_conflict_func            = DTV_HandleDiskConflict;
	#else
        dtv_table.handle_disk_conflict_func            = XNULL   ;
	#endif



	if (stat == X_OK)
	{
		stat = XPUSHDEF_SetProjectFunctions (&dtv_table);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							   _in_ XSIGNUP_HANDLE      signup_handle,
							   _in_ XCATHANDLE          cat_handle,
							   _in_ XPROGHANDLE         prog_handle)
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
	XDEBUG_DEFINE_FUNC(DTV_CopyProps)

	XSTATUS				 stat          = X_OK;
	XULONG				 temp_long     = 0;	
	XULONG				 rec_ext       = 0;	  	 /* for PSC:record extention   */
	XULONG				 history_state = 0;	     /* history state              */
	XPLANNER_VISIBILITY  planner_visibility;     /* planner visibility         */
	F_BOOKING_PLAY_FLAGS play_flags;		     /* play flags                 */
	XUCHAR				 event_name [SIGNUP_SHORT_NAME_SIZE]; /* UI descriptor */
	XBOOL				 is_info_available = XFALSE;


    stat = XPUSHDEF_CopyProps(signup_list_handle,signup_handle,cat_handle,prog_handle);

	/*set don't play until*/
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_PLANNER_VISIBILITY,&temp_long);
		if (stat == X_OK)
		{
			planner_visibility = (XPLANNER_VISIBILITY)temp_long;
		}
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			                          E_XCATALOG_PROP_PLANNER_VISIBILITY,planner_visibility);
	}
	XDEBUG_LOW_REPORT_2(0u, "-2-planner visibility[%d] 0x%x\n",planner_visibility,stat);

	/*set play flags*/
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&temp_long);
		if (stat == X_OK)
		{
			play_flags = (F_BOOKING_PLAY_FLAGS)temp_long;
		}
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			                          E_XCATALOG_PROP_PLANNER_FLAGS,play_flags);
	}
	XDEBUG_LOW_REPORT_2(0u, "-3-play flags[%d],0x%x\n",play_flags,stat);

	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_START_EXT,&rec_ext);
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME_EXTENSION,rec_ext);
	}
	XDEBUG_LOW_REPORT_2(0u, "-4-start extension[0x%x] 0x%x\n",rec_ext,stat);
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_END_EXT,&rec_ext);
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_END_TIME_EXTENSION,rec_ext);
	}	
	XDEBUG_LOW_REPORT_2(0u, "-5-end extension[0x%x] 0x%x\n",rec_ext,stat);

    /*set the history state*/
	if (stat == X_OK){
	    stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_HISTORY_STATE,&history_state);
	}
	if (stat == X_OK){
	   stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_HISTORY_STATE,history_state);
	}
	XDEBUG_LOW_REPORT_2(0u, "-6-history[0x%x] 0x%x\n",history_state,stat);

	/* set the event's name according to the data found in the signup database due to race condition
	 * with SEMS. We want to avoid blank lines in the UI until the correct information is set by the SEMS
	 * In order to guarantee that this property will be set in the context of XSIGNUP_BookEvent,
	 * and not from the context of XSIGNUP_OverrideBooking we check the E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE
	 * flag 
	 */
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
								E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, &is_info_available);
	}
	if ((stat == X_OK) && (is_info_available == XFALSE))
	{
	    stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SHORT_NAME,event_name);
		if (stat==X_OK)
		{
			if (strlen(event_name) > MW_MAX_EVENT_NAME)
			{
				event_name[MW_MAX_EVENT_NAME-1] = '\0';
			}
			stat=XCATALOG_SetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_NAME,event_name);
			XDEBUG_LOW_REPORT_3(0u, "event name: %s (info available %d) 0x%x\n",event_name,is_info_available,stat);
		}
	}

	return (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_CreateEventInfo (XRESOLVE_INFO *info, 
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

	event_data->project.display_order   = info->result.loc_info[best].display_order;
	event_data->project.sub_group_order = info->result.loc_info[best].sub_group_order;
    event_data->project.material_id     = info->result.loc_info[best].material_id;
	event_data->project.version         = info->result.loc_info[best].version; 
    /*event_data->project.branding_id   = info->result.loc_info[best].branding_id;*/	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_CopyInfo (XPUSH_CONTENT_REF *content_ref,
						      XPUSH_EVENT_DATA  *event_data,
						      XCATHANDLE        cat_handle,
						      XPROGHANDLE       prog_handle)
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
	XDEBUG_DEFINE_FUNC(DTV_CopyInfo)

	XSTATUS stat       = X_OK;
	XULONG  temp_long  = 0; 	 /*read properties*/

	stat = XPUSHDEF_CopyInfo(content_ref,event_data,cat_handle, prog_handle);

	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			                          E_XCATALOG_PROP_PLANNER_SORT_ORDER,
									  event_data->project.display_order);
	}
	XDEBUG_LOW_REPORT_2(0u, "-1-sort order:%d,stat:0x%x\n",prog_handle,stat);

	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,
									E_XCATALOG_PROP_PLANNER_SORT_SUB_ORDER,
									 event_data->project.sub_group_order);
	}
			
	XDEBUG_LOW_REPORT_2(0u, "2-sub group order:%d,stat:0x%x\n",prog_handle,stat);

	if (stat == X_OK) 
	{
		temp_long = (XULONG)event_data->project.material_id;

		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			  						  E_XCATALOG_PROP_MATERIAL_ID, temp_long);
	}
	XDEBUG_LOW_REPORT_2(0u, "3-mid:%d,stat:0x%x\n",prog_handle,stat);

	if (stat == X_OK) 
	{
		temp_long = (XULONG)event_data->project.version;
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
									  E_XCATALOG_PROP_MATERIAL_ID_VERSION, temp_long);
	}
	XDEBUG_LOW_REPORT_2(0u, "4-mid version:%d,stat:0x%x\n",prog_handle,stat);
	
#if CR136
	if (stat == X_OK) 
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_BRANDING_ID,  event_data->project.branding_id);
	}
	XDEBUG_LOW_REPORT_2(0u, "5-barnding id:%d,stat:0x%x\n",prog_handle,stat);
#endif /*CR136*/

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleExistUcrid (_in_ XRESOLVE_INFO       *info,
									  _in_ XPUSH_CONTENT_REF   *content_ref,
									  _in_ XSIGNUP_LIST_HANDLE signup_list_handle, /*To Remove*/
									  _in_ XSIGNUP_HANDLE      signup_handle, /* To Remove*/
									  _in_ XCATHANDLE          cat_handle,
									  _in_ XBOOL		       *pTo_continue)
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
	XDEBUG_DEFINE_FUNC(DTV_HandleExistingUcrid)

	XSTATUS stat		 = X_OK;
	XUSHORT material_id  = 0; /* the material id */
	XUCHAR  version      = 0; /* the material_id version */


   	   /* specifying a material_id of zero in a CRID is not valid as zero is reserved to 
		* mean either unspecified material_id or version */
		material_id = info->result.loc_info[XPUSH_RESULT_FIRST_LOCATOR].material_id;
		if ( material_id > XPUSH_UNSPECIFIED_MID)
		{
			version	= info->result.loc_info[XPUSH_RESULT_FIRST_LOCATOR].version;
		stat = DTV_DeleteMIDVersion(info->crid.handle,
										material_id,
										version,
										cat_handle,
										pTo_continue);
		}

	XDEBUG_HIGH_REPORT_3(0u, "material_id = %d, version = %d, 0x%x\n",material_id,version,stat);

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleBookedLocator(_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle,
										_out_ E_XSIGNUP_REJECTION_REASON *reject_reason)
/*!<
\Description: 
\Parameters: 
  \- cat_handle:
  \- prog_handle:
\*---------------------------------------------------------------------------*/
{
	XSTATUS			stat = X_OK;
	XEVENT_STATUS   ev_status;
	stat = XPUSHDEF_HandleBookedLocator(cat_handle,prog_handle,reject_reason);
	if (stat == X_OK)
	{
		/* check if failed */
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
		if 	((stat == X_OK) && (ev_status == E_XEVENT_STAT_FAILED_RECORDING)) 
		{
			stat = DTV_DelProgByReason(cat_handle,
								   prog_handle,
								   E_XSIGNUP_DELETION_REASON_FAILED_LOCATOR);
		}
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_HandleBookedLocatorBySignup(_in_ XCATHANDLE  cat_handle,
												_in_ XSIGNUP_HANDLE  signup_handle,
												_in_ XPUSH_CONTENT_REF *cref,
												_in_ XLOCATOR_INFO	 *locator_info,
												_out_ XBOOL			 *to_continue)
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
	XSTATUS		 stat	          = X_OK;
	XPROGHANDLE  prog_handle      = XPROGHANDLE_ILLEGAL;
	XBOOL	     is_updated_event = XFALSE;
	XBOOL		 is_booked        = XFALSE;

	
	stat = XPUSHBOOKER_IsLocatorBookedBySignup(cat_handle,
										      signup_handle,
										      locator_info,
										      &prog_handle,
										      &is_booked);	
	if ( (stat == X_OK) && (is_booked == XTRUE) )
	{
		(*to_continue) = XFALSE;
		stat = DTV_IsUpdatedEvent(cat_handle,
										  prog_handle,
										  cref->ucrid,
										  &is_updated_event);

		if ( (stat == X_OK) && (is_updated_event == XTRUE) )
		{
			(*to_continue) = XTRUE;
			stat = DTV_DelProgByReason(cat_handle,prog_handle,E_XSIGNUP_DELETION_REASON_EVENT_UPDATE);
		} /* is_place_holder */
	} /* is_booked */
	
	return (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_IsUpdatedEvent(_in_  XCATHANDLE  cat_handle,
								   _in_  XPROGHANDLE prog_handle,
								   _in_  XPUSH_UCRID ucrid,	
								   _out_ XBOOL       *is_updated_event)
/*Description: An updated event can replace a place holder or an episode that was 
			   scheduled for the same time. 
			   If the event has changed from a place holder to a real event, the place 
			   holder is deleted and the new one will be booked. 
			   
  \Parameters: 
  \cat_handle:     - cat_handle
  \prog_handle     - handle for signup
  \is_place_holder - place holder or a real event
  \Returns: X_OK if command was successfully processed, otherwise error.
-----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_IsUpdatedEvent)

	XSTATUS		   stat				  = X_OK;
	XBOOL		   is_cancelled		  = XFALSE;
    XBOOL		   is_old_disappeared = XFALSE;
	XPUSH_UCRID    cat_ucrid;
	XEVENT_STATUS  ev_status;		/*event status*/

	stat = XSIGNUP_GetCatalogUcrid(cat_handle,prog_handle,&cat_ucrid);
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_DISAPPEARED,&is_old_disappeared);

	}
	/* we check for a UCRID change to handle both, place holder or an episode change. 
	   We will also replace the old event if it is disappeared. This check is done here to handle
	   edge cases that SEMS cannot handle. I the booked PO changes while the STB is shut off, SEMS has
	   no way to identify the PO as 'moved' and it will notify 'disappeared'. 
	   According to Peter Gibbs,there is no issue of race condition between SEMS and Crid Resolver as SEMS 
	   will always notify disappeared before Crid Resolver picks up the changed PO. */
	if ( (stat == X_OK) && ((cat_ucrid != ucrid) || (is_old_disappeared == XTRUE)) )
	{ 
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
		}
		/* we check for canceled in order not to book a locator that was rejected by the user */
		if ((stat == X_OK) && 
			(is_cancelled == XFALSE) && 
			((ev_status == E_XEVENT_STAT_RECORD) || (ev_status == E_XEVENT_STAT_REMIND)))
		{
			(*is_updated_event) = XTRUE;
			XDEBUG_LOW_REPORT_2(0u, "place holder event is updated.. place holder = %d, new = %d\n", 
							cat_ucrid,ucrid);
		}
		else 
		{
#ifdef XPUSH_CONFIG_DEBUG_ON
			if (is_cancelled == XTRUE)
			{
				XDEBUG_LOW_REPORT_2(0u, "place holder event is NOT updated as it was CANCELLED... place holder = %d,new = %d,is_cancelled:%d\n",
								cat_ucrid,ucrid);
			}					
#endif /*XPUSH_CONFIG_DEBUG_ON*/
		} /* replace event */
	} /* place holder -> real event */
	return (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_DeleteMIDVersion(_in_  XSIGNUP_HANDLE      signup_handle,
									 _in_  XUSHORT             material_id,
									 _in_  XUCHAR              version,
									 _in_  XCATHANDLE          cat_handle,
									 _out_ XBOOL               *to_continue)
/*!<
\Description: If the material_id is already recorded in the catalog with a lower 
			  version and belongs to the same signup, then delete the existing 
			  material_id. If a content was recorded from a CRID without a material_id 
			  parameter then it will not be possible to replace that content.

 \Parameters:  signup_list_handle - A handle to the signup database
               signup_handle      - A handle to the signup
			   material_id        - The new material_id
			   version  		  - The material_id version
			   cat_handle 		  - A handle to the catalog
 \Returns:     XSTATUS_OK if successful, an error value otherwise
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteMIDVersion)

	XSTATUS		   stat=X_OK;
	XSIGNUP_HANDLE temp_signup_handle;	/*catalog program signup handle*/
	XPROGHANDLE    temp_handle;			/* handle to the program found in the catalog */
	XULONG         cat_size;			/*amount of programs in Catalog*/
	XULONG         temp_long       = 0; /*for reading properties */
	int			   diff	           = 0;	/* difference before old and current mid versions */
	int            i               = 0;	/* counter: entry index in the catalog */
	XUSHORT        old_material_id = XPUSH_UNSPECIFIED_MID;	   /*material_id found in the catalog */
	XUCHAR         old_version     = XPUSH_UNSPECIFIED_VERSION;/*the version of the material_id found in the catalog */


	/* Iterate over the Catalog. The catalog handle is this->pvr_cat_handle which excludes 
	* Manual recurring and review buffer events (E_XFILTER_SCHEDULE_EVENTS)
	* 1) Manual recurring - have no material_id so version is irrelevant
	* 2) Review buffer    - we do not update review buffer events 
	* Deleting SFRB events will not create any problem as the PSC will unset the 'save' 
	* bit and the best event will disregard the RB event so the new material_id will be 
	* booked with the new version.
	*/
	if (stat == X_OK)
	{
		stat=XCATALOG_GetNumItems(cat_handle,&cat_size);
	}
	if (stat == X_OK)
	{
		/* iterate in a descending order, since if we delete a program, higher entries
		 * indices may change as the deleted program will be filtered out upon deletion */
		for (i = (int)(cat_size-1); i >=0 ; --i)
		{
			stat=XCATALOG_GetItem(cat_handle,&temp_handle,i);
			if (stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber(cat_handle,temp_handle,
											  E_XCATALOG_PROP_MATERIAL_ID,&temp_long);
				old_material_id = (XUSHORT)temp_long;

				XDEBUG_HIGH_REPORT_3(0u, "new material_id = %d, catalog material_id = %d, catalog handle:%d\n",
								material_id,old_material_id,temp_handle);
				/* if material_id are equal, check that they belong to the same signup.
				* note that if (material_id == 0), it is not possible to replace its 
				* content. There is no need to check it here as (material_id > 0) */
				if ( (stat == X_OK) && (old_material_id == material_id) )
				{
					/*Get signup handle*/
					if (stat == X_OK)
					{
						stat = XSIGNUP_GetCatalogSignupHandle(cat_handle,temp_handle,&temp_signup_handle);
					}

					if ( (stat == X_OK) &&
						 (XSIGNUP_HandleCmp(signup_handle,temp_signup_handle) == 0) ) 
					{
						/* Perform Version check. If the material_id version, found in the 
						* catalog, is lower than new material_id, then delete the program */
						if (stat == X_OK) 
						{
							stat = XCATALOG_GetPropNumber(cat_handle,temp_handle, 
										E_XCATALOG_PROP_MATERIAL_ID_VERSION,&temp_long);
							old_version = (XUCHAR)temp_long;
						}
						if (stat == X_OK) 
						{ 
							diff = DTV_MIDVersionCmp(version, old_version);
							if (diff > 0) /* replace mid versions */
							{
								XDEBUG_LOW_REPORT_0(0u, "material_id version update needed...");
								stat = DTV_DelProgByReason(cat_handle,temp_handle,
														E_XSIGNUP_DELETION_REASON_MID_UPDATE);
							}
							else if (diff < 0) /* leave old version */
							{
								(*to_continue) = XFALSE;
								XDEBUG_LOW_REPORT_0(0u, "material_id version update NOT needed...");
							}
							else /* (diff == 0), the appropriate event for this version is chosen by BestEvent */
							{
								XDEBUG_LOW_REPORT_0(0u, "versions are the same. resolution is left to BestEvent");
							}
							XDEBUG_LOW_REPORT_6(0u, "old program handle: %d, material_id: %d [%d,%d], old version: %d, new version:%d\n",
									temp_handle,material_id,temp_signup_handle.id,
									temp_signup_handle.row,	old_version,version);
						} /* stat */
					} /* equal signup handles */
				}/* equal material_id */
			} /* stat */
		} /* loop over the catalog */
	} /* stat */
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC int DTV_MIDVersionCmp (_in_ XUCHAR  new_version,
								   _in_ XUCHAR  old_version)
/*!<
 \Description: compare 2 material_id versions. 
  Note that in order to allow roll-over of the version, a version less 
  than 30 shall replace a version greater than 220.
  \Parameters: 
  \new_version - currently resolved material_id version
  \old_version - catalog existing material_id version
  \Returns: 0 if equal, 1 if new version > old_version, otherwise -1.
\*---------------------------------------------------------------------------*/
{
	int ret = -1;

	/* version of zero means that version is not signaled and any greater version wins */
	if ((0 == old_version) && (0 < new_version))
	{
		ret = 1;
	}
	/* old version is less than shifting window lower bound */
	if ((0 < old_version) && (old_version < XPUSH_SW_LOWER_BOUND))
	{
		if ((old_version < new_version) && (new_version <= XPUSH_SW_UPPER_BOUND))
		{
			ret = 1;
		}
	}
	/* old version is within shifting window */
	if ((XPUSH_SW_LOWER_BOUND <= old_version) && (old_version <= XPUSH_SW_UPPER_BOUND))
	{
		if (old_version < new_version)
		{
			ret = 1;
		}
	}
	/* old version is greater than shifting window upper bound */
	if ((XPUSH_SW_UPPER_BOUND < old_version) /*&& (old_version <=XPUSH_MAX_MID_VERSION)*/ )
	{
		if ((old_version < new_version) || 
			((0 < new_version) && (new_version < XPUSH_SW_LOWER_BOUND)))
		{
			ret = 1;
		}
	}
	else if (old_version == new_version)
	{
		ret = 0;
	}

	return (ret);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version)
/*!<
\Description: support xsignup database schema change (roll forward/backward)
\Parameters: version - database old version
\- version :
\Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS      stat             = X_OK;   /* function status     */
	XSTATUS      signup_lock_stat = X_ERROR;/* signup lock status  */
	XSIGNUP_OBJ *this;						/* this object         */

	this = XSIGNUP_GetThis ();

	stat=XPUSHDEF_SchemaChange (new_version,old_version);

	/*lock signup database */
	if (stat == X_OK)
	{
		signup_lock_stat = XSIGNUP_ReadLock(this->internal_signup_handle);
	}
	if ((signup_lock_stat != X_OK) && (stat == X_OK)) 
	{
		stat = signup_lock_stat;
	}

	if (old_version < new_version)
	{
		stat = DTV_RollForward(old_version);
	}
	else /* (old_version > XSIGNUP_DB_VERSION) cannot be equal because checked in generic code*/
	{
		stat = DTV_Rollback(old_version);
	}

	/*unlock signup database */
	if (signup_lock_stat == X_OK)
	{
		signup_lock_stat = XSIGNUP_ReadUnlock(this->internal_signup_handle);
	}
	if ((signup_lock_stat != X_OK) && (stat == X_OK))
	{
		stat = signup_lock_stat;
	}

	return stat;
}
 
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_RollForward(_in_ XULONG old_version)
/*!<
 \Description: delete program by reason. Either delete it completely or remove 
               to history.
 \Parameters: 
 \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	XSIGNUP_OBJ *this;		
	int i;

	
	this = XSIGNUP_GetThis ();

	/* go through all schemes and update the SIGNUP_DB accordingly */

	for ( i = (int)old_version ; i < XSIGNUP_DB_VERSION ; ++i)
	{
		switch (i)
		{
		case 0:
			/* in all other schema changes there is nothing to do */
			break;
		case 1:
			/* in all other schema changes there is nothing to do */
			break;
		case 2:
			/* in all other schema changes there is nothing to do */
			break;
		case 3:
			/* Go through all events that belong to the signup in the catalog and set 
			   the branding_id property to the existing value in the signup database */
			if (stat == X_OK)
			{
				stat = DTV_DeprecateBrandingID(this->internal_signup_handle);
			}
			break;
		
		default:
			/* in all other schema changes there is nothing to do */
			break;
		}
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_Rollback(_in_ XULONG old_version)
/*!<
 \Description: delete program by reason. Either delete it completely or remove 
               to history.
 \Parameters: 
 \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	int i;

	/* go through all schemes and update the SIGNUP_DB accordingly */
	for ( i = (int)old_version ; i > XSIGNUP_DB_VERSION ; --i)
	{
		switch (i)
		{
		case 0:
			/* in all other schema changes there is nothing to do */
			break;
		default:
			/* in all other schema changes there is nothing to do */
			break;
		}
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_DelProgByReason(_in_ XCATHANDLE  cat_handle,
                                    _in_ XPROGHANDLE prog_handle,
								    _in_ E_XSIGNUP_DELETION_REASON del_reason)
/*!<
 \Description: delete program by reason. Either delete it completely or remove 
               to history.
 \Parameters: 
 \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS					  stat = X_OK;
	XEVENT_STATUS			  event_status;
	F_XBOOKING_TYPE			  booking_type;	/* type of new program*/
	XULONG 					  planner_flags = 0;
	E_XSIGNUP_DELETION_MANNER del_manner;

	switch (del_reason)
	{
		case E_XSIGNUP_DELETION_REASON_NEW_IS_LOWER:
		case E_XSIGNUP_DELETION_REASON_CONTENT_CONF:
		case E_XSIGNUP_DELETION_REASON_OVER_LIMIT:
		case E_XSIGNUP_DELETION_REASON_BEST_EVENT:
		case E_XSIGNUP_DELETION_REASON_VIA_CAP:
		case E_XSIGNUP_DELETION_REASON_EVENT_UPDATE:
		case E_XSIGNUP_DELETION_REASON_MID_UPDATE:
		case E_XSIGNUP_DELETION_REASON_FAILED_LOCATOR:		
	
			del_manner = E_XSIGNUP_DELETION_MANNER_COMPLETE;
			break;

		case E_XSIGNUP_DELETION_REASON_TO_DEL_BY_CRITERIA:
		case E_XSIGNUP_DELETION_REASON_DEL_CRITERIA:
		case E_XSIGNUP_DELETION_REASON_DISK_CONF:
		case E_XSIGNUP_DELETION_REASON_MAX_CONTENT:	
		case E_XSIGNUP_DELETION_REASON_POLICY:
		
			del_manner = E_XSIGNUP_DELETION_MANNER_HISTORY;
			break;
	
		case E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED:
			/*check event status*/
			stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);	
			if (stat == X_OK)
			{
				/* Generally, XPUSH relates to current and past events in the same 
				* manner, and this is an exception to that concept */
				if ((event_status == E_XEVENT_STAT_PARTIAL_RECORDED) ||
					(event_status == E_XEVENT_STAT_RECORDED))
				{
					del_manner = E_XSIGNUP_DELETION_MANNER_HISTORY;
				}
				else
				{
					del_manner = E_XSIGNUP_DELETION_MANNER_COMPLETE;
				}
			}
			break;
	} /* switch */

	/* Deletion of a PUSH Content */
	if (stat == X_OK) 
	{			 
		/* check for booking type as PUSH content is never removed to history */
		stat = XCATALOG_GetPropNumber (cat_handle,
									   prog_handle,
									   E_XCATALOG_PROP_BOOKING_TYPE,
									   (XULONG *)&booking_type);

		if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_PUSH))
		{
			/* CR 152: If a push content was purchased and viewed (only past locators) 
			* then it must appears in Purchases History. 
			* If the F_XPLANNER_FLAGS_SCHEDULER_PURCHASES is unset, it shall be removed 
			* from all UI Screens whatsoever. */
			stat = XCATALOG_GetPropNumber (cat_handle,
										  prog_handle,
										  E_XCATALOG_PROP_PLANNER_FLAGS,
										  (XULONG *)&planner_flags);
			if ((stat == X_OK) && 
				((planner_flags & F_XPLANNER_FLAGS_SCHEDULER_PURCHASES) == 0))
			{
				del_manner = E_XSIGNUP_DELETION_MANNER_COMPLETE;
			}
		} /* booking_type & F_XBOOKING_TYPE_PUSH */
	}
	if (stat == X_OK)
	{
		stat = XSIGNUP_DeleteProgram(cat_handle,prog_handle,del_manner,del_reason);
	}
	return (stat);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTV_DeprecateBrandingID( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle)
/*!<
\Description: deprecate branding id property 
\Parameters: 
\Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS        stat          = X_OK;
#if CR136
	XSTATUS        cat_lock_stat = X_ERROR; /* catalog lock status                  */
	XCATHANDLE     cat_handle;		 	    /* catalog handle                       */
	XPROGHANDLE    temp_prog_handle;   	    /* program handle                       */
	XSIGNUP_HANDLE signup_handle;	        /* signup handle                        */
	XULONG         num_items   = 0;			/* number of items in client filter     */
	XULONG		   branding_id = 0;         /* branding_id from the signup database */
	int            i           = 0;   		/* loop counter                         */
	XSIGNUP_OBJ    *this;	 	    	    /* this object                          */


	this = XSIGNUP_GetThis ();
	cat_handle = this->pvr_xpush_client_handle;

	/*lock catalog */
	if (stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock(cat_handle);
	}
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
	{
		stat = cat_lock_stat;
	}
	/*get num items*/
	if (stat == X_OK)
	{
		stat = XCATALOG_GetNumItems(cat_handle,&num_items);
	}
	for (i = (int)(num_items-1); ((i>=0) && (stat == X_OK)) ; --i)
	{
		stat = XCATALOG_GetItem(cat_handle,&temp_prog_handle,i);
		if (stat == X_OK)
		{
			stat = XSIGNUP_GetCatalogSignupHandle(cat_handle,temp_prog_handle,&signup_handle);
		}
		if (stat == X_OK)
		{
			stat = XSIGNUP_GetPropNumber(signup_list_handle,signup_handle,E_XSIGNUP_PROP_BRANDING_ID,&branding_id);
		}
		if (stat == X_OK)
		{
			stat = XCATALOG_SetPropNumber(cat_handle,temp_prog_handle,E_XCATALOG_PROP_BRANDING_ID,branding_id);
		}
	}
	/*unlock catalog */
	if (cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock(cat_handle);
	}
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
	{
		stat = cat_lock_stat;
	}
#endif /*CR136*/
	return (stat);
}

/*---------------------------------------------------------------------------*/
#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM 
PRVFUNC XSTATUS DTV_HandleDiskConflict (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle){
/*!<
  \Description: handle disk conflict notifications notifications
  \Parameters: 
	  \- msg:the notification parameters
	  \- signup_list_handle :signup db view
      \- cat_handle : catalog handle
      \- prog_handle : program handle-of the program whos recording state has changed
  \Returns: 
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(DTV_HandleDiskConflict)

	XSTATUS stat=X_OK;					/*function status*/
	XSTATUS cat_lock_stat=X_ERROR;		/*catalog lock*/
	XSTATUS open_stat=X_ERROR;			/*open conflict status*/
	XULONG quota;						/*program quota*/
	XPROGRAM_ID prog_id;				/*id of conflicting program*/
	XCONHANDLE con_handle;				/*conflict*/
	XCATHANDLE con_cat_handle;			/*conflict catalog*/
	XPROGHANDLE con_prog_handle;		/*conflict programs*/
	XBOOL is_resolved=XFALSE;		/*is conflict resolved*/
	XULONG num=0;						/*num of programs*/
	XULONG i=0;							/*counter*/
	
	XSIGNUP_OBJ* this;

	this = XSIGNUP_GetThis();

	/*NOTE: there is no signup lock in this function 
	as we don't access signup db at all*/
	
	/*lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	
	/*check if net quota*/
	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DISK_QUOTA_ID,&quota);
	}
	/*NOTE : NET_QUOTA==XQUOTA_ID_DEFAULT*/
	if ((stat==X_OK)&&(quota==XQUOTA_ID_DEFAULT)){
		/*get program id*/
		if (stat==X_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
		}
		XDEBUG_LOW_REPORT_2(0u, "%d,%d,causing conf\n",prog_id,prog_handle);
		/*open conflict*/
		if (stat==X_OK){
			open_stat=XCONFLICT_Open (&con_handle,prog_id,E_XCONFLICT_TYPE_DISK_IMMEDIATE,E_XSORT_DISK_PRIORITY);
		}
		if ((open_stat!=X_OK)&&(stat==X_OK)){
			stat=open_stat;
		}
		/*get the catalog of conflict*/
		if (stat==X_OK){
			stat=XCONFLICT_GetCatalog (con_handle,&con_cat_handle);
		}
		/*find how many programs in conflcit*/
		if (stat==X_OK){
			stat=XCATALOG_GetNumItems (con_cat_handle,&num);
		}
		/*delete all programs which cause conflict-loop from end to begin*/
		while ((stat==X_OK)&&(i<num)){
			stat=XCATALOG_GetItem (con_cat_handle,&con_prog_handle,(XULONG) i);
			/*delete program*/
			if (stat==X_OK){
			    stat=this->table.del_prog_by_reason_func (con_cat_handle,con_prog_handle,E_XSIGNUP_DELETION_REASON_DISK_CONF);
			}
			/*check is there still a conflict*/
			if (stat==X_OK){
				stat=XCONFLICT_IsResolved (con_handle,&is_resolved);
			}
			/*if no more conflict-break*/
			if ((stat==X_OK)&&(is_resolved==XTRUE)){
				break;
			}
			i++;
		}/*while*/
		/*close catalog*/
		if (open_stat==X_OK){
			open_stat=XCONFLICT_Close (con_handle);
		}
		if ((open_stat!=X_OK)&&(stat==X_OK)){
			stat=open_stat;
		}
	}/*if net quota*/
	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	return stat;
}
#endif /* XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM */
