/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application Utility information module              *
*  File Name           :  diagnosticsclient.c                                 *
*  Author              :  Ake Chen                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  DVB service infomration module                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  ---------------------------------------------------------------------------*
*  $Revision:   1.00  $$Author:     $$Date:                                   *
*                                                                             *
*******************************************************************************/
#include<stdio.h>
#include <time.h>
#include <string.h>
    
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
#include "apiipc.h"
#include "apicagen.h"
#include "locator.h"
    
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
    
/* AppEngine specific headers */
#include "appbase.h"
#include "frontpanel.h"
#include "vfdfrontpanel.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"
#include "transportstream.h"
#include "parental.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "diagnostics.h"
#include "applog.h"


#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(x) 
    #define EPGE_ERROR_DBG(x) 
#else
    #define EPGE_DBG(x)
    #ifdef EPGE_ERROR_DBG
    #undef EPGE_ERROR_DBG
    #endif 
    #define EPGE_ERROR_DBG(x)
#endif

STATUS ENGAPIFrontPanel_SetAlignment(_in_ USHORT fp_type,_in_ UBYTE alignment)
{   
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;
    inLen += sizeof(USHORT);
    inLen += sizeof(UBYTE);

    IPCUtil_AllocateMessage(&msg, inLen, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_FP_SET_ALIGNMENT;
    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&fp_type, sizeof(USHORT));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&alignment, sizeof(UBYTE));
    if(stat == SERIALIZE_OK)
    {
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    return status;
}


STATUS ENGAPIFrontPanel_SetFrontPanelIndicator(_in_ USHORT fp_type,_in_ UBYTE indicator_type,_in_ BOOLEAN on)
{    
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;

    inLen += sizeof(USHORT);
    inLen += sizeof(UBYTE);
    inLen += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(&msg, inLen, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_FP_SET_FRONTPANELINDICATOR;
    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&fp_type, sizeof(USHORT));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&indicator_type, sizeof(UBYTE));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&on, sizeof(BOOLEAN));
    if(stat == SERIALIZE_OK)
    {
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    return status;
}


STATUS ENGAPIFrontPanel_DisplayCurrentTime(_in_ USHORT fp_type,_in_ TIME_FORMAT format)
{   
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;

    inLen += sizeof(USHORT);
    inLen += sizeof(TIME_FORMAT);

    IPCUtil_AllocateMessage(&msg, inLen, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_FP_DISPLAY_CURRENTTIME;
    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&fp_type, sizeof(USHORT));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&format, sizeof(TIME_FORMAT));
    if(stat == SERIALIZE_OK)
    {
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    return status;
}


STATUS ENGAPIFrontPanel_DisplayBlank(_in_ USHORT fp_type)
{    
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;

    inLen += sizeof(USHORT);

    IPCUtil_AllocateMessage(&msg, inLen, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_FP_DISPLAY_BLANK;
    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&fp_type, sizeof(USHORT));
    if(stat == SERIALIZE_OK)
    {
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);

    return status;
}


STATUS ENGAPIFrontPanel_DisplayAlphaNumericString(_in_ USHORT fp_type,_in_ USHORT *display_char,_in_ USHORT length)
{    
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;

    if(NULL != display_char)
    {
        inLen += sizeof(USHORT);
        inLen += sizeof(USHORT);
        inLen += sizeof(USHORT) * length;
        
        IPCUtil_AllocateMessage(&msg, inLen, 0);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_FP_DISPLAY_ALPHANUMERICSTRING;
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&fp_type, sizeof(USHORT));
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&length, sizeof(USHORT));
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)display_char, sizeof(USHORT) * length);
        
        if(stat == SERIALIZE_OK)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}




