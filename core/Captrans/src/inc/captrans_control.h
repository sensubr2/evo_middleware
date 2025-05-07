#ifndef CAPTRANS_CONTROL_H_
#define CAPTRANS_CONTROL_H_

#include <stdint.h>
#include "systemlocator.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "mcm_common.h"
#include "svm_captrans_esdecode.h"
#include "mpm_esdecode.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_output.h"
#include "captrans_http.h"
#include "captrans_decode.h"
#include "captrans_encode.h"
#include "systemalarm.h"
/**
 * @defgroup CAPTRANS_CONTROL_types CAPTRANS Control types
 * @ingroup MediaServices
 *
 * @{
 */

#define MAXIMUM_OUTPUTS_PER_JOB 1U
#define MAXIMUM_PENDING_CUES    16U

#define CAPTRANS_CONTROL_DECODEDATA_LOCK(job)   (void)SYSTEMUTIL_THR_MutexLock(&(job)->decodedata_mutex)
#define CAPTRANS_CONTROL_DECODEDATA_UNLOCK(job) (void)SYSTEMUTIL_THR_MutexUnlock(&(job)->decodedata_mutex)

/**
  * @brief Holds the mime type of a caption processing job.
  */
typedef enum
{
    CAPTRANS_CONTROL_MIME_TYPE_UNDEF = 0,
    CAPTRANS_CONTROL_MIME_TYPE_WEBVTT,
    CAPTRANS_CONTROL_MIME_TYPE_TTML,
#ifdef CAPTRANS_TEST
    CAPTRANS_CONTROL_MIME_TYPE_TEST,
#endif
    CAPTRANS_CONTROL_MIME_TYPE_LASTVALUE
} CAPTRANS_CONTROL_MIME_TYPE;

/**
  * @brief Holds the current state of a caption processing job.
  */
typedef enum
{
    CAPTRANS_CONTROL_JOB_STATE_UNDEF = 0,
    CAPTRANS_CONTROL_JOB_STATE_OPENED,           /*!< @brief Job has been opened */
    CAPTRANS_CONTROL_JOB_STATE_CONFIGURED,       /*!< @brief Job has been configured */
    CAPTRANS_CONTROL_JOB_STATE_FILTERING,        /*!< @brief Filtering has been started */
    CAPTRANS_CONTROL_JOB_STATE_DECODING,         /*!< @brief Decoding has been started */
    CAPTRANS_CONTROL_JOB_STATE_LASTVALUE
} CAPTRANS_CONTROL_JOB_STATE;


/**
  * @brief A structure that is used to help CAPTRANS when synchronising with an
  * incoming PES data stream. Every time a potential PES packet header is discovered
  * in the incoming data one of these structures is allocated in order to determine
  * if subsequent packet headers are discovered in their expected positions.
  */
typedef struct
{
    uint32_t    last_index;            /*!< @brief Index where the last packet of this chain was found */
    uint32_t    next_index;            /*!< @brief Index where the next packet of this chain should begin */
    uint32_t    sync_count;            /*!< @brief How many packets in a row have been found */
} CAPTRANS_CANDIDATE_PACKET_STREAM;


typedef struct CAPTRANS_CONTROL_JOB_OUTPUT_tag
{
    CAPTRANS_CONTROL_MIME_TYPE mime_type;       /* @brief mime type http connection */
    CAPTRANS_HTTP_Handle connection_handle;     /* @brief handle of http connection */
    CAPTRANS_ENCODER_Handle encoder_handle;     /* @brief handle of encoder */
    CAPTRANS_CONNECTION_TYPE connection_type;   /* @brief connection type */
}CAPTRANS_CONTROL_JOB_OUTPUT;


/**
  * @brief This is the master structure that holds the details of a current caption
  * processing job.
  */
typedef struct CAPTRANS_CONTROL_JOB_tag
{
    SYSTEMUTIL_THR_Thread_t thread_id;                  /*!< @brief Worker thread id */
    SYSTEMITC_API_QUEUE event_queue;                    /*!< @brief Worker thread event queue */

    CAPTRANS_CONTROL_JOB_STATE state;                   /*!< @brief The current state of the job */
    CAPTRANS_CONTROL_Handle stream_handle;              /*!< @brief Uniquely identifies the data stream */
    CAPTRANS_INPUT_DATA_TYPE data_type;                 /*!< @brief Teletext or DVB subtitles */
    MPM_ESDECODE_DATA_SOURCE data_source;               /*!< @brief Provides the means to access the data */
    MCM_MEDIACONN_HANDLE media_connection;              /*!< @brief Used on calls to MPM_STC interface */
    SYSTEMLOCATOR_Handle src_locator;                   /*!< @brief media connection source locator */
    SYSTEMLOCATOR_Handle dst_locator;                   /*!< @brief media connection destination locator */
    MPM_STC_TAG stc_tag;
    ClockValue transcode_timing_orig_PTS;
    ClockValue transcode_timing_tx_PTS;
    xint64_t transcode_timing_tx_ms;
    int32_t lastPTSDrift;

    CAPTRANS_INPUT_REQUEST_HANDLE input_handle;
    CAPTRANS_DECODER_Handle decoder_handle;
    CAPTRANS_OUTPUT_Handle output_handle;

    uint32_t output_count;
    CAPTRANS_CONTROL_JOB_OUTPUT outputs[MAXIMUM_OUTPUTS_PER_JOB];    /* @brief outputs handled by this job */

    CAPTRANS_OUTPUT_CueHandle pending_cue_list[MAXIMUM_PENDING_CUES];
    SYSTEMUTIL_THR_Mutex_t decodedata_mutex; /* locked when decoding data and stopping decoding
                                                this protects 'the current state of the job' changing mid decode
                                                since the decoding checks the state and ignores data once stopped */
    bool                    is_transcode;   /*true - when current job is for transcoding false - otherwise */
    CAPTRANS_HTTP_Handle    transfer_http_job_handle;
    XLONG             file_handle;
    SYSTEMALARM_ALARM_HANDLE    transfer_alarm;

} CAPTRANS_CONTROL_JOB;

/* @} */


/******************************************************************************/

/**
 * @defgroup CAPTRANS_CONTROL_Methods CAPTRANS Control Method Prototypes
 * @ingroup MediaServices
 * @{
 */

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_CONTROL module. This
  *  includes the allocation of dynamic memory for the control job array, the
  *  vbi job array and the alarm call array. In addition, CAPTRANS's decoding
  *  control functions are registered with MPM via the MPM_ESDECODE interface.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  None
  *  @post Memory for the various job arrays will have been allocated
  *  @post CAPTRANS's decoding functions will have been registered with MPM
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Init(void);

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
SYSTEM_STATUS CAPTRANS_CONTROL_Term(void);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  open a decoder instance. CAPTRANS is capable of providing multiple decoder
  *  instances providing decoding services for a range of caption stream types.
  *  MPM must call this function for every decoder instance that it wishes to
  *  open, providing a unique stream handle in each case.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if the supplied handle is
  *          invalid or already in use.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  None
  *  @post The decoder will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Open(MPM_ESDECODE_STREAM_HANDLE stream_handle, bool is_transcode);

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
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if there is an error or
  *          inconsistency in a supplied parameter.
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must have been opened
  *  @pre  This decoder instance must not be currently decoding data.
  *  @pre  MPM must have made the necessary preparations in order to give
  *        CAPTRANS access to the elementary stream carrying the data.
  *  @post The decoder will have connected to the source of the data and will
  *        have prepared a buffer to accept it.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Configure(MCM_MEDIACONN_HANDLE connection_handle,
                                        MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                        MPM_ESDECODE_DATA_SOURCE data_source,
                                        MCM_MEDIACONN_TYPE connection_type);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  start filtering on a decoder instance. CAPTRANS will then start the CDI
  *  elementary filter device allocated for this stream and will store any
  *  incoming data in a buffer.
  *
  *  Note that MPM must then call CAPTRANS_CONTROL_StartDecoder before any
  *  processing of the incoming data will be done.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must have previously been configured
  *  @post If successful, this decoder will have commenced filtering of data.
  *  @post In the event of an error, this decoder will remain in the
  *        "configured" state.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StartFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  Filtering must have previously been started for this stream
  *  @post If successful, this decoder will have commenced processing of data.
  *  @post In the event of an error, this decoder will remain in the
  *        "filtering" state.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StartDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  flush CAPTRANS's PES data buffer. CAPTRANS will then reset the buffer
  *  pointers and notify decoders that the reset has occurred.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @post If successful, the incoming buffer for this .
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_FlushBuffer(MPM_ESDECODE_STREAM_HANDLE stream_handle);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the low threshold notification level of the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] low_threshold - the low threshold level to set in bytes
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any error.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_SetSubLowThreshold(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                 uint32_t low_threshold);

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
uint32_t CAPTRANS_CONTROL_WriteSubData(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                      uint8_t *address,
                                      uint32_t num_bytes);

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
uint32_t CAPTRANS_CONTROL_WriteSubDataEx(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                         PTS l_pts,
                                         uint8_t *address,
                                         uint32_t num_bytes);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  get the status of the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] size - the address of a uint32_t in which to place the size of the buffer
  *  @param[in] occupancy - the address of a uint32_t in which to place the number of used bytes
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_GetSubBufferState(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                uint32_t *size,
                                                uint32_t *occupancy);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the discard mode of the decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] discard_mode - the discard mode to set for the decoder (true for discard, false for don't discard)
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_SetSubDiscardMode(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                bool discard_mode);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the discard mode of the decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] discard_mode - the discard mode to set for the decoder (true for discard, false for don't discard)
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_SetLocators(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                SYSTEMLOCATOR_Handle src_locator,
                                                SYSTEMLOCATOR_Handle dst_locator);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  stop decoding on a caption stream.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  Decoding on this decoder instance must previously have been started.
  *  @post CAPTRANS will have halted the processing of data, returning to the
  *        "filtering" state.
  *  @post MPM may choose to either resume decoding or stop filtering.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StopDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  stop filtering on a decoder instance. CAPTRANS will then stop filtering on
  *  the caption stream for which it is currently configured. Internal data
  *  buffers will be flushed at this time, discarding any data that has been
  *  received but not yet displayed.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  Filtering on this decoder instance must previously have been started.
  *  @post CAPTRANS will have halted the filtering of data, returning to the
  *        "configured" state.
  *  @post MPM may choose to either resume filtering or to close the decoder
  *        instance.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StopFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  close a decoder instance. CAPTRANS will then free those resources allocated
  *  to the specified decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must be in an "opened" or "configured" state
  *  @post The resources used by the decoder instance will have been freed.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Close(MPM_ESDECODE_STREAM_HANDLE stream_handle);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS decoders, called when
  *  a decoder wishes to output a cue. A decoder may call this function twice,
  *  initially with valid_end_time set to false to indicate a pending cue with no
  *  valid end time, and later set to true to complete posting the cue.
  *  Control may output the cue whilst it is still pending if the stream time
  *  becomes too close to the current STC.
  *
  *  @param[in] control_handle  - the handle of the control job to post to
  *  @param[in] cue_handle      - the handle of the cue to post.
  *                                 If cue_handle = CAPTRANS_HANDLE_INVALID
  *                                 all pending cues are reparsed
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_PostCue(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS HTTP, called when
  *  HTTP recieves a request from an external client over HTTP. Control will
  *  either assign the request to an existing control job, or add the
  *  request to the pending requests cue. When assigned to a control job, Control
  *  will call CAPTRANS_HTTP_ConectionEstablished.
  *
  *  @param[in] connection_handle       - identifies the connection request
  *  @param[in] connection_type         - identifies the source type of connection (i.e. HTTP)
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_ConnectionRequest(CAPTRANS_Handle connection_handle, CAPTRANS_CONNECTION_TYPE connection_type);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS connection, called when
  *   connection has closed.
  *
  *  @param[in] connection_handle       - identifies the connection request
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_ConnectionClosed(CAPTRANS_Handle connection_handle);

/*===========================================================================*/
/**  @brief Initiates encoding of the subtitle data and dumps the data to a file in disk
  *
  *  @param[in] SYSTEMLOCATOR_Handle dst_locator - gives the destination of the file in disk
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_InitiateTranscodeContentToDisk(SYSTEMLOCATOR_Handle dst_locator);

/*===========================================================================*/
/**  @brief Takes the encoded data in a buffer and copy the same in a file in disk.
  *
  *  @param[in] CAPTRANS_Handle job_handle
  *             CAPTRANS_UTILS_ChunkList* chunk_list - input buffer
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_WriteTTMLSubDataIntoFile(CAPTRANS_Handle job_handle, const CAPTRANS_UTILS_ChunkList* chunk_list);

/*===========================================================================*/
/**  @brief Retrieves the properties of that particular connection.
  *
  *  @param[in] CAPTRANS_Handle job_handle
  *             CAPTRANS_ConnPset *pset
  *             CAPTRANS_CONNECTION_TYPE conn_type
  *
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_RetrieveConnPset(CAPTRANS_Handle job_handle,
                                             CAPTRANS_ConnPset *pset,CAPTRANS_CONNECTION_TYPE conn_type);

/*===========================================================================*/
/**  @brief Closes the file with transcoded subtitle content and free up the job.
  *
  *  @param[in] CAPTRANS_Handle job_handle
  *
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/

SYSTEM_STATUS CAPTRANS_CONTROL_TranscodeFile_Close(CAPTRANS_Handle job_handle);


/* @} */

#endif  /* CAPTRANS_CONTROL_H_ */



