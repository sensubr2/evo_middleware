/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: Middleware.c $    $Revision:  $
  VSS last change:    $Author: Dbenkemo, Eorian $    $Date: 18/01/05 6:10p $    $Modtime:  $

\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

#include <stdio.h>
#include <string.h>
#include <time.h>


/* project include files */
#include "Middleware.h"
#include "opentvx.h"
#include "rpc_utils.h"
#include "tdate.h"
#include "XtvTypes.h"
#include "PowerState.h"
#include "xtvfsapi.h"
#include "deviceman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XAPP_PERMISIONS          OTV_WORLD_READ_WRITE_PERMISSION

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define MAX_NUM_HANDLE           20
#define FIRST_INDEX              0
#define MAX_NUM_SERVICE          1000
#define XAPP_SVL_TAG             0xF11F
#define XAPP_EXPIRATION_TIME     0xFFFFFFFF
#define DISK_NAME                "a"
#define MAX_SHORT                0xffff
//#define ASTRA_SVL_ID             2

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XBOOL SVLinit                    = XFALSE;
int svc_index                    = FIRST_INDEX;
int total_number_of_services     = 0;
o_handle xsi_client_handle       = ILLEGAL_HANDLE;
o_svl_handle svlHandle           = ILLEGAL_HANDLE;
o_handle hSiClient				 = ILLEGAL_HANDLE;	

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS MWARE_Init ( void );

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetNumberOfServices ( _out_ XUSHORT *numOfServices )
/*!<
  \Description: This function gets the number of services in the svl.				
  \Parameters: 			   
	  \- numOfServices : out - the number of services in the svl
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond  siCond;
	int nb_services;
			
	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error.");
		return X_ERROR;
	}

	siCond = o_svl_get_num_services(svlHandle, &nb_services);
  
//JU@NDS error code only, I don't think that we need retry code here
	if (siCond == O_DVB_OBJECT_TRANSITION){
		//XAPP_Debug(X_ERROR, "MW ERR ::>>  o_svl_get_num_services () the service list is in transition.!!!");
		return X_ERROR;
		}
	
	if (siCond != O_DVB_OBJECT_AVAILABLE){

	     //XAPP_Debug(X_ERROR, "MW ERR ::>>  o_svl_get_num_services () failed returned status [%d ]!!!",siCond);
		return X_ERROR;
		}
  
   /* number of services should not be bigger than permitted or than max value of short */
	if ((nb_services > MAX_SHORT) || (nb_services > MAX_NUM_SERVICE ))
	{
    //  XAPP_Debug(X_ERROR, "MW ERR ::>> MWARE_GetNumberOfServices() number of services exceeded !!!");
		return X_ERROR;
	}
	
	*numOfServices = (XUSHORT)nb_services;
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetFirstService( _out_ MWARE_SERVICE_REF	 *service_ref	 )
/*!<
  \Description: This function gets the first service in the svl.				
  \Parameters: 			   
	  \- service_ref : out - the first channel's service ref
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond result;
	o_svl_error_cond error;
	o_svl_service_info svcInfo;


	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	memset(&svcInfo, 0, sizeof(o_svl_service_info));
	result = o_svl_get_service_info(svlHandle, FIRST_INDEX, &svcInfo, &error);

	if ( (result != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
	   //XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info");
	   return X_ERROR;
	}
	
	service_ref->network_id   =  svcInfo.original_network_id;
	service_ref->transport_id =  svcInfo.transport_stream_id;
	service_ref->service_id   =  svcInfo.service_id;
    service_ref->channel_key  =  svcInfo.channel_key;

	
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetNextService( _out_ MWARE_SERVICE_REF	 *service_ref)
/*!<
  \Description: This function gets the next service, starting from 1, 
				each call increases the service index.
  \Parameters: 			   
	  \- service_ref : out - the next channel's service ref
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{   
	o_si_cond result;
	o_svl_error_cond error;
	o_svl_service_info svcInfo;

	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	svc_index++ ;
	if (svc_index >= total_number_of_services-1)
	{    
		svc_index = 0;
	}
	
	memset(&svcInfo, 0, sizeof(o_svl_service_info));
	result = o_svl_get_service_info(svlHandle, svc_index ,&svcInfo, &error);
	if ( (result != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info");
		return X_ERROR;
	}
	
	service_ref->network_id   =  svcInfo.original_network_id;
	service_ref->transport_id =  svcInfo.transport_stream_id;
	service_ref->service_id   =  svcInfo.service_id;
	service_ref->channel_key  =  svcInfo.channel_key;  

	return X_OK;	
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetChannelByIndex(_in_  int index ,
								_out_ MWARE_SERVICE_REF	 *service_ref)
/*!<
  \Description: This function gets the next service, starting from 1, 
				each call increases the service index.
  \Parameters: 			   
	  \- service_ref : out - the next channel's service ref
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{   
	o_si_cond result;
	o_svl_error_cond error;
	o_svl_service_info svcInfo;

	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	memset(&svcInfo, 0, sizeof(o_svl_service_info));
	result = o_svl_get_service_info(svlHandle, index ,&svcInfo, &error);
	if ( (result != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info, returned status [%d]", result);
		return X_ERROR;
	}
	
	service_ref->network_id   =  svcInfo.original_network_id;
	service_ref->transport_id =  svcInfo.transport_stream_id;
	service_ref->service_id   =  svcInfo.service_id;
	service_ref->channel_key  =  svcInfo.channel_key;  

	return X_OK;	
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ServiceToChannel( _in_ MWARE_SERVICE_REF	 *service_ref,
                              _out_ XULONG	*channel_num)
/*!<
  \Description: This function returns the channel number of a given service ref
  \Parameters: 			   
	  \- service_ref : in - the channel ref
	  \- channel_num : out - the channel number 	  
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond siCond;
	u_int16 channelKey;
	o_svl_error_cond error;

    if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

   /* retrieving the service index from the triplet */
	siCond = o_svl_find_ids(svlHandle,
   	                     (u_int16)service_ref->service_id,
	                        (u_int16)service_ref->transport_id,
	                        (u_int16)service_ref->network_id,
	                        &svc_index);
	
	if (siCond != O_SI_OBJECT_AVAILABLE)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids failed with returned status [%d]", siCond );
		return X_ERROR;
	}
	
   /* retrieving the channel key from the service index */
	siCond = o_svl_get_channel(svlHandle, svc_index, &channelKey, &error);
	if ((siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_channel failed with returned status [%d]",siCond );
		return X_ERROR;
	}

	*channel_num = (XULONG) channelKey;
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetServiceRef ( _in_	XULONG				channel, 
							  _out_	MWARE_SERVICE_REF	*serviceRef )
/*!<
  \Description: This function returns the service ref of the given channel index.
  \Parameters: 			   
	  \- channel : in - the channel index
	  \- serviceRef : out - the service ref 	  
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond siCond;
	int svcIndex; 
	o_svl_service_info svcInfo;
	o_svl_error_cond error;
	int i;

	if (MWARE_Init() != X_OK)
	{		
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
    siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	siCond = o_svl_find_channel(svlHandle, (u_int16)channel, &svcIndex );
		 
		if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		//XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec


	if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_channel() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if (siCond != O_SI_OBJECT_AVAILABLE)
	{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_channel () failed with returned status [%d]", siCond);
		return X_ERROR;
	}
   
	
   
	memset(&svcInfo, 0, sizeof(o_svl_service_info));


	 siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	siCond = o_svl_get_service_info(svlHandle, svcIndex, &svcInfo, &error);

	if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		//XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_service_info()  the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}
   
	
	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_service_info() failed with returned status [%d] returned error [%d]", siCond, error);
		return X_ERROR;
	}
	
	
	
	serviceRef->network_id   =  svcInfo.original_network_id ;
	serviceRef->transport_id =  svcInfo.transport_stream_id ;
	serviceRef->service_id   =  svcInfo.service_id ;
    serviceRef->channel_key  =  svcInfo.channel_key ;
 
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetServiceName ( _in_	MWARE_SERVICE_REF	*serviceRef,
							  _out_	XUCHAR				*serviceName )
/*!<
  \Description: This function returns the services' name.
  \Parameters: 			   
	  \- serviceRef : in - the service ref to get its' name
	  \- serviceName : out - the service name 	  
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond siCond;
	o_svl_error_cond error;
	sky_dvb_svc_info_t sinfo;
	int i;


	strcpy(serviceName, "unknown");

	if (MWARE_Init() != X_OK)
	{		
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	



  siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	/* Get the service index */
	siCond = o_svl_find_ids(svlHandle, (u_int16)serviceRef->service_id, (u_int16)serviceRef->transport_id,(u_int16)serviceRef->network_id, &svc_index);
		 
		if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		//XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec


	if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if  (siCond != O_SI_OBJECT_AVAILABLE) 
	{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids () Error obtaining the service index, returned status [%d]", siCond);
		return X_ERROR;
	}


	/* Get the service name */
	memset(&sinfo, 0 ,sizeof(sky_dvb_svc_info_t));

	 siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	//JU@NDS
	strcpy(sinfo.service_name, "unknown");

	do{
	siCond = o_sky_service_get_info (svlHandle, svc_index, &sinfo, &error);

		if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		//XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

		if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info () Error obtaining the service info, returnet status [%d] returned error [%d]", siCond, error);
		return X_ERROR;
	}      
    
	strcpy(serviceName, sinfo.service_name);
	return X_OK;
}
/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetServiceType ( _in_	MWARE_SERVICE_REF	*serviceRef,
							  _out_	XUSHORT				*serviceType )
/*!<
  \Description: This function returns the services' name.
  \Parameters: 			   
	  \- serviceRef : in - the service ref to get its' name
	  \- serviceType : out - the service name 	  
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond siCond;
	o_svl_error_cond error;
	sky_dvb_svc_info_t sinfo;
	int i;

	if (MWARE_Init() != X_OK)
	{		
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	

  siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	/* Get the service index */
	siCond = o_svl_find_ids(svlHandle, (u_int16)serviceRef->service_id, (u_int16)serviceRef->transport_id,(u_int16)serviceRef->network_id, &svc_index);

		if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		///XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec


	if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if  (siCond != O_SI_OBJECT_AVAILABLE) 
	{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids () Error obtaining the service index, returned status [%d]", siCond);
		return X_ERROR;
	}


	/* Get the service name */
	memset(&sinfo, 0 ,sizeof(sky_dvb_svc_info_t));

	 siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	siCond = o_sky_service_get_info (svlHandle, svc_index, &sinfo, &error);

		if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		//XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

		if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info () Error obtaining the service info, returnet status [%d] returned error [%d]", siCond, error);
		return X_ERROR;
	}      
    
	*serviceType = sinfo.svc_type;
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetEventInfo (  _in_	MWARE_SERVICE_REF	*serviceRef,
							  _in_	MWARE_TIME			*timeToGet,
							  _in_	MWARE_PF			presentFollowing,
							  _out_	MWARE_EVENT_INFO	*eventInfo )
/*!<
  \Description: This function returns the event information according to the EIT.
  \Parameters: 			   
	  \- serviceRef : in - the service ref of the event to get its' information 
	  \- timeToGet : in - the event's time 
	  \- presentFollowing : in - indicates wether to get the present event or the following
	  \- eventInfo :   out - the event information    
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	o_sky_handle_info handle_event_info;
	o_si_cond siCond;
	int local_svc_index,result;
	long interval;
	event_ref_t event_ref;
	o_sky_tag svl_tag=0;
	o_tm gm_time;
	time_o standardtime;
	char event_name[MAX_EVENT_NAME];
	time_o start_time;
	time_in duration;
	sky_event_info_t info;
	o_sky_handle_info nvod_info;
	int i;

	XUSHORT	service_type;
	
	result = 0;
	interval = 1000;
	local_svc_index = 0;
  
	strcpy(eventInfo->eventName,"unknown");
	strcpy(eventInfo->startTimeStr, "unknown");

	svl_tag = 0xF11F;
	if (MWARE_Init() != X_OK)
	{		
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	 siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	/* retrieving the service index from the MWARE_SERVICE_REF triplet */
	siCond = o_svl_find_ids(svlHandle,
   						   	(u_int16)serviceRef->service_id,
	                        (u_int16)serviceRef->transport_id,
	                        (u_int16)serviceRef->network_id,
	                        &local_svc_index);
	
		if (siCond !=O_DVB_OBJECT_TRANSITION)
		   break;     
	
		//XAPP_Delay(1000);
		 //delay(1000); 
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec


	if (siCond==O_DVB_OBJECT_TRANSITION)
		{
			//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if (siCond != O_SI_OBJECT_AVAILABLE)
	{
	//		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids () Error obtaining the service index, returned status [%d]", siCond);
		return X_ERROR;
	}

	standardtime.msec = timeToGet->milli;
 	standardtime.standard = timeToGet->time;
	

	/* obtain the handle to the event info */
	memset(&handle_event_info,0,sizeof(o_sky_handle_info));
	
//JU@NDS to add retry code????
	siCond= o_sky_service_request_event (svlHandle,
                                        xsi_client_handle, 
                                        local_svc_index,
                                        &standardtime,
                                        interval,
                                        presentFollowing, 
                                        &handle_event_info,
                                        svl_tag);
	
   if ((siCond != O_SI_OBJECT_AVAILABLE) && (siCond != O_SKY_OBJECT_AVAILABLE) )
	{	
             //JU@NDS do we need to add  o_sky_object_free_handle????/
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_request_event() failed");
		return X_ERROR;
	}

	/*	status = get_event_info (handle_event_info.handle,(char*)&event_name, &start_time, &duration);*/

//JU@NDS
    strcpy(info.short_event_name, "unknown");
	
//JU@NDS why status???? this function returns o_si_cond
	status = o_sky_event_get_info (handle_event_info.handle, &info);
	
	start_time = info.start_time;

	status = MWARE_GetServiceType (serviceRef,&service_type );

	switch(service_type)
	{
		case NVOD_TIME_SHIFTED_SVC:
		case HD_NVOD_TIME_SHIFTED_SVC:

		{
			status = o_sky_nvod_get_ref_event(handle_event_info.handle, &nvod_info,0);
			status = o_sky_event_get_info (nvod_info.handle, &info);
			break;
		}
		default:
			break;

	}

	strcpy(event_name, info.short_event_name);

    duration = info.duration;
                                        

	memset(&event_ref,0,sizeof(event_ref_t));
	result = o_sky_get_event_ref(handle_event_info.handle,&event_ref);

	strcpy(eventInfo->eventName, event_name);
	//AG@NDS: change xapp to work with local stb time and not gmt
	//o_time_to_gmt_tm(&start_time, &gm_time);
	o_time_to_local_tm(&start_time, &gm_time);
 
	eventInfo->duration			= duration.seconds;
	eventInfo->eventId			= (XUSHORT) event_ref.event_id;
	eventInfo->startTime.milli  = start_time.msec;
	eventInfo->startTime.time   = start_time.standard;
	 
	sprintf(eventInfo->startTimeStr, "%02d:%02d:%02d  %02d/%02d/%02d",	
			gm_time.tm_hour, gm_time.tm_min, gm_time.tm_sec,
			gm_time.tm_mday, (gm_time.tm_mon + 1), gm_time.tm_year+1900);

	/* free the handle */   
	o_sky_object_free_handle (handle_event_info.handle);
	o_sky_object_free_handle (nvod_info.handle);
   return X_OK; 
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetCurrentTime ( _out_ MWARE_TIME *currentTime )
/*!<
  \Description: This function returns the current MWARE_TIME.
  \Parameters: 			   
	  \- currentTime : out - the current MWARE_TIME      
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	time_o otime;

	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	o_time_get (&otime);
   	currentTime->time  = (XULONG)otime.standard;
   	currentTime->milli = (XULONG)otime.msec;
	//TODO: JU@NDS to remove this print form all calling functions and open here 
	//XAPP_Debug ( XSTATUS_OK, "MWARE_GetCurrentTime: current_time [%d]", currentTime->time) ;
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeGMT(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi time(GMT).
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	time_o standardtime;
	o_tm gm_time;

	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	standardtime.standard = mw_time->time;
	standardtime.msec     = mw_time->milli;

   	o_time_to_gmt_tm(&standardtime, &gm_time);

	ansi_time->tm_sec    = gm_time.tm_sec ;
	ansi_time->tm_min    = gm_time.tm_min ;
	ansi_time->tm_hour   = gm_time.tm_hour ;
	ansi_time->tm_mday   = gm_time.tm_mday ;
	ansi_time->tm_mon    = gm_time.tm_mon ;
	ansi_time->tm_year   = gm_time.tm_year ;
	ansi_time->tm_wday   = gm_time.tm_wday ;
	ansi_time->tm_yday   = gm_time.tm_yday ;
	ansi_time->tm_isdst  = gm_time.tm_isdt ;

	return X_OK;
}
/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeLocal(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi local time.
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	time_o standardtime;
	o_tm lc_time;
	
	if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	standardtime.standard = mw_time->time;
	standardtime.msec     = mw_time->milli;
	    
	o_time_to_local_tm (&standardtime, &lc_time);
   	//o_time_to_gmt_tm(&standardtime, &gm_time);

	ansi_time->tm_sec    = lc_time.tm_sec ;
	ansi_time->tm_min    = lc_time.tm_min ;
	ansi_time->tm_hour   = lc_time.tm_hour ;
	ansi_time->tm_mday   = lc_time.tm_mday ;
	ansi_time->tm_mon    = lc_time.tm_mon ;
	ansi_time->tm_year   = lc_time.tm_year ;
	ansi_time->tm_wday   = lc_time.tm_wday ;
	ansi_time->tm_yday   = lc_time.tm_yday ;
	ansi_time->tm_isdst  = lc_time.tm_isdt ;

	return X_OK;
}



/*===========================================================================*/
XSTATUS MWARE_GetLogicalChannelId( _in_	MWARE_SERVICE_REF	*serviceRef,
								   _out_	int					*logicalChannelId )
/*!<
  \Description: returns the logical channel id of the given service
  \Parameters: 
      \- serviceRef : MWARE_SERVICE_REF	of the service to find its' logical channel id
      \- logical_channel_id : 
  \Returns: 
	  \- XSTATUS_OK if everything succeed
	  \- XSTATUS_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond siCond;
	o_svl_error_cond error;
	sky_dvb_svc_info_t sinfo;

	if (MWARE_Init() != X_OK)
	{		
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	/* Get the service index */
	siCond = o_svl_find_ids(svlHandle, (u_int16)serviceRef->service_id, (u_int16)serviceRef->transport_id,(u_int16)serviceRef->network_id, &svc_index);
	if  (siCond != O_SI_OBJECT_AVAILABLE) 
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service index");
		return X_ERROR;
	}

	/* Get the service name */
	memset(&sinfo, 0 ,sizeof(sky_dvb_svc_info_t));
	siCond = o_sky_service_get_info (svlHandle, svc_index, &sinfo, &error);
	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info");
		return X_ERROR;
	}      
    
	*logicalChannelId = sinfo.logical_channel_id;
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_IsEventPPV (  _in_	MWARE_SERVICE_REF	*serviceRef,
						 _in_	MWARE_TIME			*timeToGet,
						 _in_	MWARE_PF			presentFollowing,
						 _out_	XBOOL				*isPPV)
/*!<
  \Description: This function returns true if the event is PPV 
  \Parameters: 			   
	  \- serviceRef : in - the service ref of the event to get its' information 
	  \- timeToGet : in - the event's time 
	  \- presentFollowing : in - indicates wether to get the present event or the following
	  \- isPPV :   out - indicates wether the event is PPV or not
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_sky_handle_info handle_event_info;
	o_si_cond siCond;
	int local_svc_index,result;
	long interval;

	o_sky_tag svl_tag=0;

	time_o standardtime;


	sky_event_info_t info;
	
	result = 0;
	interval = 1000;
	local_svc_index = 0;
  
	svl_tag = 0xF11F;
	if (MWARE_Init() != X_OK)
	{		
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	/* retrieving the service index from the MWARE_SERVICE_REF triplet */
	siCond = o_svl_find_ids(svlHandle,
   						   	(u_int16)serviceRef->service_id,
	                        (u_int16)serviceRef->transport_id,
	                        (u_int16)serviceRef->network_id,
	                        &local_svc_index);
	
	if (siCond != O_SI_OBJECT_AVAILABLE)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids failed");
		return X_ERROR;
	}

	standardtime.msec = timeToGet->milli;
 	standardtime.standard = timeToGet->time;
	
	/* obtain the handle to the event info */
	memset(&handle_event_info,0,sizeof(o_sky_handle_info));
	siCond= o_sky_service_request_event (svlHandle,
                                        xsi_client_handle, 
                                        local_svc_index,
                                        &standardtime,
                                        interval,
                                        presentFollowing, 
                                        &handle_event_info,
                                        svl_tag);
	
   if ((siCond != O_SI_OBJECT_AVAILABLE) && (siCond != O_SKY_OBJECT_AVAILABLE) )
	{	
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_request_event() failed");
		return X_ERROR;
	}
	
	siCond = o_sky_event_get_info (handle_event_info.handle, &info);
	
	if (info.flags & PPV_EVENT)
		*isPPV = XTRUE;
	else
		*isPPV = XFALSE;

	/* free the handle */   
	o_sky_object_free_handle (handle_event_info.handle);
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetEpgService ( _out_ XUSHORT	*channel_num )
/*!<
  \Description: 
  \Parameters: 
		\- channel_num
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	o_si_cond siCond;	
	o_svl_error_cond error;
	int index;

    if (MWARE_Init() != X_OK)
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	siCond = o_sky_get_epg_data_svc(svlHandle, &index);
	o_svl_get_channel(svlHandle, index, channel_num, &error );

	if ((siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		//XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_channel failed");
		return X_ERROR;
	}

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MWARE_Init ( void )
/*!<
  \Description: This function initializes middlware.c and gets xsi client handle, svl handle, 
                and number of services in the svl to be used in various opentvx calls.
                It also sets the disk state to be on for later RB recordings (This is usualy done by the EPG)
  \Parameters: None
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	XSTATUS status; 	
	o_si_cond result;
	o_si_handle_info svlHandleInfo;		
	status = X_ERROR;

	if (SVLinit == XFALSE)
	{        
		/*JU@NDS the code of deviceman init was moved to XAPP_init ()*/
       
      	/* get xsi client */     
		status = get_xsi_client_handle(&xsi_client_handle);    
	  
		/* register as a client of OTV */	  
		hSiClient = o_si_client_register( 0, MAX_NUM_HANDLE);          
      			  
		/* retrieve system svl handle */	  
		memset(&svlHandleInfo,0,sizeof(o_si_handle_info)) ;
		result = o_svl_retrieve_by_id ( hSiClient, 
										ASTRA_SVL_ID , 
										(void*)XAPP_SVL_TAG, 
	                                    XAPP_PERMISIONS, 
										XAPP_EXPIRATION_TIME, 
		                                &svlHandleInfo);
		
		svlHandle = svlHandleInfo.handle;	
	  
		if (result != O_SI_OBJECT_AVAILABLE)	  
		{					
			/* free the si handle */		  
			o_si_handle_free( hSiClient );		  
			//XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the SVL handle");		  
			return X_ERROR;		
		}

		result = o_svl_get_num_services(svlHandle, &total_number_of_services);

		/* number of services shouldn't be bigger than permitted or than max value of short */
		if ((total_number_of_services > MAX_SHORT) || (total_number_of_services > MAX_NUM_SERVICE ))
		{				
			o_si_handle_free( hSiClient );		
			//XAPP_Debug(X_ERROR, "MW ERR ::>> numb of services exceeded !!!");		
			return X_ERROR; 
		}
		SVLinit = XTRUE;
	}
	return X_OK;
}




/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetLiveService ( _out_ XUSHORT	*service_id )
/*!<
  \Description:
  \Parameters: service_id
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{	
	int stat;
	ns_service_t svc;
	int i; 

	stat = o_current_service_get_ids(&svc);
	*service_id = svc.svcid;

		if (stat == 1) { /* succeed */
		return X_OK;
		}
		else{
			if (stat == 0){ // JU@NDS we can't return stat = 0 as ERROR because the rest of code use 0 as SUCCESS
				stat = X_ERROR;	
			}	
		}
return stat;
}


/*---------------------------------------------------------------------------*/
 XSTATUS MWARE_Close ( void )
/*!<
  \Description: This function frees the resources taken related to the Middleware
				Should be called before closing the application
  \Parameters: None
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{	
	if (hSiClient != ILLEGAL_HANDLE )
		o_si_handle_free( hSiClient );
	return X_OK;
}


/*-----------------------------------DirecTV---------------------------------------------------------------*/


#elif defined (XTVSER_CONFIG_PROJECT_MOR) 


#include <stdio.h>
#include <string.h>
#include <time.h>
typedef struct tm tm;
#include "xtvtypes.h"
#include "middleware.h"
//JU@NDS for MOR
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "apisienq.h"
//#include "Device.h"
#include "apisvm.h"
#include "xapp.h"



//AG@NDS
#define FIRST_INDEX              0
#define MAX_EVENT_NAME_SIZE 35
#define SYNOPSIS_MAX_SIZE  255

XBOOL SVLinit                    = XFALSE;
int svc_index                    = FIRST_INDEX;
XUSHORT total_number_of_services     = 0;

SERVICE_REF array_of_services [256];

/* DBM_GetBouquetId(); */
/*TODO: Should not be a static value.  
Because Different project can have different IDs */

USHORT 	 card_bouquet_id ;
//USHORT 	 card_bouquet_id = 0x62c0; /* DBM_GetBouquetId(); */
/* DBM_GetBouquetId(); */
/*TODO: Should not be a static value.  
Because Different project can have different IDs */
USHORT 	 card_bouquet_id ;
XBOOL f_bat_commence_flag;
XBOOL f_nit_commence_flag;
XBOOL f_sdt_commence_flag;
TABLE_TYPE f_global_si_table = BAT;

#define FIRSTJAN1900 (15020) /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)

static const USHORT rtc_mthday[] = 
  { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

typedef struct
{
    UBYTE sec;
    UBYTE min;
    UBYTE hour;
} RTC_TIME;

XULONG droid_channel_set[DROID_MAX_CHANNEL_SET];
XULONG droid_channel_servicetype[DROID_MAX_CHANNEL_SET];

/******** privet functions *******/


static void MjdToYMDWDYD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day, UBYTE *weekday, USHORT *yearday)
{
    USHORT temp, temp2;
    USHORT tmpmjd=mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;        /* adjust to make things easier */

    temp = (USHORT)(tmpmjd / FOURYEARS);
    tmpmjd -= (USHORT)(temp * FOURYEARS);

    if ((*year = tmpmjd/365) > 3) 
    {
      *year = 3;
    }

    tmpmjd = (USHORT)(tmpmjd - (*year * 365));

    *year += (USHORT)(temp * 4);

    for (temp = 0; temp < 12; temp++)
    {
        if (tmpmjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            tmpmjd -= rtc_mthday[temp];
        }
    }

    *day = (UBYTE)(tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((UBYTE)temp - 1);

    *weekday  = ((mjd + 2) %7) + 1; /* calculate wday */
                                      /* this is calculated using the DVB */
                                      /* spec Annex C formulae */
                                      /* NB: the DVB spec states wday */
                                      /* to be between 1 and 7, and ANSI spec */
                                      /* between 0 and 6 */
    if( *weekday == 7 )
    {
        *weekday = 0; /* ANSI states Sunday as 0, not seven as in DVB spec */
    }    
 
    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */
    
    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (USHORT)( ((*year - 1) * 36525) / 100 );
    temp2 = (USHORT)( ((1 + 1 + (1 * 12)) * 306001) / 10000 );
    temp = temp + 14956 + 1 + temp2;

    *yearday = (USHORT)(mjd - temp);
}
#if 0
STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{                      
    USHORT year;
    UBYTE  month;
    UBYTE  day;
    UBYTE  wday;
    USHORT yday;

    ansi_time->tm_sec = (UBYTE) (nds_time->mutc % 60);				/*changes time*/
    ansi_time->tm_min = (UBYTE) ((nds_time->mutc %3600) / 60);
    ansi_time->tm_hour = (UBYTE) (nds_time->mutc / 3600);

    /* calculate year/month/day/weekday/yearday from mjd */
    MjdToYMDWDYD (nds_time->mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon  = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1; /* -1 indicates information not available */

    return (OK);
}
#endif
/************************ PRIVET FUNCTIONS ***************************************************/

/*===========================================================================*/
XSTATUS MWARE_CommenceSITableEnquiry ( TABLE_TYPE table)  
/*!<
  \Description: 
  \Parameters:
      \- table            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status;


	 switch (table)  
        {
            case BAT:   
                if (f_bat_commence_flag == FALSE)
                {
                    if ((status = APICommenceBouquetEnquiry()) == OK)
                    {
                        f_bat_commence_flag = TRUE;
                    }
				//	XAPP_Debug(status ,"MWARE_CommenceSITableEnquiry: APICommenceBouquetEnquiry () status [%d]\n", status);	
                }
                break;
            case NIT:   
                if (f_nit_commence_flag == FALSE)
                {
                  /*  if ((status = APICommenceNetworkEnquiry()) == OK)
                    {
                        f_nit_commence_flag = TRUE;
                    }*/
					//XAPP_Debug(status ,"MWARE_CommenceSITableEnquiry: APICommenceNetworkEnquiry () status [%d]\n", status);	
                }
                break;

            case SDT:   
                if (f_sdt_commence_flag == FALSE)
                {
                    if ((status = APICommenceServiceEnquiry()) == OK)
                    {
                        f_sdt_commence_flag = TRUE;
                    }
				//	XAPP_Debug(status ,"MWARE_CommenceSITableEnquiry: APICommenceServiceEnquiry () status [%d]\n", status);	
                }
                break;
            default:
                break;
        }
        return status;
}


XSTATUS MWARE_FinishSITableEnquiry (_in_ TABLE_TYPE table)
    {
        STATUS status = OK;

        switch (table)  
        {
            case BAT:   
                if (f_bat_commence_flag == TRUE)
                {
                    status = APIFinishBouquetEnquiry();
                    f_bat_commence_flag = FALSE;
					//XAPP_Debug(status ,"MWARE_FinishSITableEnquiry: APIFinishBouquetEnquiry () status [%d]\n", status);	
                }
                break;
            case NIT:   
              /*  if (f_nit_commence_flag == TRUE)
                {
                    status = APIFinishNetworkEnquiry();
                    f_nit_commence_flag = FALSE;
					//XAPP_Debug(status ,"MWARE_FinishSITableEnquiry: APIFinishNetworkEnquiry () status [%d]\n", status);	
                } */
                break;
            case SDT:   
                if (f_sdt_commence_flag == TRUE)
                {
                    status = APIFinishServiceEnquiry();
                    f_sdt_commence_flag = FALSE;
					//XAPP_Debug(status ,"MWARE_FinishSITableEnquiry: APIFinishServiceEnquiry () status [%d]\n", status);	
                }
                break;
            default:
                break;
        }
        return status;
    }

/**************************** PUBLIC FUNCTIONS ******************************************/

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_Init ( void )
/*!<
  \Description: This function initializes work with Core
                It also sets the disk state to be on for later RB recordings (This is usualy done by the EPG)
  \Parameters: None
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	XSTATUS status; 
	int num_eit_sch_days;
	SERVICE_REF	core_service_ref;
	int max_services = 0;
	XLONG offset_minutes=0;//Snigdhad:For MR on Mor
	status = XSTATUS_ERROR;
	MWARE_SERVICE_REF	 service_ref;
	XUSHORT servicetype;
	int i=0;
	card_bouquet_id=DBM_GetBouquetId();
	if (SVLinit == XFALSE)
	{        
    
	//I call it once and fill array of services
	  f_bat_commence_flag = FALSE;
	  f_nit_commence_flag = FALSE;
	  f_sdt_commence_flag = FALSE;
	  #ifdef XTVSER_CONFIG_PROJECT_MOR
	  APISetLocalTimeOffsetSeconds((offset_minutes*60));
	  #endif
      status = MWARE_UpdateServiceList(&max_services);
	//status = MWARE_GetNumberOfServices(&total_number_of_services);

  	  	
	SVLinit = XTRUE;
	status=MWARE_GetFirstService( &service_ref);
	status=MWARE_GetServiceType(&service_ref,&servicetype);

	do{
	droid_channel_set[i]=service_ref.channel_key;
	droid_channel_servicetype[i]=servicetype;
	printf("channel_key =%d service_type=%d\n",service_ref.channel_key,servicetype);
	status=MWARE_GetNextService( &service_ref);
	status=MWARE_GetServiceType(&service_ref,&servicetype);	
	i++;
	}while(i<total_number_of_services);

	}
	return X_OK;
}

XSTATUS MWARE_GetChannelList(DROID_CHANNEL_SET *channel_list,int *num_sd,int *num_hd,int *num_others)
{
	int i=0;
	int channel_index_sd=0;
	int channel_index_hd=0;
	int channel_others=0;
	
	for(i=0;i<=DROID_MAX_CHANNEL_SET;i++)
		{
	if (droid_channel_set[i]!=110 && droid_channel_set[i]!=111)//vhannel 110 and 111 not working in EVO CI DBS
		{
	switch(droid_channel_servicetype[i] )
	{
	case SRVC_TYPE_DIGITAL_TV:
		channel_list->channels_sd[channel_index_sd]=droid_channel_set[i];
		printf("SD channel_key =%d \n",	channel_list->channels_sd[channel_index_sd]);
		channel_index_sd++;
		break;

	case SRVC_TYPE_AVC_HD_DIGITAL_TV:
		channel_list->channels_hd[channel_index_hd]=droid_channel_set[i];
		printf("HD channel_key =%d \n",	channel_list->channels_hd[channel_index_hd]);
		channel_index_hd++;
		break;
	
	default:
		channel_list->channels_others[channel_others]=droid_channel_set[i];
		channel_others++;
		break;
	}
	}

		}

	
	return X_OK;

}
/*===========================================================================*/
XSTATUS MWARE_UpdateServiceList (int * max_services)  
/*!<
  \Description: 
  \Parameters:           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ;
	int i;
	SERVICE_REF temp;
	status = MWARE_CommenceSITableEnquiry (f_global_si_table);

	memset(&temp,0,sizeof(SERVICE_REF));

	if (status != XSTATUS_OK){
		MWARE_FinishSITableEnquiry(f_global_si_table);
	}

	 status = MWARE_GetNumberOfServices(&total_number_of_services);
	 if (*max_services > total_number_of_services){
		 *max_services = total_number_of_services;
	 }

    //TODO: We have to fix this. Code should not be project specific
	for (i=0; i<total_number_of_services; i++){
	//	status = APIServiceRef(SRVC_TYPE_NDS_ALL_TYPES, i, &(array_of_services[i]));
	//	status = APIServiceRef(SRVC_TYPE_NDS_ALL_TYPES, i, &(array_of_services[i]));
		status = APIBouquetServiceRef(SRVC_TYPE_NDS_ALL_TYPES, card_bouquet_id, i, &(array_of_services[i]));
	/*  Required for Viasat India*/
	/*	status = APIBouquetServiceRef(SRVC_TYPE_NDS_ALL_TYPES, card_bouquet_id, i, &(array_of_services[i]));*/
	
	/*  Required for Viasat India*/
	/*	status = APIBouquetServiceRef(SRVC_TYPE_NDS_ALL_TYPES, card_bouquet_id, i, &(array_of_services[i]));*/
	
		if(status != OK) {
				//XAPP_Debug(XSTATUS_ERROR,"MWARE_UpdateServiceList: APIBouquetServiceRef() failed! status [%d]\n", status);
		}else{
			//XAPP_Debug(XSTATUS_OK,"MWARE_UpdateServiceList: APIBouquetServiceRef() original_network_id [%d], service_id [%d], transport_stream_id [%d] \n", array_of_services[i].original_network_id, array_of_services[i].service_id, array_of_services[i].transport_stream_id);
			}	 
	}//for
		
	 status = APICommenceScheduleOrder();
    // XAPP_Debug(status,"MWARE_UpdateServiceList: APICommenceScheduleOrder() returned status [%d]\n", status);
		 
	 if (status == OK){
		 for (i=0; i<total_number_of_services; i++){
			 status = APIEnableEitService( &array_of_services[i], EIT_SCHED);
			// XAPP_Debug(status,"MWARE_UpdateServiceList: APIEnableEitService() returned status [%d]\n", status);	 
	}
	 }
   	 
	  status = APIFinishScheduleOrder();
	  //XAPP_Debug(status,"MWARE_UpdateServiceList: APIFinishScheduleOrder() returned status [%d]\n", status);


   status = MWARE_FinishSITableEnquiry(f_global_si_table);
   	if (status != XSTATUS_OK){
		//JU@NDS to add retry code!!!!!!!
	}
	return X_OK;
}


/*============================================================================*/
XSTATUS MWARE_GetNumberOfServices ( _out_ XUSHORT *num_of_services )
{
	XSTATUS status;
//JU@NDS for MOR: should be changed!! we need to call APICommenceBouquetEnquiry before or to call only together with MWARE_CommenceSITableEnquiry
	 switch (f_global_si_table)  
        {
            case BAT:
               status = APINumBouquetServices(SRVC_TYPE_NDS_ALL_TYPES, card_bouquet_id, &total_number_of_services);
		//	   XAPP_Debug(status,"MWARE_GetNumberOfServices: APINumBouquetServices () for card_bouquet_id [%x] total_number_of_services [%d] status [%d]\n", card_bouquet_id, total_number_of_services, status);			 
               break;
            
            case NIT:
               //status = APINumNetworkServices(SRVC_TYPE_NDS_ALL_TYPES, &total_number_of_services);
			//   XAPP_Debug(status,"MWARE_GetNumberOfServices: APINumNetworkServices () total_number_of_services [%d] status [%d]\n", total_number_of_services, status);	
               break;
            
            case SDT:
               status = APINumServices(SRVC_TYPE_NDS_ALL_TYPES, &total_number_of_services);
			  //  XAPP_Debug(status,"MWARE_GetNumberOfServices: APINumServices () total_number_of_services [%d] status [%d]\n", total_number_of_services, status);	
               break;
	     default:
               break;
        }

	*num_of_services = (XUSHORT)total_number_of_services;

	return status;
}


/*============================================================================*/
XSTATUS MWARE_GetFirstService( _out_ MWARE_SERVICE_REF	 *service_ref	 )
{
    SERVICE_REF	core_service_ref;
    STATUS			status = XSTATUS_ERROR;
	USHORT     channel = 0;


//JU@NDS: 

	if (total_number_of_services <= 0){
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetFirstService: there is no the first service due to the number of services = [%d] ", total_number_of_services);
		return XSTATUS_ERROR;
	}
    
    svc_index                    = FIRST_INDEX;
    service_ref->network_id	= array_of_services[svc_index].original_network_id;
	service_ref->transport_id	= array_of_services[svc_index].transport_stream_id;
	service_ref->service_id		= array_of_services[svc_index].service_id;
    //service_ref->channel_key   = array_of_services[svc_index].service_id;
   status = APIServiceRefToPseudoCh(&array_of_services[svc_index],&channel, f_global_si_table);

   if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetFirstService: APIServiceRefToPseudoCh() failed! status [%d]\n", status);
		service_ref->channel_key = 0;
		return (XSTATUS)status;
	}

   service_ref->channel_key = channel;

    return X_OK;
}
/*============================================================================*/
XSTATUS MWARE_GetNextService( _out_ MWARE_SERVICE_REF	 *service_ref	 )
{
    SERVICE_REF	core_service_ref;
    STATUS			status;
	USHORT			channel;
	XUCHAR				serviceName[100];

	status = X_OK;


	svc_index++ ;// svc_index = 0 we get by calling MWARE_GetFirstService
	//if (svc_index >= total_number_of_services-1) 
	if (svc_index >= total_number_of_services)//in order to get the last service
	{    
		//WE need to decide what to do in this case!!!!
		svc_index = 0;
	}

    service_ref->network_id	= array_of_services[svc_index].original_network_id;
	service_ref->transport_id	= array_of_services[svc_index].transport_stream_id;
	service_ref->service_id		= array_of_services[svc_index].service_id;

   status = APIServiceRefToPseudoCh(&array_of_services[svc_index],&channel, f_global_si_table);

   if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetNextService: APIServiceRefToPseudoCh() failed! status [%d]\n", status);
		service_ref->channel_key = 0;
		return (XSTATUS)status;
	}

   service_ref->channel_key = channel;

    return X_OK;
}



/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetChannelByIndex(_in_  int index ,
								_out_ MWARE_SERVICE_REF	 *service_ref)
/*!<
  \Description: This function gets the next service, starting from 1, 
				each call increases the service index.
  \Parameters: 			   
	  \- service_ref : out - the next channel's service ref
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{   
	//JU@NDS for MOR: to implement!!!!!!!!!!!

	return XSTATUS_ERROR;	
}

/*============================================================================*/

/*TODO: JU@NDS should be changed to XUSHORT for channel but there are a few places that should be updated curefully!!!!*/
XSTATUS MWARE_ServiceToChannel( _in_ MWARE_SERVICE_REF	 *service_ref,
                              _out_ XUSHORT *channel_num)
{
    SERVICE_REF	core_service_ref;
	//JU@NDS: from type.h (instead of CHANNEL_NUMBER)
    STATUS			status;
	USHORT channel;
	status = XSTATUS_OK;

    core_service_ref.original_network_id=(USHORT)service_ref->network_id;
	core_service_ref.transport_stream_id=(USHORT)service_ref->transport_id;
	core_service_ref.service_id=service_ref->service_id;
    
	
	//JU@NDS - what should be instead of ALL_APG_LIST??
	status=APIServiceRefToPseudoCh(&core_service_ref, &channel,BAT); 
	

    if(status != OK) {
//		XAPP_Debug(XSTATUS_ERROR,"MWARE_ServiceToChannel: APIServiceRefToPseudoCh() failed! status [%d]\n", status);
		//TODO: JU@NDS workaround: I assume that service_ref->channel_key=service_ref->service_id - it is not correct for MOR india stream!!!
		*channel_num=(XULONG)service_ref->channel_key;
		return (XSTATUS)status;
	}

	*channel_num=(XULONG)channel;
	//XAPP_Debug (status, "MWARE_ServiceToChannel: APIServiceRefToPseudoCh channel [%d]", *channel_num);

    return X_OK;
}

/*============================================================================*/
XSTATUS MWARE_GetServiceRef ( _in_	XUSHORT				channel, 
							  _out_	MWARE_SERVICE_REF	*serviceRef )
{
	STATUS		status;
	SERVICE_REF	core_service_ref;
	USHORT core_channel;

	core_channel = (USHORT)channel;
   
	status = APIPseudoChToServiceRef( core_channel, &core_service_ref, BAT /* Table */ );
	if(status != OK) {
	//	XAPP_Debug(XSTATUS_ERROR,"MWARE_GetServiceRef: APIPseudoChToServiceRef() for channel [%d] failed! status = %d", channel, status);
		return (XSTATUS)status;
	}

	serviceRef->network_id		= core_service_ref.original_network_id;
	serviceRef->transport_id	= core_service_ref.transport_stream_id;
	serviceRef->service_id		= core_service_ref.service_id;
	serviceRef->channel_key		= core_channel;

//   XAPP_Debug(XSTATUS_OK,"MWARE_GetServiceRef: network_id [%d], transport_id [%d], service_id [%d], channel_key [%d] for channel [%d]", serviceRef->network_id, serviceRef->transport_id, serviceRef->service_id, serviceRef->channel_key, channel);
	return X_OK;
}

/*============================================================================*/
XSTATUS MWARE_GetServiceName ( _in_	MWARE_SERVICE_REF	*serviceRef,
							  _out_	XUCHAR				*serviceName )
{
	STATUS		status;
	SERVICE_REF	core_service_ref;

	core_service_ref.original_network_id  = (USHORT)serviceRef->network_id;
	core_service_ref.transport_stream_id  = (USHORT)serviceRef->transport_id;
	core_service_ref.service_id			= (USHORT)serviceRef->service_id;

	status = APIServiceName( &core_service_ref, serviceName, MAX_SERVICE_NAME);
	if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetServiceName: APIServiceName() failed! status = %d\n", status);
		//strcpy_s(serviceName, MAX_SERVICE_NAME, "channel");
		return (XSTATUS)status;
	}
	//JU@NDS for MOR: way in this place??? may be we need to get length of name?
	serviceName[MAX_SERVICE_NAME-1] = '\0';

//	XAPP_Debug(XSTATUS_OK,"MWARE_GetServiceName: service name [%s]", serviceName);
	return X_OK;
}
/*============================================================================*/
XSTATUS MWARE_GetServiceType ( _in_	MWARE_SERVICE_REF	*serviceRef,
							  _out_	XUSHORT				*serviceType )
/*!<
  \Description: This function returns the service's type.
  \Parameters: 			   
	  \- serviceRef : in - the service ref to get its type
	  \- serviceType : out - the service type 	  
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	STATUS		status;
	SERVICE_REF	core_service_ref;
	UBYTE temp_serviceType;


	core_service_ref.original_network_id  = (XUSHORT)serviceRef->network_id;
	core_service_ref.transport_stream_id  = (XUSHORT)serviceRef->transport_id;
	core_service_ref.service_id			= serviceRef->service_id;

//	status = APIBouquetServiceType(card_bouquet_id, &core_service_ref, &temp_serviceType);
	status = APIServiceType(&core_service_ref, &temp_serviceType);
   // *serviceType = (USHORT)temp_serviceType;


	if(status != OK) {
		XAPP_Debug(XSTATUS_ERROR,"MWARE_GetServiceType: APIServiceType() failed! status = %d\n", status);
		*serviceType = 0;
		return (XSTATUS)status; 
	}
	
	 *serviceType = (XUSHORT)temp_serviceType;
	//XAPP_Debug(XSTATUS_OK,"MWARE_GetServiceType: serviceType [%d]", *serviceType);
	return X_OK;
}


/****************************/
/* Event info operations	*/
/****************************/
/*============================================================================*/
XSTATUS MWARE_GetEventInfo (  _in_	MWARE_SERVICE_REF	*serviceRef,
							  _in_	MWARE_TIME			*timeToGet,
							  _in_	MWARE_PF			presentFollowing,
							  _out_	MWARE_EVENT_INFO	*eventInfo )
{

	STATUS					status;
	NDS_TIME				nds_time;
	SERVICE_REF				core_service_ref;
	//JU@NDS 
	DVB_EVENT_REF			dvb_event_ref;
    GENRE_SCH_GRID_EVENT    grid_event;
	struct tm				ansi_time;
	int max_events=1;
	int i=0;
	EXTENDED_EVENT_INFO event_ext_info;
	UBYTE                   event_title[MAX_EVENT_NAME_SIZE + 1];
    UBYTE                   event_synposis[SYNOPSIS_MAX_SIZE + 1];
	UBYTE                   event_name[MAX_EVENT_NAME_SIZE + 1];

	event_name[0]='\0';
	event_title[0]='\0';
	event_synposis[0]='\0';

	core_service_ref.original_network_id  = (XUSHORT)serviceRef->network_id;
	core_service_ref.transport_stream_id  = (XUSHORT)serviceRef->transport_id;
	core_service_ref.service_id			= serviceRef->service_id;

	eventInfo->startTime.milli	= 0;
	eventInfo->startTime.time = 0;
   	memset(eventInfo->eventName,0,MAX_EVENT_NAME); /* clean the memory */
    eventInfo->duration = 0 ;
	eventInfo->eventId = 0;

	status = APIAnsiTimeTypeToNdsTime(&timeToGet->time, &nds_time);
	if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetEventInfo: APIAnsiTimeTypeToNdsTime() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

	 grid_event.event_start_time = nds_time.mutc;
     grid_event.event_start_day = nds_time.mjd;
     grid_event.event_name	= event_name;
	 //grid_event.event_name	= NULL;
     grid_event.event_duration = 0 ;
	 grid_event.event_genre = 0;
	 grid_event.event_rating = 0;
	  grid_event.event_content = 0;

	 do{
		max_events=1;  //JU@NDS  &max_events should be in\out in XRPC if it 0 in return - should to try again
		//status = APISchEventServiceGroup(&core_service_ref, (UBYTE)0,MAX_EVENT_NAME_SIZE, &grid_event, &max_events, FALSE);
		 //XAPP_Debug(XSTATUS_OK,"MWARE_GetEventInfo: APISchEventServiceGroup() succeeded after %d times, event id [%d], event duration [%d] event name [%s]\n", i, grid_event.event_id, grid_event.event_duration,grid_event.event_name);
		// status = APISchEventServiceGroup(&core_service_ref, (UBYTE)0, (UBYTE)0, &grid_event, &max_events, FALSE);
		status = APISchGetEventInfoByTime(&core_service_ref, (UBYTE)0, MAX_EVENT_NAME_SIZE, &grid_event);
		//XAPP_Delay(10);
		i++;
		}while(status!=0);  //JU@NSD to try 30 times every 1 sec: max timeout 10 sec

	if((status != OK)&&(status != 0XFFFF)&&(status != 0xFFFA)) {
		XAPP_Debug(XSTATUS_ERROR,"MWARE_GetEventInfo: APISchGetEventInfoByTime() failed! status = %d\n", status);
	  	return XSTATUS_OK;
		//return (XSTATUS)status;
	}

	 XAPP_Debug(XSTATUS_OK,"MWARE_GetEventInfo: APISchGetEventInfoByTime() succeeded after %d times, event id [%d], event duration [%d] event name [%s]\n", i, grid_event.event_id, grid_event.event_duration,grid_event.event_name);
     //JU@NDS doesn't exist 
	 //  status = APIFinishScheduleEnquiry(core_service_ref);

	   eventInfo->duration = grid_event.event_duration ;
	   eventInfo->eventId = grid_event.event_id;

	dvb_event_ref.event_id = eventInfo->eventId;
	 dvb_event_ref.original_network_id =core_service_ref.original_network_id;
	 dvb_event_ref.service_id = core_service_ref.service_id;
	 dvb_event_ref.transport_stream_id = core_service_ref.transport_stream_id;
	//JU@NDS may be to use it?????
	 // APISchGetEventInfoByEventId

	event_ext_info.event_title = event_title;
    event_ext_info.event_title_length = MAX_EVENT_NAME_SIZE;
    event_ext_info.event_synopsis = event_synposis;
    event_ext_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;

	   if ((eventInfo->eventId == 0)||(eventInfo->eventId == 0xFFFF)){
			strcpy(&(eventInfo->eventName),"INVALID EVENT");
	   }else{
			//status = APISchGetEventInfoByEventId(&dvb_event_ref, &grid_event);
		//	status = APIGetExtendedEventInfo(&core_service_ref, dvb_event_ref.event_id , &event_ext_info);
			//JU@NDS workaround. To remove after!!!
		//	strcpy(&(eventInfo->eventName),"EVENT");
			//TODO: JU@NDS to handle "garbage" event_name!!
		     strcpy(eventInfo->eventName,grid_event.event_name);
	   }

/*to convert start time */
	nds_time.mutc=grid_event.event_start_time;
    nds_time.mjd= grid_event.event_start_day;

	status = APINdsTimeToAnsiTimeType(&nds_time, &eventInfo->startTime.time);
	if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetEventInfo: APINdsTimeToAnsiTimeType() failed! status [%d]\n", status);
		return (XSTATUS)status;
	}

	status = APIConvertNdsTimeToAnsiTime(&grid_event.event_start_time, &ansi_time);
	if(status != OK) {
		strcpy(eventInfo->startTimeStr, "unknown");
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetEventInfo: APIConvertNdsTimeToAnsiTime() failed! status [%d]\n", status);
		return (XSTATUS)status;
	}
	sprintf(eventInfo->startTimeStr, "%02d:%02d:%02d  %02d/%02d/%02d",	
							ansi_time.tm_hour, ansi_time.tm_min, ansi_time.tm_sec,
							ansi_time.tm_mday, ansi_time.tm_mon, ansi_time.tm_year+1900);

return XSTATUS_OK;

	
}



/****************************/
/* Utility operations		*/
/****************************/
/*============================================================================*/
XSTATUS MWARE_GetCurrentTime ( _out_ MWARE_TIME *currentTime )
{
	STATUS		status;
	NDS_TIME	nds_time;
	time_t time_status;
	time_t pc_time;
	//JU@NDS to remove after test
	MWARE_TIME temp;

	//JU@NDS to decide what to use. APIGetLocalNdsCurrentTime didn't work but the other projects use in this function call to local time
	//Now stream of MOR it is GMT time therefor it is coordinates OK with the XAPP code
	status = APIGetUtcNdsCurrentTime(&nds_time);
	//status = APIGetLocalNdsCurrentTime(&nds_time);
	if(status != OK) {
		pc_time = time(&time_status);
		currentTime->time = pc_time;
		currentTime->milli = 0;
		//XAPP_Debug ( XSTATUS_OK, "PC time %d",currentTime->time) ;
	
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetCurrentTime: APIGetUtcNdsCurrentTime() failed! status [%d]\n", status);
		return (XSTATUS)status;
	}
//AG@NDS: need to find the matching core 4.0 API
	status = APINdsTimeToAnsiTimeType(&nds_time, &currentTime->time);
	if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetCurrentTime: APINdsTimeToAnsiTimeType() failed! status [%d]\n", status);
		return (XSTATUS)status;
	}

	currentTime->milli = 0;
	//TODO: JU@NDS to remove this print form all calling functions and open here 
	//XAPP_Debug ( XSTATUS_OK, "MWARE_GetCurrentTime: current_time [%d]", currentTime->time) ;
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeGMT(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi time(GMT).
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/

{
//JU@NDS for MOR : to implement correctly!!!!!!!!!!!!!!!!!!!!!!
	STATUS	status = XSTATUS_OK;
	NDS_TIME  nds_time;

	status = APIAnsiTimeTypeToNdsTime(&mw_time->time, &nds_time);

    if(XSTATUS_OK == status)
	{
		status = APIConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
	}
	
	return status;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeLocal(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi local time.
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{

	STATUS	status = XSTATUS_OK;
	NDS_TIME  nds_time;

	status = APIAnsiTimeTypeToNdsTime(&mw_time->time, &nds_time);
    if(XSTATUS_OK == status)
	{
//JU@NDS I implemented this function in our code
//We can't make XRPC generation on this function due to error
		status = APIConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
	}
	
	return status;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetLiveService ( _out_ XUSHORT	*service_id )
/*!<
  \Description:
  \Parameters: service_id
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	  XSTATUS status;
	  SERVICE_STATUS serv_status;
	  SERVICE_REF  core_service_ref;
	  	int			dest=0 ;
	XCONNECTION live_connection ; 	
	XLOCATOR	xdec;
	//TODO: JU@NDS to change after to XUSORT
	XULONG channel_num = 0;
	MWARE_SERVICE_REF service_ref;

    //status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeContext(dest, &xdec); 
	
	status = XPVR_GetLiveXconnection ( &xdec, &live_connection ) ;

    status = APICurrentServiceStatus(&core_service_ref, &serv_status, live_connection);

	if (status != XSTATUS_OK){
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetLiveService: APICurrentServiceStatus() fieled with status [%d]\n", status);
		return status;
	}


	service_ref.transport_id = (XUCHAR)core_service_ref.transport_stream_id;
	service_ref.network_id = (XUSHORT)core_service_ref.original_network_id;
	service_ref.service_id = (XUSHORT)core_service_ref.service_id;
	service_ref.channel_key = 0;
 
	status = MWARE_ServiceToChannel(&service_ref, &channel_num);
   
    if (status != XSTATUS_OK)
	{
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetLiveService: MWARE_ServiceToChannel() fieled with status [%d]\n", status);
	}

	*service_id = channel_num;

	//XAPP_Debug(XSTATUS_OK,"MWARE_GetLiveService: service_id [%d]\n", *service_id);
	///XAPP_Debug(XSTATUS_OK,"the same CHANNEL_NUM =%d",*service_id);

	return XSTATUS_OK;
}

/*********************************/
XSTATUS MWARE_Close ( void )
{
	XSTATUS status ;
	int i;

if (SVLinit==XTRUE){ //there was MWARE_Init()
	status = MWARE_CommenceSITableEnquiry (f_global_si_table);

	if (status != XSTATUS_OK){
		MWARE_FinishSITableEnquiry(f_global_si_table);
	}

	 status = MWARE_GetNumberOfServices(&total_number_of_services);

	 status = APICommenceScheduleOrder();
     //XAPP_Debug(status,"MWARE_Close: APICommenceScheduleOrder() returned status [%d]\n", status);
	 
	 if (status == OK){
		for (i=0; i<total_number_of_services; i++){
			status = APIBouquetServiceRef(SRVC_TYPE_NDS_ALL_TYPES, card_bouquet_id, i, &array_of_services[i]);
			 if(status != OK) {
				//XAPP_Debug(XSTATUS_ERROR,"MWARE_Close: APIBouquetServiceRef() failed! status [%d]\n", status);
			}
			 status = APIDisableEitService( &array_of_services[i], EIT_SCHED);
			// XAPP_Debug(status,"MWARE_Close: APIDisableEitService() returned status [%d]\n", status);
		}

		 status = APIFinishScheduleOrder();
		// XAPP_Debug(status,"MWARE_Close: APIFinishScheduleOrder() returned status [%d]\n", status);
	 }

   status = MWARE_FinishSITableEnquiry(f_global_si_table);
   	if (status != XSTATUS_OK){
		//TODO : JU@NDS to add retry code!!!!!!!
	}
	SVLinit = XFALSE;
	}

  //  XAPP_Debug(XSTATUS_OK,"MWARE_Close finished\n");
	return X_OK;
}


/**********************************/
XSTATUS MWARE_IsEventPPV (  _in_	MWARE_SERVICE_REF	*serviceRef,
						 _in_	MWARE_TIME			*timeToGet,
						 _in_	MWARE_PF			presentFollowing,
						 _out_	XBOOL				*isPPV)
{
	*isPPV = XFALSE;
	return X_OK;
}


/*===========================================================================*/
XSTATUS MWARE_GetLogicalChannelId( _in_	MWARE_SERVICE_REF	*serviceRef,
								   _out_	int					*logicalChannelId )
/*!<
  \Description: returns the logical channel id of the given service
  \Parameters: 
      \- serviceRef : MWARE_SERVICE_REF	of the service to find its' logical channel id
      \- logical_channel_id : 
  \Returns: 
	  \- XSTATUS_OK if everything succeed
	  \- XSTATUS_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	//JU@NDS for MOR: to implement it!!!!!!!!!
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetEpgService ( _out_ XUSHORT	*channel_num )
/*!<
  \Description: 
  \Parameters: 
		\- channel_num
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	return X_OK;

}

XSTATUS MWARE_ConvertAnsiTimetoNDStime(_in_ unsigned long  int ansi_time,struct tm *ansi_tm)
{

STATUS	status = XSTATUS_OK;
NDS_TIME  nds_time;
status = APIAnsiTimeTypeToNdsTime(&ansi_time, &nds_time);	
//status = APIConvertNdsTimeToAnsiTime(&nds_time, (struct tm *)ansi_tm);
return status;
}

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)

#include <stdio.h>
#include <string.h>
#include <time.h>
typedef struct tm tm;
#include "XtvTypes.h"
#include "Middleware.h"


#define FIRSTJAN1900 (15020) /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)

static const USHORT rtc_mthday[] = 
  { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

typedef struct
{
    UBYTE sec;
    UBYTE min;
    UBYTE hour;
} RTC_TIME;

static void MjdToYMDWDYD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day, UBYTE *weekday, USHORT *yearday)
{
    USHORT temp, temp2;
    USHORT tmpmjd=mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;        /* adjust to make things easier */

    temp = (USHORT)(tmpmjd / FOURYEARS);
    tmpmjd -= (USHORT)(temp * FOURYEARS);

    if ((*year = tmpmjd/365) > 3) 
    {
      *year = 3;
    }

    tmpmjd = (USHORT)(tmpmjd - (*year * 365));

    *year += (USHORT)(temp * 4);

    for (temp = 0; temp < 12; temp++)
    {
        if (tmpmjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            tmpmjd -= rtc_mthday[temp];
        }
    }

    *day = (UBYTE)(tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((UBYTE)temp - 1);

    *weekday  = ((mjd + 2) %7) + 1; /* calculate wday */
                                      /* this is calculated using the DVB */
                                      /* spec Annex C formulae */
                                      /* NB: the DVB spec states wday */
                                      /* to be between 1 and 7, and ANSI spec */
                                      /* between 0 and 6 */
    if( *weekday == 7 )
    {
        *weekday = 0; /* ANSI states Sunday as 0, not seven as in DVB spec */
    }    
 
    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */
    
    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (USHORT)( ((*year - 1) * 36525) / 100 );
    temp2 = (USHORT)( ((1 + 1 + (1 * 12)) * 306001) / 10000 );
    temp = temp + 14956 + 1 + temp2;

    *yearday = (USHORT)(mjd - temp);
}

STATUS XAPP_APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{                      
    USHORT year;
    UBYTE  month;
    UBYTE  day;
    UBYTE  wday;
    USHORT yday;

    ansi_time->tm_sec = (UBYTE) (nds_time->mutc % 60);				/*changes time*/
    ansi_time->tm_min = (UBYTE) ((nds_time->mutc %3600) / 60);
    ansi_time->tm_hour = (UBYTE) (nds_time->mutc / 3600);

    /* calculate year/month/day/weekday/yearday from mjd */
    MjdToYMDWDYD (nds_time->mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon  = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1; /* -1 indicates information not available */

    return (OK);
}

/*============================================================================*/
XSTATUS MWARE_GetNumberOfServices ( _out_ XUSHORT *numOfServices )
{
	XSTATUS status;

    status = APIGetChannelListSize(ALL_APG_LIST, numOfServices);
	if(status != OK) {
		printf("MWARE_GetNumberOfServices: APINumServices() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

	return X_OK;
}



/*Added by NA@ndsIsrael.com ...*/
/*============================================================================*/
XSTATUS MWARE_GetFirstService( _out_ MWARE_SERVICE_REF	 *service_ref	 )
{
    SERVICE_REF		coreServiceRef;
    STATUS			status;
	XULONG			ch_num = 0;

    status=APIFindClosestChannelRef (0, &coreServiceRef, ALL_APG_LIST);
    if(status != OK) {
		printf("MWARE_GetFirstService: APIFindClosestChannelRef() failed! status = %d\n", status);
		return (XSTATUS)status;
	}
    
    service_ref->network_id	= coreServiceRef.original_network_id;
	service_ref->transport_id	= coreServiceRef.transport_stream_id;
	service_ref->service_id		= coreServiceRef.service_id;
	MWARE_ServiceToChannel(service_ref, &ch_num);
	service_ref->channel_key = (XUSHORT)(ch_num>>16);

    return X_OK;
}
/*============================================================================*/
XSTATUS MWARE_GetNextService( _out_ MWARE_SERVICE_REF	 *service_ref	 )
{
    SERVICE_REF	coreServiceRef;
    STATUS		status;
	XULONG		ch_num = 0;

    status=APINextPseudoChRef (&coreServiceRef);
    if(status != OK) {
		printf("MWARE_GetNextService: APINextPseudoChRef() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

   service_ref->network_id		= coreServiceRef.original_network_id;
	service_ref->transport_id	= coreServiceRef.transport_stream_id;
	service_ref->service_id		= coreServiceRef.service_id;  
	MWARE_ServiceToChannel(service_ref, &ch_num);
	service_ref->channel_key = (XUSHORT)(ch_num>>16);

    return X_OK;
}
/*============================================================================*/
XSTATUS MWARE_ServiceToChannel( _in_ MWARE_SERVICE_REF	 *service_ref,
                              _out_ XUSHORT	*channel_num)
{
    SERVICE_REF	coreServiceRef;
    CHANNEL_NUMBER	channel;
    STATUS			status;

    coreServiceRef.original_network_id=(unsigned short)service_ref->network_id;
	coreServiceRef.transport_stream_id=(unsigned char)service_ref->transport_id;
	coreServiceRef.service_id=service_ref->service_id;
    status=APIServiceRefToPseudoCh(&coreServiceRef,&channel,ALL_APG_LIST);
    if(status != OK) {
		printf("MWARE_ServiceToChannel: APIServiceRefToPseudoCh() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

    *channel_num=channel;

    return X_OK;
}
/*... End of adding*/

struct _CH_NUM{
	XUSHORT major;
	XUSHORT minor;
} CH_NUM;
/*============================================================================*/
XSTATUS MWARE_GetServiceRef ( _in_	XUSHORT				channel, 
							  _out_	MWARE_SERVICE_REF	*serviceRef )
{
	STATUS		status;
	SERVICE_REF	coreServiceRef;
	XUSHORT minor = 65535;
	XULONG ch, ch_num;

	ch	=(XULONG)	(((XULONG)(channel<<16)&0xFFFF0000L) +
							(XULONG)minor);

	status = APIPseudoChToServiceRef( ch, &coreServiceRef, 0 /* Table */ );
	if(status != OK) {
		printf("MWARE_GetServiceRef: APIPseudoChToServiceRef() failed! status = %d\n", status);
		return (XSTATUS)status;
	}
	serviceRef->network_id		= (XUSHORT) coreServiceRef.original_network_id;
	serviceRef->transport_id	= (XUCHAR) coreServiceRef.transport_stream_id;
	serviceRef->service_id		= (XUSHORT) coreServiceRef.service_id;
	/* build back the ulong*/
	MWARE_ServiceToChannel(serviceRef, &ch_num);
	serviceRef->channel_key = (XUSHORT)(ch_num>>16);

	return X_OK;
}

/*============================================================================*/
XSTATUS MWARE_GetServiceName ( _in_	MWARE_SERVICE_REF	*serviceRef,
							  _out_	XUCHAR				*serviceName )
{
	STATUS		status;
	SERVICE_REF	coreServiceRef;

	coreServiceRef.original_network_id  = (XUCHAR)serviceRef->network_id;
	coreServiceRef.transport_stream_id  = (XUCHAR)serviceRef->transport_id;
	coreServiceRef.service_id			= serviceRef->service_id;

	status = APIServiceName( &coreServiceRef, serviceName, MAX_SERVICE_NAME);
	if(status != OK) {
		printf("MWARE_GetServiceName: APIServiceName() failed! status = %d\n", status);
		return (XSTATUS)status;
	}
	serviceName[MAX_SERVICE_NAME-1] = '\0';

	return X_OK;
}


/****************************/
/* Event info operations	*/
/****************************/
/*============================================================================*/
XSTATUS MWARE_GetEventInfo (  _in_	MWARE_SERVICE_REF	*serviceRef,
							  _in_	MWARE_TIME			*timeToGet,
							  _in_	MWARE_PF			presentFollowing,
							  _out_	MWARE_EVENT_INFO	*eventInfo )
{
	STATUS					status;
	GENRE_SCH_GRID_EVENT	gridEvent;
	NDS_TIME				ndsTime;
	SERVICE_REF				coreServiceRef;
	struct tm				ansiTime;

	coreServiceRef.original_network_id  = (XUCHAR)serviceRef->network_id;
	coreServiceRef.transport_stream_id  = (XUCHAR)serviceRef->transport_id;
	coreServiceRef.service_id			= serviceRef->service_id;

	/* Convert time to NDS_TIME for Core fuctions */
	status = APIAnsiTimeTypeToNdsTime(&timeToGet->time, &ndsTime);
	if(status != OK) {
		printf("MWARE_GetEventInfo: APIAnsiTimeTypeToNdsTime() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

	/* Initialize the event structure */
/*
	gridEvent.event_start_day	= ndsTime.mjd;
	gridEvent.event_start_time	= ndsTime.mutc;
	gridEvent.event_duration	= 0;
	gridEvent.event.event_ref.prog_object_id = 0;
	gridEvent.event.event_ref.start_time	 = 0/ *ndsTime.mutc* /
	gridEvent.event.event_ref.event_index	 = 0;
	gridEvent.event.service_ref.service_id			= coreServiceRef.service_id;
	gridEvent.event.service_ref.transport_stream_id	= coreServiceRef.transport_stream_id;
	gridEvent.event.service_ref.original_network_id	= coreServiceRef.original_network_id;
	gridEvent.event_genre	= 0;
	gridEvent.event_content	= 0;
	gridEvent.event_rating	= 0;
    gridEvent.event_name	= eventInfo->eventName;
	gridEvent.apg_event_rating.type		= 0;
	gridEvent.apg_event_rating.value	= 0;
	gridEvent.apg_event_rating.flags	= 0;
	gridEvent.gap_indicator	= 0;
	gridEvent.is_ppv		= 0;
*/
     gridEvent.event_start_time = ndsTime.mutc;
     gridEvent.event_start_day = ndsTime.mjd;
     gridEvent.event_name	= NULL;
     gridEvent.event_duration = 0 ;

	/* Get the event */
	status = APISchGetEventInfoByTime(&coreServiceRef, (UBYTE)presentFollowing, (UBYTE)MAX_EVENT_NAME, &gridEvent);
	if((status != OK)&&(status != 0XFFFF)&&(status != 0xFFFA)) {
		printf("MWARE_GetEventInfo: APISchGetEventInfoByTime() failed! status = %X\n", status);
		return (XSTATUS)status;
	}

/* this is copied from TestPSC - Peter, Jan. 03, 2005 */

	if((XSTATUS_OK == status)||(65530 == status)) // 65530 == 0xFFFA - invalid parameter. TestPSC ignores this error.
	{
		/*DATA HAS BEEN ACQUIRED*/
		memset(eventInfo->eventName,0,MAX_EVENT_NAME); /* clean the memory */
		/* Acquire what's left */
		status = APIPfEventName(&gridEvent.event,
							   (UBYTE*)eventInfo->eventName,
								MAX_EVENT_NAME-1);
	}

/* end TestPSC stealing, Jan 03 2005 */



	/* Convert from Core event structure to the wrapper event structure */
	ndsTime.mjd  = gridEvent.event_start_day; 
	ndsTime.mutc = gridEvent.event_start_time;
	status = APINdsTimeToAnsiTimeType(&ndsTime, &eventInfo->startTime.time);
	if(status != OK) {
		printf("MWARE_GetEventInfo: APINdsTimeToAnsiTimeType() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

	eventInfo->startTime.milli	= 0;
	eventInfo->duration			= gridEvent.event_duration;
	eventInfo->eventId			= (XUSHORT)gridEvent.event.event_ref.prog_object_id;

	/* PYASTREB 07/05/2004 */
	if ((eventInfo->eventId == 0)||(eventInfo->eventId == 0xFFFF))
		strcpy(eventInfo->eventName,"INVALID EVENT");
	/* end PYASTREB */

	status = XAPP_APIConvertNdsTimeToAnsiTime(&ndsTime, &ansiTime);
	if(status != OK) {
		printf("MWARE_GetEventInfo: APIConvertNdsTimeToAnsiTime() failed! status = %d\n", status);
		return (XSTATUS)status;
	}
	sprintf(eventInfo->startTimeStr, "%02d:%02d:%02d  %02d/%02d/%02d",	
							ansiTime.tm_hour, ansiTime.tm_min, ansiTime.tm_sec,
							ansiTime.tm_mday, ansiTime.tm_mon, ansiTime.tm_year+1900);
	
	return X_OK;
}



/****************************/
/* Utility operations		*/
/****************************/
/*============================================================================*/
XSTATUS MWARE_GetCurrentTime ( _out_ MWARE_TIME *currentTime )
{
	STATUS		status;
	NDS_TIME	ndsTime;
    printf("\n MWARE_GetCurrentTime ");
	status = APIGetUtcNdsCurrentTime(&ndsTime);
	if(status != OK) {
		printf("MWARE_GetCurrentTime: APIGetUtcNdsCurrentTime() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

	status = APINdsTimeToAnsiTimeType(&ndsTime, &currentTime->time);
	if(status != OK) {
		printf("MWARE_GetCurrentTime: APINdsTimeToAnsiTimeType() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

	currentTime->milli = 0;

	return X_OK;
}
XSTATUS MWARE_ConvertMwTimeToAnsiTime(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
{
	STATUS	status = XSTATUS_OK;
	NDS_TIME  ndsTime;

	status = APIAnsiTimeTypeToNdsTime(&mw_time->time, &ndsTime);
    if(XSTATUS_OK == status)
	{
	   status = XAPP_APIConvertNdsTimeToAnsiTime(&ndsTime, ansi_time);
	}
	
	return status;
}
/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeLocal(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi local time.
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{

	STATUS	status = XSTATUS_OK;
	NDS_TIME  nds_time;

	status = APIAnsiTimeTypeToNdsTime(&mw_time->time, &nds_time);
    if(XSTATUS_OK == status)
	{
//JU@NDS I implemented this function in our code
//We can't make XRPC generation on this function due to error
		status = XAPP_APIConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
	}
	
	return status;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetLiveService ( _out_ XUSHORT	*service_id )
/*!<
  \Description:
  \Parameters: service_id
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	XSTATUS					status;
	SERVICE_STATUS_STB		serv_status;
	SERVICE_REF				core_service_ref;
	int						dest ;
	XCONNECTION				live_connection ; 	
	XLOCATOR				xdec;
	XULONG					channel;

	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeDecoder(dest, &xdec); 
	
	status = XPVR_GetLiveXconnection ( &xdec, &live_connection ) ;

    status = APICurrentServiceStatus(&core_service_ref, &serv_status, live_connection);

	if (status != XSTATUS_OK){
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetLiveService: APICurrentServiceStatus() fieled with status [%d]\n", status);
		return status;
	}

	status=APIServiceRefToPseudoCh(&core_service_ref,&channel,ALL_APG_LIST);
    if(status != OK) {
		printf("MWARE_ServiceToChannel: APIServiceRefToPseudoCh() failed! status = %d\n", status);
		return (XSTATUS)status;
	}

    *service_id = (XUSHORT) (channel >> 16);
   //JU@NFD to check if we need to call function that returns channel according to service ref!!!!! 
   //*service_id = core_service_ref.service_id;
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeGMT(_in_ MWARE_TIME *mw_time,struct tm *ansi_time)
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi time(GMT).
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/

{
//JU@NDS for MOR : to implement correctly!!!!!!!!!!!!!!!!!!!!!!
	STATUS	status = XSTATUS_OK;
	NDS_TIME  nds_time;

	status = APIAnsiTimeTypeToNdsTime(&mw_time->time, &nds_time);

    if(XSTATUS_OK == status)
	{
		status = XAPP_APIConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
	}
	
	return status;
}
/*===========================================================================*/
XSTATUS MWARE_GetLogicalChannelId( _in_	MWARE_SERVICE_REF	*serviceRef,
								   _out_	int					*logicalChannelId )
/*!<
  \Description: returns the logical channel id of the given service
  \Parameters: 
      \- serviceRef : MWARE_SERVICE_REF	of the service to find its' logical channel id
      \- logical_channel_id : 
  \Returns: 
	  \- XSTATUS_OK if everything succeed
	  \- XSTATUS_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	//JU@NDS for MOR: to implement it!!!!!!!!!
	return X_OK;
}
XSTATUS MWARE_IsEventPPV (  _in_	MWARE_SERVICE_REF	*serviceRef,
						 _in_	MWARE_TIME			*timeToGet,
						 _in_	MWARE_PF			presentFollowing,
						 _out_	XBOOL				*isPPV)
{
	*isPPV = XFALSE;
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetEpgService ( _out_ XUSHORT	*channel_num )
/*!<
  \Description: 
  \Parameters: 
		\- channel_num
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	return X_OK;

}
/*---------------------------------------------------------------------------*/
XSTATUS MWARE_GetChannelByIndex(_in_  int index ,
								_out_ MWARE_SERVICE_REF	 *service_ref)
/*!<
  \Description: This function gets the next service, starting from 1, 
				each call increases the service index.
  \Parameters: 			   
	  \- service_ref : out - the next channel's service ref
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{   
	//IF@NDS for DTV: to implement????

	return XSTATUS_ERROR;	
}
/*============================================================================*/
XSTATUS MWARE_GetServiceType ( _in_	MWARE_SERVICE_REF	*serviceRef,
							  _out_	XUSHORT				*serviceType )
/*!<
  \Description: This function returns the service's type.
  \Parameters: 			   
	  \- serviceRef : in - the service ref to get its type
	  \- serviceType : out - the service type 	  
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{
	STATUS		status;
	SERVICE_REF	core_service_ref;
	UBYTE temp_serviceType;

	core_service_ref.original_network_id  = (USHORT)serviceRef->network_id;
	core_service_ref.transport_stream_id  = (UBYTE)serviceRef->transport_id;
	core_service_ref.service_id			= (ULONG)serviceRef->service_id;

	status = APIServiceType(&core_service_ref, &temp_serviceType);
    *serviceType = (USHORT)temp_serviceType;

	if(status != OK) {
		//XAPP_Debug(XSTATUS_ERROR,"MWARE_GetServiceType: APIServiceType() failed! status = %d\n", status);
		return (XSTATUS)status; 
	}
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
 XSTATUS MWARE_Close ( void )
/*!<
  \Description: This function frees the resources taken related to the Middleware
				Should be called before closing the application
  \Parameters: None
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/
{	
	// TODO: Check if something else is need on DTV
	return X_OK;
}

#endif


