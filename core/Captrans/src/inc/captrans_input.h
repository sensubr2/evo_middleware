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

#ifndef CAPTRANS_INPUT_H_
#define CAPTRANS_INPUT_H_

#include "systemitc_api.h"
#include "captrans_private_common.h"
#include "captrans_control.h"
#include "captrans_input_esdecode.h"

/**
 * @defgroup CAPTRANS_HandleDeliver_types CAPTRANS Handle Deliver types
 * @ingroup MediaServices
 *
 * @{
 */
#define CAPTRANS_VBI_DATA_LINE_NUMBER_SIZE       2U          /* Num bytes needed to store VBI output line number */
#define CAPTRANS_VBI_DATA_PTS_BYTE_ARRAY_SIZE    5U          /* Num bytes needed to store PTS byte array */

/* Alarm call thread queue */
extern SYSTEMITC_API_QUEUE captrans_stc_queue;
extern SYSTEMITC_API_QUEUE* CAPTRANS_STC_QUEUE;

/* Alarm Call Events and Payloads */
#define CAPTRANS_STC_EV_BASE                 0x20U
#define CAPTRANS_STC_EV_PES_DATA_AVAILABLE   (CAPTRANS_STC_EV_BASE + 0x01U)
#define CAPTRANS_STC_EV_SHUTDOWN_THREAD      (CAPTRANS_STC_EV_BASE + 0x02U)

typedef struct captrans_stc_pl_pes_data_available
{
    uint32_t stream_handle;
    uint32_t num_bytes;
    ClockValue pts;
}CAPTRANS_STC_PL_PES_DATA_AVAILABLE;

typedef struct captrans_stc_pl_vbi_data_available
{
    uint32_t stream_handle;
}CAPTRANS_STC_PL_VBI_DATA_AVAILABLE;

/**
 * @addtogroup CAPTRANS_VBI_Methods
 * @ingroup MediaServices
 * @{
 */

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_INPUT module. This
  *  includes the allocation of dynamic memory.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_Init(void);

/*===========================================================================*/
/**  @brief Performs the termination of the CAPTRANS_INPUT module. This
  *  includes the freeing of previously allocated dynamic memory.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_Term(void);

/*===========================================================================*/
/**  @brief A client supplied callback function that is called by CAPTRANS to
  *  indicate that caption data is ready to be read out of the transfer buffer.
  *  A function of this type is registered with CAPTRANS using the
  *  CAPTRANS_INPUT_EnableCaptionDelivery function. After receiving this
  *  callback, the client should read the specified number of bytes from the
  *  transfer buffer.
  *
  *  It is intended that under normal circumstances the transfer buffer size
  *  will be large enough to accommodate whole data blocks (PES packets) but to
  *  allow for situations where this is not the case the data_complete flag has
  *  been provided. When a data block has to be split across two or more
  *  transfer cycles, this flag will be set to false until the final transfer
  *  which completes the data block. The data_complete flag lies within the
  *  aux_data bitfield. A new data block will always begin with a
  *  fresh call to this transfer function.
  *
  *  This function is also used by CAPTRANS to inform the client when a reset of
  *  CAPTRANS's buffers has occurred. It will do this by setting the size to
  *  zero and the reset_occurred flag (also within aux_data) to true. The reset
  *  may have been due to some error, e.g. a buffer overrun, or may have been
  *  caused deliberately, e.g. due to a change in the caption language
  *  selection, where it is necessary to discard data relating to the original
  *  language before providing data for the new language. In either case, it
  *  is advisable that the client should also flush any data it is holding.
  *
  *  Note that the passsed buffer pointer is only valid in the context of the
  *  callback. Any data needed outside of the callback should be copied by the
  *  client. It is also worth noting that the callback function should not
  *  block.
  *
  *  @param[in] client_handle - the value passed to
  *             CAPTRANS_INPUT_EnableCaptionDelivery, to enable the client
  *             to track different subscriptions
  *  @param[in] pts - A CDI ClockValue structure containing the current
  *             PTS value.
  *  @param[in] *data - pointer to the transfer buffer
  *  @param[in] data_length - the number of bytes that are ready for reading from the
  *             transfer buffer
  *  @param[in] aux_data - a bitfield that contains the data_complete and
  *             reset_occurred flags
  *
  *  @retval void
  *
  *  @pre  This function must have been registered with CAPTRANS using
  *        #CAPTRANS_INPUT_EnableCaptionDelivery
  *  @post None
  *
  *  @sa CAPTRANS_INPUT_EnableCaptionDelivery
  */
/*===========================================================================*/
typedef void (*CAPTRANS_INPUT_DATA_TRANSFER)(
            CAPTRANS_Handle client_handle,
            ClockValue pts,
            const uint8_t* data,
            uint32_t data_length,
            CAPTRANS_INPUT_FLAGS aux_data);


/**
  * @brief This structure that holds the details of a request for caption delivery to a client.
  */
typedef struct
{
    uint32_t stream_handle;                         /*!< @brief Identifies the caption data stream to be delivered */
    CAPTRANS_INPUT_REQUEST_HANDLE   request_handle;  /*!< @brief Uniquely identifies this request */
    CAPTRANS_Handle                 client_handle;
    CAPTRANS_INPUT_DATA_TRANSFER    transfer_func;
} CAPTRANS_INPUT_JOB;

/* @} */


/******************************************************************************/

/**
 * @defgroup CAPTRANS_HandleDeliver_Methods CAPTRANS Handle Deliver Method Prototypes
 * @ingroup MediaServices
 * @{
 */


uint32_t CAPTRANS_INPUT_WriteSubData(CAPTRANS_INPUT_EsDecode_JOB *job, uint8_t *address, uint32_t num_bytes, ClockValue pts);

/*===========================================================================*/
/**  @brief Handles incoming enable caption delivery requests from the
  *  CAPTRANS_INPUT interface. It is currently assumed that all clients for
  *  the caption data reside in a different process.
  *
  *  Caption data transfer is implemented using a shared memory area that is
  *  created when CAPTRANS is first configured for a given caption stream by
  *  MPM. During this call, the caption stream is identified using the stream
  *  handle and the size and name of the shared area are returned to the
  *  client.
  *
  *  To uniquely identify this request for caption data, CAPTRANS generates a
  *  request_handle which is to be used by the client on all future calls to
  *  CAPTRANS.
  *
  *  @param[in]  stream_handle - uniquely identifies a caption stream.
  *  @param[in]  transfer_func - pointer to transfer function.
  *  @param[in]  client_handle - client supplied handle to be passed back to the
  *              client at each invocation of the callback function.
  *  @param[out] *request_handle - identifies this request for caption data
  *              transfer.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  CAPTRANS must have been told to open a decoder instance for the
  *        given stream_handle.
  *  @post CAPTRANS will start delivering caption data to the client when it
  *        becomes available.
  *
  *  @sa CAPTRANS_INPUT_DisableCaptionDelivery()
  *  @sa CAPTRANS_INPUT_ResetDataTransfer()
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_EnableCaptionDelivery( uint32_t stream_handle,
                                                    CAPTRANS_INPUT_DATA_TRANSFER transfer_func,
                                                    CAPTRANS_Handle client_cookie,
                                                    CAPTRANS_INPUT_REQUEST_HANDLE *request_handle);


/*===========================================================================*/
/**  @brief Handles incoming disable caption delivery requests from the
  *  CAPTRANS_INPUT interface.
  *
  *  @param[in] request_handle - identifies an earlier request for caption data.
  *
  *  @retval #CAPTRANS_STATUS_OK upon successful completion.
  *  @retval #CAPTRANS_STATUS_PARAMETER_ERROR if the request handle is not
  *          recognised.
  *  @retval #CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  The client must have previously enabled caption delivery.
  *  @post CAPTRANS will stop delivering caption data
  *  @post CAPTRANS will remove this caption data request from its register
  *        of requests.
  *
  *  @sa CAPTRANS_INPUT_EnableCaptionDelivery()
  *  @sa CAPTRANS_INPUT_ResetDataTransfer()
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_DisableCaptionDelivery(CAPTRANS_INPUT_REQUEST_HANDLE request_handle);


/*===========================================================================*/
/**  @brief Handles incoming reset data transfer requests from the
  *  CAPTRANS_INPUT interface.
  *
  *  @param[in] request_handle - identifies an earlier request for caption data.
  *
  *  @retval #CAPTRANS_STATUS_OK upon successful completion.
  *  @retval #CAPTRANS_STATUS_PARAMETER_ERROR if the request handle is not
  *          recognised.
  *  @retval #CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  The client should have previously enabled caption delivery.
  *  @post CAPTRANS flushes its buffers and informs clients of the reset.
  *  @post Filtering of the incoming data stream is restarted, though data
  *        received before the start of the next data block is discarded.
  *  @post Delivery of caption data is restarted.
  *
  *  @sa CAPTRANS_INPUT_EnableCaptionDelivery(),
  *  @sa CAPTRANS_DisableCaptionDelivery(),
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ResetDataTransfer(CAPTRANS_INPUT_REQUEST_HANDLE request_handle);


/*===========================================================================*/
/**  @brief Called from CAPTRANS_CONTROL_InitJobLists to initialise the list
  *  of CAPTRANS_INPUT_JOBs. These hold details of the requests from clients
  *  for the delivery of caption data.
  *
  *  @retval CAPTRANS_STATUS_OK upon successful completion
  *  @retval CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The configuration file must have already been read to obtain the
  *        sizes of the job lists
  *  @post Memory for the deliver_job list will have been allocated and the
  *        parameters within it will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_InitDeliverJobList(void);


/*===========================================================================*/
/**  @brief Called from CAPTRANS_CONTROL_CloseJobLists to close the deliver_job
  *  list.
  *
  *  @retval CAPTRANS_STATUS_OK upon successful completion
  *  @retval CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The deliver_job list must have previously been initialised
  *  @post Memory for the deliver_job list will have been freed
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_CloseDeliverJobList(void);


/*===========================================================================*/
/**  @brief Informs those clients that have requested the caption data for the
  *  stream indicated in the supplied control_job that data is now available.
  *
  *  Packet data transfer actually takes place using the shared memory area
  *  that was disclosed to the client when it enabled caption delivery. This
  *  function, however, assembles a message about the data that is sent to the
  *  client via IPC to let it know that data is ready to be read. The contents
  *  of the message include the offset of the data start position within the
  *  shared region and its length, as well as the current time and a flag to
  *  indicate that the packet data is complete (there is currently no support
  *  for partial packets).
  *
  *  This function blocks until the client has read the data from the shared
  *  region.
  *
  *  @param[in] control_job - holds details about the caption stream.
  *  @param[in] offset - the position in the shared memory area where the
  *             caption data begins.
  *  @param[in] data_len - the length of the caption data.
  */
/*===========================================================================*/
void CAPTRANS_INPUT_PostPacketToDecoder(const CAPTRANS_INPUT_EsDecode_JOB *control_job,
                                        uint32_t offset,
                                        uint32_t data_len,
                                        ClockValue pts);


/*===========================================================================*/
/**  @brief Informs those clients that have requested the caption data for the
  *  stream indicated in the supplied control_job that a reset has occurred.
  *
  *  This is done by bundling up an IPC message of the same sort that is used
  *  for notifications that caption data is available but the RESET_OCCURRED
  *  flag is set in the aux_data bitfield.
  *
  *  This function blocks until the client has handled this notification.
  *
  *  @param[in] control_job - holds details about the caption stream.
  */
/*===========================================================================*/
void CAPTRANS_INPUT_PostResetWarningToDecoder(const CAPTRANS_INPUT_EsDecode_JOB *control_job);

/*===========================================================================*/
/**  @brief Handles the CAPTRANS_STC_EV_PES_DATA_AVAILABLE event that is posted
  *  by CAPTRANS_ProcessVbiPesPacket when it first adds fresh data to the
  *  vbi_job holding buffer, and also by CAPTRANS_AttemptPesProcessing itself
  *  if a packet is successfully processed on the previous pass.
  *
  *  @param[in] payload - contains the stream handle.
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DoDataAvailable(const void *payload);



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
  *  @retval CAPTRANS_STATUS_OK upon successful completion,
  *  @retval CAPTRANS_STATUS_PARAMETER_ERROR if there is an error or
  *          inconsistency in a supplied parameter.
  *  @retval CAPTRANS_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @retval CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  The tpid filter must have already been set with the correct tpid
  *  @post The elementary filter will have been configured for the reception of
  *        a pes data stream
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ConfigPesFilter(   CAPTRANS_INPUT_EsDecode_JOB *current_job,
                                                size_t buffer_size,
                                                size_t threshold);

/*===========================================================================*/
/**  @brief Starts the reception of the pes data stream on the elementary
  *  stream filter that is associated with the supplied CAPTRANS_INPUT_EsDecode_JOB.
  *  In addition, an event is posted to the CAPTRANS_INPUT_DEVMON_QUEUE to add the
  *  filter to the list of devices being polled.
  *
  *  @param[in] current_job - the job whose filter is to be started
  *
  *  @retval CAPTRANS_STATUS_OK upon successful completion,
  *  @retval CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  The filter must have previously been configured
  *  @post Filtering on the pes data stream will have commenced
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_StartPesFilter(const CAPTRANS_INPUT_EsDecode_JOB *current_job);

/*===========================================================================*/
/**  @brief Stops the reception of the pes data stream on the elementary
  *  stream filter that is associated with the supplied CAPTRANS_INPUT_EsDecode_JOB.
  *  In addition, an event is posted to the CAPTRANS_INPUT_DEVMON_QUEUE to remove the
  *  filter from the list of devices being polled.
  *
  *  @param[in] current_job - the job whose filter is to be stopped
  *
  *  @retval CAPTRANS_STATUS_OK upon successful completion,
  *  @retval CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  The filter must have previously been started
  *  @post Filtering on the pes data stream will have stopped
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_StopPesFilter(const CAPTRANS_INPUT_EsDecode_JOB *current_job);

/*===========================================================================*/
/**  @brief Closes the elementary stream filter that is associated with the
  *  supplied CAPTRANS_INPUT_EsDecode_JOB.
  *
  *  @param[in] current_job - the job whose filter is to be closed
  *
  *  @retval CAPTRANS_STATUS_OK upon successful completion,
  *  @retval CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @pre  The filter must have previously been configured
  *  @post The filter will have been closed
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ClosePesFilter(const CAPTRANS_INPUT_EsDecode_JOB *current_job);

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
void CAPTRANS_INPUT_HandlePesDataReady(uint32_t stream_handle);

/*===========================================================================*/
/**  @brief Handles a DATA_DISCARDED event from the pes filter. This indicates
  *  that the driver buffer has overflowed. To recover from this event, CAPTRANS
  *  reads any remaining bytes currently in the driver buffer into the incoming
  *  buffer, then flushes the incoming buffer. Further actions depend upon the
  *  caption stream type:
  *
  *  For VBI teletext data, no further action is taken. The holding buffer
  *  contains processed VBI data and there is no need for it to be flushed.
  *  For DVB subtitle data, the caption presentation client will need to be
  *  informed that data has been lost and that a reset has occurred.
  *
  *  @param[in] stream_handle - identifies the job for which data has been
  *             discarded.
  *
  *  @post The incoming data buffer for the specified job will have been
  *        flushed
  */
/*===========================================================================*/
void CAPTRANS_INPUT_HandlePesDataDiscarded(uint32_t stream_handle);

/*===========================================================================*/
/**  @brief Flushes the incoming buffer of the supplied CAPTRANS_INPUT_EsDecode_JOB
  *  and informs the client(s) of the stream that a reset has occurred.
  *
  *  @param[in]  job - the job whose buffer is to be reset
  */
/*===========================================================================*/
void CAPTRANS_INPUT_PerformPesReset(CAPTRANS_INPUT_EsDecode_JOB *job);



/*===========================================================================*/
/**  @brief Resets the  STC  array
  *
  */
/*===========================================================================*/
void CAPTRANS_INPUT_ResetStcArray(void);

/* @} */

#endif

