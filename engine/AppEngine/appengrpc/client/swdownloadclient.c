/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :                                                      *
*  Task/Module Name    :                                                      *
*  File Name           :  swdownloadclient.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
/* System common headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
    
/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apidlddg.h"
#include "apirtc.h"
#include "apigui.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apiipc.h"
#include "locator.h"
    
/* AppEngine specific headers */
#include "appbase.h"
#include "swdownload.h"
#include "applog.h"
    
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

STATUS ENGAPISWDownloadSetSoftwareDownloadState(_in_ ENG_SW_DWLD_STATE download_state)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISWDownloadSetSoftwareDownloadState"));

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);
    stat = IPCUtil_SerializeUint32(&msg, (uint32_t)download_state);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_SW_DOWNLOAD_STATE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPISWDownloadSetSoftwareDownloadState(), Called Client_SendMsg function and returned status %d", status));
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPISWDownloadSetSoftwareDownloadState"));

    return status;
}

