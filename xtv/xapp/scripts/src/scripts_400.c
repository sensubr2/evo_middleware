//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1023_b2b rec with user defined gt live rb on same ch case2_egt=0_sgt=10_080706_160557.txt
XSTATUS script400 ( void ) { 
 char script_name[100] = "400";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: B2B rec with user defined GT Live RB on same ch case2
	From TD
	
	Setup:
	Ch.set[0]
	EGT=0,SGT=10, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book B2B on ch.1 before start time.
	3.After recordings are finnished Start playback of both events.
	
	Expected:
	Both events recorded, first 15 mins duration, second is 5 min. duration. Playbacks are OK

        */

	/* SCENARIO:*/
	/* T0+356sec--EGT=[0]min */
	/* T0+356sec--SGT=[10]min */
	/* T0+406sec--Start Live Viewing on channel[1] */
	/* T0+418sec--Start Review Buffer recording */
	/* T0+437sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */
	/* T0+450sec--Book for recording event[1] at start_time=T0+[25]min on channel[1] */
	/* T0+2098sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2130sec--Set speed of playback to [2000] */
	/* T0+2146sec--Set speed of playback to [6000] */
	/* T0+2167sec--Set speed of playback to [12000] */
	/* T0+2242sec--Set speed of playback to [-2000] */
	/* T0+2268sec--Set speed of playback to [-6000] */
	/* T0+2299sec--Set speed of playback to [-12000] */
	/* T0+2370sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2395sec--Set speed of playback to [2000] */
	/* T0+2419sec--Set speed of playback to [6000] */
	/* T0+2435sec--Set speed of playback to [12000] */
	/* T0+2460sec--Set speed of playback to [-2000] */
	/* T0+2478sec--Set speed of playback to [-6000] */
	/* T0+2497sec--Set speed of playback to [-12000] */
	/* T0+2530sec--Set speed of playback to [2000] */
	/* T0+2543sec--Stop Playback  */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 898333 (0H:14M:58S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 301763 (0H:5M:1S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2804;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:44S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 356 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+356sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+356sec--SGT=[10]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (404); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (406); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+406sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (418); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+418sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (422); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (437); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+437sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (450); 
	is_hd  = XFALSE;   
	delta = 25;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+450sec--Book for recording event[1] at start_time=T0+[25]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (2098); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2098sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2130); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2130sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2146); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2146sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2167); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2167sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2227); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2242); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2242sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2268); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2268sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2299); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2299sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2354); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2370); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2370sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2395); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2395sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2419); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2419sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2435); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2435sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2446); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2460); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2460sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2478); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2478sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2497); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2497sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2510); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2530); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2530sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2543); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2543sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2556); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 898333, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 301763, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 2, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1024b_booking during body live and rb on different ch case 3_080708_175340.txt
XSTATUS script401 ( void ) { 
 char script_name[100] = "401";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during Body Live and RB on different ch case 3
	From TD

	Setup:
	Ch.set[0]
	EGT=0,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 during Body.
	3.After recordings are finnished Start playback the event.
	
	Expected:
	Event recorded plus EGT. Playback is OK.
        
	*/

	/* SCENARIO:*/
	/* T0+1527sec--EGT=[0]min */
	/* T0+269sec--Start Live Viewing on channel[0] */
	/* T0+282sec--Start Review Buffer recording */
	/* T0+450sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+866sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+895sec--Set speed of playback to [2000] */
	/* T0+911sec--Set speed of playback to [6000] */
	/* T0+933sec--Set speed of playback to [-2000] */
	/* T0+961sec--Set speed of playback to [-6000] */
	/* T0+989sec--Set speed of playback to [2000] */
	/* T0+1000sec--Stop Playback  */
	/* T0+1013sec--Start Live Viewing on channel[0] */
	/* T0+1030sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 142193 (0H:2M:22S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1445;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:24M:5S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 226 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1527sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (268); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (269); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+269sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (282); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+282sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (286); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (450); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+450sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (458); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (866); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+866sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (895); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+895sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (911); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+911sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (924); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (933); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+933sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (961); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+961sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (976); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (989); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+989sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1000); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1000sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1012); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1013); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1013sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1030); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1030sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1034); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1068); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, 142193, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script402 ( void ) { 
 char script_name[100] = "402";
 /* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking  during Body Live and RB on same ch case 2
	From TD

	Ch.set[0]
	EGT=10,SGT=10, RB=30
	Test Procedure:
	1.Start live on ch.1 before SGT.
	2.Book event on ch.1 during Body.
	3.After recordings are finnished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+654sec--EGT=[10]min */
	/* T0+654sec--SGT=[10]min */
	/* T0+547sec--Start Live Viewing on channel[1] */
	/* T0+567sec--Start Review Buffer recording */
	/* T0+1349sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */
	/* T0+2301sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2329sec--Set speed of playback to [2000] */
	/* T0+2353sec--Set speed of playback to [6000] */
	/* T0+2369sec--Set speed of playback to [12000] */
	/* T0+2382sec--Set speed of playback to [30000] */
	/* T0+2441sec--Set speed of playback to [-2000] */
	/* T0+2458sec--Set speed of playback to [-6000] */
	/* T0+2473sec--Set speed of playback to [-12000] */
	/* T0+2491sec--Set speed of playback to [-30000] */
	/* T0+2541sec--Set speed of playback to [2000] */
	/* T0+2554sec--Stop Playback  */
	/* T0+2621sec--Start Live Viewing on channel[1] */
	/* T0+2630sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 1505019 (0H:25M:5S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2741;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:45M:41S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 506 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=600000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+654sec--EGT=[10]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+654sec--SGT=[10]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (546); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (547); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+547sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (567); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+567sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (571); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1349); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1349sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2301); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2301sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2329); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2329sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2353); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2353sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2369); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2369sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2382); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2382sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2422); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2441); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2441sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2458); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2458sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2473); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2473sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2491); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2491sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2531); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2541); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2541sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2554); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2554sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (2620); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2621); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2621sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (2630); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2630sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (2634); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2645); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 1505019, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
	

}

XSTATUS script403 ( void ) { 
 char script_name[100] = "403";
 /* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking  during Body Live and RB on same ch case 3
	From TD
	
	Setup:
	Ch.set[0]
	EGT=0,SGT=0, RB=30
	Test Procedure:
	1.Start live on ch.1 before SGT.
	2.Book event on ch.1 during Body.
	3.After recordings are finnished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+961sec--EGT=[0]min */
	/* T0+961sec--SGT=[0]min */
	/* T0+72sec--Start Live Viewing on channel[1] */
	/* T0+87sec--Start Review Buffer recording */
	/* T0+449sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+804sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+827sec--Set speed of playback to [2000] */
	/* T0+846sec--Set speed of playback to [6000] */
	/* T0+865sec--Set speed of playback to [12000] */
	/* T0+891sec--Set speed of playback to [-2000] */
	/* T0+945sec--Set speed of playback to [-6000] */
	/* T0+961sec--Set speed of playback to [-12000] */
	/* T0+981sec--Set speed of playback to [2000] */
	/* T0+999sec--Stop Playback  */
	/* T0+1007sec--Start Live Viewing on channel[1] */
	/* T0+1026sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 296782 (0H:4M:56S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1628;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:27M:8S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 15 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+961sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+961sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (71); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (72); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+72sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (87); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+87sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (90); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (449); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+449sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (804); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+804sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (827); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+827sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (846); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+846sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (865); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+865sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (875); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (891); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+891sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (945); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+945sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (961); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+961sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (969); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (981); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+981sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (999); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+999sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1006); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1007); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1007sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1026); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1026sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1030); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1041); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 296782, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}

//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1027d_booking  during body live and rb on same ch case 4_080709_143853.txt
XSTATUS script404 ( void ) { 
 char script_name[100] = "404";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking  during Body Live and RB on same ch case 4
	From TD
	
	Setup:
	Ch.set[0]
	EGT=2,SGT=0, RB=30
	Test Procedure:
	1.Start live on ch.1 before SGT.
	2.Book event on ch.1 during Body.
	3.After recordings are finnished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+966sec--SGT=[0]min */
	/* T0+580sec--Start Live Viewing on channel[1] */
	/* T0+596sec--Start Review Buffer recording */
	/* T0+1050sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1530sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1552sec--Set speed of playback to [2000] */
	/* T0+1566sec--Set speed of playback to [6000] */
	/* T0+1582sec--Set speed of playback to [12000] */
	/* T0+1623sec--Set speed of playback to [-2000] */
	/* T0+1640sec--Set speed of playback to [-6000] */
	/* T0+1654sec--Set speed of playback to [-12000] */
	/* T0+1698sec--Set speed of playback to [2000] */
	/* T0+1710sec--Stop Playback  */
	/* T0+1734sec--Start Live Viewing on channel[1] */
	/* T0+1755sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 422357 (0H:7M:2S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1837;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:30M:37S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 539 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+966sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (578); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (580); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+580sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (596); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+596sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (599); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1050); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1050sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1530); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1530sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1552); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1552sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1566); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1566sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1582); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1582sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1606); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1623); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1623sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1640); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1640sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1654); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1654sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1679); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1698); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1698sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1710); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1710sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1733); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1734); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1734sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1755); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1755sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1759); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1773); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 422357, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1027e_booking  during body live and rb on same ch case 5_080709_155354.txt
XSTATUS script405 ( void ) { 
 char script_name[100] = "405";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking  during Body Live and RB on same ch case 5
	From TD
	
	Setup:
	Ch.set[0]
	EGT=0,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1 before SGT.
	2.Book event on ch.1 during Body.
	3.After recordings are finnished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus EGT. Playback is OK.             */


	/* SCENARIO:*/
	/* T0+237sec--EGT=[0]min */
	/* T0+280sec--Start Live Viewing on channel[1] */
	/* T0+289sec--Start Review Buffer recording */
	/* T0+749sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1165sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1195sec--Set speed of playback to [2000] */
	/* T0+1213sec--Set speed of playback to [6000] */
	/* T0+1225sec--Set speed of playback to [12000] */
	/* T0+1262sec--Set speed of playback to [-2000] */
	/* T0+1279sec--Set speed of playback to [-6000] */
	/* T0+1292sec--Set speed of playback to [-12000] */
	/* T0+1330sec--Set speed of playback to [2000] */
	/* T0+1344sec--Stop Playback  */
	/* T0+1360sec--Start Live Viewing on channel[1] */
	/* T0+1375sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 418161 (0H:6M:58S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1757;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:29M:17S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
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

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+237sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (278); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (280); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+280sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (289); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+289sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (293); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (749); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+749sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1165); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1165sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1195); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1195sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1213); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1213sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1225); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1225sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1249); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1262); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1262sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1279); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1279sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1292); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1292sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1318); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1330); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1330sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1344); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1344sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1358); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1360); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1360sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1375); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1375sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1379); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1392); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 418161, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025_rec events with user defined gt book before sgt live and rb on different ch case 1_080706_181511.txt
XSTATUS script406 ( void ) { 
 char script_name[100] = "406";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 1
	From TD
	
	Setup:
	Ch.set[0]
	EGT=5,SGT=5, RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1350sec--EGT=[5]min */
	/* T0+1350sec--SGT=[5]min */
	/* T0+380sec--Start Live Viewing on channel[0] */
	/* T0+393sec--Start Review Buffer recording */
	/* T0+433sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1749sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1763sec--Set speed of playback to [2000] */
	/* T0+1779sec--Set speed of playback to [6000] */
	/* T0+1793sec--Set speed of playback to [12000] */
	/* T0+1807sec--Set speed of playback to [30000] */
	/* T0+1841sec--Set speed of playback to [-2000] */
	/* T0+1856sec--Set speed of playback to [-6000] */
	/* T0+1868sec--Set speed of playback to [-12000] */
	/* T0+1884sec--Set speed of playback to [-30000] */
	/* T0+1921sec--Set speed of playback to [2000] */
	/* T0+1934sec--Stop Playback  */
	/* T0+1970sec--Start Live Viewing on channel[0] */
	/* T0+1983sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 898878 (0H:14M:58S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2289;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:38M:9S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 319 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1350sec--EGT=[5]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1350sec--SGT=[5]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (378); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (380); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+380sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (393); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+393sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (397); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (433); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+433sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1501); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1749); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1749sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1763); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1763sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1779); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1779sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1793); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1793sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1807); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1807sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1828); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1841); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1841sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1856); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1856sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1868); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1868sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1884); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1884sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1906); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1921); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1921sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1934); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1934sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1969); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1970); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1970sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1983); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1983sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1987); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2005); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 898878, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025a_rec events with user defined gt book before sgt live and rb on different ch case 2_080710_103733.txt
XSTATUS script407 ( void ) { 
 char script_name[100] = "407";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 2
	From TD
	
	Setup:
	Ch.set[0]
	EGT=2,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.             */


	/* SCENARIO:*/
	/* T0+486sec--Start Live Viewing on channel[0] */
	/* T0+499sec--Start Review Buffer recording */
	/* T0+546sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1440sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1458sec--Set speed of playback to [2000] */
	/* T0+1473sec--Set speed of playback to [6000] */
	/* T0+1487sec--Set speed of playback to [12000] */
	/* T0+1530sec--Set speed of playback to [-2000] */
	/* T0+1546sec--Set speed of playback to [-6000] */
	/* T0+1563sec--Set speed of playback to [-12000] */
	/* T0+1644sec--Set speed of playback to [2000] */
	/* T0+1657sec--Stop Playback  */
	/* T0+1697sec--Start Live Viewing on channel[0] */
	/* T0+1718sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 539365 (0H:8M:59S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1917;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:31M:57S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 454 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (485); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (486); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+486sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (499); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+499sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (503); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (546); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+546sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (781); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1321); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1440); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1440sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1458); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1458sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1473); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1473sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1487); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1487sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1521); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1530); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1530sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1546); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1546sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1563); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1563sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1597); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1644); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1644sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1657); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1657sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1696); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1697); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1697sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1718); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1718sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1721); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1769); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 539365, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025b_rec events with user defined gt book before sgt live and rb on different ch case 3_080710_110637.txt
XSTATUS script408 ( void ) { 
 char script_name[100] = "408";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 3
	From TD

	Setup:
	Ch.set[0]
	EGT=0,SGT=0,RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1719sec--EGT=[0]min */
	/* T0+1719sec--SGT=[0]min */
	/* T0+454sec--Start Live Viewing on channel[0] */
	/* T0+467sec--Start Review Buffer recording */
	/* T0+498sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1177sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1194sec--Set speed of playback to [2000] */
	/* T0+1207sec--Set speed of playback to [6000] */
	/* T0+1221sec--Set speed of playback to [12000] */
	/* T0+1248sec--Set speed of playback to [-2000] */
	/* T0+1264sec--Set speed of playback to [-6000] */
	/* T0+1279sec--Set speed of playback to [-12000] */
	/* T0+1303sec--Set speed of playback to [2000] */
	/* T0+1318sec--Stop Playback  */
	/* T0+1343sec--Start Live Viewing on channel[0] */
	/* T0+1353sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299011 (0H:4M:59S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1567;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:7S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 402 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1719sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1719sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (453); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (454); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+454sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (467); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+467sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (471); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (498); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+498sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1177); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1177sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1194); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1194sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1207); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1207sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1221); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1221sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1235); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1248); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1248sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1264); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1264sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1279); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1279sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1294); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1303); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1303sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1318); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1318sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1342); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1343); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1343sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1353); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1353sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1357); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1367); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 299011, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025c_rec events with user defined gt book before sgt live and rb on different ch case 4_080710_114914.txt
XSTATUS script409 ( void ) { 
 char script_name[100] = "409";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 4
	From TD
	
	Setup:
	Ch.set[0]
	EGT=2,SGT=0,RB=30
	Test Procedure:
	1.Start live on ch.0
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.             */


	/* SCENARIO:*/
	/* T0+1527sec--SGT=[0]min */
	/* T0+617sec--Start Live Viewing on channel[0] */
	/* T0+629sec--Start Review Buffer recording */
	/* T0+668sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1425sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1442sec--Set speed of playback to [2000] */
	/* T0+1453sec--Set speed of playback to [6000] */
	/* T0+1462sec--Set speed of playback to [12000] */
	/* T0+1474sec--Set speed of playback to [30000] */
	/* T0+1488sec--Set speed of playback to [-2000] */
	/* T0+1502sec--Set speed of playback to [-6000] */
	/* T0+1544sec--Set speed of playback to [-12000] */
	/* T0+1571sec--Set speed of playback to [2000] */
	/* T0+1585sec--Stop Playback  */
	/* T0+1610sec--Start Live Viewing on channel[0] */
	/* T0+1626sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 418993 (0H:6M:58S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1681;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:28M:1S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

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

	notification_status = XSTATUS_OK; 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1527sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (616); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (617); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+617sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (629); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+629sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (633); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (668); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+668sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1322); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1425); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1425sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1442); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1442sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1453); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1453sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1462); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1462sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1474); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1474sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1481); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1488); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1488sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1502); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1502sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1544); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1544sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1555); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1571); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1571sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1585); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1585sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1609); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1610); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1610sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1626); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1626sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1630); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1639); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 418993, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025d_rec events with user defined gt book before sgt live and rb on different ch case 5_080710_130730.txt
XSTATUS script410 ( void ) { 
 char script_name[100] = "410";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 5
	From TD

	Setup:
	Ch.set[0]
	EGT=0,SGT=2,RB=30
	Test Procedure:
	1.Start live on ch.0
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.             */


	/* SCENARIO:*/
	/* T0+1536sec--EGT=[0]min */
	/* T0+498sec--Start Live Viewing on channel[0] */
	/* T0+514sec--Start Review Buffer recording */
	/* T0+566sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1475sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1549sec--Set speed of playback to [2000] */
	/* T0+1559sec--Set speed of playback to [6000] */
	/* T0+1572sec--Set speed of playback to [12000] */
	/* T0+1581sec--Set speed of playback to [30000] */
	/* T0+1593sec--Set speed of playback to [-2000] */
	/* T0+1609sec--Set speed of playback to [-6000] */
	/* T0+1618sec--Set speed of playback to [-12000] */
	/* T0+1627sec--Set speed of playback to [-30000] */
	/* T0+1653sec--Set speed of playback to [2000] */
	/* T0+1665sec--Stop Playback  */
	/* T0+1693sec--Start Live Viewing on channel[0] */
	/* T0+1708sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 419219 (0H:6M:59S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1879;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:31M:19S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 455 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1536sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (497); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (498); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+498sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (514); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+514sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (518); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (566); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+566sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (781); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1475); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1475sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1549); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1549sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1559); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1559sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1572); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1572sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1581); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1581sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1586); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1593); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1593sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1609); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1609sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1618); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1618sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1627); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1627sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1636); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1653); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1653sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1665); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1665sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1692); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1693); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1693sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1708); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1708sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1712); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1732); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 419219, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025e_rec events with user defined gt book before sgt live and rb on different ch case 6_080710_151302.txt
XSTATUS script411 ( void ) { 
 char script_name[100] = "411";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 6
	From TD
	
	Setup:
	Ch.set[0]
	EGT=5,SGT=2,RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1466sec--EGT=[5]min */
	/* T0+237sec--Start Live Viewing on channel[0] */
	/* T0+251sec--Start Review Buffer recording */
	/* T0+283sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1341sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1401sec--Set speed of playback to [2000] */
	/* T0+1425sec--Set speed of playback to [6000] */
	/* T0+1437sec--Set speed of playback to [12000] */
	/* T0+1452sec--Set speed of playback to [30000] */
	/* T0+1486sec--Set speed of playback to [-2000] */
	/* T0+1505sec--Set speed of playback to [-6000] */
	/* T0+1521sec--Set speed of playback to [-12000] */
	/* T0+1534sec--Set speed of playback to [-30000] */
	/* T0+1560sec--Set speed of playback to [2000] */
	/* T0+1575sec--Stop Playback  */
	/* T0+1608sec--Start Live Viewing on channel[0] */
	/* T0+1621sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 719126 (0H:11M:59S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2051;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:34M:11S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 187 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1466sec--EGT=[5]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (236); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (237); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+237sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (251); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+251sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (255); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (283); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+283sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (481); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1341); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1341sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1401); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1401sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1425); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1425sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1437); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1437sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1452); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1452sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1465); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1486); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1486sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1505); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1505sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1521); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1521sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1534); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1534sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1549); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1560); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1560sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1575); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1575sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1606); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1608); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1608sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1621); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1621sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1625); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1636); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 719126, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1025f_rec events with user defined gt book before sgt live and rb on different ch case 7_080710_154503.txt
XSTATUS script412 ( void ) { 
 char script_name[100] = "412";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on different ch case 7
	From TD
	
	Setup:
	Ch.set[0]
	EGT=10,SGT=10,RB=30
	Test Procedure:
	1.Start live on ch.0
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1759sec--EGT=[10]min */
	/* T0+1759sec--SGT=[10]min */
	/* T0+356sec--Start Live Viewing on channel[0] */
	/* T0+370sec--Start Review Buffer recording */
	/* T0+408sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */
	/* T0+2258sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2282sec--Set speed of playback to [2000] */
	/* T0+2295sec--Set speed of playback to [6000] */
	/* T0+2314sec--Set speed of playback to [12000] */
	/* T0+2327sec--Set speed of playback to [30000] */
	/* T0+2378sec--Set speed of playback to [-2000] */
	/* T0+2391sec--Set speed of playback to [-6000] */
	/* T0+2403sec--Set speed of playback to [-12000] */
	/* T0+2417sec--Set speed of playback to [-30000] */
	/* T0+2470sec--Set speed of playback to [2000] */
	/* T0+2485sec--Stop Playback  */
	/* T0+2524sec--Start Live Viewing on channel[0] */
	/* T0+2543sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 1497999 (0H:24M:57S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2863;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:47M:43S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 308 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=600000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1759sec--EGT=[10]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1759sec--SGT=[10]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (355); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (356); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+356sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (370); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+370sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (374); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (408); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+408sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (602); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2101); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2258); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2258sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2282); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2282sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2295); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2295sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2314); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2314sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2327); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2327sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2367); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2378); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2378sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2391); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2391sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2403); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2403sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2417); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2417sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2460); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2470); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2470sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2485); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2485sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (2522); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2524); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2524sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (2543); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2543sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (2547); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2568); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 1497999, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1028b_booking during sgt live and rb on different ch case 2_080713_175037.txt
XSTATUS script413 ( void ) { 
 char script_name[100] = "413";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on different ch case 2
	From TD
	
	Setup:
	Ch.set[0]
	EGT=0,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus Part from the SGT plus body plus EGT. Playback is OK.             */


	/* SCENARIO:*/
	/* T0+142sec--EGT=[0]min */
	/* T0+82sec--Start Live Viewing on channel[0] */
	/* T0+97sec--Start Review Buffer recording */
	/* T0+240sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+827sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+863sec--Set speed of playback to [2000] */
	/* T0+878sec--Set speed of playback to [6000] */
	/* T0+895sec--Set speed of playback to [12000] */
	/* T0+920sec--Set speed of playback to [-2000] */
	/* T0+937sec--Set speed of playback to [-6000] */
	/* T0+952sec--Set speed of playback to [-12000] */
	/* T0+984sec--Set speed of playback to [2000] */
	/* T0+1002sec--Stop Playback  */
	/* T0+1034sec--Start Live Viewing on channel[0] */
	/* T0+1046sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 351761 (0H:5M:51S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1619;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:59S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 44 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+142sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (80); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (82); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+82sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (97); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+97sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (101); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (240); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+240sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (249); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (827); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+827sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (863); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+863sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (878); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+878sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (895); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+895sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (910); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (920); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+920sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (937); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+937sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (952); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+952sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (971); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (984); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+984sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1002); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1002sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1032); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1034); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1034sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1046); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1046sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1050); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1061); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 351761, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1026a_rec events with user defined gt book before sgt live and rb on same ch case 1_080706_190430.txt
XSTATUS script414 ( void ) { 
 char script_name[100] = "414";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on same ch case 1
	From TD
	
	Setup:
	Ch.set[0]
	EGT=1,SGT=1, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1965sec--EGT=[1]min */
	/* T0+1965sec--SGT=[1]min */
	/* T0+326sec--Start Live Viewing on channel[1] */
	/* T0+342sec--Start Review Buffer recording */
	/* T0+370sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1085sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1107sec--Set speed of playback to [2000] */
	/* T0+1129sec--Set speed of playback to [6000] */
	/* T0+1147sec--Set speed of playback to [12000] */
	/* T0+1180sec--Set speed of playback to [-2000] */
	/* T0+1199sec--Set speed of playback to [-6000] */
	/* T0+1214sec--Set speed of playback to [-12000] */
	/* T0+1247sec--Set speed of playback to [2000] */
	/* T0+1263sec--Stop Playback  */
	/* T0+1283sec--Start Live Viewing on channel[1] */
	/* T0+1295sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 424139 (0H:7M:4S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1639;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:27M:19S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 276 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=60000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1965sec--EGT=[1]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=60000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1965sec--SGT=[1]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (325); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (326); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+326sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (342); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+342sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (346); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (370); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+370sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1085); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1085sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1107); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1107sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1129); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1129sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1147); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1147sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1168); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1180); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1180sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1199); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1199sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1214); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1214sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1238); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1247); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1247sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1263); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1263sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1282); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1283); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1283sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1295); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1295sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1299); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1312); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 424139, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1026c_rec events with user defined gt book before sgt live and rb on same ch case 3_080710_171328.txt
XSTATUS script415 ( void ) { 
 char script_name[100] = "415";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on same ch case 3
	From TD

	Setup:
	Ch.set[0]
	EGT=0,SGT=0, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1650sec--EGT=[0]min */
	/* T0+1650sec--SGT=[0]min */
	/* T0+263sec--Start Live Viewing on channel[1] */
	/* T0+279sec--Start Review Buffer recording */
	/* T0+317sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1104sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1125sec--Set speed of playback to [2000] */
	/* T0+1140sec--Set speed of playback to [6000] */
	/* T0+1156sec--Set speed of playback to [12000] */
	/* T0+1177sec--Set speed of playback to [-2000] */
	/* T0+1192sec--Set speed of playback to [-6000] */
	/* T0+1204sec--Set speed of playback to [-12000] */
	/* T0+1233sec--Set speed of playback to [2000] */
	/* T0+1254sec--Stop Playback  */
	/* T0+1270sec--Start Live Viewing on channel[1] */
	/* T0+1283sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298372 (0H:4M:58S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1689;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:28M:9S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 214 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1650sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1650sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (262); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (263); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+263sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (279); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+279sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (283); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (317); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+317sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1104); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1104sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1125); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1125sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1140); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1140sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1156); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1156sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1169); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1177); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1177sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1192); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1192sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1204); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1204sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1221); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1233); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1233sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1254); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1254sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1269); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1270); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1270sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1283); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1283sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1287); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1301); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 298372, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1026e_rec events with user defined gt book before sgt live and rb on same ch case 5_080713_111448.txt
XSTATUS script416 ( void ) { 
 char script_name[100] = "416";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on same ch case 5
	From TD

	Setup:
	Ch.set[0]
	EGT=2,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+325sec--Start Live Viewing on channel[1] */
	/* T0+336sec--Start Review Buffer recording */
	/* T0+375sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1144sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1175sec--Set speed of playback to [2000] */
	/* T0+1193sec--Set speed of playback to [6000] */
	/* T0+1205sec--Set speed of playback to [12000] */
	/* T0+1251sec--Set speed of playback to [-2000] */
	/* T0+1266sec--Set speed of playback to [-6000] */
	/* T0+1293sec--Set speed of playback to [-12000] */
	/* T0+1334sec--Set speed of playback to [2000] */
	/* T0+1348sec--Stop Playback  */
	/* T0+1363sec--Start Live Viewing on channel[1] */
	/* T0+1378sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 537591 (0H:8M:57S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1709;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:28M:29S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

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

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (323); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (325); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+325sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (336); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+336sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (340); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (375); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+375sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1144); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1144sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1175); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1175sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1193); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1193sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1205); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1205sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1239); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1251); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1251sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1266); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1266sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1293); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1293sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1322); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1334); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1334sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1348); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1348sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1362); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1363); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1363sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1378); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1378sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1382); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1396); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 537591, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1026f_rec events with user defined gt book before sgt live and rb on same ch case 6_080713_125910.txt
XSTATUS script417 ( void ) { 
 char script_name[100] = "417";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on same ch case 6
	From TD

	Setup:
	Ch.set[0]
	EGT=0,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1 with RB
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1424sec--EGT=[0]min */
	/* T0+609sec--Start Live Viewing on channel[1] */
	/* T0+622sec--Start Review Buffer recording */
	/* T0+638sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1322sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1401sec--Set speed of playback to [2000] */
	/* T0+1417sec--Set speed of playback to [6000] */
	/* T0+1432sec--Set speed of playback to [12000] */
	/* T0+1469sec--Set speed of playback to [-2000] */
	/* T0+1492sec--Set speed of playback to [-6000] */
	/* T0+1506sec--Set speed of playback to [-12000] */
	/* T0+1542sec--Set speed of playback to [2000] */
	/* T0+1557sec--Stop Playback  */
	/* T0+1574sec--Start Live Viewing on channel[1] */
	/* T0+1582sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 418797 (0H:6M:58S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1643;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:27M:23S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 559 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1424sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (607); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (609); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+609sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (622); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+622sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (626); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (638); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+638sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1322); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1322sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1401); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1401sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1417); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1417sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1432); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1432sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1450); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1469); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1469sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1492); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1492sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1506); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1506sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1529); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1542); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1542sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1557); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1557sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1573); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1574); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1574sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1582); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1582sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1586); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1600); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 418797, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1026g_rec events with user defined gt book before sgt live and rb on same ch case 7_080713_151155.txt
XSTATUS script418 ( void ) { 
 char script_name[100] = "418";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on same ch case 7
	From TD

	Setup:
	Ch.set[0]
	EGT=10,SGT=10, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+5554sec--EGT=[10]min */
	/* T0+5554sec--SGT=[10]min */
	/* T0+166sec--Start Live Viewing on channel[1] */
	/* T0+181sec--Start Review Buffer recording */
	/* T0+217sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+2003sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2036sec--Set speed of playback to [2000] */
	/* T0+2056sec--Set speed of playback to [6000] */
	/* T0+2068sec--Set speed of playback to [12000] */
	/* T0+2133sec--Set speed of playback to [30000] */
	/* T0+2162sec--Set speed of playback to [-2000] */
	/* T0+2189sec--Set speed of playback to [-6000] */
	/* T0+2203sec--Set speed of playback to [-12000] */
	/* T0+2220sec--Set speed of playback to [-30000] */
	/* T0+2279sec--Set speed of playback to [2000] */
	/* T0+2301sec--Stop Playback  */
	/* T0+2313sec--Start Live Viewing on channel[1] */
	/* T0+2334sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 1500017 (0H:25M:0S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2831;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:47M:11S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 123 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=600000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+5554sec--EGT=[10]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+5554sec--SGT=[10]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (165); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (166); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+166sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (181); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+181sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (184); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (217); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+217sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2003); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2003sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2036); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2036sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2056); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2056sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2068); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2068sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2133); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2133sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2153); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2162); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2162sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2189); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2189sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2203); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2203sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2220); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2220sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2261); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2279); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2279sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2301); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2301sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (2312); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2313); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2313sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (2334); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2334sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (2338); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2352); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 1500017, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1026h_rec events with user defined gt book before sgt live and rb on same ch case 8_080713_160818.txt
XSTATUS script419 ( void ) { 
 char script_name[100] = "419";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Rec events with user defined GT Book before SGT Live and RB on same ch case 8
	From TD

	Setup:
	Ch.set[0]
	EGT=5,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 before SGT.
	3.After recordings is finished Start playback the event.
	
	Expected:
	Event recorded plus GT. Playback is OK. 

        */

	/* SCENARIO:*/
	/* T0+2735sec--EGT=[5]min */
	/* T0+548sec--Start Live Viewing on channel[1] */
	/* T0+561sec--Start Review Buffer recording */
	/* T0+651sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1752sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1773sec--Set speed of playback to [2000] */
	/* T0+1791sec--Set speed of playback to [6000] */
	/* T0+1818sec--Set speed of playback to [12000] */
	/* T0+1881sec--Set speed of playback to [-2000] */
	/* T0+1908sec--Set speed of playback to [-6000] */
	/* T0+1933sec--Set speed of playback to [-12000] */
	/* T0+1991sec--Set speed of playback to [2000] */
	/* T0+2008sec--Stop Playback  */
	/* T0+2032sec--Start Live Viewing on channel[1] */
	/* T0+2045sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 719758 (0H:11M:59S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2156;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:35M:56S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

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

	notification_status = XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2735sec--EGT=[5]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (546); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (548); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+548sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (561); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+561sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (565); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (651); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+651sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1752); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1752sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1773); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1773sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1791); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1791sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1818); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1818sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1860); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1881); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1881sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1908); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1908sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1933); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1933sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1976); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1991); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1991sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2008); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2008sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (2031); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2032); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2032sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (2045); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2045sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (2049); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2058); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 719758, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1028a_booking during sgt live and rb on different ch case 1_080707_111449.txt
XSTATUS script420 ( void ) { 
 char script_name[100] = "420";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on different ch case 1
	From TD
	
	Setup:
	Ch.set[0]
	EGT=2,SGT=5, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.0 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus Part from the SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+451sec--SGT=[5]min */
	/* T0+365sec--Start Live Viewing on channel[1] */
	/* T0+381sec--Start Review Buffer recording */
	/* T0+455sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+1555sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1579sec--Set speed of playback to [2000] */
	/* T0+1600sec--Set speed of playback to [6000] */
	/* T0+1623sec--Set speed of playback to [12000] */
	/* T0+1649sec--Set speed of playback to [30000] */
	/* T0+1678sec--Set speed of playback to [-2000] */
	/* T0+1703sec--Set speed of playback to [-6000] */
	/* T0+1718sec--Set speed of playback to [-12000] */
	/* T0+1735sec--Set speed of playback to [-30000] */
	/* T0+1782sec--Set speed of playback to [2000] */
	/* T0+1802sec--Stop Playback  */
	/* T0+1834sec--Start Live Viewing on channel[1] */
	/* T0+1846sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 856876 (0H:14M:16S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2212;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:36M:52S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 294 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+451sec--SGT=[5]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (364); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (365); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+365sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (381); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+381sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (385); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (455); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+455sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (464); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1321); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1555); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1555sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1579); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1579sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1600); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1600sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1623); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1623sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1649); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1649sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1661); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1678); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1678sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1703); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1703sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1718); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1718sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1735); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1735sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1753); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1782); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1782sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1802); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1802sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1833); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1834); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1834sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1846); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1846sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1850); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1903); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 856876, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1028c_booking during sgt live and rb on different ch case 3_080713_181128.txt
XSTATUS script421 ( void ) { 
 char script_name[100] = "421";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on different ch case 3
	From TD
	
	Setup:
	Ch.set[0]
	EGT=2,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.0 with RB
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus Part from the SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+127sec--Start Live Viewing on channel[0] */
	/* T0+142sec--Start Review Buffer recording */
	/* T0+240sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+824sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+852sec--Set speed of playback to [2000] */
	/* T0+873sec--Set speed of playback to [6000] */
	/* T0+890sec--Set speed of playback to [12000] */
	/* T0+930sec--Set speed of playback to [-2000] */
	/* T0+946sec--Set speed of playback to [-6000] */
	/* T0+962sec--Set speed of playback to [-12000] */
	/* T0+1001sec--Set speed of playback to [2000] */
	/* T0+1015sec--Stop Playback  */
	/* T0+1045sec--Start Live Viewing on channel[0] */
	/* T0+1061sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 471562 (0H:7M:51S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1588;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:28S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 94 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (125); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (127); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+127sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (142); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+142sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (146); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (240); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+240sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (249); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (721); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (824); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+824sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (852); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+852sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (873); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+873sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (890); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+890sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (915); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (930); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+930sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (946); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+946sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (962); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+962sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (990); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1001); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1001sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1015); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1015sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1043); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1045); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1045sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1061); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1061sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1065); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1079); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 471562, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1028d_booking during sgt live and rb on different ch case 4_080714_104802.txt
XSTATUS script422 ( void ) { 
 char script_name[100] = "422";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on different ch case 4
	From TD
	
	Setup:
	Ch.set[0]
	EGT=10,SGT=10, RB=30
	Test Procedure:
	1.Start live on ch.0
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus Part from the SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+2405sec--EGT=[10]min */
	/* T0+2405sec--SGT=[10]min */
	/* T0+526sec--Start Live Viewing on channel[0] */
	/* T0+537sec--Start Review Buffer recording */
	/* T0+795sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */
	/* T0+2232sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2261sec--Set speed of playback to [2000] */
	/* T0+2287sec--Set speed of playback to [6000] */
	/* T0+2307sec--Set speed of playback to [12000] */
	/* T0+2328sec--Set speed of playback to [30000] */
	/* T0+2367sec--Set speed of playback to [-2000] */
	/* T0+2390sec--Set speed of playback to [-6000] */
	/* T0+2409sec--Set speed of playback to [-12000] */
	/* T0+2438sec--Set speed of playback to [-30000] */
	/* T0+2498sec--Set speed of playback to [1000] */
	/* T0+2515sec--Stop Playback  */
	/* T0+2554sec--Start Live Viewing on channel[0] */
	/* T0+2566sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 1297107 (0H:21M:37S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2700;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:45M:0S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 488 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=600000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2405sec--EGT=[10]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2405sec--SGT=[10]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (525); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (526); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+526sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (537); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+537sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (540); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (795); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+795sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (803); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2101); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2232); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2232sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2261); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2261sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2287); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2287sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2307); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2307sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2328); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2328sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2357); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2367); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2367sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2390); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2390sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2409); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2409sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2438); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2438sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2466); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2498); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2498sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2515); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2515sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (2552); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2554); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2554sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (2566); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2566sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (2570); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2585); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 1297107, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1029b_booking during sgt live and rb on same ch case 2_080714_125947.txt
XSTATUS script423 ( void ) { 
 char script_name[100] = "423";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on same ch case 2
	From TD
	
	Setup:
	Ch.set[0]
	EGT=10,SGT=10, RB=30
	Test Procedure:
	1.Start live on ch.1 with RB
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+686sec--EGT=[10]min */
	/* T0+686sec--SGT=[10]min */
	/* T0+629sec--Start Live Viewing on channel[1] */
	/* T0+640sec--Start Review Buffer recording */
	/* T0+1054sec--Book for recording event[0] at start_time=T0+[25]min on channel[1] */
	/* T0+2231sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+2264sec--Set speed of playback to [2000] */
	/* T0+2276sec--Set speed of playback to [6000] */
	/* T0+2296sec--Set speed of playback to [12000] */
	/* T0+2323sec--Set speed of playback to [30000] */
	/* T0+2417sec--Set speed of playback to [-2000] */
	/* T0+2433sec--Set speed of playback to [-6000] */
	/* T0+2451sec--Set speed of playback to [-12000] */
	/* T0+2470sec--Set speed of playback to [-30000] */
	/* T0+2519sec--Set speed of playback to [1000] */
	/* T0+2536sec--Stop Playback  */
	/* T0+2546sec--Start Live Viewing on channel[1] */
	/* T0+2558sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 1506709 (0H:25M:6S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2584;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:43M:4S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 592 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=600000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+686sec--EGT=[10]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=600000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+686sec--SGT=[10]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (628); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (629); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+629sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (640); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+640sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (644); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1054); 
	is_hd  = XFALSE;   
	delta = 25;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1054sec--Book for recording event[0] at start_time=T0+[25]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2231); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2231sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2264); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2264sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2276); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2276sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2296); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2296sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2323); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2323sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2355); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2400); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2417); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2417sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2433); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2433sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2451); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2451sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2470); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2470sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2508); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2519); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2519sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2536); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2536sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (2545); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2546); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2546sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (2558); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2558sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (2562); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2573); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 1506709, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1029a_booking during sgt live and rb on same ch case 1_080714_134607.txt
XSTATUS script424 ( void ) { 
 char script_name[100] = "424";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on same ch case 1
	From TD
	
	Setup:
	Ch.set[0]
	EGT=2,SGT=5, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+2357sec--SGT=[5]min */
	/* T0+444sec--Start Live Viewing on channel[1] */
	/* T0+456sec--Start Review Buffer recording */
	/* T0+729sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */
	/* T0+1431sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1476sec--Set speed of playback to [2000] */
	/* T0+1493sec--Set speed of playback to [6000] */
	/* T0+1503sec--Set speed of playback to [12000] */
	/* T0+1517sec--Set speed of playback to [30000] */
	/* T0+1544sec--Set speed of playback to [-2000] */
	/* T0+1558sec--Set speed of playback to [-6000] */
	/* T0+1569sec--Set speed of playback to [-12000] */
	/* T0+1586sec--Set speed of playback to [-30000] */
	/* T0+1625sec--Set speed of playback to [1000] */
	/* T0+1640sec--Stop Playback  */
	/* T0+1666sec--Start Live Viewing on channel[1] */
	/* T0+1679sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 717315 (0H:11M:57S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1932;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:32M:12S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 373 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2357sec--SGT=[5]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (443); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (444); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+444sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (456); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+456sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (460); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (729); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+729sec--Book for recording event[0] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1431); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1431sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1476); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1476sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1493); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1493sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1503); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1503sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1517); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1517sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1532); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1544); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1544sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1558); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1558sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1569); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1569sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1586); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1586sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1625); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1625sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1640); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1640sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1665); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1666); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1666sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1679); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1679sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1683); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1702); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 717315, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1029d_booking during sgt live and rb on same ch case 4_080714_154120.txt
XSTATUS script425 ( void ) { 
 char script_name[100] = "425";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on same ch case 4
	From TD

	Setup:
	Ch.set[0]
	EGT=2,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1 with RB
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+111sec--Start Live Viewing on channel[1] */
	/* T0+122sec--Start Review Buffer recording */
	/* T0+240sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+952sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1002sec--Set speed of playback to [2000] */
	/* T0+1018sec--Set speed of playback to [6000] */
	/* T0+1029sec--Set speed of playback to [12000] */
	/* T0+1071sec--Set speed of playback to [-2000] */
	/* T0+1084sec--Set speed of playback to [-6000] */
	/* T0+1101sec--Set speed of playback to [-12000] */
	/* T0+1151sec--Set speed of playback to [1000] */
	/* T0+1168sec--Stop Playback  */
	/* T0+1189sec--Start Live Viewing on channel[1] */
	/* T0+1202sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 540561 (0H:9M:0S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1742;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:29M:2S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 80 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (110); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (111); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+111sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (122); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+122sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (127); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (240); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+240sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (952); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+952sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1002); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1002sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1018); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1018sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1029); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1029sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1063); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1071); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1071sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1084); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1084sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1101); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1101sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1135); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1151); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1151sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1168); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1168sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1187); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1189); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1189sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1202); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1202sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1206); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1219); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 540561, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1029c_booking during sgt live and rb on same ch case 3_080714_142025.txt
XSTATUS script426 ( void ) { 
 char script_name[100] = "426";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on same ch case 3
	From TD
	
	Ch.set[0]
	EGT=0,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1362sec--EGT=[0]min */
	/* T0+77sec--Start Live Viewing on channel[1] */
	/* T0+88sec--Start Review Buffer recording */
	/* T0+239sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+790sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+816sec--Set speed of playback to [2000] */
	/* T0+831sec--Set speed of playback to [6000] */
	/* T0+844sec--Set speed of playback to [12000] */
	/* T0+878sec--Set speed of playback to [-2000] */
	/* T0+891sec--Set speed of playback to [-6000] */
	/* T0+904sec--Set speed of playback to [-12000] */
	/* T0+972sec--Set speed of playback to [1000] */
	/* T0+987sec--Stop Playback  */
	/* T0+1003sec--Start Live Viewing on channel[1] */
	/* T0+1016sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 421748 (0H:7M:1S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1604;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:44S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 30 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1362sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (76); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (77); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+77sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (88); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+88sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (92); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (239); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+239sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (790); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+790sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (816); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+816sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (831); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+831sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (844); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+844sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (868); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (878); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+878sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (891); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+891sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (904); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+904sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (931); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (972); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+972sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (987); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+987sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1002); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1003); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1003sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1016); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1016sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1020); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1031); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 421748, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
//x:\wwts\projects\xapp_automation\new_scripts\GuardTime\gtime_t1029e_booking during sgt live and rb on same ch case 5_080714_162544.txt
XSTATUS script427 ( void ) { 
 char script_name[100] = "427";
	/* DESCRIPTION: */
	/* Test design by Anna. Script created by Shmulik.
	Name: Booking during SGT Live and RB on same ch case 5
	From TD
	
	Setup:
	Ch.set[0]
	EGT=5,SGT=2, RB=30
	Test Procedure:
	1.Start live on ch.1
	2.Book event on ch.1 during SGT.
	3.After recording is finished Start playback the event.
	
	Expected:
	Event recorded plus SGT plus body plus EGT. Playback is OK.

        */

	/* SCENARIO:*/
	/* T0+1494sec--EGT=[5]min */
	/* T0+403sec--Start Live Viewing on channel[1] */
	/* T0+418sec--Start Review Buffer recording */
	/* T0+539sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+1319sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1339sec--Set speed of playback to [2000] */
	/* T0+1356sec--Set speed of playback to [6000] */
	/* T0+1375sec--Set speed of playback to [12000] */
	/* T0+1389sec--Set speed of playback to [30000] */
	/* T0+1418sec--Set speed of playback to [-2000] */
	/* T0+1437sec--Set speed of playback to [-6000] */
	/* T0+1447sec--Set speed of playback to [-12000] */
	/* T0+1461sec--Set speed of playback to [-30000] */
	/* T0+1490sec--Set speed of playback to [1000] */
	/* T0+1508sec--Stop Playback  */
	/* T0+1524sec--Start Live Viewing on channel[1] */
	/* T0+1539sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 720576 (0H:12M:0S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1821;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:30M:21S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.7

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 352 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1494sec--EGT=[5]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (402); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (403); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+403sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (418); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+418sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (422); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (539); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+539sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1319); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1319sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1339); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1339sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1356); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1356sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1375); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1375sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1389); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1389sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1403); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1418); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1418sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1437); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1437sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1447); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1447sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1461); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1461sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1477); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1490); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1490sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1508); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1508sec--Stop Playback  */\">");
 	status |= XAPP_PLAY_Stop (); 

	XAPP_AUTO_WaitUntil (1522); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1524); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1524sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1539); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1539sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1542); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1571); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 720576, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS script428 ( void ) { 
 char script_name[100] = "428";	

/* DESCRIPTION: */
	/* Test 8 MR and rewind. Shmulik.
	New name: MR and rewind
	Based on TD and additional.
	TestDirector test path: Tests_For_XApp\3.2 Manual Recording\Test 8 MR and rewind
	
	Setup
	RB=on
	GT=off
	The STB is tuned to Ch1

	Description
	Ch1|----Ev A | manual recording |-----Ev B
 
	1. Wait a While EV B starts
	2. Try to rewind the RB
	3. After the end of event B. PB events A MR and B

	Expected Results
	2. The RB Of EV B working well
	3. All the events recorded and PB passed.

        */

	/* SCENARIO:*/
	/* T0+346sec--EGT=[0]min */
	/* T0+346sec--SGT=[0]min */
	/* T0+395sec--Start Live Viewing on channel[1] */
	/* T0+411sec--Start Review Buffer recording */
	/* T0+435sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+481sec--Book Manual recording event[1] at start_time=T0+[899]sec with duration [5]min on channel[1] */ 
	/* T0+510sec--Book for recording event[2] at start_time=T0+[20]min on channel[1] */
	/* T0+1373sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+1435sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+1510sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+1529sec--Catch up to live */
	/* T0+1642sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1686sec--Set speed of playback to [2000] */
	/* T0+1702sec--Set speed of playback to [6000] */
	/* T0+1726sec--Set speed of playback to [12000] */
	/* T0+1752sec--Set speed of playback to [-2000] */
	/* T0+1782sec--Set speed of playback to [-6000] */
	/* T0+1820sec--Set speed of playback to [-12000] */
	/* T0+1852sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1890sec--Set speed of playback to [2000] */
	/* T0+1935sec--Set speed of playback to [6000] */
	/* T0+1957sec--Set speed of playback to [12000] */
	/* T0+1978sec--Set speed of playback to [-2000] */
	/* T0+2004sec--Set speed of playback to [-6000] */
	/* T0+2022sec--Set speed of playback to [-12000] */
	/* T0+2059sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+2090sec--Set speed of playback to [2000] */
	/* T0+2113sec--Set speed of playback to [6000] */
	/* T0+2137sec--Set speed of playback to [12000] */
	/* T0+2166sec--Set speed of playback to [-2000] */
	/* T0+2189sec--Set speed of playback to [-6000] */
	/* T0+2222sec--Set speed of playback to [-12000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299501 (0H:4M:59S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299639 (0H:4M:59S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 298401 (0H:4M:58S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XULONG  manual_delta ; 
	XLONG  speed ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2527;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:42M:7S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.3

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 339 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+346sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+346sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (394); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (395); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+395sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (411); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+411sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (415); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (435); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+435sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (481); 
	manual_delta = 899;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+481sec--Book Manual recording event[1] at start_time=T0+[899]sec with duration [5]min on channel[1] */ \">");
 	status |= XAPP_CTLG_BookManualAtDelta (channel_set.channels[1], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[1]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (510); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+510sec--Book for recording event[2] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1373); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1373sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1435); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1435sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1510); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1510sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1529); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1529sec--Catch up to live */\">");
 	status |= XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (1642); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1642sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1686); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1686sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1702); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1702sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1726); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1726sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1733); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1752); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1752sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1782); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1782sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1820); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1820sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1821); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1852); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1852sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1890); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1890sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1935); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1935sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1957); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1957sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1960); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1978); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1978sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2004); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2004sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2022); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2022sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2034); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2059); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2059sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (2090); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2090sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2113); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2113sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2137); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2137sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2143); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2166); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2166sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2189); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2189sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2222); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2222sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2227); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2261); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 299501, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 299639, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 298401, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(3, 3, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS script429 ( void ) { 
 char script_name[100] = "429";	

 /* DESCRIPTION: */
	/* Test 2. MR within two events. Shmulik.
	New name: MR within two events
	Based on TD
	TestDirector test path: Tests_For_XApp\3.2 Manual Recording\[1]Test 2 MR within two events

	Channel set 0
	Setup
	Stream lab
	RB=on
	GT=off
	The STB is tuned to Ch1

	Step1
	Ch1|----Ev A | manual recording |-----Ev B
	Manual recording start at time T

	1. At time X before start time of the manual recording, press pause
	2. After start time Of MR press play.
	3. The playback is preformed for X min
	4. After X min the STB tuned to live (back to live)
	5. Press pause
	6. PB events A MR and B

	Expected Results
	All the events recorded and PB passed

        */

	/* SCENARIO:*/
	/* T0+54sec--EGT=[0]min */
	/* T0+54sec--SGT=[0]min */
	/* T0+54sec--Start Live Viewing on channel[1] */
	/* T0+72sec--Start Review Buffer recording */
	/* T0+117sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+128sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */
	/* T0+183sec--Book Manual recording event[2] at start_time=T0+[599]sec with duration [5]min on channel[1] */ 
	/* T0+465sec--Start Live Pause */
	/* T0+705sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+765sec--Catch up to live */
	/* T0+834sec--Start Live Pause */
	/* T0+1388sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1434sec--Set speed of playback to [2000] */
	/* T0+1455sec--Set speed of playback to [6000] */
	/* T0+1506sec--Set speed of playback to [-2000] */
	/* T0+1539sec--Set speed of playback to [-6000] */
	/* T0+1600sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1634sec--Set speed of playback to [2000] */
	/* T0+1652sec--Set speed of playback to [6000] */
	/* T0+1669sec--Set speed of playback to [12000] */
	/* T0+1728sec--Set speed of playback to [-2000] */
	/* T0+1764sec--Set speed of playback to [-6000] */
	/* T0+1784sec--Set speed of playback to [-12000] */
	/* T0+1835sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1872sec--Set speed of playback to [2000] */
	/* T0+1892sec--Set speed of playback to [6000] */
	/* T0+1907sec--Set speed of playback to [12000] */
	/* T0+1982sec--Set speed of playback to [-2000] */
	/* T0+2008sec--Set speed of playback to [-6000] */
	/* T0+2026sec--Set speed of playback to [-12000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 303833 (0H:5M:3S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 295805 (0H:4M:55S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 299621 (0H:4M:59S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XULONG  manual_delta ; 
	XLONG  speed ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2680;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:44M:40S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.3

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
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

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+54sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+54sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (53); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (54); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+54sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (72); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+72sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (76); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (117); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+117sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (128); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+128sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (183); 
	manual_delta = 599;   //manual_delta is in seconds 
	duration = 300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+183sec--Book Manual recording event[2] at start_time=T0+[599]sec with duration [5]min on channel[1] */ \">");
 	status |= XAPP_CTLG_BookManualAtDelta (channel_set.channels[1], manual_delta, F_XBOOKING_STRATEGY_RECORD,  E_XRECORD_MAN_FREQUENCY_ONCE, duration,  &progs_handles.progs[2]); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (465); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+465sec--Start Live Pause */\">");
 	status |= XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (601); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (705); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+705sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (765); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+765sec--Catch up to live */\">");
 	status |= XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (834); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+834sec--Start Live Pause */\">");
 	status |= XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1388); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1388sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1434); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1434sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1455); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1455sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1490); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1506); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1506sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1539); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1539sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1578); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1600); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1600sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1634); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1634sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1652); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1652sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1669); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1669sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1680); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1728); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1728sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1764); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1764sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1784); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1784sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1793); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1835); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1835sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1872); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1872sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1892); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1892sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1907); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1907sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1918); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1982); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1982sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2008); 
	speed=-6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2008sec--Set speed of playback to [-6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2026); 
	speed=-12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2026sec--Set speed of playback to [-12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (2038); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2078); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 303833, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 295805, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 299621, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(3, 3, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

 
}
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script430 ( void ) { 
 char script_name[100] = "430";	
 
	/* DESCRIPTION:
	Test Name:Booking conflict -Back on conflict-Test for single tuner box
	Test Created By:Snigdha           
	Channel set 0
	SETUP:RB=30, GT=2 
	Scenario:
	1. Start Live with RB on ch.1
	2. Book a recording  on ch1.
	3. Attempt to book a  recording on ch.2
	4. Press back on conflict.Recording continues on live channel
	5. playback the event after end of recording 
	6. back to live 


	/* SCENARIO:*/
	/* T0+338sec--Start Live Viewing on channel[2] */
	/* T0+345sec--Start Review Buffer recording */
	/* T0+358sec--Book for recording event[0] at start_time=T0+[5]min on channel[2] */
	/* T0+395sec--Book for recording event[1] at start_time=T0+[5]min on channel[1] */
	/* T0+398sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ 
	/* T0+398sec--Conflict resolution: Press back.*/ 
	/* T0+793sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+836sec--Catch up to live */
	/* T0+857sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 368626 (0H:6M:8S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1138;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:18M:58S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 333 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (337); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (338); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+338sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (345); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+345sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (348); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (358); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+358sec--Book for recording event[0] at start_time=T0+[5]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (395); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+395sec--Book for recording event[1] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+398sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">");
 	status =XAPP_RCM_BeginConflictSession (); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+398sec--Conflict resolution: Press back.*/ \">");
 	status |= XAPP_RCM_Close (); 

	do_commit=XFALSE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (793); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+793sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (794); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (836); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+836sec--Catch up to live */\">");
 	status |= XAPP_RB_CatchUpToLive (); 

	XAPP_AUTO_WaitUntil (856); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (857); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+857sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (869); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 368626, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}

#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script430 ( void ) { 
 char script_name[100] = "430";	
 XAPP_Debug(X_ERROR, "Script 430 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script431 ( void ) { 
 char script_name[100] = "431";	
 /* DESCRIPTION:
	Test Name:Booking conflict -Cancel recording on live channel-Test for single tuner box
	Test Created By:Snigdha           
	Channel set 4
	SETUP:RB=30, GT=2 
	Scenario:
	1. Live with RB on ch channel[1].
	2. Book recording on channel[1] 
	3. Attempt to book a recording on channel[2].
	4. As a resolution of raised Conflict - cancel recording on the channel[1]. 
	5. On Recording conflict,switch to channel [2]
	6. Playback the recorded events. 

	Expected:
	1. Booking Conflict is resolved  and recording conflict comes
	2.Recording stops on channel[1] and starts on channel[2].
		
	/* SCENARIO:*/
	/* T0+13sec--Start Live Viewing on channel[2] */
	/* T0+18sec--Start Review Buffer recording */
	/* T0+29sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */ 
	/* T0+124sec--Book for recording event[1] at start_time=T0+[0]min on channel[1] */
	/* T0+127sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ 
	/* T0+134sec--Conflict resolution: Cancel event[0].*/ 
	/* T0+143sec--Conflict opened by notification.*/ 
	/* T0+155sec--Conflict resolution: Cancel live on channel[].*/ 
	/* T0+156sec--Stop Live Viewing */
	/* T0+168sec--Start Live Viewing on channel[1] */
	/* T0+183sec--Start Review Buffer recording */
	/* T0+396sec--Start Playback of event[0], at speed [1000], from [0]msec */ /* T0+407sec--Start Live Viewing on channel[1] */
	/* T0+413sec--Start Review Buffer recording */
	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 113625 (0H:1M:53S) */ /*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 262464 (0H:4M:22S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 262464 (0H:4M:22S) */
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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 719;
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);
	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:11M:59S "); XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");
	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.3
	// Test Initialization: 
	Script_InitHandlesArrays(); 
	status = XAPP_AUTO_GetChannelSet ( 4, &channel_set); 
	if (status != XSTATUS_OK) { XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!."); verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; }
	status = SCRIPT_InitTest ( 5,  XTRUE, XTRUE, 8 ); 
	if (status != XSTATUS_OK) { XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; }
	// Test Execution: 
	notification_status = XSTATUS_OK; 
	XAPP_AUTO_WaitUntil (11); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 
	XAPP_AUTO_WaitUntil (13); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+13sec--Start Live Viewing on channel[2] */\">"); status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 
	XAPP_AUTO_WaitUntil (18); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+18sec--Start Review Buffer recording */\">"); status |= XAPP_RB_Start (); 
	XAPP_AUTO_WaitUntil (21); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ; XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	XAPP_AUTO_WaitUntil (29); 
	is_hd  = XFALSE;   
	delta = 0;   
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+29sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">"); status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); progs_handles.num_progs++; 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
	XAPP_AUTO_WaitUntil (124); 
	is_hd  = XFALSE;   
	delta = 0;   
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+124sec--Book for recording event[1] at start_time=T0+[0]min on channel[1] */\">"); status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); progs_handles.num_progs++; 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 
	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+127sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">"); status =XAPP_RCM_BeginConflictSession (); 
	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 
	XAPP_AUTO_WaitUntil (134); 
	event_index=0;     
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+134sec--Conflict resolution: Cancel event[].*/ \">"); status |= XAPP_RCM_DeleteEvent (event_index, &is_resolved); 
	XAPP_AUTO_WaitUntil (137); 
	only_if_resolved = XFALSE;   
	status |= XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 
	status |= XAPP_RCM_Close (); 
	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 
	XAPP_AUTO_WaitUntil (137); 
	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ; XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+143sec--Conflict opened by notification.*/ \">"); status |= XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 
	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 
	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 
	XAPP_AUTO_WaitUntil (155); 
	event_index=0;     
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+155sec--Conflict resolution: Cancel live on channel[].*/ \">"); status |= XAPP_RCM_DeleteEvent (event_index, &is_resolved); 
	XAPP_AUTO_WaitUntil (155); 
	only_if_resolved = XFALSE;   
	status |= XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 
	status |= XAPP_RCM_Close (); 
	XAPP_AUTO_WaitUntil (156); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ; XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	XAPP_AUTO_WaitUntil (156); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+156sec--Stop Live Viewing */\">"); status |= XAPP_LIVE_Stop (); 
	XAPP_AUTO_WaitUntil (157); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ; XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	XAPP_AUTO_WaitUntil (160); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ; XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	XAPP_AUTO_WaitUntil (168); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 
	XAPP_AUTO_WaitUntil (168); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+168sec--Start Live Viewing on channel[1] */\">"); status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 
	XAPP_AUTO_WaitUntil (183); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+183sec--Start Review Buffer recording */\">"); status |= XAPP_RB_Start (); 
	XAPP_AUTO_WaitUntil (396); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); speed=1000; origin=0;   
	position_in_ms=0;    
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+396sec--Start Playback of event[0], at speed [1000], from [0]msec */\">"); status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 
	XAPP_AUTO_WaitUntil (406); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 
	XAPP_AUTO_WaitUntil (407); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+407sec--Start Live Viewing on channel[1] */\">"); status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 
	XAPP_AUTO_WaitUntil (413); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+413sec--Start Review Buffer recording */\">"); status |= XAPP_RB_Start (); 
	XAPP_AUTO_WaitUntil (421); 
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ; XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	// Test Verification:
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	functions_status = status; 
	XAPP_AUTO_WaitUntil (425); 
	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 
	if (!test_ok) { verification_ok = XFALSE; }
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, 113625, XFALSE, 0, &test_ok); verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT, 262464, XFALSE, 1, &test_ok); verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;
	status = XAPP_AUTO_CheckCatalogState(2, 2, 0, 0, 0, 0, 0, XTRUE, &catalog_status );
	SCRIPT_TermScript (script_name);
	return script_status; 
}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script431 ( void ) { 
 char script_name[100] = "431";	
 XAPP_Debug(X_ERROR, "Script 431 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script432 ( void ) { 
 char script_name[100] = "432";	
 
	/* DESCRIPTION: */
	/*              
	Test Name:Tuner Immediate-cancel channel change-Test for single tuner box
	Test Created By:Snigdha  :same as script9         
	Channel set 4
	SETUP:RB=30, GT=2 
	Scenario:
	1. Live with RB on ch channel[2].
	2. Book recording on channel[2] 
	3. Channel change .
	4. On conflict,press back.
	5.	Playback the event .
	*/

	/* SCENARIO:*/
	/* T0+24sec--Start Live Viewing on channel[2] */
	/* T0+45sec--Start Review Buffer recording */
	/* T0+61sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */
	/* T0+101sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+101sec--Conflict resolution: Press back.*/ 
	/* T0+470sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+562sec--Start Live Viewing on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 371505 (0H:6M:11S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 856;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:14M:16S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 4, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 5,  XTRUE, XTRUE, 20 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (23); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (24); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+24sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (45); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+45sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (48); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (61); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+61sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (100); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+101sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status =XAPP_RCM_BeginConflictSession (); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+101sec--Conflict resolution: Press back.*/ \">");
 	status |= XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (470); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+470sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (471); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (560); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (562); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+562sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (574); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 371505, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script432 ( void ) { 
 char script_name[100] = "432";	
 XAPP_Debug(X_ERROR, "Script 432 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script433 ( void ) { 
 char script_name[100] = "433";	
 	/* DESCRIPTION: 
	   Test Name:Live viewing conflict - Cancel the recording on Live viewing channel-Test for single tuner box
	   Test Created By:Snigdha --creating scenario of script 10 for single tuner STB      

	   Setup:
	   RB=30 min.
	   GT=2 min.
	   channel set 0

	   Scenario:
	   1)  Live with RB on the channel[1].
	   2)  Book current event for recording on the channel[1]
	   3)  channel change
	   4)  Conflict resolution:Cancel the recording on Live viewing
	   Expected:
	   1)Tuner conflict resolved
	   2)Event recorded with reason CONFLICT_USER_REQUEST
	/* SCENARIO:*/
	/* T0+44sec--Start Live Viewing on channel[2] */
	/* T0+52sec--Start Review Buffer recording */
	/* T0+64sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */
	/* T0+251sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ 
	/* T0+264sec--Conflict resolution: Cancel event[0].*/ 
	/* T0+266sec--Start Live Viewing on channel[1] */
	/* T0+300sec--Start Review Buffer recording */
	/* T0+316sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+328sec--Start Live Viewing on channel[1] */
	/* T0+339sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 208446 (0H:3M:28S) */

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 913;
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:15M:13S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.3

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 35 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (42); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (44); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+44sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (52); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+52sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (54); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (64); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+64sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (250); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+251sec--Conflict [XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE] opened.*/ \">");
 	status =XAPP_RCM_BeginConflictSession (); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (264); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+264sec--Conflict resolution: Cancel event[0].*/ \">");
 	status |= XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (266); 
	only_if_resolved = XFALSE;   
	status |= XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |= XAPP_RCM_Close (); 

	XAPP_AUTO_WaitUntil (266); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+266sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (267); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (300); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+300sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (303); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (316); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+316sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (317); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (327); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (328); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+328sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (339); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+339sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 
	XAPP_AUTO_WaitUntil (341); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (346); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, 208446, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(2, 1, 1, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script433 ( void ) { 
 char script_name[100] = "433";	
 XAPP_Debug(X_ERROR, "Script 433 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script434 ( void ) { 
 char script_name[100] = "434";	
	/* DESCRIPTION: */
    /*  Test Name:XTV sanity:Tuner Imm (user doesn't respond)-Test for single tuner box
	Test Created By:Snigdha --Modifying scenario of script 305 for single tuner STB      			 
	setup:
	channel set=0
	RB=30	SGT=0	EGT=0

	Test Procedure:
	1. Start Live with RB on ch 1
	2. Book event0 for recording at ch.2
	3. One minute before event1 start time there is conflict.
	5. At Xapp User press "back" (same as wait for timeout in EPG) for channel change to ch.1
	6. playback of  event after end of recording
	7. Start Live on ch.2 
	 
	 /* SCENARIO:*/
	 /* T0+325sec--EGT=[0]min */
	 /* T0+325sec--SGT=[0]min */
	 /* T0+334sec--Start Live Viewing on channel[1] */
	 /* T0+339sec--Start Review Buffer recording */
	 /* T0+356sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */
	 /* T0+540sec--Conflict opened by notification.*/ 
	 /* T0+644sec--Conflict resolution: Cancel live on channel[].*/ 
	 /* T0+645sec--Stop Live Viewing */
	 /* T0+663sec--Start Live Viewing on channel[2] */
	 /* T0+671sec--Start Review Buffer recording */
	 /* T0+927sec--Start Playback of event[0], at speed [1000], from [0]msec */
	 /* T0+944sec--Start Live Viewing on channel[2] */
	 
	 /* TEST RESULTS: */
	 /*Live is on channel [2]. */
	 /*event[0]: status E_XEVENT_STAT_RECORDED, reason	E_XREC_ERR_REASON_OK, duration 245860 (0H:4M:5S) */
	 
	 /* SCRIPT : */
	 XDURATION	duration ; 
	 XBOOL	is_hd ; 
	 int  delta ; 
	 XBOOL	do_commit ; 
	 int  event_index ; 
	 XBOOL	only_if_resolved ; 
	 XPROGRAM_ID  prog_id ; 
	 XLONG	speed ; 
	 XPOSITION_OFFSET  origin ; 
	 XLONG	position_in_ms ; 
	 XDATA	data_val ; 
	 XBOOL	bool_val ; 
	 XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	 int timeout = 10000;
	 int time_depth = 10;
	 int script_duration_sec = 1238;
	 
	 SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);
	 
	 SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	 XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:20M:38S ");
	 XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");
	 
	 // Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.3
	 
	 // Test Initialization: 
	 
	 Script_InitHandlesArrays(); 
	 
	 status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	 if (status != XSTATUS_OK) {
		 XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		 verification_ok=XFALSE;
		 SCRIPT_TermScript (script_name);
		 return status;
	 }
	 
	 status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 314 ); 
	 if (status != XSTATUS_OK) { 
		 XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		 verification_ok=XFALSE;
		 SCRIPT_TermScript (script_name);
		 return status;
	 }
	 
	 // Test Execution: 
	 
	 notification_status = XSTATUS_OK; 
	 
	 XAPP_AUTO_WaitUntil (325); 
	 duration=0;  
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+325sec--EGT=[0]min */\">");
	 status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 
	 
	 XAPP_AUTO_WaitUntil (325); 
	 duration=0;	
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+325sec--SGT=[0]min */\">");
	 status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 
	 
	 XAPP_AUTO_WaitUntil (334); 
	 status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 
	 
	 XAPP_AUTO_WaitUntil (334); 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+334sec--Start Live Viewing on channel[1] */\">");
	 status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 
	 
	 XAPP_AUTO_WaitUntil (339); 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+339sec--Start Review Buffer recording */\">");
	 status |= XAPP_RB_Start (); 
	 
	 XAPP_AUTO_WaitUntil (341); 
	 
	 SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	 XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	 
	 XAPP_AUTO_WaitUntil (356); 
	 is_hd	= XFALSE;	
	 delta = 10;   
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+356sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */\">");
	 status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,	&progs_handles.progs[0], is_hd); 
	 progs_handles.num_progs++; 
	 
	 status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
	 
	 status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	 
	 do_commit=XTRUE;	
	 status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
	 
	 XAPP_AUTO_WaitUntil (539); 
	 
	 SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	 XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+540sec--Conflict opened by notification.*/ \">");
	 status |= XAPP_RCM_ByNotification ( notify_payload.identifier ) ; 
	 
	 status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs); 
	 
	 status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_handles, &actual_jobs); 
	 
	 XAPP_AUTO_WaitUntil (644); 
	 event_index=0; 	
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+644sec--Conflict resolution: Cancel live on channel[].*/ \">");
	 status |= XAPP_RCM_DeleteEvent (event_index, &is_resolved); 
	 
	 XAPP_AUTO_WaitUntil (644); 
	 only_if_resolved = XFALSE;   
	 status |= XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 
	 
	 status |= XAPP_RCM_Close (); 
	 
	 XAPP_AUTO_WaitUntil (645); 
	 
	 SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_END_REVIEW_BUFFER , &notify_payload ) ;
	 XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	 
	 XAPP_AUTO_WaitUntil (645); 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+645sec--Stop Live Viewing */\">");
	 status |= XAPP_LIVE_Stop (); 
	 
	 XAPP_AUTO_WaitUntil (646); 
	 
	 SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	 XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	 
	 XAPP_AUTO_WaitUntil (649); 
	 
	 SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	 XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	 
	 XAPP_AUTO_WaitUntil (662); 
	 status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 
	 
	 XAPP_AUTO_WaitUntil (663); 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+663sec--Start Live Viewing on channel[2] */\">");
	 status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 
	 
	 XAPP_AUTO_WaitUntil (671); 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+671sec--Start Review Buffer recording */\">");
	 status |= XAPP_RB_Start (); 
	 
	 XAPP_AUTO_WaitUntil (927); 
	 status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
	 speed=1000;	
	 origin=0;	 
	 position_in_ms=0;	  
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+927sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
	 status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 
	 
	 XAPP_AUTO_WaitUntil (928); 
	 
	 SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	 XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	 
	 XAPP_AUTO_WaitUntil (942); 
	 status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 
	 
	 XAPP_AUTO_WaitUntil (944); 
	 
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+944sec--Start Live Viewing on channel[2] */\">");
	 status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 
	 
	 // Test Verification:
	 
	 XAPP_Debug(X_OK, "Starting script verification.");
	 XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	 
	 functions_status = status; 
	 
	 XAPP_AUTO_WaitUntil (950); 
	 
	 status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 
	 
	 if (!test_ok) { 
		 verification_ok = XFALSE; 
	 }
	 status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,	E_XREC_ERR_REASON_OK, 245860, XFALSE, 0, &test_ok); 
	 verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;
	 
	 status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );
	 
	 SCRIPT_TermScript (script_name);
	 return script_status;
}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script434 ( void ) { 
 char script_name[100] = "434";	
 XAPP_Debug(X_ERROR, "Script 434 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script435 ( void ) { 
 char script_name[100] = "435";	
	/* DESCRIPTION:
	XTV sanity test 26: Recording tuner conflit (user resolves it)-Test For single tuner box
	Test Created By:Snigdha --creating scenario of script 30 for single tuner STB 
	Tags:
	TD
	Conflicts:Tuner Imm
	Basic Recordings,Recording Status & Reason,
	RCM,XPVR,XCATALOG
	Medium
	Must
	SGT=EGT=0 min
	Scenario:
	1. Start Live Viewing(RB ON) on channel[0]
	2. Book for recording future event on channel[1]
	3. One minute [T1] before start of second recording, a conflict raised
	4. User resolve the conflict by cancel the event on channel[1]

	Expected:
	1. Conflict is resolved
	2. Live Continues

						 T1
	channel[0] live + RB
	channel[1]   |--------R--------|
	channel[2]           |-----R---|

	/* SCENARIO:*/
	/* T0+1398sec--EGT=[0]msec */
	/* T0+1398sec--SGT=[0]msec */
	/* T0+465sec--Start Live Viewing on channel[0] */
	/* T0+482sec--Start Review Buffer recording */
	/* T0+635sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+840sec--Conflict opened by notification.*/
	/* T0+854sec--Conflict resolution: Cancel event[0].*/
		/* TEST RESULTS: */
	/*Live is on channel [0]. */
	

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

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated by: XAPP 4.01c

	// Test Initialization:

	Script_InitHandlesArrays();

	status = XAPP_AUTO_GetChannelSet ( 5, &channel_set);
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 439);
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution:

	duration=0;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1398sec--EGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetEndRecordGuardTime (duration);

	duration=0;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1398sec--SGT=[0]msec */\">");
 	status |=  XAPP_SETUP_SetStartRecordGuardTime (duration);

	XAPP_AUTO_WaitUntil (464);
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists);

	XAPP_AUTO_WaitUntil (465);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+465sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]);

	XAPP_AUTO_WaitUntil (482);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+482sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start ();

	XAPP_AUTO_WaitUntil (486);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (635);
	is_hd  = XFALSE;
	delta = 10;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+635sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd);
	progs_handles.num_progs++;

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists);

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists);

	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit);

	XAPP_AUTO_WaitUntil (642);

	SCRIPT_SetNotifyPayload ( 0, E_XRCM_NOTIFY_CONFLICT_OPENED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+840sec--Conflict opened by notification.*/ \">");
 	status |=  XAPP_RCM_ByNotification ( notify_payload.identifier ) ;

	status |=  XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, conflict_handles, &actual_jobs);

	XAPP_AUTO_WaitUntil (854);
	//AG@NDSevent_index=1;
	event_index=0;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+854sec--Conflict resolution: Cancel event[1].*/ \">");
 	status |=  XAPP_RCM_DeleteEvent (event_index, &is_resolved);

	XAPP_AUTO_WaitUntil (857);
	only_if_resolved = XFALSE;
	status |=  XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved);
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	functions_status = status;

	XAPP_AUTO_WaitUntil (1545);

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ;

	if (!test_ok) {
		verification_ok = XFALSE;
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script435 ( void ) { 
 char script_name[100] = "435";	
 XAPP_Debug(X_ERROR, "Script 435 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script436 ( void ) { 
 char script_name[100] = "436";	
 	// Not from TD. Tags:(1)B2B (2)Basic Recording,RB (3)XPVR (4)simple (5)must

	/* DESCRIPTION:*/
	/*XTV Sanity.B2B on one channel and Live+RB on same channel. by Snigdha
	Test Created By:Snigdha --Modifying scenario of script script 51 for single tuner STB 
	SETUP:GT=0, RB=30 all ch. scr
	Test Procedure:
	1. Start Live with RB on ch.1
	2. Book for recording future event0, event1 and event2 B2B on ch.1
	3. After recordings are finnished check state

	Expected:
	All events are recorded.
	 */

    XBOOL  is_hd ;  // in
	int delta;  // in
	XBOOL  do_commit;   // in
    XDURATION duration; // in

 	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");
		// Script was generated by: XappScriptGen 1.0

	// Test Initialization:

	Script_InitHandlesArrays();

	status = XAPP_AUTO_GetChannelSet ( 1, &channel_set);
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 532 );
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

    duration=0;
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+0sec--EGT=[0]min */\">");
    status |=  XAPP_SETUP_SetEndRecordGuardTime (duration);
    duration=0;
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+0sec--SGT=[0]min */\">");
    status |=  XAPP_SETUP_SetStartRecordGuardTime (duration);

	// Test Execution:

	XAPP_AUTO_WaitUntil (552);
    
    status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists);
	XAPP_AUTO_WaitUntil (553);
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+553sec--Start Live Viewing on channel[0] */\">");
	status |= XAPP_LIVE_Viewing (channel_set.channels[0]);
    
	XAPP_AUTO_WaitUntil (558);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+558sec--Start Review Buffer recording */\">");
	status |= XAPP_RB_Start ();

	//XAPP_AUTO_WaitUntil (509);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, 10000, 10 ) ;

	XAPP_AUTO_WaitUntil (580);
	is_hd  = XFALSE;
	delta = 10;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+580sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd);
	 progs_handles.num_progs++;

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists);

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists);

	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit);

	XAPP_AUTO_WaitUntil (587);
	is_hd  = XFALSE;
	delta = 20;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+587sec--Book for recording event[1] at start_time=T0+[20]min on channel[0] */\">");
	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[1], is_hd);
	 progs_handles.num_progs++;

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists);

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists);

	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit);

	XAPP_AUTO_WaitUntil (596);
	is_hd  = XFALSE;
	delta = 30;

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+596sec--Book for recording event[2] at start_time=T0+[30]min on channel[0] */\">");
	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd);
	 progs_handles.num_progs++;

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists);

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists);

	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit);

	XAPP_AUTO_WaitUntil (603);
	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	functions_status = status;

	XAPP_AUTO_WaitUntil (2475);
   
	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ;

	if (!test_ok) {
		verification_ok = XFALSE;
	}

       status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok);
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_WARN_REASON_CONFLICT, -1, XFALSE, 0, &test_ok);
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE, 0, &test_ok);
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;


	SCRIPT_TermScript (script_name);
	return script_status;
}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script436 ( void ) { 
 char script_name[100] = "436";	
 XAPP_Debug(X_ERROR, "Script 436 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script437 ( void ) { 
 char script_name[100] = "437";	
 	/* DESCRIPTION: */
	/* XTV Sanity.  PB during recording-Test for single tuner STB
	Test Created By:Snigdha --Modifying scenario of script 315 for single tuner STB
	Not from TD
	Tags:
	2SR
	Recording,playback,XTV Sanity
	XPVR,MDI,XTVFS
	simple
	must
	
	Channel set 0
	SETUP: GT=0, RB=30	
	Test Procedure:
	1. Start Live with RB on ch 1
	2. Book  future event on ch 1 
	3. Start playback of event0 during recording, and playback until recordings are finnished.
	Expected:
	Playback is OK, both events are recorded.
	*/

	/* SCENARIO:*/
	/* T0+1652sec--EGT=[0]min */
	/* T0+1652sec--SGT=[0]min */
	/* T0+254sec--Start Live Viewing on channel[1] */
	/* T0+261sec--Start Review Buffer recording */
	/* T0+290sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
		/* T0+702sec--Start Playback of event[0], at speed [1000], from [0]msec */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 302917 (0H:5M:2S) */
	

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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1563;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:3S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP9.11.9 by: XAPP 2.1.3

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 210 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1652sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1652sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (253); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (254); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+254sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (261); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+261sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (264); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (290); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+290sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (336); 

	XAPP_AUTO_WaitUntil (702); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+702sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (901); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1006); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1170); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 302917, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;
	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );
	SCRIPT_TermScript (script_name);
	return script_status;

}
#else //XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS script437 ( void ) { 
 char script_name[100] = "437";	
 XAPP_Debug(X_ERROR, "Script 437 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script438 ( void ) { 
 char script_name[100] = "438";	
 /* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+503sec--Start Live Viewing on channel[2] */
	/* T0+515sec--Start Review Buffer recording */
	/* T0+674sec--Safe Remove the External HDD  */
	/* T0+692sec--Start Live Viewing on channel[1] */
	/* T0+711sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */

	/* SCRIPT : */
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 831;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:13M:51S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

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

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (502); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (503); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+503sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (515); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+515sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (517); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (671); 
	status |= XAPP_RB_StopReviewBuffer (); 

	XAPP_AUTO_WaitUntil (672); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (674); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+674sec--Safe Remove the External HDD  */\">");
 	status |= XAPP_HDD_SafeRemove ( ) ; 

	XAPP_AUTO_WaitUntil (674); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (675); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (690); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (692); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+692sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (710); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (711); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+711sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (726); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitPvrStatus (6, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitState (1,&test_ok);

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;


}
#else
XSTATUS script438 ( void ) { 
 char script_name[100] = "438";	
  XAPP_Debug(X_ERROR, "Script 438 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script439 ( void ) { 
 char script_name[100] = "439";	
 	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+319sec--Start Live Viewing on channel[2] */
	/* T0+326sec--Start Review Buffer recording */
	/* T0+340sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */
	/* T0+448sec--Safe Remove the External HDD  */
	/* T0+664sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 959;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:15M:59S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 316 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (318); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (319); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+319sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (326); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+326sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (329); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (340); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+340sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (442); 
	status |= XAPP_RB_StopReviewBuffer (); 

	XAPP_AUTO_WaitUntil (446); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (448); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+448sec--Safe Remove the External HDD  */\">");
 	status |= XAPP_HDD_SafeRemove ( ) ; 

	XAPP_AUTO_WaitUntil (449); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (449); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (450); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (663); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (664); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+664sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (675); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitPvrStatus (6, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitState (1,&test_ok);

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;
}
#else
XSTATUS script439 ( void ) { 
 char script_name[100] = "439";	
  XAPP_Debug(X_ERROR, "Script 439 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script440 ( void ) { 
 char script_name[100] = "440";	
 /* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+18sec--Start Live Viewing on channel[2] */
	/* T0+28sec--Start Review Buffer recording */
	/* T0+37sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */
	/* T0+148sec--Safe Remove the External HDD  */
	/* T0+171sec--Start Live Viewing on channel[1] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 775;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:12M:55S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 12 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (17); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (18); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+18sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (28); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+28sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (30); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (37); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+37sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (146); 
	status |= XAPP_RB_StopReviewBuffer (); 

	XAPP_AUTO_WaitUntil (148); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+148sec--Safe Remove the External HDD  */\">");
 	status |= XAPP_HDD_SafeRemove ( ) ; 

	XAPP_AUTO_WaitUntil (149); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (150); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (150); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (170); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (171); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+171sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (186); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitPvrStatus (6, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitState (1,&test_ok);

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;
}
#else
XSTATUS script440 ( void ) { 
 char script_name[100] = "440";	
  XAPP_Debug(X_ERROR, "Script 440 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script441 ( void )
{ 
 char script_name[100] = "441";
 /* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+155sec--Start Live Viewing on channel[2] */
	/* T0+173sec--Start Review Buffer recording */
	/* T0+210sec--Start Live Pause */
	/* T0+236sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+248sec--Safe Remove the External HDD  */
	/* T0+259sec--Start Live Viewing on channel[2] */

	/* TEST RESULTS: */
	/*Live is on channel [2]. */

	/* SCRIPT : */
	XLONG  speed ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 714;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:11M:54S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 151 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (154); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (155); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+155sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (173); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+173sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (175); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (210); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+210sec--Start Live Pause */\">");
 	status |= XAPP_RB_LivePause (); 

	XAPP_AUTO_WaitUntil (236); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+236sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status |= XAPP_RB_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (243); 
	status |= XAPP_RB_StopReviewBuffer (); 

	XAPP_AUTO_WaitUntil (244); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (246); 
	status |= XAPP_RB_StopPlay (); 

	XAPP_AUTO_WaitUntil (248); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+248sec--Safe Remove the External HDD  */\">");
 	status |= XAPP_HDD_SafeRemove ( ) ; 

	XAPP_AUTO_WaitUntil (248); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (249); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (257); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (259); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+259sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (265); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[2], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitPvrStatus (6, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitState (1,&test_ok);

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;

 
}
#else
XSTATUS script441 ( void ) { 
 char script_name[100] = "441";	
  XAPP_Debug(X_ERROR, "Script 441 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif

#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script442 ( void ) 
{ 
 char script_name[100] = "442";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+139sec--Start Live Viewing on channel[1] */
	/* T0+155sec--Start Review Buffer recording */
	/* T0+171sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+182sec--Safe Remove the External HDD  */
	/* T0+190sec--Simulate External HDD Disconnection */
	/* T0+253sec--Simulate External HDD Insertion */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 974;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:16M:14S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.0.32

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 135 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (138); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (139); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+139sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (155); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+155sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (157); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (171); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+171sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (179); 
	status |= XAPP_RB_StopReviewBuffer (); 

	XAPP_AUTO_WaitUntil (181); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (182); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+182sec--Safe Remove the External HDD  */\">");
 	status |= XAPP_HDD_SafeRemove ( ) ; 

	XAPP_AUTO_WaitUntil (182); 

	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (183); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (183); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (184); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (190); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+190sec--Simulate External HDD Disconnection */\">");
 	status |= XAPP_Simulate_HDD_Disconnect( )  ; 

	XAPP_AUTO_WaitUntil (253); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+253sec--Simulate External HDD Insertion */\">");
 	status |= XAPP_Simulate_HDD_Connect();

	XAPP_AUTO_WaitUntil (319); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (319); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (508); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitPvrStatus (8, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckXinitState (1,&test_ok);

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;
 
 
}
#else
XSTATUS script442 ( void ) { 
 char script_name[100] = "442";	
  XAPP_Debug(X_ERROR, "Script 442 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script443 ( void ) 
{ 
 char script_name[100] = "443";
 
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+85sec--Start Live Viewing on channel[1] */
	/* T0+93sec--Start Review Buffer recording */
	/* T0+104sec--Simulate External HDD Disconnection(Unsafe Removal) */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */

	/* SCRIPT : */
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 720;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:12M:0S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.0.32

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 78 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (84); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (85); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+85sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (93); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+93sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (95); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (104); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+104sec--Simulate External HDD Disconnection(Unsafe Removal) */\">");
 	status |= XAPP_Simulate_HDD_Disconnect( )  ; 

	XAPP_AUTO_WaitUntil (104); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (105); 

	SCRIPT_SetNotifyPayload ( 0, E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (197); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = status = XAPP_AUTO_CheckXinitPvrStatus (5, &test_ok ) ; 
	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;


}

#else
XSTATUS script443 ( void ) { 
 char script_name[100] = "443";	
  XAPP_Debug(X_ERROR, "Script 443 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS script444 ( void )
{
	char script_name[100] = "444 Reboot STB";	
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 664;
	MWARE_TIME current_time;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:11M:4S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: MOR_Tree by: XAPP 2.6.28_rel10.4

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	


	// Test Execution: 

	
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Rebooting the STB\">");
	XAPP_RebootBox();
	while(1)//stuck in this loop unless xapp is killed by perl automation script: This code has to be changed
		{
	status = MWARE_GetCurrentTime ( &current_time ) ;
		}

	return XSTATUS_OK;
}

#else
XSTATUS script444 ( void ) { 
 	char script_name[100] = "444 Reboot STB";	
  	XAPP_Debug(X_ERROR, "Script 444 was not run because it is defined only for DVRLITE_SINGLETUNER project.");
}
#endif
