/*
    Copyright (c) Cisco Systems 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Cisco Systems and may not be used except in accordance with the terms
    of the licence that you have entered into with Cisco Systems.
    Use of this material without an express licence from Cisco Systems
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>

#include "diag_log.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_input.h"
#include "captrans_input_if.h"
#include "captrans_itc.h"
#include "captrans_utils.h"
#include "captrans_input_esdecode.h"

#ifdef CAPTRANS_TEST
#include "../../test/inc/captrans_test_control.h"
#endif


PRIVATE int f_captrans_input_list_sem_timeout = CAPTRANS_SEM_TIMEOUT;

CAPTRANS_INPUT_EsDecode_JOB *captrans_input_esdecode_job;
sem_t captrans_input_list_sem;

static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_InitJobLists(void);

static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_CloseJobLists(void);

static void CAPTRANS_INPUT_EsDecode_ResetControlJob(CAPTRANS_INPUT_EsDecode_JOB *job);

static void CAPTRANS_INPUT_EsDecode_ConfigureIncomingBufferErrorHanlder(CAPTRANS_INPUT_EsDecode_JOB *job);

static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_ConfigureIncomingBuffer(CAPTRANS_INPUT_EsDecode_JOB *job,
                                                                     uint32_t buffer_size,
                                                                     uint32_t reserved_size);

static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_FreeIncomingBuffer(CAPTRANS_INPUT_EsDecode_JOB *job);

static void CAPTRANS_INPUT_EsDecode_CheckAndStopInput(CAPTRANS_INPUT_EsDecode_JOB *job);

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_INPUT module. This
  *  includes the allocation of dynamic memory for the input job array, the
  *  vbi job array and the alarm call array.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  None
  *  @post Memory for the various job arrays will have been allocated
  *  @post CAPTRANS's decoding functions will have been registered with MPM
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* Initialise job list semaphore */
    if (sem_init(&captrans_input_list_sem, 0, 1U) != CAPTRANS_POSIX_OK)
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to initialise job list semaphore"));
        l_status = CAPTRANS_STATUS_NOT_OK;
    }

    /* Initialise job lists */
    l_status |= CAPTRANS_INPUT_EsDecode_InitJobLists();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to initialise job list"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return (status);
}

/*===========================================================================*/
/**  @brief Performs the termination of the CAPTRANS_CONTROL module. This
  *  includes the freeing of previously allocated dynamic memory and the
  *  unregistering of CAPTRANS's decoding control functions.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  None
  *  @post The CAPTRANS_CONTROL module will be ready for re-initialisation, if
  *        required.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* Stop and/or close any active jobs, freeing memory as appropriate */
    (void)sem_destroy(&captrans_input_list_sem);

    /* Initialise decoder list */
    l_status |= CAPTRANS_INPUT_EsDecode_CloseJobLists();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to close and destroy job list"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return (status);
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  open a decoder instance. CAPTRANS is capable of providing multiple decoder
  *  instances providing decoding services for a range of caption stream types.
  *  MPM must call this function for every decoder instance that it wishes to
  *  open, providing a unique stream handle in each case.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_PARAMTER_ERROR if the supplied handle is
  *          invalid or already in use.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  None
  *  @post The decoder will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Open(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_Open");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Open stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        uint32_t l_free_index = captrans_num_captrans_jobs;

        for (i = 0U; i < captrans_num_captrans_jobs; i++)
        {
            if (captrans_input_esdecode_job[i].stream_handle == (uint32_t)stream_handle)
            {
                /* stream_handle already exists */
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream_handle %d already exists", stream_handle));
                status = CAPTRANS_STATUS_PARAMETER_ERROR;
                break;
            }
            else if ((captrans_input_esdecode_job[i].state == CAPTRANS_INPUT_EsDecode_JOB_STATE_UNDEF) &&
                    (l_free_index == captrans_num_captrans_jobs))
            {
                 l_free_index = i;
            }
            else
            {
                /* check next entry */
            }
        }

        if (l_free_index != captrans_num_captrans_jobs)
        {
            /* Found a free slot */
             captrans_input_esdecode_job[l_free_index].state = CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED;
            captrans_input_esdecode_job[l_free_index].stream_handle = (uint32_t)stream_handle;
            status = CAPTRANS_STATUS_OK;
        }
        else
        {
            /* Stream_handle already exists */
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream_handle %d already exists", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  configure a decoder instance. CAPTRANS will then make preparations to start
  *  filtering, processing and delivering the data associated with the
  *  specified media connection.
  *
  *  The data_source parameter is a generic means of providing the decoder with
  *  access to the data that is to decoded. For data types that are carried in
  *  PES packets, the structure consists of a tpid filter id and the path of an
  *  es filter that decoder can use to filter the incoming data stream. The
  *  tpid filter must have previously been attached to a ts channel and
  *  configured with the tpid value of the elementary stream bearing the data.
  *
  *  @param[in] connection_handle - the current media connection handle
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] data_source - used by CAPTRANS to access the data
  *  @param[in] connection_type - used to switch decoding alorithim
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_PARAMETER_ERROR if there is an error or
  *          inconsistency in a supplied parameter.
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must have been opened
  *  @pre  This decoder instance must not be currently decoding data.
  *  @pre  MPM must have made the necessary preparations in order to give
  *        CAPTRANS access to the elementary stream carrying the data.
  *  @post The decoder will have connected to the source of the data and will
  *        have prepared a buffer to accept it.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Configure(MCM_MEDIACONN_HANDLE connection_handle,
                                                MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                MPM_ESDECODE_DATA_SOURCE data_source,
                                                MCM_MEDIACONN_TYPE connection_type)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;
    uint32_t incoming_buf_size = 0U;
    uint32_t incoming_reserved_size = 0U;
    uint32_t driver_buf_size = 0U;
    uint32_t driver_high_threshold = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_Configure");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Configure stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);
        if (current_job != NULL)
        {
            /* Just check that we are in the right state */
            if (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                /* Stream handle has been recognised and job is in right state */
                c_status = CAPTRANS_STATUS_OK;

                /* Save data in job list */
                current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_UNDEF;
                current_job->data_source = data_source;
                current_job->connection_type = connection_type;

                switch (data_source.data_type)
                {
                    case SVM_CAPTRANS_ESDECODE_DATA_TYPE_TELETEXT:
                        current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_TELETEXT;
                        incoming_buf_size       = captrans_incoming_buf_txt;
                        incoming_reserved_size  = captrans_incoming_res_txt;
                        driver_buf_size         = captrans_driver_buf_txt;
                        driver_high_threshold   = captrans_driver_ht_txt;
                        break;

                    case SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES:
                        current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES;
                        incoming_buf_size       = captrans_incoming_buf_subs;
                        incoming_reserved_size  = captrans_incoming_res_subs;
                        driver_buf_size         = captrans_driver_buf_subs;
                        driver_high_threshold   = captrans_driver_ht_subs;
                        break;

                    case SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE:
                        current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE;
                        incoming_buf_size       = captrans_incoming_buf_file;
                        incoming_reserved_size  = captrans_incoming_res_file;
                        break;

                    case SVM_CAPTRANS_ESDECODE_DATA_TYPE_CC_708:
                        current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_CC_708;
                        incoming_buf_size       = captrans_incoming_buf_file;
                        incoming_reserved_size  = captrans_incoming_res_file;
                        break;

#ifdef CAPTRANS_TEST
                    case MPM_ESDECODE_DATA_TYPE_TEST:
                        current_job->data_type  = CAPTRANS_INPUT_DATA_TYPE_TEST;
                        incoming_buf_size       = captrans_incoming_buf_file;
                        incoming_reserved_size  = captrans_incoming_res_file;
                        break;
#endif

                    default:
                        c_status = CAPTRANS_STATUS_NOT_OK;
                        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Data type 0x%x not handled", data_source.data_type));
                        break;
                }

                if (c_status == CAPTRANS_STATUS_OK)
                {
                    /* Setup incoming buffer for this stream type */
                    c_status = CAPTRANS_INPUT_EsDecode_ConfigureIncomingBuffer(current_job,
                                                                       incoming_buf_size,
                                                                       incoming_reserved_size);
                    if (c_status == CAPTRANS_STATUS_OK)
                    {
                        if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TELETEXT) ||
                            (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES))
                        {
                            /* Now configure the es filter */
                            c_status = CAPTRANS_INPUT_ConfigPesFilter(current_job,
                                                              (size_t) driver_buf_size,
                                                              (size_t) driver_high_threshold);

                            if (c_status != CAPTRANS_STATUS_OK)
                            {
                                (void)CAPTRANS_INPUT_EsDecode_FreeIncomingBuffer(current_job);
                                DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("CAPTRANS_ConfigPesFilter failed"));
                            }
                        }

                        if (c_status == CAPTRANS_STATUS_OK)
                        {
                            /* Config operation succeeded - we are configured! */
                            current_job->media_connection = connection_handle;
                            current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED;

                            CAPTRANS_INPUT_ResetStcArray();
                            DIAG_LOG_MIL(CAPTRANS_INPUT_LogID, ("CAPTRANS configured OK for stream %d type %d", stream_handle, data_source.data_type));
                        }
                    }
                    else
                    {
                        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to configure incoming buffer"));
                    }
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Can't configure from job state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  start filtering on a decoder instance. CAPTRANS will then start the CDI
  *  elementary filter device allocated for this stream and will store any
  *  incoming data in a buffer.
  *
  *  Note that MPM must then call CAPTRANS_INPUT_EsDecode_StartDecoder before any
  *  processing of the incoming data will be done.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must have previously been configured
  *  @post If successful, this decoder will have commenced filtering of data.
  *  @post In the event of an error, this decoder will remain in the
  *        "configured" state.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StartFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_StartFiltering");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Start filtering for stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED)
            {
                /* Change state early in case data arrives before next function returns */
                current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_FILTERING;

                if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TELETEXT) ||
                    (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES))
                {
                    c_status = CAPTRANS_INPUT_StartPesFilter(current_job);
                }
#ifdef CAPTRANS_TEST
                else if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TEST)
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
#endif
                else if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) ||
                         (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708))
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
                else
                {
                    c_status = CAPTRANS_STATUS_NOT_OK;
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Data type %d not recognised", current_job->data_type));
                }

                if (c_status != CAPTRANS_STATUS_OK)
                {
                    /* Start filter operation failed - go back to configured */
                    current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED;
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to start filter"));
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Cannot start filtering from state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  start decoding on a decoder instance. CAPTRANS will then start to process
  *  any incoming data from the stream.
  *
  *  Note that final data delivery and display may be further controlled by
  *  other external factors: e.g. for STB displayed captions, delivery can be
  *  enabled or disabled by the caption presentation component using the
  *  CAPTRANS_INPUT interface.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  Filtering must have previously been started for this stream
  *  @post If successful, this decoder will have commenced processing of data.
  *  @post In the event of an error, this decoder will remain in the
  *        "filtering" state.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StartDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;
    CAPTRANS_STC_PL_PES_DATA_AVAILABLE pes_data_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#else
    uint32_t l_size = sizeof(CAPTRANS_STC_PL_PES_DATA_AVAILABLE);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_StartDecoding");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Start decoding for stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_FILTERING)
            {
                c_status = CAPTRANS_STATUS_OK;
                current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_DECODING;

                /* Try to do something sensible with anything already stored */
                CAPTRANS_INPUT_AssignStcTimes(current_job);

                /* If we have already synced to the incoming stream then there must be data available */
                if (current_job->pes_sync_flag == true)
                {
                    /* Start processing packet data that has already arrived */
                    pes_data_pl.stream_handle = stream_handle;
                    pes_data_pl.num_bytes = 0U;

                    /* Set size to write all available data in one go here */
                    if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)
                    {
                        pes_data_pl.num_bytes = (current_job->incoming.size - CAPTRANS_UTILS_CalculateBufferFreeSpace(&current_job->incoming)) - 1U;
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
                else
                {
                    /* Stream not synced yet */
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle not recognised"));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);
    return c_status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  flush CAPTRANS's PES data buffer. CAPTRANS will then reset the buffer
  *  pointers and notify decoders that the reset has occurred.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @post If successful, the incoming buffer for this .
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_FlushBuffer(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_FlushBuffer");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Flush buffer for stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                c_status = CAPTRANS_STATUS_OK;

                /* Now flush the incoming buffer. */
                CAPTRANS_INPUT_PerformPesReset(current_job);
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle not recognised"));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the low threshold notification level of the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] low_threshold - the low threshold level to set in bytes
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_SetSubLowThreshold(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                         uint32_t low_threshold)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_SetSubLowThreshold");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Set low threshold %d on stream_handle %d", low_threshold, stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) ||
                    (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708))
                {
                    /* Store the new setting */
                    if (low_threshold > current_job->incoming.size)
                    {
                        c_status = CAPTRANS_STATUS_NOT_OK;
                        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to set threshold to %d as buffer size %d on stream %d",
                                                             low_threshold, current_job->incoming.size, stream_handle));
                    }
                    else
                    {
                        current_job->low_threshold_level = low_threshold;
                        c_status = CAPTRANS_STATUS_OK;
                        DIAG_LOG_MIL(CAPTRANS_INPUT_LogID, ("Low threshold set to %d for stream %d", low_threshold, stream_handle));
                    }
                }
                else
                {
                    /* Wrong data type */
                    c_status = CAPTRANS_STATUS_NOT_OK;
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Cannot set low threshold for data type %d", current_job->data_type));
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  write data into the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] address - the address of the source data
  *  @param[in] nm_bytes - the number of bytes of data to write
  *
  *  @return the number of bytes written (may be less than the number requested)
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
uint32_t CAPTRANS_INPUT_EsDecode_WriteSubData(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                              uint8_t *address,
                                              uint32_t num_bytes)
{
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;
    uint32_t num_bytes_written = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_WriteSubData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Attempting to write %d bytes on stream_handle %d", num_bytes, stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                ClockValue l_pts;
                l_pts.low = 0U;
                l_pts.high = CAPTRANS_NO_PTS_PRESENT;

                /* Do the thing */
                num_bytes_written = CAPTRANS_INPUT_WriteSubData(current_job, address, num_bytes, l_pts);
            }
            else
            {
                /* Job not in right state */
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, num_bytes_written);

    return num_bytes_written;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  write data into the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] l_pts - PTS timestamp associated with the data being written
  *  @param[in] address - the address of the source data
  *  @param[in] nm_bytes - the number of bytes of data to write
  *
  *  @return the number of bytes written (may be less than the number requested)
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
uint32_t CAPTRANS_INPUT_EsDecode_WriteSubDataEx(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                PTS pts,
                                                uint8_t *address,
                                                uint32_t num_bytes)
{
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;
    uint32_t num_bytes_written = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_WriteSubDataEx");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Attempting to write %d bytes on stream_handle %d", num_bytes, stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                // Modified PTS value according to Evolution handling
                ClockValue l_pts;
                
                /* Convert it to 32 bits */
                l_pts.low = (ULONG)((ULONG)pts.pts_value[3] | ((ULONG)pts.pts_value[2] << 8) \
                               | ((ULONG)pts.pts_value[1] << 16) \
                               |((ULONG)pts.pts_value[0] << 24));
                l_pts.high = 0;

                /* Do the thing */
                num_bytes_written = CAPTRANS_INPUT_WriteSubData(current_job, address, num_bytes, l_pts);
            }
            else
            {
                /* Job not in right state */
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, num_bytes_written);

    return num_bytes_written;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  get the status of the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] size - the address of a uint32_t in which to place the size of the buffer
  *  @param[in] occupancy - the address of a uint32_t in which to place the number of used bytes
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion.
  *  @return CAPTRANS_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_GetSubBufferState(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                        uint32_t *size,
                                                        uint32_t *occupancy)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;
    uint32_t free_space;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_GetSubBufferState");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Getting buffer state for stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                /* Get the parameters */
                *size = current_job->incoming.size;
                free_space = CAPTRANS_UTILS_CalculateBufferFreeSpace(&current_job->incoming);
                *occupancy = *size - free_space;
                c_status = CAPTRANS_STATUS_OK;
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Got size %d occupancy %d", *size, *occupancy));
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the discard mode of the decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] discard_mode - the discard mode to set for the decoder (true for discard, false for don't discard)
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion.
  *  @return CAPTRANS_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_SetSubDiscardMode(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                        bool discard_mode)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_SetSubDiscardMode");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Set discard mode %d on stream_handle %d", discard_mode, stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED)
            {
                if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) ||
                    (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708))
                {
                    /* Store the new setting */
                    current_job->discard_mode = discard_mode;
                    c_status = CAPTRANS_STATUS_OK;
                    DIAG_LOG_MIL(CAPTRANS_INPUT_LogID, ("Discard mode set to %d for stream %d", discard_mode, stream_handle));
                }
                else
                {
                    /* Wrong data type */
                    c_status = CAPTRANS_STATUS_NOT_OK;
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Cannot set low threshold for data type %d", current_job->data_type));
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle %d not recognised", stream_handle));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  stop decoding on a caption stream.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  Decoding on this decoder instance must previously have been started.
  *  @post CAPTRANS will have halted the processing of data, returning to the
  *        "filtering" state.
  *  @post MPM may choose to either resume decoding or stop filtering.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StopDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_StopDecoding");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Stop decoding on stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_DECODING)
            {
                /* Stop decoder succeeded - we are back to filtering */
                c_status = CAPTRANS_STATUS_OK;
                current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_FILTERING;
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle not recognised"));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }



    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  stop filtering on a decoder instance. CAPTRANS will then stop filtering on
  *  the caption stream for which it is currently configured. Internal data
  *  buffers will be flushed at this time, discarding any data that has been
  *  received but not yet displayed.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  Filtering on this decoder instance must previously have been started.
  *  @post CAPTRANS will have halted the filtering of data, returning to the
  *        "configured" state.
  *  @post MPM may choose to either resume filtering or to close the decoder
  *        instance.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StopFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_StopFiltering");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Stop filtering on stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_FILTERING)
            {
                /* Change state immediately to stop any new data from being processed */
                current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED;

                if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TELETEXT) ||
                    (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES))
                {
                    c_status = CAPTRANS_INPUT_StopPesFilter(current_job);
                }
#ifdef CAPTRANS_TEST
                else if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TEST)
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
#endif
                else if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) ||
                         ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)))
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
                else
                {
                    DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Unrecognised data type 0x%x", current_job->data_type));
                }

                if (c_status == CAPTRANS_STATUS_OK)
                {
                    /* Now flush the incoming buffer */
                    current_job->incoming.read_pos = 0U;
                    current_job->incoming.write_pos = 0U;
                }
                else
                {
                    /* Stop operation failed */
                    current_job->state = CAPTRANS_INPUT_EsDecode_JOB_STATE_FILTERING;
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stop operation failed"));
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle not recognised"));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  close a decoder instance. CAPTRANS will then free those resources allocated
  *  to the specified decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must be in an "opened" or "configured" state
  *  @post The resources used by the decoder instance will have been freed.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Close(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_INPUT_EsDecode_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_Close");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);
    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Close stream_handle %d", stream_handle));

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            /* Allow close from OPENED and CONFIGURED states */
            if ((current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED) ||
                (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED))
            {
                c_status = CAPTRANS_STATUS_OK;
                /* Need to confirm that input has been
                   stopped. If not, it should both be stopped now. */
                CAPTRANS_INPUT_EsDecode_CheckAndStopInput(current_job);

                if (current_job->state == CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED)
                {
                    /* Only close the filter if we opened it in the first place */
                    if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TELETEXT) ||
                        (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES))
                    {
                        c_status = CAPTRANS_INPUT_ClosePesFilter(current_job);
                    }

                    /* Free memory regardless of success of previous steps */
                    c_status = CAPTRANS_INPUT_EsDecode_FreeIncomingBuffer(current_job);

                    if (current_job->candidate_list != NULL)
                    {
                        (void)CAPTRANS_FREE(current_job->candidate_list);
                    }
                }

                CAPTRANS_INPUT_EsDecode_ResetControlJob(current_job);
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Job not in right state"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Stream handle not recognised"));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, c_status);

    return c_status;
}

/*===========================================================================*/
/**  @brief Finds the job in the captrans_input_esdecode_job array that is associated with the
  *  supplied stream_handle and returns a pointer to it.
  *
  *  @param[in] stream_handle - identifies the decoder instance (job)
  *
  *  @return pointer to the CAPTRANS_INPUT_EsDecode_JOB struct if successful
  *  @return NULL pointer otherwise
  */
/*===========================================================================*/
CAPTRANS_INPUT_EsDecode_JOB *CAPTRANS_INPUT_EsDecode_GetJobByHandle(uint32_t stream_handle)
{
    CAPTRANS_INPUT_EsDecode_JOB *job = NULL;
    uint32_t i;

    for (i = 0U; i < captrans_num_captrans_jobs; i++)
    {
        if (captrans_input_esdecode_job[i].stream_handle == stream_handle)
        {
            job = &captrans_input_esdecode_job[i];
            break;
        }
    }

    return job;
}


/*===========================================================================*/
/**  @brief Called from CAPTRANS_INPUT_EsDecode_Init to initialise the various job
  *  lists that CAPTRANS maintains.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The configuration file must have already been read to obtain the
  *        sizes of the job lists
  *  @post Memory for the job list arrays will have been allocated and the
  *        parameters within them will have been initialised
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_InitJobLists(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t captrans_input_esdecode_job_array_size;
    uint32_t i;

    captrans_input_esdecode_job_array_size = sizeof(CAPTRANS_INPUT_EsDecode_JOB) * captrans_num_captrans_jobs;

    captrans_input_esdecode_job = (CAPTRANS_INPUT_EsDecode_JOB *)CAPTRANS_ALLOC(captrans_input_esdecode_job_array_size);

    if (captrans_input_esdecode_job != NULL)
    {
        status = CAPTRANS_STATUS_OK;

        for (i = 0U; i < captrans_num_captrans_jobs; i++)
        {
            captrans_input_esdecode_job[i].src_locator = SYSTEMLOCATOR_NULL_HANDLE; /* stop reset control job */
            captrans_input_esdecode_job[i].dst_locator = SYSTEMLOCATOR_NULL_HANDLE; /* doing spurious deletes */
            /* Initialise the rest of the job */
            CAPTRANS_INPUT_EsDecode_ResetControlJob(&captrans_input_esdecode_job[i]);
        }
    }

    return status;
}


/*===========================================================================*/
/**  @brief Called from CAPTRANS_INPUT_EsDecode_Term to close the various job
  *  lists that CAPTRANS maintains.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The job lists must have previously been initialised
  *  @post Memory for the job list arrays will have been freed
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_CloseJobLists(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    if (CAPTRANS_FREE(captrans_input_esdecode_job) == MEMMAN_API_STATUS_OK)
    {
        status = CAPTRANS_STATUS_OK;
    }

    return status;
}


/*===========================================================================*/
/**  @brief Gets the semaphore that protects access to CAPTRANS's various job
  *  arrays. This function must be called before attempting to read or write
  *  to either a captrans_input_esdecode_job or a vbi_job.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The static job arrays will be locked for exclusive access
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_LockJobs(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_LockJobs");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    status = CAPTRANS_UTILS_SemTimedWait(&captrans_input_list_sem, f_captrans_input_list_sem_timeout);

    if (status != CAPTRANS_STATUS_OK)
    {
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Failed to lock job lists"));
    }

    return status;
}


/*===========================================================================*/
/**  @brief Releases the semaphore that protects access to CAPTRANS's various
  *  job arrays. This function must be called when access is no longer
  *  required.
  *
  *  @post The static job arrays will be unlocked
  */
/*===========================================================================*/
void CAPTRANS_INPUT_EsDecode_UnlockJobs(void)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_UnlockJobs");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if (sem_post(&captrans_input_list_sem) != CAPTRANS_POSIX_OK)
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to unlock job lists"));
    }
}

/*===========================================================================*/
/**  @brief Sets the parameters of the supplied CAPTRANS_INPUT_EsDecode_JOB to their
  *  initial states
  *
  *  @param[in, out]  job - the CAPTRANS_INPUT_EsDecode_JOB to be reset
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_EsDecode_ResetControlJob(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    if(job->src_locator != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(job->src_locator);
    }
    job->src_locator          = SYSTEMLOCATOR_NULL_HANDLE;
    if(job->dst_locator != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(job->dst_locator);
    }
    job->dst_locator          = SYSTEMLOCATOR_NULL_HANDLE;
    job->state                = CAPTRANS_INPUT_EsDecode_JOB_STATE_UNDEF;
    job->stream_handle        = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
    job->data_type            = CAPTRANS_INPUT_DATA_TYPE_UNDEF;
    job->delivery_enabled     = false;
    job->data_source.data_locator.pes_locator.tpid_filter_id = 0U; /* a bit half baked this */
    job->es_filter_fd         = CAPTRANS_POSIX_ERROR;
    job->input_buffer_base    = NULL;
    job->input_buffer_res_size    = 0U;
    job->incoming.base        = NULL;
    job->incoming.read_pos    = 0U;
    job->incoming.write_pos   = 0U;
    job->incoming.size        = 0U;
    job->pes_sync_flag        = false;
    job->unsynced_parse_index = 0U;
    job->candidate_list       = NULL;
    job->low_threshold_level  = 0U;
    job->discard_mode         = false;
    job->threshold_crossed    = false;
}

/*===========================================================================*/
/**  @brief Performs the common error handling activity of closing and
 *          unlinking the shared memory file.
 *
 *  @param[in]  job - the CAPTRANS_INPUT_EsDecode_JOB whose buffer is to be configured
 */
/*===========================================================================*/
static void CAPTRANS_INPUT_EsDecode_ConfigureIncomingBufferErrorHanlder(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    SYSTEM_STATUS status;
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_ConfigureIncomingBufferErrorHanlder");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    status = CAPTRANS_FREE(job->input_buffer_base);
    DIAG_LOG_ASSERT_EQUAL(CAPTRANS_INPUT_LogID, status, MEMMAN_API_STATUS_OK);
    job->input_buffer_base = NULL;
}

/*===========================================================================*/
/**  @brief Opens the shared memory area for the supplied CAPTRANS_INPUT_EsDecode_JOB
  *  and sets up the incoming circular buffer in a part of that area.
  *
  *  @param[in]  job - the CAPTRANS_INPUT_EsDecode_JOB whose buffer is to be configured
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_ConfigureIncomingBuffer(CAPTRANS_INPUT_EsDecode_JOB *job,
                                                                     uint32_t buffer_size,
                                                                     uint32_t reserved_size)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_ConfigureIncomingBuffer");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* Save the buffer size in the job */
    job->input_buffer_res_size = reserved_size;

    job->input_buffer_base = (uint8_t *) CAPTRANS_ALLOC(buffer_size);
    if (NULL != job->input_buffer_base)
    {
        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("input buffer created as %p for stream handle %u",
                                             job->input_buffer_base,
                                             job->stream_handle));

        /* Set up the circular buffer with a base at input_buffer_base + reserved_size */
        job->incoming.base = job->input_buffer_base + reserved_size;
        job->incoming.read_pos = 0U;
        job->incoming.write_pos = 0U;
        job->incoming.size = buffer_size - reserved_size;
    }
    else
    {
        status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Server side MEMMAN_API_AllocShared failed for stream handle %u",
                                              job->stream_handle));
        CAPTRANS_INPUT_EsDecode_ConfigureIncomingBufferErrorHanlder(job);
    }

    return status;
}


/*===========================================================================*/
/**  @brief Flushes the incoming buffer of the supplied CAPTRANS_INPUT_EsDecode_JOB
  *  and closes the shared memory region associated with the job.
  *
  *  @param[in]  job - the CAPTRANS_INPUT_EsDecode_JOB whose buffer is to be reset.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_FreeIncomingBuffer(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_FreeIncomingBuffer");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    job->incoming.read_pos = 0U;
    job->incoming.write_pos = 0U;

    if (MEMMAN_API_STATUS_OK != CAPTRANS_FREE(job->input_buffer_base))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("CAPTRANS_FREE failed for stream handle %u", job->stream_handle));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    return status;
}

/*===========================================================================*/
/**  @brief Checks if caption delivery has already been disabled for the given
  *  job. If not, it is disabled now.
  *
  *  @param[in]  job - the CAPTRANS_CONTROL_JOB being stopped
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_EsDecode_CheckAndStopInput(CAPTRANS_INPUT_EsDecode_JOB *job)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EsDecode_CheckAndStopInput");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if (job->delivery_enabled == true)
    {
        DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Caption delivery hasn't yet been stopped for stream %d. Stopping it now.", job->stream_handle));

        /* Reset the delivery flag */
        job->delivery_enabled = false;
    }
}
