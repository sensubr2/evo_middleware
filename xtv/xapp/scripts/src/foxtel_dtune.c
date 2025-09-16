XSTATUS Dtune_run_scripts ( void );
XSTATUS Dtune_Script2a ( void );
XSTATUS Dtune_Script2  ( void );
XSTATUS Dtune_Script2b ( void );
XSTATUS Dtune_Script3  ( void );
XSTATUS Dtune_Script3a ( void );
XSTATUS Dtune_Script3b ( void );

/* Scripts */
XSTATUS Dtune_run_scripts ( void )
{
	Dtune_Script2a();
	Dtune_Script2();
	Dtune_Script2b();
	Dtune_Script3();
	Dtune_Script3a();
	Dtune_Script3b();
}
XSTATUS Dtune_Script2a ( void ) {
	char script_name[100] = "DTune2a - Share with EPG Live";
	/* DESCRIPTION: Start the Dtune as in EPG init */

	XSTATUS				status;
	XUSHORT				channel ;

	/* Script Init*/
	SCRIPT_BeforeRunningScript ();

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
	/* Init Dtune */
	status = XAPP_AUTO_WaitUntil (10); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Dtune */\">");

	/* Start Live on EPG menu */
	status = XAPP_AUTO_WaitUntil (20); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live on EPG Trasnponder */\">");
	
	status = MWARE_GetEpgService( &channel ) ;
	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't get the EPGService");

	status = StartLiveEPG ( channel ) ;

	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't start live");
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (40); 
	XAPP_AUTO_CheckLive ( channel, &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS Dtune_Script2  ( void ) {
	char script_name[100] = "DTune2 - Share  with Clear Live";
	/* DESCRIPTION: Start the Dtune as in EPG init */

	XSTATUS				status;
	XUSHORT				channel ;

	/* Script Init*/
	SCRIPT_BeforeRunningScript ();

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
	/* Init Dtune */
	status = XAPP_AUTO_WaitUntil (10); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Dtune */\">");

	/* Start Live with RB */
	status = XAPP_AUTO_WaitUntil (20);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live Viewing on channel[1] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[1]); 

	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't start live");
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (40); 
	XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS Dtune_Script2b ( void ) {
	char script_name[100] = "DTune2b - Share with Scrambled Live";
	/* DESCRIPTION: Start the Dtune as in EPG init */

	XSTATUS				status;
	XUSHORT				channel ;

	/* Script Init*/
	SCRIPT_BeforeRunningScript ();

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
	/* Init Dtune */
	status = XAPP_AUTO_WaitUntil (10); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Dtune */\">");

	/* Start Live on Scrambled Live */
	status = XAPP_AUTO_WaitUntil (20);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 

	if (status != XSTATUS_OK)
		XAPP_Debug (XAPP_ERROR, "Didn't start live");
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (40); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS Dtune_Script3  ( void ) {
	char script_name[100] = "DTune3 - Share with Live and Recording (clear)";
	/* DESCRIPTION: Start the Dtune as in EPG init */

	XSTATUS				status;
	XUSHORT				channel ;
	XBOOL  is_hd ;
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;

	/* Script Init*/
	SCRIPT_BeforeRunningScript ();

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
	/* Init Dtune */
	status = XAPP_AUTO_WaitUntil (10); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Dtune */\">");

	/* Start Live on Scrambled Live */
	status = XAPP_AUTO_WaitUntil (20);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live Viewing on channel[1] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[1]); 
	
	status = XAPP_AUTO_WaitUntil (30); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+30sec--Book for recording event[0] at start_time=T0+[0]min on channel[1] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[1], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
	
	status = XAPP_AUTO_WaitUntil (50); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (600); 
	XAPP_AUTO_CheckLive ( channel_set.channels[1], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_OK, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS Dtune_Script3a ( void ) {
	char script_name[100] = "DTune3a - Share with Scambled Recording";
	/* DESCRIPTION: Start the Dtune as in EPG init */

	XSTATUS				status;
	XUSHORT				channel ;
	XBOOL  is_hd ;
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;

	/* Script Init*/
	SCRIPT_BeforeRunningScript ();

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
	/* Init Dtune */
	status = XAPP_AUTO_WaitUntil (10); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Dtune */\">");

	/* Start Live on Scrambled Live */
	status = XAPP_AUTO_WaitUntil (20);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 
	
	status = XAPP_AUTO_WaitUntil (30); 
	is_hd  = XFALSE;   
	delta = 0;   

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+30sec--Book for recording event[0] at start_time=T0+[0]min on channel[0] */\">");
 	status = XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[0], delta,  &progs_handles.progs[0], is_hd); 
	progs_handles.num_progs++; 
 
	status = XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 

	status = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 

	do_commit=XTRUE;   
	status = XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
	
	status = XAPP_AUTO_WaitUntil (50); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;
	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (600); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}
	status =  XAPP_AUTO_CheckVerification (progs_handles.progs[0], E_XEVENT_STAT_RECORDED, E_XREC_ERR_REASON_OK, &test_ok); 
	verification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;

	SCRIPT_TermScript (script_name);
	return script_status;
}
XSTATUS Dtune_Script3b ( void ) {
	char script_name[100] = "DTune3b - Share with Live and RB";
	/* DESCRIPTION: Start the Dtune as in EPG init */

	XSTATUS				status;
	XUSHORT				channel ;
	XBOOL  is_hd ;
	int  delta ; 
	XBOOL  do_commit ; 
	int timeout = 10000;
	int time_depth = 10;

	/* Script Init*/
	SCRIPT_BeforeRunningScript ();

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
	/* Init Dtune */
	status = XAPP_AUTO_WaitUntil (10); 
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+10sec--Start Dtune */\">");

	/* Start Live on Scrambled Live */
	status = XAPP_AUTO_WaitUntil (20);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+20sec--Start Live Viewing on channel[0] */\">");
 	status = XAPP_LIVE_Viewing (channel_set.channels[0]); 
	
	status = XAPP_AUTO_WaitUntil (30); 

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+30sec--Start Review Buffer recording */\">");
 	status = XAPP_RB_Start (); 

	status = XAPP_AUTO_WaitUntil (33); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD , &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;

	/* script verification */
	XAPP_Debug(X_OK, "Starting script verification.");
	XAPP_Debug(XAPP_REPORT, "</STEP><STEP name= \"Script Verification\">");
	

	status = XAPP_AUTO_WaitUntil (50); 
	XAPP_AUTO_CheckLive ( channel_set.channels[0], &test_ok ) ; 

	if (!test_ok) { 
		verification_ok = XFALSE; 
	}

	SCRIPT_TermScript (script_name);
	return script_status;
}
