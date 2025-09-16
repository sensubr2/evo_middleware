/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: TVCoreWrapper.c $    $Revision:  $
  VSS last change:    $Author: Dbenkemo, Eorian $    $Date: 18/01/05 6:10p $    $Modtime:  $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#include "tvcorewrapper.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*============================================================================*/

XSTATUS XLOCATOR_WRAPPER( XLOCATOR_NULL null, 
                          XLOCATOR_EVENT event, 
                          XLOCATOR_FILE  file,
                          XLOCATOR_DECODER decoder, 
                          _out_ XLOCATOR *xlocator)
{
	return X_OK;
}

/*============================================================================*/

XSTATUS XLOCATOR_EVENT_WRAPPER(XUCHAR  tag,
					   XUCHAR  event_id[2], 
					   XUCHAR  channel_key[2],
					   XUCHAR  service_list_id[2],
					   XUCHAR  frequency_index,	
					   XUSHORT network,                  
					   XULONG  prog_object_id,
                	   XULONG  channel_object_id,
					   XULONG  start_time,
	               	   _out_ XLOCATOR_EVENT *xlocator_event)
{
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	xlocator_event->tag = tag;
   	strcpy(xlocator_event->event_id, event_id);
   	strcpy(xlocator_event->channel_key, channel_key);
   	strcpy(xlocator_event->service_list_id, service_list_id);
#elif defined XTVSER_CONFIG_PROJECT_DUAL_DECODE
   	xlocator_event->tag = tag;
   	strcpy(xlocator_event->event_id, event_id);
   	strcpy(xlocator_event->channel_key, channel_key);
   	strcpy(xlocator_event->service_list_id, service_list_id);
#elif defined XTVSER_CONFIG_PROJECT_DIRECTV
   	xlocator_event->tag = tag;
   	xlocator_event->network = network;
   	xlocator_event->prog_object_id = prog_object_id;
   	xlocator_event->channel_object_id = channel_object_id; 
   	xlocator_event->start_time = start_time;
   	strcpy((char*)xlocator_event->frequency_index, (char*)frequency_index);
#endif
   return X_OK;
}
      
/*============================================================================*/

XSTATUS MW_EVENT_REF_WRAPPER (_in_ MWARE_SERVICE_REF service_ref, _in_ XTIME start_time, _in_ XUSHORT event_id, _out_ MW_EVENT_REF *mw_event_ref)
{

	//XAPP_Debug(XSTATUS_OK, "MW_EVENT_REF_WRAPPER: create MW_EVENT_REF for MWARE_SERVICE_REF with channel_key [%d], service_id [%d], network_id [%d], transport_id [%d]", service_ref.channel_key, service_ref.service_id, service_ref.network_id, service_ref.transport_id);
#if  defined (XTVSER_CONFIG_PROJECT_FOXTEL)
   mw_event_ref->service_ref.channel_key = service_ref.channel_key;
   mw_event_ref->service_ref.svl_id      = SKY_SVL_ID;
   mw_event_ref->service_ref.flags    = 0;
   mw_event_ref->event_id                = event_id;
   //XAPP_Debug(XSTATUS_OK, "MW_EVENT_REF_WRAPPER:  MW_EVENT_REF  with channel_key [%d], svl_id [%d], flags [%d], event_id [%d]", mw_event_ref->service_ref.channel_key, mw_event_ref->service_ref.svl_id, mw_event_ref->service_ref.flags, mw_event_ref->event_id);
#elif defined (XTVSER_CONFIG_PROJECT_SKY_PLUS)
   mw_event_ref->service_ref.channel_key = service_ref.channel_key;
   mw_event_ref->service_ref.svl_id      = SKY_SVL_ID;
   mw_event_ref->service_ref.flags    = 0;
   mw_event_ref->event_id                = event_id;
   //XAPP_Debug(XSTATUS_OK, "MW_EVENT_REF_WRAPPER:  MW_EVENT_REF  with channel_key [%d], svl_id [%d], flags [%d], event_id [%d]", mw_event_ref->service_ref.channel_key, mw_event_ref->service_ref.svl_id, mw_event_ref->service_ref.flags, mw_event_ref->event_id);

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)
   mw_event_ref->prog_object_id		= event_id;
   mw_event_ref->channel_object_id  = service_ref.channel_key;
   mw_event_ref->frequency_index    = service_ref.transport_id;
   mw_event_ref->network            = service_ref.network_id;
   //TODO: JU@NDS Why only DTV needs start time???
   mw_event_ref->start_time			= start_time;
   //XAPP_Debug(XSTATUS_OK, "MW_EVENT_REF_WRAPPER:  MW_EVENT_REF  with prog_object_id [%d], channel_object_id [%d], frequency_index [%d], network [%d] and start_time", mw_event_ref->prog_object_id, mw_event_ref->channel_object_id, mw_event_ref->frequency_index, mw_event_ref->network);
#elif defined (XTVSER_CONFIG_PROJECT_MOR)
   mw_event_ref->event_id		= event_id;
   mw_event_ref->service_id			= service_ref.service_id;
   mw_event_ref->transport_stream_id    = service_ref.transport_id;
   mw_event_ref->original_network_id            = service_ref.network_id;
   //XAPP_Debug(XSTATUS_OK, "MW_EVENT_REF_WRAPPER:  MW_EVENT_REF  with service_id [%d], transport_stream_id [%d], original_network_id [%d], event_id [%d]", mw_event_ref->service_id, mw_event_ref->transport_stream_id, mw_event_ref->original_network_id, mw_event_ref->event_id);
#else
#error "MW_EVENT_REF_WRAPPER:  project is not defined!!!!"
#endif

   return X_OK;
}






