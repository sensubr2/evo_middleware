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

/** @addtogroup transcoder transcoder
 * @{
 */
/**
 *
 * @file   transcoder.cpp
 * @author Shali Mor
 * @date   Tue Apr  9 21:27:45 2013
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/transcoder.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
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
#include "transcoder.hpp"
#include "ms_common.hpp"

/* CDI includes */
extern "C" {
#include "transcodeoutput.h"
#include "muxer.h" /*for event only*/
}

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_TRANSCODER_FILE_ID, "TRANSCODER");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XLONG 	TRANSCODER_FILTER::MaxTranscoderOutputBufferSize;
XLONG   TRANSCODER_FILTER::WriteThresholdPercentage;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< Transcoder interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS TRANSCODER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TRANSCODER_Init");

    MS_STATUS ms_status;

    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_BUFFER_SIZE,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_TRANSCODING_DEVICES,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_OUTPUT_DEVICES,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

	ITEM::RegisterFilterJobHandler(MS_JOB_ID_FLUSH_BUFFER,
								   E_MS_FILTER_TYPE_TRANSCODER,
								   HandleJob);

/* Below a preparation for flush/restart if needed in SP or Evolution where we rule the Muxer*/
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_OUTPUT,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_TRANSCODING_DEVICES,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SHARE_BUFFER_INFO,
                                   E_MS_FILTER_TYPE_TRANSCODER,
                                   HandleJob);

    CDI_SERVER_RegisterTranscodingDevices(RegisterDevicesCallback, NULL);
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CANCEL_READ_NEEDED,
								   E_MS_FILTER_TYPE_TRANSCODER,
								   HandleJob);
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void TRANSCODER_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS TRANSCODER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
/* Note: Constructor assumes we use custom "new" function that clears memory */
TRANSCODER_FILTER::TRANSCODER_FILTER(_in_ ITEM *p_item) : OUTPUTBUFF_FILTER(p_item)
{
    /* set filter type to TRANSCODER */
    m_type 		     = E_MS_FILTER_TYPE_TRANSCODER;
	ResetPosAndPts();
}

/*===========================================================================*/
TRANSCODER_FILTER::~TRANSCODER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCODER_Destruct");
    XDEBUG_TRACE1_0("");
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/* void TRANSCODER_FILTER::GetOutputBufferStatus() */
/* { */
/*     CDISERVER_GetDemuxOutputStatus(m_output_buff_fd, */
/* 				  CDIServerCallback, */
/* 				  this); */
/* } */

/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
MS_STATUS TRANSCODER_FILTER::LoadConfiguration(void)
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
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxTranscoderOutputBufferSize",
											   &MaxTranscoderOutputBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load WriteThresholdPercentage */
    ms_status = CONFIG_MGR_GetValueSignedInt32("TranscodeWriteThresholdPercentage",
											   &WriteThresholdPercentage);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE3_0("Transcoder initiated");

XDEBUG_EXIT_POINT:
    return ms_status;
}

void TRANSCODER_FILTER::OutputBuffReleaseChunk(XULONG bytes_to_release)
{
    CDISERVER_TranscodeOutputReleaseChunk(m_output_buff_fd,
										  bytes_to_release,
										  CDIServerCallback,
										  this);
}

XBOOL TRANSCODER_FILTER::IsDataDiscardedEvent(int events)
{
    return XBOOLIFY(events & TRANSCODE_OUTPUT_EVENT_DATA_DISCARDED);
}

XBOOL TRANSCODER_FILTER::IsHighThresholdCrossedEvent(int events)
{
    return XBOOLIFY(events & TRANSCODE_OUTPUT_EVENT_HIGH_THRESHOLD_CROSSED);
}

XBOOL TRANSCODER_FILTER::IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type)
{
    return XBOOLIFY(type == E_CDISERVER_NFY_TYPE_TRANSCODER_STATUS);
}

XBOOL TRANSCODER_FILTER::IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type)
{
    return XBOOLIFY(type == E_CDISERVER_NFY_TYPE_TRANSCODER_CHUNK_RELEASED);
}


XBOOL TRANSCODER_FILTER::IsMetadataMonitorOverflow(int events)
{
    return XBOOLIFY(events & TRANSCODE_OUTPUT_EVENT_METADATA_OVERFLOW);
}

XBOOL TRANSCODER_FILTER::IsMetadataMonitorThresholdReached(int events)
{
    return XBOOLIFY(events & TRANSCODE_OUTPUT_EVENT_METADATA_THRESHOLD_REACHED);
}


void TRANSCODER_FILTER::GetOutputBufferStatus(void)
{
    CDISERVER_GetTranscoderOutputStatus(m_output_buff_fd,
										CDIServerCallback,
										this,this->m_is_eof_check);
}
/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::CDIServerCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: CDI server callback function
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerCallback");

    TRANSCODER_FILTER  	*p_this = (TRANSCODER_FILTER *)p_data->p_user_data;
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

	    XI64Set(&next_chunk_data.encoded_PTS, &ms_invalid_pts);
	    XI64Set(&next_chunk_data.decoded_PTS, &ms_invalid_pts);
		next_chunk_data.is_pts_same = XFALSE;
		if (p_data->data.transcoder_status_data.tx_metadata.read_blocks>0)
		{
			XDEBUG_TRACE1_2("Blocks read: %d status: %d (will consider PTS values from 1st block alone.)",
							p_data->data.transcoder_status_data.tx_metadata.read_blocks,
							p_data->ms_status);
			MS_ASSERT(MS_STATUS_OK==p_data->ms_status);

			p_this->HandleTranscodingMetadata(&(p_data->data.transcoder_status_data.tx_metadata),
					      &p_this->m_current_tx_pts,
					      &p_this->m_current_pos_by_time);

			XI64Set(&next_chunk_data.decoded_PTS,
                                        &p_data->data.transcoder_status_data.tx_metadata.rx_PTS);

			XI64Set(&next_chunk_data.encoded_PTS,
					&p_data->data.transcoder_status_data.tx_metadata.tx_PTS); /*basically, this chunk will be sent ALWAYS due to atomic unit of 1 in network*/
			/* Raising the item event is not required in evolution but it is required for wp2442 of fusion. */
			/*Raise Item Event with rx, tx PTS*/
			/*@todo add the data to dest content header*/

			next_chunk_data.is_pts_same = p_data->data.transcoder_status_data.tx_metadata.is_pts_same;

#ifdef SYSTEM_TYPE_FUSION
			ITEM_EVENT item_event;
			if (MS_STATUS_OK==p_data->ms_status)
			{
				item_event.u.encoded_RAI_PTS_pair.ms_status = p_data->ms_status;
				item_event.type = E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED;
				XI64Set(&item_event.u.encoded_RAI_PTS_pair.rx_PTS,
						&p_data->data.transcoder_status_data.tx_metadata.rx_PTS);
				XI64Set(&item_event.u.encoded_RAI_PTS_pair.tx_PTS,
						&p_data->data.transcoder_status_data.tx_metadata.tx_PTS);
				XI64Set(&item_event.u.encoded_RAI_PTS_pair.tx_offset,
						&p_data->data.transcoder_status_data.tx_metadata.offset);
				p_this->m_p_item_running_jobs->RaiseEvent(&item_event);
			}
#endif
		}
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

#ifdef TRANSCODER_PRINTOUTS
/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::EventManagerTimeoutCallback(EVENTMGR_NFY_DATA data)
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
    TRANSCODER_FILTER       *p_transcoder;
    DemuxBufferChunk   chunk_info;
    unsigned int       current_timeout_cback_time = MS_PORT_GetTimeInMilli();

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {

        p_transcoder = (TRANSCODER_FILTER*)data.data.event_occured_data.p_user_data;

        /* get next chunk */
        res = MS_ioctl(p_transcoder->m_output_buff_fd,
					   TRANSCODER_OUTPUT_NEXT_CHUNK,
					   &chunk_info);

        if(res != 0)
        {
            MS_ASSERT_ZERO("Failed to get next chunk from demux output");
        }

        XDEBUG_TRACE1_2("-MS_TRANSCODER_BUFFER- Time from last timeout c'back "
						"to current "
						"timeout c'back is: %u milli seconds"
						"Current buffer level is: %d bytes\n",
						(current_timeout_cback_time -
						 p_transcoder->m_last_timeout_cback_time),
                        (chunk_info.length + chunk_info.lengthAux));

        p_transcoder->m_last_timeout_cback_time = current_timeout_cback_time;

        /* do not register after the cancel job. don't think it may happen here anyway. */
        if (p_transcoder->m_should_register_to_output_buff_event == XTRUE)
        {
			EVENTMGR::RegisterEventNfyFunc(EventManagerTimeoutCallback,
										   -1, /* no fd */
										   0, /* no events */
										   100, /* timeout in msec */
										   p_transcoder, /* user data */
										   &p_transcoder->m_transcoder_printouts_timeout_reg_handle);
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
XULONG TRANSCODER_FILTER::CalculateBufferSize()
/*!<
  \Description: Calculates the buffer size for the  MS_JOB_ID_SET_BUFFER_SIZE job.
  \Parameters:
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateBufferSize");

    int lcm = m_packet_size;
    XULONG buffer_size;

    /* @tbd AKATZ, set buffer size should be internal calculation to remux
       with no depending on other filter (as in sharing this info can change on the fly)
       the buffer size should fit all available dest and should be kind of
       lcm for all possiable dest_quantum_size - for now hard coded value of the max - 4k */
/*     XDEBUG_TRACE1_1("ignore dest quantum size, and use disk sector size=%d", DISK_SECTOR_SIZE_4K); */
/*     lcm = MSUTILS::Lcm(DISK_SECTOR_SIZE_4K, m_packet_size); */

    /* CDI defines that the buffer size must be multiples of page size */
	lcm = MSUTILS::Lcm(lcm, MS_PORT_GetPageSize());

	/* @note for now the transcoder filter only works with muxed data, hence it's multiples of packet size
	   (188). We do not care about disk sectors or memory pages, as the data is going to be streamed
	   out to the network. if in the future we want the possibility to store on disk, need to add the lcm
	   of the disk sector size */
    buffer_size =
		MaxTranscoderOutputBufferSize - (MaxTranscoderOutputBufferSize % lcm);

    XDEBUG_TRACE1_2("-MS_TRANSCODER_BUFFER- Transcoder output buffer size will be %d , lcm is %d",
					buffer_size, lcm);
	m_mmaped_output_buffer.buffer_capacity = buffer_size;
	m_push_threshold = buffer_size * WriteThresholdPercentage / 100; /*set to 100 as of now, and *not* used in CDI server HandleTranscoderOutputSetThresholdAndSubEvents */
	XDEBUG_TRACE1_1("set threshold to %d",m_push_threshold);

    return buffer_size;
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::HandleResolveTranscoderDevicesJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_TRANSCODER_DEVICES job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \- p_user_data : Pointer to the remux filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveTranscoderDevicesJob");

    MS_DEVICE_TYPE devs_to_resolve[] = {E_MS_DEV_TYPE_VIDEO_ENCODER, E_MS_DEV_TYPE_AUDIO_ENCODER,
										E_MS_DEV_TYPE_MUXER,		E_MS_DEV_TYPE_TRANSCODER};

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_OUTPUT_DEVICES);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /* Ask the device resolver to resolve the devices */
    /* TODO: Resolve devices (only if needed) */
    XDEBUG_TRACE2_0("Requesting the device resolver to resolve the devices");
    DEVRESOLVER_ResolveDevice(m_p_item_running_jobs->GetXconnection(),
							  devs_to_resolve,
							  sizeof(devs_to_resolve)/sizeof(MS_DEVICE_TYPE),
							  this,
							  ResolveDevicesCallback);
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::HandleDevicesResolved(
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
    XBOOL             resolved_muxer = XFALSE;
    XBOOL             resolved_output = XFALSE;
	XBOOL             resolved_video_encoder = XFALSE;
	XBOOL             resolved_audio_encoder = XFALSE;
    MS_ASSERT(num_results == 4);

    for (i=0 ; i<num_results ; ++i)
    {
        if (p_results[i].resolve_status != MS_STATUS_OK)
        {
            XERR_RAISE(status, p_results[i].resolve_status);
        }

        switch (p_results[i].dev_type)
        {
		case E_MS_DEV_TYPE_VIDEO_ENCODER:
			memcpy(m_video_encoder_dev_name,
				   p_results[i].dev_path,
				   strlen(p_results[i].dev_path));
			resolved_video_encoder = XTRUE;
			XDEBUG_TRACE1_1("Resolved video encoder is %s",
							m_video_encoder_dev_name);
			break;
		case E_MS_DEV_TYPE_AUDIO_ENCODER:
			memcpy(m_audio_encoder_dev_name,
				   p_results[i].dev_path,
				   strlen(p_results[i].dev_path));
			resolved_audio_encoder = XTRUE;
			XDEBUG_TRACE1_1("Resolved audio encoder is %s",
							m_audio_encoder_dev_name);
			break;
		case E_MS_DEV_TYPE_MUXER:
			memcpy(m_mux_dev_name,
				   p_results[i].dev_path,
				   strlen(p_results[i].dev_path));
			resolved_muxer = XTRUE;
			XDEBUG_TRACE1_1("Resolved muxer is %s",
							m_mux_dev_name);
			break;
		case E_MS_DEV_TYPE_TRANSCODER:
			memcpy(m_output_buff_dev_name,
				   p_results[i].dev_path,
				   strlen(p_results[i].dev_path));
			resolved_output = XTRUE;
			XDEBUG_TRACE1_1("Resolved transcoder output is %s",
							m_output_buff_dev_name);
			break;

	    case E_MS_DEV_TYPE_REMUX:
	    case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    case E_MS_DEV_TYPE_CHUNK_INPUT:
	    case E_MS_DEV_TYPE_VIDEO_DECODER:
	    case E_MS_DEV_TYPE_AUDIO_DECODER:
            case E_MS_DEV_TYPE_CLOCK_SYNC:
	    case E_MS_DEV_TYPE_IP_FRONTEND:
	    case E_MS_DEV_TYPE_IP_DGREADER:
	    case E_MS_DEV_TYPE_GPDMA:
	    case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    case E_MS_DEV_TYPE_CMD:
	    case E_MS_DEV_TYPE_SUBTITLES_DECODER:
            case E_MS_DEV_TYPE_IPTV_INPUT:
                //case E_MS_DEV_TYPE_PCM_PLAYER:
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

    if (!resolved_muxer || !resolved_output || !resolved_video_encoder || !resolved_audio_encoder)
    {
        MS_ASSERT_ZERO("Did not resolve all the required devices");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }


XDEBUG_EXIT_POINT:
    NotifyJobDone(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES, status);
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::HandleStartTranscodingDevicesJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_START_TRANSCODING_DEVICES job
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (stop on undo).
  \- p_user_data : Pointer to the filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartTranscodingDevicesJob");
    CMD reset_cmd;

    MS_ASSERT(job_id == MS_JOB_ID_START_TRANSCODING_DEVICES);
	switch (operation)
	{
	case E_JOB_OPERATION_DO:

	    /* first notify dest to reset possible previous EOF state. Use the Command function of the parent class. */
	    XDEBUG_TRACE1_0("Sending RESET_EOF command to dest before starting the devices");
            reset_cmd.type = E_CMD_TYPE_DEST;
	    reset_cmd.data.dest_cmd.tag = E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE;
	    reset_cmd.data.dest_cmd.data.edge_of_file_info.reset_previous_state = true;
	    Command(&reset_cmd);
		ResetPosAndPts();

	    CDISERVER_StartTranscodingDevices(
		m_p_item_running_jobs->GetXconnection(),
		m_audio_encoder_fd,
		m_video_encoder_fd,
		StartTranscodingCallback,
		this);
	    break;
	case E_JOB_OPERATION_UNDO:
		CDISERVER_StopTranscodingDevices(
			m_p_item_running_jobs->GetXconnection(),
			m_audio_encoder_fd,
			m_video_encoder_fd,
			StopTranscodingCallback,
			this);
		break;
	default:
	    MS_ASSERT_ZERO("Wrong operation");
	    break;
	}

}

/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::HandlePrepareTranscodingDevicesJob(
	uint32_t        job_id,
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_TRANSCODING_DEVICES job
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (stop on undo).
  \- p_user_data : Pointer to the filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareTranscodingDevicesJob");

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_TRANSCODING_DEVICES);
	switch (operation)
	{
	case E_JOB_OPERATION_DO:
		CDISERVER_PrepareTranscodingDevices(
			m_audio_encoder_dev_name,
			m_video_encoder_dev_name,
			PrepareTranscodingDevicesCallback,
			this);
		break;
	case E_JOB_OPERATION_UNDO:
		CDISERVER_TerminateTranscodingDevices(
			m_audio_encoder_fd,
			m_video_encoder_fd,
			TerminateTranscodingDevicesCallback,
			this);
		break;
	default:
		MS_ASSERT_ZERO("Wrong operation");
		break;
	}

}

/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::PrepareTranscodingDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from CDI server when the preapre output devices
  request is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareOutputDevicesCallback");

    TRANSCODER_FILTER      *p_output = (TRANSCODER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");
    MS_ASSERT(E_CDISERVER_NFY_TYPE_TRANSCODING_READY==p_data->type);

	p_output->m_audio_encoder_fd = p_data->data.transcoding_ready_data.audio_encoder_fd;
	p_output->m_video_encoder_fd = p_data->data.transcoding_ready_data.video_encoder_fd;
    /* if cdi device preparation failed, p_data->ms_status will hold
       the error status and the prepare_job will fail */

    p_output->NotifyJobDone(MS_JOB_ID_PREPARE_TRANSCODING_DEVICES,
							p_data->ms_status);
}


/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::TerminateTranscodingDevicesCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server when the record/transcoding devices have
  been terminated.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateTranscodingDevicesCallback");

    TRANSCODER_FILTER      *p_this = (TRANSCODER_FILTER *)p_data->p_user_data;

	uint32_t job_id = MS_JOB_ID_PREPARE_TRANSCODING_DEVICES;
    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_TRANSCODING_TERMINATED);

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("terminating transcoding devices failed!!");
    }
    p_this->NotifyJobUndone(job_id);
}


/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::HandleSetThresholdSubscribeEventsJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleSetThresholdSubscribeEventsJob");
    MS_ASSERT(job_id == MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);
    switch (operation)
	{
	case E_JOB_OPERATION_DO:

		CDISERVER_OutputSetThresholdAndSubEvents(
			E_MS_DEV_TYPE_TRANSCODER,
			m_output_buff_fd,
			m_push_threshold,
			TRANSCODE_OUTPUT_EVENT_HIGH_THRESHOLD_CROSSED |
			TRANSCODE_OUTPUT_EVENT_DATA_DISCARDED
/*          not really having need of this in the current implementation*/
/* 			| TRANSCODE_OUTPUT_EVENT_METADATA_THRESHOLD_REACHED | */
			/* 			TRANSCODE_OUTPUT_EVENT_METADATA_OVERFLOW */,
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

void TRANSCODER_FILTER::StartTranscodingCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the start output request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartTranscodingCallback");

    TRANSCODER_FILTER      *p_this = (TRANSCODER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_STARTED);

    if (p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to start transcoding");
    }
	/*doesn't really belong here but rather in start output
	  but that is done in parent for remux as well, so we better do it here after output had
	  already been started. We will only assert on status in the callback and not really
	  wait for it to notify this unrelated job done - Ilya.
	 */
	CDISERVER_UpdateTranscoderMuxerMonitor(p_this->m_p_item_running_jobs->GetXconnection(),
										   p_this->m_mux_fd,
										   0,
										   MUXER_EVENT_DATA_PROCESSING_COMPLETED, /*new*/
										   MuxerEventsCallback, /*proxy*/
										   RegisterDevicesCallback, /*server*/
										   p_this);

    p_this->NotifyJobDone(MS_JOB_ID_START_TRANSCODING_DEVICES,
							p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::StopTranscodingCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server when the output stop request
  is complete
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopTranscodingCallback");

    TRANSCODER_FILTER      *p_this = (TRANSCODER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_STOPPED);

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to stop transcoding");
    }
	p_this->NotifyJobUndone(MS_JOB_ID_START_TRANSCODING_DEVICES);
}


/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data)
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

    TRANSCODER_FILTER      *p_transcoder = (TRANSCODER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_THRESHOLD_SET);

    if (p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("Failed to to set threshold and subscribe events");
    }
    p_transcoder->NotifyJobDone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
								p_data->ms_status);
}

void TRANSCODER_FILTER::RegisterDevicesCallback(
	_in_ CDISERVER_NFY_DATA *data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterDevicesCallback");
    XDEBUG_TRACE1_0("In");
	MS_ASSERT(data->type==E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_REGISTER ||
			  data->type==E_CDISERVER_NFY_TYPE_MUXER_MONITOR_UPDATED);
	MS_ASSERT(data->ms_status==MS_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
void TRANSCODER_FILTER::StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server when the output stop request
  is complete
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopOutputDevicesCallbackHandler");

    TRANSCODER_FILTER      *p_output = (TRANSCODER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED);

    XDEBUG_TRACE1_0("E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED");

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to stop output");
    }
    else
    {
	if (p_output != NULL)
	{
	    XDEBUG_TRACE1_1("output has stopped, fd = %d", p_output->m_mux_fd);
	}
	else
	{
	    XDEBUG_WARN1_0("p_output is null");
	}
    }
	//moved to flushoutputcallback p_output->NotifyJobUndone(MS_JOB_ID_START_OUTPUT);
}

void TRANSCODER_FILTER::FlushOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server when the output flush request
  is complete
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlushOutputDevicesCallbackHandler");

    TRANSCODER_FILTER      *p_output = (TRANSCODER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_FLUSHED);

    XDEBUG_TRACE1_0("E_CDISERVER_NFY_TYPE_OUTPUT_FLUSHED");

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to flush output");
    }
    else
    {
        XDEBUG_TRACE1_1("output has flushed, fd = %d", p_output->m_mux_fd);
    }
	p_output->NotifyJobUndone(MS_JOB_ID_START_OUTPUT);
}

void TRANSCODER_FILTER::MuxerEventsCallback(
    int    fd,
    void  *p_user_data,
    int    events,
    int    monitor_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MuxerEventsCallback");

    /*
       NOTE: This function is being called from the CDI PROXY
       context.
    */
    TRANSCODER_FILTER *p_transcoder = (TRANSCODER_FILTER*)p_user_data;
    XDEBUG_ASSERT(p_transcoder->m_mux_fd == fd);


    XDEBUG_TRACE1_3("muxer fd = %d, events = %d, "
		    "time = %u",
		    fd,
		    events,
		    MS_PORT_GetTimeInMilli());
	/*there should only be one, actually*/
	XDEBUG_ASSERT(MUXER_EVENT_DATA_PROCESSING_COMPLETED==events);
	CDISERVER_UpdateTranscoderMuxerMonitor(p_transcoder->m_p_item_running_jobs->GetXconnection(),
										   p_transcoder->m_mux_fd,
										   MUXER_EVENT_DATA_PROCESSING_COMPLETED,
										   0, /*new*/
										   MuxerEventsCallback, /*proxy, won't be called again*/
										   RegisterDevicesCallback, /*server*/
										   p_transcoder);
	CDISERVER_FlushOutput(E_MS_DEV_TYPE_TRANSCODER,
						  p_transcoder->m_p_item_running_jobs->GetXconnection(),
						  p_transcoder->m_output_buff_fd,
						  FlushOutputDevicesCallbackHandler,
						  p_transcoder);
}



/*---------------------------------------------------------------------------*/
XBOOL TRANSCODER_FILTER::HandleJobInternal(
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
		HandleResolveTranscoderDevicesJob(job_id, operation);
		was_handled = XTRUE;
		break;
	case MS_JOB_ID_PREPARE_TRANSCODING_DEVICES:
		HandlePrepareTranscodingDevicesJob(job_id, operation);
		was_handled = XTRUE;
		break;
	case MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS:
		HandleSetThresholdSubscribeEventsJob(job_id, operation);
		was_handled = XTRUE;
		break;
	case MS_JOB_ID_START_TRANSCODING_DEVICES:
		HandleStartTranscodingDevicesJob(job_id, operation);
		was_handled = XTRUE;
		break;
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
void TRANSCODER_FILTER::NotifyOutputBufferEventsJobUndone(void)
{
    NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);
}

/** 
 * @brief handle Transcoding metadata that is being read on every chunk.
 *        1. calculate current position by time
 *        2. update p_next_chunk_data members - tx PTS and time stamp.
 *        3. notify item with rx PTS, tx PTS and the current position.
 *         
 * @param tx_metadata - transcoding metadata 
 * @param p_current_tx_pts - current transcoded pts 
 * @param p_current_pos_by_time - current transcoded position
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void TRANSCODER_FILTER::HandleTranscodingMetadata(
    _in_  CDISERVER_TRANSCODER_METADATA *p_tx_metadata,
    _out_ XI64                          *p_current_tx_pts,
    _out_ XI64                          *p_current_pos_by_time)
{
    ITEM_EVENT item_event;
    ITEM_VARIABLE item_var; 
    XI64 pts_diff, msec_passed, xi64_90, current_pos_by_time;
    
    XDEBUG_DEFINE_FUNC_INFO("HandleTranscodingMetadata");
    
    /* save first PTS and seek position */
    if (WAS_XI64_SET(m_first_pts_after_start_transcoding) == false)
    {
        XI64Set(&m_first_pts_after_start_transcoding, &p_tx_metadata->tx_PTS);
    }
    else
    {
        MSUTILS::XI64Low(&m_first_pts_after_start_transcoding);
    }
    
    if(!XI64GE(&p_tx_metadata->tx_PTS, &m_first_pts_after_start_transcoding))
    {
        XDEBUG_ERR1_4("Driver's bug: current PTS [%u,%d] is smaller than m_first_pts_after_start_transcoding [%u,%d]",
              MSUTILS::XI64Hi(&p_tx_metadata->tx_PTS),
              MSUTILS::XI64Low(&p_tx_metadata->tx_PTS),
              MSUTILS::XI64Hi(&m_first_pts_after_start_transcoding),
              MSUTILS::XI64Low(&m_first_pts_after_start_transcoding));
    }

    /* query item for the last seek position */
    m_p_item_running_jobs->GetVariable(E_ITEM_VAR_TYPE_SEEK_POSITION, &item_var);

    /* calc the current position */
    XI64SetLong(&xi64_90, 0, 90);
    XI64Sub(&pts_diff, &p_tx_metadata->tx_PTS, &m_first_pts_after_start_transcoding);
    XI64Div(&msec_passed, &pts_diff, &xi64_90);    
    XI64Add(&current_pos_by_time, &item_var.u.seek_pos.time_pos, &msec_passed);

    XDEBUG_TRACE1_4("msec_passed [%u,%d], current position [%u,%d] ",
            MSUTILS::XI64Hi(&msec_passed),
            MSUTILS::XI64Low(&msec_passed),
            MSUTILS::XI64Hi(&current_pos_by_time),
            MSUTILS::XI64Low(&current_pos_by_time));

    /* update out params */
    XI64Set(p_current_tx_pts, &p_tx_metadata->tx_PTS);
    XI64Set(p_current_pos_by_time, &current_pos_by_time);

    /* raise Item Event with rx PTS, tx PTS and the current offset */
    item_event.u.encoded_RAI_PTS_pair.ms_status = MS_STATUS_OK;
    item_event.type = E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED;
    XI64Set(&item_event.u.encoded_RAI_PTS_pair.rx_PTS, 
            &p_tx_metadata->rx_PTS);
    XI64Set(&item_event.u.encoded_RAI_PTS_pair.tx_PTS, 
        &p_tx_metadata->tx_PTS);
    XI64Set(&item_event.u.encoded_RAI_PTS_pair.tx_offset, 
        &current_pos_by_time);
    m_p_item_running_jobs->RaiseEvent(&item_event);
}

/** 
 * @brief handle Reseting the PTS and POS values
 * @sa 
 */
void TRANSCODER_FILTER::ResetPosAndPts()
{
    RESET_XI64(m_first_pts_after_start_transcoding);
    RESET_XI64(m_current_tx_pts);
    RESET_XI64(m_current_pos_by_time);
}

