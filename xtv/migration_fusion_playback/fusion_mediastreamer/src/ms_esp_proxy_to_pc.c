/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/


/* project include files */						    
#include "ms_esp_proxy.h"
#include "ms_types.h"


/*===========================================================================*/
int ESP_PROXY_ESPProcessUntil(XCONNECTION               connection_handle,
			      XBOOL                     has_video,
			      XBOOL                     has_audio,			      
			      const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_ESPProcessFrom(XCONNECTION               connection_handle,
			     XBOOL                     has_video,
			     XBOOL                     has_audio,			      
			     const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_ESPSelectSource(XCONNECTION connection_handle,
			      XBOOL        has_video,
			      XBOOL        has_audio)
{
    return 0;
}


/*===========================================================================*/
int ESP_PROXY_ESPReset(XCONNECTION connection_handle,
		       XBOOL        has_video,
		       XBOOL        has_audio)
{
    return 0;
}


/*===========================================================================*/
int ESP_PROXY_MPMNotifyOffset(XCONNECTION connection_handle,
			      XI64  offset)
{
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle)
{
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_MPMNotifySubstitutionAborted(XCONNECTION connection_handle)
{
    return 0;
}


