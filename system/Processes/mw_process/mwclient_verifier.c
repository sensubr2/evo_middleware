/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            :  Cisco Verifier Process
*  Task/Module Name    :
*  File Name                  :   main.c
*  Author                       :
*  Originated                  :
*
*  Description                 :
*
*                                   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Sivakumar Arumugam     $$Date:   Jan 07 2014 12:03:00  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "mwverifier_common.h"
#include "process.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */
#include "mwserver_verifier.h"
#include "mwclient_verifier.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "memman_api.h"


MW_INTERNAL_CLIENT_INFO    gMWInternalClientInfo[MW_MAX_IPC_CLIENT_CONNECTIONS];
int                                          gMWInternClientCount = 0;

SYSTEMUTIL_CTX_Context g_MWclient_context;

#ifdef FEATURE_VGC_SESSION_SUPPORT
extern OS_EVENT *vgv_sync_sem;
extern STATUS MWClient_GetDeviceModelIdentifier(uint32_t *model_id );

static SYSTEM_STATUS MWIPCClient_GetDeviceModelIdentifier(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message 
                                                             *msg);

#endif/*FEATURE_VGC_SESSION_SUPPORT*/
/****************************************Defines*********************************/
#define MW_CLIENT_THREAD      "MW_CLIENT_THREAD"

/****************************************FUNCTIONS*****************************/
#ifdef MW_PROCESS_DEBUG
#define MWC_DBG(params)         printf("[MWC ] Line:%d",__LINE__); printf params; printf("\n")
#define MWC_ERROR_DBG(params)   printf("[MWC ERROR] Line:%d",__LINE__); printf params; printf("\n")
#else
#define MWC_DBG(params)
#define MWC_ERROR_DBG(params)
#endif/*MW_PROCESS_DEBUG*/

MW_INTERNAL_CLIENT_INFO* MWGetClientInfoFromCompId(uint32_t comp_id);
IPC_ConnectionHandle MWGetClientHandleFromCompId(uint32_t comp_id);

SYSTEM_STATUS MWProc_CreateClient( uint8_t   *process_name,uint8_t  *server_process_name,uint8_t *interface_name ,uint32_t server_index,IPC_CLIENT_Listener callback,MW_COMM_IPC_COMPONENT_ID  comp_id, IPCUTIL_CLIENT_HANDLE *handle);

extern IPCUTIL_CLIENT_HANDLE N3T008_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T009_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T002_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE RECCTL_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T044_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE CA_META_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE SSFAPI_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T309_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE N3T060_client_mw_handle;
extern IPCUTIL_CLIENT_HANDLE OFS_client_mw_handle;
#ifdef FEATURE_MASTER_SLAVE
extern IPCUTIL_CLIENT_HANDLE N3T582_client_mw_handle;
#endif

#ifdef FEATURE_VGC_SESSION_SUPPORT
static IPCUTIL_CLIENT_HANDLE f_vr_control_serv_client_handle = IPCUTIL_INVALID_CLIENT_HANDLE;
#endif /*FEATURE_VGC_SESSION_SUPPORT*/

/* For fixing Warning Type - [-Wmissing-prototypes] */
//#ifndef ENABLE_LP64_SUPPORT
extern SYSTEM_STATUS Client_Listener_Callback(uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);
//#endif

SYSTEM_STATUS MWClient_VerifierEventListener();


SYSTEM_STATUS MWClient_StartClientThread(MW_INTERNAL_CLIENT_INFO    *client_info);

void* MWClientThread(void* arg);
void APIMW_VerifierClientCreate (void);

/*******************************************************************************
 *  Function Name : APIMW_VerifierClientCreate
 *  Description   :  This api is used to create a verifier client for MW process(all verifier related interfaces )
 *
 *
 *  Parameters    : Params passed arc and argc
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
void APIMW_VerifierClientCreate (void)
{
    SYSTEM_STATUS                   status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE       cfg_file;
    uint32_t                                 bufferlen;
    uint8_t                                  process_name[MW_MAX_IPC_NAME_LENGTH]={0};           /*!<@brief IPC Client Process Name. */
    uint8_t                                  server_process_name[MW_MAX_IPC_NAME_LENGTH]={0};
    uint8_t                                  interface_name[MW_MAX_IPC_NAME_LENGTH];
    uint32_t                                 server_index = 0;

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char *)process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T008_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              VERIFIER_PROCESS_CONFIG_SECTION_ID,
                                              "VERIFIER_SERVER_COMP_NAME_INDEX",
                                              &server_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read VERIFIER_SERVER_COMP_NAME_INDEX process name \n"));
            break;
        }

/*Seems verifier is going to handle the response in a thread after the interface gets called, so clienthread is dropped here for now*/
        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_CASM_T008_COMPONENT,&N3T008_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }


        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T002_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_CASM_T002_COMPONENT,&N3T002_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }


        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T009_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_CASM_T009_COMPONENT,&N3T009_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T044_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_CASM_T044_COMPONENT,&N3T044_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T060_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_CASM_T060_COMPONENT,&N3T060_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }
#ifdef FEATURE_MASTER_SLAVE
	bufferlen = MW_MAX_IPC_NAME_LENGTH;
	status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_DRV_T582_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read VERIFIER_PROCESS_CASM_T582_INF_KEY_ID interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_DRV_T582_COMPONENT,&N3T582_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED for MW_DRV_T582_COMPONENT \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }
#endif
        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_RECTL_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_RECTL_COMPONENT,&RECCTL_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_MDI_XT058_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_MDI_XT058_COMPONENT,&CA_META_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_AMS_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_AMS_COMPONENT,&SSFAPI_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_OFS_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_OFS_COMPONENT,&OFS_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_IENGINE_T309_INF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        if ( IPC_CLIENT_STATUS_OK != MWProc_CreateClient(process_name,server_process_name,interface_name,server_index,Client_Listener_Callback,MW_IENGINE_T309_COMPONENT,&N3T309_client_mw_handle) )
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate MWProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        /*Close the configuration file */
        (void)SYSTEMCONFIG_CloseFile(cfg_file);

    }while(FALSE);

    MWC_DBG(("APIMW_VerifierClientCreate: Exit"));

    return;
}

#ifdef FEATURE_VGC_SESSION_SUPPORT
static SYSTEM_STATUS MWIPCClient_GetDeviceModelIdentifier(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    uint32_t model_id     = 0;

    api_status = MWClient_GetDeviceModelIdentifier(&model_id);
    MWC_DBG(("MWClient_GetDeviceModelIdentifier::status[%d]",api_status));
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, model_id);
    return status;
}


static SYSTEM_STATUS MWIPCClientRequestHandler( uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS  status = SYSTEM_STATUS_OK;

    MWC_DBG(("MWIPCClientRequestHandler::entry::req_id[%d]",req_id));

     switch (req_id)
    {
        case VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT_COMPLETE:
            MWC_DBG(("MWIPCClientRequestHandler:Latest:VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT_COMPLETE"));

            OSSemPost(vgv_sync_sem);
            break;
        case VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT_COMPLETE:
            MWC_DBG(("MWIPCClientRequestHandler:Latest:VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT_COMPLETE"));

            MWClient_NotifyShutDownComplete();
            break;
        case VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY_COMPLETE:
            MWC_DBG(("MWIPCClientRequestHandler:Latest:VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY_COMPLETE"));

            MWClient_NotifyStandByComplete();
            break;

        case VR_CONTROL_SERVER_IPC_EVENT_DEVICE_MODEL_IDENTIFIER:
            status = MWIPCClient_GetDeviceModelIdentifier(req_id, pl, pl_sz,msg);
            break;

        default:
            MWC_DBG(("MWIPCClientRequestHandler::Request Not Handled"));
            break;
    }
    return status;
}

static SYSTEM_STATUS MWIPCClientEventHandler(uint32_t event_id, uint8_t *pl,
                            uint32_t pl_sz)
{
    MWC_DBG(("MWIPCClientRequestHandler"));

    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS APIMW_SendVGVInitRequestToVerifierProcess(void)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    uint32_t            msgId = 0;
    IPCUtil_Message     ipc_msg = {0};

    MWC_DBG(("APIMW_SendVGVInitRequestToVerifierProcess::Entry"));

    if(f_vr_control_serv_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        msgId = VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT;
        IPCUtil_AllocateMessage (&ipc_msg, 0,0);
        *(ipc_msg.msg_id) = msgId; /*assign message ID*/

        status = IPCClient_SendSyncMsg(f_vr_control_serv_client_handle, &ipc_msg);
        MWC_DBG(("APIMW_SendVGVInitRequestToVerifierProcess::IPCClient_SendSyncMsg::status[%d]",status));

        IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/
    }
    MWC_DBG(("APIMW_SendVGVInitRequestToVerifierProcess::Exit::status[%d]",status));
    return status;
}

SYSTEM_STATUS APIMW_SendVGVStandByRequestToVerifierProcess(ULONG stage)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    uint32_t            msgId = 0;
    IPCUtil_Message     ipc_msg = {0};

    MWC_DBG(("APIMW_SendVGVStandbyRequestToVerifierProcess::Entry"));

    if(f_vr_control_serv_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        status = IPCUtil_AllocateMessage(&ipc_msg, sizeof(stage), 0);
        if(status == MEMMAN_API_STATUS_OK)
        {
            status = IPCUtil_SerializeUint32(&ipc_msg,(USHORT)stage);
            if(status == SERIALIZE_OK)
            {
               *(ipc_msg.msg_id) = VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY;
               status = IPCClient_SendSyncMsg(f_vr_control_serv_client_handle, &ipc_msg);
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
            }
            IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/
        }
    }
    MWC_DBG(("APIMW_SendVGVStandbyRequestToVerifierProcess::Exit::status[%d]",status));
    return status;
}

SYSTEM_STATUS APIMW_SendVGVShutDownRequestToVerifierProcess()
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    uint32_t            msgId = 0;
    IPCUtil_Message     ipc_msg = {0};

    MWC_DBG(("APIMW_SendVGVShutDownRequestToVerifierProcess::Entry"));

    if(f_vr_control_serv_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        msgId = VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT;
        IPCUtil_AllocateMessage (&ipc_msg, 0,0);
        *(ipc_msg.msg_id) = msgId; /*assign message ID*/

        status = IPCClient_SendSyncMsg(f_vr_control_serv_client_handle, &ipc_msg);
        MWC_DBG(("APIMW_SendVGVShutDownRequestToVerifierProcess::IPCClient_SendSyncMsg::status[%d]",status));

        IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/
    }
    MWC_DBG(("APIMW_SendVGVShutDownRequestToVerifierProcess::Exit::status[%d]",status));
    return status;
}

#ifdef NSK2_NEXUS /*This code will be removed once VGV approach to pass parser band is finalized*/
SYSTEM_STATUS APIMW_SendVGVNexusParserBandHandleToVerifierProcess(ULONG nexus_parser_band)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    uint32_t            msgId = 0;
    IPCUtil_Message     ipc_msg = {0};

    MWC_DBG(("APIMW_SendVGVNexusParserBandHandleToVerifierProcess::Entry"));

    if(f_vr_control_serv_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        status = IPCUtil_AllocateMessage(&ipc_msg, sizeof(nexus_parser_band), 0);
        if(status == MEMMAN_API_STATUS_OK)
        {
            status = IPCUtil_SerializeUint32(&ipc_msg,nexus_parser_band);
            if(status == SERIALIZE_OK)
            {
               *(ipc_msg.msg_id) = VR_CONTROL_SERVER_IPC_EVENT_VGV_NEXUS_PARSER_BAND;
               status = IPCClient_SendSyncMsg(f_vr_control_serv_client_handle, &ipc_msg);
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
            }
            IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/
        }
    }
    MWC_DBG(("APIMW_SendVGVNexusParserBandHandleToVerifierProcess::Exit::status[%d]",status));
    return status;
}
#endif

void APIMW_VerifierControlServerClientCreate(void)
{
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     cfg_file;
    uint32_t                bufferlen;
    uint32_t                server_index = 0;
    IPC_CLIENT_INFO         ipc_client_info = {0};

    MWC_DBG(("APIMW_VerifierControlServerClientCreate::Entry"));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierControlServerClientCreate:: Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierControlServerClientCreate:: Can't Read MW_PROCESS_NAME \n"));
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierControlServerClientCreate:: Can't Read VERIFIER_PROCESS_NAME\n"));
            break;
        }

        bufferlen = MW_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_VR_CONTROL_SERVER_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read VERIFIER_SERVER_VR_CONTROL_SERVER_INTERFACE\n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              VERIFIER_PROCESS_CONFIG_SECTION_ID,
                                              "VERIFIER_CONTROL_SERVER_COMP_NAME_INDEX",
                                              &server_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("APIMW_VerifierClientCreate Can't Read VERIFIER_SERVER_COMP_NAME_INDEX process name \n"));
            break;
        }

        ipc_client_info.version      = getpid()+100;
        ipc_client_info.req_handler  = MWIPCClientRequestHandler;
        ipc_client_info.event_handle = MWIPCClientEventHandler;
        ipc_client_info.server_comp_name_index = server_index;

        MWC_DBG(("ipc_client_info.process_name = %s", ipc_client_info.process_name));
        MWC_DBG(("ipc_client_info.server_process_name = %s", ipc_client_info.server_process_name));
        MWC_DBG(("ipc_client_info.interface_name = %s", ipc_client_info.interface_name));
        MWC_DBG(("ipc_client_info.version = 0x%x", ipc_client_info.version));
        MWC_DBG(("ipc_client_info.server_comp_name_index = 0x%x", ipc_client_info.server_comp_name_index));

        f_vr_control_serv_client_handle = IPCClient_Create(&ipc_client_info);

        MWC_DBG(("APIMW_VerifierControlServerClientCreate: IPC Handle[0x%x]", f_vr_control_serv_client_handle));

        if (f_vr_control_serv_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
        {
            MWC_DBG(("NSM_CLIENT_IPCInit: IPCClient_Create: Initialized"));
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
            MWC_ERROR_DBG(("NSM_CLIENT_IPCInit: IPCClient_Create: Failed"));
        }

         /*Close the configuration file */
         (void)SYSTEMCONFIG_CloseFile(cfg_file);

    }while(FALSE);

    MWC_DBG(("APIMW_VerifierControlServerClientCreate::Exit"));
}

/*******************************************************************************
 *  Function Name : APIMW_SendNWStatusToVerifierControlServer
 *  Description   : This api is used to send NW status to CA process
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS APIMW_SendNWStatusToVerifierControlServer(SHORT nw_status)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    uint32_t            msgId = 0;
    IPCUtil_Message     ipc_msg = {0};

    MWC_DBG(("APIMW_SendIPCRequestToVerifierControlServer::Entry"));

    if(f_vr_control_serv_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        status = IPCUtil_AllocateMessage(&ipc_msg, sizeof(nw_status), 0);
        if(status == MEMMAN_API_STATUS_OK)
        {
            status = IPCUtil_SerializeUint16(&ipc_msg,(USHORT)nw_status);
            if(status == SERIALIZE_OK)
            {
               *(ipc_msg.msg_id) = VR_CONTROL_SERVER_IPC_EVENT_NW_STATUS;
               status = IPCClient_SendSyncMsg(f_vr_control_serv_client_handle, &ipc_msg);
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
            }
            IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/
        }
    }
    MWC_DBG(("APIMW_SendIPCRequestToVerifierControlServer::Exit::status[%d]",status));
    return status;
}

#endif /*FEATURE_VGC_SESSION_SUPPORT*/

/*******************************************************************************
 *  Function Name : MWProc_CreateClient
 *  Description      :  This api is used to create a verifier processor client
 *
 *
 *  Parameters     : Params passed arc and argc
 *  Changes         :
 *  Returns           : Will run till the execution terminate
 ******************************************************************************/
SYSTEM_STATUS MWProc_CreateClient( uint8_t   *process_name,uint8_t  *server_process_name,uint8_t *interface_name ,uint32_t server_index,IPC_CLIENT_Listener callback,MW_COMM_IPC_COMPONENT_ID  comp_id, IPCUTIL_CLIENT_HANDLE *handle)
{
   int ret = -1;
   uint8_t                 clientthread_infoname[4*MW_MAX_IPC_NAME_LENGTH];
   IPC_ComponentVersion componentVersion = 0;
   static IPC_CLIENT_INFO ipc_client_info;
   SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;

    MWC_DBG(("MWProc_CreateClient: Enter"));

    strcpy((char *) ipc_client_info.process_name , (char *) process_name);
    strcpy((char *) ipc_client_info.server_process_name , (char *) server_process_name);
    strcpy((char *) ipc_client_info.interface_name , (char *) interface_name);

    ipc_client_info.version = comp_id;
    ipc_client_info.req_handler = callback;
    ipc_client_info.server_comp_name_index = server_index;
    ipc_client_info.event_handle = MWClient_VerifierEventListener; //Dummy event handler is registered here

    *handle = IPCClient_Create(&ipc_client_info);
    if (*handle   == -1)
    {
       MWC_ERROR_DBG(("MWProc_CreateClient IPCClient_Create() Failed"));
    }
    else
    {
       MWC_DBG(("MWProc_CreateClient IPCClient_Create() Success"));
       status = IPC_CLIENT_STATUS_OK;

       gMWInternalClientInfo[gMWInternClientCount].conn_handle = *handle;

       gMWInternalClientInfo[gMWInternClientCount].version = componentVersion;
       gMWInternalClientInfo[gMWInternClientCount].comp_id = comp_id;
       gMWInternalClientInfo[gMWInternClientCount].req_handler = callback;
       ++gMWInternClientCount;
    }

    MWC_DBG(("MWProc_CreateClient: Exit"));

    return status;
}

/*******************************************************************************
 *  Function Name : MWStartClientThread
 *  Description   : This api is used to start the client thread for every client connected with the server interface
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS MWClient_StartClientThread(MW_INTERNAL_CLIENT_INFO    *client_info)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    if (SYSTEMITC_API_CreateEventQueue(&client_info->itc_queue) != SYSTEMITC_OK)
    {
        MWC_ERROR_DBG(("MWClient_StartClientThread SYSTEMITC_API_CreateEventQueue() Failed"));
    }

    /* Creating client thread for each client connected to server */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&(client_info->thread),
        IPCUTIL_CONFIG_FILENAME, MW_CLIENT_THREAD)))
    {
        MWC_ERROR_DBG(("MWClient_StartClientThread: SYSTEMUTIL_THR_InitThreadParamFromConfigFile: Failed"));
        return status;
    }
    else
    {
        MWC_DBG(("MWClient_StartClientThread: Task:%s, Priority:%d, StackSize:%d",
            MW_CLIENT_THREAD, client_info->thread.prio,
            client_info->thread.stacksize));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&client_info->thread,
        SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        MWC_ERROR_DBG(("MWClient_StartClientThread: SYSTEMUTIL_THR_SetDetachState: Failed"));
        return status;
    }

    /* Dummy stack array, not used in ucos_wrap */
    client_info->thread.stackbase = NULL;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&client_info->thread, MW_CLIENT_THREAD,
        MWClientThread, (void *)client_info, g_MWclient_context)))
    {
        MWC_ERROR_DBG(("MWClient_StartClientThread: SYSTEMUTIL_THR_Create: Failed"));
        return status;
    }
    else
    {
        status = IPC_CLIENT_STATUS_OK;
        MWC_DBG(("MWClient_StartClientThread: Task:%s Created", MW_CLIENT_THREAD));
    }

    return status;
}




MW_INTERNAL_CLIENT_INFO* MWGetClientInfoFromCompId(uint32_t comp_id)
{
   int count;
   MW_INTERNAL_CLIENT_INFO *cilent_info;

   for (count = 0; count <gMWInternClientCount; ++count)
   {
      if (gMWInternalClientInfo[count].comp_id == comp_id)
      {
         cilent_info = &gMWInternalClientInfo[count];
        MWC_ERROR_DBG(("MWGetClientInfoFromCompId: got a client %d mapped for comp_id: %d",count,comp_id));

         break;
      }
   }

   MWC_DBG(("MWGetClientInfoFromCompId: Exit Client count:%d",count));

  return cilent_info;
}

IPC_ConnectionHandle MWGetClientHandleFromCompId(uint32_t comp_id)
{
   int count;
   MW_INTERNAL_CLIENT_INFO *cilent_info = NULL;
   IPC_ConnectionHandle    conn_handle = IPC_HANDLE_INVALID;

   for (count = 0; count <gMWInternClientCount; ++count)
   {
      if (gMWInternalClientInfo[count].comp_id == comp_id)
      {
         cilent_info = &gMWInternalClientInfo[count];
        MWC_ERROR_DBG(("MWGetClientInfoFromCompId: got a client %d mapped for comp_id: %d",count,comp_id));

         break;
      }
   }

  if (cilent_info != NULL)
  {
    conn_handle =  cilent_info ->conn_handle;
  }

   MWC_DBG(("MWGetClientInfoFromCompId: Exit Client count:%d conn_handle:%u",count,conn_handle));

  return conn_handle;
}


/*******************************************************************************
 *  Function Name : MWClientThread
 *  Description   : This api is used to get the response from the General Client Listener and call the corresponding client interface listener
 *  Currently this handles the response from Verifer Server to MW Client
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void* MWClientThread(void* arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];  
    uint32_t ret_val = 0;
#ifdef ENABLE_LP64_SUPPORT
    size_t pl_sz;
    uintptr_t event;
#else
    uint32_t pl_sz;
    uint32_t event;
#endif /*ENABLE_LP64_SUPPORT*/
    MWIPC_Conn_Message    *msg;


    MW_INTERNAL_CLIENT_INFO *client_info = (MW_INTERNAL_CLIENT_INFO*)arg;

    MWC_DBG(("MWClientThread Entry"));

//    MWIPCServer_Free(arg);

    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        MWC_DBG(("MWClientThread : Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&client_info->itc_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&client_info->itc_queue, &event, &pl[0], &pl_sz);

            if (status == SYSTEMITC_OK)
            {

                msg = (MWIPC_Conn_Message*)pl;
                switch (event)
                {
                   case MW_SERVER_RESPONSE:
                        if ( client_info ->req_handler(msg ->msgId,
                                              msg  ->msg_buff,
                                              msg  ->msg_length,
                                              msg  ->context) == SYSTEMITC_OK)
                        {
                              MWC_DBG(("MWClientThread client req_handler succeeded"));
                        }
                        else
                        {
                              MWC_ERROR_DBG(("MWClientThread client req_handler failed"));
                               status = SYSTEMITC_NOT_OK;
                        }
                       break;

                  case MW_SERVER_EXIT:
                          if (SYSTEMITC_API_DeleteEventQueue(&client_info->itc_queue) != SYSTEMITC_OK)
                          {
                              MWC_ERROR_DBG(("IPCClient_Term SYSTEMITC_API_DeleteEventQueue() Failed"));
                          }
                          status = SYSTEMITC_NOT_OK;
                    break;
                }

                if(msg->msg_buff)
                {
                    msg->context->freeFn(msg->msg_buff);
                }
            }
            else
            {
                MWC_ERROR_DBG(("MWClientThread: Failed to read the event queue"));
            }
        }
        else
        {
            MWC_ERROR_DBG(("MWClientThread: Failed to pend on event queue"));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);

    return 0;
}


/*Dummy callback*/
SYSTEM_STATUS MWClient_VerifierEventListener()
{

     MWC_DBG(("MWClient_VerifierEventListener - Dummy Callback for Async"));
     return SYSTEMUTIL_STATUS_OK;

}


#ifdef	SUPPORT_CDM_v15
#define OEMCRYPTO_API __attribute__((visibility("default")))
typedef uint32_t OEMCrypto_SESSION;

/*
 * #define OEMCrypto_UpdateUsageTable            _oecc30
 * #define OEMCrypto_DeleteUsageEntry            _oecc33
 * #define OEMCrypto_ForceDeleteUsageEntry       _oecc43
 * */
typedef enum OEMCryptoResult {
    OEMCrypto_SUCCESS                            = 0,
    OEMCrypto_ERROR_INIT_FAILED                  = 1,
    OEMCrypto_ERROR_TERMINATE_FAILED             = 2,
    OEMCrypto_ERROR_OPEN_FAILURE                 = 3,
    OEMCrypto_ERROR_CLOSE_FAILURE                = 4,
    OEMCrypto_ERROR_ENTER_SECURE_PLAYBACK_FAILED = 5,
    OEMCrypto_ERROR_EXIT_SECURE_PLAYBACK_FAILED  = 6,
    OEMCrypto_ERROR_SHORT_BUFFER                 = 7,
    OEMCrypto_ERROR_NO_DEVICE_KEY                = 8,
    OEMCrypto_ERROR_NO_ASSET_KEY                 = 9,
    OEMCrypto_ERROR_KEYBOX_INVALID               = 10,
    OEMCrypto_ERROR_NO_KEYDATA                   = 11,
    OEMCrypto_ERROR_NO_CW                        = 12,
    OEMCrypto_ERROR_DECRYPT_FAILED               = 13,
    OEMCrypto_ERROR_WRITE_KEYBOX                 = 14,
    OEMCrypto_ERROR_WRAP_KEYBOX                  = 15,
    OEMCrypto_ERROR_BAD_MAGIC                    = 16,
    OEMCrypto_ERROR_BAD_CRC                      = 17,
    OEMCrypto_ERROR_NO_DEVICEID                  = 18,
    OEMCrypto_ERROR_RNG_FAILED                   = 19,
    OEMCrypto_ERROR_RNG_NOT_SUPPORTED            = 20,
    OEMCrypto_ERROR_SETUP                        = 21,
    OEMCrypto_ERROR_OPEN_SESSION_FAILED          = 22,
    OEMCrypto_ERROR_CLOSE_SESSION_FAILED         = 23,
    OEMCrypto_ERROR_INVALID_SESSION              = 24,
    OEMCrypto_ERROR_NOT_IMPLEMENTED              = 25,
    OEMCrypto_ERROR_NO_CONTENT_KEY               = 26,
    OEMCrypto_ERROR_CONTROL_INVALID              = 27,
    OEMCrypto_ERROR_UNKNOWN_FAILURE              = 28,
    OEMCrypto_ERROR_INVALID_CONTEXT              = 29,
    OEMCrypto_ERROR_SIGNATURE_FAILURE            = 30,
    OEMCrypto_ERROR_TOO_MANY_SESSIONS            = 31,
    OEMCrypto_ERROR_INVALID_NONCE                = 32,
    OEMCrypto_ERROR_TOO_MANY_KEYS                = 33,
    OEMCrypto_ERROR_DEVICE_NOT_RSA_PROVISIONED   = 34,
    OEMCrypto_ERROR_INVALID_RSA_KEY              = 35,
    OEMCrypto_ERROR_KEY_EXPIRED                  = 36,
    OEMCrypto_ERROR_INSUFFICIENT_RESOURCES       = 37,
    OEMCrypto_ERROR_INSUFFICIENT_HDCP            = 38,
} OEMCryptoResult;


// TODO(fredgc): remove this.
OEMCRYPTO_API OEMCryptoResult _oecc30() {
 return OEMCrypto_ERROR_NOT_IMPLEMENTED;
}

OEMCRYPTO_API OEMCryptoResult _oecc33(OEMCrypto_SESSION session, const uint8_t* pst, size_t pst_length, const uint8_t* message, size_t message_length ,const uint8_t* signature, size_t signature_length) {
// TODO(fredgc): delete this.
  return OEMCrypto_ERROR_NOT_IMPLEMENTED;
}

OEMCRYPTO_API OEMCryptoResult _oecc43(const uint8_t* pst, size_t pst_length) {
// TODO(fredgc): delete this.
   return OEMCrypto_ERROR_NOT_IMPLEMENTED;
}
#endif //SUPPORT_CDM_v15
