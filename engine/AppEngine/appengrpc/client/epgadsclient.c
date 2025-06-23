/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IPC for EPG Ads
*  Task/Module Name    :  EPG Ads
*  File Name           :
*  Author              :  MitritiusJ
*  Originated          :
*
*  Description         :  IPC for EPG Ads.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1.0    $$Author: Mitritius J    $$Date:   June 03 2013 09:00:00  $
*
******************************************************************************/

#include "type.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apiipc.h"

/* AppEngine */
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"
#include "epgads.h"

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

/******************************** Declarations ****************************/

typedef void (*adAcquisitionStatusCalbk)(_in_ int ad_acquisition_status);

void EPGADSCLIENT_AcquisitionStatusHandlerStub(_in_ void *payload, _in_ void *clbk_fp);

/******************************** Definitions ******************************/

/* Register the EPG Ads Acqusition Status Handler */

void ENGAPIEPGADSRegisterAdAcquistionHandler(_in_ adAcquisitionStatusCalbk handler)
{
    EPGE_DBG(("ENGAPIEPGADSRegisterAdAcquistionHandler"));

    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_ADS_ACQUISITION_STATUS, handler);

    EPGE_DBG(("ENGAPIEPGADSRegisterAdAcquistionHandler Exit"));
}


STATUS ENGAPIEPGADSStartAdAcquisition(void)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPIEPGADSStartAdAcquisition"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_START_ADS_ACQUISITION;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    EPGE_DBG(("ENGAPIEPGADSStartAdAcquisition Exit"));
    IPCUtil_FreeMessage(&msg);
    return status;
}

void ENGAPIEPGADSInitializeAdManager(void)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPIEPGADSInitializeAdManager"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_INITIALIZE_ADS_MANAGER;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    EPGE_DBG(("ENGAPIEPGADSInitializeAdManager Exit"));
    IPCUtil_FreeMessage(&msg);
}

#ifdef FEATURE_NGBH_SUPPORT
STATUS ENGAPIEPGADSDisplaySplashScreen(void)
{
    IPCUtil_Message msg = {0};
    STATUS status		= ERROR;
    
    EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen"));
    
    IPCUtil_AllocateMessage(&msg, 0, 0);
    
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_DISPLAY_ADS_SPLASH_SCREEN;
    
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    
    EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen Exit"));
    IPCUtil_FreeMessage(&msg);
    return status;
}
#endif

void EPGADSCLIENT_AcquisitionStatusHandlerStub(_in_ void *payload, _in_ void *clbk_fp)
{
    EPGADS_ACQUISITION_STATUS acquisition_status;
    const uint8_t *arg = payload;

    EPGE_DBG(("EPGADSCLIENT_AcquisitionStatusHandlerStub"));
    arg = IPCUtil_DeserializeUint32(arg, &acquisition_status);

    ((adAcquisitionStatusCalbk)clbk_fp)(acquisition_status);

    EPGE_DBG(("EPGADSCLIENT_AcquisitionStatusHandlerStub: Exit"));
}

