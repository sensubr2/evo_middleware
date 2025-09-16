/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "item.hpp"
#include "ms_common.hpp"
#include "item_mgr.hpp"
#include "destination.hpp"
#include "event_mgr.hpp"
#include "memory_mgr.hpp"  /* for memory allocation  */
#include "ms_utils.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "srcpush.hpp"
#include "buffer_pump.hpp"
#include "hfifo.hpp"
#ifdef ENABLE_STREAM_TO_NETWORK
#include "cmd_manager.hpp"
#endif
extern "C" {
/* system include files */
#include <string.h> /* for memset*/
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "meta_def.h"

#ifdef ENABLE_PVR
#include "meta_rpl.h"
#endif
#include "graphs.h"
#include "xporting.h"
#include "config_mgr.h"
#include "xtvfsapi.h"    /* for XTVFS system calls */
#include "ms_port_vfs.h"
} // extern "C"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_BUFFERPUMP_FILE_ID, "BUFFERPUMP_FILTER");

#define PRINT_INJECT_BY_TIME_INFO 0
#define MINIMAL_TIME_DIFF_BETWEEN_UNDERFLOWS_IN_MSEC 100

/*****************************************************************************\
  \Static Variables
\*****************************************************************************/

XULONG   BUFFERPUMP_FILTER::UserSpaceBufferAlignment;
XULONG   BUFFERPUMP_FILTER::CalculatedMaxBufferSizeServer = 0u;
XULONG   BUFFERPUMP_FILTER::CalculatedMaxBufferSizeFileXfer = 0u;
XLONG    BUFFERPUMP_FILTER::BufferingMinBufferLevelPercentage;
XLONG    BUFFERPUMP_FILTER::BufferingSVPMinBufferLevelPercentage;
XULONG   BUFFERPUMP_FILTER::MinBufferedBytesForStartPumping;
XLONG    BUFFERPUMP_FILTER::MaxServerPlaybacks;
XLONG    BUFFERPUMP_FILTER::MaxUserContentPlaybacks;
XULONG   BUFFERPUMP_FILTER::UserSpaceBufferSize130;
XULONG   BUFFERPUMP_FILTER::UserSpaceBufferSize188;
XULONG   BUFFERPUMP_FILTER::UserSpaceBufferSizeUserContentVideo;
XULONG   BUFFERPUMP_FILTER::UserSpaceBufferSizeUserContentAudio;
XLONG    BUFFERPUMP_FILTER::MaxFileTransfers;
XULONG   BUFFERPUMP_FILTER::UserSpaceBufferSizeFileXfer;
XLONG    BUFFERPUMP_FILTER::MaxDiskCopies;
XULONG   BUFFERPUMP_FILTER::NumIFramesToBuffer;
XLONG    BUFFERPUMP_FILTER::MaxPacketsToPushInPlaybackBySize;
XLONG    BUFFERPUMP_FILTER::MaxPacketsToPushInPlaybackByTime ;
XBOOL    BUFFERPUMP_FILTER::IsPlaybackPushBySize ;
XLONG    BUFFERPUMP_FILTER::MaxPacketsToPushInAudioOnlyPlayback;
XLONG    BUFFERPUMP_FILTER::MaxBytesToPushInFileXfer;
XLONG    BUFFERPUMP_FILTER::ReadRetrialAfterEOFSeen;
XLONG    BUFFERPUMP_FILTER::MaxPlaybacksToNetwork;
XULONG   BUFFERPUMP_FILTER::CalculatedBufferSizeNetPlay = 0u;
XULONG   BUFFERPUMP_FILTER::MaxReadSizePercentage = 0u;
XULONG   BUFFERPUMP_FILTER::StreamingInactivityTimeout = 0u;
XULONG   BUFFERPUMP_FILTER::MaxReadSizeAudioOnlyPercentage = 0u;
XULONG   BUFFERPUMP_FILTER::UserSpaceBufferSizeUserContentSubtitles;
XULONG   BUFFERPUMP_FILTER::UnderflowRecoveredThresholdPercentage = 0u;
XULONG   BUFFERPUMP_FILTER::AudioOnlyRecoveryUnderflowThreashold = 0u;
XULONG   BUFFERPUMP_FILTER::UnderflowRecoveredThresholdUserContent = 0u;
XBOOL    BUFFERPUMP_FILTER::HasSecondaryScramblingQuantumConstraints = XFALSE;
XULONG   BUFFERPUMP_FILTER::TimeToIgnoreUnderflow;
XLONG    BUFFERPUMP_FILTER::MaxTransfersToNet;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS BUFFERPUMP_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BUFFERPUMP_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN BUFFERPUMP_Init");

    /* load configuration from MS.CFG */
    ms_status =  LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* init the userspace buffers */
    ms_status = InitUserSpaceBuffers();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER,
                  E_MS_FILTER_TYPE_BUFFERPUMP,
                   HandleJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK,
                  E_MS_FILTER_TYPE_BUFFERPUMP,
                   HandleJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE,
                  E_MS_FILTER_TYPE_BUFFERPUMP,
                   HandleJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_ALLOCATE_BUF_FOR_PLAYBACK_TO_NETWORK,
                  E_MS_FILTER_TYPE_BUFFERPUMP,
                   HandleJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_START_TRACKING_UNDERFLOWS,
                  E_MS_FILTER_TYPE_BUFFERPUMP,
                   HandleJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_PREPARE_BP_TO_HORIZONTAL_SPEED_TRANSITION,
                  E_MS_FILTER_TYPE_BUFFERPUMP,
                   HandleJob);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS BUFFERPUMP_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BUFFERPUMP_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;

    /* load BufferingMinBufferLevelPercentage */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "BufferingMinBufferLevelPercentage",
    &BufferingMinBufferLevelPercentage);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* percentage must be between 0 and 100 and not likely
       to be 0 or 100 */
    MS_ASSERT((BufferingMinBufferLevelPercentage > 0) &&
          (BufferingMinBufferLevelPercentage < 100));

    /* load BufferingSVPMinBufferLevelPercentage */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "BufferingSVPMinBufferLevelPercentage",
    &BufferingSVPMinBufferLevelPercentage);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* percentage must be between 0 and 100 and not likely
       to be 0 or 100 */
    MS_ASSERT((BufferingSVPMinBufferLevelPercentage > 0) &&
              (BufferingSVPMinBufferLevelPercentage < 100));

    /* load MinBufferedBytesForStartPumping */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "MinBufferedBytesForStartPumping",
    &MinBufferedBytesForStartPumping);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load MaxServerPlaybacks */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxServerPlaybacks",
    &MaxServerPlaybacks);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxServerPlaybacks >= 0);

    /* load MaxServerPlaybacks */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
        "MaxUserContentPlaybacks",
        &MaxUserContentPlaybacks);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxUserContentPlaybacks >= 0);

    /* load MaxDiskCopies */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxDiskCopies",
    &MaxDiskCopies);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxDiskCopies >= 0);

    /* load MaxFileTransfers */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxFileTransfers",
    &MaxFileTransfers);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxFileTransfers >= 0);

    /* load UserSpaceBufferSizeFileXfer */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "UserSpaceBufferSizeFileXfer",
    &UserSpaceBufferSizeFileXfer);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load UserSpaceBufferSize130 */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "UserSpaceBufferSize130",
    &UserSpaceBufferSize130);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load UserSpaceBufferSize188 */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "UserSpaceBufferSize188",
    &UserSpaceBufferSize188);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
        "UserSpaceBufferSizeUserContentVideo",
        &UserSpaceBufferSizeUserContentVideo);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
        "UserSpaceBufferSizeUserContentAudio",
        &UserSpaceBufferSizeUserContentAudio);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
        "UserSpaceBufferSizeUserContentSubtitles",
        &UserSpaceBufferSizeUserContentSubtitles);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load NumIFramesToBuffer */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "NumIFramesToBuffer",
    &NumIFramesToBuffer);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load MaxPacketsToPushInPlayback */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxPacketsToPushInPlaybackBySize",
    &MaxPacketsToPushInPlaybackBySize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxPacketsToPushInPlaybackByTime",
    &MaxPacketsToPushInPlaybackByTime);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* A parameter to indicate whether we will retrieve chunk by time or by packet.*/
    ms_status = CONFIG_MGR_GetValueBool("IsPlaybackPushBySize",
                    &IsPlaybackPushBySize);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* load MaxPacketsToPushInAudioOnlyPlayback */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxPacketsToPushInAudioOnlyPlayback",
    &MaxPacketsToPushInAudioOnlyPlayback);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load MaxBytesToPushInFileXfer */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxBytesToPushInFileXfer",
    &MaxBytesToPushInFileXfer);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load ReadRetrialAfterEOFSeen */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "ReadRetrialAfterEOFSeen",
    &ReadRetrialAfterEOFSeen);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load MaxPlaybacksToNetwork */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxPlaybacksToNetwork",
    &MaxPlaybacksToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /*load  MaxReadSizePercentage */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "MaxReadSizePercentage",
    &MaxReadSizePercentage);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxReadSizePercentage >= 0 && MaxReadSizePercentage <= 100);

    /*load  StreamingInactivityTimeout */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "StreamingInactivityTimeout",
    &StreamingInactivityTimeout);

    /*load  MaxReadSizeAudioOnlyPercentage */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "MaxReadSizeAudioOnlyPercentage",
    &MaxReadSizeAudioOnlyPercentage);

    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT((MaxReadSizeAudioOnlyPercentage >= 0) && (MaxReadSizeAudioOnlyPercentage <= 100));

    /*load UserContentUnderflowRecoveredThresholdPercentage  */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "UnderflowRecoveredThresholdUserContent",
    &UnderflowRecoveredThresholdUserContent);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(UnderflowRecoveredThresholdUserContent >= 0 && UnderflowRecoveredThresholdUserContent <= 100);

    /*load UnderflowRecoveredThresholdPercentage  */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "UnderflowRecoveredThresholdPercentage",
    &UnderflowRecoveredThresholdPercentage);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(UnderflowRecoveredThresholdPercentage >= 0 && UnderflowRecoveredThresholdPercentage <= 100);

    /*load AudioOnlyRecoveryUnderflowThreashold  */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
    "AudioOnlyRecoveryUnderflowThreashold",
    &AudioOnlyRecoveryUnderflowThreashold);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(AudioOnlyRecoveryUnderflowThreashold >= 0 && AudioOnlyRecoveryUnderflowThreashold <= 100);

    /*load  MaxReadSizePercentage */
    ms_status = CONFIG_MGR_GetValueBool(
    "HasSecondaryScramblingQuantumConstraints",
    &HasSecondaryScramblingQuantumConstraints);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* time to indicate the time diff between the resume after halt to the current time, which isn't an underflow condition */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
        "TimeToIgnoreUnderflow",
        &TimeToIgnoreUnderflow);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(TimeToIgnoreUnderflow >= 0);

    /* load MaxTransfersToNet */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
    "MaxTransfersToNet",
    &MaxTransfersToNet);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxTransfersToNet >= 0);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BUFFERPUMP_FILTER::InitUserSpaceBuffers(void)
/*!<
  \Description: Init the user space buffers needed for all buffer pumps
  in Media Streamer
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InitUserSpaceBuffers");

    MS_STATUS      ms_status = MS_STATUS_OK;
    MS_PORT_VFS_STATUS  vfs_stat;
    XULONG          disk_sector_size;   /* used only as parameter to function */

    XDEBUG_TRACE3_0("IN InitUserSpaceBuffers");

    /* check if user-space buffers are needed */
    if ((MaxServerPlaybacks > 0) ||
    (MaxDiskCopies > 0) ||
    (MaxFileTransfers > 0) ||
    (MaxPlaybacksToNetwork > 0) ||
    (MaxUserContentPlaybacks > 0) ||
    (MaxTransfersToNet > 0))
    {
        /* get XTVFS alignment */
        vfs_stat = MS_PORT_VFS_GetDiskProperties(
            &UserSpaceBufferAlignment,
            &disk_sector_size);

        MS_XERR_AB(vfs_stat == E_MS_PORT_VFS_STATUS_SUCCESS);
        /* declare needed memory for network server */
        if (MaxServerPlaybacks > 0)
        {
            CalculatedMaxBufferSizeServer = MAX(UserSpaceBufferSize188, UserSpaceBufferSize130);

            /* adding alignment size to buffer size
              Shali : move CalculatedMaxBufferSizeServer into UXLONG*/
            CalculatedMaxBufferSizeServer +=  UserSpaceBufferAlignment;

            ms_status = MEMORY_MGR::DeclareNeededMemory(
            CalculatedMaxBufferSizeServer,
            (int)MaxServerPlaybacks);
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
        /* declare needed memory for progressive download (http to disk) */
        if ((MaxDiskCopies > 0) || (MaxFileTransfers > 0) || (MaxTransfersToNet > 0))
        {
            CalculatedMaxBufferSizeFileXfer = (UserSpaceBufferSizeFileXfer +
                               UserSpaceBufferAlignment);

            ms_status = MEMORY_MGR::DeclareNeededMemory(
            CalculatedMaxBufferSizeFileXfer,
            (int)(MaxDiskCopies + MaxFileTransfers + MaxTransfersToNet));

            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
        /* declare needed memory for playback to network */
        if (MaxPlaybacksToNetwork > 0)
        {
            CalculatedBufferSizeNetPlay = (UserSpaceBufferSizeFileXfer +
                             UserSpaceBufferAlignment);
            ms_status = MEMORY_MGR::DeclareNeededMemory(
                CalculatedBufferSizeNetPlay,
                (int)MaxPlaybacksToNetwork);

            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }

        if (MaxUserContentPlaybacks > 0)
        {
            ms_status = MEMORY_MGR::DeclareNeededMemory(
                    UserSpaceBufferSizeUserContentVideo,
                    (int)(MaxUserContentPlaybacks));

            MS_XERR_AB(ms_status == MS_STATUS_OK);

            ms_status = MEMORY_MGR::DeclareNeededMemory(
                    UserSpaceBufferSizeUserContentAudio,
                    (int)(MaxUserContentPlaybacks));

            MS_XERR_AB(ms_status == MS_STATUS_OK);

            ms_status = MEMORY_MGR::DeclareNeededMemory(
                    UserSpaceBufferSizeUserContentSubtitles,
                    (int)(MaxUserContentPlaybacks));

            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
BUFFERPUMP_FILTER::BUFFERPUMP_FILTER(ITEM *p_item):
    SHARED_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_Construct");

    XDEBUG_TRACE3_1("IN this=0x%x", this);
    m_xcon_type = p_item->GetXconType();

    /* init filter members */
    m_type = E_MS_FILTER_TYPE_BUFFERPUMP;
    m_is_uc_resume_pumping_after_streamid_update = XFALSE;
    m_is_period_data_left = XFALSE;

    /* set other members to null */
    m_p_attached_dest_push = (MS_DEST_PUSH*)XNULL;
    m_p_attached_src_pull = (MS_SRC_PULL*)XNULL;
    m_p_attached_src_push = (MS_SRC_PUSH*)XNULL;
    m_p_allocated_memory = (char*)XNULL;
    m_buffer_size_to_allocate = 0u;
    m_buffer_size_to_use = 0;
    m_buffer_size = 0;
    m_is_cop_triggered = XFALSE;

    /* set initial status of fsms */
    m_pump_state = E_BP_PUMP_ST_HALTED;
    m_buffering_state = E_BP_BUFFERING_ST_HALTED;

    memset(&m_current_read_needed_from_source, 0, sizeof(DEST_PUSH_READ_NEEDED_INFO));

    /* reset other values */
    m_bytes_waiting_data_was_read = 0u;
    m_packet_pushed_to_client64 = ms_minus_one64;
    m_time_pushed_to_client64 = ms_minus_one64;
    m_push_threshold_in_bytes = 0u;
    m_smooth_push_threshold_in_bytes = 0u;
    m_push_by_size = XFALSE;
    m_is_playback_connection = XFALSE;
    m_is_non_ts_playback = XFALSE;
    m_speed = 0;
    m_is_i_frame_mode = XFALSE;
    m_is_reverse_blocks = XFALSE;
    m_is_end_of_file = XFALSE;
    m_raised_edge_of_file = XFALSE;

    m_source_quantum_size = 0u;
    m_push_required_alignment = 0u;
    m_push_quantum_size = 0u;
    m_push_max_recommended_bytes = 0u;

    m_is_read_retrial_needed = XFALSE; /* is needed only in playback */

    /*
      When the filter is not handling an operation (for example stop pumping)
      the pointer to the client callback is NULL
    */
    m_current_operation_callback = NULL;

    m_p_current_operation_user_data = NULL;

    /* resume pumping flags */
    m_pumping_in_progress = XFALSE;
    m_pump_again = XFALSE;
    /*initializemembers that are related to read size in horizontal  */
    m_max_read_recommended_bytes = 0;

    /* handle underflows */
    m_is_tracking_underflow = XFALSE;
    /* flag for initial buffering event */
    m_initial_buffering_complete = XFALSE;

    m_underflow_threshold_percentage = UnderflowRecoveredThresholdPercentage;
    /*last underflow recovred event time. used in mediashare */
    m_last_underflow_recovered_event = 0u;

    m_should_raise_underflow_recovered = false;

    if(XTRUE == IS_SECURE(p_item))
    {
        m_buffer = new SECURE_BUFFER_MGR;
    }
    else
    {
        m_buffer = new BUFFER_MGR;
    }

   /* init streaming monitor */
    memset(&m_streaming_monitor, 0, sizeof(BP_STREAMING_MONITOR));
    m_streaming_monitor.timer.Construct(StreamingMonitorTimerTickCallback, this);
    m_resume_after_halt_timestamp = 0;
    m_p_item = p_item;
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::ControlBuffering(
    _in_ XBOOL                           is_buffering_enabled,
    _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK  callback,
    _in_ void                                    *p_user_data)
{
    BUFFERPUMP_API_PARAMS bp_API_param;
    SHARED_FILTER_API_OPERATION   operation;
    if(is_buffering_enabled == XTRUE)
    {
        operation = E_API_OPERATION_DO;
    }
    else
    {
        operation = E_API_OPERATION_UNDO;
    }

    bp_API_param.u.control_buffering.is_buffering_enabled = is_buffering_enabled;
    bp_API_param.u.control_buffering.callback = callback;
    bp_API_param.u.control_buffering.p_user_data = p_user_data;
    HandleAPICall(E_BP_API_ID_CONTROL_BUFFERING,
          operation,
          &bp_API_param);
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::DoControlBuffering(
    _in_ XBOOL                           is_buffering_enabled,
    _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK  callback,
    _in_ void                                    *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_DoControlBuffering");

    BUFFERPUMP_BUFFERING_EVENT buffer_event;

    if (m_current_operation_callback != NULL)
    {
        XDEBUG_ASSERT_ZERO("Buffer pump is already handling an operation Only one at a time allowed");
        if(callback!=NULL)
        {
            callback(p_user_data, MS_STATUS_ERROR);
        }
    }
    else
    {
        /* remember the callback to call when we are done */
        m_current_operation_callback = callback;

        m_p_current_operation_user_data = p_user_data;

        /* select the buffer event */
        if (is_buffering_enabled)
        {
            buffer_event.type = E_BP_BUFFERING_EV_RESUME_STREAMING;
        }
        else
        {
            buffer_event.type = E_BP_BUFFERING_EV_HALT;
        }

        /* fire the event to the state machine */
        BufferingFsm(&buffer_event);
    }
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::ControlPumping(
    _in_ XBOOL                           is_pumping_enabled,
    _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK  callback,
    _in_ void *p_user_data)
{
    BUFFERPUMP_API_PARAMS bp_API_param;
    SHARED_FILTER_API_OPERATION   operation;
    if(is_pumping_enabled == XTRUE)
    {
        operation = E_API_OPERATION_DO;
    }
    else
    {
        operation = E_API_OPERATION_UNDO;
    }

    bp_API_param.u.control_pumping.is_pumping_enabled = is_pumping_enabled;
    bp_API_param.u.control_pumping.callback = callback;
    bp_API_param.u.control_pumping.p_user_data = p_user_data;
    HandleAPICall(E_BP_API_ID_CONTROL_PUMPING,
          operation,
          &bp_API_param);
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::DoControlPumping(
    _in_ XBOOL                           is_pumping_enabled,
    _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK  callback,
    _in_ void *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_DoControlPumping");

    BUFFERPUMP_PUMPING_FSM_EVENT pump_event;

    if (m_current_operation_callback != NULL)
    {
        XDEBUG_ASSERT_ZERO("Buffer pump is already handling an operation Only one at a time allowed");
        if(callback!=NULL)
        {
            callback(p_user_data, MS_STATUS_ERROR);
        }
    }
    else
    {
        /* remember the callback to call when we are done */
        m_current_operation_callback = callback;

        m_p_current_operation_user_data = p_user_data;

        /* select the pump event */
        if (is_pumping_enabled)
        {
            pump_event.type = E_BP_PUMP_EV_RESUME_STREAMING;
        }
        else
        {
            pump_event.type = E_BP_PUMP_EV_HALT;
        }

        /* fire the event to the state machine */
        PumpingFsm(&pump_event);
    }
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::EmptyBuffers(_in_ XBOOL                     should_flush_chunk_input,
                      _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK   callback,
                      _in_ void                         *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_EmptyBuffers");

    if(m_current_operation_callback != NULL)
    {
        XDEBUG_ASSERT_ZERO("Buffer pump is already handling an operation Only one at a time allowed");
        callback(p_user_data, MS_STATUS_ERROR);
    }

    if(!IsPumpingFSMHalted())
    {
        XDEBUG_ASSERT_ZERO("Buffer pump must be halted in order to empty buffers");
        callback(p_user_data, MS_STATUS_ERROR);
    }
    else
    {
        if(should_flush_chunk_input)
        {
            if(!IsBufferingFSMHalted())
            {
                XDEBUG_ASSERT_ZERO("Buffer pump must be halted in order to empty buffers");
                callback(p_user_data, MS_STATUS_ERROR);
                return;
            }

            m_p_current_operation_user_data = p_user_data;

            /* empty this filter's buffers */
            if(XTRUE == IS_SECURE(m_p_item))
            {
                m_buffer->Empty(m_bytes_waiting_data_was_read);
            }
            else
            {
                m_buffer->Empty();
            }
            m_header_fifo.Empty();
        }

        /* remember the callback to call when we are done */
        m_current_operation_callback = callback;

        /* forward request to next filter */
        m_p_attached_dest_push->EmptyBuffers(this);
    }

    if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentVideo)
    {
        ms_video_buffer.currentUsage = m_buffer->GetSize();
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentAudio)
    {
        ms_audio_buffer.currentUsage = m_buffer->GetSize();
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentSubtitles)
    {
        ms_subtitle_buffer.currentUsage = m_buffer->GetSize();
    }
}

void BUFFERPUMP_FILTER::EmptyInternalBuffers()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_EmptyInternalBuffers");

    MS_XERR_AB(m_pump_state == E_BP_PUMP_ST_HALTED);
    MS_XERR_AB(m_buffering_state == E_BP_BUFFERING_ST_HALTED);

    if(XTRUE == IS_SECURE(m_p_item))
    {
        m_buffer->Empty(m_bytes_waiting_data_was_read);
    }
    else
    {
        m_buffer->Empty();
    }
    m_header_fifo.Empty();
    m_bytes_waiting_data_was_read = 0;

XDEBUG_EXIT_POINT:
    return;
}

void BUFFERPUMP_FILTER::PrepareVideoBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_PrepareVideoBuffer");
    MS_STATUS ms_status;
    XDEBUG_TRACE3_0("Enter");

    if(XFALSE == IS_SECURE(m_p_item))
    {
        /* allocate Memory only for non-secure streaming.
          In secure buffer streaming mode, Queue and virtual buffer is used. */
        m_p_allocated_memory = (char*) MEMORY_MGR::malloc (UserSpaceBufferSizeUserContentVideo);

        MS_ASSERT(m_p_allocated_memory != XNULL);
    }

    m_source_quantum_size = 1;

    m_is_playback_connection = XFALSE;
    m_push_max_recommended_bytes = UserSpaceBufferSizeUserContentVideo / 2; /* DUAL BUFFERING */
    m_is_read_retrial_needed = XFALSE;
    m_is_non_ts_playback = XTRUE;
    m_push_by_size = XTRUE;
    m_is_tracking_underflow = XTRUE;
    m_max_read_recommended_bytes = UserSpaceBufferSizeUserContentVideo;

    m_buffer_size = UserSpaceBufferSizeUserContentVideo;
    ms_video_buffer.bufferSize = UserSpaceBufferSizeUserContentVideo;

    /* Construct Buffer */
    if(XTRUE == IS_SECURE(m_p_item))
    {
        m_buffer->SetBuffer(NULL,
                    m_buffer_size);
    }
    else
    {
        m_buffer->SetBuffer(m_p_allocated_memory,
                    m_buffer_size);
    }

    /* Initialize HFIFO */
    m_header_fifo.Empty();
    ms_status = m_header_fifo.InitPacketSize(1);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* Calculate dest alignment and quantum size */
    CalculateDestAlignment();

    /* TBD: error handling */
    /*set the undeflow recovery threshold percentage  */
    m_underflow_threshold_percentage = UnderflowRecoveredThresholdUserContent;
}

void BUFFERPUMP_FILTER::FreeVideoBuffer()
{
    if(XFALSE == IS_SECURE(m_p_item))
    {
        MEMORY_MGR::free(m_p_allocated_memory);
    }
}

void BUFFERPUMP_FILTER::SetRefreshStreamFlag()
{
    m_refresh_stream_in_progress = XTRUE;
}

void BUFFERPUMP_FILTER::ReSetRefreshStreamFlag()
{
    m_refresh_stream_in_progress = XFALSE;
}

void BUFFERPUMP_FILTER::PrepareAudioBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_PrepareAudioBuffer");
    MS_STATUS ms_status;
    XDEBUG_TRACE3_0("IN");

    if(XFALSE == IS_SECURE(m_p_item))
    {
        /* allocate Memory only for non-secure streaming.
        In secure buffer streaming mode, Queue and virtual buffer is used. */
        m_p_allocated_memory = (char*) MEMORY_MGR::malloc (UserSpaceBufferSizeUserContentAudio);
        MS_ASSERT(m_p_allocated_memory != XNULL);
    }

    m_source_quantum_size = 1;
    m_is_playback_connection = XFALSE;
    m_push_max_recommended_bytes = UserSpaceBufferSizeUserContentAudio / 2; /* DUAL BUFFERING */
    m_is_read_retrial_needed = XFALSE;
    m_is_non_ts_playback = XTRUE;
    m_push_by_size = XTRUE;
    m_max_read_recommended_bytes = UserSpaceBufferSizeUserContentAudio;

    m_buffer_size = UserSpaceBufferSizeUserContentAudio;
    ms_audio_buffer.bufferSize = UserSpaceBufferSizeUserContentAudio;
    /* Construct Buffer */
    if(XTRUE == IS_SECURE(m_p_item))
    {
        m_buffer->SetBuffer(NULL,
                    m_buffer_size);
    }
    else
    {
        m_buffer->SetBuffer(m_p_allocated_memory,
                    m_buffer_size);
    }

    /* Initialize HFIFO */
    m_header_fifo.Empty();
    ms_status = m_header_fifo.InitPacketSize(1);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* Calculate dest alignment and quantum size */
    CalculateDestAlignment();

    /*set the undeflow recovery threshold percentage  */
    m_underflow_threshold_percentage = UnderflowRecoveredThresholdUserContent;
}

void BUFFERPUMP_FILTER::FreeAudioBuffer()
{
    if(XFALSE == IS_SECURE(m_p_item))
    {
        MEMORY_MGR::free(m_p_allocated_memory);
    }
}

void BUFFERPUMP_FILTER::PrepareSubtitlesBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_PrepareSubtitlesBuffer");
    MS_STATUS ms_status;
    XDEBUG_TRACE1_0("IN");

    if(XFALSE == IS_SECURE(m_p_item))
    {
        /* allocate Memory only for non-secure streaming.
        In secure buffer streaming mode, Queue and virtual buffer is used. */
        m_p_allocated_memory =
        (char*) MEMORY_MGR::malloc (UserSpaceBufferSizeUserContentSubtitles);
        MS_ASSERT(m_p_allocated_memory != XNULL);
    }

    m_source_quantum_size = 1;
    m_is_playback_connection = XFALSE;
    m_push_max_recommended_bytes = UserSpaceBufferSizeUserContentSubtitles / 2; /* DUAL BUFFERING */
    m_is_read_retrial_needed = XFALSE;
    m_is_non_ts_playback = XTRUE;
    m_push_by_size = XTRUE;
    m_max_read_recommended_bytes = UserSpaceBufferSizeUserContentSubtitles;

    m_buffer_size = UserSpaceBufferSizeUserContentSubtitles;
    ms_subtitle_buffer.bufferSize = UserSpaceBufferSizeUserContentSubtitles;
    /* Construct Buffer */
    if(XTRUE == IS_SECURE(m_p_item))
    {
        m_buffer->SetBuffer(NULL,
                    m_buffer_size);
    }
    else
    {
        m_buffer->SetBuffer(m_p_allocated_memory,
                    m_buffer_size);
    }

    /* Initialize HFIFO */
    m_header_fifo.Empty();
    ms_status = m_header_fifo.InitPacketSize(1);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* Calculate dest alignment and quantum size */
    CalculateDestAlignment();

    /*set the undeflow recovery threshold percentage  */
    m_underflow_threshold_percentage = UnderflowRecoveredThresholdUserContent;
}

void BUFFERPUMP_FILTER::FreeSubtitlesBuffer()
{
    if(XFALSE == IS_SECURE(m_p_item))
    {
        MEMORY_MGR::free(m_p_allocated_memory);
    }
}

/*===========================================================================*/
BUFFERPUMP_FILTER::~BUFFERPUMP_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFERPUMP_Destruct");

    delete m_buffer;

    XDEBUG_TRACE3_0("");
    return;
}

/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*===========================================================================*/
void BUFFERPUMP_FILTER::AttachFilter(_in_ ITEM    *p_item,
              _in_ ATTACH_FILTER_TYPE  type,
              _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_SRC_PULL *p_other_src_pull;
    MS_DEST_PUSH *p_other_dest_push;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
            E_ATTACH_DEST_PULL,
            (MS_DEST_PULL*)this);
            break;
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
            E_ATTACH_SOURCE_PUSH,
            (MS_SRC_PUSH*)this);
            break;
        case E_ATTACH_SOURCE_PULL:
            p_other_src_pull = (MS_SRC_PULL*)p_other;
            p_other_src_pull->AttachDest(p_item,
            this);
            break;
        case E_ATTACH_DEST_PUSH:
            p_other_dest_push = (MS_DEST_PUSH*)p_other;
            p_other_dest_push->AttachSource(p_item,
            this);
            break;
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid attach type");
            break;
    }
    return;
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::DetachFilter(_in_ ITEM    *p_item,
              _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
            break;
        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid detach type");
            break;
    }
    return;
}

/*===========================================================================*/
MS_FILTER *BUFFERPUMP_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return m_p_attached_src_pull->SrcPullCast2Filter();
}

/*===========================================================================*/
MS_FILTER *BUFFERPUMP_FILTER::GetDest(ITEM  *p_item)
{
    return m_p_attached_dest_push->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type > E_CMD_TYPE_INVALID) &&
          (p_cmd->type < E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
        case E_CMD_TYPE_SOURCE:
            Command(NULL, &p_cmd->data.src_cmd);
            break;
        case E_CMD_TYPE_DEST:
            Command(NULL, &p_cmd->data.dest_cmd);
            break;
        case E_CMD_TYPE_INVALID:
        case E_CMD_TYPE_LAST:
            MS_ASSERT_ZERO("unknown command type");
    }

    return;
}

/*****************************************************************************\
  \SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::AttachDest(_in_ ITEM     *p_item,
                   _in_ MS_DEST_PUSH *p_attached_dest)
{
    m_p_attached_dest_push = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest_push = (MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BUFFERPUMP_FILTER::SrcPushCast2Filter()
{
    return this;
}

MS_DEST_PULL *BUFFERPUMP_FILTER::FilterCast2DestPull()
{
    return this;
}

XBOOL BUFFERPUMP_FILTER::IsNewPeriodDetected()
{
    return m_is_uc_resume_pumping_after_streamid_update;
}

XBOOL BUFFERPUMP_FILTER::IsPumpingStateSetToChangeInPeriod()
{
    bool is_cop_state = ((m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ)||
                        (m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING)||
                        (m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED));
    return (XBOOL)is_cop_state;
}

void BUFFERPUMP_FILTER::ResetBufferPumpChangeInPeriodFlag()
{
    XDEBUG_DEFINE_FUNC_INFO("ResetBufferPumpChangeInPeriodFlag");
    m_is_cop_triggered = XFALSE;
    XDEBUG_TRACE1_0("[multiperiod_dbg:] clearing bufferpumpcop flags");
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::Command(_in_ MS_DEST_PUSH *p_caller,
                _in_ const SRC_CMD *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    BUFFERPUMP_PUMPING_FSM_EVENT pump_event;
    ITEM_EVENT item_event;

    MS_ASSERT((p_cmd->tag > E_SRC_CMD_UNDEF_TAG) &&
          (p_cmd->tag < E_SRC_CMD_LAST_TAG));

    switch(p_cmd->tag)
    {
        case E_SRC_CMD_RESUME_SUBTITLE:
    #ifdef MS_ENABLE_PLAY_FROM_NON_TS
            {
                if((m_p_item->m_p_sub_buffer_pump != NULL) && (m_p_item->m_p_sub_buffer_pump->m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED))
                {
                    if(m_p_item->m_p_sub_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED)
                    {
                        MS_MIL_DBG_0("[multiperiod_dbg:] Subtile Buffer pump resume buffering");
                        /*
                        Decoder writer has consumed last period subtitle and new period video PTS is available. So
                        Move buffering state to waiting read done and Resume buffering for Subtitle.
                        No need to reset "m_is_cop_triggered" if buffering state is MORE_THAN_ONE_PERIOD_HALTED
                        Which means one more period data has already received.
                        */
                        m_p_item->m_p_sub_buffer_pump->BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
                        m_p_item->m_p_sub_buffer_pump->RequestMaximumRead();
                    }
                    else{
                        m_p_item->m_p_sub_buffer_pump->m_is_cop_triggered = XFALSE;
                    }

                    MS_MIL_DBG_0("[multiperiod_dbg:] Resume_subtitle once new period video data start decoding");

                    pump_event.type = E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED;
                    m_p_item->m_p_sub_buffer_pump->PumpingFsm(&pump_event);
                }
                else
                {
                    XDEBUG_WARN1_1("[multiperiod_dbg:] No need to resume subtile because no subtile for the current PB or the session is other than NONTS playback or"
                                     "not expected pumpingstate = %s", m_p_item->m_p_sub_buffer_pump->BPPumpingFsmStateToString(m_p_item->m_p_sub_buffer_pump->m_pump_state));
                }
            }
    #else
            XDEBUG_WARN1_0("Invalid state. Nothing handled");
    #endif
        break;/* to resume the subtitle after period changed.*/
        case E_SRC_CMD_FRAME_PROCESSED_TAG:
            if (m_p_attached_src_pull)
            {
                m_p_attached_src_pull->Command(this, p_cmd);
            }
        break;/* usually frame decoded, optional, only in key frame mode */
        case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
            MS_MIL_DBG_0("[multiperiod_dbg:] Got E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG");
            XDEBUG_TRACE1_3("[multiperiod_dbg:] video Bufferingstate = %s , audio Buffering state = %s , subt Buffering state = %s",
                        m_p_item->m_p_vid_buffer_pump->BPBufferingFsmStateToString(m_p_item->m_p_vid_buffer_pump->m_buffering_state),
                        m_p_item->m_p_aud_buffer_pump->BPBufferingFsmStateToString(m_p_item->m_p_aud_buffer_pump->m_buffering_state),
                        m_p_item->m_p_sub_buffer_pump->BPBufferingFsmStateToString(m_p_item->m_p_sub_buffer_pump->m_buffering_state));
            XDEBUG_TRACE1_3("[multiperiod_dbg:] video pumpingstate = %s , audio pumpingstate = %s , subt pumpingstate = %s",
                        m_p_item->m_p_vid_buffer_pump->BPPumpingFsmStateToString(m_p_item->m_p_vid_buffer_pump->m_pump_state),
                        m_p_item->m_p_aud_buffer_pump->BPPumpingFsmStateToString(m_p_item->m_p_aud_buffer_pump->m_pump_state),
                        m_p_item->m_p_sub_buffer_pump->BPPumpingFsmStateToString(m_p_item->m_p_sub_buffer_pump->m_pump_state));

            /* Check if conditions to raise EOF are met */
            if (IsEOFCondition())
            {
                /*
                  notify pumping fsm that the file is now completely consumed.
                  This will ensure that the pump will not continue pumping.
                */
                pump_event.type = E_BP_PUMP_EV_FILE_CONSUMED;
                PumpingFsm(&pump_event);

                /* set the edge of file status in the Item */
                item_event.type = E_ITEM_EVENT_TYPE_SET_EOF_STATUS;
                item_event.u.eof_status.is_edge_of_file = XTRUE;
                item_event.u.eof_status.is_begin_of_file =  XBOOLIFY(!m_is_end_of_file);
                NotifyEvent(&item_event);

                /* now raise event to client */
                MS_MIL_DBG_1("Buffer pump raises edge of file notification is_end_of_file=%d", m_is_end_of_file);
                item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
                item_event.u.edge_reached.is_end_of_file = m_is_end_of_file;
                NotifyEvent(&item_event);
            }
    #ifdef MS_ENABLE_PLAY_FROM_NON_TS
            /*This is added to resume the pumping_fsm which was halted during period change.
            We faced a subtitle loss issue when period changes. To resolve that synchronous
            video, audio and subtitle delivery of new period handled here.*/
            else if((m_p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT) && (m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED))
            {
                MS_MIL_DBG_3("[multiperiod_dbg:] Video_cop = %u, Audio_cop = %u , Subtitle_cop = %u",
                                m_p_item->m_p_vid_buffer_pump->IsPumpingStateSetToChangeInPeriod(),
                                m_p_item->m_p_aud_buffer_pump->IsPumpingStateSetToChangeInPeriod(),
                                m_p_item->m_p_sub_buffer_pump->IsPumpingStateSetToChangeInPeriod());

                /*New period stream details order changed means external resume pumping needed.*/
                if((m_p_item->is_stream_updated == XTRUE) && (!m_p_item->m_p_vid_buffer_pump->m_is_uc_resume_pumping_after_streamid_update))
                {
                    m_p_item->m_p_vid_buffer_pump->m_is_uc_resume_pumping_after_streamid_update = XTRUE;
                    MS_MIL_DBG_0("[multiperiod_dbg:] Processing New period streams. Because stream details are updated");
                    m_p_item->ProcessNewPeriodStreamUpdate();
                }
                else if(m_p_item->m_p_vid_buffer_pump->m_is_uc_resume_pumping_after_streamid_update == XFALSE)
                {
                    if((m_p_item->m_p_aud_buffer_pump->m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED) &&
                       (m_p_item->m_p_vid_buffer_pump->m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED))
                    {
                        MS_MIL_DBG_3("[multiperiod_dbg:] video Bufferingstate = %s , audio Buffering state = %s , subt Buffering state = %s",
                        m_p_item->m_p_vid_buffer_pump->BPBufferingFsmStateToString(m_p_item->m_p_vid_buffer_pump->m_buffering_state),
                        m_p_item->m_p_aud_buffer_pump->BPBufferingFsmStateToString(m_p_item->m_p_aud_buffer_pump->m_buffering_state),
                        m_p_item->m_p_sub_buffer_pump->BPBufferingFsmStateToString(m_p_item->m_p_sub_buffer_pump->m_buffering_state));

                        /*
                        Decoder writer has consumed current period video and audio, So
                        Move buffering state to waiting read done and Resume buffering for Audio and Video.
                        No need to reset "m_is_cop_triggered" if buffering state is MORE_THAN_ONE_PERIOD_HALTED
                        Which means one more period data has already received.
                        */
                        if(m_p_item->m_p_vid_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED){
                            MS_MIL_DBG_0("[multiperiod_dbg:] Video Buffer pump resume buffering");
                            m_p_item->m_p_vid_buffer_pump->BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
                            m_p_item->m_p_vid_buffer_pump->RequestMaximumRead();
                        }else{
                            m_p_item->m_p_vid_buffer_pump->m_is_cop_triggered = XFALSE;
                        }

                        if(m_p_item->m_p_aud_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED){
                            MS_MIL_DBG_0("[multiperiod_dbg:] Audio Buffer pump resume buffering");
                            m_p_item->m_p_aud_buffer_pump->BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
                            m_p_item->m_p_aud_buffer_pump->RequestMaximumRead();
                        }else
                        {
                            m_p_item->m_p_aud_buffer_pump->m_is_cop_triggered = XFALSE;
                        }

                        MS_MIL_DBG_0("[multiperiod_dbg:] Resuming Video and Audio pumping. Because previous period ended.");
                        pump_event.type = E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED;
                        m_p_item->m_p_vid_buffer_pump->PumpingFsm(&pump_event);
                        m_p_item->m_p_aud_buffer_pump->PumpingFsm(&pump_event);
                    }
                    else
                    {   /*
                        * Video will stuck if following situation occurs
                        * 1.No frame to present reported from decoder AND
                        * 2 Audio or Video pumping state is not moved to COP_HALTED AND
                        * 3.and One of the stream buffering state is moved to filled state so MS will not read more data
                        * So need to read all streams again to resume the buffering.
                        */
                        if( m_p_item->m_p_aud_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_BUFFER_FILLED ||
                            m_p_item->m_p_vid_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_BUFFER_FILLED ||
                            m_p_item->m_p_sub_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_BUFFER_FILLED) {
                                MS_MIL_DBG_0("[multiperiod_dbg:] Buffering state is filled so read again to resume");
                                if(m_p_item->m_p_sub_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED)
                                {
                                    m_p_item->m_p_sub_buffer_pump->BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
                                }
                                if(m_p_item->m_p_aud_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED)
                                {
                                    m_p_item->m_p_aud_buffer_pump->BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
                                }
                                if(m_p_item->m_p_vid_buffer_pump->m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED)
                                {
                                    m_p_item->m_p_vid_buffer_pump->BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
                                }
                                m_p_item->m_p_aud_buffer_pump->RequestMaximumRead();
                                m_p_item->m_p_vid_buffer_pump->RequestMaximumRead();
                                m_p_item->m_p_sub_buffer_pump->RequestMaximumRead();
                        }
                        else
                        {
                            MS_MIL_DBG_2("[multiperiod_dbg:] No need to Resume Video and Audio. cop_status[video: %u audio: %u]"
                            ,m_p_item->m_p_vid_buffer_pump->IsPumpingStateSetToChangeInPeriod(), m_p_item->m_p_aud_buffer_pump->IsPumpingStateSetToChangeInPeriod());
                        }
                    }
                }
            }
    #endif
            else if ( IsUnderflowCondition())
            {
                /*
                  notify pumping fsm that the we are now in underflow
                  This will ensure that the pump will not continue pumping.
                */
                pump_event.type = E_BP_PUMP_EV_UNDERFLOW;
                PumpingFsm(&pump_event);
            }
            else
            {
                /* Notify Item on UNDERFLOW. This is needed for exception-handling on client-side:
                 If exception is occurred, it is cached in Item and not reported until UNDERFLOW event arrives.
                If no exception occurred - this event will be ignored by Item. */
                item_event.type = E_ITEM_EVENT_TYPE_DECODER_STARVATION;
                NotifyEvent(&item_event);
            }
        break;
        case E_SRC_CMD_FILE_READY:
        break;
        case E_SRC_CMD_SET_POSITION_TAG:
        case E_SRC_CMD_REMUX_RESET:
        case E_SRC_CMD_HIT_ME:
        case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
                /*
                 * Should never occur
                 */
                MS_ASSERT_ZERO("not expected");
        break;
        case E_SRC_CMD_FRAME_DECODED:
                pump_event.type = E_BP_PUMP_EV_FRAME_DECODED;
                PumpingFsm(&pump_event);
        break;
        case E_SRC_CMD_UNDEF_TAG:
        case E_SRC_CMD_LAST_TAG:
                /*
                 * Invalid command
                 */
                MS_ASSERT_ZERO("Invalid command");
        break;
        default:
                if (NULL != m_p_attached_src_pull)
                {
                    XDEBUG_TRACE1_1("passing command (%d) to src" , p_cmd->tag);
                    m_p_attached_src_pull->Command(this, p_cmd);
                }
        break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
                  _in_ SRC_PUSH_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    XULONG buffer_size;

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
          (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
        case E_SRC_PUSH_QUERY_TAG_BUFFER:
            /*
             * Return the buffer size.
             */
            /* TODO: Check who needs this query */
            /* MS_ASSERT_ZERO("Unsupported");*/
            buffer_size = m_buffer->GetCapacity();
            p_query->data.buffer_data.buffer_size = buffer_size;
        break;
        case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
            /* Buffer pump manages the buffer. Hence, it should decide
            what are the read requirments */
            p_query->data.read_requirements.quantum = m_push_quantum_size;
            p_query->data.read_requirements.alignment = m_push_required_alignment;
        break;
        case E_SRC_PUSH_QUERY_TAG_INVALID:
        case E_SRC_PUSH_QUERY_TAG_LAST:
        case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
            /*
             * Invalid query
             */
            MS_ASSERT_ZERO("Invalid query");
        break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
                                 _in_ XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushSetThreshold");
    /*
      Make sure threshold is only set once.
      Sets a threshold below which this filter will not push content.
      Setting this value will effect the time resolution at which packets
      are pushed.
    */
    if (m_push_threshold_in_bytes !=0u)
    {
        XDEBUG_TRACE1_0("Threshold already is set");
    }
    m_push_threshold_in_bytes = size;
    /*@todo remove SetThreshold */
    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH                       *p_caller,
    _in_ MS_STATUS                           ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info)
{
    BUFFERPUMP_PUMPING_FSM_EVENT pump_event;

    pump_event.type = E_BP_PUMP_EV_DATA_WAS_READ;
    pump_event.ms_status = ms_status;
    pump_event.data.p_data_was_read_info = p_info;
    PumpingFsm(&pump_event);
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::EmptyBuffersDone(_in_ MS_DEST_PUSH  *p_caller,
                     _in_ MS_STATUS      ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");
    /* No need of emptying buffers as part of I-frame stepping, Because its lead performance hit. */
    if (m_step_command_pending == XTRUE)
    {
        m_step_command_pending = XFALSE;

        if (m_pump_state == E_BP_PUMP_ST_HALTING)
        {
            PumpingFsmSetState(E_BP_PUMP_ST_HALTED);
            ActivateStreamingMonitor(false);
        }
        else if (m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING){
            PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
            ActivateStreamingMonitor(false);
        }

        if (IsPumpingFSMHalted())
        {
            NotifyOperationCompleted(ms_status);
        }
        else if (m_pump_state == E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
        {
            /* Set pump state to normal "data was read" */
            PumpingFsmSetState(E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ);
            /* try to resume pumping */
            ResumePumping();
        }
        else
        { /* Nothing to do */
            XDEBUG_WARN1_0("Nothing to do here");
        }
    }
    else
    {
        NotifyOperationCompleted(ms_status);
    }
}

/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/

/*===========================================================================*/
void BUFFERPUMP_FILTER::AttachSource(_in_ ITEM     *p_item,
                   _in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src_pull = p_attached_src;

    return;
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::DetachSource(_in_ ITEM    *p_item)
{
    m_p_attached_src_pull = (MS_SRC_PULL*)XNULL;

    return;
}

/*===========================================================================*/
MS_FILTER *BUFFERPUMP_FILTER::DestPullCast2Filter()
{
    return this;
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::Command(_in_ MS_SRC_PULL    *p_caller,
                 _in_ const DEST_CMD *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    BUFFERPUMP_BUFFERING_EVENT buffering_event;
    BUFFERPUMP_PUMPING_FSM_EVENT    pump_event;

    MS_ASSERT((p_cmd->tag > E_DEST_CMD_UNDEF_TAG) &&
          (p_cmd->tag < E_DEST_CMD_LAST_TAG));

    switch (p_cmd->tag)
    {
        case E_DEST_CMD_SET_SPEED_TAG:
            /*
              first pass the speed command ownwards
              better to do this before handling the speed command so that
              we will not get events related to the old speed before
              after we chagned our status
            */
            m_p_attached_dest_push->Command(this, p_cmd);

            /* in case of pause, inactivate monitor. in case of resume, activate monitor */
            UpdateStreamingMonitor(m_speed, p_cmd->data.set_speed_data.speed);
            /*
               store the current mode - needed to determine if
               there's enough data to push
            */
            m_is_i_frame_mode = p_cmd->data.set_speed_data.is_key_frame;
            m_is_reverse_blocks = p_cmd->data.set_speed_data.is_reverse_blocks;
            m_speed = p_cmd->data.set_speed_data.speed;

            XDEBUG_TRACE3_3("this = %p, Changing speed to %d, mode = %s",
                    this,
                    p_cmd->data.set_speed_data.speed,
                    (m_is_i_frame_mode?"I-frames":"smooth"));

            /* first try to pump new data */
            pump_event.type = E_BP_PUMP_EV_SPEED_CHANGED;
            PumpingFsm(&pump_event);

            /* also try to buffer more data */
            buffering_event.type = E_BP_BUFFERING_EV_SPEED_CHANGED;
            BufferingFsm(&buffering_event);
        break;
        case E_DEST_CMD_UPDATE_FILE_TAG:
            /*
                ASSERT ERROR - should not occur.
            */
            MS_ASSERT_ZERO("Not expected");
        break;
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
            /*
                Forward the command to the destination.
            */
            m_p_attached_dest_push->Command(this, p_cmd);
        break;
        case E_DEST_CMD_SEND_PMT_DATA:
        case E_DEST_CMD_STREAMING_MODE:
            /*
                Forward the command to the destination.
            */
            m_p_attached_dest_push->Command(this, p_cmd);
        break;
        case E_DEST_CMD_STEP_IFRAME:
            /* Send to the pumping FSM */
            pump_event.type = E_BP_PUMP_EV_STEP_IFRAME;
            PumpingFsm(&pump_event);
        break;
        case E_DEST_CMD_UNDEF_TAG:
        case E_DEST_CMD_LAST_TAG:
        case E_DEST_CMD_SEEK_WRITE_TAG:
        case E_DEST_CMD_UPDATE_BUFFER_INFO:
        case E_DEST_CMD_ERROR_NOTIFICATION:
        case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
            MS_ASSERT_ZERO("Invalid command");
        break;
    }
    return;
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::ReadDone (
    _in_ MS_SRC_PULL        *p_caller,
    _in_    MS_STATUS                ms_status,
    _in_    const DEST_PULL_READ_DONE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullReadDone");

    BUFFERPUMP_BUFFERING_EVENT buffering_event;

    if(ms_status == MS_STATUS_OK)
    {
        /* verify that the read is aligned to packet size */
        MS_ASSERT((p_info->header.packet_bytes_data % GetAtomicUnitSize()) == 0);
    }

    /* notify fsms - only the active fsm will respond */
    buffering_event.type =
    E_BP_BUFFERING_EV_READ_DONE;
    buffering_event.data.p_read_done_info = p_info;
    buffering_event.ms_status = ms_status;
    BufferingFsm(&buffering_event);
}

/*===========================================================================*/
void BUFFERPUMP_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
                 _in_out_   DEST_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
          (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
            /*
             * Forward the query.
             */
            m_p_attached_dest_push->QueryProp(this, p_query);
        break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            /*
             * Forward the query.
             */
            m_p_attached_dest_push->QueryProp(this, p_query);
        break;
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            /*
             * Forward the query.
             */
            m_p_attached_dest_push->QueryProp(this, p_query);
        break;
        case E_DEST_QUERY_TAG_FILE_SIZE:
        case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS:
        case E_DEST_QUERY_TAG_INVALID:
        case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid query");
        break;
    }
    return;
}

/*****************************************************************************\
  \private internal functions implementation
\*****************************************************************************/

/*===========================================================================*/
/* PUMP FSM */
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::PumpingFsm(
    const BUFFERPUMP_PUMPING_FSM_EVENT *p_event)
/*!<
  \Description: FSM of the pumping mechanism
  \Parameters:
  \- p_event : Pointer to the event that occured
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PumpingFsm");

    /* sanity check */
    MS_ASSERT((m_pump_state > E_BP_PUMP_ST_INVALID) &&
          (m_pump_state < E_BP_PUMP_ST_LAST));
    MS_ASSERT((p_event->type > E_BP_PUMP_EV_INVALID) &&
          (p_event->type < E_BP_PUMP_EV_LAST));

    XDEBUG_TRACE2_4("IN this= %#x buffer=%u received event %s at state %s",
            this,m_buffer_size,
            BPPumpingFsmEventToString(p_event->type),
            BPPumpingFsmStateToString(m_pump_state));

    switch (p_event->type)
    {
        case E_BP_PUMP_EV_HALT:
            HandlePumpEventHalt();
        break;
        case E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD:
            handlePumpEventChangeInPeriod();
        break;
        case E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED:
            HandlePumpEventResumeStreamingPeriodConsumed();
        break;
        case E_BP_PUMP_EV_RESUME_STREAMING:
            HandlePumpEventResumeStreaming();
        break;
        case E_BP_PUMP_EV_DATA_WAS_READ:
            HandlePumpEventDataWasRead(
            p_event->ms_status,
            p_event->data.p_data_was_read_info);
        break;
        case E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER:
            HandlePumpEventDataWrittenToBuffer();
        break;
        case E_BP_PUMP_EV_FILE_CONSUMED:
            HandlePumpEventFileConsumed();
        break;
        case E_BP_PUMP_EV_UNDERFLOW:
            HandlePumpEventUnderflow();
        break;
        case E_BP_PUMP_EV_SPEED_CHANGED:
            HandlePumpEventSpeedChanged();
        break;
        case E_BP_PUMP_EV_STEP_IFRAME:
            HandlePumpEventStepIFrame();
        break;
        case E_BP_PUMP_EV_FRAME_DECODED:
            HandlePumpEventFrameDecoded();
        break;
        case E_BP_PUMP_EV_INVALID:
        case E_BP_PUMP_EV_LAST:
            MS_ASSERT_ZERO("Invalid event");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::PumpingFsmSetState(
    BUFFERPUMP_PUMPING_FSM_STATE new_state)
/*!<
  \Description: Changes state in the pumping fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PumpingFsmSetState");

    XDEBUG_TRACE2_4("buffer_pump = %#x Changing state from %s to %s for buffer=%u",this,
                    BPPumpingFsmStateToString(m_pump_state),
                    BPPumpingFsmStateToString(new_state),
                    m_buffer_size);
    m_pump_state = new_state;

    if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentVideo)
    {
        ms_video_buffer.currentPumpingState = MapBufferPumpingStateToMSPumpingState(m_pump_state);
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentAudio)
    {
        ms_audio_buffer.currentPumpingState = MapBufferPumpingStateToMSPumpingState(m_pump_state);
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentSubtitles)
    {
        ms_subtitle_buffer.currentPumpingState = MapBufferPumpingStateToMSPumpingState(m_pump_state);
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventHalt()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_HALT event.
    The event handler will halt the pumping.
    If user action is causing halting while COP_WDWR then mark m_is_period_data_left
    to push remaining data on resume.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventHalt");

    XDEBUG_TRACE3_0("");

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            /*if we were in underflow we need to remember to raise underflow recovered */
            if(m_pump_state == E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA ||
            m_pump_state == E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ)
            {
                m_should_raise_underflow_recovered = true;
            }
            if (m_bytes_waiting_data_was_read == 0u)
            {
                MS_ASSERT((m_pump_state !=
                       E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ) &&
                      (m_pump_state !=
                       E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ) &&
                      (m_pump_state !=
                       E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ));
                PumpingFsmSetState(E_BP_PUMP_ST_HALTED);
                ActivateStreamingMonitor(false);
                XDEBUG_TRACE1_1("Move to HALTED and not requried to send cancel read needed because waiting_data = %d",
                        m_bytes_waiting_data_was_read);

                /* pump is not active now - we can halt */
                NotifyOperationCompleted(MS_STATUS_OK);
            }
            else
            {
                /* It is not allowed in the decoder writer state machine to call
                 * CancelReadNeeded when stepping, so we need to wait for the step
                 * to complete or time out before continuing */
                if (m_pump_state != E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
                {
                    /* switch to halting state and wait for ReadNeeded to finish */
                    PumpingFsmSetState(E_BP_PUMP_ST_HALTING);

                    XDEBUG_TRACE1_2("buffer_pump = %#x sending cancel read needed. waiting_data = %d", this, m_bytes_waiting_data_was_read);

                    m_p_attached_dest_push->CancelReadNeeded(this);
                }
                else
                {
                    XDEBUG_WARN1_0("WhenSteppening no need of any task here");
                }
            }
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:

            PumpingFsmSetState(E_BP_PUMP_ST_HALTED);
            ActivateStreamingMonitor(false);
            XDEBUG_TRACE1_1("not sending cancel read needed. waiting_data = %d", m_bytes_waiting_data_was_read);

            /* pump is not active now - we can halt */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        case E_BP_PUMP_ST_HALTED:
            /* Nothing to do - notify that we are done halting */
            XDEBUG_ASSERT_ZERO("Why are we asked to halt if already halted");
            NotifyOperationCompleted( MS_STATUS_OK);
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            XDEBUG_TRACE1_2("[multiperiod_dbg:] buffer_pump = %#x sending cancel read needed. waiting_data = %d",
            this, m_bytes_waiting_data_was_read);

            m_is_period_data_left = XTRUE;
            /* switch to halting state and wait for ReadNeeded to finish */
            PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING);
            m_p_attached_dest_push->CancelReadNeeded(this);
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
            XDEBUG_TRACE1_1("[multiperiod_dbg:] CancelReadNeeded is not required in COP_HALTED State becuase waiting_data = %d",
                            m_bytes_waiting_data_was_read);
            NotifyOperationCompleted( MS_STATUS_OK);
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
            XDEBUG_TRACE1_0("[multiperiod_dbg:] Not sending cancel read needed- waiting for cancel read responses");
        break;
        case E_BP_PUMP_ST_ERROR:
            /* Nothing to do - notify that we are done halting */
            /* CQ662095: No need to assert here. If we got pumping error, and raise
               ITEM_FatalError, the client should stop the connection. At this stop
               process, the Trans. Cont. will call halt pumping. */
            XDEBUG_WARN1_0("Why are we asked to halt if in error state? Can happen only when stop streaming after error.");
            PumpingFsmSetState(E_BP_PUMP_ST_HALTED);
            ActivateStreamingMonitor(false);
            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        case E_BP_PUMP_ST_HALTING:
            MS_ASSERT_ZERO("Already halting - why did we get another event we can ignore this");
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

void BUFFERPUMP_FILTER::handlePumpEventChangeInPeriod()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD event.
  The event handler will halt the pumping when new dash period change identified in data header.
  Audio, video and subtitle pumping fsm will move to halted if no waiting data otherwise move to
  Change of period wait data was read(COP_WDWR) state untill full period data is not consumed.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("handlePumpEventChangeInPeriod");

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            /*if we were in underflow we need to remember to raise underflow recovered */
            if(m_pump_state == E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA || m_pump_state == E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ)
            {
                m_should_raise_underflow_recovered = true;
            }

            if (m_bytes_waiting_data_was_read == 0u)
            {
                MS_ASSERT((m_pump_state !=
                       E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ) &&
                      (m_pump_state !=
                       E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ) &&
                      (m_pump_state !=
                       E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ));
                PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
                ActivateStreamingMonitor(false);
                XDEBUG_TRACE1_1("[multiperiod_dbg:] Move to COP_HALTED and not requried to send cancel read needed because waiting_data = %d", m_bytes_waiting_data_was_read);
            }
            else
            {
                /*
                It is not allowed in the decoder writer state machine to call
                CancelReadNeeded when stepping, so we need to wait for the step
                to complete or time out before continuing
                */
                if (m_pump_state != E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
                {
                    /*Make sure below points,
                    *1.Halting of pumping_FSM initiated due to new period(change of period) detected.
                    *2.Then If any pending data of first period still avail in buffer_mangager means we have to send all the pending data to client(decoder_writer).
                    *3.Till all first period data delivered to client, we should not allow CancelReadNeeded.
                    */

                    XDEBUG_WARN1_2("[multiperiod_dbg:] buffer_pump = %#x Not Sending cancel read needed because current period waiting_data = %d ",
                    this, m_bytes_waiting_data_was_read);
                    PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ);
                }
                else
                {
                    XDEBUG_WARN1_0("WhenSteppening no need of any task here");
                }
            }
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            XDEBUG_TRACE1_1("Not sending cancel read needed. waiting_data = %d", m_bytes_waiting_data_was_read);
            PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
            ActivateStreamingMonitor(false);
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
            // Buffering is in MORE_THAN_ONE_DASH_PERIOD_SEEN state so got another period of data event -ignore
            XDEBUG_TRACE1_2("[multiperiod_dbg:] buffer_pump = %#x has got more than one dash period waiting_data = %d",this, m_bytes_waiting_data_was_read);
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
            MS_ASSERT_ZERO("Already halting - why did we get another event we can ignore this");
        break;
        case E_BP_PUMP_ST_ERROR:
            XDEBUG_WARN1_0("Why are we asked to halt if in error state? Can happen only when stop streaming after error.");
            PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
            ActivateStreamingMonitor(false);
        break;
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_HALTING:
            MS_ASSERT_ZERO("Already halted/halting - why did we get another event we can ignore this");
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventResumeStreaming()
/*!<
  \Description: Event handler of the
  E_BP_PUMP_EV_RESUME_STREAMING event.
  The event will try to resume pumping of data.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventResumeStreaming");
    ITEM_EVENT  item_event;

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_ERROR:
            /* before pumping update the push by time/size data */
            if (m_push_by_size == XTRUE)
            {
                if(m_is_playback_connection == XTRUE)
                {
                    /* this function only updates the m_push_max_recommended_bytes,
                       that is in use only if we push by size */
                    CalculateRecommendedNumberOfBytesToPush();
                }
            }
            else /* push by time */
            {
            /* update data for pushing data by time */
                m_packet_pushed_to_client64 = ms_minus_one64;
                m_time_pushed_to_client64 = ms_minus_one64;
            }

            /* resume streaming. If in error state this may recover */
            ResumePumping();
            ActivateStreamingMonitor(true);

            XDEBUG_TRACE1_1("m_should_raise_underflow_recovered = %d",m_should_raise_underflow_recovered);
            /*During DASH multi period content playback,underflow seen at period boundry but
            pumping state will change from underflow to halted if period change detected(decoder has consumed last period data),
            so need to post underflow recovered from halted if not reported.*/
            if(m_should_raise_underflow_recovered == true)
            {
                /*set the time stamp   */
                m_last_underflow_recovered_event = MS_PORT_GetTimeInMilli();
                item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
                NotifyEvent(&item_event);
                m_should_raise_underflow_recovered = false;
            }

            /* verify, Is any underflow events pending in decoder_writer. */
            DEST_CMD dest_underflow_cmd;
            dest_underflow_cmd.tag = E_DEST_CMD_UNDERFLOW_RAISE_CHECK;
            m_p_attached_dest_push->Command(this, &dest_underflow_cmd);

            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        // Here Resume/halt has following 5 flows
        // 1. Resume is not required for regular pause/resume when m_is_cop_triggered = XTRUE but respond to job.
        // 2. If no pending data is due hen resume is not required for Video and Audio when subtitle langauge is change so m_is_period_data_left = XTRUE
        // 3. Resume is required for left over data during pause on period change m_is_period_data_left = XTRUE.
        // 4. Resume is requred for play from start so m_is_cop_triggered == XFALSE.
        // 5. Resume is required if stopItem and RunItem is called due to audio langauge change etc.(m_is_cop_triggered == XFALSE)
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
            if(m_is_period_data_left == XTRUE || m_is_cop_triggered == XFALSE)
            {
                /* before pumping update the push by time/size data */
                if (m_push_by_size == XTRUE)
                {
                    if(m_is_playback_connection == XTRUE)
                    {
                        /* this function only updates the m_push_max_recommended_bytes,
                           that is in use only if we push by size */
                        CalculateRecommendedNumberOfBytesToPush();
                    }
                }
                else /* push by time */
                {
                /* update data for pushing data by time */
                    m_packet_pushed_to_client64 = ms_minus_one64;
                    m_time_pushed_to_client64 = ms_minus_one64;
                }

                m_is_period_data_left = XFALSE;
                /* resume streaming. If in error state this may recover */
                ResumePumping();
                ActivateStreamingMonitor(true);

                XDEBUG_TRACE1_1(" m_should_raise_underflow_recovered = %d",m_should_raise_underflow_recovered);
                /*During DASH multi period content playback,underflow seen at period boundry but
                pumping state will change from underflow to halted if period change detected(decoder has consumed last period data),
                so need to post underflow recovered from halted if not reported.*/
                if(m_should_raise_underflow_recovered == true)
                {
                    /*set the time stamp   */
                    m_last_underflow_recovered_event = MS_PORT_GetTimeInMilli();
                    item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
                    NotifyEvent(&item_event);
                    m_should_raise_underflow_recovered = false;
                }
            }
            else
            {
                XDEBUG_TRACE1_0("[multiperiod_dbg:] Resume is not required untill period data is not consumed");
            }
            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            MS_ASSERT_ZERO("pump fsm is already resumed - send resume nfy anyhow");
            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            MS_ASSERT_ZERO("not expecting to get resume pumping when we are in ignore unfderflow state");
        break;
        case E_BP_PUMP_ST_HALTING:
            MS_ASSERT_ZERO("Pump fsm is halting - cannot resume - ignoring");
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            MS_ASSERT_ZERO("pump fsm is already resumed - send resume nfy anyhow");
            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
            break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
            MS_ASSERT_ZERO("Pump fsm is halting - cannot resume - ignoring");
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventResumeStreamingPeriodConsumed()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED event.
  The event will try to resume pumping of data on dash period data fully consumed by decoder
  Audio/video will resume on E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG and
  Subtitle  will resume on E_SRC_CMD_RESUME_SUBTITLE from decoder_writer.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventResumeStreaming");
    ITEM_EVENT  item_event;

    switch (m_pump_state)
    {
        // Handle Internal resume after period consume - Done by new event on period_consume
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
            /* before pumping update the push by time/size data */
            if (m_push_by_size == XTRUE)
            {
                if(m_is_playback_connection == XTRUE)
                {
                    /* this function only updates the m_push_max_recommended_bytes,
                       that is in use only if we push by size */
                    CalculateRecommendedNumberOfBytesToPush();
                }
            }
            else /* push by time */
            {
            /* update data for pushing data by time */
                m_packet_pushed_to_client64 = ms_minus_one64;
                m_time_pushed_to_client64 = ms_minus_one64;
            }

            m_is_period_data_left = XFALSE;
            /* resume streaming. If in error state this may recover */
            ResumePumping();
            ActivateStreamingMonitor(true);

            XDEBUG_TRACE1_1("m_should_raise_underflow_recovered = %d",m_should_raise_underflow_recovered);
            /*During DASH multi period content playback,underflow seen at period boundry but
            pumping state will change from underflow to halted if period change detected(decoder has consumed last period data),
            so need to post underflow recovered from halted if not reported.*/
            if(m_should_raise_underflow_recovered == true)
            {
                /*set the time stamp   */
                m_last_underflow_recovered_event = MS_PORT_GetTimeInMilli();
                item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
                NotifyEvent(&item_event);
                m_should_raise_underflow_recovered = false;
            }
        break;

        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_ERROR:
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            MS_ASSERT_ZERO("pump fsm is already resumed - send resume nfy anyhow");
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            MS_ASSERT_ZERO("not expecting to get resume pumping when we are in ignore unfderflow state");
        break;
        case E_BP_PUMP_ST_HALTING:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
            MS_ASSERT_ZERO("Pump fsm is halting - cannot resume - ignoring");
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventDataWasRead(
    _in_ MS_STATUS               ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
/*!<
  \Description: Event handler of the
  E_BP_PUMP_EV_DATA_WAS_READ event.
  If the filter is waiting the data to be read - the event handler will
  initiate a sleep if needed. Otherwise it will try to resume pumping.
  If the filter is waiting sleep to complete or waiting for data to
  arrive - the event handler will ignore the event since pumping will resume
  after sleep is complete or after the data arrives.
  In halt state - the event handler will also ingore the event.
  \Parameters:
  \- ms_status : status of the read.
  \- p_info : information about the data that was read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventDataWasRead");

    BUFFERPUMP_BUFFERING_EVENT buffering_event;

    /* check if last push was completed successfully */
    if (ms_status != MS_STATUS_OK)
    {
        if ((m_pump_state == E_BP_PUMP_ST_HALTING) || (m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING))
        {
            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
        }

        /* notify item about the error and go to error state */
        PumpingFsmSetState(E_BP_PUMP_ST_ERROR);
        NotifyError(ms_status);
    }
    else
    {
        switch (m_pump_state)
        {
            case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
                ProcessDataWasRead(p_info);
                /* try to resume pumping unless we are waiting for a step to complete,
                 * in which case pumping will resume after the step has finished. */
                if (m_pump_state != E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
                {
                    ResumePumping();
                }
            break;
            case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
                ProcessDataWasRead(p_info);
                /* try to resume pumping unless we are waiting for a step to complete,
                 * in which case pumping will resume after the step has finished. */
                if (m_pump_state != E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
                {
                    XBOOL is_resume_pump_needed = XTRUE;
                    /*Make sure below points,
                    *1.Halting of pumping_FSM initiated dueto new period(change of period) detected.
                    *2.Then If any pending data of first period still avail in buffer_mangager means we have to send all the pending data to client(decoder_writer).
                    *3.After that only we have to move pumping_FSM to halted state.
                    */

                    DEST_CONTENT_HEADER header_to_push;
                    GetNextHeaderToPush(&header_to_push);

                    XDEBUG_TRACE1_10("HeaderInfo[discontinuity=%u eof=%u cop=%u numbytes=%u first=%lld last=%lld m_bytes_waiting_data_was_read=%lu]Buffer[size=%lu capacity=%lu free=%lu]"
                    ,header_to_push.is_discontinuity,header_to_push.is_end_of_file
                    ,header_to_push.is_change_in_period,header_to_push.num_bytes
                    ,header_to_push.first_packet_time_stamp,header_to_push.last_packet_time_stamp
                    ,m_bytes_waiting_data_was_read,m_buffer->GetSize(),m_buffer->GetCapacity(),m_buffer->GetFreeSpace());

                    if(header_to_push.is_change_in_period == XTRUE)
                    {
                        MS_MIL_DBG_1("[multiperiod_dbg:] buffer_pump = %#x All data delivered so PumpingFSM moved to halted state due to period_change",this );
                        is_resume_pump_needed = XFALSE;
                        m_is_period_data_left = XFALSE;
                        PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
                        ActivateStreamingMonitor(false);
                    }
                    else
                    {
                        XDEBUG_WARN1_1("[multiperiod_dbg:] New period detected in buffer_pump= %#x But still old period data needs to be delivered to client(decoder_writer) from pumping_FSM", this);
                    }

                    if(is_resume_pump_needed)
                    {
                        ResumePumping();
                    }
                }
            break;

            case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
                PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA);
                /* just process the data was read but do not resume pumping */
                ProcessDataWasRead(p_info);
            break;

            case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
                PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA);
                /* just process the data was read but do not resume pumping */
                ProcessDataWasRead(p_info);
            break;

            case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
            case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
            case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
                /* just process the data was read but do not resume pumping */
                ProcessDataWasRead(p_info);
            break;

            case E_BP_PUMP_ST_HALTING:
                ProcessDataWasRead(p_info);
                if (m_pump_state != E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
                {
                    if (m_bytes_waiting_data_was_read == 0u)
                    {
                        MS_MIL_DBG_1("[multiperiod_dbg:] buffer_pump = %#x PumpingFSM moved to halted state after data fully delivered or canceled requested",this);
                        PumpingFsmSetState(E_BP_PUMP_ST_HALTED);
                        ActivateStreamingMonitor(false);
                        /* We are finally halted - notifiy that we are done */
                        NotifyOperationCompleted(MS_STATUS_OK);
                    }
                }
                else
                {
                    /* Set the state back to HALTING so that we know to transition to HALTED when the step has completed. */
                    PumpingFsmSetState(E_BP_PUMP_ST_HALTING);
                }
            break;
            case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
                ProcessDataWasRead(p_info);
                if (m_pump_state != E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE)
                {
                    /*Make sure below points,
                    *1.Halting of pumping_FSM initiated dueto new period(change of period) detected.
                    *2.Then If any pending data of first period still avail in buffer_mangager means we have to send all the pending data to client(decoder_writer).
                    *3.After that only we have to move pumping_FSM to halted state.
                    */

                    DEST_CONTENT_HEADER header_to_push;
                    GetNextHeaderToPush(&header_to_push);
                    XDEBUG_TRACE1_10("HeaderInfo[discontinuity=%u eof=%u cop=%u numbytes=%u first=%lld last=%lld m_bytes_waiting_data_was_read=%lu]Buffer[size=%lu capacity=%lu free=%lu]"
                    ,header_to_push.is_discontinuity,header_to_push.is_end_of_file
                    ,header_to_push.is_change_in_period,header_to_push.num_bytes
                    ,header_to_push.first_packet_time_stamp,header_to_push.last_packet_time_stamp
                    ,m_bytes_waiting_data_was_read,m_buffer->GetSize(),m_buffer->GetCapacity(),m_buffer->GetFreeSpace());

                    if(header_to_push.is_change_in_period == XTRUE)
                    {
                        MS_MIL_DBG_1("[multiperiod_dbg:] buffer_pump = %#x All data delivered so PumpingFSM moved to halted state due to period_change",this);
                        PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
                        ActivateStreamingMonitor(false);
                        m_is_period_data_left = XFALSE;
                        NotifyOperationCompleted(MS_STATUS_OK);
                    }
                    else if (m_bytes_waiting_data_was_read == 0u)
                    {
                        MS_MIL_DBG_1("buffer_pump = %#x PumpingFSM moved to halted state after data fully delivered or cancel requested",this);
                        PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED);
                        ActivateStreamingMonitor(false);
                        /* We are finally halted - notifiy that we are done */
                        NotifyOperationCompleted(MS_STATUS_OK);
                    }
                    else
                    {
                        XDEBUG_WARN1_1("[multiperiod_dbg:] New period detected in buffer_pump = %#x But still old period data needs to be delivered to client(decoder_writer) from pumping_FSM",this);
                        ResumePumping();
                    }
                }
                else
                {
                    /* Set the state back to HALTING so that we know to transition to HALTED when the step has completed. */
                    PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING);
                }
            break;
            case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
                 MS_ASSERT_ZERO("DataWasRead in COP Halted state - ignoring");
            break;
            case E_BP_PUMP_ST_ERROR:
                /* If dest has already send an error, it should not keep sending
                DataWasRead - assert and ignore */
                MS_ASSERT_ZERO("DataWasRead in Error state - ignoring");
            break;
            case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
                /* we pushed nothing , this is the reason for this state. */
                MS_ASSERT_ZERO("DataWasRead in IGNORING UNDERFLOW  state - ignoring");
            break;
            case E_BP_PUMP_ST_HALTED:
                /* we should not get DataWasRead after halted */
                MS_ASSERT_ZERO("DataWasRead in Halted state - ignoring");
            break;

            case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            case E_BP_PUMP_ST_INVALID:
            case E_BP_PUMP_ST_LAST:
                MS_ASSERT_ZERO("Invalid state");
            break;
        }

        /* in any case fire event to the pull 2 buffer fsm */
        buffering_event.type = E_BP_BUFFERING_EV_DATA_READ_FROM_BUFFER;
        BufferingFsm(&buffering_event);
    } /* end of else */
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventDataWrittenToBuffer()
/*!<
  \Description: Event handler of the
  E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER event.
  The event handler will resume the pumping if the filter was waiting for data except
  DASH_PERIOD_CHANGE states to seperate out period specific data.
  Otherwise the event is ingnored.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventDataWrittenToBuffer");
    ITEM_EVENT  item_event;

    XDEBUG_TRACE3_0("");

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
            /* we can try to resume pumping */
            ResumePumping();
        break;
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
            /* we can try to resume pumping if we have enough data or if we have some data and we have seen edge of file */
            if (HasEnoughToResumeAfterUnderflow() ||
            m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ ||
            m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN)
            {
                XDEBUG_TRACE1_0("we have enough Data in the buffer raising event underflow recovered and resuming pumping");
                ResumePumping();
                /*set the time stamp   */
                m_last_underflow_recovered_event = MS_PORT_GetTimeInMilli();
                /*raise underflow recovered event  */
                item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
                NotifyEvent(&item_event);
            }
            else
            {
                XDEBUG_TRACE1_0("we do not have enough Data in the buffer not raising event underflow recovered and not resuming pumping");
            }
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            XDEBUG_TRACE1_0("Data written to buffer while ignoring underflows resuming pumping (start to track underflows)");
            /* we can try to resume pumping */
            ResumePumping();
            /*set the time stamp   */
            m_last_underflow_recovered_event = MS_PORT_GetTimeInMilli();
            if(m_should_raise_underflow_recovered == true)
            {
                item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
                NotifyEvent(&item_event);
                m_should_raise_underflow_recovered = false;
            }
            else
            {
                /*notify item that we got data for the new speed request so it can update the time anchor */
                item_event.type = E_ITEM_EVENT_TYPE_TRANSITION_FINISHED;
                NotifyEvent(&item_event);
            }
        break;

        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_HALTING:
        case E_BP_PUMP_ST_ERROR:
            /* ignore */
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
        XDEBUG_TRACE1_0("[multiperiod_dbg:] No need to push new period data during COP state");
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
        break;
    }
}

/*checks if we have buffered enough data in order to exit underflow state and resume pumping  */
bool BUFFERPUMP_FILTER::HasEnoughToResumeAfterUnderflow()
{
    XDEBUG_DEFINE_FUNC_INFO("HasEnoughToResumeAfterUnderflow");
    XULONG        size;
    XULONG        capacity;
    bool         above_threshold = false;
    XULONG       threshold;

    XDEBUG_TRACE3_0("IN");
    size = m_buffer->GetSize();
    capacity = m_buffer->GetCapacity();
    XDEBUG_TRACE1_4("Buffer level=%d, buffer capacity=%d,"
            " m_underflow_threshold_percentage=%d percent"
            ", current level=%d percent",
            size, capacity, m_underflow_threshold_percentage,
            (size*100)/capacity);

    threshold = ((capacity*m_underflow_threshold_percentage)/100u);

    if (size >= threshold)
    {
        above_threshold = true;
    }

    return above_threshold;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventFileConsumed()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_FILE_CONSUMED event.
  The event handler will switch to state NO_PUMP_AFTER_EOF from which data
  is not pumped. If the speed is changed or the fsm is halted (before switching
  to new position), pumping can resume.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventFileConsumed");

    XDEBUG_TRACE3_0("");

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
            PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA);
        break;

        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ);
        break;

        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_HALTING:
        case E_BP_PUMP_ST_ERROR:
            /* ignore */
        break;

        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
            /* we are already in file done - assert and ignore */
            MS_ASSERT_ZERO("Already know that file is consumed");
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA);
        break;
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
            /* we are already in underflow - assert and ignore */
            MS_ASSERT_ZERO("Already know that in underflow");
        break;

        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventUnderflow()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_UNDERFLOW event.
  The event handler will switch to state NO_PUMP_UNDERFLOW from which data
  is not pumped. If more data is added, pumping can resume.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventUnderflow");
    XBOOL   raise_item_event = XFALSE;

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
            /* this is the most expected state to be in, because underflow
               should arrive when waiting for data */
            PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA);
            /* raise event */
            raise_item_event = XTRUE;
        break;
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            /* this state is a bit unexpected, because we expect all data to
               be read before the decoder reaches underflow. It might happen if a filter
               down stream is delaying the reads (e.g. security filter) */
            PumpingFsmSetState(E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ);
            /* raise event */
            raise_item_event = XTRUE;
        break;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_HALTING:
        case E_BP_PUMP_ST_ERROR:
         /* ignore */
        break;

        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
            /* we are already in file done - ignore */
            XDEBUG_TRACE1_0("Got underflow while pumping FSM in EOF state - ignoring.....");
        break;

        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
            /* ignore */
            raise_item_event = XFALSE;
        break;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            XDEBUG_TRACE1_0("Underflow while ignoring underflows.....");
            break;

        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
        break;
    }

    if (raise_item_event)
    {
        ITEM_EVENT  item_event;
        item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW;
        NotifyEvent(&item_event);
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventSpeedChanged()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_SPEED_CHANGED event.
  The event handler will try to resume pumping if the file was consumed.
  Otherwise the event is ignored.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventSpeedChanged");

    XDEBUG_TRACE3_0("");

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
            /*
              since the user changed speed, we can try
              again to pump
            */
            ResumePumping();
        break;

        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_HALTING:
        case E_BP_PUMP_ST_ERROR:
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            /* ignore */
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventFrameDecoded()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_FRAME_DECODED event.
  The event handler will flush the downstream decoders before delivery of
  the next data.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventFrameDecoded");

    switch (m_pump_state)
    {
        case E_BP_PUMP_ST_HALTING:
            if (m_bytes_waiting_data_was_read == 0u)
            {
                PumpingFsmSetState(E_BP_PUMP_ST_HALTED);
                ActivateStreamingMonitor(false);
                /* We are finally halted - notifiy that we are done */
                NotifyOperationCompleted(MS_STATUS_OK);
            }
        break;
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            XDEBUG_TRACE1_0("frame was decoded, going to flush buffers");
            /* Resume the pump once step complete. No need of flush the buffers*/
            if (m_step_command_pending == XTRUE)
            {
                 m_step_command_pending = XFALSE;

                 /* Set pump state to normal "data was read" */
                 PumpingFsmSetState(E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ);
                 /* try to resume pumping */
                 ResumePumping();
            }
        break;
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_HALTED:
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_ERROR:
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
            /* ignore */
        break;
        case E_BP_PUMP_ST_INVALID:
        case E_BP_PUMP_ST_LAST:
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePumpEventStepIFrame()
/*!<
  \Description: Event handler of the E_BP_PUMP_EV_STEP_IFRAME event.
  The event handler will set a flag to indicate to buffer pump that a
  step needs to be made
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePumpEventStepIFrame");

    if (m_p_item->GetXconType() != MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
        XDEBUG_WARN1_0("Not expecting STEP command except in USER CONTENT connection - Ignoring");
    }
    else
    {
        m_step_command_pending = XTRUE;
    }
}

/*===========================================================================*/
/* BUFFERING FSM */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::BufferingFsm(const BUFFERPUMP_BUFFERING_EVENT *p_event)
/*!<
  \Description: The pull 2 buffer mechanism. This FSM will only be used when
  the filter is attached to a pull source.
  \Parameters:
  \- p_event : Pointer to the event that occured
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingFsm");

    /* sanity check */
    MS_ASSERT((m_buffering_state > E_BP_BUFFERING_ST_INVALID) &&
          ( m_buffering_state < E_BP_BUFFERING_ST_LAST));
    MS_ASSERT((p_event->type > E_BP_BUFFERING_EV_INVALID) &&
          ( p_event->type < E_BP_BUFFERING_EV_LAST));

    XDEBUG_TRACE2_3(
    "IN this= %#x received event %s at state %s",
    this,
    BPBufferingFsmEventToString(p_event->type),
    BPBufferingFsmStateToString(m_buffering_state));

    switch (p_event->type)
    {
        case E_BP_BUFFERING_EV_HALT:
            HandleBufferingEventHalt();
        break;
        case E_BP_BUFFERING_EV_RESUME_STREAMING:
            HandleBufferingEventResumeStreaming();
        break;
        case E_BP_BUFFERING_EV_READ_DONE:
            HandleBufferingEventReadDone(
            p_event->ms_status, p_event->data.p_read_done_info);
        break;
        case E_BP_BUFFERING_EV_DATA_READ_FROM_BUFFER:
            HandleBufferingEventDataReadFromBuffer();
        break;
        case E_BP_BUFFERING_EV_SPEED_CHANGED:
            HandleBufferingEventSpeedChanged();
        break;
        case E_BP_BUFFERING_EV_TIMER_TICKED:
            HandleBufferingEventTimerTicked();
        break;
        case E_BP_BUFFERING_EV_INVALID:
        case E_BP_BUFFERING_EV_LAST:
            MS_ASSERT_ZERO("Invalid event");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::BufferingFsmSetState(BUFFERPUMP_BUFFERING_FSM_STATE new_state)
/*!<
  \Description: Changes state in the buffering fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingFsmSetState");

    XDEBUG_TRACE2_3("buffer_pump = %#x Changing state from %s to %s", this,
                    BPBufferingFsmStateToString(m_buffering_state),
                    BPBufferingFsmStateToString(new_state));
    m_buffering_state = new_state;

    if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentVideo)
    {
        ms_video_buffer.currentBufferingState = MapBufferBufferingStateToMSBufferingState(m_buffering_state);
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentAudio)
    {
        ms_audio_buffer.currentBufferingState = MapBufferBufferingStateToMSBufferingState(m_buffering_state);
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentSubtitles)
    {
        ms_subtitle_buffer.currentBufferingState = MapBufferBufferingStateToMSBufferingState(m_buffering_state);;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandleBufferingEventHalt()
/*!<
  \Description: Event handler of a halt event in the buffering fsm.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingEventHalt");

    XDEBUG_TRACE3_0("");

    /*
      set the flag to false so we would raise the initial buffering event if
      we resume pumping in the future
    */
    m_initial_buffering_complete = XFALSE;

    switch (m_buffering_state)
    {
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            /*
              in both states the buffering fsm is not active,
              we can therefore go directly to halted.
              However in EDGE_OF_FILE_SEEN we had a timer which we should now cancel
            */
            if ((m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN) &&
            (m_is_read_retrial_needed == XTRUE))
            {
                /*
                  If we previously had a timer: we can cancel the timer so
                  we are not going to continue reading in order to exit EOF
                */
                m_file_done_timer.Cancel();
            }
            BufferingFsmSetState(E_BP_BUFFERING_ST_HALTED);
            ActivateStreamingMonitor(false);
            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;

        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            // Buffering side is not active to seperate out dash period data and resume will done after period consume.
            ActivateStreamingMonitor(false);
            /* notifiy that we are done */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;

        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
            /*
               ask the src to cancel the read request if possible
               We will continue to wait until we get read done but it should
               arrive more quickly if possible
            */
            BufferingFsmSetState(E_BP_BUFFERING_ST_HALTING);
            m_p_attached_src_pull->CancelRead(this);
        break;

        case E_BP_BUFFERING_ST_ERROR:
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
            BufferingFsmSetState(E_BP_BUFFERING_ST_HALTED);
            ActivateStreamingMonitor(false);
            NotifyOperationCompleted(MS_STATUS_OK);
        break;

        case E_BP_BUFFERING_ST_HALTED:
            /* already halted - but notify that we are done */
            XDEBUG_ASSERT_ZERO("Why are we asked to halt if already halted??");
            NotifyOperationCompleted(MS_STATUS_OK);
        break;

        case E_BP_BUFFERING_ST_HALTING:
            /* Halting - ignore */
            MS_ASSERT_ZERO("Already halting - ignoring event");
        break;

        case E_BP_BUFFERING_ST_INVALID:
        case E_BP_BUFFERING_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandleBufferingEventResumeStreaming()
/*!<
  \Description: Event handler of a resume streaming event in the buffering fsm.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingEventResumeStreaming");

    XDEBUG_TRACE3_0("");

    switch (m_buffering_state)
    {
        /* resume streaming event may get us out of error state */
        case E_BP_BUFFERING_ST_ERROR:
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
        case E_BP_BUFFERING_ST_HALTED:
            if ((m_buffering_state == E_BP_BUFFERING_ST_ERROR) ||
 	        (m_buffering_state == E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN))
            {
                XDEBUG_WARN1_0("Resume streaming whilst in error state - Attempting to resume.");
            }
            /* resume streaming and notify resumed */
            ResumeBuffering();

            /* save the time when the resume starts. this is used to track underflow */
            XDEBUG_TRACE1_0("Resume streaming after halt. saving current time");
            m_resume_after_halt_timestamp = MS_PORT_GetTimeInMilli();
            ActivateStreamingMonitor(true);
            /* notify that we are done resuming */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            /*
            Dont Resume buffering if state is MORE_THAN_ONE_PERIOD_HALTED
            it will be done from DEST_FINISHED_CONSUMING_DATA (Audio and Video) or E_SRC_CMD_RESUME_SUBTITLE (subtitle)
            Except when m_is_cop_triggered is not set like user did play from start or language change etc.
            */
            if(m_is_cop_triggered == XTRUE)
            {
               XDEBUG_TRACE1_0("[multiperiod_dbg:] Resume buffering is not required in MORE_THAN_ONE_PERIOD_HALTED state");
            }
            else
            {
                /* resume streaming and notify resumed */
                ResumeBuffering();

                /* save the time when the resume starts. this is used to track underflow */
                XDEBUG_TRACE1_0("[multiperiod_dbg:] Resume streaming after halt.");
                ActivateStreamingMonitor(true);
            }

            NotifyOperationCompleted(MS_STATUS_OK);
        break;
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            /* we may have alredy started buffering??? */
            XDEBUG_ASSERT_ZERO("Why are we asked to resume if already resumed??");
            XDEBUG_WARN1_1("Resume streaming at state %s unexpected", BPBufferingFsmStateToString(m_buffering_state));
            NotifyOperationCompleted(MS_STATUS_OK);
        break;

        case E_BP_BUFFERING_ST_HALTING:
            MS_ASSERT_ZERO("still halting - ignoring");
        break;

        case E_BP_BUFFERING_ST_INVALID:
        case E_BP_BUFFERING_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
XBOOL BUFFERPUMP_FILTER::IsPumpingFSMHalted()
/*!<
  \Description: Get the pumping fsm halt status.
  Returns the pumping FSM halt status only.
  \-
  \*---------------------------------------------------------------------------*/
{
    return ((m_pump_state == E_BP_PUMP_ST_HALTED)||(m_pump_state == E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED))? XTRUE : XFALSE;
}

XBOOL BUFFERPUMP_FILTER::IsBufferingFSMHalted()
/*!<
  \Description: Get the buffering fsm halt status.
  Returns the buffering FSM halt status only based on .
  \-
  \*---------------------------------------------------------------------------*/
{
    return ((m_buffering_state == E_BP_BUFFERING_ST_HALTED)||(m_buffering_state == E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED))? XTRUE : XFALSE;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandleBufferingEventReadDone(
    MS_STATUS                  ms_status,
    const DEST_PULL_READ_DONE_INFO  *p_info)
/*!<
  \Description: Event handler of a ReadDone event.
  The event handler will update the buffer level and will try to resume the
  buffering fsm.
  If halt is pending - the event handler will switch to halted state.
  \Parameters:
  \- p_info : pointer to information describing the ReadDone.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingEventReadDone");

    BUFFERPUMP_PUMPING_FSM_EVENT pump_event;
    DEST_CMD src_eof_cmd;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;
    XBOOL is_halt_triggered = XFALSE;

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_DATA_FILE;
    RaiseQueryReply(&query,&reply);

    XDEBUG_TRACE3_1("is_data_file=%s",
            XBOOL_TO_STRING(reply.u.item_var.var.u.is_data_file.result));

    XDEBUG_TRACE3_2("-MS_DEMUX_BUFFER- ReadDone, buffer level is %d, "
            "bytes pushed are %d",
            m_buffer->GetSize(),
            m_bytes_waiting_data_was_read);

    switch (m_buffering_state)
    {
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:

            if(ms_status != MS_STATUS_OK){
                XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
                /* jump to exit on error */
                MS_GOTO_EXIT_POINT;
            }
            /* if end of file */
            if (DESTINATION_HEADER_IS_FILE_DONE(p_info->header))
            {
                ITEM_EVENT  item_event;
                MS_MIL_DBG_0("Buffer pump reached edge while buffering");

                ms_status = ProcessReadDone(p_info);
                XERR_GO(ms_status == MS_STATUS_OK);

                BufferingFsmSetState(E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN);

                /* if read retrials are needed, set timer for them */
                if (m_is_read_retrial_needed == XTRUE)
                {
                    m_file_done_timer.Set(ReadRetrialAfterEOFSeen);
                }

                /* record which edge was encountered */
                m_is_end_of_file = p_info->header.is_end_of_file;

                /* don't deal with chunks that are both begin and end of file */
                MS_ASSERT( (!(p_info->header.is_begin_of_file &&
                          p_info->header.is_end_of_file)) ||
                       (reply.u.item_var.var.u.is_data_file.result == XTRUE));
                XDEBUG_TRACE1_0("Raise E_ITEM_EVENT_TYPE_SRC_REACHED_EOF...");
                item_event.type = E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE;
                NotifyEvent(&item_event);
                if ((m_buffer->GetSize() == 0) && ( m_pump_state != E_BP_PUMP_ST_ERROR))
                {
                    /* Send a command to the dest filter indicating an EOF event */
                    src_eof_cmd.tag = E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE;
                    src_eof_cmd.data.edge_of_file_info.reset_previous_state = false; /* reset-after-eof is not relevant here */
                    if (m_is_end_of_file == XTRUE)
                    {
                        src_eof_cmd.data.edge_of_file_info.eof = true;

                        /* In case of the stream refresh request was triggered close to EOF,
                         * then the first read done marks EOF and this should disable the process
                         * of stream refresh and the read request to the client should
                         * be based on only the buffer threshold values
                         */
                        if((ms_status == MS_STATUS_OK) && (m_refresh_stream_in_progress == XTRUE) && (p_info->header.packet_bytes_data > 0))
                        {
                            item_event.type = E_ITEM_EVENT_TYPE_REFRESH_STREAM_COMPLETE;
                            NotifyEvent(&item_event);
                        }
                    }
                    else
                    {
                        src_eof_cmd.data.edge_of_file_info.eof = false;
                    }
                    XDEBUG_TRACE1_0("Sending SRC_EDGE_OF_FILE command to the dest filter");
                    m_p_attached_dest_push->Command(this, &src_eof_cmd);
                }
            }
            else if (DESTINATION_HEADER_IS_SPACE_REQUIRED(p_info->header))
            {
                /* we need to check if now we have enough free in the buffer */
                SRC_PULL_READ_INFO tmp_read_info;
                /* get current buffer space */
                GetMaximumReadSizes(&tmp_read_info);
                /* check if the needed space is bigger then the free buffer space we have*/

                if(p_info->header.space_required_info.total_num_bytes_required > tmp_read_info.num_bytes)
                {
                    XDEBUG_WARN1_0("Moving to buffer filled state since source reported that additional space is required");
                    BufferingFsmSetState(E_BP_BUFFERING_ST_BUFFER_FILLED);
                }
                else
                {
                    XDEBUG_WARN1_0("buffer has more free space since last read request. reissue read request.");
                    RequestMaximumRead();
                }
            }
            else /* not EOF */
            {
                ITEM_EVENT  item_event;
                /* update the read done information. jump to exit on error.*/

                ms_status = ProcessReadDone(p_info);
                XERR_GO(ms_status == MS_STATUS_OK);

                /* In case of the stream refresh request is in progress, the very first valid sample of data
                 * should disable the process of stream refresh and the read request to the client should
                 * be based on only the buffer threshold values
                 */
                if((ms_status == MS_STATUS_OK) && (m_refresh_stream_in_progress == XTRUE) && (p_info->header.packet_bytes_data > 0))
                {
                    XDEBUG_TRACE1_0("E_ITEM_EVENT_TYPE_REFRESH_STREAM_COMPLETE");
                    item_event.type = E_ITEM_EVENT_TYPE_REFRESH_STREAM_COMPLETE;
                    NotifyEvent(&item_event);
                }

    #ifdef MS_ENABLE_PLAY_FROM_NON_TS
                if(p_info->header.is_change_in_period == XTRUE){
                    is_halt_triggered = XTRUE;
                    XDEBUG_TRACE1_3("[multiperiod_dbg:] Video_cop = %u, Audio_cop = %u , Subtitle_cop = %u ",
                        m_p_item->m_p_vid_buffer_pump->IsPumpingStateSetToChangeInPeriod(),
                        m_p_item->m_p_aud_buffer_pump->IsPumpingStateSetToChangeInPeriod(),
                        m_p_item->m_p_sub_buffer_pump->IsPumpingStateSetToChangeInPeriod());
                    /*
                    if IsPumpingStateSetToChangeInPeriod is true means already one period has arrived and now one more period data is comming
                    so halt buffering by moving state to MORE_THAN_ONE_DASH_PERIOD_HALTED.
                    it will avoid writing 2 periods data with one m_is_cop_triggered value in buffer pump.
                    */
                    if(IsPumpingStateSetToChangeInPeriod() == XTRUE)
                    {
                        XDEBUG_TRACE1_0("[multiperiod_dbg:] More than a dash period received so move to MORE_THAN_ONE_PERIOD_HALTED state");
                        BufferingFsmSetState(E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED);
                        ActivateStreamingMonitor(false);
                    }
                    else
                    {
                        /* try to read more if needed */
                        ResumeBuffering();
                        m_is_cop_triggered = XTRUE;
                        /*Fire the event to the fsm as we have to halt pumping */
                        MS_MIL_DBG_2("[multiperiod_dbg:] Initiating Halting buffer_pump= %#x pumping_FSM due to period_changes m_buffer_size=%u",this, m_buffer_size);
                        pump_event.type = E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD;
                        PumpingFsm(&pump_event);
                    }
                }else
                {
                    /* try to read more if needed */
                    ResumeBuffering();
                }
    #else
                /* try to read more if needed */
                ResumeBuffering();
    #endif
            }

            /*Fire the event to the fsm if we have bytes in header*/
            if(p_info->header.packet_bytes_data > 0 && is_halt_triggered == XFALSE)
            {
                /* fire event to the pump fsm if bytes were written */
                pump_event.type = E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER;
                PumpingFsm(&pump_event);
            }
        break;

        case E_BP_BUFFERING_ST_HALTING:
            /* In case of error, don't process RD info. */
            if((ms_status == MS_STATUS_OK) && (p_info != NULL))
            {
                /* update the read done information */
                ProcessReadDone(p_info);
            }
            else
            {
                XDEBUG_ERR1_1("Got read done error = %s", MS_COMMON::StatusToString(ms_status));
            }
            /* finally done halting */
            BufferingFsmSetState(E_BP_BUFFERING_ST_HALTED);
            ActivateStreamingMonitor(false);

            if((ms_status == MS_STATUS_OK) && (p_info != NULL))
            {
                /*Fire the event to the fsm if we have bytes in header*/
                if(p_info->header.packet_bytes_data > 0 )
                {
    #ifdef MS_ENABLE_PLAY_FROM_NON_TS
                    if(p_info->header.is_change_in_period == XTRUE)
                    {
                        MS_MIL_DBG_2("[multiperiod_dbg:]Initiating Halting buffer_pump= %#x pumping_FSM due to period_changes m_buffer_size=%u",this, m_buffer_size);
                        m_is_cop_triggered = XTRUE;
                        is_halt_triggered = XTRUE;
                        pump_event.type = E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD;
                        PumpingFsm(&pump_event);
                    }
    #endif
                    /* fire event to the pump fsm if bytes were written */
                    if(is_halt_triggered == XFALSE)
                    {
                        pump_event.type = E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER;
                        PumpingFsm(&pump_event);
                    }
                }
            }
            else
            {
                XDEBUG_ERR1_0("p_info is not valid. Not posting E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER");
            }

            ms_status = MS_STATUS_OK;
            /* notify that we are done in any case */
            NotifyOperationCompleted(MS_STATUS_OK);
        break;

        case E_BP_BUFFERING_ST_HALTED:
            MS_ASSERT_ZERO("Why did we receive ReadDone when halted? - ignoring");
        break;

        case E_BP_BUFFERING_ST_ERROR:
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
            MS_ASSERT_ZERO("Why did we receive ReadDone in Error state? - ignoring");
        break;

        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            MS_ASSERT_ZERO("Why did we receive ReadDone when state is more than one period seen? - ignoring");
        break;
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
            MS_ASSERT_ZERO("Why did we receive ReadDone when filled? - ignoring");
        break;
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            MS_ASSERT_ZERO("Why did we receive ReadDone when File done - ignoring");
        break;

        case E_BP_BUFFERING_ST_INVALID:
        case E_BP_BUFFERING_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        if ((m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ) ||
            (m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN))
        {
            /* if EOF was already detected, move to E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN state,
               so that when DEST_FINISHED_CONSUMING_DATA command will be received,
               EOF event will be raised to item, and the error will be ignored (without retrying to read again) */
            XDEBUG_TRACE1_1("Error %s received after EOF was detected. ignoring error and moving to ERROR_AFTER_EDGE_OF_FILE_SEEN state", MS_COMMON::StatusToString(ms_status));
            BufferingFsmSetState(E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN);
        }
        else
        {
            /* Enter error state and notify error */
            BufferingFsmSetState(E_BP_BUFFERING_ST_ERROR);
            NotifyError(ms_status);
        }
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandleBufferingEventDataReadFromBuffer()
/*!<
  \Description: Event handler of a data was read from buffer event.
  The event handler will try to resume buffering if the filter is in the
  buffer filled state.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingEventDataReadFromBuffer");

    DEST_CMD src_eof_cmd;

    XDEBUG_TRACE3_1("buffer size = %d", m_buffer->GetSize());

    switch (m_buffering_state)
    {
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
            /*
              The buffer may no longer be full enough -
              we should try to resume buffering
            */
            ResumeBuffering();
        break;

        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:

            /* If buffering reached EOF with exactly 0 bytes, when there was some bytes waiting DWR and then if we got DWR for that data,
               it will be handled here. */

            /* Please note - in connections where read re-trial is enabled for buffering, this issue will not be seen ( because the 2nd 0 bytes EOF when waiting-DWR-bytes are 0, will trigger the command. */
            if ((m_buffer->GetSize() == 0) && ( m_pump_state != E_BP_PUMP_ST_ERROR))
            {
                /* Send a command to the dest filter indicating an EOF event */
                src_eof_cmd.tag = E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE;
                src_eof_cmd.data.edge_of_file_info.reset_previous_state = false; /* reset-after-eof is not relevant here */
                if (m_is_end_of_file == XTRUE)
                {
                    src_eof_cmd.data.edge_of_file_info.eof = true;
                }
                else
                {
                    src_eof_cmd.data.edge_of_file_info.eof = false;
                }
                XDEBUG_TRACE1_0("Sending SRC_EDGE_OF_FILE command to the dest filter");
                m_p_attached_dest_push->Command(this, &src_eof_cmd);
            }
        break;
        case E_BP_BUFFERING_ST_HALTING:
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
        case E_BP_BUFFERING_ST_ERROR:
        case E_BP_BUFFERING_ST_HALTED:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            /* ignore in all other valid states */
        break;

        case E_BP_BUFFERING_ST_INVALID:
        case E_BP_BUFFERING_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandleBufferingEventSpeedChanged()
/*!<
  \Description: Event handler of a SetSpeed event. The event handler will
  release the fsm from the file done state if it was in that state.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingEventSpeedChanged");

    XDEBUG_TRACE3_0("");

    switch (m_buffering_state)
    {
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            /*
               if timer was previously set, cancel it. We will now try to
               read and are not at EOF anymore
            */
            if (m_is_read_retrial_needed == XTRUE)
            {
                m_file_done_timer.Cancel();
            }

            /* try to read again */
            ResumeBuffering();
        break;

        case E_BP_BUFFERING_ST_ERROR:
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
            /* we might be able to continue - let's give it a try */
            XDEBUG_WARN1_0("Speed changed whilst in error state - "
                   "Attempting to resume.");
            ResumeBuffering();
        break;

        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
            /*
              we can assume we are no longer at EOF and
              can just wait for read done
            */
            BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
        break;

        case E_BP_BUFFERING_ST_BUFFER_FILLED:
        case E_BP_BUFFERING_ST_HALTING:
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
        case E_BP_BUFFERING_ST_HALTED:
        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            /* ignore in all other valid states */
        break;

        case E_BP_BUFFERING_ST_INVALID:
        case E_BP_BUFFERING_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandleBufferingEventTimerTicked()
/*!<
  \Description: Event handler of a file done timer tick event.
  The fsm is only expected to be at file done state and will try to read more
  data from disk.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferingEventTimerTicked");

    XDEBUG_TRACE3_0("");

    MS_ASSERT(m_is_read_retrial_needed == XTRUE);

    switch (m_buffering_state)
    {
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            /*
              if below threshold or if the stream refresh request is in progress- intiate read requests.
              Otherwise switch to buffer filled state.
              m_refresh_stream_in_progress - there might be a scenario wherein either the video/audio data
              is flushed off and the read request still should be triggered even though either of the buffer
              is above the thresholde.
              e.g.in case of audio language change the audio data will be flushed but the
              video buffer might have data more than the threshold in which case the video read should
              still be triggered so that an actual read request is triggered to the cleint.
            */
            if( (IsBufferBelowThreshold())|| (m_refresh_stream_in_progress == XTRUE))
            {
                /* Change state */
                BufferingFsmSetState(E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ);

                /* try to read more data */
                RequestMaximumRead();
            }
            else
            {
                /*
                   just reset the timer and maybe, by the time it ticks, we will
                   have enough room to try read more data
                */
                m_file_done_timer.Set(ReadRetrialAfterEOFSeen);
            }
        break;

        case E_BP_BUFFERING_ST_ERROR:
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
        case E_BP_BUFFERING_ST_HALTING:
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
        case E_BP_BUFFERING_ST_HALTED:
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            MS_ASSERT_ZERO("Timer tick is not expected unless in file done state");
            /* ignore in all other valid states */
        break;

        case E_BP_BUFFERING_ST_INVALID:
        case E_BP_BUFFERING_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
        break;
    }
}

/*===========================================================================*/
/* Private functions */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
MS_STATUS BUFFERPUMP_FILTER::ProcessReadDone(_in_ const DEST_PULL_READ_DONE_INFO    *p_info)
/*!<
  \Description: Process the data was read information.
  \Parameters:
  \- p_info : information containing the result of the async Read request.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReadDone");

    MS_STATUS ms_status = MS_STATUS_OK;
    DEST_CONTENT_HEADER header;
    /* temporay variables to formulate and manipulate linked list of packets */
    PACKET_DESC *p_packet_desc_old; /* pointer to prior packet used for manipulation of linked list of packets*/
    PACKET_DESC *p_packet_desc_new; /* pointer to a new packet to be added to Queue*/
    PACKET_DESC *p_packet_desc_new_head; /* pointer to new list of packets arrived from src pull filter*/
    XULONG packet_counter=0; /* counter to add no of packets in new list of packets*/
    /*
      Variable needed only if we remove the below #if 0
      XULONG padding;
    */
    char *p_buffer;

    /* do print INFO once in print_info_period times, or in unusual state */
    bool do_print_info = false;
    if ((E_BP_BUFFERING_ST_WAITING_READ_DONE != m_buffering_state) ||
    (DESTINATION_HEADER_IS_FILE_DONE(p_info->header)))
    {
        do_print_info = true;
    }

    header = p_info->header;
    /*
      we should not get garbage only
      A few words about my point of view regarding garbage only:
      If we decided we should handle headers with garbage only,
      then we should add special handling here to not add the
      garbage to the buffer manager and update the header
      to remove the garbage. Otherwise we will eventually try
      to push garbage only upstream and this not good.
    */
    MS_ASSERT((header.packet_bytes_data > 0) || (DESTINATION_HEADER_GET_TOTAL_BYTES(header) == 0));
    XDEBUG_TRACE3_1("ms_status = %s", MS_COMMON::StatusToString(ms_status));

    if (do_print_info)
    {
        XDEBUG_TRACE1_8("In state %s: First packet (%ld,%lu), garbage before %d, bytes %d, "
                "garbage after %d, is end of key frame %s, "
                "is dvb %s",
                BPBufferingFsmStateToString(m_buffering_state),
                MSUTILS::XI64Hi(&header.first_packet_number),
                MSUTILS::XI64Low(&header.first_packet_number),
                header.garbage_bytes_before,
                header.packet_bytes_data,
                header.garbage_bytes_after,
                XBOOL_TO_STRING(header.is_end_of_key_frame),
                XBOOL_TO_STRING(header.is_dvb_i_frame));
    }

    XDEBUG_TRACE3_1("num of headers in hfifo is %d\n", m_header_fifo.GetNumHeaders());

    /* if we are starting a new chunk - make sure we are aligned */
    p_buffer = m_buffer->GetStartAddress();
    if(XFALSE == IS_SECURE(m_p_item))
    {
        MS_ASSERT(!header.is_discontinuity ||
#ifdef ENABLE_LP64_SUPPORT
                (((uintptr_t)p_buffer %
#else
                (((uint32_t)p_buffer %
#endif /*ENABLE_LP64_SUPPORT*/
                m_push_required_alignment) == 0u));
    }

    ms_status = m_buffer->AdvanceWritePointers(
    DESTINATION_HEADER_GET_TOTAL_BYTES(header));
    XERR_GO(ms_status == MS_STATUS_OK);

    if(XTRUE == IS_SECURE(m_p_item))
    {
        /*
        Buffer pump allocates its own memory and perform deep copying
        */
        if(header.packet_bytes_data > 0 )
        {
            XDEBUG_TRACE1_2("ProcessReadDone: header packet=0x%x, no_of_packet=%d",header.p_packet, header.no_of_packet);
            p_packet_desc_old = header.p_packet;
            p_packet_desc_new_head = NULL; /* to store head of new list */
            while((p_packet_desc_old!=NULL) && (packet_counter < header.no_of_packet)) {
                p_packet_desc_new=(PACKET_DESC *)malloc(sizeof(PACKET_DESC));
                if(p_packet_desc_new == NULL){
                    ms_status = MS_STATUS_NO_MEMORY;
                    XERR_GO(ms_status == MS_STATUS_OK);
                }
                else {
                    memcpy(p_packet_desc_new,p_packet_desc_old,sizeof(PACKET_DESC));
                    p_packet_desc_new->pes_header = (uint8_t *)malloc(p_packet_desc_new->pes_header_size * sizeof(char));
                    if(p_packet_desc_new->pes_header  == NULL ){
                        free(p_packet_desc_new);
                        ms_status = MS_STATUS_NO_MEMORY;
                        XERR_GO(ms_status == MS_STATUS_OK);
                    } else {
                        memcpy(p_packet_desc_new->pes_header,p_packet_desc_old->pes_header,p_packet_desc_new->pes_header_size);
                        p_packet_desc_new->next = NULL;

                        /* store start of packet list */
                        if(p_packet_desc_new_head == NULL) {
                            p_packet_desc_new_head  = p_packet_desc_new;
                        }

                        /* add packet to Queue */
                        m_buffer->Enqueue(p_packet_desc_new);

                        p_packet_desc_old = p_packet_desc_old->next;
                        packet_counter++;
                    }
                }
            }
            XDEBUG_TRACE1_1("ProcessReadDone: total no of packets added to Q-packet_counter=%d",packet_counter);
        }
    }

    /*
       TODO: if this is end of chunk and total bytes will cause the next
       read to be unaligned - add garbage bytes after.

       ####   NOTE   ####

       We no longer care about the next read start address, as this is handled
       in display_chunk.
       Display Input shall use this code. This code ruins the disk 4K alignment
       (as the disk stopped reading at 4K address, and here we add some bytes).
       So when using this you have to enable DiskSrcNoGarbage flag.

     */
#if 0
    if ((DiskSrcNoGarbage) && header.is_end_of_key_frame)
    {
        /* add garbage bytes to the buffer */
        padding = &m_buffer->PadBufferToQuantumSize(m_push_quantum_size);
        /* add garbage bytes to header too */
        header.garbage_bytes_after += padding;
    }
#endif
    /*
       update the end buffer pointers.
       notify that the buffer was filled
    */
    if (do_print_info)
    {
        XDEBUG_TRACE1_1("adding header to HFIFO: %s", MSUTILS::HeaderToString(&header));
    }

    if(XTRUE == IS_SECURE(m_p_item))
    {
        /*
         Assign p_packet to point to newly allocated memory
        */
        if(header.packet_bytes_data > 0 )
        {
            header.p_packet =  p_packet_desc_new_head;
        }
    }

    header.is_secure = IS_SECURE(m_p_item);
    ms_status = m_header_fifo.AddHeader(&header);
    XERR_GO(ms_status == MS_STATUS_OK);

    /* sanity check */
    MS_ASSERT(m_header_fifo.GetTotalNumOfBytes() == m_buffer->GetSize());

    if (do_print_info)
    {
        XDEBUG_TRACE1_3(
        "-MS_DEMUX_BUFFER- buffer level is %d (%lu percent),"
        " bytes pushed are %lu",
        m_buffer->GetSize(),
        m_buffer->GetSize()*100/
        m_buffer->GetCapacity(),
        m_bytes_waiting_data_was_read);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::ProcessDataWasRead(_in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
/*!<
  \Description: Process the data was read information.
  \Parameters:
  \- p_info : Information about the async result of ReadNeeded
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessDataWasRead");

    MS_STATUS ms_status = MS_STATUS_OK;
    XULONG bytes_read_count;
    PACKET_DESC* p_packet; /* variable to hold a packet dequeued from Queue */

    XDEBUG_TRACE3_2("this=%#x, bytes_read=%d", this, p_info->bytes_read);

    /* Update number of bytes pushed to client */
    XDEBUG_TRACE3_2("Previously num bytes pushed to client is %d and bytes "
            "read is %d",
            m_bytes_waiting_data_was_read,
            p_info->bytes_read);


    XDEBUG_TRACE3_2("bytes not pushed=%d (%d percent)",
            m_buffer->GetSize() - m_bytes_waiting_data_was_read,
            ((m_buffer->GetSize() -
              m_bytes_waiting_data_was_read)*100)/
            m_buffer->GetCapacity());

    if (p_info->processing_done)
    {
        XDEBUG_TRACE1_0("DataWasRead arrived with processing done.");

        m_bytes_waiting_data_was_read = 0u;
        m_packet_pushed_to_client64 = ms_minus_one64;
        m_time_pushed_to_client64 = ms_minus_one64;
    }
    else
    {
        MS_ASSERT(m_bytes_waiting_data_was_read >= p_info->bytes_read);
        m_bytes_waiting_data_was_read -= p_info->bytes_read;
    }

    XDEBUG_TRACE1_2("Now num bytes pushed to client is %d , bytes read = %d",
            m_bytes_waiting_data_was_read , p_info->bytes_read) ;

    /* sanity check */
    MS_ASSERT(m_header_fifo.GetTotalNumOfBytes() == m_buffer->GetSize());

    if (p_info->bytes_read > 0u)
    {
        /* remove the content that was read from hfifo buffer */
        ms_status = m_buffer->AdvanceReadPointers(p_info->bytes_read);
        MS_ASSERT(ms_status == MS_STATUS_OK);

        ms_status = m_header_fifo.RemoveData(p_info->bytes_read, 0u,
                          IS_SECURE(m_p_item));
        MS_ASSERT(ms_status == MS_STATUS_OK);

        if(XTRUE == IS_SECURE(m_p_item))
        {
           /* de-queue all packets/frames that are pushed out to destination.
            bytes_read will hold full frames and end on frame boundaries */
            bytes_read_count = p_info->bytes_read;
            p_packet=m_buffer->GetFirstElement();
            while( (p_packet !=  NULL) && (bytes_read_count >= (p_packet->es_data_size+p_packet->pes_header_size))) {
               bytes_read_count = bytes_read_count - (p_packet->es_data_size+p_packet->pes_header_size);
               p_packet = m_buffer->Dequeue();
               m_buffer->DestroyRegion(p_packet);
               /* freeing space created in BufferPump - used for storing frames in secure_buffer_mgr */
               free(p_packet->pes_header);
               free(p_packet);
               p_packet = m_buffer->GetFirstElement();
            }
        }
    }

    MS_ASSERT(m_header_fifo.GetTotalNumOfBytes() ==
          m_buffer->GetSize());

    if (m_step_command_pending && (m_bytes_waiting_data_was_read == 0))
    {
        DEST_CMD dest_command;
        /* Data was read by the downstream chain - now we can send the
         step command down the chain */
        PumpingFsmSetState(E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE);

        XDEBUG_TRACE1_0("calling the sink filter to step the next iframe");
        dest_command.tag = E_DEST_CMD_STEP_IFRAME;

        m_p_attached_dest_push->Command(this, &dest_command);
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::CalculateRecommendedNumberOfBytesToPush()
/*!<
  \Description: Caculates the number of bytes that the filter will push each
  time. This depends on the components (video/audio).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateRecommendedNumberOfBytesToPush");

/* we only call this function for playback connection */
    MS_ASSERT(m_is_playback_connection == XTRUE);

    /* KTAL @hack need to move this function somewhere else... this is ugly.. */
    XBOOL is_audio_only = XFALSE;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    /* @todo - Shali to remove this when buffer pump will push on time basis */

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_HAS_AUDIO;
    RaiseQueryReply(&query,&reply);

    /* if has audio and does not have video - set audio only to true */
    if (reply.u.item_var.var.u.has_audio.result)
    {
        query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
        query.u.item_var.type = E_ITEM_VAR_TYPE_HAS_VIDEO;
        RaiseQueryReply(&query,&reply);
        if (!(reply.u.item_var.var.u.has_video.result))
        {
            is_audio_only = XTRUE;
        }
    }

    if (!is_audio_only)
    {
        m_push_max_recommended_bytes =
        ((XULONG)MaxPacketsToPushInPlaybackBySize) * GetAtomicUnitSize();
    }
    else /* in audio only - set recommended push to a lower number */
    {
        m_push_max_recommended_bytes =
        ((XULONG)MaxPacketsToPushInAudioOnlyPlayback) *
        GetAtomicUnitSize();
    }

    XDEBUG_TRACE3_1("m_push_max_recommended_bytes=%d",
            m_push_max_recommended_bytes);

    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::ResumePumping()
/*!<
  \Description: Resumes pumping after halt or when data has arrived
  to the buffer. If there is data to push, the filter will push it. Otherwise
  it will change state to waiting for data.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResumePumping");

    DEST_CONTENT_HEADER header_to_push;

    /* don't print in a regular state */
    if ((E_BP_PUMP_ST_ON_WAIT_FOR_DATA != m_pump_state) &&
    (E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ != m_pump_state))
    {
        XDEBUG_TRACE1_2("bytes not pushed=%d (%d percent)",
            m_buffer->GetSize() - m_bytes_waiting_data_was_read,
            ((m_buffer->GetSize() -
              m_bytes_waiting_data_was_read)*100)/
            m_buffer->GetCapacity());
    }

    /* It is not allowed in the decoder writer state machine to call
     * ReadNeeded when stepping, so we need to wait for the step
     * to complete or time out before continuing */
    if (E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE == m_pump_state)
    {
        XDEBUG_WARN1_0("Not expected in state E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE - ignoring until step has completed");
    }
    else
    {
        if (m_pumping_in_progress == XTRUE)
        {
            m_pump_again = XTRUE;
        }
        else
        {
            m_pumping_in_progress = XTRUE;

            do
            {
                m_pump_again = XFALSE;

                /* Get the header for the next push */
                GetNextHeaderToPush(&header_to_push);

                /* Debug purpose */
                if(IsPumpingStateSetToChangeInPeriod() == XTRUE)
                {
                    XDEBUG_TRACE1_10("[multiperiod_dbg:] HeaderInfo[discontinuity=%u eof=%u cop=%u numbytes=%u first=%lld last=%lld m_bytes_waiting_data_was_read=%lu]Buffer[size=%lu capacity=%lu free=%lu]"
                    ,header_to_push.is_discontinuity,header_to_push.is_end_of_file
                    ,header_to_push.is_change_in_period,header_to_push.num_bytes
                    ,header_to_push.first_packet_time_stamp,header_to_push.last_packet_time_stamp
                    ,m_bytes_waiting_data_was_read,m_buffer->GetSize(),m_buffer->GetCapacity(),m_buffer->GetFreeSpace());
                }

                /* if enough data to push - push */
                if (ShouldHeaderBePushed(&header_to_push))
                {
                    PushData(&header_to_push);
                }
                else /* we have to wait for more data */
                {
                    /* in smooth rewind, injecting one slock at a time. So it is possible that
                       we can not push data, but it is not because we have to wait for data, but
                       rather, we are waiting to data was read */
                    /* @todo KTAL check if really need to check that bytes_waiting > 0,
                       since the pump FSM state should reflect it */
                    if((header_to_push.is_begin_of_reverse_block == XTRUE) &&
                            (m_bytes_waiting_data_was_read > 0))
                    {
                        XDEBUG_TRACE1_0("begining of slock , passing to data was read.");
                        PumpingFsmSetState(E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ);
                    }
                    else
                    {
                        /* change state to wait for more data */
                        PumpingFsmSetState(E_BP_PUMP_ST_ON_WAIT_FOR_DATA);
                    }
                } /* ShouldHeaderBePushed */
            } while (m_pump_again);

            m_pumping_in_progress = XFALSE;

        } /* pumping_in_progress */
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::GetNextHeaderToPush(_out_ DEST_CONTENT_HEADER *p_result_header)
/*!<
  \Description: Creates header for next chunk to be pushed.
  \Parameters:
  \- p_result_header : The next header to push
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextHeaderToPush");
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    /* make sure the buffer and the header fifo are in sync */
    MS_ASSERT(m_buffer->GetSize() ==
        m_header_fifo.GetTotalNumOfBytes());

    /* Get the header for the maximum data that can be pushed */
    GetMaxSizeHeaderToPush(p_result_header);

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_DATA_FILE;
    RaiseQueryReply(&query,&reply);
    XDEBUG_TRACE3_1("is_data_file=%s",
            XBOOL_TO_STRING(reply.u.item_var.var.u.is_data_file.result));

    /*
       in smooth make sure that the next push will meet the
       alignment requirements of the destination.

       In smooth there shall be no garbage bytes. Otherwise
       trimming might cause non-whole-packets data.

       trim to quantum (disk quantum..), except for EOF.
    */
    if ((m_is_i_frame_mode  == XFALSE) &&
    (m_is_reverse_blocks == XFALSE)) /* YB: smooth rewind - can have garbage, like dvb iframes */
    {
        if (p_result_header->is_end_of_file == XFALSE)
        {
            TrimHeaderToPushQuantumSize(p_result_header);
        }
    }

    /*
      in i-frames, we do not care about quantum size, as we may also
      have garbage bytes on next i-frame, so there's no use make
      the data end in an aligned address (for sake of the next push).
      So we only trim to full packets data.
    */
    else
    {
        TrimHeaderToWholePackets(p_result_header);
    }

    /* make sure that for non data files, divides by packet number */
    if(reply.u.item_var.var.u.is_data_file.result == XFALSE)
    {
        query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
        query.u.item_var.type = E_ITEM_VAR_TYPE_PACKET_SIZE;
        RaiseQueryReply(&query,&reply);

        MS_ASSERT((p_result_header->packet_bytes_data %
               reply.u.item_var.var.u.packet_size.packet_size) == 0u);
    }

    XDEBUG_TRACE3_2("this = %p, about to push header: %s",
            this, MSUTILS::HeaderToString(p_result_header));
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::GetMaxSizeHeaderToPush(_in_ DEST_CONTENT_HEADER     *p_result_header)
/*!<
  \Description: Create for the max push allowed (bounded by length of the
  chunk in time).
  \Parameters:
  \- p_result_header : the result header.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaxSizeHeaderToPush");

    XULONG              max_bytes_to_request;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    /* init header to zero */
    memset(p_result_header, 0, sizeof(DEST_CONTENT_HEADER));

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_DATA_FILE;
    RaiseQueryReply(&query,&reply);
    XDEBUG_TRACE3_1("is_data_file=%s",
            XBOOL_TO_STRING(reply.u.item_var.var.u.is_data_file.result));

    /* request max possible */
    max_bytes_to_request = m_buffer->GetSize() -  m_bytes_waiting_data_was_read;

    /*The time we need to convert is the sum of time we've already pushed plus the
      time threshold we want to add to it.*/
#if PRINT_INJECT_BY_TIME_INFO

    XDEBUG_TRACE1_2("C-S: before request , start time time %ld length %ld",
            MSUTILS::XI64Low(&m_time_pushed_to_client64),
            MSUTILS::XI64Low(&m_push_max_recommended_time64));
#endif
    /* if are bytes to represent - get the header for them */
    if (max_bytes_to_request > 0u)
    {
        /*
           if in smooth.
           Billy TODO: might change if needed -
           In Non-smooth we do not limit chunk size, as in non-smooth we deal
           with steps and not with live/slow data consumption, so we are not
           worried of CancelRead lengthy time due to a chunk DMA taking place.

           In addition, we can not guarantee that the data will be packet-aligned
           (i.e. whole packets from start of buffer), as we have garbage after/before.
           So if we DO cut into chunks, it should be done carefully
           (i.e. not in the middle of packet).
        */

        p_result_header->is_secure = IS_SECURE(m_p_item);
        /* generate max header possible. */
        if(m_header_fifo.GenerateHeader(max_bytes_to_request,
                    m_bytes_waiting_data_was_read,
                    p_result_header) != MS_STATUS_OK)
        {
            XDEBUG_ASSERT_ZERO("Generate header failed");
        }
    #if PRINT_INJECT_BY_TIME_INFO

        XDEBUG_TRACE1_1("C-S: HEADER BEFORE MANIPULATION  %s",
                MSUTILS::HeaderToString(p_result_header));
    #endif
        /*
          1. In case of smooth forward and we have time based injection ,
             get inside the below if .
              2. in case of I-Frame or data file (regardless injection by time/size) ,
                 inject with no limitation.
          3. in case of smooth rewind or smooth forward by size ,
             take minimum between available buffer sizes and max injection
             allowed from CF.
         */
        if ((m_is_i_frame_mode == XFALSE )      &&
            (reply.u.item_var.var.u.is_data_file.result == XFALSE))
        {
            if(m_push_by_size == XTRUE)
            {
                SetHeaderBySizeToPush(p_result_header, max_bytes_to_request);
            }
            else
            {
    #ifdef ENABLE_PVR
                SetHeaderByTimeToPush(p_result_header, max_bytes_to_request);

    #if PRINT_INJECT_BY_TIME_INFO
                if(p_result_header->is_begin_of_reverse_block == XTRUE)
                {
                    XDEBUG_TRACE1_0("C-S: begin of reverse block");
                }
                XDEBUG_TRACE1_1("C-S: SET BY TIME , HEADER IS  %s",MSUTILS::HeaderToString(p_result_header));
    #endif
    #else /* ENABLE_PVR is false */
                MS_ASSERT_ZERO("Push by time is not supported in a non-pvr mode");
    #endif
            }
        }
    }
}

/* SetHeaderByTimeToPush is relevant only when PVR (and hence - MDI) is enabled */
#ifdef ENABLE_PVR
/**
 * @brief generate result header to meet time constrictions.
 *        such case is possible only when we're in smooth FF.
 *
 * @param p_result_header      - result header
 * @param max_bytes_to_request - available buffer space.
 *
 * @temporal synchronous, immediate
 */
void BUFFERPUMP_FILTER::SetHeaderByTimeToPush(
    _in_ DEST_CONTENT_HEADER    *p_result_header,
    _in_ XULONG                  max_bytes_to_request)
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaxSizeHeaderByTimeToPush");
    MS_STATUS           ms_status = MS_STATUS_OK;
    XULONG              packets_to_request;

    XULONG              time_based_bytes_to_request;
    int                 atomic_unit_size = GetAtomicUnitSize();
    XI64                end_packet_to_inject = ms_zero64;
    /* out param for time conversion against MDI.*/

    XI64                time_returned_from_mdi64 = ms_zero64;
    XI64                convert_time_to_mdi64 = ms_zero64;
    XI64                packet_returned_from_mdi64 = ms_zero64;
    XI64                packets_to_request64 = ms_zero64;

    XBOOL               split_point_changed;
    META_STATUS         meta_status;
    XLONG               zero = 0;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_MD_CONTEXT;
    RaiseQueryReply(&query,&reply);

    /* This is the first request in the current header as we need to know
       the first time */
    if((XI64Equal(&m_time_pushed_to_client64 , &ms_minus_one64 )) ||
        (p_result_header->is_begin_of_reverse_block == XTRUE))
    {
        /* Update the packet pushed according to the first
           packet in the header */
        m_packet_pushed_to_client64 =
            p_result_header->first_packet_number;

        /* we need to ask MDI for the maching time to the first packet  .
           Note: this is a sync call , for now I don't see a reason why not to do
           it in a sync way. if we see it's problematic , we can call generate header by time ,
           @todo could we get AFTER END or before begin on the first injected packet ?
           if the answer is yes, we need to add some code to handle it.
        */

        if(MetaConvertPacket(
               reply.u.item_var.var.u.metadata_context.context,
               m_packet_pushed_to_client64,
               &m_time_pushed_to_client64,
               &m_packet_pushed_to_client64) != META_SUCCESS)
        {
            XDEBUG_ASSERT_ZERO("C-S: STATUS returned from MDI is NOT META_SUCCESS\n");
        }

#if PRINT_INJECT_BY_TIME_INFO
        XDEBUG_TRACE1_2("C-S: First time request conversion :"
                "start time : %ld , start packet pushed %ld\n" ,
                MSUTILS::XI64Low(&m_time_pushed_to_client64) ,
                MSUTILS::XI64Low(&m_packet_pushed_to_client64));
#endif
    }
    /*The time we need to convert is the sum of time we've already pushed plus the
      time threshold we want to add to it.*/
    XI64Add(&convert_time_to_mdi64 ,
        &m_time_pushed_to_client64 ,
        &m_push_max_recommended_time64 );

#if PRINT_INJECT_BY_TIME_INFO
    XDEBUG_TRACE1_2("C-S: request packets from time %ld to time %ld",
            MSUTILS::XI64Low(&m_time_pushed_to_client64),
            MSUTILS::XI64Low(&convert_time_to_mdi64));
#endif

    /* we need to ask MDI for the maching packet to the time + max_time_to_push .
       Note: this is a sync call , for now I don't see a reason why not to do
       it in a sync way. if we see it's problematic , we can call generate header by time*/
    meta_status = MetaMstConvertTime(reply.u.item_var.var.u.metadata_context.context,
                     (int)META_ORIGIN_RECORD_BEGIN,
                     convert_time_to_mdi64,
                     &time_returned_from_mdi64,
                     &packet_returned_from_mdi64);
    if(meta_status != META_SUCCESS)
    {
#if PRINT_INJECT_BY_TIME_INFO
        XDEBUG_TRACE1_2("C-S: time_returned_from_mdi64 ( %ld ) != "
                "requested time (%ld ) \n",
                MSUTILS::XI64Low(&time_returned_from_mdi64) ,
                MSUTILS::XI64Low(&convert_time_to_mdi64));
#endif
        if((meta_status == META_WARN_AFTER_END) ||
           (meta_status == META_WARN_BEFORE_BEGIN))
        {
            convert_time_to_mdi64 = time_returned_from_mdi64 ;
        }
        else
        {
            XDEBUG_TRACE1_1("C-S: STATUS returned from MDI is NOT META_SUCCESS but %d\n",
                    meta_status);
            XERR_RAISE(ms_status ,
                   MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR) ;
        }
    }
#if PRINT_INJECT_BY_TIME_INFO
    XDEBUG_TRACE1_4("C-S: BP: packet 2 time conversion complete - "
            "newTime=(%ld, %lu), packet=(%ld, %lu)\n",
            MSUTILS::XI64Hi(&time_returned_from_mdi64),
            MSUTILS::XI64Low(&time_returned_from_mdi64),
            MSUTILS::XI64Hi(&packet_returned_from_mdi64),
            MSUTILS::XI64Low(&packet_returned_from_mdi64));
#endif
    /* (packet returned - already injected ) = num_packets_to_inject */
    XI64Sub(&packets_to_request64 ,
        &packet_returned_from_mdi64 ,
        &m_packet_pushed_to_client64) ;

    MS_XERR_AB(XI64Negative(&packets_to_request64)==XFALSE );

    MS_ASSERT(MSUTILS::XI64Hi(&packets_to_request64)== 0);

    XI64GetLong(&packets_to_request64 ,
        &zero ,
        &time_based_bytes_to_request) ;

    /* convert to bytes from packet. */

	time_based_bytes_to_request *= atomic_unit_size;

#if PRINT_INJECT_BY_TIME_INFO
    XDEBUG_TRACE1_1("C-S:  request to inject %ld packets , " ,
            MSUTILS::XI64Low(&packets_to_request64));
    XDEBUG_TRACE1_1("C-S: bytes to request: %d\n", max_bytes_to_request);
#endif

    split_point_changed = SplitHeaderIfNeeded(p_result_header,
                          max_bytes_to_request ,
                          time_based_bytes_to_request);

    /* It could be that we have split the header in a different way
       then suggested . e.g. the header added Garbage before , we need
       to recalcluate the end time/packet */

    if(split_point_changed == XTRUE)
    {
        XDEBUG_TRACE1_0("C-S need to change time info as header has changed.");
        /* move bytes to packets*/
        packets_to_request =
            (DESTINATION_HEADER_GET_TOTAL_BYTES(*p_result_header) / atomic_unit_size) ;

        XI64SetLong(&packets_to_request64 , 0 , packets_to_request);
            /* calculate the end packet of the injection , pay attention to the
               new meaning of packets_to_request64 */
        XI64Add(&end_packet_to_inject ,
            &packets_to_request64 ,
            &m_packet_pushed_to_client64) ;
        meta_status = MetaConvertPacket(
            reply.u.item_var.var.u.metadata_context.context,
            end_packet_to_inject,
            &convert_time_to_mdi64,
            &packet_returned_from_mdi64) ;
        if(meta_status != META_SUCCESS)
        {
            /* if we've received 'after end' , this could means we have want to inject
               the header with garbage after. as we don't have MDI info , we will
               reset the time_pushed. (will help near live)*/
            if((meta_status == META_WARN_AFTER_END) ||
               (meta_status == META_WARN_BEFORE_BEGIN))
            {
                XDEBUG_TRACE1_0("returned off boundaries , reset time_pushed flag");
                m_time_pushed_to_client64  = ms_minus_one64 ;
            }
            else
            {
                XERR_RAISE(ms_status,
                       MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR);
            }
        }
    }

    /* Set the header's param. note: in the header , the first packet/time should
       always be less then the last packet/time. */
    /*@todo , check as the below two values should be the same ????*/
    XI64Set(&p_result_header->first_packet_time_stamp ,
        &m_time_pushed_to_client64);

    /* as HFIFO interpulates for the  packet timestamp , update it from the 'real' parameter */
    XI64Set(&p_result_header->last_packet_time_stamp  ,
        &convert_time_to_mdi64);
    /* update the pushed packets number */
    XI64Set(&m_packet_pushed_to_client64 ,
        &packet_returned_from_mdi64) ;

    /* update the pushed packets time*/

    XI64Set(&m_time_pushed_to_client64, &convert_time_to_mdi64 );

XDEBUG_EXIT_POINT:
    /* no reason for this to fail */
    if(ms_status != MS_STATUS_OK)
    {
        NotifyError(MS_STATUS_MDI_ERROR);
    }
}
#endif /* ENABLE_PVR */

/**
 * @brief generate result header to meet time constrictions.
 *        such case is possible only when we're in smooth FF.
 *
 * @param p_result_header      - result header
 * @param max_bytes_to_request - available buffer space.
 *
 * @temporal synchronous, immediate
 */
void BUFFERPUMP_FILTER::SetHeaderBySizeToPush(
    _in_ DEST_CONTENT_HEADER    *p_result_header,
    _in_ XULONG                  max_bytes_to_request)
{
    XDEBUG_DEFINE_FUNC_INFO("SetHeaderBySizeToPush");

    /* KTAL: both params are taken from config file:
       push_max_recommended_bytes:
           Playback: from MaxPacketsToPushInPlaybackBySize
       PDL: from MaxBytesToPushInFileXfer
       push_threshold_in_bytes (by set threshold job):
           Playback: from display_chunk DemuxSrcThreshold (==188)
                 The below assert assures that
             MaxPacketsToPushInPlaybackBySize*188 >= DemuxSrcThreshold
       PDL: from diskdest (== WriteThresholdPercentage from UserSpaceBufferSizeFileXfer
                               == 50% of 2406400)
                note that in PDL the 3 config file params MUST be in sync:
                MaxBytesToPushInFileXfer ==
             WriteThresholdPercentage of UserSpaceBufferSizeFileXfer.
                The below assert assures that.
    */
    MS_ASSERT(m_push_max_recommended_bytes >=
          m_push_threshold_in_bytes);

    SplitHeaderIfNeeded(p_result_header,
            max_bytes_to_request,
            m_push_max_recommended_bytes);
    return;
}

/**
 * @brief split header if data part of the header is greater
 *        then the recommended
 *
 * @param p_result_header  input output parameter . will hold the
 *                         final header.
 * @param max_bytes_to_request  max size available in our buffers.
 * @param recommended_bytes_to_request either by time or by size,
 *                                     the recommended bytes to push.
 * @return split_needed   - returns whether split was made.
 *
 * @temporal synchronous, immediate
 */
XBOOL BUFFERPUMP_FILTER::SplitHeaderIfNeeded(
    _in_ DEST_CONTENT_HEADER    *p_result_header,
    _in_ XULONG                  max_bytes_to_request,
    _in_ XULONG                  recommended_bytes_to_request)
{
    XDEBUG_DEFINE_FUNC_INFO("SplitHeaderIfNeeded");

    XULONG      split_point;

    DEST_CONTENT_HEADER good_part;
    XBOOL split_point_has_changed = XFALSE ;

    /* if the result_header has more real data than we want to push
       then split the header */
    if (p_result_header->packet_bytes_data >
        recommended_bytes_to_request)
    {
        XDEBUG_ASSERT(max_bytes_to_request >=
                      recommended_bytes_to_request);

        split_point = recommended_bytes_to_request;

        /* split point should include the g_before in it so the
           split will result in having header with data at size
           MIN(bytes_to_request,max_recommeneded_bytes ) */
        if(p_result_header->garbage_bytes_before >
           recommended_bytes_to_request)
        {
            split_point_has_changed = XTRUE ;
            split_point += p_result_header->garbage_bytes_before;
        }

        p_result_header->is_secure = IS_SECURE(m_p_item);
        /*Even if we did the split according to
          the recommended_bytes_to_request, we need to notify
        split was made. */
        MSUTILS::SplitHeader(p_result_header,
                             GetAtomicUnitSize(),
                             split_point,
                             &good_part,
                             NULL);

        *p_result_header = good_part;
    }
    else
    {
        split_point_has_changed = XTRUE ;
        /* we have header with data < push_max_recommended_bytes,
           but maybe (data +garbage) > push_max_recommended_bytes ,
           and we would like to push it */
        XDEBUG_TRACE2_1("There is no need to split the header, "
                        "pass it all. header = %s",
                        MSUTILS::HeaderToString(p_result_header));
    }

    return split_point_has_changed;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::TrimHeaderToPushQuantumSize(_in_ DEST_CONTENT_HEADER *p_header)
/*!<
  \Description: trim data to multiples of quantum (=lcm(alignment, pkt size)).
  This will help the next push be aligned, assuming we only push from aligned
  addresses, and from start of packets, and we have no garbage in between.
  \Parameters:
  \- bytes_ot_push : the number of bytes that should be pushed from the buffer.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TrimHeaderToPushQuantumSize");

    MS_STATUS                   ms_status = MS_STATUS_OK;
    XULONG                      bytes_to_request;

    bytes_to_request = DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header);

    if((HasSecondaryScramblingQuantumConstraints == XTRUE) &&
       (((p_header->packet_bytes_data + p_header->garbage_bytes_after + p_header->garbage_bytes_before) % m_push_quantum_size) == 0))
    {
        XDEBUG_TRACE1_0("due to secondary scrambling constraint we're push the garbage as data, so no triming");
    }
    else
    {
        /* trim to dest quantum size (typically packet size) */
        if((p_header->packet_bytes_data % m_push_quantum_size) != 0u)
        {
            /* limit to alignment */
            bytes_to_request -= (p_header->packet_bytes_data %
                                 m_push_quantum_size);

            /* and remove garbage after (which should be 0) */
            bytes_to_request -= p_header->garbage_bytes_after;

            p_header->is_secure = IS_SECURE(m_p_item);
            if(bytes_to_request > 0u)
            {
                /* recreate the header */
                ms_status = m_header_fifo.GenerateHeader(bytes_to_request,
                                        m_bytes_waiting_data_was_read,
                                        p_header);
                MS_ASSERT(ms_status == MS_STATUS_OK);
            }
            else
            {
                /* after truncating there is no data to push */
                memset(p_header, 0, sizeof(DEST_CONTENT_HEADER));
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::TrimHeaderToWholePackets(_in_ DEST_CONTENT_HEADER *p_header)
/*!<
  \Description: Trim data to be whole packets only.
  This is helpful assuming we push from a start of packet. We do not care about
  the addresses alignment of start/end chunk, as due to garbage this is handled
  anyway by out destination (display).
  \Parameters:
  \- bytes_ot_push : the number of bytes that should be pushed from the buffer.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TrimHeaderToWholePackets");
    MS_STATUS ms_status = MS_STATUS_OK;
    XULONG bytes_to_request;
    unsigned int packet_size = GetAtomicUnitSize();

    /* this assert can fail, if packet size was not set, or if
       we are streaming a data file */
    MS_ASSERT(packet_size != 0);

    bytes_to_request = DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header);

    if((packet_size !=0) && (p_header->packet_bytes_data % packet_size))
    {
        /* non whole packets - means that it was chopped, no garbage after */
        MS_ASSERT(p_header->garbage_bytes_after == 0u);

        /* get rid of part-packets */
        bytes_to_request -= (p_header->packet_bytes_data %
                             packet_size);

        /* and remove garbage after (which should be 0) */
        bytes_to_request -= p_header->garbage_bytes_after;

        p_header->is_secure = IS_SECURE(m_p_item);

        if(bytes_to_request > 0u)
        {
            /* recreate the header */
            ms_status = m_header_fifo.GenerateHeader(bytes_to_request,
                              m_bytes_waiting_data_was_read,
                              p_header);
            MS_ASSERT(ms_status == MS_STATUS_OK);
        }
        else
        {
            /* after truncating there is no data to push */
            memset(p_header, 0, sizeof(DEST_CONTENT_HEADER));
        }
    }
}

/*---------------------------------------------------------------------------*/
XBOOL BUFFERPUMP_FILTER::ShouldHeaderBePushed(_in_ const DEST_CONTENT_HEADER *p_header)
/*!<
  \Description: Checks if the given number of bytes are enough to push.
  \Parameters:
  \Returns: True if the given number of bytes are enough to push;
  Otherwise false.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ShouldHeaderBePushed");

    XBOOL should_be_pushed = XFALSE;
    /* in smooth, updating the threshold to be based also on MinBufferedBytesForStartPumping config-value
       (relevant for HN-server only. needed for CQ596184) */
    XULONG smooth_push_threshold = MAX(m_push_threshold_in_bytes, m_smooth_push_threshold_in_bytes);
    XULONG total_content_bytes = m_header_fifo.GetTotalContentBytes(); /* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */

    XDEBUG_TRACE2_5("total bytes is header=%d, hfifo total content bytes=%d, "
            "threshold=%d, smooth threshold=%d, waiting_data_was_read=%d.",
            DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header),
            total_content_bytes,
            m_push_threshold_in_bytes,
            smooth_push_threshold,
            m_bytes_waiting_data_was_read);

    XDEBUG_TRACE2_1("Header is=%s", MSUTILS::HeaderToString(p_header));

    /*
      if running in smooth forward and buffer level is below threshold - return false
      Otherwise - in I-frames mode - any byte is enough data
    */
    if ((m_is_i_frame_mode == XFALSE) &&
    (m_is_reverse_blocks == XFALSE)) /* YB: smooth rewind is like DVB I frames here */
    {
        /*
           if the buffer level is above the threshold - send the current chunk
           If the current chunk is below that threshold but discontinuity
           follows, we should push this chunk
        */
        if((((total_content_bytes - m_bytes_waiting_data_was_read)
             >= smooth_push_threshold) || (p_header->is_end_of_file)
            ||(p_header->is_end_of_chunk))
           && (p_header->packet_bytes_data > 0u))

        {
            should_be_pushed = XTRUE;
        }
        else
        {
            if ( (total_content_bytes - m_bytes_waiting_data_was_read != 0) &&
              total_content_bytes - m_bytes_waiting_data_was_read < smooth_push_threshold )
            {
                XDEBUG_WARN1_5("stalling push because of threshold. total bytes = %d, bytes_waiting = %d, push_threshold = %d, is_eof = %s, bytes_data=%d",
                           total_content_bytes,
                           m_bytes_waiting_data_was_read,
                           smooth_push_threshold,
                           XBOOL_TO_STRING(p_header->is_end_of_file),
                           p_header->packet_bytes_data);
            }
        }

        XDEBUG_TRACE3_1("smooth mode, result = %s", XBOOL_TO_STRING(should_be_pushed));
    }
    else /* i-frame or reverse blocks mode */
    {
        /*
           Sanity check: make sure that we either
           1. still reading the first i-frame (we will not push partial frame though)
           2. the current chunk is a complete i-frame
           3. the current chunk is a DVB i-frame. (will be pushed even if not
           complete, but above push threshold).
           4. header is empty - nothing to push.

           TODO: Recover from a situation where we have a partial i-frame
           We can either drop it (easy in chunk input)
           or push it (the only option in demux input - need to check
           the consequences in the next filters)
        */

        MS_ASSERT((m_header_fifo.GetNumHeaders() <= 1u) ||
              p_header->is_end_of_key_frame ||
              p_header->is_dvb_i_frame ||
              (p_header->sync_number != 0) ||
              m_is_reverse_blocks ||
              (p_header->packet_bytes_data == 0u));

        if (m_is_reverse_blocks == XTRUE)
        {
            /*
               In reverse blocks first check the common case - if data is above push
               threshold or we're at end of slock.
            */
            if(((((total_content_bytes - m_bytes_waiting_data_was_read)
                >= m_push_threshold_in_bytes))
                || (p_header->is_end_of_reverse_block))
                &&
               (p_header->packet_bytes_data > 0u))
            {
                XDEBUG_TRACE2_1("can push data in smooth rewind. end of slock=%s",
                        XBOOL_TO_STRING(p_header->is_end_of_reverse_block));
                should_be_pushed = XTRUE;
            }

            /* Then, check if we are at beginning of a new slock. In this case push
               data only if there is no bytes waiting for data was read (we want to
               push only one slock at a time) */
            if(p_header->is_begin_of_reverse_block == XTRUE)
            {
                if (m_bytes_waiting_data_was_read > 0)
                {
                    XDEBUG_TRACE2_1("BORB waiting for slock to be finished before pushing waiting_dwr=%d ",
                            m_bytes_waiting_data_was_read);
                    should_be_pushed = XFALSE;
                }
                else
                {
                    XDEBUG_TRACE1_1("BORB waiting_dwr=%d, can push new slock ",
                            m_bytes_waiting_data_was_read);
                }
            }
        }
        else  /* I-frames */
        {
            /* push if either:
               1. end of key frame/end of smooth_rewind block
               2. dvb i-frame/smooth_rewind and above threshold */
            if(((((total_content_bytes - m_bytes_waiting_data_was_read)
                >= m_push_threshold_in_bytes)
                && ((p_header->is_dvb_i_frame)
                || (m_is_reverse_blocks)))
                || (p_header->is_end_of_key_frame)
                || (p_header->is_end_of_file)
                || (p_header->is_begin_of_file)
                || (p_header->sync_number != 0)
                || (p_header->is_end_of_reverse_block))
                && (p_header->packet_bytes_data > 0u))
            {
                should_be_pushed = XTRUE;
            }

            XDEBUG_TRACE3_1("I-frame mode, result = %s",
                        XBOOL_TO_STRING(should_be_pushed));
        }
    }

    XDEBUG_TRACE2_1("should be pushed=%s.",
            XBOOL_TO_STRING(should_be_pushed));

    return should_be_pushed;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::PushData(const _in_ DEST_CONTENT_HEADER *p_header)
/*!<
  \Description: Pushes specified number of bytes from the buffer
  to the destination.
  \Parameters:
  \- p_header : pointer to the header describing the data to be pushed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PushData");

    MS_STATUS ms_status = MS_STATUS_OK;
    DEST_PUSH_READ_NEEDED_INFO read_needed_info;
    XULONG content_and_garbage_bytes;
    XBOOL discontinuity_follows = XFALSE;
    ITEM_EVENT item_event;

    if (m_initial_buffering_complete == XFALSE)
    {
        m_initial_buffering_complete = XTRUE;
        item_event.type = E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE;
        NotifyEvent(&item_event);
    }

    read_needed_info.header = *p_header;

    /*
      make sure the header is for all the bytes to push, unless we
      are in i-frames mode in which case the header will only describe
      the the following i-frame
    */
    content_and_garbage_bytes = read_needed_info.header.packet_bytes_data +
    read_needed_info.header.garbage_bytes_before +
    read_needed_info.header.garbage_bytes_after;

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    //Subtitle data from last period received while Audio/Video already moved ahead
    if(XTRUE == p_header->is_eop_download_triggered && XFALSE == m_p_item->m_p_aud_buffer_pump->IsPumpingStateSetToChangeInPeriod() && XFALSE == m_p_item->m_p_vid_buffer_pump->IsPumpingStateSetToChangeInPeriod())
    {
        read_needed_info.header.is_eop_download_triggered = XTRUE;
    }
    else
    {
        read_needed_info.header.is_eop_download_triggered = XFALSE;
    }
#endif

    if(HasSecondaryScramblingQuantumConstraints == XTRUE)
    {
        /* zerowing the garbage, in order avoid alignment problems (don't want to cause
           display chunk to split the chunks when trying to resolve the alignment,
           as this can hart the quantum constraint)
           all of the conditiones below, promiss that if we're zeroing the garbage, the chunk input alignment and demux quantum constraints will always meet:
           1) the driver is asigning the chunk input in aligned start address
           2) the positioner always will read in LCM of packet size (188) and sector size (512/4096)
           3) Display chunk quantum is LCM of packet size and chunk input alignmet
           4) The chunk input buffer size is LCM of 188 and sectorb size (512/4096), which always will be in Display chunk quantum above
        */
        XDEBUG_TRACE1_2("zeroeing garbage, before was %lu, after was %lu",
                read_needed_info.header.garbage_bytes_before,
                read_needed_info.header.garbage_bytes_after);

        read_needed_info.header.packet_bytes_data = content_and_garbage_bytes;
        read_needed_info.header.garbage_bytes_before = 0;
        read_needed_info.header.garbage_bytes_after = 0;
    }

    /* request a chunk of the bytes to push from the buffer */
    ms_status = m_buffer->GetReadPointers(
                   content_and_garbage_bytes,
                   m_bytes_waiting_data_was_read,
                   &read_needed_info.header.p_src,
                   &read_needed_info.header.num_bytes,
                   &read_needed_info.header.p_src_aux,
                   &read_needed_info.header.num_bytes_aux);

    /* We should not get an error unless we are out of sync */
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* if current period data is not fully delivered then maintain state to COP_WDWR*/
    if(m_is_cop_triggered == XTRUE)
    {
        XDEBUG_TRACE1_0("[multiperiod_dbg:] Set buffering state to COP_WDWR because period data is not fully delivered");
        PumpingFsmSetState(E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ);
    }
    else
    {    /* change state to wait for data to be read */
        PumpingFsmSetState(E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ);
    }

    XDEBUG_TRACE3_7("pushing: %i from %i and (aux) %i from %i, "
                    "packet number is (%i,%i) already pushed %d",
                    read_needed_info.header.num_bytes,
                    read_needed_info.header.p_src,
                    read_needed_info.header.num_bytes_aux,
                    read_needed_info.header.p_src_aux,
                    XI64Hi(&read_needed_info.header.first_packet_number),
                    XI64Low(&read_needed_info.header.first_packet_number),
                    m_bytes_waiting_data_was_read);

    XDEBUG_TRACE3_2("-MS_DEMUX_BUFFER- Current buffer level is %d percent."
                    " pushing %d percent",
                    m_buffer->GetSize() * 100 /
                    m_buffer->GetCapacity(),
                    (read_needed_info.header.num_bytes +
                    read_needed_info.header.num_bytes_aux) * 100 /
                    m_buffer->GetCapacity());

    if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentVideo)
    {
        ms_video_buffer.currentUsage = m_buffer->GetSize();
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentAudio)
    {
        ms_audio_buffer.currentUsage = m_buffer->GetSize();
    }
    else if(m_buffer->GetCapacity() == UserSpaceBufferSizeUserContentSubtitles)
    {
        ms_subtitle_buffer.currentUsage = m_buffer->GetSize();
    }

    if(XTRUE == IS_SECURE(m_p_item))
    {
        /*
        GetReadPointers() returns
        1. pointer to list of packets in read_needed_info.header.p_src.
        it denotes pointer to start of packet being pushed to destination
        2. no of packets in read_needed_info.header.num_bytes
        it denotes no of packets pushed to destination
        */
        read_needed_info.header.p_packet = (PACKET_DESC *)read_needed_info.header.p_src;
        read_needed_info.header.no_of_packet = read_needed_info.header.num_bytes;

        /*
        1.reset  p_src pointer to NULL
        2. num_bytes = actual no of bytes corresponding to no of frames being pushed
        used for updating m_bytes_waiting_data_was_read below
        */
        read_needed_info.header.p_src = NULL;
        read_needed_info.header.num_bytes = content_and_garbage_bytes;
    }

    /* mark these bytes as pushed */
    m_bytes_waiting_data_was_read +=
    read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux;

    /* Update number of bytes pushed to client */
    XDEBUG_TRACE1_2("PushData - num bytes pushed to client is %d m_buffer_size=%u",
            m_bytes_waiting_data_was_read,m_buffer_size);

    /*
       decide whether all data must be consume or not.
       Consume all in dvb, even if there's another chunk till end
       of frame. This is used in demux input only, irrelevant..
     */
    if (read_needed_info.header.is_end_of_file
    ||
    ((read_needed_info.header.is_end_of_key_frame ||
      read_needed_info.header.is_dvb_i_frame) &&
     m_is_i_frame_mode)
    ||
    discontinuity_follows)
    {
        read_needed_info.should_consume_all_data = XTRUE;
    }
    else
    {
        read_needed_info.should_consume_all_data = XFALSE;
    }

    /* Sanity check */
    MS_ASSERT(
    (read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux) > 0u);

    /* reset streaming monitor timer */
    SetStreamingMonitorTimer(true);

    /* push the chunk */
    m_p_attached_dest_push->ReadNeeded(this, &read_needed_info);
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::ResumeBuffering()
/*!<
  \Description: Resumes the pulling into the buffer after halt or after
  data was read from the buffer. Note the the pulling 2 buffer fsm will
  initiate read into buffer only in the buffer level is below the pull threshold.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResumeBuffering");

    XDEBUG_TRACE3_0("");

    /*
      if below threshold or if the stream refresh request is in progress- intiate read requests.
      Otherwise switch to buffer filled state.
      m_refresh_stream_in_progress - there might be a scenario wherein either the video/audio data
      is flushed off and the read request still should be triggered even though either of the buffer
      is above the thresholde.
      e.g.in case of audio language change the audio data will be flushed but the
      video buffer might have data more than the threshold in which case the video read should
      still be triggered so that an actual read request is triggered to the cleint.
    */
    if( (IsBufferBelowThreshold()) || (m_refresh_stream_in_progress == XTRUE))
    {
        /* Change state */
        BufferingFsmSetState(E_BP_BUFFERING_ST_WAITING_READ_DONE);
        RequestMaximumRead();
    }
    else
    {
        /*
        Switch to buffer filled state.
        */
        BufferingFsmSetState(E_BP_BUFFERING_ST_BUFFER_FILLED);
    }
}

/*---------------------------------------------------------------------------*/
XBOOL BUFFERPUMP_FILTER::IsBufferBelowThreshold()
/*!<
  \Description: Checks if the buffer is below threshold.
  In smooth playback, the buffer is below threshold if the number of bytes in
  the buffer is below a certain precentage of the buffer capacity.
  In i-frames playback, the buffer is below threshold if the number of buffered
  i-frames is below a certain number.
  \Returns: True if the buffer is below threshold; Otherwise false.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsBufferBelowThreshold");

    MS_STATUS     ms_status = MS_STATUS_OK;
    XULONG        size;
    XULONG        capacity;
    XBOOL         below_threshold = XFALSE;

    XDEBUG_TRACE3_0("IN");

    size = m_buffer->GetSize();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    capacity = m_buffer->GetCapacity();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if(IS_SECURE(m_p_item))
    {
        XDEBUG_TRACE2_4("-MS_DEMUX_BUFFER- Buffer level=%d, buffer capacity=%d,"
                        " min buffer level=%d percent"
                        ", current level=%d percent",
                        size, capacity, BufferingSVPMinBufferLevelPercentage,
                        (size*100)/capacity);

        /*
         * in smooth mode - buffer is below threshold if we are below the
         * low threshold percentage.
         */
        if (size < ((capacity*(XULONG)BufferingSVPMinBufferLevelPercentage)/100u))
        {
            below_threshold = XTRUE;
        }
    }
    else
    {
        XDEBUG_TRACE2_4("-MS_DEMUX_BUFFER- Buffer level=%d, buffer capacity=%d,"
                        " min buffer level=%d percent"
                        ", current level=%d percent",
                        size, capacity, BufferingMinBufferLevelPercentage,
                        (size*100)/capacity);

        /*
         * in smooth mode - buffer is below threshold if we are below the
         * low threshold percentage.
         */
        if (size < ((capacity*(XULONG)BufferingMinBufferLevelPercentage)/100u))
        {
            below_threshold = XTRUE;
        }
    }

    /*
       check the num and max chunks in the hfifo.
       Return below_threshold=XTRUE only if there is also more
       space in the hfifo
    */
    if (m_header_fifo.IsFull())
    {
        below_threshold = XFALSE;
    }

    /*
       in i-frames mode - we are below threshold if we do not have
       enough i-frames buffered. The number of i-frames to buffer
       is defined in the config manager.

       In addition, consider the buffer threshold and hfifo limit.
       It shall have no effect in i-frames, and necessary in dvb i-frames.
    */
    /* in smooth rewind: use the regular buffer threshold. */
    if (m_is_i_frame_mode == XTRUE)
    {
        XDEBUG_TRACE3_1("num headers with EOKF: %d",
                m_header_fifo.GetNumHeadersWithEndOfKeyFrame());
        if( (m_header_fifo.GetNumHeadersWithEndOfKeyFrame() >=
                        NumIFramesToBuffer) ||
                /* If we've received a step command and we have an I-frame then
                 * we push it. */
                (m_step_command_pending &&
                 (m_header_fifo.GetNumHeadersWithEndOfKeyFrame() > 0)) )
        {
            below_threshold = XFALSE;
        }
    }

XDEBUG_EXIT_POINT:

    XDEBUG_TRACE3_1("returning %s", XBOOL_TO_STRING(below_threshold));
    return below_threshold;
}

/*---------------------------------------------------------------------------*/
void  BUFFERPUMP_FILTER::GetMaximumReadSizes(SRC_PULL_READ_INFO *p_read_info)
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetMaximumReadSizes");

    /* Get the free space in the buffer */
    m_buffer->GetWritePointers(&p_read_info->max_bytes,
                  &p_read_info->p_dest,
                  &p_read_info->max_bytes_aux,
                  &p_read_info->p_dest_aux);

    XDEBUG_TRACE3_4("free space is %d at %p and %d at %p",
            p_read_info->max_bytes,
            p_read_info->p_dest,
            p_read_info->max_bytes_aux,
            p_read_info->p_dest_aux);

    /* request to read as much data as possible */
    p_read_info->num_bytes = p_read_info->max_bytes + p_read_info->max_bytes_aux;

    if(XFALSE == IS_SECURE(m_p_item))
    {
        /* Secure mode delivery is frame bound and shall not use this change */
        MS_ASSERT(m_source_quantum_size != 0u);

        /* limit to the source quantum size */
        p_read_info->num_bytes -= p_read_info->num_bytes % m_source_quantum_size;
    }

    XDEBUG_ASSERT(m_max_read_recommended_bytes > 0);

    if (p_read_info->num_bytes >= m_max_read_recommended_bytes)//we have more than max recomended
    {
        XDEBUG_TRACE2_2("would like to read %d  , max recommended is %d, reducing byte amount to read",
                p_read_info->num_bytes ,
                m_max_read_recommended_bytes );

        if(XFALSE == IS_SECURE(m_p_item))
        {
           /*
           In Secure mode, we are not using max_bytes and max_bytes_aux fields for pulling data.
           Instead using p_read_info->num_bytes to pull data from source.
           */
        if (p_read_info->max_bytes >= m_max_read_recommended_bytes)//not use aux
        {
            XDEBUG_TRACE2_0("no need to use aux pointer - regular pointer points to enough data");
            p_read_info->max_bytes = m_max_read_recommended_bytes;
            p_read_info->max_bytes_aux = 0;
        }
        else //we need to use aux
        {
            XDEBUG_TRACE2_0("using aux pointer");
            p_read_info->max_bytes_aux = m_max_read_recommended_bytes - p_read_info->max_bytes;
        }
    }

    p_read_info->num_bytes = m_max_read_recommended_bytes;

    XDEBUG_TRACE2_4("read info after change: free space is %d at %p and %d at %p",
            p_read_info->max_bytes,
            p_read_info->p_dest,
            p_read_info->max_bytes_aux,
            p_read_info->p_dest_aux);
    }
    else /* we have less than recommended  max(p_read_info->num_bytes < m_max_read_recommended_bytes) */
    {
        XDEBUG_TRACE2_2("would like to read %d, less than max recommended = %d, dont need to update read_info",
                p_read_info->num_bytes ,
                m_max_read_recommended_bytes );
    }

    XDEBUG_TRACE2_1("new total request %d",
            p_read_info->num_bytes);
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::RequestMaximumRead()
/*!<
  \Description: Intiates a read cycle into the buffer.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestMaximumRead");

    SRC_PULL_READ_INFO read_info;

    GetMaximumReadSizes(&read_info);

    /* Issue the request */
    m_p_attached_src_pull->Read(this, &read_info);

    XDEBUG_TRACE3_0("Read request issued");
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::CalculateDestAlignment()
/*!<
  \Description: calculates the desired dest alignment and quantum size
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateDestAlignment");
    DEST_QUERY dest_query;

    /* get the destination required alignment */
    dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
    m_p_attached_dest_push->QueryProp(this, &dest_query);

    if((dest_query.data.read_requirements_data.alignment_bytes == 0u) &&
       (dest_query.data.read_requirements_data.quantum_size_bytes == 0u))
    {
        /* make sure we are calculating the dest alignment only after
           it was updated in dest. (e.g. in open recording file callback) */
        MS_ASSERT_ZERO("alignment and quantum size of src weren't set");
    }

    /*
       since the destination also needs to receive whole packets
       the required alignment for each push is actually the lcm of the
       required alignment in bytes and the packet size in bytes
    */
    m_push_required_alignment =
    dest_query.data.read_requirements_data.alignment_bytes;
    /* Shali , many casts , there is no information lose ,
       I can change prototype of MSUTILS to receive and return XULONG . this is TBD. */
    m_push_quantum_size =
    (XULONG)MSUTILS::Lcm((unsigned int)dest_query.data.read_requirements_data.alignment_bytes,
            (unsigned int)dest_query.data.read_requirements_data.quantum_size_bytes);

    XDEBUG_TRACE3_2("push_required_alignment is: %d, push_quantum_size=%d",
            m_push_required_alignment,
            m_push_quantum_size);

    MS_ASSERT((m_buffer->GetCapacity() % m_push_quantum_size) == 0u);
    return;
}

/*---------------------------------------------------------------------------*/
XBOOL BUFFERPUMP_FILTER::IsAudioOnlyFile()
{
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_AUDIO_ONLY_FILE;
    RaiseQueryReply(&query,&reply);

    return reply.u.item_var.var.u.is_audio_only_file.result;
}

/*---------------------------------------------------------------------------*/
unsigned int BUFFERPUMP_FILTER::GetAtomicUnitSize()
/*!<
  \Description: returns the size of the indivisible unit for this streaming.
  \Returns: the size of the indivisible unit for this streaming.
  Usually  atomic unit size is the transfer packet size (188/130).
  In data files, there is no undivisable unit, as any amount is ok, so the atomic
  unit size is 1.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetAtomicUnitSize");
    unsigned int  atomic_unit_size = 0;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_DATA_FILE;
    RaiseQueryReply(&query,&reply);

    XDEBUG_TRACE2_1("is_data_file=%s",
            XBOOL_TO_STRING(reply.u.item_var.var.u.is_data_file.result));

    if (reply.u.item_var.var.u.is_data_file.result == XTRUE ||
        m_is_non_ts_playback == XTRUE)
    {
        /* in data file, basic unit is 1 (i.e. no undivisable unit, any amount
           is ok */
        atomic_unit_size = 1;
    }
    else
    {
        query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
        query.u.item_var.type = E_ITEM_VAR_TYPE_PACKET_SIZE;
        RaiseQueryReply(&query,&reply);

        atomic_unit_size = reply.u.item_var.var.u.packet_size.packet_size;
    }
    /* This assert can fail if file size was not set (E.g. - streaming data file
       but the argument data_file=true was omitted */
    if(atomic_unit_size == 0)
    {
        XDEBUG_ERR1_0("atomic unit size can not be calculated. Please check "
                  "input arguments: \"packet_size\" and/or \"data_file\"");
        NotifyError(MS_STATUS_ERROR);
    }
    return atomic_unit_size;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::TimerTickCallback(TIMER_EVENT event, void *p_timer_owner)
/*!<
  \Description: Occurs when the timer, which was set when we reached edge of
  file, raised a tick event. This would send an event to the FSM which
  will try to read more data from disk.
  \Parameters:
  \- event : The tick event that occured.
  \- p_timer_owner - pointer to this filter which was given to timer when
                     it was constructed.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimerTickCallback");
    BUFFERPUMP_FILTER   *p_bufferpump = (BUFFERPUMP_FILTER*)p_timer_owner;
    BUFFERPUMP_BUFFERING_EVENT buffering_event;

    /* sanity check */
    MS_ASSERT(p_bufferpump->m_is_read_retrial_needed == XTRUE);

    if (event == E_TIMER_EVENT_TICKED)
    {
        buffering_event.type = E_BP_BUFFERING_EV_TIMER_TICKED;
        p_bufferpump->BufferingFsm(&buffering_event);
    }
}

/*---------------------------------------------------------------------------*/
XBOOL BUFFERPUMP_FILTER::IsEOFCondition()
/*!<
  \Description: Checks if it is OK to raise EOF from buffering and pumping POV
  \*---------------------------------------------------------------------------*/
{
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_IS_AT_EOF;
    RaiseQueryReply(&query,&reply);

    /*
       Raise EOF only if:
       1. If did not yet raise EOF already
       2. buffering fsm already saw EOF.
       3. Pumping is on.
          [on mediashare we can also get EOF after transition so we allow the Ignore_underflows state as well]
          [on nonTs we can get EOF after NO_PUMP_UNDERFLOW_x states as well. e.g EOF after failed last seg. download ]
       4. Finished pumping all data
    */
    if ((!(reply.u.is_at_EOF.is_at_eof)) /* condition 1 */ &&
    ((m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ) ||
     (m_buffering_state == E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN) ||
     (m_buffering_state == E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN)) /*condition 2 */ &&
    ((m_pump_state == E_BP_PUMP_ST_ON_WAIT_FOR_DATA) ||
     (m_pump_state == E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ) ||
         (m_pump_state == E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE) ||
     (m_pump_state == E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA) ||
     (m_pump_state == E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA)) /* condition 3 */ &&
    (m_bytes_waiting_data_was_read == 0)) /* condition 4 */
    {
        return XTRUE;
    }

    /* otherwise return false */
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XBOOL BUFFERPUMP_FILTER::IsUnderflowCondition()
/*!<
  \Description: Checks if it is OK to raise Underflow
  \*---------------------------------------------------------------------------*/
{
    /*
       Raise Underflow only if:
       1. tracking_underflow flag is raised
       2. the time difference from the resume until now, is greater than the value from the config file.
          Only after this time we should raise underflow
       3. is not in i-frame trick-modes
       4. the time difference from the last recovery is more than 100msec
    */
    XDEBUG_DEFINE_FUNC_INFO("IsUnderflowCondition");
    XBOOL is_underflow = XFALSE;
    XULONG current_time = MS_PORT_GetTimeInMilli();
    XULONG time_diff = MSUTILS::CalcualateTimeDiff(m_last_underflow_recovered_event,current_time);
    XULONG time_diff_from_last_resume = MSUTILS::CalcualateTimeDiff(m_resume_after_halt_timestamp,current_time);
    XDEBUG_TRACE1_3("curent time is %u, last underflow recovered event is %u, time difference is %u",current_time,m_last_underflow_recovered_event,time_diff);
    XDEBUG_TRACE1_3("curent time is %u, last resume is %u, time difference is %u",current_time,m_resume_after_halt_timestamp,time_diff_from_last_resume);
    XDEBUG_TRACE1_1("time to ignore underflow is %lu",TimeToIgnoreUnderflow);

    if (m_is_tracking_underflow /* condition 1 */ &&
        (time_diff_from_last_resume >= TimeToIgnoreUnderflow ) /* condition 2 */  &&
    (!m_is_i_frame_mode)/* condition 3 */ &&
    (time_diff > MINIMAL_TIME_DIFF_BETWEEN_UNDERFLOWS_IN_MSEC)/* condition 4 */&&
    (m_buffering_state != E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ)&&
    (m_buffering_state != E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN) &&
       /* In Secure mode, Empty Queue suggest no frames/packets */
        (((XTRUE == IS_SECURE(m_p_item)) && (m_buffer->isQueueEmpty() == true )) || \
        ((XFALSE == IS_SECURE(m_p_item)) && (m_buffer->GetSize() == 0 ))))
    {
        XDEBUG_TRACE1_0("this is an underflow condition");
        is_underflow = XTRUE;
    }
    return is_underflow;
}

/* jobs */

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePrepareBufferForPlaybackJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK job
  \Parameters:
  \- job_id : ID of job - must be MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareBufferForPlaybackJob");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            DoPrepareBufferForPlaybackJob();
            break;

        case E_JOB_OPERATION_UNDO:

            /* destruct HFIFO and buffer manager */
            TerminateBufferGeneric();
            /* destruct read retrials timer */
            m_file_done_timer.~TIMER();

            NotifyJobUndone((uint32_t) MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK);
            break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::DoPrepareBufferForPlaybackJob()
/*!<
  \Description: Prepares for work with the buffer in case of playback
  1. construct timer for read retrials
  2. construct buffer manager and HFIFO
  3. Calculate alignment of destination
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoPrepareBufferForPlaybackJob");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* determines whether we push data by chunk size or by time.*/
    m_push_by_size = IsPlaybackPushBySize;

    /* Reset buffering state to HALTED if in error state */
    if ((m_buffering_state == E_BP_BUFFERING_ST_ERROR) ||
        (m_buffering_state == E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN))
    {
        XDEBUG_WARN1_0("Buffer in error state, reset to halted state");
        BufferingFsmSetState(E_BP_BUFFERING_ST_HALTED);
    }

    m_is_playback_connection = XTRUE;

    /* 1. update maximum number of bytes to push */
    /* KTAL: @note this is a temporary value. The real value is set during
       pumping, in CalculateRecommendedNumberOfBytesToPush(), and it depends on
       the stream components: audio only or A/V. */
    m_push_max_recommended_bytes =
    ((XULONG)MaxPacketsToPushInPlaybackBySize) * GetAtomicUnitSize();

    XDEBUG_TRACE1_2("m_push_max_recommended_bytes=%d, m_push_by_size=%s.",
            m_push_max_recommended_bytes,
            XBOOL_TO_STRING(m_push_by_size));

    XI64SetLong(&m_push_max_recommended_time64,
        0,
        (XULONG)MaxPacketsToPushInPlaybackByTime);

    XDEBUG_TRACE1_1("m_push_max_recommended_time=%d",
            MSUTILS::XI64Low(&m_push_max_recommended_time64));


    m_is_read_retrial_needed = XTRUE;
    m_file_done_timer.Construct(TimerTickCallback, this);

    /* Do the rest of the preparations:
       2. construct buffer manager and HFIFO
       3. Calculate alignment of destination
    */
    ms_status = PrepareBufferGeneric();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    NotifyJobDone(
        (uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK,
        ms_status);
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::HandlePrepareBufferForFileXferJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER job
  \Parameters:
  \- job_id : must be MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareBufferForFileXferJob");

    MS_ASSERT(job_id ==
          (uint32_t) MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            DoPrepareBufferForFileXferJob();
        break;

        case E_JOB_OPERATION_UNDO:
            UndoPrepareBufferForFileXferJob();
        break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}

void BUFFERPUMP_FILTER::HandleAllocateBufForPlaybackToNetworkJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER job
  \Parameters:
  \- job_id : must be MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAllocateBufForPlaybackToNetworkJob");
    MS_STATUS ms_status = MS_STATUS_OK;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;

    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT;
    RaiseQueryReply(&query,&reply);
    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_ALLOCATE_BUF_FOR_PLAYBACK_TO_NETWORK);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            if(!reply.u.item_var.var.u.is_horizontal_client.value)
            {
                ms_status = AllocateBufferForNetPlay();
                MS_ASSERT(ms_status == MS_STATUS_OK);
            }
            else
            {
    #ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
                ms_status =AllocateCMDBufferForNetPlay();
                MS_ASSERT(ms_status == MS_STATUS_OK);
    #endif
            }

            /* not audio only. usually 2048*188=385024 */
            m_smooth_push_threshold_in_bytes =
            ((XULONG)MaxPacketsToPushInPlaybackBySize) * GetAtomicUnitSize();

            query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
            query.u.item_var.type = E_ITEM_VAR_TYPE_HAS_AUDIO;
            RaiseQueryReply(&query,&reply);

            /* if has audio and does not have video - set audio only to true */
            if (reply.u.item_var.var.u.has_audio.result)
            {
                query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
                query.u.item_var.type = E_ITEM_VAR_TYPE_HAS_VIDEO;
                RaiseQueryReply(&query,&reply);
                if (!(reply.u.item_var.var.u.has_video.result))
                {
                    /* in audio only - set the threshold to a lower number */
                    m_smooth_push_threshold_in_bytes =
                    ((XULONG)MaxPacketsToPushInAudioOnlyPlayback) *
                    GetAtomicUnitSize();

                }
            }

            XDEBUG_TRACE1_1("Setting smooth_push_threshold to %d", m_smooth_push_threshold_in_bytes);
            NotifyJobDone((uint32_t)MS_JOB_ID_ALLOCATE_BUF_FOR_PLAYBACK_TO_NETWORK,
                  ms_status);
        break;

        case E_JOB_OPERATION_UNDO:
            FreeBufferForNetPlay();
            NotifyJobUndone((uint32_t)MS_JOB_ID_ALLOCATE_BUF_FOR_PLAYBACK_TO_NETWORK);
        break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}

void BUFFERPUMP_FILTER::HandleStartTrackingUnderflowsJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_START_TRACKING_UNDERFLOWS job
  \Parameters:
  \- job_id : must be MS_JOB_ID_START_TRACKING_UNDERFLOWS
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartTrackingUnderflowsJob");
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_START_TRACKING_UNDERFLOWS);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            /* raise flag */
            m_is_tracking_underflow = XTRUE;
            NotifyJobDone(job_id, ms_status);
        break;

        case E_JOB_OPERATION_UNDO:
            /* lower flag */
            m_is_tracking_underflow = XFALSE;
            NotifyJobUndone(job_id);
        break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::DoPrepareBufferForFileXferJob()
/*!<
  \Description: do all the necessary preparation for using buffer for file
  transfer
  1. memory allocation for the buffer
  2. calculate maximum number of bytes to push
  3. set no read retrials needed
  4. construct buffer manager and HFIFO
  5. Calculate destination alignment
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoPrepareBufferForFileXferJob");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN");

    /* 1. allocate user space buffer for file xfer */
    ms_status = AllocateBufferForFileXfer();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    m_is_playback_connection = XFALSE;

    /* 2. update push_max_recommended_bytes */
    m_push_max_recommended_bytes = (XULONG)MaxBytesToPushInFileXfer;
    XDEBUG_TRACE3_1("m_push_max_recommended_bytes=%d",
            m_push_max_recommended_bytes);

    /* 3. set no read retrials needed (src is not supposed to grow) */
    m_is_read_retrial_needed = XFALSE;

    /* 4. construct buffer manager and hfifo
       5. calculate dest alignment */
    ms_status = PrepareBufferGeneric();
    if(ms_status != MS_STATUS_OK)
    {
        /* in case of failure, free allocated memory */
        FreeBufferForFileXfer();
        XERR_GO(ms_status == MS_STATUS_OK); /* will always jump */
    }

    /* In PDL, we need to push content by size. Pushing by
       time is relevant for playbacks only */
    m_push_by_size  = XTRUE;

XDEBUG_EXIT_POINT:
    NotifyJobDone((uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER,
         ms_status);
}

/*---------------------------------------------------------------------------*/

void BUFFERPUMP_FILTER::PrepareBPToHorizontalSpeedTransitionJob(uint32_t        job_id,
                                JOB_OPERATION   operation,
                                void           *p_user_data)
/*!<
  \Description: prepares the filter for transition. the main thing is to cahnge the pumping state to
  \ a mediashare specific state that ignores underflows until we get data written to buffer event from the
  \ buffering FSM. we need this state sinc ein transition if we get start pumping, we can get an underflow before
  \ we get the data from the src filter. we want to prevent it.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareBPToHorizontalSpeedTransitionJob");
    XDEBUG_TRACE1_0("-IN-");
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_PREPARE_BP_TO_HORIZONTAL_SPEED_TRANSITION);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            /*change the state  */
            PumpingFsmSetState(E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA);
            NotifyJobDone(job_id, ms_status);
        break;
        case E_JOB_OPERATION_UNDO:
            NotifyJobUndone((uint32_t) MS_JOB_ID_PREPARE_BP_TO_HORIZONTAL_SPEED_TRANSITION);
        break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS BUFFERPUMP_FILTER::AllocateBufferForFileXfer()
/*!<
  \Description: allocates user space buffer for file transfer
  \Returns: MS_STATUS_OK or MS_STATUS_NO_MEMORY if memory allocation failed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateBufferForFileXfer");

    MS_STATUS ms_status = MS_STATUS_OK;
    char          *p_buffer;
    DEST_QUERY    dest_query;

    /* sanity check:
       check that src alignment boundary is as recorded during init.
       alignment is taken from dest - which is disk when this job exists */
    dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
    m_p_attached_dest_push->QueryProp(this, &dest_query);

    if (0 != (UserSpaceBufferAlignment % dest_query.data.read_requirements_data.alignment_bytes))
    {
        MS_ASSERT_ZERO("alignment is not as returned earlier by XTVFS");
        XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
    }

    XDEBUG_TRACE2_3("File Xfer Buffer: Allocate: %u. Use: %d. Alignment %d",
            CalculatedMaxBufferSizeFileXfer,
            UserSpaceBufferSizeFileXfer,
            UserSpaceBufferAlignment);

    /* Allocating buffer */
    m_p_allocated_memory =
    (char*) MEMORY_MGR::malloc (CalculatedMaxBufferSizeFileXfer);

    if(m_p_allocated_memory == XNULL)
    {
        MS_ASSERT_ZERO("Memory allocation failed for user space buffer.");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* Align buffer to XTVFS alignment boundary */
    /* the calculation is: (p_buffer + alignment_size) -
                           (p_buffer + alignment_size) % alignment_size
    */
#ifdef ENABLE_LP64_SUPPORT
    p_buffer = (char*)(((uintptr_t)m_p_allocated_memory + UserSpaceBufferAlignment) &
               ALIGNMENT_MASK(UserSpaceBufferAlignment));
#else
    p_buffer = (char*)(((XULONG)m_p_allocated_memory + UserSpaceBufferAlignment) &
               ALIGNMENT_MASK(UserSpaceBufferAlignment));
#endif

    XDEBUG_TRACE1_2("calling SetBuffer with p_buffer = 0x%X size = %d",
            p_buffer,
            UserSpaceBufferSizeFileXfer);

    m_buffer_size = UserSpaceBufferSizeFileXfer;
    /* Construct Buffer */
    m_buffer->SetBuffer(p_buffer,
               m_buffer_size);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BUFFERPUMP_FILTER::AllocateBufferForNetPlay()
/*!<
  \Description: allocates user space buffer for playback to network
  \Returns: MS_STATUS_OK or MS_STATUS_NO_MEMORY if memory allocation failed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateBufferForNetPlay");

    MS_STATUS ms_status = MS_STATUS_OK;
    char          *p_buffer;

    XDEBUG_TRACE2_3("NetPlay Buffer: Allocate: %u. Use: %d. Alignment %d",
        CalculatedBufferSizeNetPlay,
        UserSpaceBufferSizeFileXfer,
        UserSpaceBufferAlignment);

    /* Allocating buffer */
    m_p_allocated_memory =
    (char*) MEMORY_MGR::malloc (CalculatedBufferSizeNetPlay);

    if(m_p_allocated_memory == XNULL)
    {
        MS_ASSERT_ZERO("Memory allocation failed for user space buffer.");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* Align buffer to XTVFS alignment boundary */
    /* the calculation is: (p_buffer + alignment_size) -
                           (p_buffer + alignment_size) % alignment_size
    */
    p_buffer = (char*)(((XULONG)m_p_allocated_memory + UserSpaceBufferAlignment) &
               ALIGNMENT_MASK(UserSpaceBufferAlignment));

    XDEBUG_TRACE1_2("calling SetBuffer with p_buffer = 0x%X size = %d",
            p_buffer,
            UserSpaceBufferSizeFileXfer);

    m_buffer_size = UserSpaceBufferSizeFileXfer;
    /* Construct Buffer */
    m_buffer->SetBuffer(p_buffer,
               m_buffer_size);

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
MS_STATUS BUFFERPUMP_FILTER::AllocateCMDBufferForNetPlay()
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateCMDBufferForNetPlay");
    MS_STATUS ms_status = MS_STATUS_OK;
    uint32_t         tmp_cmd_buffer_offset;
    char          *p_buffer;

    CMDManager::alloc(&m_p_allocated_memory, &tmp_cmd_buffer_offset, &m_buffer_size);
    if (NULL == m_p_allocated_memory)
    {
        MS_ASSERT_ZERO("Failed to allocate a CMD buffer");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }
    else
    {
        XDEBUG_TRACE1_2("Allocated buffer at 0x%X size = %d", m_p_allocated_memory, m_buffer_size);
        ms_status = MS_STATUS_OK;
    }
    p_buffer = m_p_allocated_memory;

    /*  For the buffer allocated by CMD, buffer alignment needs to be checked, but whether this alignment will be CMD buffer alignment or
    disk sector size or both of them is to be checked is still being discussed and once concluded, code for the same is to be added here */

    m_buffer_size = ROUND_DOWN(m_buffer_size,m_source_quantum_size);
    XDEBUG_TRACE1_2("calling SetBuffer with p_buffer = 0x%X size = %d",
            p_buffer, m_buffer_size);
    m_buffer->SetBuffer(p_buffer,
               m_buffer_size);

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif

/*---------------------------------------------------------------------------*/
MS_STATUS BUFFERPUMP_FILTER::PrepareBufferGeneric()
/*!<
  \Description: Do the Generic Preparations for working with the buffer.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareBufferGeneric");

    MS_STATUS ms_status = MS_STATUS_OK;
    unsigned int atomic_unit_size = 0;
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;
    XULONG               max_read_size_percentage = 0;

    if(m_p_allocated_memory == NULL)
    {
        query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
        query.u.item_var.type = E_ITEM_VAR_TYPE_BUFFER;
        RaiseQueryReply(&query,&reply);

        if(reply.u.item_var.var.u.buffer.address == XNULL)
        {
            MS_ASSERT_ZERO("buffer was not allocated");
            XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
        }

        m_buffer_size = (XULONG)reply.u.item_var.var.u.buffer.size;
        /* Construct Buffer */
        m_buffer->SetBuffer(
            reply.u.item_var.var.u.buffer.address,
            m_buffer_size);
    }

    /* get the basic indivisible streaming unit */
    atomic_unit_size = GetAtomicUnitSize();

    /* initialize HFIFO */
    m_header_fifo.Empty();
    ms_status = m_header_fifo.InitPacketSize(atomic_unit_size);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Calculate dest alignment and quantum size */
    CalculateDestAlignment();

    /* when reading audio only file from net, the bitrate might be very low,
       so we want to read in small quantums to avoid waiting long time to have data in buffer */
    if(IsAudioOnlyFile() == XTRUE)
    {
        max_read_size_percentage = MaxReadSizeAudioOnlyPercentage;

        m_underflow_threshold_percentage = AudioOnlyRecoveryUnderflowThreashold;
        XDEBUG_TRACE1_2("audio only file. limit the read size percentage to %lu and set the undrflow threashold to %lu ",
                MaxReadSizeAudioOnlyPercentage,
                AudioOnlyRecoveryUnderflowThreashold);
    }
    else
    {
        if(m_xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
        {
            max_read_size_percentage = MaxReadSizePercentage;
        }
        else
        {
            max_read_size_percentage = 100;
        }
    }

    /* set the max read vlaue to the buffer size - in horizontal it will be updated to a lower value according to the CFG file */
    m_max_read_recommended_bytes = ROUND_DOWN((((max_read_size_percentage)*(m_buffer_size)) /(100)),MPEG_PACKET_SIZE) ;
    XDEBUG_TRACE1_3("After setting buffer ,max_read_size_percentage = %d buffer size %d , read recommended size is %d" ,
            max_read_size_percentage,
            reply.u.item_var.var.u.buffer.size,
            m_max_read_recommended_bytes);

XDEBUG_EXIT_POINT:
    return ms_status;
}

#ifdef ENABLE_STREAM_TO_NETWORK
void BUFFERPUMP_FILTER::GetDeviceParams(_out_ char      **p_p_address,
                    _out_ uint32_t  *p_size,_out_ DeviceInstance *p_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDeviceParams");
    DeviceInstance device_instance = CMDManager::GetDeviceInstance();
    *p_p_address      = m_p_allocated_memory;
    *p_size           = m_buffer_size;
    *p_device_instance    = device_instance;
}
#endif

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::TerminateBufferGeneric()
/*!<
  \Description: Undo the Generic Preparations for working with the buffer.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TerminateBufferGeneric");
    XDEBUG_TRACE3_0("IN");

    /* disable HFIFO */
    m_header_fifo.TermPacketSize();

    /* destruct buffer manager */
    m_buffer->~BUFFER_MGR();

    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::UndoPrepareBufferForFileXferJob()
/*!<
  \Description: frees memory allocated for the buffer
  \*---------------------------------------------------------------------------*/
{
    /* destruct HFIFO and buffer manager */
    TerminateBufferGeneric();

    /* free buffer memory */
    FreeBufferForFileXfer();
    NotifyJobUndone((uint32_t)MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER);
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::FreeBufferForFileXfer()
/*!<
  \Description: frees memory allocated for the file xfer buffer
  \*---------------------------------------------------------------------------*/
{
    MEMORY_MGR::free(m_p_allocated_memory);
    m_p_allocated_memory = (char*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::FreeBufferForNetPlay()
/*!<
  \Description: frees memory allocated for the net play buffer
  \*---------------------------------------------------------------------------*/
{
    QUERY_FROM_FILTER    query;
    REPLY_TO_FILTER      reply;
    query.type = E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR;
    query.u.item_var.type = E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT;
    RaiseQueryReply(&query,&reply);

    if(!reply.u.item_var.var.u.is_horizontal_client.value)
    {
        MEMORY_MGR::free(m_p_allocated_memory);
    }
    else
    {
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
       CMDManager::free(m_p_allocated_memory);
#endif
    }

    m_p_allocated_memory = (char*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/

void BUFFERPUMP_FILTER::HandleQuerySrcFilterQuantumJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleQuerySrcFilterQuantumJob");

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            DoQuerySrcFilterQuantumJob();
        break;

        case E_JOB_OPERATION_UNDO:
            NotifyJobUndone((uint32_t) MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE);
        break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}
/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::DoQuerySrcFilterQuantumJob()
/*!<
  \Description: Handles the preparation of this job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoQuerySrcFilterQuantumJob");

    SRC_PULL_QUERY query;

    XDEBUG_TRACE3_0("IN");

    /* get quantum size and make sure it can work with the given buffer. */
    query.tag = E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE;
    m_p_attached_src_pull->QueryProp(this, &query);

    m_source_quantum_size = query.data.quantum_data.num_bytes;

    NotifyJobDone(
        (uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE,
        MS_STATUS_OK);
}

/**
 * @brief Notifies the client that the operation is done
 * (for example start buffering)
 *
 * @param result The result of the operation
 *
 * @temporal synchronous, immediate
 */
void BUFFERPUMP_FILTER::NotifyOperationCompleted(MS_STATUS          result)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyOperationCompleted");

    /* store callback */
    BUFFERPUMP_OPERATION_DONE_CALLBACK callback =
    m_current_operation_callback;

    /* clean callback from p_this so that it can be used for new request */
    m_current_operation_callback = NULL;

    /* return callback */
    if(callback !=NULL)
    {
        callback (m_p_current_operation_user_data, result);
    }
    else
    {
        XDEBUG_TRACE1_0("No Callback registered");
    }
}

/*---------------------------------------------------------------------------*/
void BUFFERPUMP_FILTER::StreamingMonitorTimerTickCallback(TIMER_EVENT event, void *p_timer_owner)
/*!<
  \Description: Occurs when timer ticked. print error and notify item.
  \Parameters:
  \- event : The tick event that occured.
  \- p_timer_owner - pointer to this filter which was given to timer when
                     it was constructed.
             \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StreamingMonitorTimerTickCallback");
    BUFFERPUMP_FILTER   *p_bufferpump = (BUFFERPUMP_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {
        XDEBUG_TRACE1_0("-STREAMING_MONITOR- timer ticked");
        p_bufferpump->HandleStreamingMonitorTimerTickCallback();
    }
    return;
}

void BUFFERPUMP_FILTER::HandleStreamingMonitorTimerTickCallback()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStreamingMonitorTimerTickCallback");
    ITEM_EVENT item_event;
    XULONG        size;
    XULONG        capacity;

    /* avoid race condition where timer is ticked after streaming was stopped/paused (if both actions are waiting in the Q) */
    if ((m_streaming_monitor.is_streaming_paused == false) && !IsBufferingFSMHalted() && !IsPumpingFSMHalted())
    {
        XDEBUG_ERR1_3("-STREAMING_MONITOR- : Steaming is inactivated for %d ms. buffering state = %s, pumping state = %s.",
                  StreamingInactivityTimeout,
                  BPBufferingFsmStateToString(m_buffering_state), BPPumpingFsmStateToString(m_pump_state));

        size = m_buffer->GetSize();
        capacity = m_buffer->GetCapacity();
        XDEBUG_WARN1_6("-STREAMING_MONITOR- m_is_end_of_file = %d, m_speed = %d. Buffer level=%d, buffer capacity=%d,"
                   " m_underflow_threshold_percentage=%d percent, current level=%d percent",
                   m_is_end_of_file, m_speed, size, capacity, m_underflow_threshold_percentage,
                   (size*100)/capacity);

        item_event.type = E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY;
        NotifyEvent(&item_event);
    }
    return;
}

void BUFFERPUMP_FILTER::ActivateStreamingMonitor(bool is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("ActivateStreamingMonitor");
    bool should_do_operation;

    should_do_operation = (!IsBufferingFSMHalted() && !IsPumpingFSMHalted() && (m_streaming_monitor.is_streaming_paused == false));

    if (is_do)
    {
        if (should_do_operation == true)
        {
            XDEBUG_TRACE1_0("-STREAMING_MONITOR- activate");
            SetStreamingMonitorTimer(true);
        }
        else
        {
            XDEBUG_TRACE1_0("-STREAMING_MONITOR- ignoring activate as buffering/pumping is still halted or speed is 0");
        }
    }
    else /* undo */
    {
        if (should_do_operation == false) /* = should undo operation */
        {
            XDEBUG_TRACE2_0("-STREAMING_MONITOR- inactivate");
            SetStreamingMonitorTimer(false);
        }
        else
        {
            XDEBUG_TRACE1_0("-STREAMING_MONITOR- ignoring inactivate as there is still buffering and pumping (speed != 0)");
        }
    }
}

void BUFFERPUMP_FILTER::UpdateStreamingMonitor(XLONG old_speed, XLONG new_speed)
{
    /* pause - inactivate monitor */
    if ((old_speed != 0) && (new_speed == 0))
    {
        m_streaming_monitor.is_streaming_paused = true;
        ActivateStreamingMonitor(false);
    }
    /* resume - activate monitor */
    else if ((old_speed == 0) && (new_speed != 0))
    {
        m_streaming_monitor.is_streaming_paused = false;
        ActivateStreamingMonitor(true);
    }
    else
    {
        /* just to suppress MISRA warning */
    }
}

void BUFFERPUMP_FILTER::SetStreamingMonitorTimer(bool is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("SetStreamingMonitorTimer");

    if (is_do)
    {
        if (m_streaming_monitor.timer.IsSet())
        {
            XDEBUG_TRACE2_0("-STREAMING_MONITOR- reset timer");
            m_streaming_monitor.timer.Cancel();
        }
        else
        {
            XDEBUG_TRACE2_0("-STREAMING_MONITOR- set timer");
        }
        m_streaming_monitor.timer.Set(StreamingInactivityTimeout);
    }
    else /* undo */
    {
        if (m_streaming_monitor.timer.IsSet())
        {
            XDEBUG_TRACE2_0("-STREAMING_MONITOR- cancel timer");
            m_streaming_monitor.timer.Cancel();
        }
        else
        {
            XDEBUG_TRACE2_0("-STREAMING_MONITOR- timer was already canceled");
        }
    }
}

/*---------------------------------------------------------------------------*/

void BUFFERPUMP_FILTER::DoHandleJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoHandleJob");
    XDEBUG_TRACE1_0("In");

    switch (job_id)
    {
        case MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER:
            HandlePrepareBufferForFileXferJob(job_id, operation, p_user_data);
        break;
        case MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_PLAYBACK:
            HandlePrepareBufferForPlaybackJob(job_id, operation, p_user_data);
        break;
        case MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE:
            HandleQuerySrcFilterQuantumJob(job_id, operation, p_user_data);
        break;
        case MS_JOB_ID_ALLOCATE_BUF_FOR_PLAYBACK_TO_NETWORK:
            HandleAllocateBufForPlaybackToNetworkJob(job_id, operation, p_user_data);
        break;
        case MS_JOB_ID_START_TRACKING_UNDERFLOWS:
            HandleStartTrackingUnderflowsJob(job_id, operation, p_user_data);
        break;
        case MS_JOB_ID_PREPARE_BP_TO_HORIZONTAL_SPEED_TRANSITION:
            PrepareBPToHorizontalSpeedTransitionJob(job_id, operation, p_user_data);
        break;
        default:
            XDEBUG_ASSERT_ZERO("Unexptected job");
        break;
    }
}

void BUFFERPUMP_FILTER::DoHandleAPICall(uint32_t        API_call_id,
                    SHARED_FILTER_API_OPERATION   operation,
                    void           *API_params)
{
    XDEBUG_DEFINE_FUNC_INFO("DoHandleAPICall");
    XDEBUG_TRACE1_0("In");
    BUFFERPUMP_API_PARAMS *bp_API_param = (BUFFERPUMP_API_PARAMS*)API_params;
    switch (API_call_id)
    {
        case E_BP_API_ID_CONTROL_BUFFERING:
            DoControlBuffering(bp_API_param->u.control_buffering.is_buffering_enabled,
                    bp_API_param->u.control_buffering.callback,
                    bp_API_param->u.control_buffering.p_user_data);
        break;
        case E_BP_API_ID_CONTROL_PUMPING:
            DoControlPumping(bp_API_param->u.control_pumping.is_pumping_enabled,
                    bp_API_param->u.control_pumping.callback,
                    bp_API_param->u.control_pumping.p_user_data);
        break;
        case E_BP_API_ID_INVALID:
        case E_BP_API_ID_LAST:
            XDEBUG_ASSERT_ZERO("Unexptected API");
        break;
    }
}

void BUFFERPUMP_FILTER::ResumePumpingAfterUpdatePidForUCContent()
/*!<
  \Description: Resume the pumping after succesfully update new period pid.
  This will be called only when new period has different order stream_info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResumePumpingAfterUpdatePidForUCContent");
    MS_MIL_DBG_0("[multiperiod_dbg:] ResumePumping once pid updated from core");

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    m_p_item->m_p_vid_buffer_pump->m_is_uc_resume_pumping_after_streamid_update = XFALSE;
#endif
}

void BUFFERPUMP_FILTER::DoNotHandleAPICall(uint32_t        API_call_id,
                    SHARED_FILTER_API_OPERATION   operation,
                    void           *API_params)
{
    XDEBUG_DEFINE_FUNC_INFO("DoNotHandleAPICall");
    BUFFERPUMP_API_PARAMS *bp_API_param = (BUFFERPUMP_API_PARAMS*)API_params;
    BUFFERPUMP_OPERATION_DONE_CALLBACK  callback = NULL;
    void*                               current_operation_user_data = NULL;

    XDEBUG_TRACE1_0("In");

    switch (API_call_id)
    {
        case E_BP_API_ID_CONTROL_BUFFERING:
            callback = bp_API_param->u.control_buffering.callback;
            current_operation_user_data = bp_API_param->u.control_buffering.p_user_data;
        break;
        case E_BP_API_ID_CONTROL_PUMPING:
            callback = bp_API_param->u.control_pumping.callback;
            current_operation_user_data  = bp_API_param->u.control_pumping.p_user_data;
        break;
        case E_BP_API_ID_INVALID:
        case E_BP_API_ID_LAST:
            XDEBUG_ASSERT_ZERO("Unexptected API");
        break;
    }

    if (m_current_operation_callback != NULL)
    {
        XDEBUG_ASSERT_ZERO("Buffer pump is already handling an operation Only one at a time allowed");
        callback(current_operation_user_data, MS_STATUS_ERROR);
    }
    else
    {
        callback(current_operation_user_data, MS_STATUS_OK);
    }
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *BUFFERPUMP_FILTER::BPPumpingFsmStateToString(
    _in_ BUFFERPUMP_PUMPING_FSM_STATE bufferpump_pumping_fsm_state)
/*!<
  \Description: returns a string representation of a BUFFERPUMP_PUMPING_FSM_STATE
  \Parameters:
  \- bufferpump_pumping_fsm_state : a BUFFERPUMP_PUMPING_FSM_STATE
  \Returns: a string matching the bufferpump_pumping_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BPPumpingFsmStateToString");

    switch(bufferpump_pumping_fsm_state)
    {
        case E_BP_PUMP_ST_INVALID:
            return "E_BP_PUMP_ST_INVALID";
        case E_BP_PUMP_ST_HALTED:
            return "E_BP_PUMP_ST_HALTED";
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
            return "E_BP_PUMP_ST_ON_WAIT_FOR_DATA";
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
            return "E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ";
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            return "E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE";
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
            return "E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA";
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
            return "E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ";
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
            return "E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA";
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
            return "E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ";
        case E_BP_PUMP_ST_HALTING:
            return "E_BP_PUMP_ST_HALTING";
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            return "E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA";
        case E_BP_PUMP_ST_ERROR:
            return "E_BP_PUMP_ST_ERROR";
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            return  "E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ";
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING :
            return "E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING";
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED :
            return "E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED";
        case E_BP_PUMP_ST_LAST:
            return "E_BP_PUMP_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid BUFFERPUMP_PUMPING_FSM_STATE to print");
    return "Illegal BUFFERPUMP_PUMPING_FSM_STATE";
}

/*---------------------------------------------------------------------------*/
const char *BUFFERPUMP_FILTER::BPBufferingFsmStateToString(
    _in_ BUFFERPUMP_BUFFERING_FSM_STATE bufferpump_buffering_fsm_state)
/*!<
  \Description: returns a string representation of a BUFFERPUMP_BUFFERING_FSM_STATE
  \Parameters:
  \- bufferpump_buffering_fsm_state : a BUFFERPUMP_BUFFERING_FSM_STATE
  \Returns: a string matching the bufferpump_buffering_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BPBufferingFsmStateToString");

    switch(bufferpump_buffering_fsm_state)
    {
        case E_BP_BUFFERING_ST_INVALID:
            return "E_BP_BUFFERING_ST_INVALID";
        case E_BP_BUFFERING_ST_HALTED:
            return "E_BP_BUFFERING_ST_HALTED";
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
            return "E_BP_BUFFERING_ST_WAITING_READ_DONE";
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
            return "E_BP_BUFFERING_ST_BUFFER_FILLED";
        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            return "E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED";
        case E_BP_BUFFERING_ST_HALTING:
            return "E_BP_BUFFERING_ST_HALTING";
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            return "E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN";
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
            return "E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ";
        case E_BP_BUFFERING_ST_ERROR:
            return "E_BP_BUFFERING_ST_ERROR";
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
            return "E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN";
        case E_BP_BUFFERING_ST_LAST:
            return "E_BP_BUFFERING_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid BUFFERPUMP_BUFFERING_FSM_STATE to print");
    return "Illegal BUFFERPUMP_BUFFERING_FSM_STATE";
}

/*---------------------------------------------------------------------------*/
const char *BUFFERPUMP_FILTER::BPPumpingFsmEventToString(
    _in_ BUFFERPUMP_PUMP_EV_TYPE bufferpump_pump_ev_type)
/*!<
  \Description: returns a string representation of a BUFFERPUMP_PUMP_EV_TYPE
  \Parameters:
  \- bufferpump_pump_ev_type : a BUFFERPUMP_PUMP_EV_TYPE
  \Returns: a string matching the bufferpump_pump_ev_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BPPumpingFsmEventToString");

    switch(bufferpump_pump_ev_type)
    {
        case E_BP_PUMP_EV_INVALID:
            return "E_BP_PUMP_EV_INVALID";
        case E_BP_PUMP_EV_HALT:
            return "E_BP_PUMP_EV_HALT";
        case E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD:
            return "E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD";
        case E_BP_PUMP_EV_RESUME_STREAMING:
            return "E_BP_PUMP_EV_RESUME_STREAMING";
        case E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED:
            return "E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED";
        case E_BP_PUMP_EV_DATA_WAS_READ:
            return "E_BP_PUMP_EV_DATA_WAS_READ";
        case E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER:
            return "E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER";
        case E_BP_PUMP_EV_FILE_CONSUMED:
            return "E_BP_PUMP_EV_FILE_CONSUMED";
        case E_BP_PUMP_EV_UNDERFLOW:
            return "E_BP_PUMP_EV_UNDERFLOW";
        case E_BP_PUMP_EV_SPEED_CHANGED:
            return "E_BP_PUMP_EV_SPEED_CHANGED";
        case E_BP_PUMP_EV_STEP_IFRAME:
            return "E_BP_PUMP_EV_STEP_IFRAME";
        case E_BP_PUMP_EV_FRAME_DECODED:
            return "E_BP_PUMP_EV_FRAME_DECODED";
        case E_BP_PUMP_EV_LAST:
            return "E_BP_PUMP_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid BUFFERPUMP_PUMP_EV_TYPE to print");
    return "Illegal BUFFERPUMP_PUMP_EV_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *BUFFERPUMP_FILTER::BPBufferingFsmEventToString(
    _in_ BUFFERPUMP_BUFFERING_EV_TYPE bufferpump_pull_disk_ev_type)
/*!<
  \Description: returns a string representation of a BUFFERPUMP_BUFFERING_EV_TYPE
  \Parameters:
  \- bufferpump_pull_disk_ev_type : a BUFFERPUMP_BUFFERING_EV_TYPE
  \Returns: a string matching the bufferpump_pull_disk_ev_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BPBufferingFsmEventToString");

    switch(bufferpump_pull_disk_ev_type)
    {
        case E_BP_BUFFERING_EV_INVALID:
            return "E_BP_BUFFERING_EV_INVALID";
        case E_BP_BUFFERING_EV_HALT:
            return "E_BP_BUFFERING_EV_HALT";
        case E_BP_BUFFERING_EV_RESUME_STREAMING:
            return "E_BP_BUFFERING_EV_RESUME_STREAMING";
        case E_BP_BUFFERING_EV_READ_DONE:
            return "E_BP_BUFFERING_EV_READ_DONE";
        case E_BP_BUFFERING_EV_DATA_READ_FROM_BUFFER:
            return "E_BP_BUFFERING_EV_DATA_READ_FROM_BUFFER";
        case E_BP_BUFFERING_EV_SPEED_CHANGED:
            return "E_BP_BUFFERING_EV_SPEED_CHANGED";
        case E_BP_BUFFERING_EV_TIMER_TICKED:
            return "E_BP_BUFFERING_EV_TIMER_TICKED";
        case E_BP_BUFFERING_EV_LAST:
            return "E_BP_BUFFERING_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid BUFFERPUMP_BUFFERING_EV_TYPE to print");
    return "Illegal BUFFERPUMP_BUFFERING_EV_TYPE";
}

const char* BUFFERPUMP_FILTER::MS_APIIDToString(uint32_t        API_call_id)
{

    switch (API_call_id)
    {
        case E_BP_API_ID_INVALID:
            return "E_BP_API_ID_INVALID";
        case E_BP_API_ID_CONTROL_BUFFERING:
            return "E_BP_API_ID_CONTROL_BUFFERING";
        case E_BP_API_ID_CONTROL_PUMPING:
            return "E_BP_API_ID_CONTROL_PUMPING";
        case E_BP_API_ID_LAST:
            return "E_BP_API_ID_LAST";
    }

    return "Illegal BP_API_ID";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*---------------------------------------------------------------------------*/
MS_BUFFER_PUMP_STATE BUFFERPUMP_FILTER::MapBufferPumpingStateToMSPumpingState(
    _in_ BUFFERPUMP_PUMPING_FSM_STATE pumping_fsm_state)
/*!<
  \Description: returns enum value of MS_BUFFER_PUMP_STATE
  \Parameters:
  \- pumping_fsm_state : a BUFFERPUMP_PUMPING_FSM_STATE
  \Returns: enum of MS_BUFFER_PUMP_STATE matching the pumping_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MapBufferPumpingStateToMSPumpingState");

    switch(pumping_fsm_state)
    {
        case E_BP_PUMP_ST_INVALID:
            return MS_BUFFER_PUMP_ST_INVALID;
        case E_BP_PUMP_ST_HALTED:
            return MS_BUFFER_PUMP_ST_HALTED;
        case E_BP_PUMP_ST_ON_WAIT_FOR_DATA:
            return MS_BUFFER_PUMP_ST_ON_WAIT_FOR_DATA;
        case E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ:
            return MS_BUFFER_PUMP_ST_ON_WAIT_DATA_WAS_READ;
        case E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            return MS_BUFFER_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE;
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
            return MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA;
        case E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
            return MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ;
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
            return MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA;
        case E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
            return MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ;
        case E_BP_PUMP_ST_HALTING:
            return MS_BUFFER_PUMP_ST_HALTING;
        case E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            return MS_BUFFER_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA;
        case E_BP_PUMP_ST_ERROR:
            return MS_BUFFER_PUMP_ST_ERROR;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            return  MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING :
            return MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTING;
        case E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED :
            return MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTED;
        case E_BP_PUMP_ST_LAST:
            return MS_BUFFER_PUMP_ST_LAST;
    }

    MS_ASSERT_ZERO("Invalid BUFFERPUMP_PUMPING_FSM_STATE to print");
    return MS_BUFFER_PUMP_ST_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_BUFFER_BUFFERING_STATE BUFFERPUMP_FILTER::MapBufferBufferingStateToMSBufferingState(
    _in_ BUFFERPUMP_BUFFERING_FSM_STATE buffering_fsm_state)
/*!<
  \Description: returns enum value of MS_BUFFER_BUFFERING_STATE
  \Parameters:
  \- buffering_fsm_state : a BUFFERPUMP_BUFFERING_FSM_STATE
  \Returns: enum of MS_BUFFER_BUFFERING_STATE matching the buffering_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MapBufferBufferingStateToMSBufferingState");

    switch(buffering_fsm_state)
    {
        case E_BP_BUFFERING_ST_INVALID:
            return MS_BUFFER_BUFFERING_ST_INVALID;
        case E_BP_BUFFERING_ST_HALTED:
            return MS_BUFFER_BUFFERING_ST_HALTED;
        case E_BP_BUFFERING_ST_WAITING_READ_DONE:
            return MS_BUFFER_BUFFERING_ST_WAITING_READ_DONE;
        case E_BP_BUFFERING_ST_BUFFER_FILLED:
            return MS_BUFFER_BUFFERING_ST_BUFFER_FILLED;
        case E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            return MS_BUFFER_BUFFERING_ST_MORE_THAN_ONE_PERIOD_HALTED;
        case E_BP_BUFFERING_ST_HALTING:
            return MS_BUFFER_BUFFERING_ST_HALTING;
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            return MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN;
        case E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
            return MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ;
        case E_BP_BUFFERING_ST_ERROR:
            return MS_BUFFER_BUFFERING_ST_ERROR;
        case E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
            return MS_BUFFER_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN;
        case E_BP_BUFFERING_ST_LAST:
            return MS_BUFFER_BUFFERING_ST_LAST;
    }

    MS_ASSERT_ZERO("Invalid BUFFERPUMP_BUFFERING_FSM_STATE to print");
    return MS_BUFFER_BUFFERING_ST_INVALID;
}

MS_STATUS BUFFERPUMP_FILTER::GetVideoBufferInfo(MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetVideoBufferInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_diag_info->video_buffer_size = ms_video_buffer.bufferSize;
    ms_diag_info->video_buffer_used = ms_video_buffer.currentUsage;
    ms_diag_info->video_buffer_buffering_state = ms_video_buffer.currentBufferingState;
    ms_diag_info->video_buffer_pump_state = ms_video_buffer.currentPumpingState;

    return ms_status;
}

MS_STATUS BUFFERPUMP_FILTER::GetAudioBufferInfo(MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetAudioBufferInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_diag_info->audio_buffer_size = ms_audio_buffer.bufferSize;
    ms_diag_info->audio_buffer_used = ms_audio_buffer.currentUsage;
    ms_diag_info->audio_buffer_buffering_state = ms_audio_buffer.currentBufferingState;
    ms_diag_info->audio_buffer_pump_state = ms_audio_buffer.currentPumpingState;

    return ms_status;
}

MS_STATUS BUFFERPUMP_FILTER::GetSubtitleBufferInfo(MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetSubtitleBufferInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_diag_info->subtitle_buffer_size = ms_subtitle_buffer.bufferSize;
    ms_diag_info->subtitle_buffer_used = ms_subtitle_buffer.currentUsage;
    ms_diag_info->subtitle_buffer_buffering_state = ms_subtitle_buffer.currentBufferingState;
    ms_diag_info->subtitle_buffer_pump_state = ms_subtitle_buffer.currentPumpingState;

    return ms_status;
}
