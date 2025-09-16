XSTATUS script141 ( void ) {
	char script_name[100] = "141";
	/* DESCRIPTION: */
	/* Append chop&save from viewing. Chop and Save. by Shmulik.

	New name: Append event from viewing.

    Not from TD

	Setup: RB OFF

	Test Procedure:
	- Tune into viewed channel
	- book for recording the current event from banner
	- stop it from live viewing
	- wait another minute and resume it (it still the same event)

	Expected
	Recording should be part rec. with append point
	*/

	/* SCENARIO:*/
	/* T0+565sec--EGT=[0]msec */
	/* T0+565sec--RBS=[0]msec */
	/* T0+565sec--SGT=[0]msec */
	/* T0+543sec--Start Live Viewing on channel[0] */
	/* T0+561sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+695sec--Stop recording of event[0] */
	/* T0+751sec--Resume recording of event[0] */
	/* T0+1229sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1283sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_RESTARTED, duration 538702 (0H:8M:58S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0} ;
	
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1412;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:23M:32S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 504 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+565sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+565sec--RBS=[0]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+565sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (542); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (543); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+543sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (561); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+561sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (695); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+695sec--Stop recording of event[0] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (751); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+751sec--Resume recording of event[0] */\">");
 	status |= XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (756); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1229); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1229sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1283); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1283sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1300); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1315); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_RESTARTED, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script142 ( void ) {
	char script_name[100] = "142";

/*!!!!!!!!!!!!!!!!
JU@NDS this script has a problem. Sometimes RCM conflict stops other recording (event A instead of ecent B)
Under investigation.
!!!!!!!!!!!!!!!!!*/	
	
	/* DESCRIPTION: */
	/* Booking clash. SFRB. by Shmulik.
	
	Check the SFRB operation on a program when there is a user clash.
	Setup
	RB = 30 minutes.
	Start GT & End GT = 2 minutes.
	Test Procedure
	Channel 1 (5)           |-----Event A-----|-----------------|-----------------|
	Channel 2 (10)          |----------Event B---------|--------------------------|
	Channel 3 (5)           |-----Event C-----|-----------------|-----------------|

	
	Description
	1.      Schedule one recording of Event A from channel 1.
	2.      Tune to channel 2 two minutes before the beginning of Event B.
	3.      After two minutes from the beginning of Event B Switch to time-shifted mode 
	4.      Save Event B 
	5.      Using the S&S banner go to channel 3 and press R to record Event C.
	6.		A user clash screen appears. (Event C clashes with A & B)
	7.		Choose to stop the recording of Event B.
	
	Expected
	1.      Event A was fully recorded and appears in planner.
	2.      Event B & C were partially recorded and appears in planner.
	
 	*/


	/* SCENARIO:*/
	/* T0+186sec--Start Live Viewing on channel[2] */
	/* T0+207sec--Start Review Buffer recording */
	/* T0+237sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */
	/* T0+498sec--Start Live Viewing on channel[0] */
	/* T0+512sec--Start Review Buffer recording */
	/* T0+756sec--Start Live Pause */
	/* T0+817sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+845sec--Save From Reviev Buffer rb_event[1],as event[1] */
	/* T0+895sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+909sec--Conflict resolution: Cancel event[1].*/ 
	/* T0+916sec--Start Live Viewing on channel[1] */
	/* T0+934sec--Book for recording event[2] at start_time=T0+[10]min on channel[1] */
	/* T0+948sec--Start Review Buffer recording */
	/* T0+1459sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1489sec--Set speed of playback to [30000] */
	/* T0+1526sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1538sec--Set speed of playback to [30000] */
	/* T0+1578sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1615sec--Set speed of playback to [30000] */
	/* T0+1655sec--Start Live Viewing on channel[1] */
	/* T0+1720sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 540061 (0H:9M:0S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 397168 (0H:6M:37S) */
	/*event[2]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 374522 (0H:6M:14S) */

	/* SCRIPT : */

}

XSTATUS script143 ( void ) {
	char script_name[100] = "143";
	/* DESCRIPTION: */
	/* BTB events. Chop and save. Shmulik.
	
	New name: BTB 2 events Chop and save
	
	Setup:
	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of 2 or more BTB events |-----S---|--S----|--|---playback time shifted wait till chop & save of both and playback it from PP.

	Step name: Live + RB with time shifted
	Description
	Call XPVR_StartLive
	Call XPVR_RB_StartReview_Buffer
	Call XPVR_SetSpeed with speed 0
	wait
	Call XPVR_SetSpeed with speed 1000

	Expected:
	Live Viewing in time shifted mode
 
	Step name:  SFRB
	Description
	After there are 2 events in the RB, SFRB the current and previous events:
	Call XCATALOG_AddItemFromRB for both items

	Expected:
	The two events are marked for SFRB (in the catalog: property E_XCATALOG_PROP_SAVE_FROM_RB = XTRUE for both events)
	Recording LED on

	Step name:  Stop RB + Live, Start Playback
	Description
	wait until chop and save position
	Call XPVR_RB_StopReviewBuffer
	Call XPVR_StopLive
	From the catalog, Start Playback of the two events (call XPVR_StartPlay)

	Expected
	The two events are saved in the catalog properly, marked as SFRB
	Playback of both events succeed

	*/


	/* SCENARIO:*/
	/* T0+510sec--RBS=[300000]msec */
	/* T0+497sec--Start Live Viewing on channel[1] */
	/* T0+514sec--Start Review Buffer recording */
	/* T0+533sec--Start Live Pause */
	/* T0+610sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+1142sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+1144sec--Save From Reviev Buffer rb_event[1],as event[1] */
	/* T0+1753sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1821sec--Set speed of playback to [30000] */
	/* T0+1841sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1865sec--Set speed of playback to [12000] */
	/* T0+1911sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 130413 (0 hours 2 min 10 sec )) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 419846 (0 hours 6 min 59 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2064;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:34M:24S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 470 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+510sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (496); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (497); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+497sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (514); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+514sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (518); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (533); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+533sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (610); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+610sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1132); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (1132); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (1132); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1133); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1133); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (1142); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1142sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1144); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1144sec--Save From Reviev Buffer rb_event[1],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (1753); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1753sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1821); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1821sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1824); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1841); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1841sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1865); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1865sec--Set speed of playback to [12000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1898); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1910); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1911); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1911sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1932); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script144 ( void ) {
	char script_name[100] = "144";
	/* DESCRIPTION: */
	/* BTB events. SFRB. Shmulik.

	New name: BTB 2 events-SFRB

	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of 2 or more BTB events |-----S---|--S----|--|---playback time shifted wait till chop & save of both and playback it from PP.
        
	Scenario:
	- Start live with RB
	- Press Puase and after a few minutes start play RB in Time shifted mode
	- ?????????????????????
		*/


	/* SCENARIO:*/
	/* T0+385sec--EGT=[0]msec */
	/* T0+385sec--RBS=[300000]msec */
	/* T0+385sec--SGT=[0]msec */
	/* T0+465sec--Start Live Viewing on channel[1] */
	/* T0+484sec--Start Review Buffer recording */
	/* T0+679sec--Start Live Pause */
	/* T0+774sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+807sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+1165sec--Save From Reviev Buffer rb_event[4],as event[1] */
	/* T0+1720sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1744sec--Set speed of playback to [30000] */
	/* T0+1768sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1786sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298659 (0 hours 4 min 58 sec )) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 303898 (0 hours 5 min 3 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2065;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:34M:25S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 385 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+385sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+385sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+385sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (464); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (465); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+465sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (484); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+484sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (488); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (679); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+679sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (774); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+774sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (795); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (795); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (795); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (796); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (796); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (807); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+807sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1157); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (1157); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (1157); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1158); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1158); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[4], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1158); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (1165); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1165sec--Save From Reviev Buffer rb_event[4],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[4]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[4]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (1720); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1720sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1744); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1744sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1754); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1768); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1768sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1786); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1786sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1796); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1848); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script145 ( void ) {
	char script_name[100] = "145";
	/* DESCRIPTION: */
	/* Channel change while GT. Chop and Save. Shmulik.

	New name: Chop and Save with GT while Channel change

Chop & save while play of one single event with SGT 

Set SGT = 7 and EGT = 0

Step name: Start Live + RB + time shifted mode + SFRB
Description
- Start live and RB at SGT of event
- Time-shifted 
- at SGT of event Call XCATALOG_AddItemFromRB for that event
 
Step name: Stop Live and Start Live again
Description
Stop RB + Live
Start Live + RB

Expected
The SFRB event is still recording in the catalog

Step name: Turn to Time shifted mode
Description
Call XPVR_RB_StartPlayReviewBuffer
Call XPVR_SetSpeed with speed = 1000
wait until after the event ended and stop live
Playback of saved event from the catalog

Expected
Event saved properly in the catalog - (contains also the SGT)

	*/


	/* SCENARIO:*/
	/* T0+864sec--EGT=[0]msec */
	/* T0+864sec--SGT=[420000]msec */
	/* T0+521sec--Start Live Viewing on channel[1] */
	/* T0+530sec--Start Review Buffer recording */
	/* T0+541sec--Start Live Pause */
	/* T0+610sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+649sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */
	/* T0+889sec--Start Live Viewing on channel[2] */
	/* T0+906sec--Start Review Buffer recording */
	/* T0+1186sec--Start Live Viewing on channel[1] */
	/* T0+1202sec--Start Review Buffer recording */
	/* T0+1209sec--Start Live Pause */
	/* T0+1275sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+1664sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1696sec--Set speed of playback to [30000] */
	/* T0+1733sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 720132 (0H:12M:0S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1882;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:31M:22S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 468 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+864sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=420000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+864sec--SGT=[420000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (520); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (521); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+521sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (530); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+530sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (535); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (541); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+541sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (610); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+610sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (649); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+649sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (888); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (889); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+889sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 


	XAPP_AUTO_WaitUntil (906); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+906sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (910); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1184); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1186); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1186sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1202); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1202sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1209); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1209sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (1275); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1275sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1664); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1664sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1696); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1696sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1720); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1731); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1733); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1733sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1749); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script146 ( void ) {
	char script_name[100] = "146";
	/* DESCRIPTION: */
	/* Chop and save previous and current. Shmulik.

	New name: Chop and save previous and current

	Setup - Set the RB to 30 minutes no guard time.
    Events every 5 minutes

	|---Event A---|---Event B---|---Event C---|
	1. Tune to channel, two minutes before the beginning of Event A. 
	2. Two minutes after Event B ends, press REW to the beginning of RB
	3. Press R to save Event A into the planner.
	4. Press FF and Press R to save Event B into the planner.

	Expected:
	Event A & B saved into the planner.

	*/

	/* SCENARIO:*/
	/* T0+572sec--EGT=[0]msec */
	/* T0+572sec--SGT=[0]msec */
	/* T0+598sec--Start Live Viewing on channel[2] */
	/* T0+607sec--Start Review Buffer recording */
	/* T0+1647sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+1666sec--Set speed [-12000] to playback of Reviev Buffer */
	/* T0+1675sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+1695sec--Save From Reviev Buffer rb_event[2],as event[0] */
	/* T0+1712sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+1730sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+1741sec--Save From Reviev Buffer rb_event[1],as event[1] */
	/* T0+1846sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1886sec--Set speed of playback to [30000] */
	/* T0+1942sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1964sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299980 (0H:4M:59S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 301908 (0H:5M:1S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2037;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:33M:57S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 551 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+572sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+572sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (597); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (598); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+598sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (607); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+607sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (612); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1647); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1647sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1666); 
	speed=-12000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1666sec--Set speed [-12000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1675); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1675sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1687); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (1687); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (1687); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1687); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1688); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1688); 
	index=3;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1688); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (1695); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1695sec--Save From Reviev Buffer rb_event[2],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[2]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[2]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1712); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1712sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1730); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1730sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1735); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (1735); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (1736); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[4], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1736); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[5], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1736); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[6], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1736); 
	index=3;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[7], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (1737); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (1741); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1741sec--Save From Reviev Buffer rb_event[1],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (1846); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1846sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1886); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1886sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1896); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1942); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1942sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1964); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1964sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1974); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1985); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script147 ( void ) {
	char script_name[100] = "147";
	/* DESCRIPTION: */
	/* Chop&save and channel change,BG recording. Chop and Save. Shmulik.

	New name: Chop&save and ch change BG recording

	- Start live with RB on a channel 1
	- pause, SFRB current event A
	- book another current event B from channel 2
	- start live with RB on channel 2
	- cancel event B
	- Start live with RB on a channel 1

             */

	/* SCENARIO:*/
	/* T0+229sec--EGT=[0]msec */
	/* T0+229sec--SGT=[0]msec */
	/* T0+280sec--Start Live Viewing on channel[1] */
	/* T0+292sec--Start Review Buffer recording */
	/* T0+710sec--Start Live Pause */
	/* T0+729sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+784sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */
	/* T0+808sec--Start Live Viewing on channel[0] */
	/* T0+818sec--Start Review Buffer recording */
	/* T0+871sec--Stop recording of event[1] */
	/* T0+916sec--Start Live Viewing on channel[1] */
	/* T0+941sec--Start Review Buffer recording */
	/* T0+1392sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1434sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 597313 (0H:9M:57S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_REQUESTED, duration 75901 (0H:1M:15S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1845;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:30M:45S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 1, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 229 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+229sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+229sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (279); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (280); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+280sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (292); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+292sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (296); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (710); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+710sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (721); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (721); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (721); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (722); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (722); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (729); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+729sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (784); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+784sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (793); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (806); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (808); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+808sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 


	XAPP_AUTO_WaitUntil (818); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+818sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (871); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+871sec--Stop recording of event[1] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[1]); 

	XAPP_AUTO_WaitUntil (915); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (916); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+916sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (941); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+941sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1392); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1392sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1434); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1434sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1453); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1472); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_REQUESTED, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script148 ( void ) {
	char script_name[100] = "148";
	/* DESCRIPTION: */
	/* End GT Chop and save.  Shmulik.

	New name: Chop and save with End GT

	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of one single event with EGT |-----S---|--|--- playback time shifted wait till chop & save and playback it from PP.

	Set EGT = 3 and SGT = 0

	Step name:  Live + RB + time shifted mode + SFRB
	Description
	Call XPVR_StartLive
	Call XPVR_RB_StartReviewBuffer 
	Call XPVR_RB_StartPlayReviewBuffer with speed = 0
	Call XPVR_SetSpeed with speed = 1000
	Call XCATALOG_AddItemFromRB for the current event

	Wait until cut position
	Playback the SFRB event from the catalog
	*/


	/* SCENARIO:*/
	/* T0+1467sec--EGT=[180000]msec */
	/* T0+1467sec--RBS=[300000]msec */
	/* T0+1467sec--SGT=[0]msec */
	/* T0+184sec--Start Live Viewing on channel[1] */
	/* T0+216sec--Start Review Buffer recording */
	/* T0+225sec--Start Live Pause */
	/* T0+279sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+472sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+1068sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1123sec--Set speed of playback to [12000] */
	/* T0+1175sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 479601 (0H:7M:59S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1681;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:28M:1S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 115 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=180000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1467sec--EGT=[180000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1467sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1467sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (183); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (184); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+184sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (216); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+216sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (220); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (225); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+225sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (279); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+279sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (465); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (466); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (466); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (466); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (467); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (472); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+472sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1068); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1068sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1123); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1123sec--Set speed of playback to [12000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1159); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1173); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1175); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1175sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1195); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script149 ( void ) {
	char script_name[100] = "149";
	/* DESCRIPTION: */
	/* MR and trick mode. SFRB. Shmulik.

	New name: MR and trick mode

	Tune into viewed channel where manual recording is about to start, press rewind, 

        */

	/* SCENARIO:*/
	/* T0+222sec--Start Live Viewing on channel[0] */
	/* T0+237sec--Start Review Buffer recording */
	/* T0+357sec--Book Manual recording event[0] at start_time=T0+[599]sec on channel[1] */ 
	/* T0+634sec--Start Live Viewing on channel[1] */
	/* T0+660sec--Start Review Buffer recording */
	/* T0+701sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+725sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+733sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+751sec--Start Live Pause */
	/* T0+773sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+846sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+900sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+1050sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+1131sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+1379sec--Start Live Viewing on channel[1] */
	/* T0+1399sec--Start Review Buffer recording */
	/* T0+1434sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1457sec--Pause Playback */
	/* T0+1467sec--Set speed of playback to [1000] */
	/* T0+1478sec--Set speed of playback to [12000] */
	/* T0+1492sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 599139 (0 hours 9 min 59 sec )) */

	/* SCRIPT : */
	XULONG  manual_delta ; 
	XDURATION  duration ; 
	XBOOL  do_commit ; 
	XLONG  speed ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1928;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:32M:8S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 189 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (221); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (222); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+222sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (237); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+237sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (241); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (357); 
	manual_delta = 599;   //manual_delta is in seconds 
	duration = 600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+357sec--Book Manual recording event[0] at start_time=T0+[599]sec on channel[1] */ \">");
 	status |=  XAPP_CTLG_BookManualAtDelta (channel_set.channels[1], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[0]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (632); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (634); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+634sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (660); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+660sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (664); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (701); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+701sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (720); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	XAPP_AUTO_WaitUntil (725); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+725sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (725); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	XAPP_AUTO_WaitUntil (733); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+733sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (751); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+751sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (773); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+773sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (846); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+846sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (890); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	XAPP_AUTO_WaitUntil (900); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+900sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1050); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1050sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1121); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	XAPP_AUTO_WaitUntil (1131); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1131sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1378); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1379); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1379sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1399); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1399sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1403); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1434); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1434sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1457); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1457sec--Pause Playback */\">");
 	status |=  XAPP_PLAY_Pause  (); 

	XAPP_AUTO_WaitUntil (1467); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1467sec--Set speed of playback to [1000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1478); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1478sec--Set speed of playback to [12000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1492); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1492sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1506); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1516); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script150 ( void ) {
	char script_name[100] = "150";
		/* DESCRIPTION: */
	/* Multi continuous chop and save with GT. Test 155. Shmulik.
 	
	New name: Multi continuous chop&save with GT
 	
	Check several continuous SFRB operations on the same channel (back2back) + adding the guard times (overlapping GT).

	Setup
	RB = 30 minutes.
	Start GT & End GT = one minute.

	Channel 1 (5 minutes each event)

	|---Event A---|---Event B---|---Event C---|---Event D---|---Event E---|

	1. Tune to channel two minutes before the beginning of Event A. 
	2. After the end of event E, switch to time-shifted mode of the review buffer. 
	3. Press Rewind to the beginning of the RB. Using the Search and Scan banner switch between the different events in the RB - total of 5 events appears in RB (Event A to Event E).
	4. For each event (Event A to Event E) - press R to save the event.
	5. Play all events back

	Expected Results
	
	2. One minute added to the beginning of Event A. 
	3. One minute added to the end of Event E.
	4. Verify that the saved event recorded properly on disk.

	*/


	/* SCENARIO:*/
	/* T0+2404sec--EGT=[60000]msec */
	/* T0+2404sec--SGT=[60000]msec */
	/* T0+463sec--Start Live Viewing on channel[1] */
	/* T0+471sec--Start Review Buffer recording */
	/* T0+2177sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+2209sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+2239sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+2242sec--Save From Reviev Buffer rb_event[2],as event[1] */
	/* T0+2245sec--Save From Reviev Buffer rb_event[3],as event[2] */
	/* T0+2248sec--Save From Reviev Buffer rb_event[4],as event[3] */
	/* T0+2251sec--Save From Reviev Buffer rb_event[5],as event[4] */
	/* T0+2347sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2381sec--Set speed of playback to [30000] */
	/* T0+2407sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2423sec--Set speed of playback to [30000] */
	/* T0+2442sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2458sec--Set speed of playback to [30000] */
	/* T0+2514sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+2524sec--Set speed of playback to [30000] */
	/* T0+2543sec--Start Playback of event[4], at speed [1000], from [0]msec */
	/* T0+2554sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 364544 (0H:6M:4S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299000 (0H:4M:59S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298949 (0H:4M:58S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 297065 (0H:4M:57S) */
	/*event[4]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 362425 (0H:6M:2S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2773;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:13S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 418 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=60000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2404sec--EGT=[60000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=60000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2404sec--SGT=[60000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (462); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (463); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+463sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (471); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+471sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (475); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2177); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2177sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2209); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2209sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2226); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (2226); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (2226); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2227); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2227); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2227); 
	index=3;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2227); 
	index=4;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[4], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2228); 
	index=5;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[5], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2228); 
	index=6;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[6], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2228); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (2239); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2239sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2242); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2242sec--Save From Reviev Buffer rb_event[2],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[2]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[2]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (2245); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2245sec--Save From Reviev Buffer rb_event[3],as event[2] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[3]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[3]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (2248); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2248sec--Save From Reviev Buffer rb_event[4],as event[3] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[4]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[4]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (2251); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2251sec--Save From Reviev Buffer rb_event[5],as event[4] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[5]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[5]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[4], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[4], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[4], do_commit); 

	XAPP_AUTO_WaitUntil (2347); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2347sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2381); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2381sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2394); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2407); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2407sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2423); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2423sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2434); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2442); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2442sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2458); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2458sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2468); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2514); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2514sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2524); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2524sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2534); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2543); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[4] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2543sec--Start Playback of event[4], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2554); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2554sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2567); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2585); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[4], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 4, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script151 ( void ) {
	char script_name[100] = "151";
	/* DESCRIPTION: */
	/* Multi continuous chop save without GT. Check the SFRB operation. Shmulik.  
 
	New name: Multi continuous chop&save without GT
 
Check several continuous SFRB operations on the same channel (back2back) without adding the guard times (GT is OFF).

Setup
RB = 30 minutes.
Start GT& "Add to End of Recording" options to0 minutes.

Channel 1 (5 minutes each event)

|---Event A---|---Event B---|---Event C---|---Event D---|---Event E---|

1. Tune to channel two minutes before the beginning of Event A. 
2. After the end of Event E, switch to time-shifted mode of the review buffer. 
3. Press Rewind to the beginning of the RB. 
4. Using the Search and Scan banner switch between the different events in the RB - total of 6 events appears in RB (including the end of the event before Event A).
5. For each event (Event A to Event E) - press R to save the event.

Expected Results

1. Verify that all five Events (Event A to Event E) appear in planner as recorded files and can be view without guard times.
2. Verify that the saved event recorded properly on disk.
 	*/

	/* SCENARIO:*/
	/* T0+2125sec--EGT=[0]msec */
	/* T0+2125sec--SGT=[0]msec */
	/* T0+567sec--Start Live Viewing on channel[1] */
	/* T0+575sec--Start Review Buffer recording */
	/* T0+2138sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+2163sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+2225sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+2228sec--Save From Reviev Buffer rb_event[2],as event[1] */
	/* T0+2231sec--Save From Reviev Buffer rb_event[3],as event[2] */
	/* T0+2233sec--Save From Reviev Buffer rb_event[4],as event[3] */
	/* T0+2237sec--Save From Reviev Buffer rb_event[5],as event[4] */
	/* T0+2282sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2315sec--Set speed of playback to [30000] */
	/* T0+2336sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2354sec--Set speed of playback to [30000] */
	/* T0+2373sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2386sec--Set speed of playback to [30000] */
	/* T0+2404sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+2421sec--Set speed of playback to [30000] */
	/* T0+2441sec--Start Playback of event[4], at speed [1000], from [0]msec */
	/* T0+2460sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 295871 (0H:4M:55S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298733 (0H:4M:58S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 301796 (0H:5M:1S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 302479 (0H:5M:2S) */
	/*event[4]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 296716 (0H:4M:56S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2586;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:43M:6S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 505 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2125sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2125sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (565); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (567); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+567sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (575); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+575sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (579); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2138); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2138sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2163); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2163sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2209); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (2209); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (2209); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2210); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2210); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2210); 
	index=3;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2210); 
	index=4;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[4], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2211); 
	index=5;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[5], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2211); 
	index=6;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[6], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2211); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (2225); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2225sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2228); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2228sec--Save From Reviev Buffer rb_event[2],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[2]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[2]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (2231); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2231sec--Save From Reviev Buffer rb_event[3],as event[2] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[3]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[3]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (2233); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2233sec--Save From Reviev Buffer rb_event[4],as event[3] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[4]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[4]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (2237); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2237sec--Save From Reviev Buffer rb_event[5],as event[4] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[5]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[5]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[4], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[4], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[4], do_commit); 

	XAPP_AUTO_WaitUntil (2282); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2282sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2315); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2315sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2325); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2336); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2336sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2354); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2354sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2364); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2373); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2373sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2386); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2386sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2396); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2404); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2404sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2421); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2421sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2431); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2441); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[4] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2441sec--Start Playback of event[4], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2460); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2460sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2470); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2486); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[4], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 4, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script152 ( void ) {
	char script_name[100] = "152";
	/* DESCRIPTION: */
	/* Multi non continuous chop and save with GT. Shmulik.
	
	New name: Multi non continuous chop&save with GT
	
	Check several not continuous SFRB operations on the same channel (back2back) + adding the guard times.

	Setup
	RB = 30 minutes.
	Start GT & End GT = one minute.

	Channel 1 (5 minutes each event)

	|---Event A---|---Event B---|---Event C---|---Event D---|---Event E---|

	1. Tune to channel two minutes before the beginning of Event A. 
	2. After the end of Event E, switch to time-shifted mode of the review buffer. 
	3. Press Rewind to the beginning of the RB. Using the Search and Scan banner switch between the different events in the RB - total of 5 events appears in RB (Event A to Event E).
	4. Press R to save first, third and fifth event (Event A, Event C, Event E).

	Expected
	Expected Results

	1. Verify that the first, third and fifth events (Event A, Event C, Event E) appear in planner as recorded files with the guard times and can be view. 
	2. Verify that the second and fourth event (Event B & Event D) were not saved and doesn't appear in planner.

	*/


	/* SCENARIO:*/
	/* T0+2655sec--EGT=[60000]msec */
	/* T0+2655sec--SGT=[60000]msec */
	/* T0+529sec--Start Live Viewing on channel[1] */
	/* T0+540sec--Start Review Buffer recording */
	/* T0+2168sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+2207sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+2226sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+2229sec--Save From Reviev Buffer rb_event[3],as event[1] */
	/* T0+2232sec--Save From Reviev Buffer rb_event[5],as event[2] */
	/* T0+2411sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2455sec--Set speed of playback to [30000] */
	/* T0+2483sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2510sec--Set speed of playback to [30000] */
	/* T0+2560sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2608sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 413308 (0H:6M:53S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 419383 (0H:6M:59S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 420408 (0H:7M:0S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2814;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:54S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 482 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=60000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2655sec--EGT=[60000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=60000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2655sec--SGT=[60000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (528); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (529); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+529sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (540); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+540sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (544); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2168); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2168sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2207); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2207sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2214); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (2214); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (2214); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2215); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2215); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2215); 
	index=3;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2215); 
	index=4;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[4], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2216); 
	index=5;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[5], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2216); 
	index=6;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[6], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2216); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (2226); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2226sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2229); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2229sec--Save From Reviev Buffer rb_event[3],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[3]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[3]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (2232); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2232sec--Save From Reviev Buffer rb_event[5],as event[2] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[5]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[5]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (2411); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2411sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2455); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2455sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2469); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2483); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2483sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2510); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2510sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2524); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2560); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2560sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2608); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2608sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2621); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2692); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script153 ( void ) {
	char script_name[100] = "153";
	/* DESCRIPTION: */
	/* Multi parallel channels recording. Chop and Save. Shmulik

	New name: Multi parallel channels recording

	Setup: RB = 30 minutes. 
	Start GT  = 2 minutes
	End GT  = 2 minutes
	channels with event duration 5 minutes

	Ch 103 |---Event A-|-------------|---Event C-|-------------|--Event E---|
	Ch 104 |-----------|---Event B---|-----------|---Event D---|------------|

	1. Through grid, five minutes before the beginning of Event A & book Events A & B & C & D & E.
	2. Stay in PP.

	Expected:
	All events appear as RECORDED. Start GT & End GT added to Events all events.

	*/

	/* SCENARIO:*/
	/* T0+53sec--Start Live Viewing on channel[1] */
	/* T0+64sec--Start Review Buffer recording */
	/* T0+88sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+103sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */
	/* T0+119sec--Book for recording event[2] at start_time=T0+[25]min on channel[1] */
	/* T0+175sec--Book for recording event[3] at start_time=T0+[10]min on channel[2] */
	/* T0+207sec--Book for recording event[4] at start_time=T0+[20]min on channel[2] */
	/* T0+1774sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1805sec--Set speed of playback to [30000] */
	/* T0+1858sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+1870sec--Set speed of playback to [30000] */
	/* T0+1921sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1936sec--Set speed of playback to [30000] */
	/* T0+2021sec--Start Playback of event[4], at speed [1000], from [0]msec */
	/* T0+2041sec--Set speed of playback to [30000] */
	/* T0+2084sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2141sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 542913 (0H:9M:2S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 541350 (0H:9M:1S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 545438 (0H:9M:5S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 540024 (0H:9M:0S) */
	/*event[4]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 539248 (0H:8M:59S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2762;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:2S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 19 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (52); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (53); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+53sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (64); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+64sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (69); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (88); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+88sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (103); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+103sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (119); 
	is_hd  = XFALSE;   
	delta = 25;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+119sec--Book for recording event[2] at start_time=T0+[25]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (175); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+175sec--Book for recording event[3] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (207); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+207sec--Book for recording event[4] at start_time=T0+[20]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[4], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[4], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[4], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[4], do_commit); 

	XAPP_AUTO_WaitUntil (482); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1022); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1082); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1621); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1774); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1774sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1805); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1805sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1823); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1858); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1858sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1870); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1870sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1889); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1921); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1921); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1921sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1936); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1936sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1954); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2021); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[4] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2021sec--Start Playback of event[4], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2041); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2041sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2059); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2084); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2084sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2141); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2141sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2158); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2175); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[4], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 4, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script154( void ) {
	char script_name[100] = "154";
	/* DESCRIPTION: */
	/* Play before event starts Chop and save. Shmulik.

	New name: Play before event starts and Chop&save

	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of one single event with start playback time shifted before the saved event starts
	-------|-----S---|--|--- playback time shifted wait till chop & save and playback it from PP.

	Step name:  Start Live + RB+ Time shited mode
	Description
	Call XPVR_StartLive
	Call XPVR_RB_StartReviewBuffer
	Call XPVR_RB_StartPlayReviewBuffer with speed = 0
	wait
	Call XPVR_SetSpeed with speed = 1000
 
	Step name: Book future event to be SFRB
	Description
	Call XCATALOG_AddItem for the next event of the viewed channel

	Step name: Stop RB + Live , Playback
	Description
	Wait until cut position
	Stop RB
	Stop Live
	Playback of saved event from the catalog

	Expected
	Saved event properly in tha catalog
	Playback succeed

	*/


	/* SCENARIO:*/
	/* T0+164sec--Start Live Viewing on channel[1] */
	/* T0+185sec--Start Review Buffer recording */
	/* T0+195sec--Start Live Pause */
	/* T0+277sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+311sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1172sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1230sec--Set speed of playback to [30000] */
	/* T0+1263sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 541096 (0H:9M:1S) */

	/* SCRIPT : */
	XLONG  speed ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1728;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:28M:48S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 150 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (163); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (164); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+164sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (185); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+185sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (189); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (195); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+195sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (277); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+277sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (311); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+311sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1172); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1172sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1230); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1230sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1247); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1262); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1263); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1263sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1276); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script155 ( void ) {
	char script_name[100] = "155";
	/* DESCRIPTION: */
	/* Play time shift at End GT. Chop and Save. Test 152. Shmulik.
	
	New name: Play time shift at End GT Chop&Save
	
	Set EGT=7
   	- tune to channel wait RB starts toggle on recording
	- channel change and back to that channel when the event end NOT include EGT 
	- playback time shifted.
 
	Step name: Start Live + RB + SFRB
	Description
	Call XPVR_StartLive
	Call XPVR_RB_StartReviewBuffer
	Call XCATALOG_AddItemFromRB for the current event
 
	Step name: Stop RB + Live
	Description
	Call XPVR_RB_StopReviewBuffer
	Call XPVR_StopLive

	Step name: Start Live + RB
	Description
	Wait until event end time, and start live during EGT

	Step name: turn to time shifted mode
	Description
	Call XPVR_RB_StartPlayReviewBuffer with speed = 0
	Call XPVR_SetSpeed with speed = 1000

	Step name: Playback event from the Catalog

	*/

	/* SCENARIO:*/
	/* T0+257sec--EGT=[420000]msec */
	/* T0+257sec--SGT=[0]msec */
	/* T0+310sec--Start Live Viewing on channel[1] */
	/* T0+320sec--Start Review Buffer recording */
	/* T0+383sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+639sec--Start Live Viewing on channel[2] */
	/* T0+654sec--Start Review Buffer recording */
	/* T0+796sec--Start Live Viewing on channel[1] */
	/* T0+811sec--Start Review Buffer recording */
	/* T0+841sec--Start Live Pause */
	/* T0+908sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+1204sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1248sec--Set speed of playback to [30000] */
	/* T0+1278sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 693587 (0H:11M:33S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XLONG  speed ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1636;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:27M:16S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 257 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=420000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+257sec--EGT=[420000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+257sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (309); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (310); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+310sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (320); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+320sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (325); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (378); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (378); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (378); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (378); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (383); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+383sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (637); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (639); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+639sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (654); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+654sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (658); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (795); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (796); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+796sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (811); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+811sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (841); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+841sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (908); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+908sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1204); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1204sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1248); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1248sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1271); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1277); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1278); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1278sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1292); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script156 ( void ) {
	char script_name[100] = "156";
	/* DESCRIPTION: */
	/* Play with recording clash. Chop and save. Shmulik.

	New name: Play with recording clash Chop&save

	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Repeat 1 to 3 with additional background recording 
	Chop & save while play of one single event when two other recordings are about to start.
	|-----S---|--|---
        	     |-----R------
                     |-----R------

	Step name: Live + RB in time shifted mode
	Description
	XPVR_StartLive
	XPVR_RB_StartReviewBuffer
	XPVR_RB_StartPlayReviewBuffer with speed = 0
	Wait
	XPVR_SetSpeed with spped = 1000

	Step name: Mark current event to be SFRB

	Step name: Book 2 future recordings
	Description
	Book 2 future recordings on 2 different channles, with start time equal to RB cut position
	Step name: Playback of recorded events 
	Description
	Wait until the 2 recordings finished
	Playback the SFRB event and the 2 recordings
             */

	/* SCENARIO:*/
	/* T0+628sec--EGT=[0]msec */
	/* T0+628sec--SGT=[0]msec */
	/* T0+632sec--Start Live Viewing on channel[0] */
	/* T0+640sec--Start Review Buffer recording */
	/* T0+673sec--Start Live Pause */
	/* T0+742sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+772sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+930sec--Book for recording event[1] at start_time=T0+[25]min on channel[1] */
	/* T0+984sec--Book for recording event[2] at start_time=T0+[25]min on channel[2] */
	/* T0+1440sec--Conflict opened by notification.*/ 
	/* T0+1456sec--Conflict resolution: Cancel live on channel[0].*/ 
	/* T0+1629sec--Start Live Viewing on channel[2] */
	/* T0+1967sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2007sec--Set speed of playback to [30000] */
	/* T0+2078sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2125sec--Set speed of playback to [30000] */
	/* T0+2143sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2176sec--Set speed of playback to [30000] */
	/* T0+2192sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 553959 (0H:9M:13S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 297181 (0H:4M:57S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 294553 (0H:4M:54S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XBOOL  is_hd ; 
	int  delta ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2231;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:37M:11S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 582 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+628sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+628sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (631); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (632); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+632sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (640); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+640sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (645); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (673); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+673sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (742); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+742sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (768); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (768); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (769); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (769); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (772); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+772sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (930); 
	is_hd  = XFALSE;   
	delta = 25;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+930sec--Book for recording event[1] at start_time=T0+[25]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (984); 
	is_hd  = XFALSE;   
	delta = 25;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+984sec--Book for recording event[2] at start_time=T0+[25]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (1440); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1440sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (1456); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1456sec--Conflict resolution: Cancel live on channel[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (1456); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (1502); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1502); 
	status |=  XAPP_RB_StopReviewBuffer (); 

	XAPP_AUTO_WaitUntil (1502); 
	status |=  XAPP_PVR_StopLiveOnDestination (); 

	XAPP_AUTO_WaitUntil (1504); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1506); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1566); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1627); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1629); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1629sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (1801); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1802); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1967); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1967sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2007); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2007sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2025); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2078); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2078sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2125); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2125sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2134); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2143); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2143sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2176); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2176sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2185); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2191); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2192); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2192sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2210); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script157 ( void ) {
	char script_name[100] = "157";
	/* DESCRIPTION: */
	/* RB stopps, recording at EGT. LP.  Shmulik.

	New name: LP with RB off - recording at EGT

	Setup: RB OFF, SGT = EGT= 3
	
	Step name: Start Live + RB with play speed 0
	Description
	Call XPVR_StartLive
	Call XPVR_RB_StartReviewBuffer
	call XPVR_RB_StartPlayReviewBuffer with speed 0

	Step name: End of RB file
	Description
	Wait after end of next event

	Step name: Perform playback of RB , till end of RB file, and Catch up to live

	At Catch Up To Live there will be warning RB ended already (known issue)

	*/

	/* SCENARIO:*/
	/* T0+667sec--EGT=[180000]msec */
	/* T0+667sec--RBS=[0]msec */
	/* T0+667sec--SGT=[180000]msec */
	/* T0+416sec--Start Live Viewing on channel[1] */
	/* T0+433sec--Start Live Pause */
	/* T0+983sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+1163sec--Set speed [2000] to playback of Reviev Buffer */
	/* T0+1201sec--Set speed [12000] to playback of Reviev Buffer */
	/* T0+1235sec--Catch up to live */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1541;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:41S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 361 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=180000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+667sec--EGT=[180000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+667sec--RBS=[0]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	duration=180000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+667sec--SGT=[180000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (415); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (416); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+416sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (433); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+433sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (437); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (905); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (983); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+983sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1163); 
	speed=2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1163sec--Set speed [2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1201); 
	speed=12000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1201sec--Set speed [12000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1219); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	XAPP_AUTO_WaitUntil (1235); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1235sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1302); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script158 ( void ) {
	char script_name[100] = "158";
	/* DESCRIPTION: */
	/* Save after RB stopped recording. by Shmulik.

	New name: Save after RB stopped recording

	RB OFF, SGT=EGT=2

	Scenario: 
	- live without to start RB (RB OFF)
	- press LP (RB start)
	- wait till event end time 
	- mark event as SFRB and catch up to live
	- play saved event back from the catalog
             */

	/* SCENARIO:*/
	/* T0+1236sec--RBS=[0]msec */
	/* T0+615sec--Start Live Viewing on channel[2] */
	/* T0+670sec--Start Live Pause */
	/* T0+730sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+1066sec--Start Live Viewing on channel[2] */
	/* T0+1183sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1249sec--Set speed of playback to [12000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 342987 (0 hours 5 min 42 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1303;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:43S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 580 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1236sec--RBS=[0]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (613); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (615); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+615sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (670); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+670sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (674); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (724); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (724); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (724); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (724); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (730); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+730sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1064); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1066); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1066sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (1183); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1183sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1249); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1249sec--Set speed of playback to [12000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1272); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1282); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script159 ( void ) {
	char script_name[100] = "159";

	//from TD: SFRB 

	/* DESCRIPTION: */
	/* Save after RBF0 stopped. SFRB. Shmulik.

	New name: SFRB-Save after RBF0 stopped

	Scenario:
	1. Tune into viewed channel 10 mins before current event ends
	2. Pause and wait till pause file closed
	3. Skip to end of pause file and mark it for save - XAPP: only FF can be done

       */

	/* SCENARIO:*/
	/* T0+1824sec--EGT=[300000]msec */
	/* T0+1824sec--RBS=[0]msec */
	/* T0+1824sec--SGT=[300000]msec */
	/* T0+572sec--Start Live Viewing on channel[0] */
	/* T0+700sec--Start Live Pause */
	/* T0+2490sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+2505sec--Set speed [30000] to playback of Reviev Buffer */
	/* T0+2559sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+2561sec--Save From Reviev Buffer rb_event[1],as event[1] */
	/* T0+2608sec--Start Live Viewing on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 492928 (0 hours 8 min 12 sec )) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 611679 (0 hours 10 min 11 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2775;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:15S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 496 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1824sec--EGT=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1824sec--RBS=[0]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1824sec--SGT=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (571); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (572); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+572sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (700); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+700sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (704); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1811); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2490); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2490sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2505); 
	speed=30000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2505sec--Set speed [30000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2542); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	XAPP_AUTO_WaitUntil (2546); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (2546); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (2547); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2547); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (2547); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (2559); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2559sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2561); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2561sec--Save From Reviev Buffer rb_event[1],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (2607); 

status |= XAPP_RB_CatchUpToLive();
XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2608sec--XAPP_RB_CatchUpToLive */\">");

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2670); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script160 ( void ) {
	char script_name[100] = "160";
	
	/* DESCRIPTION: */
	/* Save next event. LP Test 140. Shmulik.

	New name: LP-Save next and current event

	This test checks Chop&Save of next and current event after thay are in RB file.
	while play speed = 0.
	
	Setup: RB OFF, SGT=EGT=2
	
	Step name: Start Live + RB with play speed 0
	Description:
	Load the Service List and choose a service
	Call XPVR_StartLive
	Call XPVR_RB_StartReviewBuffer
	call XPVR_RB_StartPlayReviewBuffer with speed 0
	wait

	Step name: Mark save next event
	Description:
	Call XCATALOG_AddItemFromRB with the program handle of the next event
	wait until event end time (end time+EGT)

	Step name:  Mark Save paused event
	Description:
	Call XCATALOG_AddItemFromRB with the program handle of the paused event

	Step name: Stop RB and Live (SFRB)

	Expected:
	Stopped live and recording 
	Chop and save performed correctly: In the catalog, there is no current recording
	The events to be saved are saved

             */

	/* SCENARIO:*/
	/* T0+126sec--RBS=[0]msec */
	/* T0+172sec--Start Live Viewing on channel[1] */
	/* T0+195sec--Start Live Pause */
	/* T0+565sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+583sec--Save From Reviev Buffer rb_event[0],as event[1] */
	/* T0+722sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 421394 (0 hours 7 min 1 sec )) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 98336 (0 hours 1 min 38 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1256;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:20M:56S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 126 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+126sec--RBS=[0]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (170); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (172); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+172sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (195); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+195sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (199); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (557); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (557); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (557); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (557); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (558); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (565); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+565sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (577); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (578); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (578); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (578); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (578); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (583); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+583sec--Save From Reviev Buffer rb_event[0],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (721); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (722); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+722sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (781); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script161 ( void ) {
	char script_name[100] = "161";
	/* DESCRIPTION: */
	/* Save Part of event. Chop and save. Shmulik.

	New name: Save Part of event Chop&save

	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of one single event that toggled off before the end of event.
	|-----S---|--|--- playback time shifted wait till chop & save and playback it from PP.


	Step name:Start Live + RB + time shifted mode

	Step name: SFRB and toggle off
	Description
	Mark current event to be SFRB:
	Call XCATALOG_AddItem_FromRB
	wait
	Call XCATALOG_StopRecording for the SFRB recording

	Step name:  Stop RB + Live, Playback event
	Description
	Wait till cut position.
	Playback of the SFRB event from the catalog

	Expected
	Event should be saved in the catalog as Part Rec
	Playback should succeed

	*/

	/* SCENARIO:*/
	/* T0+1703sec--RBS=[300000]msec */
	/* T0+608sec--Start Live Viewing on channel[0] */
	/* T0+616sec--Start Review Buffer recording */
	/* T0+670sec--Start Live Pause */
	/* T0+759sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+780sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+959sec--Stop recording of event[0] */
	/* T0+1672sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1787sec--Set speed of playback to [12000] */
	/* T0+1861sec--Start Live Viewing on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_REQUESTED, duration 337308 (0H:5M:37S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1952;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:32M:32S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 527 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1703sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (607); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (608); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+608sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (616); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+616sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (620); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (670); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+670sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (759); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+759sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (775); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (776); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (776); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (776); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (780); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+780sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (959); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+959sec--Stop recording of event[0] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (1672); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1672sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1787); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1787sec--Set speed of playback to [12000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1806); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1860); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1861); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1861sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1878); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_REQUESTED, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script162 ( void ) {
	char script_name[100] = "162";
	/* DESCRIPTION: */
	/* Save while other events only chopped. Chop and save. Shmulik.
	
	New name: Chop&save-Save while other events only chopped
	
	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of one single event when there are events to be chopped without saved after the saved event
	|-----S---|-----|-----|------|-----|--|---

	Step name: Start Live+ RB, and mark event for SFRB
	Description
	Call XPVR_StartLive
	Call XPVR_RB_StartReviewBuffer
	Call XCATALOG_AddItemFromRB for event in the catalog

	Step name: Stop RB + Live
	Description
	Wait until the RB cut position 
	The RB should contain the SFRB event and a few other events
	Call XPVR_StopLive
	Call XPVR_RB_StopReviewBuffer

	Expected
	RB recording stopped
	Live Stopped
	Event marked for save should be saved in the catalog

	Step name: Playback of SFRB event
	
	*/

	/* SCENARIO:*/
	/* T0+254sec--RBS=[900000]msec */
	/* T0+230sec--Start Live Viewing on channel[1] */
	/* T0+243sec--Start Review Buffer recording */
	/* T0+516sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+1751sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1839sec--Set speed of playback to [12000] */
	/* T0+1878sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 466679 (0 hours 7 min 46 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2306;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:38M:26S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 186 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=900000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+254sec--RBS=[900000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (229); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (230); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+230sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (243); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+243sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (247); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (505); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (505); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (505); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (505); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (506); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (516); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+516sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1751); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1751sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1839); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1839sec--Set speed of playback to [12000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1871); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1877); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1878); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1878sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1892); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script163 ( void ) {
	char script_name[100] = "163";
	/* DESCRIPTION: */
	/* Single event. Chop and save. Shmulik.
	
	New name: Single event Chop&save
	
	IMPORTANT NOTE - | When playback position reach that point chop & save or chop happens.

	Chop & save while play of one single event 
	|-----S---|--|--- playback time shifted wait till chop & save and playback it from PP.

	Step name: Start Live + RB

	Step name: Move to time shifted mode
	Description
	call XPVR_RB_StartPlayReviewBuffer with speed 0
	wait 
	Call XPVR_SetSpeed with speed 1000

	Step name: SFRB
	Description
	Call XCATALOG_AddItemFromRB with the program handle of the current event
	wait until chop point of RB (play position at event end time+EGT+RB size)

	Step name: Stop RB and Live 

	Expected:
	Stopped live and recording 
	Chop and save performed correctly: In the catalog, there is no current recording
	The event to be saved is saved

	Step name: Playback of SFRB event

	*/

	/* SCENARIO:*/
	/* T0+299sec--RBS=[300000]msec */
	/* T0+360sec--Start Live Viewing on channel[1] */
	/* T0+376sec--Start Review Buffer recording */
	/* T0+665sec--Start Live Pause */
	/* T0+733sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+749sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+1484sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1552sec--Set speed of playback to [30000] */
	/* T0+1581sec--Catch up to live */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 534747 (0 hours 8 min 54 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1945;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:32M:25S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 299 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+299sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (359); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (360); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+360sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (376); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+376sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (381); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (665); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+665sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (733); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+733sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (742); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (742); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (743); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (743); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (743); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (749); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+749sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1484); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1484sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1552); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1552sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1568); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1581); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1581sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1643); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script164 ( void ) {
	char script_name[100] = "164";
	/* DESCRIPTION: */
	/* Start&stop RB sometimes. LP. Shmulik

	New name: Start&stop RB sometimes-LP

	Setup: RB OFF, SGT=EGT=2

	Step name: Start Live + RB with play speed 0
	wait

	Step name: Stop RB and Live
	
	Expected
	Stopped live and recording 
	In the catalog, there is no current recording

	Step name: Stop&Start RB again
	Description
	Repeate step 1 and 2 again some times

	Expected
	all Expected results of step 1 and 2 are OK

        */

	/* SCENARIO:*/
	/* T0+1112sec--RBS=[0]msec */
	/* T0+461sec--Start Live Viewing on channel[0] */
	/* T0+484sec--Start Live Pause */
	/* T0+541sec--Catch up to live */
	/* T0+575sec--Start Live Pause */
	/* T0+595sec--Catch up to live */
	/* T0+622sec--Start Live Pause */
	/* T0+642sec--Catch up to live */
	/* T0+665sec--Start Live Pause */
	/* T0+685sec--Catch up to live */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */

	/* SCRIPT : */
	XDURATION  duration ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 906;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:15M:6S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 409 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1112sec--RBS=[0]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (459); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (461); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+461sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (484); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+484sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (488); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (541); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+541sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (575); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+575sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (579); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (595); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+595sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (622); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+622sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (626); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (642); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+642sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (665); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+665sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (669); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (685); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+685sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 


	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (715); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script165 ( void ) {
	char script_name[100] = "165";
	/* DESCRIPTION: */
	/* Stop recording during GT. Chop and Save. Shmulik.

	New name: Stop recording during GT and event-Chop&Save

	Setup: RB = 30 minutes.
	Start GT  = 2 minutes
	End GT  = 5 minutes
	Channel 6  |---Event A---|
	Channel 10 |---Event B---|

	1. Tune to channel 6, five minutes before the beginning of Event A. 
	2. Book Events A & B (from live). 
	3. After the GT started - stop & start the recording of Event A several times (during the event). 
	Make sure the last time is to resume the recording.

	Expected: 
	Both events are RECORDED + Start & End GT.

	*/

	/* SCENARIO:*/
	/* T0+2632sec--EGT=[0]msec */
	/* T0+2632sec--SGT=[600000]msec */
	/* T0+528sec--Start Live Viewing on channel[2] */
	/* T0+538sec--Start Review Buffer recording */
	/* T0+581sec--Book for recording event[0] at start_time=T0+[20]min on channel[2] */
	/* T0+614sec--Book for recording event[1] at start_time=T0+[20]min on channel[1] */
	/* T0+884sec--Stop recording of event[0] */
	/* T0+940sec--Resume recording of event[0] */
	/* T0+979sec--Stop recording of event[0] */
	/* T0+1045sec--Resume recording of event[0] */
	/* T0+1305sec--Stop recording of event[0] */
	/* T0+1314sec--Resume recording of event[0] */
	/* T0+1731sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1762sec--Set speed of playback to [30000] */
	/* T0+1804sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1827sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_ERR_REASON_REQUESTED, duration 903309 (0H:15M:3S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 877699 (0H:14M:37S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2003;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:33M:23S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 470 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2632sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2632sec--SGT=[600000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (527); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (528); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+528sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (538); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+538sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (543); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (581); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+581sec--Book for recording event[0] at start_time=T0+[20]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (614); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+614sec--Book for recording event[1] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (623); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (884); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+884sec--Stop recording of event[0] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (940); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+940sec--Resume recording of event[0] */\">");
 	status |=  XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (979); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+979sec--Stop recording of event[0] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (1045); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1045sec--Resume recording of event[0] */\">");
 	status |=  XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1305); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1305sec--Stop recording of event[0] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (1314); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1314sec--Resume recording of event[0] */\">");
 	status |=  XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1501); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1731); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1731sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 



	XAPP_AUTO_WaitUntil (1762); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1762sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1792); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1804); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1804sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1827); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1827sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1856); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1870); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_REQUESTED, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script166 ( void ) {
	char script_name[100] = "166";
	
	/* DESCRIPTION: */
	/* Within zapping time. SFRB. Shmulik.

	New name: Within zapping time-SFRB

	Check the SFRB operation on a program before the zapping time passed (the first 10 seconds after tuning to a channel).

	Setup
	RB = 30 minutes.
	SGT=EGT= 0 minutes.

	Test Procedure
	1.      Tune to channel, two minutes after the beginning of Event A. 
	2.      Switch to time-shifted mode immediately (before the zapping time will pass)
	3.      Press R to save Event A into the planner.

	Expected Results
	1.      It is possible to save Event A to planner.
	2.      Verify that the saved event recorded properly on disk.

             */


	/* SCENARIO:*/
	/* T0+386sec--EGT=[0]msec */
	/* T0+386sec--SGT=[0]msec */
	/* T0+466sec--Start Live Viewing on channel[1] */
	/* T0+488sec--Start Review Buffer recording */
	/* T0+746sec--Start Live Viewing on channel[0] */
	/* T0+764sec--Start Live Pause */
	/* T0+825sec--Save From Reviev Buffer rb_event[0],as event[0] */
	/* T0+935sec--Catch up to live */
	/* T0+1398sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1464sec--Set speed of playback to [6000] */
	/* T0+1509sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 429340 (0 hours 7 min 9 sec )) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1784;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:29M:44S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 386 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+386sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+386sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (465); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (466); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+466sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (488); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+488sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (492); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (745); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (746); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+746sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 


	XAPP_AUTO_WaitUntil (764); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+764sec--Start Live Pause */\">");
 	status |=  XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (768); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (817); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (818); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (818); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (818); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (825); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+825sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (935); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+935sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (1398); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1398sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1464); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1464sec--Set speed of playback to [6000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1509); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1509sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1512); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1569); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script167 ( void ) {
	char script_name[100] = "167";
	/* DESCRIPTION: */
	/* Start recording at start RB. Chop and save. Shmulik.

	New name: Start recording at start RB

	- Tune into viewed channel 
	- When RB is about to start, book for recording the current event from banner and then go to PP and playback it 

	Expected
	Seems OK the PB is started well.

	*/


	/* SCENARIO:*/
	/* T0+876sec--EGT=[0]msec */
	/* T0+876sec--SGT=[0]msec */
	/* T0+110sec--Start Live Viewing on channel[0] */
	/* T0+124sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */
	/* T0+133sec--Start Review Buffer recording */
	/* T0+156sec--Start Playback of event[0], at speed [1000], from [0]msec */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 468255 (0H:7M:48S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1297;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:37S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 64 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+876sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+876sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (109); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (110); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+110sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (124); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+124sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (132); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (133); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+133sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (156); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+156sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (627); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (759); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script168 ( void ) {
	char script_name[100] = "168";
	//JU@NDS was as problematic 120 script, created by Anat
	/* DESCRIPTION: */
	/* 3.2.1.1a Channel change - Case 1 step3 RCM on 2SR. 
	created by Anat

	New name: Ch change soon before 2SR end

	Setup:
	SGT=EGT=0 min.
	
	Live is on Ch X.
	Events A and B are current events already booked. 
	Time               T
	Ch X|-----Ev A-----|
	Ch Y|-----Ev B-----|
	Ch Z------------------------------

	1- Less than 1 minute before events A and B end(T-1), perform a Channel Change to ch Z
	2- Wait after time T, and press Select (= delete one of the recordings that finished already)            

*/
	/* SCENARIO:*/
	/* T0+575sec--EGT=[0]msec */
	/* T0+575sec--SGT=[0]msec */
	/* T0+603sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+614sec--Start Live Viewing on channel[1] */
	/* T0+620sec--Start Review Buffer recording */
	/* T0+629sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+852sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+922sec--Conflict resolution: Cancel event[1].*/ 
	/* T0+924sec--Start Live Viewing on channel[0] */
	/* T0+956sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 288000 (0H:4M:48S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 267741 (0H:4M:27S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1010;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:16M:50S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.6 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 575 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+575sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+575sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (603); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+603sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (612); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (612); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (614); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+614sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (620); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+620sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (629); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+629sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (642); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (851); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+852sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (920); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (922); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+922sec--Conflict resolution: Cancel event[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (924); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (924); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+924sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 


	XAPP_AUTO_WaitUntil (956); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+956sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (965); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (983); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script169 ( void ) {
	char script_name[100] = "169";
	
	/* DESCRIPTION: */
	/* 3.2.1.2a Rec clash  - Case 1 RCM on 2SR Created by Shmulik

	New name: Conflict-Ch change from live not rec to 2SR ch

	Step1
	Setup
	Ev B is  current event and is being recording 
	The STB tuned to Ch X  

	Ch X|-----Ev A-----|
	Ch Y|-----Ev B-----|
	Ch Z|-----Ev C------|

Try to rec Ev C
Clash is displayed ,press back up 

 */


	/* SCENARIO:*/
	/* T0+583sec--Start Live Viewing on channel[0] */
	/* T0+614sec--Start Review Buffer recording */
	/* T0+642sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+740sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+746sec--Conflict opened by notification.*/ 
	/* T0+764sec--Conflict resolution: Cancel live on channel[0].*/ 
	/* T0+765sec--Stop Live Viewing */
	/* T0+848sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 371037 (0 hours 6 min 11 sec )) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 249424 (0 hours 4 min 9 sec )) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1092;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:18M:12S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: None by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 560 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (582); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (583); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+583sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (614); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+614sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (618); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (642); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+642sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (649); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (740); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+740sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (746); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+746sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (764); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+764sec--Conflict resolution: Cancel live on channel[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (764); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (765); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (765); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+765sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (770); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (847); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (848); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+848sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (1021); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1022); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1051); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script170 ( void ) {
	char script_name[100] = "170";
	
	/* DESCRIPTION: */
	/* 3.2.2.1a Viewing clash - Case 1 Scenario 1, by Shumlik

	New name: Viewing clash with 2SR - Live canceled

	Setup
	Ev A & Ev B are future events already booked for recording.
	The STB is on Ch X

	Time           T
	Ch X------live--------------
	Ch Y-----------|----Ev A---|
	Ch Z-----------|----Ev B---|
	A>B

	1- Wait until 1 min before time T for a recording Clash.
	Perform the three options:

	Expested
	A clash arises.

	2- At Recording Clash, press Back Up 

	 */


	/* SCENARIO:*/
	/* T0+344sec--Start Live Viewing on channel[1] */
	/* T0+353sec--Start Review Buffer recording */
	/* T0+386sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+406sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+539sec--Conflict opened by notification.*/ 
	/* T0+570sec--Conflict resolution: Cancel live on channel[1].*/ 
	/* T0+600sec--Stop Live Viewing */
	/* T0+637sec--Start Live Viewing on channel[2] */
	/* T0+654sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 838883 (0 hours 13 min 58 sec )) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 412064 (0 hours 6 min 52 sec )) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1660;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:27M:40S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: None by: XAPP 2.0.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 322 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (343); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (344); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+344sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (353); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+353sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (357); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (386); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+386sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (406); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+406sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (481); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (539); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+539sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (570); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+570sec--Conflict resolution: Cancel live on channel[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (570); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (600); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (600); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+600sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (601); 

	// Manually removed
	//SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	//XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (607); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (637); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+637sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (653); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (654); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+654sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (1020); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1320); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1381); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script171 ( void ) {
	char script_name[100] = "171";
	
	/* DESCRIPTION: */
	/* RB Takeover current recording. Chop and Save. Shmulik.

	New name: RB Takeover current recording

	- Tune into viewed channel
	- Book for recording the current event at different channel from banner [XAPP - without to change current live]
	- Wait minute or two, tune to the recording channel and press immediately rewind

	*/

	/* SCENARIO:*/
	/* T0+168sec--Start Live Viewing on channel[1] */
	/* T0+193sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */
	/* T0+334sec--Start Live Viewing on channel[0] */
	/* T0+342sec--Start Review Buffer recording */
	/* T0+346sec--Set speed [-6000] to playback of Reviev Buffer */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDING, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 178001 (0H:2M:58S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XLONG  speed ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 837;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:13M:57S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 142 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (167); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (168); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+168sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (193); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+193sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (333); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (334); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+334sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (342); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+342sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (346); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+346sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (370); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (378); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDING, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script172 ( void ) {
	char script_name[100] = "172";
	
	/* DESCRIPTION: */
	/* Takeover recording and wait auto chop and save. Shmulik.

	New name: Takeover recording and wait auto chop&save

	- Tune into viewed channel
	- Book current recording on different channel [XAPP - without change the current live]
	- Wait 2-3 minutes and tune to the recording channel
	- Wait till chop & save by the PSC trigger (EOE+EGT+30 mins)
	- Go to the PP and playback the recorded event [XAPP - start playback of event]
	- Jumps to live.  

	*/

	/* SCENARIO:*/
	/* T0+343sec--RBS=[300000]msec */
	/* T0+152sec--Start Live Viewing on channel[1] */
	/* T0+158sec--Start Review Buffer recording */
	/* T0+193sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */
	/* T0+330sec--Start Live Viewing on channel[0] */
	/* T0+348sec--Start Review Buffer recording */
	/* T0+1064sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1188sec--Set speed of playback to [30000] */
	/* T0+1227sec--Start Live Viewing on channel[0] */
	/* T0+1247sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 516502 (0H:8M:36S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1753;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:29M:13S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 106 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+343sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (151); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (152); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+152sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (158); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+158sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (163); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (193); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+193sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (329); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (330); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+330sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (348); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+348sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1064); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1064sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1188); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1188sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1226); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1227); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1227sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1247); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1247sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1251); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1258); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script173 ( void ) {
	char script_name[100] = "173";
	/* DESCRIPTION: */
	/* Playback of chop and save events. Shmulik.
    
	New name: Playback of chop&save events
    
	Playback event that were chop&save.

	*/

	/* SCENARIO:*/
	/* T0+1482sec--RBS=[300000]msec */
	/* T0+378sec--Start Live Viewing on channel[0] */
	/* T0+388sec--Start Review Buffer recording */
	/* T0+406sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */
	/* T0+1190sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1222sec--Set speed of playback to [30000] */
	/* T0+1257sec--Start Live Viewing on channel[0] */
	/* T0+1270sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 323966 (0H:5M:23S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1555;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:55S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 329 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1482sec--RBS=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (377); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (378); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+378sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (388); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+388sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (393); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (406); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+406sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1190); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1190sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1222); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1222sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1233); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1256); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1257); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1257sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1270); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1270sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1275); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1282); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script174 ( void ) {
	char script_name[100] = "174";
	
	/* DESCRIPTION: */
	/* Chop&save and split. Shmulik.

	New name: Chop&save and split

	Setup: RB = 10 mins.  

	Scenario:
	1. Tune to a channel with short events (10 mins). 
	2. After current event ends, rewind and book it for saving. 
	3. Press Pause and wait for split.
	4. Go to second file of RB and book current event for saving. 
	5. Perform cut&save and play events back
	
	Expected:
	Both events are recorded in a normal manner.

	*/


	/* SCENARIO:*/
	/* T0+3797sec--RBS=[600000]msec */
	/* T0+78sec--Start Live Viewing on channel[1] */
	/* T0+86sec--Start Review Buffer recording */
	/* T0+608sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+649sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+683sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+3231sec--Catch up to live */
	/* T0+3270sec--Save From Reviev Buffer rb_event[4],as event[1] */
	/* T0+3482sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+3502sec--Set speed of playback to [30000] */
	/* T0+3533sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+3546sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 544776 (0H:9M:4S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 467426 (0H:7M:47S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 4168;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 1H:9M:28S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 34 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3797sec--RBS=[600000]msec */\">");
 	status |=  XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (77); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (78); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+78sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (86); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+86sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (90); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (608); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+608sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (649); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+649sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (667); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (667); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (668); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (668); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (668); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (668); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (683); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+683sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2526); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2526); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2528); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (3231); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3231sec--Catch up to live */\">");
 	status |=  XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (3259); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (3259); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (3260); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[3], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (3260); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[4], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (3260); 
	index=2;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[5], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (3260); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (3270); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3270sec--Save From Reviev Buffer rb_event[4],as event[1] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[4]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[4]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (3482); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3482sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (3502); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3502sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (3520); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (3533); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3533sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (3546); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+3546sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (3562); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (3599); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script175 ( void ) {
	char script_name[100] = "175";
	
	/* DESCRIPTION: */
	/* 3.1.1.1a Sanity Live. Tuner immediately. Shmulik.

	New name: Sanity Live Tuner immediately Step2

	Setup: EGT=SGT=0, RB 30
	Step2
	* The box tuned to Ch X.
	Ch X|------Ev A-----|
	Ch Y|------Ev B-----|

	1- Perform Channel Change to ch Y and again to channel X.
	2- Do it again when Ev A is recording
	3- do it again when Ev A & Ev B are recording
	4- Playback of events

	Expected
	Channel change succeeds.

	*/

	/* SCENARIO:*/
	/* T0+754sec--EGT=[0]msec */
	/* T0+754sec--SGT=[0]msec */
	/* T0+581sec--Start Live Viewing on channel[1] */
	/* T0+589sec--Start Review Buffer recording */
	/* T0+624sec--Start Live Viewing on channel[0] */
	/* T0+645sec--Start Review Buffer recording */
	/* T0+695sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+716sec--Start Live Viewing on channel[1] */
	/* T0+731sec--Start Review Buffer recording */
	/* T0+771sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */
	/* T0+788sec--Start Live Viewing on channel[0] */
	/* T0+804sec--Start Review Buffer recording */
	/* T0+840sec--Start Live Viewing on channel[1] */
	/* T0+928sec--Start Review Buffer recording */
	/* T0+1353sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1375sec--Set speed of playback to [30000] */
	/* T0+1400sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1410sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 496081 (0H:8M:16S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 421505 (0H:7M:1S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1528;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:28S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 1, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 525 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+754sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+754sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (580); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (581); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+581sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (589); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+589sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (593); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (622); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (624); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+624sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (645); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+645sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (648); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (695); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+695sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (704); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (715); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (716); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+716sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 


	XAPP_AUTO_WaitUntil (731); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+731sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (771); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+771sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (780); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (787); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (788); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+788sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 


	XAPP_AUTO_WaitUntil (804); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+804sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (839); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (840); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+840sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (928); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+928sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1353); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1353sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1375); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1375sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1392); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1400); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1400sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1410); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1410sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1424); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1451); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script176 ( void ) {
	char script_name[100] = "176";
	
	/* DESCRIPTION: */
	/* 3.1.1.1a Sanity Live. Tuner immediately. Shmulik.

	New name: Sanity Live Tuner immediately Step3

	Step 3
	*The box tuned to Ch X, 
	Try to go to planner and return to Ch X [XAPP - stop live and start again]

	Ch X|------Ev A-----|
	Ch Y|------Ev B-----|

	*do it again when Ev A & Ev B are recording
	*/

	/* SCENARIO:*/
	/* T0+1418sec--EGT=[0]msec */
	/* T0+1418sec--SGT=[0]msec */
	/* T0+553sec--Start Live Viewing on channel[0] */
	/* T0+565sec--Start Review Buffer recording */
	/* T0+606sec--Stop Live Viewing */
	/* T0+641sec--Start Live Viewing on channel[0] */
	/* T0+652sec--Start Review Buffer recording */
	/* T0+679sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+718sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+803sec--Stop Live Viewing */
	/* T0+847sec--Start Live Viewing on channel[0] */
	/* T0+863sec--Start Review Buffer recording */
	/* T0+1354sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1387sec--Set speed of playback to [30000] */
	/* T0+1410sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1421sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 541278 (0H:9M:1S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 473533 (0H:7M:53S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1558;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:58S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 1, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 490 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1418sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1418sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (552); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (553); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+553sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (565); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+565sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (569); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (606); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+606sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (640); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (641); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+641sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (652); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+652sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (656); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (679); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+679sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (718); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+718sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (727); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (803); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+803sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (846); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (847); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+847sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (863); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+863sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1354); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1354sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1387); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1387sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1402); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1410); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1410sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1421); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1421sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1439); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1446); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script177 ( void ) {
	char script_name[100] = "177";
	
	/* DESCRIPTION: */
	/* 3.1.1.1a Sanity Live. Tuner immediately. Shmulik.

	New name: Sanity Live. Tuner immediately Step5

	Step 5
	* The box tuned to Ch X, current Ev A is recording and future Ev B is booked for recording.
	GT= 0 
	Time                        T
	Ch X|------Ev A-----|
	Ch Y----------------|------Ev B-----|
	Ch Z-------------------------------------------------

	1- Less than 1 min before time T, perform a Channel Change to Ch Z.
	2- Playback of events

	*/


	/* SCENARIO:*/
	/* T0+1146sec--EGT=[0]msec */
	/* T0+1146sec--SGT=[0]msec */
	/* T0+241sec--Start Live Viewing on channel[1] */
	/* T0+257sec--Start Review Buffer recording */
	/* T0+282sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+349sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+561sec--Start Live Viewing on channel[2] */
	/* T0+572sec--Start Review Buffer recording */
	/* T0+1096sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1115sec--Set speed of playback to [30000] */
	/* T0+1144sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1159sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 304573 (0H:5M:4S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 305389 (0H:5M:5S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1587;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:27S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 188 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1146sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1146sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (240); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (241); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+241sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (257); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+257sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (261); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (282); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+282sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (349); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+349sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (559); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (561); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+561sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 


	XAPP_AUTO_WaitUntil (572); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+572sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (577); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1096); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1096sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1115); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1115sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1125); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1144); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1144sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1159); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1159sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1169); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1173); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script178 ( void ) {
	char script_name[100] = "178";

	/* DESCRIPTION: */
	/* 3.1.1.1a Sanity Live. Tuner immediately. Shmulik.

	New name: Sanity Live. Tuner immediately Step6

	Step 6
	* The box tuned to Ch X and Ev A & Ev B are recording
	GT>0
	Ch X|------Ev A-----|-- GT-----
	Ch Y|------Ev B------------------|
	Ch W|----------------------------------|

	1- Perform a Channel Change during the EGT of Event A to channel W.
	2- Playback of events
	*/

	/* SCENARIO:*/
	/* T0+502sec--EGT=[300000]msec */
	/* T0+395sec--Start Live Viewing on channel[1] */
	/* T0+405sec--Start Review Buffer recording */
	/* T0+424sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+469sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */
	/* T0+1010sec--Start Live Viewing on channel[2] */
	/* T0+1042sec--Start Review Buffer recording */
	/* T0+1735sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1756sec--Set speed of playback to [30000] */
	/* T0+1790sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1810sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 538545 (0H:8M:58S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 1018190 (0H:16M:58S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2131;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:35M:31S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 341 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+502sec--EGT=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (394); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (395); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+395sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (405); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+405sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (409); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (424); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+424sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (469); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+469sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (483); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1009); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1010); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1010sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (1017); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1042); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1042sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1045); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1502); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1735); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1735sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1756); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1756sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1774); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1790); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1790sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1810); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1810sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1844); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1870); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script179 ( void ) {
	char script_name[100] = "179";
	
	/* DESCRIPTION: */
	/* 3.1.1.1a Sanity Live. Tuner immediately. Shmulik.

	New name: Sanity Live. Tuner immediately Step7

	Step 7
	* The box tuned to Ch X,  and Ev A & Ev B are currently recording.
	GT>0
	Ch X---------SGT----|------Ev A-----|-
	Ch Y|------Ev B------------------|
	Ch W|----------------------------------|

	1- During SGT of event A, perform a channel change to ch W
	2- Conflict open: cancel live [XAPP - press back]

	*/

	/* SCENARIO:*/
	/* T0+1393sec--EGT=[0]msec */
	/* T0+1393sec--SGT=[300000]msec */
	/* T0+561sec--Start Live Viewing on channel[1] */
	/* T0+569sec--Start Review Buffer recording */
	/* T0+601sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+633sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */
	/* T0+758sec--Start Live Viewing on channel[2] */
	/* T0+777sec--Start Review Buffer recording */
	/* T0+840sec--Conflict opened by notification.*/ 
	/* T0+881sec--Conflict resolution: Cancel live on channel[1].*/ //JU@NDS cancel live 
	/* T0+900sec--Stop Live Viewing */
	/* T0+918sec--Start Live Viewing on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 295283 (0H:4M:55S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 558203 (0H:9M:18S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1532;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:32S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 515 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1393sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1393sec--SGT=[300000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (559); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (561); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+561sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (569); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+569sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (573); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (601); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+601sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (633); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+633sec--Book for recording event[1] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (642); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (757); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (758); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+758sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (765); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (777); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+777sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (781); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (840); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+840sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (881); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+881sec--Conflict resolution: Cancel live on channel[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (881); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

    XAPP_AUTO_WaitUntil (900); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (900); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+900sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (905); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (918); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+918sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1445); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script180 ( void ) {
	char script_name[100] = "180";
	
	/* DESCRIPTION: */
	/* 3.1.1.1d Sanity background rec (MR). Tuner immediately. Shmulik.

	New name: Sanity background rec (MR). Tuner immediately

	Step 1
	- The box is on to Ch X and a MR is currently recorded on Ch Y.
	- Record event A

	Ch X|------Ev A-----|
	Ch Y|------MR-------|

	- Perform a channel change to Ch Y.
	- Clash is dispalyed. Cancel event A
	- Play MR back.

	*/

	/* SCENARIO:*/
	/* T0+798sec--EGT=[0]msec */
	/* T0+798sec--SGT=[0]msec */
	/* T0+529sec--Book Manual recording event[0] at start_time=T0+[599]sec on channel[0] */ 
	/* T0+561sec--Start Live Viewing on channel[1] */
	/* T0+567sec--Start Review Buffer recording */
	/* T0+580sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+761sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+775sec--Conflict resolution: Cancel event [1].*/ //JU@NSD cancel event A
	/* T0+781sec--Start Live Viewing on channel[0] */
	/* T0+806sec--Start Review Buffer recording */
	/* T0+1030sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1040sec--Set speed of playback to [30000] */
	/* T0+1074sec--Set speed of playback to [-2000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 297809 (0H:4M:57S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 181875 (0H:3M:1S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XULONG  manual_delta ; 
	XBOOL  do_commit ; 
	XBOOL  is_hd ; 
	int  delta ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1193;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:19M:53S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 491 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+798sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+798sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (529); 
	manual_delta = 599;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+529sec--Book Manual recording event[0] at start_time=T0+[599]sec on channel[0] */ \">");
 	status |=  XAPP_CTLG_BookManualAtDelta (channel_set.channels[0], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[0]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (559); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (561); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+561sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (567); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+567sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (571); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (580); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+580sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (602); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (760); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+761sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (775); 
	event_index=1;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+775sec--Conflict resolution: Cancel event[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (778); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (781); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+781sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (806); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+806sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (811); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1030); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1030sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1040); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1040sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1051); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1074); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1074sec--Set speed of playback to [-2000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1082); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script181 ( void ) {
	char script_name[100] = "181";
	/* DESCRIPTION: */
	/* 3.1.1.2a Two event Case 1. Tuner immediately. Shmulik.

	New name: Two events Ch change Tuner immediately

	Events A and B (current\future) are already booked.
	SGT= 2 min 
	EGT= 3 min 
	Time       T         T+5
	Ch X ------|--Ev A----|--
	Ch Y ------|--Ev B----|--

	Be on
	* Planner 
	* Tune to Ch X  
	* Tune to Ch Y    
	Wait until time T+5+EGT

	Expected
	Events A and B are fully recorded.

	*/

	/* SCENARIO:*/
	/* T0+1079sec--EGT=[180000]msec */
	/* T0+422sec--Start Live Viewing on channel[0] */
	/* T0+430sec--Start Review Buffer recording */
	/* T0+442sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+501sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+711sec--Stop Live Viewing */
	/* T0+867sec--Start Live Viewing on channel[0] */
	/* T0+875sec--Start Review Buffer recording */
	/* T0+913sec--Start Live Viewing on channel[1] */
	/* T0+922sec--Start Review Buffer recording */
	/* T0+1003sec--Start Live Viewing on channel[0] */
	/* T0+1017sec--Start Review Buffer recording */
	/* T0+1529sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1552sec--Set speed of playback to [30000] */
	/* T0+1598sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1619sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 899916 (0H:14M:59S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 870508 (0H:14M:30S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1907;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:31M:47S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 1, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 376 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=180000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1079sec--EGT=[180000]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (421); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (422); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+422sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (430); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+430sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (434); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (442); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+442sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (501); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+501sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (510); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (711); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+711sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (865); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (867); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+867sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (875); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+875sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (912); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (913); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+913sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (922); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+922sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1002); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1003); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1003sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1017); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1017sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1381); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1529); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1529sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1552); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1552sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1582); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1598); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1598sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1619); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1619sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1649); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1681); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script182 ( void ) {
	char script_name[100] = "182";
	
	/* DESCRIPTION: */
	/* 3.1.1.3a BTB events different channels. Case 1. Tuner immediately. Shmulik.

	New name: BTB events different channels-Tuner immediately

	GT= 0

	The following events are booked for recording.
	The STB is on stand by or in the planner. (XAPP - Done with stop live).

	Time                T 
	Ch X|-----Ev X---|--
	Ch Y|-----Ev Y---|--
	Ch Z             |--------Ev Z-----|
	Ch W             |--------Ev W----|

	Expected
	At time T, Events X and Y stop and events Z and W begin.

	*/

	/* SCENARIO:*/
	/* T0+1771sec--EGT=[0]msec */
	/* T0+1771sec--SGT=[0]msec */
	/* T0+507sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+541sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+575sec--Book for recording event[2] at start_time=T0+[20]min on channel[2] */
	/* T0+633sec--Book for recording event[3] at start_time=T0+[20]min on channel[3] */
	/* T0+1723sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1735sec--Set speed of playback to [30000] */
	/* T0+1780sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1790sec--Set speed of playback to [30000] */
	/* T0+1823sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1835sec--Set speed of playback to [30000] */
	/* T0+1873sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+1884sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 599446 (0H:9M:59S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 598912 (0H:9M:58S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 296052 (0H:4M:56S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 295517 (0H:4M:55S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2050;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:34M:10S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 7, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 464 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1771sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1771sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (507); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+507sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (541); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+541sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (575); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+575sec--Book for recording event[2] at start_time=T0+[20]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (602); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (602); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (633); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+633sec--Book for recording event[3] at start_time=T0+[20]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1203); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1205); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1205); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1501); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1502); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1723); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1723sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1735); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1735sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1755); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1780); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1780sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1790); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1790sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1811); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1823); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1823sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1835); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1835sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1845); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1873); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1873sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1884); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1884sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1895); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1909); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script183 ( void ) {
	char script_name[100] = "183";
	
	/* DESCRIPTION: */
	/* 3.1.1.3a BTB events different channels. Case 1. Tuner immediately. Shmulik.

	New name: BTB events with EGT different channels-Tuner imm

	GT= 2

	The following events are booked for recording.
	The STB is on stand by or in the planner. (Done with stop live).

	Time                  T 
	Ch X|-----Ev X---|- -EGT-
	Ch Y|-----Ev Y---|- -EGT-
	Ch Z             |--------Ev Z-----|
	Ch W             |--------Ev W----|

	Expected
	At time T, Events X and Y stop and events Z and W begin.

	*/

	/* SCENARIO:*/
	/* T0+286sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+330sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+371sec--Book for recording event[2] at start_time=T0+[20]min on channel[2] */
	/* T0+417sec--Book for recording event[3] at start_time=T0+[20]min on channel[3] */
	/* T0+1742sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1767sec--Set speed of playback to [30000] */
	/* T0+1805sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1829sec--Set speed of playback to [30000] */
	/* T0+1885sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1895sec--Set speed of playback to [30000] */
	/* T0+1944sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+1955sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 718896 (0H:11M:58S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 719380 (0H:11M:59S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 416187 (0H:6M:56S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 415532 (0H:6M:55S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2341;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:39M:1S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 7, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 237 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (286); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+286sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (330); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+330sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (371); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+371sec--Book for recording event[2] at start_time=T0+[20]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (417); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+417sec--Book for recording event[3] at start_time=T0+[20]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (482); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (482); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1205); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1205); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1621); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1622); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1742); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1742sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1767); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1767sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1791); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1805); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1805sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1829); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1829sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1853); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1885); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1885sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1895); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1895sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1909); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1944); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1944sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1955); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1955sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1969); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1973); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script184 ( void ) {
	char script_name[100] = "184";
	
	/* DESCRIPTION: */
	/* 3.1.1.4a BTB events Same channel. Scenario 1. Tuner immediately. Shmulik.

	Setup: SGT=1, EGT=2, RB 30
	
	Step 1
	Live on Ch X.
	The following events are booked for recording.

	Time                            T 
	Ch X|-----Ev X---|---Ev Y---|--------|----Ev A----|----Ev B----|

	Step 2
	At time T be on box office. [XAPP - Done with stop live]

	Expected
	All the events are recorded successfully (included their GT)

	//JU@NDS how to check GT??? Why the ev X and Y - only 6 and 7 minutes????/
	*/

	/* SCENARIO:*/
	/* T0+664sec--SGT=[60000]msec */
	/* T0+629sec--Start Live Viewing on channel[1] */
	/* T0+637sec--Start Review Buffer recording */
	/* T0+654sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+695sec--Book for recording event[1] at start_time=T0+[20]min on channel[1] */
	/* T0+765sec--Book for recording event[2] at start_time=T0+[30]min on channel[1] */
	/* T0+777sec--Book for recording event[3] at start_time=T0+[35]min on channel[1] */
	/* T0+1684sec--Stop Live Viewing */
	/* T0+2656sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2664sec--Set speed of playback to [30000] */
	/* T0+2685sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2693sec--Set speed of playback to [30000] */
	/* T0+2712sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2722sec--Set speed of playback to [30000] */
	/* T0+2743sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+2752sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 361745 (0H:6M:1S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 419766 (0H:6M:59S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 479247 (0H:7M:59S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 479107 (0H:7M:59S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2795;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:35S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 583 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=60000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+664sec--SGT=[60000]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (628); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (629); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+629sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (637); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+637sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (641); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (654); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+654sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (695); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+695sec--Book for recording event[1] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (765); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+765sec--Book for recording event[2] at start_time=T0+[30]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (777); 
	is_hd  = XFALSE;   
	delta = 35;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+777sec--Book for recording event[3] at start_time=T0+[35]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1684); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1684sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (1741); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2041); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2221); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2521); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2656); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2656sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2664); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2664sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2677); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2685); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2685sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2693); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2693sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2708); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2712); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2712sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2722); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2722sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2739); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2743); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2743sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2752); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2752sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2768); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2774); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 361745, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;
	
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 419766, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 479247, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 479107, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script185 ( void ) {
	char script_name[100] = "185";

		/* DESCRIPTION: */
	/* 3.1.1.4a BTB events Same channel Scenario 2. Tuner immediately. Shmulik.

	Setup: GT = 0, RB 30
	
	Step 1
	Live on Ch X.
	The following events are booked for recording.

	Time                            T 
	Ch X|-----Ev X---|---Ev Y---|--------|----Ev A----|----Ev B----|

	Step 2
	At time T be on box office. [XAPP - Done with stop live]

	Expected
	All the events are recorded successfully (without GT)

	//JU@NDS how to check GT??? Why the ev X and Y - only 6 and 7 minutes????/
	
	*/

	/* SCENARIO:*/
	/* T0+2567sec--EGT=[0]msec */
	/* T0+2567sec--SGT=[0]msec */
	/* T0+417sec--Start Live Viewing on channel[1] */
	/* T0+426sec--Start Review Buffer recording */
	/* T0+458sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+510sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */
	/* T0+551sec--Book for recording event[2] at start_time=T0+[25]min on channel[1] */
	/* T0+568sec--Book for recording event[3] at start_time=T0+[30]min on channel[1] */
	/* T0+1346sec--Stop Live Viewing */
	/* T0+2266sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2274sec--Set speed of playback to [30000] */
	/* T0+2308sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2319sec--Set speed of playback to [30000] */
	/* T0+2360sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+2387sec--Set speed of playback to [30000] */
	/* T0+2411sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+2427sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298739 (0H:4M:58S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 303882 (0H:5M:3S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299631 (0H:4M:59S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298776 (0H:4M:58S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2682;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:44M:42S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 372 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2567sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2567sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (416); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (417); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+417sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (426); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+426sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (430); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (458); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+458sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (510); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+510sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (551); 
	is_hd  = XFALSE;   
	delta = 25;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+551sec--Book for recording event[2] at start_time=T0+[25]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (568); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+568sec--Book for recording event[3] at start_time=T0+[30]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1346); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1346sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (1500); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1800); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1801); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2100); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2266); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2266sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2274); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2274sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2284); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2308); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2308sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2319); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2319sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2330); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2360); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2360sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2387); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2387sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2397); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2411); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2411sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2427); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2427sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2437); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2450); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 298739, XFALSE, 0, &test_ok);
	
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 303882, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 299631, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 298776, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;


	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script186 ( void ) {
	char script_name[100] = "186";

	
	/* DESCRIPTION: */
	/* Name: PB near EOF while recording with append

	Generate by Shmulik. Scenario from Shlomit Assis-Kachtan for verifcation of bug NDSqc00170344 (Orchid, drivers).
	This script is to check that the PB not stuck on the append point	
    
	Ths script has SCRIPT_VERIFY_HIGH_LEVEL
	
	Scenario
	1. Record current event
	2. Stop the recording
	3. go to planner and play the event from "End"
	4. press REW and wait for ~3 seconds then press Play
	5. Quickly press Record from the banner (append of the same event from step 1)	

	Expected:
	PB passed until the end of the event	
	
	Tags:
	Append Event
	Append Event,Playback,MDI sanity
	MDI,XPVR
	difficult
	Must

        */

	/* SCENARIO:*/
	/* T0+22sec--EGT=[0]min */
	/* T0+22sec--RBS=[0]min */
	/* T0+22sec--SGT=[0]min */
	/* T0+54sec--Start Live Viewing on channel[0] */
	/* T0+85sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */
	/* T0+186sec--Stop recording of event[0] */
	/* T0+199sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+233sec--Set Playback position to [0]msec */
	/* T0+244sec--Set speed of playback to [-2000] */
	/* T0+253sec--Set speed of playback to [1000] */
	/* T0+260sec--Resume recording of event[0] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_RESTARTED, duration 433086 (0H:7M:13S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  show ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1289;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_HIGH_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:29S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP by: XAPP 2.4.19

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 1, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 3 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (22); 
	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+22sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (22); 
	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+22sec--RBS=[0]min */\">");
 	status |= XAPP_SETUP_SetReviewBufferDuration(duration); 

	XAPP_AUTO_WaitUntil (22); 
	show=XTRUE;    
	status |= XAPP_SETUP_SetShowRedundantSubtitle  (show); 

	XAPP_AUTO_WaitUntil (22); 
	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+22sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (54); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (54); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+54sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (85); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+85sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (91); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (186); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+186sec--Stop recording of event[0] */\">");
 	status |= XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (187); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (199); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+199sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (233); 
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+233sec--Set Playback position to [0]msec */\">");
 	status |= XAPP_PLAY_SetPosition  (XPOSITION_OFFSET_END , position_in_ms); 

	XAPP_AUTO_WaitUntil (235); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (244); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+244sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (253); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+253sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (260); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+260sec--Resume recording of event[0] */\">");
 	status |= XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (264); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (609); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (610); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (690); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_RESTARTED, 433086, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script187 ( void ) {
	char script_name[100] = "187";

	
	/* DESCRIPTION: */
/* Name: Append during playback of the same event - Case 1

	Generate by  Julia 
	This script is to check that the PB not stuck on the append point	
           Ths script has SCRIPT_VERIFY_HIGH_LEVEL
		   
	Scenario
	RB OFF, GT = 0
	1. Book a future event, live on the same channel
	2. Wait till start of an event
	3. After a few minutes start playback of this event 
	4   Stop this recording and after ~2 minutes  resume this recording (without stopping of playback)
	5.  Play this event back till its endin speed x2, LP for i minute, speed x2, speed x1
	6 Press REW x-2	
	6. Wait till BOF

	Expected:
	Recording is resumed, Playback is OK in append point
	
	Tags:
	Append Event
	Append Event,Playback,MDI sanity
	MDI,XPVR
	middle
	Must
	*/


	/* SCENARIO:*/
	/* T0+493sec--EGT=[0]min */
	/* T0+493sec--SGT=[0]min */
	/* T0+500sec--Start Live Viewing on channel[0] */
	/* T0+520sec--Start Review Buffer recording */
	/* T0+536sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+928sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+941sec--Stop recording of event[0] */
	/* T0+1055sec--Resume recording of event[0] */
	/* T0+1075sec--Set speed of playback to [2000] */
	/* T0+1112sec--Pause Playback */
	/* T0+1122sec--Set speed of playback to [2000] */
	/* T0+1153sec--Set speed of playback to [1000] */
	/* T0+1459sec--Set speed of playback to [-2000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_RESTARTED, duration 495655 (0H:8M:15S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  show ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1986;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_HIGH_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:33M:6S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: 24.41g by: XAPP 2.4.20

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 483 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (493); 
	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+493sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (493); 
	show=XTRUE;    
	status |= XAPP_SETUP_SetShowRedundantSubtitle  (show); 

	XAPP_AUTO_WaitUntil (493); 
	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+493sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (500); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (500); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+500sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (520); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+520sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (522); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (536); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+536sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (928); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+928sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (941); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+941sec--Stop recording of event[0] */\">");
 	status |= XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (943); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1055); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1055sec--Resume recording of event[0] */\">");
 	status |= XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1057); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1075); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1075sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1112); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1112sec--Pause Playback */\">");
 	status |= XAPP_PLAY_Pause  (); 

	XAPP_AUTO_WaitUntil (1122); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1122sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1153); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1153sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1358); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1459); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1459sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1722); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1800); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_RESTARTED, 495655, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script188 ( void ) {
	char script_name[100] = "188";

	
	/* DESCRIPTION: */
	/* Name: Append during playback of the same event - Case 2

	Generate by  Julia 
	This script is to check that the PB not stuck on the append point	
           Ths script has SCRIPT_VERIFY_HIGH_LEVEL
		   
	Scenario
	RB OFF, GT = 0
	1. Book a future event, live on the same channel
	2. Wait till start of an event
	3. A few minutes after start of recordong stop this recording
	4. Start playback of this event and in ~2 minute resume this recording (without stopping of playback)
	5.  Play this event back till its end and press REW x-2	
	6. Wait till BOF

	Expected:
	Recording is resumed, Playback is OK in append point
	
	Tags:
	Append Event
	Append Event,Playback,MDI sanity
	MDI,XPVR
	middle
	Must
	*/


	/* SCENARIO:*/
	/* T0+546sec--EGT=[0]min */
	/* T0+546sec--SGT=[0]min */
	/* T0+581sec--Start Live Viewing on channel[0] */
	/* T0+592sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+901sec--Stop recording of event[0] */
	/* T0+909sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1066sec--Resume recording of event[0] */
	/* T0+1556sec--Set speed of playback to [-2000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_RESTARTED, duration 434485 (0H:7M:14S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  show ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2160;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_HIGH_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:36M:0S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: 24.41g by: XAPP 2.4.20

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 534 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (546); 
	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+546sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (546); 
	show=XTRUE;    
	status |= XAPP_SETUP_SetShowRedundantSubtitle  (show); 

	XAPP_AUTO_WaitUntil (546); 
	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+546sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (580); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (581); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+581sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (592); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+592sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (600); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (901); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+901sec--Stop recording of event[0] */\">");
 	status |= XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (903); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (909); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+909sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1066); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1066sec--Resume recording of event[0] */\">");
 	status |= XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1069); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1217); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1352); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1556); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1556sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1777); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1850); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_RESTARTED, 434485, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script189 ( void ) {
	char script_name[100] = "189";
	
	/* DESCRIPTION: */
	/* Name: Catalog state by some filters (user and network quota) 

	Generate by  Julia 
	This script shows in debug state of catalog:
	E_XFILTER_EPG_ALL, E_XFILTER_HIDDEN, E_XFILTER_HIDDEN_ONLY, E_XFILTER_RECORDED
	For User quota XQUOTA_ID_USER:  E_XFILTER_RECORDED_BY_QUOTA
	For Network quotaX QUOTA_ID_NETWORK:  E_XFILTER_RECORDED_BY_QUOTA	   
	
	Tags:  should be new tag???
	
	*/
	XSORT_FUNC_TYPE		sort;
	XULONG				num_items, num_hidden, num_quota, num_recorded_quota, num_regular, num_recorded ;
	XCATHANDLE cat_handle;

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	sort = E_XSORT_TIME;

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_EPG_ALL, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_HIDDEN, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_regular ) ;
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_HIDDEN_ONLY, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_hidden ) ;
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORDED, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_recorded ) ;
	status = XAPP_GetCatalog (&cat_handle);
	status = XCATALOG_SetFilterData (cat_handle, XQUOTA_ID_NETWORK);
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORDED_BY_QUOTA, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_recorded_quota  ) ;
	//JU@NDS Assert on SKIT
	//status = XAPP_CTLG_SetFilterSort ( E_XFILTER_ALL_BY_QUOTA, sort ) ;
	//status = XAPP_CTLG_GetNumItems ( & num_quota  ) ;
	XAPP_Debug(X_ERROR, "NETWORK quota: recorded [%d] ", num_recorded_quota);
    status = XCATALOG_SetFilterData (cat_handle, XQUOTA_ID_USER);
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORDED_BY_QUOTA, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_recorded_quota ) ;
	//JU@NDS Assert on SKIT
	//status = XAPP_CTLG_SetFilterSort ( E_XFILTER_ALL_BY_QUOTA, sort ) ;
	//status = XAPP_CTLG_GetNumItems ( & num_quota ) ;
	XAPP_Debug(X_ERROR, "USER quota: recorded [%d]", num_recorded_quota);
	XAPP_Debug(X_ERROR, "All events [%d]: regular [%d], hidden [%d] ", num_items, num_regular, num_hidden);
	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script190 ( void ) {
	char script_name[100] = "190";
	
	/* DESCRIPTION: */
	/* 3.2.2.5a Rec 1 min before Case 1. Tuner immediately. Shmulik.

	New name: Rec 1 min befor-Tuner immediately cancel live

	Step 1

	Setup
	Ev A  is a future event already booked for recording.
	The STB tune to Ch X.

	Time            T
	Ch X------live--------------
	Ch Y -----------|----Ev A---|
	Ch Z -----------|----Ev B---|

	1- Wait until 1 min before time T, Book for recording Event B 
	2- Recording Clash
	2- At Recording Clash, press Back Up (cancel live)

	*/

	/* SCENARIO:*/
	/* T0+890sec--EGT=[0]msec */
	/* T0+890sec--SGT=[0]msec */
	/* T0+196sec--Start Live Viewing on channel[0] */
	/* T0+205sec--Start Review Buffer recording */
	/* T0+264sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+548sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+556sec--Conflict opened by notification.*/ 
	/* T0+569sec--Conflict resolution: Cancel live on channel[0].*/ 
	/* T0+601sec--Stop Live Viewing */
	/* T0+648sec--Start Live Viewing on channel[2] */
	/* T0+661sec--Start Review Buffer recording */
	/* T0+1037sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1057sec--Set speed of playback to [30000] */
	/* T0+1077sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1087sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298293 (0H:4M:58S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 292304 (0H:4M:52S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1558;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:58S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 146 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+890sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+890sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (194); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (196); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+196sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (205); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+205sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (209); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (264); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+264sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (548); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+548sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (555); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+556sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (569); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+569sec--Conflict resolution: Cancel live on channel[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (569); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

    XAPP_AUTO_WaitUntil (601); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (601); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+601sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (605); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (606); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (647); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (648); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+648sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (661); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+661sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1037); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1037sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1057); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1057sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1067); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1077); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1077sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1087); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1087sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1097); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1101); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}


XSTATUS script191 ( void ) {
	char script_name[100] = "191";
	
	/* DESCRIPTION: */
	/* 3.2.2.5a Rec 1 min before Case 2. Tuner immediately. Shmulik

	New name: Rec 1 min befor-Tuner imm cancel event

	Ev A  is a future event already booked for recording.
	The STB tune to Ch X.

	Time            T
	Ch X------live--------------
	Ch Y -----------|----Ev A---|
	Ch Z -----------|----Ev B---|

	1- Wait until 1 min before time T, Book for recording Event B (cause a recording Clash).
	2- At Recording Clash, press Select to cancel event A

	*/

	/* SCENARIO:*/
	/* T0+235sec--Start Live Viewing on channel[0] */
	/* T0+243sec--Start Review Buffer recording */
	/* T0+269sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+321sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+540sec--Conflict opened by notification.*/ 
	/* T0+555sec--Conflict resolution: Cancel event [0].*/ 

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 76534 (0H:1M:16S) */
	/*event[1]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 332006 (0H:5M:32S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1281;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:21S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 211 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (234); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (235); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+235sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (243); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+243sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (247); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (269); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+269sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (321); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+321sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (481); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (540); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+540sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (555); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+555sec--Conflict resolution: Cancel event[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (557); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (558); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (560); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (890); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}


XSTATUS script192( void ) {
	char script_name[100] = "192";
	//from TD  3.2.2.9a - background rec clash Case 1. Tuner immediately. Shmulik.
	
	/* DESCRIPTION: */
	/* 2MR clash with live. Tuner immediately. Shmulik.

	New name: 2MR clash with live. Tuner imm-cancel live


	There are two future  MR on Ch X and Ch Y. 
	The STB is on Ch X

	Time          T
	Ch X----------|-----MR-----|
	Ch Y----------|-----MR-----|

	1- Wait until 1 min before time T for a recording Clash.
	2- At Recording Clash, press Back Up  (cancel live)
	*/


	/* SCENARIO:*/
	/* T0+184sec--Book Manual recording event[0] at start_time=T0+[600]sec on channel[0] */ 
	/* T0+229sec--Book Manual recording event[1] at start_time=T0+[600]sec on channel[1] */ 
	/* T0+248sec--Start Live Viewing on channel[0] */
	/* T0+257sec--Start Review Buffer recording */
	/* T0+541sec--Conflict opened by notification.*/ 
	/* T0+554sec--Conflict resolution: Cancel live on channel[0].*/ //JU@NDS cancel live
	/* T0+602sec--Stop Live Viewing */
	/* T0+997sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1007sec--Set speed of playback to [30000] */
	/* T0+1022sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1033sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 297708 (0H:4M:57S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 294470 (0H:4M:54S) */

	/* SCRIPT : */
	XULONG  manual_delta ; 
	XDURATION  duration ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1531;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:25M:31S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 126 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (184); 
	manual_delta = 600;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+184sec--Book Manual recording event[0] at start_time=T0+[600]sec on channel[0] */ \">");
 	status |=  XAPP_CTLG_BookManualAtDelta (channel_set.channels[0], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[0]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (229); 
	manual_delta = 600;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+229sec--Book Manual recording event[1] at start_time=T0+[600]sec on channel[1] */ \">");
 	status |=  XAPP_CTLG_BookManualAtDelta (channel_set.channels[1], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[1]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (246); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (248); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+248sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (257); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+257sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (260); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (541); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+541sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (554); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+554sec--Conflict resolution: Cancel live on channel[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (554); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

XAPP_AUTO_WaitUntil (602); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (602); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+602sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (606); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (607); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (997); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+997sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1007); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1007sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1017); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1022); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1022sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1033); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1033sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1043); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1055); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script193( void ) {
	char script_name[100] = "193";
	//From TD Test A56 Change to recording before ends - Variation 1 
	/* DESCRIPTION: */

	/* 	SFRB by channel Change, Created by German 06.01.2008, updated by Julia (added playback)

	Setup: RB=30, GT=0. Channel with events changes every 5 minutes

	1. Tune to channel 6 three minutes before the beginning of Event A.
	2. One minute before Event A ends - press REW and mark Event A as SFRB
	3. Cut&Save by Channel Change

	Expected: Event A recorded successfully.
	*/


	/* SCENARIO:*/
	/* T0+315sec--EGT=[0]msec */
	/* T0+315sec--SGT=[0]msec */
	/* T0+353sec--Start Live Viewing on channel[1] */
	/* T0+462sec--Start Review Buffer recording */
	/* T0+841sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+860sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+876sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 303199 (0H:5M:3S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
 	XPOSITION_OFFSET origin; //in  
 	XLONG position_in_ms;  //in
	XDATA       data_val ;   
	XBOOL       bool_val ;  
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0} ; 
	  XPROGRAM_ID prog_id;  //in 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1225;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:20M:25S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: 18.17a7 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 315 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+315sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+315sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (353); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (353); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+353sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (462); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+462sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (466); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (841); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+841sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (856); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (856); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (856); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (856); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (856); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (860); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+860sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (876); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (876); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+876sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (928); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (950); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+727sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms);

	XAPP_AUTO_WaitUntil (967); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+744sec--Set speed of playback to [30000] */\">");
	status |=  XAPP_PLAY_SetSpeed (speed); 


	XAPP_AUTO_WaitUntil (977); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (988); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+765sec--Set speed of playback to [-30000] */\">");
	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (999); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1010); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script194( void ) {
	char script_name[100] = "194";
	
	/*from TD Test A56 Change to recording before ends */

	/* DESCRIPTION: */
	/* SFRB by Stop live. Change to recording before ends. CREATED BY GERMAN 06.01.2008 , updated by Julia (added playback)
   
	Setup: RB=30, GT=0. Channel with events changes every 5 minutes

	1. Tune to channel three minutes before the beginning of Event A.
	2. 2 minute before Event A ends - press REW and press R to save event A.
	3. Exit to PP – [XAPP : Stop Live ]

	Expected: Event A recorded successfully.
	*/

	/* SCENARIO:*/
	/* T0+937sec--EGT=[0]msec */
	/* T0+937sec--SGT=[0]msec */
	/* T0+347sec--Start Live Viewing on channel[1] */
	/* T0+361sec--Start Review Buffer recording */
	/* T0+708sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+724sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+728sec--Stop Live Viewing */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 302211 (0H:5M:2S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XLONG  speed ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XBOOL  do_commit ; 
 	XPOSITION_OFFSET origin; //in  
 	XLONG position_in_ms;  //in
	XDATA       data_val ;   
	XBOOL       bool_val ;  
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0} ; 
	  XPROGRAM_ID prog_id;  //in 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1197;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:19M:57S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: 18.17a7 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 312 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+937sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+937sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (347); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (347); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+347sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (361); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+361sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (364); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (708); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+708sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (721); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (721); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (721); 
	index=0;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (721); 
	index=1;    
	status |=  XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (721); 
	status |=  XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (724); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+724sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |=  XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |=  SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (728); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+728sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (950); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+727sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms);

	XAPP_AUTO_WaitUntil (967); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+744sec--Set speed of playback to [30000] */\">");
	status |=  XAPP_PLAY_SetSpeed (speed); 


	XAPP_AUTO_WaitUntil (977); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (988); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+765sec--Set speed of playback to [-30000] */\">");
	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (999); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1010); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script195( void ) {
	char script_name[100] = "195";
	/* DESCRIPTION: */
	/* Append chop&save from viewing. Chop and Save. Shmulik.

	Setup: GT=0, RB=30
	
	- Tune into viewed channel and book for recording the current event
	- stop it from planner after 1 minute (by pressing REC on it)[XAPP - stop live]
	- wait another minute and back-up to the same channel and resume it (it still the same event)

	Expected: Recording should be part rec. with append point
	*/

	/* SCENARIO:*/
	/* T0+963sec--EGT=[0]msec */
	/* T0+963sec--SGT=[0]msec */
	/* T0+347sec--Start Live Viewing on channel[0] */
	/* T0+357sec--Start Review Buffer recording */
	/* T0+375sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+669sec--Stop Live Viewing */
	/* T0+758sec--Stop recording of event[0] */
	/* T0+804sec--Start Live Viewing on channel[1] */
	/* T0+816sec--Start Review Buffer recording */
	/* T0+876sec--Start Live Viewing on channel[0] */
	/* T0+889sec--Start Review Buffer recording */
	/* T0+898sec--Resume recording of event[0] */
	/* T0+1315sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1348sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_RESTARTED, duration 466276 (0H:7M:46S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1684;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:28M:4S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 289 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+963sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+963sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (346); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (347); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+347sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (357); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+357sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (361); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (375); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+375sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (669); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+669sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (758); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+758sec--Stop recording of event[0] */\">");
 	status |=  XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (759); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (802); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (804); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+804sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (816); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+816sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (820); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (875); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (876); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+876sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (889); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+889sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (894); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (898); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+898sec--Resume recording of event[0] */\">");
 	status |=  XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1315); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1315sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1348); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1348sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1363); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1372); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_RESTARTED, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script196( void ) {
	char script_name[100] = "196";
	/* DESCRIPTION: */
	/* 3.2.4.1a Channel change after booking clash. Tuner immediately. Shmulik.

	New name: Ch change after booking clash_1 - Tuner imm

	Setup: GT=0, RB=30
	Ev A & Ev B are current events already booked for recording.
	the STB is on Ch X.

	Ch X|-----Ev A-----|live
	Ch Y|-----Ev B-----|
	Ch Z------Ev Z-----|

	1- Try to book for recording Event Z.
	2- A Booking Clash arises.
	3- At Basic Clash cancel Event A.
	4- A Recording Clash is displayed.
	5- At Recording Clash cancel an event B.
             */

	/* SCENARIO:*/
	/* T0+742sec--EGT=[0]msec */
	/* T0+742sec--SGT=[0]msec */
	/* T0+438sec--Start Live Viewing on channel[0] */
	/* T0+449sec--Start Review Buffer recording */
	/* T0+471sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+503sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+663sec--Book for recording event[2] at start_time=T0+[10]min on channel[2] */
	/* T0+670sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ 
	/* T0+687sec--Conflict resolution: Cancel event[0].*/ 
	/* T0+690sec--Conflict opened by notification.*/ 
	/* T0+708sec--Conflict resolution:  Cancel event[1].*/ 
	/* T0+1029sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1049sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 88083 (0H:1M:28S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 109026 (0H:1M:49S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 186916 (0H:3M:6S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1276;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:16S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 7, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 393 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+742sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+742sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (436); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (438); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+438sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (449); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+449sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (453); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (471); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+471sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (503); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+503sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (603); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (663); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+663sec--Book for recording event[2] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+670sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (687); 
	event_index=1;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+687sec--Conflict resolution:  Cancel event[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (689); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (690); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+690sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (708); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+708sec--Conflict resolution:  Cancel event[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (711); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (712); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (714); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1029); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1029sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1049); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1049sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1055); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1066); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script197( void ) {
	char script_name[100] = "197";
	/* DESCRIPTION: */
	/* 3.2.4.1a Channel change after booking clash. Tuner immediately. Shmulik.

	New name: Ch change after booking clash_2 - Tuner imm

	Setup: GT=0, RB=30
	Ev A & Ev B are current events already booked for recording.
	the STB is on Ch X.

	Ch X|-----Ev A-----|live
	Ch Y|-----Ev B-----|
	Ch Z------Ev Z-----|

	1- Try to book for recording Event Z
	2- A Booking Clash arises.
	3- At Basic Clash,  cancel Event A.
	4- A Recording Clash is displayed.
	5- At Recording Clash press Back Up (cancel live) and tune to channel Z
//JU@NDS
	*/


	/* SCENARIO:*/
	/* T0+781sec--EGT=[0]msec */
	/* T0+781sec--SGT=[0]msec */
	/* T0+484sec--Start Live Viewing on channel[0] */
	/* T0+494sec--Start Review Buffer recording */
	/* T0+512sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+546sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+641sec--Book for recording event[2] at start_time=T0+[10]min on channel[2] */
	/* T0+648sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ 
	/* T0+669sec--Conflict resolution:  Cancel event[0].*/ 
	/* T0+672sec--Conflict opened by notification.*/ 
	/* T0+693sec--Conflict resolution: Cancel live on channel [0].*/ 
	/* T0+694sec--Stop Live Viewing */
	/* T0+708sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 71853 (0H:1M:11S) */
	/*event[1]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 179002 (0H:2M:59S) */
	/*event[2]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 79480 (0H:1M:19S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 949;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:15M:49S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 7, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 434 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+781sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+781sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (483); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (484); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+484sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (494); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+494sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (498); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (512); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+512sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (546); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+546sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (603); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (641); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+641sec--Book for recording event[2] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+648sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (669); 
	event_index=1;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+669sec--Conflict resolution: Cancel event[0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (671); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (672); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+672sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (693); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+693sec--Conflict resolution: Cancel live on channel [0].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (693); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (694); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (694); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+694sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (703); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (708); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+708sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (779); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script198( void ) {
	char script_name[100] = "198";
	
	/* DESCRIPTION: */
	/* Name: delete events with duration less than 1 minute from the catalog. Julia
	
            JU@@NDS  Can be used as to delet failed events
	*/
	 
	int i, j, num_items;
	XBOOL test_ok;
	XULONG event_duration;
	XPROGHANDLE prog_handle;

    event_duration=0;

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_HIDDEN, E_XSORT_NONE) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;

	j=0;
	for (i=0; i<num_items; i++){
		status = XAPP_CTLG_GetItem ( i , &prog_handle) ;
		status = XAPP_AUTO_CheckProp ( prog_handle, E_XCATALOG_PROP_DURATION_REAL, event_duration, &test_ok ) ;
        
		if (test_ok ) {
				status = XAPP_CTLG_DeleteItem (prog_handle);
				XAPP_Debug (X_OK, "Delete event prog handle [%d]", prog_handle);
				j++;
		}
		
	}
	
    XAPP_Debug (X_OK, "Script deleted [%d] events", j);
	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script199( void ) {
	char script_name[100] = "199";
	/* DESCRIPTION: */
	/* 3.2.3.1c Channel change, Rec clash Case 3. Tuner immediately. Shmulik.

	New name: Ch change Rec clash Case 3 Tuner imm
	Based on TD
	Tags:
	Tuner imm
	Basic recording, PB
	RCM, XCATALOG, XPVR
	Simple
	Must

	Channel set 0
	Setup: GT=2; RB=30
	Ev A & Ev C are current events.
	Ev B and D are future events.
	All are already booked for recording.
	The STB is on Ch X.

	Time                   T
	Ch X-----Ev A-----|----Ev B---|
	Ch Y-----Ev C--- -|----Ev D---|
	Ch W------------------------------------------

	1- At time T-1.5, perform a Channel Change to ch W.
	A first clash arises. (Channel Change clash).

	2- At T-0.5, press Select to cancel event A.(XAPP - event[0])

	A second clash arises (Recording Clash)
	3- Press Select to cancel event D (XAPP - event[3])

	Expected: envents A,B,C are recorded, event D isn't in catalog

	*/

	/* SCENARIO:*/
	/* T0+543sec--Start Live Viewing on channel[1] */
	/* T0+551sec--Start Review Buffer recording */
	/* T0+575sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+585sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */
	/* T0+623sec--Book for recording event[2] at start_time=T0+[10]min on channel[2] */
	/* T0+637sec--Book for recording event[3] at start_time=T0+[15]min on channel[2] */
	/* T0+818sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+853sec--Conflict resolution: Delete event [0]*/ 
	/* T0+866sec--Start Live Viewing on channel[0] */
	/* T0+874sec--Conflict opened by notification. */
	/* T0+897sec--Conflict resolution: Delete event [3]*/ 
	/* T0+1407sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1416sec--Set speed of playback to [30000] */
	/* T0+1431sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1441sec--Set speed of playback to [30000] */
	/* T0+1460sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1468sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 300424 (0H:5M:0S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 417298 (0H:6M:57S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 269203 (0H:4M:29S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1578;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:18S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 515 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (542); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (543); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+543sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (551); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+551sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (555); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (575); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+575sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (585); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+585sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (623); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+623sec--Book for recording event[2] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (632); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (637); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+637sec--Book for recording event[3] at start_time=T0+[15]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (816); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+818sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (853); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+853sec--Conflict resolution: Delete event [0]*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (855); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (866); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+866sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (874); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+874sec--Conflict opened by notification.*/ \">");
	status |= XAPP_RCM_ByNotification ( notify_payload.identifier ) ; //added locally by Snigdha

	XAPP_AUTO_WaitUntil (877); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (897); 
	event_index=1;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+897sec--Conflict resolution: Delete event [3]*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (899); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (903); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1321); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1407); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1407sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1416); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1416sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1426); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1431); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1431sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1441); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1441sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1451); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1460); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1460sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1468); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1468sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1482); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1490); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}


XSTATUS script200( void ) {
	char script_name[100] = "200";
	
	/* DESCRIPTION: */
	/* 3.2.3.1a Channel change , Rec clash Case 1. Tuner immediately. Shmulik.

	New name: Ch change Rec clash Case 1 Tuner imm
	Based on TD
	Tags:
	Tuner imm
	Basic recording
	RCM, XCATALOG, XPVR
	Simple
	Regression

	Channel set 3
	Setup GT=2, RB=30
	Ev A & Ev B are current events already booked for recording.
	Ev C & Ev D are future events already booked for recording.
	The STB is on Ch X

	Time              T
	Ch X-----Ev A-----|
	Ch Y-----Ev B--- -|
	Ch Z              |------Ev C-----|
	Ch W              |------Ev D-----|
	Ch M------------------------------------------

	1- At time T-1.5, perform a Channel Change to ch M.
	2- press Back Up (cancel channel change).
	3- At time T-1,  Recording clash arises.
	4- press Back Up (cancel Live) and snatch to channel Z.
	Stay on channel Z to check snatching
	Events A, B, C, D are recorded
	*/


	/* SCENARIO:*/
	/* T0+548sec--Start Live Viewing on channel[1] */
	/* T0+558sec--Start Review Buffer recording */
	/* T0+594sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+628sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+675sec--Book for recording event[2] at start_time=T0+[20]min on channel[3] */
	/* T0+711sec--Book for recording event[3] at start_time=T0+[20]min on channel[4] */
	/* T0+1094sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+1094sec--Conflict resolution: Press back.*/ 
	/* T0+1142sec--Conflict opened by notification.*/ 
	/* T0+1155sec--Conflict resolution: Cancel live on channel[1].*/ 
	/* T0+1202sec--Stop Live Viewing */
	/* T0+1220sec--Start Live Viewing on channel[3] */
	/* T0+1277sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [3]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 637131 (0H:10M:37S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 564397 (0H:9M:24S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 410692 (0H:6M:50S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 410378 (0H:6M:50S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 3109;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:51M:49S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 3, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 30,  XTRUE, XTRUE, 503 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (546); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (548); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+548sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (558); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+558sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (562); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (594); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+594sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (628); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+628sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (638); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (675); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+675sec--Book for recording event[2] at start_time=T0+[20]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (711); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+711sec--Book for recording event[3] at start_time=T0+[20]min on channel[4] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[4], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1093); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1094sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1094sec--Conflict resolution: Press back.*/ \">");
	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (1142); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1142sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (1155); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1155sec--Conflict resolution: Cancel live on channel[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (1155); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

XAPP_AUTO_WaitUntil (1202); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1202sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (1203); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1204); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1209); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1211); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1220); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1220sec--Start Live Viewing on channel[3] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[3]); 

	XAPP_AUTO_WaitUntil (1277); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1277sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1622); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1808); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[3], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}


XSTATUS script201( void ) {
	char script_name[100] = "201";
	
	/* DESCRIPTION: */
	/* 3.2.3.1a Channel change , Rec clash Case 2. Tuner immediately. Shmulik.
	AG@NDS: Need to be recreated! 

	Setup
	Ev A & Ev B are current events already booked for recording.
	Ev C & Ev D are future events already booked for recording.
	The STB is on Ch X

	Time              T
	Ch X-----Ev A-----|
	Ch Y-----Ev B--- -|
	Ch Z              |------Ev C-----|
	Ch W              |------Ev D-----|
	Ch M------------------------------------------

	1- At time T-1.5, perform a Channel Change to ch W.
	2- After T-1, press Back Up (cancel live)
	3- Immediatly after pressing Back Up, Recording Clash arises.
//JU@NDS and???
	*/

	/* SCENARIO:*/
	/* T0+1657sec--Start Live Viewing on channel[1] */
	/* T0+1666sec--Start Review Buffer recording */
	/* T0+1687sec--Book for recording event[0] at start_time=T0+[30]min on channel[1] */
	/* T0+1718sec--Book for recording event[1] at start_time=T0+[30]min on channel[2] */
	/* T0+1767sec--Book for recording event[2] at start_time=T0+[40]min on channel[3] */
	/* T0+1796sec--Book for recording event[3] at start_time=T0+[40]min on channel[4] */
	/* T0+2304sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+2304sec--Conflict resolution: Press back.*/
	/* T0+2341sec--Conflict opened by notification.*/ 
	/* T0+2366sec--Conflict resolution: Delete event.*/ 
	/* T0+2402sec--Stop Live Viewing */
	/* T0+2417sec--Start Live Viewing on channel[3] */

	/* TEST RESULTS: */
	/*Live is on channel [3]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 724483 (0H:12M:4S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 674848 (0H:11M:14S) */
	/*event[2]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 128007 (0H:2M:8S) */
	/*event[3]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 127500 (0H:2M:7S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2710;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:45M:10S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 3, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 30,  XTRUE, XTRUE, 1628 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (1655); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1657); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1657sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1666); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1666sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1670); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1687); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1687sec--Book for recording event[0] at start_time=T0+[30]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1718); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1718sec--Book for recording event[1] at start_time=T0+[30]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (1727); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1767); 
	is_hd  = XFALSE;   
	delta = 40;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1767sec--Book for recording event[2] at start_time=T0+[40]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (1796); 
	is_hd  = XFALSE;   
	delta = 40;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1796sec--Book for recording event[3] at start_time=T0+[40]min on channel[4] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[4], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (2303); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2304sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2304sec--Conflict resolution: Press back.*/ \">");
	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (2341); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2341sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (2366); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2366sec--Conflict resolution: Delete event.*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (2366); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

XAPP_AUTO_WaitUntil (2402); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2402); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2402sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (2402); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_AUTO_WaitUntil (2410); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2411); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2417); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2417sec--Start Live Viewing on channel[3] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[3]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2533); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[3], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script202( void ) {
	char script_name[100] = "202";
	
	/* DESCRIPTION: */
	/* 3.2.3.1a Channel change , Rec clash Case 1. Tuner immediately. Shmulik.

	Setup
	Ev A & Ev B are current events already booked for recording.
	Ev C & Ev D are future events already booked for recording.
	The STB is on Ch X

	Time              T
	Ch X-----Ev A-----|
	Ch Y-----Ev B--- -|
	Ch Z              |------Ev C-----|
	Ch W              |------Ev D-----|
	Ch M------------------------------------------

	1- At time T-1.5, perform a Channel Change to ch M.
	2- press Back Up (cancel channel change).
	3- At time T-1,  Recording clash arises.
	4- press Back Up (cancel Live) and snatch to channel Z.
	5- After recordings ended, Playback events C, D
	*/


	/* SCENARIO:*/
	/* T0+548sec--Start Live Viewing on channel[1] */
	/* T0+558sec--Start Review Buffer recording */
	/* T0+594sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+628sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+675sec--Book for recording event[2] at start_time=T0+[20]min on channel[3] */
	/* T0+711sec--Book for recording event[3] at start_time=T0+[20]min on channel[4] */
	/* T0+1094sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+1094sec--Conflict resolution: Press back.*/ 
	/* T0+1142sec--Conflict opened by notification.*/ 
	/* T0+1155sec--Conflict resolution: Cancel live on channel[1].*/ 
	/* T0+1202sec--Stop Live Viewing */
	/* T0+1220sec--Start Live Viewing on channel[3] */
	/* T0+1277sec--Start Review Buffer recording */
	/* T0+1746sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1758sec--Set speed of playback to [30000] */
	/* T0+1783sec--Start Playback of event[3], at speed [1000], from [0]msec */
	/* T0+1790sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 637131 (0H:10M:37S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 564397 (0H:9M:24S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 410692 (0H:6M:50S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 410378 (0H:6M:50S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 3109;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:51M:49S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 3, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 30,  XTRUE, XTRUE, 503 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (546); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (548); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+548sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (558); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+558sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (562); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (594); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+594sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (628); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+628sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (638); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (675); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+675sec--Book for recording event[2] at start_time=T0+[20]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (711); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+711sec--Book for recording event[3] at start_time=T0+[20]min on channel[4] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[4], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1093); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1094sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status |= XAPP_RCM_BeginConflictSession (); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1094sec--Conflict resolution: Press back.*/ \">");
	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (1142); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1142sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (1155); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1155sec--Conflict resolution: Cancel live on channel[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (1155); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

XAPP_AUTO_WaitUntil (1202); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1202sec--Stop Live Viewing */\">");
 	status |=  XAPP_LIVE_Stop (); 

	XAPP_AUTO_WaitUntil (1203); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1209); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1211); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1220); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1220sec--Start Live Viewing on channel[3] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[3]); 

	XAPP_AUTO_WaitUntil (1277); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1277sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1622); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1746); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1746sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	XAPP_AUTO_WaitUntil (1758); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1758sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1772); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1783); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[3] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1783sec--Start Playback of event[3], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1790); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1790sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1805); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1808); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script203( void ) {
	char script_name[100] = "203";
	/* DESCRIPTION: */
	/* 3.2.2.9a - background rec clash Case 2. Tuner immediately. Shmulik.

	New name: background rec clash Case 2. Tuner imm

	Step 2

	There are two future  MR on Ch X and Ch Y. 
	The STB is on Ch X

	Time          T
	Ch X----------|-----MR [2]-----|
	Ch Y----------|-----MR [1]-----|

	1- Wait until 1 min before time T for a recording Clash.
	2- At Recording Clash, press Select to cancel eventMR [1].
	*/


	/* SCENARIO:*/
	/* T0+409sec--Start Live Viewing on channel[0] */
	/* T0+419sec--Start Review Buffer recording */
	/* T0+452sec--Book Manual recording event[0] at start_time=T0+[900]sec on channel[0] */ 
	/* T0+508sec--Book Manual recording event[1] at start_time=T0+[900]sec on channel[1] */ 
	/* T0+841sec--Conflict opened by notification.*/ 
	/* T0+862sec--Conflict resolution: Cancel event[1].*/ 
	/* T0+1363sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1382sec--Set speed of playback to [30000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299254 (0H:4M:59S) */

	/* SCRIPT : */
	XULONG  manual_delta ; 
	XDURATION  duration ; 
	XBOOL  do_commit ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR	string_val[XAPP_MAX_STRING_PROP]={0}  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1627;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:27M:7S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.0.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 371 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status |=  XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (407); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (409); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+409sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (419); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+419sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (423); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (452); 
	manual_delta = 900;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+452sec--Book Manual recording event[0] at start_time=T0+[900]sec on channel[0] */ \">");
 	status |=  XAPP_CTLG_BookManualAtDelta (channel_set.channels[0], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[0]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (508); 
	manual_delta = 900;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+508sec--Book Manual recording event[1] at start_time=T0+[900]sec on channel[1] */ \">");
 	status |=  XAPP_CTLG_BookManualAtDelta (channel_set.channels[1], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[1]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (840); 

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+841sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (862); 
	event_index=1;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+862sec--Conflict resolution: Cancel event[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (865); 
	only_if_resolved = XFALSE;   
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |=  XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1363); 
	status |=  XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1363sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |=  XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1382); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1382sec--Set speed of playback to [30000] */\">");
 	status |=  XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1392); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1396); 
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script204( void ) {
	char script_name[100] = "204";
	
	
	/* DESCRIPTION: */
	/* Name:  Record a lot of B2B 2SR small hidden events  with 30 sec duration in Network quota. Julia
	    We used this script for to fill disk with ads (hidden events  with 30 sec duration in Network quota) for Xad project
	
	No RCM calls during booking!!!!
          
          loop = 2 gives 4 events
	default loop=10;
	
	Can be changed to event not hidden in user quata by changing:
	
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[0],E_XCATALOG_PROP_PLANNER_FLAGS, 0);
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[1],E_XCATALOG_PROP_PLANNER_FLAGS, 0);
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[0],E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[1],E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);	
         */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_REQUESTED, duration 32952 (0H:0M:32S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_ERR_REASON_REQUESTED, duration 30729 (0H:0M:30S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	XULONG  delta ; 
	XBOOL  do_commit ; 
	int script_duration_sec = 798;
	int i =0 ;
	int loop=10;

	XSORT_FUNC_TYPE		sort;
	XULONG				num_items, num_hidden, num_quota ;
	XCATHANDLE cat_handle;

	sort = E_XSORT_TIME;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:13M:18S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: 41.007.I17 by: XAPP 2.4.20

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XFALSE, XTRUE, 234 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (319); 
	is_hd  = XFALSE;   
	delta = 5;   

while (i<loop){

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+319sec--Book for recording event[0] at start_time=T0+[%d]min on channel[1] */\">", delta);

 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_Delay (32*1000); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+360sec--Stop recording of event[0] */\">");
 	status |= XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_Delay (12*1000);   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+372sec--Book for recording event[1] at start_time=T0+[%d]min on channel[2] */\">", delta);
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_Delay (31*1000); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+411sec--Stop recording of event[1] */\">");
 	status |= XAPP_CTLG_StopRecording  (progs_handles.progs[1]); 

	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[0],E_XCATALOG_PROP_PLANNER_FLAGS, 0);
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[1],E_XCATALOG_PROP_PLANNER_FLAGS, 0);
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[0],E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);
	status = XAPP_CTLG_SetPropNumber (progs_handles.progs[1],E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);

	// Test Verification:
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_REQUESTED, 32952, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_ERR_REASON_REQUESTED, 30729, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

   i++;
delta = delta+5; 
XAPP_AUTO_WaitUntil (319+(300*i)); 
//XAPP_Delay (300*1000); 

}

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_EPG_ALL, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_HIDDEN_ONLY, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_hidden ) ;
	status = XAPP_GetCatalog (&cat_handle);
	status = XCATALOG_SetFilterData (cat_handle, XQUOTA_ID_NETWORK);
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORDED_BY_QUOTA, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_quota ) ;
	XAPP_Debug(X_ERROR, "All events [%d], hidden [%d], NETWORK quota [%d] ", num_items, num_hidden, num_quota);
	//status = XAPP_AUTO_CheckCatalogState(2, 2, 0, 0, 0, 0, 0, XTRUE, &catalog_status );
    status = XCATALOG_SetFilterData (cat_handle, XQUOTA_ID_USER);
	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script205( void ) {
	char script_name[100] = "205";

	   /* DESCRIPTION: */
	/* Name:  Record a lot of B2B 2SR  events  with 5 min duration.  Julia
	
	    We used this script for to fill disk with   events  5 min duration for Xad project	

	 No RCM calls during booking!!!!
			
	 loop = 2 gives 4 events
	default loop=10;
	
	/* SCRIPT : */

	XBOOL  is_hd ; 
	XULONG  delta ; 
	XBOOL  do_commit ; 
	int script_duration_sec = 798;
	XSORT_FUNC_TYPE		sort;
	XULONG				num_items, num_recorded, num_quota ;
	XCATHANDLE cat_handle;
	int i =0 ;
	int loop=10;

	sort = E_XSORT_TIME;


	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:13M:18S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: 41.007.I17 by: XAPP 2.4.20

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XFALSE, XTRUE, 234 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (280); 
	is_hd  = XFALSE;   
	delta = 5;   

while (i<loop){

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+319sec--Book for recording event[0] at start_time=T0+[%d]min on channel[1] */\">", delta);

 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+372sec--Book for recording event[1] at start_time=T0+[%d]min on channel[2] */\">", delta);
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

   i++;
delta = delta+5; 
XAPP_AUTO_WaitUntil (280+(300*i)); 

}

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

   status = XAPP_CTLG_SetFilterSort ( E_XFILTER_EPG_ALL, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;
    status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORDED, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_recorded ) ;
	status = XAPP_GetCatalog (&cat_handle);
	status = XCATALOG_SetFilterData (cat_handle, XQUOTA_ID_USER);
	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORDED_BY_QUOTA, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_quota ) ;
	XAPP_Debug(X_ERROR, "All events [%d]: recorded [%d] USER quota [%d] ", num_items,  num_recorded, num_quota);


	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script206( void ) {
	char script_name[100] = "206";
	//PRE-TESTING: Live on both tuners.
	//No Tags:should be used to check live on both tuners before starting to run any scripts
	//(same as script 49)

	//====================fixed manually by Anna====================
	/* DESCRIPTION:*/
	/*XTV Sanity. TLive on both tuners . by Anna
	SETUP:default
	Test Procedure:
	1. Start Live with RB on ch.0
	2. Book for recording current event0 on ch.0
	3. Start Live with RB on ch.2

	Expected:
	Live is started on both channels. event status is Recording.
	 */

	XBOOL  is_hd ;  // in
	int delta;  // in
	XBOOL  do_commit;   // in
	int timeout = 10000;
	int time_depth = 10;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated by: XappScriptGen 1.3

	// Test Initialization:

	Script_InitHandlesArrays();

	status = XAPP_AUTO_GetChannelSet ( 4, &channel_set);
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 5,  XTRUE, XTRUE, 60 );
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution:

	XAPP_AUTO_WaitUntil (67);
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists);

	XAPP_AUTO_WaitUntil (68);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+68sec--Start Live Viewing on channel[0] */\">");
	status |= XAPP_LIVE_Viewing (channel_set.channels[0]);

	XAPP_AUTO_WaitUntil (75);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+75sec--Start Review Buffer recording */\">");
	status |= XAPP_RB_Start ();

	XAPP_AUTO_WaitUntil (78);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (102);
	is_hd  = XFALSE;
	delta = 0;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+102sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd);
	progs_handles.num_progs++;

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists);

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists);

	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit);

	XAPP_AUTO_WaitUntil (118);
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists);

	XAPP_AUTO_WaitUntil (119);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+119sec--Start Live Viewing on channel[2] */\">");
	status |= XAPP_LIVE_Viewing (channel_set.channels[2]);

	XAPP_AUTO_WaitUntil (129);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+129sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start ();

	XAPP_AUTO_WaitUntil (133);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	functions_status = status;

	XAPP_AUTO_WaitUntil (140);

	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ;

	if (!test_ok) {
		verification_ok = XFALSE;
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok);
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script207( void ) {
	char script_name[100] = "207";
}

XSTATUS script208( void ) {
	char script_name[100] = "208";
}

XSTATUS script209( void ) {
	char script_name[100] = "209";
}

XSTATUS script210( void ) {
	char script_name[100] = "210";
}

XSTATUS script211( void ) {
	char script_name[100] = "211";
}

XSTATUS script212( void ) {
	char script_name[100] = "212";
}

XSTATUS script213( void ) {
	char script_name[100] = "213";
}

XSTATUS script214( void ) {
	char script_name[100] = "214";
}

XSTATUS script215( void ) {
	char script_name[100] = "215";
}

XSTATUS script216( void ) {
	char script_name[100] = "216";
}

XSTATUS script217( void ) {
	char script_name[100] = "217";
}

XSTATUS script218( void ) {
	char script_name[100] = "218";
}

XSTATUS script219( void ) {
	char script_name[100] = "219";
}

/*JU@NDS scripts from 220 to 270 are PDB and exists in scripts_pdb_xapp.c */
/* We need to add stubs for projects without PDB */
#if ! defined (XAPP_WITH_PDB)
XSTATUS script220( void ) {
	char script_name[100] = "220";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script221( void ) {
	char script_name[100] = "221";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script222( void ) {
	char script_name[100] = "222";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script223( void ) {
	char script_name[100] = "223";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script224( void ) {
	char script_name[100] = "224";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script225( void ) {
	char script_name[100] = "225";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script226( void ) {
	char script_name[100] = "226";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script227( void ) {
	char script_name[100] = "227";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script228( void ) {
	char script_name[100] = "228";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script229( void ) {
	char script_name[100] = "229";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script230( void ) {
	char script_name[100] = "230";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script231( void ) {
	char script_name[100] = "231";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script232( void ) {
	char script_name[100] = "232";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script233( void ) {
	char script_name[100] = "233";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script234( void ) {
	char script_name[100] = "234";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script235( void ) {
	char script_name[100] = "235";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script236( void ) {
	char script_name[100] = "236";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script237( void ) {
	char script_name[100] = "237";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script238( void ) {
	char script_name[100] = "238";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script239( void ) {
	char script_name[100] = "239";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
XSTATUS script240( void ) {
	char script_name[100] = "240";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script241( void ) {
	char script_name[100] = "241";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script242( void ) {
	char script_name[100] = "242";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script243( void ) {
	char script_name[100] = "243";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script244( void ) {
	char script_name[100] = "244";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script245( void ) {
	char script_name[100] = "245";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script246( void ) {
	char script_name[100] = "246";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script247( void ) {
	char script_name[100] = "247";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script248( void ) {
	char script_name[100] = "248";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script249( void ) {
	char script_name[100] = "249";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script250( void ) {
	char script_name[100] = "250";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script251( void ) {
	char script_name[100] = "251";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script252( void ) {
	char script_name[100] = "252";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script253( void ) {
	char script_name[100] = "253";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script254( void ) {
	char script_name[100] = "254";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script255( void ) {
	char script_name[100] = "255";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script256( void ) {
	char script_name[100] = "256";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script257( void ) {
	char script_name[100] = "257";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script258( void ) {
	char script_name[100] = "258";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script259( void ) {
	char script_name[100] = "259";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script260( void ) {
	char script_name[100] = "260";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script261( void ) {
	char script_name[100] = "261";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script262( void ) {
	char script_name[100] = "262";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script263( void ) {
	char script_name[100] = "263";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script264( void ) {
	char script_name[100] = "264";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script265( void ) {
	char script_name[100] = "265";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script266( void ) {
	char script_name[100] = "266";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script267( void ) {
	char script_name[100] = "267";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script268( void ) {
	char script_name[100] = "268";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script269( void ) {
	char script_name[100] = "269";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}

XSTATUS script270( void ) {
	char script_name[100] = "270";
	XAPP_Debug(XAPP_WARNING, "Your project without PBD! You run stub for PDB sript %s", script_name);
	return XSTATUS_OK;
}
#endif

XSTATUS script271( void ) {
	char script_name[100] = "271";
}
XSTATUS script272( void ) {
	char script_name[100] = "272";
}

XSTATUS script273( void ) {
	char script_name[100] = "273";
}
XSTATUS script274( void ) {
	char script_name[100] = "274";
}

XSTATUS script275( void ) {
	char script_name[100] = "275";
}
XSTATUS script276( void ) {
	char script_name[100] = "276";
}

XSTATUS script277( void ) {
	char script_name[100] = "277";
}

XSTATUS script278( void ) {
	char script_name[100] = "278";
}

XSTATUS script279( void ) {
	char script_name[100] = "279";
}

XSTATUS script280( void ) {
	char script_name[100] = "280";
}

XSTATUS script281( void ) {
	char script_name[100] = "281";
}
XSTATUS script282( void ) {
	char script_name[100] = "282";
}

XSTATUS script283( void ) {
	char script_name[100] = "283";
}
XSTATUS script284( void ) {
	char script_name[100] = "284";
}

XSTATUS script285( void ) {
	char script_name[100] = "285";
}
XSTATUS script286( void ) {
	char script_name[100] = "286";
}

XSTATUS script287( void ) {
	char script_name[100] = "287";
}

XSTATUS script288( void ) {
	char script_name[100] = "288";
}

XSTATUS script289( void ) {
	char script_name[100] = "289";
}

XSTATUS script290( void ) {
	char script_name[100] = "290";
}

XSTATUS script291( void ) {
	char script_name[100] = "291";
}
XSTATUS script292( void ) {
	char script_name[100] = "292";
}

XSTATUS script293( void ) {
	char script_name[100] = "293";
}
XSTATUS script294( void ) {
	char script_name[100] = "294";
}

XSTATUS script295( void ) {
	char script_name[100] = "295";
}
XSTATUS script296( void ) {
	char script_name[100] = "296";
}

XSTATUS script297( void ) {
	char script_name[100] = "297";
}

XSTATUS script298( void ) {
	char script_name[100] = "298";
}

XSTATUS script299( void ) {
	char script_name[100] = "299";
}
