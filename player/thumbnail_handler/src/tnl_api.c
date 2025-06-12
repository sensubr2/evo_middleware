/* Standard Includes */
#include <stdio.h>
#include "tnl_api.h"
#include "tnl_common.h"
#include "tnl_mem.h"
#include "tnl_config.h"
#include "tnl_worker.h"
#include "tnl_downloader.h"//TODO:can be removed if     TNL_DOWNLOADER_Init()is not called from this file.
#include "avcu_api.h"

/** thumbnail_handler segment ID for DIAG */
uint32_t gTnlSegmentId; //TODO: check whether we can remove this as we are not using actual diag log infra.

/** avcu session handle to make avcu api calls. */
uint32_t gAvcuSessionHandle = 0;
TNL_API_SessionCallback gAvcuSessionCb = NULL;

/* Initialization indicator */
static uint32_t isInitialized = 0U;

/* UCSRV_Init() is calling AVCU_API_Init(). So from AVCU_API_Init(), TNL_API_Init() also can be called. Similarly follow for TNL_API_Term() */
SYSTEM_STATUS TNL_API_Init(void)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_Init");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER has been called for initialization"));

    /* Perform initialization only once */
    if(isInitialized == 0U)
    {
        status = TNL_CONFIG_Init();

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = TNL_MEM_Init();

            if (SYSTEM_STATUS_IS_OK(status))
            {
                isInitialized = 1U;
                DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER has been initialized successfully"));
            }
            else
            {
                DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL HANDLER : TNL_MEM_Init failed"));
            }
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL HANDLER : TNL_CONFIG_Init failed"));
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

SYSTEM_STATUS TNL_API_Term(void)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_Term");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER has been called for termination"));

    if(isInitialized)
    {
        status = TNL_MEM_Term();
        isInitialized = 0U;
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

/* API to set the AVCU session ID to TNL HANDLER. Setting AVCU session id to TNL hanlder means an AVCU session is up and running. So TNL worker and other required resources can be created/started here. */
SYSTEM_STATUS TNL_API_SetAVCUSessionAndStart(uint32_t avcuSessionHandle, TNL_API_SessionCallback callback, uint32_t prefSeekInterval)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_SetAVCUSessionAndStart");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER has been called for operation start"));

    gAvcuSessionHandle = avcuSessionHandle;

    status = TNL_WORKER_Init(avcuSessionHandle, callback, prefSeekInterval);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = TNL_DOWNLOADER_Init();
        DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_DOWNLOADER_Init() returned with status = %d ", status));
        if(SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_INFO(gTnlSegmentId, ("TNL_DOWNLOADER_Init() SYSTEM_STATUS_IS_OK"));
        }
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL_WORKER_Init() Failed!"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}


/* API to Reset the AVCU session ID to TNL HANDLER. */
SYSTEM_STATUS TNL_API_ResetAVCUSessionAndStop(uint32_t avcuSessionHandle)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_ResetAVCUSessionAndStop");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER has been called for operation stop"));

    if(avcuSessionHandle == gAvcuSessionHandle)
    {
        gAvcuSessionHandle = 0;
        gAvcuSessionCb = NULL;

        TNL_WORKER_SetTerminationStatus(true);

        status = TNL_DOWNLOADER_Term();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL_DOWNLOADER_Term() Failed!"));
        }

        status = TNL_WORKER_Term();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL_WORKER_Term() Failed!"));
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}


/* API to pass the asset details. Asset details will have the number of iframes. */
/* Post asset details to worker thread. upon receiving the event, worker thread should read the iframe urls from ABR. */
SYSTEM_STATUS TNL_API_ABRAssetInfo(TNL_ASSET_INFO* assetInfo)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_ABRAssetInfo");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER : ABR asset info received."));

    if((NULL != assetInfo) && (gAvcuSessionHandle == assetInfo->avcuSessionHandle) )
    {
        /* We need to pass only the required data to tnl worker thread.*/
        status = TNL_WORKER_SendAssetInfo(assetInfo);
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL HANDLER : Input(assetInfo) to function is NULL or AVCU session handle is incorrect!!"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}


/* API to Notify seek to TNL handler. 
 * This API is called by Core/httpplyr upon set position success notification.
 * Like initial playback and banner PlayFromStart.
 */
SYSTEM_STATUS TNL_API_NotifyPositionChange(uint32_t avcuSessionHandle, uint64_t position)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_NotifyPositionChange");

    if(gAvcuSessionHandle == avcuSessionHandle)
    {
        status = TNL_WORKER_NotifyPositionChange(position);
    }
    else
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("TNL HANDLER : Input(assetInfo) to function is NULL or AVCU session handle is incorrect!!"));
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

void *TNL_API_RequestMemory(size_t size)
{
    DIAG_DECLARE_FUNCTION("TNL_API_RequestMemory");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER : Request received for memory of %d byted", size));

    return TNL_MEM_malloc(size);
}

void TNL_API_FreeMemory(void *mem_ptr)
{
    DIAG_DECLARE_FUNCTION("TNL_API_FreeMemory");

    DIAG_LOG_TNL_MIL(gTnlSegmentId, ("TNL HANDLER : Request received for freeing memory : %p", mem_ptr));
    TNL_MEM_free(mem_ptr);
    return;
}

/* API for Registering a callback with TNL HANDLER */
/* AVCU will register this callback at the end of session creation. ?*/
SYSTEM_STATUS TNL_API_RegisterCallback(uint32_t avcuSessionHandle, TNL_API_SessionCallback callback)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_RegisterCallback");

    gAvcuSessionCb = callback;
    status = TNL_API_STATUS_OK;

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));
    return status;
}

/* API for application to request decode/cleanup of frames from a start index to an end index. */
/* If application can wait for the ready callback after this call, blank frames can be avoided. */
SYSTEM_STATUS TNL_API_DecodeAndCleanUp(uint32_t avcuSessionHandle, TNL_DCANDCL_REQ *tnl_dcandcl_req, TNL_DECODE_RESP *tnl_decode_resp)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("TNL_API_DecodeAndCleanUp");

    if((tnl_dcandcl_req == NULL) || ((tnl_dcandcl_req->segment_count > 0) && (tnl_decode_resp == NULL)))
    {
        DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("Invalid arguments !"));
    }
    else
    {
        DIAG_LOG_TNL_MIL(gTnlSegmentId, \
            ("Decode/Clear req for start_segment_index = %d, segemnt_count = %d, frame_limit = %d delStart:%d delCount:%d", \
            tnl_dcandcl_req->start_segment, tnl_dcandcl_req->segment_count, tnl_dcandcl_req->frame_limit,tnl_dcandcl_req->del_start_segment,tnl_dcandcl_req->del_segment_count));

        if(gAvcuSessionHandle == avcuSessionHandle)
        {
            /* pass this request to tnl worker thread.*/
            status = TNL_WORKER_SendDecodeAndCleanupRequest(avcuSessionHandle, tnl_dcandcl_req, tnl_decode_resp);
        }
        else
        {
            DIAG_LOG_TNL_ERROR(gTnlSegmentId, ("AVCU session handle is incorrect. Not proceeding to decode !"));
        }
    }

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("Exit status : 0x%x", status));

    return status;
}


/* Below 2 functions are used  ONLY  for thumbnail trickmode diagnostics :
     1. TNL_API_GetIframeInitCount
     2. TNL_API_GetDiagnosticsInfo
 */

/* API for getting total number of Iframe Init Segments. */
uint32_t TNL_API_GetIframeInitCount()
{
   return TNL_WORKER_GetIframeInitCount();
}

/* API to read thumbnail trickmode diagnostics info. */
SYSTEM_STATUS TNL_API_GetDiagnosticsInfo(TNL_DIAGNOSTICS *tnl_diag_data)
{
    SYSTEM_STATUS status = TNL_API_STATUS_FAILURE;

    status = TNL_WORKER_GetDiagnosticsInfo(tnl_diag_data);
    return status;
}

