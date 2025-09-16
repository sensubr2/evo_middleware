/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  

  
  ===========================================================================
   File name: xapp_sched.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


#include "xapp.h"
#include "middleware.h"
#include "xapp_scriptgen.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */

/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/


/*===========================================================================*/
/* Schedule information functions section */


/*===========================================================================*/
XSTATUS XAPP_SCHED_Init ( void ) 
/*!<
  \Description: Inits the XAPP_SCHED module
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
XSTATUS XAPP_SCHED_GetServiceName ( _in_	MWARE_SERVICE_REF	* service_ref,
									_out_	XUCHAR				* service_name )
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- service_name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = MWARE_GetServiceName ( service_ref, service_name ) ; 
//JU@NDS fix 02/09/07
	if (status == XSTATUS_OK){
	//XAPP_Debug ( status, "MWARE_GetServiceName: service name [%s], returned status [%d]", service_name,  status ) ; 
	}else{
		//XAPP_Debug ( status, "MWARE_GetServiceName: failed with returned status [%d]",   status ) ;
	}
	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetServiceType ( _in_	MWARE_SERVICE_REF	* service_ref,
									_out_	XUSHORT				* service_type )
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- service_type
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = MWARE_GetServiceType ( service_ref, service_type ) ; 
	
	//JU@NDS fix 02/09/07
	if (status == XSTATUS_OK){
	//XAPP_Debug ( status, "MWARE_GetServiceType: service type [%d], returned status [%d]", *service_type,  status ) ; 
	}else{
		//XAPP_Debug ( status, "MWARE_GetServiceType: failed with returned status [%d]", *service_type,  status ) ; 
	}

	return status ; 
}
/*===========================================================================*/
XSTATUS XAPP_SCHED_ServiceToChannel  ( _in_  MWARE_SERVICE_REF	* service_ref,
									   _out_ XULONG				* channel_key ) 
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- service_key
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = MWARE_ServiceToChannel ( service_ref, channel_key ) ; 
	//XAPP_Debug ( status, "MWARE_ServiceToChannel : channel key [%d], returned status [%d]", *channel_key,  status ) ; 
	
	return status ; 
}

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetServiceRef  ( _in_	XULONG				channel_key, 
							        _out_	MWARE_SERVICE_REF	*service_ref ) 
/*!<
  \Description: 
  \Parameters:
      \- cahnnel_key
	  \- service_ref 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = MWARE_GetServiceRef ( channel_key, service_ref ) ; 
	XAPP_Debug ( status, "MWARE_GetServiceRef : channel key [%d], returned status [%d]", channel_key, status) ; 
	
	return status ; 

}

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetNumberOfServices ( _out_ XUSHORT	* num_services ) 
/*!<
  \Description: 
  \Parameters:
      \- num_services            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = MWARE_GetNumberOfServices ( num_services ) ;
	XAPP_Debug ( status, "MWARE_GetNumberOfServices : num [%s], returned status [%d]", *num_services, status ) ; 
	
	return status ;
}
 

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetEventInfo (  _in_	 MWARE_SERVICE_REF * service_ref,
							       _in_	 MWARE_TIME		   * time,
							       _in_	 MWARE_PF		     present_following,
							       _out_ MWARE_EVENT_INFO  * event_info )
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- time
	  \- present_following
	  \- event_info            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = MWARE_GetEventInfo (  service_ref,
							       time,
							       present_following,
							       event_info ) ;

	XAPP_Debug ( status, "MWARE_GetEventInfo, returned status [%d]" , status ) ; 

	return status ;
}
 

/*===========================================================================*/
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
		
	XAPP_Debug ( status, "MWARE_GetCurrentTime: current_time [%d], returned status [%d]", current_time->time , status) ;

		if (current_time->time & 0x80000000)
		{
		XAPP_Debug ( XSTATUS_ERROR, "MWARE_GetCurrentTime: ERROR!!!!!!!!!!! time [%d]", i) ;
	//	XAPP_Delay(10000);
	     return XSTATUS_ERROR;
		}
		else
		{
	return status ;
		}
	}
	return status ;
}
 

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetChannelKey ( _in_ int index, 
				                   _out_ XUSHORT * channel_key)  
/*!<
  \Description:      
  \Parameters:
      \- index
	  \- channel_key
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	MWARE_SERVICE_REF service_ref ;
//JU@NDS This fucntion isn't implemented for MOR
	status = MWARE_GetChannelByIndex ( index, &service_ref ) ;
	//XAPP_Debug ( status, "MWARE_GetChannelByIndex , returned status [%d]" ,  status) ; 

	*channel_key = service_ref.channel_key ;

	return status ;
}

 

/*===========================================================================*/
XSTATUS XAPP_SCHED_ConvertMwTimeToAnsiTimeGMT ( _in_ MWARE_TIME * mw_time,
											 _out_ struct tm * ansi_time ) 
/*!<
  \Description:      
  \Parameters:
      \- mw_time
	  \- ansi_time
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	//JU@NDS for MOR: MWARE_ConvertMwTimeToAnsiTimeGMT is not implemented correctly!!!!!!
	status = MWARE_ConvertMwTimeToAnsiTimeGMT ( mw_time, ansi_time ) ; 
	XAPP_Debug ( status, "MWARE_ConvertMwTimeToAnsiTimeGMT, returned status [%d]" , status) ; 
	
	return status ;

}

/*===========================================================================*/
XSTATUS XAPP_SCHED_ConvertMwTimeToAnsiTimeLocal ( _in_ MWARE_TIME * mw_time,
											 _out_ struct tm * ansi_time ) 
/*!<
  \Description:      
  \Parameters:
      \- mw_time
	  \- ansi_time
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = MWARE_ConvertMwTimeToAnsiTimeLocal ( mw_time, ansi_time ) ; 
//	XAPP_Debug ( status, "MWARE_ConvertMwTimeToAnsiTimeLocal, returned status [%d]" ,  status) ; 
	
	return status ;

}


/*===========================================================================*/
XSTATUS XAPP_SCHED_GetLiveService ( _out_ XUSHORT  *service_id ) 

/*!<
  \Description:     Retrieves the channel that the live is currently on,
					Or XAPP_ILLEGAL_CHANNEL if there is no live
  \Parameters:
      \- channel_key	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = MWARE_GetLiveService ( service_id ) ; 

	//XAPP_Debug ( status, "MWARE_GetLiveService: channel [%d], returned status [%d]", *service_id , status) ;

	if ( status != XSTATUS_OK )
	{
		*service_id = XAPP_ILLEGAL_CHANNEL ;
	}
	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetLogicalChannelId ( _in_	MWARE_SERVICE_REF * service_ref,
										 _out_	int				  * channel_id )
/*!<
  \Description:     Retrieves the channel that the live is currently on,
					Or XAPP_ILLEGAL_CHANNEL if there is no live
  \Parameters:
      \- service_ref	  
	  \- channel_id	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = MWARE_GetLogicalChannelId ( service_ref, channel_id ) ;
//	XAPP_Debug ( status, "MWARE_GetLogicalChannelId: channel id [%d], returned status [%d]", channel_id ,  status);

	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_SCHED_IsEventPPV ( _in_	MWARE_SERVICE_REF	* service_ref,
								_in_	MWARE_TIME			* time,
								_in_	MWARE_PF			  present_following,
								_out_	XBOOL				* is_ppv )
/*!<
  \Description:     Retrieves the channel that the live is currently on,
					Or XAPP_ILLEGAL_CHANNEL if there is no live
  \Parameters:
      \- service_ref	  
	  \- time	  
	  \- present_following	  
	  \- is_ppv	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;

	status = MWARE_IsEventPPV ( service_ref, time, present_following, is_ppv ) ;
	//XAPP_Debug ( status, "MWARE_IsEventPPV: is ppv [%d], returned status [%d]", *is_ppv,  status ) ; 
	
	return status ;
}
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS	XAPP_StopPVR_BeforeSafeRemove (  ) 

{
	XSTATUS status ;
	XBOOL  is_on,is_rb_pb_on,is_rb_on ;

	status=XAPP_RB_IsActive ( &is_rb_on ) ;
	if(is_rb_on )
			status=XAPP_RB_StopReviewBuffer ( );
	
	status=XAPP_RB_IsPlayBackActive ( &is_rb_pb_on );
	if (is_rb_pb_on)
        	status = XAPP_RB_StopPlay () ; 
	status = XAPP_PLAY_IsActive (&is_on) ;
	if (is_on)
        	status = XAPP_PLAY_Stop () ;
 	
	return status;
}

XSTATUS  XAPP_HDD_SafeRemove ( ) 
{
	XSTATUS status ;
	XINIT_PVR_STATUS pstatus;
	XINIT_STATE  pState;
	XBOOL  is_main;

	XAPP_SCRIPTGEN_HDD_SafeRemove(&is_main ) ;

	
	
	
	status = XINIT_RemoveDevice(0);
	//XAPP_Debug ( status, "XINIT_RemoveDevice returned status [%d]",status) ; 
	status=XAPP_AUTO_Wait_XinitNotify (10000,E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED);
	
	XAPP_UpdatePrintFlag(is_main);
	return status;
}
XINIT_PVR_STATUS  XAPP_Simulate_HDD_Disconnect ( ) 
{
XSTATUS status ;
XINIT_PVR_STATUS pstatus;
XBOOL  is_main;

XAPP_SCRIPTGEN_Simulate_HDD_Disconnect(&is_main ) ;
status=RPC_Device_ADD_Remove(XCONMGR_DEV_REMOVE);
XAPP_AUTO_Wait(60); 
status = RPC_GetPvrStatus(&pstatus);
XAPP_UpdatePrintFlag(is_main);
return pstatus;
}

XINIT_PVR_STATUS  XAPP_Simulate_HDD_Connect( ) 
{
XSTATUS status ;
XINIT_PVR_STATUS pstatus;
XBOOL  is_main;
XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO	 device_process_info = {0};

XAPP_SCRIPTGEN_Simulate_HDD_Connect(&is_main ) ;
status=RPC_Device_ADD_Remove(XCONMGR_DEV_ADD);
XAPP_AUTO_Wait(60); 
device_process_info.data.permissionData.bConnectionAllowed = XTRUE; 
device_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
status=XDEVMAN_RunPhysicalDeviceProcess(1,&device_process_info);
XAPP_AUTO_Wait(180); 
status = XAPP_GetXinitPvrStatus(&pstatus);
XAPP_UpdatePrintFlag(is_main);
return pstatus;
}


XSTATUS	XAPP_GetXinitPvrStatus(XINIT_PVR_STATUS *pstatus)
{
XSTATUS status ;
//XINIT_PVR_STATUS pstatus;
status = RPC_GetPvrStatus(pstatus);
return status;
}
XAPP_SYSTEM_STATE	XAPP_GetXinitState()
{
XSTATUS status ;
XINIT_STATE pState;
XAPP_SYSTEM_STATE system_state;
status=XINIT_GetState(&pState);
switch(pState)
{
case E_XINIT_STATE_NONE:
system_state=	XAPP_SYSTEM_STATE_NONE;
break;
//case E_XINIT_STATE_INITIALIZING_LIVE:
case  E_XINIT_STATE_LIVE_INITIALIZED:
case E_XINIT_STATE_LIVE_MODE:
system_state=	XAPP_SYSTEM_STATE_LIVE;
break;	
//case E_XINIT_STATE_LIVE_FAILED:

//case E_XINIT_STATE_INITIALIZING_PVR:	
case E_XINIT_STATE_PVR_INITIALIZED:	
case E_XINIT_STATE_PVR_MODE:
system_state=	XAPP_SYSTEM_STATE_PVR;
break;
default:
system_state=	XAPP_SYSTEM_STATE_PVR;	
/*	
case E_XINIT_STATE_DISABLING_PVR:	
case E_XINIT_STATE_DATA_RECOVERY:	
case E_XINIT_STATE_RECOVERY_FAILED:	
case E_XINIT_STATE_REBOOT_REQUEST:	
case E_XINIT_STATE_TERMINATED:	
case E_XINIT_STATE_NON_PVR_MODE:*/

}
//XAPP_Debug ( status, "XAPP_GetXinitState returned status [%d]",system_state) ; 
return system_state;
}

XSTATUS	XAPP_RebootBox()

{
//XAPP_Debug ( XSTATUS_OK, "Rebooting the STB [%d]",XSTATUS_OK) ; 
XMW_WarmBoot();
return XSTATUS_OK;
}
#endif
