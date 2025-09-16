
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Disk destination filter implementation

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stddef.h>    /* for using the 'offsetof' function */
#include <string.h>    /* for using the 'memset' function */

#include "diskdest.hpp"
#include "ms_common.hpp" /* for MS_StatusToString */
#include "item.hpp"
#include "memory_mgr.hpp"  /* for memory allocation */
#include "filter.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */
#include "monitor.hpp"
#endif /* DISABLE_MONITOR */

/* project include files */
extern "C" {
#include "ms_xdebug.h"
#include "ms_types.h"
#include "config_mgr.h"
#include "fs_server.h"
#include "graphs.h"
#include "ms_port.h"
#ifdef ENABLE_PVR /* diskdest can work w/o PVR. In this case MDI not needed */
#include "mdi_server.h"
#endif /* ENABLE_PVR */
}

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DISKDEST_FILE_ID, "DISKDEST");

/* @todo move to FS SERVER header file ? being used both here and in disksrc */
#define FS_SUCCESS_CODE(x) (((x) == E_FSSERVER_STATUS_SUCCESS) || \
       ((x)== E_FSSERVER_STATUS_BOF) || ((x)== E_FSSERVER_STATUS_EOF))

#define READ_SUCCEEDED(response_ext_read) \
        (FS_SUCCESS_CODE((response_ext_read).seek_stat) && \
        FS_SUCCESS_CODE((response_ext_read).read_stat) && \
        FS_SUCCESS_CODE((response_ext_read).get_boundaries_stat) && \
        FS_SUCCESS_CODE((response_ext_read).read_aux_stat))

#define DEMUX_BUFFER_THRESHOLD_CROSSED_PERCENTAGE 100
#define DEMUX_BUFFER_THRESHOLD_CROSSED_TIME_FACTOR 0 
/* end todo */

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


XLONG DISKDEST_FILTER::MaxLocalRecordings; /* max num of intermediate buffers in MS */
XLONG DISKDEST_FILTER::MaxFileTransfers;   /* max num of intermediate buffers in MS */

XULONG DISKDEST_FILTER::FileSystemAlignment = 0;
XULONG DISKDEST_FILTER::DiskSectorSize = 0;

XLONG  DISKDEST_FILTER::MaxDiskDestBufferSize;
XLONG  DISKDEST_FILTER::DemuxOutputTimeoutForRecord;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<< diskdest interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS DISKDEST_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DISKDEST_Init");

    MS_STATUS status = MS_STATUS_OK;

    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* init (declare memory) for the intermediate buffers
       for ALL diskdest filters */
    status = InitDiskDestBuffers();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_OPEN_RECORDING_FILE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleOpenRecordingFileJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_ALLOCATE_LAST_QUANTUM_BUFFER,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleAllocateLastQuantumBufferJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleFileReadLastRecordedQuantumJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleAlignWriteLastQuantumToFileJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleMdiReportAddedNullPacketsJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_MDI_TRUNCATE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleMdiTruncateJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_VFS_REPORT_END_RECORD_BYTE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleVfsReportEndRecordedByteJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_SAVE_PRIVATE_DATA_IF_NEEDED,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleSavePrivateDataJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_DISKDEST_GET_PACKET_SIZE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleGetPacketSizeJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_DISKDEST_DETERMINE_QUANTUM_SIZE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleDetermineQuantumSizeJob);
    
    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_SET_DEST_REQUIREMENT_INFO,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleSetDestRequirementInfoJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_VFS_REPORT_SEGMENTED_DOWNLOAD_STATE,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleVfsReportSegmentedDownloadState); 

#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */
    /* register monitor handler */
    ITEM::RegisterFilterMonitorHandler(
	E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES,
	E_MS_FILTER_TYPE_DISK_DEST,
	HandleBytesProgressMonitorRequest);
#endif /* DISABLE_MONITOR */

XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
void DISKDEST_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS DISKDEST_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
/* Note: Constructor assumes we use custom "new" function that clears memory */
DISKDEST_FILTER::DISKDEST_FILTER(_in_ ITEM               *p_item) :
    MS_FILTER(p_item), MS_DEST_PUSH()
{
    /* init super classes */
    m_type = E_MS_FILTER_TYPE_DISK_DEST;
    m_num_items = 0;

    /* set the initial item */
    m_p_item = p_item;

    /* initialize number of bytes written */
    XI64Set(&m_bytes_written, &ms_zero64);

    m_saving_pmt = XFALSE;
    m_client_expects_pmt_callback = XFALSE;

    /* We're not doing a job at the start */
    m_doing_job = XFALSE;
 
    m_fsm_state = E_DISKDEST_FSM_STATE_NOT_RUNNING;

    m_p_quantum_buffer = NULL;
    m_p_allocated_memory = NULL;

    /* initiate the number of padding bytes */
    m_num_bytes_padding = 0;
    m_is_writing_last_quantum = XFALSE;

    /* reset the fs_handle struct*/    
    m_fs_info.file_handle        = -1;
    m_fs_info.vfs_session_handle = MS_VFS_SESSION_HANDLE_ILLEGAL;
    memset(m_fs_info.file_name, 0, MS_VFS_MAX_PATH_SIZE);

    /* initiate end file bytes and time */
    XI64Set(&m_end_byte, &ms_zero64);
    XI64Set(&m_end_time_milli, &ms_zero64);

    /*write offset (seek)*/
    XI64Set(&m_seek_file_offset64, &ms_zero64);
    
    m_seek_origin = MS_SEEK_MODE_CUR;
    
    m_disk_sector_size = 0; 
    m_job_id = 0; 
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    m_packet_size = 0;
    m_write_quantum_size = 0; 
    m_pending_private_data_size = 0;
    m_disk_required_alignment = 0;

    return;
}

/*===========================================================================*/
DISKDEST_FILTER::~DISKDEST_FILTER()
{
    return;
}

#ifdef ENABLE_PVR /* MDI Server used only if PVR is enabled */
/*===========================================================================*/
void DISKDEST_FILTER::SavePrivateData(_in_ XULONG           size,
					     _in_ const void       *p_data)
{
    FSM_DATA  fsm_data;

    fsm_data.save_pmt_data.size = size;
    fsm_data.save_pmt_data.p_data = p_data;

    /* send event to fsm */
    Fsm(E_FSM_EVENT_SAVE_PMT_DATA,
	&fsm_data);

    return;
}
#endif /* ENABLE_PVR */

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::AttachFilter(_in_ ITEM                  *p_item,
			  _in_ ATTACH_FILTER_TYPE    type,
			  _in_ void                  *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_SRC_PUSH *p_other_src_push;

    switch(type)
    {
	case E_ATTACH_DEST_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid attach filter type");
	    break;

        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
					 E_ATTACH_DEST_PUSH,
					 (MS_DEST_PUSH*)this);
            break;

        case E_ATTACH_SOURCE_PUSH:
            p_other_src_push = (MS_SRC_PUSH*)p_other;
            p_other_src_push->AttachDest(p_item,
					 this);
            break;
    }/* switch */

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::DetachFilter(_in_ ITEM                  *p_item,
					  _in_ ATTACH_FILTER_TYPE    type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch(type)
    {
	case E_ATTACH_DEST_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid detach filter type");
	    break;

        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
    }/* switch */
    return;
}


/*---------------------------------------------------------------------------*/
MS_FILTER *DISKDEST_FILTER::GetSource(_in_ ITEM         *p_item)
{
    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DISKDEST_FILTER::GetDest(_in_ ITEM         *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*<<<<<<<<<<<<<<<<<<<<< dest push interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::AttachSource(_in_ ITEM            *p_item,
				   _in_ MS_SRC_PUSH     *p_src)
{
    m_p_attached_src = p_src;

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::DetachSource(_in_ ITEM            *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DISKDEST_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::Command(_in_  MS_SRC_PUSH   *p_caller,
				     _in_  const DEST_CMD    	*p_command)
{

    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    FSM_DATA        fsm_data;
    SRC_CMD         cmd;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
	case E_DEST_CMD_SEEK_WRITE_TAG:

	    /*logic exsists, but not tested, currently it shouldnt happen*/
	    MS_ASSERT(p_command->data.seek_write_data.origin != MS_SEEK_MODE_CUR);

	    /* set new offset and origin for the next write.
	              if no write has been done since the last "seek_write" command,
		      offset will be the sum of the "old" offset and the new one */
	    if(p_command->data.seek_write_data.origin == MS_SEEK_MODE_CUR)
	    {
			XI64Add(&(m_seek_file_offset64),
				&(m_seek_file_offset64),
				&(p_command->data.seek_write_data.write_offset));
	    }
	    else
	    {
			XI64Set(&(m_seek_file_offset64),&(p_command->data.seek_write_data.write_offset));
			m_seek_origin = p_command->data.seek_write_data.origin;
	    }

	    XDEBUG_TRACE3_4("p_this = %p, Setting write offset to %#x:%#x, origin = %d",
			    this,
		    MSUTILS::XI64Hi(&m_seek_file_offset64),
		    MSUTILS::XI64Low(&m_seek_file_offset64),
		    m_seek_origin);

	    break;

	case E_DEST_CMD_UPDATE_FILE_TAG:
	    /* we want to close an open file */
	     if (p_command->data.update_file_data.open_file == XFALSE)
	    {
			/* If there's no open file */
			if (m_fs_info.file_handle == -1)
			{
				MS_ASSERT_ZERO("Can't close an already closed file!");
				cmd.tag = E_SRC_CMD_FILE_READY;
				cmd.data.file_ready_data.ms_status = MS_STATUS_ERROR;
				m_p_attached_src->Command(this,&cmd);

			}
			else /* There was an open file handle */
			{
				XDEBUG_TRACE1_1("Closing file handle %d",
					m_fs_info.file_handle);
				 Fsm(E_FSM_EVENT_CLOSE_FILE, &fsm_data);
			}
	    }
	    else
		/* We want to have a new file open */
	    {
			/* There is a file open now */
			if (m_fs_info.file_handle != -1)
			{
				XDEBUG_ERR1_1("Can't open a new file; file handle %d is already open!",
					m_fs_info.file_handle);
				MS_ASSERT_ZERO("Can't open a new file with a file already open");
				cmd.tag = E_SRC_CMD_FILE_READY;
				cmd.data.file_ready_data.ms_status = MS_STATUS_ERROR;
				m_p_attached_src->Command(this,&cmd);
			}
			else /* No files are currently open */
			{
				XDEBUG_TRACE1_1("Opening file %s",
					p_command->data.update_file_data.p_file_name);
				fsm_data.update_file_data.p_file_name = 
						p_command->data.update_file_data.p_file_name;
				fsm_data.update_file_data.append_to_file = 
						p_command->data.update_file_data.append_to_file;
				Fsm(E_FSM_EVENT_OPEN_FILE, &fsm_data);
			}
		}
	    break;
	    
	case E_DEST_CMD_SET_SPEED_TAG:
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
	    break;

	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    XDEBUG_ASSERT_ZERO("Illegal Command in DISKDEST");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::QueryProp(_in_ MS_SRC_PUSH     *p_caller,
			       _in_ DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    switch(p_query->tag)
    {
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TAG_MAX_SPEED:
	case E_DEST_QUERY_TAG_LAST_FILTER_POS:
	case E_DEST_QUERY_TYPE_LAST:
	    MS_ASSERT_ZERO("Unexpected query in Diskdest");
	    break;

        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            p_query->data.read_requirements_data.quantum_size_bytes =
		m_write_quantum_size;
            p_query->data.read_requirements_data.alignment_bytes =
		m_disk_required_alignment;
            p_query->data.read_requirements_data.read_timeout =
		DemuxOutputTimeoutForRecord;

            XDEBUG_TRACE1_3(
		"OUT p_query->data.quantum_data.num_bytes= %d "
		"p_query->data.read_requirements_data.alignment_bytes = %d "
		"p_query->data.read_requirements_data.read_timeout = %d",
		p_query->data.read_requirements_data.quantum_size_bytes,
		p_query->data.read_requirements_data.alignment_bytes,
		p_query->data.read_requirements_data.read_timeout);
            break;

	case E_DEST_QUERY_TAG_FILE_SIZE:
	    XI64Set(&(p_query->data.file_size_data.num_bytes),
		    &(m_opened_file_size64));
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::ReadNeeded(
    _in_ MS_SRC_PUSH                  *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_info)
{
    FSM_DATA data;

    data.p_read_needed_info = p_info;
    Fsm(E_FSM_EVENT_READ_NEEDED, &data);

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH     *p_caller)
{
    /* since can't cancel a read to the file system server - ignore
       this function */
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH     *p_caller)
{
    /* this filter is not holding any data in buffers -
       so nothing to be done  */
    m_p_attached_src->EmptyBuffersDone(this,
				       MS_STATUS_OK);
}


/*<<<<<<<<<<<<<<<<<<<<<<< diskdest FSM implementation >>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::SetFsmState(_in_ DISKDEST_FSM_STATE    new_state)
/*!<
  \Description: Changes state of diskdest FSM
  \Parameters:
  \- new_state: the state to switch into
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");

    XDEBUG_TRACE2_0("Changing DiskDest's FSM state: " );
    XDEBUG_TRACE2_1("from old state = %s " ,DiskDestFsmStateToString(m_fsm_state));
    XDEBUG_TRACE2_1("to new state = %s",  DiskDestFsmStateToString(new_state));

    m_fsm_state = new_state;

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::Fsm(_in_ FSM_EVENT          event,
				 _in_ FSM_DATA           *p_data)
/*!<
  \Description: Final state machine of diskdest filter
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE2_2("Diskdest %#x in FSM state = %s",
		    this,
		    DiskDestFsmStateToString(m_fsm_state));

    MS_ASSERT((m_fsm_state > E_DISKDEST_FSM_STATE_INVALID) &&
	      (m_fsm_state < E_DISKDEST_FSM_STATE_LAST));

    switch (m_fsm_state)
    {
	case E_DISKDEST_FSM_STATE_INVALID:
	case E_DISKDEST_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Invalid state in Diskdest FSM");
	    /*ignore*/
	    break;

	case E_DISKDEST_FSM_STATE_NOT_RUNNING:
	    FsmNotRunningState(event, p_data);
	    break;

	case E_DISKDEST_FSM_STATE_WAITING_FILE_READY:
	    FsmWaitingFileReadyState(event,p_data);
	    break; 

	case E_DISKDEST_FSM_STATE_WAITING_FILE_READY_2SET_INFO_JOB:
	    FsmWaitingFile4SetInfoJobState(event,p_data);
	    break; 

        case E_DISKDEST_FSM_STATE_WAITING_READ_NEEDED:
            FsmWaitingReadNeededState(event,
				      p_data);
	    break;

        case E_DISKDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:
            FsmWaitingFirstReadNeededState(event,
					   p_data);
	    break;

        case E_DISKDEST_FSM_STATE_WAITING_DISK_WRITE_COMPLETE:
	    FsmWaitingDiskWriteCompleteState(event,
					     p_data);
	    break;
    }/* switch */
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FsmNotRunningState(_in_ FSM_EVENT          event,
					 _in_ const FSM_DATA    *p_data)
/*!<
  \Description: Final state machine state, when not running yet
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmNotRunningState");

    /* SAVE_PMT_FSM_DATA  *p_save_pmt_fsm_data = &p_data->save_pmt_data; */

    XDEBUG_TRACE3_1("Diskdest FSM event = %s",
		    DiskDestFsmEventToString(event));

    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      (event < E_FSM_EVENT_LAST));

    switch(event)
    {
	case E_FSM_EVENT_OPEN_FILE:
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_FILE_READY);
	    HandleOpen(p_data->update_file_data.p_file_name,
		       p_data->update_file_data.append_to_file);
            break;

        case E_FSM_EVENT_SAVE_PMT_DATA:
	    /* After the BDL Change, this will almost never happen */
	    /* keep private data and its size in diskdest struct,
	       the data will be passed on to metadata after the filter is
	       running */
	    SavePmtData(p_data);
	    break;

	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	case E_FSM_EVENT_DISK_WRITE_COMPLETE:
	case E_FSM_EVENT_FILE_CLOSED:
	case E_FSM_EVENT_FILE_OPENED:
	case E_FSM_EVENT_CLOSE_FILE:
	case E_FSM_EVENT_READ_NEEDED:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmNotRunningState");
	    /*ignore*/
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FsmWaitingFile4SetInfoJobState(_in_ FSM_EVENT          event,
						      _in_ FSM_DATA           *p_data)
/*!<
  \Description: Final state machine for waiting file ready during
                 MS_JOB_ID_SET_DEST_REQUIREMENT_INFO job state
  \Parameters: 
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitingFile4SetInfoJobState");
    
    XDEBUG_TRACE3_1("Diskdest FSM event = %s",
		    DiskDestFsmEventToString(event));     
    
    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      ( event < E_FSM_EVENT_LAST));
    
    switch(event)
    {
	case E_FSM_EVENT_FILE_OPENED:
	    /* We always go to WAITING_FIRST_READ_NEEDED, regardless of what's in p_fs_response */
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED);
	    HandleFileOpened(p_data->p_fs_response);
	    CompleteSetDestRequirementInfoJob();
	    break;

	case E_FSM_EVENT_FILE_CLOSED:
	    /* We always go to NOT_RUNNING, regardless of what's in p_fs_response */
	    SetFsmState(E_DISKDEST_FSM_STATE_NOT_RUNNING);
	    HandleFileClosed(p_data->p_fs_response);
	    CompleteSetDestRequirementInfoJob();
	    break;

	case E_FSM_EVENT_SAVE_PMT_DATA:
	    SavePmtData(p_data);
	    break;

	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	case E_FSM_EVENT_INVALID:    
	case E_FSM_EVENT_LAST:
	case E_FSM_EVENT_DISK_WRITE_COMPLETE:
	case E_FSM_EVENT_READ_NEEDED:
	case E_FSM_EVENT_CLOSE_FILE:
	case E_FSM_EVENT_OPEN_FILE:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitingFile4SetInfoJobState");
	    /*ignore*/
	    break;
    }/* switch */
    return;
}


/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FsmWaitingFileReadyState(_in_ FSM_EVENT          event,
						      _in_ FSM_DATA           *p_data)
/*!<
  \Description: Final state machine for waiting file ready state
  \Parameters: 
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitingFileReadyState");
    
    XDEBUG_TRACE3_1("Diskdest FSM event = %s",
		    DiskDestFsmEventToString(event));     
    
    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      ( event < E_FSM_EVENT_LAST));
    
    switch(event)
    {
	case E_FSM_EVENT_FILE_OPENED:
		/* We always go to WAITING_FIRST_READ_NEEDED, regardless of what's in p_fs_response */
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED);
	    HandleFileOpened(p_data->p_fs_response);
	    break;
	case E_FSM_EVENT_FILE_CLOSED:
	    /* We always go to NOT_RUNNING, regardless of what's in p_fs_response */
	    SetFsmState(E_DISKDEST_FSM_STATE_NOT_RUNNING);
	    HandleFileClosed(p_data->p_fs_response);
	    break;

	case E_FSM_EVENT_SAVE_PMT_DATA:
	    SavePmtData(p_data);
	    break;
	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_FILE_READY_2SET_INFO_JOB);
	    break;

	case E_FSM_EVENT_INVALID:    
	case E_FSM_EVENT_LAST:
	case E_FSM_EVENT_DISK_WRITE_COMPLETE:
    case E_FSM_EVENT_READ_NEEDED:
	case E_FSM_EVENT_CLOSE_FILE:
	case E_FSM_EVENT_OPEN_FILE:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitingFileReadyState");
	    /*ignore*/
	    break;
    }/* switch */
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FsmWaitingFirstReadNeededState(_in_ FSM_EVENT          event,
						     _in_ const FSM_DATA    *p_data)
/*!<
  \Description: Final state machine for waiting first read needed state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitingFirstReadNeededState");

    XDEBUG_TRACE3_1("Diskdest FSM event = %s",
		    DiskDestFsmEventToString(event));

    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      ( event < E_FSM_EVENT_LAST));

    switch(event)
    {
	case E_FSM_EVENT_CLOSE_FILE:
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_FILE_READY);
	    HandleClose();
            break;
	    
        case E_FSM_EVENT_READ_NEEDED:
	    /* saving the previously PMT stored data if any */
	    if(m_pending_private_data_size > 0)
	    {
		/* client does not expect another  callback */
		m_client_expects_pmt_callback = XFALSE;
		
		SavePmtDataInternal(m_pending_private_data_size,
				    m_p_private_data,
				    XTRUE,
				    SavePrivateDataCallback);
		m_pending_private_data_size = 0;
	    }
	    /* write to disk/buffer and set state if needed */
	    HandleWrite(p_data->p_read_needed_info);
	    break;
	    
	case E_FSM_EVENT_SAVE_PMT_DATA:
	    SavePmtData(p_data);
	    break;
	    
	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_DISK_WRITE_COMPLETE:
	case E_FSM_EVENT_FILE_CLOSED:
	case E_FSM_EVENT_FILE_OPENED:
	case E_FSM_EVENT_OPEN_FILE:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitingReadNeededState");
	    /*ignore*/
	    break;
    }/* switch */
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FsmWaitingReadNeededState(_in_ FSM_EVENT          event,
						_in_ const FSM_DATA    *p_data)
/*!<
  \Description: Final state machine for waiting read needed state
  \Parameters:
  \- event: Event occured
    \- p_data: Pointer to the attached data sent with the event
    \Temporal Properties: Synchronous, Long
    \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitingReadNeededState");
    
    XDEBUG_TRACE1_1("Diskdest FSM event = %s",
		    DiskDestFsmEventToString(event));
    
    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      ( event < E_FSM_EVENT_LAST));
    
    switch(event)
    {
	case E_FSM_EVENT_CLOSE_FILE:
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_FILE_READY);
	    HandleClose();
            break;
	    
        case E_FSM_EVENT_READ_NEEDED:
	    /* write to disk/buffer and set state if needed */
	    HandleWrite(p_data->p_read_needed_info);
  	    break;
	    
	case E_FSM_EVENT_SAVE_PMT_DATA:
#ifdef ENABLE_PVR /* MDI Server only if PVR is enabled */
	    /* client expects a callback */
	    m_client_expects_pmt_callback = XTRUE;
	    SavePmtDataInternal(p_data->save_pmt_data.size,
				p_data->save_pmt_data.p_data,
				XFALSE,
				SavePrivateDataCallback);
#endif /* ENABLE_PVR */
	    break;

	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_DISK_WRITE_COMPLETE:
	case E_FSM_EVENT_FILE_CLOSED:
	case E_FSM_EVENT_FILE_OPENED:
	case E_FSM_EVENT_OPEN_FILE:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("Invalid event in FsmWaitingReadNeededState");
	    /*ignore*/
	    break;
    }/* switch */
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FsmWaitingDiskWriteCompleteState(
    _in_ FSM_EVENT          event,
    _in_ FSM_DATA           *p_data)
/*!<
  \Description: Final state machine for waiting disk write complete state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmWaitingDiskWriteCompleteState");

    XDEBUG_TRACE3_1("Diskdest FSM event = %s",
		    DiskDestFsmEventToString(event));

    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      (event < E_FSM_EVENT_LAST));

    switch(event)
    {
	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_READ_NEEDED:
	case E_FSM_EVENT_FILE_CLOSED:
	case E_FSM_EVENT_FILE_OPENED:
	case E_FSM_EVENT_OPEN_FILE:
	case E_FSM_EVENT_LAST:
	case E_FSM_EVENT_CLOSE_FILE:
	    MS_ASSERT_ZERO("Invalid event in "
			   "FsmWaitingDiskWriteCompleteState");
	    break;

        case E_FSM_EVENT_DISK_WRITE_COMPLETE:
	    SetFsmState(E_DISKDEST_FSM_STATE_WAITING_READ_NEEDED);
	    HandleWriteDone(p_data->p_fs_response);
	    break;

	case E_FSM_EVENT_SAVE_PMT_DATA:
#ifdef ENABLE_PVR /* MDI Server only if PVR is enabled */
	    /* client expects a callback */
	    m_client_expects_pmt_callback = XTRUE;
	    SavePmtDataInternal(p_data->save_pmt_data.size,
				p_data->save_pmt_data.p_data,
				XFALSE,
				SavePrivateDataCallback);
#endif /* ENABLE_PVR */
	    break;
    }/* switch */
    return;
}


/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
MS_STATUS DISKDEST_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* load MaxLocalRecordings -
       determine how many such buffers may be neccesary */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalRecordings",
					       &MaxLocalRecordings);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load MaxFileTransfers -
       determine how many such buffers may be neccesary */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxFileTransfers",
					       &MaxFileTransfers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* if no recordings and no file transfer, diskdest shouldn't
       be initialized... */
    MS_ASSERT((MaxLocalRecordings + MaxFileTransfers) >= 0);


    /* pollpri works, but in order to improve playing near-live
       we flush the buffer to disk even if threshold was not crossed.
       (this way we depend on time and not on recording-specific bitrate) */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DemuxOutputTimeoutForRecord",
            &DemuxOutputTimeoutForRecord);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if ( DemuxOutputTimeoutForRecord == 0 )
    {
        XDEBUG_TRACE1_0("Not using DemuxOutputTimeoutForRecord");
        DemuxOutputTimeoutForRecord = -1;
    }


    XDEBUG_TRACE3_0("Diskdest loaded conf\n");

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISKDEST_FILTER::InitDiskDestBuffers(void)
/*!<
  \Description: Init the disk dest buffers needed for all DiskDest Filters
  in Media Streamer
  Prerequisite: loading configuration from MS.CFG
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*-------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InitDiskDestBuffers");

    MS_STATUS        	ms_status 	  = MS_STATUS_OK;
    MS_PORT_VFS_STATUS 	vfs_stat; 
    int              	lcm188;
    int              	lcm130;
    XULONG           	sysconf_page_size = MS_PORT_GetPageSize();

    XDEBUG_TRACE3_0("IN DiskDestBuffers");

    if ((MaxLocalRecordings + MaxFileTransfers) != 0)
    {
	/* get System alignment */
	/* Taking into account different sector size , the result should be the biggest */
	vfs_stat = MS_PORT_VFS_GetDiskProperties(&FileSystemAlignment, &DiskSectorSize) ;

	MS_XERR_AB(vfs_stat == E_MS_PORT_VFS_STATUS_SUCCESS);


	/* calculate the LCM for sector size and packet size,
	   consider 2 possible packet sizes: 188 (DVB) and 130 (DSS) */
	lcm188 = MSUTILS::Lcm(DiskSectorSize, 188);
	lcm130 = MSUTILS::Lcm(DiskSectorSize, 130);


	/* allocate lcm */
	MaxDiskDestBufferSize = MAX(lcm188, lcm130);

	/* add lcm of required alignment */
	MaxDiskDestBufferSize = MSUTILS::Lcm(MaxDiskDestBufferSize,
					     FileSystemAlignment);

	/* adding alignment size to buffer size or
	   extra page (in order to align to page size) */
	MaxDiskDestBufferSize +=
	    MAX(FileSystemAlignment, sysconf_page_size);

	/* declare needed memory */
	ms_status = MEMORY_MGR::DeclareNeededMemory(MaxDiskDestBufferSize,
						   (MaxLocalRecordings + MaxFileTransfers));
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISKDEST_FILTER::AllocateIntermediateBuffer()
/*!<
  \Description: Alloctes intermediate buffer and aligns the beginning to the
  read_alignment requirements.
  \Parameters:
  \Returns: MS_STATUS_OK or MS_STATUS_NO_MEMORY if failed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateIntermediateBuffer");

    MS_STATUS ms_status = MS_STATUS_OK;
    XULONG sysconf_page_size  = MS_PORT_GetPageSize();
    int intermediate_buffer_alignment =
	MAX(FileSystemAlignment, sysconf_page_size);

    XDEBUG_TRACE1_2("intermediate_buffer_alignment=%d, FileSystemAlignment=%d",
		    intermediate_buffer_alignment,
		    FileSystemAlignment);

    /* TODO: if possible to read from different disks, or different alignments,
       should be changed */
    /* check that src alignment boundary is as recorded earlier */
    MS_ASSERT(FileSystemAlignment == m_disk_required_alignment);

    /* verify that the buffer is not already allocated */
    if (m_p_allocated_memory != NULL)
    {
	MS_ASSERT_ZERO("diskdest intermediate buffer is already allocated!");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* allocate the memory (including extra alignment size) */
    m_p_allocated_memory = (char*) MEMORY_MGR::malloc(MaxDiskDestBufferSize);

    if(m_p_allocated_memory == NULL)
    {
	MS_ASSERT_ZERO("Memory allocation failed for "
		       "DiskDest intermediate buffer.");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* align buffer to XTVF aSlignment boundary, the calculation is:
       (p_buffer + alignment_size) -
       ((p_buffer + alignment_size) % alignment_size) */
    m_p_quantum_buffer =
	(char*)((int)(m_p_allocated_memory) +
		(intermediate_buffer_alignment -
		 (((int)m_p_allocated_memory) % intermediate_buffer_alignment)));

    XDEBUG_TRACE1_3("allocated intermediate buffer at %p "
		    "(allocate memory start=%p size=%d)",
		    m_p_quantum_buffer,
		    m_p_allocated_memory,
		    MaxDiskDestBufferSize);

    /* make sure we're properly aligned */
    MS_ASSERT(IS_ALIGNED((XULONG)m_p_quantum_buffer,
			 intermediate_buffer_alignment));

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISKDEST_FILTER::FreeIntermediateBuffer()
/*!<
  \Description: Alloctes intermediate buffer and aligns the beginning to the
  read_alignment requirements.
  \Parameters:
  \Returns: MS_STATUS_OK or MS_STATUS_NO_MEMORY if failed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FreeIntermediateBuffer");

    MS_STATUS ms_status = MS_STATUS_OK;

    /*
      free any dynamically allocated buffers
      The memory was allocated after the file was opened
    */
    if ((m_p_allocated_memory != NULL) &&
	((MaxLocalRecordings + MaxFileTransfers) != 0))
    {
	XDEBUG_TRACE1_1("freeing disk dest intermediate buffer %p",
			m_p_quantum_buffer);

	MEMORY_MGR::free(m_p_allocated_memory);
	m_p_allocated_memory = NULL;
	m_p_quantum_buffer = NULL;
    }
    else
    {
	ms_status = MS_STATUS_NOT_ALLOWED;
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::SendDataWasRead(
    _in_ MS_STATUS                           ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_data_was_read_info)
/*!<
  \Description: Send backward in the chain DataWasRead, and notify that data
  was consumed
  \Parameters:
  \-ms_status: status of the DataWasRead
  \-p_data_was_read_info: pointer to data was read information
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendDataWasRead");
    SRC_CMD cmd;

    /* notify src that read was done */
    m_p_attached_src->DataWasRead(this,
				  ms_status,
				  p_data_was_read_info);

    /* notify that destination finished processing data: It is important
       for EOF notification. */
    XDEBUG_TRACE3_0("write done, sending dest finished consuming data command");

    cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
    m_p_attached_src->Command(this,
			      &cmd);
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleNoBytesToWrite(
    _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_read_needed_info)
/*!<
  \Description: Handle the case that the data that was requested to be written
  can't be written at all (less that one writing quantum size)
  \Parameters:
  \- p_read_needed_info: Pointer to the read needed info struct
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNoBytesToWrite");
    MS_STATUS                     ms_status = MS_STATUS_OK;
    SRC_PUSH_DATA_WAS_READ_INFO   data_was_read_info;


    /* fill "data_was_read" info, as if all data was written */
    /* KTAL: @todo if we didn't read anything, shouldn't we pass
       0 bytes read ?? */
    data_was_read_info.processing_done = XTRUE;
    data_was_read_info.bytes_read =
	p_read_needed_info->header.num_bytes +
	p_read_needed_info->header.num_bytes_aux;


    /* This can happen on the last data before EOF. buffer_pump
       is passing all the remaining data, disregarding
       PushQuantumSize. For stream file, if passing less than
       QuantumSize, it will just be added to last quantum buffer */
    if(p_read_needed_info->header.is_end_of_file == XFALSE)
    {
	/* should not happen if not at EOF */
	XDEBUG_ERR2_2(
	    "Diskdest was requested to write: "
	    "num_bytes = %lu, num_bytes_aux = %lu, but due to "
	    "disk constraints no data will be written.",
	    p_read_needed_info->header.num_bytes,
	    p_read_needed_info->header.num_bytes_aux);

/* 	MS_ASSERT_ZERO("less than quantum size to write, " */
/* 		       "and not at EOF"); */
/* 	ms_status = MS_STATUS_ERROR; */
	XDEBUG_ERR2_0("don't assert in this case. just return 0");
	data_was_read_info.bytes_read = 0;

    }


    SendDataWasRead(ms_status, &data_was_read_info);
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::PrepareWriteParams(
    _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_read_needed_info,
    _out_ XULONG                             *p_write_bytes,
    _out_ XULONG                             *p_write_bytes_aux,
    _out_ XULONG                             *p_write_bytes_not_in_quantum,
    _out_ char                               **p_write_bytes_not_in_quantum_offset)
/*!<
  \Description: return write parameters properly aligned, and multiple
  of write_quantum_size.
  \Parameters:
  \- p_read_needed_info: Pointer to the read needed info struct
  \- p_write_bytes: amount of bytes to be written at first position
  \- p_write_bytes_aux: amount of bytes to be written at aux position
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareWriteParams");

    ITEM_VARIABLE               item_variable;

    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);

    XDEBUG_TRACE3_1("is_data_file=%s",
		    XBOOL_TO_STRING(item_variable.u.is_data_file.result));

    /* asserting alignment boundary for read needed given pointers  */
    MS_ASSERT(IS_ALIGNED(p_read_needed_info->header.p_src,
			 m_disk_required_alignment));
    MS_ASSERT(IS_ALIGNED(p_read_needed_info->header.p_src_aux,
			 m_disk_required_alignment));

    /* round to write quantum size boundary, unless this is a data file
       (only the last chunk before EOF might be less than quantum)  */
    if (item_variable.u.is_data_file.result)
    {
	/* TODO: currently, for data files, write only in quantum
	   aligned chunks. so the "write bytes nt in quantum" is zero.
	   Should we handle write of partial quantums in data files ?
	   TODO: Billy, we should write till the lst byte, no DMA
	   done here so no problems. What's going on?  */
	*p_write_bytes_not_in_quantum = 0;

	if(p_read_needed_info->header.num_bytes_aux > 0)
	{
	    MS_ASSERT((p_read_needed_info->header.num_bytes %
		       m_write_quantum_size) == 0);
	    *p_write_bytes = p_read_needed_info->header.num_bytes;
	    *p_write_bytes_aux = p_read_needed_info->header.num_bytes_aux;
	}
	else
	{
	    *p_write_bytes = p_read_needed_info->header.num_bytes;
	    *p_write_bytes_aux = 0;
	}
    }
    else /* stream files */
    {
	/*
	  NOTE: In stream files, we are loosing the data at EOF which isn't
	  according to quantum size boundary.
	  Data loss can be up to 188Kbit.
	  In worst case (audio only) about 1.5 sec of content.
	*/
	if(p_read_needed_info->header.num_bytes_aux > 0)
	{
	    MS_ASSERT((p_read_needed_info->header.num_bytes %
		       m_write_quantum_size) == 0);

	    *p_write_bytes = p_read_needed_info->header.num_bytes;
	    *p_write_bytes_aux =
		p_read_needed_info->header.num_bytes_aux -
		(p_read_needed_info->header.num_bytes_aux % m_write_quantum_size);

	    /* calculate the last bytes offset, that are not part of quantum */
	    *p_write_bytes_not_in_quantum =
		(p_read_needed_info->header.num_bytes_aux % m_write_quantum_size);

	    *p_write_bytes_not_in_quantum_offset =
		p_read_needed_info->header.p_src_aux + (*p_write_bytes_aux);
      	}
	else /* no aux */
	{
	    *p_write_bytes =
		p_read_needed_info->header.num_bytes -
		(p_read_needed_info->header.num_bytes % m_write_quantum_size);
	    *p_write_bytes_aux = 0;

	    /* calculate the last bytes offset, that are not part of quantum */
	    *p_write_bytes_not_in_quantum =
		(p_read_needed_info->header.num_bytes % m_write_quantum_size);

	    *p_write_bytes_not_in_quantum_offset =
		p_read_needed_info->header.p_src + (*p_write_bytes);
	}

	XDEBUG_TRACE1_6("header.p_src=0x%x, p_write_bytes=%d, "
			"header.p_src_aux=0x%x, p_write_bytes_aux=%d, "
			"p_write_bytes_not_in_quantum_offset=0x%x, "
			"p_write_bytes_not_in_quantum=%d.",
			p_read_needed_info->header.p_src,
			(*p_write_bytes),
			p_read_needed_info->header.p_src_aux,
			(*p_write_bytes_aux),
			*p_write_bytes_not_in_quantum_offset,
			(*p_write_bytes_not_in_quantum));

	/* if we are not in  end of record,
	   don't return bytes not aligned to quantum - during recording
	   we need to write only at quantum size, to keep alignment */
	if (p_read_needed_info->header.is_end_of_file != XTRUE)
	{
	    *p_write_bytes_not_in_quantum = 0;
	    *p_write_bytes_not_in_quantum_offset = NULL;
	}
	

    } /* stream file type */

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleWrite(
    _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_read_needed_info)
/*!<
  \Description: Handle the E_FSM_EVENT_READ_NEEDED event which derives a
  write to the disk
  \Parameters:
  \- p_read_needed_info: Pointer to the read needed info struct
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleWrite");

    XULONG   write_bytes, write_bytes_aux;
    XULONG   write_bytes_not_in_quantum;
    char    *p_not_in_quantum_offset = NULL;

    XDEBUG_TRACE1_1("Read needed info: %s", MSUTILS::HeaderPointersToString(&p_read_needed_info->header));
    XDEBUG_TRACE3_2("p_src = %#x  , num_bytes = %lu",
		    p_read_needed_info->header.p_src,
		    p_read_needed_info->header.num_bytes);
    XDEBUG_TRACE3_2("p_src_aux = %#x  ,num_bytes_aux = %lu",
		    p_read_needed_info->header.p_src_aux,
		    p_read_needed_info->header.num_bytes_aux);

    /* change the write params if header includes eof */
    PrepareWriteParams(p_read_needed_info,
		       &write_bytes,
		       &write_bytes_aux,
		       &write_bytes_not_in_quantum,
		       &p_not_in_quantum_offset);

    XDEBUG_TRACE2_6("p_src = %p, num_bytes = %lu"
                    " p_src_aux = %p, num_bytes_aux = %lu"
		    " bytes not in quantum = %lu "
		    "p_not_in_quantum_offset=0x%x",
		    p_read_needed_info->header.p_src,
		    write_bytes,
		    p_read_needed_info->header.p_src_aux,
		    write_bytes_aux,
		    write_bytes_not_in_quantum,
		    p_not_in_quantum_offset);


    /*
      Handle last bytes that are not aligned to quantum.

      PVR Record Notes:
      1 - The buffer will be written to disk at
      ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE job.
      2 - These bytes will not be added to DataWasRead amount of bytes that
      is returned to remux filter. This shouldn't be a problem, since
      usually we're reading only LCM aligned amount.
      3 - Need to handle a special case with remux filter:
      At FLUSH_BUFFER job, the remux will pass eof and the last
      bytes that are not aligned to LCM.
      But during this job, the remux may call to read needed TWICE.
      In the first call we will prepare the last LCM buffer, but will not
      write it yet.
      In the second call - we want to receive this partial LCM again together
      with the new data, and prepare a new "last LCM buffer".
      So make sure that the num_bytes_padding is initialized and don't
      send "data was read" for the data that was actually not written to disk
      yet.
    */
    m_num_bytes_padding = 0;

    /* KTAL: Copy last quantum to the intermediate buffer only if it's the only 
       data sent. 
       This helps us to avoid handling of 2 writes to the disk at one ReadNeeded
       request. */
    if ((write_bytes_not_in_quantum != 0) &&
	((write_bytes + write_bytes_aux) == 0) && 
	(p_read_needed_info->header.do_not_write_last_lcm == XFALSE))
    {
	XDEBUG_TRACE1_4("Write last %d bytes to disk, "
			"Writing non-padding %d bytes "
			"Total written bytes=[%lu, %ld].",
			write_bytes_not_in_quantum,
			write_bytes + write_bytes_aux,
			MSUTILS::XI64Hi(&m_bytes_written),
			MSUTILS::XI64Low(&m_bytes_written));

	if (m_p_quantum_buffer == NULL)
	{
	    XDEBUG_WARN1_1("Got buffer that is not aligned at EOF, but "
			   "the quantum buffer is NULL! (might happen only in MOR record) "
			   "write_bytes_not_in_quantum=%lu",
			   write_bytes_not_in_quantum);
	}
	else
	{
	    /* validate that the offset we got is not null pointer */
	    MS_XERR_AB(p_not_in_quantum_offset != NULL);

	    /* copy the pushed data to intermediate buffer,
	       in order to add null padding */
	    memcpy(m_p_quantum_buffer,
		   p_not_in_quantum_offset,
		   write_bytes_not_in_quantum);

	    /* call msync on the destination buffer, so that we can use it */
	    MS_PORT_MemSync(
		m_p_quantum_buffer,
		write_bytes_not_in_quantum);

	    /* calculate the number of bytes padding needed */
	    m_num_bytes_padding =
		(m_write_quantum_size - write_bytes_not_in_quantum);

	    XDEBUG_TRACE1_1("num_bytes_padding=%d", m_num_bytes_padding);
	}
    } /* intermediate buffer required */

XDEBUG_EXIT_POINT:
    /* make sure we are not requesting FS to write 0 bytes */
    if ((write_bytes + write_bytes_aux) > 0)
    {
	/* set state only if we're going to write to disk.  */
	SetFsmState(E_DISKDEST_FSM_STATE_WAITING_DISK_WRITE_COMPLETE);

	/* Do the write to FS */
	FS_SERVER_ExtendedWrite(
	    FileWriteCallback,
	    this,
	    &(m_fs_info),
	    &(m_seek_file_offset64),
	    m_seek_origin,
	    p_read_needed_info->header.p_src,
	    write_bytes,
	    p_read_needed_info->header.p_src_aux, /* aux */
	    write_bytes_aux,
	    XFALSE);                              /* not last quantum */
    }
    else if ((m_num_bytes_padding != 0) &&
	     ((m_p_item->GetXconType() == MS_XCON_TYPE_FILE_TRANSFER)
	      ||(m_p_item->GetXconType() == MS_XCON_TYPE_LOCAL_BDL_RECORD)))
    {
	/* if at last quantum, and write of last quantum to the disk can 
	   be done during connection running (and not in jobs), write the last quantum 
	   to the disk now. */
	
	/* set state only if we're going to write to disk.  */
	SetFsmState(E_DISKDEST_FSM_STATE_WAITING_DISK_WRITE_COMPLETE);

	AlignAndWriteLastQuantumBufferTail(FileWriteCallback,
				       XTRUE);
    }
    else /* no full quantums to write, and don't write last quantum now */
    {
	/* 
	   No bytes to write - only if requested less than quantum size.
	   This can happen on the last data before EOF. 
	   If we needed this partial-LCM bytes, we already copied them to the
	   intermediate buffer above.
	*/
	XDEBUG_TRACE1_1("No need to write to disk - not full LCM arrived, "
			"write_bytes_not_in_quantum=%d",
			write_bytes_not_in_quantum);
	HandleNoBytesToWrite(p_read_needed_info);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleWriteDone(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_fs_response)
/*!<
  \Description: Handle the E_FSM_EVENT_DISK_WRITE_COMPLETE event
  \Parameters:
  \- p_fs_response: Pointer to the file system server write response
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleWriteDone");

    XI64                        bytes_read64;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    MS_STATUS                   ms_status = MS_STATUS_OK;
#ifndef DISABLE_MONITOR
    XI64                        bytes_from_start;
#endif /* DISABLE_MONITOR */
    
    if((p_fs_response->response.response_ext_write.write_stat ==
	E_FSSERVER_STATUS_SUCCESS) &&
       (p_fs_response->response.response_ext_write.write_aux_stat ==
	E_FSSERVER_STATUS_SUCCESS) &&
       (p_fs_response->response.response_ext_write.seek_stat ==
	E_FSSERVER_STATUS_SUCCESS))
    {

	MS_ASSERT((p_fs_response->response.response_ext_write.write_nbytes>=0)&&
		  (p_fs_response->response.response_ext_write.write_nbytes_aux>=0));

	XDEBUG_TRACE3_3(
	    "wrote %lu bytes, and %lu bytes_aux, total=%lu.",
	    p_fs_response->response.response_ext_write.write_nbytes,
	    p_fs_response->response.response_ext_write.write_nbytes_aux,
	    p_fs_response->response.response_ext_write.write_nbytes +
	    p_fs_response->response.response_ext_write.write_nbytes_aux);

        /* if not all of the data was read, this flag
	   assignment determines that the destination stopped
	   processing the chunk and DOES NOT intend to
	   continue reading data */
	/* This way we will always write quantum boundary data, and report we
	   do not intend to continue reading it, thus receiving it again.  */
	data_was_read_info.processing_done = XTRUE;

	/* calculate number of bytes read */
	if (m_is_writing_last_quantum == XTRUE)
	{
	    MS_ASSERT(m_num_bytes_padding > 0);
	 
	    data_was_read_info.bytes_read =
		m_write_quantum_size - m_num_bytes_padding;

	    m_is_writing_last_quantum = XFALSE;
	}
	else
	{
	    data_was_read_info.bytes_read =
		p_fs_response->response.response_ext_write.write_nbytes + 
		p_fs_response->response.response_ext_write.write_nbytes_aux;
	}

	/* update current recorded file size */
	XI64SetLong(&bytes_read64,
		    0,
		    data_was_read_info.bytes_read);

	XI64Add(&(m_bytes_written),
		&(m_bytes_written),
		&bytes_read64);

	/* default write offset for the next write */
	XI64Set(&m_seek_file_offset64,
		&ms_zero64);
	m_seek_origin = MS_SEEK_MODE_CUR;

#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */
	
	XI64Add(&(bytes_from_start),
		&(m_bytes_written),
		&(m_opened_file_size64));

	XDEBUG_TRACE3_4("updating monitor status. written so far: [%ld,%lu], "
			"on disk: [%ld,%lu].",
			MSUTILS::XI64Hi(&m_bytes_written),
			MSUTILS::XI64Low(&m_bytes_written),
			MSUTILS::XI64Hi(&bytes_from_start),
			MSUTILS::XI64Low(&bytes_from_start));

	/* notify monitor engine */
	MONITOR::UpdateStatus(
	    m_p_item,
	    XFALSE,    /* position updated in bytes, not packets */
	    &ms_zero64, /* invalid */
	    &bytes_from_start); /* position in bytes (from start) */

#endif /* DISABLE_MONITOR */
    }
    else  /* disk write error */
    {
	data_was_read_info.bytes_read = 0;
	data_was_read_info.processing_done = XFALSE;
	/* special handling for disk full error*/
	/* @todo write MS_COMMON_ConvertFSServerStatus(fs_server_status) */
	if((p_fs_response->response.response_ext_write.write_stat ==
	    E_FSSERVER_STATUS_NO_SPACE) ||
	   (p_fs_response->response.response_ext_write.write_aux_stat ==
	    E_FSSERVER_STATUS_NO_SPACE))
	{
	    XDEBUG_ERR1_1("MS_STATUS_NO_SPACE_ON_DISK occured in "
			  "Diskdest Filter %#p",
			  this);
	    XERR_RAISE(ms_status, MS_STATUS_NO_SPACE_ON_DISK);
	}
	else /* file write error */
	{
	    XDEBUG_ERR1_1("MS_STATUS_FILE_WRITE_ERROR occured in Diskdest "
			  "Filter %#p", this);
	    XERR_RAISE(ms_status, MS_STATUS_FILE_WRITE_ERROR);
	}
    }

XDEBUG_EXIT_POINT:
    /* notify that data was read, and that data was consumed */
    SendDataWasRead(ms_status, &data_was_read_info);
    return;
}


/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleFileOpened(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_fs_response)
/*!<
  \Description: Handle the E_FSM_EVENT_FILE_OPENED event
  \Parameters: 
  \- p_fs_response: Pointer to the file system server write response
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFileOpened");

    MS_STATUS                   ms_status = MS_STATUS_OK;
    SRC_CMD                     cmd;
    ITEM_VARIABLE               item_variable;
    ITEM_VARIABLE               item_append_variable;

    XDEBUG_TRACE3_0("IN");

    if(p_fs_response->response.response_open.open_stat ==
       E_FSSERVER_STATUS_SUCCESS)
    {

	XI64Set(&(m_opened_file_size64),
		&(p_fs_response->response.response_open.file_size));

	XDEBUG_TRACE1_2("opened file size: [%d,%d].",
			MSUTILS::XI64Hi(&m_opened_file_size64),
			MSUTILS::XI64Low(&m_opened_file_size64));

	m_disk_required_alignment = 
	    p_fs_response->response.response_open.disk_required_alignment;
	m_disk_sector_size = 
	    p_fs_response->response.response_open.disk_sector_size;

	/* write_quantum_size has to divide by sector size and 
	   file required alignment */
	
	/* for stream files: write_quantum_size should divide in packet size, 
	   so that we don't write a chunk with part-packet.
	   This way, there is no need to call FS_SERVER_SetSize at the end 
	   of recording or before opening file for appended recording.
	   
	   REASON: There is a bug at XTVFS, that may cause unexpected behaviour
	   in case the size given to SetSize is not in the cluster where the file
	   already ends. Reasons: Historic, that is how old record drivers used
	   to inform XTVFS how much of the contiguous block the indeed used at 
	   recording end.
	   
	   Note: maybe the bug is only when size exceeds the PAIR of allocated 
	   clusters, I don't remember what Ofer said, but it doesn't matter - 
	   we should avoid calling it.. */
	
	m_write_quantum_size =
	    MSUTILS::Lcm(m_disk_required_alignment,
			m_disk_sector_size);

	/* determine whether this is a data file */
	memset (&item_variable, 0, sizeof(item_variable));
	m_p_item->GetVariable(
	    E_ITEM_VAR_TYPE_IS_DATA_FILE,
	    &item_variable);

	/* determine whether this is a append file */
	memset (&item_append_variable, 0, sizeof(item_append_variable));
	m_p_item->GetVariable(
	    E_ITEM_VAR_TYPE_IS_APPEND_FILE,
	    &item_append_variable);

	XDEBUG_TRACE3_2("is_data_file=%s, is_append=%s",
			XBOOL_TO_STRING(item_variable.u.is_data_file.result),
			XBOOL_TO_STRING(item_append_variable.u.is_data_file.result));

	if (item_variable.u.is_data_file.result == XFALSE)
	{
	    m_write_quantum_size =
		MSUTILS::Lcm(m_write_quantum_size,
			    m_packet_size);
	}

	XDEBUG_TRACE1_1("m_write_quantum_size = %d", m_write_quantum_size);

	XDEBUG_TRACE3_3("disk_sector_size = %d, disk_required_alignment = %d, write_quantum = %d",
			p_fs_response->response.response_open.disk_sector_size,
			p_fs_response->response.response_open.disk_required_alignment,
			m_write_quantum_size);

#ifndef DISABLE_MONITOR
	/* Note:
	   In previous versions we used to check here that:
	   - If the file opened to append, and is not a data file
	   - file opened size should be aligned to LCM.
	   If the size was not aligned, we would assert, and set the 
	   file sise in XTVFS.
	   
	   This code was removed since the file size at open record 
	   doesn't have to be aligned. 
	   
	   In Fusion, the size returned is from MFS, that is not aligned to LCM.
	   Also the XTVFS may not be at LCM (e.g. after garbage collection).
	   Later in the prepare's "ALIGN" Job, the file will be aligned to
	   LCM by adding null packets padding. 
	   
	   In MOR, the file is always aligned since we write only LCM's.
	   
	   The previous code that was removed can be found at MS version 9.0.2C.
	*/
	/* searchforthis :: fix for monitor sending 0 notifications */
                                
	if(MS_XCON_TYPE_FILE_TRANSFER == (m_p_item->GetXconType()) && (XTRUE ==(item_append_variable.u.is_data_file.result)))                            
	{
	    XDEBUG_TRACE1_0("We have PDL xconn and file opened for append. Updating monitor with initial size"); 
	    MONITOR::UpdateStatus(
		m_p_item,
		XFALSE,    /* position updated in bytes, not packets */
		&ms_zero64, /* invalid */
		&m_opened_file_size64); /* position in bytes (from start) */                          
	    XDEBUG_TRACE1_0("FINISHED Updating monitor with initial size"); 
	}
	else 
	{
	    XDEBUG_TRACE1_0("NOT Updating monitor with initial size as we are not in PDL or we are not appending."); 
	}
#endif /* DISABLE_MONITOR */
    }
    else  /* FS_SERVER_Open failed */
    {
	/* reset the fs_handle struct*/    
	m_fs_info.file_handle        = -1;
	m_fs_info.vfs_session_handle = MS_VFS_SESSION_HANDLE_ILLEGAL;
	memset(m_fs_info.file_name, 0, MS_VFS_MAX_PATH_SIZE);
    
	XDEBUG_ERR1_1("MS_STATUS_FILE_ERROR occured in Diskdest Filter %#x", this);
	ms_status = MS_STATUS_FILE_ERROR;
    }

    if ((m_doing_job == XTRUE) && ( MS_JOB_ID_OPEN_RECORDING_FILE == m_job_id))
    {
	m_doing_job = XFALSE;
	m_p_item->JobDone(
	    m_job_id,
	    ms_status);
    }
    else
    {
		cmd.tag = E_SRC_CMD_FILE_READY;
		cmd.data.file_ready_data.ms_status = ms_status;
		m_p_attached_src->Command(this,&cmd);

		if (ms_status != MS_STATUS_OK)
		{
			m_p_item->FatalError(ms_status);
		}

    }
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleFileClosed(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_fs_response)
/*!<
  \Description: Handle the E_FSM_EVENT_FILE_CLOSED event
  \Parameters: 
  \- p_fs_response: Pointer to the file system server write response
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/ 
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFileClosed");

    MS_STATUS                   ms_status = MS_STATUS_OK;
    SRC_CMD cmd;


    /* Always mark it as closed */
    m_fs_info.file_handle        = -1;
    m_fs_info.vfs_session_handle = MS_VFS_SESSION_HANDLE_ILLEGAL;
    memset(m_fs_info.file_name, 0, MS_VFS_MAX_PATH_SIZE);

    if(p_fs_response->response.response_close.close_stat ==
       E_FSSERVER_STATUS_SUCCESS)
    {
	XDEBUG_TRACE3_0("Closed file");
    }
    else  /* file closed error */
    {
	XDEBUG_ERR1_2("MS_STATUS_FILE_ERROR occured in Diskdest Filter %#xi (err 0x%X)", 
		      this,p_fs_response->response.response_close.close_stat);

	XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }

XDEBUG_EXIT_POINT:
    if ((m_doing_job == XTRUE) && (m_job_id == MS_JOB_ID_OPEN_RECORDING_FILE))
    {
	m_doing_job = XFALSE;
	m_p_item->JobUndone(m_job_id);
    }
	else
	{
		/* Inform the SRC filter that the file was closed successfully */
		cmd.tag = E_SRC_CMD_FILE_READY;
		cmd.data.file_ready_data.ms_status = ms_status;
		m_p_attached_src->Command(this,&cmd);

		if(ms_status != MS_STATUS_OK)
		{
			m_p_item->FatalError(ms_status);
		}
	}

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FileWriteCallback(_in_ FSSERVER_CLIENT_RESPONSE    *p_response)
/*!<
  \Description: File write callback function
  \Parameters:
  \- p_response: FS server client response
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    FSM_DATA data;

    data.p_fs_response = p_response;

    ((DISKDEST_FILTER *)(p_response->p_user_data))->Fsm(E_FSM_EVENT_DISK_WRITE_COMPLETE,
							       &data);

    return;
}



void DISKDEST_FILTER::SavePmtData(_in_ const FSM_DATA *p_data)
{
#ifdef ENABLE_PVR /* MDI Server only if PVR is enabled */
    /* We can only save this in RAM */
    m_pending_private_data_size = p_data->save_pmt_data.size;
    memcpy(m_p_private_data, p_data->save_pmt_data.p_data,
	   p_data->save_pmt_data.size);
	    
    /* since metadata is not involved in this stage, notify item
       that saving of private data has finished */
    m_p_item->FinishedSavingPrivateData(MS_STATUS_OK);
#endif /* ENABLE_PVR */
}


#ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::SavePrivateDataCallback(_in_ void                     *user_data,
						     _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: Save private data callback function
  \Parameters:
  \- req_handle: handle for this mdi_server request
  \- user_data: user data delivered by the mdi_server
  \- p_info: mdi_server info for current mdi_server request
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SavePrivateDataCallback");
    MS_STATUS ms_status = MS_STATUS_OK;
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)user_data;

    MS_ASSERT(p_info->ms_meta_status == MS_META_SUCCESS);
    if(p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_0("Failed to save Private Data");
	ms_status = MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
    }
    /* lower the flag */
    p_diskdest->m_saving_pmt = XFALSE;

    /* notify client only if he's expecting a callback */
    if (p_diskdest->m_client_expects_pmt_callback == XTRUE)
    {
	/* notify item that saving of private data has finished */
	p_diskdest->m_p_item->FinishedSavingPrivateData(ms_status);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::SavePrivateDataJobCallback(_in_ void                     *user_data,
							_in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: Save private data callback function for job
  \Parameters:
  \- req_handle: handle for this mdi_server request
  \- user_data: user data delivered by the mdi_server
  \- p_info: mdi_server info for current mdi_server request
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SavePrivateDataJobCallback");
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)user_data;

    /* lower the flag */
    p_diskdest->m_saving_pmt = XFALSE;

    if(p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_1("Failed to save Private Data. status=%s",
		      MS_COMMON::StatusToString(
			  MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status)));
	MS_ASSERT_ZERO("Failed to save Private Data");
    }
    /* notify item for Job undone */
    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_SAVE_PRIVATE_DATA_IF_NEEDED);
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::SavePmtDataInternal(_in_ XULONG             size,
						 _in_ const void         *p_data,
						 _in_ XBOOL              is_first_packet,
						 _in_ MDI_SERVER_OperationComplete mdi_callback_func)
/*!<
  \Description: Request Metadata to save private (usually pmt) data
  \Parameters:
  \- size: Size of private data
  \- p_data: Pointer to private data
  \- is_first_packet: XTRUE if data is relevant from first packet, XFALSE if
  data is relevant from last recorded packet
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SavePmtDataInternal");

    META_PACKET_NUM  packet_num;
    XI64 packet_size64;
    ITEM_VARIABLE item_var;

    /* set packet number for saving pmt */
    if(XI64Equal0(&m_bytes_written))
    {
	/* pmt is valid from packet zero, overwrite previous pmt's  */
	packet_num = ms_zero64;
    }
    else
    {
	/* in order to avoid a scenario in which the MW saves two consecutive
	   PMTs with the same packet number, we ensure that the latest PMT has
	   a different packet number (the previous pmt packet + 1) */
	MS_ASSERT(m_packet_size != 0);

	XI64SetLong(&packet_size64,
		    0,
		    m_packet_size);
	XI64Div(&packet_num, &m_bytes_written, &packet_size64);

	/* if it's identical to previous pmt packet, increment by one */
	if(XI64Equal(&packet_num, &m_previous_pmt_packet))
	{
	    XI64Add(&packet_num, &packet_num, &ms_one64);
	}
    }

    /* remember last pmt packet written */
    m_previous_pmt_packet = packet_num;

    /* sanity check */
    MS_ASSERT(! m_saving_pmt);

    m_saving_pmt = XTRUE;

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    MDI_SERVER_MetaSavePmtData(mdi_callback_func,
			       this,
			       item_var.u.metadata_context.context,
			       p_data,
			       size,
			       packet_num);

    MS_MIL_DBG_5("xcon=0x%x saved pmt at packet (%ld, %lu), "
		 "current_pmt: p_data = %p, size = %d",
		 this->m_p_item->GetXconnection(), 
		 MSUTILS::XI64Hi(&packet_num),
		 MSUTILS::XI64Low(&packet_num),
		 p_data, size);

    return;
}
#endif /* ENABLE_PVR */

/* jobs */

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleOpenRecordingFileJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_RECORDING_FILE job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_OPEN_RECORDING_FILE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenRecordingFileJob");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)p_user_data;
    FSM_DATA        fsm_data;
    ITEM_VARIABLE   item_variable;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_RECORDING_FILE);

    switch (operation)
    {
	/* We'll use the normal FSM to handle the actual job operation. The
	 * job status is updated based on the doing_job member flag  */
	case E_JOB_OPERATION_DO:
	    memset (&item_variable, 0, sizeof(item_variable));
	    p_diskdest->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_DEST_FILE_NAME,
		&item_variable);

	    fsm_data.update_file_data.p_file_name =
		item_variable.u.dest_file.p_name;
	    
	    /* determine whether this file is append or new */
	    memset (&item_variable, 0, sizeof(item_variable));
	    p_diskdest->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_IS_APPEND_FILE,
		&item_variable);

	    fsm_data.update_file_data.append_to_file =
		item_variable.u.is_append_file.result;
	    
	    p_diskdest->m_doing_job = XTRUE;
	    p_diskdest->m_job_id = MS_JOB_ID_OPEN_RECORDING_FILE;
	    p_diskdest->Fsm(E_FSM_EVENT_OPEN_FILE, &fsm_data);
	    break;

	case E_JOB_OPERATION_UNDO:
	    p_diskdest->m_doing_job = XTRUE;
	    p_diskdest->m_job_id = MS_JOB_ID_OPEN_RECORDING_FILE;
	    p_diskdest->Fsm(E_FSM_EVENT_CLOSE_FILE, &fsm_data);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleOpen(_in_ const char *p_file_name,
					_in_ XBOOL append_to_file)
/*!<
  \Description: Open stream file job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpen");

    ITEM_VARIABLE               item_variable;
    xtvfsMode                   mode = (unsigned)XFS_MODE_CREATE | (unsigned)XFS_MODE_RDWR;
	XBOOL item_variable_append = XFALSE;
	XBOOL item_variable_newfile = XFALSE;
	
    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);

    XDEBUG_TRACE1_1("is_data_file=%s",
		    XBOOL_TO_STRING(item_variable.u.is_data_file.result));

    /* determine file opening mode (data or stream file) */
    if (item_variable.u.is_data_file.result)
    {
	mode = (unsigned)XFS_MODE_DFS | (unsigned)mode;
    }
    else
    {
	mode = (unsigned)XFS_MODE_VFS | (unsigned)mode;
    }

    /* determine whether this file is append or new */
    memset (&item_variable, 0, sizeof(item_variable));
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_APPEND_FILE,
	&item_variable);	
	item_variable_append=item_variable.u.is_append_file.result;

	/* determine whether this file is new or existing*/	
	m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_NEW_FILE,
	&item_variable);
	item_variable_newfile=item_variable.u.is_new_file.result;
	
	XDEBUG_TRACE1_2("is_new_file=%s,is_append_file=%s",XBOOL_TO_STRING(item_variable_newfile),XBOOL_TO_STRING(item_variable_append));

	/* a case that we have the both append and new file are set to true*/
	MS_ASSERT((XFALSE == item_variable_append) || (item_variable_newfile == XFALSE));
	
    /* determine file opening mode (append or truncate(=clean))*/
    if((XTRUE == item_variable_append)&&(XFALSE == item_variable_newfile))
    {
	mode = (unsigned)XFS_MODE_APPEND | (unsigned)mode;
	XDEBUG_TRACE1_0("append recording");
    }	
    else if ((XFALSE == item_variable_append)&&(XTRUE == item_variable_newfile))
    {
	mode = (unsigned)XFS_MODE_TRUNCATE | (unsigned)mode;
	XDEBUG_TRACE1_0("truncate recording");
    }
    else if ((XFALSE == item_variable_append)&&(XFALSE == item_variable_newfile))
    { 
	XDEBUG_TRACE1_0("expected case for BDL recording:is_append_file=false and is_new_file=false");
    }
    else
    {
	/* just to suppress MISRA warning */
    }
	
    MS_ASSERT(p_file_name != NULL);

    /*
      @hack initialize the filter data, that might include
      wrong values from previous runs.
      The initialize is required in record scenarios that doesn't
      close the connection, as:
      Free-Prepare-Free (e.g. signal lose scenario in Fusion),
      Stop-Run-Stop (currently not being used in record).

      If there is no Close and Open, the filter's constructor is not
      being called, so all data is being saved between 2 runs of the
      connnection - which leads to wrong data.
    */

    /* initialize number of bytes written, and null packets written */
    XI64Set(&m_bytes_written, &ms_zero64);
    m_num_bytes_padding = 0;

    /* Initialize the FS handle*/
    m_fs_info.file_handle        = -1;
    m_fs_info.vfs_session_handle = MS_VFS_SESSION_HANDLE_ILLEGAL;
    memset(m_fs_info.file_name, 0, MS_VFS_MAX_PATH_SIZE);

    /* initiate the FS handle struct and fs info. It will be updated
       with the real values at the FileOpenCallback function */
    m_write_quantum_size = 0;
    m_disk_sector_size = 0;
    m_disk_required_alignment = 0;
    XI64Set(&(m_opened_file_size64), &ms_zero64);
    /* hack end */

    /* use the FS server to open the file */
    FS_SERVER_Open(FileOpenCallback,
		   this,
		   p_file_name,
		   &m_fs_info,
		   mode);
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FileOpenCallback(_in_ FSSERVER_CLIENT_RESPONSE    *p_response)
/*!<
  \Description: File open callback function
  \Parameters:
  \- p_response: FS server client response
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
/*     XDEBUG_DEFINE_FUNC_INFO_STATIC("FileOpenCallback"); */

    FSM_DATA fsm_data;
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)(p_response->p_user_data);
    
    fsm_data.p_fs_response = p_response;

    if(p_response->response.response_open.open_stat == E_FSSERVER_STATUS_SUCCESS)
    {
	p_diskdest->Fsm(E_FSM_EVENT_FILE_OPENED,&fsm_data);
    }
    else
    {
	/* Send a FILE_CLOSED event in case the open fails */
	p_diskdest->Fsm(E_FSM_EVENT_FILE_CLOSED,&fsm_data);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleClose()
/*!<
  \Description: Close stream file job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    FS_SERVER_Close(FileCloseCallback,
		    this,
		    &(m_fs_info));
    return;
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::FileCloseCallback(_in_ FSSERVER_CLIENT_RESPONSE    *p_response)
/*!<
  \Description: File close callback function
  \Parameters:
  \- p_response: FS server client response
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileCloseCallback");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)(p_response->p_user_data);
    FSM_DATA fsm_data;
    
    fsm_data.p_fs_response = p_response;
    MS_ASSERT(p_response->response.response_close.close_stat ==
	      E_FSSERVER_STATUS_SUCCESS);

    if(p_response->response.response_close.close_stat !=
       E_FSSERVER_STATUS_SUCCESS)
    {
	MS_ASSERT_ZERO("Failed to close stream file");
    }
    /* Regardless of whether or not the closed succeeded, we'll return to the same state */
    p_diskdest->Fsm(E_FSM_EVENT_FILE_CLOSED, &fsm_data);

    return;
}

/**
 * @brief Allocate last quantum buffer, to be used later for null packets
 *        padding at the prepare of appended recording or at free of all
 *        recordings.
 *
 * @pre memory was declared to memory manager.
 *
 * @param job_id ID of the job, must be MS_JOB_ID_ALLOCATE_LAST_QUANTUM_BUFFER
 * @param operation determines whether the caller request to do or undo the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleAllocateLastQuantumBufferJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAllocateLastQuantumBufferJob");
    MS_STATUS        ms_status = MS_STATUS_OK;
    DISKDEST_FILTER *p_diskdest    = (DISKDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_ALLOCATE_LAST_QUANTUM_BUFFER);

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    /* allocate memory for last quantum buffer */
	    ms_status = p_diskdest->AllocateIntermediateBuffer();
	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Failed to allocate buffer");
	    }

	    p_diskdest->m_p_item->JobDone(
		MS_JOB_ID_ALLOCATE_LAST_QUANTUM_BUFFER,
		ms_status);
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* free the intermediate buffer that was allocated */
	    ms_status = p_diskdest->FreeIntermediateBuffer();
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_1("Failed to free last quantum buffer. status=%s",
			      MS_COMMON::StatusToString(ms_status));
		MS_ASSERT_ZERO("Failed to free last quantum buffer");
	    }
	    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_ALLOCATE_LAST_QUANTUM_BUFFER);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    } /* switch */

    return;
}

/**
 * @brief Read last recorded quantum from file into intermediate buffer
 *        in order to add null padding and align the file to LCM.
 *
 * @pre record file is opened for read, file size is available.
 *
 * @param job_id ID of the job, must be MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM
 * @param operation determines whether the caller request to do or undo the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleFileReadLastRecordedQuantumJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFileReadLastRecordedQuantumJob");
    XI64             quantum_size64;
    XI64             num_bytes_padding64;
    ITEM_VARIABLE    item_variable;
    MS_STATUS        ms_status = MS_STATUS_OK;
    DISKDEST_FILTER *p_diskdest    = (DISKDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /* determine whether this file is append or new */
    memset (&item_variable, 0, sizeof(item_variable));
    p_diskdest->m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_APPEND_FILE,
	&item_variable);

    /* determine file opening mode (append of truncate(=clean))*/
    if (item_variable.u.is_append_file.result == XFALSE)
    {
	/* if the file is not an append file, not need to do anything
	   in this job */
        p_diskdest->m_num_bytes_padding = 0;

	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM,
	    MS_STATUS_OK);
	return;
    }

    /* calculate seek position to last quantum */
    XI64SetLong(&quantum_size64, 0, p_diskdest->m_write_quantum_size);
    MSUTILS::RoundDown64(&(p_diskdest->m_opened_file_size64),
			 &quantum_size64,
			 &p_diskdest->m_last_quantum_offset);
    
    XDEBUG_TRACE1_5("read last quantum: File=%d, "
		    "opened_file_size=[%ld, %lu], last_quantum_seek=[%ld, %lu] ",
		    p_diskdest->m_fs_info.file_handle,
		    MSUTILS::XI64Hi(&(p_diskdest->m_opened_file_size64)),
		    MSUTILS::XI64Low(&(p_diskdest->m_opened_file_size64)),
		    MSUTILS::XI64Hi(&p_diskdest->m_last_quantum_offset),
		    MSUTILS::XI64Low(&p_diskdest->m_last_quantum_offset));

    /*
      read the last quantum only if file is not already aligned
      to quantum size, i.e. file size != last quantum seek.

      Note: the filter's opened_file_size64 must be updated according
      to the end packt from VFS, and not just the fixed size
      on the disk. This is being handled at open file job:
      Fusion: take the file size as the last recorded byte from MFS.
      MOR: the xtvfs file size should always be aligned to quantum
      (we do not write partial quantums in MOR).
    */

    /* file size must be GR or Equal to the seek offset.
       opened_file_size64 is the min between VFS and XTVFS sizes. */
    if (!XI64GE(&(p_diskdest->m_opened_file_size64), &p_diskdest->m_last_quantum_offset))
    {
	XDEBUG_ERR1_0("file size is smaller than seek offset!!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else if (XI64Equal(&(p_diskdest->m_opened_file_size64), &p_diskdest->m_last_quantum_offset))
    {
	/* File size is aligned to quantum:
	   update that zero padding is needed and move job to done */
	XDEBUG_TRACE1_0("file size is aligned to quantum");
	p_diskdest->m_num_bytes_padding = 0;

	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM,
	    MS_STATUS_OK);
    }
    else /* opened file size > seek offset of last quantum, need PADDING */
    {
	/* calculate how many bytes is required for padding */
	/* padding = last_quantum_offset + quantum_size - opened_file_size */
	XI64Add(&num_bytes_padding64,
		&quantum_size64,
		&p_diskdest->m_last_quantum_offset);

	XI64Sub(&num_bytes_padding64,
		&num_bytes_padding64,
		&(p_diskdest->m_opened_file_size64));

	/* must be long, since the whole amount that we have
	   requested to read is long (one quantum) */
	MS_ASSERT(MSUTILS::XI64Hi(&num_bytes_padding64) == 0);
	p_diskdest->m_num_bytes_padding = MSUTILS::XI64Low(&num_bytes_padding64);

	XDEBUG_TRACE1_2("read last quantum: File=%d, "
			"padding is required, num_bytes_padding=%d.",
			p_diskdest->m_fs_info.file_handle,
			p_diskdest->m_num_bytes_padding);

	/* read the last quantum from file */
	FS_SERVER_ExtendedRead(
	    FileReadLastRecordedQuantumCallback,
	    p_diskdest,
	    &(p_diskdest->m_fs_info),
	    &p_diskdest->m_last_quantum_offset,
	    MS_SEEK_MODE_SET,
	    p_diskdest->m_p_quantum_buffer,
	    p_diskdest->m_write_quantum_size,
	    NULL,             /* no aux */
	    0,                /* no aux bytes */
	    XFALSE);          /* no need to read VFS boundaries */
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* update that zero padding bytes is going to be
	   added */
        p_diskdest->m_num_bytes_padding = 0;

	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM,
	    ms_status);
    }

    return;
}

/**
 * @brief Callback from FS SERVER after reading the last
 *        recorded quantum.
 * @pre File is opened for append, read was done.
 *
 * @param p_response pointer to read result
 *
 * @temporal asynchronous, longyes
 */
void DISKDEST_FILTER::FileReadLastRecordedQuantumCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileReadLastRecordedQuantumCallback");
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER *)(p_response->p_user_data);
    int real_bytes_read = 0;

    XDEBUG_TRACE1_3("file: %d, read_nbytes=%d, num_bytes_padding=%d.",
		    p_diskdest->m_fs_info.file_handle,
		    p_response->response.response_ext_read.read_nbytes,
		    p_diskdest->m_num_bytes_padding);

    /* Check if read status is success, and that the amount of bytes
       read is at least (quantum - null_padding). */
    real_bytes_read = p_diskdest->m_write_quantum_size - p_diskdest->m_num_bytes_padding;

    if (READ_SUCCEEDED(p_response->response.response_ext_read) &&
	(p_response->response.response_ext_read.read_nbytes >= real_bytes_read))
    {
	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM,
	    MS_STATUS_OK);
    }
    else
    {
	MS_ASSERT_ZERO("Failed to read last quantum from disk");

	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_FILE_READ_LAST_RECORDED_QUANTUM,
	    MS_STATUS_FILE_READ_ERROR);
    }

    return;
}

/**
 * @brief Align quantum buffer to quantum size and write it to disk.
 *
 * @pre 1. record file is opened for append,
 *      2. last quantum was read into quantum buffer
 *         (from disk or from demux output buffer).
 *      3. m_num_bytes_padding is updated according to the buffer size.
 *
 * @param job_id ID of the job, must be
 *               MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE
 * @param operation determines whether the caller request to do or undo the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleAlignWriteLastQuantumToFileJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAlignWriteLastQuantumToFileJob");
    MS_STATUS              ms_status = MS_STATUS_OK;
    FSSRequestDoneNfyFunc  fs_server_write_callback = NULL;
    DISKDEST_FILTER       *p_diskdest    = (DISKDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE);

    /* set the callback function according to the job operation -
       Do: to send JobDone, and increase the bytes written.
       Undo: to send JobUndone */
    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    fs_server_write_callback = DoFileWriteLastQuantumToFileCallback;
	    break;
	    
	case E_JOB_OPERATION_UNDO:
	    fs_server_write_callback = UndoFileWriteLastQuantumToFileCallback;
	    break;
	    
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* switch */

    /* if num of bytes for padding is 0, nothing to be done */
    if(p_diskdest->m_num_bytes_padding != 0)
    {
        p_diskdest->AlignAndWriteLastQuantumBuffer(fs_server_write_callback,
						   XFALSE);
    }

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_2("align job failed. status=%s, operation=%d",
		      MS_COMMON::StatusToString(ms_status), operation);
	MS_ASSERT_ZERO("align job failed");
    }

    /* if write was not done, return from job */
    if ((p_diskdest->m_num_bytes_padding == 0) ||
	(ms_status != MS_STATUS_OK))
    {
	switch(operation)
	{
	    case E_JOB_OPERATION_DO:
		p_diskdest->m_p_item->JobDone(
		    MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE,
		    ms_status);
		break;

	    case E_JOB_OPERATION_UNDO:
		p_diskdest->m_p_item->JobUndone(MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE);
		break;

	    case E_JOB_OPERATION_INVALID:
	    case E_JOB_OPERATION_LAST:
		MS_ASSERT_ZERO("Invalid type of operation");
		break;

	} /* switch */
    } /* if */

    return;
}

/** 
 * @brief Add null padding to last quantum buffer to align it to 
 *        write quantum size, and write it to the FS.
 *        This is a generic function to be used in job, and it will
 *        cause a seek in the file to offset from which the quantum was read.
 * @pre num_bytes_padding is filled
 * 
 * @param write_callback callback function to pass to FS SERVER Write
 * @param is_force_write Should we write this buffer anyway, regardless
 *        of the FS SERVER logic of writing the last chunk. Note that FS 
 *        SERVER is using VFS porting layer that writes the last chunk in Fusion, 
 *        and does not perform the write on MOR. 
 * 
 * @temporal asynchronous, long 
 */
void DISKDEST_FILTER::AlignAndWriteLastQuantumBuffer(
    _in_ FSSRequestDoneNfyFunc  write_callback,
    _in_ XBOOL                  is_force_write)
{
    XDEBUG_DEFINE_FUNC_INFO("AlignAndWriteLastQuantumBuffer");

    char          *p_padding_buf = 0;

    MS_ASSERT((m_num_bytes_padding != 0) &&
	      (m_num_bytes_padding < m_write_quantum_size));
	    
    /* add null packets to pad buffer to quantum size */
    p_padding_buf =
	(char *)((int)m_p_quantum_buffer + 
		 (m_write_quantum_size - m_num_bytes_padding));

    MSUTILS::PadBufferWithNullPackets(
	p_padding_buf,         /* start padding offset in buffer */
	m_packet_size,         /* packet size */
	m_num_bytes_padding,  /* number of bytes to add */
	true);  /* do sync */
        
    /*
      @iarosov reverted back the offset calc for the sake of 01079293 ULive or MSCQ1077427
    */
    XDEBUG_TRACE1_4("opened file size = [%ld, %lu]"
		    "amount of bytes written: [%ld, %lu]",
		    MSUTILS::XI64Hi(&(m_opened_file_size64)),
		    MSUTILS::XI64Low(&(m_opened_file_size64)),
		    MSUTILS::XI64Hi(&(m_bytes_written)),
		    MSUTILS::XI64Low(&(m_bytes_written)));		    
    CalcLastQuantumFileOffset(&m_last_quantum_offset);
    XDEBUG_TRACE1_2("Setting offset to [%ld, %lu]",
		    MSUTILS::XI64Hi(&m_last_quantum_offset),
		    MSUTILS::XI64Low(&m_last_quantum_offset));
    
    /* write the buffer to the record file */
    XDEBUG_TRACE1_2("write last LCM to disk: "
		    "num_bytes_padding=%lu, valid_bytes=%lu.",
		    m_num_bytes_padding,
		    (m_write_quantum_size - m_num_bytes_padding));

    m_is_writing_last_quantum = XTRUE;

    /* KTAL if is_force_write == TRUE, means that we need to force the write of 
       the last chunk to the disk, don't tell the FS_SERVER that this chunk is 
       the last quantum. 
       This way, the FS SERVER will not perform it's internal logic to decide 
       whether to write this chunk or not. */
       
    FS_SERVER_ExtendedWrite(
	write_callback,
	this,
	&(m_fs_info),
	&m_last_quantum_offset, /* seek to last quantum */
	MS_SEEK_MODE_SET, /*@iarosov reverted this back to origin for good as well */ 
	m_p_quantum_buffer,
	m_write_quantum_size,
	NULL,                               /* aux is not required */
	0,                                  /* aux is not required */
	(is_force_write ? XFALSE : XTRUE)); /* writing last quantum!  */

    return;
}

/** 
 * @brief Add null padding to last quantum buffer to align it to 
 *        write quantum size, and write it to the FS.
 *        This is BDL-specific function that doesn't require seek.
 *        It effectively writes beyond the last write point. 
 * @pre num_bytes_padding is filled
 * 
 * @param write_callback callback function to pass to FS SERVER Write
 * @param is_force_write Should we write this buffer anyway, regardless
 *        of the FS SERVER logic of writing the last chunk. Note that FS 
 *        SERVER is using VFS porting layer that writes the last chunk in Fusion, 
 *        and does not perform the write on MOR. 
 * 
 * @temporal asynchronous, long 
 */
void DISKDEST_FILTER::AlignAndWriteLastQuantumBufferTail(
    _in_ FSSRequestDoneNfyFunc  write_callback,
    _in_ XBOOL                  is_force_write)
{
    XDEBUG_DEFINE_FUNC_INFO("AlignAndWriteLastQuantumBufferTail");

    char          *p_padding_buf = 0;

    MS_ASSERT((m_num_bytes_padding != 0) &&
	      (m_num_bytes_padding < m_write_quantum_size));
	    
    /* add null packets to pad buffer to quantum size */
    p_padding_buf =
	(char *)((int)m_p_quantum_buffer + 
		 (m_write_quantum_size - m_num_bytes_padding));

    MSUTILS::PadBufferWithNullPackets(
	p_padding_buf,         /* start padding offset in buffer */
	m_packet_size,         /* packet size */
	m_num_bytes_padding,  /* number of bytes to add */
        true);  /* do sync */

        
    /*
      it looks like the seek is not really needed here and can cause problems in some scenarios in MOR BDL
      that is the reason we overide the offset calculation here and prevent the seek in the fs_server call below
    */
    XI64Set(&m_last_quantum_offset,&ms_zero64);
    XDEBUG_TRACE1_0("Setting offset to 0");
    XDEBUG_TRACE1_4("opened file size = [%ld, %lu]"
		    "amount of bytes written: [%ld, %lu]",
		    MSUTILS::XI64Hi(&(m_opened_file_size64)),
		    MSUTILS::XI64Low(&(m_opened_file_size64)),
		    MSUTILS::XI64Hi(&(m_bytes_written)),
		    MSUTILS::XI64Low(&(m_bytes_written)));		    
    
    /* write the buffer to the record file */
    XDEBUG_TRACE1_2("write last LCM to disk: "
		    "num_bytes_padding=%lu, valid_bytes=%lu.",
		    m_num_bytes_padding,
		    (m_write_quantum_size - m_num_bytes_padding));

    m_is_writing_last_quantum = XTRUE;

    /* KTAL if is_force_write == TRUE, means that we need to force the write of 
       the last chunk to the disk, don't tell the FS_SERVER that this chunk is 
       the last quantum. 
       This way, the FS SERVER will not perform it's internal logic to decide 
       whether to write this chunk or not. */
       
    FS_SERVER_ExtendedWrite(
	write_callback,
	this,
	&(m_fs_info),
	&m_last_quantum_offset, /* seek to last quantum */
	MS_SEEK_MODE_CUR, /*dont do seek - this is a fix done for mor bdl - we were not sure that the seek here was needed  */
	m_p_quantum_buffer,
	m_write_quantum_size,
	NULL,                               /* aux is not required */
	0,                                  /* aux is not required */
	(is_force_write ? XFALSE : XTRUE)); /* writing last quantum!  */

    return;
}

/** 
 * @brief Calculate the last quantum offset in the current file
 * 
 * @param p_last_quantum_offset returned offset in the file
 * 
 * @temporal synchronous, immediate
 */
void DISKDEST_FILTER::CalcLastQuantumFileOffset(_out_ XI64            *p_last_quantum_offset64)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcLastQuantumFileOffset");

    XI64                   quantum_size64;
    XI64                   file_end_offset64;

    /* calculate the quantum size in XI64 */
    XI64SetLong(&quantum_size64, 0, m_write_quantum_size);

    /*
      calculate the EOF position.
      This function is being called both on start record
      and at end record.
      At start record: the bytes written should be 0!!
      so the calculation includes exactly the
      opened file size. note that this open
      file size may not be aligned to LCM.
      At end record: the bytes written is added in order to
      get us to end of the file
    */
    XI64Add(&(file_end_offset64),
	    &(m_opened_file_size64),
	    &(m_bytes_written));

    /*
      Round to LCM, in case it is not aligned yet.
      The file end may not be aligned to LCM at record
      start, since the open file size from VFS is not
      aligned.
    */
    MSUTILS::RoundDown64(&file_end_offset64,
			&quantum_size64,
			p_last_quantum_offset64);
    
    XDEBUG_TRACE1_7("last quantum offset: File=%d, "
		    "opened_file_size=[%ld, %lu], "
		    "last_quantum_seek=[%ld, %lu] "
		    "file_end_offset=[%ld, %lu] ",
		    m_fs_info.file_handle,
		    MSUTILS::XI64Hi(&(m_opened_file_size64)),
		    MSUTILS::XI64Low(&(m_opened_file_size64)),
		    MSUTILS::XI64Hi(p_last_quantum_offset64),
		    MSUTILS::XI64Low(p_last_quantum_offset64),
		    MSUTILS::XI64Hi(&file_end_offset64),
		    MSUTILS::XI64Low(&file_end_offset64));
    return;
}

/**
 * @brief Callback from FS SERVER after writing last quantum
 * @pre Last quantum was written to disk, Do operation
 *
 * @param p_response pointer to read result
 *
 * @temporal synchronous, short
 */
void DISKDEST_FILTER::DoFileWriteLastQuantumToFileCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DoFileWriteLastQuantumToFileCallback");
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER *)(p_response->p_user_data);
    XI64             bytes_write64;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* finished writing last quantum */
    MS_ASSERT(p_diskdest->m_is_writing_last_quantum == XTRUE);
    p_diskdest->m_is_writing_last_quantum = XFALSE;

    /* Check that the write succeeded and that the whole quantum was written */
    if((p_response->response.response_ext_write.seek_stat !=
	E_FSSERVER_STATUS_SUCCESS) ||
       (p_response->response.response_ext_write.write_stat !=
	E_FSSERVER_STATUS_SUCCESS) ||
       (p_response->response.response_ext_write.write_nbytes !=
	(int)p_diskdest->m_write_quantum_size))
    {
	/* write failed! */

	/* special handling for disk full error*/
	/* @todo write MS_COMMON_ConvertFSServerStatus(fs_server_status) */
	if(p_response->response.response_ext_write.write_stat ==
	   E_FSSERVER_STATUS_NO_SPACE)
	{
	    XDEBUG_ERR1_1("MS_STATUS_NO_SPACE_ON_DISK occured in "
			  "Diskdest Filter %#p",
			  p_diskdest);
	    XERR_RAISE(ms_status, MS_STATUS_NO_SPACE_ON_DISK);
	}
	else /* file write error */
	{
	    XDEBUG_ERR1_2("MS_STATUS_FILE_WRITE_ERROR occured in Diskdest "
			  "Filter %#p, write_nbytes=%d.",
			  p_diskdest,
			  p_response->response.response_ext_write.write_nbytes);
	    XERR_RAISE(ms_status, MS_STATUS_FILE_WRITE_ERROR);
	}
    }
    else /* succeeded to write */
    {
	/* add the null padding to file size - to be in sync with
	   XTVFS, MDI and MFS.
	   At start append record, all the system is aware of the
	   added null packets */
	XI64SetLong(&bytes_write64, 0, p_diskdest->m_num_bytes_padding);
	XI64Add(&(p_diskdest->m_bytes_written),
		&(p_diskdest->m_bytes_written),
		&bytes_write64);

	XDEBUG_TRACE1_5(
	    "file=%d, fs_new_offset=[%ld, %lu], bytes_written=[%ld, %lu].",
	    p_diskdest->m_fs_info.file_handle,
	    MSUTILS::XI64Hi(&p_response->response.response_ext_write.new_offset),
	    MSUTILS::XI64Low(&p_response->response.response_ext_write.new_offset),
	    MSUTILS::XI64Hi(&(p_diskdest->m_bytes_written)),
	    MSUTILS::XI64Low(&(p_diskdest->m_bytes_written)));
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        p_diskdest->m_num_bytes_padding = 0;
    }

    p_diskdest->m_p_item->JobDone(
	MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE,
	ms_status);
    return;
}

/**
 * @brief Callback from FS SERVER after writing last quantum
 * @pre Last quantum was written to disk, UnDo operation
 *
 * @param p_response pointer to read result
 *
 * @temporal synchronous, short
 */
void DISKDEST_FILTER::UndoFileWriteLastQuantumToFileCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UndoFileWriteLastQuantumToFileCallback");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)(p_response->p_user_data);
    XULONG           last_lcm_valid_bytes = 0;
    XI64             last_lcm_valid_bytes64;
    MS_STATUS        ms_status = MS_STATUS_OK;
#ifndef DISABLE_MONITOR
    XI64                        bytes_from_start;
#endif /* DISABLE_MONITOR */

    /* finished writing last quantum */
    MS_ASSERT(p_diskdest->m_is_writing_last_quantum == XTRUE);
    p_diskdest->m_is_writing_last_quantum = XFALSE;

    /* Check that the write succeeded and that the whole quantum was written */
    if((p_response->response.response_ext_write.seek_stat !=
	E_FSSERVER_STATUS_SUCCESS) ||
       (p_response->response.response_ext_write.write_stat !=
	E_FSSERVER_STATUS_SUCCESS) ||
       ((p_response->response.response_ext_write.write_nbytes !=
         (int)p_diskdest->m_write_quantum_size) &&
        (p_response->response.response_ext_write.write_nbytes != 0)))
    {
	/* write failed! */

        /* special handling for disk full error */
	/* @todo write MS_COMMON_ConvertFSServerStatus(fs_server_status) */
	if(p_response->response.response_ext_write.write_stat ==
	   E_FSSERVER_STATUS_NO_SPACE)
	{
	    XDEBUG_ERR1_1("MS_STATUS_NO_SPACE_ON_DISK occured in "
			  "Diskdest Filter %#p",
			  p_diskdest);
	    XERR_RAISE(ms_status, MS_STATUS_NO_SPACE_ON_DISK);
	}
	else /* file write error */
	{
	    XDEBUG_ERR1_2("MS_STATUS_FILE_WRITE_ERROR occured in Diskdest "
			  "Filter %#p, write_nbytes=%d.",
			  p_diskdest,
			  p_response->response.response_ext_write.write_nbytes);
	    XERR_RAISE(ms_status, MS_STATUS_FILE_WRITE_ERROR);
	}
    }
    else
    {
	/* At Free record: update the bytes written to include the
	   part of last LCM that is valid, so the truncate to MDI and
	   VFS will be at the correct place. 
           if last quantum not written, last_lcm_valid_bytes = 0. */
        if (p_response->response.response_ext_write.write_nbytes != 0)
        {
            last_lcm_valid_bytes =
		p_diskdest->m_write_quantum_size - p_diskdest->m_num_bytes_padding;
        }

	XI64SetLong(&(last_lcm_valid_bytes64),
		    0,
		    last_lcm_valid_bytes);

	XI64Add(&(p_diskdest->m_bytes_written),
		&(p_diskdest->m_bytes_written),
		&(last_lcm_valid_bytes64));

	XDEBUG_TRACE1_6(
	    "file=%d, fs_new_offset=[%ld, %lu], write_nbytes=%d, "
	    "total bytes_written=[%ld, %lu].",
	    p_diskdest->m_fs_info.file_handle,
	    MSUTILS::XI64Hi(&p_response->response.response_ext_write.new_offset),
	    MSUTILS::XI64Low(&p_response->response.response_ext_write.new_offset),
	    p_response->response.response_ext_write.write_nbytes,
	    MSUTILS::XI64Hi(&p_diskdest->m_bytes_written),
	    MSUTILS::XI64Low(&p_diskdest->m_bytes_written));

#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */

	XI64Add(&(bytes_from_start),
		&(p_diskdest->m_bytes_written),
		&(p_diskdest->m_opened_file_size64));

	XDEBUG_TRACE3_4("updating monitor status. written so far: [%ld,%lu], "
			"on disk: [%ld,%lu].",
			MSUTILS::XI64Hi(&p_diskdest->m_bytes_written),
			MSUTILS::XI64Low(&p_diskdest->m_bytes_written),
			MSUTILS::XI64Hi(&bytes_from_start),
			MSUTILS::XI64Low(&bytes_from_start));

	/* notify monitor engine */
	MONITOR::UpdateStatus(
	    p_diskdest->m_p_item,
	    XFALSE,    /* position updated in bytes, not packets */
	    &ms_zero64, /* invalid */
	    &bytes_from_start); /* position in bytes (from start) */

#endif /* DISABLE_MONITOR */
    }

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("write last quantum failed. status=%s",
		      MS_COMMON::StatusToString(ms_status));
	MS_ASSERT_ZERO("write last quantum failed");
    }

    /* at free record we do not need to inform the MDI regrading
       the null packets added, so init the value */
    p_diskdest->m_num_bytes_padding = 0;

    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE);
    return;
}

/**
 * @brief Report added null bytes to MDI in order to sync between metadata
 *        files and the stream file.
 *
 * @pre last quantum was written to disk.
 *
 * @param job_id ID of the job, must be
 *               MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS
 * @param operation determines whether the caller request to do the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleMdiReportAddedNullPacketsJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleMdiReportAddedNullPacketsJob");
    DISKDEST_FILTER  *p_diskdest    = (DISKDEST_FILTER*)p_user_data;
#ifdef ENABLE_PVR
    XI64              num_bytes_padding64;
#endif /* ENABLE_PVR */

    MS_ASSERT(job_id == MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /* if num of bytes for padding is 0, leave the function */
    if (p_diskdest->m_num_bytes_padding != 0)
    {
#ifdef ENABLE_PVR /* MDI Server only if PVR is enabled */

	XI64SetLong(&num_bytes_padding64, 0, p_diskdest->m_num_bytes_padding);

	MDI_SERVER_SetNumberOfAddedBytes(
	    SetNumberOfAddedBytesJobCallback,
	    p_diskdest,
	    p_diskdest->m_p_item->GetXconnection(),
	    p_diskdest->m_packet_size,
	    p_diskdest->m_opened_file_size64,
	    num_bytes_padding64);

#else /* not ENABLE_PVR */
	/* set the padding tp zero, the padding operation is done */
	p_diskdest->m_num_bytes_padding = 0;
	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS,
	    MS_STATUS_OK);
#endif /* ENABLE_PVR */
    }
    else
    {
	/* set the padding tp zero, the padding operation is done */
        p_diskdest->m_num_bytes_padding = 0;

        /* no packets were added */
	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS,
	    MS_STATUS_OK);
    }

    return;
}

#ifdef ENABLE_PVR
/**
 * @brief callback for reporting last packet number to MDI
 * @pre MDI is opened and context exists
 *
 * @param user_data user data delivered by the mdi_server
 * @param p_info mdi_server info for current mdi_server request
 *
 * @temporal synchronous, immediate
 * @sa MDI_SERVER_SetNumberOfAddedBytes
 */
void DISKDEST_FILTER::SetNumberOfAddedBytesJobCallback(
    _in_ void                     *user_data,
    _in_ const MDI_SERVER_INFO    *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetNumberOfAddedBytesJobCallback");
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER *)user_data;

    /* set the padding tp zero, the padding operation is done */
    p_diskdest->m_num_bytes_padding = 0;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	/* notify item for Job done successfully */
	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS,
	    MS_STATUS_OK);
    }
    else /* MDI error at reporting last packet */
    {
	/* notify item for Job done with error */
	XDEBUG_WARN1_1("Job returned error from MDI = %d",
		       p_info->ms_meta_status);
	p_diskdest->m_p_item->JobDone(
	    MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS,
	    MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }

    return;
}
#endif /* #ifdef ENABLE_PVR */


/**
 * @brief Handle undo job to truncate MDI files at free record,
 *        in order to sync it with the real amount of bytes that were
 *        written to the disk.
 * @pre record file should be opened. The last LCM was written to file.
 *
 * @param job_id ID of the job, must be
 *               MS_JOB_ID_MDI_REPORT_ADDED_NULL_PACKETS
 * @param operation determines whether the caller request to do the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleMdiTruncateJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleMdiTruncateJob");
    DISKDEST_FILTER       *p_diskdest    = (DISKDEST_FILTER*)p_user_data;
    XULONG                 last_lcm_valid_bytes = 0;
    XI64                   last_lcm_valid_bytes64 = ms_zero64;

    MS_ASSERT(job_id == MS_JOB_ID_MDI_TRUNCATE);
    MS_ASSERT(operation == E_JOB_OPERATION_UNDO);

    /* the real end byte on the disk is the current connection's bytes written
       added to the file size that was received at open */
    XI64Add(&(p_diskdest->m_end_byte),
	    &(p_diskdest->m_opened_file_size64),
	    &(p_diskdest->m_bytes_written));

    /* 
       We may write 1 more LCM in the next job which ALIGN_AND_WRITE_LAST_QUANTUM_TO_FILE
       In case we are going to the additional LCM, we need to tell MDI how many real
       packets there are in that LCM.
       We know there is an LCM to write if we previously calculated the padding.
    */
    if (p_diskdest->m_num_bytes_padding > 0)
    {
	/*
	  CQ196630: KTAL: The fix was to move the MDI truncate job to run before
	  the actual write of the last LCM to the disk.
	  At this stage, the bytes_written does not include the last LCM valid
	  packets that we're about to write.
	  So add these bytes manually to the calculation of truncate point that
	  will be after the write of last LCM to the disk.
	*/
	last_lcm_valid_bytes =
	    p_diskdest->m_write_quantum_size - p_diskdest->m_num_bytes_padding;
	
	XI64SetLong(&(last_lcm_valid_bytes64),
		    0,
		    last_lcm_valid_bytes);

	XI64Add(&(p_diskdest->m_end_byte),
		&(p_diskdest->m_end_byte),
		&(last_lcm_valid_bytes64));
    }

    XDEBUG_TRACE1_10("File=%d, vfile handle=%lu, open_file_size=[%lu, %d], "
		     "written bytes=[%lu, %d], last lcm bytes=[%lu, %d], "
		     "report end byte=[%lu, %d].",
		     p_diskdest->m_fs_info.file_handle,
		     p_diskdest->m_fs_info.vfs_session_handle,
		     MSUTILS::XI64Hi(&p_diskdest->m_opened_file_size64),
		     MSUTILS::XI64Low(&p_diskdest->m_opened_file_size64),
		     MSUTILS::XI64Hi(&p_diskdest->m_bytes_written),
		     MSUTILS::XI64Low(&p_diskdest->m_bytes_written),
		     MSUTILS::XI64Hi(&last_lcm_valid_bytes64),
		     MSUTILS::XI64Low(&last_lcm_valid_bytes64),
		     MSUTILS::XI64Hi(&p_diskdest->m_end_byte),
		     MSUTILS::XI64Low(&p_diskdest->m_end_byte));

#ifdef ENABLE_PVR
    /* report the end byte to MDI, and truncate if needed */
    MDI_SERVER_TruncateMdiToEndByte(
	MdiTruncateCallback,
	p_diskdest,
	p_diskdest->m_p_item->GetXconnection(),
	p_diskdest->m_packet_size,
	p_diskdest->m_end_byte);

#else /* not ENABLE_PVR */

    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_MDI_TRUNCATE);

#endif /* ENABLE_PVR */

    return;
}

#ifdef ENABLE_PVR
/**
 * @brief Handle callback from MDI after sync to end recorded byte
 * report this end byte to the FS.
 *
 * @param user_data user data delivered by the mdi_server
 * @param p_info mdi_server info for current mdi_server request
 *
 * @temporal asynchronous, long
 * @sa MDI_SERVER_TruncateMdiToEndByte
 */
void DISKDEST_FILTER::MdiTruncateCallback(
    _in_ void                     *user_data,
    _in_ const MDI_SERVER_INFO    *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiTruncateCallback");
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)user_data;
    MS_STATUS ms_status = MS_STATUS_OK;

    if(p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_1("MDI failed to truncate file. status=%d",
		      p_info->ms_meta_status);
	XERR_RAISE(ms_status, MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }

    /* validate that the end byte returned from MDI truncate
       is lower or equal to the given byte by the MS calculation */
    if (!XI64GE(&(p_diskdest->m_end_byte),
		&(p_info->u.truncate_end_byte_data.end_byte)))
    {
	/* MDI truncate extended the end point ? Not logical! */
	MS_ASSERT_ZERO("MDI returned end byte is bigger than the original "
		       "end byte calculated in MS.");	
	XERR_RAISE(ms_status, MS_STATUS_MDI_ERROR);
    }
    else
    {
	/* finally - update the synced end data */
        p_diskdest->m_end_byte = p_info->u.truncate_end_byte_data.end_byte;
        p_diskdest->m_end_time_milli = p_info->u.truncate_end_byte_data.end_time_milli;
    }
XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("truncate MDI to end packet failed. status=%s",
		      MS_COMMON::StatusToString(ms_status));
	MS_ASSERT_ZERO("Failed to truncate MDI to end packet");
    }

    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_MDI_TRUNCATE);
    return;
}
#endif /* ENABLE_PVR */

/**
 * @brief report the end file size to VFS.
 * @pre record file should be opened. MDI and stream file were synced.
 *
 * @param job_id ID of the job, must be
 *               MS_JOB_ID_VFS_REPORT_END_RECORD_BYTE
 * @param operation determines whether the caller request to do the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleVfsReportEndRecordedByteJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleVfsReportEndRecordedByteJob");

    DISKDEST_FILTER       *p_diskdest    = (DISKDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_VFS_REPORT_END_RECORD_BYTE);
    MS_ASSERT(operation == E_JOB_OPERATION_UNDO);

    FS_SERVER_ReportEndRecord(
	FileReportEndRecordCallback,
	p_diskdest,
	&(p_diskdest->m_fs_info),
	p_diskdest->m_end_byte,
	p_diskdest->m_end_time_milli);

    return;
}

/**
 * @brief callback from fs server for notifying the end packet for record.
 * @pre VFS session is opened.
 *
 * @param p_response a pointer to fs server response
 *
 * @temporal synchronous, immediate
 * @sa FS_SERVER_ReportEndRecord
 */
void DISKDEST_FILTER::FileReportEndRecordCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileReportEndRecordCallback");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)(p_response->p_user_data);

    MS_ASSERT(p_response->response.response_report_end.report_end_stat ==
	      E_FSSERVER_STATUS_SUCCESS);

    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_VFS_REPORT_END_RECORD_BYTE);
    return;
}

/**
 * @brief callback from fs server for notifying the start of segmented download
 * @pre VFS session is opened.
 *
 * @param p_response a pointer to fs server response
 *
 * @temporal synchronous, immediate
 * @sa FS_SERVER_ReportEndRecord
 */
void DISKDEST_FILTER::ReportVfsSegmentedDownloadStartedCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ReportVfsSegmentedDownloadStartedCallback");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)(p_response->p_user_data);

    MS_ASSERT(p_response->response.response_report_end.report_end_stat ==
	      E_FSSERVER_STATUS_SUCCESS);

    p_diskdest->m_p_item->JobDone(MS_JOB_ID_VFS_REPORT_SEGMENTED_DOWNLOAD_STATE,MS_STATUS_OK);
    return;
}

/**
 * @brief callback from fs server for notifying the end of segmented download
 * @pre VFS session is opened.
 *
 * @param p_response a pointer to fs server response
 *
 * @temporal synchronous, immediate
 * @sa FS_SERVER_ReportEndRecord
 */

void DISKDEST_FILTER::ReportVfsSegmentedDownloadEndedCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ReportVfsSegmentedDownloadEndedCallback");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)(p_response->p_user_data);

    MS_ASSERT(p_response->response.response_report_end.report_end_stat ==
	      E_FSSERVER_STATUS_SUCCESS);

    p_diskdest->m_p_item->JobUndone(MS_JOB_ID_VFS_REPORT_SEGMENTED_DOWNLOAD_STATE);
    return;
}

/*---------------------------------------------------------------------------*/

/**
 * @brief Save the client's private data to MDI, if
 *        was not saved yet.
 * @pre MDI is opened.
 *
 * @param job_id ID of the job - must be MS_JOB_ID_SET_PUSH_THRESHOLD
 * @param operation determines whether the caller request to do or undo the job
 * @param p_user_data Pointer to user data which must be pointer to this filter
 *
 * @temporal asynchronous, long
 */
void DISKDEST_FILTER::HandleSavePrivateDataJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSavePrivateDataJob");

#ifdef ENABLE_PVR
    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)p_user_data;
#endif /* ENABLE_PVR */

    MS_ASSERT(job_id == MS_JOB_ID_SAVE_PRIVATE_DATA_IF_NEEDED);
    MS_ASSERT(operation == E_JOB_OPERATION_UNDO);

    /*
      This job is assumed to be called after MetaStartRecord
      was called.

      It is saving any PMT data that was given before
      run item, by MS_StoreRecordingPrivateData().
    */

#ifdef ENABLE_PVR /* MDI Server only if PVR is enabled */

    if(p_diskdest->m_pending_private_data_size > 0)
    {
	/* client does not expect another callback */
        p_diskdest->m_client_expects_pmt_callback = XFALSE;

        p_diskdest->SavePmtDataInternal(p_diskdest->m_pending_private_data_size,
					p_diskdest->m_p_private_data,
					XTRUE,
					SavePrivateDataJobCallback);
	p_diskdest->m_pending_private_data_size = 0;
    }
    else
    {
	p_diskdest->m_p_item->JobUndone(MS_JOB_ID_SAVE_PRIVATE_DATA_IF_NEEDED);
    }

#endif /* ENABLE_PVR */

    return;
}
/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleSetDestRequirementInfoJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SET_DEST_REQUIREMENT_INFO
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_SET_DEST_REQUIREMENT_INFO
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetDestRequirementInfoJob");

    DISKDEST_FILTER *p_diskdest = (MSCPP::DISKDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_DEST_REQUIREMENT_INFO);

    p_diskdest->m_doing_job = XTRUE;
    p_diskdest->m_job_id = job_id;
    p_diskdest->m_job_operation = operation;

    /* if we're waiting for file open - the quantum variables are set 0,
       therefore we can't send them to the source, we must postpone
       the job completion. We don't know if we're waiting for open or close
       so we postpone anyway */
    if (E_DISKDEST_FSM_STATE_WAITING_FILE_READY == p_diskdest->m_fsm_state)
    {
	/* postpone the job until the info is ready */
	p_diskdest->Fsm(E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB, NULL);
    }
    else
    {
	/* info is valid, complete now */
	p_diskdest->CompleteSetDestRequirementInfoJob();
    }
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::CompleteSetDestRequirementInfoJob()
/*!<
  \Description: Completes the MS_JOB_ID_SET_DEST_REQUIREMENT_INFO
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CompleteSetDestRequirementInfoJob");
    SRC_CMD cmd;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(MS_JOB_ID_SET_DEST_REQUIREMENT_INFO == m_job_id);

    switch (m_job_operation)
    {
	case E_JOB_OPERATION_DO:
	    cmd.tag = E_SRC_CMD_READ_REQUERIMENT_INFO_TAG;
	    cmd.data.read_requirements_info.quantum_size_bytes = m_write_quantum_size;
	    cmd.data.read_requirements_info.alignment_bytes = m_disk_required_alignment;
	    cmd.data.read_requirements_info.read_timeout = DemuxOutputTimeoutForRecord;
	    cmd.data.read_requirements_info.should_pass_data = XTRUE;
	    /*This variable is set to raise MSSI exception on threshold crossed, recording does not need so set as 100%*/
	    cmd.data.read_requirements_info.buffer_threshold_crossed_percentage = DEMUX_BUFFER_THRESHOLD_CROSSED_PERCENTAGE;
	    /*This variable is set to raise MSSI exception on threshold crossed, recording does not need so set as 0*/
	    cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor = DEMUX_BUFFER_THRESHOLD_CROSSED_TIME_FACTOR; 
	    /* No limitation on buffer-size from disk's POV (limitation might be set by other filters, e.g. DRM_PUSH). */
	    cmd.data.read_requirements_info.max_buffer_size = 0; /* 0 means no limitation */
	    m_p_attached_src->Command(this,&cmd);
	    m_p_item->JobDone(MS_JOB_ID_SET_DEST_REQUIREMENT_INFO, ms_status);
	    break;
	    
	case E_JOB_OPERATION_UNDO:
	    cmd.tag = E_SRC_CMD_READ_REQUERIMENT_INFO_TAG;
	    cmd.data.read_requirements_info.quantum_size_bytes = m_write_quantum_size;
	    cmd.data.read_requirements_info.alignment_bytes = m_disk_required_alignment;
	    cmd.data.read_requirements_info.read_timeout = DemuxOutputTimeoutForRecord;
	    cmd.data.read_requirements_info.buffer_threshold_crossed_percentage = DEMUX_BUFFER_THRESHOLD_CROSSED_PERCENTAGE;
	    cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor = DEMUX_BUFFER_THRESHOLD_CROSSED_TIME_FACTOR;
	    cmd.data.read_requirements_info.max_buffer_size = 0;
	    cmd.data.read_requirements_info.should_pass_data = XFALSE;
	    
	    m_p_attached_src->Command(this,&cmd);
	    m_p_item->JobUndone(MS_JOB_ID_SET_DEST_REQUIREMENT_INFO);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
    
    XDEBUG_TRACE1_6("issue command of READ_REQUIREMENTS_INFO with value: "
		    "cmd.data.read_requirements_info.quantum_size_bytes = %d "
		    "cmd.data.read_requirements_info.alignment_bytes = %d "
		    "cmd.data.read_requirements_info.read_timeout = %d"
		    "cmd.data.read_requirements_info.should_pass_data = %d"
		    "cmd.data.read_requirements_info.buffer_threshold_crossed_percentage =%lu"
		    "cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor =%lu",		    
		    cmd.data.read_requirements_info.quantum_size_bytes,
		    cmd.data.read_requirements_info.alignment_bytes,
		    cmd.data.read_requirements_info.read_timeout,
		    cmd.data.read_requirements_info.should_pass_data,
		    cmd.data.read_requirements_info.buffer_threshold_crossed_percentage,
		    cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor);

    m_doing_job     = XFALSE;
    m_job_id 	    = MS_JOB_ID_INVALID;
    m_job_operation = E_JOB_OPERATION_INVALID;
}

void DISKDEST_FILTER::HandleVfsReportSegmentedDownloadState(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleVfsReportSegmentedDownloadState");

    DISKDEST_FILTER *p_diskdest = (MSCPP::DISKDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_VFS_REPORT_SEGMENTED_DOWNLOAD_STATE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    FS_SERVER_ReportVfsSegmentedDownloadState(
		ReportVfsSegmentedDownloadStartedCallback,
		p_diskdest,
		&(p_diskdest->m_fs_info),
		XTRUE);
	    break; 
	case E_JOB_OPERATION_UNDO:
	    FS_SERVER_ReportVfsSegmentedDownloadState(
		ReportVfsSegmentedDownloadEndedCallback,
		p_diskdest,
		&(p_diskdest->m_fs_info),
		XFALSE);
	    break; 
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleGetPacketSizeJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DISKDEST_GET_PACKET_SIZE
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_DISKDEST_GET_PACKET_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetPacketSizeJob");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)p_user_data;
    ITEM_VARIABLE  item_variable;
    MS_STATUS ms_status = MS_STATUS_OK;


    MS_ASSERT(job_id == MS_JOB_ID_DISKDEST_GET_PACKET_SIZE);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    p_diskdest->m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);

    /* Data Files - no packet size. nothing to do */
    if (item_variable.u.is_data_file.result == XFALSE)
    {
        p_diskdest->m_packet_size = p_diskdest->m_p_item->GetPacketSize();

	if (p_diskdest->m_packet_size == 0)
	{
	    ms_status = MS_STATUS_ERROR;
	}
    }

    p_diskdest->m_p_item->JobDone(
	MS_JOB_ID_DISKDEST_GET_PACKET_SIZE,
	ms_status);
}

/*---------------------------------------------------------------------------*/
void DISKDEST_FILTER::HandleDetermineQuantumSizeJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DISKDEST_DETERMINE_QUANTUM_SIZE
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_DISKDEST_DETERMINE_QUANTUM_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDetermineQuantumSizeJob");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;


    MS_ASSERT(job_id == MS_JOB_ID_DISKDEST_DETERMINE_QUANTUM_SIZE);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);
    
    /* This job is called in BDL recording, since we need to set m_write_quantum_size
       because remux us using it when calling E_DEST_QUERY_AG_READ_REQUIREMENTS in 
       QUERY_DEST_FILTER_QUANTUM_SIZE job,
       In BDL recording this is happenning before we open the recording file.
       In a regular recording it will be set when doing MS_JOB_ID_OPEN_RECORDING_FILE */
    
    p_diskdest->m_disk_required_alignment = FileSystemAlignment;
    p_diskdest->m_disk_sector_size = DiskSectorSize;    
    
    p_diskdest->m_write_quantum_size =
	MSUTILS::Lcm(p_diskdest->m_disk_required_alignment,
			    p_diskdest->m_disk_sector_size);
    
    p_diskdest->m_write_quantum_size =
	MSUTILS::Lcm(p_diskdest->m_write_quantum_size,
		    p_diskdest->m_packet_size);
    XDEBUG_TRACE1_1("DISKDEST quantum size is %d",p_diskdest->m_write_quantum_size);
    p_diskdest->m_p_item->JobDone(
	MS_JOB_ID_DISKDEST_DETERMINE_QUANTUM_SIZE,
	ms_status);
}

#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */
/*---------------------------------------------------------------------------*/
MS_STATUS DISKDEST_FILTER::HandleBytesProgressMonitorRequest(
    _in_ XULONG                          monitor_id,
    _in_ MONITOR_OPERATION               operation,
    _in_ const ITEM_MONITOR_REQUEST     *p_monitor_start_request,
    _in_ void                           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DISKDEST_GET_PACKET_SIZE
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_DISKDEST_GET_PACKET_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleBytesProgressMonitorRequest");

    DISKDEST_FILTER *p_diskdest = (DISKDEST_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;
#ifndef DISABLE_MONITOR
	ITEM_VARIABLE    item_append_variable;
	XI64			 bytes_from_start;
#endif
    MS_ASSERT((operation == E_MONITOR_OPERATION_START) ||
	      (operation == E_MONITOR_OPERATION_STOP));

    switch (operation)
    {
	case E_MONITOR_OPERATION_START:
	    MS_ASSERT(p_monitor_start_request != XNULL);
	    MS_ASSERT(p_monitor_start_request->type ==
		      E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES);
	    ms_status = MONITOR::StartMonitor(
		p_diskdest->m_p_item,
		monitor_id,
		p_monitor_start_request,
		E_MONITOR_I_WILL_UPDATE_YOU,
		0);
#ifndef DISABLE_MONITOR
	    //to fix monitor start , file open and then monitor start seq 
	    memset (&item_append_variable, 0, sizeof(item_append_variable));
	    (p_diskdest->m_p_item)->GetVariable(E_ITEM_VAR_TYPE_IS_APPEND_FILE, &item_append_variable);
	    if(MS_XCON_TYPE_FILE_TRANSFER == ((p_diskdest->m_p_item)->GetXconType()) && (XTRUE ==(item_append_variable.u.is_append_file.result)))		
	    {
		XDEBUG_TRACE1_0("We have PDL xconn and file opened for append. Updating monitor with initial size"); 
		
		//This May be after item started to download. And we finished some writing also. So add the bytes written also.
		
		XI64Add(&(bytes_from_start),&(p_diskdest->m_bytes_written),	&(p_diskdest->m_opened_file_size64));
		
		XDEBUG_TRACE1_4("updating monitor status. written so far: [%ld,%lu], "
				"on disk: [%ld,%lu].",
				MSUTILS::XI64Hi(&p_diskdest->m_bytes_written),
				MSUTILS::XI64Low(&p_diskdest->m_bytes_written),
				MSUTILS::XI64Hi(&bytes_from_start),
				MSUTILS::XI64Low(&bytes_from_start));
		
		
		
		MONITOR::UpdateStatus(
		    p_diskdest->m_p_item,
		    XFALSE,    /* position updated in bytes, not packets */
		    &ms_zero64, /* invalid */
		    &bytes_from_start); /* position in bytes (from start) */		
		XDEBUG_TRACE1_0("FINISHED Updating monitor with initial size"); 
#endif
	    }
	    else 
	    {
		XDEBUG_TRACE1_0("NOT Updating monitor with initial size as we are not in PDL or we are not appending."); 
	    }
	    break;

	case E_MONITOR_OPERATION_STOP:
	    ms_status = MONITOR::StopMonitor(
		monitor_id);
	    break;

	case E_MONITOR_OPERATION_INVALID:
	case E_MONITOR_OPERATION_LAST:
	    XDEBUG_WARN1_0("invalid operation");
	    break;
    }
    XDEBUG_TRACE1_1("returning %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}
#endif /* DISABLE_MONITOR */


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *DISKDEST_FILTER::DiskDestFsmEventToString(_in_ FSM_EVENT disk_dest_fsm_event)
/*!<
  \Description: returns a string representation of a FSM_EVENT
  \Parameters:
  \- disk_dest_fsm_event : a FSM_EVENT
  \Returns: a string matching the disk_dest_fsm_event
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DiskDestFsmEventToString");

    switch(disk_dest_fsm_event)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
        case E_FSM_EVENT_READ_NEEDED:
            return "E_FSM_EVENT_READ_NEEDED";
        case E_FSM_EVENT_DISK_WRITE_COMPLETE:
            return "E_FSM_EVENT_DISK_WRITE_COMPLETE";
        case E_FSM_EVENT_SAVE_PMT_DATA:
            return "E_FSM_EVENT_SAVE_PMT_DATA";
	case E_FSM_EVENT_FILE_CLOSED:
	    return "E_FSM_EVENT_FILE_CLOSED";
	case E_FSM_EVENT_FILE_OPENED:
	    return "E_FSM_EVENT_FILE_OPENED";
	case E_FSM_EVENT_OPEN_FILE:
	    return "E_FSM_EVENT_OPEN_FILE";
	case E_FSM_EVENT_CLOSE_FILE:
	    return "E_FSM_EVENT_CLOSE_FILE";
	case E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB:
	    return "E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB";
        case E_FSM_EVENT_LAST:
            return "E_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *DISKDEST_FILTER::DiskDestFsmStateToString(_in_ DISKDEST_FSM_STATE disk_dest_fsm_state)
/*!<
  \Description: returns a string representation of a DISKDEST_FSM_STATE
  \Parameters:
  \- disk_dest_fsm_state : a DISKDEST_FSM_STATE
  \Returns: a string matching the disk_dest_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DiskDestFsmStateToString");

    switch(disk_dest_fsm_state)
    {
	case E_DISKDEST_FSM_STATE_INVALID:
	    return "E_DISKDEST_FSM_STATE_INVALID";
        case E_DISKDEST_FSM_STATE_NOT_RUNNING:
            return "E_DISKDEST_FSM_STATE_NOT_RUNNING";
	case E_DISKDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:
            return "E_DISKDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED";
        case E_DISKDEST_FSM_STATE_WAITING_READ_NEEDED:
            return "E_DISKDEST_FSM_STATE_WAITING_READ_NEEDED";
	case E_DISKDEST_FSM_STATE_WAITING_FILE_READY:
	    return "E_DISKDEST_FSM_STATE_WAITING_FILE_READY";
	case E_DISKDEST_FSM_STATE_WAITING_FILE_READY_2SET_INFO_JOB:
	    return "E_DISKDEST_FSM_STATE_WAITING_FILE_READY_2SET_INFO_JOB";
        case E_DISKDEST_FSM_STATE_WAITING_DISK_WRITE_COMPLETE:
            return "E_DISKDEST_FSM_STATE_WAITING_DISK_WRITE_COMPLETE";
        case E_DISKDEST_FSM_STATE_LAST:
            return "E_DISKDEST_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISKDEST_FSM_STATE to print");
    return "Illegal DISKDEST_FSM_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
