/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  
  ===========================================================================
   File name: xapp_rb.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/

#include "xapp.h"
#include "tvcorewrapper.h"
#include "utilities.h"
#ifdef XTVSER_CONFIG_PROJECT_MOR
#include "middleware.h"
#endif
#include <stdio.h>

#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XLOCATOR			rb_locator ;
MWARE_EVENT_INFO	rb_event_info ;
#ifdef XTVSER_CONFIG_XTV_4_2
XCONNECTION			rb_connection = XCONNECTION_INVALID;
#endif
XPVR_RB_HANDLE		xapp_rb_handle = XPVR_RB_HANDLE_ILLEGAL ;
XCONNECTION			rb_play_connection = XCONNECTION_INVALID ;
XCATHANDLE			xapp_rb_cat_handle = XCATHANDLE_ILLEGAL ;

/*****************************************************************************\
  \Private Functions definitions
\*****************************************************************************/

void SetNullRbEventInfo ( void ) ; 
void FindLiveChannel ( XUSHORT * channel ) ;

/*****************************************************************************\
  \Functions implementation
\*****************************************************************************/


/*===========================================================================*/
XSTATUS XAPP_RB_Init ( void ) 
/*!<
  \Description: Inits the XAPP_RB module
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	//AG@NDS 29/04/07 add init of RB variables
	XSTATUS status;

	/* Set the RB locator to be a null locator */
	status = XMW_LOCATOR_MakeNull ( &rb_locator ) ;

	xapp_rb_handle = XPVR_RB_HANDLE_ILLEGAL ;

	rb_play_connection = XCONNECTION_INVALID ;

	SetNullRbEventInfo () ; 


	return XSTATUS_OK ;

}

/*===========================================================================*/
XSTATUS XAPP_RB_Start ( ) 
/*!<
  \Description: 
  \Parameters:
      \- None	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ;		
	XSTATUS             notify_stat;
	XLOCATOR			xdec ;	
	MW_EVENT_REF		event_ref ;
 	XTIME				xtime ;
	MWARE_TIME			current_time ; 
	XPVR_RB_CONFIG		rb_config ;
	int					dest ;
	XCONNECTION			live_connection ;
	XUSHORT				channel_key ;
	MWARE_SERVICE_REF	service_ref ;
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;


	XAPP_SCRIPTGEN_XAPP_RB_Start ( &is_main);

	XAPP_PrintMILtoSTB("RB_Start",3);


//JUNDS we need to prevent to start RB when RB is started already 

	if (xapp_rb_handle != XPVR_RB_HANDLE_ILLEGAL)
	{
#ifndef XTVSER_CONFIG_RB_CLEAN_LATER
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_RB_Start : RB is started already!!!");	
		XAPP_StopScriptWithError ("XAPP_RB_Start : RB is started already!!!");
		return XSTATUS_ERROR;

#else	//Snigdhad:Support for new 37 API.We cant start RB until we get the clean notification
		if (RB_Active_But_Not_Cleaned)

		{
			XAPP_Debug ( XSTATUS_ERROR, "RB File not yet Cleaned Up ");
			XAPP_Debug ( XSTATUS_ERROR, "Waiting for the RB file to be cleanen UP ");			
			timeout = 10000;
			time_depth = 4;
			SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE, &notify_payload ) ;
			status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
		}
		else
		{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_RB_Start : RB is started already!!!");	
		XAPP_StopScriptWithError ("XAPP_RB_Start : RB is started already!!!");
		return XSTATUS_ERROR;
	}
#endif
	}

	status = XAPP_GetDestination ( &dest ) ;
	
	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;

	status = XPVR_GetLiveXconnection ( &xdec, &live_connection ) ;

   /* If there is no live - do not start RB. Also, if the RB already exists, does not start */
	if ( live_connection == XCONNECTION_INVALID )
	{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_RB_Start : live_connection [XCONNECTION_INVALID]");	
		XAPP_StopScriptWithError ("XAPP_RB_Start : live_connection [XCONNECTION_INVALID]");	
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_ERROR ;
   }

   status = XAPP_SCHED_GetCurrentTime	( &current_time ) ;

   status =	XAPP_SCHED_GetLiveService ( & channel_key ) ;
   
   status =	XAPP_SCHED_GetServiceRef ( channel_key, &service_ref ) ;

   status =	XAPP_SCHED_GetEventInfo ( &service_ref, &current_time, E_MWARE_PF_PRESENT, &rb_event_info ) ;

   xtime.milli = rb_event_info.startTime.milli;
   xtime.time = rb_event_info.startTime.time;

   
   status = MW_EVENT_REF_WRAPPER ( service_ref, xtime, rb_event_info.eventId, &event_ref ) ;

   status = XMW_LOCATOR_MakeEvent ( XTRUE, event_ref, &rb_locator ) ;
   
#ifdef XTVSER_CONFIG_XTV_4_2
   status = XPVR_StartReviewBuffer(&rb_locator,&rb_connection);
   XAPP_Debug ( status, "XPVR_RB_StartReviewBuffer: channel [%d], returned status [%d]", channel_key,   status ) ; 

#else
   rb_config.version = E_XPVR_RB_CONFIG_TYPE_VERSION1;

   status = XPVR_RB_StartReviewBuffer  ( &rb_locator,
										 &xdec,
										 &rb_config,
										 &xapp_rb_handle ) ;

   XAPP_Debug ( status, "XPVR_RB_StartReviewBuffer: channel [%d], xapp_rb_handle [%d] returned status [%d]", channel_key,  xapp_rb_handle, status ) ;
#endif
   timeout = 10000;
   time_depth = 2;
   SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD, &notify_payload ) ;
   notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

   XAPP_UpdatePrintFlag(is_main);

   return status;
}

/*===========================================================================*/
XSTATUS XAPP_RB_Stop ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS status;
	//XULONG tuner_num ;
	int dest ;
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;
    XDURATION rb_duration = -1;
	XBOOL rb_off_scenario = XFALSE;

	XAPP_SCRIPTGEN_XAPP_RB_Stop ( &is_main);


	XAPP_PrintMILtoSTB("RB_Stop",3);


	//AG@NDS: enable to stop the RB play even if RB handle is illegal
	//if (xapp_rb_handle == XPVR_RB_HANDLE_ILLEGAL){
	//	XAPP_Debug ( XSTATUS_ERROR, "XAPP_RB_Stop : RB is stopped already!!!");	
        //return XSTATUS_ERROR;
	//}
	//status = XAPP_GetDestination ( &dest ) ;

	//status = XAPP_LIVE_GetTuner ( &tuner_num ) ;

	///* if there is no live, then there is no RB. return */
	//if ( tuner_num <= 0)
	//{
	//	XAPP_Debug ( XSTATUS_ERROR, "XAPP_RB_Stop : No Live!!!");
	//	return XSTATUS_ERROR ;
	//}
	   
	/* stop the RB playback */
	if ( rb_play_connection != XCONNECTION_INVALID )
	{
	status = XAPP_RB_StopPlay ( );
	}

	if( xapp_rb_handle == XPVR_RB_HANDLE_ILLEGAL )
	{
		return X_OK ;
	}
	/* stop the RB */

	if (stop_rb == XTRUE){ //JU@NDS stop_rb is TRUE when  RB was already stopped  and there was notification RB_STOP. 
		XAPP_SETUP_GetReviewBufferDuration (&rb_duration);
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER        
         if (rb_duration == 0 ||RB_Active_But_Not_Cleaned==XTRUE)
		   rb_off_scenario = XTRUE; // the case of RB OFF + LP and STB already stopped RB.But not cleaned
		else
		{
		   rb_off_scenario = XFALSE; //JU@NDS If we get to here there was any problem
		   XAPP_Debug ( XAPP_WARNING, "JU@NDS stop_rb is TRUE but RB duratioon not 0") ; 
		}
#else
		if (rb_duration == 0){
           rb_off_scenario = XTRUE; // the case of RB OFF + LP and STB already stopped RB
		}else{
		   rb_off_scenario = XFALSE; //JU@NDS If we get to here there was any problem
		   XAPP_Debug ( XAPP_WARNING, "JU@NDS stop_rb is TRUE but RB duratioon not 0") ; 
		}
#endif
	}

	if (rb_off_scenario){
		XAPP_Debug ( XSTATUS_OK, "JU@NDS XPVR_RB_StopReviewBuffer is not called: the case of RB OFF + LP + RB was stopped according to rule (till end an event + till even of the next event)") ; 
        status = XSTATUS_OK; //I didn't want to add warning to script, and we don't wait notification!
	}else{
		  //JU@NDS TODO: still to call RB stop event it is rb_off_scenario = XTRUE??

#ifdef XTVSER_CONFIG_XTV_4_2
	status = XPVR_StopReviewBuffer ( &rb_locator ) ;
#else
	status = XPVR_RB_StopReviewBuffer ( xapp_rb_handle ) ;
#endif
	XAPP_Debug ( status, "XPVR_RB_StopReviewBuffer: rb handle [%d], returned status [%d]", xapp_rb_handle ,  status) ; 

    timeout = 10000;
    time_depth = 4;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
		}

	/* Set the RB locator to be a null locator */
	status	|= XMW_LOCATOR_MakeNull ( &rb_locator ) ;

	
// Snigdhad:Support for new API.With new API rb handle should be illegal only when clean notification is received
	#if !defined (XTVSER_CONFIG_RB_CLEAN_LATER)

	xapp_rb_handle = XPVR_RB_HANDLE_ILLEGAL ;
	#endif

	rb_play_connection = XCONNECTION_INVALID ;

	SetNullRbEventInfo () ; 

	XAPP_UpdatePrintFlag(is_main);
	
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RB_StartPlay ( _in_ XLONG            speed, 
                            _in_ XPOSITION_OFFSET origion, 
                            _in_ XLONG            position_in_ms ) 
/*!<
  \Description: 
  \Parameters:
      \- speed
	  \- origion
	  \- position_in_ms	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XLOCATOR	xdec;
	XUCHAR		locator_type ;
	XSTATUS		status = -1;
	XSTATUS     notify_stat;
	int dest ;  
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;


	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;
  
   /* If there is no RB active , should start a new RB */
	status = XMW_LOCATOR_GetType ( &rb_locator, &locator_type ) ;

	//JU@NDS we check if RB exists by xapp_rb_handle or locator in old xtv

/*Snigdhad(For support of new API):The below section fixes the issue when LP is pressed before getting E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE notification
	We_Need_To_Clean is TRUE when Xapp_Rb_Clean is called and we have not yet got the notification.
	We use "We_Need_To_Clean" instead of RB_Active_But_Not_Cleaned because RB_Active_But_Not_Cleaned 
	will be TRUE when RB is active.In that case if user presses LP we dont need to wait for E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE notification*/
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
	if (xapp_rb_handle != XPVR_RB_HANDLE_ILLEGAL)
	{
		if (We_Need_To_Clean )
		{
			XAPP_Debug ( XSTATUS_ERROR, "RB File not yet Cleaned Up:Waiting for the RB file to be cleanen UP ");
			timeout = 10000;
			time_depth = 4;
			SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE, &notify_payload ) ;
			status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
		}
	}

#endif	
#ifdef XTVSER_CONFIG_XTV_4_2
		if ( locator_type == XLOCATOR_TYPE_NULL )
			
#else
	if (xapp_rb_handle == XPVR_RB_HANDLE_ILLEGAL)
#endif
	{
		XAPP_RB_Start () ; 
	}
	
   
    /*if there is already a playback of RB - return X_ERROR */
    if ( rb_play_connection != XCONNECTION_INVALID )
    {
	    
	    return XSTATUS_ERROR;
	}
#ifdef XTVSER_CONFIG_XTV_4_2
	status = XPVR_StartPlayReviewBuffer (&xdec, &rb_locator, speed, origion, 0, &rb_play_connection ) ;	
	XAPP_Debug ( status, "XPVR_StartPlayReviewBuffer: speed [%d], play connection [%d], returned status [%d]", speed, rb_play_connection,  status ) ; 
#else	
	/* start the playback */
	status = XPVR_RB_StartPlayReviewBuffer ( xapp_rb_handle, &xdec, speed, origion, 0, &rb_play_connection ) ;	
	XAPP_Debug ( status, "XPVR_RB_StartPlayReviewBuffer: rb handle [%d], speed [%d], play connection [%d], returned status [%d]", xapp_rb_handle, speed, rb_play_connection,  status ) ; 
#endif
    timeout = 10000;
    time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_PLAY, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RB_StopPlay ( void ) 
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
	XSTATUS notify_stat;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;
	XBOOL is_main;
	XAPP_SCRIPTGEN_XAPP_RB_StopPlay (&is_main)  ;
	if ( rb_play_connection == XCONNECTION_INVALID ){
		return XSTATUS_ERROR ; 
	}
	
	status = XPVR_StopPlay ( rb_play_connection, XSTOP_MODE_BLACK );
	XAPP_Debug ( status, "XPVR_StopPlay: rb_play_connection [%d], returned status [%d]", rb_play_connection ,  status) ; 

    timeout = 10000;
    time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_PLAY, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	if (status == X_OK)//AF@NDS
	     rb_play_connection = XCONNECTION_INVALID;
	XAPP_UpdatePrintFlag(is_main);
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RB_SetSpeed ( _in_ XLONG speed ) 
/*!<
  \Description: 
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status;
	XSTATUS     notify_stat;
	int			dest ;  
    XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;


     XAPP_SCRIPTGEN_XAPP_RB_SetSpeed (&is_main,speed);

	XAPP_PrintMILtoSTB("RB_SetSpeed",3);

	status = XAPP_GetDestination ( &dest ) ;

   /*if there is already a playback of RB - only set speed is needed. otherwise - start a new playback */
	if ( rb_play_connection == XCONNECTION_INVALID )
	{
		status = XAPP_RB_StartPlay ( speed, XPOSITION_OFFSET_END, 0);		
	}

	else   /* There is an active playback of RB */
	{	
		status = XPVR_SetSpeed ( rb_play_connection, speed);	
		XAPP_Debug ( status, "XPVR_SetSpeed: rb_play_connection [%d], speed [%d], returned status [%d]", rb_play_connection, speed ,   status) ; 

        timeout = 10000;
        time_depth = 2;
        SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_SPEED, &notify_payload ) ;
        notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
	}
	
    XAPP_UpdatePrintFlag(is_main);

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_RB_GetSpeed (_out_ XLONG * speed) 
/*!<
  \Description: 
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;

	if ( rb_play_connection == XCONNECTION_INVALID )
		return XSTATUS_ERROR ;

	status = XPVR_GetSpeed ( rb_play_connection, speed ) ;	
	XAPP_Debug ( status, "XPVR_GetSpeed: play connection [%d], speed [%d], returned status [%d]", rb_play_connection, *speed,  status ) ; 

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RB_SetPosition ( _in_ XPOSITION_OFFSET  origin, 
                              _in_ XLONG             position_in_ms ) 
/*!<
  \Description: 
  \Parameters:
      \- origin
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XNOTIFY_PAYLOAD		notify_payload ;
	int timeout ;
    int time_depth ;
	
	if ( rb_play_connection == XCONNECTION_INVALID )
		return XSTATUS_ERROR ; 
	
	status = XPVR_SetPosition ( rb_play_connection, origin, position_in_ms ) ; 
	XAPP_Debug ( status, "XPVR_SetPosition: play connection [%d], origin [%d], position [%d], returned status [%d]", rb_play_connection, origin, position_in_ms,  status  ) ; 

    timeout = 10000;
    time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_OFFSET, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_RB_GetPosition ( _out_ XLONG             * position_in_ms) 
/*!<
  \Description: 
  \Parameters:      
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	if ( rb_play_connection == XCONNECTION_INVALID )
		return XSTATUS_ERROR ; 

	status = XPVR_GetPosition ( rb_play_connection, position_in_ms ) ; 
	XAPP_Debug ( status, "XPVR_GetPosition : play connection [%d], position [%d], returned status [%d]", rb_play_connection, *position_in_ms ,  status ) ; 
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RB_CatchUpToLive ( void ) 
/*!<
  \Description: Stops the RB playback, and starts the live again on the same channel
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ;
	int					dest ;	
	XUCHAR				locator_type ;
	XULONG				tuner_num ;
	XUSHORT				channel ;
	XRCM_TUNE_OPTIONS	tune_options;
	XBOOL				conflict_exists;
    XBOOL is_main;
	XDURATION rb_duration;
#ifdef XTVSER_CONFIG_PROJECT_MOR
	MWARE_SERVICE_REF service_ref ;
	XUSHORT network_id ;
	XUSHORT transport_id_local ;
	XULONG channel_num = 0;
#endif

    XAPP_SCRIPTGEN_XAPP_RB_CatchUpToLive (&is_main);

	XAPP_PrintMILtoSTB("RB_CatchUpToLive",3);


	status = XAPP_GetDestination ( &dest ) ;
	
	status = XMW_LOCATOR_GetType ( &rb_locator, &locator_type ) ;

#if defined (XTVSER_CONFIG_PROJECT_MOR)
	XTwoBytesToUshort( &channel,rb_locator.type.event.service_id );
	XTwoBytesToUshort( &network_id,rb_locator.type.event.original_network_id );	
	XTwoBytesToUshort( &transport_id_local,rb_locator.type.event.transport_stream_id );	
	service_ref.transport_id=(unsigned char)transport_id_local;
	service_ref.network_id=network_id;
	service_ref.service_id=channel;
	service_ref.channel_key=0;
#endif

	if ( locator_type == XLOCATOR_TYPE_NULL )
	{
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_OK ;
	}


	status = XAPP_LIVE_GetTuner ( &tuner_num ) ;

	/* no live tuner, return */
	if (tuner_num <= 0 && rb_play_connection == XCONNECTION_INVALID)
	{
		XAPP_UpdatePrintFlag(is_main);
		return XSTATUS_ERROR ;
	}

	#if defined (XTVSER_CONFIG_PROJECT_MOR)
			/*We need to get pseudo channel key on MOR, not service */
 		status = GetPseudoChannelByXlocator(&channel, rb_locator);
	#else
		status = GetChannelByXlocator (&channel, rb_locator);
	#endif

	//AG@NDS: when RB OFF then we should stop RB, when RB ON we just need to stop play RB
	status = XAPP_SETUP_GetReviewBufferDuration (&rb_duration);
	if (rb_duration == 0){
		status = XAPP_RB_Stop ();
	}else{
	status = XAPP_RB_StopPlay () ;
	}

	status = XAPP_RCM_TunerImmediateForViewing (channel,&conflict_exists );

	if(conflict_exists)
	{
		status = XAPP_RCM_GetTuneOptions ( &tune_options );
		
#if defined (XTVSER_CONFIG_PROJECT_MOR)
			/*We need to get pseudo channel key on MOR, not service */
 			status = GetPseudoChannelByXlocator(&channel, tune_options.tune_options_list[0]);
#else	
			status = GetChannelByXlocator (&channel, tune_options.tune_options_list[0]);
#endif
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
		if(rb_duration == 0 && RB_Active_But_Not_Cleaned)
		xapp_rb_handle == XPVR_RB_HANDLE_ILLEGAL;//.Earlier XPVR_RB_StopReviewBuffer would make the RB handle illegal.But now it is set only by XPVR_RB_CleanupReviewBufferwhich is called in xapp_liveviewing.So I am setting it here only.so that xapp_live_viewing doesn't call RB_STOP in which case it will crash.Any side effect?
#endif		
		status = XAPP_LIVE_Viewing(channel);

	}
	else{
// New func for live viewing without RB stop , for easier logic	
#if defined(FOXTEL_IQ2_4SR)
	status = XAPP_LIVE_Viewing_No_RB_Stop(channel);
#else
	status = XAPP_LIVE_Start ( channel, XAPP_LIVE_TYPE_VIEWING ) ; 
#endif
	//Snigdhad:Support for new API.We need to clean RB if Rb is 0 .
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	
       if (rb_duration == 0 )
	  	status=CleanReviewBuffer();//Snigdhad:Added support for new 37 API
#endif
   	}

	 XAPP_UpdatePrintFlag(is_main);
   	
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_RB_LivePause ( void ) 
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
    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_RB_LivePause (&is_main);

	XAPP_PrintMILtoSTB("RB_LivePause",3);


	status = XAPP_RB_SetSpeed (0) ;

	XAPP_UpdatePrintFlag(is_main);

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_RB_SaveItem ( _in_ XPROGHANDLE prog_handle )  
/*!<
  \Description: 
  \Parameters:
      \- prog_handle	            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status = XSTATUS_OK; 

	XBOOL  is_main;

	XAPP_SCRIPTGEN_XAPP_RB_SaveItem (&is_main, prog_handle);
	
	XAPP_PrintMILtoSTB("RB_SaveItem",3);

	
	status |= XAPP_CTLG_StartProcess ( prog_handle ) ;
		
	status |= XAPP_CTLG_AddItemFromRB ( prog_handle ) ;


	/* set properties of the added item */
	status |= XAPP_CTLG_SetPropBool ( prog_handle, E_XCATALOG_PROP_SAVE_FROM_RB, XTRUE) ;

	status |= XAPP_CTLG_FinishProcess ( prog_handle ,XTRUE ) ; 
		
//	status = XAPP_CTLG_SetPropNumber ( prog_handle, E_XCATALOG_PROP_START_TIME, rb_event_info.startTime.time ) ; 
	
//	status = XAPP_CTLG_SetPropNumber ( prog_handle, E_XCATALOG_PROP_DURATION, rb_event_info.duration * 1000 /*milli*/ ) ;

//	status = XAPP_CTLG_SetPropString ( prog_handle, E_XCATALOG_PROP_EVENT_NAME,(XUCHAR*)rb_event_info.eventName ) ;

    XAPP_SCRIPTGEN_SetHandle(SFRB_HANDLE, prog_handle);

	XAPP_UpdatePrintFlag(is_main);

       return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RB_GetReviewBufferInfo ( _out_ XPVR_RB_INFO * info ) 
/*!<
  \Description: 
  \Parameters:
      \- info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XBOOL is_main;
	XCONNECTION dummy_xcon;
	XLOCATOR xdec;
	int dest;

	XAPP_SCRIPTGEN_XAPP_RB_GetReviewBufferInfo (&is_main);
	//TODO: IF@NDS add a safety to XTV_4_2 too
	if ( xapp_rb_handle == XPVR_RB_HANDLE_ILLEGAL )
	{
		XAPP_Debug (XSTATUS_ERROR, "XAPP_RB_GetReviewBufferInfo: xapp_rb_handle [XPVR_RB_HANDLE_ILLEGAL]");
		XAPP_StopScriptWithError ("XAPP_RB_GetReviewBufferInfo: xapp_rb_handle [XPVR_RB_HANDLE_ILLEGAL]");
		return XSTATUS_ERROR ;
	}
#ifdef XTVSER_CONFIG_XTV_4_2
	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;

	status |= XPVR_GetReviewBufferInfo( &xdec , &info->current_prog_id, &dummy_xcon);
	XAPP_Debug ( status, "XPVR_GetReviewBufferInfo: rb handle [%d], returned status [%d]", xapp_rb_handle,  status) ;

	status |= XCATALOG_GetNumItems( xapp_rb_cat_handle, &(int)info->num_items);
	XAPP_Debug ( status, "XCATALOG_GetNumItems: xapp_rb handle [%d], returned status [%d]", xapp_rb_handle,  status) ;

#else
	status = XPVR_RB_GetReviewBufferInfo ( xapp_rb_handle, info ) ;
	XAPP_Debug ( status, "XPVR_RB_GetReviewBufferInfo: rb handle [%d], returned status [%d]", xapp_rb_handle,  status) ;
#endif
       XAPP_UpdatePrintFlag(is_main);
	   
	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_RB_CATALOG_Open ( _in_ XUCHAR * cat_name)
/*!<
  \Description: 
  \Parameters:
      \- cat_name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status = XSTATUS_OK;
	XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_RB_CATALOG_Open (&is_main, cat_name);
	   
	status |= XCATALOG_Open ( &xapp_rb_cat_handle, cat_name ) ;
	XAPP_Debug ( status, "XCATALOG_Open: cat handle [0x%x], cat_name [%s], returned status [%d]", xapp_rb_cat_handle, cat_name,   status ) ; 
	
	status |= XCATALOG_FilterSortType ( xapp_rb_cat_handle, E_XFILTER_REVIEW_BUFFER, E_XSORT_TIME ) ;
	XAPP_Debug ( status, "XCATALOG_FilterSortType: cat handle [0x%x], E_XFILTER_REVIEW_BUFFER, E_XSORT_TIME, returned status [%d] ", xapp_rb_cat_handle,  status ) ; 
	
	status |= XCATALOG_Lock ( xapp_rb_cat_handle ) ;				
	XAPP_Debug ( status, "XCATALOG_Lock : cat handle [0x%x], returned status [%d]", xapp_rb_cat_handle,  status) ; 

	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_RB_GetAllItems ( _out_ XPROGHANDLE * handles  , 
						      _out_ XUCHAR		* names [XAPP_MAX_NAME]) 
/*!<
  \Description: NOT IMPLEMENTED!!!
  \Parameters:
      \- handles
	  \- names
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	return XSTATUS_OK ;
}



/*===========================================================================*/
XSTATUS XAPP_RB_GetItem ( _in_ int index, 
						  _out_ XPROGHANDLE * prog_handle , 
						  _out_ XUCHAR		* name ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS			status ;

	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_RB_GetItem(&is_main, index, prog_handle, name);
	
	status = XCATALOG_GetItem ( xapp_rb_cat_handle, prog_handle, index ) ;
	XAPP_Debug ( status, "XCATALOG_GetItem : cat handle [0x%x], prog [%d], index [%d], returned status [%d]", xapp_rb_cat_handle, *prog_handle, index,   status ) ; 

	status = XCATALOG_GetPropString (	xapp_rb_cat_handle , 
										*prog_handle ,
										E_XCATALOG_PROP_EVENT_NAME , 
										name ) ;

	
/*JU@NDS fix for issue when XCATALOG_GetPropString returns error and the "garbage" event name.
Such name can't be printed in xml  */
	

	if (status != XSTATUS_OK){
		strcpy_s(name, XAPP_MAX_NAME, "unknown");
	}

	XAPP_Debug ( status, "XCATALOG_GetPropString : cat handle [0x%x], prog [%d], prop [E_XCATALOG_PROP_EVENT_NAME ], name [%s], returned status [%d]", xapp_rb_cat_handle, *prog_handle, name, status ) ; 

	XAPP_SCRIPTGEN_SetHandle(RB_HANDLE, * prog_handle);
	XAPP_UpdatePrintFlag(is_main);
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_RB_CATALOG_Close ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status ;

	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_RB_CATALOG_Close (&is_main);
	
	status = XCATALOG_Unlock ( xapp_rb_cat_handle ) ;
	XAPP_Debug ( status, "XCATALOG_Unlock : cat handle [0x%x], returned status [%d] ", xapp_rb_cat_handle , status) ; 

	status = XCATALOG_Close ( xapp_rb_cat_handle ) ; 
	XAPP_Debug ( status, "XCATALOG_Close : cat handle [0x%x] , returned status [%d]", xapp_rb_cat_handle,  status ) ; 

	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_RB_IsActive ( _out_ XBOOL * is_rb_on ) 
/*!<
  \Description: 
  \Parameters:
      \- is_rb_on 	             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_RB_IsActive (&is_main,is_rb_on);

	if ( xapp_rb_handle != XPVR_RB_HANDLE_ILLEGAL )
		*is_rb_on = XTRUE ; 

	else
		*is_rb_on = XFALSE ; 

	XAPP_UpdatePrintFlag(is_main);
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_RB_GetCurrentPlayingEvent ( _out_ XUSHORT * event_id ) 
/*!<
  \Description: 
  \Parameters:
      \- event_id 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_RB_GetHandle ( _out_ XPVR_RB_HANDLE * rb_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- event_id 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*rb_handle = xapp_rb_handle ;

	return X_OK;
}
/*===========================================================================*/
XSTATUS XAPP_RB_GetReviewBufferLocatorType (_out_ XUCHAR *  locator_type ) 
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;
	status = XMW_LOCATOR_GetType ( &rb_locator, locator_type ) ;
	return status;	
}

/*===========================================================================*/
XSTATUS XAPP_RB_PauseSpeedLed ( void  ) 
/*!<
  \Description: pause spinning led when reached the begin/end of RB
  \Parameters:         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status;
	XLONG speed;
	int dest ; 

	status = X_OK;
	speed = 0;


	status = XAPP_GetDestination ( &dest ) ;

	if ( rb_play_connection == XCONNECTION_INVALID )
		return XSTATUS_ERROR ; 
	
	status = XPVR_SetSpeed ( rb_play_connection, speed);	

	return status ;
}
/*===========================================================================*/
XSTATUS XAPP_RB_IsPlayBackActive ( _out_ XBOOL * is_rb_pb_on ) 
/*!<
  \Description: 
  \Parameters:
      \- is_rb_on 	             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	if ( rb_play_connection != XCONNECTION_INVALID )
		*is_rb_pb_on = XTRUE ; 

	else
		*is_rb_pb_on = XFALSE ; 
	
	return X_OK;
}
/*===========================================================================*/
XSTATUS XAPP_RB_StopReviewBuffer ( void ) 
/*!<
  \Description: 
  \Parameters:
           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status = XSTATUS_OK;
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;

	XAPP_SCRIPTGEN_XAPP_RB_StopReviewBuffer (&is_main);

	XAPP_PrintMILtoSTB("RB_StopReviewBuffer",3);


	if( xapp_rb_handle == XPVR_RB_HANDLE_ILLEGAL )
	{
		XAPP_Debug ( status, "XPVR_RB_StopReviewBuffer: rb already stopped!") ; 
		return status ;
	}
	/* stop the RB */
#ifdef XTVSER_CONFIG_XTV_4_2
	status = XPVR_StopReviewBuffer ( &rb_locator ) ;
	XAPP_Debug ( status, "XPVR_RB_StopReviewBuffer: rb handle [%d], returned status [%d]", xapp_rb_handle ,  status) ; 
#else
	status = XPVR_RB_StopReviewBuffer ( xapp_rb_handle ) ;
	XAPP_Debug ( status, "XPVR_RB_StopReviewBuffer: rb handle [%d], returned status [%d]", xapp_rb_handle ,  status) ; 
#endif
//JU@NDS 14/10/08 add wait to notification
	timeout = 10000;
    time_depth = 4;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	xapp_rb_handle = XPVR_RB_HANDLE_ILLEGAL;

	XAPP_UpdatePrintFlag(is_main);

	return status;
}
/*****************************************************************************\
  \Private Functions implementation
\*****************************************************************************/


/*===========================================================================*/
void SetNullRbEventInfo ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None 
  \Returns:
      None
\*===========================================================================*/
{
	rb_event_info.duration = -1 ;
	rb_event_info.eventId = -1 ;

	rb_event_info.startTime.time = -1 ;
	rb_event_info.startTime.milli = -1 ;
	
	sprintf_s(rb_event_info.eventName ,sizeof (rb_event_info.eventName), "");
	sprintf_s(rb_event_info.startTimeStr , sizeof (rb_event_info.startTimeStr), "");	
}


/*===========================================================================*/
void FindLiveChannel ( XUSHORT * channel ) 
/*!<
  \Description: 
  \Parameters:
      \- channel 
  \Returns:
      None
\*===========================================================================*/
{
	XSTATUS			status ;
	XULONG			tuner_num ;
	XCONNID			xcon_id ;
	XCONNECTION		active_xconn ;
    XCONNECTION		pending_xconn ; 
	XPVR_XCON_INFO	xcon_info ;
	XCATHANDLE		cat_handle ;
	XPROGHANDLE		prog_handle ;
	XDATA			data ; 
	XUCHAR			data_buffer [sizeof(XLOCATOR_EVENT)] ; 

	data.length = sizeof(XLOCATOR_EVENT);
	data.data = data_buffer;

	status = XAPP_GetCatalog ( &cat_handle ) ;

	status = XAPP_LIVE_GetTuner ( &tuner_num ) ;

	/* no live tuner, means there is also no RB */
	if ( status != X_OK )		
	{
		* channel = -1 ;
		return ;
	}

	switch ( tuner_num )
	{	
	case 1:
		xcon_id = E_XCONNID_T1_RECORD ;
		
		break;

	case 2:
		xcon_id = E_XCONNID_T2_RECORD ;
		break;

	case 3:
		xcon_id = E_XCONNID_T3_RECORD ;
		break;

	case 4:
		xcon_id = E_XCONNID_T4_RECORD ;
		break;

	default:
		* channel = -1 ;
		return ;
	}

	status = XPVR_GetXconnConnId ( xcon_id, &active_xconn, &pending_xconn) ;
	XAPP_Debug ( status, "XPVR_GetXconnConnId, returned status [%d]" , status) ; 
 
	status = XPVR_GetXconnInfo ( active_xconn ,&xcon_info ) ;
	XAPP_Debug ( status, "XPVR_GetXconnInfo, returned status [%d]",  status) ; 

	status = XAPP_CTLG_FindById ( xcon_info.prog_id, &prog_handle ) ;
	
	status = XAPP_CTLG_GetPropData ( prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &data) ;
	
	memcpy (channel, &data.data[4], 2) ;   
}


//Snigdhad:Support for new 37 API.
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER

XSTATUS Set_RB_Handle(void)
{
	//XAPP_Debug ( XSTATUS_OK, "Snigdha:E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE has come",XSTATUS_OK) ;
	Get_pctime_strformat();
	xapp_rb_handle = XPVR_RB_HANDLE_ILLEGAL ;
	RB_Active_But_Not_Cleaned=XFALSE;	
	We_Need_To_Clean=XFALSE;
	XAPP_Debug ( XSTATUS_OK, "E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE notification has come :RB can start now",XSTATUS_OK) ;
}

XSTATUS XAPP_RB_Clean()
{
XSTATUS status;
We_Need_To_Clean=XTRUE;
status =XPVR_RB_CleanupReviewBuffer(xapp_rb_handle);
XAPP_Debug ( status, "XPVR_RB_CleanupReviewBuffer: rb handle [%d], returned status [%d]", xapp_rb_handle ,  status) ;
return status;
}


XSTATUS CleanReviewBuffer(void)
{

XSTATUS status=XSTATUS_OK;
if(RB_Active_But_Not_Cleaned)//This flag is set TRUE only when we get start rb notification,...This will take care of RB off and LP
	{
		status =  XAPP_RB_Clean() ;
		if (status == XSTATUS_INVALID_HANDLE)    // If ongoing SFRB (Not suppoted by phase 1)
			{
			RB_Active_But_Not_Cleaned=XFALSE;	//SnigdhaD:We need to set the flags false here as ongoing SFRB and we wont get cleanup notification.
			We_Need_To_Clean=XFALSE;
			xapp_rb_handle = XPVR_RB_HANDLE_ILLEGAL ;
			XAPP_Debug ( XSTATUS_ERROR, "Most Probably ongoing SFRB .....Not supported by Phase 1" ,status) ;
			status=XSTATUS_OK;
			}
	}
else				
			XAPP_Debug ( status, "XPVR_RB_CleanupReviewBuffern not called because RB is not active at this point" ,status) ;
return status;
}

#endif





