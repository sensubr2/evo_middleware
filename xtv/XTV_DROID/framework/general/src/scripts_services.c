#include "expansiondisk.h"
#include "xapp.h"
#define xdevmaxclbk	10;
#define xdevmaxnotification	10000;

XDEBUG_DEFINE_FILE("scripts_services.c", XTVDROID)


static void 	*waitednotificationSem = XNULL;
static void 	*waitedxdevclbkSem = XNULL;
static void 	*receivednotificationSem = XNULL;
static void 	*receivedxdevclbkSem = XNULL;


int			time_to_wait ;


typedef struct _DROID_WAITING_XCLIENT_NOTIFICATION_{

	XNOTIFY_PAYLOAD notification ;
	XBOOL			 is_requested;
	XBOOL			 is_arrived;
	}DROID_WAITING_XCLIENT_NOTIFICATION;


	
typedef struct _DROID_WAITING_XDEVMAN_CALLBACK_{
	
		XDEVMAN_LOGICAL_DEVICE_HANDLE handle;
		XDEVMAN_DISK_ACTIVATION_STATE xdevmanstate;		
		XBOOL			 is_requested;
		XBOOL			 is_arrived;
		}DROID_WAITING_XDEVMAN_CALLBACK;

typedef struct _DROID_RECEIVED_XDEVMAN_CALLBACK_{
	
		XDEVMAN_LOGICAL_DEVICE_HANDLE handle;
		XDEVMAN_DISK_ACTIVATION_STATE xdevmanstate;		
		}DROID_RECEIVED_XDEVMAN_CALLBACK;


DROID_WAITING_XCLIENT_NOTIFICATION waited_notification;
//XNOTIFY_PAYLOAD					    received_notification[10000];
XAPP_NOTIFICATION		received_notification[XAPP_MAX_NOTICATIONS] ;




DROID_WAITING_XDEVMAN_CALLBACK waited_xdevmancallback;
DROID_RECEIVED_XDEVMAN_CALLBACK received_xdevmancallback[10	];


int		xdevmanclbk_index=0;
static int		notify_index=0;




XSTATUS CrtSemaphorwaitnotsem ( )
{
	XDEBUG_DEFINE_FUNC(CrtSemaphorwaitnotsem )

	XSTATUS stat;
	
	stat=X_NDS_OS_CreateSemaphore ( &waitednotificationSem , 1 );

	if(X_NDS_OS_STATUS_OK != stat) 
	{
	  XDEBUG_ERROR_1(0u,"SZ@NDS InitSync: X_NDS_OS_CreateSemaphore(%d) failed!!!!!",stat);
	  return X_ERROR;
    }
	else
	  return X_OK;

}


XSTATUS CrtSemaphorwaitdevclbacksem ( )
{

	XDEBUG_DEFINE_FUNC(CrtSemaphorwaitdevclbacksem )

	XSTATUS stat;
	
	stat=X_NDS_OS_CreateSemaphore ( &waitedxdevclbkSem , 1 );

	if(X_NDS_OS_STATUS_OK != stat) 
	{
	  XDEBUG_ERROR_1(0u,"SZ@NDS InitSync: X_NDS_OS_CreateSemaphore(%d) failed!!!!!",stat);
	  return X_ERROR;
}
	else
	  return X_OK;


}


XSTATUS CrtSemaphorreceivednotsem ( )
{

	XDEBUG_DEFINE_FUNC(CrtSemaphorreceivednotsem )
		
	XSTATUS stat;
	
	stat=X_NDS_OS_CreateSemaphore ( &receivednotificationSem , 1 );

	if(X_NDS_OS_STATUS_OK != stat) 
	{
	  XDEBUG_ERROR_1(0u,"SZ@NDS InitSync: X_NDS_OS_CreateSemaphore(%d) failed!!!!!",stat);
	  return X_ERROR;
}
	else
	  return X_OK;



}


XSTATUS CrtSemaphorreceiveddevclbacksem ( )
{
	XDEBUG_DEFINE_FUNC(CrtSemaphorreceiveddevclbacksem)

	XSTATUS stat;

	stat=X_NDS_OS_CreateSemaphore ( &receivedxdevclbkSem , 1 );

	if(X_NDS_OS_STATUS_OK != stat) 
	{
	  XDEBUG_ERROR_1(0u,"SZ@NDS InitSync: X_NDS_OS_CreateSemaphore(%d) failed!!!!!",stat);
	  return X_ERROR;
    }
	else
	 return X_OK;

}

XSTATUS SCRIPT_SetHandle(_in_ int type, _in_ XPROGHANDLE   prog_handle)
/*!<
  \Description:
  \Parameters:
		\- type
		\- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{

	if (prog_handle == XPROGHANDLE_ILLEGAL){
	 	XAPP_Debug(X_ERROR, "SCRIPT_SetHandle: prog_handle is illegal!!  ") ;
	}

	if (progs_handles.num_progs == XAPP_MAX_PROG_SET ||rb_handles.num_progs == XAPP_MAX_PROG_SET ){
	 	XAPP_Debug(X_ERROR, "SCRIPT_SetHandle: you got MAX limit of programs!!") ;
		//return X_ERROR;
	}

	switch (type) {
		case PROG_HANDLE: // for regular programs (record and reminder) and MR
        case SFRB_HANDLE: // when there is SFRB we add event to progs_handles array as new program
			progs_handles.progs[progs_handles.num_progs] = prog_handle;
			progs_handles.num_progs++;
		//	prog_index++;
			break;
		}

	return X_OK;
}


XSTATUS Script_InitHandlesArrays()
/*!<
  \Description:
  \Parameters:
	\- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	int i;

	for (i = 0; i < XAPP_MAX_PROG_SET; i++){
		progs_handles.progs[i]= XPROGHANDLE_ILLEGAL;
       	rb_handles.progs[i]= XPROGHANDLE_ILLEGAL;
       }

       progs_handles.num_progs = 0;  //for program hadles of recordings and reminders
       rb_handles.num_progs = 0;  //for program handles of RB events

	   rb_index = 0;
	   prog_index = 0;

	for (i = 0; i < XAPP_RCM_MAX_JOBS; i++){
		conflict_handles[i]= XPROGHANDLE_ILLEGAL;
       }
	return X_OK;
}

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
	printf("currenttime in script init =%d\n",current_time.time);

	/*JU@NDS time fix:	correction between real time of STB and PC time, may be negative */
	//correction_pc_stb_time = current_time.time - pc_time;
	XAPP_Debug (XSTATUS_OK, "Time correction %d", correction_pc_stb_time) ;


	status = XAPP_AUTO_SetTimeT ( cycle, &time_to_wait ) ;

	time_temp = cycle*SEC_PER_MINUTE - time_to_wait;


	if (time_temp < (time_correction-1)){//we can not to wait till start of new event
		//time_correction-1 - for to be sure that we will not in the state time_temp > time_correction in the end of the code
		status = XAPP_AUTO_CorrectTimeT ( cycle ) ;
		status = XAPP_AUTO_Wait (time_correction - time_temp) ;
        //JU@NDS time fix CQ 32839, see algorithm in the bug
      //  script_is_run = XTRUE;
		return status ;
	}

	//we need to wait till start of new event + time correction
	status = XAPP_AUTO_Wait (time_to_wait + time_correction);

	//JU@NDS time fix CQ 32839, see algorithm in the bug
	//script_is_run = XTRUE;
	return status ;


}



void Initialise_Script()
{

	int i=0;
	printf("semaphore request for waitednotificationSem\n");
	X_NDS_OS_RequestSemaphore(waitednotificationSem );
	waited_notification.is_arrived=XFALSE;
	waited_notification.is_requested=XFALSE;
	waited_notification.notification.reason=0;
	X_NDS_OS_ReleaseSemaphore(waitednotificationSem); 
	printf("semaphore release for waitednotificationSem\n");


	printf("semaphore request for waitedxdevclbkSem\n");
	X_NDS_OS_RequestSemaphore(waitedxdevclbkSem);
	waited_xdevmancallback.handle=-1;
	waited_xdevmancallback.is_arrived=XFALSE;
	waited_xdevmancallback.is_requested=XFALSE;
	waited_xdevmancallback.xdevmanstate=XDEVMAN_DISK_ACTIVATION_STATE_LAST;
	X_NDS_OS_ReleaseSemaphore(waitedxdevclbkSem);

	printf("semaphore release for waitedxdevclbkSem\n");
	

	printf("semaphore request for receivedxdevclbkSem\n");
	X_NDS_OS_RequestSemaphore(receivedxdevclbkSem);
	while(i<10){
	received_xdevmancallback[i].handle=-1;
	received_xdevmancallback[i].xdevmanstate=XDEVMAN_DISK_ACTIVATION_STATE_LAST;
	i++;
		}
	printf("semaphore release for receivedxdevclbkSem\n");
	X_NDS_OS_ReleaseSemaphore(receivedxdevclbkSem);


	printf("semaphore request for receivednotificationSem\n");
		X_NDS_OS_RequestSemaphore(receivednotificationSem);
		
		
	memset(received_notification,0,sizeof(received_notification));
		

	
	X_NDS_OS_ReleaseSemaphore(receivednotificationSem);
		printf("semaphore release for receivednotificationSem\n");

	notify_index=0;

	xdevmanclbk_index=0;

}

	

XSTATUS SCRIPT_SetNotifyPayload (  _in_  XULONG				identifier ,
								   _in_  XULONG				reason ,XULONG res_unsigned_val,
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
	notify_payload->result.unsigned_val=res_unsigned_val;

	status = XSTATUS_OK ;

	return status;
}

XSTATUS DroidWait (int timer)
{

while (timer !=0)
{
	//XAPP_Debug (0, "Droit wating ");	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());//waits 1 sec
	timer = timer - 1;
}
return XSTATUS_OK;
	
}

XSTATUS DroidDelay (_in_ XULONG milli)
{

	XULONG time ; 
	time = (XULONG)(X_NDS_OS_Time_Tick_Per_Sec() * (milli/1000) ) ;	
	X_NDS_OS_Time_Delay ( time ) ;
return XSTATUS_OK;


}



XSTATUS DroidWait_Xclient_Notification(_in_ XNOTIFY_PAYLOAD *  notificaiton,_in_ XULONG			   timeout,int timedepth)
	
	{
		
	int timer=0,i=0;
	int local_index;
	MWARE_TIME local_time;
	
	local_index = notify_index;

	printf("Droid waiting for notification =%d\n",notificaiton->reason);
	//printf("semaphore request for waitednotificationSem\n");
	X_NDS_OS_RequestSemaphore(waitednotificationSem );
	memcpy(&(waited_notification.notification), notificaiton, sizeof(XNOTIFY_PAYLOAD));
	waited_notification.is_arrived = XFALSE;
	waited_notification.is_requested = XTRUE;
	X_NDS_OS_ReleaseSemaphore(waitednotificationSem );
	//printf("semaphore release for waitednotificationSem\n");
	//printf("Droid:chking if notificatin has alreday arrived\n");

	XAPP_SCHED_GetCurrentTime ( &local_time ) ;
	printf("received_notification[((local_index)(XAPP_MAX_NOTICATIONS))].time.time=%d\n",received_notification[((local_index)%(XAPP_MAX_NOTICATIONS))].time.time);			
	while ((abs((received_notification[((local_index)%(XAPP_MAX_NOTICATIONS))].time.time -
		local_time.time)) < (unsigned int)(timedepth))
		//AG@NDS - exit loop when notification was found in the notifications array
		&& (waited_notification.is_arrived == XFALSE))

		{

	i=local_index%XAPP_MAX_NOTICATIONS;
	printf("local_index =%d i=%d\n",local_index,i);
	printf("received_notification[((local_index)(XAPP_MAX_NOTICATIONS))].time.time=%d\n",received_notification[((local_index)%(XAPP_MAX_NOTICATIONS))].time.time);			
	printf("received_notification[((local_index)(XAPP_MAX_NOTICATIONS))].notify.reason=%d\n",received_notification[((local_index)%(XAPP_MAX_NOTICATIONS))].notify.reason);		
//	printf("waited_notification.notification.result.unsigned_short_val =%d received_notification.notification.result.unsigned_short_val=%d\n",waited_notification.notification.result.unsigned_short_val[0],received_notification->result.unsigned_short_val[0]);
	if ((received_notification[((local_index)%(XAPP_MAX_NOTICATIONS))].notify.reason == waited_notification.notification.reason ) &&

		(waited_notification.is_requested == XTRUE))
	{
		//printf("semaphore request for waitednotificationSem\n");
		X_NDS_OS_RequestSemaphore(waitednotificationSem );
		if(waited_notification.notification.result.unsigned_val!= -1)
			{
			if(waited_notification.notification.result.unsigned_val == received_notification[((local_index)%(XAPP_MAX_NOTICATIONS))].notify.result.unsigned_val )

				{
				printf("Droid received notification =%d\n", notificaiton->reason);
				waited_notification.is_arrived = XTRUE;

				}
			
			}

		else
			{
			printf("Droid received notification =%d\n", notificaiton->reason);
		waited_notification.is_arrived = XTRUE;

			}
		X_NDS_OS_ReleaseSemaphore(waitednotificationSem );
		//printf("semaphore release for waitednotificationSem\n");
	}

		local_index--;

	}
#if 0

	while((waited_notification.is_arrived == XFALSE) && i<notify_index)
			{
	printf("waited_notification.notification.result.unsigned_va=%d\n",waited_notification.notification.result.unsigned_val);		

	
	//printf("waited_notification.notification.result.unsigned_short_val =%d received_notification.notification.result.unsigned_short_val=%d\n",waited_notification.notification.result.unsigned_short_val[0],received_notification->result.unsigned_short_val[0]);
	if ((received_notification[i].notify.reason == waited_notification.notification.reason ) &&

		(waited_notification.is_requested == XTRUE))
	{
		printf("semaphore request for waitednotificationSem\n");
		X_NDS_OS_RequestSemaphore(waitednotificationSem );
		if(waited_notification.notification.result.unsigned_val!= -1)
			{
			if(waited_notification.notification.result.unsigned_val == received_notification[i].notify.result.unsigned_val )

				{
				waited_notification.is_arrived = XTRUE;

				}
			
			}

		else
			{
		waited_notification.is_arrived = XFALSE;

			}
	X_NDS_OS_ReleaseSemaphore(waitednotificationSem );
		printf("semaphore release for waitednotificationSem\n");
	}
	else 
		waited_notification.is_arrived = XFALSE;
	i++;
	}

#endif

	while((waited_notification.is_arrived == XFALSE) && (timer <timeout))
	{
	 X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	timer = timer + 2000;
	}

	if ((timer >= timeout ) && (waited_notification.is_arrived == XFALSE))
	{
	printf("Droid:Notification did not arrived=%d\n",waited_notification.notification.reason);
		return X_ERROR;
	
	
	}

	else
		{
		
		printf("Droid:Notification has arrived =%d\n",waited_notification.notification.reason);
		return XSTATUS_OK;
		}
}


void DroidNotify_Xclient_Notification(_in_ XNOTIFY_PAYLOAD *  notification)
		
		{
			
	MWARE_TIME mware_time;	
	int i=notify_index%xdevmaxnotification;
	XAPP_NOTIFICATION receivednotificat;
		

	switch( notification->reason )
			{
	case E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY : 	
	notification->result.unsigned_val=notification->result.unsigned_short_val[1];
	break;
#ifdef XTVSER_FEATURE_HDD_EXTENDER			
	case E_eHDDMGR_NOTIFY_eHDD_ACTIVITY:
	notification->result.unsigned_val=notification->result.unsigned_short_val[0];
	break;
#endif
	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
	stop_rb = XFALSE;
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
    RB_Active_But_Not_Cleaned=XTRUE;
#endif		
	break;
	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
	stop_rb = XTRUE;
	break;

	
	case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
	Set_RB_Handle();
	break;
	case E_XCATALOG_NOTIFY_PROGRAM_UPDATED://ignore this notification
	return ;
	break;
	default:
	break;
			}
	XAPP_SCHED_GetCurrentTime ( &mware_time ) ;

			
	receivednotificat.time.time  =  mware_time.time ;
	receivednotificat.time.milli =  mware_time.milli ;
	receivednotificat.notify.identifier=notification->identifier;
	receivednotificat.notify.reason=notification->reason;
	receivednotificat.notify.result.unsigned_val=notification->result.unsigned_val;
	
	
	printf("Droid received notification =%d time=%d\n",notification->reason,receivednotificat.time.time);
	

	printf("after copy to receivednotificat.notify.reason =%d time=%d\n",receivednotificat.notify.reason,receivednotificat.time.time);		
	printf("semaphore request for receivednotificationSem\n");
	X_NDS_OS_RequestSemaphore(receivednotificationSem);
	memcpy(&(received_notification[i]), &receivednotificat, sizeof(receivednotificat));
	X_NDS_OS_ReleaseSemaphore(receivednotificationSem);
	printf("semaphore release for receivednotificationSem\n");
	
	notify_index++;
		if ((notification->reason == waited_notification.notification.reason ) &&

		(waited_notification.is_requested == XTRUE))
	{
		printf("semaphore request for waitednotificationSem\n");
		X_NDS_OS_RequestSemaphore(waitednotificationSem );
		if(waited_notification.notification.result.unsigned_val!= -1)
			{
			if(waited_notification.notification.result.unsigned_val== notification->result.unsigned_val)

				{
				waited_notification.is_arrived = XTRUE;
				//memcpy(&(waited_notification.notification) ,&notification, sizeof(notification));
				}
			
			}

		else
			{
		waited_notification.is_arrived = XTRUE;
//		memcpy(&(waited_notification.notification) ,&notification, sizeof(notification));
			}
		X_NDS_OS_ReleaseSemaphore(waitednotificationSem );				
		printf("semaphore release for waitednotificationSem\n");
	}
		
		printf("exit DroidNotify_Xclient notification\n");

		}


XSTATUS DroidWait_Xdevman_Callback(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice ,_in_ XDEVMAN_DISK_ACTIVATION_STATE xdevmanstate,_in_ XULONG			   timeout)
{

		int timer=0,index=0;
		X_NDS_OS_RequestSemaphore(waitedxdevclbkSem);
		printf("semaphore request for waitedxdevclbkSem\n");
		waited_xdevmancallback.handle=hDevice;
		waited_xdevmancallback.xdevmanstate=xdevmanstate;		
		waited_xdevmancallback.is_arrived = XFALSE;
		waited_xdevmancallback.is_requested = XTRUE;
		X_NDS_OS_ReleaseSemaphore(waitedxdevclbkSem);
		printf("semaphore release for waitedxdevclbkSem\n");
		

		printf("DroidWait_Xdevman_Callback waiting for callback type=%d for handle=%d \n",waited_xdevmancallback.xdevmanstate,waited_xdevmancallback);

		printf("DroidWait_Xdevman_Callback chcek if callback has alreday arrived\n");

		while((waited_xdevmancallback.is_arrived == XFALSE) && index<xdevmanclbk_index)
			{
		printf("DroidWait_Xdevman_Callback in while loop handle=%d\n",received_xdevmancallback[index].handle);
		printf("DroidWait_Xdevman_Callback in while loop xdevmanstate=%d\n",received_xdevmancallback[index].xdevmanstate);
		

			if((received_xdevmancallback[index].handle ==waited_xdevmancallback.handle) &&
				(received_xdevmancallback[index].xdevmanstate == waited_xdevmancallback.xdevmanstate))
				{
				printf("semaphore request for waitedxdevclbkSem\n");
				X_NDS_OS_ReleaseSemaphore(waitedxdevclbkSem);

				waited_xdevmancallback.is_arrived = XTRUE;
				X_NDS_OS_ReleaseSemaphore(waitedxdevclbkSem);
				printf("semaphore release for waitedxdevclbkSem\n");
			
				printf("Droid:Xdevman callback arrived\n");
				break;

				}
			index++;

			}

		printf("waited_xdevmancallback.is_arrived =%d timer=%d timeouot=%d\n",waited_xdevmancallback.is_arrived,timer,timeout);
		while((waited_xdevmancallback.is_arrived == XFALSE) && (timer <timeout))
		{
		 X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
		timer = timer + 2000;
		}
		printf("waited_xdevmancallback.is_arrived =%d timer=%d timeouot=%d\n",waited_xdevmancallback.is_arrived,timer,timeout);
		if (waited_xdevmancallback.is_arrived == XFALSE)
		{
		printf("Droid:Xdevman callback did not arrived\n");
			return X_ERROR;


		}

		else
			{
			printf("Droid:Xdevman callback arrived\n");
			return XSTATUS_OK;
		}
}

void DroidNotify_Xdevman_Callback(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,_in_ XDEVMAN_DISK_ACTIVATION_STATE xdevmanstate)
{

	int i=xdevmanclbk_index%xdevmaxclbk;
	printf("semaphore request for receivedxdevclbkSem\n");
	X_NDS_OS_RequestSemaphore(receivedxdevclbkSem);
	received_xdevmancallback[i].handle=hDevice;
	received_xdevmancallback[i].xdevmanstate=xdevmanstate;
	X_NDS_OS_ReleaseSemaphore(receivedxdevclbkSem);
	printf("semaphore release for receivedxdevclbkSem\n");
	printf("DroidNotify_Xdevman_Callback state=%d handle=%d\n",received_xdevmancallback[i].xdevmanstate,received_xdevmancallback[i].handle);
	xdevmanclbk_index++;
	
if ((xdevmanstate == waited_xdevmancallback.xdevmanstate ) &&(waited_xdevmancallback.handle == hDevice)&& (waited_xdevmancallback.is_requested == XTRUE))
	{

			printf("DroidNotify_Xdevman_Callback got callback type=%d\n",xdevmanstate);
				{
				printf("semaphore request for waitedxdevclbkSem\n");
				
				X_NDS_OS_RequestSemaphore(waitedxdevclbkSem);
				waited_xdevmancallback.is_arrived = XTRUE;
				waited_xdevmancallback.is_requested = XFALSE;
				X_NDS_OS_ReleaseSemaphore(waitedxdevclbkSem);
				printf("semaphore release for waitedxdevclbkSem\n");
				
				}
			
	}

	
	
}


char *Type2Str( XNOTIFY_PAYLOAD* params )
		{
			
					
	switch( params->reason )
			{
	case E_XPVR_NOTIFY_CREATED_LIVE: 
		return "E_XPVR_NOTIFY_CREATED_LIVE"  ;		
		break;

	case E_XPVR_NOTIFY_START_LIVE:   
		return "E_XPVR_NOTIFY_START_LIVE"  ;
		break;
	
	case E_XPVR_NOTIFY_STOP_LIVE:
		return "E_XPVR_NOTIFY_STOP_LIVE"  ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_LIVE:
		return "E_XPVR_NOTIFY_DESTROYED_LIVE"  ;
		break;

	case E_XPVR_NOTIFY_LIVE_SNATCHED:
		return "E_XPVR_NOTIFY_LIVE_SNATCHED"  ;
		break;

	case E_XPVR_NOTIFY_END_LIVE:
		return "E_XPVR_NOTIFY_END_LIVE"  ;		
		break;

	case E_XPVR_NOTIFY_CREATED_RECORD:
		return "E_XPVR_NOTIFY_CREATED_RECORD"  ;
		break;

	case E_XPVR_NOTIFY_START_RECORD:
		return "E_XPVR_NOTIFY_START_RECORD"  ;
		break;

	case E_XPVR_NOTIFY_STOP_RECORD:
		return "E_XPVR_NOTIFY_STOP_RECORD"  ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_RECORD:
		return "E_XPVR_NOTIFY_DESTROYED_RECORD"  ;
		break;

	case E_XPVR_NOTIFY_CREATED_PLAY:
		return "E_XPVR_NOTIFY_CREATED_PLAY"  ;
		break;

	case E_XPVR_NOTIFY_START_PLAY:
		return "E_XPVR_NOTIFY_START_PLAY"  ;
		break;

	case E_XPVR_NOTIFY_STOP_PLAY:
		return "E_XPVR_NOTIFY_STOP_PLAY"  ;
		break;

	case E_XPVR_NOTIFY_DESTROYED_PLAY:
		return "E_XPVR_NOTIFY_DESTROYED_PLAY"  ;
		break;

	case E_XPVR_NOTIFY_SPEED:
		return "E_XPVR_NOTIFY_SPEED"  ;
		break;

	case E_XPVR_NOTIFY_OFFSET:
		return "E_XPVR_NOTIFY_OFFSET"  ;
		break;

	case E_XPVR_NOTIFY_REACHED_BEGIN:
		return "E_XPVR_NOTIFY_REACHED_BEGIN"  ;
		//pause for handling the leds
		//Handle_Led ( ; 
		break;

	case E_XPVR_NOTIFY_REACHED_END:
		return "E_XPVR_NOTIFY_REACHED_END"  ;
		//pause for handling the leds
		//Handle_Led ( ; 
		break;

	case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
		return "E_XPVR_NOTIFY_REACHED_INTERRUPTION"  ;
		break;

	case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
		return "E_XPVR_NOTIFY_REACHED_NEW_EVENT"  ;
		break;

	case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
		return "E_XPVR_NOTIFY_TUNING_STATE_CHANGED"  ;
		break;

	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
		return "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD"  ;
		//stop_rb = XFALSE;
	//#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
     //   RB_Active_But_Not_Cleaned=XTRUE;
     //   #endif		
		break;

	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		return "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD"  ;
		//stop_rb = XTRUE;
		break;

	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
		return "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT"  ;
		break;

	case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
		return "E_XPVR_NOTIFY_END_REVIEW_BUFFER"  ;
		break;

	case E_XPVR_NOTIFY_ENABLE:
		return "E_XPVR_NOTIFY_ENABLE"  ;
		break;

/*	case E_XPVR_NOTIFY_LAST :
		return "E_XPVR_NOTIFY_LAST"  ;
		break;*/

		/* XCONFLICT NOTIFICATIONS */
	
	case E_XCONFLICT_NOTIFY_OCCURRED:
		return "E_XCONFLICT_NOTIFY_OCCURRED"  ;
		break;

	case E_XCONFLICT_NOTIFY_RESOLVED:
		return "E_XCONFLICT_NOTIFY_RESOLVED"  ;
		break;
		
		/* RCM conflict notifications */
	case E_XRCM_NOTIFY_CONFLICT_OPENED:					
		return "E_XRCM_NOTIFY_CONFLICT_OPENED"  ;			
		break;
        
	case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
		return "E_XRCM_NOTIFY_CONFLICT_RESOLVED"  ;
		break;
	
	case E_XRCM_NOTIFY_CONFLICT_UPDATED:
		return "E_XRCM_NOTIFY_CONFLICT_UPDATED"  ;				
		break;
		
		/* catalog notifications */
	case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
		return "E_XRCM_NOTIFY_CONFLICT_DELETED"  ;	
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
		return "E_XCATALOG_NOTIFY_PROGRAM_ADDED"  ;
		//XAPP_SetService_and_channel(params->identifier;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
		return "E_XCATALOG_NOTIFY_PROGRAM_UPDATED"  ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
		return "E_XCATALOG_NOTIFY_PROGRAM_RECORD_START"  ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
		return "E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP";
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
		return "E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL"  ;
		break;

	case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
		return "E_XCATALOG_NOTIFY_PROGRAM_REMINDER"  ;
		break;

		/* XSETUP notifications */
		
	case E_XSETUP_NOTIFY_VALUE_CHANGED:
		return "E_XSETUP_NOTIFY_VALUE_CHANGED";
		break;
		
		/* the xpush is ready */
	case E_XPUSH_NOTIFY_READY:
		return "E_XPUSH_NOTIFY_READY";
		break;	

/*! device manager notifications */
	case E_XDEVICE_MANAGER_NOTIFY:
		return "E_XDEVICE_MANAGER_NOTIFY";
		break;
#if !defined(XTVSER_CONFIG_XTV_4_2)
	case E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED:
		return "E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED";
		break;
#endif
		/* XCLIENT notifications */
		
	case E_XCLIENT_NOTIFY_CLIENT_ADDED:
		return "E_XCLIENT_NOTIFY_CLIENT_ADDED";
		break;

	case E_XCLIENT_NOTIFY_CLIENT_DELETING:
		return "E_XCLIENT_NOTIFY_CLIENT_DELETING";
		break;

	case E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED:
		return "E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED";
		break;

	case E_XCLIENT_NOTIFY_CLIENT_OPENED:
		return "E_XCLIENT_NOTIFY_CLIENT_OPENED";
		break;

	case E_XCLIENT_NOTIFY_CLIENT_CLOSING:
		return "E_XCLIENT_NOTIFY_CLIENT_CLOSING";
		break;

	case E_XNOTIFY_TYPE_EXTERNAL_LAST:
		return "E_XNOTIFY_TYPE_EXTERNAL_LAST";
		break;
// Snigdhad: to support the new API
//#if defined (XTVSER_CONFIG_RB_CLEAN_LATER
	case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
		return "E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE";
		//Set_RB_Handle(;
		break;
//#endif

	case E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY :		
		
		if(params->result.unsigned_short_val[1] == E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED)
		{
		return "E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED";

		}
		else 
		{
		if(params->result.unsigned_short_val[1] == E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED)
		{
		return"E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED";

		}

		
		}
		break;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	case E_eHDDMGR_NOTIFY_eHDD_ACTIVITY:
		
		switch(params->result.unsigned_short_val[0])
		{
			case eHDD_ACTIVITY_ACTIVATION_START:
		return"eHDD_ACTIVITY_ACTIVATION_START ";
			break;

			case eHDD_ACTIVITY_GHOST_CLEANUP_START:
			return "eHDD_ACTIVITY_GHOST_CLEANUP_START";
			break;
				
			case eHDD_ACTIVITY_CATALOG_SYNC_START:
			return "eHDD_ACTIVITY_CATALOG_SYNC_START";
			break;
			case eHDD_ACTIVITY_ACTIVATION_COMPLETE	:
		return "eHDD_ACTIVITY_ACTIVATION_COMPLETE ";
			break;

			case eHDD_ACTIVITY_DEACTIVATION_START	:
			return "eHDD_ACTIVITY_DEACTIVAYION_START";
			break;

			case eHDD_ACTIVITY_CATALOG_UNSYNC_START	:
			return "eHDD_ACTIVITY_CATALOG_UNSYNC_START";
			break;

			case eHDD_ACTIVITY_DEACTIVATION_COMPLETE:
			return "eHDD_ACTIVITY_DEACTIVATION_COMPLETE";
			break;
				
			case eHDD_ACTIVITY_ACTIVATION_ERROR:
			return "eHDD_ACTIVITY_DEACTIVATION_COMPLETE";
			break;
			
			default:
				return "error";
				break;
		}
				
		break;
#endif
	case  E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED:
		return " E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED";
		break;
		
	default:
		return "E_XNOTIFY_TYPE_UKNOWN";
		break;
			}
			
		}



