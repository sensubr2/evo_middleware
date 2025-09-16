/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
 
  ===========================================================================
   File name: xapp_rcm.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/


#include "xapp.h"
#include "rpc_utils.h"
#include "xapp_scriptgen.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Variables
\*****************************************************************************/


XAPP_RCM_CLASH_TYPE  xapp_clash_type = XAPP_RCM_CLASH_TYPE_UNDEFINED ;
XRCM_CONFLICT_HANDLE xapp_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL ;
XRCM_SESSION_HANDLE  xapp_session_handle  = XRCM_SESSION_HANDLE_ILLEGAL;
XRCM_JOB_SET         xapp_job_set ;
XRCM_JOB_HANDLE		 xapp_jobs [XAPP_RCM_MAX_JOBS] ;
XRCM_QUERY_HANDLE	 xapp_query_handle = XRCM_QUERY_HANDLE_ILLEGAL; 
XBOOL				 User_Deleted=XFALSE;
#ifdef XTVSER_CONFIG_PROJECT_MOR //Snigdhad:For MR implementation on MOR
XBOOL				 is_manual=XFALSE;
#endif

/*****************************************************************************/
/* General definitions section */


/*===========================================================================*/
/* RCM functions section */

/*===========================================================================*/
XSTATUS XAPP_RCM_Init ( void )  
/*!<
  \Description:  Initialized the XAPP_RCM module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	int i ; 
	XSTATUS status;
	XCLIENT_ID	client_id ;

	status = XSTATUS_OK;
	
//JU@NDS for XTV6 : New function that we need to call for setting RCM client
#ifdef XAPP_PROJECT_XTV6
	   status = XAPP_GetClient ( &client_id ) ; 
	   status = XRCM_RegisterResolver(client_id , XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL);

	    XAPP_Debug ( status, "XRCM_RegisterResolver: client id [%d], returned status [%d]",  client_id,  status ) ;
			
	   if (status != XSTATUS_OK)
	   	{
	        return status ;
	   	}
#endif

	for ( i=0 ; i < XAPP_RCM_MAX_JOBS; i++ )
	{
		xapp_jobs[i] = XRCM_JOB_HANDLE_ILLEGAL ;
	}

	xapp_job_set.p_jobs = xapp_jobs ; 
	xapp_job_set.max_jobs = XAPP_RCM_MAX_JOBS ; 

	xapp_clash_type = XAPP_RCM_CLASH_TYPE_UNDEFINED ;
	xapp_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL ;
	xapp_session_handle  = XRCM_SESSION_HANDLE_ILLEGAL;
	xapp_query_handle = XRCM_QUERY_HANDLE_ILLEGAL; 

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_GetSessionHandle ( _out_ XRCM_SESSION_HANDLE * session_handle )  
/*!<
  \Description: 
  \Parameters:
      \- session_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*session_handle = xapp_session_handle ;
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_BeginConflictSession ( void )  
/*!<
  \Description: Should be called only after a conflict handle exists, i.e, after the user 
				called XRCM_GetConflictHandle, or a notification had arrived regarding a conflict,
				and one of the following were called XAPP_RCM_TunerBooking, XAPP_RCM_OneMinuteBefore,
				XAPP_RCM_DiskBooking, XAPP_RCM_DiskImmediate, XAPP_RCM_TunerImmediate.
				Must call XAPP_RCM_Close after calling this function to close the conflict 
				session and release the conflict handle.
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCLIENT_ID	client_id ; 
	XBOOL is_main;


	//AG@NDS: xapp_clash_type is not a parameter for XAPP_RCM_BeginConflictSession,
	// and use only for scenario printing
	XAPP_SCRIPTGEN_XAPP_RCM_BeginConflictSession(&is_main, xapp_clash_type);

	XAPP_PrintMILtoSTB("RCM_BeginConflictSession",3);


	if ( xapp_conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL )
	{
		XAPP_Debug (XSTATUS_ERROR, "XAPP_RCM_BeginConflictSession: xapp_conflict_handle [XRCM_CONFLICT_HANDLE_ILLEGAL]");
		XAPP_StopScriptWithError ("XAPP_RCM_BeginConflictSession: xapp_conflict_handle [XRCM_CONFLICT_HANDLE_ILLEGAL]");
		return XSTATUS_ERROR ; 
	}

	status = XAPP_GetClient ( &client_id ) ; 

	status = XRCM_BeginConflictSession ( xapp_conflict_handle, client_id, &xapp_session_handle ) ;
	XAPP_Debug ( status, "XRCM_BeginConflictSession: conflict handle [%d], client id [%d], session [%d], returned status [%d]", xapp_conflict_handle, client_id, xapp_session_handle, status ) ;

	XAPP_UpdatePrintFlag(is_main);
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_EndConflictSession ( void )  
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
	XCLIENT_ID	client_id ; 
	  
	if ( xapp_session_handle == XRCM_SESSION_HANDLE_ILLEGAL )
		return X_ERROR ;

	status = XAPP_GetClient ( &client_id ) ; 

	status = XRCM_EndConflictSession ( xapp_conflict_handle, client_id, xapp_session_handle ) ;				
	XAPP_Debug ( status, "XRCM_EndConflictSession: conflict handle [%d], client id [%d], session [%d], returned status [%d]", xapp_conflict_handle, client_id, xapp_session_handle, status) ;
	
	xapp_session_handle = XRCM_SESSION_HANDLE_ILLEGAL ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_ReleaseConflictHandle ( void )  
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
	XCLIENT_ID	client_id ; 
	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_RCM_ReleaseConflictHandle(&is_main);
	  
	status = XAPP_GetClient ( &client_id ) ; 

	status = XRCM_ReleaseConflictHandle ( xapp_conflict_handle, client_id ) ;
	XAPP_Debug ( status, "XRCM_ReleaseConflictHandle: client id [%d], conf handle [%d], returned status [%d]", client_id, xapp_conflict_handle, status ) ;

	//JU@NDS we need to clean temp_xapp_conflict_handle if we are going to relase the same xapp_conflict_handle
	if (temp_xapp_conflict_handle==xapp_conflict_handle)
	{
		temp_xapp_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL ;
	}

	xapp_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL ;

	XAPP_UpdatePrintFlag(is_main);

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_GetTuneOptions (  _out_	XRCM_TUNE_OPTIONS	*tune_options )   
/*!<
  \Description: 
  \Parameters:
      \- tune_options - pointer to array of channel keys, which can be tuned to.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	int			dest ;
	XLOCATOR	xdec ;

	status = XAPP_GetDestination ( &dest ) ; 
		
	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;
		
	status = XRCM_GetTuneOptions ( &xdec, tune_options ) ;
	//JU@NDS we need to update it...... Julia, why?????
	XAPP_Debug ( status, "XRCM_GetTuneOptions: destination [%d], tuning options num [%d] , returned status [%d]",dest , tune_options->tune_options_num, status);
	
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_GetCatalogItemProgId ( _in_ int index , 
								        _out_ XPROGRAM_ID * prog_id )  
/*!<
  \Description: 
  \Parameters:
      \- index
	  \- prog_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = XRCM_GetCatalogItemProgId ( xapp_job_set.p_jobs[index], prog_id ) ;
	XAPP_Debug ( status, "XRCM_GetCatalogItemProgId : job [%d], prog id [%d],returned status [%d]",xapp_job_set.p_jobs[index], *prog_id,status ) ;
			 
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_IsTunerBookingConflict ( _out_ XBOOL * exists )  
/*!<
  \Description: 
  \Parameters:
      \- exists            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_IsTunerImmediateConflict ( _in_  XUSHORT channel_key,  
									        _out_ XBOOL   * exists )  
/*!<
  \Description: 
  \Parameters:
      \- channel_key
      \- exists            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_IsDiskBookingConflict ( _out_ XBOOL * exists )  
/*!<
  \Description: 
  \Parameters:
      \- exists             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK;
}


/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerBooking   ( _in_  XPROGHANDLE		  prog_handle , 								   							   
								   _in_  XAPP_RCM_CLASH_TYPE  clash_type , 
								   _out_ XBOOL				  * conflict_exists ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- clash_type
      \- exists            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ;
	XPROGRAM_ID		prog_id ;
	XCLIENT_ID		client_id ;
	XBOOL is_main;

#ifdef XAPP_PROJECT_XTV6
	XRCM_CONFLICT_PARAMS_HANDLE	param_bag;
#endif

	status = XSTATUS_OK;

	xapp_clash_type = clash_type ; 

    XAPP_SCRIPTGEN_XAPP_RCM_TunerBooking(&is_main, prog_handle,clash_type, conflict_exists);

	status = XAPP_GetClient ( &client_id ) ; 
	
	/* get the program ID */	
	status = XAPP_CTLG_GetPropNumber( prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &prog_id ) ;
  	


#ifdef XAPP_PROJECT_XTV6
//JU@NDS for XTV6 : We don't call more to GetConflictHandle () from RCM_utils.c

	status |= XRCM_CreateConflictParams(&param_bag); 
	
	XAPP_Debug ( status, "XRCM_CreateConflictParams: returned status [%d]", status) ;
	
	status |= XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_BOOKING); 
	
	XAPP_Debug ( status, " XRCM_SetConflictType: E_XRCM_TYPE_TUNER_BOOKING, returned status [%d]", status) ;

	status |=XRCM_SetProgramId(param_bag, prog_id); 
	
	XAPP_Debug ( status, " XRCM_SetProgramId: prog_id [%d], returned status [%d]", prog_id, status) ;
	
	status |= XRCM_GetConflictHandle(param_bag, client_id, &xapp_conflict_handle, conflict_exists); 

	XAPP_Debug ( status, "XRCM_GetConflictHandle: E_XRCM_TYPE_TUNER_BOOKING,  client [%d], conf handle [%d], conflict exists [%d], returned status [%d]", client_id, xapp_conflict_handle, *conflict_exists ,  status) ;

		//JU@NDS according to Yigal Reiss not only this order exists.
	//We need to check it!!!!!!!!!!!!!!!!!!

	status = XRCM_ReleaseConflictParams ( param_bag ) ;				
	XAPP_Debug ( status, "XRCM_ReleaseConflictParams:  returned status [%d]", status ) ;

#else  //Project not XTV6
	status = GetConflictHandle ( E_XRCM_TYPE_TUNER_BOOKING, prog_id, 0, client_id, &xapp_conflict_handle, conflict_exists ) ;
	XAPP_Debug ( status, "GetConflictHandle: E_XRCM_TYPE_TUNER_BOOKING, prog id [%d], client [%d], conf handle [%d], conflict exists [%d], returned status [%d]",prog_id, client_id, xapp_conflict_handle, *conflict_exists ,  status) ;
#endif  //End if XAPP_PROJECT_XTV6

/*AG@NDS: begin conflcit session moved to the GUI
	if ( *conflict_exists ) 
	{		
		status = XAPP_RCM_BeginConflictSession ( ) ;		
	}
	*/


   
      XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_RCM_OneMinuteBefore   ( _in_  XRCM_CONFLICT_HANDLE conflict_handle ) 
/*!<
  \Description: Since this clash was opened internally and not by xapp, 
				when getting to this function xapp should set the values of XAPP_RCM.
  \Parameters:
	  \- conflict_handle       
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XCLIENT_ID client_id ;
	XBOOL is_main;

	xapp_clash_type = XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE ;
	xapp_conflict_handle = conflict_handle ;
	xapp_session_handle  = XRCM_SESSION_HANDLE_ILLEGAL;
	xapp_query_handle = XRCM_QUERY_HANDLE_ILLEGAL; 

	XAPP_SCRIPTGEN_XAPP_RCM_OneMinuteBefore(&is_main, conflict_handle);

	status = XAPP_GetClient ( &client_id ) ;
	
	status = XAPP_RCM_BeginConflictSession () ;


	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}

/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerImmediate   ( _in_ XUSHORT channel_key , 
									 _in_  XPVR_LIVE_STRATEGY strategy , 
									 _in_  XPRIORITY priority ,
									 _out_ XBOOL * conflict_exists  ) 
/*!<
  \Description: 
  \Parameters:
	  \-  channel_key
	  \-  strategy
	  \-  priority     
	  \-  conflict_exists      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS					status;
	XCLIENT_ID				client_id ; 
	XPVR_LIVE_CONFIG		live_config ;
	XLOCATOR				xloc ;
	XLOCATOR				xdec ;
	int						dest ; 
	MWARE_TIME				current_time ;
	XTIME					xtime ; 
	MW_EVENT_REF			event_ref ; 
	int 						tuner_num;

	#ifdef XAPP_PROJECT_XTV6
		XRCM_CONFLICT_PARAMS_HANDLE	param_bag;
	#endif

	MWARE_SERVICE_REF	serviceRef;


	status = XSTATUS_OK;


	xapp_clash_type = XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ; 

	status = XAPP_GetDestination ( &dest ) ;

	status = XAPP_GetClient ( &client_id ) ; 
	
	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;
	
	status = XAPP_SCHED_GetCurrentTime ( &current_time ) ;
	
	xtime.milli = current_time.milli ;
	xtime.time  = current_time.time ;

	status = MWARE_GetServiceRef ((XULONG) channel_key, &serviceRef);
        status = MW_EVENT_REF_WRAPPER ( serviceRef, xtime, 0, &event_ref ) ;
          
	status = XMW_LOCATOR_MakeEvent ( XFALSE, event_ref, &xloc ) ;
   	
	live_config.version  = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;
	live_config.action   = F_XPVR_LIVE_TUNER_QUERY_ONLY ;
	live_config.strategy = strategy ;
	live_config.priority = priority ;
	live_config.specific_physical_tuner = 0 ;

	

#ifdef XAPP_PROJECT_XTV6
//JU@NDS for XTV6 : We don't call more to GetLiveConflictHandle () from RCM_utils.c

	status |= XRCM_CreateConflictParams(&param_bag); 
	
	XAPP_Debug ( status, "XRCM_CreateConflictParams: returned status [%d]", status) ;
	
	status |= XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_IMMEDIATE); 
	
	XAPP_Debug ( status, "XRCM_SetConflictType: E_XRCM_TYPE_TUNER_IMMEDIATE, returned status [%d]", status) ;

	status |=XRCM_SetLiveSource(param_bag, &xloc); 
	
	XAPP_Debug ( status, "XRCM_SetLiveSource: returned status [%d]", status) ;

	status |=XRCM_SetLiveDestination(param_bag, &xdec ); 
	
	XAPP_Debug ( status, "XRCM_SetLiveDestination: returned status [%d]", status) ;
	
	status |=XRCM_SetLiveStrategy(param_bag, strategy ); 
	
	XAPP_Debug ( status, "XRCM_SetLiveStrategy: strategy[%x], returned status [%d]", strategy, status) ;
	
	status |=XRCM_SetLivePriority(param_bag, priority ); 
	
	XAPP_Debug ( status, "XRCM_SetLivePriority: priority[%d], returned status [%d]", priority, status) ;

	if (strategy == F_XPVR_LIVE_STRATEGY_USE_TUNER){
		//JU@NDS we don't implemented in GUI option to set strategy and number of tuner. This code for the future
		tuner_num=1;
		status |=XRCM_SetSpecificTuner(param_bag, tuner_num ); 
		XAPP_Debug ( status, "JU@NDS: Please note that live strategy F_XPVR_LIVE_STRATEGY_USE_TUNER needs  number of tuner. Now it is hard coded for Tuner %d!!!!!!", tuner_num, X_ERROR) ;
		XAPP_Debug ( status, " XRCM_SetSpecificTuner: tuner_num[%d], returned status [%d]", tuner_num, status) ;
		}
	
	status |= XRCM_GetConflictHandle(param_bag, client_id, &xapp_conflict_handle, conflict_exists); 

	XAPP_Debug ( status, "XRCM_GetConflictHandle: E_XRCM_TYPE_TUNER_IMMEDIATE,  client [%d], conf handle [%d], conflict exists [%d], returned status [%d]", client_id, xapp_conflict_handle, *conflict_exists ,  status) ;

		//JU@NDS according to Yigal Reiss not only this order exists.

	status = XRCM_ReleaseConflictParams ( param_bag ) ;				
	XAPP_Debug ( status, "XRCM_ReleaseConflictParams:  returned status [%d]", status ) ;

#else  //Project not XTV6
	status = GetLiveConflictHandle ( E_XRCM_TYPE_TUNER_IMMEDIATE , 
									E_XRCM_DISK_CONF_MODE_UNDEF, 
						             client_id, 
									 channel_key,				
									 0,						 /* destination */
						             live_config , 
									 &xapp_conflict_handle , 
						             conflict_exists ) ;
	
	XAPP_Debug ( status, "GetLiveConflictHandle: conflict handle [%d], conflict_exists [%d] , returned status [%d]", xapp_conflict_handle , *conflict_exists,  status ) ;
#endif  //End if XAPP_PROJECT_XTV6

	return status ;
}


/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerImmediateForViewing    ( _in_ XUSHORT channel_key ,
											    _out_ XBOOL * conflict_exists  ) 
/*!<
  \Description: 
  \Parameters:
	  \-  channel_key
	  \-  conflict_exists      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL is_main;

	//JU@NDS we don't update conflict_exist
    XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForViewing  (&is_main, channel_key, conflict_exists);

	status = XAPP_RCM_TunerImmediate ( channel_key, F_XPVR_LIVE_STRATEGY_MONITOR, E_XPRIORITY_MID, conflict_exists ) ; 

	XAPP_Debug ( status, "XAPP_RCM_TunerImmediate: conflict_exists [%d], returned status [%d]", *conflict_exists, status) ;


	XAPP_UpdatePrintFlag(is_main);
	
	return status ; 

}


/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerImmediateForEPG ( _out_ XBOOL * conflict_exists  ) 
/*!<
  \Description: 
  \Parameters:
	  \-  conflict_exists      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XUSHORT epg_channel ;
	XBOOL is_main;

	  //JU@NDS we don't update conflict_exist!
    
	XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForEPG  (&is_main, conflict_exists);

	status = MWARE_GetEpgService( &epg_channel ) ;

	status = XAPP_RCM_TunerImmediate ( epg_channel , 
		                               F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE| F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ,
									   E_XPRIORITY_LOW ,
									   conflict_exists ) ; 

	XAPP_UpdatePrintFlag(is_main);

	return status ; 

}


/*===========================================================================*/
XSTATUS XAPP_RCM_Close ( void ) 
/*!<
  \Description: ends the conflict session and releases the conflict handle
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XCLIENT_ID	client_id ; 
	XCATHANDLE	cat_handle ; 
        XBOOL is_main; 

	

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	status = XAPP_GetClient ( &client_id ) ; 

        XAPP_SCRIPTGEN_XAPP_RCM_Close  (&is_main);

	XAPP_PrintMILtoSTB("RCM_Close",3);

	status = XAPP_RCM_EndConflictSession (); 
	
	status = XAPP_RCM_ReleaseConflictHandle ();
		
	xapp_clash_type =  XAPP_RCM_CLASH_TYPE_UNDEFINED ; 
        xapp_session_handle  = XRCM_SESSION_HANDLE_ILLEGAL;
	xapp_query_handle = XRCM_QUERY_HANDLE_ILLEGAL; 


	XAPP_UpdatePrintFlag(is_main);

	return status ;
}


/*===========================================================================*/
XSTATUS  XAPP_RCM_DiskBooking ( _in_  XPROGHANDLE		      prog_handle ,							    								
								_out_ XBOOL					* conflict_exists ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle      
	  \- conflict_exists     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ;
	XCLIENT_ID	client_id ; 
	E_XRCM_DISK_CONF_MODE conf_mode ;
	XPROGRAM_ID		prog_id ;	
	XBOOL is_main;

#ifdef XAPP_PROJECT_XTV6
	XRCM_CONFLICT_PARAMS_HANDLE	param_bag;
#endif

	status = XSTATUS_OK ;

	XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking  (&is_main, prog_handle, conflict_exists);

	status = XAPP_GetClient ( &client_id ) ; 
	
	xapp_clash_type = XAPP_RCM_CLASH_TYPE_DISK_BOOKING ; 

	/* get the program ID */	
	status = XAPP_CTLG_GetPropNumber( prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &prog_id ) ;
  		
#ifdef XAPP_PROJECT_XTV6

//JU@NDS for XTV6 : We don't call more to GetConflictHandle () from RCM_utils.c

	status |= XRCM_CreateConflictParams(&param_bag); 
	
	XAPP_Debug ( status, "XRCM_CreateConflictParams: returned status [%d]", status) ;
	
	status |= XRCM_SetConflictType(param_bag, E_XRCM_TYPE_DISK_BOOKING); 
	
	XAPP_Debug ( status, " XRCM_SetConflictType: E_XRCM_TYPE_DISK_BOOKING, returned status [%d]", status) ;

	status |=XRCM_SetProgramId(param_bag, prog_id); 
	
	XAPP_Debug ( status, " XRCM_SetProgramId: prog_id [%d], returned status [%d]", prog_id, status) ;
	
	status |= XRCM_GetConflictHandle(param_bag, client_id, &xapp_conflict_handle, conflict_exists); 

	XAPP_Debug ( status, "XRCM_GetConflictHandle: E_XRCM_TYPE_DISK_BOOKING,  client [%d], conf handle [%d], conflict exists [%d], returned status [%d]", client_id, xapp_conflict_handle, *conflict_exists ,  status) ;

	
		//JU@NDS according to Yigal Reiss not only this order exists.

	status = XRCM_ReleaseConflictParams ( param_bag ) ;				
	XAPP_Debug ( status, "XRCM_ReleaseConflictParams:  returned status [%d]", status ) ;

	//AG@NDS: NOT TESTED!
	xapp_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL ;
	xapp_clash_type =  XAPP_RCM_CLASH_TYPE_UNDEFINED ; 

#else  //Project not XTV6
	//conf_mode = E_XRCM_DISK_CONF_MODE_SUGGESTION ;
	conf_mode = 0;
	status = GetConflictHandle ( E_XRCM_TYPE_DISK_BOOKING, prog_id, conf_mode, client_id, &xapp_conflict_handle,conflict_exists ) ;
	XAPP_Debug ( status, "GetConflictHandle: E_XRCM_TYPE_DISK_BOOKING, prog id [%d], client [%d], conf handle [%d], conflict exists [%d]", prog_id, client_id, xapp_conflict_handle, *conflict_exists ) ;
#endif  //End if XAPP_PROJECT_XTV6
	
	if ( *conflict_exists ) 
	{		
	//	status = XAPP_RCM_BeginConflictSession  () ;		
	}

	XAPP_UpdatePrintFlag(is_main);

	return status  ;
}


/*===========================================================================*/
XSTATUS  XAPP_RCM_DiskImmediate ( _in_  XRCM_CONFLICT_HANDLE conflict_handle ) 
/*!<
  \Description: 
  \Parameters:      
      \-           	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XCLIENT_ID client_id ;

	xapp_clash_type = XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE ;
	xapp_conflict_handle = conflict_handle ;
	xapp_session_handle  = XRCM_SESSION_HANDLE_ILLEGAL;
	xapp_query_handle = XRCM_QUERY_HANDLE_ILLEGAL; 

	status = XAPP_GetClient ( &client_id ) ;
		
	status = XAPP_RCM_BeginConflictSession () ;
	
	return status ;
}

#ifndef XAPP_PROJECT_XTV6 //To use this fucntion only if NOT XTV6 project
/*===========================================================================*/
XSTATUS XAPP_RCM_GetConflictInfo ( _out_ XRCM_CONFLICT_INFO * p_info )  
/*!<
  \Description: 
  \Parameters:
      \- p_info            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = XRCM_GetConflictInfo ( xapp_conflict_handle, p_info ) ;
	XAPP_Debug ( status, "XRCM_GetConflictInfo: conf handle [%d], disk info [%d], returned status [%d]", xapp_conflict_handle, p_info->additional_info.disk_info.mode, status ) ;	

	return X_OK;
}

#endif
	
/*===========================================================================*/
XSTATUS XAPP_RCM_IsResolved ( _out_ XBOOL * is_resolved )  
/*!<
  \Description: 
  \Parameters:
      \- is_resolved    
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_RCM_IsResolved (&is_main,is_resolved);
	
	status = XRCM_IsResolved ( xapp_conflict_handle, is_resolved ) ;
	XAPP_Debug ( status, "XRCM_IsResolved: conflict handle [%d], is resolved [%d], returned status [%d]",xapp_conflict_handle, *is_resolved ,  status) ;

	XAPP_UpdatePrintFlag(is_main);
			
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_BasicQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS], 
							  _out_ int *	jobs )
							  
/*!<
  \Description: 
  \Parameters:
      \- prog_handle 
	  \- jobs            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	 XSTATUS status ;
	 XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_RCM_BasicQuery (&is_main, prog_handles, jobs);

	 status = XAPP_RCM_StartQuery ( E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED ,
							        prog_handles ,
							        jobs ) ;
   
	XAPP_UpdatePrintFlag(is_main);
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_AdvancedQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							     _out_ int *	jobs )  
/*!<
  \Description: 
  \Parameters:
      \- jobs            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	 
	status = XAPP_RCM_StartQuery ( E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED ,
							        prog_handles ,
							        jobs ) ;
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_MonitorQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							    _out_ int *	jobs  )  
/*!<
  \Description: 
  \Parameters:
      \- prog_handles           
	  \- jobs          
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	 
	status = XAPP_RCM_StartQuery (  E_XRCM_QUERY_TYPE_MONITORING_MONITORED ,
							        prog_handles ,
							        jobs ) ;
	return status ;		
}

/*===========================================================================*/
XSTATUS XAPP_RCM_AffectingQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							      _out_ int *	jobs   )  
/*!<
  \Description:  
  \Parameters:
      \- prog_handles            
	  \- jobs         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	 
	status = XAPP_RCM_StartQuery (  E_XRCM_QUERY_TYPE_MONITORING_AFFECTING ,
							        prog_handles ,
							        jobs ) ;
	return status ;		
}

/*===========================================================================*/
XSTATUS XAPP_RCM_DependentQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							      _out_ int *	jobs   )  
/*!<
  \Description:  
  \Parameters:
      \- prog_handles            
	  \- jobs         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	 
	status = XAPP_RCM_StartQuery (  E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT ,
							        prog_handles ,
							        jobs ) ;
	return status ;	
}

/*===========================================================================*/
XSTATUS XAPP_RCM_UpdateResolution ( _in_ int event_index )  
/*!<
  \Description: 
  \Parameters:
      \- event_index   
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

XSTATUS status ; 
XBOOL is_main;

#ifndef XAPP_PROJECT_XTV6
	XRCM_CANCEL_INFO cancelInfo;
#endif

XAPP_SCRIPTGEN_XAPP_RCM_UpdateResolution(&is_main, event_index);

//JU@NDS for XTV6 
#ifdef XAPP_PROJECT_XTV6
	status = XRCM_AddJobToResolution ( xapp_conflict_handle, xapp_session_handle, xapp_job_set.p_jobs[event_index], XRCM_CANCEL_PARAMS_HANDLE_ILLEGAL) ;	
	XAPP_Debug ( status, "XRCM_AddJobToResolution : conf handle [%d], session handle [%d], job handle [%x], returned status [%d]", xapp_conflict_handle, xapp_session_handle, xapp_job_set.p_jobs[event_index],  status ) ;         		
#else  //If NOT XTV6 project
	cancelInfo.cancel_options = E_XRCM_CANCEL_OPTIONS_USER;
	cancelInfo.info.reserved  = 0;
	cancelInfo.info_type      = E_XRCM_CANCEL_INFO_TYPE_DEFAULT;

	status = XRCM_UpdateResolution ( xapp_conflict_handle, xapp_session_handle, xapp_job_set.p_jobs[event_index], E_XRCM_RES_ACTION_CANCEL, &cancelInfo ) ;	
	XAPP_Debug ( status, "XRCM_UpdateResolution: conf handle [%d], session handle [%d], job handle [%d], action [E_XRCM_RES_ACTION_CANCEL], returned status [%d]", xapp_conflict_handle, xapp_session_handle, xapp_job_set.p_jobs[event_index],  status ) ;         		
#endif  //End if  XAPP_PROJECT_XTV6

	XAPP_UpdatePrintFlag(is_main);
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_CommitAnyway( _out_ XBOOL * is_resolved )  
/*!<
  \Description: 
  \Parameters:
      \- is_resolved
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_RCM_CommitAnyway(&is_main, is_resolved);
		
	status = XAPP_RCM_CommitResolution ( XFALSE, is_resolved ) ; 

	
	XAPP_UpdatePrintFlag(is_main);
		
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_CommitIfResolved ( _out_ XBOOL * is_resolved )  
/*!<
  \Description: 
  \Parameters:
      \- is_resolved            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_RCM_CommitIfResolved (&is_main, is_resolved);

	status = XAPP_RCM_CommitResolution ( XTRUE, is_resolved ) ;

	XAPP_UpdatePrintFlag(is_main);
		
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_TestResolution ( void )  
/*!<
  \Description:  NOT IMPLEMENTED!!!
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK;
}


/*===========================================================================*/
XSTATUS  XAPP_RCM_CheckConflicts ( _in_ XPROGHANDLE prog_handle, 
								   _in_ XAPP_RCM_CLASH_TYPE clash_type,
								   _out_ XBOOL * do_commit ) 
/*!<
  \Description:  NOT IMPLEMENTED!!!
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*do_commit = XTRUE ;

	return X_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_RCM_CheckImmediateConflicts ( _in_ XLOCATOR    locator ,										   
								           _in_ XAPP_RCM_CLASH_TYPE clash_type,
										   _in_ XPVR_LIVE_STRATEGY strategy ,
										   _in_ XPRIORITY priority , 
								           _out_ XBOOL * do_tune )
/*!<
  \Description:  NOT IMPLEMENTED!!!
  \Parameters:
      \- locator
	  \- clash_type
	  \- do_tune         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*do_tune = XTRUE ;

	return X_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_RCM_DeleteEvent ( _in_  int    event_index ,
							   _out_ XBOOL *is_resolved )
/*!<
  \Description: in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
				return XSTATUS_ERROR 
  \Parameters:
      \- event_index
	  \- is_resolved	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XBOOL is_main;
	XSTATUS status;
	*is_resolved = XFALSE;

	XAPP_SCRIPTGEN_XAPP_RCM_DeleteEvent (&is_main, event_index,is_resolved);

	XAPP_PrintMILtoSTB("RCM_DeleteEvent",3);

	//by Snigdha: fix for conflict when XTV doesn't send more notification E_XRCM_NOTIFY_CONFLICT_RESOLVED if user deleted event
	User_Deleted_Item (event_index) ;

	if ( xapp_clash_type == XAPP_RCM_CLASH_TYPE_REMINDER )
	{
		XAPP_Debug (XSTATUS_ERROR, "XAPP_RCM_DeleteEvent: xapp_clash_type [XAPP_RCM_CLASH_TYPE_REMINDER]");
		XAPP_StopScriptWithError ("XAPP_RCM_DeleteEvent: xapp_clash_type [XAPP_RCM_CLASH_TYPE_REMINDER]");
		// in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
		return XSTATUS_ERROR ; 
	}

	status = XAPP_RCM_UpdateResolution( event_index ) ;

	switch( xapp_clash_type )
	{
	
	/* Do not commit here, allow the user to choose if to commit or not */
	case(XAPP_RCM_CLASH_TYPE_RECORDING):			
		break;
				
	case(XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE):									
	case(XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE):			
	case(XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE):
		
//		status = XAPP_RCM_CommitAnyway ( is_resolved ) ;		
		break;		
	}

	XAPP_UpdatePrintFlag(is_main);

	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_RCM_CommitResolution  ( _in_  XBOOL only_if_resolved ,
							         _out_ XBOOL *is_resolved )
/*!<
  \Description: 
  \Parameters:
      \- only_if_resolved
	  \- is_resolved	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
	int timeout ;
        int time_depth;

	XAPP_SCRIPTGEN_XAPP_RCM_CommitResolution (&is_main, only_if_resolved,is_resolved);

	XAPP_RCM_IsResolved ( is_resolved );

	if( (*is_resolved) )
	{
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_OK;
	}

	status = XRCM_CommitResolution ( xapp_conflict_handle, xapp_session_handle, only_if_resolved, is_resolved ) ;
	XAPP_Debug ( status, "XRCM_CommitResolution: conflict handle [%d], session handle [%d], only if resolved [%d], is resolved [%d], returned status [%d]", xapp_conflict_handle, xapp_session_handle, only_if_resolved, is_resolved ,  status) ;         

	//AG@NDS: 23/04/07 wait for E_XRCM_NOTIFY_CONFLICT_RESOLVED only in Tuner Immediate conflict
//@@TODO Please note that in the case XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE we don't get notification on time. We need investigate it!!!!!
	
//JU@NDS_RCM We decided to remove waiting for notification for XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE
//If there are craches of STB in conflict screen we'll have to find other solution 
/*if ((xapp_clash_type == XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE) ||
		(xapp_clash_type == XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE)) */
	if (xapp_clash_type == XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE)
	{
	/* by Snigdha: fix for conflict when XTV doesn't send more notification E_XRCM_NOTIFY_CONFLICT_RESOLVED
	if user deleted event. Therefor we don't wait for this notification in this case*/
	    if(!User_Deleted)  
	    {
	timeout = 10000;
    time_depth = 10;
	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_RESOLVED , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	}
		else
		{
			User_Deleted = XFALSE;
        }
	}
	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_RCM_StartQuery ( _in_  XRCM_QUERY_TYPE query_type,
							  _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS],
							  _out_  int * actual_jobs )
/*!<
  \Description:
  \Parameters:
      \- query_type 
	  \- prog_handles 
	  \- actual_jobs 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XPROGRAM_ID prog_id ;
	int			i ;
	XBOOL is_main;
	
    XAPP_SCRIPTGEN_XAPP_RCM_StartQuery ( &is_main, query_type ,prog_handles, actual_jobs ) ;
	   
	status = XAPP_RCM_OpenQuery ( query_type, XFALSE ) ;

	status = XAPP_RCM_QueryGetNextJobs () ; 
		

	//AG@NDS: E_XRCM_QUERY_TYPE_MONITORING_MONITORED query always returns the live job
	if (query_type != E_XRCM_QUERY_TYPE_MONITORING_MONITORED)
	{
		for (i = 0; i < xapp_job_set.actual_num_jobs; i++ )
		{				
			XRCM_GetCatalogItemProgId ( xapp_job_set.p_jobs[i], &prog_id ) ;
			status = XAPP_CTLG_FindById ( prog_id, &prog_handles[i] ) ; 
#ifdef XTVSER_CONFIG_PROJECT_MOR
			if(is_manual==XFALSE)
			{
			status =  XAPP_CTLG_GetPropBool ( prog_handles[i],  E_XCATALOG_PROP_MANUAL_RECORD, &is_manual ) ;//Snigdhad:For support of manual recording.
			}
#endif
		
		}
	}
	
	status = XAPP_RCM_CloseQuery () ; 

	*actual_jobs = xapp_job_set.actual_num_jobs ; 

	 XAPP_UpdatePrintFlag(is_main); 
	return status ; 
}



/*===========================================================================*/
XSTATUS XAPP_RCM_OpenQuery ( _in_ XRCM_QUERY_TYPE query_type,
							 _in_ XBOOL consider_resolution )
/*!<
  \Description: 
  \Parameters:
      \- query_type 	  
	  \- consider_resolution
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	
	status = XRCM_OpenQuery ( xapp_conflict_handle, xapp_session_handle, query_type, consider_resolution, &xapp_query_handle );
	XAPP_Debug ( status, "XRCM_OpenQuery: conflict handle [%d], session [%d],  type [%d], consider resolusion [%d], queryHandle [%d], returned status [%d]",xapp_conflict_handle, xapp_session_handle, query_type, consider_resolution, xapp_query_handle,  status);
	

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RCM_QueryGetNextJobs ( void )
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
	
	status =  XRCM_QueryGetNextJobs ( xapp_conflict_handle, xapp_session_handle, xapp_query_handle, &xapp_job_set ) ;									
	XAPP_Debug ( status, "XRCM_QueryGetNextJobs: conflict handle [%d], session [%d], queryHandle [%d], num jobs [%d], returned status [%d]",xapp_conflict_handle, xapp_session_handle, xapp_query_handle, xapp_job_set.actual_num_jobs, status ) ;
	
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_RCM_CloseQuery ( void )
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

	status = XRCM_CloseQuery ( xapp_conflict_handle, xapp_session_handle, xapp_query_handle ) ;
	XAPP_Debug ( status, "XRCM_CloseQuery: conflict handle [%d], session [%d], query handle [%d], returned status [%d]",xapp_conflict_handle, xapp_session_handle, xapp_query_handle, status ) ;
	
	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_RCM_GetClashType ( _out_ XAPP_RCM_CLASH_TYPE * clash_type )  
/*!<
  \Description:  
  \Parameters:
      \- clash_type 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*clash_type = xapp_clash_type ;
	return XSTATUS_OK ; 
}


/*===========================================================================*/
XSTATUS XAPP_RCM_ByNotification ( _in_ XRCM_CONFLICT_HANDLE	   conflict_handle )  
/*!<
  \Description: 
  \Parameters:
      \- conflict_handle	 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	XSTATUS				status ;
	XBOOL is_main;
	XRCM_CONFLICT_TYPE conflict_type ;  
	
#ifndef XAPP_PROJECT_XTV6
	XRCM_CONFLICT_INFO	info ;
#endif

    XAPP_SCRIPTGEN_XAPP_RCM_ByNotification(&is_main, conflict_handle);	
	
	XAPP_PrintMILtoSTB("RCM_ByNotification",3);


	if (conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL) // XRCM_CONFLICT_HANDLE_ILLEGAL = 0
	{
		/* JU@NDS XAPP missed conflcit notification by we cab get a handel that was kept in Handle_Notification() 
		by SetXappConflictHandle */
	    GetXappConflictHandle (&xapp_conflict_handle);
	}
	else
	{  //JU@NDS XAPP get conflcit_handle by notification
 		xapp_conflict_handle = conflict_handle ;
	}

	
#ifdef XAPP_PROJECT_XTV6
	status = XAPP_RCM_GetConflictType ( &conflict_type ) ; 
#else
       status = XAPP_RCM_GetConflictInfo ( &info ) ; 
	conflict_type =   info.conflict_type;  
#endif

	switch ( conflict_type )
	{

	/* disk imm conflict */
	case ( E_XRCM_TYPE_DISK_IMMEDIATE ):
		
		/* after that, should send a notification to let the user know he have to deal with the conflict */
		status = XAPP_RCM_DiskImmediate ( xapp_conflict_handle ) ; 
		break;

	case ( E_XRCM_TYPE_TUNER_BOOKING ):
		break;
				 
	case ( E_XRCM_TYPE_DISK_BOOKING ):
		break;

	case ( E_XRCM_TYPE_DISK_SAVE ):
		break ;

	/* tuner imm conflict */
	case ( E_XRCM_TYPE_TUNER_IMMEDIATE ):
					
		/* after that, should send a notification to let the user know he have to deal with the conflict */
		status = XAPP_RCM_OneMinuteBefore ( xapp_conflict_handle ) ;		
		break;
	}

	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}

#ifdef XAPP_PROJECT_XTV6 //To use this fucntion only if it is XTV6 project
//JU@NDS for XTV6: new function for new RCM fucntion in 037 XRCM_GetDiskConflictMode ()

/*===========================================================================*/
XSTATUS XAPP_RCM_GetDiskConflictMode ( _out_ E_XRCM_DISK_CONF_MODE *p_disk_conf_mode)  
/*!<
  \Description:  
  \Parameters:
      \- p_disk_conf_mode,
  \Returns:
      - XSTATUS_OK            Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;
	XCLIENT_ID		client_id ;

      status = XSTATUS_OK;
	  
	status = XAPP_GetClient ( &client_id ) ; 
	status = XRCM_GetDiskConflictMode (xapp_conflict_handle, client_id, p_disk_conf_mode);
	XAPP_Debug ( status, "XRCM_GetDiskConflictMode: conflict handle [%d], client id [%d], disk mode[%d], returned status [%d]",xapp_conflict_handle, client_id, *p_disk_conf_mode, status ) ;
	
	return status; 
}

#endif

#ifdef XAPP_PROJECT_XTV6 //To use this fucntion only if it is XTV6 project
//JU@NDS for XTV6: new function for new RCM fucntion in 037 XRCM_GetConflictType( ()

/*===========================================================================*/
XSTATUS XAPP_RCM_GetConflictType ( _out_ XRCM_CONFLICT_TYPE  *p_conflict_type)  
/*!<
  \Description:  
  \Parameters:
      \- p_conflict_type,
  \Returns:
      - XSTATUS_OK            Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;

      	status = XSTATUS_OK;
	  
	status = XRCM_GetConflictType (xapp_conflict_handle, p_conflict_type);
	//@@TODO implement debug print with typedef of conflict type instead of pure number
	XAPP_Debug ( status, "XRCM_GetConflictType: conflict handle [%d], conflict type[%d], returned status [%d]",xapp_conflict_handle,  *p_conflict_type, status ) ;
	return status; 
}
#endif


XSTATUS User_Deleted_Item (int event)
{

	XAPP_Debug(XSTATUS_OK,"User_Deleted_Item: User has selected event %d for deletion",event);
	User_Deleted=XTRUE;
    return XSTATUS_OK;
}
