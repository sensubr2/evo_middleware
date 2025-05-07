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

/*
 *  captrans_test_test_utils.c
 */

#include "captrans_test_internal.h"

xint64_t last_orig_PTS;
xint64_t last_tx_PTS;
xint64_t last_tx_ms;

extern sem_t captrans_input_list_sem;
extern sem_t captrans_job_list_sem;

extern uint32_t captrans_incoming_res_txt;      /* Portion of teletext job incoming buffer reserved to handle packet wraparound */
extern uint32_t captrans_incoming_buf_subs;     /* Buffer size used for receiving incoming data for a DVB subtitles job */
extern uint32_t captrans_incoming_res_subs;     /* Portion of DVB subtitles job incoming buffer reserved to handle packet wraparound */
extern uint32_t captrans_packet_sync_count;     /* Number of consecutive packets needed to establish synchronisation */

static uint32_t default_incoming_txt_res;      /* Stores the original value while current value is overridden */
static uint32_t default_incoming_subs_size;    /* Stores the original value while current value is overridden */
static uint32_t default_incoming_subs_res;     /* Stores the original value while current value is overridden */
static uint32_t default_packet_sync_count;     /* Stores the original value while current value is overridden */
static uint32_t default_incoming_file_size;    /* Stores the original value while current value is overridden */
static uint32_t default_incoming_file_res;     /* Stores the original value while current value is overridden */

static bool default_buffer_sizes_saved = false;

extern int f_captrans_input_list_sem_timeout;
extern int f_captrans_control_gob_list_sem_timeout;

extern MS_TIMING_NOTIFY_FUNC  ms_transcodeTimingListener;

static uint8_t f_file_buf[0x4000];

#define ES_FILTER_FD        50
const xint64_t i64zero      = {0, 0};



/*****************************************************************************/
/**                                                                         **/
/**                              Test Services                              **/
/**                                                                         **/
/*****************************************************************************/


MPM_ESDECODE_STREAM_HANDLE f_stream_handle = 1U;

CAPTRANS_TEST_EXPECTED_IOCTLS ioctls_configDecoder[] =
{
    {ES_FILTER_FD,   DEMUX_ATTACH_TPIDFILTER,            (void *)0,  CAPTRANS_POSIX_OK},
    {ES_FILTER_FD,   DEMUX_SET_BUFFER_SIZE,              NULL,       CAPTRANS_POSIX_OK},
    {ES_FILTER_FD,   DEMUX_SET_HIGH_THRESHOLD,           NULL,       CAPTRANS_POSIX_OK},
    {ES_FILTER_FD,   DEMUX_ELEMENTARYFILTER_SET_FILTER,  NULL,       CAPTRANS_POSIX_OK},
    {ES_FILTER_FD,   DEMUX_SUBSCRIBE_EVENTS,             NULL,       CAPTRANS_POSIX_OK}
};

CAPTRANS_TEST_EXPECTED_IOCTLS ioctls_startFiltering[] =
{
    {ES_FILTER_FD,   DEMUX_START,                        NULL,       CAPTRANS_POSIX_OK}
};

CAPTRANS_TEST_EXPECTED_IOCTLS ioctls_processData[] =
{
    {ES_FILTER_FD,   DEMUX_GET_EVENTS,                   NULL,       CAPTRANS_POSIX_OK},
    {ES_FILTER_FD,   DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE, NULL,  CAPTRANS_POSIX_OK}
};

CAPTRANS_TEST_EXPECTED_IOCTLS ioctls_stopFiltering[] =
{
    {ES_FILTER_FD,   DEMUX_STOP,                         NULL,       CAPTRANS_POSIX_OK}
};


static uint32_t CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(uint8_t* buf, const uint8_t data, uint8_t bits, uint8_t *bit_pos);
static uint32_t CAPTRANS_TEST_DVB_WRITE_PageCompostionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf);
static uint32_t CAPTRANS_TEST_DVB_WRITE_RegionCompostionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf);
static uint32_t CAPTRANS_TEST_DVB_WRITE_ClutDefinitionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf);
static uint32_t CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlock(const CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock* p_pixel_data_sub_block, uint8_t* buf);
static uint32_t CAPTRANS_TEST_DVB_WRITE_ObjectDataSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf);
static uint32_t CAPTRANS_TEST_DVB_WRITE_DisplayDefinitionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf);
static uint32_t CAPTRANS_TEST_DVB_WRITE_Segment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf);

/** @brief CAPTRANS_TEST_OpenDecoder
  * Opens a decoder instance.
  */
SYSTEM_STATUS CAPTRANS_TEST_OpenDecoder(MPM_ESDECODE_STREAM_HANDLE stream_handle, bool is_transcode)
{
    SYSTEM_STATUS status;

    status = CAPTRANS_CONTROL_Open(stream_handle, is_transcode);

    return status;
}

/** @brief CAPTRANS_TEST_ConfigDecoder
  * Configures a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_ConfigDecoder(MCM_MEDIACONN_HANDLE h_media_connection,
                                                MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                MPM_ESDECODE_DATA_SOURCE data_source,
                                                MCM_MEDIACONN_TYPE mc_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    ioctlCheckingEnabled = true;
   // if (MPM_ESDECODE_DATA_TYPE_SUBTITLE_FILE != data_source.data_type)
    {
        CAPTRANS_TEST_setOpenDetails("/dev/nds/demux0/elementaryfilter", 0, 0U, ES_FILTER_FD);
        CAPTRANS_TEST_setIoctlDetails(ioctls_configDecoder);
    }

    status = CAPTRANS_CONTROL_Configure(h_media_connection,
                                   stream_handle,
                                   data_source,
                                   mc_type);

    ioctlCheckingEnabled = false;

    return status;
}

/** @brief CAPTRANS_TEST_StartFiltering
  * Starts a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_StartFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status;

    ioctlCheckingEnabled = true;
    CAPTRANS_TEST_setIoctlDetails(ioctls_startFiltering);

    status = CAPTRANS_CONTROL_StartFiltering(stream_handle);

    ioctlCheckingEnabled = false;

    return status;
}


/** @brief CAPTRANS_TEST_StartDecoding
  * Starts a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_StartDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status;

    status = CAPTRANS_CONTROL_StartDecoding(stream_handle);

    return status;
}


/** @brief CAPTRANS_TEST_FlushBuffer
  * Starts a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_FlushBuffer(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status;

    status = CAPTRANS_CONTROL_FlushBuffer(stream_handle);

    return status;
}


/** @brief CAPTRANS_TEST_StopFiltering
  * Stops a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_StopFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status;

    /* Allow all the STC alarm calls to return */
    (void)sleep(1U);

    ioctlCheckingEnabled = true;
    CAPTRANS_TEST_setIoctlDetails(ioctls_stopFiltering);

    status = CAPTRANS_CONTROL_StopFiltering(stream_handle);

    ioctlCheckingEnabled = false;

    return status;
}

/** @brief CAPTRANS_TEST_StopDecoding
  * Stops a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_StopDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status;

    /* Allow all the STC alarm calls to return */
    (void)sleep(1U);

    status = CAPTRANS_CONTROL_StopDecoding(stream_handle);

    return status;
}


/** @brief CAPTRANS_TEST_CloseDecoder
  * Closes a decoder
  */
SYSTEM_STATUS CAPTRANS_TEST_CloseDecoder(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status;

    CAPTRANS_TEST_setCloseDetails(ES_FILTER_FD, CAPTRANS_POSIX_OK);

    status = CAPTRANS_CONTROL_Close(stream_handle);

    return status;
}

#if 0
/**
 * @brief CAPTRANS_TEST_WriteData
 * Writes data to the input buffer
 */
uint32_t CAPTRANS_TEST_WriteSubData(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                               const uint8_t *address,
                                               uint32_t num_bytes)
{
    return (test_decoder_write_data)(stream_handle, (uint8_t *)address, num_bytes);
}

/**
 * @brief CAPTRANS_TEST_WriteDataEx
 * Writes data to the input buffer
 */
uint32_t CAPTRANS_TEST_WriteSubDataEx(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                PTS pts,
                                                const uint8_t *address,
                                                uint32_t num_bytes)
{
    return (test_decoder_write_data_ex)(stream_handle, pts, (uint8_t *)address, num_bytes);
}


/**
 * @brief CAPTRANS_TEST_SetSubLowThreshold
 * Sets the low threshold level for the input buffer
 */
SYSTEM_STATUS CAPTRANS_TEST_SetSubLowThreshold(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                     uint32_t low_threshold)
{
    return (test_decoder_set_threshold)(stream_handle, low_threshold);
}

/**
 * @brief CAPTRANS_TEST_SetSubDiscardMode
 * Sets the discard mode for the job
 */
SYSTEM_STATUS CAPTRANS_TEST_SetSubDiscardMode(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                    bool discard_mode)
{
    return (test_decoder_set_discard_mode)(stream_handle, discard_mode);
}

/**
 * @brief CAPTRANS_TEST_GetSubBufferState
 * Gets the state of the input buffer
 */
SYSTEM_STATUS CAPTRANS_TEST_GetSubBufferState(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                    uint32_t *size,
                                                    uint32_t *occupancy)
{
    CAPTRANS_ARG_COULD_BE_CONST(size);
    CAPTRANS_ARG_COULD_BE_CONST(occupancy);

    return (test_decoder_get_buffer_state)(stream_handle, size, occupancy);
}
#endif
/**
 * @brief CAPTRANS_TEST_SetLocators
 * Sets the locators for a media connection
 */
SYSTEM_STATUS CAPTRANS_TEST_SetLocators(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                SYSTEMLOCATOR_Handle source,
                                                SYSTEMLOCATOR_Handle destination)
{
    return CAPTRANS_CONTROL_SetLocators(stream_handle, source, destination);
}

/**
 * @brief transcodeoutput timing event notify callback prototype
 *
 * @param[in] hMC	media-connection handle.
 * @param[in] orig_PTS		original PTS value of video frame
 * @param[in] tx_PTS		PTS value of video frame after transcoding
 * @param[in] tx_ms		millisecond offset of transcoded stream.
*
**/
void CAPTRANS_TEST_NotifyTranscodeTiming(MCM_MEDIACONN_HANDLE hMC,
		xint64_t orig_PTS,
		xint64_t tx_PTS,
		xint64_t tx_ms)
{
    last_orig_PTS = orig_PTS;
    last_tx_PTS = tx_PTS;
    last_tx_ms = tx_ms;
    ms_transcodeTimingListener(hMC, orig_PTS, tx_PTS, tx_ms);
}

/** @brief CAPTRANS_TEST_OverrideConfigData
  * Allows the test client to override the default buffer sizes.
  * If a size is specified as zero, then the current value is maintained.
  */
void CAPTRANS_TEST_OverrideConfigData(uint32_t new_incoming_txt_size,
                                            uint32_t new_incoming_txt_res,
                                            uint32_t new_incoming_subs_size,
                                            uint32_t new_incoming_subs_res,
                                            uint32_t new_packet_sync_count,
                                            uint32_t new_incoming_file_size,
                                            uint32_t new_incoming_file_res)
{
    if (default_buffer_sizes_saved == false)
    {
        default_incoming_txt_res    = captrans_incoming_res_txt;
        default_incoming_subs_size  = captrans_incoming_buf_subs;
        default_incoming_subs_res   = captrans_incoming_res_subs;
        default_packet_sync_count   = captrans_packet_sync_count;
        default_incoming_file_size  = captrans_incoming_buf_file;
        default_incoming_file_res   = captrans_incoming_res_file;

        default_buffer_sizes_saved = true;
    }

    if (new_incoming_txt_res != 0U)
    {
        captrans_incoming_res_txt = new_incoming_txt_res;
    }

    if (new_incoming_subs_size != 0U)
    {
        captrans_incoming_buf_subs = new_incoming_subs_size;
    }

    if (new_incoming_subs_res != 0U)
    {
        captrans_incoming_res_subs = new_incoming_subs_res;
    }

    if (new_packet_sync_count != 0U)
    {
        captrans_packet_sync_count = new_packet_sync_count;

        if (new_packet_sync_count == CAPTRANS_TEST_LOCK_JOB_SEMAPHORE)
        {
            f_captrans_input_list_sem_timeout = 0;
            f_captrans_control_gob_list_sem_timeout = 0;
            /* This is a dirty hijack of this function to lock the CAPTRANS job list sem */
            default_packet_sync_count += CAPTRANS_TEST_LOCK_JOB_SEMAPHORE;
            (void)sem_wait(&captrans_input_list_sem);
            (void)sem_wait(&captrans_job_list_sem);
        }
    }

    if (new_incoming_file_size != 0U)
    {
        captrans_incoming_buf_file = new_incoming_file_size;
    }

    if (new_incoming_file_res != 0U)
    {
        captrans_incoming_res_file = new_incoming_file_res;
    }
}

/** @brief CAPTRANS_TEST_RestoreConfigData
  * Allows the test client to restore the default buffer sizes.
  */
void CAPTRANS_TEST_RestoreConfigData(void)
{
    if (default_buffer_sizes_saved == true)
    {
        captrans_incoming_res_txt    = default_incoming_txt_res;
        captrans_incoming_buf_subs   = default_incoming_subs_size;
        captrans_incoming_res_subs   = default_incoming_subs_res;
        captrans_packet_sync_count   = default_packet_sync_count;

        if (default_packet_sync_count >= CAPTRANS_TEST_LOCK_JOB_SEMAPHORE)
        {
            /* The OverrideConfigData function must have been hijacked to lock the sem */
            default_packet_sync_count -= CAPTRANS_TEST_LOCK_JOB_SEMAPHORE;
            captrans_packet_sync_count = default_packet_sync_count;
            (void)sem_post(&captrans_input_list_sem);
            f_captrans_input_list_sem_timeout = CAPTRANS_SEM_TIMEOUT;
            (void)sem_post(&captrans_job_list_sem);
            f_captrans_control_gob_list_sem_timeout = CAPTRANS_SEM_TIMEOUT;
        }

        captrans_incoming_buf_file = default_incoming_file_size;
        captrans_incoming_res_file = default_incoming_file_res;
    }
}



/** @brief CAPTRANS_TEST_LoadPesData
  * Allows the test client to load a pes data file for use in tests.
  */
SYSTEM_STATUS CAPTRANS_TEST_LoadPesData(uint32_t new_data_len,
                                                    uint8_t *new_data,
                                                    bool reset_STC)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    if (new_data != NULL)
    {
        (void)sem_wait(&captrans_test_pes_data_sem);
        captrans_test_pes_data = new_data;
        captrans_test_pes_data_len = new_data_len;
        (void)sem_post(&captrans_test_pes_data_sem);
        status = CAPTRANS_STATUS_OK;
    }

    if(reset_STC)
    {
        CAPTRANS_TEST_SetCurrentStreamTime(MCM_MEDIACONN_HANDLE_INVALID, 0U, 22500U, true);   /* Reinitialise to 250ms every time we load new pes data */
    }

    return status;
}


/** @brief CAPTRANS_TEST_PlayDataStream
  * Simulates the playout of a data stream.
  * In the case where test_control = FORCE_DISCARD, the stream is played out 3 times in total
  * with a DATA_DISCARDED event being sent to CAPTRANS between each playout. On the first
  * occasion CAPTRANS will find that there is no data left in the driver buffer but, on
  * the second occasion, 5 bytes will be waiting there. This is to maximise code coverage.
  */
SYSTEM_STATUS CAPTRANS_TEST_PlayDataStream(MPM_ESDECODE_STREAM_HANDLE stream_handle, uint32_t test_control)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint8_t garbage[] = {0x11U, 0x22U, 0x33U, 0x44U, 0x55U};
    uint8_t *temp_pes_data;
    uint32_t temp_pes_data_len;
    uint32_t num_loops = 1U;
    uint32_t i;
    bool do_discard = false;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PlayDataStream");

    if (sem_init(&resultWait, 0, 0U) != 0)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Failed to init semaphore"));
    }

    ioctlCheckingEnabled = true;

    if (test_control & CAPTRANS_TEST_CONTROL_FORCE_DISCARD)
    {
        num_loops = 3U;
        do_discard = true;
    }

    for (i = 0U; i < num_loops; i++)
    {
        captrans_test_pes_data_index = 0U;
        num_bytes_to_read = 50U;

        /* Loop simulates repeated events from drivers indicating that data is available */
        (void)sem_wait(&captrans_test_pes_data_sem);
        while (captrans_test_pes_data_index < captrans_test_pes_data_len)
        {
            CAPTRANS_TEST_setIoctlDetails(ioctls_processData);

            /* Now simulate event from drivers */
            CAPTRANS_TEST_injectPollData(2, 1, POLLIN);
            (void)sem_post(&captrans_test_pes_data_sem);
            if (sem_wait(&resultWait) != 0)
            {
                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Failed to obtain semaphore"));
                status = CAPTRANS_STATUS_NOT_OK;
                break;
            }
            (void)sem_wait(&captrans_test_pes_data_sem);
        }
        (void)sem_post(&captrans_test_pes_data_sem);

        if (do_discard == true)
        {
            if (i == 0U)
            {
                /* Send DATA_DISCARDED event */
                captrans_test_control = CAPTRANS_TEST_FORCE_DISCARD;
                CAPTRANS_TEST_injectPollData(2, 1, POLLIN);

                /* No point in waiting for sem - just sleep until it has been handled */
                (void)sleep(1U);
                captrans_test_control = CAPTRANS_TEST_UNDEF;
                (void)sleep(1U);
            }
            else
            {
                (void)sem_wait(&captrans_test_pes_data_sem);
                temp_pes_data     = captrans_test_pes_data;
                temp_pes_data_len = captrans_test_pes_data_len;

                memcpy(captrans_test_pes_data, garbage, sizeof(garbage));
                captrans_test_pes_data_len      = sizeof(garbage);

                /* Send DATA_DISCARDED event */
                captrans_test_control = CAPTRANS_TEST_FORCE_DISCARD;
                CAPTRANS_TEST_injectPollData(0, 1, POLLIN);
                (void)sem_post(&captrans_test_pes_data_sem);
                if (sem_wait(&resultWait) != 0)
                {
                    DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Failed to obtain semaphore"));
                    status = CAPTRANS_STATUS_NOT_OK;
                    break;
                }
                (void)sleep(1U);  /* In case server has to do 2 reads */
                captrans_test_control = CAPTRANS_TEST_UNDEF;

                (void)sem_wait(&captrans_test_pes_data_sem);
                captrans_test_pes_data          = temp_pes_data;
                captrans_test_pes_data_len      = temp_pes_data_len;
                (void)sem_post(&captrans_test_pes_data_sem);
                do_discard = false;
            }
        }
    }

    ioctlCheckingEnabled = false;

    return status;
}

SYSTEM_STATUS CAPTRANS_TEST_PlayPesDataFromFile(MCM_MEDIACONN_HANDLE mediaconn_handle, MPM_ESDECODE_STREAM_HANDLE stream_handle, const char* filename)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    int fd = CAPTRANS_POSIX_ERROR;
    ClockValue stc;
    uint16_t data_len;
    bool b_first = true;
    xint64_t orig_PTS = i64zero;
    xint64_t tx_PTS = i64zero;
    xint64_t tx_ms = i64zero;
    ClockValue last_stc;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PlayPesDataFromFile");

    last_stc.high = 0U;
    last_stc.low = 0U;

    if (sem_init(&resultWait, 0, 0U) != 0)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Failed to init semaphore"));
    }

    fd = open(filename, 0);
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(fd,CAPTRANS_POSIX_ERROR);
    if(fd == CAPTRANS_POSIX_ERROR)
    {
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        /* read timestamp and header */
        while(status == CAPTRANS_STATUS_OK)
        {
            if(7 != read(fd, &f_file_buf[0], (size_t)7U))
            {
                break;
            }
            stc.high = f_file_buf[0];
            stc.low  = (uint32_t)((uint32_t)f_file_buf[1] << 24U);
            stc.low |= (uint32_t)((uint32_t)f_file_buf[2] << 16U);
            stc.low |= (uint32_t)((uint32_t)f_file_buf[3] << 8U);
            stc.low |= (uint32_t)f_file_buf[4];
            data_len  = (uint16_t)((uint16_t)f_file_buf[5] << 8U);
            data_len |= (uint16_t)f_file_buf[6];

            if((last_stc.high == 0U) && (last_stc.low == 0U))
            {
                last_stc = stc;
            }

            /* 100 ms notify interval */
            last_stc.low += 9000U;

            if(b_first)
            {
                orig_PTS = i32_to_xint64_t((int32_t)stc.high, stc.low);
                CAPTRANS_TEST_NotifyTranscodeTiming(mediaconn_handle, orig_PTS, tx_PTS, tx_ms);
                b_first = false;
            }
            else
            {
                (void)usleep(10000U);
            }

            while(last_stc.low < stc.low)
            {
                CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, last_stc.high, last_stc.low, false);
                /* 100 ms notify interval */
                last_stc.low += 9000U;
            }
            CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, stc.high, stc.low, false);

            if(data_len == (uint16_t)read(fd, f_file_buf, (size_t)data_len))
            {
                status = CAPTRANS_TEST_LoadPesData((uint32_t)data_len, f_file_buf, false);
                if(SYSTEM_STATUS_IS_OK(status))
                {
                    ioctlCheckingEnabled = true;
                    captrans_test_pes_data_index = 0U;
                    num_bytes_to_read = 500U;

                    /* Loop simulates repeated events from drivers indicating that data is available */
                    (void)sem_wait(&captrans_test_pes_data_sem);
                    while (captrans_test_pes_data_index < captrans_test_pes_data_len)
                    {
                        CAPTRANS_TEST_setIoctlDetails(ioctls_processData);

                        /* Now simulate event from drivers */
                        CAPTRANS_TEST_injectPollData(2, 1, POLLIN);
                        (void)sem_post(&captrans_test_pes_data_sem);
                        if (sem_wait(&resultWait) != 0)
                        {
                            (void)sem_wait(&captrans_test_pes_data_sem);
                            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Failed to obtain semaphore"));
                            status = CAPTRANS_STATUS_NOT_OK;
                            break;
                        }
                        (void)sem_wait(&captrans_test_pes_data_sem);
                    }
                    (void)sem_post(&captrans_test_pes_data_sem);
                    ioctlCheckingEnabled = false;
                }
            }
        }

        if(fd != CAPTRANS_POSIX_ERROR)
        {
            close(fd);
        }
    }
    return status;
}

#if 0
SYSTEM_STATUS CAPTRANS_TEST_PlayUserDataFromFile(MCM_MEDIACONN_HANDLE mediaconn_handle, MPM_ESDECODE_STREAM_HANDLE stream_handle, const char* filename)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    int fd = CAPTRANS_POSIX_ERROR;
    ClockValue stc;
    ClockValue pts;
    uint16_t data_len;
    bool b_first = true;
    xint64_t orig_PTS = i64zero;
    xint64_t tx_PTS = i64zero;
    xint64_t tx_ms = i64zero;
    ClockValue last_stc;
    uint32_t size;
    uint32_t occupancy;
    uint32_t last_occupancy;
    uint32_t loop_count;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PlayUserDataFromFile");

    last_stc.high = 0U;
    last_stc.low = 0U;

    if (sem_init(&resultWait, 0, 0U) != 0)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Failed to init semaphore"));
    }

    fd = open(filename, 0);
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(fd,CAPTRANS_POSIX_ERROR);
    if(fd == CAPTRANS_POSIX_ERROR)
    {
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        /* read timestamp and header */
        while(status == CAPTRANS_STATUS_OK)
        {
            if(12 != read(fd, &f_file_buf[0], (size_t)12U))
            {
                break;
            }
            stc.high = f_file_buf[0];
            stc.low  = (uint32_t)((uint32_t)f_file_buf[1] << 24U);
            stc.low |= (uint32_t)((uint32_t)f_file_buf[2] << 16U);
            stc.low |= (uint32_t)((uint32_t)f_file_buf[3] << 8U);
            stc.low |= (uint32_t)f_file_buf[4];
            pts.high = f_file_buf[5];
            pts.low  = (uint32_t)((uint32_t)f_file_buf[6] << 24U);
            pts.low |= (uint32_t)((uint32_t)f_file_buf[7] << 16U);
            pts.low |= (uint32_t)((uint32_t)f_file_buf[8] << 8U);
            pts.low |= (uint32_t)f_file_buf[9];
            data_len  = (uint16_t)((uint16_t)f_file_buf[10] << 8U);
            data_len |= (uint16_t)f_file_buf[11];

            if((last_stc.high == 0U) && (last_stc.low == 0U))
            {
                last_stc = stc;
            }

            /* 100 ms notify interval */
            last_stc.low += 9000U;

            if(b_first)
            {
                orig_PTS = i32_to_xint64_t((int32_t)stc.high, stc.low);
                CAPTRANS_TEST_NotifyTranscodeTiming(mediaconn_handle, orig_PTS, tx_PTS, tx_ms);
                b_first = false;
            }

            while(last_stc.low < stc.low)
            {
                CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, last_stc.high, last_stc.low, false);
                /* 100 ms notify interval */
                last_stc.low += 9000U;
                (void)usleep(CAPTRANS_TEST_HUNDREDTHTH_OF_A_SECOND);
            }
            CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, stc.high, stc.low, false);

            if(data_len == (uint16_t)read(fd, f_file_buf, (size_t)data_len))
            {
                size = 0U;
                occupancy = 0U;
                (void)CAPTRANS_TEST_GetSubBufferState(stream_handle, &size, &occupancy);
                while(data_len > (size - occupancy))
                {
                    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
                    (void)CAPTRANS_TEST_GetSubBufferState(stream_handle, &size, &occupancy);
                }

                status = CAPTRANS_TEST_WriteSubDataEx(stream_handle,pts,(const uint8_t*)f_file_buf,(uint32_t)data_len);
                if(SYSTEM_STATUS_IS_OK(status))
                {
                    status = CAPTRANS_STATUS_OK;
                }
                (void)usleep(1000U);
            }
        }

        size = 0U;
        occupancy = 1U;
        last_occupancy = 2U;
        loop_count = 0U;
        (void)CAPTRANS_TEST_GetSubBufferState(stream_handle, &size, &occupancy);
        while(occupancy > 0u)
        {
            (void)sleep(1u);

            CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, last_stc.high, last_stc.low, false);
            /* 100 ms notify interval */
            last_stc.low += 9000U;

            (void)CAPTRANS_TEST_GetSubBufferState(stream_handle, &size, &occupancy);
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID,("waiting for %u bytes to be read", occupancy));
            if((occupancy != 0U) && (last_occupancy == occupancy))
            {
                loop_count++;
                if(loop_count == 5U)
                {
                    break;
                }
            }
            else
            {
                loop_count = 0U;
            }

            last_occupancy = occupancy;
        }

        if(fd != CAPTRANS_POSIX_ERROR)
        {
            close(fd);
        }
    }
    return status;
}
#endif

uint32_t xint64_t_low(const xint64_t * origin)
{
    return (unsigned long) (*origin);
}

int32_t xint64_t_high(const xint64_t * origin)
{
    return (long)((*origin) >> 32);
}

xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low)
{
    return (((xint64_t) origin_high) << 32U) | (xint64_t)origin_low ;
}


typedef struct CAPTRANS_TEST_ChunkListInput_tag
{
    const CAPTRANS_UTILS_ChunkList* chunk_list;
    uint32_t bytes_read;
    uint32_t bits_read;
}CAPTRANS_TEST_ChunkListInput;

static void CAPTRANS_TEST_PNGEncodeError(png_structp png_ptr, png_const_charp error)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PNGEncodeError");
    CAPTRANS_ARG_COULD_BE_CONST(png_ptr);

    CAPTRANS_TEST_CU_FAIL(error);
}

static const uint8_t rfc4648_base64_unmap[128] = {
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x3EU, 0x00U, 0x00U, 0x00U, 0x3FU,
    0x34U, 0x35U, 0x36U, 0x37U, 0x38U, 0x39U, 0x3AU, 0x3BU, 0x3CU, 0x3DU, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U, 0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU,
    0x0FU, 0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U, 0x18U, 0x19U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x1AU, 0x1BU, 0x1CU, 0x1DU, 0x1EU, 0x1FU, 0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U, 0x28U,
    0x29U, 0x2AU, 0x2BU, 0x2CU, 0x2DU, 0x2EU, 0x2FU, 0x30U, 0x31U, 0x32U, 0x33U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
};

static bool CAPTRANS_TEST_ChunkListInputReadNextByte(CAPTRANS_TEST_ChunkListInput* chunk_list_input, CAPTRANS_UTILS_ChunkList** current, uint32_t* offset)
{
    chunk_list_input->bytes_read++;
    *offset = *offset + 1U;
    if(*offset >= (*current)->chunk_length)
    {
        *offset = 0U;
        *current = (*current)->next;
        if((*current) == chunk_list_input->chunk_list)
        {
            return false;
        }
    }
    if((*current)->chunk_data[*offset] == 0x3dU)
    {
        return false;
    }
    if(((*current)->chunk_data[*offset] == 0x0AU) || ((*current)->chunk_data[*offset] == 0x0DU))
    {
        return CAPTRANS_TEST_ChunkListInputReadNextByte(chunk_list_input, current, offset);
    }
    return true;
}

#if 1
static void CAPTRANS_TEST_ChunkListInputRead(png_structp png_ptr, png_bytep outBytes, png_size_t byteCountToRead)
{
    CAPTRANS_TEST_ChunkListInput* chunk_list_input = (CAPTRANS_TEST_ChunkListInput*)png_get_io_ptr(png_ptr);
    CAPTRANS_UTILS_ChunkList* current = chunk_list_input->chunk_list->next;
    uint32_t offset = chunk_list_input->bytes_read;
    bool err = false;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_ChunkListInputRead");
    CAPTRANS_ARG_COULD_BE_CONST(png_ptr);

    while(current != chunk_list_input->chunk_list)
    {
        if(offset <= current->chunk_length)
        {
            break;
        }
        offset -= current->chunk_length;
        current = current->next;
    }
    while((byteCountToRead != 0U) && (!err))
    {
        /* stuffing character */
        if(current->chunk_data[offset] == 0x3dU)
        {
            err = true;
        }
        if(chunk_list_input->bits_read == 0U)
        {
            *outBytes  = (uint8_t)(rfc4648_base64_unmap[current->chunk_data[offset] & 0x7FU] << 2U);
            if(!CAPTRANS_TEST_ChunkListInputReadNextByte(chunk_list_input, &current, &offset))
            {
                err = true;
            }
            *outBytes |= (uint8_t)(rfc4648_base64_unmap[current->chunk_data[offset] & 0x7FU] >> 4U);
            chunk_list_input->bits_read = 2U;
        }
        else if(chunk_list_input->bits_read == 2U)
        {
            *outBytes  = (uint8_t)(rfc4648_base64_unmap[current->chunk_data[offset] & 0x7FU] << 4U);
            if(!CAPTRANS_TEST_ChunkListInputReadNextByte(chunk_list_input, &current, &offset))
            {
                err = true;
            }
            *outBytes |= (uint8_t)(rfc4648_base64_unmap[current->chunk_data[offset] & 0x7FU] >> 2U);
            chunk_list_input->bits_read = 4U;
        }
        else
        {
            *outBytes  = (uint8_t)(rfc4648_base64_unmap[current->chunk_data[offset] & 0x7FU] << 6U);
            if(!CAPTRANS_TEST_ChunkListInputReadNextByte(chunk_list_input, &current, &offset))
            {
                err = true;
            }
            *outBytes |= (uint8_t)(rfc4648_base64_unmap[current->chunk_data[offset] & 0x7FU]      );
            /* still valid if we reach end oc chunklist */
            (void)CAPTRANS_TEST_ChunkListInputReadNextByte(chunk_list_input, &current, &offset);
            chunk_list_input->bits_read = 0U;
        }
        byteCountToRead--;
        outBytes++;
    }

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(byteCountToRead, 0U);
    CAPTRANS_TEST_CU_ASSERT_FALSE(err);
}

bool CAPTRANS_TEST_PNGCheck(const CAPTRANS_UTILS_ChunkList *base64PngData, const uint8_t *bmp_data, const uint8_t (*clut)[4], uint16_t clut_count, uint16_t width, uint16_t height)
{
    CAPTRANS_TEST_ChunkListInput chunk_list_input;
    png_structp png_ptr = NULL;
    png_infop info_ptr = NULL;
    uint32_t bytesPerRow;
    uint32_t w;
    uint32_t h;
    uint32_t pixel_index;
    uint32_t row_index;
    uint32_t col_index;
    uint32_t byte_index;
    uint8_t* rowData;
    bool data_valid = true;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PNGCheck");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    chunk_list_input.chunk_list = base64PngData;
    chunk_list_input.bytes_read = 0U;
    chunk_list_input.bits_read = 0U;

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, CAPTRANS_TEST_PNGEncodeError, CAPTRANS_TEST_PNGEncodeError);
    info_ptr = png_create_info_struct(png_ptr);

    png_set_read_fn(png_ptr, &chunk_list_input, CAPTRANS_TEST_ChunkListInputRead);
    png_set_sig_bytes(png_ptr, 0);

    png_read_info(png_ptr, info_ptr);
    png_set_palette_to_rgb(png_ptr);
    png_set_tRNS_to_alpha(png_ptr);

    w = (uint32_t)png_get_image_width(png_ptr, info_ptr);
    h = (uint32_t)png_get_image_height(png_ptr, info_ptr);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(w,width);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(h,height);

    if((w == width) && (h == height))
    {
        bytesPerRow = 4U*(uint32_t)width;
        rowData = (uint8_t*)MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, bytesPerRow);

        pixel_index = 0U;
        /* read single row at a time */
        for(row_index = 0U; row_index < height; ++row_index)
        {
            png_read_row(png_ptr, (png_bytep)rowData, NULL);

            byte_index = 0U;
            for(col_index = 0U; col_index < (uint32_t)width; ++col_index)
            {
                if(byte_index >= bytesPerRow)
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("byte_index >= bytesPerRow"));
                    data_valid = false;
                    break;
                }
                if(clut[bmp_data[pixel_index]][0] != rowData[byte_index   ])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("red[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][0], rowData[byte_index   ]));
                    data_valid = false;
                }
                if(clut[bmp_data[pixel_index]][1] != rowData[byte_index+1U])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("green[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][1], rowData[byte_index+1U]));
                    data_valid = false;
                }
                if(clut[bmp_data[pixel_index]][2] != rowData[byte_index+2U])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("blue[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][1], rowData[byte_index+2U]));
                    data_valid = false;
                }
                if(clut[bmp_data[pixel_index]][3] != rowData[byte_index+3U])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("alpha[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][1], rowData[byte_index+3U]));
                    data_valid = false;
                }
                pixel_index++;
                byte_index+=4U;
            }
            CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(byte_index, bytesPerRow);
        }
        CAPTRANS_TEST_CU_ASSERT_TRUE(data_valid);

        (void)MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, rowData);
    }
    else
    {
        data_valid = false;
    }
    png_destroy_read_struct(&png_ptr, &info_ptr, NULL);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
    return data_valid;
}

#endif
uint8_t CAPTRANS_TEST_TTX_OddParity(uint8_t data)
{
    uint8_t data_out = 0U;
    uint8_t parity;

    data_out |= (uint8_t)(((uint8_t)(data      ) & 1U) << 7U);
    data_out |= (uint8_t)(((uint8_t)(data >> 1U) & 1U) << 6U);
    data_out |= (uint8_t)(((uint8_t)(data >> 2U) & 1U) << 5U);
    data_out |= (uint8_t)(((uint8_t)(data >> 3U) & 1U) << 4U);
    data_out |= (uint8_t)(((uint8_t)(data >> 4U) & 1U) << 3U);
    data_out |= (uint8_t)(((uint8_t)(data >> 5U) & 1U) << 2U);
    data_out |= (uint8_t)(((uint8_t)(data >> 6U) & 1U) << 1U);

    parity = data_out | 0x01U;

    parity = (uint8_t)((parity & 0xF0U) >> 4U) ^ (parity & 0x0FU);
    parity = (uint8_t)((parity & 0x0CU) >> 2U) ^ (parity & 0x03U);
    parity = (uint8_t)((parity & 0x02U) >> 1U) ^ (parity & 0x01U);

    data_out |= (uint8_t)(parity & 0x1U);

    return data_out;
}

uint8_t CAPTRANS_TEST_TTX_Hamming_8_4(uint8_t data)
{
    uint8_t data_out = 0U;
    uint8_t parity1;
    uint8_t parity2;
    uint8_t parity3;
    uint8_t parity4;

    data_out |= (uint8_t)(((uint8_t)(data      ) & 1U) << 6U);
    data_out |= (uint8_t)(((uint8_t)(data >> 1U) & 1U) << 4U);
    data_out |= (uint8_t)(((uint8_t)(data >> 2U) & 1U) << 2U);
    data_out |= (uint8_t)(((uint8_t)(data >> 3U) & 1U)      );

    parity1 = (1U ^ ((uint8_t)(data      ) & 1U)) ^ (((uint8_t)(data >> 2U) & 1U) ^ ((uint8_t)(data >> 3U) & 1U));
    parity2 = (1U ^ ((uint8_t)(data      ) & 1U)) ^ (((uint8_t)(data >> 1U) & 1U) ^ ((uint8_t)(data >> 3U) & 1U));
    parity3 = (1U ^ ((uint8_t)(data      ) & 1U)) ^ (((uint8_t)(data >> 1U) & 1U) ^ ((uint8_t)(data >> 2U) & 1U));

    data_out |= (uint8_t)((parity1 & 0x1U) << 7U);
    data_out |= (uint8_t)((parity2 & 0x1U) << 5U);
    data_out |= (uint8_t)((parity3 & 0x1U) << 3U);

    parity4 = data_out | 0x02U;

    parity4 = (uint8_t)((parity4 & 0xF0U) >> 4U) ^ (parity4 & 0x0FU);
    parity4 = (uint8_t)((parity4 & 0x0CU) >> 2U) ^ (parity4 & 0x03U);
    parity4 = (uint8_t)((parity4 & 0x02U) >> 1U) ^ (parity4 & 0x01U);

    data_out |= (uint8_t)((parity4 & 0x1U) << 1U);

    return data_out;
}

uint8_t CAPTRANS_TEST_TTX_Hamming_24_18(uint32_t data, uint8_t* data_out)
{
    uint8_t parity1;
    uint8_t parity2;
    uint8_t parity3;
    uint8_t parity4;
    uint8_t parity5;
    uint8_t parity6;

    data_out[0] = 0U;
    data_out[1] = 0U;
    data_out[2] = 0U;

    data_out[0] |= (uint8_t)(((uint8_t)(data       ) & 1U) << 5U);
    data_out[0] |= (uint8_t)(((uint8_t)(data >>  1U) & 1U) << 3U);
    data_out[0] |= (uint8_t)(((uint8_t)(data >>  2U) & 1U) << 2U);
    data_out[0] |= (uint8_t)(((uint8_t)(data >>  3U) & 1U) << 1U);

    data_out[1] |= (uint8_t)(((uint8_t)(data >>  4U) & 1U) << 7U);
    data_out[1] |= (uint8_t)(((uint8_t)(data >>  5U) & 1U) << 6U);
    data_out[1] |= (uint8_t)(((uint8_t)(data >>  6U) & 1U) << 5U);
    data_out[1] |= (uint8_t)(((uint8_t)(data >>  7U) & 1U) << 4U);
    data_out[1] |= (uint8_t)(((uint8_t)(data >>  8U) & 1U) << 3U);
    data_out[1] |= (uint8_t)(((uint8_t)(data >>  9U) & 1U) << 2U);
    data_out[1] |= (uint8_t)(((uint8_t)(data >> 10U) & 1U) << 1U);

    data_out[2] |= (uint8_t)(((uint8_t)(data >> 11U) & 1U) << 7U);
    data_out[2] |= (uint8_t)(((uint8_t)(data >> 12U) & 1U) << 6U);
    data_out[2] |= (uint8_t)(((uint8_t)(data >> 13U) & 1U) << 5U);
    data_out[2] |= (uint8_t)(((uint8_t)(data >> 14U) & 1U) << 4U);
    data_out[2] |= (uint8_t)(((uint8_t)(data >> 15U) & 1U) << 3U);
    data_out[2] |= (uint8_t)(((uint8_t)(data >> 16U) & 1U) << 2U);
    data_out[2] |= (uint8_t)(((uint8_t)(data >> 17U) & 1U) << 1U);

    parity1 = ((((                         1U) ^ ((uint8_t)(data       ) & 1U)) ^ (((uint8_t)(data >>  1U) & 1U) ^ ((uint8_t)(data >>  3U) & 1U))) ^
                ((((uint8_t)(data >>  4U) & 1U) ^ ((uint8_t)(data >>  6U) & 1U)) ^ (((uint8_t)(data >>  8U) & 1U) ^ ((uint8_t)(data >> 10U) & 1U)))) ^
                ((((uint8_t)(data >> 11U) & 1U) ^ ((uint8_t)(data >> 13U) & 1U)) ^ (((uint8_t)(data >> 15U) & 1U) ^ ((uint8_t)(data >> 17U) & 1U)));

    parity2 = ((((                         1U) ^ ((uint8_t)(data       ) & 1U)) ^ (((uint8_t)(data >>  2U) & 1U) ^ ((uint8_t)(data >>  3U) & 1U))) ^
                ((((uint8_t)(data >>  5U) & 1U) ^ ((uint8_t)(data >>  6U) & 1U)) ^ (((uint8_t)(data >>  9U) & 1U) ^ ((uint8_t)(data >> 10U) & 1U)))) ^
                ((((uint8_t)(data >> 12U) & 1U) ^ ((uint8_t)(data >> 13U) & 1U)) ^ (((uint8_t)(data >> 16U) & 1U) ^ ((uint8_t)(data >> 17U) & 1U)));

    parity3 = ((((                         1U) ^ ((uint8_t)(data >>  1U) & 1U)) ^ (((uint8_t)(data >>  2U) & 1U) ^ ((uint8_t)(data >>  3U) & 1U))) ^
                ((((uint8_t)(data >>  7U) & 1U) ^ ((uint8_t)(data >>  8U) & 1U)) ^ (((uint8_t)(data >>  9U) & 1U) ^ ((uint8_t)(data >> 10U) & 1U)))) ^
                ((((uint8_t)(data >> 14U) & 1U) ^ ((uint8_t)(data >> 15U) & 1U)) ^ (((uint8_t)(data >> 16U) & 1U) ^ ((uint8_t)(data >> 17U) & 1U)));

    parity4 = ((((                         1U) ^ ((uint8_t)(data >>  4U) & 1U)) ^ (((uint8_t)(data >>  5U) & 1U) ^ ((uint8_t)(data >>  6U) & 1U))) ^
               ((((uint8_t)(data >>  7U) & 1U) ^ ((uint8_t)(data >>  8U) & 1U)) ^ (((uint8_t)(data >>  9U) & 1U) ^ ((uint8_t)(data >> 10U) & 1U))));

    parity5 = ((((                         1U) ^ ((uint8_t)(data >> 11U) & 1U)) ^ (((uint8_t)(data >> 12U) & 1U) ^ ((uint8_t)(data >> 13U) & 1U))) ^
               ((((uint8_t)(data >> 14U) & 1U) ^ ((uint8_t)(data >> 15U) & 1U)) ^ (((uint8_t)(data >> 16U) & 1U) ^ ((uint8_t)(data >> 17U) & 1U))));

    data_out[0] |= (uint8_t)((parity1 & 0x1U) << 7U);
    data_out[0] |= (uint8_t)((parity2 & 0x1U) << 6U);
    data_out[0] |= (uint8_t)((parity3 & 0x1U) << 4U);
    data_out[0] |= (uint8_t)((parity4 & 0x1U)      );

    data_out[1] |= (parity5 & 0x1U);

    parity1 = data_out[0];
    parity1 = (uint8_t)((parity1 & 0xF0U) >> 4U) ^ (parity1 & 0x0FU);
    parity1 = (uint8_t)((parity1 & 0x0CU) >> 2U) ^ (parity1 & 0x03U);
    parity1 = (uint8_t)((parity1 & 0x02U) >> 1U) ^ (parity1 & 0x01U);

    parity2 = data_out[1];
    parity2 = (uint8_t)((parity2 & 0xF0U) >> 4U) ^ (parity2 & 0x0FU);
    parity2 = (uint8_t)((parity2 & 0x0CU) >> 2U) ^ (parity2 & 0x03U);
    parity2 = (uint8_t)((parity2 & 0x02U) >> 1U) ^ (parity2 & 0x01U);

    parity3 = data_out[2] | 0x01U;
    parity3 = (uint8_t)((parity3 & 0xF0U) >> 4U) ^ (parity3 & 0x0FU);
    parity3 = (uint8_t)((parity3 & 0x0CU) >> 2U) ^ (parity3 & 0x03U);
    parity3 = (uint8_t)((parity3 & 0x02U) >> 1U) ^ (parity3 & 0x01U);

    parity6 = (parity1 ^ parity2) ^ parity3;
    data_out[2] |= (parity6 & 0x1U);

    return 3U;
}

uint8_t CAPTRANS_TEST_TTX_MakePacket(uint8_t magazine, uint8_t packet_number, uint8_t *data)
{
    uint8_t pos = 0U;

    data[pos++] = 0x10U; /* data_identifier: EBU Teletext */
    data[pos++] = 0x03U; /* data_unit_id: EBU Teletext subtitle data */
    data[pos++] = 0x2CU; /* data_unit_length: 44 */
    data[pos++] = 0xF5U; /* 1st field line 21 */

    data[pos++] = 0xE4U; /* Framing code */

    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4((magazine & 7U) | (uint8_t)((packet_number & 0x1U) << 3U));
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4((uint8_t)((packet_number & 0x1EU) >> 1U));

    return pos;
}

void CAPTRANS_TEST_TTX_MakePageHeaderPacket(uint8_t magazine, uint8_t page, uint16_t page_subcode, uint16_t control_bits, const uint8_t *codes, uint8_t *data)
{
    uint8_t pos;
    uint8_t temp;

    pos = CAPTRANS_TEST_TTX_MakePacket(magazine, 0U, data);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4((uint8_t)(page >> 4) & 0x0FU);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(page & 0x0FU);

    temp = (uint8_t)(page_subcode & 0x000FU);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(temp);

    temp = (uint8_t)(uint16_t)((page_subcode & 0x0070U) >>  4U);
    temp |= (uint8_t)(control_bits & 0x008U);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(temp);

    temp = (uint8_t)(uint16_t)((page_subcode & 0x0780U) >>  7U);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(temp);

    temp = (uint8_t)(uint16_t)((page_subcode & 0x1800U) >> 11U);
    temp |= (uint8_t)(uint16_t)((control_bits & 0x030U) >> 2U);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(temp);

    temp = (uint8_t)(uint16_t)((control_bits & 0x3C0U) >> 6U);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(temp);

    temp = (uint8_t)(uint16_t)((control_bits & 0x3C00U) >> 10U);
    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(temp);

    for(temp = 0U; temp < 32U; temp++)
    {
        data[pos++] = CAPTRANS_TEST_TTX_OddParity(codes[temp]);
    }


}

void CAPTRANS_TEST_TTX_MakeNormalPacket(uint8_t magazine, uint8_t packet_number,  const uint8_t *codes, uint8_t *data)
{
    uint8_t pos;
    uint8_t temp;

    pos = CAPTRANS_TEST_TTX_MakePacket(magazine, packet_number, data);

    for(temp = 0U; temp < 40U; temp++)
    {
        data[pos++] = CAPTRANS_TEST_TTX_OddParity(codes[temp]);
    }
}

void CAPTRANS_TEST_TTX_MakeEnhancementDataPacket(uint8_t magazine, uint8_t packet_number,  uint8_t designation_code, const uint32_t *triplets, uint8_t *data)
{
    uint8_t pos;
    uint8_t temp;

    pos = CAPTRANS_TEST_TTX_MakePacket(magazine, packet_number, data);

    data[pos++] = CAPTRANS_TEST_TTX_Hamming_8_4(designation_code);

    for(temp = 0U; temp < 13U; temp++)
    {
        pos += CAPTRANS_TEST_TTX_Hamming_24_18(triplets[temp], &data[pos]);
    }
}

void CAPTRANS_TEST_TTX_MakeX26(uint8_t magazine, uint8_t designation_code, uint8_t count, const uint8_t (*amd)[3], uint8_t *data)
{
    uint32_t triplets[13] = {0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U};
    uint8_t temp;

    for(temp = 0U; temp < count; temp++)
    {
        if(temp >= 13U)
        {
            break;
        }
        triplets[temp]  = ((uint32_t)amd[temp][0] & 0x3FU);
        triplets[temp] |= ((uint32_t)amd[temp][1] & 0x1FU) << 6U;
        triplets[temp] |= ((uint32_t)amd[temp][2] & 0x7FU) << 11U;
    }

    CAPTRANS_TEST_TTX_MakeEnhancementDataPacket(magazine, 26U, designation_code, triplets, data);
}

void CAPTRANS_TEST_TTX_MakeX28(uint8_t magazine, uint8_t primary, uint8_t secondary, uint8_t *data)
{
    uint32_t triplets[13] = {0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U};

    triplets[0]  = ((uint32_t)primary & 0x7FU) << 7U;
    triplets[0] |= ((uint32_t)secondary & 0x0FU) << 14U;
    triplets[1]  = ((uint32_t)secondary & 0x70U) >> 4U;

    CAPTRANS_TEST_TTX_MakeEnhancementDataPacket(magazine, 28U, 0U, triplets, data);
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(uint8_t* buf, const uint8_t data, uint8_t bits, uint8_t *bit_pos)
{
    uint32_t rv = 0U;

    if(*bit_pos == 0U)
    {
        buf[rv]  = (uint8_t)(data << (8U - bits));
        *bit_pos = 8U - bits;
    }
    else
    {
        if(*bit_pos >= bits)
        {
            buf[rv] |= (uint8_t)(data << (*bit_pos - bits));
            *bit_pos -= bits;
        }
        else
        {
            buf[rv] |= (uint8_t)(data >> (bits - *bit_pos));
            bits -= *bit_pos;
            *bit_pos = 8U;
            rv++;

            buf[rv]  = (uint8_t)(data << (*bit_pos - bits));
            *bit_pos -= bits;
        }
    }
    if(*bit_pos == 0U)
    {
        rv++;
    }
    return rv;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_PageCompostionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint16_t r;

    buf[buf_pos++]  = p_segment->segment_data_field.page_composition.page_time_out;
    buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.page_composition.page_version_number & 0x0FU) << 4U);
    buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.page_composition.page_state & 0x03U) << 2U);
    buf[buf_pos++] |= 0x03U;
    for(r = 0U; r < p_segment->segment_data_field.page_composition.region_count; r++)
    {
        buf[buf_pos++]  = p_segment->segment_data_field.page_composition.region[r].region_id;
        buf[buf_pos++]  = 0xFFU;
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.page_composition.region[r].region_horizontal_address >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.page_composition.region[r].region_horizontal_address & 0x00FFU);
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.page_composition.region[r].region_vertical_address >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.page_composition.region[r].region_vertical_address & 0x00FFU);
    }

    return buf_pos;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_RegionCompostionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint16_t o;

    buf[buf_pos++]  = p_segment->segment_data_field.region_composition.region_id;
    buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.region_composition.region_version_number & 0x0FU) << 4U);
    if(p_segment->segment_data_field.region_composition.region_fill_flag)
    {
        buf[buf_pos  ] |= 0x04U;
    }
    buf[buf_pos++] |= 0x07U;
    buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.region_composition.region_width >> 8U));
    buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.region_composition.region_width & 0x00FFU);
    buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.region_composition.region_height >> 8U));
    buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.region_composition.region_height & 0x00FFU);
    buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.region_composition.region_level_of_compatibility & 0x07U) << 5U);
    buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.region_composition.region_depth & 0x07U) << 2U);
    buf[buf_pos++] |= 0x03U;
    buf[buf_pos++]  = p_segment->segment_data_field.region_composition.CLUT_id;
    buf[buf_pos++]  = p_segment->segment_data_field.region_composition.region_8_bit_pixel_code;
    buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.region_composition.region_4_bit_pixel_code & 0x0FU) << 4U);
    buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.region_composition.region_2_bit_pixel_code & 0x03U) << 2U);
    buf[buf_pos++] |= 0x03U;
    for(o = 0U; o < p_segment->segment_data_field.region_composition.object_count; o++)
    {
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.region_composition.object[o].object_id >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.region_composition.object[o].object_id & 0x00FFU);
        buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.region_composition.object[o].object_type & 0x03U) << 6U);
        buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.region_composition.object[o].object_provider_flag & 0x03U) << 4U);
        buf[buf_pos++] |= (uint8_t)(((uint16_t)(p_segment->segment_data_field.region_composition.object[o].object_horizontal_position >> 8U)) & 0x0FU);
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.region_composition.object[o].object_horizontal_position & 0x00FFU);
        buf[buf_pos++]  = 0xF0U;
        buf[buf_pos++]  = (uint8_t)(((uint16_t)(p_segment->segment_data_field.region_composition.object[o].object_vertical_position >> 8U)) & 0x0FU);
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.region_composition.object[o].object_vertical_position & 0x00FFU);
        if( (p_segment->segment_data_field.region_composition.object[o].object_type == 0x01U) ||
            (p_segment->segment_data_field.region_composition.object[o].object_type == 0x02U))
        {
            buf[buf_pos++]  = p_segment->segment_data_field.region_composition.object[o].foreground_pixel_code;
            buf[buf_pos++]  = p_segment->segment_data_field.region_composition.object[o].background_pixel_code;
        }
    }

    return buf_pos;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_ClutDefinitionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint16_t e;

    buf[buf_pos++]  = p_segment->segment_data_field.clut_definition.CLUT_id;
    buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.clut_definition.CLUT_version_number & 0x0FU) << 4U);
    buf[buf_pos++] |= 0x0FU;
    for(e = 0U; e < p_segment->segment_data_field.clut_definition.entry_count; e++)
    {
        buf[buf_pos++]  = p_segment->segment_data_field.clut_definition.entry[e].CLUT_entry_id;
        buf[buf_pos  ]  = 0x00U;
        if(p_segment->segment_data_field.clut_definition.entry[e]._2_bit_entry_CLUT_flag)
        {
            buf[buf_pos  ] |= 0x80U;
        }
        if(p_segment->segment_data_field.clut_definition.entry[e]._4_bit_entry_CLUT_flag)
        {
            buf[buf_pos  ] |= 0x40U;
        }
        if(p_segment->segment_data_field.clut_definition.entry[e]._8_bit_entry_CLUT_flag)
        {
            buf[buf_pos  ] |= 0x20U;
        }
        if(p_segment->segment_data_field.clut_definition.entry[e].full_range_flag)
        {
            buf[buf_pos  ] |= 0x01U;
        }
        buf[buf_pos++] |= 0x1EU;
        if(p_segment->segment_data_field.clut_definition.entry[e].full_range_flag)
        {
            buf[buf_pos++]  = p_segment->segment_data_field.clut_definition.entry[e].Y_value;
            buf[buf_pos++]  = p_segment->segment_data_field.clut_definition.entry[e].Cr_value;
            buf[buf_pos++]  = p_segment->segment_data_field.clut_definition.entry[e].Cb_value;
            buf[buf_pos++]  = p_segment->segment_data_field.clut_definition.entry[e].T_value;
        }
        else
        {
            buf[buf_pos  ]  = (uint8_t)(p_segment->segment_data_field.clut_definition.entry[e].Y_value & 0xFCU);
            buf[buf_pos++] |= (uint8_t)((p_segment->segment_data_field.clut_definition.entry[e].Cr_value & 0xC0U) >> 6U);
            buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.clut_definition.entry[e].Cr_value & 0x30U) << 2U);
            buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.clut_definition.entry[e].Cb_value & 0xF0U) >> 2U);
            buf[buf_pos++] |= (uint8_t)((p_segment->segment_data_field.clut_definition.entry[e].T_value & 0xC0U) >> 6U);
        }
    }

    return buf_pos;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlock(const CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock* p_pixel_data_sub_block, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint8_t bit_pos = 0U;
    uint32_t d;
    uint16_t run;
    uint8_t coded_run;

    buf[buf_pos++]  = p_pixel_data_sub_block->data_type;
    if(p_pixel_data_sub_block->data_type == 0x10U)
    {
        d = 0U;
        while(d < p_pixel_data_sub_block->data_count)
        {
            run = 1U;
            while((d+run) < p_pixel_data_sub_block->data_count)
            {
                if((p_pixel_data_sub_block->data[d] != p_pixel_data_sub_block->data[d+run]) ||
                    (run == 284U))
                {
                    break;
                }
                run++;
            }
            /* cannot code run == 11 */
            if(run == 11U)
            {
                run = 10U;
            }
            /* cannot code run == 28 */
            if(run == 28U)
            {
                run = 27U;
            }

            if(run < 3U)
            {
                if(p_pixel_data_sub_block->data[d] == 0x00U)
                {
                    if(run == 1U)
                    {
                        /* 2-bit_zero */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 2U, &bit_pos);
                        /* switch 1 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
                        /* switch 2 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);
                    }
                    else
                    {
                        /* 2-bit_zero */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 2U, &bit_pos);
                        /* switch 1 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
                        /* switch 2 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
                        /* switch 3 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 2U, &bit_pos);
                    }
                }
                else
                {
                    /* 2-bit_pixel-code */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 2U, &bit_pos);
                    if(run == 2U)
                    {
                        /* 2-bit_pixel-code */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 2U, &bit_pos);
                    }
                }
            }
            else
            {
                /* 2-bit_zero */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 2U, &bit_pos);
                if(run <= 10U)
                {
                    /* switch 1 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);

                    coded_run = (uint8_t)(run - 3U);
                    /* run_length_3-10 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 3U, &bit_pos);
                    /* 2-bit_pixel-code */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 2U, &bit_pos);
                }
                else
                {
                    /* switch 1 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
                    /* switch 2 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
                    if(run <= 27U)
                    {
                        /* switch 3 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x02U, 2U, &bit_pos);

                        coded_run = (uint8_t)(run - 12U);
                        /* run_length_3-10 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 4U, &bit_pos);
                        /* 2-bit_pixel-code */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 2U, &bit_pos);
                    }
                    else
                    {
                        /* switch 3 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x03U, 2U, &bit_pos);

                        coded_run = (uint8_t)(run - 29U);
                        /* run_length_29-284 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 8U, &bit_pos);
                        /* 2-bit_pixel-code */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 2U, &bit_pos);
                    }
                }
            }
            d += run;
        }

        /* 2-bit_zero */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 2U, &bit_pos);
        /* switch 1 */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
        /* switch 2 */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
        /* end_pixel_code_string */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 2U, &bit_pos);

        /* Byte Align */
        if(bit_pos != 0U)
        {
            buf_pos++;
        }
    }
    if(p_pixel_data_sub_block->data_type == 0x11U)
    {
        d = 0U;
        while(d < p_pixel_data_sub_block->data_count)
        {
            run = 1U;
            while((d+run) < p_pixel_data_sub_block->data_count)
            {
                if((p_pixel_data_sub_block->data[d] != p_pixel_data_sub_block->data[d+run]) ||
                    (run == 280U))
                {
                    break;
                }
                run++;
            }

            /* cannot code run == 8 and data != 0x00U */
            if((run == 8U) && (p_pixel_data_sub_block->data[d] != 0x00U))
            {
                run = 7U;
            }

            if((run <= 9U) && (p_pixel_data_sub_block->data[d] == 0x00U))
            {
                if(run == 1U)
                {
                    /* 4-bit_zero */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 4U, &bit_pos);
                    /* switch 1 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);
                    /* switch 2 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);
                    /* switch 3 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 2U, &bit_pos);
                }
                else if(run == 2U)
                {
                    /* 4-bit_zero */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 4U, &bit_pos);
                    /* switch 1 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);
                    /* switch 2 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);
                    /* switch 3 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 2U, &bit_pos);
                }
                else
                {
                    /* 4-bit_zero */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 4U, &bit_pos);
                    /* switch 1 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
                    coded_run = (uint8_t)(run - 2U);
                    /* run_length_3-9 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 3U, &bit_pos);
                }
            }
            else if(run < 3U)
            {
                /* 4-bit_pixel-code */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 4U, &bit_pos);
                if(run == 2U)
                {
                    /* 4-bit_pixel-code */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 4U, &bit_pos);
                }
            }
            else
            {
                /* 4-bit_zero */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 4U, &bit_pos);
                /* switch 1 */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);

                if(run <= 7U)
                {
                    /* switch 2 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);

                    coded_run = (uint8_t)(run - 4U);
                    /* run_length_3-9 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 2U, &bit_pos);
                    /* 4-bit_pixel-code */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 4U, &bit_pos);
                }
                else
                {
                    /* switch 2 */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);

                    if(run <= 24U)
                    {
                        /* switch 3 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x02U, 2U, &bit_pos);

                        coded_run = (uint8_t)(run - 9U);
                        /* run_length_3-10 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 4U, &bit_pos);
                        /* 4-bit_pixel-code */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 4U, &bit_pos);
                    }
                    else
                    {
                        /* switch 3 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x03U, 2U, &bit_pos);

                        coded_run = (uint8_t)(run - 25U);
                        /* run_length_29-284 */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 8U, &bit_pos);
                        /* 4-bit_pixel-code */
                        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 4U, &bit_pos);
                    }
                }
            }
            d += run;
        }

        /* 4-bit_zero */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 4U, &bit_pos);
        /* switch 1 */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
        /* end_of_string_signal */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 3U, &bit_pos);

        /* Byte Align */
        if(bit_pos != 0U)
        {
            buf_pos++;
        }
    }
    if(p_pixel_data_sub_block->data_type == 0x12U)
    {
        d = 0U;
        while(d < p_pixel_data_sub_block->data_count)
        {
            run = 1U;
            while((d+run) < p_pixel_data_sub_block->data_count)
            {
                if((p_pixel_data_sub_block->data[d] != p_pixel_data_sub_block->data[d+run]) ||
                    (run == 127U))
                {
                    break;
                }
                run++;
            }

            if(p_pixel_data_sub_block->data[d] == 0x00U)
            {
                /* 8-bit_zero */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 8U, &bit_pos);
                /* switch 1 */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);

                coded_run = (uint8_t)run;
                /* run_length_1-127 */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 7U, &bit_pos);
            }
            else if(run < 3U)
            {
                /* 8-bit_pixel-code */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 8U, &bit_pos);
                if(run == 2U)
                {
                    /* 8-bit_pixel-code */
                    buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 8U, &bit_pos);
                }
            }
            else
            {
                /* 8-bit_zero */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 8U, &bit_pos);
                /* switch 1 */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x01U, 1U, &bit_pos);

                coded_run = (uint8_t)run;
                /* run_length_3-127 */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], coded_run, 7U, &bit_pos);
                /* 8-bit_pixel-code */
                buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], p_pixel_data_sub_block->data[d], 8U, &bit_pos);
            }
            d += run;
        }

        /* 8-bit_zero */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 8U, &bit_pos);
        /* switch 1 */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 1U, &bit_pos);
        /* end_of_string_signal */
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlockPutBits(&buf[buf_pos], 0x00U, 7U, &bit_pos);

    }
    if(p_pixel_data_sub_block->data_type == 0x20U)
    {
        d = 0U;
        while(d < 4U)
        {
            buf[buf_pos  ]  = (uint8_t)((p_pixel_data_sub_block->data[d++] & 0x0FU) << 4U);
            buf[buf_pos++] |= (uint8_t)((p_pixel_data_sub_block->data[d++] & 0x0FU)      );
        }
    }
    if(p_pixel_data_sub_block->data_type == 0x21U)
    {
        memcpy(&buf[buf_pos], p_pixel_data_sub_block->data, (size_t)p_pixel_data_sub_block->data_count);
        buf_pos += p_pixel_data_sub_block->data_count;
    }
    if(p_pixel_data_sub_block->data_type == 0x22U)
    {
        memcpy(&buf[buf_pos], p_pixel_data_sub_block->data, (size_t)p_pixel_data_sub_block->data_count);
        buf_pos += p_pixel_data_sub_block->data_count;
    }

    return buf_pos;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_ObjectDataSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint16_t s;
    uint32_t top_pos = 0U;
    uint32_t bottom_pos = 0U;
    uint32_t top_start = 0U;
    uint32_t bottom_start = 0U;
    uint16_t top_len = 0U;
    uint16_t bottom_len = 0U;
    uint16_t c;

    buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.object_data.object_id >> 8U));
    buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.object_data.object_id & 0x00FFU);
    buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.object_data.object_version_number & 0x0FU) << 4U);
    buf[buf_pos  ] |= (uint8_t)((p_segment->segment_data_field.object_data.object_coding_method & 0x03U) << 3U);
    if(p_segment->segment_data_field.object_data.non_modifying_colour_flag)
    {
        buf[buf_pos  ] |= 0x02U;
    }
    buf[buf_pos++] |= 0x01U;
    if(p_segment->segment_data_field.object_data.object_coding_method == 0x00U)
    {
        top_pos = buf_pos;
        buf_pos += 2U;
        bottom_pos = buf_pos;
        buf_pos += 2U;

        top_start = buf_pos;
        for(s = 0U; s < p_segment->segment_data_field.object_data.top_field_data_block_count; s++)
        {
            buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlock(&p_segment->segment_data_field.object_data.top_field_data_block[s], &buf[buf_pos]);
        }
        top_len = (uint16_t)(buf_pos - top_start);
        buf[top_pos   ] = (uint8_t)((uint16_t)(top_len >> 8U));
        buf[top_pos+1U] = (uint8_t)(top_len & 0x00FFU);

        bottom_start = buf_pos;
        for(s = 0U; s < p_segment->segment_data_field.object_data.bottom_field_data_block_count; s++)
        {
            buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegmentPixelDataSubBlock(&p_segment->segment_data_field.object_data.bottom_field_data_block[s], &buf[buf_pos]);
        }
        bottom_len = (uint16_t)(buf_pos - bottom_start);
        buf[bottom_pos   ] = (uint8_t)((uint16_t)(bottom_len >> 8U));
        buf[bottom_pos+1U] = (uint8_t)(bottom_len & 0x00FFU);

        /* Word align */
        if(buf_pos & 0x1U)
        {
            buf[buf_pos++]  = 0x00U;
        }
    }
    if(p_segment->segment_data_field.object_data.object_coding_method == 0x01U)
    {
        buf[buf_pos++]  = p_segment->segment_data_field.object_data.number_of_codes;
        for(c = 0U; c < p_segment->segment_data_field.object_data.number_of_codes; c++)
        {
            buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.object_data.character_code[c] >> 8U));
            buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.object_data.character_code[c] & 0x00FFU);
        }
    }
    return buf_pos;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_DisplayDefinitionSegment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf)
{
    uint32_t buf_pos = 0U;

    buf[buf_pos  ]  = (uint8_t)((p_segment->segment_data_field.display_definition.dds_version_number & 0x0FU) << 4U);
    if(p_segment->segment_data_field.display_definition.display_window_flag)
    {
        buf[buf_pos  ] |= 0x04U;
    }
    buf[buf_pos++] |= 0x07U;
    buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.display_definition.display_width >> 8U));
    buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.display_definition.display_width & 0x00FFU);
    buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.display_definition.display_height >> 8U));
    buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.display_definition.display_height & 0x00FFU);
    if(p_segment->segment_data_field.display_definition.display_window_flag)
    {
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.display_definition.display_window_horizontal_position_minimum >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.display_definition.display_window_horizontal_position_minimum & 0x00FFU);
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.display_definition.display_window_horizontal_position_maximum >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.display_definition.display_window_horizontal_position_maximum & 0x00FFU);
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.display_definition.display_window_vertical_position_minimum >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.display_definition.display_window_vertical_position_minimum & 0x00FFU);
        buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->segment_data_field.display_definition.display_window_vertical_position_maximum >> 8U));
        buf[buf_pos++]  = (uint8_t)(p_segment->segment_data_field.display_definition.display_window_vertical_position_maximum & 0x00FFU);
    }

    return buf_pos;
}

static uint32_t CAPTRANS_TEST_DVB_WRITE_Segment(const CAPTRANS_TEST_DVB_Segment* p_segment, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint16_t segment_length = 0U;
    uint32_t segment_length_pos = 0U;

    /*  sync_byte: An 8-bit field that shall be coded with the value '0000 1111'. */
    buf[buf_pos++] = 0x0FU;
    /*  segment_type: This indicates the type of data contained in the segment data field. */
    buf[buf_pos++] = p_segment->segment_type;
    /*  page_id: The page_id identifies the subtitle service of the data contained in this subtitling_segment. */
    buf[buf_pos++]  = (uint8_t)((uint16_t)(p_segment->page_id >> 8U));
    buf[buf_pos++]  = (uint8_t)(p_segment->page_id & 0x00FFU);
    /*  The segment_length shall specify the number of bytes contained in the immediately following segment_data_field. */
    segment_length_pos = buf_pos;
    buf_pos += 2U;

    switch(p_segment->segment_type)
    {
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION:
        buf_pos += CAPTRANS_TEST_DVB_WRITE_PageCompostionSegment(p_segment, &buf[buf_pos]);
        break;
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION:
        buf_pos += CAPTRANS_TEST_DVB_WRITE_RegionCompostionSegment(p_segment, &buf[buf_pos]);
        break;
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION:
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ClutDefinitionSegment(p_segment, &buf[buf_pos]);
        break;
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA:
        buf_pos += CAPTRANS_TEST_DVB_WRITE_ObjectDataSegment(p_segment, &buf[buf_pos]);
        break;
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION:
        buf_pos += CAPTRANS_TEST_DVB_WRITE_DisplayDefinitionSegment(p_segment, &buf[buf_pos]);
        break;
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET:
        /* Contains no further data */
        break;
    case CAPTRANS_TEST_DVB_SEGMENT_TYPE_STUFFING:
        /* The present document does not define a syntax for stuffing within the PES. */
        break;
    default: /* reserved for future use */
        break;
    }
    segment_length = (uint16_t)(buf_pos - (segment_length_pos + 2U));
    buf[segment_length_pos   ] = (uint8_t)((uint16_t)(segment_length >> 8U));
    buf[segment_length_pos+1U] = (uint8_t)(segment_length & 0x00FFU);

    return buf_pos;
}

uint32_t CAPTRANS_TEST_DVB_MakePesDataField(const CAPTRANS_TEST_DVB_Segment* p_segment, uint32_t segment_count, uint8_t* buf)
{
    uint32_t buf_pos = 0U;
    uint32_t s;

    buf[buf_pos++] = 0x20U; /*  data_identifier: For DVB subtitle streams the data_identifier field shall be coded with the value 0x20. */
    buf[buf_pos++] = 0x00U; /*  subtitle_stream_id: This identifies the subtitle stream in this PES packet.
                                A DVB subtitling stream shall be identified by the value 0x00.*/

    for(s = 0U; s < segment_count; s++)
    {
        buf_pos += CAPTRANS_TEST_DVB_WRITE_Segment(&p_segment[s], &buf[buf_pos]);
    }

    buf[buf_pos++] = 0xFFU; /* end of field marker */

    return buf_pos;
}

static uint8_t CAPTRANS_TEST_CC_OddParity(uint8_t data)
{
    uint8_t data_out = data;
    uint8_t parity;

    parity = data_out | 0x80U;

    parity = (parity & 0xF0U) ^ (uint8_t)((parity & 0x0FU) << 4U);
    parity = (parity & 0xC0U) ^ (uint8_t)((parity & 0x30U) << 2U);
    parity = (parity & 0x80U) ^ (uint8_t)((parity & 0x40U) << 1U);

    data_out |= (uint8_t)(parity & 0x80U);

    return data_out;
}

static uint32_t CAPTRANS_TEST_Make608ClosedCaptionDataPacket(const uint8_t code[2U], bool even_field, uint8_t* buf, uint32_t buf_size)
{
    uint32_t buf_pos = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_Make608ClosedCaptionDataPacket");

    if(3U <= buf_size)
    {
        if(!even_field)
        {
            buf[buf_pos++] = 0xFCU;
        }
        else
        {
            buf[buf_pos++] = 0xFDU;
        }
        buf[buf_pos++] = code[0U];
        buf[buf_pos++] = code[1U];
    }
    else
    {
        CAPTRANS_TEST_CU_FAIL("Buffer to small for 608 caption data");
    }
    return buf_pos;
}

static uint32_t CAPTRANS_TEST_Make608UserDataMpeg2(const uint8_t code[2U], bool even_field, uint8_t* buf, uint32_t buf_size)
{
    uint32_t buf_pos = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_Make608UserDataMpeg2");

    if(11U <= buf_size)
    {
        buf[buf_pos++] = 0x00U; /* MPEG-2 user data = 0x00 0x00 0x01 0xB2 */
        buf[buf_pos++] = 0x00U;
        buf[buf_pos++] = 0x01U;
        buf[buf_pos++] = 0xB2U;
        buf[buf_pos++] = (uint8_t)'G'; /* user_identifier == GA94 */
        buf[buf_pos++] = (uint8_t)'A';
        buf[buf_pos++] = (uint8_t)'9';
        buf[buf_pos++] = (uint8_t)'4';
        buf[buf_pos++] = 0x03U; /* user_data_type_code == 0x03 (cc_data) */
        buf[buf_pos++] = 0x41U; /* cc_valid, cc_count = 1 */
        buf[buf_pos++] = 0x00U; /* em_data */
        buf_pos +=  CAPTRANS_TEST_Make608ClosedCaptionDataPacket(code, even_field, &buf[buf_pos], buf_size - buf_pos);
        if(buf_pos < buf_size)
        {
            buf[buf_pos++] = 0xFFU; /* marker_bits */
        }
        else
        {
            CAPTRANS_TEST_CU_FAIL("Buffer to small for 608 caption data");
        }
    }
    else
    {
        CAPTRANS_TEST_CU_FAIL("Buffer to small for 608 caption data");
    }
    return buf_pos;
}

static uint32_t CAPTRANS_TEST_Make608UserDataH264(const uint8_t code[2U], bool even_field, uint8_t* buf, uint32_t buf_size)
{
    uint32_t buf_pos = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_Make608UserDataH264");

    if(13U <= buf_size)
    {
        buf[buf_pos++] = 0x06U; /* H264 user data = 0x06 0x04 */
        buf[buf_pos++] = 0x04U;
        buf[buf_pos++] = 0x00U; /* payload_size = xx */
        buf[buf_pos++] = 0xB5U; /* itu_t_t35_country_code = 0xB5 */
        buf[buf_pos++] = 0x00U; /* itu_t_t35_provider_code = 0x00 0x31 */
        buf[buf_pos++] = 0x31U;
        buf[buf_pos++] = (uint8_t)'G'; /* user_identifier == GA94 */
        buf[buf_pos++] = (uint8_t)'A';
        buf[buf_pos++] = (uint8_t)'9';
        buf[buf_pos++] = (uint8_t)'4';
        buf[buf_pos++] = 0x03U; /* user_data_type_code == 0x03 (cc_data) */
        buf[buf_pos++] = 0x41U; /* cc_valid, cc_count = 1 */
        buf[buf_pos++] = 0x00U; /* em_data */
        buf_pos +=  CAPTRANS_TEST_Make608ClosedCaptionDataPacket(code, even_field, &buf[buf_pos], buf_size - buf_pos);
        if(buf_pos < buf_size)
        {
            buf[buf_pos++] = 0xFFU; /* marker_bits */
        }
        else
        {
            CAPTRANS_TEST_CU_FAIL("Buffer to small for 608 caption data");
        }

        buf[2U] = (uint8_t)(buf_pos - 3U);
    }
    else
    {
        CAPTRANS_TEST_CU_FAIL("Buffer to small for 608 caption data");
    }
    return buf_pos;
}

uint32_t CAPTRANS_TEST_Make608UserData(const uint8_t* codes, uint32_t codes_count, bool even_field, ClockValue pts_end, bool h264, uint32_t max_data_buffer_size, uint32_t buffers_count, ClockValue* pts_buffers, uint8_t* const * data_buffers, uint32_t* data_buffer_sizes)
{
    uint32_t c;
    uint32_t b = 0U;
    uint32_t reorder_b = 0U;
    uint32_t reorder_max = 6U;
    uint8_t code_pair[2U];
    ClockValue pts = pts_end;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_Make608UserData");

    /* check we have enough buffers for code plus one more for flush */
    if(codes_count > ((buffers_count-1U)*2U))
    {
        CAPTRANS_TEST_CU_FAIL("Buffer to small for 608 caption data");
    }
    else
    {
        buffers_count = (codes_count + 1U)/2U;

        /* Calculate start_pts to arrive at correct end time */
        if(pts.low < ((buffers_count-1U) * 3000U))
        {
            pts.high = (pts.high - 1U) & 0x1U;
        }
        pts.low -= ((buffers_count-1U) * 3000U);

        for(c = 0U; c < codes_count; c += 2U)
        {

            /* Simulate frame reordering */
            reorder_b = b;
            if((buffers_count - 1U) < reorder_max)
            {
                reorder_max = (buffers_count - 1U);
            }

            /* order is ... 0 1 2 3 4 5 6 7 */
            if(reorder_b < reorder_max)
            {
                reorder_b = (reorder_b + 1U) % reorder_max;
            }
            /* order is ... 1 2 3 4 5 0 6 7 */

            code_pair[0U] = CAPTRANS_TEST_CC_OddParity(codes[c]);
            if((c+1U) < codes_count)
            {
                code_pair[1U] = CAPTRANS_TEST_CC_OddParity(codes[c+1U]);
            }
            else
            {
                code_pair[1U] = CAPTRANS_TEST_CC_OddParity(0U);
            }

            if(!h264)
            {
                data_buffer_sizes[reorder_b] = CAPTRANS_TEST_Make608UserDataMpeg2(code_pair, even_field, data_buffers[reorder_b], max_data_buffer_size);
            }
            else
            {
                data_buffer_sizes[reorder_b] = CAPTRANS_TEST_Make608UserDataH264(code_pair, even_field, data_buffers[reorder_b], max_data_buffer_size);
            }
            pts_buffers[reorder_b] = pts;

            if(pts.low >= 0xFFFFF448U)
            {
                pts.high = (pts.high + 1U) & 0x1U;
            }
            pts.low += 3000U;

            b++;
        }

        /* Flush PTS reorder queue */
        reorder_b++;
        code_pair[0U] = CAPTRANS_TEST_CC_OddParity(0U);
        code_pair[1U] = CAPTRANS_TEST_CC_OddParity(0U);
        if(!h264)
        {
            data_buffer_sizes[reorder_b] = CAPTRANS_TEST_Make608UserDataMpeg2(code_pair, even_field, data_buffers[reorder_b], max_data_buffer_size);
        }
        else
        {
            data_buffer_sizes[reorder_b] = CAPTRANS_TEST_Make608UserDataH264(code_pair, even_field, data_buffers[reorder_b], max_data_buffer_size);
        }
        pts_buffers[reorder_b] = pts;
    }
    return b;
}

static uint32_t CAPTRANS_TEST_Make708UserDataBuffer(const uint8_t* codes, uint32_t codes_count, uint8_t service_number, uint8_t* data_buffer, uint32_t* data_buffer_size, bool start)
{
    uint32_t i;
    const uint8_t* codes_ptr = codes;
    uint8_t block_data_size = 0U;
    uint8_t service_block_size;
    uint8_t channel_caption_packet[128U];
    uint8_t channel_caption_packet_size;
    static uint8_t channel_caption_packet_sn = 0U;
    uint32_t data_buffer_pos = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_Make708UserDataBuffer");

    if(*data_buffer_size >= 64U)
    {
        /* make block data size such that service_block_size is odd and channel_caption_packet is even*/
        if(service_number > 6U)
        {
            /* 2 bytes header + 31 bytes data = 33 bytes */
            block_data_size = 31U;
        }
        else
        {
            /* 1 bytes header + 30 bytes data = 31 bytes */
            block_data_size = 30U;
        }

        if(block_data_size > codes_count)
        {
            block_data_size = (uint8_t)codes_count;
        }

        if(service_number > 6U)
        {
            channel_caption_packet[1U] = (uint8_t)(7U << 5U) | block_data_size;
            channel_caption_packet[2U] = service_number;
            memcpy(&channel_caption_packet[3U], codes_ptr, (size_t)block_data_size);
            codes_ptr += block_data_size;
            if((block_data_size & 1U) == 0U)
            {
                channel_caption_packet[1U]++;
                channel_caption_packet[block_data_size + 3U] = 0x00U;
                service_block_size = block_data_size + 3U;
            }
            else
            {
                service_block_size = block_data_size + 2U;
            }
        }
        else
        {
            channel_caption_packet[1U] = (uint8_t)(service_number << 5U) | block_data_size;
            memcpy(&channel_caption_packet[2U], codes_ptr, (size_t)block_data_size);
            codes_ptr += block_data_size;
            if((block_data_size & 1U) == 1U)
            {
                channel_caption_packet[1U]++;
                channel_caption_packet[block_data_size + 2U] = 0x00U;
                service_block_size = block_data_size + 2U;
            }
            else
            {
                service_block_size = block_data_size + 1U;
            }
        }
        channel_caption_packet_size = service_block_size+1U;
        channel_caption_packet[0U] = (uint8_t)(channel_caption_packet_sn << 6U);
        channel_caption_packet[0U] |= (channel_caption_packet_size / 2U);
        channel_caption_packet_sn++;
        channel_caption_packet_sn %= 4U;

        for(i = 0U; i < channel_caption_packet_size; i+= 2U)
        {
            data_buffer[data_buffer_pos++] = 0xFEU;
            data_buffer[data_buffer_pos++] = channel_caption_packet[i];
            data_buffer[data_buffer_pos++] = channel_caption_packet[i+1U];
        }
        if(start)
        {
            data_buffer[0U] = 0xFFU;
        }

        *data_buffer_size = data_buffer_pos;
    }
    else
    {
        CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
    }

    return (uint32_t)block_data_size;
}



uint32_t CAPTRANS_TEST_Make708UserData(const uint8_t* codes, uint32_t codes_count, uint8_t service_number, ClockValue pts_end, bool h264, uint32_t max_data_buffer_size, uint32_t buffers_count, ClockValue* pts_buffers, uint8_t* const * data_buffers, uint32_t* data_buffer_sizes)
{
    uint32_t codes_pos = 0U;
    uint32_t b = 0U;
    uint32_t i;
    uint32_t buf_pos = 0U;
    uint8_t* buf;
    uint32_t buf_size;
    ClockValue pts_start = pts_end;
    bool start = true;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_Make708UserData");

    while((b < buffers_count) && (codes_pos < codes_count))
    {
        buf = data_buffers[b];
        if(!h264)
        {
            if(11U <= max_data_buffer_size)
            {
                buf[buf_pos++] = 0x00U; /* MPEG-2 user data = 0x00 0x00 0x01 0xB2 */
                buf[buf_pos++] = 0x00U;
                buf[buf_pos++] = 0x01U;
                buf[buf_pos++] = 0xB2U;
                buf[buf_pos++] = (uint8_t)'G'; /* user_identifier == GA94 */
                buf[buf_pos++] = (uint8_t)'A';
                buf[buf_pos++] = (uint8_t)'9';
                buf[buf_pos++] = (uint8_t)'4';
                buf[buf_pos++] = 0x03U; /* user_data_type_code == 0x03 (cc_data) */
                buf[buf_pos++] = 0x40U; /* cc_valid, cc_count = xx */
                buf[buf_pos++] = 0x00U; /* em_data */
                buf_size = max_data_buffer_size - buf_pos;
                codes_pos +=  CAPTRANS_TEST_Make708UserDataBuffer(&codes[codes_pos], codes_count-codes_pos, service_number, &buf[buf_pos], &buf_size, start);
                start = false;
                buf_pos += buf_size;
                buf[9U] = (uint8_t)(0x40U | (buf_size / 3U)); /* cc_valid, cc_count = buf_size/3 */
                if(buf_pos < max_data_buffer_size)
                {
                    buf[buf_pos++] = 0xFFU; /* marker_bits */
                    data_buffer_sizes[b] = buf_pos;
                }
                else
                {
                    CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
                }
            }
            else
            {
                CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
            }
        }
        else
        {
            if(13U <= max_data_buffer_size)
            {
                buf[buf_pos++] = 0x06U; /* H264 user data = 0x06 0x04 */
                buf[buf_pos++] = 0x04U;
                buf[buf_pos++] = 0x00U; /* payload_size = xx */
                buf[buf_pos++] = 0xB5U; /* itu_t_t35_country_code = 0xB5 */
                buf[buf_pos++] = 0x00U; /* itu_t_t35_provider_code = 0x00 0x31 */
                buf[buf_pos++] = 0x31U;
                buf[buf_pos++] = (uint8_t)'G'; /* user_identifier == GA94 */
                buf[buf_pos++] = (uint8_t)'A';
                buf[buf_pos++] = (uint8_t)'9';
                buf[buf_pos++] = (uint8_t)'4';
                buf[buf_pos++] = 0x03U; /* user_data_type_code == 0x03 (cc_data) */
                buf[buf_pos++] = 0x40U; /* cc_valid, cc_count = xx */
                buf[buf_pos++] = 0x00U; /* em_data */
                buf_size = max_data_buffer_size - buf_pos;
                codes_pos +=  CAPTRANS_TEST_Make708UserDataBuffer(&codes[codes_pos], codes_count-codes_pos, service_number, &buf[buf_pos], &buf_size, start);
                start = false;
                buf_pos += buf_size;
                buf[11U] = (uint8_t)(0x40U | (buf_size / 2U)); /* cc_valid, cc_count = buf_size/2 */
                if(buf_pos < max_data_buffer_size)
                {
                    buf[buf_pos++] = 0xFFU; /* marker_bits */
                    data_buffer_sizes[b] = buf_pos;
                }
                else
                {
                    CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
                }

                buf[2U] = (uint8_t)(buf_pos - 3U);
            }
            else
            {
                CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
            }
        }
        buf_pos = 0U;
        b++;
    }

    if(b < buffers_count)
    {
        buf = data_buffers[b];
        if(!h264)
        {
            if(14U <= max_data_buffer_size)
            {
                buf[buf_pos++] = 0x00U; /* MPEG-2 user data = 0x00 0x00 0x01 0xB2 */
                buf[buf_pos++] = 0x00U;
                buf[buf_pos++] = 0x01U;
                buf[buf_pos++] = 0xB2U;
                buf[buf_pos++] = (uint8_t)'G'; /* user_identifier == GA94 */
                buf[buf_pos++] = (uint8_t)'A';
                buf[buf_pos++] = (uint8_t)'9';
                buf[buf_pos++] = (uint8_t)'4';
                buf[buf_pos++] = 0x03U; /* user_data_type_code == 0x03 (cc_data) */
                buf[buf_pos++] = 0x41U; /* cc_valid, cc_count = 1 */
                buf[buf_pos++] = 0x00U; /* em_data */
                buf[buf_pos++] = 0xFBU;
                buf[buf_pos++] = 0xFFU;
                buf[buf_pos++] = 0xFFU;
                buf[buf_pos++] = 0xFFU; /* marker_bits */
                data_buffer_sizes[b] = buf_pos;
            }
            else
            {
                CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
            }
        }
        else
        {
            if(16U <= max_data_buffer_size)
            {
                buf[buf_pos++] = 0x06U; /* H264 user data = 0x06 0x04 */
                buf[buf_pos++] = 0x04U;
                buf[buf_pos++] = 0x00U; /* payload_size = xx */
                buf[buf_pos++] = 0xB5U; /* itu_t_t35_country_code = 0xB5 */
                buf[buf_pos++] = 0x00U; /* itu_t_t35_provider_code = 0x00 0x31 */
                buf[buf_pos++] = 0x31U;
                buf[buf_pos++] = (uint8_t)'G'; /* user_identifier == GA94 */
                buf[buf_pos++] = (uint8_t)'A';
                buf[buf_pos++] = (uint8_t)'9';
                buf[buf_pos++] = (uint8_t)'4';
                buf[buf_pos++] = 0x03U; /* user_data_type_code == 0x03 (cc_data) */
                buf[buf_pos++] = 0x41U; /* cc_valid, cc_count = 1 */
                buf[buf_pos++] = 0x00U; /* em_data */
                buf[buf_pos++] = 0xFBU;
                buf[buf_pos++] = 0xFFU;
                buf[buf_pos++] = 0xFFU;
                buf[buf_pos++] = 0xFFU; /* marker_bits */
                data_buffer_sizes[b] = buf_pos;

                buf[2U] = (uint8_t)(buf_pos - 3U);
            }
            else
            {
                CAPTRANS_TEST_CU_FAIL("Buffer to small for 708 caption data");
            }
        }
        buf_pos = 0U;
        b++;
    }

    /* Calculate start_pts to arrive at correct end time */
    if(pts_start.low < ((b-1U) * 3000U))
    {
        pts_start.high = (pts_start.high - 1U) & 0x1U;
    }
    pts_start.low -= ((b-1U) * 3000U);

    for(i = 0U; i < b; i++)
    {
        pts_buffers[i] = pts_start;
        if(pts_start.low >= 0xFFFFF448U)
        {
            pts_start.high = (pts_start.high + 1U) & 0x1U;
        }
        pts_start.low += 3000U;
    }
    return b;
}

#if 0
void CAPTRANS_TEST_VrmJobs(bool coverage,
                           SYSTEMLOCATOR_Handle source,     /* null means destroy */
                           SYSTEMLOCATOR_Handle destination)
{
    /* create objects to emulate vrm callbacks, these are released by the called listener func */

    static uint32_t match_cycle = 0U;

    VRM_JOB_EVENT_NOTIFY job;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_VrmJobs");

    DIAG_LOG_INFO(CAPTRANS_TEST_LogID,("Cycle %d coverage %d handles %x %x",
                                     match_cycle,coverage,source,destination));

    test_transcode_vrm_SrcLocator = SYSTEMLOCATOR_NULL_HANDLE;
    test_transcode_vrm_ShrecLocator = SYSTEMLOCATOR_NULL_HANDLE;
    if( SYSTEMLOCATOR_NULL_HANDLE != source )
    {
        if( coverage )
        {
        /*
         calls which have no effect but test various ignoring and error paths
        */
            job.event = VRM_JOB_EVENT_PLAY_NEW_EIT;
            (void)SYSTEMLOCATOR_Clone(source,&job.payload.play_new_eit.locator_handle);
            test_transcode_vrm_event_listener(&job);
            job.event = VRM_JOB_EVENT_PLAY_NEW_SERVICE;
            (void)SYSTEMLOCATOR_Clone(source,&job.payload.play_new_service.locator_handle);
            test_transcode_vrm_event_listener(&job);
            job.event = VRM_JOB_EVENT_MEDIA_STATUS_UPDATED;
            job.job_type = SYSTEMJOB_TYPE_LIVE_VIEWING;
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &job.payload.media_status_update.media_status_handle);
            test_transcode_vrm_event_listener(&job);
            job.job_type =  SYSTEMJOB_TYPE_RB_RECORD;
            job.payload.media_status_update.media_status_type = SYSTEMOBJECT_TYPE_SCI;
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &job.payload.media_status_update.media_status_handle);
            test_transcode_vrm_event_listener(&job);
            job.payload.media_status_update.media_status_type = SYSTEMOBJECT_TYPE_VRSI;
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
            test_transcode_vrm_event_listener(&job);
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
            (void)SYSTEMOBJECT_SetInteger(job.payload.media_status_update.media_status_handle, SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE, VRM_JOB_STATE_COMMITTED);
            test_transcode_vrm_event_listener(&job);
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
            (void)SYSTEMOBJECT_SetInteger(job.payload.media_status_update.media_status_handle, SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE, VRM_JOB_STATE_STARTED);
            test_transcode_vrm_event_listener(&job);
        }
        /*
         generate a match in 3 different ways
        */
        job.event = VRM_JOB_EVENT_MEDIA_STATUS_UPDATED;
        job.payload.media_status_update.media_status_type = SYSTEMOBJECT_TYPE_VRSI;
        (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
        (void)SYSTEMOBJECT_SetInteger(job.payload.media_status_update.media_status_handle, SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE, VRM_JOB_STATE_STARTED);
        test_transcode_vrm_SrcLocator = source;
        test_transcode_vrm_ShrecLocator = destination;
        job.job_handle = (VRM_JOB_HANDLE)1;
        if( match_cycle & 1U)
        {
            job.job_type = (match_cycle & 2U) ? SYSTEMJOB_TYPE_RB_RECORD : SYSTEMJOB_TYPE_IPTV_RB_RECORD;
            test_transcode_vrm_event_listener(&job);
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
            (void)SYSTEMOBJECT_SetInteger(job.payload.media_status_update.media_status_handle, SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE, VRM_JOB_STATE_STARTED);
            job.job_type = SYSTEMJOB_TYPE_TRANSCODE_RB_PLAY_TO_HTTP;
            test_transcode_vrm_SrcLocator = SYSTEMLOCATOR_NULL_HANDLE;
            job.job_handle = (VRM_JOB_HANDLE)2;
            test_transcode_vrm_event_listener(&job);
        }
        else
        {
            job.job_type = SYSTEMJOB_TYPE_TRANSCODE_RECORDING_TO_HTTP;
            test_transcode_vrm_event_listener(&job);
        }
    }
    else /* destroy */
    {
        /*
         jobs are destroyed according to the job_handle,
         the type has to be set but not necessarily correctly,
         non existant jobs can be destroyed safely
        */
        job.event = VRM_JOB_EVENT_MEDIA_STATUS_UPDATED;
        job.payload.media_status_update.media_status_type = SYSTEMOBJECT_TYPE_VRSI;
        job.job_handle = (VRM_JOB_HANDLE)1;
        job.job_type = SYSTEMJOB_TYPE_TRANSCODE_RECORDING_TO_HTTP;
        (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
        (void)SYSTEMOBJECT_SetInteger(job.payload.media_status_update.media_status_handle, SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE, VRM_JOB_STATE_DESTROYED);
        test_transcode_vrm_event_listener(&job);
        if( coverage || (match_cycle & 1U) )
        {
            job.job_handle = (VRM_JOB_HANDLE)2;
            (void)SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_VRSI, &job.payload.media_status_update.media_status_handle);
            (void)SYSTEMOBJECT_SetInteger(job.payload.media_status_update.media_status_handle, SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE, VRM_JOB_STATE_DESTROYED);
            test_transcode_vrm_event_listener(&job);
        }
        match_cycle++;
    }
}
#endif

void CAPTRANS_TEST_SemWait(sem_t * sem, uint32_t timeout, const char * file, uint32_t line)
{
    struct timespec abs_time;
    int res = 0;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_SemWait");

    (void)clock_gettime(CLOCK_REALTIME, &abs_time);
    abs_time.tv_sec     += (time_t)timeout;
    abs_time.tv_nsec    = 0;

    DIAG_LOG_INFO(CAPTRANS_TEST_LogID,("Entering wait @ %s : %d", file, line));
    res = sem_timedwait(sem, &abs_time);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(res, 0);

    if (res != 0)
    {
        if (ETIMEDOUT == errno)
        {
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID,("!!! sem_assert_wait TIMEDOUT :: %s:%d !!! ", file, line));
        }
    }

    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID,("Exiting wait @ %s : %d", file, line));
}

#if 0

bool CAPTRANS_TEST_PNGCheck(const CAPTRANS_UTILS_ChunkList *base64PngData, const uint8_t *bmp_data, const uint8_t (*clut)[4], uint16_t clut_count, uint16_t width, uint16_t height)
{
    CAPTRANS_TEST_ChunkListInput chunk_list_input;
    png_structp png_ptr = NULL;
    png_infop info_ptr = NULL;
    uint32_t bytesPerRow;
    uint32_t w;
    uint32_t h;
    uint32_t pixel_index;
    uint32_t row_index;
    uint32_t col_index;
    uint32_t byte_index;
    uint8_t* rowData;
    bool data_valid = true;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PNGCheck");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    chunk_list_input.chunk_list = base64PngData;
    chunk_list_input.bytes_read = 0U;
    chunk_list_input.bits_read = 0U;

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, CAPTRANS_TEST_PNGEncodeError, CAPTRANS_TEST_PNGEncodeError);
    info_ptr = png_create_info_struct(png_ptr);

    png_set_read_fn(png_ptr, &chunk_list_input, CAPTRANS_TEST_ChunkListInputRead);
    png_set_sig_bytes(png_ptr, 0);

    png_read_info(png_ptr, info_ptr);
    png_set_palette_to_rgb(png_ptr);
    png_set_tRNS_to_alpha(png_ptr);

    w = (uint32_t)png_get_image_width(png_ptr, info_ptr);
    h = (uint32_t)png_get_image_height(png_ptr, info_ptr);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(w,width);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(h,height);

    if((w == width) && (h == height))
    {
        bytesPerRow = 4U*(uint32_t)width;
        rowData = (uint8_t*)MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, bytesPerRow);

        pixel_index = 0U;
        /* read single row at a time */
        for(row_index = 0U; row_index < height; ++row_index)
        {
            png_read_row(png_ptr, (png_bytep)rowData, NULL);

            byte_index = 0U;
            for(col_index = 0U; col_index < (uint32_t)width; ++col_index)
            {
                if(byte_index >= bytesPerRow)
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("byte_index >= bytesPerRow"));
                    data_valid = false;
                    break;
                }
                if(clut[bmp_data[pixel_index]][0] != rowData[byte_index   ])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("red[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][0], rowData[byte_index   ]));
                    data_valid = false;
                }
                if(clut[bmp_data[pixel_index]][1] != rowData[byte_index+1U])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("green[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][1], rowData[byte_index+1U]));
                    data_valid = false;
                }
                if(clut[bmp_data[pixel_index]][2] != rowData[byte_index+2U])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("blue[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][1], rowData[byte_index+2U]));
                    data_valid = false;
                }
                if(clut[bmp_data[pixel_index]][3] != rowData[byte_index+3U])
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("alpha[%u,%u] error expected 0x%02X found 0x%02X", col_index, row_index, clut[bmp_data[pixel_index]][1], rowData[byte_index+3U]));
                    data_valid = false;
                }
                pixel_index++;
                byte_index+=4U;
            }
            CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(byte_index, bytesPerRow);
        }
        CAPTRANS_TEST_CU_ASSERT_TRUE(data_valid);

        (void)MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, rowData);
    }
    else
    {
        data_valid = false;
    }
    png_destroy_read_struct(&png_ptr, &info_ptr, NULL);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
    return data_valid;
}
#endif
