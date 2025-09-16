/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   - This file contains the implementation of all XAPP_AUTO functions
     defined in xapp.h.
   - These APIs are for automation support and are not used in the GUI.

  ===========================================================================
   File name: xapp_auto.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdlib.h>

#include "xapp.h"
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
typedef struct _XAPP_AUTO_NOTIFICATION_REQ
{
	XAPP_NOTIFICATION notification;
	XBOOL			 is_requested;
	XBOOL			 is_arrived;
}XAPP_AUTO_NOTIFICATION_REQ;

XTIME xapp_time_t ;
XAPP_CHANNEL_SET	xapp_channel_set ;

/* Notifications related variables */
XAPP_NOTIFICATION		xapp_notify_list[XAPP_MAX_NOTICATIONS] ;
int						notify_index; /* next notification arrival index */

/* Unexpected Notifications matrix */
XAPP_UNEXPECTED_NOTIFY  unexpected_notify_list[XAPP_MAX_UNEXEPECTED];

/* Notification that we are waiting to arrive
TODO: in the future this should be converted to an array*/
XAPP_AUTO_NOTIFICATION_REQ		waited_notification;

unsigned long xapp_auto_notify_handler = -1 ;

static void     *xapp_auto_notify_sem=NULL;
XSTATUS notification_status = XSTATUS_OK;
int script_verification_level;

//JU@NDS time fix CQ 32839, see algorithm in the bug
XLONG correction_pc_stb_time = 0;
XBOOL script_is_run;

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/
void XAPP_AUTO_Main ( _in_ void *params ) ;
XSTATUS XAPP_AUTO_Process_Notification( _in_ XAPP_NOTIFICATION notification ) ;

/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/*===========================================================================*/

/* auto */


/*===========================================================================*/
XSTATUS XAPP_AUTO_Init ( void )
/*!<
  \Description: Initializes the XAPP_AUTO module
  \Parameters:
      \- time	The time T of the scenario, which all times in the scenario
				will be relative to
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	int i ;

	xapp_time_t.time  = 0 ;
	xapp_time_t.milli = 0 ;

	xapp_channel_set.num_channels = 0 ;

	for ( i = 0; i < XAPP_MAX_CHANNEL_SET ; i++ )
	{
		xapp_channel_set.channels[i] = (XUSHORT) XAPP_ILLEGAL_CHANEL ;
	}

	if( X_NDS_OS_CreateProcess ( "Auto_Notification_handler",
							  XAPP_AUTO_Main,
							  X_NDS_OS_PRIORITY_71,
							  10000,
							  40,
							  sizeof(AUTO_MESSAGE),
							  &xapp_auto_notify_handler ) != X_NDS_OS_STATUS_OK)
	{
		return X_ERROR;
	}

	/* create the semaphore that protects the notifications data structures, as locked */
	if (! ( X_NDS_OS_CreateSemaphore(&xapp_auto_notify_sem, 0) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}


	/* Reset the unexpected notification data structures */
	for (i = 0; i<XAPP_MAX_UNEXEPECTED; i++)
	{
		unexpected_notify_list[i].notify_type =  E_XNOTIFY_TYPE_EXTERNAL_LAST;
		unexpected_notify_list[i].counter = 0;
	}

	/* The notification structures should be reset because are reset when
	   callingXAPP_AUTO_StartNotifyMonitor() */

	/* Reset the "wait for" related data structures */
	waited_notification.is_arrived = XFALSE;
	waited_notification.is_requested = XFALSE;
	waited_notification.notification.notify.reason = E_XNOTIFY_TYPE_EXTERNAL_LAST;
	waited_notification.notification.time.time = 0;

	/* Release the semaphore */
	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}

	return XSTATUS_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_AUTO_SetTimeT ( _in_ int cycle, _out_ int * time_to_wait )
/*!<
  \Description: Sets the time T for running a scenario, should be called at
				the beginning of an automatic test to configure the absolute time
				to be used. All the other times in the scenario are relative to it.
				After setting the time, waits for time T to arrive.
  \Parameters:
      \- cycle	 Cycle time of the service to be used in minutes
				 (e.g, 60 when using a 1 hour events at most)
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	MWARE_TIME	current_time ;
	struct tm	ansi_time ;
	int			seconds_to_wait ;
	int			mod ;

	/* look for the next start of round time according to the given channel */
	status = XAPP_SCHED_GetCurrentTime ( &current_time ) ;

	status = XAPP_SCHED_ConvertMwTimeToAnsiTimeGMT ( &current_time, &ansi_time ) ;

	mod = ansi_time.tm_min  % cycle ;

		seconds_to_wait = (cycle - mod) * SEC_PER_MINUTE ;

	/* Remove the seconds of current time */
	seconds_to_wait -= ansi_time.tm_sec ;

	xapp_time_t.time  = current_time.time + seconds_to_wait ;
	xapp_time_t.milli = 0 ;

	/* wait until T */
	//status = XAPP_AUTO_Wait ( seconds_to_wait ) ;
	*time_to_wait = seconds_to_wait ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_AUTO_GetTimeT ( _out_ XTIME * time_t )
/*!<
  \Description: Retrieved time T of the running scenario.
				It is the responsibility of the user to set time T
				at the beginning of the test.
  \Parameters:
      \- time_t
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{

        printf("xapp_time min=%u sec=%u",xapp_time_t.time,xapp_time_t.milli);
	time_t->time = xapp_time_t.time ;
	time_t->milli = xapp_time_t.milli ;

	return XSTATUS_OK ;
}


/*===========================================================================*/
//JU@NDS We desided to change this function and to send parameter in seconds instead of milliseconds
//for  delay in milliseconds you can use the function XAPP_Delay();
//type of parameter should be XLONG if we want to support long waiting
XSTATUS XAPP_AUTO_Wait ( _in_   XLONG  time_to_wait)
/*!<
  \Description: Causes the XAPP to wait as long as the given time
  \Parameters:
    \-time_to_wait - Time to wait in seconds
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	int			seconds;
	int 		minutes;

	//Time_to_wait can be negative if we call this function from scripts (XAPP_AUTO_WaitUntil ())
	status = X_OK;
	if (time_to_wait <0)
	{
		return status;
	}

	minutes = time_to_wait / 60 ;
	seconds = time_to_wait % 60 ;

	XAPP_Debug (X_OK, "Wait for %d  minutes and %d seconds" , minutes,seconds);
	status = XAPP_Delay ( (XULONG) time_to_wait*1000 ) ;

	return status ;
}

/*===========================================================================*/
//JU@NDS type of parameter should be XLONG if we want to support long waiting
XSTATUS XAPP_AUTO_WaitUntil ( _in_ XLONG timer)
/*!<
  \Description: Causes XAPP to wait until time T + delta arrives
  \Parameters:
      \- delta	- time to wait for in seconds
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
   printf("\n xapp auto waitUntil");
   while (timer !=0)
   {
	 
	 X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	 timer = timer - 2000;
   }
   return XSTATUS_OK;

}


/*===========================================================================*/
XSTATUS XAPP_AUTO_GetChannelSet ( _in_	int		set_id ,
								  _out_ XAPP_CHANNEL_SET * channel_set )
/*!<
  \Description: Causes the XAPP to wait until time T + delta arrives
  \Parameters:
      \- set_id
	  \- channel_set
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	char	buffer[256] = {0} ;
	FILE  * fl ;
	int		ch, i, j, line, ch_index ;

	char  	tmp_ch[6] ;
	char  	tmp_cycle[3] ;
		ch_index = 0;

		if ( ( freopen ("channels.txt", "r",&fl) ) != 0 ){
			XAPP_Debug (X_ERROR,"Failed to open channels.txt!!!!!!");
		return XSTATUS_ERROR ;
		}

	line = 0 ;
	while ( ((ch = getc(fl)) != EOF) && line <= set_id )
	{
		memset ( buffer, 0, sizeof(buffer) ) ;

		i = 0 ;
		buffer[i] = (char)ch ;
		while ( (ch = getc(fl)) != '\n' )
		{
			i++ ;
			buffer[i] = (char)ch ;
		}
		line++ ;
	}

	//The input channel set doesn't exist in channels.txt file
	if (line < set_id) {
		XAPP_Debug (X_ERROR,"Input channel set [%d] doesn't exist in channels.txt file." , set_id);
		return XSTATUS_ERROR ;
	}

	i = j = 0 ;
	while ( buffer[i] != '\n' && buffer[i] != '*' )
	{
		while ( buffer[i] == ' ' )
		{
			i++ ;
		}

		if ( buffer[i] =='*' )
			continue ;

		while ( buffer[i] != ',' &&  buffer[i] != ' ' &&  buffer[i] != '[')
		{
			tmp_ch[j] = buffer[i] ;
			i++ ;
			j++ ;
		}
		tmp_ch[j] = '\n' ;
		channel_set->channels[ch_index] = atoi ( tmp_ch ) ;

		//AG@NDS: read cycle
		i++;
		j=0;
		while ( buffer[i] != ']' )
		{
			tmp_cycle[j] = buffer[i] ;
			i++ ;
			j++ ;
		}
		i++ ;//for ']'
		tmp_cycle[j] = '\n' ;
		channel_set->cycle[ch_index] = atoi ( tmp_cycle ) ;
		ch_index++ ;
		j = 0 ;
		i++ ;
	}

	channel_set->num_channels = ch_index ;

	XAPP_Debug ( XSTATUS_OK, "XAPP_AUTO_GetChannelSet: channels_set_id [%d]", set_id) ;

	return XSTATUS_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckProp ( _in_  XPROGHANDLE		prog_handle ,
		          			  _in_  XCATALOG_PROP	prop ,
							  _in_  XULONG			value ,
							  _out_ XBOOL		  *	is_same )
/*!<
  \Description: Checks that the actual value (XULONG) of the property of the given program
                is equal to the given value.
  \Parameters:
      \- prog_handle :
	  \- prop :
	  \- value :
	  \- is_same :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	XDATA		data_val ;
	XBOOL		bool_val ;
	XUCHAR		string_val[XAPP_MAX_STRING_PROP] ; //JU@NDS fix for bug NDSqc00137683
	XUCHAR		string_val_temp[XAPP_MAX_STRING_PROP] ;
	XULONG  	num_val ;
	XULONG  	num_val_temp ;
	char prop_name [100]="None";
	char expected_name [100]="None";
	char actual_name [100]="None";
	int sec, min, hour;
	XDURATION real_duration;
	XDURATION duration;
	XDURATION temp_duration;
	XCATHANDLE cat_handle;
	XPROP_TYPE	prop_type ;


	GET_TYPE2STR_Xprop(prop_name ,prop);


	if (prop == E_XCATALOG_PROP_DURATION_REAL){
		real_duration = 0;

		/* JU@NDS We MUST get real duration of event via XCATALOG_GetRealDuration() and not via XAPP_CTLG_GetProperty by E_XCATALOG_PROP_DURATION_REAL.
		 This property is updated only after end of recording!!!!*/

		XAPP_GetCatalog ( & cat_handle ) ;
		status = XCATALOG_GetRealDuration ( cat_handle, prog_handle, &real_duration  ) ;
		XAPP_Debug ( status, "XCATALOG_GetRealDuration :  catalog handle [0x%x], program handle [%d], real duration [%d] ", cat_handle, prog_handle, real_duration) ;

		if (status)
		 {
		    *is_same = XFALSE;
			return status;
		 }

		//to add +/- 50 sec to duration of event
        duration = (XLONG)value;

		if (real_duration < (duration-50000) || real_duration > (duration+50000)){
          

			temp_duration = real_duration/MILI_PER_SEC;
			hour = temp_duration/SEC_PER_HOUR;
			min = (temp_duration%SEC_PER_HOUR)/MIN_PER_HOUR;
			sec = (temp_duration%SEC_PER_HOUR)%MIN_PER_HOUR;
			//sprintf_s (actual_name,sizeof (actual_name), "%dH:%dM:%dS",hour,min,sec);

			temp_duration = duration/MILI_PER_SEC;
			hour = temp_duration/SEC_PER_HOUR;
			min = (temp_duration%SEC_PER_HOUR)/MIN_PER_HOUR;
			sec = (temp_duration%SEC_PER_HOUR)%MIN_PER_HOUR;
			//sprintf_s (expected_name,sizeof (expected_name), "%dH:%dM:%dS",hour,min,sec);

			XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckProp : prop [%d = %s], expected [%d = %s], got [%d = %s] ",
				prop,  prop_name , duration ,expected_name,  real_duration , actual_name) ;
			*is_same = XFALSE ;
			return XSTATUS_OK;
    	}
	    *is_same = XTRUE;
		return XSTATUS_OK;
	}

	//Case prop != E_XCATALOG_PROP_DURATION_REAL

	status = XAPP_CTLG_GetProperty ( prog_handle, prop, &data_val, &bool_val, string_val, &num_val,&prop_type ) ;
     if (status)
	 {
        *is_same = XFALSE;
		return status;
	 }

	if ( num_val == value ){
		*is_same = XTRUE ;
	}else{
		*is_same = XFALSE ;
	}
/*JU@NDS workaround for scripts that running on DTUNE or nSR projects. In this scripts
     in B2B scenarion there will be E_XREC_ERR_REASON_OK instead of E_XREC_WARN_REASON_CONFLICT
	 in this scenario events should be E_XEVENT_STAT_RECORDED
	 see define WORKAROUND_FOR_DTUNE */ 
	if ( !(*is_same) )
	{
		if (prop == E_XCATALOG_PROP_RECORD_REASON)
		{
            #ifdef WORKAROUND_FOR_DTUNE
			if (value == E_XREC_WARN_REASON_CONFLICT && num_val == E_XREC_ERR_REASON_OK){
					status = XAPP_CTLG_GetProperty ( prog_handle, E_XCATALOG_PROP_EVENT_STATUS, &data_val, &bool_val, string_val_temp, &num_val_temp,&prop_type ) ;
					if(num_val_temp == E_XEVENT_STAT_RECORDED){
						XAPP_Debug ( XAPP_WARNING, "JU@NDS the script is OK, it is DTUNE or nSR project - workaround") ;
						*is_same = XTRUE ;
					}
			}
			#endif

			GET_TYPE2STR_XrecordReason(expected_name ,value);
			GET_TYPE2STR_XrecordReason(actual_name ,num_val);
			XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckProp : prop [%d = %s], expected [%d = %s], got [%d = %s] ",
			prop,  prop_name , value ,expected_name ,  num_val , actual_name) ;
			return XSTATUS_OK;
		}

		if (prop == E_XCATALOG_PROP_EVENT_STATUS)
		{

			GET_TYPE2STR_XeventStatus(expected_name ,value);
			GET_TYPE2STR_XeventStatus(actual_name ,num_val);
			XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckProp : prop [%d = %s], expected [%d = %s], got [%d = %s] ",
				prop,  prop_name , value ,expected_name ,  num_val , actual_name) ;
			return XSTATUS_OK;
		}

		//Prop is unknown  by function
		XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckProp : prop [%d], expected [%d], got [%d] ", prop, value, num_val ) ;
	}

	return XSTATUS_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckPropBool ( _in_  XPROGHANDLE		prog_handle ,
		          			  _in_  XCATALOG_PROP	prop ,
							  _in_  XBOOL			value ,
							  _out_ XBOOL		  *	is_same )
/*!<
  \Description: Checks that the actual value (XBOOL) of the property of the given program
                is equal to the given value.
  \Parameters:
      \- prog_handle :
	  \- prop :
	  \- value :
	  \- is_same :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	XBOOL		bool_val ;

	char prop_name [100]="None";
	char expected_name [100]="None";
	char actual_name [100]="None";

	//status = XAPP_CTLG_GetProperty ( prog_handle, prop, &data_val, &bool_val, string_val, &num_val ) ;
	status = XAPP_CTLG_GetPropBool ( prog_handle, prop, &bool_val ) ;

	if (status)
	 {
        *is_same = XFALSE;
		return status;
	 }

	if ( bool_val == value ){
		*is_same = XTRUE ;
	}else{
		*is_same = XFALSE ;
	}

	if ( !(*is_same) )
	{
		if (prop == E_XCATALOG_PROP_KEEP)
		{
			GET_TYPE2STR_Xprop(prop_name ,prop);

			if (value){
				strcpy_s(expected_name,sizeof(expected_name),"XTRUE");
			}else{
				strcpy_s(expected_name,sizeof(expected_name),"XFALSE");
			}

			if (bool_val){
				strcpy_s(actual_name,strlen(actual_name),"XTRUE");
			}else{
				strcpy_s(actual_name,strlen(actual_name),"XFALSE");
			}

			XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckPropBool : prop [%d = %s], expected [%d = %s], got [%d = %s] ",
				prop,  prop_name , value ,expected_name ,  bool_val , actual_name) ;
			return XSTATUS_OK ;
		}

		//Prop is unknown  by function
		XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckProp : prop [%d], expected [%d], got [%d] ", prop, value, bool_val ) ;
	}

	return XSTATUS_OK ;
}



/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckLive ( _in_  XUSHORT    channel ,
		          			  _out_ XBOOL  *   is_same )
/*!<
  \Description: Checks that the actual live is equal to the given channel
  \Parameters:
      \- channel :
	  \- is_same :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS status ;
	XUSHORT live_channel ;

	status = XAPP_LIVE_GetChannel ( &live_channel ) ;
	if ( live_channel == channel && status == XSTATUS_OK)
		*is_same = XTRUE ;
	else
		*is_same = XFALSE ;

	if ( !(*is_same) ){
		XAPP_Debug ( XAPP_ERROR, "live failure: expected live on [%d], actual live on [%d] ", channel, live_channel ) ;
	}else{
		XAPP_Debug (X_OK, "XAPP_AUTO_CheckLive : expected live on [%d] is OK", channel, live_channel ) ;
	}

	return status ;
}
#if 0
XSTATUS XAPP_SCHED_GetCurrentTime ( _out_ MWARE_TIME * current_time )  
/*!<
  \Description: 
  \Parameters:
      \- current_time            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	int i;
	
//JU@NDS investigation of time waiting problems
	for  (i =0; i < 60; i++)
	{ 
	status = MWARE_GetCurrentTime ( current_time ) ;
		
	//XAPP_Debug ( status, "MWARE_GetCurrentTime: current_time [%d], returned status [%d]", current_time->time , status) ;

		if (current_time->time & 0x80000000)
		{
//		XAPP_Debug ( XSTATUS_ERROR, "MWARE_GetCurrentTime: ERROR!!!!!!!!!!! time [%d]", i) ;
	//	XAPP_Delay(10000);
	//return XSTATUS_ERROR;
	  printf("\n print time error in file=%s",__FILE__);
		}
		else
		{
	return status ;
		}
	}
	return status ;
}
 

#endif

/*===========================================================================*/
//JU@NDS I changed timeout (int to XULONG)
XSTATUS XAPP_AUTO_WaitNotify ( _in_ XNOTIFY_PAYLOAD *  notificaiton,
		          			   _in_ XULONG			   timeout,
							   _in_ int				   past_time_window)
/*!<
  \Description: Waits until the notification arrives.
  \Parameters:
      \- notificaiton	  :	 notification payload
	  \- timeout		  :  timeout in milliseconds to the notification
	  \- past_time_window :  time in the past that the function will check if
							 the specific notification already arrived (seconds).
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, or the timeout arrived.
\*===========================================================================*/
{
   printf("FILE=%s",__FILE__);
   printf("Inside XAPP_AUTO_WaitNotify");
	XULONG timer = 0;
	int local_index = 0;
	MWARE_TIME local_time;
	char notify_str[100];
	time_t time_status;
	time_t pc_time;
	XRCM_CONFLICT_HANDLE	   conflict_handle;

	/* copy the requested notification and turn on the request flag */
	#if 0
	if (! ( X_NDS_OS_RequestSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}
	#endif
		

	memcpy(&(waited_notification.notification), notificaiton, sizeof(XNOTIFY_PAYLOAD));
	waited_notification.is_arrived = XFALSE;
	waited_notification.is_requested = XTRUE;


	/* Get current time */

	//JU@NDS time fix CQ 32839, see algorithm in the bug
	if (script_is_run)
	{
		pc_time = time(&time_status);

		local_time.time = pc_time+correction_pc_stb_time;
		local_time.milli = 0;
      XAPP_Debug ( XSTATUS_OK, "PC time after correction %d",local_time.time) ;
	}
	else
	{
		XAPP_SCHED_GetCurrentTime ( &local_time ) ;
	}


	/* Get the local index */
        //JU@NDS -1 from notify_index because notify_index pointers to next empty place for new notification
	local_index = notify_index-1;


	//JU@NDS We add timeout of waiting for XRCM_NOTIFY_CONFLICT_OPENED
	if (notificaiton->reason == E_XRCM_NOTIFY_CONFLICT_OPENED)
	{
      // GetXappConflictHandle (&conflict_handle);

	   if (conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL) //JU@NDS we still didn't get handle by notification
	   {
       timeout = timeout*2;
	   XAPP_Debug ( XSTATUS_OK, "JU@NDS Timeout of waiting for XRCM_NOTIFY_CONFLICT_OPENED is doubleed [%d]", timeout) ;
	}
	   else
	   {
	   XAPP_Debug ( XAPP_WARNING, "JU@NDS XAPP has got already XRCM_NOTIFY_CONFLICT_OPENED with conflict handle [%d]", conflict_handle) ;
	   }
	 }

	/* check in the past for the notification */

	while ((abs((xapp_notify_list[((local_index)%(XAPP_MAX_NOTICATIONS))].time.time -
		local_time.time)) < (unsigned int)(past_time_window))
		//AG@NDS - exit loop when notification was found in the notifications array
		&& (waited_notification.is_arrived == XFALSE))

	{

		/* Check if it is the requested notification */
		if ((xapp_notify_list[((local_index)%(XAPP_MAX_NOTICATIONS))].notify.reason == notificaiton->reason))

		{
			memcpy(&(waited_notification.notification), &(xapp_notify_list[((local_index)%(XAPP_MAX_NOTICATIONS))].notify), sizeof(XNOTIFY_PAYLOAD));
			waited_notification.is_arrived = XTRUE;
			waited_notification.notification.time.time = xapp_notify_list[((local_index)%(XAPP_MAX_NOTICATIONS))].time.time;
			waited_notification.notification.time.milli= xapp_notify_list[((local_index)%(XAPP_MAX_NOTICATIONS))].time.milli;
		}
		local_index--;
	}

#if 0
	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}
#endif

	/* wait until the message arrives or timeout */
	/* TODO: this should be protected by the semaphore */

	#ifndef XTVSER_CONFIG_RB_CLEAN_LATER
	while ((waited_notification.is_arrived == XFALSE) &&
		   (timer < timeout))
	{

// AF@NDS:check notification every 2 sec
		//XAPP_Delay ( 2000 ) ;
		timer = timer + 2000;
	}
	#endif
	
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
	//Snigdhad:In case of this notification ,depending on the size of RB and the no of events to cleanup ,
	//the notification may come late.And because we cant start RB before getting this notification ,
	//I am entering in a loop .The loop will be exited only when notification comes.	
	if (notificaiton->reason == E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE)
	{

	while(waited_notification.is_arrived == XFALSE)
	  {
	 XAPP_Debug ( XSTATUS_OK, "Waiting for Notification E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE [%d]", timeout) ;
	
	XAPP_Delay ( 2000 ) ;

	  }
	}
	else
	{
	while ((waited_notification.is_arrived == XFALSE) &&
		   (timer < timeout))
		{
// AF@NDS:check notification every 2 sec
	//	XAPP_Delay ( 2000 ) ;
		timer = timer + 2000;
		}
	}
	#endif
	
	
	
	
	
	
	
/*	while ((waited_notification.is_arrived == XFALSE) &&
		   (timer < timeout))
	{
// AF@NDS:check notification every 2 sec
		//XAPP_Delay ( 2000 ) ;
		timer = timer + 2000;
	}*/

#if 0
	if (! ( X_NDS_OS_RequestSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}

#endif

	waited_notification.is_requested = XFALSE;
#if 0
	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}
#endif

//type2str_xapp_notification (notificaiton->reason, notify_str);
	/* if the message didn't arrived return error */
	if ((timer >= timeout ) && (waited_notification.is_arrived == XFALSE))
	{
		
		XAPP_Debug ( X_ERROR, "Expected notification did not arrive: notify msg [%d = %s]", notificaiton->reason , notify_str) ;
        
/*JU@NDS If we don't whant high level of script verification we don't set  notification_status as WARNING in the cases:
   E_XPVR_NOTIFY_REACHED_BEGIN
   E_XPVR_NOTIFY_REACHED_END

   By default this define isn't set - so we have LOW level
   TODO: I think it is better to use some variblae that can be configured by script and so level will be per script 
*/

		if (script_verification_level == SCRIPT_VERIFY_LOW_LEVEL)	{
		if (notificaiton->reason == E_XPVR_NOTIFY_REACHED_BEGIN || notificaiton->reason == E_XPVR_NOTIFY_REACHED_END){
		XAPP_Debug ( XAPP_WARNING, "JU@NDS script is running in SCRIPT_VERIFY_LOW_LEVEL therefore we do not regard this missing notification") ;
		   	return X_ERROR;
		}
		}

		if (script_verification_level == SCRIPT_VERIFY_HIGH_LEVEL ){
			if (notificaiton->reason == E_XPVR_NOTIFY_REACHED_END){
				notification_status = XAPP_ERR_NOTIFY_NOT_ARRIVED;
			XAPP_Debug ( XAPP_WARNING, "JU@NDS script is running in SCRIPT_VERIFY_HIGH_LEVEL - check E_XPVR_NOTIFY_REACHED_END!") ;
				return X_ERROR;
			}
		}

//JU@NDS to keep notification_status = XAPP_ERR_NOTIFY_NOT_ARRIVED if it happened already once in this script
		notification_status = (notification_status == XAPP_ERR_NOTIFY_NOT_ARRIVED)? XAPP_ERR_NOTIFY_NOT_ARRIVED : XAPP_WARN_NOTIFY_NOT_ARRIVED;


		return X_ERROR;
	}
	else
	{
	        memcpy(notificaiton, &(waited_notification.notification.notify), sizeof(*notificaiton));
		XAPP_Debug ( X_OK, "Expected notification arrived: notify msg [%d = %s]", notificaiton->reason , notify_str) ;
		return XSTATUS_OK;
	}
}


/*===========================================================================*/
XSTATUS XAPP_AUTO_StartNotifyMonitor ( void )

/*!<
  \Description: Starts to monitor the notifications. It reset the counters of
				unexpected notifications
  \Parameters:
      \- none :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	int i;
	XAPP_NOTIFICATION default_notify;


	/* Create one sample of a reset nofication */
	default_notify.notify.identifier = 0;
	default_notify.notify.reason = E_XNOTIFY_TYPE_EXTERNAL_LAST;
	default_notify.notify.result.unsigned_val = 0;

	if (! ( X_NDS_OS_RequestSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}
	/* Reset the counters of the unexpected notification list */
	for (i = 0; i < XAPP_MAX_UNEXEPECTED; i++)
	{
		unexpected_notify_list[i].counter = 0;
	}

	/* Reset all the notification structure */
	for (i = 0; i< XAPP_MAX_NOTICATIONS; i++)
	{
		memcpy(&(xapp_notify_list[i]), &default_notify, sizeof(default_notify));
	}

	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_AUTO_SetUnexpectedNotify ( _in_ XNOTIFY_TYPE * u_notify_list,
									    _in_ int			u_number )
/*!<
  \Description: Sets the List of Unexpected notifications. Usually this function
				should be called at the beginningo of a test.
  \Parameters:
      \- notify_list :	Pointer to the list of the unexpected notification
	  \- number		 :  Lenght of the list of unexpected notifications.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	int i;

	if (! ( X_NDS_OS_RequestSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}

	/* Add the Unexpected Notification to the list */
	for (i = 0; i<u_number; i++)
	{
		unexpected_notify_list[i].notify_type = *(u_notify_list+i);
		unexpected_notify_list[i].counter = 0;
	}

	/* Reset the rest of the unexpected notifications list */
	for (i = u_number; i < XAPP_MAX_UNEXEPECTED; i++)
	{
		unexpected_notify_list[i].notify_type =  E_XNOTIFY_TYPE_EXTERNAL_LAST;
		unexpected_notify_list[i].counter = 0;
	}

	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}

	return XSTATUS_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_AUTO_GetUnexpectedNotify ( _in_out_ XNOTIFY_TYPE  *  u_notify_list[XAPP_MAX_UNEXEPECTED],
									    _out_ int			*  notify_type_counter)
/*!<
  \Description: Gets the Unexpected notifications arrived since the last
				XAPP_AUTO_SetUnexpectedNotify() call.
  \Parameters:
      \- notify_list		 :	 Pointer to the list of unexpected notifications, the
								 counter for each notification is an out parameter.
								 Note: This is not the most elegant solution but
								 will prvent the script writer to deal with dynamic memory
								 allocations.
	  \- notify_type_counter :   Number of different types of unexpected notifications
							 :   arrived.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	int numberOfTimes = 0;	/* number of unexpected notifications entries in the list */
	int i = 0;

	if (! ( X_NDS_OS_RequestSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}

	*notify_type_counter = 0;

	/* scan all the unexpected notification array */
	while((unexpected_notify_list[i].notify_type != E_XNOTIFY_TYPE_EXTERNAL_LAST) &&
		  (i <= XAPP_MAX_UNEXEPECTED))
	{
		/* check if an unexpected notification arrived */
		if (unexpected_notify_list[i].counter != 0 )
		{
			memcpy(u_notify_list[i], &unexpected_notify_list[i], sizeof(unexpected_notify_list[i]));
			(*notify_type_counter) ++;
		}
		i++;
	}

	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}


	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XAPP_AUTO_Report_Notification( _in_ XAPP_NOTIFICATION notification )
/*!<
  \Description: Notifies a notification. This function usually is called by the
				notififcation handler, but in theory can be callec by anyone.
  \Parameters:
      \- notification		 :	 Notification
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	AUTO_MESSAGE msg;

	memcpy(&(msg.data), &notification, sizeof(XAPP_NOTIFICATION));
	msg.message_id = XAPP_AUTO_MSG_NOTIFY;

	if ( X_NDS_OS_Send_MessageEx (xapp_auto_notify_handler, &msg, sizeof(msg)) != X_NDS_OS_STATUS_OK )
	{
		return X_ERROR;
	}
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS XAPP_AUTO_Process_Notification( _in_ XAPP_NOTIFICATION notification )
/*!<
  \Description: Process the notifications.
  \Parameters:
      \- notification		 :	 Notification
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*---------------------------------------------------------------------------*/
{
	int i;
    
/*	if (! ( X_NDS_OS_RequestSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}*/
	
	

	/* Check if the notification is an unexpected one */
	for (i = 0; i<XAPP_MAX_UNEXEPECTED; i++)
	{
		/* If the message is an unexpected the relevant counter is increased*/
		if (notification.notify.reason == unexpected_notify_list[i].notify_type)
		{
			unexpected_notify_list[i].counter++;
			break;
		}
	}

	/* Copy the notification in the notification array */
	memcpy(&(xapp_notify_list[((notify_index)%XAPP_MAX_NOTICATIONS)]), &notification,
		sizeof(notification));

	/* increment the notify index */
	notify_index++;

	/* Check if we are waiting for a notification  */
	if ((notification.notify.reason == waited_notification.notification.notify.reason ) &&
//		(notification.notify.identifier == waited_notification.notification.notify.identifier) &&
		(waited_notification.is_requested == XTRUE))
	{
		waited_notification.is_arrived = XTRUE;
		memcpy(&(waited_notification.notification) ,&notification, sizeof(notification));
	}

/*	if (! ( X_NDS_OS_ReleaseSemaphore(xapp_auto_notify_sem) == X_NDS_OS_STATUS_OK ))
	{
		return X_ERROR;
	}*/

	return X_OK;
}



/*---------------------------------------------------------------------------*/
void XAPP_AUTO_Main ( _in_ void *params )
/*!<
  \Description: main function for the auto thread.
  \Parameters:
      \- params		 :	 irrelevant
  \Returns:
      \- none
\*---------------------------------------------------------------------------*/
{
	AUTO_MESSAGE		msg ;
	XAPP_NOTIFICATION	notification ;
	MWARE_TIME			mware_time ;

	time_t time_status;
	time_t pc_time;

	/* Wait 10 milliseconds until the queue of the thread is being created */
	//XAPP_Delay for 10 or 1 milliseconds ???
	//XAPP_Delay ( 1000  ) ;

	/* infinite loop */
	while (1)
	{
		/* Wait for messages to be handled */
		X_NDS_OS_Get_MessageEx  (xapp_auto_notify_handler, &msg, sizeof(msg));

		switch(msg.message_id)
		{
		case XAPP_AUTO_MSG_NOTIFY:
			{

				memcpy(&notification, &(msg.data), sizeof(notification));

				//JU@NDS time fix CQ 32839, see algorithm in the bug
				if (script_is_run)
				{
					pc_time = time(&time_status);

					mware_time.time = pc_time+correction_pc_stb_time;
					mware_time.milli = 0;
                    XAPP_Debug ( XSTATUS_OK, "PC time after correction %d",mware_time.time) ;
				}
				else
				{
					XAPP_SCHED_GetCurrentTime ( &mware_time ) ;
				}

				notification.time.time  =  mware_time.time ;
				notification.time.milli =  mware_time.milli ;

                 //JU@NDS what was before in 3.02j
				//memcpy(&notification, &(msg.data), sizeof(notification));
				XAPP_AUTO_Process_Notification(notification);
				break;
			}
		default:
			{
				break;
			}
		}
	}
}

/*===========================================================================*/
XSTATUS XAPP_AUTO_GetTimeCorrection ( _in_ int cycle, _out_ XULONG * time_correction)
/*!<
  \Description: JU@NDS
  \Parameters:
      \- cycle	 Cycle time of the service to be used in minutes
				 (e.g, 60 when using a 1 hour events at most)
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	MWARE_TIME	current_time ;
	struct tm	ansi_time ;
	int			mod ;

	/* look for the next start of round time according to the given channel */
	//
	status = XAPP_SCHED_GetCurrentTime ( &current_time ) ;

	status = XAPP_SCHED_ConvertMwTimeToAnsiTimeGMT ( &current_time, &ansi_time ) ;

	mod = ansi_time.tm_min  % cycle ;

	*time_correction = mod * SEC_PER_MINUTE + ansi_time.tm_sec;

	return status ;
}
//AG@NDS
/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckVerification ( _in_  XPROGHANDLE		prog_handle ,
							_in_  XULONG			event_status_val ,
							_in_  XULONG			record_reason_val ,
							_in_  XULONG event_duration,
							_in_	  XBOOL  keep_event,
							_in_	int event_number,
		          			_out_ XBOOL  *   verification_ok )
/*!<
  \Description: Checks verification of event.
	Gets as an input the program handle and the expected values of properties:
	event_status and record_reason. Returns as output parameter if the verification
	was ok for those properties.
  \Parameters:
      \- prog_handle :
	  \- event_status_val :
	  \- record_reason_val :
	  \- event_duration:
	  \- keep_event:
	  \- event_number:
	  \- verification_ok :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS		status ;
	XBOOL		test_ok;
	XDATA		data_val ;
	XBOOL		bool_val ;
	XUCHAR		string_val[XAPP_MAX_STRING_PROP]={0} ;//JU@NDS fix for bug NDSqc00137683
	XULONG  	num_val ;
	char* bad_character1;
	char* bad_character2;
	XPROP_TYPE	prop_type ;

	status = X_OK;
	*verification_ok = XTRUE;

	//Get event_name
	status = XAPP_CTLG_GetProperty (prog_handle, E_XCATALOG_PROP_EVENT_NAME, &data_val, &bool_val, string_val, &num_val,&prop_type ) ;

       if (strlen(string_val)>MAX_EVENT_NAME){
	   	XAPP_Debug (XSTATUS_ERROR, "The length of event name more than  MAX_EVENT_NAME %s", string_val);
       	}
	   /*JU@NDS fix for issue when the event name includes '<' or '>' and this name can't be printed in xml  */

	   bad_character1=strchr(string_val,'<');
	   bad_character2=strchr(string_val,'>');

	   if (bad_character1){
		   string_val[strlen(string_val)-strlen(bad_character1)]='N';
	   }

	   if (bad_character2){
	       string_val[strlen(string_val)-strlen(bad_character2)]='Y';
		}
	   if (bad_character1 || bad_character2){
		   XAPP_Debug (XAPP_WARNING , "Workaround for XML report: The event name was updated to %s", string_val);
	   }


	XAPP_Debug (X_OK, "Starting verification of event[%d]: %s" ,event_number, string_val);

	//Check event status property
	status = XAPP_AUTO_CheckProp ( prog_handle, E_XCATALOG_PROP_EVENT_STATUS, event_status_val, &test_ok ) ;

	/*JU@NDS If XAPP_AUTO_CheckProp is failed we still want to continue to check
	the other propirties but we set script verification as failed in this case */

	if (status) {
		*verification_ok = XFALSE;
		XAPP_Debug (XSTATUS_ERROR, "XAPP_AUTO_CheckVerification: An error occured while executing verification function!");
	}

	if (test_ok ) {
		XAPP_Debug (X_OK, "property: EVENT_STATUS is ok");
	}
	else {
		XAPP_Debug (X_ERROR, "Error while checking property: EVENT_STATUS of event[%d]: %s", event_number, string_val);
		*verification_ok = (*verification_ok == XFALSE)? XFALSE : test_ok;

	}

	//Check record_reason property
	status = XAPP_AUTO_CheckProp ( prog_handle, E_XCATALOG_PROP_RECORD_REASON, record_reason_val, &test_ok ) ;
	if (status) {
		*verification_ok = (*verification_ok == XFALSE)? XFALSE : test_ok;
	         XAPP_Debug (XSTATUS_ERROR, "XAPP_AUTO_CheckVerification: An error occured while executing verification function!");
	}
	if (test_ok) {
		XAPP_Debug (X_OK, "property: RECORD_REASON is ok");
	}
	else {
		XAPP_Debug (X_ERROR, "Error while checking property: RECORD_REASON of event[%d]: %s", event_number, string_val);
		*verification_ok = (*verification_ok == XFALSE)? XFALSE : test_ok;

	}

  //Check real duration of event
	if (event_duration == -1)// old isn't updated scripts, don't check
	{
		test_ok = XTRUE;
	}
	else //to check duration
	{
		status = XAPP_AUTO_CheckProp ( prog_handle, E_XCATALOG_PROP_DURATION_REAL, event_duration, &test_ok ) ;

	if (status) {
		*verification_ok = XFALSE;
                 XAPP_Debug (XSTATUS_ERROR, "XAPP_AUTO_CheckVerification: An error occured while executing verification function!");
		}
	}

	if (test_ok ) {
		XAPP_Debug (X_OK, "property: EVENT_REAL_DURATION is ok");
	}
	else
	{
		XAPP_Debug (X_ERROR, "Error while checking property: EVENT_REAL_DURATION of event[%d]: %s", event_number, string_val);
		*verification_ok = (*verification_ok == XFALSE)? XFALSE : test_ok;
	}

	//Check if event is keep
	status = XAPP_AUTO_CheckPropBool ( prog_handle, E_XCATALOG_PROP_KEEP, keep_event, &test_ok ) ;
	if (status) {
		*verification_ok = XFALSE;
                 XAPP_Debug (XSTATUS_ERROR, "XAPP_AUTO_CheckVerification: An error occured while executing verification function!");
	}
	if (test_ok ) {
		XAPP_Debug (X_OK, "property: EVENT_KEEP is ok");
	}
	else {
		XAPP_Debug (X_ERROR, "Error while checking property: EVENT_KEEP of event[%d]: %s", event_number, string_val);
		*verification_ok = (*verification_ok == XFALSE)? XFALSE : test_ok;
	}

	return status ;
}

//JU@NDS
/*===========================================================================*/
XSTATUS XAPP_AUTO_CorrectTimeT ( _in_  int cycle)
/*!<
  \Description: Correct time T (time T - cycle)
  \Parameters:
      \- cycle :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{

	xapp_time_t.time  = xapp_time_t.time - cycle*SEC_PER_MINUTE ;
	return X_OK;
}


/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckCatalogState( _in_ int all_events, _in_ int regular_events,  _in_ int rb_events, _in_ int reminders, _in_ int xpush_events, _in_ int reserved1, _in_ int reserved2, _in_ XBOOL catalog_deleted,
		          			  _out_ XSTATUS  *result )
/*!<
  \Description: Checks that the actual state of Catalog the same that is expected
  \Parameters:
  \- all_events;
      \- regular_events :
	  \- rb_events :
	  \- reminders :
	  \- xpush_events :
	  \- reserved1 :
	  \- reserved2 :
	  \- catalog_deleted :
	  \- result:
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/
{

		/*JU@NDS  TODO: */
    XSTATUS status = XSTATUS_OK;
	XSORT_FUNC_TYPE		sort;
	XULONG				num_items ;

    *result = XSTATUS_OK;
	sort = E_XSORT_TIME;

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_REVIEW_BUFFER, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;

	if (num_items !=rb_events){
		XAPP_Debug(XAPP_WARNING, "XAPP_AUTO_CheckCatalogState for [E_XFILTER_REVIEW_BUFFER]: expected [%d], got [%d] items ", rb_events, num_items) ;
		  //JU@NDS we return warning because RB events less importent for verification
		*result = (*result == XSTATUS_ERROR)? XSTATUS_ERROR: XAPP_WARNING;
	}


#if !defined (PROJECT_WITHOUT_XPUSH)

/*	JU@NDS should be immplemented!!!! see bug bug 32841!!!!!!

	if (num_items !=xpush_events){
	not right to use E_XFILTER_PULL_VOD!!!!
		//XAPP_Debug(XAPP_WARNING, "XAPP_AUTO_CheckCatalogState for [E_XFILTER_PULL_VOD]: expected [%d], got [%d] items ",xpush_events, num_items) ;
		  //JU@NDS we return warning because XPUSH events less importent for verification, it depends very much on the Headend
		*result = (*result == XSTATUS_ERROR)? XSTATUS_ERROR: XAPP_WARNING;
	}
	*/
#endif

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_REMIND, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;

	if (num_items !=reminders){
		XAPP_Debug(X_ERROR, "XAPP_AUTO_CheckCatalogState for [E_XFILTER_REMIND]: expected [%d], got [%d] items ", reminders, num_items) ;
		*result = (*result == XSTATUS_ERROR)? XSTATUS_ERROR: XSTATUS_ERROR;
	}

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_RECORD, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;

	if (num_items !=regular_events){
		XAPP_Debug(X_ERROR, "XAPP_AUTO_CheckCatalogState for [E_XFILTER_RECORD]: expected [%d], got [%d] items ", regular_events, num_items) ;
		*result = (*result == XSTATUS_ERROR)? XSTATUS_ERROR: XSTATUS_ERROR;
	}

	status = XAPP_CTLG_SetFilterSort ( E_XFILTER_EPG_ALL, sort ) ;
	status = XAPP_CTLG_GetNumItems ( & num_items ) ;
	if (num_items !=all_events){
		XAPP_Debug(X_ERROR, "XAPP_AUTO_CheckCatalogState for [E_XFILTER_EPG_ALL]: expected [%d], got [%d] items ", all_events, num_items) ;
        //JU@NDS we return warning because ALL includes XPUSH and RB events
		*result = (*result == XSTATUS_ERROR)? XSTATUS_ERROR: XAPP_WARNING;
	}

	return XSTATUS_OK;
}
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS XAPP_AUTO_Wait_XinitNotify (XULONG	timeout,_in_ XINIT_PVR_STATUS pvr_status)
{
	XULONG timer = 0;
	char notify_str[100];
	XINIT_PVR_STATUS pstatus;
	XSTATUS status = XSTATUS_OK;
	type2str_xapp_Xinitstatus (pvr_status,notify_str ) ;
	status = RPC_GetPvrStatus(&pstatus);
	while((pstatus!=pvr_status)&& (timer<timeout))
		{
		timer=timer+2000;
//		XAPP_Delay ( 2000 ) ;
		status = RPC_GetPvrStatus(&pstatus);
		}
	if(timer>=timeout)
		{
			if(pstatus!=pvr_status)
			{
			XAPP_Debug ( X_ERROR, "Expected notification did not arrive: notify msg [ %s]",notify_str) ;
			return XSTATUS_ERROR;
			}
			else
			{
			XAPP_Debug ( X_OK, "Expected notification arrived: notify msg [%s]",notify_str) ;
			return XSTATUS_OK;
			}	
		}
	else
			{
			XAPP_Debug ( X_OK, "Expected notification arrived: notify msg [%s]",notify_str) ;
			return XSTATUS_OK;
			
			}
}

XSTATUS XAPP_AUTO_CheckXinitPvrStatus ( _in_  XINIT_PVR_STATUS pstatus ,_out_ XBOOL  *   is_same ) 
{
	XSTATUS status ;
	XINIT_PVR_STATUS pstat ;

	status= XAPP_GetXinitPvrStatus(&pstat);
	if ( pstat == pstatus && status == XSTATUS_OK)
		*is_same = XTRUE ;
	else
		*is_same = XFALSE ;

	if ( !(*is_same) ){
		XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckXinitPvrStatus: expected XinitPvrStatus [%d], actual XinitPvrStatus [%d] ", pstatus, pstat ) ;
		return XSTATUS_ERROR;
	}else{
		XAPP_Debug (X_OK, "XAPP_AUTO_CheckXinitPvrStatus : expected XinitPvrStatus [%d] is OK", pstat ) ;
		return XSTATUS_OK;		
	}

	//return status ;

}


XSTATUS XAPP_AUTO_CheckXinitState( _in_  XAPP_SYSTEM_STATE xapp_system_stat,_out_ XBOOL  *   is_same ) 
{
XSTATUS status ;
XAPP_SYSTEM_STATE xapp_stat;
xapp_stat=XAPP_GetXinitState();
if ( xapp_stat == xapp_system_stat )//&& status == XSTATUS_OK)
		*is_same = XTRUE ;
	else
		*is_same = XFALSE ;

	if ( !(*is_same) ){
		XAPP_Debug ( XAPP_ERROR, "XAPP_AUTO_CheckXinitState: expected XinitState [%d], actual XinitState [%d] ", xapp_system_stat, xapp_stat ) ;
		return XSTATUS_ERROR;
	}else{
		XAPP_Debug (X_OK, "XAPP_AUTO_CheckXinitPvrStatus : expected XinitState [%d] is OK",xapp_stat ) ;
		return XSTATUS_OK;		
	}

}
#endif




