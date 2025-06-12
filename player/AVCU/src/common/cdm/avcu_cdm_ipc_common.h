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

#ifndef _AVCU_CDM_IPC_COMMON_H_
#define _AVCU_CDM_IPC_COMMON_H_

#include "system_common.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "nds/xstd.h"
#include <ipc_common.h>

#include "avcu_cdm_api.h"

#define AVCU_CDM_IPC_MAX_CLIENTS 1 /* There is only one client in APP process */

#define AVCU_CDM_IPC_COMPONENT_NAME "AVCU_CDM"

#define AVCU_CDM_CONFIG_FILE_NAME "avcu_cdm.cfg"

#define AVCU_CDM_IPC_EVENTID_THREAD_EXIT 0x1
#define AVCU_CDM_IPC_EVENTID_DISCONNECT_REQUEST 0x2
#define AVCU_CDM_IPC_EVENTID_SESSION_MSG 0x3

#define MESSAGE_BUFFER_LENGTH 16384U /* limit to a large number */

/* Defines the types of message passed between AVCU CDM client and server */
typedef enum AVCU_CDM_IPC_MESSAGE_TO_SVR_TYPE_Tag
{
    AVCU_CDM_IPC_MSG_TO_SVR_UNDEF                       = 0U,
    AVCU_CDM_IPC_MSG_TO_SVR_CREATE_CDM_INSTANCE         = 1U,
    AVCU_CDM_IPC_MSG_TO_SVR_DESTROY_CDM_INSTANCE        = 2U,
    AVCU_CDM_IPC_MSG_TO_SVR_CREATE_DECRYPTER_INSTANCE   = 3U,
    AVCU_CDM_IPC_MSG_TO_SVR_GENERATE_KEY                = 4U,
    AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_UPDATE            = 5U,
    AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_CLOSE             = 6U,
    AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_REMOVE            = 7U,
    AVCU_CDM_IPC_MSG_TO_SVR_SET_AVCU_SESSION            = 8U,
    AVCU_CDM_IPC_MSG_TO_SVR_SECURE_STOP_SERVICE         = 9U,
    AVCU_CDM_IPC_MSG_TO_SVR_REGISTER_CDM_SESSION_CALLBACK = 10U,
    AVCU_CDM_IPC_MSG_TO_SVR_PROVISION_RESPONSE_UPDATE   = 11U,
    AVCU_CDM_IPC_MSG_TO_SVR_LAST
}AVCU_CDM_IPC_MESSAGE_TO_SVR_TYPE;

/* Defines the types of message passed between AVCU CDM client and server */
typedef enum AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE_Tag
{
    AVCU_CDM_IPC_MSG_TO_CLI_UNDEF                       = 20U,
    AVCU_CDM_IPC_MSG_TO_CLI_CREATE_CDM_INSTANCE         = 21U,
    AVCU_CDM_IPC_MSG_TO_CLI_DESTROY_CDM_INSTANCE        = 22U,
    AVCU_CDM_IPC_MSG_TO_CLI_CREATE_DECRYPTER_INSTANCE   = 23U,
    AVCU_CDM_IPC_MSG_TO_CLI_GENERATE_KEY                = 24U,
    AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_UPDATE            = 25U,
    AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_CLOSE             = 26U,
    AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_REMOVE            = 27U,
    AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR          = 28U,
    AVCU_CDM_IPC_MSG_TO_CLI_SET_AVCU_SESSION            = 29U,
    AVCU_CDM_IPC_MSG_TO_CLI_SECURE_STOP_SERVICE         = 30U,
    AVCU_CDM_IPC_MSG_TO_CLI_CDM_SESSION_CALLBACK        = 31U,
    AVCU_CDM_IPC_MSG_TO_CLI_LAST
}AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE;

/* Make size word aligned. so 13/14/15/16 - all will return 16.
 * This will help in ensuring that initdata etc starts on word boundary in varSzDataBuff[].
 */
#define AVCU_CDM_CPU_WORD_SZ            4
#define AVCU_CDM_ALIGN_BMASK            (AVCU_CDM_CPU_WORD_SZ - 1)
#define AVCU_CDM_WORD_ALIGNED_SZ(sz)    ( ((sz) + AVCU_CDM_ALIGN_BMASK) & (~AVCU_CDM_ALIGN_BMASK) )

typedef struct VAR_LEN_DATA_TYPE_Tag
{
    /* actual size excluding padding/word alignment */
    uint32_t    szData;

    /* Points to the initdata/appdata/mediakey inside varSzDataBuff[].
     * It is sent as NULL during IPC transfer, and is filled in by the receiver
     * to point at the appropriate location in varSzDataBuff[].
     */
    void        *pBuf;
} AVCU_CDM_VAR_SZ_DATA_ELEMENT;

typedef struct VAR_LEN_BUFFER_TYPE_Tag
{
    uint32_t    idxVarDataBuf;      /* idx into varSzDataBuff[] for next var sz item */
    uint32_t    szVarDataBuf;       /* size of variable data buffer                  */
    uint8_t     varSzDataBuff[0];   /* buffer holding all variable length data       */
} AVCU_CDM_VAR_LEN_BUF;

typedef struct AVCU_CDM_CREATE_INSTANCE_s
{
    uint32_t                        avcuSessionHandle;
    AVCU_CDM_API_InstanceCallback   cdmInstanceCallback;
}AVCU_CDM_CREATE_INSTANCE;

typedef struct AVCU_CDM_SET_AVCU_SESSION_s
{
    AVCU_CDM_API_INSTANCE_HANDLE    cdmInstance;
    uint32_t                        avcuSessionHandle;
}AVCU_CDM_SET_AVCU_SESSION;


typedef struct AVCU_CDM_CREATE_DECRYPTER_INFO_s
{
    AVCU_CDM_API_INSTANCE_HANDLE    cdmInstance;

    AVCU_CDM_VAR_SZ_DATA_ELEMENT    mediaKeySytemBuff;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    initDataBuff;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    appDataBuff;

    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_CREATE_DECRYPTER_INFO;

typedef struct AVCU_CDM_REMOVE_MEDIA_KEY_INFO_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    void*                           userData;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
}AVCU_CDM_REMOVE_MEDIA_KEY_INFO;


typedef struct AVCU_CDM_GENERATE_KEY_DATA_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    const void*                      userData;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    uint8_t                        uint8LDL;
}AVCU_CDM_GENERATE_KEY_INFO;

typedef struct AVCU_CDM_GENERATE_KEY_REPLY_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    AVCU_CDM_API_EventType          eventType;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    licenseReqObj;
    const void*                     userData;

    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_GENERATE_KEY_REPLY;

typedef struct AVCU_CDM_SERVICE_CERT_DATA_s
{
    AVCU_CDM_VAR_SZ_DATA_ELEMENT serviceCertificateBuff;
    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle;
    AVCU_CDM_API_SessionCallback cdmSessionCallback;
    const void *userData;
    uint32_t httpCode;
}AVCU_CDM_SERVICE_CERT_INFO;

typedef struct AVCU_CDM_PROVISION_RESPONSE_UPDATE_INFO_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    const void*                     userData;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    provisionDataBuff;
    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_PROVISION_RESPONSE_UPDATE_INFO;


typedef struct AVCU_CDM_MEDIA_KEY_UPDATE_INFO_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    const void*                           userData;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    licenseDataBuff;

    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_MEDIA_KEY_UPDATE_INFO;

typedef struct AVCU_CDM_MEDIA_KEY_UPDATE_REPLY_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    AVCU_CDM_API_EventType          eventType;
    const void*                     userData;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    SessionIDBuff;

    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_MEDIA_KEY_UPDATE_REPLY;

typedef struct AVCU_CDM_INSTANCE_ERROR_NOTIFICATION_s
{
    AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle;
    AVCU_CDM_API_InstanceCallback   cdmInstanceCallback;
    SYSTEM_EXCEPTION_Type           exception;
    bool                            isSystemObjectValid;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    serialisedSystemObject;

    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_INSTANCE_ERROR_NOTIFICATION;

typedef struct AVCU_CDM_DRM_SERCURE_STOP_SERVICE_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    void*                           userData;
    uint32_t                        securestopstatus;
    AVCU_CDM_API_SECURE_STOP_ServiceType secureStopservicetype;
    AVCU_CDM_API_SecureStopCallback securestopCallback;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    sessionIDBuff;
    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_DRM_SERCURE_STOP_SERVICE;

typedef struct AVCU_CDM_DRM_SERCURE_STOP_SERVICE_REPLY_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    AVCU_CDM_API_SecureStopCallback securestopCallback;
    AVCU_CDM_API_SECURE_STOP_ServiceType secureStopservicetype;
    uint32_t                        miscValue;
    void*                           userData;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    sessionIDBuff;
    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_DRM_SERCURE_STOP_SERVICE_REPLY;

typedef struct AVCU_CDM_DOWNLOAD_KEY_DATA_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    const void*                     userData;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    const uint8_t*                  keyUri;
}AVCU_CDM_DOWNLOAD_KEY_INFO;

typedef struct AVCU_CDM_REGISTER_CDM_SESSION_INFO_s
{
    AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle;
    const void*                      userData;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
}AVCU_CDM_REGISTER_CDM_SESSION_INFO;

typedef struct AVCU_CDM_REGISTER_CDM_SESSION_RESPONSE_s
{
    AVCU_CDM_API_DECRYPTER_HANDLE   cdmDecrypterHandle;
    AVCU_CDM_API_SessionCallback    cdmSessionCallback;
    AVCU_CDM_API_EventType          eventType;
    void*                           userData;
    AVCU_CDM_VAR_SZ_DATA_ELEMENT    event_dataObj;
    AVCU_CDM_VAR_LEN_BUF            vszMem;
}AVCU_CDM_REGISTER_CDM_SESSION_RESPONSE;

/* Structure used for AVCU CDM client server message communication */
typedef struct AVCU_CDM_IPC_MESSAGE_Tag
{
    IPC_ConnectionHandle clientId;
    /* Represents the type of message */
    union
    {
        AVCU_CDM_IPC_MESSAGE_TO_SVR_TYPE msgToServer_type;
        AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msgToClient_type;
    }type;
    SYSTEM_STATUS status; /* Valid only for *REPLY* type of messages */

    /* Note: For payload union, keep first element as cdmDecrypterHandle or cdmInstance as thats
     * the assumption while printing debug messages.
     */
    union
    {
        AVCU_CDM_API_INSTANCE_HANDLE                cdmInstance;                       /* request/response */
        AVCU_CDM_API_DECRYPTER_HANDLE               cdmDecrypterHandle;                /* request/response */
        AVCU_CDM_CREATE_INSTANCE                    createInstance;                    /* request          */
        AVCU_CDM_SET_AVCU_SESSION                   setAvcuSession;                    /* request          */                  
        AVCU_CDM_CREATE_DECRYPTER_INFO              createDecrypterInfo;               /* request          */
        AVCU_CDM_GENERATE_KEY_INFO                  generateKeyInfo;                   /* request          */
        AVCU_CDM_GENERATE_KEY_REPLY                 generateKeyReply;                  /* response         */
        AVCU_CDM_PROVISION_RESPONSE_UPDATE_INFO     provisionResponseUpdateInfo;       /* request          */
        AVCU_CDM_MEDIA_KEY_UPDATE_INFO              mediaKeyUpdateInfo;                /* request          */
        AVCU_CDM_MEDIA_KEY_UPDATE_REPLY             mediakeyUpdateReply;               /* response         */
        AVCU_CDM_REMOVE_MEDIA_KEY_INFO              mediakeyRemoveInfo;                /* request/response */
        AVCU_CDM_INSTANCE_ERROR_NOTIFICATION        cdmInstanceErrorNotyfication; /* notification     */
        AVCU_CDM_DRM_SERCURE_STOP_SERVICE           secureStopService;              /* request          */
        AVCU_CDM_DRM_SERCURE_STOP_SERVICE_REPLY     secureStopServiceReply;    /* response         */
        AVCU_CDM_SERVICE_CERT_INFO                  serviceCertificateInfo;             /*request*/
        AVCU_CDM_DOWNLOAD_KEY_INFO                  downloadKeyInfo;                    /*request*/
        AVCU_CDM_REGISTER_CDM_SESSION_INFO          registerCDMSessionInfo;             /* request */
        AVCU_CDM_REGISTER_CDM_SESSION_RESPONSE      CDMSessionResponse;                 /* response */
    }payload;
}AVCU_CDM_IPC_MESSAGE;

SYSTEM_STATUS initCdmIpcDiagSegments(char *diagSegName);
SYSTEM_STATUS termCdmIpcDiagSegments(void);

/* For IPC Diag messages */
void AVCU_CDM_IpcDbgMsgToCli(AVCU_CDM_IPC_MESSAGE *session_msg, char *dbgmsg);
void AVCU_CDM_IpcDbgMsgToSvr(AVCU_CDM_IPC_MESSAGE *session_msg, char *dbgmsg);

/* For sending/receiving variable length data over IPC */
void AVCU_CDM_IpcInitVarData(AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf, uint32_t ipcMsgLen);
SYSTEM_STATUS AVCU_CDM_IpcStoreVarData(const void *pSrcData, const uint32_t szSrcDataSz, AVCU_CDM_VAR_SZ_DATA_ELEMENT *pIpcVarDataElement, AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf);
SYSTEM_STATUS AVCU_CDM_IpcMarkClosedVarData(AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf);
SYSTEM_STATUS AVCU_CDM_IpcExtractVarData(AVCU_CDM_VAR_SZ_DATA_ELEMENT *pIpcVarDataElement, AVCU_CDM_VAR_LEN_BUF *pIpcVarBuf);

#endif /* _AVCU_CDM_IPC_COMMON_H_ */
