/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This filter implements SrcPush interface.
  The remux shall query it's destination for it's quantum size. This size
  shall be taken into account when sizing the remux buffer. The buffer size
  should be a whole multiple of lcm(destpush->quantum, packet_size), because
  the data is inserted in the buffer in whole transport packets and the dest
  will read the buffer in whole quantums.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stddef.h>    /* for using the 'offsetof' function */
#include <string.h>    /* for using the 'memset' function */

/* project include files */
extern "C" {
#include "ms_xdebug.h"
#include "ms_types.h"
#include "destination.hpp"
#include "cdi_server.h"
#include "config_mgr.h"
#include "ioctl_debug.h"
#include "graphs.h"
#include "device_resolver.h"
#include "ms_port.h"
}

#include "item_mgr.hpp"
#include "event_mgr.hpp"
#include "item.hpp"
#include "filter.hpp"
#include "remuxer.hpp"
#include "ms_common.hpp"

/* CDI includes */
extern "C" {
#include "demuxoutput.h"
}

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_REMUX_FILE_ID, "REMUX");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XLONG 	REMUX_FILTER::MaxDemuxOutputBufferSize130;
XLONG 	REMUX_FILTER::MaxDemuxOutputBufferSize188;
XLONG  REMUX_FILTER::WriteThresholdPercentage;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< Remux interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS REMUX_FILTER::Init(void)
{
	 XDEBUG_DEFINE_FUNC_INFO_STATIC("REMUX_Init");

	 MS_STATUS ms_status;
	 ms_status = InitGeneric();
	 MS_XERR_AB(ms_status == MS_STATUS_OK);
	 ms_status = LoadConfiguration();
	 MS_XERR_AB(ms_status == MS_STATUS_OK);

	 /* register job handlers */
	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_BUFFER_SIZE,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_OUTPUT_DEVICES,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_FLUSH_BUFFER,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_OUTPUT,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	 ITEM::RegisterFilterJobHandler(MS_JOB_ID_SHARE_BUFFER_INFO,
									E_MS_FILTER_TYPE_REMUX,
									HandleJob);

	    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
	                                    E_MS_FILTER_TYPE_REMUX,
	                                    HandleJob);

XDEBUG_EXIT_POINT:
	 return ms_status;
}

/*===========================================================================*/
void REMUX_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS REMUX_FILTER::DeclareMemory(int num_instances)
{
	 /* This filter has no additional allocations */
	 return MS_STATUS_OK;
}

/*===========================================================================*/
/* Note: Constructor assumes we use custom "new" function that clears memory */
REMUX_FILTER::REMUX_FILTER(_in_ ITEM *p_item) : OUTPUTBUFF_FILTER(p_item)
{
	 /* set filter type to REMUX */
	 m_type 		     = E_MS_FILTER_TYPE_REMUX;
}

/*===========================================================================*/
REMUX_FILTER::~REMUX_FILTER()
{
	 XDEBUG_DEFINE_FUNC_INFO("REMUX_Destruct");
	 XDEBUG_TRACE1_0("");
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
MS_STATUS REMUX_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager and perform
  sanity checks
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

	 MS_STATUS ms_status = MS_STATUS_OK;

	 /* load MaxDemuxOutputBufferSize130 */
	 ms_status = CONFIG_MGR_GetValueSignedInt32("MaxDemuxOutputBufferSize130",
												&MaxDemuxOutputBufferSize130);
	 MS_XERR_AB(ms_status == MS_STATUS_OK);
    
	 /* load MaxDemuxOutputBufferSize188 */
	 ms_status = CONFIG_MGR_GetValueSignedInt32("MaxDemuxOutputBufferSize188",
												&MaxDemuxOutputBufferSize188);
	 MS_XERR_AB(ms_status == MS_STATUS_OK);
	 /* load WriteThresholdPercentage */
	 ms_status = CONFIG_MGR_GetValueSignedInt32("WriteThresholdPercentage",
												&WriteThresholdPercentage);
	 MS_XERR_AB(ms_status == MS_STATUS_OK);
   
	 XDEBUG_TRACE3_0("Remux initiated");

XDEBUG_EXIT_POINT:
	 return ms_status;
}

void REMUX_FILTER::OutputBuffReleaseChunk(XULONG bytes_to_release)
{
	 CDISERVER_DemuxOutputReleaseChunk(m_output_buff_fd,
									   bytes_to_release,
									   CDIServerCallback,
									   this);
}

XBOOL REMUX_FILTER::IsDataDiscardedEvent(int events)
{
	 return XBOOLIFY(events & DEMUX_EVENT_DATA_DISCARDED);
}

XBOOL REMUX_FILTER::IsHighThresholdCrossedEvent(int events)
{
	 return XBOOLIFY(events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED);
}
XBOOL REMUX_FILTER::IsMetadataMonitorOverflow(int events)
{
	return XFALSE;
}

XBOOL REMUX_FILTER::IsMetadataMonitorThresholdReached(int events)
{
	return XFALSE;
}


XBOOL REMUX_FILTER::IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type)
{
	 return XBOOLIFY(type == E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_STATUS);
}

XBOOL REMUX_FILTER::IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type)
{
	 return XBOOLIFY(type == E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_CHUNK_RELEASED);
}

void REMUX_FILTER::GetOutputBufferStatus(void)
{
	 CDISERVER_GetDemuxOutputStatus(m_output_buff_fd,
									CDIServerCallback,
									this);
}
void REMUX_FILTER::CDIServerCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: CDI server callback function
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerCallback");

    REMUX_FILTER  	*p_this = (REMUX_FILTER *)p_data->p_user_data;
    NEXT_CHUNK_DATA_EX    	 next_chunk_data;

    XDEBUG_TRACE1_0("IN");

    if (p_this->IsCdiOutputBufferStatus(p_data->type))
    {
	
		XDEBUG_TRACE1_0("OUTPUT_BUFFER_STATUS");
	
		if(p_data->ms_status != MS_STATUS_OK)
		{
			MS_ASSERT_ZERO("Fail to query output buffer status "
						   "and events");
		}
	
        next_chunk_data.events =
			p_data->data.transcoder_status_data.events;
        next_chunk_data.offset =
			p_data->data.transcoder_status_data.offset;
        next_chunk_data.length =
			p_data->data.transcoder_status_data.length;
        next_chunk_data.length_aux =
			p_data->data.transcoder_status_data.length_aux;

	/* marking packet time stamp as not supported */
	XI64Set(&next_chunk_data.first_packet_time_stamp, &ms_minus_one64);
	XI64Set(&next_chunk_data.last_packet_time_stamp, &ms_minus_one64);
	
       /* The status is passed to the FSM and handled there,
		   according to state and_the started flag.
		   ITEM_FatalError is called there if necessary.
		*/
        p_this->HandleOutputBufferStatusAndEvents(
			p_data->ms_status,
			p_data->data.transcoder_status_data.events,
			&next_chunk_data);

	}
    else if (p_this->IsCdiOutputBufferChunkReleased(p_data->type))
    {
        XDEBUG_TRACE1_0(
			"OUTPUT_BUFFER_CHUNK_RELEASED");

        if(p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Fail to release chunk from output buffer");
        }

        next_chunk_data.events =
			p_data->data.transcoder_status_data.events;
        next_chunk_data.offset =
			p_data->data.transcoder_status_data.offset;
        next_chunk_data.length =
			p_data->data.transcoder_status_data.length;
        next_chunk_data.length_aux =
			p_data->data.transcoder_status_data.length_aux;

        /* The status is passed to the FSM and handled there,
	       according to state and the _started flag.
	       ITEM_FatalError is called there if necessary.
		*/
        p_this->HandleChunkReleased(
			p_data->ms_status,
			p_data->data.transcoder_chunk_released_data.events,
			&next_chunk_data);
    }
    else
    {
		
        MS_ASSERT_ZERO("Invalid notification type from CDI Server");
    }
}

#ifdef REMUX_PRINTOUTS
/*---------------------------------------------------------------------------*/
void REMUX_FILTER::EventManagerTimeoutCallback(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Event manager timeout callback function
  \Parameters:
  \- data: Event manager notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO("EventManagerTimeoutCallback");

	 int                res;
	 REMUX_FILTER       *p_remux;
	 DemuxBufferChunk   chunk_info;
	 unsigned int       current_timeout_cback_time = MS_PORT_GetTimeInMilli();

	 if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
	 {

		  p_remux = (REMUX_FILTER*)data.data.event_occured_data.p_user_data;

		  /* get next chunk */
		  res = MS_ioctl(p_remux->m_output_buff_fd,
						 DEMUX_OUTPUT_NEXT_CHUNK,
						 &chunk_info);
	
		  if(res != 0)
		  {
			   MS_ASSERT_ZERO("Failed to get next chunk from demux output");
		  }

		  XDEBUG_TRACE1_2("-MS_DEMUX_BUFFER- Time from last timeout c'back "
						  "to current "
						  "timeout c'back is: %u milli seconds"
						  "Current buffer level is: %d bytes\n",
						  (current_timeout_cback_time -
						   p_remux->m_last_timeout_cback_time),
						  (chunk_info.length + chunk_info.lengthAux));

		  p_remux->m_last_timeout_cback_time = current_timeout_cback_time;

		  /* do not register after the cancel job. don't think it may happen here anyway. */
		  if (p_remux->m_should_register_to_output_buff_event == XTRUE)
		  {
			   EVENTMGR::RegisterEventNfyFunc(EventManagerTimeoutCallback,
											  -1, /* no fd */
											  0, /* no events */
											  100, /* timeout in msec */
											  p_remux, /* user data */
											  &p_remux->m_remux_printouts_timeout_reg_handle);
		  }
	 }
	 else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
	 {
		  MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
	 }
}
#endif



/*---------------------------------------------------------------------------*/
/* Job handlers                                                              */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XULONG REMUX_FILTER::CalculateBufferSize()
/*!<
  \Description: Calculates buffer size for the MS_JOB_ID_SET_BUFFER_SIZE job.
  \Parameters:
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO("CalculateBufferSize");

	 int lcm;
	 XULONG buffer_size = 0;


	 /*@hack, since there is a GPDMA , I need to have buffer aligned to 16 , 
	   16, @tbd, shali, ask erez why he put here this value ?  
	   This should be in config file..*/
	 XDEBUG_TRACE1_1("Dest quantum size is %d",m_dest_quantum_size);

	 /* @tbd set buffer size should be internal calculation to remux 
		with out depending on other dest filter (as in remux sharing the dest quantum size info can change during running) 
		So the buffer size remux alloc should fit to all available dest and should be kind of 
		lcm for all possiable dest_quantum_size - for now hard coded value of the max - 4k */
	 XDEBUG_TRACE1_1("ignore dest quantum size, and use disk sector size=%d", DISK_SECTOR_SIZE_4K);
	 lcm = MSUTILS::Lcm(DISK_SECTOR_SIZE_4K, m_packet_size);

	 /* CDI defines that the buffer size must be multiples of page size */
	 lcm = MSUTILS::Lcm(lcm, MS_PORT_GetPageSize());
    
	 if(m_packet_size == 130)
	 {
		  buffer_size =
			   MaxDemuxOutputBufferSize130 - (MaxDemuxOutputBufferSize130 % lcm);
	 }
	 else /* packet size == 188  */
	 {
		  buffer_size =
			   MaxDemuxOutputBufferSize188 - (MaxDemuxOutputBufferSize188 % lcm);
	 }


	 XDEBUG_TRACE1_2("-MS_DEMUX_BUFFER- Demux output buffer size will be %d , lcm is %d",
					 buffer_size,
					 lcm);
	 m_mmaped_output_buffer.buffer_capacity = buffer_size;
	 m_push_threshold = m_mmaped_output_buffer.buffer_capacity*
		  WriteThresholdPercentage / 100;    
	 XDEBUG_TRACE1_1("set threshold to %d ",m_push_threshold); 


	 return buffer_size;
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleResolveOutputDevicesJob(
	 uint32_t        job_id,
	 JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_OUTPUT_DEVICES job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveOutputDevicesJob");

    MS_DEVICE_TYPE devs_to_resolve[] = { E_MS_DEV_TYPE_REMUX, E_MS_DEV_TYPE_DEMUX_OUTPUT};

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_OUTPUT_DEVICES);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            /* Ask the device resolver to resolve the devices */
            /* TODO: Resolve devices (only if needed) */
            XDEBUG_TRACE2_0("Requesting the device resolver to resolve the devices");
            DEVRESOLVER_ResolveDevice(m_p_item_running_jobs->GetXconnection(),
                    devs_to_resolve,
                    2,
                    this,
                    ResolveDevicesCallback);
            break;
        case E_JOB_OPERATION_UNDO:
            memset(m_mux_dev_name,
                    '\0',
                    NDS_MAX_DEV_LENGTH);
            memset(m_output_buff_dev_name,
                    '\0',
                    NDS_MAX_DEV_LENGTH);
            NotifyJobUndone(job_id); 
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleDevicesResolved(
	 RESOLVE_DEVICE_RESULT *p_results,
	 int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO("HandleDevicesResolved");

	 MS_STATUS         status = MS_STATUS_OK;
	 int               i;
	 XBOOL             resolved_remux = XFALSE;
	 XBOOL             resolved_output = XFALSE;

	 MS_ASSERT(num_results == 2);

	 for (i=0 ; i<num_results ; ++i)
	 {
		  if (p_results[i].resolve_status != MS_STATUS_OK)
		  {
			   XERR_RAISE(status, p_results[i].resolve_status);
		  }

		  switch (p_results[i].dev_type)
		  {
		  case E_MS_DEV_TYPE_REMUX:
			   memcpy(m_mux_dev_name,
					  p_results[i].dev_path,
					  strlen(p_results[i].dev_path));
			   resolved_remux = XTRUE;
			   XDEBUG_TRACE1_1("Resolved remux/muxer is %s",
							   m_mux_dev_name);
			   break;
		  case E_MS_DEV_TYPE_DEMUX_OUTPUT:
			   memcpy(m_output_buff_dev_name,
					  p_results[i].dev_path,
					  strlen(p_results[i].dev_path));
			   resolved_output = XTRUE;
			   XDEBUG_TRACE1_1("Resolved demux output is %s",
							   m_output_buff_dev_name);
			   break;

		  case E_MS_DEV_TYPE_MUXER:
		  case E_MS_DEV_TYPE_TRANSCODER:
		  case E_MS_DEV_TYPE_CHUNK_INPUT:
		  case E_MS_DEV_TYPE_VIDEO_DECODER:
		  case E_MS_DEV_TYPE_AUDIO_DECODER:
		  case E_MS_DEV_TYPE_VIDEO_ENCODER:
		  case E_MS_DEV_TYPE_AUDIO_ENCODER:
		  case E_MS_DEV_TYPE_CLOCK_SYNC:
		  case E_MS_DEV_TYPE_IP_FRONTEND:
		  case E_MS_DEV_TYPE_IP_DGREADER:
		  case E_MS_DEV_TYPE_GPDMA:
		  case E_MS_DEV_TYPE_GPDMA_CHANNEL:
		  case E_MS_DEV_TYPE_CMD:
		  case E_MS_DEV_TYPE_SUBTITLES_DECODER:
		  case E_MS_DEV_TYPE_IPTV_INPUT:
			   MS_ASSERT_ZERO("Did not expect to resolve this device");
			   XERR_RAISE(status, MS_STATUS_ERROR);
			   break;
		
		  case E_MS_DEV_TYPE_INVALID:
		  case E_MS_DEV_TYPE_LAST:
			   MS_ASSERT_ZERO("Invalid dev type");
			   XERR_RAISE(status, MS_STATUS_ERROR);
			   break;
		  }
	 }
    
	 if (!resolved_remux || !resolved_output)
	 {
		  MS_ASSERT_ZERO("Did not resolve all the required devices");
		  XERR_RAISE(status, MS_STATUS_ERROR);
	 }
    
    
XDEBUG_EXIT_POINT:    
	 NotifyJobDone(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,status);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::HandleSetThresholdSubscribeEventsJob(uint32_t job_id,
														JOB_OPERATION operation)
/*!<
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetThresholdSubscribeEventsJob");
    MS_ASSERT(job_id == MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);
    switch (operation)
	{
	case E_JOB_OPERATION_DO:
		CDISERVER_OutputSetThresholdAndSubEvents(
			E_MS_DEV_TYPE_DEMUX_OUTPUT,
			m_output_buff_fd,
			m_push_threshold,
			DEMUX_EVENT_HIGH_THRESHOLD_CROSSED |
			DEMUX_EVENT_DATA_DISCARDED,
			OutputSetThresholdSubscribeEventsCallback,
			this);
		break;
	case E_JOB_OPERATION_UNDO:
		/* No operation is required for UNDO, but it is still need to be called - in order 
		   to update the ref-count of this job */
		NotifyJobUndone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);
		break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
		MS_ASSERT_ZERO("Invalid operatino");
		break;
    }
}



/*---------------------------------------------------------------------------*/
void REMUX_FILTER::OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the threshold has been set
  and events have been subscribed
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO_STATIC("OutputSetThresholdSubscribeEventsCallback");

	 REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

	 XDEBUG_TRACE3_0("IN");

	 MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_THRESHOLD_SET);

	 if (p_data->ms_status != MS_STATUS_OK)
	 {
		  MS_ASSERT_ZERO("Failed to to set threshold and subscribe events");
	 }
	 p_remux->NotifyJobDone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
							p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void REMUX_FILTER::StartRemuxCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the start remux request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO_STATIC("StartRemuxCallback");

	 REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

	 XDEBUG_TRACE3_0("IN");

	 MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STARTED);

	 if (p_data->ms_status != MS_STATUS_OK)
	 {
		  MS_ASSERT_ZERO("failed to start remux");
	 }

	 p_remux->NotifyJobDone(MS_JOB_ID_START_OUTPUT,
							p_data->ms_status);
}


/*---------------------------------------------------------------------------*/
void REMUX_FILTER::StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server when the remux stop request
  is complete
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO("StopOutputDevicesCallback");

	 REMUX_FILTER      *p_remux = (REMUX_FILTER *)p_data->p_user_data;

	 XDEBUG_TRACE3_0("IN");

	 MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED);

	 XDEBUG_TRACE3_0("E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED");

	 if(p_data->ms_status != MS_STATUS_OK)
	 {
		  MS_ASSERT_ZERO("failed to stop remux");
	 }
	 else
	 {
		  XDEBUG_TRACE1_1("remux has stopped, fd = %d", p_remux->m_mux_fd);
	 }

	 p_remux->NotifyJobUndone(MS_JOB_ID_START_OUTPUT);
}


/*---------------------------------------------------------------------------*/
XBOOL REMUX_FILTER::HandleJobInternal(
	 uint32_t        job_id,
	 JOB_OPERATION   operation)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO("HandleJobInternal");

	 XBOOL was_handled = XFALSE;

	 XDEBUG_TRACE1_0("");

	 switch (job_id)
	 {
	 case MS_JOB_ID_RESOLVE_OUTPUT_DEVICES:
		  HandleResolveOutputDevicesJob(job_id, operation);
		  was_handled = XTRUE;
		  break;
	 case MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS:
		  HandleSetThresholdSubscribeEventsJob(job_id, operation);
		  was_handled = XTRUE;
		  break;
/* 		case MS_JOB_ID_REGISTER_FOR_REMUX_EVENTS: */
/* 			HandleRegisterForRemuxEventsJob(job_id, operation); */
/* 			was_handled = XTRUE; */
/* 			break; */
/* 	 case MS_JOB_ID_START_OUTPUT: */
/* 		  HandleStartRemuxJob(job_id, operation); */
/* 		  was_handled = XTRUE; */
/* 		  break; */
	 default:
		  XDEBUG_ASSERT_ZERO("Unexpected job");
		  break;
	 }

	 return was_handled;
}

/** 
 * @brief notify that job is undone.
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void REMUX_FILTER::NotifyOutputBufferEventsJobUndone(void)
{
	NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);
}
