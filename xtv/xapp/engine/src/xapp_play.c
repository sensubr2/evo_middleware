/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: xapp_play.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


#include "xapp.h"
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XCONNECTION xapp_play_connection = XCONNECTION_INVALID ;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*===========================================================================*/
/* Playback functions section */


/*===========================================================================*/
XSTATUS XAPP_PLAY_Init ( void ) 
/*!<
  \Description: Inits the XAPP_PLAY module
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
XSTATUS XAPP_PLAY_Start ( _in_ XPROGRAM_ID      prog_id,
                          _in_ XLONG            speed,
                          _in_ XPOSITION_OFFSET origin,
                          _in_ XLONG            position_in_ms )  
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- speed
	  \- origin
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status ; 
	XSTATUS				notify_stat;
	XLOCATOR			x_dec ;	
	XSTOP_MODE			stop_mode ;
	XPVR_PLAY_CONFIG	config_params ;
	int					dest ; 
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;
   
		
	XAPP_SCRIPTGEN_XAPP_PLAY_Start (&is_main, prog_id, speed, origin ,position_in_ms ) ;


	XAPP_PrintMILtoSTB("PLAY_Start",3);

	stop_mode = XSTOP_MODE_DEFAULT ;

	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeDecoder ( dest, &x_dec ) ;
       XAPP_Debug ( status, "XMW_LOCATOR_MakeDecoder: destination [%d], returned status [%d]", dest , status) ;

	//JU@NDS
	status = XAPP_LIVE_Stop () ;  //+ stop RB
        //Snigdhad:Support new 37 API
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
  	status=CleanReviewBuffer();
	if(RB_Active_But_Not_Cleaned)//SnigdhaD:We wait for notification only if RB was active.As integrator suggested we need to wait wait for notification before starting PB.
	{
	timeout = 10000;
        time_depth = 2;
 	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);
	}

	#endif
	
	status = XAPP_PLAY_Stop () ; 
		
#ifdef XTVSER_CONFIG_XTV_4_2	
	status = XPVR_StartPlay ( prog_id, &x_dec ,speed, origin, position_in_ms, XSTOP_MODE_DEFAULT, &xapp_play_connection ) ;		
	XAPP_Debug(status, "XPVR_StartPlay: event [%d], xconnection [%d]", prog_id, xapp_play_connection ) ;			
#else	
	
//JU@NDS temp solution for MOR speeds
#ifdef XTVSER_CONFIG_PROJECT_MOR
	if (script_is_run)
	{
		speed = Map_Speeds(speed);
	}
#endif

	config_params.is_preview_mode = XTRUE ;
	/* TODO:: check if the event has a trailer, and play according to it */
    config_params.is_preview_mode = XTRUE ;
	config_params.origin = origin ;
	config_params.position_in_ms = position_in_ms ;
	config_params.speed = speed ;
	config_params.version = E_XPVR_PLAY_CONFIG_TYPE_VERSION1 ;

	status = XPVR_StartPlayEx ( prog_id, &x_dec, &config_params, &xapp_play_connection ) ; 
	XAPP_Debug ( status, "XPVR_StartPlayEx: prog id [%d], play connection [%d], speed [%d], origin [%d], position [%d], returned status [%d]", prog_id, xapp_play_connection, speed, origin, position_in_ms, status ) ;            
#endif
        timeout = 10000;
        time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_PLAY, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

    
	if (status != XSTATUS_OK)		
	{		
		xapp_play_connection = XCONNECTION_INVALID ;				
	}
	
	XAPP_UpdatePrintFlag(is_main);

	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_Stop ( void )   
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
	int dest ; 
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;

	XSTOP_MODE stop_mode = XSTOP_MODE_BLACK;

	XAPP_SCRIPTGEN_XAPP_PLAY_Stop (&is_main);

	XAPP_PrintMILtoSTB("PLAY_Stop",3);

	status = XAPP_GetDestination ( &dest ) ;
	
	if (xapp_play_connection != XCONNECTION_INVALID) 
	{	
		status =  XPVR_StopPlay ( xapp_play_connection, stop_mode ) ;
		XAPP_Debug ( status, "XPVR_StopPlay: xconnection [%d], stop mode [%d], returned status [%d]", xapp_play_connection, stop_mode, status);
		
                timeout = 10000;
                time_depth = 2;
 	        SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_PLAY, &notify_payload ) ;
	        notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);		
		
		if (status == X_OK)
			xapp_play_connection = XCONNECTION_INVALID;
   	}	
    
	XAPP_UpdatePrintFlag(is_main);

	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_SetPosition ( _in_ XPOSITION_OFFSET origin,
                                _in_ XLONG            position_in_ms )   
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
	int dest ; 
	XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;


	XAPP_SCRIPTGEN_XAPP_PLAY_SetPosition (&is_main, origin, position_in_ms);

	XAPP_PrintMILtoSTB("PLAY_SetPosition",3);

	status = XAPP_GetDestination ( &dest ) ;

	if ( origin < XPOSITION_OFFSET_START || origin > XPOSITION_OFFSET_END )
	{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_PLAY_SetPosition: origin out of range" ) ;
		XAPP_StopScriptWithError ("XAPP_PLAY_SetPosition: origin out of range");//stop script generation, if exist
		return XSTATUS_ERROR ; 
	}
	
	if ( position_in_ms < 0 )
	{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_PLAY_SetPosition: origin out of range" ) ;
		XAPP_StopScriptWithError ("XAPP_PLAY_SetPosition: origin out of range");//stop script generation, if exist
		return XSTATUS_ERROR ; 
	}

	status = XPVR_SetPosition ( xapp_play_connection, origin, position_in_ms ) ;
	XAPP_Debug ( status, "XPVR_SetPosition: playback connection [%d], offset [%d] by [%d] ms, returned status [%d]", xapp_play_connection, origin, position_in_ms , status) ;

        timeout = 10000;
        time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_OFFSET, &notify_payload ) ;
	status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);


	XAPP_UpdatePrintFlag(is_main);

	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_GetRecordTime ( _out_ XTIME * time)  
/*!<
  \Description: 
  \Parameters: 
      \- time            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;

	status = XPVR_GetRecordTime ( xapp_play_connection , time ) ; 

	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_SetSpeed ( _in_ XLONG       speed )  
/*!<
  \Description: 
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XSTATUS notify_stat;
	int dest ; 
    XBOOL is_main;
	XNOTIFY_PAYLOAD		notify_payload ;
    int timeout;
    int time_depth;



	XAPP_SCRIPTGEN_XAPP_PLAY_SetSpeed (&is_main, speed);   

	XAPP_PrintMILtoSTB("PLAY_SetSpeed",3);


	status = XAPP_GetDestination ( &dest ) ;

	if ( xapp_play_connection == XCONNECTION_INVALID )
	{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_PLAY_SetSpeed: xapp_play_connection [XCONNECTION_INVALID]" ) ;
		XAPP_StopScriptWithError ("XAPP_PLAY_SetSpeed: xapp_play_connection [XCONNECTION_INVALID]");//stop script generation, if exist
		return XSTATUS_ERROR ; 
	}
	
//JU@NDS temp solution for MOR speeds 
#ifdef XTVSER_CONFIG_PROJECT_MOR
	if (script_is_run)
	{
		speed=Map_Speeds(speed);
	}
#endif

	status = XPVR_SetSpeed ( xapp_play_connection , speed ) ;
	XAPP_Debug ( status, "XPVR_SetSpeed: xconnection [%d], speed [%d], returned status [%d]", xapp_play_connection, speed ,  status) ;

    timeout = 10000;
    time_depth = 2;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_SPEED, &notify_payload ) ;
	notify_stat = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);

	XAPP_UpdatePrintFlag(is_main);
	
	return status ;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_GetSpeed ( _in_ XLONG       * speed )  
/*!<
  \Description: 
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	XSTATUS notify_stat;
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;

	if ( xapp_play_connection == XCONNECTION_INVALID )
	{
		XAPP_Debug ( XSTATUS_ERROR, "XAPP_PLAY_GetSpeed: xapp_play_connection [XCONNECTION_INVALID]" ) ;
		return XSTATUS_ERROR ; 
	}
	
	status = XPVR_GetSpeed ( xapp_play_connection , speed ) ;
	XAPP_Debug ( status, "XPVR_GetSpeed: xconnection [%d], speed [%d], returned status [%d]", xapp_play_connection, *speed ,  status) ;

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_PLAY_Pause  ( void )   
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
	int dest ; 
	XBOOL is_main;
 
	XAPP_SCRIPTGEN_XAPP_PLAY_Pause (&is_main); 

	XAPP_PrintMILtoSTB("PLAY_Pause",3);

	status = XAPP_GetDestination ( &dest ) ;

	status = XAPP_PLAY_SetSpeed ( 0 ) ;

	XAPP_UpdatePrintFlag(is_main);

	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_StartEx ( _in_ XPROGRAM_ID      prog_id ,
                            _in_ XLONG            speed ,
                            _in_ XPOSITION_OFFSET origin ,
                            _in_ XLONG            position_in_ms ,
                            _in_ XBOOL            is_preview_mode )  
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- speed
	  \- origin
	  \- position_in_ms
	  \- is_preview_mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;
   //JU@VDS isn't implemented!!!
	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_IsActive ( _out_ XBOOL * is_playback ) 
/*!<
  \Description: 
  \Parameters:
      \- is_playback 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 
	int dest ; 

//JU@NDS Why we call it?????
	status = XAPP_GetDestination ( &dest ) ;

	if ( xapp_play_connection != XCONNECTION_INVALID )
		*is_playback = XTRUE ; 
	else
		*is_playback = XFALSE ; 
	
	return status;
}
 
/*===========================================================================*/
XSTATUS XAPP_PLAY_PauseSpeedLed ( void )  
/*!<
  \Description: pause spinning led when reached the begin/end of playback
  \Parameters:    
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	XLONG speed;
	int dest ; 

	status = X_OK;
	speed = 0;

	status = XAPP_GetDestination ( &dest ) ;
	
	if ( xapp_play_connection == XCONNECTION_INVALID )
		return XSTATUS_ERROR ; 
	
	status = XPVR_SetSpeed ( xapp_play_connection , speed ) ;
	
	return status ;
}
 
