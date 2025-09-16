/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 


 
  ===========================================================================
   File name: xapp_ctlg.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include<string.h>
#include "xapp.h"
#include "tvcorewrapper.h"
#include "utilities.h"
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************/
/* General definitions section */
#ifdef XTVSER_CONFIG_PROJECT_MOR//Snigdhad:For MR on MOR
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
XPUSH_CRID	    crid={0};
int Manual_Record_channel_Num=65556;
XUCHAR 				ManualRecording_serviceName [MAX_SERVICE_NAME] ;
#endif



/*****************************************************************************\
  \Private Functions Definition
\*****************************************************************************/
XSTATUS BookItem ( _in_  XUSHORT		channel_key,                               
                   _in_  XTIME		  *	time,                                
                   _out_ XPROGHANDLE  *	prog_handle, 
			       _in_  XBOOL			recording,
				   _in_  MWARE_PF		present_following,
				   _in_	 XBOOL			is_hd           ) ;

XSTATUS UpgradeDowngrade ( _in_  XPROGHANDLE	prog_handle,
						   _out_ XAPP_RCM_CLASH_TYPE * book_type ) ; 




/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/


/*===========================================================================*/
/* Catalog functions section */


/*===========================================================================*/
XSTATUS XAPP_CTLG_Init ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return XSTATUS_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_Open ( _in_ XUCHAR         * cat_name, 
                       _in_out_ XCATHANDLE * cat_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- cat_name
	  \- cat_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_Close ( _in_ XCATHANDLE cat_handle )  
/*!<
  \Description: 
  \Parameters:
      \- cat_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetNumItems ( _out_ XULONG    * num_items) 
/*!<
  \Description: 
  \Parameters:
      \- num_items            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 
	
	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_GetNumItems ( cat_handle, num_items );
	XAPP_Debug ( status, "XCATALOG_GetNumItems : cat handle [0x%x], num items [%d], returned status[%d]", cat_handle, *num_items, status ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetItem ( _in_  XULONG        index,
                            _out_ XPROGHANDLE * prog_handle ) 
/*!<
  \Description: 
  \Parameters:      
	  \- index
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_GetItem ( cat_handle, prog_handle, index ) ;
	XAPP_Debug ( status, "XCATALOG_GetItem:  catalog handle [0x%x], program handle [%d], returned status[%d]",cat_handle, *prog_handle, status );
	
	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_DeleteItem ( _in_ XPROGHANDLE prog_handle )  
/*!<
  \Description: 
  \Parameters:
      \- prog_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	
	XCATHANDLE cat_handle ; 

	XBOOL is_main;

	
	
	XAPP_PrintMILtoSTB("CTLG_DeleteItem",3);


	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_CommitDeleteItem ( cat_handle, prog_handle ) ;    
					
    if(status != XSTATUS_OK )
        status = XCATALOG_FinishProcess(cat_handle, prog_handle, XFALSE);

	XAPP_Debug ( status, "XCATALOG_CommitDeleteItem : cat handle [0x%x], prog_handle [%d], returned status[%d]", cat_handle, prog_handle, status) ;

#ifdef XTVSER_CONFIG_PROJECT_MOR
    if(status != XSTATUS_OK )
        status = XCATALOG_FinishProcess(cat_handle, prog_handle, XFALSE);
#endif

	
	if (status == XCATALOG_WARN_WAIT_STOP_RECORD || status == XSTATUS_ASYNCHRONOUS)
	{
		//JU@NDS it means that XAPP deletes current recording and it will take time to remove it
		return XSTATUS_OK;
	}
	//Any other status will be returne as is. It is eather ERROR (and we need to know about it) or XSTATUS_OK

	

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_DeleteAll ( void )  
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 
	XULONG		num_items,i ;
	XPROGHANDLE		prog_handle ;
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;

	

	XAPP_PrintMILtoSTB("CTLG_DeleteAll",3);


	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_DeleteAll ( cat_handle  ) ;

	if (status == XCATALOG_WARN_WAIT_STOP_RECORD)
	{
		XAPP_Debug ( XSTATUS_OK, "XCATALOG_DeleteAll : cat handle [0x%x], returned status[%d]", cat_handle, status) ;
		timeout = 10000;
		time_depth = 1;
		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD,0, &notify_payload ) ;
		status=DroidWait_Xclient_Notification(&notify_payload,timeout,time_depth);
	}

	// XCATALOG_DeleteAll has a bug and not always delete all events in the catalog,
	// therefore try in a loop to delete all events
	// NOTE: RB event and event that is Playback now will not be deleted from the CATALOG!
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_NONE, E_XSORT_NONE) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;

	if (num_items != 0)
	{
		for (i=0; i<num_items; i++)
		{
			status = XAPP_CTLG_GetItem ( i , &prog_handle) ;
			status = XAPP_CTLG_DeleteItem (prog_handle);
		}
		   
		status = XAPP_CTLG_GetNumItems ( & num_items ) ;

		if (num_items !=0)
		{ //still failed to delete catalog 
			XAPP_Debug(XAPP_WARNING, "XAPP_DeleteCatalog () failed!!!Please note that some events were not deleted from CATALOG!!!!!!!!!");
			status = XSTATUS_ERROR;
		}else
		{
			status = XSTATUS_OK;
		}
	}
	

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_SetFilterSort ( _in_ XFILTER_FUNC_TYPE  filter_type,
                                  _in_ XSORT_FUNC_TYPE    sort_type )  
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
	XCATHANDLE cat_handle ;
	XBOOL is_main;

	

	status = XAPP_GetCatalog ( &cat_handle ) ;

	status = XCATALOG_FilterSortType ( cat_handle, filter_type, sort_type ) ;
	XAPP_Debug ( status, "XCATALOG_FilterSortType: cat handle [0x%x], filter [%d], sort [%d], returned status[%d]", cat_handle, filter_type, sort_type, status) ;


	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_StopRecording ( _in_ XPROGHANDLE prog_handle )  
/*!<
  \Description: 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 
	XPROGRAM_ID prog_id ;
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
        int timeout;
        int time_depth;
	XBOOL is_rb_on;
	XSTATUS notify_stat;




	XAPP_PrintMILtoSTB("CTLG_StopRecording",3);


	status = XAPP_GetCatalog ( &cat_handle ) ;

	status = XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID, &prog_id ) ;
		
	status = XPVR_StopCurrentRecording ( prog_id ) ;
	XAPP_Debug ( status, "XPVR_StopCurrentRecording: program id [%d], returned status[%d]", prog_id, status) ;

	//AG@NDS: wait for stop_record notification only if there is no RB active
	status = XAPP_RB_IsActive ( &is_rb_on );

	if (!is_rb_on) {
        timeout = 10000;
        time_depth = 1;
		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD,0, &notify_payload ) ;
		notify_stat=DroidWait_Xclient_Notification(&notify_payload,timeout,time_depth);
	}
	if(status ==XSTATUS_OK)
	status=notify_stat;

	
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_ResumeRecording ( _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XCATHANDLE cat_handle ;
	int dest ; 
	XBOOL is_main;

	

	XAPP_PrintMILtoSTB("CTLG_ResumeRecording",3);


	status = XAPP_GetDestination ( &dest ) ;
	status = XAPP_GetCatalog ( &cat_handle ) ;

	status = XAPP_CTLG_StartProcess ( prog_handle ) ;
		      
	status = XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, XTRUE ) ;

	
		
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_UpgradeReminder ( _in_ XPROGHANDLE prog_handle ,
								    _out_ XAPP_RCM_CLASH_TYPE * book_type ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ; 
	XBOOL is_main;

	

	XAPP_PrintMILtoSTB("CTLG_UpgradeReminder",3);

	status = UpgradeDowngrade ( prog_handle, book_type ) ;

	

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_DowngradeRecording ( _in_ XPROGHANDLE prog_handle ,
									   _out_ XAPP_RCM_CLASH_TYPE * book_type ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	
	status = UpgradeDowngrade ( prog_handle, book_type ) ; 

	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_RollbackUpgrade ( _in_ XPROGHANDLE prog_handle ,
									_in_ XAPP_RCM_CLASH_TYPE  book_type ) 
/*!<
  \Description: Returns the properties of the program to be as before 
				the previous upgrade or downgrade, according to the booking type
  \Parameters:
      \- prog_handle
	  \- book_type	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;

	

	XAPP_PrintMILtoSTB("CTLG_RollbackUpgrade",3);


	status = XAPP_GetCatalog ( &cat_handle ) ;

	if ( book_type == XAPP_RCM_CLASH_TYPE_RECORDING ) /* return properties to be for reminder */
	{
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE );
				
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, XTRUE ) ;		
	}
		
	else /* return properties to be for recording */
	{  	
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE ) ;
				
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE ) ;
		
	}

	

	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetProperty ( _in_  XPROGHANDLE     prog_handle, 
							    _in_  XCATALOG_PROP   prop_num,
                                _out_ XDATA         * data_val,
                                _out_ XBOOL         * bool_val,
                                _out_ XUCHAR        * string_val,
                                _out_ XULONG        * number_val,XPROP_TYPE	*prop_type ) 
/*!<
  \Description: 
  \Parameters:
      \- prop_num
	  \- data_val
	  \- bool_val
	  \- string_val
	  \- number_val            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 
	XUSHORT		num_items ; 
	char prop_name [100]="None";

    
	status = XAPP_GetCatalog ( &cat_handle ) ;
	
	if(prop_num == E_XCATALOG_PROP_HEP_PURCHASED )
	*prop_type=E_XPROP_TYPE_BOOLEAN;
	else{
	if(prop_num == E_XCATALOG_PROP_IPVOD_EXPIRY_DATE )
	*prop_type=E_XPROP_TYPE_ULONG;
	else{
	if(prop_num == E_XCATALOG_PROP_IS_DOWNLOAD_EVENT )
	*prop_type=E_XPROP_TYPE_BOOLEAN;
	else
	status = XCATALOG_GetPropertyInfo ( cat_handle, prop_num, &num_items, prop_type ) ;  
		}
	}
	//GET_TYPE2STR_Xprop(prop_name ,prop_num);
//	XAPP_Debug ( status, "XCATALOG_GetPropertyInfo: cat handle [0x%x], prop_num [%d = %s], num items [%d], prop_type [%d] , returned status[%d]", cat_handle, prop_num, prop_name, num_items, prop_type, status) ;
	if (status != XSTATUS_OK)
		return status;

	switch(*prop_type) 
	{

		case E_XPROP_TYPE_ULONG:
		case E_XPROP_TYPE_LONG:
		case E_XPROP_TYPE_USHORT:
		case E_XPROP_TYPE_CHAR:
			status = XAPP_CTLG_GetPropNumber( prog_handle, prop_num, number_val ) ;  		
			return status ; 

		case E_XPROP_TYPE_SHORT:
		case E_XPROP_TYPE_UCHAR:	
			status = XAPP_CTLG_GetPropNumberUCHAR ( prog_handle, prop_num, number_val ) ;  		
			return status ; 
			
		case E_XPROP_TYPE_STRING:
			status = XAPP_CTLG_GetPropString ( prog_handle, prop_num, string_val ) ;  		
			return status ; 
		
		case E_XPROP_TYPE_BOOLEAN:
			
			status = XAPP_CTLG_GetPropBool ( prog_handle, prop_num, bool_val ) ;  		
			return status ; 
	
		default:
			break ; 
	}

	/* the property is a data property */
	status = XAPP_CTLG_GetPropData ( prog_handle, prop_num, data_val ) ; 
		
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_SetProperty (_in_ XCATALOG_PROP   prop_num,
                               _out_ XUCHAR       * val ) 
/*!<
  \Description: Sets the property accoring to the given value. 
                       Converts the given val to the 
  \Parameters:      
      \- prog_num      The handle for the item to be updated.
      \- val               The property to set - in a string representation
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 
//TODO: JU@NDS not implemented yet!!!!!!!!
	status = XAPP_GetDestination ( &dest ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetEventStatus ( _in_  XPROGHANDLE    prog_handle,                                 
                                 _out_ XAPP_RECORD_EVENT_STATUS * val ) 
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	//TODO: JU@NDS not implemented yet!!!!!!!!
	status = XAPP_GetDestination ( &dest ) ;

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_GetRecordReason ( _in_  XUSHORT          event_id,                                 
                                  _out_ XRECORD_REASON * val ) 
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	//TODO: JU@NDS not implemented yet!!!!!!!!
	status = XAPP_GetDestination ( &dest ) ;

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_IsEventInPlanner ( _in_  XUSHORT event_id,                                 
                                   _out_ XBOOL * in_planner ) 
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	//TODO: JU@NDS not implemented yet!!!!!!!!
	status = XAPP_GetDestination ( &dest ) ;

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_IsEventDisappeared ( _in_  XUSHORT event_id,                                 
                                       _out_ XBOOL * in_disappeared ) 
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	//TODO: JU@NDS not implemented yet!!!!!!!!
	status = XAPP_GetDestination ( &dest ) ;

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_GetRealDuration (  _in_  int			index,
									 _out_ XDURATION  *	real_duration ) 
/*!<
  \Description: 
  \Parameters:      
      \- index 
      \- duration 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ;
	XPROGHANDLE prog_handle ;

	status = XAPP_GetCatalog ( & cat_handle ) ; 

	status = XAPP_CTLG_GetItem ( index, &prog_handle ) ;
	
	status = XCATALOG_GetRealDuration ( cat_handle, prog_handle, real_duration ) ;   
	XAPP_Debug ( status, "XCATALOG_GetRealDuration :  catalog handle [0x%x], program handle [%d] for program index [%d] real duration [%d], returned status[%d] ", cat_handle, prog_handle, index, *real_duration, status) ;   

	return status;
}  


/*===========================================================================*/
XSTATUS XAPP_CTLG_ApproxedFreeDisk (  _in_  XBOOL	add_deleted ,
									  _in_  XBOOL  	remove_booked ,
									  _out_ XULONG * size ) 
/*!<
  \Description: 
  \Parameters:      
      \- add_deleted 
      \- remove_booked
	  \- size
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ;
	XCATHANDLE			cat_handle ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_ApproxedFreeDisk ( cat_handle, add_deleted, remove_booked, size ) ;
	XAPP_Debug ( status, "XCATALOG_ApproxedFreeDisk: catHandle [0x%x], free disk [%d], returned status[%d]", cat_handle, *size, status) ;

	return status ; 
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropNumber ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XULONG       *	num_val ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ;
	XBOOL is_main;
	char prop_name [100]="None";

	//


	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_GetPropNumber ( cat_handle, prog_handle , prop, (XULONG*)num_val ) ;

	GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_GetPropNumber :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%d], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, *num_val, status) ;

	
	
	return status ;

}
/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropNumberUCHAR ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       *	num_val ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
	  \- num_val
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
    XBOOL is_main;
	char prop_name [100]="None";

    

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = RPC_UTIL_GetPropNumberUCHAR ( cat_handle, prog_handle , prop, num_val ) ;
    
	GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "RPC_UTIL_GetPropNumberUCHAR :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%d], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, *num_val, status ) ;

	

	return status ;

}
/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropNumberUSHORT ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUSHORT       *	num_val ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
	  \- num_val
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
    XBOOL is_main;
	char prop_name [100]="None";

    


	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = RPC_UTIL_GetPropNumberUSHORT ( cat_handle, prog_handle , prop, num_val ) ;
	
	GET_TYPE2STR_Xprop(prop_name ,prop);    
	XAPP_Debug ( status, "RPC_UTIL_GetPropNumberUSHORT :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%d], returned status[%d]",  cat_handle, prog_handle, prop, prop_name , *num_val, status) ;
	
	
	
	return status ;

}
/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropNumber ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XULONG       	num_val ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;
	char prop_name [100]="None";
	

    

	XAPP_PrintMILtoSTB("CTLG_SetPropNumber",3);


	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_SetPropNumber ( cat_handle, prog_handle , prop, num_val ) ;
	
	GET_TYPE2STR_Xprop(prop_name ,prop);    
	XAPP_Debug ( status, "XCATALOG_SetPropNumber :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%d], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, num_val, status) ;

	
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropString ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       *	string_val ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;

	char prop_name [100]="None";
	
	
    


	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_GetPropString ( cat_handle, prog_handle , prop, string_val ) ;
	/*JU@NDS fix for issue when XCATALOG_GetPropString returns error and the "garbage" event name.
Such name can't be printed in xml  */
	if (status != XSTATUS_OK){
	strcpy_s(string_val, XAPP_MAX_NAME, "unknown");
	}
    
	GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_GetPropString :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%s], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, string_val , status) ;

	
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropString ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XUCHAR       *	string_val ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;
	char prop_name [100]="None";


    

	XAPP_PrintMILtoSTB("CTLG_SetPropString",3);

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_SetPropString ( cat_handle, prog_handle , prop, string_val ) ;
    
	GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_SetPropString :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%s], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, string_val, status ) ;

	
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropBool ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_out_ XBOOL       *	bool_val ) 
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;
	char prop_name [100]="None";

        

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	status = XCATALOG_GetPropBool ( cat_handle, prog_handle , prop, bool_val ) ;
	GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_GetPropBool :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%d], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, *bool_val , status) ;

	
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropBool ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_in_ XBOOL       	bool_val ) 
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;
	char prop_name [100]="None";

    

	XAPP_PrintMILtoSTB("CTLG_SetPropBool",3);


	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_SetPropBool ( cat_handle, prog_handle , prop, bool_val ) ;
    GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_SetPropBool :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], value [%d], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, bool_val, status ) ;

	
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropData ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_in_out_ XDATA    * data_val ) 
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	char prop_name [100]="None";

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_GetPropData ( cat_handle, prog_handle , prop, data_val ) ;
    
	//GET_TYPE2STR_Xprop(prop_name ,prop);
	//fXAPP_Debug ( status, "XCATALOG_GetPropData :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, status) ;
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropData ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_in_out_ XCDATA   * data_val ) 
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;
	char prop_name [100]="None";

    

	XAPP_PrintMILtoSTB("CTLG_SetPropData",3);


	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XCATALOG_SetPropData ( cat_handle, prog_handle , prop, data_val ) ;
    GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_SetPropData :  cat_handle [0x%x], prog handle [%d], prop [%d = %s], returned status[%d]",  cat_handle, prog_handle, prop, prop_name, status) ;

	
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropertyInfo ( _in_ XCATALOG_PROP	prop ,
								    _out_ XUSHORT    *	num_items ,    
								    _out_ XPROP_TYPE *	type ) 
/*!<
  \Description: 
  \Parameters:
	  \- prop
	  \- num_items
	  \- type
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE  cat_handle ;
	XBOOL is_main;
	char prop_name [100]="None";

    

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_GetPropertyInfo ( cat_handle, prop, num_items, type ) ;	
	
	GET_TYPE2STR_Xprop(prop_name ,prop);
	XAPP_Debug ( status, "XCATALOG_GetPropertyInfo: prop [%d = %s], num_items [%d], type [%d], returned status[%d]", prop, prop_name, *num_items , *type , status) ; 

	

	return status ;
}


/* Booking */

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookReminder ( _in_  XUSHORT         channel_key,                               
                                 _in_  XTIME         * time,                                
                                 _out_ XPROGHANDLE   * prog_handle) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS				status ;
	XBOOL				is_hd = XFALSE; //not relvant for reminders
	XBOOL is_main;

	

	XAPP_PrintMILtoSTB("CTLG_BookReminder",3);

	status = BookItem ( channel_key, time, prog_handle, XFALSE, E_MWARE_PF_PRESENT,is_hd  ) ;

	//XAPP_SCRIPTGEN_SetHandle(PROG_HANDLE, *prog_handle); 
	
	
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookRecording ( _in_  XUSHORT        channel_key,
                                  _in_  XTIME        * time, 
                                  _out_ XPROGHANDLE  * prog_handle,
								  _in_  XBOOL			is_hd) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time		 - Time between the event's start time and end time	
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
     
	XSTATUS				status ;
	XBOOL is_main;

	

	XAPP_PrintMILtoSTB("CTLG_BookRecording",3);


	status = BookItem ( channel_key, time, prog_handle, XTRUE, E_MWARE_PF_PRESENT,is_hd ) ;
	
	//XAPP_SCRIPTGEN_SetHandle(PROG_HANDLE, *prog_handle); 
	
	

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookRecordingAtDelta ( _in_  XUSHORT       channel_key ,										 
										 _in_  int			 delta ,
                                         _out_ XPROGHANDLE * prog_handle,
										 XBOOL	is_hd)
/*!<
  \Description: Books the event at time T + delta for recording
  \Parameters:
      \- channel_key				
	  \- delta			- time in minutes
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XTIME		time_t ;
	XTIME		booking_time ;


	status = XAPP_AUTO_GetTimeT ( &time_t ) ; 
		
	booking_time.time = time_t.time + ( delta * SEC_PER_MINUTE ) ; 
	booking_time.milli = 0 ;

	status = BookItem ( channel_key, &booking_time, prog_handle, XTRUE, E_MWARE_PF_PRESENT,is_hd) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookReminderAtDelta ( _in_  XUSHORT       channel_key,
									    _in_   int			delta , 
                                        _out_ XPROGHANDLE * prog_handle )
/*!<
  \Description: Books the event at time T + delta for reminder
  \Parameters:
      \- channel_key	
	  \- delta
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XTIME		time_t ;
	XTIME		booking_time ;
	XBOOL		is_hd = XFALSE;

	status = XAPP_AUTO_GetTimeT ( &time_t ) ; 
		
	booking_time.time = time_t.time + ( delta * SEC_PER_MINUTE ) ; 
	booking_time.milli = 0 ;

	status = BookItem ( channel_key, &booking_time, prog_handle, XFALSE, E_MWARE_PF_PRESENT,is_hd ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookManual ( _in_  XUSHORT               channel_key,
                               _in_  XTIME                 time,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
							   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- strategy
	  \- frequency
	  \- duration
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ; 
	XCATHANDLE		cat_handle ;	
	MW_EVENT_REF	event_ref ; 
	XLOCATOR_EVENT	xloc ;
	XUCHAR			service_name [MAX_SERVICE_NAME] ; //JU@NDS fix for bug NDSqc00137683
	MWARE_SERVICE_REF service_ref ;
	XUCHAR			event_name [MAX_EVENT_NAME] ; //JU@NDS fix for bug NDSqc00137683
	int				logical_channel ;
	XBOOL is_main;
#if defined(XTVSER_CONFIG_PROJECT_MOR)
	MWARE_SERVICE_REF	serviceRef;
#endif


	
	

	XAPP_PrintMILtoSTB("CTLG_BookManual",3);
	
	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XAPP_SCHED_GetServiceRef ( channel_key , &service_ref ) ; 

	status = MW_EVENT_REF_WRAPPER ( service_ref, time, 0, &event_ref ) ;        

//	status = XMW_LOCATOR_MakeEvent ( XTRUE, event_ref,&xloc ) ;
	
	status = XMW_LOCATOR_EVENT_Make ( XFALSE, event_ref,&xloc ) ;
	
	
	status = XCATALOG_AddManualItem ( cat_handle, prog_handle , &xloc, &time, duration, strategy, frequency ) ;
	XAPP_Debug ( status, "XCATALOG_AddManualItem:  cat_handle [0x%x], prog handle [%d], time [%d], duration [%d], strategy [%d], frequency [%d], returned status[%d]", cat_handle, *prog_handle, time.time, duration, strategy, frequency, status) ;
	
	//JU@NDS to added for 2.0.13
	if (status != XSTATUS_OK){
		
	    return status;
	}
	/* get the service name */
	status = XAPP_SCHED_GetServiceName ( &service_ref, service_name ) ;

	/* set the properties */
	status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_CHANNEL_NAME , service_name ) ;
		
	//strcpy_s ((char*)event_name,sizeof (event_name), "MANUAL RECORDING");
	//sprintf_s ((char*)event_name,sizeof (event_name), "MANUAL_REC_%d", channel_key);
   
	status = XAPP_CTLG_SetPropString ( *prog_handle , E_XCATALOG_PROP_EVENT_NAME , event_name);
	//TODO: IF@NDS to check what it is, I don't have this in DTV	
#if ! defined (XTVSER_CONFIG_PROJECT_DIRECTV)		
	status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_FLAGS,0);
#endif		
	status = XAPP_SCHED_GetLogicalChannelId ( &service_ref, &logical_channel  ) ;
		
    status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_LOGICAL_CHANNEL,(XULONG) logical_channel ) ;
		  
    status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_RATING,(XULONG) 0 );
		    
    status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
		     
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_RADIO_SERVICE, XFALSE);
	
//	XAPP_SCRIPTGEN_SetHandle(PROG_HANDLE, *prog_handle);
		
	
	return X_OK;
}



/*===========================================================================*/
//AG@NDS: change delta from int to XULONG in order to handle delta at seconds and not minutes
XSTATUS XAPP_CTLG_BookManualAtDelta ( _in_  XUSHORT               channel_key,
                               _in_  XULONG  delta,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
				   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- delta
	  \- strategy
	  \- frequency
	  \- duration
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XTIME		time_t ;
	XTIME		booking_time ;
	
	status = XAPP_AUTO_GetTimeT ( &time_t ) ; 
		
	booking_time.time = time_t.time + delta ; 
	booking_time.milli = 0 ;

	status = XAPP_CTLG_BookManual ( channel_key, booking_time, strategy, frequency, duration, prog_handle ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookChildEvent ( _in_  XUSHORT        channel_key,
                                 _in_  XTIME        * time,                                                                                                                                                                                    
                                 _out_ XPROGHANDLE  * prog_handle) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_AddItemFromRB  ( _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ; 
	XCATHANDLE		cat_handle ;
	XPROGHANDLE		new_prog_handle ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_AddItemFromRB ( cat_handle , prog_handle, &new_prog_handle ) ;
	XAPP_Debug ( status, "XCATALOG_AddItemFromRB:  catalog handle [0x%x], program handle [%d], returned status[%d]", cat_handle , prog_handle, status);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_Commit ( _in_ XPROGHANDLE prog_handle )
/*!<
  \Description: calls XCATALOG_FinishProcess with XTRUE, to commit the previous CATALOG calls
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = XAPP_CTLG_FinishProcess ( prog_handle, XTRUE ) ; 
	
	return X_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_Rollback ( _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description: calls XCATALOG_FinishProcess with XTRUE, to rollback the previous CATALOG calls
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = XAPP_CTLG_FinishProcess ( prog_handle, XFALSE ) ; 

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_StartProcess ( _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description: calls XCATALOG_StartProcess 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ; 
	XCATHANDLE			cat_handle ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_StartProcess ( cat_handle , prog_handle ) ;
	XAPP_Debug ( status, "XCATALOG_StartProcess:  catalog handle [0x%x], program handle [%d], returned status[%d]", cat_handle , prog_handle, status);
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_FinishProcess ( _in_ XPROGHANDLE prog_handle, 
								  _in_ XBOOL do_commit )
/*!<
  \Description: calls XCATALOG_FinishProcess with do_commit
  \Parameters:
	  \- prog_handle
      \- do_commit 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle ; 
	XBOOL is_main;
       
	

	status = XAPP_GetCatalog ( &cat_handle ) ;

	status = XCATALOG_FinishProcess ( cat_handle, prog_handle, do_commit ) ; 
	XAPP_Debug ( status, "XCATALOG_FinishProcess:  cat_handle [0x%x], prog handle [%d], do commit [%d], returned status[%d]",  cat_handle,  prog_handle, do_commit , status) ;

	
	return status ; 
}


/*===========================================================================*/
XSTATUS XAPP_CTLG_FindById ( _in_ XPROGRAM_ID prog_id ,
							 _out_ XPROGHANDLE * prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle  ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	status = XCATALOG_FindById ( cat_handle, prog_handle, prog_id ) ;
	XAPP_Debug ( status, "XCATALOG_FindById:  cat_handle [0x%x], pProg_handle [%d], progId [%d], returned status [%d]", cat_handle, *prog_handle, prog_id,status ) ;
	
	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_Lock ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle  ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_Lock ( cat_handle ) ;
	XAPP_Debug ( status, "XCATALOG_Lock:  cat_handle [0x%x], returned status [%d]", cat_handle, status) ;
	
	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_Unlock ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCATHANDLE	cat_handle  ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_Unlock ( cat_handle ) ;
	XAPP_Debug ( status, "XCATALOG_Unlock:  cat_handle [0x%x] , returned status [%d]", cat_handle,  status) ;
	
	return status ; 
}


/*****************************************************************************\
  \Private Functions Implementation
\*****************************************************************************/

/*===========================================================================*/
XSTATUS BookItem ( _in_  XUSHORT		channel_key ,                               
                   _in_  XTIME        *	time ,                                
                   _out_ XPROGHANDLE  *	prog_handle , 
			       _in_  XBOOL			is_recording ,
				   _in_  MWARE_PF		present_following,
				   _in_	 XBOOL			is_hd) 
/*!<
  \Description: recording indicates if this booking is for recording or reminder
				without calling XCATALOG_FinishProcess.
				It is the caller responsibility to call XCATALOG_FinishProcess!!
  \Parameters:
      \- cat_handle
	  \- channel_key
	  \- time	     - Time between the recording start time and end time
	  \- prog_handle
	  \- is_recording
	  \- present_following
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;	
	XLOCATOR_EVENT		event;
	XPROGRAM_ID			prog_id;
	MWARE_EVENT_INFO	event_info ;
	MW_EVENT_REF		event_ref;	
	MWARE_SERVICE_REF   service_ref ;
	MWARE_TIME			m_time;
	XUCHAR 				service_name [MAX_SERVICE_NAME] ;
	XBOOL				is_ppv;
	XBOOKING_STRATEGY   strategy ;
	XAPP_RCM_CLASH_TYPE clash_type ;
	int					dest ;
	XCATHANDLE			cat_handle ; 
	XULONG hd;
	XULONG eventendtime;
printf("Inside BOOKITEM: \n");
	status = XAPP_GetDestination ( &dest ) ;

	if ( is_recording )
	{
		strategy = F_XBOOKING_STRATEGY_RECORD ;
		clash_type = XAPP_RCM_CLASH_TYPE_RECORDING ;
	}
	else
	{
		strategy  = F_XBOOKING_STRATEGY_REMIND ;
		clash_type = XAPP_RCM_CLASH_TYPE_REMINDER ;
	}

	status = XAPP_GetCatalog ( &cat_handle ) ;
	
	status = XAPP_SCHED_GetServiceRef ( channel_key, &service_ref ) ;

	m_time.time = time->time ;
	m_time.milli = time->milli ;
	
	status = XAPP_SCHED_GetEventInfo( &service_ref,
								      &m_time,
								      present_following,
								      &event_info ) ;


	printf("\nprinting envent info starttime=%d duration=%u eventId=%u  \n",event_info.startTime.time,event_info.duration,event_info.eventId);
	    
	time->time  = event_info.startTime.time ;
	time->milli = event_info.startTime.milli ;

	

	status = MW_EVENT_REF_WRAPPER ( service_ref, *time, event_info.eventId, &event_ref ) ;
	  
	XAPP_Debug(XSTATUS_OK, "MW_EVENT_REF_WRAPPER:  MW_EVENT_REF  with service_id [%d], transport_stream_id [%d], original_network_id [%d], event_id [%d] eventendtime=%d", event_ref.service_id, event_ref.transport_stream_id,event_ref.original_network_id,event_ref.event_id,eventendtime);
	status = XMW_LOCATOR_EVENT_Make ( XTRUE, event_ref,&event ) ;	
    

	
	XAPP_Debug(status,"XMW_LOCATOR_EVENT_Make Type %u, Original NIT (%u,%u),TSID (%u,%u),Service ID (%u,%u) event_id (%u,%u)",event.tag,event.original_network_id[1],event.original_network_id[0],event.transport_stream_id[1],event.transport_stream_id[0],event.service_id[1],event.service_id[0],event.event_id[1],event.event_id[0]);



	status = XCATALOG_AddItem ( cat_handle, prog_handle, &event, time, event_info.duration * 1000, strategy);

	
	XAPP_Debug ( status, "XCATALOG_AddItem :  cat_handle [0x%x], prog handle [%d], returned status [%d]",  cat_handle, *prog_handle , status) ;
	if(strategy == F_XBOOKING_STRATEGY_RECORD)
		{
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE);
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE);
		}
	 
	if(strategy == F_XBOOKING_STRATEGY_REMIND)
		{
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE);
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_STRATEGY_REMIND, XTRUE);
		}
	/* get the program ID */
	status = XAPP_CTLG_GetPropNumber ( *prog_handle , E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
    	
	/*Set the recent title */
    status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_EVENT_NAME, event_info.eventName);
     
	/* set the service name*/
	status = XAPP_SCHED_GetServiceName	( &service_ref, service_name );
	
	status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, service_name);
     
	/*Set the INFO_AVAILABLE flag*/
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
	  
	/* Check if it is a PPV event. If so - set E_XCATALOG_PROP_IPPV to true */
	m_time.time = event_info.startTime.time ;
	m_time.milli = event_info.startTime.milli ;

	status = XAPP_SCHED_IsEventPPV ( &service_ref, &m_time, E_MWARE_PF_PRESENT, &is_ppv ) ;
	
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_IPPV , is_ppv ) ;
	
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PRIORITY, 5 ) ;	
	  
	status = XAPP_CTLG_GetPropNumber (*prog_handle, E_XCATALOG_PROP_PRIORITY,&hd);
	  
	//added by snigdha
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,F_XBOOKING_TYPE_EXPLICIT);

	
	/* set HD SD flag */

	if (is_hd)
	{
		status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG) XSTREAM_DEFINITION_TYPE_VIDEO_HD);
	}
	else
	{
		status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG) XSTREAM_DEFINITION_TYPE_VIDEO_SD);
	}
	/* check conflicts */

	status = XAPP_CTLG_GetPropNumber ( *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, &hd);
	return status;
}


/*===========================================================================*/
XSTATUS UpgradeDowngrade ( _in_ XPROGHANDLE	prog_handle,
						   _out_ XAPP_RCM_CLASH_TYPE * book_type )  
/*!<
  \Description: recording indicates if this booking is for recording or reminder
				without calling XCATALOG_FinishProcess.
				It is the caller responsibility to call XCATALOG_FinishProcess!!
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XBOOL 		val_remind ;
	XBOOL		val_record ;
	XCATHANDLE  cat_handle ; 

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status =  XAPP_CTLG_GetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &val_remind ) ;
	
	status =  XAPP_CTLG_GetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, &val_record ) ;
		
	/* upgrade reminder to recording */	
	if (val_remind == XTRUE && val_record == XFALSE)
	{	
		*book_type = XAPP_RCM_CLASH_TYPE_RECORDING ;

		status = XAPP_CTLG_StartProcess ( prog_handle ) ;
				
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE ) ;
			
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE ) ;		
	}
	
	else if (val_remind == XFALSE && val_record == XTRUE) /* downgrade from recording to reminder */
	{
		*book_type = XAPP_RCM_CLASH_TYPE_REMINDER ;
			
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE ) ;
		
		status =  XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, XTRUE ) ;	
	}
	
	/*  if it is not a recording and not a reminder - return error */
	else  
	{  
		return status = XSTATUS_ERROR ;
	}
			
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookPVOD ( _in_  XUSHORT        channel_key,
                             _in_  XTIME        * time, 
                             _out_ XPROGHANDLE  * prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;	
	XLOCATOR_EVENT		event;
	XPROGRAM_ID			prog_id;
	MWARE_EVENT_INFO	event_info ;
	MW_EVENT_REF		event_ref;	
	MWARE_SERVICE_REF   service_ref ;
	MWARE_TIME			m_time;
	XUCHAR 				service_name [MAX_SERVICE_NAME] ;
	XBOOL				is_ppv;
	XBOOKING_STRATEGY   strategy ;
	XAPP_RCM_CLASH_TYPE clash_type ;
	int					dest ;
	XCATHANDLE			cat_handle ; 
	XULONG				client_id ;
	MWARE_TIME                      mw_current;
	XTIME				current, win_expiration_time,expiration_time;

	status = XAPP_GetDestination ( &dest ) ;

	strategy = F_XBOOKING_STRATEGY_RECORD ;
	clash_type = XAPP_RCM_CLASH_TYPE_RECORDING ;

	status = XCLIENT_FindByName ((XUCHAR*)"XPUSH", &client_id);

	if ( status == XCLIENT_ERR_NOT_FOUND )
	{
		return status ;
	}

	status = XAPP_GetCatalog ( &cat_handle ) ;
	
	status = XAPP_SCHED_GetServiceRef ( channel_key, &service_ref ) ;

	m_time.time = time->time ;
	m_time.milli = time->milli ;
	
	status = XAPP_SCHED_GetEventInfo( &service_ref,
								      &m_time,
								      E_MWARE_PF_PRESENT,
								      &event_info ) ;
	    
	time->time  = event_info.startTime.time ;
	time->milli = event_info.startTime.milli ;
	status = MW_EVENT_REF_WRAPPER ( service_ref, *time, event_info.eventId, &event_ref ) ;
	  
	status = XMW_LOCATOR_EVENT_Make ( XTRUE, event_ref,&event ) ;	
    
	status = XCATALOG_AddItem ( cat_handle, prog_handle, &event, time, event_info.duration * 1000, strategy);
	XAPP_Debug ( status, "XCATALOG_AddItem :  cat_handle [0x%x], prog handle [%d], returned status [%d]",  cat_handle, *prog_handle , status) ;
	 
	/* get the program ID */
	status = XAPP_CTLG_GetPropNumber ( *prog_handle , E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
    	
	/*Set the recent title */
    status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_EVENT_NAME, event_info.eventName);
     
	/* set the service name*/
	status = XAPP_SCHED_GetServiceName	( &service_ref, service_name );
	
	status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, service_name);
     
	/*Set the INFO_AVAILABLE flag*/
	//status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
	  
	/* Check if it is a PPV event. If so - set E_XCATALOG_PROP_IPPV to true */
	m_time.time = event_info.startTime.time ;
	m_time.milli = event_info.startTime.milli ;

	status = XAPP_SCHED_IsEventPPV ( &service_ref, &m_time, E_MWARE_PF_PRESENT, &is_ppv ) ;
	
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_IPPV , is_ppv ) ;
	
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PRIORITY, 0x70000000) ;	

	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, client_id ) ;	
	
	/* xpush related properties */
	
	//crid/user/ezssr
	
	MWARE_GetCurrentTime(&mw_current);
	current.milli = mw_current.milli;
	current.time  = mw_current.time;

	status = XCATALOG_SetPropNumber (cat_handle,*prog_handle,E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME,current.time);
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME,current.time);
	
	win_expiration_time = XAPP_Utilities_TDATE_Add(current, 3000000);
#if ! defined (XTVSER_CONFIG_PROJECT_DIRECTV)
	status = XCATALOG_SetPropNumber (cat_handle,*prog_handle,E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME,win_expiration_time.time);
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME,win_expiration_time.time);
#endif
	expiration_time = XAPP_Utilities_TDATE_Add(current, 4800000);
	status = XCATALOG_SetPropNumber (cat_handle,*prog_handle,E_XCATALOG_PROP_PVOD_EXPIRATION_TIME,expiration_time.time);
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PVOD_EXPIRATION_TIME,expiration_time.time);

	//status = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_TRAILER_DURATION,event_data->trailer_duration);
	//status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_TRAILER_DURATION,event_data->trailer_duration);

	//user/signup
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS,(XULONG) 0);

	//todo:: like mika
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,(XULONG) F_XBOOKING_TYPE_PUSH);
	
	//todo:: like mika
	status = XAPP_CTLG_SetPropBool (*prog_handle, E_XCATALOG_PROP_KEEP,XFALSE);

	//todo:: like mika
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID,(XULONG) XQUOTA_ID_NETWORK);

	status = XAPP_CTLG_SetPropNumber (*prog_handle,E_XCATALOG_PROP_XPUSH_BITS,0);

	//todo:: like mika
	status = XAPP_CTLG_SetPropBool (*prog_handle, E_XCATALOG_PROP_IS_ENABLE_GT_USE,XFALSE);

	//todo:: like mika
	status = XAPP_CTLG_SetPropBool (*prog_handle, E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE,XTRUE);	

	//todo:: like mika
	status = XAPP_CTLG_SetPropBool (*prog_handle, E_XCATALOG_PROP_IS_RECORD_LED_ON,XFALSE);
	
	//todo:: like mika
	//status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_XPUSH_PRIORITY,signup_priority);



	return status;
}
#ifdef XTVSER_CONFIG_PROJECT_MOR//Snigdhad:For MR on MOR
XSTATUS XAPP_CTLG_BookManuaL_Recurrence(MWARE_SERVICE_REF srv_ref,MANUAL_RECORD_BOOKING *manual_option)
{

//	XPUSH_CRID	    crid={0};
	XSIGNUP_HANDLE      signup_handle       = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
	XSTATUS             xstatus             = XSTATUS_OK;//to be changed to ERROR
	XUCHAR              *title              = NULL;
	XTV_SIGNUP_PROP     signup_prop         = {0};
	XUCHAR		    event_name [MAX_EVENT_NAME];
        int                 title_length        = 0;
	
	
	Manual_Record_channel_Num=srv_ref.channel_key;
    XAPP_SCHED_GetServiceName	( &srv_ref, ManualRecording_serviceName );
	XAPP_CreateManualRecordCrid(srv_ref,manual_option,&crid);
	XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle();
	signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE);
	if(xstatus == XSTATUS_OK)
	{
		xstatus = XSIGNUP_Add (signup_list_handle, &crid, &signup_handle);
		if((xstatus == XSTATUS_OK) && (signup_handle.id != XSIGNUP_ILLEGAL_ID))
		{
			//sprintf_s ((char*)event_name,sizeof (event_name), "MANUAL_REC_%d",srv_ref.channel_key);
			title = event_name;
			title_length=strlen(title);
			strncpy((UBYTE *)&(signup_prop.collection_name),title,title_length);
			signup_prop.collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
			XAPP_SignupCreateSignupProperties(&signup_prop );
		}
		if(xstatus == XSTATUS_OK)
        {
            xstatus = XAPP_SignupProcessSignupAction(&signup_prop, signup_handle);
		}
	
	}

return xstatus;
	
}



static void XAPP_CreateManualRecordCrid(MWARE_SERVICE_REF srv_ref,MANUAL_RECORD_BOOKING *manual_option,XPUSH_CRID *crid)                                                                                                                                        
{
	XSTATUS status;
	unsigned char    sub_str[32] = {0};
	struct tm	ansi_tm ;
	unsigned long ansi_time;
	ansi_time=(unsigned long)manual_option->manual_record_start_time;
	status=MWARE_ConvertAnsiTimetoNDStime(ansi_time, &ansi_tm);
	sprintf((char*)crid->buf, "%s",CRID_MANUAL_RECORD_PREFIX);
	sprintf((char *) sub_str, "%04hX%04hX%04hX",srv_ref.service_id,srv_ref.network_id,srv_ref.transport_id);
	strcat((char*) crid->buf, (char*) sub_str);
	strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
	XAPP_AddFrequencyInManualRecordCrid(crid,manual_option, &ansi_tm);
	XAPP_AddStartTimeInManualRecordCrid(crid,manual_option,&ansi_tm);
	XAPP_AddDurationInManualRecordCrid(crid, manual_option);
}


static void XAPP_AddFrequencyInManualRecordCrid(_in_ _out_ XPUSH_CRID *crid, _in_ MANUAL_RECORD_BOOKING *manual_record_option,
							   _in_ struct tm *nds_ansi_tm)
{
	if(manual_record_option->manual_record_frequency== E_XRECORD_MAN_FREQUENCY_DAILY)
		strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_EVERYDAY);
	else if((manual_record_option->manual_record_frequency == E_XRECORD_MAN_FREQUENCY_MON_FRI) ||
		(manual_record_option->manual_record_frequency == E_XRECORD_MAN_FREQUENCY_SUN_THUR))
	{
		strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_WEEKDAY);
	}
	else if(manual_record_option->manual_record_frequency == E_XRECORD_MAN_FREQUENCY_WEEKLY)
	{
		switch(nds_ansi_tm->tm_wday)
		{
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SUNDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_SUNDAY);
			break;
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_MONDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_MONDAY);
			break;
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_TUESDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_TUESDAY);
			break;
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_WEDNESDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_WEDNESDAY);
			break;
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_THURSDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_THURSDAY);
			break;
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_FRIDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_FRIDAY);
			break;
		case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SATURDAY:
			strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_SATURDAY);
			break;
		default:
			break;
		}
	}
	strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}


static void XAPP_AddStartTimeInManualRecordCrid(_in_out_ XPUSH_CRID *crid, _in_ MANUAL_RECORD_BOOKING*manual_record_option,
							   _in_ struct tm *nds_ansi_tm)
{
	unsigned char    sub_str[MAX_CRID_SUBSTR]    = {0};
	sprintf ((char*)sub_str, "%02d%02d",(nds_ansi_tm->tm_mon + 1), nds_ansi_tm->tm_mday);
	strcat ((char*) crid->buf, (char*) sub_str);
	strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
	sprintf ((char*)sub_str, "%02d%02d", nds_ansi_tm->tm_hour, nds_ansi_tm->tm_min);
	strcat ((char*) crid->buf, (char*) sub_str);
	strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}

static void
 XAPP_AddDurationInManualRecordCrid(_in_out_ XPUSH_CRID *crid, _in_ MANUAL_RECORD_BOOKING *manual_record_option)
{
	unsigned char  sub_str[MAX_CRID_SUBSTR]    = {0};
	XULONG  duration                    = 0;
	duration = (manual_record_option->manual_record_duration )/ (NUM_MILLISECOND_IN_A_MINUTE);
	sprintf( (char*) sub_str, "%04ld", duration);
	strcat ((char*) crid->buf, (char*) sub_str);
}

XSTATUS	 XAPP_SetServiceInformation( XPROGHANDLE prog_handle)
	 {
	XSTATUS	status = XSTATUS_ERROR;
	XCATHANDLE cat_handle  ;
	XBOOL is_manual=XFALSE;
	status = XAPP_GetCatalog ( &cat_handle ) ; 
	status =  XAPP_CTLG_GetPropBool ( prog_handle,  E_XCATALOG_PROP_MANUAL_RECORD, &is_manual ) ;
	if((status == XSTATUS_OK)&&(is_manual == XTRUE))
    {
    status=XAPP_CTLG_SetPropNumber(prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL,Manual_Record_channel_Num);       
	status = XAPP_CTLG_SetPropString (prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, ManualRecording_serviceName);
	return status;
    }
	else
	return status;
	 }

#endif


XSTATUS GetEventstartEndTime( _in_ XUSHORT channel_key,int delta ,XULONG *starttime,XULONG *endtime)

{
	XSTATUS status=X_ERROR;
	MWARE_SERVICE_REF   service_ref ;
	XTIME		time_t ;
	MWARE_TIME			m_time;
	MWARE_EVENT_INFO  event_info;


	status = XAPP_AUTO_GetTimeT ( &time_t ) ; 
	m_time.time =  time_t.time + ( delta * SEC_PER_MINUTE ) ; 
	m_time.milli =0 ;
	
	status = XAPP_SCHED_GetServiceRef ( channel_key, &service_ref ) ;
	
	status = XAPP_SCHED_GetEventInfo( &service_ref,
								      &m_time,
								      E_MWARE_PF_PRESENT,
								      &event_info ) ;

	*starttime=event_info.startTime.time;
	*endtime=event_info.startTime.time+event_info.duration;

	return status;


}

XSTATUS Droid_XCtlgTool_Add_PDLItem(_out_ XPROGHANDLE *prog_handle,_in_ XLOCATOR_IP_PROGRAM    *ip_program_loc)
/*!<
  \Description: add new vod item to the catalog
\*===========================================================================*/
{
	XSTATUS stat = X_OK;
	XIP_PROGRAM_BOOKING_PARAMS booking_params;
	/*XIPVOD_BOOKING_PARAMS booking_params;*/
	XSTATUS cat_lock_stat = X_ERROR;
	XPROGRAM_ID prog_id=0;
	booking_params.strategy =  F_XBOOKING_STRATEGY_CIMP;
	booking_params.version = E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_VERSION1;
	XCATHANDLE			cat_handle ;

	stat = XAPP_GetCatalog ( &cat_handle ) ; 

	/*lock catalog*/

	if (stat == X_OK)
	{   /* CONSIDER NOT USING THIS FUNCTION */
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_AddIpProgramItem (cat_handle,prog_handle,ip_program_loc,&booking_params);
	}
	/* get the program id */
	

	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);

	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return stat;
}

#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
XSTATUS Droid_XCATALOG_AddTranscodeItem(_in_ XCATHANDLE cat_handle,
                                          _in_ XULONG source_progid,
									      _in_ XULONG transcode_profile_id ,
									      _out_ XPROGHANDLE *prog_handle)
{
	XSTATUS status;


	status=XCATALOG_AddTranscodeItem(cat_handle,source_progid,transcode_profile_id ,prog_handle);
	printf("Droid_XCATALOG_AddTranscodeItem =%d\n",status);
	return status;


}

#endif
