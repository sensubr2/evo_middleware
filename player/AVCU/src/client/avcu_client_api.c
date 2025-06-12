/*
  Copyright (c) NDS Limited 2015

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* SYSTEM */
#include <ipc_tl_client.h>
#include <systemutil_mempool.h>

#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"

/* AVCU */
#include "avcu_common.h"
#include "avcu_api.h"
#include "avcu_ipc_common.h"
#include "avcu_client_ipc.h"
#include "avcu_cdm_api.h"
#include "avcu.h" /* version string */
#include <string.h>


/** AVCU segment ID for DIAG */
uint32_t gAvcuSegmentId;

/* Defines the name for the configuration section in the config file */
#define AVCU_CONFIG_SECTION_CLIENT_MEMORY_POOL                 ("AVCU_CLIENT_MEM_POOL")

/* Defines the name for the key of the pool name in the config file */
#define AVCU_MEMMAN_CLIENT_MEMORY_POOL_NAME_KEY                ("AVCU_CLIENT_POOL_NAME")

/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define AVCU_MEMMAN_CLIENT_MEMORY_POOL_FLAGS_KEY               ("AVCU_CLIENT_POOL_FLAGS")

/** @brief Defines the name for the key of the pool size in the config file*/
#define AVCU_MEMMAN_CLIENT_MEMORY_POOL_SIZE_KEY                ("AVCU_CLIENT_POOL_SIZE")

#define AVCU_MEMMAN_CLIENT_MEMORY_POOL_NAME_LENGTH 64U

#define AVCU_CLIENT_MEMORY_NAME_DEFAULT "AVCU_CLIENT_MEMORY"
#define AVCU_CLIENT_MEMORY_POOL_FLAGS_DEFAULT 0U
#define AVCU_CLIENT_MEMORY_POOL_SIZE_DEFAULT  4096

static MEMMAN_API_MemoryPoolHandle  *avcu_client_memory_pool = NULL; /* AVCU client memory pool handle */
static SYSTEMUTIL_CTX_Context       avcu_client_sysutil_context; /* AVCU client IPC  thread context */
static uint8_t g_clientCount = 0; /* Counter to keep track of number of times init called*/

/* Local function declarations */
static SYSTEM_STATUS initDiagSegments(void);

static SYSTEM_STATUS AVCU_Client_Free(void *ptr);
static void *AVCU_Client_Malloc(uint32_t size);
static int AVCU_Client_PrintMsg(char *msg);
static int AVCU_Client_PrintError(char *msg);

static void AVCU_Client_ReadMemoryPoolConfig(char *pool_name, uint32_t *pool_flags, uint32_t *pool_size);

/* Client side AVCU Initialisation function.This function will be invoked by AVCU clients (currently player is the only client).
 * It is responsible for all the initialisation needed for client AVCU module */
SYSTEM_STATUS AVCU_API_Init(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    char pool_name[AVCU_MEMMAN_CLIENT_MEMORY_POOL_NAME_LENGTH] = AVCU_CLIENT_MEMORY_NAME_DEFAULT;
    uint32_t pool_flag = AVCU_CLIENT_MEMORY_POOL_FLAGS_DEFAULT;
    uint32_t pool_size= AVCU_CLIENT_MEMORY_POOL_SIZE_DEFAULT;

    DIAG_DECLARE_FUNCTION("AVCU_API_Init");

    /* Perform initialization only once */
    if(g_clientCount == 0)
    {
        status = initDiagSegments();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("initDiagSegments failed with status = 0x%x", status));

        status = SYSTEMCONFIG_Init();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMCONFIG_Init failed with status = 0x%x", status));

        status = MEMMAN_API_Init();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("MEMMAN_API_Init failed with status = 0x%x", status));

        status = SYSTEMUTIL_THR_Init();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Init failed with status = 0x%x", status));

        status = SYSTEMLOCATOR_Init();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMLOCATOR_Init failed with status = 0x%x", status));

        AVCU_Client_ReadMemoryPoolConfig(pool_name, &pool_flag, &pool_size);

        /* Create the client side memory pool */
        status = MEMMAN_API_MemoryPoolCreateP(
                &avcu_client_memory_pool,                                               /* Mem pool handle */
                pool_name,                                                /* name of memory pool */
                pool_flag,                                                   /* flags (reserved for future use) */
                NULL,                                                    /* Let MemMan decide address */
                pool_size,                                                /* chunk size is given size */
                MEMMAN_API_MEMORY_POOL_NO_CHUNK, /* no need to grow */
                0U);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("MEMMAN_API_MemoryPoolCreateP failed with status = 0x%x", status));

        /* Create the context need for client thread */
        status = SYSTEMUTIL_CTX_ContextCreate(&avcu_client_sysutil_context, AVCU_Client_Malloc, AVCU_Client_Free, AVCU_Client_PrintMsg, AVCU_Client_PrintError);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_CTX_ContextCreate failed with status = 0x%x", status));

        /* Call client side IPC initialisation function */
        status = AVCU_CLIENT_IPC_Init(avcu_client_sysutil_context);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_IPC_Init failed with status = 0x%x", status));

        /* Initialize AVCU CDM */
        status = AVCU_CDM_API_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_CDM_API_STATUS_OS_FAILURE, ("failed to init AVCU CDM, status=%#x", status));

        DIAG_LOG_MIL(gAvcuSegmentId, ("Client initialisation done!!!"));
    }
    g_clientCount++;
    DIAG_LOG_INFO(gAvcuSegmentId, ("Client called Init and num client = 0x%x", g_clientCount));

    EXCEPTION_HANDLER;
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if(avcu_client_memory_pool != NULL)
        {
            (void)SYSTEMUTIL_CTX_ContextDestroy(avcu_client_sysutil_context);
        }
        (void)SYSTEMUTIL_THR_Term();
        (void)MEMMAN_API_Term();
        (void)SYSTEMCONFIG_Term();
        (void)DIAG_LOG_Term();
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

/* Called by AVCU clients(currently player) to terminate the AVCU client */
SYSTEM_STATUS AVCU_API_Term(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_Term");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Client AVCU_API_Term called"));

    g_clientCount--;

    if(g_clientCount == 0)
    {
        /* Terminate AVCU CDM */
        status = AVCU_CDM_API_Term();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CDM_API_Term failed with status = 0x%x", status));

        /* Terminate AVCU IPC */
        status = AVCU_CLIENT_IPC_Term();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_IPC_Term failed with status = 0x%x", status));

        status = SYSTEMUTIL_THR_Term();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Term failed with status = 0x%x", status));

        status = SYSTEMUTIL_CTX_ContextDestroy(avcu_client_sysutil_context);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Create failed with status = 0x%x", status));

        status = MEMMAN_API_Term();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("MEMMAN_API_Term failed with status = 0x%x", status));

        status = SYSTEMCONFIG_Term();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMCONFIG_Term failed with status = 0x%x", status));

        status = DIAG_LOG_Term();
        STAT_CHECK_ABORT_REPORT_ERR(status, ("DIAG_LOG_Term failed with status = 0x%x", status));
     }

    EXCEPTION_HANDLER;
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

SYSTEM_STATUS AVCU_API_UpdateStreamInfo ( uint32_t sessionHandle, uint32_t numStreams, AVCU_API_ES_STREAM_INFO *streamInfo )
{
	SYSTEM_STATUS status = AVCU_API_STATUS_OK;
	AVCU_IPC_MESSAGE session_msg;
	uint32_t stream;
	DIAG_DECLARE_FUNCTION("AVCU_API_UpdateStreamInfo");
	DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((numStreams < MAX_MSE_STREAMS), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("numStreams > MAX_MSE_STREAMS, status=%#x", status));

	session_msg.type = AVCU_IPC_MSG_UPDATE_STREAM_INFO;
	session_msg.sessionHandle = sessionHandle;
	session_msg.sessionData.sessionCreateInfo.numStreams = numStreams;
	/*copy the stream max video width and height for HDCP */
	for (stream = 0; stream < numStreams; stream++)
	{
		 session_msg.sessionData.sessionCreateInfo.streamInfo[stream].streamId	 = streamInfo[stream].streamId;
		 session_msg.sessionData.sessionCreateInfo.streamInfo[stream].streamType = streamInfo[stream].streamType;
		 session_msg.sessionData.sessionCreateInfo.streamInfo[stream].width = streamInfo[stream].width;
		 session_msg.sessionData.sessionCreateInfo.streamInfo[stream].height = streamInfo[stream].height;
	}
  	status = AVCU_CLIENT_SendMsgToServer(&session_msg, NULL);
	STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_API_UpdateStreamInfo failed with status = 0x%x", status));

	DIAG_LOG_MIL(gAvcuSegmentId, ("Client side AVCU_API_UpdateStreamInfo completed and status = 0x%x", status ));

	EXCEPTION_HANDLER;
	DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		 status = AVCU_API_STATUS_FAILURE;
	}
	else
	{
		 status = AVCU_API_STATUS_OK;
	}
	return status;

}

/* Client side create session API. This a synchronous API and the calling thread will be blocked.
 * This takes care of calling the server side create session through IPC and getting the results back.
 * On success, sessionInfo will be updated with valid values.
 */
SYSTEM_STATUS AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE sourceType,
                                     AVCU_API_SESSION_CB_FUNC cbListener,
                                     uint32_t numStreams,
                                     AVCU_API_ES_STREAM_INFO *streamInfo,
                                     AVCU_API_SESSION_CREATION_INFO *sessionInfo)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_IPC_MESSAGE session_msg;
    int stream;


    DIAG_DECLARE_FUNCTION("AVCU_API_CreateSession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_API_CreateSession called with sourceType = 0x%x", sourceType));
    /* Validate parameters */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((sourceType > AVCU_API_SOURCE_TYPE_UNDEF) && (sourceType < AVCU_API_SOURCE_TYPE_LAST)), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("invalid source type passed, status=%#x", status));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((sessionInfo != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL sessionInfo passed, status=%#x", status));

    /* Send the request to server */
    session_msg.type = AVCU_IPC_MSG_CREATE_SESSION;

    session_msg.sessionData.sessionCreateInfo.sourceType = sourceType;
    session_msg.sessionData.sessionCreateInfo.numStreams = numStreams;
    for (stream = 0; (stream < numStreams) && (stream < MAX_MSE_STREAMS); stream++)
    {
        session_msg.sessionData.sessionCreateInfo.streamInfo[stream].streamId   = streamInfo[stream].streamId;
        session_msg.sessionData.sessionCreateInfo.streamInfo[stream].streamType = streamInfo[stream].streamType;
    }

    /* For MSE streaming PLAYER will provide a callback, but in the case of DASH streaming
       no callback is provided.  The AVCU server must be told whether a callback is configured
       or not so that it can arrange to call it where necessary.  This is indicated by the
       cbListener_set flag in the CREATE_SESSION message. */

    // It is ABR internal playback
    if (NULL == cbListener)
    {
        session_msg.sessionData.sessionCreateInfo.cbListener_set = false;
        /* uri_of_manifest_size must be initialised to the size of uri_of_manifest as it is an
           in/out parameter. */
        session_msg.sessionData.sessionCreateInfo.uri_of_manifest_size = AVCU_IPC_MAX_URI_SIZE;
        status = SYSTEMLOCATOR_Serialize(sessionInfo->url,
                                         (uint8_t*)session_msg.sessionData.sessionCreateInfo.uri_of_manifest,
                                         &session_msg.sessionData.sessionCreateInfo.uri_of_manifest_size);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMLOCATOR_Serialize() FAILED status = 0x%#x", status));
    }
    else
    {
        session_msg.sessionData.sessionCreateInfo.cbListener_set = true;
        session_msg.sessionData.sessionCreateInfo.uri_of_manifest_size = 0;
        session_msg.sessionData.sessionCreateInfo.isSecure = sessionInfo->isSecure;
        memset(session_msg.sessionData.sessionCreateInfo.uri_of_manifest, 0, AVCU_IPC_MAX_URI_SIZE);
    }

    status = AVCU_CLIENT_SendMsgToServer(&session_msg, cbListener);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_SendMsgToServer failed with status = 0x%x", status));

    *sessionInfo = session_msg.sessionData.sessionInfo;

    DIAG_LOG_MIL(gAvcuSegmentId, ("Client side AVCU_API_CreateSession completed and the session handle = 0x%x", sessionInfo->sessionHandle));

    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

/* Client side destroy session API. This is a synchronous API and the calling thread will be blocked. */
SYSTEM_STATUS AVCU_API_DestroySession(uint32_t sessionHandle)
{
    SYSTEM_STATUS status;
    AVCU_IPC_MESSAGE session_msg;

    DIAG_DECLARE_FUNCTION("AVCU_API_DestroySession");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_API_DestroySession called for sessionHandle = 0x%x", sessionHandle));
    session_msg.type = AVCU_IPC_MSG_DESTROY_SESSION;
    session_msg.sessionHandle = sessionHandle;

    status = AVCU_CLIENT_SendMsgToServer(&session_msg, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_SendMsgToServer failed with status = 0x%x", status));

    DIAG_LOG_MIL(gAvcuSegmentId, ("Client side AVCU_API_DestroySession completed"));

    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

/* Client side Audio Flush session API to change Audio ES stream. This is a synchronous API and the calling thread will be blocked. */
SYSTEM_STATUS AVCU_API_AudioInvalidate(uint32_t sessionHandle,AVCU_AUDIO_FLUSH_DATA *data)
{
    SYSTEM_STATUS status;
    AVCU_IPC_MESSAGE session_msg;

    DIAG_DECLARE_FUNCTION("AVCU_API_AudioInvalidate");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_API_AudioInvalidate called for sessionHandle = 0x%x", sessionHandle));
    session_msg.type = AVCU_IPC_MSG_FLUSH_AUDIO;
    session_msg.sessionHandle = sessionHandle;
    session_msg.sessionData.sessionFlushInfo.position = data->position;
    session_msg.sessionData.sessionFlushInfo.sampleNumberToIgnore = data->sampleNumberToIgnore;
    session_msg.sessionData.sessionFlushInfo.requestID = data->requestID;

    status = AVCU_CLIENT_SendMsgToServer(&session_msg, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_SendMsgToServer failed with status = 0x%x", status));

    DIAG_LOG_MIL(gAvcuSegmentId, ("Client side AVCU_API_AudioInvalidate completed"));

    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

/* Client side Session SendSamples API. This is a synchronous API and the calling thread will be blocked. */
SYSTEM_STATUS AVCU_API_SessionSendSamples(uint32_t sessionHandle, uint32_t numSamples, uint32_t requestId, AVCU_API_STREAM_STATUS stream_status)
{
    SYSTEM_STATUS status;
    AVCU_IPC_MESSAGE session_msg;
    AVCU_API_SESSION_SAMPLE_INFO *sampleInfo = &(session_msg.sessionData.sessionSampleInfo);

    DIAG_DECLARE_FUNCTION("AVCU_API_SessionSendSamples");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_API_SessionSendSamples called for sessionHandle = 0x%x, numSamples = 0x%x, requestId = 0x%x", sessionHandle, numSamples, requestId));

    session_msg.type = AVCU_IPC_MSG_SESSION_SEND_SAMPLES;
    session_msg.sessionHandle = sessionHandle;
    sampleInfo->numSamples = numSamples;
    sampleInfo->requestId = requestId;
    sampleInfo->stream_status = stream_status;

    status =  AVCU_CLIENT_SendMsgToServer(&session_msg, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_SendMsgToServer failed with status = 0x%x", status));

    DIAG_LOG_INFO(gAvcuSegmentId, ("Client side AVCU_API_SessionSendSamples completed for sessionHandle = 0x%x", sessionHandle));

    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

/* Below function are not supported on AVCU client side */
SYSTEM_STATUS AVCU_API_CreateContext(const char *source, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE *pContextHandle)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_CreateContext");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_CreateContext API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_StallContext(AVCU_API_CONTEXT_HANDLE contextHandle, uint8_t enable)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_StallContext");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_StallContext API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_HaltContext(AVCU_API_CONTEXT_HANDLE contextHandle, uint8_t enable)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_HaltContext");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_HaltContext API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_DestroyContext(AVCU_API_CONTEXT_HANDLE contextHandle)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_DestroyContext");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_DestroyContext API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_ReadStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO **ppStreamInfo)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_ReadStreamInfo");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_ReadStreamInfo API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_FreeStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO *pStreamInfo)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_FreeStreamInfo");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_FreeStreamInfo API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SelectStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, const AVCU_API_SELECTED_STREAM *pSelectedStreams)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SelectStreamInfo");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SelectStreamInfo API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_FRAME *pFrame)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_GetCurrentFrame");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_GetCurrentFrame API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_AdvanceFrame(AVCU_API_CONTEXT_HANDLE contextHandle)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_AdvanceFrame");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_AdvanceFrame API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_Seek(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_Seek");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_Seek API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetStreamOffset(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_ID StreamId, AVCU_API_TIME_OFFSET offset)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetStreamOffset");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetStreamOffset API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetSpeed(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_SPEED speed)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetSpeed");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetSpeed API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_GetDuration(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP *p_duration)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_GetDuration");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_GetDuration API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_InitParameterBag(AVCU_API_PARAM_BAG *p_bag)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_InitParameterBag");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_InitParameterBag API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagPcmMimeType(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_PCM_MIME_TYPE *p_dlna_pcm_mime_type)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagPcmMimeType");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagPcmMimeType API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagAdditionalInfo(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_ADDITIONAL_INFO *p_dlna_additional_info)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagAdditionalInfo");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagAdditionalInfo API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagUserData(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_USER_DATA user_data)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagUserData");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagUserData API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFuncEx(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX error_notify_func_ex)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagErrNotifyFuncEx");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagErrNotifyFuncEx API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC error_notify_func)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagErrNotifyFunc");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagErrNotifyFunc API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagStatisticsNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC statistics_notify_func)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagStatisticsNotifyFunc");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagStatisticsNotifyFunc API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagAssetInfoNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC asset_info_notify_func)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagAssetInfoNotifyFunc");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagAssetInfoNotifyFunc API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagPdlPlaybackFuncs(AVCU_API_PARAM_BAG *p_bag,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_START_FUNC start_func,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_RESOLVE_LOCATOR_FUNC resolve_locator_func,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_STOP_FUNC stop_func)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagPlaybackFuncs");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagPlaybackFuncs API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS AVCU_API_SetParameterBagFileSize(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_SIZE file_size)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagFileSize");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagFileSize API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS AVCU_API_SetParameterBagFileDuration(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_DURATION file_duration)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagFileDuration");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_API_SetParameterBagFileDuration API not supported on client side"));

    return AVCU_API_STATUS_NOT_SUPPORTED;
}

/********************/
/* LOCAL FUNCTIONS */
/********************/
/* Called by sytemutil thread to allocate the memory required for AVCU IPC client thread. */
static void *AVCU_Client_Malloc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(avcu_client_memory_pool, size);
}

/* Called by sytemutil thread to free the memory allocated for the AVCU IPC client thread using the above API */
static SYSTEM_STATUS AVCU_Client_Free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(avcu_client_memory_pool, ptr);
}

/* Called by systemutil thread  to print the message related to AVCU IPC client thread */
static int AVCU_Client_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("AVCU_Client_PrintMsg");

    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_CLIENT_SYSTEMUTIL_PrintMsg::[%s]", msg));
    return 0;
}

/* Called by systemutil thread to print the error messages related to AVCU IPC client thread */
static int AVCU_Client_PrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("AVCU_Client_PrintError");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CLIENT_SYSTEMUTIL_PrintError::[%s]", msg));
    return 0;
}

/* init DIAG segments */
static SYSTEM_STATUS initDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("initDiagSegments");

    status = DIAG_LOG_Init();

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = DIAG_LOG_RegisterTraceSegment(
                    "AVCU_C", strlen("AVCU_C"),
            NULL /* Irrelevant an RPC table */, &gAvcuSegmentId);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to register AVCU Client trace segment, status=%#x", status));
    }

    EXCEPTION_HANDLER;
    return status;
}

static void  AVCU_Client_ReadMemoryPoolConfig(char *pool_name, uint32_t *pool_flags, uint32_t *pool_size)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    char *configFileSectionName = AVCU_CONFIG_SECTION_CLIENT_MEMORY_POOL;
    uint32_t poolNameLen = AVCU_MEMMAN_CLIENT_MEMORY_POOL_NAME_LENGTH;

    DIAG_DECLARE_FUNCTION("AVCU_Client_ReadMemoryPoolConfig");

    status = SYSTEMCONFIG_OpenFile(AVCU_CONFIG_FILE_NAME, &fileHandle);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        pool_name = AVCU_CLIENT_MEMORY_NAME_DEFAULT;
        *pool_flags = AVCU_CLIENT_MEMORY_POOL_FLAGS_DEFAULT;
        *pool_size = AVCU_CLIENT_MEMORY_POOL_SIZE_DEFAULT;
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to open config file=%s, status=%#xi, using default", AVCU_CONFIG_FILE_NAME, status));
    }

    /* Get memory pool parameters */
    status = SYSTEMCONFIG_GetStringValue(fileHandle, configFileSectionName, AVCU_MEMMAN_CLIENT_MEMORY_POOL_NAME_KEY,
                                                  &poolNameLen, pool_name);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("failed to get AVCU_MEMMAN_CLIENT_MEMORY_POOL_NAME_KEY value, status=%#x; using default value", status));
        pool_name = AVCU_CLIENT_MEMORY_NAME_DEFAULT;
    }

    status = SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName, AVCU_MEMMAN_CLIENT_MEMORY_POOL_FLAGS_KEY, pool_flags);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("failed to get AVCU_MEMMAN_CLIENT_MEMORY_POOL_FLAGS_KEY value, status=%#x; using default value", status));
        *pool_flags = AVCU_CLIENT_MEMORY_POOL_FLAGS_DEFAULT;
    }

    status = SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName, AVCU_MEMMAN_CLIENT_MEMORY_POOL_SIZE_KEY, pool_size);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("failed to get AVCU_MEMMAN_CLIENT_MEMORY_POOL_SIZE_KEY value, status=%#x; using default value", status));
        *pool_size = AVCU_CLIENT_MEMORY_POOL_SIZE_DEFAULT;
    }

    EXCEPTION_HANDLER;
    if(fileHandle != SYSTEMCONFIG_HANDLE_INVALID)
    {
         status = SYSTEMCONFIG_CloseFile(fileHandle);
         STAT_CHECK_REPORT_WRN(status, ("failed to close config file, status=%#x", status));
    }
   return;
}

