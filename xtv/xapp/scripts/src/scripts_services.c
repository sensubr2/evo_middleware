/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   - The services are implementations of blocks of calls to the box that
     are used often in the same way.
	 They are defined in xapp_scripts.h, and called by scripts_capp.c.



  ===========================================================================
   File name: scripts_services.c    Author: eorian  Date: 13/03/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "scripts_xapp.h"
#include "xapp.h"


/*****************************************************************************\
  \Variables
\*****************************************************************************/
typedef XSTATUS (*pt2Function) (void);

pt2Function	ScriptTable[NUM_OF_SCRIPTS] =
{
	NULL, /* reserved for internal use */
#include "script_list.h"
};


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */

XPROGHANDLE prog_handle ;
XBOOL		conflict_exists ;
int			time_to_wait ;


/*****************************************************************************\
  \Functions implementations
\*****************************************************************************/



/*===========================================================================*/
/* services functions section */

/*===========================================================================*/
XSTATUS SCRIPT_BookRecordingNoClash ( _in_ XUSHORT			channel ,
					                  _in_ int				delta ,
							          _out_ XPROGHANDLE *	prog_handle )
/*!<
  \Description: Books a recording where there is no tuner booking clash in it
  \Parameters:
      \- channel
	  \- delta
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	XBOOL		conflict_exists ;
	XBOOL		is_hd = XFALSE;//not implemnted yet
	status = XAPP_CTLG_BookRecordingAtDelta ( channel, delta, prog_handle,is_hd ) ;

	/* Check that there is no booking clash */
	status = XAPP_RCM_TunerBooking ( *prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING , &conflict_exists ) ;

	if ( conflict_exists )
	{
		status = XAPP_RCM_Close () ;
	}

	status = XAPP_CTLG_FinishProcess ( *prog_handle, XTRUE ) ;

	return status ;
}

/*===========================================================================*/
XSTATUS SCRIPT_BookReminderNoClash ( _in_ XUSHORT		  channel ,
			         		         _in_ int			  delta ,
							         _out_ XPROGHANDLE * prog_handle )
/*!<
  \Description: Books a reminder where there is no tuner booking clash in it
  \Parameters:
      \- channel
	  \- delta
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	XBOOL		conflict_exists ;
	XBOOL		is_hd = XFALSE;//not implemnted yet

	status = XAPP_CTLG_BookReminderAtDelta ( channel, delta, prog_handle ) ;

	/* Check that there is no booking clash */
	status = XAPP_RCM_TunerBooking ( *prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER , &conflict_exists ) ;

	if ( conflict_exists )
	{
		status = XAPP_RCM_Close () ;
	}

	status = XAPP_CTLG_FinishProcess ( *prog_handle, XTRUE ) ;

	return status ;
}


/*===========================================================================*/
XSTATUS SCRIPT_InitTest ( _in_ int cycle, _in_ XBOOL delete_ctlg, _in_ XBOOL stop_xpush, _in_ int time_correction)
	/*!<
  \Description: Inits the test - sets T accoring to cycle,
				waits for time T, and resets the setup, live and catalog
  \Parameters:
      \- cycle
	  \- delete_ctlg
	  \- stop_xpush
	  \- time correction (in sec)
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{

	XSTATUS status ;
	int time_temp;
	MWARE_TIME current_time;
	time_t time_status;
	time_t pc_time;


	status = XAPP_PLAY_Stop () ;
	status = XAPP_LIVE_Stop () ;   //+ stop RB
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
#endif
	status = XAPP_StopRecordings ();

/*JU@NDS please note that if you are going to run scripts with XPUSH you need to implement XPUSH events in
XAPP_AUTO_CheckCatalogState ()
See open bug 32841!!!!!!
*/
// Remove stop_xpush until PUSH will be implemented correctly
//	if (stop_xpush){
//		status = XAPP_StopXpush ();
//	}


	if (delete_ctlg){
		status = XAPP_DeleteCatalog ();
		/*AG@NDS: we don't need this print anymore! it is printed from XAPP_CTLG_DeleteAll
		if (status != XSTATUS_OK){ //we didn't succeed to delete Catalog
			XAPP_Debug(status, "XAPP_DeleteCatalog () failed!!!Please note that some events were not deleted from CATALOG!!!!!!!!!");
		     // we still want to continue running of scripts!!!!!
		}*/
	}

	status = XAPP_SETUP_SetDefault () ;

	//JU@NDS time fix CQ 32839, see algorithm in the bug
	status = XAPP_SCHED_GetCurrentTime (&current_time);
	pc_time = time(&time_status);

	/*JU@NDS time fix:	correction between real time of STB and PC time, may be negative */
	correction_pc_stb_time = current_time.time - pc_time;
	XAPP_Debug (XSTATUS_OK, "Time correction %d", correction_pc_stb_time) ;


	status = XAPP_AUTO_SetTimeT ( cycle, &time_to_wait ) ;

	time_temp = cycle*SEC_PER_MINUTE - time_to_wait;


	if (time_temp < (time_correction-1)){//we can not to wait till start of new event
		//time_correction-1 - for to be sure that we will not in the state time_temp > time_correction in the end of the code
		status = XAPP_AUTO_CorrectTimeT ( cycle ) ;
		status = XAPP_AUTO_Wait (time_correction - time_temp) ;
        //JU@NDS time fix CQ 32839, see algorithm in the bug
        script_is_run = XTRUE;
		return status ;
	}

	//we need to wait till start of new event + time correction
	status = XAPP_AUTO_Wait (time_to_wait + time_correction);

	//JU@NDS time fix CQ 32839, see algorithm in the bug
	script_is_run = XTRUE;
	return status ;


}
/*===========================================================================*/
XSTATUS SCRIPT_LiveWithRB ( _in_ XUSHORT channel_key )

/*!<
  \Description: Starts live on the given channels,
                waits 10 seconds, and starts the RB
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS status ;

	status = XAPP_LIVE_Viewing ( channel_key ) ;

	XAPP_Debug ( 0, "wait 10 seconds before RB start" ) ;
	XAPP_Delay ( 10000 ) ;
	XAPP_SetDelay ( 500 ) ;

	status = XAPP_RB_Start () ;

	XAPP_SetDelay ( 0 ) ;

	return status ;
}


/*===========================================================================*/
XSTATUS SCRIPT_SetNotifyPayload (  _in_  XULONG				identifier ,
								   _in_  XULONG				reason ,
						   		   _out_ XNOTIFY_PAYLOAD *	notify_payload )

/*!<
  \Description: Sets notify_payload with the given identifier and reason
  \Parameters:
      \- identifier
	  \- reason
	  \- notify_payload
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS status ;

	notify_payload->identifier = identifier ;
	notify_payload->reason = reason ;

	status = XSTATUS_OK ;

	return status;
}

//JU@NDS - these functions were created for FOXTEL for Scripts and now aren't used

/*===========================================================================*/
XSTATUS SCRIPT_bookManualRecordingNoClash (_in_ XDURATION duration,
										   _in_ XTIME start_time,
										   _in_ XUSHORT channel,
										   _in_ XRECORD_MAN_FREQUENCY frequency)
/*!<

/*!<
  \Description: Book manual recording according to the given duration and delta

  \Parameters:
      \- duration
	  \- start_time
	  \- channel
	  \- frequency
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS					status ;
	XBOOKING_STRATEGY		strategy;
    XPROGHANDLE				prog_handle;
	XBOOL					conflict_exists ;

    status = XSTATUS_OK;

	strategy =  F_XBOOKING_STRATEGY_RECORD;

	status = XAPP_CTLG_BookManual (channel, start_time, strategy, frequency, duration, &prog_handle ) ;


	/* Check that there is no booking clash */
	status = XAPP_RCM_TunerBooking ( prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING , &conflict_exists ) ;

	if ( conflict_exists )
	{
		status = XAPP_RCM_Close () ;
	}

	status = XAPP_CTLG_FinishProcess ( prog_handle, XTRUE ) ;

	return status ;
}





/*===========================================================================*/
XSTATUS SCRIPT_GetStartTimeOfMR (_in_  XLONG delta, _out_ XTIME * start_time)


/*!<
  \Description: Get start time for manual recording according to delta (mins)

  \Parameters:

	  \- delta
	  \- start_time

  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS status ;
	MWARE_TIME				current_time ;

    status = XSTATUS_OK;

	status = XAPP_SCHED_GetCurrentTime ( &current_time ) ;

    start_time->milli = 0;
	start_time->time = current_time.time + (delta*60);


	return status ;
}

/*===========================================================================*/
XSTATUS SCRIPT_DefaultInitWithoutXappReset( _in_ int cycle )


/*!<
  \Description: Inits the script - sets T accoring to cycle,
				waits for time T, stop recordings, stop live and set default the setup
				this function doesn't delete CATALOG and doen't get STB to standby
  \Parameters:
      \- cycle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS			status ;
	int					i;
	XPROGHANDLE         prog_handle;

	status = XAPP_SetDelay (0) ;

    /* stop all recordings */

	status = XSTATUS_OK ;

	prog_handle = XPROGHANDLE_ILLEGAL ;

	for ( i = 1; i <= XAPP_NUM_TUNERS; i++ )
	{
		status = XAPP_GetRecordingProgHandle ( i, &prog_handle ) ;

		if ( prog_handle != XPROGHANDLE_ILLEGAL )
		{
			XAPP_CTLG_StopRecording ( prog_handle ) ;
		}
	}

	/* stop live */

	status = XAPP_LIVE_Stop ();
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  	status=CleanReviewBuffer();
#endif


	/* XAPP_SETUP_SetDefault */
	status = XAPP_SETUP_SetDefault () ;

	status = XAPP_AUTO_SetTimeT ( cycle, &time_to_wait ) ;

	status = XAPP_AUTO_Wait ( time_to_wait ) ;

	return status ;

}

/*===========================================================================*/
XSTATUS SCRIPT_SFRB_ALL(_out_ int* number)


/*!<
  \Description: save from RB all events

  \Parameters:
		\- number    number events that were SFRB

  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS					status ;
	XPVR_RB_INFO			rb_info;
	int						index;
	char					check_name[32] ;
	XPROGHANDLE             prog_handle;

    *number = 0;
	status = XSTATUS_OK;

	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));

	status = XAPP_RB_GetReviewBufferInfo ( &rb_info ) ;

	rb_info.num_items;

	status = XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat");

	for ( index = 0; index < rb_info.num_items; index++)
	{
		prog_handle = XPROGHANDLE_ILLEGAL ;

		status = XAPP_RB_GetItem ( index, &prog_handle , (XUCHAR*)check_name ) ;

		if ( status == XSTATUS_OK && prog_handle != XPROGHANDLE_ILLEGAL)
		{
		   status = XAPP_RB_SaveItem ( prog_handle ) ;

		   if (status == XSTATUS_OK){
				*number ++;
		   }
		}
	}

	status = XAPP_RB_CATALOG_Close () ;

	if (*number != rb_info.num_items){
       XAPP_Debug ( XAPP_ERROR, "number SFRB events really is different from number RB events") ;
	}

	return status ;
}

/*===========================================================================*/
XSTATUS SCRIPT_UnRegisterAllCrids(void)


/*!<
  \Description: unrigester all crids
                You must open XPUSH DB before!!!!!

  \Parameters:
		\- number    number events that were SFRB

  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{

#if !defined (PROJECT_WITHOUT_XPUSH)
	XSTATUS					status ;
	int						i;
    XPUSH_CRID              crid;

	status = XAPP_PUSH_SignupOpen( (XUCHAR*)"TestApp") ;

	strcpy_s (crid.buf, sizeof ( crid.buf), "10001") ;

	status = XSTATUS_OK;

	for (i=0; i<9; i++){
		status = XAPP_PUSH_UnRegisterPVOD (crid);
		if (status != XSTATUS_OK){
			XAPP_Debug (status, "%s isn't unregistered", crid.buf);
		}
		crid.buf[4]++;
	}
	return status ; 
#endif
return XSTATUS_OK;

}
/*===========================================================================*/
XSTATUS SCRIPT_RunScriptSet(int script_set, XBOOL display_report)
/*!<
  \Description: Run Script Set
  \Parameters:
		\- script_set
		\- display_report
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS status = XSTATUS_OK;

	xapp_state = PROCESSING;
	REPORT_InitReport ();

	switch (script_set) {
		case 1: //Set scripts
			Set_scripts();
			break ;
		case  2: //XTV sanity
			XTV_sanity();
			break ;
		case 3: //MDI sanity
			MDI_sanity();
			break ;
		case 4: //RB sanity
			RB_sanity();
			break ;
		case 5: //ON scripts
			ON_scripts();
			break ;
		case 6: //Stress scripts
			ON_scripts();
			break ;
		case 7: //RB regression
			RB_regression();
			break ;
		case 8: //MR basic
			MR_basic();
			break ;
		case 9: //Playback basic
			Playback_basic();
			break ;
		case 10: //NEW scripts
			New_scripts();
			break ;
		case 11:  // DEMO
			Demo_script();
			break ;
		case 12:  // XPVR_UnitTests
			XPVR_UnitTests();
			break ;
		case 13:  // Recording Tests
			RecordingTests();
			break ;
		case 14:  // Append Tests
			AppendTests();
			break ;
		case 15:  // RCM Tests
			RCM_regression();
			break ;
		case 16:  //Stress scripts
			Stress_scripts();
			break ;
		case 17:  //XTV Sanity for single tuner
			xtv_sanity_singletuner();
			break ;
		case 18:  // Rerun crashed Tests
			ReRunCrashScripts();
			break ;
		case 19: 
			ForTest();
			break ;
		case 20:
			Guardtime_Scripts();
			break;

		case 21:
			XTV_sanity_set1();
			break;
		case 22:
			XTV_sanity_set2();
			break;
		case 23:
			XTV_sanity_set3();
			break;
		case 24:
			XTV_sanity_set4();
			break;
		case 25:
			XTV_sanity_set5();
			break;
			
				
				
		default:
			XAPP_Debug (XSTATUS_ERROR, "SCRIPT_RunScriptSet: No script set [%d]", script_set);
			break;
	}

	REPORT_TermReport ();
	REPORT_DisplayReport (display_report);

	xapp_state= RUNNING;

	return status ;
}
/*===========================================================================*/
XSTATUS SCRIPT_RunScriptRequest(SCRIPT_REQUEST *script_request  ) 
/*!<
  \Description:
  \Parameters:
		\- 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status = XSTATUS_OK;
	int i,j=0;

	xapp_state = PROCESSING;
	REPORT_InitReport ();

	while (script_request[j].script_id>0)
	{
		if (script_request[j].script_id<NUM_OF_SCRIPTS)
		{
			strcpy_s (curr_running_set, sizeof (curr_running_set), script_request[j].test_set);//to notify which script set is running now
			if (j>0 && strcmp(script_request[j].test_set ,script_request[j-1].test_set)!=0)
			{
				REPORT_TermTestSet();
			}
			for (i=0; i<script_request[j].run_num; i++)
			{
				if ((*ScriptTable[script_request[j].script_id]) != NULL)
				{
					status = (*ScriptTable[script_request[j].script_id])();
				}
				else
					XAPP_Debug (XSTATUS_ERROR, "SCRIPT_RunScriptRequest: ScriptID [%d] doesn't exist!!!", script_request[j].script_id);
			}
		}
		else
			XAPP_Debug (XSTATUS_ERROR, "SCRIPT_RunScriptRequest: ScriptID [%d] doesn't exist!!!", script_request[j].script_id);
		j++;
	}

	REPORT_TermReport ();

	xapp_state= RUNNING;

	return XSTATUS_OK;
}



