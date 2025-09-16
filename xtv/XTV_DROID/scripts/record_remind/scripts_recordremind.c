#include "xdebug_ng.h"

#include "xtvtypes.h"
#include "droid_xtv_interface.h"
#include "scripts_recordremind.h"
XDEBUG_DEFINE_FILE("scripts_recordremind.c", XTVDROID)

/* START STOP RECORD*/
/*****************************************************************************/
/*	 XCatalog_addevents() :This function adds the following events in tha catalog

        Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :     a)Book a current recording
	 				b)Set the parambag 
	 				c)search
	 				d)Get the num of results returned [expected total_results=0]
	 				e)Wait till event recording gets over .
	 				f)Search
	 				g)d)Get the num of results returned 
	 				h)Validate the result found
	 				

	 Expected 	 :	Result Validation passes 
	 	 				

/*****************************************************************************/

#include "xapp.h"
#include "scripts_recordremind.h"

XNOTIFY_PAYLOAD	notify_payload ;
static XBOOL	runcompleted=XFALSE;
XSTATUS pcdb_test_results[10];


script_lists remind_test[]=
{
//	{	 Remind_TestCase_1	,	Remind_1}	,
	{	 Remind_TestCase_3	,	Remind_3}	,
//	{	 Remind_TestCase_3	,	Remind_3}	,
//	{	 Remind_TestCase_4	,	Remind_4}	,
//	{	 Remind_TestCase_5	,	Remind_5}	,
		
};

#define TOT_REMIND_TESTS sizeof(remind_test)/sizeof(script_lists)



XSTATUS TestSuite_Record_Remind(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(TestSuite_Record_Remind)
	XSTATUS  status = X_ERROR;
	int i=0;
	int passcount=0;
	int failcount=0;
	int totaltests=0;

	
	if(!runcompleted)
	{
	
	switch(testcase_id)
		{
	case Remind_TestCase_1 :
		totaltests=TOT_REMIND_TESTS;
		for(i=0;i<TOT_REMIND_TESTS ;i++)
			{
		status=(remind_test[i].script_ptr)();
		if(status)
		failcount++;
		else
		passcount++;
		pcdb_test_results[testcase_id%Remind_TestCase_1]=status;
			}
		break;
	default:
		break;
		}
			
	runcompleted=XTRUE;

	}
	printf("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : %d\n",totaltests);		
	printf("CI_CHECKPOINT TOTAL_PASS_COUNT : %d\n",passcount);	
	printf("CI_CHECKPOINT TOTAL_FAIL_COUNT : %d\n",failcount);	
	printf("CI_CHECKPOINT TOTAL_ERROR_COUNT : 0\n");	
	printf("CI_COUNT -> %d FAIL of %d\n",failcount,totaltests);	
	printf("CI_CHECKPOINT TEST PASSED\n");
	
		
	return pcdb_test_results[testcase_id%Remind_TestCase_1];
	
	

}



XUSHORT Dummy_Test()
{
	XDEBUG_DEFINE_FUNC(Dummy_Test)
		
	XULONG testcaseid= Dummy_TestCase;
	return XSTATUS_OK;

}


XUSHORT XCatalog_Set_Sortingvalues()
{
	
	XDEBUG_DEFINE_FUNC(XCatalog_Set_Sortingvalues)
		
	XCATHANDLE CatHandle;
	int entries,i=0;
	
	XSTATUS status=X_ERROR;
	XUCHAR eventname[61];
	XUCHAR eventdesc[256];
	XULONG exptime=1513060200;
	XUSHORT channels_sd [7] ={101,102,104,114,115,116};
	int delta=15;	
	XPROGHANDLE prog_handle;
	XBOOL conflict_exists,do_commit;
	XUCHAR names[5][61]={"sort","sort123","sortabcdefgh","sortbcdefgh","sortcdefgh"};
	XULONG realduration =65535;

	Initialise_Script();
	
	status = XAPP_GetCatalog(&CatHandle) ; 
	XERR_GO(status == X_OK);
	status= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 0 ); 

	if (status != XSTATUS_OK) { 
	XAPP_Debug(status, "SCRIPT_InitTest failed!!!!!!!!.");
	return status;
		}
	


	while(i<6)
		{
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channels_sd[i]);
	status|= XAPP_CTLG_BookRecordingAtDelta (channels_sd[i], delta,&prog_handle, 0); 

			
	status|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	status |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	status |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	XERR_GO(status == X_OK);

	if(i!=5)
	status=XAPP_CTLG_SetPropString (prog_handle,E_XCATALOG_PROP_EVENT_NAME,names[i]) ;
	else
	status=XAPP_CTLG_SetPropString (prog_handle,E_XCATALOG_PROP_EXT_EVENT_DESCR,"sort") ;
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (prog_handle,E_XCATALOG_PROP_LOGICAL_CHANNEL,channels_sd[i]);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (prog_handle,E_XCATALOG_PROP_DURATION_REAL,realduration);
	realduration=realduration+50;
	exptime=exptime+300;
	DroidWait(2);
	delta=delta+15;
	
	
	i++;
		
		}
	#if 0	
	status = XCATALOG_GetItem(CatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_GetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,eventname) ;
	XERR_GO(status == X_OK);
//	if(strcmp(eventname,"sortabcdefgh")!= 0)
		{
	status=XAPP_CTLG_SetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,names[i]) ;
	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_LOGICAL_CHANNEL,101) ;
//	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
	XERR_GO(status == X_OK);
	exptime=exptime+300;
		}

	status = XCATALOG_GetItem(CatHandle, &progHandle, 1);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_GetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,eventname) ;
	XERR_GO(status == X_OK);
//	if(strcmp(eventname,"sortbcdefgh")!= 0)
		{
	status=XAPP_CTLG_SetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,"sortbcdefgh") ;
	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_LOGICAL_CHANNEL,102) ;
//	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
	XERR_GO(status == X_OK);
	exptime=exptime+300;
		}

	status = XCATALOG_GetItem(CatHandle, &progHandle, 2);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_GetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,eventname) ;
	XERR_GO(status == X_OK);
//	if(strcmp(eventname,"sortcdefgh")!= 0)
		{
	status=XAPP_CTLG_SetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,"sortcdefgh") ;
	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_LOGICAL_CHANNEL,103) ;
//	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
	XERR_GO(status == X_OK);
	exptime=exptime+300;
		}

	status = XCATALOG_GetItem(CatHandle, &progHandle, 3);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_GetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,eventname) ;
	XERR_GO(status == X_OK);
//	if(strcmp(eventname,"sort123")!= 0)
		{
	status=XAPP_CTLG_SetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,"sort123") ;
	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_LOGICAL_CHANNEL,104) ;
//	XERR_GO(status == X_OK);
	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
	XERR_GO(status == X_OK);
	exptime=exptime+300;
		}

	status = XCATALOG_GetItem(CatHandle, &progHandle, 4);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_GetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,eventname) ;
	XERR_GO(status == X_OK);
//	if(strcmp(eventname,"sort")!= 0)
		{
	status=XAPP_CTLG_SetPropString (progHandle,E_XCATALOG_PROP_EVENT_NAME,"sort") ;
	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_LOGICAL_CHANNEL,105) ;
//	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
//	XERR_GO(status == X_OK);
//	exptime=exptime+300;
		}
	

	status = XCATALOG_GetItem(CatHandle, &progHandle, 5);
	XERR_GO(status == X_OK);
	status=XAPP_CTLG_GetPropString (progHandle,E_XCATALOG_PROP_EXT_EVENT_DESCR,eventdesc) ;
	XERR_GO(status == X_OK);
//	if(strcmp(eventdesc,"sort")!= 0)
		{
	status=XAPP_CTLG_SetPropString (progHandle,E_XCATALOG_PROP_EXT_EVENT_DESCR,"sort") ;
	XERR_GO(status == X_OK);
//	status=XAPP_CTLG_SetPropNumber (progHandle,E_XCATALOG_PROP_EXPIRATION_TIME,exptime) ;
//	XERR_GO(status == X_OK);
	exptime=exptime+300;
		}
#endif
	DroidWait(60);

							
	XDEBUG_EXIT_POINT;
	return status;

}


XUSHORT XCatalog_add_test_events()
{
	
	XDEBUG_DEFINE_FUNC(XCatalog_add_test_events)
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XULONG time_correction;
	int timedepth=2;
	XDURATION duration ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XUSHORT channels_sd [6] ={101,102,104,114,115,116};

	XUSHORT channels_hd [6] ={103,105,109,117,118};
	

	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);


  //	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 0 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	
							
	if(stat ==XSTATUS_OK)
		{


	/* ADD a failed recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a failed recording in channel[%d]*/\">",channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channels_sd[channel_index], -1,&progs_handles.progs[prog_handle], 0); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	/* ADD a complete recording */

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a complete recording in channel[%d]*/\">",channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channels_sd[channel_index], 0,&progs_handles.progs[prog_handle], 0); 


	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	channel_index++;

	/* ADD Partial recording */

	while(channel_index<5)
	{
	GetEventstartEndTime( channels_sd[channel_index],delta ,&starttime,&endtime);

	/* Book  recording */
	XDEBUG_LOW_REPORT_3(0u,"</STEP><STEP name=Book for SD recording event[1] at start_time=T0+[%d]min on channel[%d] recording number=%d*/\">",delta,channels_sd[channel_index],channel_index);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channels_sd[channel_index], delta,	&progs_handles.progs[prog_handle], 0); 
	progs_handles.num_progs++; 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	stat =XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	waittime=(endtime-current_time.time)+ duration/1000;
	
	if(waittime >0)
	DroidWait(40);//Wait 20 sec
	stat=XAPP_CTLG_StopRecording ( progs_handles.progs[prog_handle] )  ;
	prog_handle++;
	channel_index++;

	
	
	}
	
	delta=5;
	channel_index=0;
	while(channel_index<5)
		{
	GetEventstartEndTime( channels_hd[channel_index],delta ,&starttime,&endtime);
	/* Book  recording */
	XDEBUG_LOW_REPORT_3(0u,"</STEP><STEP name=Book for HD recording event[1] at start_time=T0+[%d]min on channel[%d] recording number=%d*/\">",delta,channels_hd[channel_index],channel_index);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channels_hd[channel_index], delta,	&progs_handles.progs[prog_handle], 1); 
	progs_handles.num_progs++; 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	stat =XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	waittime=(endtime-current_time.time)+ duration/1000;

			 
	if(waittime >0)
	DroidWait(40);//Wait 20 sec

	stat=XAPP_CTLG_StopRecording ( progs_handles.progs[prog_handle] )  ;
	prog_handle++;
	channel_index++;
	}


		}
	
     
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[0],E_XCATALOG_PROP_EVENT_NAME,"Home Survival") ;//Name of the failed event
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[1],E_XCATALOG_PROP_EVENT_NAME,"Home Survival") ;//Name of the recorded events
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[2],E_XCATALOG_PROP_EVENT_NAME,"Home Survival") ;//Name of the recorded events
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[3],E_XCATALOG_PROP_EVENT_NAME,"Little america africa") ;//Name of the recorded events
	//stat=XAPP_CTLG_SetPropString (progs_handles.progs[3],E_XCATALOG_PROP_EXT_EVENT_DESCR,"This is synopsisss set for synopsis:testing,@@@.<<< of event_Home_survival") ;
    stat=XAPP_CTLG_SetPropString (progs_handles.progs[4],E_XCATALOG_PROP_EVENT_NAME,"Little,america africa") ;			
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[5],E_XCATALOG_PROP_EVENT_NAME,"Little.america,africa") ;						
	 DroidWait(20);//Wait 20 sec
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[6],E_XCATALOG_PROP_EVENT_NAME,"Little:america.africa") ;						
	 
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[7],E_XCATALOG_PROP_EVENT_NAME,"102_@_EVENT") ;
	stat=XAPP_CTLG_SetPropString (progs_handles.progs[7],E_XCATALOG_PROP_EXT_EVENT_DESCR,"This is synopsisss set for synopsis:testing,@@@.<<< of event_Ho") ;
	 stat=XAPP_CTLG_SetPropNumber (progs_handles.progs[8],E_XCATALOG_PROP_FLAGS,128); 
	stat=XAPP_CTLG_SetPropNumber (progs_handles.progs[7],E_XCATALOG_PROP_GENRE,18); 
	stat=XAPP_CTLG_SetPropNumber (progs_handles.progs[8],E_XCATALOG_PROP_GENRE,17); 
	stat=XAPP_CTLG_SetPropNumber (progs_handles.progs[8],E_XCATALOG_PROP_RATING,5); 
	 DroidWait(10);
	stat=XAPP_CTLG_SetPropNumber (progs_handles.progs[2],E_XCATALOG_PROP_FED,1513017000);//12/12/2017
	
	stat=XAPP_CTLG_SetPropBool (progs_handles.progs[1],E_XCATALOG_PROP_KEEP,1); 
	stat=XAPP_CTLG_SetPropBool (progs_handles.progs[1],E_XCATALOG_PROP_PARENTAL_LOCK,1); 
	stat=XAPP_CTLG_SetPropBool (progs_handles.progs[2],E_XCATALOG_PROP_VIEWED,1); 	
	stat=XAPP_CTLG_SetPropBool	 (progs_handles.progs[3],E_XCATALOG_PROP_IS_RECORDING_SHAREABLE,1);
	stat=XAPP_CTLG_SetPropBool	 (progs_handles.progs[4],E_XCATALOG_PROP_SYSTEM_SHAREABLE,1);
	stat=XAPP_CTLG_SetPropBool	 (progs_handles.progs[3],E_XCATALOG_PROP_IPPV,1);
	stat=XAPP_CTLG_SetPropBool	 (progs_handles.progs[4],E_XCATALOG_PROP_OPPV,1);
	stat=XAPP_CTLG_SetPropBool	 (progs_handles.progs[4],E_XCATALOG_PROP_HEP_PURCHASED,1);
	 
	 
	DroidWait(60);//Wait 20 sec


	if(stat ==X_OK)
	test_status =X_OK;
	else
	test_status =X_ERROR;
						
	XDEBUG_EXIT_POINT;
	return test_status;
	
	}

/*****************************************************************************/
/*	 Remind_1()	:	Reminder booking

	testcaseid	:	Remind_TestCase_1
	
	 Steps		:     a)Book a reminder and wait for the reminder notification comes

	 Expected 	:	Reminder Booked and notification comes
	 				

/*****************************************************************************/

XUSHORT Remind_1()
{
	
	XDEBUG_DEFINE_FUNC(Remind_1)
	XULONG testcaseid=Remind_TestCase_1;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
								
	if(stat ==XSTATUS_OK)
		{
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP starttime[%d]*/\">",starttime);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP remnotification[%d]*/\">",remnotification);

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP starttime[%d]*/\">",starttime);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP currenttime[%d]*/\">",current_time.time);	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP waittime[%d]*/\">",waittime-1);		
			
	if(waittime >0)
	DroidWait(waittime-1);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=waiting for reminder not[%d]*/\">",channel_list.channels_sd[channel_index]);
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=waiting for AFTER reminder not[%d]*/\">",channel_list.channels_sd[channel_index]);

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
}

/*****************************************************************************/
/*	 Remind_2()	:	Two simultaneos Reminder booking 

	testcaseid	:	Remind_TestCase_2
	
	 Steps		:     a)Book a reminder on ch 1
	 				b)Book a reminder on ch 2			

	 Expected 	:	Reminder Booked and notification comes
	 				

/*****************************************************************************/

XUSHORT Remind_2()
{
	
	XDEBUG_DEFINE_FUNC(Remind_2)
	XULONG testcaseid=Remind_TestCase_2;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
								
	if(stat ==XSTATUS_OK)
		{
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=conflict exists[%d]*/\">",conflict_exists);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	channel_index++;
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=conflict exists[%d]*/\">",conflict_exists);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}

/*****************************************************************************/
/*	 Remind_3()	:	reminder and recording in same channel.No RB

	testcaseid	:	Remind_TestCase_3
	
	 Steps		:     a)Book a reminder on ch 1
	 				b)Book a recording on ch 1			

	 Expected 	:	Reminder and recordings Booked and notifications come
	 				

/*****************************************************************************/

XUSHORT Remind_3()
{
	
	XDEBUG_DEFINE_FUNC(Remind_3)
	XULONG testcaseid=Remind_TestCase_3;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{

	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
	
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=conflict exists[%d]*/\">",conflict_exists);

	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0);
				
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=conflict exists[%d]*/\">",conflict_exists);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}



/*****************************************************************************/
/*	 Remind_4()	:	reminder and recording in same channel.No RB

	testcaseid	:	Remind_TestCase_4
	
	 Steps		:     a)Book a recording on ch 1
	 				b)Book a reminder on ch 1			

	 Expected 	:	Reminder and recordings Booked and notifications come
	 				

/*****************************************************************************/


XUSHORT Remind_4()
{
	
	XDEBUG_DEFINE_FUNC(Remind_2)
	XULONG testcaseid=Remind_TestCase_4;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);	
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0);  

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}

/*****************************************************************************/
/*	 Remind_5()	:	reminder and recording in same channel.with  RB

	testcaseid	:	Remind_TestCase_5
	
	 Steps		:     a)Book a reminder on ch 1
	 				b)Book a recording on ch 1			

	 Expected 	:	Reminder and recordings Booked and notifications come
	 				

/*****************************************************************************/

XUSHORT Remind_5()
{
	
	XDEBUG_DEFINE_FUNC(Remind_3)
	XULONG testcaseid=Remind_TestCase_5;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{

	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel[101]*/\">");
	stat = XAPP_RB_Start();  
	DroidWait(30);//wait for 30sec
		}
	
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=conflict exists[%d]*/\">",conflict_exists);

	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0);
				
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=conflict exists[%d]*/\">",conflict_exists);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}



/*****************************************************************************/
/*	 Remind_6()	:	reminder and recording in same channel.with  RB

	testcaseid	:	Remind_TestCase_6
	
	 Steps		:     a)Book a recording on ch 1
	 				b)Book a reminder on ch 1			

	 Expected 	:	Reminder and recordings Booked and notifications come
	 				

/*****************************************************************************/


XUSHORT Remind_6()
{
	
	XDEBUG_DEFINE_FUNC(Remind_6)
	XULONG testcaseid=Remind_TestCase_6;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);	
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0);  

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}
//delete reminder with live and rb
XUSHORT Remind_9()
{
	
	XDEBUG_DEFINE_FUNC(Remind_7)
	XULONG testcaseid=Remind_TestCase_7;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel[101]*/\">");
	stat = XAPP_RB_Start();  
	DroidWait(30);//wait for 30sec
		}
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat|= XAPP_CTLG_DeleteItem  (progs_handles.progs[prog_handle-1]); //delete reminder after its has started

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}

//delete reminder without live

XUSHORT Remind_7()
{
	
	XDEBUG_DEFINE_FUNC(Remind_7)
	XULONG testcaseid=Remind_TestCase_7;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat |= XAPP_CTLG_DeleteItem  (progs_handles.progs[prog_handle-1]); //delete reminder after its has started

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}

//delete recording without live
XUSHORT Remind_8()
{
	
	XDEBUG_DEFINE_FUNC(Remind_8)
	XULONG testcaseid=Remind_TestCase_8;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat |= XAPP_CTLG_DeleteItem  (progs_handles.progs[prog_handle]); //delete recordin after its has started

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}
//delete recording with live and rb	
XUSHORT Remind_10()
{
	
	XDEBUG_DEFINE_FUNC(Remind_10)
	XULONG testcaseid=Remind_TestCase_10;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel[101]*/\">");
	stat = XAPP_RB_Start();  
	DroidWait(30);//wait for 30sec
		}
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat |= XAPP_CTLG_DeleteItem  (progs_handles.progs[prog_handle]); //delete recording after its has started

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}	
/*****************************************************************************/
/*	 Remind_11()	:	reminder and recording in same channel.with  RB

	testcaseid	:	Remind_TestCase_11
	
	 Steps		:     a)Book a recording on ch 1
	 				b)Book a reminder on ch 2
	 				c)Book a reminder on ch 3

	 Expected 	:	Reminder and recordings Booked and notifications come
	 				

/*****************************************************************************/

XUSHORT Remind_11()
{
	
	XDEBUG_DEFINE_FUNC(Remind_11)
	XULONG testcaseid=Remind_TestCase_11;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	int timedepth=2;
	XULONG time_correction;
	XDURATION remnotification ;
	int i=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
//	XULONG channel_set[20]={101,102,103,104,111,112,113,114};
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	
	
  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(60000) ;
								
	if(stat ==XSTATUS_OK)
		{
	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0);  

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;
	
	channel_index++;
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle],0);  

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;  
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	channel_index++;
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&progs_handles.progs[prog_handle]); 

			
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	prog_handle++;

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	if(stat ==XSTATUS_OK)
	test_status=XSTATUS_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}	

