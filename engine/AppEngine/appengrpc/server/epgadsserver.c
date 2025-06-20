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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Stream state stub Module
*  File Name           :
*  Author              :  Mitritius J                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream state Stub                                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:  mitritiusj $$Date:  Aug 03 2012 12:58:01  $  *
*                                                                             *
******************************************************************************/
#include "type.h"

/* MW Specific Header*/
#include "systemutil_common.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"

/*IPC/AppEng Specific Header*/
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "epgads.h"
#include "epgadsserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

static void NotifyAdsAcquisitionEventToClient(_in_ EPGADS_ACQUISITION_STATUS acquisition_status);

SYSTEM_STATUS ENGAPIEPGADSRegisterAdAcquistionHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPIEPGADSRegisterAdAcquistionHandler_stub"));

    if (reg == TRUE)
    {
        EPGE_DBG(("ENGAPIEPGADSRegisterAdAcquistionHandler_stub: Register Stream State Handler"));
        ENGAPIEPGADSRegisterAdAcquistionHandler(NotifyAdsAcquisitionEventToClient);
    }
    else
    {
        EPGE_DBG(("ENGAPIEPGADSRegisterAdAcquistionHandler_stub: Remove Stream State Handler"));
        ENGAPIEPGADSRegisterAdAcquistionHandler(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandler_stub Exit"));
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIEPGADSStartAdAcquisition_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    STATUS api_status       = ERROR;

    EPGE_DBG(("ENGAPIEPGADSStartAdAcquisition_stub"));

    api_status = (STATUS) ENGAPIEPGADSStartAdAcquisition();

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamStateStopDecoder_stub Exit"));
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIEPGADSInitializeAdManager_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    STATUS api_status       = OK;

    EPGE_DBG(("ENGAPIEPGADSInitializeAdManager_stub"));

    ENGAPIEPGADSInitializeAdManager();

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIEPGADSStartAdAcquisition_stub Exit"));
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIEPGADSDisplaySplashScreen_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    STATUS api_status       = ERROR;

    EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen_stub"));
#ifdef FEATURE_NGBH_SUPPORT
    api_status = (STATUS) ENGAPIEPGADSDisplaySplashScreen();
#endif
    APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen_stub Exit"));
    return SYSTEM_STATUS_OK;
}

static void NotifyAdsAcquisitionEventToClient(_in_ EPGADS_ACQUISITION_STATUS acquisition_status)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;

    EPGE_DBG(("NotifyAdsAcquisitionEventToClient"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    EPGE_DBG(("NotifyAdsAcquisitionEventToClient: msg_len=%d",msg_len));

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_ADS_ACQUISITION_STATUS);
    status |= IPCUtil_SerializeUint32(&msg, acquisition_status);
    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("NotifyAdsAcquisitionEventToClient Exit"));
}

