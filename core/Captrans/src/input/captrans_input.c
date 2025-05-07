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

#include <string.h>

#include "captrans_common.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_input.h"
#include "captrans_monitor.h"
#include "captrans_itc.h"
#include "captrans_input_if.h"
#include "diag_log.h"
#include "ipc_common.h"
#include "svm_captrans_esdecode.h"
#include "systemitc_api.h"


CAPTRANS_INPUT_JOB *captrans_input_job;

static CAPTRANS_INPUT_REQUEST_HANDLE f_current_request_handle = 0U;

static void CAPTRANS_ResetDeliverJob(CAPTRANS_INPUT_JOB *job);
static CAPTRANS_INPUT_REQUEST_HANDLE CAPTRANS_GenerateRequestHandle(void);
static CAPTRANS_INPUT_JOB* CAPTRANS_GetFreeDeliverJob(void);
static CAPTRANS_INPUT_JOB* CAPTRANS_GetDeliverJobByRequestHandle(CAPTRANS_INPUT_REQUEST_HANDLE request_handle);
static CAPTRANS_INPUT_JOB* CAPTRANS_GetDeliverJobByStreamHandle(uint32_t stream_handle);
static void CAPTRANS_INPUT_MakeAndSendCallbackPayload(  const CAPTRANS_INPUT_EsDecode_JOB *control_job,
                                                        CAPTRANS_INPUT_FLAGS aux_data,
                                                        uint32_t offset,
                                                        uint32_t data_len,
                                                        ClockValue pts);

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_INPUT module. This
  *  includes the allocation of dynamic memory.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    CAPTRANS_INPUT_AllocateStcArray();

    l_status |= CAPTRANS_INPUT_InitDeliverJobList();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to initialize delivery job queue"));
    }

    l_status |= CAPTRANS_INPUT_STC_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to initialize CAPTRANS_INPUT_STC"));
    }

    l_status |= CAPTRANS_INPUT_DevMon_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to initialize CAPTRANS_INPUT_DevMon"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Performs the termination of the CAPTRANS_INPUT module. This
  *  includes the freeing of previously allocated dynamic memory.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    l_status |= CAPTRANS_INPUT_DevMon_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to terminate CAPTRANS_INPUT_DevMon"));
    }

    l_status |= CAPTRANS_INPUT_STC_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to terminate CAPTRANS_INPUT_STC"));
    }

    l_status |= CAPTRANS_INPUT_CloseDeliverJobList();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to free deliver joblist"));
    }

    CAPTRANS_INPUT_FreeStcArray();

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);
    return status;
}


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
                                                    CAPTRANS_Handle client_handle,
                                                    CAPTRANS_INPUT_REQUEST_HANDLE *request_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_INPUT_JOB *deliver_job = NULL;
    CAPTRANS_INPUT_EsDecode_JOB *control_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_EnableCaptionDelivery");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        control_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle(stream_handle);

        if (control_job != NULL)
        {
            deliver_job = CAPTRANS_GetFreeDeliverJob();

            /* Store data in a CAPTRANS_INPUTY_JOB structure */
            if (deliver_job != NULL)
            {
                *request_handle = CAPTRANS_GenerateRequestHandle();

                deliver_job->stream_handle  = stream_handle;
                deliver_job->client_handle = client_handle;
                deliver_job->transfer_func = transfer_func;
                deliver_job->request_handle = *request_handle;

                /* Ensure that delivery of PES packets is enabled */
                control_job->delivery_enabled = true;

                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Caption delivery enabled for stream_handle %u", stream_handle));

                status = CAPTRANS_STATUS_OK;
            }
        }
        else
        {
            /* Stream handle not recognised */
            status = CAPTRANS_STATUS_PARAMETER_ERROR;
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief Handles incoming disable caption delivery requests from the
  *  CAPTRANS_INPUT interface.
  *
  *  @param[in] request_handle - identifies an earlier request for caption data.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the request handle is not
  *          recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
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
SYSTEM_STATUS CAPTRANS_INPUT_DisableCaptionDelivery(CAPTRANS_INPUT_REQUEST_HANDLE request_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t stream_handle;
    CAPTRANS_INPUT_JOB *deliver_job = NULL;
    CAPTRANS_INPUT_EsDecode_JOB *control_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DisableCaptionDelivery");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        deliver_job = CAPTRANS_GetDeliverJobByRequestHandle(request_handle);

        if (deliver_job != NULL)
        {
            stream_handle = deliver_job->stream_handle;

            /* Get rid of this deliver_job */
            CAPTRANS_ResetDeliverJob(deliver_job);

            /* If there are no other deliver_jobs referencing this stream_handle ... */
            if (CAPTRANS_GetDeliverJobByStreamHandle(stream_handle) == NULL)
            {
                /* ... then find the matching control_job and ... */
                control_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle(stream_handle);
                if (control_job != NULL)
                {
                    /* ... turn off delivery of PES packets */
                    control_job->delivery_enabled = false;
                }
                else
                {
                    /* Did not find the control_job for this stream */
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Did not find the control_job for this stream"));
                }
            }
        }
        else
        {
            /* Request handle not recognised */
            DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Request handle not recognised"));
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }
    else
    {
        status = CAPTRANS_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief Handles incoming reset data transfer requests from the
  *  CAPTRANS_INPUT interface.
  *
  *  @param[in] request_handle - identifies an earlier request for caption data.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the request handle is not
  *          recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  @pre  The client should have previously enabled caption delivery.
  *  @post CAPTRANS flushes its buffers and informs clients of the reset.
  *  @post Filtering of the incoming data stream is restarted, though data
  *        received before the start of the next data block is discarded.
  *  @post Delivery of caption data is restarted.
  *
  *  @sa CAPTRANS_INPUT_EnableCaptionDelivery(),
  *  @sa CAPTRANS_INPUT_DisableCaptionDelivery(),
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ResetDataTransfer(CAPTRANS_INPUT_REQUEST_HANDLE request_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_INPUT_JOB *deliver_job = NULL;
    CAPTRANS_INPUT_EsDecode_JOB *control_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ResetDataTransfer");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    if (CAPTRANS_INPUT_EsDecode_LockJobs() == CAPTRANS_STATUS_OK)
    {
        deliver_job = CAPTRANS_GetDeliverJobByRequestHandle(request_handle);

        if (deliver_job != NULL)
        {
            control_job = CAPTRANS_INPUT_EsDecode_GetJobByHandle(deliver_job->stream_handle);
            if(control_job != NULL)
            {
                CAPTRANS_INPUT_PerformPesReset(control_job);
                status = CAPTRANS_STATUS_OK;
            }
            else
            {
                /* stream handle not recognised */
                status = CAPTRANS_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Request handle not recognised */
            status = CAPTRANS_STATUS_PARAMETER_ERROR;
        }

        CAPTRANS_INPUT_EsDecode_UnlockJobs();
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief Called from CAPTRANS_INPUT_EsDecode_InitJobLists to initialise the list
  *  of CAPTRANS_INPUT_JOBs. These hold details of the requests from clients
  *  for the delivery of caption data.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The configuration file must have already been read to obtain the
  *        sizes of the job lists
  *  @post Memory for the deliver_job list will have been allocated and the
  *        parameters within it will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_InitDeliverJobList(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t deliver_job_array_size;
    uint32_t i;

    deliver_job_array_size = sizeof(CAPTRANS_INPUT_JOB) * captrans_num_deliver_jobs;

    captrans_input_job = (CAPTRANS_INPUT_JOB *)CAPTRANS_ALLOC(deliver_job_array_size);

    if (captrans_input_job != NULL)
    {
        status = CAPTRANS_STATUS_OK;

        for (i = 0U; i < captrans_num_deliver_jobs; i++)
        {
            CAPTRANS_ResetDeliverJob(&captrans_input_job[i]);
        }
    }

    return status;
}


/*===========================================================================*/
/**  @brief Called from CAPTRANS_INPUT_EsDecode_CloseJobLists to close the deliver_job
  *  list.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The deliver_job list must have previously been initialised
  *  @post Memory for the deliver_job list will have been freed
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_CloseDeliverJobList(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    if (MEMMAN_API_STATUS_OK == CAPTRANS_FREE(captrans_input_job))
    {
        status = CAPTRANS_STATUS_OK;
    }

    return status;
}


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
                                        ClockValue pts)
{
    CAPTRANS_INPUT_FLAGS aux_data = CAPTRANS_INPUT_FLAG_DATA_COMPLETE;

    CAPTRANS_INPUT_MakeAndSendCallbackPayload(control_job, aux_data, offset, data_len, pts);
}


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
void CAPTRANS_INPUT_PostResetWarningToDecoder(const CAPTRANS_INPUT_EsDecode_JOB *control_job)
{
    CAPTRANS_INPUT_FLAGS aux_data = CAPTRANS_INPUT_FLAG_RESET_OCCURRED;
    ClockValue dummy;
    uint32_t offset = 0U;
    uint32_t data_len = 0U;

    dummy.high = 0U;
    dummy.low = 0U;

    CAPTRANS_INPUT_MakeAndSendCallbackPayload(control_job, aux_data, offset, data_len, dummy);
}


/*===========================================================================*/
/**  @brief Sets the parameters of the supplied CAPTRANS_INPUT_JOB to their
  *  initial states
  *
  *  @param[in]  job - the CAPTRANS_INPUT_JOB to be reset
  */
/*===========================================================================*/
static void CAPTRANS_ResetDeliverJob(CAPTRANS_INPUT_JOB *job)
{
    job->stream_handle  = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
    job->request_handle = CAPTRANS_INPUT_REQUEST_HANDLE_INVALID;
}


/*===========================================================================*/
/**  @brief Generates a CAPTRANS_INPUT_REQUEST_HANDLE that increments on every
  *  call. If the result is 0 then the request_handle is incremented once more
  *  as 0 indicates an invalid handle.
  *
  *  @return  The new request_handle to use.
  */
/*===========================================================================*/
static CAPTRANS_INPUT_REQUEST_HANDLE CAPTRANS_GenerateRequestHandle(void)
{
    f_current_request_handle++;

    /* Detect wraparound */
    if (f_current_request_handle == CAPTRANS_INPUT_REQUEST_HANDLE_INVALID)
    {
        f_current_request_handle = 1U;
    }

    return f_current_request_handle;
}


/*===========================================================================*/
/**  @brief Checks through the list of deliver_jobs to find the first free one.
  *
  *  @return  Pointer to the free job if one is found
  *  @return  NULL if a job is not found
  */
/*===========================================================================*/
static CAPTRANS_INPUT_JOB* CAPTRANS_GetFreeDeliverJob(void)
{
    CAPTRANS_INPUT_JOB *free_job = NULL;
    uint32_t i;

    for (i = 0U; i < captrans_num_deliver_jobs; i++)
    {
        if (captrans_input_job[i].request_handle == CAPTRANS_INPUT_REQUEST_HANDLE_INVALID)
        {
            free_job = &captrans_input_job[i];
            break;
        }
    }

    return free_job;
}


/*===========================================================================*/
/**  @brief Checks through the list of deliver_jobs to find the one identified
  *  by the supplied request_handle.
  *
  *  @return  Pointer to the job that is found
  *  @return  NULL if a job is not found
  */
/*===========================================================================*/
static CAPTRANS_INPUT_JOB* CAPTRANS_GetDeliverJobByRequestHandle(CAPTRANS_INPUT_REQUEST_HANDLE request_handle)
{
    CAPTRANS_INPUT_JOB *found_job = NULL;
    uint32_t i;

    for (i = 0U; i < captrans_num_deliver_jobs; i++)
    {
        if (captrans_input_job[i].request_handle == request_handle)
        {
            found_job = &captrans_input_job[i];
            break;
        }
    }

    return found_job;
}


/*===========================================================================*/
/**  @brief Checks through the list of deliver_jobs to find the first one that
  *  matches the supplied stream handle.
  *
  *  @return  Pointer to the job that is found
  *  @return  NULL if a job is not found
  */
/*===========================================================================*/
static CAPTRANS_INPUT_JOB* CAPTRANS_GetDeliverJobByStreamHandle(uint32_t stream_handle)
{
    CAPTRANS_INPUT_JOB *found_job = NULL;
    uint32_t i;

    for (i = 0U; i < captrans_num_deliver_jobs; i++)
    {
        if (captrans_input_job[i].stream_handle == stream_handle)
        {
            found_job = &captrans_input_job[i];
            break;
        }
    }

    return found_job;
}


/*===========================================================================*/
/**  @brief Identifies the clients that have enabled delivery of the stream
  *  indicated in the supplied control_job, then bundles up and sends a message
  *  payload to each of them. The message payload is of a form that the CAPTRANS
  *  client library knows how to unbundle and is built using the supplied input
  *  parameters.
  *
  *  This function blocks until the client has read the data from the shared
  *  region.
  *
  *  @param[in] control_job - holds details about the caption stream.
  *  @param[in] aux_data - a bitfield containing information for the client.
  *  @param[in] private_data - a bitfield containing private information for
  *             the CAPTRANS client library.
  *  @param[in] offset - the position in the shared memory area where the
  *             caption data begins.
  *  @param[in] data_len - the length of the caption data.
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_MakeAndSendCallbackPayload(const CAPTRANS_INPUT_EsDecode_JOB *control_job,
                                                      CAPTRANS_INPUT_FLAGS aux_data,
                                                      uint32_t offset,
                                                      uint32_t data_len,
                                                      ClockValue pts)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_MakeAndSendCallbackPayload");

    for (i = 0U; i < captrans_num_deliver_jobs; i++)
    {
        if (captrans_input_job[i].stream_handle == control_job->stream_handle)
        {
            if (status == CAPTRANS_STATUS_OK)
            {
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Calling client callback function with len %d aux %d",
                        data_len,
                        aux_data));

                (void)(captrans_input_job[i].transfer_func)(
                        captrans_input_job[i].client_handle,
                        pts,
                        control_job->input_buffer_base + offset,
                        data_len,
                        aux_data);
            }
        }
    }
}


