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

#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <stropts.h>
#include <string.h>

#include "clocksync.h"
#include "demuxcommon.h"
#include "demuxelementaryfilter.h"
#include "diag_log.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_control.h"
#include "captrans_itc.h"
#include "captrans_utils.h"
#include "captrans_input.h"
#include "captrans_input_if.h"
#include "captrans_monitor.h"
#include "mcm_common.h"
#include "svm_captrans_esdecode.h"

/* Sizes of various PES packet chunks that are to be parsed */
#define CAPTRANS_PES_HEADER_PKT_LEN_SIZE         6U          /* Size of PES header up to and including the packet data length field */
#define CAPTRANS_PES_ID_BLOCK_SIZE               7U          /* Size of PES header block containing start code, stream id, length & following byte */
#define CAPTRANS_PES_HEADER_PTS_BLOCK_SIZE      14U          /* Size of PES header block up to end of PTS bytes */

/* Offsets into the chunks where desired data items lie */
#define CAPTRANS_PES_PTS_FLAG_OFFSET             7U          /* Index of byte in PES header containing PTS/DTS flags */
#define CAPTRANS_PES_HEADER_LENGTH_OFFSET        8U          /* Index of byte in PES header where PES_header_data_length value lies */
#define CAPTRANS_PES_PTS_DATA_OFFSET             9U          /* Index of byte in PES header where PTS data starts */

/* IDs, masks, etc. from the relevant standards documents */
#define CAPTRANS_PES_PACKET_START_CODE_BD        0x000001bdU /* The start code of a PES packet with "private data" stream type */
#define CAPTRANS_PES_PACKET_START_CODE_BE        0x000001beU /* The start code of a PES packet with "padding data" stream type */
#define CAPTRANS_PES_MASK_TOP_2_BITS             0xC0U       /* 11000000 = mask top 2 bits of a byte */
#define CAPTRANS_PES_MANDATORY_1_0_PATTERN       0x80U       /* Top 2 bits of 7th byte of PES header must be 10 */
#define CAPTRANS_PES_PTS_FLAG_MASK               0x80U       /* 10000000 - indicates presence of PTS data in PES header */
#define CAPTRANS_PES_PRIVATE_STREAM_ID           0xbdU       /* Used both for DVB subs and VBI data, I think  */

#define CAPTRANS_PES_UNSYNCED_PARSE_LIMIT        0x01234567U /* If unsynced_parse_index reaches this large value then all is not well, so reset */

typedef struct
{
    uint32_t write_pos;
    ClockValue stc;
}CAPTRANS_STC_INCOMING;

static CAPTRANS_STC_INCOMING * captrans_stc_incoming = NULL;

/* if no memory, use this limited buffer */
static CAPTRANS_STC_INCOMING captrans_stc_incoming_static[3];


static int stc_in = 0;
static int stc_out = 0;

/* Define the CAPTRANS STC event handler table */
static CAPTRANS_EVENT_HANDLER CAPTRANS_STC_handler[] =
{
    {CAPTRANS_STC_EV_PES_DATA_AVAILABLE,     CAPTRANS_INPUT_DoDataAvailable, "CAPTRANS_STC_EV_PES_DATA_AVAILABLE"},

    {CAPTRANS_EV_TERMINATION,                NULL, "CAPTRANS_EV_TERMINATION"} /* terminate list */
};


SYSTEMUTIL_THR_Thread_t CAPTRANS_STC_ThreadId;

/* Signal status thread queue */
SYSTEMITC_API_QUEUE captrans_stc_queue;
SYSTEMITC_API_QUEUE* CAPTRANS_STC_QUEUE = &captrans_stc_queue;

static void * CAPTRANS_INPUT_STC_ThreadEntry(void * arg);

static SYSTEM_STATUS CAPTRANS_INPUT_ReadPesData(CAPTRANS_INPUT_EsDecode_JOB *job);

static SYSTEM_STATUS CAPTRANS_INPUT_AttemptSyncToPacketStream(CAPTRANS_INPUT_EsDecode_JOB *job);

static bool CAPTRANS_INPUT_CheckCandidatePacketStreams( const CAPTRANS_INPUT_EsDecode_JOB *job,
                                                        uint32_t found_index,
                                                        uint32_t next_index,
                                                        bool *sync_achieved,
                                                        uint32_t *candidate_start_pos);

static SYSTEM_STATUS CAPTRANS_INPUT_CreateCandidatePacketStream(const CAPTRANS_INPUT_EsDecode_JOB *job,
                                                                uint32_t found_index,
                                                                uint32_t next_index);

static SYSTEM_STATUS CAPTRANS_INPUT_RemoveAllCandidatePacketStreams(CAPTRANS_INPUT_EsDecode_JOB *job);

static void CAPTRANS_INPUT_FreeUnusedIncomingBufferSpace(CAPTRANS_INPUT_EsDecode_JOB *job);

static bool CAPTRANS_INPUT_ScanForPesIdBlock(   const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                uint32_t *parse_index,
                                                uint32_t end_index);

static bool CAPTRANS_INPUT_CheckIfPesIdBlock(   const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                uint32_t check_pos);

static void CAPTRANS_INPUT_ReadStreamIdAndDataLength(   const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                        uint32_t read_index,
                                                        uint8_t *stream_id,
                                                        uint16_t *data_length);

static void CAPTRANS_INPUT_RetrievePTS( const uint8_t *pts_in_ptr,
                                        uint8_t *pts_out_ptr);

static SYSTEM_STATUS CAPTRANS_INPUT_LinearisePacketData(CAPTRANS_INPUT_EsDecode_JOB *job,
                                                        uint32_t *packet_shm_index,
                                                        uint32_t packet_len);

static uint32_t CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(  const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                                    uint32_t parse_index);

static void CAPTRANS_INPUT_DecrementBytesToRead(size_t * total, size_t amount);

static int CAPTRANS_INPUT_ReadExactBytes(int fd, void *buf, size_t count);



static void CAPTRANS_AttemptPesProcessing(CAPTRANS_INPUT_EsDecode_JOB *control_job);
static void GetStcFromArray(const CAPTRANS_INPUT_EsDecode_JOB *control_job, ClockValue* pts);
static void CAPTRANS_INPUT_PutStcArray(const CAPTRANS_INPUT_EsDecode_JOB *job);
static void CAPTRANS_INPUT_PutPtsArray(const CAPTRANS_INPUT_EsDecode_JOB *job, ClockValue pts);


/*===========================================================================*/
/**  @brief Configures the elementary stream filter, whose path is given in the
  *  supplied CAPTRANS_INPUT_EsDecode_JOB, to receive pes packets. The tpid filter,
  *  whose id is supplied, must already have been configured with the correct
  *  tpid value by MPM.
  *
  *  As part of this process, a buffer size and threshold value are associated
  *  with the filter, and CAPTRANS also registers to receive DATA_DISCARDED and
  *  HIGH_THRESHOLD_CROSSED events from the filter.
  *
  *  @param[in] current_job - the job whose filter is to be configured
  *  @param[in] buffer_size - the size of buffer that the drivers should use
  *  @param[in] threshold - num bytes in driver buffer that trigger event
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_PARAMETER_ERROR if there is an error or
  *          inconsistency in a supplied parameter.
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  The tpid filter must have already been set with the correct tpid
  *  @post The elementary filter will have been configured for the reception of
  *        a pes data stream
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ConfigPesFilter(   CAPTRANS_INPUT_EsDecode_JOB *current_job,
                                                size_t buffer_size,
                                                size_t threshold)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    DemuxElementaryfilter filter_params;
    int rv = CAPTRANS_POSIX_ERROR;
    uint32_t urv = 0U;
    uint32_t event_mask = ((uint32_t)DEMUX_EVENT_HIGH_THRESHOLD_CROSSED | (uint32_t)DEMUX_EVENT_DATA_DISCARDED);

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ConfigPesFilter");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    current_job->es_filter_fd = OPEN(current_job->data_source.data_locator.pes_locator.es_filter_path, O_RDONLY, 0U);
    if (current_job->es_filter_fd == CAPTRANS_POSIX_ERROR)
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("open failed %s", current_job->data_source.data_locator.pes_locator.es_filter_path));
        status = CAPTRANS_STATUS_HARDWARE_ERROR;
    }
    else
    {
        rv = IOCTL_PV(current_job->es_filter_fd, DEMUX_SET_BUFFER_SIZE, &buffer_size);
        if (rv == CAPTRANS_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("DEMUX_SET_BUFFER_SIZE %i failed", buffer_size));
        }
        urv |= (uint32_t)rv;

        rv = IOCTL_PV(current_job->es_filter_fd, DEMUX_SET_HIGH_THRESHOLD, &threshold);
        if (rv == CAPTRANS_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("DEMUX_SET_HIGH_THRESHOLD %i failed", threshold));
        }
        urv |= (uint32_t)rv;

        rv = IOCTL_PUINT8_T(current_job->es_filter_fd, DEMUX_ATTACH_TPIDFILTER, (uint8_t*)&current_job->data_source.data_locator.pes_locator.tpid_filter_id);
        if (rv == CAPTRANS_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("attach tpid id 0x%x to es failed", current_job->data_source.data_locator.pes_locator.tpid_filter_id));
        }
        urv |= (uint32_t)rv;

        filter_params.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
        filter_params.streamType = 0x06U;
        filter_params.outputDevice.name = NULL;
        filter_params.outputDevice.length = 0U;

        rv = IOCTL_PV(current_job->es_filter_fd, DEMUX_ELEMENTARYFILTER_SET_FILTER, &filter_params);
        if (rv == CAPTRANS_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("DEMUX_ELEMENTARYFILTER_SET_FILTER failed"));
        }
        urv |= (uint32_t)rv;

        /*lint -save -e923    Authorised by S Taylor. See email attached to CQ196117 */
        rv = IOCTL_UINT32_T(current_job->es_filter_fd, DEMUX_SUBSCRIBE_EVENTS, event_mask);
        if (rv == CAPTRANS_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("DEMUX_SUBSCRIBE_EVENTS failed"));
        }
        urv |= (uint32_t)rv;
        /*lint -restore */

        /* Something went wrong along the way */
        if (urv != CAPTRANS_POSIX_OK)
        {
            status = CAPTRANS_STATUS_HARDWARE_ERROR;
            (void)CLOSE(current_job->es_filter_fd);
        }
        else
        {
            DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Configured ES filter id 0x%x", current_job->data_source.data_locator.pes_locator.tpid_filter_id));
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Starts the reception of the pes data stream on the elementary
  *  stream filter that is associated with the supplied CAPTRANS_INPUT_EsDecode_JOB.
  *  In addition, an event is posted to the CAPTRANS_INPUT_DEVMON_QUEUE to add the
  *  filter to the list of devices being polled.
  *
  *  @param[in] current_job - the job whose filter is to be started
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  The filter must have previously been configured
  *  @post Filtering on the pes data stream will have commenced
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_StartPesFilter(const CAPTRANS_INPUT_EsDecode_JOB *current_job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DEVMON_PL_ADD_MONITOR monitor_data;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_DEVMON_PL_ADD_MONITOR);
#else
    uint32_t l_size = sizeof(CAPTRANS_DEVMON_PL_ADD_MONITOR);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_StartPesFilter");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* Setup device poll */
    monitor_data.stream_handle = current_job->stream_handle;
    monitor_data.device_fd = current_job->es_filter_fd;
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(CAPTRANS_INPUT_DEVMON_QUEUE,
                                (uintptr_t)CAPTRANS_DEVMON_EV_ADD_MONITOR,
                                (void *)&monitor_data,
                                l_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(CAPTRANS_INPUT_DEVMON_QUEUE,
                                CAPTRANS_DEVMON_EV_ADD_MONITOR,
                                (void *)&monitor_data,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to send ITC message to DEVMON queue"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        if (IOCTL_PV(current_job->es_filter_fd,
                     DEMUX_START,
                     NULL) == CAPTRANS_POSIX_ERROR)
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to start filtering"));
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Stops the reception of the pes data stream on the elementary
  *  stream filter that is associated with the supplied CAPTRANS_INPUT_EsDecode_JOB.
  *  In addition, an event is posted to the CAPTRANS_INPUT_DEVMON_QUEUE to remove the
  *  filter from the list of devices being polled.
  *
  *  @param[in] current_job - the job whose filter is to be stopped
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  The filter must have previously been started
  *  @post Filtering on the pes data stream will have stopped
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_StopPesFilter(const CAPTRANS_INPUT_EsDecode_JOB *current_job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_DEVMON_PL_REMOVE_MONITOR monitor_data;
    int es_filter_fd = CAPTRANS_POSIX_ERROR;
    sem_t poll_sem;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_DEVMON_PL_REMOVE_MONITOR);
#else
    uint32_t l_size = sizeof(CAPTRANS_DEVMON_PL_REMOVE_MONITOR);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_StopPesFilter");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if (sem_init(&poll_sem, 0, 0U) == CAPTRANS_POSIX_OK)
    {
        monitor_data.stream_handle = current_job->stream_handle;
        monitor_data.p_poll_sem    = &poll_sem;

        /* Stop listening for events from es filter */
#ifdef ENABLE_LP64_SUPPORT
        if (SYSTEMITC_API_PostEvent(CAPTRANS_INPUT_DEVMON_QUEUE,
                                    (uintptr_t)CAPTRANS_DEVMON_EV_REMOVE_MONITOR,
                                    (uint8_t *)&monitor_data,
                                    l_size) != SYSTEMITC_OK)
#else
        if (SYSTEMITC_API_PostEvent(CAPTRANS_INPUT_DEVMON_QUEUE,
                                    CAPTRANS_DEVMON_EV_REMOVE_MONITOR,
                                    (uint8_t *)&monitor_data,
                                    l_size) != SYSTEMITC_OK)
#endif
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to send ITC message to DEVMON queue"));
        }
        else
        {
            es_filter_fd = current_job->es_filter_fd;

            /* Unlock jobs while pending on poll_sem */
            (void)CAPTRANS_INPUT_EsDecode_UnlockJobs();

            /* Wait until polling of es_filter has definitely stopped */
            status = CAPTRANS_UTILS_SemTimedWait(&poll_sem, CAPTRANS_SEM_TIMEOUT);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("CAPTRANS_UTILS_SemTimedWait failed for poll_sem"));
            }
            else
            {
                /* Stop the filter */
                if (CAPTRANS_POSIX_ERROR == IOCTL_PV(es_filter_fd, DEMUX_STOP, NULL))
                {
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to stop filtering"));
                }
                else
                {
                    status = CAPTRANS_STATUS_OK;
                }
            }

            /* Now lock jobs again */
            (void)CAPTRANS_INPUT_EsDecode_LockJobs();
        }

        if (sem_destroy(&poll_sem) != CAPTRANS_POSIX_OK)
        {
            DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to destroy poll_sem"));
        }
    }
    else
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to init poll_sem"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Closes the elementary stream filter that is associated with the
  *  supplied CAPTRANS_INPUT_EsDecode_JOB.
  *
  *  @param[in] current_job - the job whose filter is to be closed
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  The filter must have previously been configured
  *  @post The filter will have been closed
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ClosePesFilter(const CAPTRANS_INPUT_EsDecode_JOB *current_job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ClosePesFilter");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if(CAPTRANS_POSIX_ERROR != current_job->es_filter_fd)
    {
        if (CAPTRANS_POSIX_OK == CLOSE(current_job->es_filter_fd))
        {
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Handles a HIGH_THRESHOLD_CROSSED event from the pes filter. This
  *  indicates that data is available in the driver buffer to be read. This
  *  function reads that data then checks to see if we have received the data
  *  for a complete packet. If so, then the packet is sent off to a processing
  *  function that is dependent upon the type of caption data in the stream.
  *  The data is parsed in a loop until all complete packets have been
  *  processed.
  *
  *  @param[in] stream_handle - identifies the job for which pes data is ready
  *             to be read.
  *
  *  @post If one or more complete packets have been received, they will have
  *        been processed
  */
/*===========================================================================*/
void CAPTRANS_INPUT_HandlePesDataReady(uint32_t stream_handle)
{
    CAPTRANS_INPUT_EsDecode_JOB *job = NULL;
    CAPTRANS_STC_PL_PES_DATA_AVAILABLE pes_data_pl;
    bool reset_needed = false;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#else
    uint32_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_HandlePesDataReady");

    /* We currently rely upon the headend to keep up a steady data rate on this
    stream in order to continually trigger us to read and parse the incoming
    data. If this is not the case then we may need to implement a timer so that
    we return here at a given time after the last HIGH_THRESHOLD_CROSSED event
    to ensure that there are no stray bytes left in the driver buffer. */

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Data available for stream_handle 0x%x", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_INPUT_EsDecode_GetJobByHandle(stream_handle);

        if (job != NULL)
        {
            if (job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED)
            {
                if (CAPTRANS_INPUT_ReadPesData(job) != CAPTRANS_STATUS_OK)
                {
                    reset_needed = true;
                }
                else
                {
                    if (job->pes_sync_flag == false)
                    {
                        /* Flag will be set to true if fresh data results in sync */
                        if (CAPTRANS_INPUT_AttemptSyncToPacketStream(job) != CAPTRANS_STATUS_OK)
                        {
                            reset_needed = true;
                        }
                    }
                }
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("reset_needed 0x%x", reset_needed));

                if (reset_needed == true)
                {
                    CAPTRANS_INPUT_PerformPesReset(job);
                }
                else
                {
                    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("job->state 0x%x", job->state));
                    if ((job->pes_sync_flag == true) &&
                        (job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_DECODING))
                    {
                        ClockValue l_pts;

                        l_pts.low = 0U;
                        l_pts.high = CAPTRANS_NO_PTS_PRESENT;

                        /* Now process packet data - num_bytes always 0 as this is PES wrapped data */
                        pes_data_pl.stream_handle = stream_handle;
                        pes_data_pl.num_bytes = 0U;
                        pes_data_pl.pts = l_pts;
#ifdef ENABLE_LP64_SUPPORT
                        if (SYSTEMITC_API_PostEvent(CAPTRANS_STC_QUEUE,
                                                    (uintptr_t)CAPTRANS_STC_EV_PES_DATA_AVAILABLE,
                                                    (void *)&pes_data_pl,
                                                    l_size) != SYSTEMITC_OK)
#else
                        if (SYSTEMITC_API_PostEvent(CAPTRANS_STC_QUEUE,
                                                    CAPTRANS_STC_EV_PES_DATA_AVAILABLE,
                                                    (void *)&pes_data_pl,
                                                    l_size) != SYSTEMITC_OK)
#endif
                        {
                            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to post CAPTRANS_STC_EV_PES_DATA_AVAILABLE"));
                        }
                    }
                    else
                    {
                        /* Stream not synced yet or decoding is not enabled - just carry on storing data */
                        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream not synced yet or decoding is not enabled - just carry on storing data"));
                    }
                }
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Data ready when filtering is not active"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Control job not found for stream_handle 0x%x", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }

}


/*===========================================================================*/
/**  @brief Handles a DATA_DISCARDED event from the pes filter. This indicates
  *  that the driver buffer has overflowed. To recover from this event, CAPTRANS
  *  reads any remaining bytes currently in the driver buffer into the incoming
  *  buffer, then flushes the incoming buffer. Further actions depend upon the
  *  caption stream type:
  *
  *  @param[in] stream_handle - identifies the job for which data has been
  *             discarded.
  *
  *  @post The incoming data buffer for the specified job will have been
  *        flushed
  */
/*===========================================================================*/
void CAPTRANS_INPUT_HandlePesDataDiscarded(uint32_t stream_handle)
{
    CAPTRANS_INPUT_EsDecode_JOB *job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_HandlePesDataDiscarded");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Data discarded for stream_handle 0x%x", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_INPUT_EsDecode_GetJobByHandle(stream_handle);

        if (job != NULL)
        {
            if (job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED)
            {
                /* Flush the buffers and inform any clients */
                CAPTRANS_INPUT_PerformPesReset(job);
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Data discarded event when filtering is not active"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Control job not found for stream_handle 0x%x", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);

}

/**
 *
 * @brief Attempts to write the specified number of bytes from address
 * to the jobs incoming buffer.
 *
 * @param job[in] - control job to write the data for.
 * @param address[in] - source address of data for write.
 * @param num_bytes[in] - number of bytes to write.
 * @return - the number of bytes actually written which may be less than requested.
 */
uint32_t CAPTRANS_INPUT_WriteSubData(CAPTRANS_INPUT_EsDecode_JOB *job, uint8_t *address, uint32_t num_bytes, ClockValue pts)
{
    uint32_t free_space;
    uint32_t space_to_end_of_buffer;
    uint32_t bytes_to_write = 0U;
    CAPTRANS_STC_PL_PES_DATA_AVAILABLE pes_data_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#else
    uint32_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_WriteSubData");

    address = address;

    /* Calculate free space in circular buffer */
    space_to_end_of_buffer = (job->incoming.size - job->incoming.write_pos);

    free_space = CAPTRANS_UTILS_CalculateBufferFreeSpace(&(job->incoming));

    if (num_bytes > free_space)
    {
        bytes_to_write = free_space;
    }
    else
    {
        bytes_to_write = num_bytes;
    }

    if (bytes_to_write > 0U)
    {
        CAPTRANS_INPUT_PutPtsArray(job, pts);

        if (bytes_to_write > space_to_end_of_buffer)
        {
            /* Do two writes to cope with wraparound */
            CAPTRANS_MEMCPY(&(job->incoming.base[job->incoming.write_pos]), address, (size_t)space_to_end_of_buffer);
            CAPTRANS_MEMCPY(job->incoming.base, &address[space_to_end_of_buffer], (size_t)(bytes_to_write - space_to_end_of_buffer));
            job->incoming.write_pos = bytes_to_write - space_to_end_of_buffer;
        }
        else
        {
            /* Single write is ok */
            CAPTRANS_MEMCPY(&(job->incoming.base[job->incoming.write_pos]), (const uint8_t *)address, (size_t)bytes_to_write);
            if (bytes_to_write== space_to_end_of_buffer)
            {
                /* Special case where data reaches end of buffer */
                job->incoming.write_pos = 0U;
            }
            else
            {
                job->incoming.write_pos += bytes_to_write;
            }
        }

        /* Unset threshold crossed if we are now above the threshold */
        if (true == job->threshold_crossed)
        {
            uint32_t occupancy = (job->incoming.size - (free_space - bytes_to_write));

            if (occupancy >= job->low_threshold_level)
            {
                job->threshold_crossed = false;
            }
        }

        /* Retry sync if we have new data */
        if (job->pes_sync_flag == false)
        {
            /* Packets are not PES encoded so just assume sync */
            if (job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)
            {
                job->pes_sync_flag = true;
            }
            else
            {
                /* Flag will be set to true if fresh data results in sync */
                if (CAPTRANS_INPUT_AttemptSyncToPacketStream(job) != CAPTRANS_STATUS_OK)
                {
                    /* reset_needed = true;*/
                }
            }
        }

        /* If in sync send new data notification to PES processing code */
        if ((job->pes_sync_flag == true) &&
            (job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_DECODING))
        {
            /* Start processing packet data that has already arrived */
             pes_data_pl.stream_handle = job->stream_handle;
             pes_data_pl.num_bytes = 0U;
             pes_data_pl.pts = pts;

             if (job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)
             {
                 /* Set num of bytes only for CC_708 as it is not PES wrapped */
                 pes_data_pl.num_bytes = bytes_to_write;
             }
#ifdef ENABLE_LP64_SUPPORT
             if (SYSTEMITC_API_PostEvent(CAPTRANS_STC_QUEUE,
                                         (uintptr_t)CAPTRANS_STC_EV_PES_DATA_AVAILABLE,
                                         (void *)&pes_data_pl,
                                         l_size) != SYSTEMITC_OK)
#else
             if (SYSTEMITC_API_PostEvent(CAPTRANS_STC_QUEUE,
                                         CAPTRANS_STC_EV_PES_DATA_AVAILABLE,
                                         (void *)&pes_data_pl,
                                         l_size) != SYSTEMITC_OK)
#endif
             {
                 DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to post CAPTRANS_STC_EV_PES_DATA_AVAILABLE"));
             }
        }
    }

    return bytes_to_write;
}


/*===========================================================================*/
/**  @brief Examines the incoming data buffer of the supplied
  *  CAPTRANS_INPUT_EsDecode_JOB to see if it contains a complete pes packet. If it
  *  does, then several other parameters are extracted.
  *
  *  @param[in]  job - the job whose buffer is to be examined.
  *  @param[out] reset_needed - true if it can be be established that the data
  *              pointed to in the buffer is not a valid PES packet header.
  *  @param[out] subtitle_stream - true if the stream id is 0xbd, i.e. the
  *              packet contains subtitle data.
  *  @param[out] pts - the pts contained in the packet. Only valid if packet is
  *              complete.
  *  @param[out] packet_size - the size of the packet.
  *  @param[out] pes_header_length - the size of the PES header.
  *
  *  @return true if the job's incoming data buffer contains a complete packet
  *          with a valid header.
  *  @return false if it does not.
  */
/*===========================================================================*/
bool CAPTRANS_INPUT_CheckIfPacketComplete(  const CAPTRANS_INPUT_EsDecode_JOB *job,
                                            bool *reset_needed,
                                            bool *subtitle_stream,
                                            ClockValue *pts,
                                            uint32_t *packet_size,
                                            uint32_t *pes_header_length)
{
    bool     packet_complete = false;
    uint8_t  pts_byte[CAPTRANS_VBI_DATA_PTS_BYTE_ARRAY_SIZE];  /* byte 0 = LSB */
    uint8_t  packet_addr[CAPTRANS_PES_HEADER_PTS_BLOCK_SIZE];
    uint32_t unparsed_bytes;
    uint32_t bytes_to_end_of_buffer;
    uint16_t packet_data_length;
    uint8_t  stream_id;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_CheckIfPacketComplete");

    *reset_needed = false;
    *subtitle_stream = false;

    /* Calculate number of unparsed bytes */
    bytes_to_end_of_buffer = (job->incoming.size - job->incoming.read_pos);

    if (job->incoming.read_pos > job->incoming.write_pos)
    {
        unparsed_bytes = (bytes_to_end_of_buffer + job->incoming.write_pos);
    }
    else
    {
        unparsed_bytes = (job->incoming.write_pos - job->incoming.read_pos);
    }

    /* We must have at least a pes header's worth of bytes in order to proceed  */
    if (unparsed_bytes > CAPTRANS_PES_ID_BLOCK_SIZE)
    {
        /* Is the read pointer pointing at a new PES header? It should be! */
        if (CAPTRANS_INPUT_CheckIfPesIdBlock(&(job->incoming),
                                      job->incoming.read_pos) == true)
        {
            /* Extract the pertinent header info */
            CAPTRANS_INPUT_ReadStreamIdAndDataLength(   &(job->incoming),
                                                        job->incoming.read_pos,
                                                        &stream_id,
                                                        &packet_data_length);

            *packet_size = (uint32_t)packet_data_length + CAPTRANS_PES_HEADER_PKT_LEN_SIZE;

            if (stream_id == CAPTRANS_PES_PRIVATE_STREAM_ID)
            {
                *subtitle_stream = true;
            }
            else
            {
                /* Basic PES header with no extension for padding packets */
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Packet is padding"));
                *pes_header_length = CAPTRANS_PES_HEADER_PKT_LEN_SIZE;
            }

            /* Now check if we have the whole packet */
            if (unparsed_bytes >= ((uint32_t)packet_data_length + CAPTRANS_PES_HEADER_PKT_LEN_SIZE))
            {
                packet_complete = true;
                if(*subtitle_stream)
                {
                    /* Copy first 14 bytes to linear array to allow PTS checking */
                    CAPTRANS_UTILS_CopyCircBytesToLinear(   &(job->incoming),
                                                            job->incoming.read_pos,
                                                            &packet_addr[0U],
                                                            CAPTRANS_PES_HEADER_PTS_BLOCK_SIZE);
                    /* Total header length is 6 byte basic + 3 byte extension + length indicated in byte 8 (0 based) */
                    *pes_header_length = CAPTRANS_PES_PTS_DATA_OFFSET + (uint32_t)packet_addr[CAPTRANS_PES_HEADER_LENGTH_OFFSET];
                    /* Check if the PTS available bit is set in the header */
                    if (packet_addr[CAPTRANS_PES_PTS_FLAG_OFFSET] & CAPTRANS_PES_PTS_FLAG_MASK)
                    {
                        CAPTRANS_INPUT_RetrievePTS(&packet_addr[CAPTRANS_PES_PTS_DATA_OFFSET], pts_byte);

                        /* Copy from byte array to avoid possible endian confusion in conversion to uint32_t */
                        pts->low  = (uint32_t)pts_byte[0];
                        pts->low += (uint32_t)pts_byte[1] << 8;
                        pts->low += (uint32_t)pts_byte[2] << 16;
                        pts->low += (uint32_t)pts_byte[3] << 24;
                        pts->high = (uint32_t)pts_byte[4];
                    }
                    else
                    {
                        /* No PTS so set to 0 to force immediate handling */
                        pts->low  = 0U;
                        pts->high = CAPTRANS_NO_PTS_PRESENT;
                    }
                }
            }
            *packet_size -= *pes_header_length;
        }
        else
        {
            *reset_needed = true;
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Lost sync!"));
        }
    }

    return packet_complete;
}


/*===========================================================================*/
/**  @brief Processes a PES packet by first linearising it, if necessary, and
  *  then moving the incoming buffer read pointer past the end of the packet.
  *  Further processing is then optionally carried out if either vbi insertion
  *  or caption delivery is enabled.
  *
  *  @param[in]  job - the job whose buffer conatins the packet.
  *  @param[in]  packet_size - the size of the packet.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK if the linearisation fails.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ProcessPacket(CAPTRANS_INPUT_EsDecode_JOB *job, uint32_t packet_size, ClockValue pts)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t packet_shm_index;
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ProcessPacket");

    if (0U != packet_size)
    {
        packet_shm_index = job->input_buffer_res_size + job->incoming.read_pos;

        /* Check if packet wraps around */
        if ((packet_shm_index + packet_size) > (job->input_buffer_res_size + job->incoming.size))
        {
            /* Try to linearise the data using the reserved region if we can */
            status = CAPTRANS_INPUT_LinearisePacketData(job,
                                                        &packet_shm_index,
                                                        packet_size);
        }

        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("CAPTRANS_INPUT_LinearisePacketData status 0x%x", status));
        
        /* Move the incoming read_pos to the byte beyond the current packet */
        job->incoming.read_pos = ((packet_shm_index + packet_size) - job->input_buffer_res_size);

        /* Catch the instances where the current packet goes right to the end of the buffer */
        if (job->incoming.read_pos == job->incoming.size)
        {
            job->incoming.read_pos = 0U;
        }

        if (status == CAPTRANS_STATUS_OK)
        {
            DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("job->data_type 0x%x discard_mode %d delivery_enabled %d", job->data_type,job->discard_mode,job->delivery_enabled));
            if ((job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) &&
                    (job->discard_mode == true))
            {
                /* Just discard the PES packet */
            }
            else
            {
                if (job->delivery_enabled == true)
                {
                    CAPTRANS_INPUT_PostPacketToDecoder(job, packet_shm_index, packet_size, pts);
                }
            }
        }
    }
    return status;
}


/*===========================================================================*/
/**  @brief Flushes the incoming buffer of the supplied CAPTRANS_INPUT_EsDecode_JOB
  *  and informs the client(s) of the stream that a reset has occurred.
  *
  *  @param[in]  job - the job whose buffer is to be reset
  */
/*===========================================================================*/
void CAPTRANS_INPUT_PerformPesReset(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    uint32_t available_bytes;
    uint32_t bytes_to_read;
    uint32_t bytes_read = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_PerformPesReset");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* Reset incoming buffer pointers */
    job->incoming.read_pos = 0U;
    job->incoming.write_pos = 0U;

    CAPTRANS_INPUT_ResetStcArray();

    /* Reset syncing stuff */
    job->pes_sync_flag = false;
    job->unsynced_parse_index = 0U;
    if (job->candidate_list != NULL)
    {
        (void)CAPTRANS_FREE(job->candidate_list);
        job->candidate_list = NULL;
    }

    /* Find out how many bytes are available to be read from filter */
    if (IOCTL_PV(job->es_filter_fd,
              DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE,
              &available_bytes) != CAPTRANS_POSIX_ERROR)
    {
        while (bytes_read < available_bytes)
        {
            if (job->incoming.size > (available_bytes - bytes_read))
            {
                bytes_to_read = (available_bytes - bytes_read);
            }
            else
            {
                bytes_to_read = job->incoming.size;
            }

            /* Need somewhere to dump the driver data so just use the incoming buffer  */
            if (CAPTRANS_INPUT_ReadExactBytes(  job->es_filter_fd,
                                                (void *)job->incoming.base,
                                                (size_t)bytes_to_read) != CAPTRANS_POSIX_ERROR)
            {
                bytes_read += bytes_to_read;
            }
            else
            {
                break;
            }
        }
    }

    if (job->delivery_enabled == true)
    {
        CAPTRANS_INPUT_PostResetWarningToDecoder(job);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);
}


/*===========================================================================*/
/**  @brief Handles the reading of pes stream data from the elementary stream
  *  filter associated with the supplied CAPTRANS_INPUT_EsDecode_JOB. The function
  *  first checks how many bytes are available to be read from the drivers and
  *  how much space is available in the job's incoming buffer. If there is
  *  sufficient room in the buffer then the data is read in, taking care to
  *  handle any wraparound in the incoming buffer.
  *
  *  @param[in] current_job - the job for which to read data
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI device
  *          fails.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @post Any available data will have been read into the job's incoming data
  *        buffer
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_ReadPesData(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_HARDWARE_ERROR;
    size_t available_bytes;
    size_t free_space;
    size_t space_to_end_of_buffer;
    size_t bytes_to_read;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ReadPesData");

    /* Calculate free space in circular buffer */
    space_to_end_of_buffer = (size_t)(job->incoming.size - job->incoming.write_pos);

    free_space = (size_t)CAPTRANS_UTILS_CalculateBufferFreeSpace(&(job->incoming));

    CAPTRANS_INPUT_PutStcArray(job);

    if (free_space > 0U)
    {
        /* Find out how many bytes are available to be read from filter */
        if (IOCTL_PV(   job->es_filter_fd,
                        DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE,
                        &available_bytes) != CAPTRANS_POSIX_ERROR)
        {
            if (free_space < available_bytes)
            {
                bytes_to_read = free_space;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Free space %d less than available bytes %d", free_space, available_bytes));
            }
            else
            {
                bytes_to_read = available_bytes;
            }

            if (bytes_to_read > space_to_end_of_buffer)
            {
                /* Incoming data must wraparound in buffer */
                if (CAPTRANS_INPUT_ReadExactBytes(  job->es_filter_fd,
                                                    (void *)&(job->incoming.base[job->incoming.write_pos]),
                                                    space_to_end_of_buffer) != CAPTRANS_POSIX_ERROR)
                {
                    if (CAPTRANS_INPUT_ReadExactBytes(  job->es_filter_fd,
                                                        (void *)job->incoming.base,
                                                        bytes_to_read - space_to_end_of_buffer) != CAPTRANS_POSIX_ERROR)
                    {
                        /* Data read successfully in 2 chunks */
                        status = CAPTRANS_STATUS_OK;
                        job->incoming.write_pos = (uint32_t)(bytes_to_read - space_to_end_of_buffer);
                    }
                    else
                    {
                        job->incoming.write_pos = 0U;
                    }
                }
            }
            else
            {
                /* Incoming data fits linearly in buffer */
                if (CAPTRANS_INPUT_ReadExactBytes(  job->es_filter_fd,
                                                    (void *)&(job->incoming.base[job->incoming.write_pos]),
                                                    bytes_to_read) != CAPTRANS_POSIX_ERROR)
                {
                    /* Data read successfully - now adjust write pointer */
                    status = CAPTRANS_STATUS_OK;
                    if (bytes_to_read == space_to_end_of_buffer)
                    {
                        /* Special case where data reaches end of buffer */
                        job->incoming.write_pos = 0U;
                    }
                    else
                    {
                        job->incoming.write_pos += bytes_to_read;
                    }
                }
            }

            if (status == CAPTRANS_STATUS_OK)
            {
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Read %d bytes ok", bytes_to_read));
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to read %d bytes", bytes_to_read));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("ioctl DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE failed"));
        }
    }
    else
    {
        /* Incoming buffer full - caller should invoke buffer overflow procedures */
        status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Incoming buffer overflow!"));
    }

    return status;
}


/*===========================================================================*/
/**  @brief Checks data in the incoming buffer to see if a sequence of
  *  consecutive PES packets can be identified. If the sequence is long enough
  *  then it is deemed that synchronisation has been achieved. To do this,
  *  CAPTRANS maintains a list of candidate packet streams which hold details of
  *  potential packet headers. When sync is achieved, this is signalled to the
  *  calling function by setting the job's pes_sync_flag to true.
  *
  *  @param[in,out]  job - hosts the array of candidate packet streams.
  *
  *  @return CAPTRANS_STATUS_OK normally, whether sync is achieved or not.
  *  @return CAPTRANS_STATUS_NOT_OK if there is a serious error.
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_AttemptSyncToPacketStream(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t current_buffer_pos;
    uint32_t bytes_to_end_of_buffer = 0U;
    uint32_t unparsed_bytes = 0U;
    uint32_t end_of_data_index = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_AttemptSyncToPacketStream");

    /* Check if this is the start of a new syncing operation */
    if (job->candidate_list == NULL)
    {
        /* Sync parse_index 0 with start of circular buffer - eases
           conversion between index and address later on */
        job->unsynced_parse_index = job->incoming.read_pos;

        /* Allocate array of candidates */
        job->candidate_list = CAPTRANS_ALLOC((sizeof(CAPTRANS_CANDIDATE_PACKET_STREAM) * captrans_num_candidates));

        if (job->candidate_list != NULL)
        {
            CAPTRANS_MEMSET(job->candidate_list, 0, (sizeof(CAPTRANS_CANDIDATE_PACKET_STREAM) * (size_t)captrans_num_candidates));
        }
    }

    if (job->unsynced_parse_index > CAPTRANS_PES_UNSYNCED_PARSE_LIMIT)
    {
        /* We have parsed through 0x01234567 bytes without syncing. Trigger reset! */
        status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Reached CAPTRANS_PES_UNSYNCED_PARSE_LIMIT - triggering reset"));
    }

    if ((status == CAPTRANS_STATUS_OK) && (job->candidate_list != NULL))
    {
        current_buffer_pos = CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(&(job->incoming), job->unsynced_parse_index);

        /* Calculate number of unparsed bytes */
        if (current_buffer_pos > job->incoming.write_pos)
        {
            /* Buffer has wrapped  */
            bytes_to_end_of_buffer = (job->incoming.size - current_buffer_pos);
            unparsed_bytes = (bytes_to_end_of_buffer + job->incoming.write_pos);
        }
        else
        {
            /* Unparsed portion is linear */
            unparsed_bytes = (job->incoming.write_pos - current_buffer_pos);
        }

        end_of_data_index = job->unsynced_parse_index + unparsed_bytes;

        /* Keep finding potential headers until data runs out */
        while (CAPTRANS_INPUT_ScanForPesIdBlock(&(job->incoming),
                                                &job->unsynced_parse_index,
                                                end_of_data_index) == true)
        {
            bool sync_achieved = false;
            bool finished_check = false;
            uint32_t next_packet_index;
            uint16_t packet_data_length;
            uint32_t candidate_start_pos;
            uint8_t stream_id;

            current_buffer_pos = CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(&(job->incoming), job->unsynced_parse_index);

            /* Calculate next_addr using packet_len */
            CAPTRANS_INPUT_ReadStreamIdAndDataLength(   &(job->incoming),
                                                        current_buffer_pos,
                                                        &stream_id,
                                                        &packet_data_length);

            /* Ignore if packet projected size is larger than the buffer itself - probably spurious data */
            if (packet_data_length < (job->incoming.size - CAPTRANS_PES_ID_BLOCK_SIZE))
            {
                next_packet_index = job->unsynced_parse_index + (uint32_t)packet_data_length + CAPTRANS_PES_HEADER_PKT_LEN_SIZE;

                /* Found a possible header - check if it is expected */
                if (CAPTRANS_INPUT_CheckCandidatePacketStreams( job,
                                                                job->unsynced_parse_index,
                                                                next_packet_index,
                                                                &sync_achieved,
                                                                &candidate_start_pos) == true)
                {
                
                    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("sync_achieved 0x%x", sync_achieved));
                    if (sync_achieved == true)
                    {
                        job->incoming.read_pos = candidate_start_pos;
                        job->pes_sync_flag = true;
                        job->unsynced_parse_index = 0U;
                        /* If this fails, triggering a reset won't help, so ignore status */
                        (void)CAPTRANS_INPUT_RemoveAllCandidatePacketStreams(job);
                        finished_check = true;
                    }
                }
                else
                {
                    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("CAPTRANS_INPUT_CreateCandidatePacketStream"));
                    if (CAPTRANS_INPUT_CreateCandidatePacketStream( job,
                                                                    job->unsynced_parse_index,
                                                                    next_packet_index) != CAPTRANS_STATUS_OK)
                    {
                        /* This is not necessarily fatal but it shouldn't happen so trigger reset! */
                        status = CAPTRANS_STATUS_NOT_OK;
                        finished_check = true;
                    }
                }
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Discarded potential packet header with projected length %d", packet_data_length));
            }
            if(!finished_check)
            {
                /* Don't forget to increment the counter or an infinite loop results! */
                job->unsynced_parse_index++;
            }
            else
            {
                break;
            }
        }

        /* Clean up unused buffer space if possible */
        CAPTRANS_INPUT_FreeUnusedIncomingBufferSpace(job);
    }

    return status;
}


/*===========================================================================*/
/**  @brief Checks through a list of candidate packet streams to see if any of
  *  them are expecting to find their next packet at the address of the
  *  possible packet header that has just been found. If so, then the sync
  *  count of the candidate stream is incremented. If that causes the sync
  *  count to reach the minimum that is required then sync_achieved is set to
  *  true and the function exits immediately. Conversely, if it is found that
  *  a candidate stream was expecting a packet header at an address which has
  *  now been overtaken, then confidence in that candidate stream is destroyed
  *  and it is removed from the list.
  *
  *  @param[in,out] job - hosts the array of candidate packet streams.
  *  @param[in]  found_index - index at which potential packet header found.
  *  @param[in]  next_index - index at which the next packet header should
  *                 be found if the data following this header is valid.
  *  @param[out] sync_achieved - true if one of the candidate packet streams
  *              has reached the minimum sync count.
  *  @param[out] candidate_start_pos - buffer index of last complete packet of
  *              successful candidate. Only valid if sync_achieved is true.
  *
  *  @return true if the supplied address matches the next expected address
  *          of any current candidate packet chains.
  *  @return false otherwise
  */
/*===========================================================================*/
static bool CAPTRANS_INPUT_CheckCandidatePacketStreams( const CAPTRANS_INPUT_EsDecode_JOB *job,
                                                        uint32_t found_index,
                                                        uint32_t next_index,
                                                        bool *sync_achieved,
                                                        uint32_t *candidate_start_pos)
{
    bool match_found = false;
    uint32_t i;

    (*sync_achieved) = false;

    for (i = 0U; i < captrans_num_candidates; i++)
    {
        /* next_index == 0U indicates candidate not in use */
        if (job->candidate_list[i].next_index != 0U)
        {
            if (found_index > job->candidate_list[i].next_index)
            {
                job->candidate_list[i].sync_count = 0U;
                job->candidate_list[i].last_index = 0U;
                job->candidate_list[i].next_index = 0U;
            }
            else if (found_index == job->candidate_list[i].next_index)
            {
                match_found = true;
                job->candidate_list[i].sync_count++;

                if (job->candidate_list[i].sync_count == captrans_packet_sync_count)
                {
                    (*sync_achieved) = true;
                    (*candidate_start_pos) = CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(&(job->incoming), job->candidate_list[i].last_index);
                    break;
                }
                else
                {
                    job->candidate_list[i].last_index = found_index;
                    job->candidate_list[i].next_index = next_index;
                }
            }
            else
            {
                /* This candidate still waiting for next packet - carry on. */
            }
        }
    }

    return match_found;
}


/*===========================================================================*/
/**  @brief Adds details of a candidate packet stream to the list of such
  *  candidate streams for the supplied job.
  *
  *  @param[in,out] job - to whose list the new entry is to be added.
  *  @param[in]     found_index - index at which potential packet header found.
  *  @param[in]     next_index - index at which the next packet header should be
  *                 found if the data following this header is to be believed.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_CreateCandidatePacketStream(const CAPTRANS_INPUT_EsDecode_JOB *job,
                                                                uint32_t found_index,
                                                                uint32_t next_index)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t slot_index = captrans_num_candidates; /* Set to lower value when slot is found */
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_CreateCandidatePacketStream");

    if (job->candidate_list != NULL)
    {
        /* Scan the array to find a slot if available */
        for (i = 0U; i < captrans_num_candidates; i++)
        {
            if (job->candidate_list[i].next_index == 0U)
            {
                slot_index = i;
                break;
            }
        }

        /* Was a slot found? */
        if (slot_index != captrans_num_candidates)
        {
            job->candidate_list[slot_index].last_index = found_index;
            job->candidate_list[slot_index].next_index = next_index;
            job->candidate_list[slot_index].sync_count = 0U;
            status = CAPTRANS_STATUS_OK;
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to get slot for candidate packet stream!"));
        }
    }

    return status;
}


/*===========================================================================*/
/**  @brief Removes the candidate packet stream structures from the supplied
  *  job by freeing the memory used by them.
  *
  *  @param[in,out] job - whose array of candidate packet streams is to be
  *                 freed.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_RemoveAllCandidatePacketStreams(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_RemoveAllCandidatePacketStreams");

    if (CAPTRANS_FREE(job->candidate_list) == MEMMAN_API_STATUS_OK)
    {
        job->candidate_list = NULL;
    }
    else
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to free candidate list"));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    return status;
}


/*===========================================================================*/
/**  @brief Checks through the list of candidate packet streams for the
  *  supplied job to see if there is any space occupied at the beginning of the
  *  incoming buffer that can be freed. Any unused space is, of course, freed.
  *
  *  @param[in,out] job - whose list of candidate packet streams is to be
  *                 checked.
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_FreeUnusedIncomingBufferSpace(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    bool found_candidate = false;
    uint32_t lowest_index = CAPTRANS_PES_UNSYNCED_PARSE_LIMIT;
    uint32_t i;

    if (job->candidate_list != NULL)
    {
        for (i = 0U; i < captrans_num_candidates; i++)
        {
            /* Check if candidate is in use */
            if (job->candidate_list[i].next_index != 0U)
            {
                found_candidate = true;
                if (job->candidate_list[i].last_index < lowest_index)
                {
                    lowest_index = job->candidate_list[i].last_index;
                }
            }
        }

        if (found_candidate == false)
        {
            /* No valid candidates - free buffer up to unsynced parse index */
            job->incoming.read_pos = CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(&(job->incoming), job->unsynced_parse_index);
        }
        else
        {
            /* Free incoming buffer up to lowest valid candidate start address */
            job->incoming.read_pos = CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(&(job->incoming), lowest_index);
        }
    }
}


/*===========================================================================*/
/**  @brief Scans through data in the incoming buffer until it either finds a
  *  potential pes packet header or until it runs out of data to scan. If a
  *  potential header is found then the return value is set to true and
  *  parse_index is updated to reflect the position at which the header was
  *  found.
  *
  *  @param[in]     buffer - the buffer to be searched.
  *  @param[in,out] parse_index - the index where parsing will begin.
  *  @param[in]     end_index - the index of the last valid byte to be read.
  *
  *  @return true if a pes packet start code prefix is found
  *  @return false otherwise
  *
  *  @post The parse_index will be updated as a consequence of the search.
  */
/*===========================================================================*/
static bool CAPTRANS_INPUT_ScanForPesIdBlock(const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                      uint32_t *parse_index,
                                      uint32_t end_index)
{
    bool found_start_code = false;
    uint32_t buffer_index;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ScanForPesIdBlock");

    if (end_index > CAPTRANS_PES_ID_BLOCK_SIZE)
    {
        buffer_index = CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(buffer, *parse_index);

        while (*parse_index <= (end_index - CAPTRANS_PES_ID_BLOCK_SIZE))
        {
            if (CAPTRANS_INPUT_CheckIfPesIdBlock(buffer, buffer_index) == true)
            {
                found_start_code = true;
                break;
            }
            else
            {
                (*parse_index)++;

                /* Increment parse pointer bearing in mind possible wraparound */
                buffer_index++;
                if (buffer_index == buffer->size)
                {
                    buffer_index = 0U;
                }
            }
        }
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("end_index = %d parse_index = %d", end_index, *parse_index));
    }

    return found_start_code;
}


/*===========================================================================*/
/**  @brief Checks if the data pointed to by the supplied check_address
  *  looks like a pes packet header.
  *
  *  @param[in]  buffer - the buffer holding the data.
  *  @param[in]  check_address - the address of the data to be checked.
  *
  *  @return true if a pes packet start code prefix is found
  *  @return false otherwise
  */
/*===========================================================================*/
static bool CAPTRANS_INPUT_CheckIfPesIdBlock(   const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                uint32_t check_index)
{
    bool found_start_code = false;

    /* Perform initial check to see if first byte is 0. If not, we are wasting our time here */
    if (buffer->base[check_index] == 0U)
    {
        uint8_t data[CAPTRANS_PES_ID_BLOCK_SIZE] = {0U};
        uint32_t test_code = 0U;

        CAPTRANS_UTILS_CopyCircBytesToLinear(buffer, check_index, data, CAPTRANS_PES_ID_BLOCK_SIZE);
        test_code += (uint32_t)data[1] << 16;
        test_code += (uint32_t)data[2] << 8;
        test_code += (uint32_t)data[3];


        if (((   test_code == CAPTRANS_PES_PACKET_START_CODE_BD) && ((data[6] & CAPTRANS_PES_MASK_TOP_2_BITS) == CAPTRANS_PES_MANDATORY_1_0_PATTERN))
              || (test_code == CAPTRANS_PES_PACKET_START_CODE_BE) )
        {
            found_start_code = true;
        }
    }

    return found_start_code;
}


/*===========================================================================*/
/**  @brief Extracts 6 bytes, corresponding to the packet_start_code_prefix,
  *  the stream_id and the data_length, from the given index in the
  *  supplied buffer.
  *
  *  This function does not attempt to assess whether the buffer addresses it
  *  is accessing are valid, but relies on the client to set the parameters
  *  correctly.
  *
  *  @param[in]  buffer - the buffer holding the data
  *  @param[in]  read_index - the index at which the data can be found
  *  @param[out] stream_id - the fourth byte after the read_pos
  *  @param[out] data_length - a uint16_t representation of the fifth and sixth
  *              bytes after the read_pos
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_ReadStreamIdAndDataLength(   const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                        uint32_t read_index,
                                                        uint8_t *stream_id,
                                                        uint16_t *data_length)
{
    uint8_t temp[CAPTRANS_PES_HEADER_PKT_LEN_SIZE];
    uint8_t *p_temp = temp;

    /* Copy key data to small linear array to overcome wraparound problems */
    CAPTRANS_UTILS_CopyCircBytesToLinear(buffer,
                                  read_index,
                                  p_temp,
                                  CAPTRANS_PES_HEADER_PKT_LEN_SIZE);

    *stream_id = 0U;
    *stream_id = temp[3];

    *data_length = 0U;
    *data_length += (uint16_t)((uint16_t)temp[4] << 8);
    *data_length += (uint16_t)temp[5];
}


/*===========================================================================*/
/**  @brief A utility to retrieve a pts value from a pes packet header. Given
  *  the start address of the PTS field, the utility extracts the relevant
  *  bits, discarding various marker bits, and inserts the result in a 5 byte
  *  array.
  *
  *  @param[in]  *pts_in_ptr - the start address of the pts data
  *  @param[out] *pts_out_ptr - pointer to a byte array to hold the result
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_RetrievePTS(const uint8_t *pts_in_ptr, uint8_t *pts_out_ptr)
{
    /* See ISO/IEC 13818-1 for detail of how PTS is embedded in PES header */
    pts_out_ptr[0] = (uint8_t)(((uint32_t)pts_in_ptr[3] << 7) | ((uint32_t)pts_in_ptr[4] >> 1));
    pts_out_ptr[1] = (uint8_t)((((uint32_t)pts_in_ptr[2] << 6) & 0x80U) | ((uint32_t)pts_in_ptr[3] >> 1));
    pts_out_ptr[2] = (uint8_t)(((uint32_t)pts_in_ptr[1] << 6) | ((uint32_t)pts_in_ptr[2] >> 2));
    pts_out_ptr[3] = (uint8_t)((((uint32_t)pts_in_ptr[0] << 5) & 0xC0U) | ((uint32_t)pts_in_ptr[1] >> 2));
    pts_out_ptr[4] = (uint8_t)(((uint32_t)pts_in_ptr[0] >> 3) & 0x01U);
}


/*===========================================================================*/
/**  @brief This function takes a packet that has wrapped around the end of
  *  the incoming circular buffer and attempts to make it linearly readable
  *  by copying the portion of the packet at the end of the buffer to a
  *  reserved area that is located just in front of the buffer. Buffer sizes
  *  should be defined such that in most cases the size of the reserved area is
  *  sufficient to accomodate the copied portion. On those occasions when it
  *  will not fit, then the remaining contents of the incoming buffer are
  *  shifted upwards to make room.
  *
  *  @param[in]     job - the job whose packet is to be linearised.
  *  @param[in,out] packet_shm_index - the index in the shared memory region
  *                 where the packet starts. This is updated to reflect the
  *                 start position of the linearised packet.
  *  @param[in]     packet_len - the length of the packet.
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_LinearisePacketData(CAPTRANS_INPUT_EsDecode_JOB *job,
                                                        uint32_t *packet_shm_index,
                                                        uint32_t packet_len)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t new_packet_shm_index;
    uint32_t bytes_to_end_of_incoming;
    uint32_t space_needed_for_copy;
    uint32_t space_available_to_shift;
    uint32_t num_bytes_to_be_shifted;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_LinearisePacketData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    bytes_to_end_of_incoming = (job->input_buffer_res_size + job->incoming.size) - *packet_shm_index;

    if (bytes_to_end_of_incoming > job->input_buffer_res_size)
    {
        /* reserved area not big enough, so put as much as we can in there to start with */
        CAPTRANS_MEMCPY(job->input_buffer_base, (const void *)&(job->input_buffer_base[*packet_shm_index]), (size_t)job->input_buffer_res_size);

        space_needed_for_copy = bytes_to_end_of_incoming - job->input_buffer_res_size;
        space_available_to_shift = (*packet_shm_index + job->input_buffer_res_size) - (job->incoming.write_pos + job->input_buffer_res_size);
        num_bytes_to_be_shifted = job->incoming.write_pos;

        if (space_available_to_shift < space_needed_for_copy)
        {
            /* This is the end of the line for now. However, there is one more thing we could
            do if absolutely necessary: we could move the data by space_available_to_shift
            and then copy that many bytes to the beginning of the buffer, thus freeing them up
            at the end. This process could be repeated as many times as necessary in order to
            shuffle all the data. This would definitely work but could take a hugely long time
            as space_available_to_shift could be just 1 byte. */

            status = CAPTRANS_STATUS_NOT_OK;
             DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Insufficient space for memmove. Available %d needed %d",
                                                  space_available_to_shift, space_needed_for_copy));
        }
        else
        {
            /* Move the data up the buffer */
            memmove((job->incoming.base + space_needed_for_copy),
                     job->incoming.base,
                     (size_t)num_bytes_to_be_shifted);

            /* Copy the remaining data from the end to the beginning */
            CAPTRANS_MEMCPY(job->incoming.base,
                   (const void *)&(job->input_buffer_base[*packet_shm_index + job->input_buffer_res_size]),
                   (size_t)space_needed_for_copy);

            /* Not forgetting to adjust the buffer's write pointer */
            job->incoming.write_pos += space_needed_for_copy;

            *packet_shm_index = 0U;
         }
    }
    else
    {
        /* Copy portion of packet at end of buffer to front to make a linear packet */
        new_packet_shm_index = job->input_buffer_res_size - bytes_to_end_of_incoming;
        CAPTRANS_MEMCPY(&(job->input_buffer_base[new_packet_shm_index]), (const void *)&(job->input_buffer_base[*packet_shm_index]), (size_t)bytes_to_end_of_incoming);
        *packet_shm_index = new_packet_shm_index;
     }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief This is a utility that provides the index in the supplied
  *  circular buffer that corresponds to the supplied parse index value. A
  *  parse index of 0 corresponds to the base address of the buffer. As data
  *  that is added to the buffer is parsed, the index increases linearly, even
  *  though the buffer may wraparound many times.
  *
  *  @param[in]  buffer - the circular buffer concerned.
  *  @param[in]  parse_index - the parse index of a point in the buffer.
  *
  *  @return The buffer_index that corresponds to the parse_index.
  */
/*===========================================================================*/
static uint32_t CAPTRANS_INPUT_CalculateBufferIndexFromParseIndex(const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer, uint32_t parse_index)
{
    uint32_t buffer_index = 0U;

    buffer_index = parse_index % buffer->size;

    return buffer_index;
}

/*===========================================================================*/
/**  @brief Reduce the number of bytes to read count, as this value is unsigned
  *         this function ensures that the count never wraps and stops at zero.
  *
  *  @param[in]  total - number of bytes read before / after this function.
  *  @param[in]  amount - number of bytes just read.
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_DecrementBytesToRead(size_t * total, size_t amount)
{
    if (*total > amount)
    {
        *total -= amount;
    }
    else
    {
        *total = (size_t)0;
    }
    return;
}

/*===========================================================================*/
/**  @brief As CAPTRANS knows the amount of data in the buffer it knows how much
  *         data should be returned in a call to read.  If a partial read has
  *         occurred then read needs to be called again.
  *
  *  @param[in]  total - number of bytes read before / after this function.
  *  @param[in]  amount - number of bytes just read.
  *
  *  @return 0   All the data has been read
  *  @return CAPTRANS_POSIX_ERROR something went wrong
  */
/*===========================================================================*/
static int CAPTRANS_INPUT_ReadExactBytes(int fd, void *buf, size_t count)
{
    ssize_t bytes_read;
    int ret = 0;

    while (count > (size_t)0)
    {
        bytes_read = READ(fd, buf, count);

        if (CAPTRANS_POSIX_ERROR == bytes_read)
        {
            ret = CAPTRANS_POSIX_ERROR;
            break;
        }
        else
        {
            CAPTRANS_INPUT_DecrementBytesToRead(&count, (size_t)bytes_read);
        }
    }

    return ret;
}

/*===========================================================================*/
/**  @brief Handles the CAPTRANS_STC_EV_PES_DATA_AVAILABLE event that is posted
  *  by CAPTRANS_ProcessVbiPesPacket when it first adds fresh data to the
  *  vbi_job holding buffer, and also by CAPTRANS_AttemptPesProcessing itself
  *  if a packet is successfully processed on the previous pass.
  *
  *  @param[in] payload - contains the stream handle.
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DoDataAvailable(const void *payload)
{
    CAPTRANS_STC_PL_PES_DATA_AVAILABLE pes_data;
    CAPTRANS_INPUT_EsDecode_JOB *control_job;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DoPesDataAvailable");

    (void)CAPTRANS_MEMCPY(&pes_data, payload, sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE));

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Pes dat available for handle %u", pes_data.stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        control_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle(pes_data.stream_handle);

        if (control_job != NULL)
        {
            /* Process PES packets for PES encoded data stream */
            if (control_job->data_type != CAPTRANS_INPUT_DATA_TYPE_CC_708)
            {
                CAPTRANS_AttemptPesProcessing(control_job);
            }
            else
            {
                ClockValue l_pts;
                GetStcFromArray(control_job, &l_pts);

                if (CAPTRANS_NO_PTS_PRESENT == pes_data.pts.high)
                {
                    ClockValue l_stc;

                    /* No PTS so set to the current stream time */
                    if (SYSTEM_STATUS_IS_OK(SVM_CAPTRANS_STC_GetCurrentStreamTime(control_job->media_connection, &l_stc)))
                    {
                        l_pts.high = l_stc.high;
                        l_pts.low = l_stc.low;
                    }
                    else
                    {
                        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to get STC for stream"));
                    }
                }


                /* Otherwise just pass data straight through to decoder - packet size is indicated in the message */
                if (CAPTRANS_INPUT_ProcessPacket(control_job, pes_data.num_bytes, l_pts) != CAPTRANS_STATUS_OK)
                {
                    /* Either sync has been lost or linearisation was not possible - force reset */
                    CAPTRANS_INPUT_PerformPesReset(control_job);
                }
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Could not find control job with handle %u", pes_data.stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }

}


/*===========================================================================*/
/**  @brief This function is called whenever there may be a complete PES
  *  packet in the incoming buffer that is due for processing. If a packet is
  *  successfully processed during a call to this function then an event is
  *  posted which causes this function to be run again in case there are any
  *  more complete packets awaiting processing.
  *  Note: padding packets and expired packets are skipped over immediately.
  *
  *  @param[in] control_job - pointer to the control_job.
  */
/*===========================================================================*/
static void CAPTRANS_AttemptPesProcessing(CAPTRANS_INPUT_EsDecode_JOB *control_job)
{

    CAPTRANS_STC_PL_PES_DATA_AVAILABLE pes_data_pl;
    ClockValue pts;
    bool check_next_packet = true;
    bool reset_needed = false;
    bool packet_consumed = false;
    bool subtitle_stream = false;
    uint32_t packet_size;
    uint32_t pes_header_length;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#else
    uint32_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_AttemptPesProcessing");

    while (check_next_packet == true)
    {
        check_next_packet = false;

        if (CAPTRANS_INPUT_CheckIfPacketComplete(   control_job,
                                                    &reset_needed,
                                                    &subtitle_stream,
                                                    &pts,
                                                    &packet_size,
                                                    &pes_header_length) == true)
        {
            if (subtitle_stream == true)
            {
                if (pts.high == CAPTRANS_NO_PTS_PRESENT)
                {
                    GetStcFromArray(control_job, &pts);
                }
                /* Strip PES header from packet before sending to decoders */
                control_job->incoming.read_pos = CAPTRANS_UTILS_CalculateBufferOffsetIndex(&(control_job->incoming),
                                                                                           control_job->incoming.read_pos,
                                                                                           pes_header_length);
                if (CAPTRANS_INPUT_ProcessPacket(control_job, packet_size, pts) == CAPTRANS_STATUS_OK)
                {
                    packet_consumed = true;
                }
                else
                {
                    /* Unable to linearise packet data - force reset */
                    reset_needed = true;
                }
            }
            else
            {
                /* Must be a padding packet. These are just discarded at the moment. If there
                is a future requirement to post them to decoder then it should be done here. */
                check_next_packet = true;
            }
        }

        if (check_next_packet == true)
        {
            /* Skip over current packet without processing */
            control_job->incoming.read_pos = CAPTRANS_UTILS_CalculateBufferOffsetIndex( &(control_job->incoming),
                                                                                        control_job->incoming.read_pos,
                                                                                        pes_header_length+packet_size);
        }
    }

    if (reset_needed == true)
    {
        /* Either sync has been lost or linearisation was not possible - force reset */
        CAPTRANS_INPUT_PerformPesReset(control_job);
    }
    else
    {
        /* Send low threshold notification if necessary */
        if (CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE == control_job->data_type)
        {
            if (true == control_job->threshold_crossed)
            {
                /* Notification already sent so nothing to do here */
            }
            else
            {
                uint32_t free_space = CAPTRANS_UTILS_CalculateBufferFreeSpace(&control_job->incoming);

                /* If threshold passed call low threshold notification callback */
                if ((control_job->incoming.size - free_space) < control_job->low_threshold_level)
                {
                    control_job->data_source.data_locator.sub_locator.pfn_threshold_crossed(control_job->stream_handle);
                    control_job->threshold_crossed = true;
                }
            }
        }
    }

    if (packet_consumed == true)
    {
        /* Post event to re-enter this function to check for more packets - num_bytes 0 as this is PES wrapped */
        pes_data_pl.stream_handle = control_job->stream_handle;
        pes_data_pl.num_bytes = 0U;
        pes_data_pl.pts = pts;
#ifdef ENABLE_LP64_SUPPORT
        if (SYSTEMITC_API_PostEvent(CAPTRANS_STC_QUEUE,
                                    (uintptr_t)CAPTRANS_STC_EV_PES_DATA_AVAILABLE,
                                    (void *)&pes_data_pl,
                                    l_size) != SYSTEMITC_OK)
#else
        if (SYSTEMITC_API_PostEvent(CAPTRANS_STC_QUEUE,
                                    CAPTRANS_STC_EV_PES_DATA_AVAILABLE,
                                    (void *)&pes_data_pl,
                                    l_size) != SYSTEMITC_OK)
#endif
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to post CAPTRANS_STC_EV_PES_DATA_AVAILABLE"));
        }
    }
}


/*===========================================================================*/
/**  @brief Gets the STC value from th STC Array
  *
  *  @param[in] control_job - contains the job handle.
  *  @param[in] pts - pointer to the pts value returned.
  */
/*===========================================================================*/
static void GetStcFromArray(const CAPTRANS_INPUT_EsDecode_JOB *control_job, ClockValue* pts)
{
    int found = 0;
    uint32_t read_pos = control_job->incoming.read_pos;
    int i;

    DIAG_DECLARE_FUNCTION("GetStcFromArray");

    /* start from last place in array */
    for( i = stc_out; i < ((int)captrans_num_stc_packets - 1); i++)
    {
        if(read_pos == captrans_stc_incoming[i].write_pos)
        {
            found = 1;
            stc_out = i;
            pts->low = captrans_stc_incoming[i].stc.low;
            pts->high = captrans_stc_incoming[i].stc.high;
            break;
        }
    }
    /* If haven't found might be in wrap around */
    if(found == 0)
    {
       for( i = 0; i < stc_out; i++)
        {
            if(read_pos == captrans_stc_incoming[i].write_pos)
            {
                found = 2;
                stc_out = i;
                pts->low = captrans_stc_incoming[i].stc.low;
                pts->high = captrans_stc_incoming[i].stc.high;
                break;
            }
        }
    }
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID,("Found %d index %d val 0x%x%08x",found,i,
                                         captrans_stc_incoming[i].stc.high,
                                         captrans_stc_incoming[i].stc.low));
}



/*===========================================================================*/
/**  @brief Fills the entries in the Stc array created before start decoding
  *
  *  @param[in] job - contains the job handle.
  */
/*===========================================================================*/
void CAPTRANS_INPUT_AssignStcTimes(const CAPTRANS_INPUT_EsDecode_JOB *job)
{
    ClockValue stc;
    int i = 0;
 
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_AssignStcTimes");

    if ( CAPTRANS_STC_NOT_DECODING != captrans_stc_incoming[0].stc.high)
    {
        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID,("PTS was available"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SVM_CAPTRANS_STC_GetCurrentStreamTime(job->media_connection, &stc)))
    {
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, 
                      ("Failed to get STC stream time, initial subtitles may be missed"));
        /* set up data as it would have been 
           if we'd tried to get stream time in previous calls to PutStcArray */
        while( i < stc_in )
        {
            captrans_stc_incoming[i].stc.high = CAPTRANS_STC_HIGH;
            captrans_stc_incoming[i].stc.low = CAPTRANS_STC_HIGH;
            i++;
        }
    }
    else
    {
        /* the times are assigned from the current stream time in increments up to the
           current stream time + the delay, future stc assignements will have the delay added
           so the result should be sensible. The only expected occurences of multiple subtitles
           in this brief period are live ones (eg news), others will be 0 or 1 and this will put 1
           at the mid point of the delay */
        uint32_t halfstc = (stc.high << 31) + (stc.low >> 1);      /* convert to 32 bit */
        uint32_t incrstc = (captrans_stc_delay >> 1)/(stc_in+1);   /* separation between entries */
        uint32_t nextstc = halfstc + incrstc;                      /* first entry not at time 0
                                                                      but one incr in */
        while( i < stc_in )
        {
            captrans_stc_incoming[i].stc.high = nextstc >> 31;
            captrans_stc_incoming[i].stc.low = nextstc << 1;
            DIAG_LOG_INFO(CAPTRANS_INPUT_LogID,("CAPTRANS_INPUT_AssignStcTimes: STC %d set to 0x%x%08x",i,captrans_stc_incoming[i].stc.high,
                                                                           captrans_stc_incoming[i].stc.low));
            i++;
            nextstc += incrstc;
        }
        captrans_stc_incoming[stc_in].stc.high = CAPTRANS_STC_DECODING; /* mark as stream time available */
    }
}



/*===========================================================================*/
/**  @brief Puts the STC value and the write position into th STC Array
  *
  *  @param[in] job - contains the job handle.
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_PutStcArray(const CAPTRANS_INPUT_EsDecode_JOB *job)
{
    ClockValue stc;
    int l_num_stc_packets = (int)captrans_num_stc_packets;
    uint32_t next_high = captrans_stc_incoming[stc_in].stc.high;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_PutStcArray");

    captrans_stc_incoming[stc_in].write_pos = job->incoming.write_pos;

    /* check decoding started, avoid calling SVM_CAPTRANS_STC_GetCurrentStreamTime if not */
    if( CAPTRANS_INPUT_EsDecode_JOB_STATE_DECODING == job->state)
    {
        if (!SYSTEM_STATUS_IS_OK(SVM_CAPTRANS_STC_GetCurrentStreamTime(job->media_connection, &stc)))
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to get STC stream time"));
            captrans_stc_incoming[stc_in].stc.high = CAPTRANS_STC_HIGH;
            captrans_stc_incoming[stc_in].stc.low = CAPTRANS_STC_HIGH;
        }
        else
        {
            stc.low += captrans_stc_delay;
            if (stc.low < captrans_stc_delay)
            {
                stc.high = (stc.high + 0x1U) & 0x1U;
            }
            captrans_stc_incoming[stc_in].stc.high = stc.high;
            captrans_stc_incoming[stc_in].stc.low = stc.low;
            DIAG_LOG_INFO(CAPTRANS_INPUT_LogID,("STC %d set to 0x%x%08x",stc_in,
                                                 captrans_stc_incoming[stc_in].stc.high,
                                                 captrans_stc_incoming[stc_in].stc.low));
        }
    }

    /* initialise next pckt */
    stc_in  =  (stc_in + 1) % l_num_stc_packets;

    captrans_stc_incoming[stc_in].write_pos = 0U;
    captrans_stc_incoming[stc_in].stc.high = next_high;
    captrans_stc_incoming[stc_in].stc.low = 0U;
}


/*===========================================================================*/
/**  @brief Puts the STC value and the write position into th STC Array
  *
  *  @param[in] job - contains the job handle.
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_PutPtsArray(const CAPTRANS_INPUT_EsDecode_JOB *job, ClockValue pts)
{
    int l_num_stc_packets = (int)captrans_num_stc_packets;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_PutPtsArray");

    captrans_stc_incoming[stc_in].write_pos = job->incoming.write_pos;
    captrans_stc_incoming[stc_in].stc.high = pts.high;
    captrans_stc_incoming[stc_in].stc.low = pts.low;

    /* get diff between last and this pckt */
    stc_in  =  (stc_in + 1) % l_num_stc_packets;

    captrans_stc_incoming[stc_in].write_pos = 0U;
    captrans_stc_incoming[stc_in].stc.high = 0U;
    captrans_stc_incoming[stc_in].stc.low = 0U;
}


/*===========================================================================*/
/**  @brief Creates the dynamic buffer for STC array
  *
  */
/*===========================================================================*/

SYSTEM_STATUS CAPTRANS_INPUT_AllocateStcArray(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t captrans_stc_incoming_array_size;
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_AllocateStcArray");

    captrans_stc_incoming_array_size = sizeof(CAPTRANS_STC_INCOMING) * captrans_num_stc_packets;
    captrans_stc_incoming = (CAPTRANS_STC_INCOMING *)CAPTRANS_ALLOC(captrans_stc_incoming_array_size);
    if(captrans_stc_incoming == NULL)
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to allocate STC Array of %d bytes",captrans_stc_incoming_array_size));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Allocated STC Array of %d bytes",captrans_stc_incoming_array_size));
        CAPTRANS_INPUT_ResetStcArray();
    }
    return status;
}


/*===========================================================================*/
/**  @brief Free the dynamic buffer for STC array
  *
  */
/*===========================================================================*/

void CAPTRANS_INPUT_FreeStcArray(void)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_FreeStcArray");

    CAPTRANS_INPUT_ResetStcArray();
    if( captrans_stc_incoming != captrans_stc_incoming_static)
    {
        (void) CAPTRANS_FREE(captrans_stc_incoming);
        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Freed STC Array"));
    }
    captrans_stc_incoming = NULL;
}


/*===========================================================================*/
/**  @brief Resets the  STC  array
  *
  */
/*===========================================================================*/
void CAPTRANS_INPUT_ResetStcArray(void)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ResetStcArray");

    captrans_stc_incoming[0].write_pos = 0U;
    captrans_stc_incoming[0].stc.high = CAPTRANS_STC_NOT_DECODING;
    captrans_stc_incoming[0].stc.low = 0U;
    stc_in = 0;
    stc_out = 0;

   DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Reset STC Array"));

}

/*===========================================================================*/
/**  @brief Initialises the list of devices being monitored and the list of
  *  devices being polled
  *
  *  @post The device monitor list and poll list will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_STC_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_STC_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* Create event queues */
    l_status = SYSTEMITC_API_CreateEventQueue(CAPTRANS_STC_QUEUE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create ITC event queue */
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to create STC event queue"));
    }

    l_status |= SYSTEMUTIL_THR_InitThreadParam(&CAPTRANS_STC_ThreadId);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create signal status thread */
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to create main STC thread"));
    }

    l_status |= CAPTRANS_UTILS_ThreadCreate(&CAPTRANS_STC_ThreadId, "CAPTRANS_STC_THREADENTRY", CAPTRANS_INPUT_STC_ThreadEntry, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create signal status thread */
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to create main STC thread"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}

/*===========================================================================*/
/**  @brief Destroys the various threads that are used by the CAPTRANS server
  *  component. Currently, these are the CAPTRANS_ITC_Thread. This is done by posting
  *  events to the threads' event queues which, when handled, allow the thread
  *  loops to expire. When the threads have expired, the semaphores that were
  *  used to indicate the end of the thread are destroyed, as are the event
  *  queues for the threads.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  *  @post The threads used by the CAPTRANS server component will have been
  *        shut down
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_STC_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t temp = 1U;
    uint32_t * thread_return_p = &temp;
    void ** thread_return;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_STC_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    thread_return = (void **)&thread_return_p;
    l_status = SYSTEMITC_API_PostEvent( CAPTRANS_STC_QUEUE,
#ifdef ENABLE_LP64_SUPPORT
                             (uintptr_t)CAPTRANS_STC_EV_SHUTDOWN_THREAD,
#else
                                        CAPTRANS_STC_EV_SHUTDOWN_THREAD,
#endif
                                        NULL,
                                        0U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to send STC Queue terminate Call"));
    }

    l_status |= SYSTEMUTIL_THR_Join(&CAPTRANS_STC_ThreadId, thread_return);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to join CAPTRANS_STC_Thread"));
    }

    l_status |= SYSTEMITC_API_DeleteEventQueue(CAPTRANS_STC_QUEUE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to delete event queue: CAPTRANS_STC_QUEUE"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Handles events posted to the CAPTRANS_STC thread.
  */
/*===========================================================================*/
static void * CAPTRANS_INPUT_STC_ThreadEntry(void * arg)
{
    uint8_t payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS ipc_status;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t payload_size;
#else
    uint32_t event;
    uint32_t payload_size;
#endif
    uint32_t do_shutdown = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_STC_ThreadEntry");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Started CAPTRANS STC Thread"));

    CAPTRANS_ARG_COULD_BE_CONST(arg);

    while (do_shutdown == 0U)
    {
        /* wait for event */
        ipc_status = SYSTEMITC_API_PendEvent(CAPTRANS_STC_QUEUE, SYSTEMITC_API_PEND_FOREVER);

        if (ipc_status == SYSTEMITC_OK)
        {
            /* read event */
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            ipc_status = SYSTEMITC_API_ReadEvent(CAPTRANS_STC_QUEUE, &event, &payload[0], &payload_size);

            if (ipc_status == SYSTEMITC_OK)
            {
                CAPTRANS_EVENT_HANDLER *handler = CAPTRANS_STC_handler;

                /* Find and call handler */
                while (handler->handler != NULL)
                {
                    if (handler->event == event)
                    {
                        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Got CAPTRANS_STC event %s (0x%x)", handler->debug_string, event));
                        (handler->handler)((void*)payload);
                        break;
                    }
                    else
                    {
                        handler++;
                    }
                }

                if (handler->handler == NULL)
                {
                    if (event == CAPTRANS_STC_EV_SHUTDOWN_THREAD)
                    {
                        do_shutdown = 1U;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Event not handled 0x%x", event));
                    }
                }
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("ITC_ReadEvent() ERROR 0x%x", ipc_status));
            }
        }
    }

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Shutting down thread"));

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}


