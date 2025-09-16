#define FOXTEL_EPG_TRANS_CHANNEL 66

/* Helper declrations */

XSTATUS StartLiveEx ( _in_ XUSHORT channel_key,				    		 
				    _in_ XPVR_LIVE_PARAMS_HANDLE liveParams );

XSTATUS XAPP_LIVE_Viewing_onTuner ( _in_ XUSHORT channel_key, _in_ XUSHORT tuner_num );

XSTATUS StartLiveEPG_XSI (  XUSHORT channel , XBOOL high );
XSTATUS XAPP_LIVE_Stop_Keep_RB ( void );
XSTATUS StartLiveEPG (XUSHORT channel);

XSTATUS NSR_Runner( void );
XSTATUS	NSR_Script1(void);
XSTATUS	NSR_Script2(void);
XSTATUS	NSR_Script3(void);
XSTATUS	NSR_Script4(void);
XSTATUS	NSR_Script5(void);
XSTATUS	NSR_Script6(void);
XSTATUS	NSR_Script7(void);
XSTATUS	NSR_Script8(void);
XSTATUS	NSR_Script9(void);
XSTATUS	NSR_Script10(void);
XSTATUS	NSR_Script10b(void);
XSTATUS	NSR_Script11(void);
XSTATUS	NSR_Script12(void);
XSTATUS	NSR_Script13(void);
XSTATUS	NSR_Script14(void);
XSTATUS	NSR_Script15(void);
XSTATUS	NSR_Script16(void);
XSTATUS	NSR_Script17(void);


XSTATUS NSR_Runner( void ) {
	NSR_Script1(); 
	NSR_Script2();
	NSR_Script3();
	NSR_Script5();
	NSR_Script6();
	//NSR_Script7(); // need to rewrite
	NSR_Script8();
	NSR_Script9();
	NSR_Script10(); 
	NSR_Script10b();
	NSR_Script11();
	NSR_Script12();
	NSR_Script13();
	NSR_Script14();
	NSR_Script15();
	NSR_Script16();
	NSR_Script17();
}
/* Scripts */
XSTATUS NSR_Script1 ( void ) {
	char script_name[100] = "NSR_Script1 - Start Live on EPG menu";
	/* DESCRIPTION: Simulating the way EPG should start Live when entering EPG screen */

	XSTATUS				status;
	XUSHORT				channel ;

	/* Script Init*/
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 4, &channel_set); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; 
	}
	
	status = SCRIPT_InitTest ( 5,  XFALSE, XFALSE, 5 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; 
	}
	notification_status = XSTATUS_OK;
	/* Start Live on EPG menu */
	status = XAPP_AUTO_WaitUntil (20); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live on EPG Trasnponder */\">");
	
	/*status = MWARE_GetEpgService( &channel ) ;
	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't get the EPGService"); */

	status = XAPP_LIVE_EPG();

	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't start live");
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (40); 
	XAPP_AUTO_CheckLive ( FOXTEL_EPG_TRANS_CHANNEL, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS NSR_Script2 ( void ) {

	char script_name[100] = "NSR_Script2 - Installer Menu (LIVE_HIGH)";
	/* DESCRIPTION: 
		Start Live with two difrent Prioritys, on for the request, and one for the running stage. 
	*/
	
	XSTATUS				status;
	XUSHORT				channel ;
	
	/* Init Script */
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 4, &channel_set); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; 
	}
	
	status = SCRIPT_InitTest ( 5,  XFALSE, XFALSE, 5 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; 
	}
	notification_status = XSTATUS_OK;

	/* Start Live on EPG menu */
	status = XAPP_AUTO_WaitUntil (20); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live on EPG-XSI (high) */\">");
	
	/*status = MWARE_GetEpgService( &channel ) ;
	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't get the EPGService, returned: [%d]", status);*/

	status = StartLiveEPG_XSI ( FOXTEL_EPG_TRANS_CHANNEL , XTRUE) ;
	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't start live");
	
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	
	status = XAPP_AUTO_WaitUntil (40); 
	XAPP_AUTO_CheckLive ( FOXTEL_EPG_TRANS_CHANNEL, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS NSR_Script3 ( void ) {
	char script_name[100] = "NSR_Script3 - Tune to XSI-EPG while Tzav8 ";
	
	/* DESCRIPTION: */
	/*  1. Set the SGT & EGT to 2min (so they overlap)
		2. book 2 B2B recordings, and A diffent Recording on other channel (Event A,B,C).
		3. start Live on Event Ch.3, and start RB
		3. in the overlapped time try tuning into XSI-EPG screen.

	 Ch1. |---Ev. A-----|-----Ev. B---|
	                 |-*---|

	 Ch2. |-----------Ev. C-----------|

	 Ch3. ----RB-----------------------
	 
	 * overlapping GT time, which in this time you try tuing to EPG screen that need XSI info.
	*/

	/* SCENARIO:*/
	/* T0+133sec--Start Live Viewing on channel[2] */
	/* T0+155sec--Start Review Buffer recording */
	/* T0+168sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */
	/* T0+178sec--Book for recording event[1] at start_time=T0+[0]min on channel[1] */
	/* T0+182sec--Book for recording event[2] at start_time=T0+[5]min on channel[1] */
	/* T0+199sec--Start Live EPG on channel[1] */
	/* T0+224sec--Start Live Viewing on channel[2] */
	/* T0+239sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+249sec--Set speed [1000] to playback of Reviev Buffer */
	/* T0+285sec--Catch up to live */
	/* T0+631sec--Stop Review Buffer */
	/* T0+645sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+664sec--Set speed of playback to [2000] */
	/* T0+682sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+698sec--Set speed of playback to [2000] */
	/* T0+723sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+740sec--Set speed of playback to [2000] */
	/* T0+750sec--Stop Playback  */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 548021 (0H:9M:8S) */
	/*event[1]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 238168 (0H:3M:58S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 534109 (0H:8M:54S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XLONG  speed ; 
	XPROGRAM_ID  prog_id ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1239;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:20M:39S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP by: XAPP 2.0.9a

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

	notification_status = XSTATUS_OK; 

	status = XAPP_AUTO_WaitUntil (133); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (133); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+133sec--Start Live Viewing on channel[2] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[2]); 

	status = XAPP_AUTO_WaitUntil (134); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (155); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+155sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (158); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (168); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+168sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	status = XAPP_AUTO_WaitUntil (172); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (178); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+178sec--Book for recording event[1] at start_time=T0+[0]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	status = XAPP_AUTO_WaitUntil (182); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+182sec--Book for recording event[2] at start_time=T0+[5]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_AUTO_WaitUntil (182); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	status = XAPP_AUTO_WaitUntil (187); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_RCM_TunerImmediateForEPG (&conflict_exists); 

	status = XAPP_AUTO_WaitUntil (199); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+199sec--Start Live EPG on channel[1] */\">");
 	status = XAPP_LIVE_EPG (); 

	status = XAPP_AUTO_WaitUntil (223); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (224); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+224sec--Start Live Viewing on channel[2] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[2]); 

	status = XAPP_AUTO_WaitUntil (225); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (239); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+239sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (241); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (244); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (249); 
	speed=1000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+249sec--Set speed [1000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (285); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+285sec--Catch up to live */\">");
 	status = XAPP_RB_CatchUpToLive (); 

	status = XAPP_AUTO_WaitUntil (421); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (631); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+631sec--Stop Review Buffer */\">");
 	status = XAPP_RB_Stop  (); 

	status = XAPP_AUTO_WaitUntil (632); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (645); 
	status = XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, &string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+645sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status = XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	status = XAPP_AUTO_WaitUntil (664); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+664sec--Set speed of playback to [2000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (682); 
	status = XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, &string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+682sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status = XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	status = XAPP_AUTO_WaitUntil (698); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+698sec--Set speed of playback to [2000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (721); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (722); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (723); 
	status = XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, &string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+723sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status = XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	status = XAPP_AUTO_WaitUntil (740); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+740sec--Set speed of playback to [2000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (750); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+750sec--Stop Playback  */\">");
 	status = XAPP_PLAY_Stop (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	status = XAPP_AUTO_WaitUntil (753); 
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE,1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE,2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE,3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS NSR_Script4 ( void ) {
	char script_name[100] = "NSR_Script4 - Snatch from EPG-XSI screen";
	
	/* DESCRIPTION: */
	/*  1. Set the SGT & EGT to 2min (so they overlap)
		2. book 2 B2B recordings, and A diffent Recording on other channel (Event A,B,C).
		3. start Live on Event Ch.3, and start RB
		4. Before the overlappd tune into XSI-EPG screen.
		5. the XSI-EPG should be snatched 

	 Ch1. |---Ev. A-----|-----Ev. B---|
	                 |-*---|

	 Ch2. |-----------Ev. C-----------|

	 Ch3. ----RB-----------------------
	 
	 * overlapping GT time.
	*/
	
	/* script init */
	XUSHORT				channel ;
	XUSHORT				duration;
	int				Two_min, Tzav8Time, BeforeTzav8Time;
	XSTATUS				status;
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1284;


	// Test Initialization: 
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:24S ");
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

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 0 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}
	
	status = MWARE_GetEpgService( &channel ) ;
	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't get the EPGService");
	
	notification_status = XSTATUS_OK; 

	/* Setting GT so we can overlap */
	duration=2000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+0sec--SGT=[2000]msec */\">");
 	status = XAPP_SETUP_SetStartRecordGuardTime (duration);

	duration=2000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+0sec--EGT=[2000]msec */\">");
 	status = XAPP_SETUP_SetEndRecordGuardTime (duration); 
	
	/* Book all events */
	status = XAPP_AUTO_WaitUntil (10); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	status = XAPP_AUTO_WaitUntil (20); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (20); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Book for recording event[1] at start_time=T0+[5]min on channel[2] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	status = XAPP_AUTO_WaitUntil (30); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (40); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+40sec--Book for recording event[2] at start_time=T0+[0]min on channel[0] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 
	
	status = XAPP_AUTO_WaitUntil (50); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	
	/* Start Live with RB */
	status = XAPP_AUTO_WaitUntil (55);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+55sec--Start Live Viewing on channel[1] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[1]); 

	status = XAPP_AUTO_WaitUntil (65); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+65sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (68); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	/* in the time of Tzav8 Goto EPG screen, conflict should returned */
	BeforeTzav8Time = 70;
	Two_min = 2 * 60;
	Tzav8Time = 300 - 120; 
	
	status = XAPP_AUTO_WaitUntil (BeforeTzav8Time); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (BeforeTzav8Time + 20); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+%dsec--Start Live on EPG Trasnponder */\">",Tzav8Time + 20);

	status = StartLiveEPG_XSI ( FOXTEL_EPG_TRANS_CHANNEL , XFALSE) ;

	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Live on EPG didn't start");

	/* in the time of Tzav8 Goto XSI-EPG screen conflict should returned */
	status = XAPP_AUTO_WaitUntil (BeforeTzav8Time + 30); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+%dsec--Start Live on EPG-XSI */\">",Tzav8Time + 30);
	
	status = StartLiveEPG_XSI ( FOXTEL_EPG_TRANS_CHANNEL , XFALSE) ;

	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Live on EPG-XSI didn't start");
	
	/* TODO: wait to Live being snatched form EPG-XSI , check timing */
	status = XAPP_AUTO_WaitUntil (Tzav8Time); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_LIVE_SNATCHED, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_DTUNE_SNATCHED , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	/* TODO: wait for 2 notifications 
	E_XPVR_NOTIFY_START_LIVE & E_XPVR_NOTIFY_START_DTUNE  will need to calibrate manualy the timing */	
	status = XAPP_AUTO_WaitUntil (Tzav8Time + Two_min); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_LIVE, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_DTUNE, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	/* verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	status = XAPP_AUTO_WaitUntil (610); 

	XAPP_AUTO_CheckLive ( FOXTEL_EPG_TRANS_CHANNEL, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_OK, -1, XFALSE,1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING, E_XREC_ERR_REASON_OK, -1, XFALSE,2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE,3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}

XSTATUS NSR_Script5 ( void ) {
	char script_name[100] = "NSR_Script5 - Trying SFRB with Two-User Recording";
	
	
	/* DESCRIPTION: */
	/*  1. Set the SGT & EGT to 0min (so they won't overlap)
		2. book 2 B2B recordings, and A diffent Recording on other channel (Event A,B,C).
		3. start Live on Event Ch.3, and start RB	
		4. Mark Event D to be saved from Review-Buffer 
		5. conflict arise, and event D isn't book acorrding to the conflict.

	 Ch1. |---Ev. A-----|-----Ev. B---|

	 Ch2. |-----------Ev. C-----------|

	 Ch3. ----RB--------|-----Ev. D---|
	 
	 * overlapping GT time. 
	 */


	/* SCENARIO:*/
	/* T0+428sec--Start Live Viewing on channel[2] */
	/* T0+444sec--Start Review Buffer recording */
	/* T0+465sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */
	/* T0+473sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+478sec--Book for recording event[2] at start_time=T0+[15]min on channel[1] */
	/* T0+941sec--Save From Reviev Buffer rb_event[0],as event[3] */
	/* T0+942sec--Save From Reviev Buffer rb_event[1],as event[4] */
	/* T0+943sec--Save From Reviev Buffer rb_event[2],as event[5] */
	/* T0+944sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ 
	/* T0+966sec--Conflict resolution: Delete event.*/ 
	/* T0+984sec--Start Live Viewing on channel[0] */
	/* T0+1021sec--Start Playback of event[4], at speed [1000], from [0]msec */
	/* T0+1035sec--Set speed of playback to [2000] */
	/* T0+1041sec--Set speed of playback to [6000] */
	/* T0+1047sec--Set speed of playback to [12000] */
	/* T0+1053sec--Set speed of playback to [30000] */
	/* T0+1064sec--Set speed of playback to [-30000] */
	/* T0+1093sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1104sec--Set speed of playback to [2000] */
	/* T0+1112sec--Set speed of playback to [30000] */
	/* T0+1240sec--Set speed of playback to [-30000] */
	/* T0+1263sec--Start Live Viewing on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 789013 (0H:13M:9S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 538021 (0H:8M:58S) */
	/*event[2]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, duration 186392 (0H:3M:6S) */
	/*event[3]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 151452 (0H:2M:31S) */
	/*event[4]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 299500 (0H:4M:59S) */
	/*event[5]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 375040 (0H:6M:15S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[32] ; 
	int  index ; 
	int  event_index ; 
	XBOOL  only_if_resolved ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1449;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:24M:9S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP by: XAPP 2.0.9a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 423 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	status = XAPP_AUTO_WaitUntil (428); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (428); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+428sec--Start Live Viewing on channel[2] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[2]); 

	status = XAPP_AUTO_WaitUntil (444); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+444sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (446); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (465); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+465sec--Book for recording event[0] at start_time=T0+[10]min on channel[0] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	status = XAPP_AUTO_WaitUntil (473); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+473sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	status = XAPP_AUTO_WaitUntil (478); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+478sec--Book for recording event[2] at start_time=T0+[15]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	status = XAPP_AUTO_WaitUntil (482); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (483); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (782); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (936); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status = XAPP_RB_GetReviewBufferInfo (&rb_info); 

	status = XAPP_AUTO_WaitUntil (936); 
	status = XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	status = XAPP_AUTO_WaitUntil (936); 
	index=0;    
	status = XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	status = XAPP_AUTO_WaitUntil (936); 
	index=1;    
	status = XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	status = XAPP_AUTO_WaitUntil (936); 
	index=2;    
	status = XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	status = XAPP_AUTO_WaitUntil (936); 
	status = XAPP_RB_CATALOG_Close ();  

	status = XAPP_AUTO_WaitUntil (941); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+941sec--Save From Reviev Buffer rb_event[0],as event[3] */\">");
 	status = XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status = SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status = XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	status = XAPP_AUTO_WaitUntil (942); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+942sec--Save From Reviev Buffer rb_event[1],as event[4] */\">");
 	status = XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status = SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status = XAPP_RCM_DiskBooking (progs_handles.progs[4], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[4], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[4], do_commit); 

	status = XAPP_AUTO_WaitUntil (943); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+943sec--Save From Reviev Buffer rb_event[2],as event[5] */\">");
 	status = XAPP_RB_SaveItem  (rb_handles.progs[2]);  
	status = SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[2]);  

	status = XAPP_RCM_DiskBooking (progs_handles.progs[5], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[5], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+944sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">");
 	status =XAPP_RCM_BeginConflictSession (); 

	status = XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	status = XAPP_AUTO_WaitUntil (966); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+966sec--Conflict resolution: Delete event.*/ \">");
 	status = XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	status = XAPP_AUTO_WaitUntil (967); 
	only_if_resolved = XFALSE;   
	status = XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status = XAPP_RCM_Close (); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[5], do_commit); 

	status = XAPP_AUTO_WaitUntil (969); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (983); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (984); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+984sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (1021); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (1021); 
	status = XAPP_CTLG_GetProperty ( progs_handles.progs[4] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, &string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1021sec--Start Playback of event[4], at speed [1000], from [0]msec */\">");
 	status = XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	status = XAPP_AUTO_WaitUntil (1035); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1035sec--Set speed of playback to [2000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1041); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1041sec--Set speed of playback to [6000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1047); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1047sec--Set speed of playback to [12000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1053); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1053sec--Set speed of playback to [30000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1059); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (1064); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1064sec--Set speed of playback to [-30000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1072); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (1093); 
	status = XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, &string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1093sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status = XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	status = XAPP_AUTO_WaitUntil (1104); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1104sec--Set speed of playback to [2000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1112); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1112sec--Set speed of playback to [30000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1130); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (1240); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1240sec--Set speed of playback to [-30000] */\">");
 	status = XAPP_PLAY_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (1263); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (1263); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1263sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	status = XAPP_AUTO_WaitUntil (1270); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE ,0 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, -1, XFALSE ,1 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, -1, XFALSE ,2 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, -1, XFALSE ,3 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[4], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, -1, XFALSE ,4 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[5], E_XEVENT_STAT_PARTIAL_RECORDED,  E_XREC_WARN_REASON_CONFLICT, -1, XFALSE ,5 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS NSR_Script6 ( void ) {
	char script_name[100] = "NSR_Script6 - SFRB past Event with 2 User Recording";
	
	/* DESCRIPTION: */
	/*  1. Set the SGT & EGT to 0min (so they won't overlap)
		2. book 2 B2B recordings, and A diffent Recording on other channel (Event A,B,C).
		3. start Live on Event Ch.3, and start RB	
		4. Mark Event D to be saved from Review-Buffer (/#/) 
		5. No conflict arise, and event D is book saved.

	 Ch1. |---Ev. A-----|-----Ev. B---|

	 Ch2. |-----------Ev. C-----------|

	 Ch3. ----RB-Ev.D---|-----/#/-----|

	 /#/ - SFRB event D.
	*/
	

	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+1382sec--EGT=[0]min */
	/* T0+1382sec--SGT=[0]min */
	/* T0+451sec--Start Live Viewing on channel[2] */
	/* T0+466sec--Start Review Buffer recording */
	/* T0+679sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+683sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */
	/* T0+693sec--Book for recording event[2] at start_time=T0+[10]min on channel[0] */
	/* T0+960sec--Save From Reviev Buffer rb_event[0],as event[3] */
	/* T0+961sec--Save From Reviev Buffer rb_event[1],as event[4] */
	/* T0+1028sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1075sec--Start Playback of event[4], at speed [1000], from [0]msec */
	/* T0+1085sec--Start Playback of event[2], at speed [1000], from [0]msec */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 217928 (0H:3M:37S) */
	/*event[1]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 193019 (0H:3M:13S) */
	/*event[2]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 399505 (0H:6M:39S) */
	/*event[3]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 128545 (0H:2M:8S) */
	/*event[4]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 301209 (0H:5M:1S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  show ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XPVR_RB_INFO  rb_info ; 
	char  check_name[XAPP_MAX_NAME] ; 
	int  index ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XBOOL  bool_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1279;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:19S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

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

	notification_status = XSTATUS_OK; 

	duration=0;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1382sec--EGT=[0]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	show=XTRUE;    
	status |= XAPP_SETUP_SetShowRedundantSubtitle  (show); 

	duration=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1382sec--SGT=[0]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (451); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[2], &conflict_exists); 

	XAPP_AUTO_WaitUntil (451); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+451sec--Start Live Viewing on channel[2] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[2]); 

	XAPP_AUTO_WaitUntil (466); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+466sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (468); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (679); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+679sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (683); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (683); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+683sec--Book for recording event[1] at start_time=T0+[15]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (693); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+693sec--Book for recording event[2] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (697); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (902); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (904); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (949); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (949); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (949); 
	index=0;    
	status |= XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (949); 
	index=1;    
	status |= XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (949); 
	index=2;    
	status |= XAPP_RB_GetItem (index, &rb_handles.progs[2], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (949); 
	status |= XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (960); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+960sec--Save From Reviev Buffer rb_event[0],as event[3] */\">");
 	status |= XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status |= SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (961); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+961sec--Save From Reviev Buffer rb_event[1],as event[4] */\">");
 	status |= XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |= SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[4], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[4], do_commit); 

	XAPP_AUTO_WaitUntil (1028); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1028sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1029); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1075); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[4] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1075sec--Start Playback of event[4], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1085); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1085sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1105); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 217928, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 297966, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 502477, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, 128545, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[4], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 301209, XFALSE, 4, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(5, 5, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}



XSTATUS NSR_Script7 ( void ) {

	char script_name[100] = "NSR_Script7 - SFRB current Event with Tazv8";

	/* DESCRIPTION: */
	/*  1. Set the SGT & EGT to 2min (so they overlap)
		2. book 2 recordings (Event A & B)
		3. Start Live on Event Ch.3, and start RB	
		4. Mark Event D to be saved from Review-Buffer (/#/) 
		5. No conflict arise, and event D is book saved, event that was 2SR in the time of the booking (Tazv8)

	 Ch1. |---Ev. A-----|-------------|
				    |---*---|
	 Ch2. |-------------|----Ev. B----|

	 Ch3. |----RB-Ev.D--/#/-----------|

	 /#/ - SFRB event D.
	 * - overlapped GT of event A & B.
	*/	

	/* script init */
	XUSHORT				duration;
	int				Tzav8Time;
	XSTATUS				status;
	XPVR_RB_INFO rb_info;
	XUCHAR		*check_name = "";
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int index;


	// Test Initialization: 
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:24S ");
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

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 0 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}
	
	notification_status = XSTATUS_OK; 
	/* Setting GT so we overlap */
	duration=2000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+0sec--SGT=[0]msec */\">");
 	status = XAPP_SETUP_SetStartRecordGuardTime (duration);

	duration=2000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+0sec--EGT=[0]msec */\">");
 	status = XAPP_SETUP_SetEndRecordGuardTime (duration); 
	/* Book all events */
	status = XAPP_AUTO_WaitUntil (10); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	status = XAPP_AUTO_WaitUntil (20); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (20); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Book for recording event[1] at start_time=T0+[5]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	status = XAPP_AUTO_WaitUntil (30); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	
	/* Start Live with RB */
	status = XAPP_AUTO_WaitUntil (55);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+55sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	status = XAPP_AUTO_WaitUntil (65); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+65sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (68); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	
	/* SFRB an  current event that will not conflict with the other events */
	Tzav8Time = 300 - 120;
	
	status = XAPP_AUTO_WaitUntil (Tzav8Time + 20);
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status = XAPP_RB_GetReviewBufferInfo (&rb_info); 

	status = XAPP_AUTO_WaitUntil (Tzav8Time + 21); 
	status = XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	status = XAPP_AUTO_WaitUntil (Tzav8Time + 22); 
	index=0;    
	status = XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );    

	status = XAPP_AUTO_WaitUntil (Tzav8Time + 22); 
	status = XAPP_RB_CATALOG_Close ();  

	status = XAPP_AUTO_WaitUntil (Tzav8Time + 23); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+847sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
	status = XAPP_RB_SaveItem  (rb_handles.progs[0]);  
	status = SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[0]);  

	status = XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	
	if (conflict_exists) {
			XAPP_Debug(X_OK, "Conflict exist, and shouldn't , SCRIPT FAILED");
			verification_ok = XFALSE;
	}
	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	/* verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	
	status = XAPP_AUTO_WaitUntil (610);
	
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok; 
	}
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_OK, -1, XFALSE ,1 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING, E_XREC_ERR_REASON_OK, -1, XFALSE ,2 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE ,3 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;	
}

XSTATUS NSR_Script8 ( void ) {

	char script_name[100] = "NSR_Script8 - Ch. Change while 2SR";
	/* DESCRIPTION: */
	/*  1. Start Live on Event Ch.3, and start RB	
		2. book 2SR recordings, (A & B).
		3. Change channels between Ch1, Ch2, Ch3 

	 Ch1. |---Ev. A-----|-------------|
	 Ch2. |---Ev. B-----|-------------|
	 Ch3. ----RB------/#/-------------|

	 /#/ - Rewind into RB.
	*/

	/* script init */
	
	int				currTime, ch, i = 0;
	XSTATUS				status;
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;


	// Test Initialization: 
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:24S ");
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

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 0 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}
	
	notification_status = XSTATUS_OK; 

	/* Start live and RB */
	status |= XAPP_AUTO_WaitUntil (10);
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	status |= XAPP_AUTO_WaitUntil (20); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	status |= XAPP_AUTO_WaitUntil (23); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status |= XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	/* Book current 2SR events */
	status |= XAPP_AUTO_WaitUntil (25); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+25sec--Book for recording event[0] at start_time=T0+[0]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit);

	status |= XAPP_AUTO_WaitUntil (35); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+25sec--Book for recording event[0] at start_time=T0+[0]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit);

	status |= XAPP_AUTO_WaitUntil (45); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status |= XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	/* Channel change into Recording channels (maybe in a a loop)*/
	status |= XAPP_AUTO_WaitUntil (50);
	currTime = 50;
	ch = 0;
	for (i;i<=20;i++)
	{
		ch = ch + 1;
		if (ch == 3) {ch = 0;}
		currTime = currTime + 10;
		status |= XAPP_AUTO_WaitUntil (currTime);

        status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[ch], &conflict_exists);

		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+%dsec--Start Live Viewing on channel[%d] */\">", currTime, ch);
 		status |= XAPP_LIVE_Viewing (channel_set.channels[ch]); 
		
		currTime = currTime + 10;
		status |= XAPP_AUTO_WaitUntil (currTime); 

		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+%dsec--Start Review Buffer recording */\">", currTime);
 		status |= XAPP_RB_Start (); 
		
	}

	/* verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	
	status |= XAPP_AUTO_WaitUntil (currTime + 5);
	
	XAPP_AUTO_CheckLive ( channel_set.channels[ch], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok; 
	}
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_OK, -1, XFALSE ,1 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_OK, -1, XFALSE ,2 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;	
}

XSTATUS NSR_Script9 ( void ) {

	char script_name[100] = "NSR_Script9 - Playback of RB while 2SR on other channels";
	
	/* DESCRIPTION: */
	/*  1. start Live on Event Ch.3, and start RB	
		2. book 2SR recordings, (A & B).
		3. Rewind into RB in diffrent speeds (/#/) 

	 Ch1. |---Ev. A-----|-------------|
	 Ch2. |---Ev. B-----|-------------|
	 Ch3. ----RB------/#/-------------|

	 /#/ - Rewind into RB.
	*/
/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+324sec--Start Live Viewing on channel[0] */
	/* T0+333sec--Start Review Buffer recording */
	/* T0+356sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */
	/* T0+364sec--Book for recording event[1] at start_time=T0+[5]min on channel[2] */
	/* T0+375sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+385sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+394sec--Set speed [2000] to playback of Reviev Buffer */
	/* T0+398sec--Set speed [6000] to playback of Reviev Buffer */
	/* T0+405sec--Set speed [12000] to playback of Reviev Buffer */
	/* T0+410sec--Catch up to live */
	/* T0+425sec--Set speed [0] to playback of Reviev Buffer */
	/* T0+437sec--Set speed [-30000] to playback of Reviev Buffer */
	/* T0+444sec--Set speed [30000] to playback of Reviev Buffer */
	/* T0+449sec--Catch up to live */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 101010 (0H:1M:41S) */
	/*event[1]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 92996 (0H:1M:32S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XLONG  speed ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 744;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:12M:24S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP by: XAPP 2.0.9a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 317 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	status = XAPP_AUTO_WaitUntil (323); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (324); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+324sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	status = XAPP_AUTO_WaitUntil (333); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+333sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (335); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (356); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+356sec--Book for recording event[0] at start_time=T0+[5]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	status = XAPP_AUTO_WaitUntil (360); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (364); 
	is_hd  = XFALSE;   
	delta = 5;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+364sec--Book for recording event[1] at start_time=T0+[5]min on channel[2] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	status = XAPP_AUTO_WaitUntil (368); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (375); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+375sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (385); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+385sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (389); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (394); 
	speed=2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+394sec--Set speed [2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (398); 
	speed=6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+398sec--Set speed [6000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (405); 
	speed=12000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+405sec--Set speed [12000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (407); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (410); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+410sec--Catch up to live */\">");
 	status = XAPP_RB_CatchUpToLive (); 

	status = XAPP_AUTO_WaitUntil (425); 
	speed=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+425sec--Set speed [0] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (437); 
	speed=-30000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+437sec--Set speed [-30000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (440); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (444); 
	speed=30000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+444sec--Set speed [30000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (449); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (449); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+449sec--Catch up to live */\">");
 	status = XAPP_RB_CatchUpToLive (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	status = XAPP_AUTO_WaitUntil (460); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE ,1 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, -1, XFALSE ,2 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;


}
XSTATUS NSR_Script10 ( void ) {

	char script_name[100] = "NSR_Script10 - User Can't book more then 2SR (RCM Hook)";
	/* DESCRIPTION: */
	/*  1. book 2SR recordings, (A & B).
		2. Try Booking a 3rd Recording, conflict should arise  

	 Ch1. |---Ev. A-----|-------------|
	 Ch2. |---Ev. B-----|-------------|
	 Ch3. |---Ev. C-------------------|
	*/

	/* script init */
	XSTATUS				status;
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;


	// Test Initialization: 
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:21M:24S ");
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

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 0 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}
	
	notification_status = XSTATUS_OK;
	/* Book 2SR Evnets */
	status = XAPP_AUTO_WaitUntil (10); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Book for recording event[0] at start_time=T0+[0]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit);
	
	status = XAPP_AUTO_WaitUntil (20); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (20); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Book for recording event[1] at start_time=T0+[0]min on channel[2] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit);

	status = XAPP_AUTO_WaitUntil (30); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	/* Book 3rd Recording, conflict should rise. */
	status = XAPP_AUTO_WaitUntil (50); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+50sec--Book for recording event[2] at start_time=T0+[0]min on channel[0] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	
	if (!conflict_exists) {
			XAPP_Debug(X_OK, "Conflict should exist, and didn't, SCRIPT FAILED");
			verification_ok = XFALSE;
	}

	status = XAPP_AUTO_WaitUntil (51);
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+51sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">");
 	
	status |= XAPP_RCM_BeginConflictSession (); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (55); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+972sec--Conflict resolution: Press back.*/ \">");
	status |= XAPP_RCM_Close (); 
	
		
	do_commit=XFALSE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit);

	status = XAPP_AUTO_WaitUntil (60); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	
	/* verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	
	status = XAPP_AUTO_WaitUntil (300); 

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDING, E_XREC_ERR_REASON_OK, -1, XFALSE ,1 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING, E_XREC_ERR_REASON_OK, -1, XFALSE ,2 , &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS NSR_Script10b ( void ) {

	char script_name[100] = "NSR_Script10b - 3rd recording (high prio) stop other recordings";
	/* DESCRIPTION: */
	/*  1. book 2SR recordings, (A & B).
		2. Try Booking a 3rd Recording with higher priority , with going into conflict.  

	 Ch1. |---Ev. A-----|-------------|
	 Ch2. |---Ev. B-----|-------------|
	 Ch3. |---Ev. C-------------------|
	*/


	/* SCENARIO:*/
	/* T0+406sec--Start Live Viewing on channel[1] */
	/* T0+421sec--Start Review Buffer recording */
	/* T0+443sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */
	/* T0+458sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */
	/* T0+494sec--Book for recording event[2] at start_time=T0+[10]min on channel[0] */
	/* T0+553sec--Set property [26=E_XCATALOG_PROP_KEEP] of event [2] to value [XTRUE] */
	/* T0+1067sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1097sec--Set speed of playback to [2000] */
	/* T0+1104sec--Set speed of playback to [6000] */
	/* T0+1115sec--Set speed of playback to [12000] */
	/* T0+1137sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1152sec--Set speed of playback to [2000] */
	/* T0+1164sec--Set speed of playback to [6000] */
	/* T0+1187sec--Set speed of playback to [12000] */
	/* T0+1202sec--Set speed of playback to [0] */
	/* T0+1219sec--Start Live Viewing on channel[1] */
	/* T0+1231sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 871723 (0H:14M:31S) */
	/*event[1]: status E_XEVENT_STAT_FAILED_RECORDING, reason E_XREC_WARN_REASON_CONFLICT, duration 0 (0H:0M:0S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 763796 (0H:12M:43S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	XCATALOG_PROP  prop ; 
	XBOOL  bool_val ; 
	XPROGRAM_ID  prog_id ; 
	XLONG  speed ; 
	XPOSITION_OFFSET  origin ; 
	XLONG  position_in_ms ; 
	XDATA  data_val ; 
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1564;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:26M:4S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 2, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 387 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (405); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (406); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+406sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (421); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+421sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (424); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (443); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+443sec--Book for recording event[0] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (458); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+458sec--Book for recording event[1] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (483); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (494); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+494sec--Book for recording event[2] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (553); 
	prop = 26;    
	bool_val=XTRUE;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+553sec--Set property [26=E_XCATALOG_PROP_KEEP] of event [2] to value [XTRUE] */\">");
 	status |= XAPP_CTLG_SetPropBool  (progs_handles.progs[2] , prop, bool_val); 

	XAPP_AUTO_WaitUntil (554); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (557); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1067); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1067sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1097); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1097sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1104); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1104sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1115); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1115sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1137); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1137sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1152); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1152sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1164); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1164sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1187); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1187sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1201); 

	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 
	speed=0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1202sec--Set speed of playback to [0] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1219); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1219); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1219sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (1231); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1231sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1321); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1350); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 871723, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_FAILED_RECORDING, E_XREC_WARN_REASON_CONFLICT, 0, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 763796, XTRUE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(4, 3, 2, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS NSR_Script11 ( void ) {

	char script_name[100] = "NSR_Script11 - SFRB from the Grid (While Live on EPG-XSI)";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+583sec--Start Live Viewing on channel[0] */
	/* T0+589sec--Start Review Buffer recording */
	/* T0+614sec--Start Live EPG on channel[0] */
	/* T0+634sec--Save From Reviev Buffer rb_event[1],as event[0] */
	/* T0+676sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+726sec--Set speed of playback to [2000] */
	/* T0+755sec--Set speed of playback to [2000] */
	/* T0+759sec--Set speed of playback to [6000] */
	/* T0+780sec--Set speed of playback to [-2000] */
	/* T0+788sec--Set speed of playback to [0] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 216006 (0H:3M:36S) */

	/* SCRIPT : */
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
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 837;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:13M:57S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 0, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 571 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (583); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (583); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+583sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (589); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+589sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (591); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status |= XAPP_RCM_TunerImmediateForEPG (&conflict_exists); 

	status |= XAPP_AUTO_WaitUntil (614); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+614sec--Start Live EPG on channel */\">");
 	status |= XAPP_LIVE_EPG (); 

	XAPP_AUTO_WaitUntil (626); 
	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));  
	status |= XAPP_RB_GetReviewBufferInfo (&rb_info); 

	XAPP_AUTO_WaitUntil (626); 
	status |= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 

	XAPP_AUTO_WaitUntil (626); 
	index=0;    
	status |= XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (626); 
	index=1;    
	status |= XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  

	XAPP_AUTO_WaitUntil (627); 
	status |= XAPP_RB_CATALOG_Close ();  

	XAPP_AUTO_WaitUntil (634); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+634sec--Save From Reviev Buffer rb_event[1],as event[0] */\">");
 	status |= XAPP_RB_SaveItem  (rb_handles.progs[1]);  
	status |= SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[1]);  

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (676); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+676sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (726); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+726sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (755); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+755sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (759); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+759sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (769); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (780); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+780sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (788); 
	speed=0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+788sec--Set speed of playback to [0] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (807); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 216006, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(1, 1, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}



XSTATUS NSR_Script12 ( void ) {

	char script_name[100] = "NSR_Script12 - Returning to active RB (Live + Playback of RB)";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+131sec--Start Live Viewing on channel[0] */
	/* T0+154sec--Start Review Buffer recording */
	/* T0+169sec--Start Live EPG on channel[0] */
	/* T0+365sec--Start Live Viewing on channel[0] */
	/* T0+373sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+383sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+385sec--Set speed [-2000] to playback of Reviev Buffer */
	/* T0+390sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+415sec--Start Live EPG on channel[0] */
	/* T0+472sec--Start Live Viewing on channel[0] */
	/* T0+483sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+491sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+493sec--Set speed [-6000] to playback of Reviev Buffer */
	/* T0+501sec--Set speed [2000] to playback of Reviev Buffer */
	/* T0+520sec--Set speed [-30000] to playback of Reviev Buffer */
	/* T0+527sec--Set speed [12000] to playback of Reviev Buffer */
	/* T0+535sec--Catch up to live */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */

	/* SCRIPT : */
	XLONG  speed ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 1028;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:17M:8S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: FSOP by: XAPP 2.0.9a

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

	notification_status = XSTATUS_OK; 

	status = XAPP_AUTO_WaitUntil (131); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (131); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+131sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	status = XAPP_AUTO_WaitUntil (154); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+154sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (156); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_RCM_TunerImmediateForEPG (&conflict_exists); 

	status = XAPP_AUTO_WaitUntil (169); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+169sec--Start Live EPG on channel[0] */\">");
 	status = XAPP_LIVE_EPG (); 

	status = XAPP_AUTO_WaitUntil (365); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (365); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+365sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	status = XAPP_AUTO_WaitUntil (366); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (373); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+373sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (375); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (379); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (383); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+383sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (384); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (385); 
	speed=-2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+385sec--Set speed [-2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (386); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (390); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+390sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (391); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_RCM_TunerImmediateForEPG (&conflict_exists); 

	status = XAPP_AUTO_WaitUntil (415); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+415sec--Start Live EPG on channel[0] */\">");
 	status = XAPP_LIVE_EPG (); 

	status = XAPP_AUTO_WaitUntil (472); 
	status = XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	status = XAPP_AUTO_WaitUntil (472); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+472sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	status = XAPP_AUTO_WaitUntil (473); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (483); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+483sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (485); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	status = XAPP_AUTO_WaitUntil (488); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (491); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+491sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (492); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (493); 
	speed=-6000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+493sec--Set speed [-6000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (494); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (501); 
	speed=2000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+501sec--Set speed [2000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (516); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (520); 
	speed=-30000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+520sec--Set speed [-30000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (522); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_BEGIN , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (527); 
	speed=12000;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+527sec--Set speed [12000] to playback of Reviev Buffer */\">");
 	status = XAPP_RB_SetSpeed (speed); 

	status = XAPP_AUTO_WaitUntil (529); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;

	status = XAPP_AUTO_WaitUntil (535); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+535sec--Catch up to live */\">");
 	status = XAPP_RB_CatchUpToLive (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	status = XAPP_AUTO_WaitUntil (543); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	SCRIPT_TermScript (script_name);
	return script_status;

}


XSTATUS NSR_Script13 ( void ) {
	
	char script_name[100] = "NSR_Script13 - Tazv8_case1_NDSqc00160926";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+840sec--Start Live Viewing on channel[1] */
	/* T0+853sec--Start Review Buffer recording */
	/* T0+867sec--Book for recording event[0] at start_time=T0+[30]min on channel[4] */
	/* T0+885sec--Book for recording event[1] at start_time=T0+[30]min on channel[3] */
	/* T0+900sec--Book for recording event[2] at start_time=T0+[30]min on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [1]. */
	/*event[0]: status E_XEVENT_STAT_FAILED_RECORDING, reason E_XREC_WARN_REASON_CONFLICT, duration 0 (0H:0M:0S) */
	/*event[1]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 793004 (0H:13M:13S) */
	/*event[2]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 792983 (0H:13M:12S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 3445;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:57M:25S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 6, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 30,  XTRUE, XTRUE, 831 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (840); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[1], &conflict_exists); 

	XAPP_AUTO_WaitUntil (840); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+840sec--Start Live Viewing on channel[1] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[1]); 

	XAPP_AUTO_WaitUntil (853); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+853sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (855); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (867); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+867sec--Book for recording event[0] at start_time=T0+[30]min on channel[4] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[4], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (885); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+885sec--Book for recording event[1] at start_time=T0+[30]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (900); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+900sec--Book for recording event[2] at start_time=T0+[30]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (1682); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1683); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1683); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2100); 

	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2475); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_FAILED_RECORDING, E_XREC_WARN_REASON_CONFLICT, 0, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 793004, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 792983, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(7, 3, 4, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
XSTATUS NSR_Script14 ( void ) {

	char script_name[100] = "NSR_Script14 - Tazv8_case2_NDSqc00160176";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+1014sec--Start Live Viewing on channel[0] */
	/* T0+1025sec--Start Review Buffer recording */
	/* T0+1084sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */
	/* T0+1121sec--Book for recording event[1] at start_time=T0+[20]min on channel[2] */
	/* T0+1137sec--Book for recording event[2] at start_time=T0+[30]min on channel[3] */
	/* T0+1822sec--Book for recording event[3] at start_time=T0+[30]min on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 832023 (0H:13M:52S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 700145 (0H:11M:40S) */
	/*event[2]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 338482 (0H:5M:38S) */
	/*event[3]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 992023 (0H:16M:32S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2814;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:46M:54S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 3, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 30,  XTRUE, XTRUE, 1006 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (1014); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1014); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1014sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1025); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1025sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1028); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1084); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1084sec--Book for recording event[0] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1088); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1121); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1121sec--Book for recording event[1] at start_time=T0+[20]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (1125); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1137); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1137sec--Book for recording event[2] at start_time=T0+[30]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (1682); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1822); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1822sec--Book for recording event[3] at start_time=T0+[30]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1825); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1920); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2018); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 832023, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, 700145, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 338482, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 992023, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(5, 4, 2, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS NSR_Script15 ( void ) {

	char script_name[100] = "NSR_Script15 - Tazv8_case3_NDSqc00160272";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+325sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */
	/* T0+352sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */
	/* T0+403sec--Book for recording event[2] at start_time=T0+[10]min on channel[0] */
	/* T0+405sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ 
	/* T0+1000sec--Conflict resolution: Cancel event[].*/ 
	/* T0+1328sec--Start Playback of event[1], at speed [1000], from [0]msec */
	/* T0+1355sec--Set speed of playback to [2000] */
	/* T0+1365sec--Set speed of playback to [6000] */
	/* T0+1386sec--Set speed of playback to [1000] */
	/* T0+1422sec--Start Playback of event[0], at speed [1000], from [0]msec */
	/* T0+1433sec--Set speed of playback to [2000] */
	/* T0+1439sec--Set speed of playback to [6000] */
	/* T0+1445sec--Set speed of playback to [12000] */
	/* T0+1452sec--Set speed of playback to [30000] */
	/* T0+1470sec--Set speed of playback to [-30000] */
	/* T0+1477sec--Start Playback of event[2], at speed [1000], from [0]msec */
	/* T0+1488sec--Set speed of playback to [2000] */
	/* T0+1495sec--Set speed of playback to [1000] */
	/* T0+1506sec--Set speed of playback to [-2000] */
	/* T0+1514sec--Set speed of playback to [1000] */

	/* TEST RESULTS: */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 522339 (0H:8M:42S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 838729 (0H:13M:58S) */
	/*event[2]: status E_XEVENT_STAT_PARTIAL_RECORDED, reason E_XREC_WARN_REASON_WRONG_TIMING, duration 314004 (0H:5M:14S) */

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
	int script_duration_sec = 1852;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:30M:52S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 5, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 283 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (325); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+325sec--Book for recording event[0] at start_time=T0+[10]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (352); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+352sec--Book for recording event[1] at start_time=T0+[10]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (403); 
	is_hd  = XFALSE;   
	delta = 10;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+403sec--Book for recording event[2] at start_time=T0+[10]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 


	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+405sec--Conflict [XAPP_RCM_CLASH_TYPE_RECORDING] opened.*/ \">");
 	status =XAPP_RCM_BeginConflictSession (); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	status |= XAPP_RCM_StartQuery (E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED, conflict_handles, &actual_jobs); 

	XAPP_AUTO_WaitUntil (480); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (481); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1000); 
	event_index=0;     

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1000sec--Conflict resolution: Cancel event[].*/ \">");
 	status |= XAPP_RCM_DeleteEvent (event_index, &is_resolved); 

	XAPP_AUTO_WaitUntil (1002); 
	only_if_resolved = XFALSE;   
	status |= XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); 

	status |= XAPP_RCM_Close (); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (1003); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1005); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1319); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1320); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1328); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1328sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1355); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1355sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1365); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1365sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1386); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1386sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1422); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1422sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1433); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1433sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1439); 
	speed=6000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1439sec--Set speed of playback to [6000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1445); 
	speed=12000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1445sec--Set speed of playback to [12000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1452); 
	speed=30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1452sec--Set speed of playback to [30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1463); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_REACHED_END , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1470); 
	speed=-30000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1470sec--Set speed of playback to [-30000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1477); 
	status |= XAPP_CTLG_GetProperty ( progs_handles.progs[2] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); 
 	speed=1000;    
	origin=0;   
	position_in_ms=0;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1477sec--Start Playback of event[2], at speed [1000], from [0]msec */\">");
 	status |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 

	XAPP_AUTO_WaitUntil (1488); 
	speed=2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1488sec--Set speed of playback to [2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1495); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1495sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1506); 
	speed=-2000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1506sec--Set speed of playback to [-2000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	XAPP_AUTO_WaitUntil (1514); 
	speed=1000;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1514sec--Set speed of playback to [1000] */\">");
 	status |= XAPP_PLAY_SetSpeed (speed); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (1534); 

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, 522339, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 838729, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_PARTIAL_RECORDED, E_XREC_WARN_REASON_WRONG_TIMING, 314004, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(3, 3, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
XSTATUS NSR_Script16 ( void ) {

	char script_name[100] = "NSR_Script16 - Tazv8_case4_NDSqc00160812";
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+2020sec--EGT=[5]min */
	/* T0+2020sec--SGT=[5]min */
	/* T0+1635sec--Start Live Viewing on channel[0] */
	/* T0+1641sec--Book for recording event[0] at start_time=T0+[30]min on channel[0] */
	/* T0+1655sec--Start Review Buffer recording */
	/* T0+1674sec--Book for recording event[1] at start_time=T0+[30]min on channel[3] */
	/* T0+1679sec--Book for recording event[2] at start_time=T0+[35]min on channel[3] */
	/* T0+1682sec--Book for recording event[3] at start_time=T0+[40]min on channel[3] */
	/* T0+2244sec--Stop recording of event[0] */
	/* T0+2278sec--Resume recording of event[0] */
	/* T0+2388sec--Start Live Viewing on channel[3] */
	/* T0+2398sec--Start Review Buffer recording */

	/* TEST RESULTS: */
	/*Live is on channel [3]. */
	/*event[0]: status E_XEVENT_STAT_RECORDING, reason E_XREC_ERR_REASON_REQUESTED, duration 805517 (0H:13M:25S) */
	/*event[1]: status E_XEVENT_STAT_FAILED_RECORDING, reason E_XREC_ERR_REASON_UNKNOWN, duration 0 (0H:0M:0S) */
	/*event[2]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 646987 (0H:10M:46S) */
	/*event[3]: status E_XEVENT_STAT_RECORDING, reason  E_XREC_ERR_REASON_OK, duration 647496 (0H:10M:47S) */

	/* SCRIPT : */
	XDURATION  duration ; 
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2645;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:44M:5S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 3, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 30,  XTRUE, XTRUE, 1606 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	duration=300000;  

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2020sec--EGT=[5]min */\">");
 	status |= XAPP_SETUP_SetEndRecordGuardTime (duration); 

	duration=300000;    

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2020sec--SGT=[5]min */\">");
 	status |= XAPP_SETUP_SetStartRecordGuardTime (duration); 

	XAPP_AUTO_WaitUntil (1634); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (1635); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1635sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (1641); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1641sec--Book for recording event[0] at start_time=T0+[30]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (1644); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1655); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1655sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	XAPP_AUTO_WaitUntil (1674); 
	is_hd  = XFALSE;   
	delta = 30;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1674sec--Book for recording event[1] at start_time=T0+[30]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (1678); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1679); 
	is_hd  = XFALSE;   
	delta = 35;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1679sec--Book for recording event[2] at start_time=T0+[35]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (1682); 
	is_hd  = XFALSE;   
	delta = 40;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1682sec--Book for recording event[3] at start_time=T0+[40]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (1804); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2102); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2244); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2244sec--Stop recording of event[0] */\">");
 	status |= XAPP_CTLG_StopRecording  (progs_handles.progs[0]); 

	XAPP_AUTO_WaitUntil (2278); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2278sec--Resume recording of event[0] */\">");
 	status |= XAPP_CTLG_ResumeRecording  (progs_handles.progs[0]); 

	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (2388); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[3], &conflict_exists); 

	XAPP_AUTO_WaitUntil (2388); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2388sec--Start Live Viewing on channel[3] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[3]); 


	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2393); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2393); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2394); 

	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (2398); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+2398sec--Start Review Buffer recording */\">");
 	status |= XAPP_RB_Start (); 

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2449); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[3], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDING, E_XREC_ERR_REASON_REQUESTED, 805517, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_FAILED_RECORDING, E_XREC_ERR_REASON_UNKNOWN, 0, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 646987, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDING,  E_XREC_ERR_REASON_OK, 647496, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(4, 4, 2, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}

XSTATUS NSR_Script17 ( void ) {
    char script_name[100] = "NSR_Script17 - Tazv8_case5_NDSqc00159066";
	
	
	/* DESCRIPTION: */
	/*              */


	/* SCENARIO:*/
	/* T0+362sec--Start Live Viewing on channel[0] */
	/* T0+398sec--Book for recording event[0] at start_time=T0+[15]min on channel[2] */
	/* T0+408sec--Book for recording event[1] at start_time=T0+[15]min on channel[3] */
	/* T0+424sec--Book for recording event[2] at start_time=T0+[20]min on channel[1] */
	/* T0+443sec--Book for recording event[3] at start_time=T0+[20]min on channel[0] */

	/* TEST RESULTS: */
	/*Live is on channel [0]. */
	/*event[0]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 538256 (0H:8M:58S) */
	/*event[1]: status E_XEVENT_STAT_RECORDED, reason E_XREC_WARN_REASON_CONFLICT, duration 418966 (0H:6M:58S) */
	/*event[2]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 839062 (0H:13M:59S) */
	/*event[3]: status E_XEVENT_STAT_RECORDED, reason  E_XREC_ERR_REASON_OK, duration 718419 (0H:11M:58S) */

	/* SCRIPT : */
	XBOOL  is_hd ; 
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;
	int script_duration_sec = 2354;

	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XSTATUS_OK, "The max script duration is 0H:39M:14S ");
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	// Script was generated on tree version: NSR_2.0.6rc2 by: XAPP 2.1.10a

	// Test Initialization: 

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 7, &channel_set); 
	if (status != XSTATUS_OK) {
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	status = SCRIPT_InitTest ( 10,  XTRUE, XTRUE, 350 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status;
	}

	// Test Execution: 

	notification_status = XSTATUS_OK; 

	XAPP_AUTO_WaitUntil (362); 
	status |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[0], &conflict_exists); 

	XAPP_AUTO_WaitUntil (362); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+362sec--Start Live Viewing on channel[0] */\">");
 	status |= XAPP_LIVE_Viewing (channel_set.channels[0]); 

	XAPP_AUTO_WaitUntil (398); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+398sec--Book for recording event[0] at start_time=T0+[15]min on channel[2] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[2], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

	XAPP_AUTO_WaitUntil (408); 
	is_hd  = XFALSE;   
	delta = 15;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+408sec--Book for recording event[1] at start_time=T0+[15]min on channel[3] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[3], delta,  &progs_handles.progs[1], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 

	XAPP_AUTO_WaitUntil (424); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+424sec--Book for recording event[2] at start_time=T0+[20]min on channel[1] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[2], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[2], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[2], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[2], do_commit); 

	XAPP_AUTO_WaitUntil (443); 
	is_hd  = XFALSE;   
	delta = 20;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+443sec--Book for recording event[3] at start_time=T0+[20]min on channel[0] */\">");
 	status |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[3], is_hd); 
	progs_handles.num_progs++; 
 
	status |= XAPP_RCM_DiskBooking (progs_handles.progs[3], &conflict_exists); 

	status |= XAPP_RCM_TunerBooking (progs_handles.progs[3], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (progs_handles.progs[3], do_commit); 

	XAPP_AUTO_WaitUntil (782); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (782); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1082); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1202); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1203); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1320); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1922); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	XAPP_AUTO_WaitUntil (1922); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD , &notify_payload ) ;
	XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	// Test Verification:

	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");

	functions_status = status; 

	XAPP_AUTO_WaitUntil (2000); 

	status = XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status = XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 538256, XFALSE, 0, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[1], E_XEVENT_STAT_RECORDED, E_XREC_WARN_REASON_CONFLICT, 418966, XFALSE, 1, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[2], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 839062, XFALSE, 2, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckVerification (progs_handles.progs[3], E_XEVENT_STAT_RECORDED,  E_XREC_ERR_REASON_OK, 718419, XFALSE, 3, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	status = XAPP_AUTO_CheckCatalogState(4, 4, 0, 0, 0, 0, 0, XTRUE, &catalog_status );

	SCRIPT_TermScript (script_name);
	return script_status;

}
XSTATUS NSR_Check_bDom_4Tuner ( void ) {
	char script_name[100] = "NSR_Check_bDom_4Tuner";
	/* DESCRIPTION: Starting live on diffrent tuner to check if bdom is recived via diffrent tuenrs. */

	XSTATUS				status;
	XUSHORT				channel ;
	XPVR_DTUNE_HANDLE	dtune_handle;
	int cur_time = 0,i,j;


	/* Script Init*/
	SCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	Script_InitHandlesArrays(); 

	status = XAPP_AUTO_GetChannelSet ( 4, &channel_set); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "XAPP_AUTO_GetChannelSet failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; 
	}
	
	status = SCRIPT_InitTest ( 5,  XFALSE, XFALSE, 5 ); 
	if (status != XSTATUS_OK) { 
		XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
		verification_ok=XFALSE;
		SCRIPT_TermScript (script_name);
		return status; 
	}
	notification_status = XSTATUS_OK;
	/* stop the DTune */
	dtune_handle = XAPP_Get_Xapp_Dtune_handle();
	XAPP_XPVR_StopDtune(dtune_handle);

	/* Start Live on scramble */
	status = XAPP_AUTO_WaitUntil (20); 
	cur_time = 20;
	for(j = 0;j<=70;j++) {
		for(i = 1;i<=4;i++) {
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+%dsec--Start Live on tuner #%d */\">", cur_time, i);

			status = XAPP_LIVE_Viewing_onTuner ( channel_set.channels[0] , i) ;

			if (status != XSTATUS_OK)
				XAPP_Debug (XAPP_ERROR, "Didn't start live");

			cur_time = cur_time + 420; // 7min  
			status = XAPP_AUTO_WaitUntil (cur_time);
		}
	}
	/* Put the Dtune back */ 
	dtune_handle = XAPP_Get_Xapp_Dtune_handle();
	status = XPVR_StopDtune (dtune_handle);
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (cur_time + 40); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}
/*===========================================================================*/
/* Private implantmation, will be transfer to right place in time.           */
/*===========================================================================*/
XSTATUS StartLiveEx ( _in_ XUSHORT channel_key,				    		 
				    _in_ XPVR_LIVE_PARAMS_HANDLE liveParams ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key             
	  \- config     	 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;
	XSTATUS				notify_stat;
	XTIME				xtime ;
	MW_EVENT_REF		event_ref ;
	XLOCATOR			xloc ;
        XLOCATOR			xdec ;     
	MWARE_TIME			current_time ; 
	int					dest ;
	XCONNECTION			live_connection ;
	XUSHORT				channel;
	XNOTIFY_PAYLOAD		notify_payload ;
        int timeout;
        int time_depth;
	MWARE_SERVICE_REF	serviceRef;

	status = XAPP_GetDestination ( &dest ) ;
	
	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;
	
	/* No channel key, make null locator */
	if ( channel_key == XAPP_ILLEGAL_CHANNEL )
	{
		status = XMW_LOCATOR_MakeNull ( &xloc ) ;
	}

	else{

		status = MWARE_GetCurrentTime ( &current_time ) ;
		XAPP_Debug ( status, "MWARE_GetCurrentTime: current_time [%d], returned status [%d]", current_time.time , status) ;

		xtime.milli = current_time.milli ;
		xtime.time  = current_time.time ;

		status = MWARE_GetServiceRef ((XULONG)channel_key, &serviceRef);
		status = MW_EVENT_REF_WRAPPER ( serviceRef, xtime, 0, &event_ref ) ;  

		status = XMW_LOCATOR_MakeEvent ( XTRUE, event_ref,&xloc ) ;
	}
	
	status = XPVR_StartLiveEx ( &xloc, &xdec, liveParams, &live_connection ) ;
	XAPP_Debug ( status, "XPVR_StartLiveEx: channel_key [%d], connection [%d], returned status [%d]",  channel_key, live_connection, status ) ;

        timeout = 10000;
        time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_LIVE, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);


	if ( status != XSTATUS_OK && status != XSTATUS_OK_TUNER_CHANGED && status != XSTATUS_OK_NO_RETUNE && status != XSTATUS_TUNER_CONFLICT )
		status = XSTATUS_ERROR ;
	else
		status = XSTATUS_OK ;

	if(status == XSTATUS_OK )
	{
		status = MWARE_GetEpgService( &channel ) ;

		if(	channel != channel_key )
		{
			XAPP_LIVE_SetLastChannelkey( channel_key);
			//XAPP_LIVE_SetLastLiveConfig( &live_config );
		}
	}

	return status ;
}
XSTATUS XAPP_LIVE_Viewing_onTuner ( _in_ XUSHORT channel_key, _in_ XUSHORT tuner_num ) {

	XSTATUS				status ;
	XPVR_LIVE_CONFIG	live_config ;
	XBOOL is_on;
	

	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;
	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN ;
	live_config.specific_physical_tuner = tuner_num;
	live_config.priority = E_XPRIORITY_MID ;  /* 5 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_USE_TUNER; /* added for secificy tuner*/
	
	status = XAPP_PLAY_IsActive (&is_on) ;
	
	if (is_on){
        	status = XAPP_PLAY_Stop () ; 
    }

	status = XAPP_PVR_StopLiveOnDestination ();

	status = StartLive ( channel_key, live_config ) ;

	return status;	 
}
XSTATUS StartLiveEPG ( XUSHORT channel ) {
	
	XSTATUS				status;
	XPVR_LIVE_CONFIG	live_config;
	XBOOL is_main;
	XBOOL is_on;

	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE;
	live_config.priority = E_JOB_PRIORITY_EPG_SCREENS;
	live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE | F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ;
	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

	XAPP_SCRIPTGEN_XAPP_LIVE_EPG (&is_main, channel );

	status = XAPP_PLAY_IsActive (&is_on) ;
	
	if (is_on){
        	status = XAPP_PLAY_Stop () ; 
    }
	status =  XAPP_PVR_StopLiveOnDestination();

	status = StartLive ( channel, live_config ) ;

	XAPP_UpdatePrintFlag(is_main);

	return status;
}


XSTATUS StartLiveEPG_XSI (  XUSHORT channel , XBOOL high ) {
	XSTATUS destroy_status;
	XPVR_LIVE_PARAMS_HANDLE liveParams;
	XBOOL is_on;

	status = XPVR_LiveParamsCreate( &liveParams );
	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't XPVR_LiveParamsCreate, returned: [%d]", status);
	
	status = XPVR_LiveParamsSetAction(liveParams,F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE);
	XAPP_Debug (X_OK, "XPVR_LiveParamsSetAction F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE , returned: [%d]", status);
	status = XPVR_LiveParamsSetPriority(liveParams, E_JOB_PRIORITY_EPG_SCREENS);
	XAPP_Debug (X_OK, "XPVR_LiveParamsSetPriority E_JOB_PRIORITY_EPG_SCREENS, returned: [%d]", status);
	/* the main goal of this script using the Running Priority */
	if (high) {
		status = XPVR_LiveParamsSetRunningPriority(liveParams, E_JOB_PRIORITY_LIVE_HIGH);
		XAPP_Debug (X_OK, "XPVR_LiveParamsSetRunningPriority E_JOB_PRIORITY_LIVE_HIGH, returned: [%d]", status);
	}
	status = XPVR_LiveParamsSetStrategy(liveParams, F_XPVR_LIVE_STRATEGY_FORCE_TUNE | F_XPVR_LIVE_STRATEGY_MONITOR);
	XAPP_Debug (X_OK, "XPVR_LiveParamsSetStrategy F_XPVR_LIVE_STRATEGY_FORCE_TUNE | F_XPVR_LIVE_STRATEGY_MONITOR, returned: [%d]", status);
	
	status = XPVR_LiveParamsSetStopMode(liveParams,XSTOP_MODE_DEFAULT);
	XAPP_Debug (X_OK, "XPVR_LiveParamsSetStopMode XSTOP_MODE_DEFAULT, returned: [%d]", status);
	
	status = XAPP_PLAY_IsActive (&is_on) ;
	
	if (is_on){
        	status = XAPP_PLAY_Stop () ; 
    }

	status =  XAPP_PVR_StopLiveOnDestination();

	status = StartLiveEx ( channel, liveParams ) ;

	destroy_status = XPVR_LiveParamsDestroy(liveParams);
	if (destroy_status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't XPVR_LiveParamsDestroy, returned: [%d]", destroy_status);

	return status;

}


XSTATUS XAPP_LIVE_Stop_Keep_RB ( void ) 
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
	XSTATUS notify_stat;
	int			dest ; 	
	XNOTIFY_PAYLOAD		notify_payload ;	
	XLOCATOR	xdec;
        int timeout;
        int time_depth;

	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeDecoder(dest, &xdec); 
	
	/* close the current viewing live session */
	status = XPVR_StopLiveOnDestination ( &xdec ) ;

	XAPP_Debug ( status, "XPVR_StopLiveOnDestination: xdec [%d] , returned status [%d]", xdec , status) ;

	timeout = 10000;
	time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_LIVE, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	return status;
}
