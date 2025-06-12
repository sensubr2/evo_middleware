/*
Copyright (c) NDS Limited 2016

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "diag_log.h"

/* AVCU */
#include "avcu_cdm_common.h"
#include "avcu_cdm_ipc_common.h"

/* AVCU CDM segment ID for DIAG */
uint32_t                        gAvcuCdmIpcSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmIpcSegmentId

/* for debugging ipc messages between client and server */
static char *g_avcu_cdm_svr_msg_type_to_text[] =
{
    "CREATE_CDM_INSTANCE",
    "DESTROY_CDM_INSTANCE",
    "CREATE_DECRYPTER_INSTANCE",
    "GENERATE_KEY",
    "MEDIA_KEY_UPDATE",
    "MEDIA_KEY_CLOSE",
    "MEDIA_KEY_REMOVE",
    "SET_AVCU_SESSION",
    "SECURE_STOP_SERVICE",
    "REGISTER_CDM_CALLBACK",
    "PROVISION_RESPONSE_UPDATE"
};

static char *g_avcu_cdm_cli_msg_type_to_text[] =
{
    "CREATE_CDM_INSTANCE",
    "DESTROY_CDM_INSTANCE",
    "CREATE_DECRYPTER_INSTANCE",
    "GENERATE_KEY",
    "MEDIA_KEY_UPDATE",
    "MEDIA_KEY_CLOSE",
    "MEDIA_KEY_REMOVE",
    "CDM_INSTANCE_ERROR",
    "SET_AVCU_SESSION",
    "SECURE_STOP_SERVICE",
    "CDM_SESSION_CALLBACK"
};

/* init DIAG segments for AVCU CDM IPC*/
SYSTEM_STATUS initCdmIpcDiagSegments(char *diagSegName)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAG,
        DONE_INIT_TRACESEG
    };
    uint32_t done_init_bmask = 0;

    DIAG_DECLARE_FUNCTION("initCdmIpcDiagSegments");

    /* Set gAvcuCdmIpcSegmentId to 0, so that "???" is printed on logs if DIAG_Init fails */
    gAvcuCdmIpcSegmentId = 0;

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        DIAG_LOG_Init(),
        done_init_bmask, DONE_INIT_DIAG,
        ("DIAG_LOG_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        DIAG_LOG_RegisterTraceSegment(
            diagSegName, strlen(diagSegName),
            NULL /* Irrelevant an RPC table */, &gAvcuCdmIpcSegmentId),
        done_init_bmask, DONE_INIT_TRACESEG,
        ("failed to register AVCU CDM Ipc trace segment, status = 0x%x", status) );

    if( !SYSTEM_STATUS_IS_OK(status) )
    {
        /* Cleanup on initialisation failure */
        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_TRACESEG,
            DIAG_LOG_UnregisterTraceSegment(gAvcuCdmIpcSegmentId) );

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAG,
            DIAG_LOG_Term() );

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}

/* term DIAG segments for AVCU CDM IPC */
SYSTEM_STATUS termCdmIpcDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        ERR_TERM_TRACESEG,
        ERR_TERM_DIAG
    };
    uint32_t err_term_bmask = 0;

    DIAG_DECLARE_FUNCTION("termCdmIpcDiagSegments");

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        DIAG_LOG_UnregisterTraceSegment(gAvcuCdmIpcSegmentId),
        err_term_bmask, ERR_TERM_TRACESEG,
        ("DIAG_LOG_UnregisterTraceSegment failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        DIAG_LOG_Term(),
        err_term_bmask, ERR_TERM_DIAG,
        ("DIAG_LOG_Term failed with status = 0x%x", status) );

    if(err_term_bmask)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}

void AVCU_CDM_IpcDbgMsgToCli(AVCU_CDM_IPC_MESSAGE *session_msg, char *dbgmsg)
{
    AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type = AVCU_CDM_IPC_MSG_TO_CLI_UNDEF;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_IpcDbgMsgToCli");

    msg_type = session_msg->type.msgToClient_type;
    if( ( msg_type > AVCU_CDM_IPC_MSG_TO_CLI_UNDEF ) && (msg_type < AVCU_CDM_IPC_MSG_TO_CLI_LAST) )
    {
        AVCU_CDM_DIAG_LOG_INFO(("CDMIPC %s %s [%d], CdmDecrypterHandle: 0x%x",
            dbgmsg, g_avcu_cdm_cli_msg_type_to_text[msg_type - AVCU_CDM_IPC_MSG_TO_CLI_CREATE_CDM_INSTANCE], msg_type, session_msg->payload.cdmDecrypterHandle));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CDMIPC %s [%d], CdmDecrypterHandle: 0x%x",
            dbgmsg, msg_type, session_msg->payload.cdmDecrypterHandle));
    }
}

void AVCU_CDM_IpcDbgMsgToSvr(AVCU_CDM_IPC_MESSAGE *session_msg, char *dbgmsg)
{
    AVCU_CDM_IPC_MESSAGE_TO_SVR_TYPE msg_type = AVCU_CDM_IPC_MSG_TO_SVR_UNDEF;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_IpcDbgMsgToSvr");

    msg_type = session_msg->type.msgToServer_type;

    if( ( msg_type > AVCU_CDM_IPC_MSG_TO_SVR_UNDEF ) && (msg_type < AVCU_CDM_IPC_MSG_TO_SVR_LAST) )
    {
        AVCU_CDM_DIAG_LOG_INFO(("CDMIPC %s %s[%d], CdmDecrypterHandle: 0x%x",
            dbgmsg, g_avcu_cdm_svr_msg_type_to_text[msg_type - AVCU_CDM_IPC_MSG_TO_SVR_CREATE_CDM_INSTANCE], msg_type, session_msg->payload.cdmDecrypterHandle));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR( ("CDMIPC %s [%d], CdmDecrypterHandle: 0x%x",
            dbgmsg, msg_type, session_msg->payload.cdmDecrypterHandle));
    }
}

/* Stores length of var data, initializes idx */
void AVCU_CDM_IpcInitVarData(AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf, uint32_t ipcMsgLen)
{
    pIpcVarBuf->idxVarDataBuf = 0U;
    pIpcVarBuf->szVarDataBuf  = ipcMsgLen - sizeof(AVCU_CDM_IPC_MESSAGE);
}


/* Initializes AVCU_CDM_VAR_SZ_DATA_ELEMENT and copies data to AVCU_CDM_VAR_LEN_BUF at the right place.
 * If psrcData is NULL, then it won't copy the data.
 *
 * Also returns the address at which caller can copy the data.
 *
 * Note:
 * 1. Caller needs to call AVCU_CDM_IpcMarkClosedVarData() once all var data pointers have been initialized.
 * 2. Peer needs to extract data in the same order in which it was added
 */
SYSTEM_STATUS AVCU_CDM_IpcStoreVarData(const void *pSrcData, const uint32_t szSrcDataSz, AVCU_CDM_VAR_SZ_DATA_ELEMENT *pIpcVarDataElement, AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf)
{
    SYSTEM_STATUS   status  = AVCU_CDM_API_STATUS_OK;
    void            *pBuf   = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_IpcStoreVarData");

    if( (pIpcVarBuf->idxVarDataBuf + AVCU_CDM_WORD_ALIGNED_SZ(szSrcDataSz)) > pIpcVarBuf->szVarDataBuf )
    {
        AVCU_CDM_DIAG_LOG_ERROR( ("Not enough memory to store var data: need: %d, max: %d, cur_idx: %d, sz_var_data: %d",
            (pIpcVarBuf->idxVarDataBuf + AVCU_CDM_WORD_ALIGNED_SZ(szSrcDataSz)), pIpcVarBuf->szVarDataBuf, pIpcVarBuf->idxVarDataBuf, szSrcDataSz) );

        pIpcVarDataElement->pBuf = NULL;
        pIpcVarDataElement->szData = 0U;
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        /* enough space in destination to copy the data */

        pBuf = (void * ) &pIpcVarBuf->varSzDataBuff[pIpcVarBuf->idxVarDataBuf];
        pIpcVarDataElement->pBuf = pBuf;
        pIpcVarDataElement->szData = szSrcDataSz;
        pIpcVarBuf->idxVarDataBuf += AVCU_CDM_WORD_ALIGNED_SZ(szSrcDataSz);

        if(pSrcData && szSrcDataSz)
        {
            memcpy(pBuf, pSrcData, szSrcDataSz);
        }
    }

    return status;
}

/* Resets pointers in var data so that peer can take the data out in the order that was added in */
SYSTEM_STATUS AVCU_CDM_IpcMarkClosedVarData(AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf)
{
    SYSTEM_STATUS   status  = AVCU_CDM_API_STATUS_OK;

    pIpcVarBuf->idxVarDataBuf = 0;

    return status;
}


/* Prepares pointers to point at right place in variable memory.
 *
 * Also returns the address to the buffer from where caller can access the data.
 *
 * Note: Peer needs to extract data in the same order in which it was added
 */
SYSTEM_STATUS  AVCU_CDM_IpcExtractVarData(AVCU_CDM_VAR_SZ_DATA_ELEMENT *pIpcVarDataElement, AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf)
{
    SYSTEM_STATUS   status  = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_IpcExtractVarData");

    if( (pIpcVarBuf->idxVarDataBuf + AVCU_CDM_WORD_ALIGNED_SZ(pIpcVarDataElement->szData)) > pIpcVarBuf->szVarDataBuf )
    {
        AVCU_CDM_DIAG_LOG_ERROR( ("Unable to retrieve var data: requested_max_ofs: %d, max_ofs_avail: %d, cur_idx: %d, sz_requested: %d",
            (pIpcVarBuf->idxVarDataBuf + AVCU_CDM_WORD_ALIGNED_SZ(pIpcVarDataElement->szData)), pIpcVarBuf->szVarDataBuf, pIpcVarBuf->idxVarDataBuf, pIpcVarDataElement->szData) );

        pIpcVarDataElement->pBuf = NULL;
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        pIpcVarDataElement->pBuf = (void * ) &pIpcVarBuf->varSzDataBuff[pIpcVarBuf->idxVarDataBuf];
        pIpcVarBuf->idxVarDataBuf += AVCU_CDM_WORD_ALIGNED_SZ(pIpcVarDataElement->szData);
    }

    return status;
}

