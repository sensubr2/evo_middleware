/*
  Copyright (c) NDS Limited 2016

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
#include <systemutil_tbx.h>

#include "diag_log.h"

#include "avcu_cdm_ipc_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_client_ipc.h"
#include "avcu_cdm_common.h"

/* AVCU CDM segment ID for DIAG */
extern uint32_t                 gAvcuCdmIpcSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmIpcSegmentId

/* @brief DIAG output name for AVCU_CDM_IPC */
#define AVCU_CDM_IPC_C_DIAG_NAME "AVCU_CDM_IPC_C"

/* Client IPC handle */
static IPC_TL_Handle ipc_client_hdl =  IPC_TL_NULL_HANDLE;

/* Semaphore to synchronise the calling client and AVCU CDM IPC client thread. For the API's, corresponding server API's will be
 * invoked through IPC from the calling client context (player) and the result will be received in the AVCU CDM IPC client thread.
 * Client thread will be blocked untill the result using this semsphore.
 */
static SYSTEMUTIL_SYNC_Sem_t    g_block_client_sem;

/* Semaphore to synchronise the message stored in global variable between the calling client thread and IPC thread */
static SYSTEMUTIL_SYNC_Sem_t   g_client_data_sem;

/* Store the session message, shared between IPC and server thread */
static AVCU_CDM_IPC_MESSAGE g_session_msg;

/* Client thread */
static SYSTEMUTIL_THR_Thread_t g_client_thread = SYSTEMUTIL_THR_INITIALIZER;

/* Local function declarations */
static void *AVCU_CDM_CLIENT_Recv_Thread(void *data);
static bool AVCU_CDM_CLIENT_HandleMsg(uint8_t *msg, uint16_t msg_size);


/* AVCU CDM client IPC initialisation function called from AVCU_CDM_API_Init */
SYSTEM_STATUS AVCU_CDM_CLIENT_IPC_Init(SYSTEMUTIL_CTX_Context avcu_cdm_client_sysutil_context)
{
    int fd = 0;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAGSEG,
        DONE_INIT_SYSTBX,
        DONE_INIT_TLCLIENT,
        DONE_OPEN_TLCLIENT,
        DONE_RD_THRPARAMS,
        DONE_INIT_SEM1,
        DONE_INIT_SEM2,
        DONE_INIT_THREAD
    };
    uint32_t done_init_bmask = 0;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CLIENT_IPC_Init");

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        initCdmIpcDiagSegments(AVCU_CDM_IPC_C_DIAG_NAME),
        done_init_bmask, DONE_INIT_DIAGSEG,
        ("initCdmIpcDiagSegments failed, status = 0x%x", status) );

    /* Needed for IPC_TL initialisation */
    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_TBX_Init(),
        done_init_bmask, DONE_INIT_SYSTBX,
        ("SYSTEMUTIL_TBX_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        IPC_TL_CLIENT_Init(),
        done_init_bmask, DONE_INIT_TLCLIENT,
        ("IPC_TL_CLIENT_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        IPC_TL_CLIENT_Open((uint8_t const *)AVCU_CDM_IPC_COMPONENT_NAME, &ipc_client_hdl, avcu_cdm_client_sysutil_context, &fd),
        done_init_bmask, DONE_OPEN_TLCLIENT,
        ("IPC_TL_CLIENT_Open failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&g_client_thread, AVCU_CDM_CONFIG_FILE_NAME, "AVCU_CDM_CLIENT_THREAD"),
        done_init_bmask, DONE_RD_THRPARAMS,
        ("SYSTEMUTIL_THR_InitThreadParamFormConfigFile failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        AVCU_COMMON_CreateSem(&g_block_client_sem, 0),
        done_init_bmask, DONE_INIT_SEM1,
        ("AVCU_COMMON_CreateSem(g_block_client_sem) failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        AVCU_COMMON_CreateSem(&g_client_data_sem, 1),
        done_init_bmask, DONE_INIT_SEM2,
        ("AVCU_COMMON_CreateSem(g_client_data_sem) failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_Create(&g_client_thread, "AVCU_CDM_CLIENT_THREAD", AVCU_CDM_CLIENT_Recv_Thread, (void*)avcu_cdm_client_sysutil_context, avcu_cdm_client_sysutil_context),
        done_init_bmask, DONE_INIT_THREAD,
        ("SYSTEMUTIL_THR_Create failed, status = 0x%x", status) );

    if( SYSTEM_STATUS_IS_OK(status) )
    {
        DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("AVCU_CDM_CLIENT_IPC_Init Success!!!"));

        status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        /* Cleanup on initialisation failure */
        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_THREAD,
            IPC_TL_CLIENT_Send(ipc_client_hdl, AVCU_CDM_IPC_EVENTID_DISCONNECT_REQUEST, NULL, 0));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_THREAD,
            SYSTEMUTIL_THR_Join(&g_client_thread, NULL));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SEM2,
            AVCU_COMMON_DestroySem(&g_client_data_sem));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SEM1,
            AVCU_COMMON_DestroySem(&g_block_client_sem));

        /* Thread read config does not need any cleanup */
        /* TERM_IF_INITIALISED(done_init_bmask, DONE_RD_THRPARAMS,
            void()); */

        TERM_IF_INITIALISED(done_init_bmask, DONE_OPEN_TLCLIENT,
            IPC_TL_CLIENT_Close(ipc_client_hdl));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_TLCLIENT,
            IPC_TL_CLIENT_Term());

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SYSTBX,
            SYSTEMUTIL_TBX_Term());

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAGSEG,
            termCdmIpcDiagSegments());

        status = AVCU_CDM_API_STATUS_ERROR;
    }

    return status;
}

/* Called from AVCU_CDM_API_Term as a result of AVCU CDM client shutdown. */
SYSTEM_STATUS AVCU_CDM_CLIENT_IPC_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        TERM_THREAD,
        TERM_SEM2,
        TERM_SEM1,
        TERM_CLOSE_TLCLIENT,
        TERM_TLCLIENT,
        TERM_SYSTBX,
        TERM_DIAGSEG
    };
    uint32_t err_term_bmask = 0;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CLIENT_IPC_Term");

    DIAG_LOG_INFO(gAvcuCdmIpcSegmentId, ("AVCU_CDM_CLIENT_IPC_Term called"));

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        IPC_TL_CLIENT_Send(ipc_client_hdl, AVCU_CDM_IPC_EVENTID_DISCONNECT_REQUEST, NULL, 0),
        err_term_bmask, TERM_THREAD,
        ("IPC_TL_CLIENT_SendToSelf failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_Join(&g_client_thread, NULL),
        err_term_bmask, TERM_THREAD,
        ("SYSTEMUTIL_THR_Join failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        AVCU_COMMON_DestroySem(&g_client_data_sem),
        err_term_bmask, TERM_SEM2,
        ("AVCU_COMMON_DestroySem(g_client_data_sem) failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        AVCU_COMMON_DestroySem(&g_block_client_sem),
        err_term_bmask, TERM_SEM1,
        ("AVCU_COMMON_DestroySem(g_block_client_sem) failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        IPC_TL_CLIENT_Close(ipc_client_hdl),
        err_term_bmask, TERM_CLOSE_TLCLIENT,
        ("IPC_TL_CLIENT_Close failed with status = 0x%x", status) );

    ipc_client_hdl  =  IPC_TL_NULL_HANDLE;

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        IPC_TL_CLIENT_Term(),
        err_term_bmask, TERM_TLCLIENT,
        ("IPC_TL_CLIENT_Term failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        SYSTEMUTIL_TBX_Term(),
        err_term_bmask, TERM_SYSTBX,
        ("SYSTEMUTIL_TBX_Term failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        termCdmIpcDiagSegments(),
        err_term_bmask, TERM_DIAGSEG,
        ("termCdmIpcDiagSegments failed with status = 0x%x", status) );

    if(err_term_bmask)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("AVCU_CDM_CLIENT_IPC_Term completed with status = 0x%x", status));

    return status;
}

/* AVCU CDM Client thread responsible for processing the request from server. */
static void *AVCU_CDM_CLIENT_Recv_Thread(void *data)
{
    uint32_t eventId = 0u;
    uint8_t* message;
    uint16_t msg_size = 0U;
    bool running = true;
    SYSTEMUTIL_CTX_Context context = (SYSTEMUTIL_CTX_Context)data;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    bool release_g_block_client_sem = false;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CLIENT_Recv_Thread");
    DIAG_LOG_FN_ENTRY(gAvcuCdmIpcSegmentId);

    DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("Client thread up and running!"));
    while(running)
    {
        message = NULL;
        /* Wait for the message from server */
        status = IPC_TL_CLIENT_Receive(ipc_client_hdl, IPC_TL_WAIT_FOREVER, &message, &msg_size, &eventId);
        STAT_CHECK_ABORT_REPORT_ERR_CDM(status, ("IPC_TL_CLIENT_Receive failed with status = 0x%x", status));
        DIAG_LOG_INFO(gAvcuCdmIpcSegmentId, ("Client received event id = 0x%x, sz: %d", eventId, msg_size));
        switch(eventId)
        {
            case AVCU_CDM_IPC_EVENTID_THREAD_EXIT:
                AVCU_CDM_DIAG_LOG_INFO(("Client Receive Thread exiting..."));
                running = false;
                release_g_block_client_sem = true;
                break;
            case AVCU_CDM_IPC_EVENTID_SESSION_MSG:
                release_g_block_client_sem = AVCU_CDM_CLIENT_HandleMsg(message, msg_size);
                break;
            default:
                AVCU_CDM_DIAG_LOG_ERROR(("Client received unexpected message type = 0x%x", eventId));
                break;
        }
        if(message != NULL)
        {
            context->freeFn(message);
        }

        if(release_g_block_client_sem == true)
        {
            status = AVCU_COMMON_ReleaseSem(&g_block_client_sem);
            STAT_CHECK_ABORT_REPORT_ERR_CDM(status, ("AVCU_COMMON_ReleaseSem failed with status = 0x%x", status));
        
}
    }
   EXCEPTION_HANDLER;
   DIAG_LOG_FN_EXIT(gAvcuCdmIpcSegmentId, status);
   return NULL;
 }

/* Deserialises the message from server, if needed and takes action based on the message type. */
static bool AVCU_CDM_CLIENT_HandleMsg(uint8_t *msg, uint16_t msg_size)
{
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE*)msg;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS sem_status = AVCU_CDM_API_STATUS_OK;
    AVCU_CDM_GENERATE_KEY_REPLY          *generateKeyReply_msg = NULL;
    AVCU_CDM_MEDIA_KEY_UPDATE_REPLY      *keyUpdateReply_msg = NULL;
    AVCU_CDM_INSTANCE_ERROR_NOTIFICATION *instanceError_msg = NULL;
    AVCU_CDM_DRM_SERCURE_STOP_SERVICE_REPLY      *secureStopServiceReply_msg = NULL;
    AVCU_CDM_REMOVE_MEDIA_KEY_INFO      *removeMediaKey_msg = NULL;
    AVCU_CDM_REGISTER_CDM_SESSION_RESPONSE    *cdmsessionResponse_msg = NULL;
    bool release_g_block_client_sem = false;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CLIENT_HandleMsg");
    DIAG_LOG_FN_ENTRY(gAvcuCdmIpcSegmentId);

    sem_status =  AVCU_COMMON_AcquireSem(&g_client_data_sem, AVCU_COMMON_SEM_TIMEOUT_INVALID);
    if(!SYSTEM_STATUS_IS_OK(sem_status))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_AcquireSem(g_client_data_sem) failed with status = 0x%x", sem_status));
    }

    AVCU_CDM_IpcDbgMsgToCli(session_msg, "Rx FRM_SVR");

    switch(session_msg->type.msgToClient_type)
    {
        case AVCU_CDM_IPC_MSG_TO_CLI_CREATE_CDM_INSTANCE:
        case AVCU_CDM_IPC_MSG_TO_CLI_DESTROY_CDM_INSTANCE:
        case AVCU_CDM_IPC_MSG_TO_CLI_CREATE_DECRYPTER_INSTANCE:
        case AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_CLOSE:
        case AVCU_CDM_IPC_MSG_TO_CLI_SET_AVCU_SESSION:
            /* No call backs to invoke */
            release_g_block_client_sem = true;

            /* Copy into the global variable so that it can be accessed from the client send_msg thread */
            /* Also, we cannot copy messages which are dynamic in size (like AVCU_CDM_IPC_MSG_TO_CLI_GENERATE_KEY) */
            g_session_msg = *session_msg;
            break;

        case AVCU_CDM_IPC_MSG_TO_CLI_GENERATE_KEY:
            generateKeyReply_msg = &session_msg->payload.generateKeyReply;

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&generateKeyReply_msg->licenseReqObj, &generateKeyReply_msg->vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve LicReqObj from IPC"));
            }
            else if(NULL == generateKeyReply_msg->cdmSessionCallback)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x", generateKeyReply_msg->cdmSessionCallback, generateKeyReply_msg->cdmDecrypterHandle));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for generateKey request: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d, LicenseSz: %d",
                    generateKeyReply_msg->cdmSessionCallback,
                    generateKeyReply_msg->cdmDecrypterHandle,
                    generateKeyReply_msg->userData,
                    generateKeyReply_msg->eventType,
                    generateKeyReply_msg->licenseReqObj.szData));

                generateKeyReply_msg->cdmSessionCallback(generateKeyReply_msg->cdmDecrypterHandle,
                                                    generateKeyReply_msg->userData,
                                                    generateKeyReply_msg->eventType,
                                                    generateKeyReply_msg->licenseReqObj.pBuf,
                                                    generateKeyReply_msg->licenseReqObj.szData);
            }

            /* Release the data semaphore as message copied locally */
            sem_status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
            if(!SYSTEM_STATUS_IS_OK(sem_status))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", sem_status));
            }

            break;

        case AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_UPDATE:
            keyUpdateReply_msg = &session_msg->payload.mediakeyUpdateReply;

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&keyUpdateReply_msg->SessionIDBuff, &keyUpdateReply_msg->vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve SessionID from IPC"));
            }
            else if(NULL == keyUpdateReply_msg->cdmSessionCallback)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x", keyUpdateReply_msg->cdmSessionCallback, keyUpdateReply_msg->cdmDecrypterHandle));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Callback function invoked for mediaKeyUpdate request: CdmDecrypterHandle: 0x%x, userData 0x%x, event: %d",
                    keyUpdateReply_msg->cdmDecrypterHandle,
                    keyUpdateReply_msg->userData,
                    keyUpdateReply_msg->eventType));

                keyUpdateReply_msg->cdmSessionCallback(keyUpdateReply_msg->cdmDecrypterHandle,
                                                    keyUpdateReply_msg->userData,
                                                    keyUpdateReply_msg->eventType,
                                                    keyUpdateReply_msg->SessionIDBuff.pBuf,
                                                    keyUpdateReply_msg->SessionIDBuff.szData);
            }

            /* Release the data semaphore as message copied locally */
            sem_status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
            if(!SYSTEM_STATUS_IS_OK(sem_status))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", sem_status));
            }

            break;

        case AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_REMOVE:
            removeMediaKey_msg = &session_msg->payload.mediakeyRemoveInfo;
            if(NULL == removeMediaKey_msg->cdmSessionCallback)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x", removeMediaKey_msg->cdmSessionCallback, removeMediaKey_msg->cdmDecrypterHandle));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Callback function invoked for mediaKeyUpdate request: CdmDecrypterHandle: 0x%x, userData 0x%x",
                    removeMediaKey_msg->cdmDecrypterHandle,
                    removeMediaKey_msg->userData));

                removeMediaKey_msg->cdmSessionCallback(removeMediaKey_msg->cdmDecrypterHandle,
                                                    removeMediaKey_msg->userData,0,NULL,0);
            }

            /* Release the data semaphore as message copied locally */
            sem_status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);

            if(!SYSTEM_STATUS_IS_OK(sem_status))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", sem_status));
            }
            break;

        case AVCU_CDM_IPC_MSG_TO_CLI_SECURE_STOP_SERVICE:
            secureStopServiceReply_msg = &session_msg->payload.secureStopServiceReply;

            if (secureStopServiceReply_msg->sessionIDBuff.szData > 0 )
            {
                if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&secureStopServiceReply_msg->sessionIDBuff, &secureStopServiceReply_msg->vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve sessionIDBuffObj from IPC"));
                }
            }
            else 
            {
                secureStopServiceReply_msg->sessionIDBuff.pBuf = NULL;
                secureStopServiceReply_msg->sessionIDBuff.szData = 0;
            }


            if (NULL == secureStopServiceReply_msg->securestopCallback)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x", secureStopServiceReply_msg->securestopCallback, secureStopServiceReply_msg->cdmDecrypterHandle));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for securestop service request: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d, LicenseSz: %d",
                    secureStopServiceReply_msg->securestopCallback,
                    secureStopServiceReply_msg->cdmDecrypterHandle,
                    secureStopServiceReply_msg->userData,
                    secureStopServiceReply_msg->secureStopservicetype,
                    secureStopServiceReply_msg->sessionIDBuff.szData));

                secureStopServiceReply_msg->securestopCallback(
                                                    secureStopServiceReply_msg->miscValue,
                                                    secureStopServiceReply_msg->userData,
                                                    secureStopServiceReply_msg->secureStopservicetype,
                                                    secureStopServiceReply_msg->sessionIDBuff.pBuf,
                                                    secureStopServiceReply_msg->sessionIDBuff.szData);
            }

            /* Release the data semaphore as message copied locally */
            sem_status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
            if(!SYSTEM_STATUS_IS_OK(sem_status))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", sem_status));
            }
            break;

        case AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR:
            instanceError_msg = &session_msg->payload.cdmInstanceErrorNotyfication;

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&instanceError_msg->serialisedSystemObject, &instanceError_msg->vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve serialisedSystemObject from IPC"));
            }
            if(NULL == instanceError_msg->cdmInstanceCallback)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmInstanceHandle: 0x%x", instanceError_msg->cdmInstanceCallback, instanceError_msg->cdmInstanceHandle));
            }
            else
            {
                SYSTEMOBJECT_HANDLE l_systemObjectHandle;
                uint32_t size;

                size = instanceError_msg->serialisedSystemObject.szData;

                if (instanceError_msg->isSystemObjectValid)
                {
                    if (SYSTEMOBJECT_STATUS_OK != (status = SYSTEMOBJECT_Deserialise(instanceError_msg->serialisedSystemObject.pBuf, &l_systemObjectHandle, &size)))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMOBJECT_Deserialise() failed, CdmInstanceHandle: 0x%x, pBuf: %p, size_in: %u, size_out: %u",
                                                 instanceError_msg->cdmInstanceHandle,
                                                 instanceError_msg->serialisedSystemObject.pBuf,
                                                 instanceError_msg->serialisedSystemObject.szData,
                                                 size));

                        l_systemObjectHandle = SYSTEMOBJECT_HANDLE_INVALID;
                    }
                }
                else
                {
                    l_systemObjectHandle = SYSTEMOBJECT_HANDLE_INVALID;
                }

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    AVCU_CDM_DIAG_LOG_INFO(("Callback function invoked for cdmInstanceError notyfication: CdmInstanceHandle: 0x%x, exception 0x%x, event: %d, systemObjectHandle = %#x",
                        instanceError_msg->cdmInstanceHandle,
                        instanceError_msg->exception,
                        l_systemObjectHandle));

                    /* Client will take care of releasing created system object.
                     */
                    instanceError_msg->cdmInstanceCallback(instanceError_msg->cdmInstanceHandle,
                                                           instanceError_msg->exception,
                                                           l_systemObjectHandle);
                }
            }

            /* Release the data semaphore as message copied locally */
            sem_status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
            if(!SYSTEM_STATUS_IS_OK(sem_status))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", sem_status));
            }

            break;

        case AVCU_CDM_IPC_MSG_TO_CLI_CDM_SESSION_CALLBACK:
            cdmsessionResponse_msg = &session_msg->payload.CDMSessionResponse;

            if (session_msg->status == AVCU_CDM_API_STATUS_OK)
            {
                if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&cdmsessionResponse_msg->event_dataObj, &cdmsessionResponse_msg->vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve cdm session event data from IPC"));
                }
            }
            else
            {
                cdmsessionResponse_msg->event_dataObj.pBuf = NULL;
                cdmsessionResponse_msg->event_dataObj.szData = 0;
            }

            if(NULL == cdmsessionResponse_msg->cdmSessionCallback)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for cdmDecrypterHandle: 0x%x", cdmsessionResponse_msg->cdmSessionCallback, cdmsessionResponse_msg->cdmDecrypterHandle));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for cdm response event: cdmDecrypterHandle: 0x%x, userData 0x%x event: %d, event_Sz: %d",
                    cdmsessionResponse_msg->cdmSessionCallback,
                    cdmsessionResponse_msg->cdmDecrypterHandle,
                    cdmsessionResponse_msg->userData,
                    cdmsessionResponse_msg->eventType,
                    cdmsessionResponse_msg->event_dataObj.szData));

                cdmsessionResponse_msg->cdmSessionCallback(cdmsessionResponse_msg->cdmDecrypterHandle,
                                                    cdmsessionResponse_msg->userData,
                                                    cdmsessionResponse_msg->eventType,
                                                    cdmsessionResponse_msg->event_dataObj.pBuf,
                                                    cdmsessionResponse_msg->event_dataObj.szData);
            }

            /* Release the data semaphore as message copied locally */
            sem_status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
            if(!SYSTEM_STATUS_IS_OK(sem_status))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", sem_status));
            }

            break;

        default:
            AVCU_CDM_DIAG_LOG_ERROR(("Unexpected session message from server, message type = 0x%x", session_msg->type));
            break;
    }

    DIAG_LOG_FN_EXIT(gAvcuCdmIpcSegmentId, status);
    AVCU_CDM_DIAG_LOG_INFO(("Client IPC completed handling message type = 0x%x, status = 0x%x", session_msg->type, status));

    return release_g_block_client_sem;
}


/* Sends message to server. Since all the messages are synchronous
 * waits for the message to complete. */
SYSTEM_STATUS AVCU_CDM_CLIENT_SendMsgToServer(AVCU_CDM_IPC_MESSAGE *msg, uint32_t msg_sz, AVCU_CDM_API_SESSION_CB_FUNC cbListener)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CLIENT_SendMsgToServer");
    DIAG_LOG_FN_ENTRY(gAvcuCdmIpcSegmentId);

    AVCU_CDM_IpcDbgMsgToSvr(msg, "Sending TO_SVR");

    status = IPC_TL_CLIENT_Send(ipc_client_hdl, AVCU_CDM_IPC_EVENTID_SESSION_MSG,  (uint8_t*)msg, msg_sz);
    STAT_CHECK_ABORT_REPORT_ERR_CDM(status, ("IPC_TL_CLIENT_Send failed with status = 0x%x", status));

    /* Wait for the reply from server */
    status = AVCU_COMMON_AcquireSem(&g_block_client_sem, AVCU_COMMON_SEM_TIMEOUT_INVALID);
    STAT_CHECK_ABORT_REPORT_ERR_CDM(status, ("AVCU_COMMON_AcquireSem failed with status = 0x%x", status));

    /* received reply from server */
    *msg = g_session_msg;

    AVCU_CDM_IpcDbgMsgToCli(msg, "Resp FRM_SVR");

    /* Release the data semaphore as message copied locally */
    status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", status));
    }

    status = msg->status;

    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuCdmIpcSegmentId, status);
    return status;
}


/* Sends message to server, does not wait for response from server to come back */
SYSTEM_STATUS AVCU_CDM_CLIENT_SendMsgToServerAsynch(AVCU_CDM_IPC_MESSAGE *msg, uint32_t msg_sz)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS status_ipc = IPC_TL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CLIENT_SendMsgToServerAsynch");
    DIAG_LOG_FN_ENTRY(gAvcuCdmIpcSegmentId);

    AVCU_CDM_IpcDbgMsgToSvr(msg, "Sending TO_SVR");

    status_ipc = IPC_TL_CLIENT_Send(ipc_client_hdl, AVCU_CDM_IPC_EVENTID_SESSION_MSG,  (uint8_t*)msg, msg_sz);

    if(!SYSTEM_STATUS_IS_OK(status_ipc))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("IPC_TL_CLIENT_Send failed with status_ipc = %#x (%#x)", status_ipc, AVCU_CDM_API_STATUS_OS_FAILURE));
        status = AVCU_CDM_API_STATUS_OS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(gAvcuCdmIpcSegmentId, status);
    return status;
}


