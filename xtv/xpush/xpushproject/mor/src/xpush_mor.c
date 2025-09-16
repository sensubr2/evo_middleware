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

#if defined (XTVSER_FEATURE_BDL) ||( XTVSER_FEATURE_XADS)
#include "xinfo.h"
#include "ctlg.h"
#include "x37_ctlg.h"
#endif
#if defined (XTVSER_FEATURE_XTAG)	
#include "x37_xtag.h"
#endif
#ifdef XPUSH_CONFIG_MOR_FAMILY
#include "xpushcommon_common.h"
/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)
/*---------------------------------------------------------------------------*/
static XCATHANDLE mor_cat_handle;
/*---------------------------------------------------------------------------*/
static XSIGNUP_FUNC_TABLE mor_table;
/*---------------------------------------------------------------------------*/
#define XSIGNUP_TAG_HANDLE_ILLEGAL   ((XUSHORT) 0xFFFFFFFF)  /*!< @brief illegal tag handle value */
/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
#if defined (XTVSER_FEATURE_XADS)

PRVFUNC XBOOL MOR_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle);							  
/*---------------------------------------------------------------------------*/
#endif
#if defined (XTVSER_FEATURE_BDL)
PRVFUNC XSTATUS MOR_CopyInfo (XPUSH_CONTENT_REF *content_ref,
							  XPUSH_EVENT_DATA *event_data,
							  XCATHANDLE cat_handle,
							  XPROGHANDLE prog_handle);
/*
PRVFUNC XSTATUS MOR_HandleBookedLocatorBySignup(_in_ XCATHANDLE cat_handle,
													_in_ XSIGNUP_HANDLE signup_handle,
													_in_ XPUSH_CONTENT_REF *content_ref,
													_in_ XLOCATOR_INFO *locator_info,
													_out_ XBOOL *to_continue);
*/

/*---------------------------------------------------------------------------*/
#endif



PRVFUNC XSTATUS MOR_CreateEventInfo (XRESOLVE_INFO *info, 
									 int best, 
									 XPUSH_EVENT_DATA *event_data );
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollbackV3 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollfwdV5 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollfwdV7 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollfwdV8 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollfwdV9 (XULONG version);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollfwdV10 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS MOR_RollfwdV11 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS MOR_RollfwdV12 (XULONG version);
/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS MOR_RollfwdV14 (XULONG version);
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS MOR_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							  _in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							   _in_ XSIGNUP_HANDLE signup_handle,
							   _in_ XCATHANDLE cat_handle,
							   _in_ XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_HandleStartOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_HandleEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_HandleSuccessEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
PRVFUNC XSTATUS MOR_HandleDiskConflict (_in_ XMSG *msg,
	                                    _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE prog_handle);
#endif /*XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM*/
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
		
	XDEBUG_LOW_REPORT_0(0u, "PROJECT is ... for MOR \n");
		
	stat = XSIGNUP_GetFatalError();
	
	if (stat == X_OK)
	{
		stat=XCATALOG_Open(&mor_cat_handle,(XUCHAR *)"PROJ");
	}
	
	mor_table.ready_func				 = XNULL;
	mor_table.internal_ready_func        = XNULL;
	mor_table.best_func					 = XNULL; /* a callback set by the EPGE */
	mor_table.resolve_filter_func		 = XNULL; /* a callback set by the EPGE */
	mor_table.get_filter_func			 = XNULL; 
	mor_table.get_sort_func				 = XNULL;
	mor_table.def_props_func			 = MOR_DefProps;
	mor_table.should_program_delete_func = XNULL;
	#if defined (XTVSER_FEATURE_XADS)
	mor_table.is_program_partial_func	 = MOR_IsProgramPartial ;
	#else
	mor_table.is_program_partial_func	 = XNULL;
	#endif
	mor_table.copy_props_func			 = MOR_CopyProps;
	mor_table.create_event_info_func	 = MOR_CreateEventInfo;
	#if defined (XTVSER_FEATURE_BDL) 
	mor_table.copy_info_func			 = MOR_CopyInfo; 
	#else
	mor_table.copy_info_func			 = XNULL;
	#endif

	mor_table.handle_exist_ucrid_func	 = XNULL;
	mor_table.handle_booked_locator_func = XNULL;
/*
	#if defined (XTVSER_FEATURE_BDL) 
	mor_table.handle_booked_locator_by_signup_func = MOR_HandleBookedLocatorBySignup;
	#else */
	mor_table.handle_booked_locator_by_signup_func = XNULL;
	/* #endif */
	mor_table.schema_change_func		 = MOR_SchemaChange;
	mor_table.del_prog_by_reason_func    = XNULL;
	mor_table.handle_start_of_recording_func=MOR_HandleStartOfRecording;
	mor_table.handle_end_of_recording_func=MOR_HandleEndOfRecording;
	mor_table.handle_success_end_of_recording_func=MOR_HandleSuccessEndOfRecording;
 
#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
    mor_table.handle_disk_conflict_func  = MOR_HandleDiskConflict;
#else
    mor_table.handle_disk_conflict_func  = XNULL;
#endif /*#XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM*/
	mor_table.get_service_info_func = XNULL; /* a callback to be set by the EPGE */


	if (stat == X_OK)
	{
		stat = XPUSHDEF_SetProjectFunctions (&mor_table);
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version)
/*!<
\Description: support xsignup database schema change (roll forward/backward)
\Parameters: version - database old version
\- version :
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_SchemaChange)
	XSTATUS stat = X_OK;

	stat=XPUSHDEF_SchemaChange (new_version,old_version);
	/*above version 3- delete everything which isn't series*/
	if ((stat==X_OK)&&(old_version > 3)&&(new_version<=3)){
		MOR_RollbackV3 (old_version);
	}
	//move to TBR version 
#ifndef DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT	
	if ((stat==X_OK)&&(old_version < 5)&&(new_version >= 5))
#else /*DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT	 defined*/
		/* MOR_RollfwdV5  should be called ... So the change in if condition*/
	if ((stat==X_OK)&&(old_version <= 5)&&(new_version > 5))	
#endif				
	{
		MOR_RollfwdV5 (old_version);
	}
	if ((stat==X_OK)&&(old_version <7)&&(new_version>=7)){
		MOR_RollfwdV7 (old_version);
	}
	
	if ((stat==X_OK)&&(old_version <8)&&(new_version>=8)){
		XDEBUG_LOW_REPORT_1(0u,"RollFwd to version %d\n",new_version);
		MOR_RollfwdV8 (old_version);
	}
	if ((stat==X_OK)&&(old_version <9)&&(new_version>=9)){
		XDEBUG_LOW_REPORT_1(0u,"RollFwd to version %d\n",new_version);
		MOR_RollfwdV9 (old_version);
	}
		

	if ((stat==X_OK)&&(old_version <10)&&(new_version>=10)){
		XDEBUG_LOW_REPORT_1(0u,"RollFwd to version %d\n",new_version);
		MOR_RollfwdV10 (old_version);
	}
	
	if ((stat==X_OK)&&(old_version <11)&&(new_version>=11)){
		XDEBUG_LOW_REPORT_1(0u,"RollFwd to version %d\n",new_version);
		MOR_RollfwdV11 (old_version);
	}
	
	if ((stat==X_OK)&&(old_version <11)&&(new_version>=11)){
		XDEBUG_LOW_REPORT_1(0u,"RollFwd to version %d\n",new_version);
		MOR_RollfwdV12 (old_version);
	}

	if ((stat==X_OK)&&(old_version <14)&&(new_version>=14)){
		XDEBUG_LOW_REPORT_1(0u,"RollFwd to version %d\n",new_version);
		MOR_RollfwdV14 (old_version);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollbackV3 (XULONG version)
/*!<
\Description: init relevant properties
  \Parameters: 
  \Returns: 
NOTE:this must be called under A locked session,
since:
1-we change the fatal error status
2-we can't lock internally , unless we will use the XSIGNUP_DB_LOCK with (this->client)
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_RollbackV3)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle;
	XSIGNUP_HANDLE new_signup_handle;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	F_XBOOKING_TYPE type;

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
		/*get type*/
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,(XULONG *)&type);
		/*get next*/
		if (stat==X_OK){
			stat=XSIGNUP_FindNextInternal (signup_list_handle,signup_handle,&new_signup_handle);
		}
		if (stat==W_XSIGNUP_NO_ITEM){
			there_is_next=XFALSE;
			stat=X_OK;
		}
		/*check type*/
		if (stat==X_OK){
			if (type & F_XBOOKING_TYPE_SERIES){
				/*GOOD -nothing to do*/
				XDEBUG_LOW_REPORT_2(0u, "[%d,%d]is series\n",signup_handle.id,signup_handle.row);
				}
			else {
				/*type isn't series-need to delete*/
				XDEBUG_LOW_REPORT_3(0u, "[%d,%d]deleted :type:0x%x\n",signup_handle.id,signup_handle.row,type);
				XSIGNUP_CommitDeleteItem (signup_list_handle,signup_handle);
			}
			signup_handle=new_signup_handle;
		}/*type checking*/
	}/*while*/
	/*since we are in lock , we can change fatal error to ok*/
	if (this->fatal_error==X_OK){
		//this->fatal_error=W_XSIGNUP_NOT_READY_YET;
	}
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_RollfwdV5 (XULONG version)
/*!<
\Description: init manrec & pvod properties
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV5)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	XBOOL temp=0;
	F_XBOOKING_TYPE type;


	this=XSIGNUP_GetThis ();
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
		
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,(XULONG *)&type);

		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,XFALSE);
		}
		if (stat==X_OK)
		{
			stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,&temp);
			
			XDEBUG_LOW_REPORT_1(0u,"-2-Value of LED [%d] \n",temp);
			/* LED should not glow for PUSH */
			if (type & F_XBOOKING_TYPE_PUSH)
			{

				stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,XFALSE);
			}
			else
			{

			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,XTRUE);

			}
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_ACTIVE,XFALSE);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC,XFALSE);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,0);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_DURATION,0);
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
PRVFUNC XSTATUS MOR_RollfwdV7 (XULONG version)
/*!<
\Description: for all series signups, change the planner visibility to be none
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV7)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	F_XBOOKING_TYPE type=(F_XBOOKING_TYPE) 0;


	this=XSIGNUP_GetThis ();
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
		if (stat==X_OK){
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,(XULONG *)&type);
		}
		if ((stat==X_OK) &&(type & F_XBOOKING_TYPE_SERIES)) {
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_PLANNER_VISIBILITY,E_XPLANNER_VISIBILITY_NONE);
/* added for the DBS SD PVR roll forward from xtv4 to xtv6
 * The planner flags of all the events in the series should be changed to F_XPLANNER_FLAGS_PLANNER. 
 * This affects only the events that are going to be added to this signup.
 */	
#ifdef DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT
			if ( X_OK == stat ) {
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,F_XPLANNER_FLAGS_PLANNER);
			}
#endif 
		}
#ifdef DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT
			if (( X_OK == stat ) &&(type & F_XBOOKING_TYPE_PUSH))
			{
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,F_XPLANNER_FLAGS_ON_DEMAND_PLANNER);
			}
#endif 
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
PRVFUNC XSTATUS MOR_RollfwdV8 (XULONG version)
/*!<
\Description: for all signups, set the UTC offset property to current offset
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV8)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	XLONG current_offset = 0 ;

	this=XSIGNUP_GetThis ();
	signup_list_handle=this->internal_signup_handle;
	XDEBUG_LOW_REPORT_0 (0u,"Signup DB Roll forward to Ver 8 ");	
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
		if (stat==X_OK){
			stat = TDATE_GetTimeZone(&current_offset);
			/* default value ( decimal equivalent 43947) used to support ROLL forward without RF (time NOT availble )
			   ULive00887302,ULive 880277 [IN]:  a). STB fail to list max movie content after boot-up without RF
			   tell client xpush is ready */
			if(stat!= X_OK)
			{
			     current_offset= XPUSH_DEFAULT_UTC_OFFSET; 
			     XDEBUG_LOW_REPORT_0 (0u,"Time not available hence setting E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK to XPUSH_DEFAULT_UTC_OFFSET ");	
		
			 }
			 stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,current_offset);
			 XDEBUG_LOW_REPORT_3(0u,"E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK prop set to %d for signup_handle.id = %d and signup_handle.row = %d\n",current_offset, signup_handle.id,signup_handle.row);
						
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
PRVFUNC XSTATUS MOR_RollfwdV9 (XULONG version)
/*!<
\Description: for all existing signups, set the select days recurrence property to default value
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV9)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	XUCHAR def_select_days= 0;

	this=XSIGNUP_GetThis ();
	signup_list_handle=this->internal_signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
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
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS, def_select_days);
		XDEBUG_LOW_REPORT_3 (0u,"E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS prop set to %d for signup_handle.id = %d and signup_handle.row = %d\n",def_select_days, signup_handle.id,signup_handle.row);		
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
		}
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
PRVFUNC XSTATUS MOR_RollfwdV10 (XULONG version)
/*!<
\Description: init BDL properties
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV10)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	//XTIME exp_time;


	this=XSIGNUP_GetThis ();
	signup_list_handle=this->internal_signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

	/*find first*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&signup_handle);
	}
	if (stat==W_XSIGNUP_NO_ITEM){
		there_is_next=XFALSE;
		stat=X_OK;
	}
	XDEBUG_LOW_REPORT_0(0u,"Signup DB Roll forward to Ver 10 Start> ");
	/*loop*/
	while ((stat==X_OK)&&(there_is_next==XTRUE)){
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_REPLACE_SUSPENDED_POLICY,XTRUE);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_REDUCED_RESOLUTION_WINDOW,XFALSE);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_PARTIAL_CHUNK_POLICY,F_XPARTIAL_CHUNK_POLICY_FULL);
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
	XDEBUG_LOW_REPORT_1(0u,"Signup DB Roll forward to Ver 10 < End status:[%d]",stat);
	return stat;
}

PRVFUNC	XSTATUS MOR_RollfwdV11 (XULONG version)
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV11)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	
	this=XSIGNUP_GetThis ();
	signup_list_handle=this->internal_signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*find first*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&signup_handle);
	}
	if (stat==W_XSIGNUP_NO_ITEM){
		there_is_next=XFALSE;
		stat=X_OK;
	}

	XDEBUG_LOW_REPORT_0(0u,"Signup DB Roll forward to Ver 11 Start> ");
	/*loop*/
	while ((stat==X_OK)&&(there_is_next==XTRUE)){
		
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_XTAG_HANDLE,XSIGNUP_TAG_HANDLE_ILLEGAL);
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
	XDEBUG_LOW_REPORT_1(0u,"Signup DB Roll forward to Ver 11 < End status:[%d]",stat);
	return stat;
}

PRVFUNC	XSTATUS MOR_RollfwdV12 (XULONG version)
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV11)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	
	this=XSIGNUP_GetThis ();
	signup_list_handle=this->internal_signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*find first*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&signup_handle);
	}
	if (stat==W_XSIGNUP_NO_ITEM){
		there_is_next=XFALSE;
		stat=X_OK;
	}

	XDEBUG_LOW_REPORT_0(0u,"Signup DB Roll forward to Ver 11 Start> ");
	/*loop*/
	while ((stat==X_OK)&&(there_is_next==XTRUE)){
		
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_PARENTAL_LOCK,XFALSE);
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
	XDEBUG_LOW_REPORT_1(0u,"Signup DB Roll forward to Ver 12 < End status:[%d]",stat);
	return stat;
}

PRVFUNC	XSTATUS MOR_RollfwdV14 (XULONG version)
{
	XDEBUG_DEFINE_FUNC(MOR_RollfwdV14)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XSIGNUP_HANDLE signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE new_signup_handle=XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle;
	XBOOL there_is_next=XTRUE;
	XULONG transcode_profiles[MAX_TRANSCODE_PROFILES];
	XDATA data;
	
	this=XSIGNUP_GetThis ();
	signup_list_handle=this->internal_signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*find first*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&signup_handle);
	}
	if (stat==W_XSIGNUP_NO_ITEM){
		there_is_next=XFALSE;
		stat=X_OK;
	}

	XDEBUG_LOW_REPORT_0(0u,"Signup DB Roll forward to Ver 14 Start> ");
	/*loop*/
	while ((stat==X_OK)&&(there_is_next==XTRUE)){
		
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,XFALSE);
		}
		
		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,XFALSE);
		}

		if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,XFALSE);
		}

		if (stat==X_OK){
			memset((void*)transcode_profiles,0xFF,sizeof(transcode_profiles));
			data.data = (XUCHAR*)transcode_profiles;
			data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
			stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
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
	XDEBUG_LOW_REPORT_1(0u,"Signup DB Roll forward to Ver 14< End status:[%d]",stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_CreateEventInfo (XRESOLVE_INFO *info, 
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
	 XDEBUG_DEFINE_FUNC(MOR_CreateEventInfo)
	XSTATUS stat = X_OK;
/*mika added -check status */
    stat=XPUSHDEF_CreateEventInfo(info,best,event_data);
#if defined (XTVSER_FEATURE_BDL) ||( XTVSER_FEATURE_XADS)

	XDEBUG_LOW_REPORT_4(0u,"Crid Resolver event information BDL:%d, CE in TE:%d, size high:%u, low:%u\n",
        info->result.loc_info[best].is_bdl,info->result.loc_info[best].bdl_ce_position_in_te,
        info->result.loc_info[best].bdl_content_size_msword,info->result.loc_info[best].bdl_content_size_lsword);
  #endif  
    /*NA@nds Adding support for BDL*/
#if defined (XTVSER_FEATURE_BDL) ||( XTVSER_FEATURE_XADS)
    event_data->project.is_bdl = info->result.loc_info[best].is_bdl; /*indicate whether if this is a BDL event or a regular one*/
   #if defined (XTVSER_FEATURE_BDL)
    event_data->project.bdl_ce_position_in_te = info->result.loc_info[best].bdl_ce_position_in_te;           /*The position in broadcast order of CE within TE, 0 will be the first CE*/
    event_data->project.bdl_content_size_msword = info->result.loc_info[best].bdl_content_size_msword;         /*expect size of a BDL content in units of 1024*/
    event_data->project.bdl_content_size_lsword = info->result.loc_info[best].bdl_content_size_lsword;
	event_data->project.bdl_content_last_transmission_time = info->result.loc_info[best].bdl_content_last_transmission_time ; 
    event_data->project.bdl_asset_exp_time = info->result.loc_info[best].bdl_asset_exp_time ; 
    #else
    event_data->project.is_bdl = XFALSE;
    #endif	
#endif
    /*NA@nds Adding support for Dynamic*/
#ifdef XTVSER_FEATURE_XADS	
    event_data->project.is_xad = info->result.loc_info[best].is_xad;
    memcpy(&(event_data->project.ad_info),&(info->result.loc_info[best].ad_info),sizeof(XAD_INFO));
  #endif
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS MOR_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: set signup default properties
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(MOR_DefProps)

	XSTATUS stat = X_OK;
	XULONG transcode_profiles[MAX_TRANSCODE_PROFILES];
	XDATA data;
	
	stat=XPUSHDEF_DefProps (signup_list_handle,signup_handle);

	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,F_XPLANNER_FLAGS_ON_DEMAND_PLANNER);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GUARD_TIME_ON,XTRUE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,XTRUE);
	}		
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_ACTIVE,XFALSE);
	}
#if defined (XTVSER_FEATURE_BDL)
	if (stat==X_OK){

#ifdef	XPUSH_PLATFORM_CDI
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_REPLACE_SUSPENDED_POLICY,XTRUE);
#else
		/* For HDI */
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_REPLACE_SUSPENDED_POLICY,XFALSE);
#endif

	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_PARTIAL_CHUNK_POLICY,F_XPARTIAL_CHUNK_POLICY_FULL);
	}
	
#endif	
	if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_XTAG_HANDLE,XSIGNUP_TAG_HANDLE_ILLEGAL);
	}
	if (stat==X_OK){
			stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_PARENTAL_LOCK,XFALSE);
	}

	if (stat==X_OK){
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,XFALSE);
	}
	
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,XFALSE);
	}
	
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,XFALSE);
	}
	
	if (stat==X_OK){
		memset((void*)transcode_profiles,0xFF,sizeof(transcode_profiles));
		data.data = (XUCHAR*)transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
		stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							   _in_ XSIGNUP_HANDLE      signup_handle,
										  _in_ XCATHANDLE cat_handle,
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
	XDEBUG_DEFINE_FUNC(MOR_CopyProps)

	XSTATUS stat = X_OK;
	XULONG				 temp_long     = 0;	
	XULONG				 history_state = 0;	     /* history state            */
	XPLANNER_VISIBILITY  planner_visibility;     /* planner visibility       */
	F_BOOKING_PLAY_FLAGS play_flags;		     /* play flags               */
    XBOOL is_gt_on=XTRUE;						/*is guard time used*/
	XBOOL is_gt_auto=XFALSE;					/*is auto guard time used*/
	XBOOL is_led_on=XTRUE;						/*is led turned on when recording*/
#if defined (XTVSER_FEATURE_XTAG)	
	XUSHORT	tag_handle = 0;
	XI64 tag_id;
	XBOOL is_exists = XFALSE;
#endif
#if defined (XTVSER_FEATURE_BDL)	
	XUSHORT partial_chunk_policy = 0;
#endif
	XBOOL is_parental_lock = XFALSE;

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
	XDEBUG_LOW_REPORT_2(0u, "-2-planner visibility[%d] 0x%x\n",planner_visibility,stat);

	/*set play flags-if planner visibality is to make content immidietlly visible
	set it by policy ,else set it to undef*/
	if ((stat == X_OK)&& (planner_visibility==E_XPLANNER_VISIBILITY_NONE))
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&temp_long);
		if (stat == X_OK)
		{
			play_flags = (F_BOOKING_PLAY_FLAGS)temp_long;
		}
	}
	else if (stat == X_OK)
	{
		/* MeeraVM - 29APR2008 - CQ#182811
		 * Set the Planner flag to F_XPLANNER_FLAGS_UNDEF so that the event would not be displayed 
		 * in any planner.Will be updated later based on the E_XSIGNUP_PROP_PLANNER_VISIBILITY policy.
		 */
		play_flags = (F_BOOKING_PLAY_FLAGS)F_XPLANNER_FLAGS_UNDEF;
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			                          E_XCATALOG_PROP_PLANNER_FLAGS,play_flags);
}
	
	XDEBUG_LOW_REPORT_2(0u, "-3-play flags[%d],0x%x\n",play_flags,stat);

    /*set the history state*/
	if (stat == X_OK){
	    stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_HISTORY_STATE,&history_state);
	}
	if (stat == X_OK){
	   stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_HISTORY_STATE,history_state);
	}
	XDEBUG_LOW_REPORT_2(0u, "-5-history[0x%x] 0x%x\n",history_state,stat);

    if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GUARD_TIME_ON,&is_gt_on);
	}

	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_ENABLE_GT_USE,is_gt_on);
}
    XDEBUG_LOW_REPORT_2(0u, "-6-Guard time[0x%x] 0x%x\n",is_gt_on,stat);

	if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,&is_gt_auto);
	}
	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE,is_gt_auto);
	}
	 XDEBUG_LOW_REPORT_2(0u, "-7-Auto Guard time[0x%x] 0x%x\n",is_gt_auto,stat);


	if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,&is_led_on);
	}
	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_RECORD_LED_ON,is_led_on);
	}
	 XDEBUG_LOW_REPORT_2(0u, "-8-LED [0x%x] 0x%x\n",is_gt_on,stat);

#if defined (XTVSER_FEATURE_XTAG)		 
	 if(stat == X_OK){
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_XTAG_HANDLE,(XULONG*)&tag_handle);
	}
	if((stat == X_OK)&&(tag_handle!=XTAG_TAG_HANDLE_ILLEGAL)){
		stat = XTAG_IsExists(tag_handle,&is_exists);
	}
	if(stat == X_OK){
		if((tag_handle == XTAG_TAG_HANDLE_ILLEGAL)||(is_exists==XFALSE)){
			XI64SetLong(&tag_id, 0, 0);
		}
		else{
			XI64SetLong(&tag_id, 0, 1);
			XI64ShiftL(&tag_id,&tag_id,tag_handle);
		}
	}
	if(stat == X_OK){
		stat = XCATALOG_SetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&tag_id);
	}
	XDEBUG_LOW_REPORT_2(0u, "-9-XTAG tag handle[%d] 0x%x\n",tag_handle,stat);
#endif

#if defined (XTVSER_FEATURE_BDL)
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_PARTIAL_CHUNK_POLICY,&partial_chunk_policy);
	}
	if (stat == X_OK){
	   stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY,partial_chunk_policy);
	}   

	XDEBUG_LOW_REPORT_2(0u,"-10-BDL Partial Chunk policy [0x%x] 0x%x\n",partial_chunk_policy,stat);
#endif	
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_PARENTAL_LOCK,&is_parental_lock);
	}
	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,is_parental_lock);
	}
	XDEBUG_LOW_REPORT_2(0u,"-11-Parental lock [0x%x] 0x%x\n",is_parental_lock,stat);
	return (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_HandleStartOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle)
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
  \Returns:
  NOTE:this function is called only if recording was succesfull ,
  so no need to check internally the status of the recording
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MOR_HandleStartOfRecording)

    XSTATUS stat=X_OK;
	XULONG temp_long=0;
	XBOOL is_time_to_show=XFALSE;
	XPLANNER_VISIBILITY  planner_visibility=(XPLANNER_VISIBILITY) 0;     /* planner visibility       */
	F_BOOKING_PLAY_FLAGS play_flags=(F_BOOKING_PLAY_FLAGS) 0;		     /* play flags               */
  


    stat=XPUSHDEF_HandleStartOfRecording (cat_handle, prog_handle, signup_list_handle, signup_handle);
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_PLANNER_VISIBILITY,&temp_long);
		if (stat == X_OK)
		{
			planner_visibility = (XPLANNER_VISIBILITY)temp_long;
		}
	}
	XDEBUG_LOW_REPORT_2(0u, "-2-planner visibility[%d] 0x%x\n",planner_visibility,stat);
	/*set play flags depandns on planner visability*/
	if (stat==X_OK){
		switch (planner_visibility){
			case E_XPLANNER_VISIBILITY_RECORD_START:
				is_time_to_show=XTRUE;
				break;
			default:
				is_time_to_show=XFALSE;
				break;
		}
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
				                          E_XCATALOG_PROP_PLANNER_FLAGS,&play_flags);
	}
	XDEBUG_LOW_REPORT_2(0u, "-before-play flags[0x%x],0x%x\n",play_flags,stat);
/*TODO: it might be better to add the flags and not to override them*/
	play_flags=0;
	if ((stat == X_OK)&& (is_time_to_show==XTRUE)){
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&temp_long);
		if (stat == X_OK)
		{
			play_flags = (F_BOOKING_PLAY_FLAGS)temp_long;
		}
		if (stat == X_OK)
		{
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
				                          E_XCATALOG_PROP_PLANNER_FLAGS,play_flags);
		}
	}
	XDEBUG_LOW_REPORT_2(0u, "-3-play flags[0x%x],0x%x\n",play_flags,stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_HandleEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle)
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
	XDEBUG_DEFINE_FUNC(MOR_HandleEndOfRecording)

    XSTATUS stat=X_OK;
	XULONG temp_long=0;
	XBOOL is_time_to_show=XFALSE;
	XPLANNER_VISIBILITY  planner_visibility=(XPLANNER_VISIBILITY) 0;     /* planner visibility       */
	F_BOOKING_PLAY_FLAGS play_flags=(F_BOOKING_PLAY_FLAGS) 0;		     /* play flags               */
  


    stat=XPUSHDEF_HandleEndOfRecording (cat_handle, prog_handle, signup_list_handle, signup_handle);
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_PLANNER_VISIBILITY,&temp_long);
		if (stat == X_OK)
		{
			planner_visibility = (XPLANNER_VISIBILITY)temp_long;
		}
	}
	XDEBUG_LOW_REPORT_2(0u, "-2-planner visibility[%d] 0x%x\n",planner_visibility,stat);
	/*set play flags depandns on planner visability*/
	if (stat==X_OK){
		switch (planner_visibility){
			case E_XPLANNER_VISIBILITY_RECORD_END:
			//if it wasn't visible when recording started
			case E_XPLANNER_VISIBILITY_RECORD_START:
				is_time_to_show=XTRUE;
				break;
			default:
				is_time_to_show=XFALSE;
				break;
		}
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
				                          E_XCATALOG_PROP_PLANNER_FLAGS,&play_flags);
	}
	XDEBUG_LOW_REPORT_2(0u, "-before-play flags[0x%x],0x%x\n",play_flags,stat);
/*TODO: it might be better to add the flags and not to override them*/

	if ((stat == X_OK)&& (is_time_to_show==XTRUE)){
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&temp_long);
		if (stat == X_OK)
		{
			play_flags = (F_BOOKING_PLAY_FLAGS)temp_long;
		}
		if (stat == X_OK)
		{
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
				                          E_XCATALOG_PROP_PLANNER_FLAGS,play_flags);
		}
	}
	XDEBUG_LOW_REPORT_2(0u, "-3-play flags[0x%x],0x%x\n",play_flags,stat);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_HandleSuccessEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle)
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
	XDEBUG_DEFINE_FUNC(MOR_HandleSuccessEndOfRecording)

    XSTATUS stat=X_OK;
	XULONG temp_long=0;
	XBOOL is_time_to_show=XFALSE;
	XPLANNER_VISIBILITY  planner_visibility=(XPLANNER_VISIBILITY) 0;     /* planner visibility       */
	F_BOOKING_PLAY_FLAGS play_flags=(F_BOOKING_PLAY_FLAGS) 0;		     /* play flags               */
	stat=XPUSHDEF_HandleEndOfRecording (cat_handle, prog_handle, signup_list_handle, signup_handle);
	
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_PLANNER_VISIBILITY,&temp_long);
		if (stat == X_OK)
		{
			planner_visibility = (XPLANNER_VISIBILITY)temp_long;
		}
	}
	XDEBUG_LOW_REPORT_2(0u, "-2-planner visibility[%d] 0x%x\n",planner_visibility,stat);
	/*set play flags depandns on planner visability*/
	if (stat==X_OK){
		switch (planner_visibility){
			case E_XPLANNER_VISIBILITY_RECORD_SUCCESS:
			//if it wasn't visible when recording started
			case E_XPLANNER_VISIBILITY_RECORD_START:
				is_time_to_show=XTRUE;
				break;
			default:
				is_time_to_show=XFALSE;
				break;
		}
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
				                          E_XCATALOG_PROP_PLANNER_FLAGS,&play_flags);
	}
	XDEBUG_LOW_REPORT_2(0u, "-before-play flags[0x%x],0x%x\n",play_flags,stat);
/*TODO: it might be better to add the flags and not to override them*/

	if ((stat == X_OK)&& (is_time_to_show==XTRUE)){
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
			                                 E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&temp_long);
		if (stat == X_OK)
		{
			play_flags = (F_BOOKING_PLAY_FLAGS)temp_long;
		}
		if (stat == X_OK)
		{
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
				                          E_XCATALOG_PROP_PLANNER_FLAGS,play_flags);
		}
	}
	XDEBUG_LOW_REPORT_2(0u, "-3-play flags[0x%x],0x%x\n",play_flags,stat);
	return stat;
}
/*---------------------------------------------------------------------------*/
#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM

PRVFUNC XSTATUS MOR_HandleDiskConflict (_in_ XMSG *msg,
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

	XDEBUG_DEFINE_FUNC(MOR_HandleDiskConflict)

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
	if ((stat==X_OK)&&(quota==XQUOTA_ID_NETWORK)){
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
#endif /*XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM*/
/*==============================================================
The following fix is a mor stub to be used in some platforms
for the TBR, if EPG engine or Core don't spport this function
 (time based recording A.K.A manual recording)
=========================================================*/
#ifdef XPUSH_CONFIG_MANREC
#if (!(defined(EPGENGINE_CONFIG_CRIDCHANNELTOXLOCAOTR_AVAILABLE)) && !(defined(XTVSER_CONFIG_CONVERT_CRID_CHANNEL_TO_XLOCATOR_FROM_ENGINE)))
static void GetServiceRefFromCrid(XUCHAR *sub_str, XSERVICE_REF *service_ref)

{
   /*SaifN CQ(84614) : Modified Crid Substring Format Specifier*/
   XUSHORT value1 = 0;
   XUSHORT value2 = 0;
   XUSHORT value3 = 0;
   sscanf ((const char *) sub_str, "%04hX%04hX%04hX", &value1, &value2, &value3);
   service_ref->service_id =  value1;
   service_ref->network_id =  value2;
   service_ref->transport_id = value3;
}

XSTATUS CRIDChannelToXLocator(XUCHAR* sub_str, XLOCATOR_EVENT* locator)

{
	XDEBUG_DEFINE_FUNC(CRIDChannelToXLocator)
    MW_EVENT_REF    mw_event_ref;
	XSERVICE_REF service_ref;

	XDEBUG_APIENTER_0(0u, "(void)");
	
	if (sub_str)
	{
		GetServiceRefFromCrid(sub_str, &service_ref);
		mw_event_ref.event_id				= 0;
		mw_event_ref.service_id				= service_ref.service_id;
		mw_event_ref.transport_stream_id	= service_ref.transport_id;
		mw_event_ref.original_network_id	= service_ref.network_id;
		XMW_LOCATOR_EVENT_Make (XFALSE,				/* XBOOL			valid_event_id	*/
								mw_event_ref,		/* MW_EVENT_REF		mw_event_ref,	*/
								locator);			/* XLOCATOR_EVENT	*pEvent_ref)	*/
	} 

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d) _out_:(XUCHAR*:-, XLOCATOR_EVENT*:[-])", X_OK);
	return X_OK;
}
#endif /*EPGENGINE_CONFIG_CRIDCHANNELTOXLOCAOTR_AVAILABLE*/
#endif /*XPUSH_CONFIG_MANREC*/

#if defined (XTVSER_FEATURE_XADS)

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL MOR_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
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

	XDEBUG_DEFINE_FUNC(MOR_IsProgramPartial)

	XSTATUS stat=X_OK;
	XEVENT_STATUS event_status;
	XBOOL is_partial=XFALSE;
    F_XBOOKING_TYPE type=(F_XBOOKING_TYPE) 0;

	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	}
    if (stat==X_OK){
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,(XULONG *)&type);
	}
	if (stat==X_OK){
		if ((event_status==E_XEVENT_STAT_PARTIAL_RECORDING)||
			(event_status==E_XEVENT_STAT_PARTIAL_RECORDED)||
			((type & F_XBOOKING_TYPE_XADS)&&(event_status==E_XEVENT_STAT_SUSPENDED_RECORDING)) ) {
			is_partial=XTRUE;
		}

	}
	return is_partial;
}

#endif /*  XTVSER_FEATURE_XADS*/
#if defined (XTVSER_FEATURE_BDL)
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MOR_CopyInfo (XPUSH_CONTENT_REF *content_ref,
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
	XDEBUG_DEFINE_FUNC(MOR_CopyInfo)

	XSTATUS stat       = X_OK;
	XULONG  temp_long  = 0; 	 /*read properties*/

	stat = XPUSHDEF_CopyInfo(content_ref,event_data,cat_handle, prog_handle);

    if (stat == X_OK)
	{
		stat = XCATALOG_SetPropBool(cat_handle, prog_handle, 
									E_XCATALOG_PROP_STRATEGY_BDL, event_data->project.is_bdl);
	}
	
    if (event_data->project.is_bdl == XTRUE)
    {
        if (stat == X_OK)
	    {
		    stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, XTRUE);
	    }
		XDEBUG_LOW_REPORT_4(0u,"Set event strategy:%d, CIMP:%d prog:%d,stat:0x%x\n",event_data->project.is_bdl,XTRUE,prog_handle,stat);
		
        if (stat == X_OK)
	    {
		    stat = XCATALOG_SetPropLong(cat_handle, prog_handle, 
		                                E_XCATALOG_PROP_CE_POSITION_IN_TE, event_data->project.bdl_ce_position_in_te);
	    }
	    XDEBUG_LOW_REPORT_3(0u,"Set CE position on TE:%u, prog:%d,stat:0x%x\n",event_data->project.bdl_ce_position_in_te,prog_handle,stat);
	    
	    if (stat == X_OK)
	    {
		    stat = XCATALOG_SetPropLong(cat_handle, prog_handle, 
		                                E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, event_data->project.bdl_content_size_msword);
	    }
	    if (stat == X_OK)
	    {
		    stat = XCATALOG_SetPropShort(cat_handle, prog_handle, 
		                                E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, (XUSHORT)(event_data->project.bdl_content_size_lsword));
	    }
	    XDEBUG_LOW_REPORT_4(0u,"Set the BDL event size:%uKB, low bytes:%u, prog:%d,stat:0x%x\n",
	        event_data->project.bdl_content_size_msword,event_data->project.bdl_content_size_lsword,prog_handle,stat);

		
		if(stat == X_OK)
	    {
	      stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LAST_TRANMISSION_TIME,event_data->project.bdl_content_last_transmission_time);
		}
		XDEBUG_LOW_REPORT_3(0u,"Set the BDL event Last Transmission Time(UTC):%u prog:%d,stat:0x%x\n",
	    event_data->project.bdl_content_last_transmission_time,prog_handle,stat);

		if(stat == X_OK)
	    {
	      stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_FED,event_data->project.bdl_asset_exp_time);
		}
		XDEBUG_LOW_REPORT_3(0u,"Set the BDL event Asset Expiration Time (UTC):%u prog:%d,stat:0x%x\n",
	    event_data->project.bdl_asset_exp_time,prog_handle,stat);

#ifdef XTVSER_DAI_BDL_DELIVERY
        if(stat == X_OK)
        {
            stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, XTRUE);
        }
        if(stat == X_OK)
        {
            stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SHOW_ITEM,XFALSE);
        }
#endif
    }
    else
    {
        if (stat == X_OK)
	    {
		    stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, XFALSE);
		    XDEBUG_LOW_REPORT_4(0u,"Set event strategy:%d, CIMP:%d prog:%d,stat:0x%x\n",event_data->project.is_bdl,XFALSE,prog_handle,stat);
	    }
    }
    
	return stat;
}
#if 0
PRVFUNC XSTATUS MOR_HandleBookedLocatorBySignup(_in_ XCATHANDLE cat_handle,
													_in_ XSIGNUP_HANDLE signup_handle,
													_in_ XPUSH_CONTENT_REF *content_ref,
													_in_ XLOCATOR_INFO *locator_info,
													_out_ XBOOL *to_continue)
{

	XDEBUG_DEFINE_FUNC(MOR_HandleBookedLocatorBySignup)
	XSTATUS stat = X_OK;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_booked = XFALSE;
	XBOOL is_strategy_bdl = XFALSE;
	XEVENT_STATUS	event_status = E_XEVENT_STAT_ILLEGAL;
	E_INTERNAL_REC rec_stat; /*record status*/
	stat = XPUSHBOOKER_IsLocatorBookedBySignup(cat_handle,signup_handle,locator_info,&prog_handle,&is_booked);
	if ( (stat == X_OK) && (is_booked == XTRUE) )
	{
#ifdef XTVSER_FEATURE_BDL
		
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, 
									E_XCATALOG_PROP_STRATEGY_BDL, &is_strategy_bdl);
		if ( (stat == X_OK) && (is_strategy_bdl == XTRUE))
		{
		  stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
		  if ( (stat == X_OK) && (event_status == E_XEVENT_STAT_SUSPENDED_RECORDING) )
		  {
		  	XDEBUG_LOW_REPORT_3(0u,"series[%d,%d] prog handle:%d,Event status is E_XEVENT_STAT_SUSPENDED_RECORDING \n",
				signup_handle.id,signup_handle.row,prog_handle);
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
			if ((stat == X_OK) && ( rec_stat != E_INTERNAL_REC_TO_RECORD )&& ( rec_stat != E_INTERNAL_REC_START_REQ))
			{
			  /* Nitin: Do we need to check whether the E_XCATALOG_PROP_LAST_TRANMISSION_TIME has passed 
			    ( should not happen normally but can happen incase of a HE/content bug ) */
			  stat = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_TO_RECORD);	
			  if (stat == X_OK)
			  {
				/* The already booked BDL event(CE) is moved to TO_RECORD state for the scheduler to start recording */		  
				 XDEBUG_LOW_REPORT_4(0u,"series[%d,%d] prog handle:%d, moved to E_INTERNAL_REC_TO_RECORD stat:%d\n",signup_handle.id,signup_handle.row,prog_handle,stat);
			  }
			}
			else
			{
			  /* The booked BDL event is already in REC_TO_RECORD/REC_START_REQ state*/
			}

		  }
		  else
		  {
			 /* The booked BDL event is not in suspended state */		  
		  }
		}
		else
		{
		  /* found event is not a BDL event */
		}
#endif
		(*to_continue) = XFALSE;
	}
	return stat;

}

#endif


#endif
#endif /*XPUSH_CONFIG_MOR_FAMILY*/


