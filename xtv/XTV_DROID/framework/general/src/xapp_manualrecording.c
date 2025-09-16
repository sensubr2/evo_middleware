#ifdef XTVSER_CONFIG_PROJECT_MOR//Snigdhad:For MR on MOR
#include "xapp.h"
//#include "xremotemsg.h"
//#include "xrpc.h"

#include <stdarg.h>
//#include <winsock2.h>
#include <stdio.h>
//#include <psapi.h>
//#include <tchar.h>


//Snigdhad:For MR implementation on MOR

#define MAX_CRID_SUBSTR (32)
#define CRID_MANUAL_RECORD_PREFIX   "CRID:///MANUAL/"
#define CRID_END_OF_TYPE            "/"
#define CRID_RECURRENCE_TYPE_MONDAY         "MONDAY"
#define CRID_RECURRENCE_TYPE_TUESDAY        "TUESDAY"
#define CRID_RECURRENCE_TYPE_WEDNESDAY      "WEDNESDAY"
#define CRID_RECURRENCE_TYPE_THURSDAY       "THURSDAY"
#define CRID_RECURRENCE_TYPE_FRIDAY         "FRIDAY"
#define CRID_RECURRENCE_TYPE_SATURDAY       "SATURDAY"
#define CRID_RECURRENCE_TYPE_SUNDAY         "SUNDAY"
#define CRID_RECURRENCE_TYPE_EVERYDAY       "EVERYDAY"
#define CRID_RECURRENCE_TYPE_WEEKDAY        "WEEKDAY"
#define MIN_RECURRING_PRIORITY		0xb0000000
#define RECURRING_PRIORITY_RANGE	0x10000000

/*******************************************************************************************
                                GLOBAL DATATYPES
 *****************************************************************************************/

XSTATUS	f_signup_db_ready_state_droid		   = XSIGNUP_READY_ACTION_PENDING;
XSIGNUP_LIST_HANDLE f_prioritizer_xsignup_list_handle_droid = 0;
//XSIGNUP_LIST_HANDLE
	//	f_non_exp_xsignup_list_handle = 0;



//XSIGNUP_LIST_HANDLE f_prioritizer_xsignup_list_handle = 0;
XSIGNUP_LIST_HANDLE
		f_non_exp_xsignup_list_handle = 0;



XSTATUS	XAPP_XTVSIGNUP_Init(void)
	{		
		XSTATUS xstatus =XSTATUS_ERROR;			
		xstatus =XAPP_Xsignup_Open_Signup_handle();
		return xstatus ;
	}


static XSTATUS XAPP_Xsignup_Open_Signup_handle()
	{
		XSTATUS xstatus = XSTATUS_ERROR;
		if(f_signup_db_ready_state_droid == XSIGNUP_READY_ACTION_PENDING)
		{
			xstatus = XSIGNUP_Open(&f_prioritizer_xsignup_list_handle_droid, (XSTRING)SIGNUP_LIST_HANDLE_NAME);
		}
		
		if(xstatus == XSTATUS_OK)
		{
			xstatus  =  XSIGNUP_FilterSortType(f_prioritizer_xsignup_list_handle_droid, XSIGNUP_FILTER_PRIORITIZER, XSIGNUP_SORT_NAME);
			/* Open another list handle for XPUSH */
			xstatus |= XSIGNUP_Open (&f_non_exp_xsignup_list_handle, (XSTRING)SIGNUP_LIST_PUSH_HANDLE_NAME);
			xstatus |= XSIGNUP_FilterSortType(f_non_exp_xsignup_list_handle, XSIGNUP_FILTER_PUSH, XSIGNUP_SORT_NAME);
			f_signup_db_ready_state_droid= XSIGNUP_READY;
			
		}
			
		return xstatus;

	}


XSTATUS  XAPP_GetSignupHandle ( _out_ XSIGNUP_LIST_HANDLE * destination ) 
/*!<
  \Description: 
  \Parameters:
      \- destination	The destination that the xapp is currently refering to.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	*destination = f_prioritizer_xsignup_list_handle_droid;

	return X_OK ;
}




XSIGNUP_LIST_HANDLE XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle(void)
{
	XSIGNUP_Cleanup (f_prioritizer_xsignup_list_handle_droid); /* Remove temporary sign ups */

	return (f_prioritizer_xsignup_list_handle_droid);
}


XSIGNUP_LIST_HANDLE XAPP_XTVSIGNUP_GetFilterSignupListHandle(_in_ XTV_COLLECTION_TYPE collection_type)
{
	XSIGNUP_LIST_HANDLE 	xsignup_list_handle = XSIGNUP_LIST_ILLEGAL; 

	if(( collection_type == XTV_COLLECTION_TYPE_SERIES) || 
		(collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) || 
		(collection_type == XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE))
	{			
		xsignup_list_handle 		=	f_prioritizer_xsignup_list_handle_droid;
	}
#ifdef FEATURE_XPUSH//TODO:FOR XPUSH
	else if(collection_type == XTV_COLLECTION_TYPE_XPUSH)
	{
		xsignup_list_handle 		=	f_non_exp_xsignup_list_handle;			
	}
#endif	
	return xsignup_list_handle;
}


XSTATUS XAPP_SignupCreateSignupProperties( XTV_SIGNUP_PROP *signup_prop )
{
XSTATUS 		xstatus 		= XSTATUS_ERROR;
switch(signup_prop->collection_type)
{
case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
                signup_prop->signup_prop_type           = F_XBOOKING_TYPE_RECURRING;
                signup_prop->disk_quota_type            = XQUOTA_ID_USER;
                signup_prop->deletion_action            = E_XSIGNUP_DELETION_ACTION_BOOKED;
                signup_prop->booking_deletion_criteria  = F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;
                signup_prop->signup_visibility_flag     = F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;
                signup_prop->planner_visibility_flag    = E_XPLANNER_VISIBILITY_NONE;
                signup_prop->booking_play_flag          = F_XPLANNER_FLAGS_PLANNER;
                signup_prop->booking_strategy           = F_XBOOKING_STRATEGY_RECORD;
                signup_prop->dont_book_critereia        = F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS;
                signup_prop->signup_priority            = MIN_RECURRING_PRIORITY;
                signup_prop->start_extension            = 0;
                signup_prop->end_extension              = 0;
				xstatus 						= XSTATUS_OK;
				break;
				
			default : 
				break;
}
return xstatus;
}



XSTATUS XAPP_SignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle)
	{
		XSTATUS 			xstatus 			= XSTATUS_ERROR;
		XSIGNUP_LIST_HANDLE signup_list_handle	= XSIGNUP_LIST_ILLEGAL;
		ULONG				temp_storage		= 0;
		XBOOL				is_guard_time_on    = XFALSE;
		
	
		
		XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle();	
		signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(signup_prop->collection_type);//TODO:IMAPLEMENT THIS FUNCTION
		//signup_list_handle 		=	f_prioritizer_xsignup_list_handle;// NOT CORRECT
		if (signup_list_handle != XSIGNUP_LIST_ILLEGAL)
		{
			XSIGNUP_StartProcess(signup_list_handle,signup_handle);
			xstatus = XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE,signup_prop->signup_prop_type);
            xstatus |= XSIGNUP_SetPropString(signup_list_handle, signup_handle, E_XSIGNUP_PROP_SHORT_NAME, (signup_prop->collection_name));
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DELETION_ACTION, (signup_prop->deletion_action));
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,(signup_prop->booking_deletion_criteria));
			xstatus |= XSIGNUP_SetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_START_EXT, (signup_prop->start_extension));
			xstatus |= XSIGNUP_SetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_END_EXT, (signup_prop->end_extension));
			if((signup_prop->start_extension > 0) || (signup_prop->end_extension > 0))
			{
				is_guard_time_on = XTRUE;
			}
			xstatus |= XSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_GUARD_TIME_ON, is_guard_time_on);			
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DONT_BOOK_CRITERIA, signup_prop->dont_book_critereia);
            /*if(signup_prop->num_content !=0)//TODO:
            {
                xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_NUM_CONTENT, (signup_prop->num_content) );
            }*/

		
			temp_storage = signup_prop->signup_priority + (signup_handle.id % RECURRING_PRIORITY_RANGE);
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PRIORITY, temp_storage);
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_STRATEGY, (signup_prop->booking_strategy) );
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS, (signup_prop->signup_visibility_flag) );
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_PLANNER_VISIBILITY, (signup_prop->planner_visibility_flag) );
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DISK_QUOTA,(signup_prop->disk_quota_type));
			/* set the pin protection flag *///TODO:
			/*if ( signup_prop->pin_protected == TRUE )
			{
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE);
			}
			else
			{
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
			}*/

			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
			xstatus |= XSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_RESOLVE, (XBOOL) XTRUE);
			xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, (signup_prop->booking_play_flag));
			xstatus |= XSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_RECORD_LED_ON,XTRUE);
			/* Finish the Sign up process which has been initiated */
			xstatus |= XSIGNUP_FinishProcess (signup_list_handle, signup_handle, XTRUE);

		}
		else
		{
			
		}

		
		
		
		return xstatus;
	}


XSTATUS	XAPP_SetService_and_channel(ULONG xtv_prog_id)
	{
	XSTATUS xstatus = XSTATUS_ERROR;
	XPROGHANDLE  prog_handle;
	xstatus=XAPP_CTLG_FindById(xtv_prog_id,&prog_handle);//getting prog handle
	xstatus= XAPP_SetServiceInformation(prog_handle);
	return xstatus;

	}

 /*

XSTATUS	 XAPP_SetServiceInformation( XPROGHANDLE prog_handle)
	 {
	XSTATUS			status = XSTATUS_ERROR;
	XLOCATOR_EVENT  xlocator_event      = {0}           ;
	XDATA           xlocator_data       = {0}           ;
	MW_EVENT_REF    mw_event_ref;
	XULONG			*channel_num;
	XUCHAR			*serviceName;
	XCATHANDLE		cat_handle  ;
	XBOOL           is_valid =XTRUE;

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	xlocator_data.data = (XUCHAR *)&xlocator_event;
	xlocator_data.length = sizeof(XLOCATOR_EVENT);
	status=XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&xlocator_data);
	//status = XMW_LOCATOR_EVENT_Read(&xlocator_event,&is_valid,&mw_event_ref);
	status =APIXLocatorEventRead(&xlocator_event,&is_valid,&mw_event_ref);
	status=MWARE_ServiceToChannel( &mw_event_ref,&channel_num);
	status=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL,channel_num);
	status=MWARE_GetServiceName (&mw_event_ref,&serviceName );
	status=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CHANNEL_NAME,serviceName);
	return status;
	 }
*/



/*
XSTATUS APIXLocatorEventRead(const XLOCATOR_EVENT   *xlocator_event,XBOOL *is_valid,MW_EVENT_REF *mw_event_ref)

{
 XSTATUS status = XSTATUS_ERROR;
 memset(&mw_event_ref,0, sizeof(MW_EVENT_REF));
 memset(&xlocator_event,0, sizeof(XLOCATOR_EVENT));
 status = XMW_LOCATOR_EVENT_Read(xlocator_event,is_valid,mw_event_ref);
 return status;
}
*/
#endif //XTVSER_CONFIG_PROJECT_MOR//Snigdhad:For MR on MOR
