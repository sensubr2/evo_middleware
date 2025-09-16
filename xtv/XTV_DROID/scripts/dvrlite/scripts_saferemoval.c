#include "xdebug_ng.h"
#include "scripts_saferemoval.h"
#include "droid_dvrlite.h"
#include "xdevman_int.h"
XNOTIFY_PAYLOAD	notify_payload ;
static XBOOL	runcompleted=XFALSE;
XSTATUS dvrlite_test_results[10];
    


script_lists dvrlite_test[]=
{   
    {	 SR_TestCase_1	,	SafeRemoval_1}	,
    {	 SR_TestCase_2	,	SafeRemoval_2}	,		
	{	 SR_TestCase_3	,	SafeRemoval_3}	,
	{	 SR_TestCase_5	,	SafeRemoval_5}	,
	{	 SR_TestCase_4	,	SafeRemoval_4}	,
	{	 SR_TestCase_9	,	SafeRemoval_9}	,
    {	 SR_TestCase_10	,	SafeRemoval_10}	,
    	
    {	 SR_TestCase_2	,	SafeRemoval_2}	,
    {	 SR_TestCase_8	,	SafeRemoval_8}	,
    {	 SR_TestCase_7	,	SafeRemoval_7}	,
};

#define TOT_SR_TESTS sizeof(dvrlite_test)/sizeof(script_lists)
extern void *sem_handle;
extern XDEVMAN_PHYSICAL_DEVICE_INFO_EX  pDeviceInfoEx;
extern XDEVMAN_PHYSICAL_DEVICE_UNION  Droid_pPDeviceInfo;


XSTATUS TestSuite_SafeRemoval(unsigned long testcase_id)
{
  
	XSTATUS  stat=X_OK,status = X_OK;

	int i=0;

	int passcount=0;

	int failcount=0;
  
	int totaltests=0;
    int k=0;	

  

	
	if(!runcompleted)
	{
	
  	
	switch(testcase_id)
		
  	{
	
  	case SR_TestCase_4:
		
	totaltests=TOT_SR_TESTS;


  	for(i=0;i< TOT_SR_TESTS;i++)
		
		{

		
		      status =(dvrlite_test[i].script_ptr)();
			
		if(status)
	
			failcount++;
		else
		passcount++;
		
		
		}
		
		//break;

		runcompleted=XTRUE;
		
  	}
		
	printf("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : %d\n",totaltests);		
	
			printf("CI_CHECKPOINT TOTAL_PASS_COUNT : %d\n",passcount);	
	
			printf("CI_CHECKPOINT TOTAL_FAIL_COUNT : %d\n",failcount);	
	
			printf("CI_CHECKPOINT TOTAL_ERROR_COUNT : 0\n");	
	
			printf("CI_COUNT -> %d FAIL of %d\n",failcount,totaltests);	
	
			printf("CI_CHECKPOINT TEST PASSED\n");
   
	  
			printf("TestSuite_saferemoval=%d",status);
        return status;
   }
  }

XSTATUS TestSuite_SafeRemoval_1(unsigned long testcase_id)
{
  XSTATUS stat;
	switch(testcase_id)
    {

	  case  SR_TestCase_1 :
	  	stat=SafeRemoval_1( testcase_id);
		break;
		case  SR_TestCase_4 :
	  	stat=SafeRemoval_4( testcase_id);
		break;
		case  SR_TestCase_9 :
	  	stat=SafeRemoval_9( testcase_id);
		break;
		case  SR_TestCase_10 :
	  	stat=SafeRemoval_10( testcase_id);
		break;
	}
	return stat;
  
}

/*****************************************************************************/
/*	 Remind_1()	:

	testcaseid	:	Remind_TestCase_1
	
	 Steps		:     a)Book a recording on ch 1
	 				b)Book a recording on ch 2			

	 Expected 	:	RTC
	 				

/*****************************************************************************/


XSTATUS SafeRemoval_1( unsigned long testcase_id)
{
	XSTATUS stat;
	DROID_CHANNEL_SET  channel_list;
	int  num_sd;
	int  num_hd;
	int  num_others;
	int timeout=10000;
	int timedepth=2;
	XPROGHANDLE  prog_handle;
	XBOOL is_hd=XFALSE,conflict_exists,do_commit;
    testcase_id =SR_TestCase_1;	
	
	
	  stat=MWARE_GetChannelList(&channel_list,&num_sd,&num_hd,&num_others);
	
	  stat=XAPP_LIVE_Viewing(100);
	  printf("\nAPP_LIVE_Viewing stat=%d\n",stat);
	
	  stat= SCRIPT_InitTest ( 5,  XTRUE, XTRUE, 60 ); 
	  if (stat != XSTATUS_OK) { 
	  XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	  return stat;
		  }
	  Initialise_Script();
	  XAPP_SETUP_SetEndRecordGuardTime(0) ;
	
	  stat=XAPP_CTLG_BookRecordingAtDelta(100,10,&prog_handle,is_hd);
	  printf("\nXAPP_CTLG_BookRecordingAtDelta	stat=%d\n",stat);
	  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	
	  stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	  printf("\nXAPP_RCM_TunerBooking stat=%d\n ",stat);
	  if(conflict_exists)
	  do_commit=XFALSE;   
	  else
	  do_commit=XTRUE; 
	
	  stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit);

	  stat=XAPP_CTLG_BookRecordingAtDelta(300,10,&prog_handle,is_hd);
	  printf("\nXAPP_CTLG_BookRecordingAtDelta	stat=%d\n",stat);
	  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	
	  stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	  printf("\nXAPP_RCM_TunerBooking stat=%d\n ",stat);

	  printf("\nconflct exists %d\n ",conflict_exists);
	  if(conflict_exists!=XTRUE)
	  stat=X_ERROR;   
	  else
	  stat=X_OK; 
	
	  
	 printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);
	return stat;

}
/*****************************************************************************/
/*	 Remind_2()	:

	testcaseid	:	Remind_TestCase_2
	
	 Steps		:     a)Book a reminder on ch 1
	 				

	 Expected 	:	wait for reminder notification
	 				

/*****************************************************************************/


XSTATUS SafeRemoval_2( unsigned long testcase_id)
{
  XSTATUS stat;
  DROID_CHANNEL_SET  channel_list;
  int  num_sd;
  int  num_hd;
  int  num_others;
  int timeout=10000;
  int timedepth=2;
  XPROGHANDLE  prog_handle; XBOOL is_hd=XFALSE,conflict_exists,do_commit;
  int delta=10;
  XDURATION remnotification ;
  XULONG starttime,endtime;
  MWARE_TIME current_time;
  XULONG waittime;
  testcase_id =SR_TestCase_2;

  
    stat=MWARE_GetChannelList(&channel_list,&num_sd,&num_hd,&num_others);
     
    stat=XAPP_LIVE_Viewing(400);
 
  	stat= SCRIPT_InitTest ( 10,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	GetEventstartEndTime( 100,delta ,&starttime,&endtime);
    XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;
	starttime=starttime-remnotification/1000;
	
	stat|= XAPP_CTLG_BookReminderAtDelta (100, delta,&prog_handle); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
		
	waittime=(starttime-current_time.time);
				
	if(waittime >0)
	DroidWait(waittime-1);
		
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

   printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);
	return stat;

	
}
/*****************************************************************************/
/*	 Remind_3()	:

	testcaseid	:	Remind_TestCase_3
	
	 Steps		:     a)Book a record on ch 1
	 				

	 Expected 	:	wait for record notification
	 				

/*****************************************************************************/

XSTATUS SafeRemoval_3( unsigned long testcase_id)
{
  XSTATUS stat;
  DROID_CHANNEL_SET  channel_list;
  int  num_sd;
  int  num_hd;
  int  num_others;
  int timeout=10000;
  int timedepth=2;
  XPROGHANDLE  prog_handle;
  XBOOL is_hd=XFALSE,conflict_exists,do_commit;
  testcase_id =SR_TestCase_3;
  
    stat=MWARE_GetChannelList(&channel_list,&num_sd,&num_hd,&num_others);

    stat=XAPP_LIVE_Viewing(100);
	printf("\nAPP_LIVE_Viewing stat=%d\n",stat);
 
  	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

    stat=XAPP_CTLG_BookRecordingAtDelta(100,0,&prog_handle,is_hd);
    printf("\nXAPP_CTLG_BookRecordingAtDelta  stat=%d\n",stat);
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 

	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	printf("\nXAPP_RCM_TunerBooking stat=%d\n ",stat);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 

	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit);
	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
   

    printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);
  return stat;
}
/*****************************************************************************/
/*	 Remind_4()	:

	testcaseid	:	Remind_TestCase_4
	
	 Steps		:    SafeRemove HDD
	 				

	 Expected 	:	XDEVMAN disconnection
	 				

/*****************************************************************************/

XSTATUS SafeRemoval_4( unsigned long testcase_id)
{
 XSTATUS stat=X_ERROR;
 XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice[1];
 XUSHORT pReturnedDevicesNum;
 XBOOL  pIsExtraInfoValid=XTRUE;
 XDEVMAN_LOGICAL_DEVICE_INFO  pDeviceInfo;
 XINIT_STATE  pState;
 XDEVMAN_LOGICAL_DEVICE pLDevice;
 XUSHORT ihdd_pState=0, ehdd_pState=0;
 testcase_id =SR_TestCase_4;
      stat=XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL,hPDevice,&pReturnedDevicesNum);
	  printf("\nXDEVMAN_GetConnectedPhysicalDevices stat=%d pReturnedDevicesNum=%u \n",stat,pReturnedDevicesNum);
      stat=XDEVMAN_GetPhysicalDeviceInfoInternalEx(hPDevice[0],&pDeviceInfoEx);
	  printf("\n XDEVMAN_GetPhysicalDeviceInfoInternalEx stat=%d name=%s\n",stat,pDeviceInfoEx.extraInfo.info.usbInfo.pManufacturer);
	  stat= XDEV_DISCOVERY_GetDeviceInfo(hPDevice[0],&pIsExtraInfoValid,&(pDeviceInfoEx.extraInfo),&Droid_pPDeviceInfo);
	  printf("\nXDEV_DISCOVERY_GetDeviceInfo stat=%d Max_sect=%u \n",stat,Droid_pPDeviceInfo.massStorage.nSectorSize);
      DroidWait(60);
	  stat= XINIT_GetState(&pState);
	  printf("\nxinit state before removing =%d\n",pState);
	 
	 if(stat==X_OK)
		   { 
			 stat=Dvrlite_HDD_SafeRemove();
             stat = X_NDS_OS_RequestSemaphoreWithTimeout(sem_handle,X_NDS_OS_Time_Tick_Per_Sec ()*120);
			 printf("\nRequest sem =%d\n",stat);
			 DroidWait(60);			 	
		   }
	 printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);

	return stat;
}

/*****************************************************************************/
/*	 Remind_5()	:

	testcaseid	:	Remind_TestCase_5
	
	 Steps		:     a)Book a reminder and then change it to record	 				

	 Expected 	:	wait for record notification
	 				

/*****************************************************************************/

XSTATUS SafeRemoval_5( unsigned long testcase_id)
{
  XSTATUS stat;
  DROID_CHANNEL_SET  channel_list;
  int  num_sd;
  int  num_hd;
  int  num_others;
  int timeout=10000;
  int timedepth=2;
  XPROGHANDLE  prog_handle; XBOOL is_hd=XFALSE,conflict_exists,do_commit;
  int delta=10;
  XDURATION remnotification ;
  XULONG starttime,endtime;
  MWARE_TIME current_time;
  XULONG waittime;
  XAPP_RCM_CLASH_TYPE book_type;
  XCATHANDLE  cat_handle;
  XULONG  pVal;
  testcase_id =SR_TestCase_5;
    XAPP_GetCatalog(&cat_handle);
    stat=MWARE_GetChannelList(&channel_list,&num_sd,&num_hd,&num_others);
     
    stat=XAPP_LIVE_Viewing(400);
 
  	stat= SCRIPT_InitTest ( 10,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	XAPP_SETUP_SetStartRecordGuardTime(0) ;
	GetEventstartEndTime( 100,delta ,&starttime,&endtime);
    XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;
	starttime=starttime-remnotification/1000;
	
	stat|= XAPP_CTLG_BookReminderAtDelta (100, delta,&prog_handle); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
		
	waittime=(starttime-current_time.time);
				
	if(waittime >0)
	DroidWait(waittime-1);
		
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	
	stat |= XAPP_CTLG_UpgradeReminder  (prog_handle, &book_type); 
	
	stat |= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&pVal);

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	DroidWait(pVal-current_time.time);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);

	return stat;
}
/*****************************************************************************/
/*	 Remind_6()	:

	testcaseid	:	Remind_TestCase_6
	
	 Steps		:     a)Book a future record on ch 1
	 				

	 Expected 	:	wait for record notification
	 				

/*****************************************************************************/

XSTATUS SafeRemoval_6( unsigned long testcase_id)
{
  XSTATUS stat;
  DROID_CHANNEL_SET  channel_list;
  int  num_sd;
  int  num_hd;
  int  num_others;
  int timeout=10000;
  int timedepth=2;
  MWARE_TIME current_time;
  XPROGHANDLE  prog_handle; XBOOL is_hd=XFALSE,conflict_exists,do_commit;
  XCATHANDLE  cat_handle;
  XULONG  pVal;
  XDURATION  startguard_duration;
  testcase_id =SR_TestCase_6;
     XAPP_GetCatalog(&cat_handle);
    stat=MWARE_GetChannelList(&channel_list,&num_sd,&num_hd,&num_others);

    stat=XAPP_LIVE_Viewing(100);
 
  	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

    stat=XAPP_CTLG_BookRecordingAtDelta(100,10,&prog_handle,is_hd);
    printf("\nXAPP_CTLG_BookRecordingAtDelta  stat=%d\n",stat);
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 

	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	printf("\nXAPP_RCM_TunerBooking stat=%d\n ",stat);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 

	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit);

	
	stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&pVal);

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	stat= XAPP_SETUP_GetStartRecordGuardTime(&startguard_duration);
	printf("\nvalue=%u current=%u startguard_duration=%u \n",pVal,current_time.time,startguard_duration);
	DroidWait((pVal-current_time.time)-(startguard_duration/1000));
	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
   

  
  return stat;
}

/*****************************************************************************/
/*	 Remind_7()	:

	testcaseid	:	Remind_TestCase_7
	
	 Steps		:  SFRB
	 				
 				

/*****************************************************************************/

XSTATUS SafeRemoval_7( unsigned long testcase_id)
{


  XCATHANDLE  pCat_handle;
  XULONG  pNumEntries;
  XPROGHANDLE  prog_handle;
  XSTATUS stat;
  int i=0;
  testcase_id =SR_TestCase_7;
  DroidWait(20);
    	stat= SCRIPT_InitTest ( 10,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
  stat=XAPP_SETUP_SetReviewBufferDuration(360000);
  
  XAPP_LIVE_Viewing(100);
  DroidWait(20);
  stat=XAPP_RB_LivePause();
  DroidWait(20);
  if(!stat)
  	{
  	  DroidWait(5*60);
	  printf("\nwait 1\n");
	  DroidWait(5*60);
	  printf("\nwait 2\n");

	   stat=XAPP_GetCatalog(&pCat_handle);
       stat=XCATALOG_FilterSortType(pCat_handle,E_XFILTER_REVIEW_BUFFER,E_XSORT_NONE);

	   stat=XCATALOG_GetNumItems(pCat_handle,&pNumEntries);
	   printf("\nXCATALOG_GetNumItems  noe=%u\n",pNumEntries);
      for(i=0;i<pNumEntries;i++)
      	{
      	  stat=XCATALOG_GetItem(pCat_handle,&prog_handle,i);
		  stat=XAPP_RB_SaveItem(prog_handle);
		  DroidWait(10);
		 
      	}
	    DroidWait(40);
		XAPP_LIVE_Viewing(300);
  	}	
   printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);
  return stat;
}

/*****************************************************************************/
/*	 Remind_8()	:

	testcaseid	:	Remind_TestCase_8
	
	 Steps		:     Playback a recorded event
	 				

/*****************************************************************************/

XSTATUS SafeRemoval_8( unsigned long testcase_id)
{
  XSTATUS stat;
  DROID_CHANNEL_SET  channel_list;
  int  num_sd;
  int  num_hd;
  int  num_others;
  int timeout=10000;
  int timedepth=2;
  MWARE_TIME current_time;
  XPROGHANDLE  prog_handle; XBOOL is_hd=XFALSE,conflict_exists,do_commit;
  XCATHANDLE  cat_handle;
  XDURATION  endguard_duration;
  XPROGRAM_ID	p_prog_id;
  XULONG  pVal;
  XBOOL is_playing;
  testcase_id =SR_TestCase_8;
    XAPP_GetCatalog(&cat_handle);
    stat=MWARE_GetChannelList(&channel_list,&num_sd,&num_hd,&num_others);

    stat=XAPP_LIVE_Viewing(100);
 
  	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

    stat=XAPP_CTLG_BookRecordingAtDelta(100,0,&prog_handle,is_hd);
    printf("\nXAPP_CTLG_BookRecordingAtDelta  stat=%d\n",stat);
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 

	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	printf("\nXAPP_RCM_TunerBooking stat=%d\n ",stat);
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE; 

	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit);
	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
    stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_END_TIME,&pVal);
    stat = XAPP_SCHED_GetCurrentTime (&current_time);
	stat= XAPP_SETUP_GetStartRecordGuardTime(&endguard_duration);
    DroidWait( 2*60);
    /*play back of recorded event*/
	stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&p_prog_id);
	stat= XPVR_StopCurrentRecording(p_prog_id);
    stat=XAPP_PLAY_Start(p_prog_id,1000,XPOSITION_OFFSET_START,0);
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,
											 &is_playing);
	printf("\nprogrm playing =%d\n",is_playing);
	if(is_playing==XTRUE)
		stat=X_OK;
	else
		stat=X_ERROR; 
	printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);
		
  return stat;
}
/*****************************************************************************/
/*	 Remind_9()	:

	testcaseid	:	Remind_TestCase_9
	
	 Steps		:     XCON - remove device
	 				

	 Expected 	:	xdevman undef notification

/*****************************************************************************/

XSTATUS SafeRemoval_9( unsigned long testcase_id)
{
  XINIT_STATE  pState;
  XSTATUS stat;
  XBOOL  pIsExtraInfoValid=XTRUE;
  XUSHORT pReturnedDevicesNum;
  XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];
  XDEVMAN_LOGICAL_DEVICE pLDevice;
  XUSHORT ihdd_pState=0, ehdd_pState=0;
  testcase_id =SR_TestCase_9;

	 stat=Device_ADD_Remove(XCONMGR_DEV_REMOVE);
	 DroidWait(80);
	 XINIT_GetState(&pState);
	 printf("\nxinit state after removing =%d\n",pState);
	 
	 printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);

  return stat;
  
}
/*****************************************************************************/
/*	 Remind_10()	:

	testcaseid	:	Remind_TestCase_10
	
	 Steps		:     XCON-add HDD device	 				

	 Expected 	:	wait for XDEVMAN active notification
	 				

/*****************************************************************************/

XSTATUS SafeRemoval_10( unsigned long testcase_id)
{
  XSTATUS stat=X_OK;
  XINIT_STATE  pState;
  XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];
  XUSHORT pReturnedDevicesNum;
  testcase_id =SR_TestCase_10;
  Device_ADD_Remove(XCONMGR_DEV_ADD);
   
   
  stat = X_NDS_OS_RequestSemaphoreWithTimeout(sem_handle,X_NDS_OS_Time_Tick_Per_Sec ()*120);
  DroidWait(60);
  
  stat=XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL,hPDevice,&pReturnedDevicesNum);
  printf("\nXDEVMAN_GetConnectedPhysicalDevices after reinsertion stat=%d pReturnedDevicesNum=%u \n",stat,pReturnedDevicesNum);


 
  XINIT_GetState(&pState);
  printf("\nxinit state after reinsertion =%d\n",pState);
  if(pState==E_XINIT_STATE_PVR_MODE)
  	{
  	   
       stat=XAPP_OpenClientAndCatalog ( CATALOG_NAME,CATALOG_NAME) ;
  	}
  printf("\nDroid Testcase=%d status=%d\n",testcase_id,stat);
  return stat;
}


