/*
 * captrans_input_esdecode.h
 *
 *  Created on: 18 Jul 2013
 *      Author: bunces
 */

#ifndef CAPTRANS_INPUT_ESDECODE_H_
#define CAPTRANS_INPUT_ESDECODE_H_

#include <stdint.h>
#include "systemlocator.h"
#include "svm_captrans_esdecode.h"
#include "mcm_common.h"
#include "svm_captrans_esdecode.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_output.h"
#include "captrans_http.h"
#include "captrans_decode.h"
#include "captrans_encode.h"


/**
 * @defgroup CAPTRANS_INPUT_EsDecode_types CAPTRANS Control types
 * @ingroup MediaServices
 *
 * @{
 */

/**
  * @brief Holds the current state of a caption processing job.
  */
typedef enum
{
    CAPTRANS_INPUT_EsDecode_JOB_STATE_UNDEF = 0,
    CAPTRANS_INPUT_EsDecode_JOB_STATE_OPENED,           /*!< @brief Job has been opened */
    CAPTRANS_INPUT_EsDecode_JOB_STATE_CONFIGURED,       /*!< @brief Job has been configured */
    CAPTRANS_INPUT_EsDecode_JOB_STATE_FILTERING,        /*!< @brief Filtering has been started */
    CAPTRANS_INPUT_EsDecode_JOB_STATE_DECODING,         /*!< @brief Decoding has been started */
    CAPTRANS_INPUT_EsDecode_JOB_STATE_LASTVALUE
} CAPTRANS_INPUT_EsDecode_JOB_STATE;

#if 0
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
#endif

/**
  * @brief This is the master structure that holds the details of a current caption
  * processing job.
  */
typedef struct CAPTRANS_INPUT_EsDecode_JOB_tag
{
    CAPTRANS_INPUT_EsDecode_JOB_STATE state;                   /*!< @brief The current state of the job */
    uint32_t stream_handle;                             /*!< @brief Uniquely identifies the data stream */
    CAPTRANS_INPUT_DATA_TYPE data_type;                 /*!< @brief Teletext or DVB subtitles */
    bool delivery_enabled;                              /*!< @brief True if a client has requested delivery of the stream */
    MPM_ESDECODE_DATA_SOURCE data_source;               /*!< @brief Provides the means to access the data */
    MCM_MEDIACONN_HANDLE media_connection;              /*!< @brief Used on calls to MPM_STC interface */
    MCM_MEDIACONN_TYPE connection_type;                 /*!< @brief Indicates type of connection, needed when no PTS present */
    SYSTEMLOCATOR_Handle src_locator;                   /*!< @brief media connection source locator */
    SYSTEMLOCATOR_Handle dst_locator;                   /*!< @brief media connection destination locator */

    /* The following parameters are only applicable to PES data streams. When other
    stream types are supported, e.g. closed captions, then they should be moved elsewhere. */

    uint8_t *input_buffer_base;                                  /*!< @brief The base address of the input buffer memory area */
    uint32_t input_buffer_res_size;                              /*!< @brief The size of the reserved area in input buffer memory */
    int es_filter_fd;                                   /*!< @brief File descriptor for es filter */
    CAPTRANS_UTILS_CIRCULAR_BUFFER incoming;                   /*!< @brief A buffer for incoming stream data */
    bool pes_sync_flag;                                 /*!< @brief True if we are synced with the data stream */
    uint32_t unsynced_parse_index;                      /*!< @brief Counts total bytes parsed since sync attempt started */
    CAPTRANS_CANDIDATE_PACKET_STREAM *candidate_list;    /*!< @brief Pointer to array of candidate packet streams */

    /* Additional parameters for horizontal file subtitles */
    uint32_t low_threshold_level;
    bool discard_mode;
    bool threshold_crossed;

} CAPTRANS_INPUT_EsDecode_JOB;


/* @} */


/******************************************************************************/

/**
 * @defgroup CAPTRANS_INPUT_EsDecode_Methods CAPTRANS Control Method Prototypes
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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Init(void);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Term(void);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Open(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
  *  @param[in] connection_type - used by CAPTRANS to switch decoding alorithim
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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Configure(MCM_MEDIACONN_HANDLE connection_handle,
                                                MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                MPM_ESDECODE_DATA_SOURCE data_source,
                                                MCM_MEDIACONN_TYPE connection_type);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StartFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StartDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_FlushBuffer(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_SetSubLowThreshold(MPM_ESDECODE_STREAM_HANDLE stream_handle,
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
uint32_t CAPTRANS_INPUT_EsDecode_WriteSubData(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                              uint8_t *address,
                                              uint32_t num_bytes);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
 *   write data into the incoming subtitle buffer.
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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_GetSubBufferState(MPM_ESDECODE_STREAM_HANDLE stream_handle,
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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_SetSubDiscardMode(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                        bool discard_mode);

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
 *   set the discard mode of the decoder instance.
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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_SetLocators(MPM_ESDECODE_STREAM_HANDLE stream_handle,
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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StopDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_StopFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle);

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
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_Close(MPM_ESDECODE_STREAM_HANDLE stream_handle);

/*===========================================================================*/
/**  @brief Gets the semaphore that protects access to CAPTRANS's various job
  *  arrays. This function must be called before attempting to read or write
  *  to either a captrans_job or a vbi_job.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The static job arrays will be locked for exclusive access
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EsDecode_LockJobs(void);

/*===========================================================================*/
/**  @brief Releases the semaphore that protects access to CAPTRANS's various
  *  job arrays. This function must be called when access is no longer
  *  required.
  *
  *  @post The static job arrays will be unlocked
  */
/*===========================================================================*/
void CAPTRANS_INPUT_EsDecode_UnlockJobs(void);

/*===========================================================================*/
/**  @brief Finds the job in the captrans_job array that is associated with the
  *  supplied stream_handle and returns a pointer to it.
  *
  *  @param[in] stream_handle - identifies the decoder instance (job)
  *
  *  @return pointer to the CAPTRANS_INPUT_EsDecode_JOB struct if successful
  *  @return NULL pointer otherwise
  */
/*===========================================================================*/
CAPTRANS_INPUT_EsDecode_JOB *CAPTRANS_INPUT_EsDecode_GetJobByHandle(uint32_t stream_handle);


#endif /* CAPTRANS_INPUT_ESDECODE_H_ */
