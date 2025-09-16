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

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL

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
static o_sky_tag svl_tag		 = 3000;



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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	siCond = o_svl_get_num_services(svlHandle, &nb_services);

//JU@NDS error code only, I don't think that we need retry code here
	if (siCond == O_SI_OBJECT_TRANSITION){
		XAPP_Debug(X_ERROR, "MW ERR ::>>  o_svl_get_num_services () the service list is in transition.!!!");
		return X_ERROR;
		}
	
	if (siCond != O_SI_OBJECT_AVAILABLE){

	     XAPP_Debug(X_ERROR, "MW ERR ::>>  o_svl_get_num_services () failed returned status [%d ]!!!",siCond);
		return X_ERROR;
		}

  
   /* number of services should not be bigger than permitted or than max value of short */
	if ((nb_services > MAX_SHORT) || (nb_services > MAX_NUM_SERVICE ))
	{
      XAPP_Debug(X_ERROR, "MW ERR ::>> MWARE_GetNumberOfServices() number of services exceeded !!!");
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
	
	
	/* JU@NDS these variables ONLY for calling function o_svl_get_service_info that has two additional parametrs in Core1.1 */
	size_t data_length;
	int  private_data;

	
	if (MWARE_Init() != X_OK)
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	memset(&svcInfo, 0, sizeof(o_svl_service_info));

	//IF@NDS:
        //result = o_svl_get_service_info(svlHandle, FIRST_INDEX, &svcInfo, &data_length, &private_data, &error);
        result = o_svl_get_service_info(svlHandle, FIRST_INDEX, &svcInfo, 0 /*&private_data*/, &data_length , &error);

	
	if ( (result != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
	   XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info");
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

/* JU@NDS these variables ONLY for calling function o_svl_get_service_info that has two additional parametrs in Core1.1 */
	size_t data_length;
	int  private_data;

	if (MWARE_Init() != X_OK)
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	svc_index++ ;
	if (svc_index >= total_number_of_services-1)
	{    
		svc_index = 0;
	}
	
	memset(&svcInfo, 0, sizeof(o_svl_service_info));

/* JU@NDS function of Core1.1 */
//IF@NDS:
//	result = o_svl_get_service_info(svlHandle, svc_index, &svcInfo, &data_length, &private_data, &error);
	result = o_svl_get_service_info(svlHandle, svc_index, &svcInfo,0 /*&private_data*/, &data_length, &error);


	if ( (result != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info");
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


   /* JU@NDS these variables ONLY for calling function o_svl_get_service_info that has two additional parametrs in Core1.1 */

	size_t data_length;
	int  private_data;


	if (MWARE_Init() != X_OK)
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	memset(&svcInfo, 0, sizeof(o_svl_service_info));

/* JU@NDS function of Core1.1 */
//IF@NDS:
//	result = o_svl_get_service_info(svlHandle, index, &svcInfo, &data_length, &private_data, &error);
	result = o_svl_get_service_info(svlHandle, svc_index, &svcInfo,0 /*&private_data*/, &data_length, &error);


	if ( (result != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service info, returned status [%d]", result);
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids failed with returned status [%d]", siCond );
		return X_ERROR;
	}
	
   /* retrieving the channel key from the service index */
	siCond = o_svl_get_channel(svlHandle, svc_index, &channelKey, &error);
	if ((siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_channel failed with returned status [%d]",siCond );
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

/* JU@NDS these variables ONLY for calling function o_svl_get_service_info that has two additional parametrs in Core1.1 */

	size_t data_length;
	int  private_data;



	if (MWARE_Init() != X_OK)
	{		
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
 siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	siCond = o_svl_find_channel(svlHandle, (u_int16)channel, &svcIndex );
	
		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break; 
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_channel() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if (siCond != O_SI_OBJECT_AVAILABLE)
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_channel () failed with returned status [%d]", siCond);
		return X_ERROR;
	}
   
	memset(&svcInfo, 0, sizeof(o_svl_service_info));

/* JU@NDS function of Core1.1 */
siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
//IF@NDS:
	//siCond = o_svl_get_service_info(svlHandle, svcIndex, &svcInfo, &data_length, &private_data, &error);
	siCond = o_svl_get_service_info(svlHandle, svcIndex, &svcInfo, 0 /*&private_data*/, &data_length , &error);

		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break;     
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_service_info()  the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}
   
	
	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_service_info() failed with returned status [%d] returned error [%d]", siCond, error);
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
  siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	/* Get the service index */
	siCond = o_svl_find_ids(svlHandle, (u_int16)serviceRef->service_id, (u_int16)serviceRef->transport_id,(u_int16)serviceRef->network_id, &svc_index);
		
		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break;     
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if  (siCond != O_SI_OBJECT_AVAILABLE) 
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids () Error obtaining the service index, returned status [%d]", siCond);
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

		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break;     
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info () Error obtaining the service info, returnet status [%d] returned error [%d]", siCond, error);
		return X_ERROR;
	}      
    
    
	strcpy_s(serviceName, MAX_DVB_NAME + 1/*sizeof (info.service_name)*/, sinfo.service_name);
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	

  siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	/* Get the service index */
	siCond = o_svl_find_ids(svlHandle, (u_int16)serviceRef->service_id, (u_int16)serviceRef->transport_id,(u_int16)serviceRef->network_id, &svc_index);

		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break;  
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if  (siCond != O_SI_OBJECT_AVAILABLE) 
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids () Error obtaining the service index, returned status [%d]", siCond);
		return X_ERROR;
	}

	/* Get the service type */
	memset(&sinfo, 0 ,sizeof(sky_dvb_svc_info_t));

	 siCond = -20; //the number is garbage out of range
	i=0; 
//JU@NDS to add retry code
//JU@NDS we need to decide what we use defines of O_DVB or O_SI (the both in the opentvx.h)

	do{
	siCond = o_sky_service_get_info (svlHandle, svc_index, &sinfo, &error);

		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break; 
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_get_info () Error obtaining the service info, returnet status [%d] returned error [%d]", siCond, error);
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
	int local_svc_index, result;
	long interval;
	event_ref_t event_ref;
	o_sky_tag svl_tag=0;
	o_tm gm_time;
	char event_name[MAX_EVENT_NAME];
	time_o start_time;
	time_in duration;
	sky_event_info_t info;
	o_sky_handle_info nvod_info;
    XUSHORT	service_type;
	time_in interval_pres;
	time_o standardtime;
	int i;

/* JU@NDS these variable is getting values for Grid (according to Kiran Rama) */

    interval_pres.seconds =	43200;
    interval_pres.msec = 0;

	result = 0;
	interval = 1000;
	local_svc_index = 0;
  

	strcpy(eventInfo->eventName,"unknown");
	strcpy(eventInfo->startTimeStr, "unknown");
/* JU@NDS only for Foxtel!!!! To need to clarify algoritm for another projects

    /* compute new tag value for event request */

     svl_tag = (svl_tag > 3000 + 1000) ? 3000 : svl_tag + 1;


	if (MWARE_Init() != X_OK)
	{		
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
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

		if (siCond !=O_SI_OBJECT_TRANSITION)
		   break;   
	
		XAPP_Delay(1000);
		i++;
		}while(i<10);  //JU@NSD to try 10 times every 1 sec: max timeout 10 sec

	if (siCond==O_SI_OBJECT_TRANSITION)
		{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids() the service list is in transition.!!! returned status [%d]", siCond);
			return X_ERROR;
		}

	if (siCond != O_SI_OBJECT_AVAILABLE)
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids () Error obtaining the service index, returned status [%d]", siCond);
		return X_ERROR;
	}

	standardtime.msec = timeToGet->milli;
 	standardtime.standard = timeToGet->time;
	

	/* obtain the handle to the event info */
	memset(&handle_event_info,0,sizeof(o_sky_handle_info));


	
//JU@NDS to add retry code????	
	/* LZ@NDS o_sky_service_request_event didn't retrieve handle_event_info therefore we use O_SKY_service_request_event */
 siCond= O_SKY_service_request_event (svlHandle,
                                        local_svc_index,
										&interval_pres,
                                        &standardtime,
                                        presentFollowing, 
                                        &handle_event_info,
                                        svl_tag); 

 /* LZ@NDS in O_SKY_service_request_event handle_event_info structure is opposite to o_sky_service_request_event
  therefore we swapping handle and state*/
 /*IF@NDS:
 siCond = handle_event_info.handle;
 handle_event_info.handle = handle_event_info.state;
 handle_event_info.state = siCond;*/
 status = handle_event_info.handle;
 handle_event_info.handle = handle_event_info.state;
 handle_event_info.state = status;

	
   if ((siCond != O_SI_OBJECT_AVAILABLE) && (siCond != O_SKY_OBJECT_AVAILABLE) )
	{	
	XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_request_event() failed");
		return X_ERROR;
	}

	/*	status = get_event_info (handle_event_info.handle,(char*)&event_name, &start_time, &duration);*/

   //JU@NDS
    strcpy(info.short_event_name, "unknown");
//JU@NDS why status???? this function returns o_si_cond
	status = o_sky_event_get_info (handle_event_info.handle, &info);

	/********************** JU@NDS *****************/
                                        

    start_time.standard = info.start_time.standard;
    start_time.msec = info.start_time.msec;
    duration.msec = info.duration.msec;
    duration.seconds = info.duration.seconds;
    /************************************************/  
	
	MWARE_GetServiceType (serviceRef,&service_type );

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

	strcpy_s(event_name, sizeof (event_name), info.short_event_name);

    duration = info.duration;


	memset(&event_ref,0,sizeof(event_ref_t));
	result = o_sky_get_event_ref(handle_event_info.handle,&event_ref);

	strcpy_s(eventInfo->eventName,sizeof (eventInfo->eventName), event_name);
	//AG@NDS: change xapp to work with local stb time and not gmt
	//o_time_to_gmt_tm(&start_time, &gm_time);
	o_time_to_local_tm(&start_time, &gm_time);
 
	eventInfo->duration			= duration.seconds;
	eventInfo->eventId			= (XUSHORT) event_ref.event_id;
	eventInfo->startTime.milli  = start_time.msec;
	eventInfo->startTime.time   = start_time.standard;
	 
	sprintf_s(eventInfo->startTimeStr,sizeof (eventInfo->startTimeStr), "%02d:%02d:%02d  %02d/%02d/%02d",	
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}

	o_time_get (&otime);
	//JU@NDS for debugging problems with time
	//XAPP_DEBUG("Current time: %ld", (XULONG)otime.standard);

   	currentTime->time  = (XULONG)otime.standard;
   	currentTime->milli = (XULONG)otime.msec;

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
	time_o standardtime;
	o_tm gm_time;

	if (MWARE_Init() != X_OK)
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	/* Get the service index */
	siCond = o_svl_find_ids(svlHandle, (u_int16)serviceRef->service_id, (u_int16)serviceRef->transport_id,(u_int16)serviceRef->network_id, &svc_index);
	if  (siCond != O_SI_OBJECT_AVAILABLE) 
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the service index");
		return X_ERROR;
	}

	/* Get the service name */
	memset(&sinfo, 0 ,sizeof(sky_dvb_svc_info_t));
	siCond = o_sky_service_get_info (svlHandle, svc_index, &sinfo, &error);
	if ( (siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_DEBUG("ERR ::>> Error obtaining the service info");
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
	XSTATUS status;

    o_sky_tag svl_tag=0;

    time_o standardtime;
    sky_event_info_t info;
    time_in interval_pres;
	
 /* JU@NDS these variable are getting values for Grid(according to Kiran Rama) */

    interval_pres.seconds = 43200;
    interval_pres.msec = 0;

	
	result = 0;
	interval = 1000;
	local_svc_index = 0;
  
 /* JU@NDS only for Foxtel!!!!! To need to clorify algoritm for another projects  */
    
	/* compute new tag value for event request */
    
	svl_tag = (svl_tag > 3000 + 1000) ? 3000 : svl_tag + 1;

	if (MWARE_Init() != X_OK)
	{		
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_find_ids failed");
		return X_ERROR;
	}

	standardtime.msec = timeToGet->milli;
 	standardtime.standard = timeToGet->time;
	
	/* obtain the handle to the event info */
	memset(&handle_event_info,0,sizeof(o_sky_handle_info));


/* LZ@NDS o_sky_service_request_event didn't retrieve handle_event_info therefore we use O_SKY_service_request_event */
 siCond= O_SKY_service_request_event (svlHandle,
                                        local_svc_index,
										&interval_pres,
                                        &standardtime,
                                        presentFollowing, 
                                        &handle_event_info,
                                        svl_tag); 

 /* LZ@NDS in O_SKY_service_request_event handle_event_info structure is opposite to o_sky_service_request_event
  therefore we swapping handle and state*/
 /*IF@NDS:
 siCond = handle_event_info.handle;
 handle_event_info.handle = handle_event_info.state;
 handle_event_info.state = siCond;*/
 status = handle_event_info.handle;
 handle_event_info.handle = handle_event_info.state;
 handle_event_info.state = status;


	
   if ((siCond != O_SI_OBJECT_AVAILABLE) && (siCond != O_SKY_OBJECT_AVAILABLE) )
	{	
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_sky_service_request_event() failed");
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
		XAPP_Debug(X_ERROR, "MW ERR ::>> SVL init error");
		return X_ERROR;
	}
	
	siCond = o_sky_get_epg_data_svc(svlHandle, &index);
	o_svl_get_channel(svlHandle, index, channel_num, &error );

	if ((siCond != O_SI_OBJECT_AVAILABLE) || (error != O_SVL_ENTRY_FOUND) )
	{
		XAPP_Debug(X_ERROR, "MW ERR ::>> o_svl_get_channel failed");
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
			XAPP_Debug(X_ERROR, "MW ERR ::>> Error obtaining the SVL handle");		  
			return X_ERROR;		
		}

		result = o_svl_get_num_services(svlHandle, &total_number_of_services);

		/* number of services shouldn't be bigger than permitted or than max value of short */
		if ((total_number_of_services > MAX_SHORT) || (total_number_of_services > MAX_NUM_SERVICE ))
		{				
			o_si_handle_free( hSiClient );		
			XAPP_Debug(X_ERROR, "MW ERR ::>> numb of services exceeded !!!");		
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

#endif
