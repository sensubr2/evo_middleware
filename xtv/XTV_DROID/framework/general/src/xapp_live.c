/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   

 
  ===========================================================================
   File name: xapp_live.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include<stdio.h>
#include "xapp.h"
#include "tvcorewrapper.h"
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

	XLONG xapp_last_channel_key = XAPP_ILLEGAL_CHANNEL;				    		 
	XPVR_LIVE_CONFIG xapp_last_live_config ;
	XBOOL Standby = XFALSE;

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/
XSTATUS StartLive ( _in_ XUSHORT channel_key,
				    _in_ XPVR_LIVE_CONFIG config ) ;

/*****************************************************************************/
/* General definitions section */



/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/*===========================================================================*/
/* Live functions section */

/*===========================================================================*/


XSTATUS XAPP_LIVE_Init ( void ) 
/*!<
  \Description: Inits the XAPP_LIVE module
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return XSTATUS_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_StandBy ( void )  
/*!<
  \Description: Stop Live, RB and PB without any tuning
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;
	XPVR_LIVE_CONFIG	live_config;
	XUSHORT				channel ;
	XBOOL is_main;
	XBOOL is_rb_pb_on;



	
	//status = MWARE_GetEpgService ( &channel ) ;

	//live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE ;
	//live_config.priority = E_XPRIORITY_IDLE ;  /* 3 */
	//live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE | F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ;
	//live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

	status = XAPP_RB_IsPlayBackActive (&is_rb_pb_on);
	if (!is_rb_pb_on)
	{
	status = XAPP_LIVE_Stop () ;   		// + stop RB
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
	#endif
	status = XAPP_PLAY_Stop () ; 
	}
	else
	{
		status = XAPP_RB_Stop () ;

		#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  		status=CleanReviewBuffer();
		#endif
		status = XAPP_PVR_StopLiveOnDestination ();
	}

	//TODO: IF@NDS who took this code off and why ? 
	//status = StartLive ( channel, live_config ) ;

	

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_Viewing ( _in_ XUSHORT channel_key )
/*!<
  \Description: Start live, no checking conflicts
  \Parameters:
      \- channel_key     The handle for the catalog.      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS				status ;
	XPVR_LIVE_CONFIG	live_config ;
	XBOOL is_main;
	XBOOL is_on;
	
  

	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;
	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN ;
	live_config.specific_physical_tuner = 0 ;
	live_config.priority = E_XPRIORITY_MID ;  /* 5 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;

         //JU@NDS for MOR: in EPG Eng 
	//live_config.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;
	/* XAPP MOR: 
	config_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;
	In case of a suspension of the live viewing connection, XTV Services will not stop the live connection. 
	Instead, it will send a #E_XPVR_NOTIFY_WARN_LIVE notification and wait for 
	retries to succeed. If this strategy is not set, XTV Services will stop the 
	live viewing connection on any connection failure and will send 
	#E_XPVR_NOTIFY_STOP_LIVE notification*/



	status = XAPP_PLAY_IsActive (&is_on) ;
	
	if (is_on){
        	status = XAPP_PLAY_Stop () ; 
	
	        // AG@NDS: Add wait notification in XAPP_PLAY_Stop
//	        SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_PLAY, &notify_payload ) ;
//	        status = XAPP_AUTO_WaitNotify (&notify_payload,10000,4);
    }
	//Snigdhad:I Think we dont need to stop live+RB  while exiting standby.

	if(!Standby)
	{
	status = XAPP_LIVE_Stop () ;   	//+ stop RB	
	}

	status = StartLive ( channel_key, live_config ) ;

	if(!Standby)
	{
	printf("cleanrb file\n");
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
	#endif
	}

	return status;	 
}


#if 0
/*===========================================================================*/
XSTATUS XAPP_LIVE_EPG ( void ) 
/*!<
  \Description: Start live on EPG service
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS			status;
	XUSHORT			channel;
	XPVR_LIVE_CONFIG live_config;
	XBOOL is_main;
	
	status = MWARE_GetEpgService( &channel ) ;
// TODO: add milestone	
	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE;
	live_config.priority = E_XPRIORITY_LOW; /* 4 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE| F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH;
	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;


	// Changes for 4SR support (TODO:CQ numeber)
#if defined(FOXTEL_IQ2_4SR)
	status = XAPP_LIVE_Stop_No_RB_Stop () ;
#else
	status = XAPP_LIVE_Stop () ;  // + stop RB 

#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
#endif
#endif	
	status = XAPP_PLAY_Stop () ; 


	status = StartLive ( channel, live_config ) ;
		
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_Iapp ( _in_ XUSHORT channel_key )
/*!<
  \Description: 
  \Parameters:
      \- channel_key                
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ;
	XPVR_LIVE_CONFIG	live_config ;
	
	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE ;
	live_config.priority = E_XPRIORITY_MID; /* 5 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_EXCLUSIVE | F_XPVR_LIVE_STRATEGY_MONITOR ;
	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;

	//JU@NDS
	status = XAPP_LIVE_Stop () ;   	 //+ stop RB	

#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad: support for new 37 API
  	status=CleanReviewBuffer();
#endif
	status = XAPP_PLAY_Stop () ; 

	status = StartLive ( channel_key, live_config ) ;


	/* TODO:: call o_station_control with the right parameters */
	/* This is part of the code from the EPG:	

	TUNE_OpenTrack (unsigned char O_track_type, unsigned long track_id) {
    station_control_start_connection_stream[2] = O_track_type ;

	if ( track_id != 0) {
    	for ( i=0; i<4; ++i){
        	station_control_start_connection_stream[3+i]=(unsigned char)((track_id >> 8*(3-i)) & (0x000000FF));
    	}
	}
    
	O_station_control ( station_control_start_connection_stream ) ;

	*/
	
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_StandBy ( void )  
/*!<
  \Description: Stop Live, RB and PB without any tuning
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;
	XPVR_LIVE_CONFIG	live_config;
	XUSHORT				channel ;
	XBOOL is_main;
	XBOOL is_rb_pb_on;



	XAPP_PrintMILtoSTB("LIVE_Standby",3);

	//status = MWARE_GetEpgService ( &channel ) ;

	//live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE ;
	//live_config.priority = E_XPRIORITY_IDLE ;  /* 3 */
	//live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE | F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ;
	//live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

	status = XAPP_RB_IsPlayBackActive (&is_rb_pb_on);
	if (!is_rb_pb_on)
	{
	status = XAPP_LIVE_Stop () ;   		// + stop RB
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
	#endif
	status = XAPP_PLAY_Stop () ; 
	}
	else
	{
		status = XAPP_RB_Stop () ;

		#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  		status=CleanReviewBuffer();
		#endif
		status = XAPP_PVR_StopLiveOnDestination ();
	}

	//TODO: IF@NDS who took this code off and why ? 
	//status = StartLive ( channel, live_config ) ;

	

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_OnPlayback( void ) 
/*!<
//JU@NDS Not is used in the code

  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;
	XPVR_LIVE_CONFIG	live_config;
	XUSHORT				channel ;

	status = MWARE_GetEpgService( &channel ) ;

	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_BACKGROUND ;
	live_config.priority = E_XPRIORITY_LOW ;  /* 4 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE | F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ;
	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

	//JU@NDS
	status = XAPP_LIVE_Stop () ;   // + stop RB
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
#endif
	status = XAPP_PLAY_Stop () ; 

	status = StartLive ( channel, live_config ) ;

	return status ;
}
#if 0
/*===========================================================================*/
XSTATUS XAPP_LIVE_HiddenScreen ( void ) 
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;
	XPVR_LIVE_CONFIG	live_config;
	XUSHORT				channel ;

	status = MWARE_GetEpgService( &channel ) ;

	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE ;
	live_config.priority = E_XPRIORITY_MID ;  /* 5 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_FORCE_TUNE | F_XPVR_LIVE_STRATEGY_MONITOR ;
	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

	//JU@NDS
	status = XAPP_LIVE_Stop () ;   // + stop RB		
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
#endif
	status = XAPP_PLAY_Stop () ; 

	status = StartLive ( channel, live_config ) ;

	return status ;
}


/* OR, instead of the above live APIs, have this single API: */

#endif
#endif
/*===========================================================================*/
XSTATUS XAPP_LIVE_Start ( _in_ XUSHORT   channel_key, 
					      _in_ XAPP_LIVE_TYPE type ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- type	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XPVR_LIVE_CONFIG	live_config ;
	
	status = XSTATUS_OK ;

	switch ( type )
	{
	case XAPP_LIVE_TYPE_VIEWING :

		live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;
		live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN ;
		live_config.specific_physical_tuner = 0 ;
		live_config.priority = E_XPRIORITY_MID ;  /* 5 */
		live_config.strategy = F_XPVR_LIVE_STRATEGY_MONITOR ;

		break ;

	case XAPP_LIVE_TYPE_EPG :

		live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE;
		live_config.priority = E_XPRIORITY_LOW; /* 4 */
		live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE| F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH;
		live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;

		break ;

	case XAPP_LIVE_TYPE_IAPP :

		live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE ;
		live_config.priority = E_XPRIORITY_MID; /* 5 */
		live_config.strategy = F_XPVR_LIVE_STRATEGY_EXCLUSIVE | F_XPVR_LIVE_STRATEGY_MONITOR ;
		live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;

		break ;

	case XAPP_LIVE_TYPE_STANDBY :
		
		live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_NO_RETUNE ;
//JU@NDS from XTV6 1.0.7 doesn't include define of E_XPRIORITY_IDLE
/*Any way we need to implement this function correctly 
  I changed this priority to E_XPRIORITY_LIVE meanwile */
//	live_config.priority = E_XPRIORITY_IDLE ;  /* 3 */
		live_config.priority =  E_XPRIORITY_LIVE;
		live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE ;
		live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

		break ;

	case XAPP_LIVE_TYPE_PLAYBACK :

		live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_BACKGROUND ;
		live_config.priority = E_XPRIORITY_LOW ;  /* 4 */
		live_config.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE | F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ;
		live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

		break ;

	case XAPP_LIVE_TYPE_HIDDEN :

		live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE ;
		live_config.priority = E_XPRIORITY_MID ;  /* 5 */
		live_config.strategy = F_XPVR_LIVE_STRATEGY_FORCE_TUNE ;
		live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;

		break ;

	default:
    //    XAPP_Debug ( XSTATUS_ERROR, "XAPP_LIVE_Start: type = %d doesn't exist as CASE", type) ;
		return XSTATUS_ERROR ;
	}

	status = StartLive ( channel_key, live_config ) ;

	return status ;
}



/*===========================================================================*/
XSTATUS XAPP_LIVE_Stop ( void ) 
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
	XCONNECTION live_connection ; 	
	XNOTIFY_PAYLOAD		notify_payload ;	
	XLOCATOR	xdec;
	XBOOL is_main;
	XBOOL is_on;
        int timeout;
        int time_depth;

   XAPP_Debug(0,"Inside file Xapp_live function XAPP_LIVE_STOP");



	//XAPP_PrintMILtoSTB("Live_Stop",3);

	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeContext(dest, &xdec); 

	//Handle cases where notification for stop RB didn't arrive before start PB or live.
	//AG@NDS: enable to stop the RB play even if RB handle is illegal
	//status = XAPP_RB_IsActive ( &is_on ) ;
	//if (is_on) 
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
	if(XAPP_GetXinitState()!=XAPP_SYSTEM_STATE_LIVE)
#endif
	        status = XAPP_RB_Stop();

	status = XPVR_GetLiveXconnection ( &xdec, &live_connection ) ; 
	
	if (live_connection == XCONNECTION_INVALID)
	{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_LIVE_Stop: live_connection [XCONNECTION_INVALID]" ) ;
		//XAPP_StopScriptWithError ("XAPP_LIVE_Stop: live_connection [XCONNECTION_INVALID]");//stop script generation, if exist
		
		return XSTATUS_ERROR ; 
	}	
		
	/* close the current viewing live session */
	XAPP_Debug ( status, "XAPP_LIVE_Stop calls XPVR_StopLiveViewing");
	status = XPVR_StopLiveViewing ( live_connection ) ;
	XAPP_Debug ( status, "XPVR_StopLiveViewing: connection [%d] , returned status [%d]", live_connection , status) ;

        timeout = 100000;
        time_depth = 6;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_LIVE,0, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
 
  XAPP_Debug(0,"Returning from XAPP_LIVE_STOP");
	

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_GetTuner ( _out_ XULONG * tuner_num ) 
/*!<
  \Description: This is usefull for result testing 
				- to see where the current live is
  \Parameters:
      \- tuner_num 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS   status ;	
	XLOCATOR  xdec ;
	int       dest ;
	
	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeContext ( dest, &xdec ) ;

	status = XPVR_GetLiveTuner ( &xdec, tuner_num ) ;
//	XAPP_Debug ( status, "XAPP_LIVE_GetTuner: calls XPVR_GetLiveTuner: dest [%d], tuner [%d], returned status [%d]", dest, *tuner_num, status ) ;

	return status;
}


/*===========================================================================*/
XSTATUS XAPP_LIVE_GetChannel ( _out_ XUSHORT * channel_key ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;

	status = MWARE_GetLiveService (  channel_key ) ;
	XAPP_Debug ( status, "MWARE_GetLiveService : channel_key [%d] , returned status [%d]", * channel_key , status) ;
	
	//JU@NDS we need to return status XSTATUS_ERROR if there in not live viewing
	//if ( status != XSTATUS_OK ) /* there is no current live channel */
	//status = XSTATUS_OK ;

	return status;
}
#if 0
/*===========================================================================*/
XSTATUS XAPP_LIVE_GetLastChannelkey( _out_ XUSHORT *last_channel_key)
/*!<
  \Description: 
  \Parameters:
      \- last_channel_key             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*last_channel_key = xapp_last_channel_key;
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS XAPP_LIVE_GetLastLiveConfig( _out_ XPVR_LIVE_CONFIG *last_live_config ) 
/*!<
  \Description: 
  \Parameters:
      \- last_live_config             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	*last_live_config = xapp_last_live_config;
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_SetLastChannelkey( _in_ XLONG last_channel_key)
/*!<
  \Description: 
  \Parameters:
      \- last_channel_key             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	xapp_last_channel_key = last_channel_key;
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_SetLastLiveConfig( _in_ XPVR_LIVE_CONFIG *last_live_config )
/*!<
  \Description: 
  \Parameters:
      \- last_live_config             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	if(last_live_config == NULL)
	{
		xapp_last_live_config.action = 0;
		xapp_last_live_config.priority = 0;
		xapp_last_live_config.specific_physical_tuner = 0;
		xapp_last_live_config.strategy = 0;
		xapp_last_live_config.version = 0;
	}
	else
	{
		xapp_last_live_config = *last_live_config;
	}

	return XSTATUS_OK;
}

/*===========================================================================*/

/*****************************************************************************\
  \Private Functions Implementations
\*****************************************************************************/

#endif
/*===========================================================================*/
XSTATUS StartLive ( _in_ XUSHORT channel_key,				    		 
				    _in_ XPVR_LIVE_CONFIG live_config ) 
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
	int					dest =0;
	XCONNECTION			live_connection ;
	XUSHORT				channel;
	XNOTIFY_PAYLOAD		notify_payload ;
    int					timeout;
    int					time_depth;
	MWARE_SERVICE_REF	serviceRef;

#if XTVSER_CONFIG_XTV_4_2
	XPROGRAM_ID			ProgID;
#endif

	//status = XAPP_GetDestination ( &dest ) ;
	
	//status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;
	status=XMW_LOCATOR_MakeContext(dest,&xdec);
	
	/* No channel key, make null locator */
	if ( channel_key == XAPP_ILLEGAL_CHANNEL )
	{
		status = XMW_LOCATOR_MakeNull ( &xloc ) ;
	}

	else{

		status = MWARE_GetCurrentTime ( &current_time ) ;
		//XAPP_Debug ( status, "MWARE_GetCurrentTime: current_time [%d], returned status [%d]", current_time.time , status) ;

		xtime.milli = current_time.milli ;
		xtime.time  = current_time.time ;

		status = MWARE_GetServiceRef ((XULONG)channel_key, &serviceRef);
		status = MW_EVENT_REF_WRAPPER ( serviceRef, xtime, 0, &event_ref ) ;  

		status = XMW_LOCATOR_MakeEvent ( XTRUE, event_ref,&xloc ) ;
	}
#ifdef XTVSER_CONFIG_XTV_4_2
	status  = XPVR_ConfigLiveViewing (&xloc,
		                              &xdec,
									  live_config.action, 
									  live_config.strategy, 
									  live_config.priority,
                                      &live_connection,
                                      &ProgID);
	//XAPP_Debug ( status, "XPVR_ConfigLiveViewing: channel_key [%d], connection [%d], returned status [%d]",  channel_key, live_connection, status ) ;
#else
	status = XPVR_StartLive ( &xloc, &xdec, &live_config, &live_connection ) ;
	//XAPP_Debug ( status, "XPVR_StartLive: channel_key [%d], connection [%d], returned status [%d]",  channel_key, live_connection, status ) ;
	  printf("XPVR_StartLive: channel_key [%d], connection [%d], returned status [%d]",  channel_key, live_connection, status ) ;
#endif
        timeout = 10000;
        time_depth = 2;
//	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_LIVE , 0, &notify_payload ) ;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_LIVE , 0, &notify_payload ) ;
	notify_stat=DroidWait_Xclient_Notification(&notify_payload,timeout,time_depth);
  

	if ( status != XSTATUS_OK && status != XSTATUS_OK_TUNER_CHANGED && status != XSTATUS_OK_NO_RETUNE && status != XSTATUS_TUNER_CONFLICT )
		status = XSTATUS_ERROR ;
	else
		{
		status = XSTATUS_OK ;
		status=notify_stat;
		}
	if(status == XSTATUS_OK )
	{
		status = MWARE_GetEpgService( &channel ) ;

		if(	channel != channel_key )
		{
			//XAPP_LIVE_SetLastChannelkey( channel_key);
			//XAPP_LIVE_SetLastLiveConfig( &live_config );
		}
	}

	return status ;
}

/*==========================================================================*/
XSTATUS XAPP_LIVE_Stop_No_RB_Stop ( void ) 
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
	XNOTIFY_PAYLOAD		notify_payload ;
	
	XBOOL is_main;
	XBOOL is_on;
        int timeout;
        int time_depth;

 // TODO: add milestone

	/* stop RB playback */
	status = XAPP_RB_StopPlay ();
	/* close the current viewing live session */
	status = XAPP_PVR_StopLiveOnDestination();
	
        timeout = 10000;
        time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_DESTROYED_LIVE,0, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
 
	

	return status;
}

/*===========================================================================*/
XSTATUS XAPP_LIVE_Viewing_No_RB_Stop ( _in_ XUSHORT channel_key )
/*!<
  \Description: Start live, no checking conflicts
  \Parameters:
      \- channel_key     The handle for the catalog.      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XSTATUS				status ;
	XPVR_LIVE_CONFIG	live_config ;
//	XNOTIFY_PAYLOAD		notify_payload ;
	XBOOL is_main;
	XBOOL is_on;
// TODO: add milestone	

	live_config.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1 ;
	live_config.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN ;
	live_config.specific_physical_tuner = 0 ;
	live_config.priority = E_XPRIORITY_MID ;  /* 5 */
	live_config.strategy = F_XPVR_LIVE_STRATEGY_MONITOR ;


	
	status = XAPP_PLAY_IsActive (&is_on) ;
	
	if (is_on){
        	status = XAPP_PLAY_Stop () ; 
	
	        // AG@NDS: Add wait notification in XAPP_PLAY_Stop
//	        SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_PLAY, &notify_payload ) ;
//	        status = XAPP_AUTO_WaitNotify (&notify_payload,10000,4);
    }

	status = XAPP_LIVE_Stop_No_RB_Stop () ;   	//+ stop RB	

	status = StartLive ( channel_key, live_config ) ;

	

	return status;	 
}

