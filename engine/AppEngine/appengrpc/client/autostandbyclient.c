/***************************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems                      *
*                                                                                      *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                       *
****************************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                *
* without whose prior written permission its contents must not be published,           *
* adapted or reproduced in any form or disclosed or issued to any third party.         *
****************************************************************************************
*                                                                                      *
*  Project Name        :  AppEngine                                                    *
*  Task/Module Name    :  Auto-Standby Settings                                        *
*  File Name           :  autostandbyclient.c                                          *
*  Author              :  Jayadev H R                                                  *
*  Originated          :                                                               *
*                                                                                      *
*  Description         :  Interface between the Client(EPG/ITV/BROWSER/NF/QT)          *
*                         and server for Auto-Standby Settings.                        *
*                                                                                      *
****************************************************************************************
*                                                                                      *
*  Last Modification  (Ref. PVCS for Modification History)                             *
*  -------------------------------------------------------                             *
*  $Revision:   1.00  $$Author: Jayadev H R       $$Date:   May 25 2018                *
*                                                                                      *
***************************************************************************************/
#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "autostandby.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif


#if defined (FEATURE_AUTO_STANDBY) && defined (FEATURE_CMAF_2_0)
STATUS ENGAPIAutoStandbySetAutoStandbyControl(_in_ PERSISTENT_AUTO_STANDBY_CONTROL* auto_standby_control)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_in_len = 0u;
    STATUS status       = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbySetAutoStandbyControl"));

    if(NULL !=  auto_standby_control)
    {
        msg_in_len += sizeof(PERSISTENT_AUTO_STANDBY_CONTROL);
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)auto_standby_control, sizeof(PERSISTENT_AUTO_STANDBY_CONTROL));

        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_AUTO_STANDBY_CONTROL;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIAutoStandbySetAutoStandbyControl"));
    return status;
}

/* Gets the Auto standby Control settings from NVRAM */
STATUS ENGAPIAutoStandbyGetAutoStandbyControl(_out_ PERSISTENT_AUTO_STANDBY_CONTROL* auto_standby_control)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    if (NULL != auto_standby_control)
    {
        msg_len += sizeof(PERSISTENT_AUTO_STANDBY_CONTROL);
        IPCUtil_AllocateMessage(&msg, 0, msg_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_AUTO_STANDBY_CONTROL;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)&auto_standby_control->autoStandbyMode);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&auto_standby_control->operatingStartTime);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&auto_standby_control->operatingEndTime);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&auto_standby_control->inactivePeriod);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)&auto_standby_control->warningPeriod);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}
#endif /* FEATURE_AUTO_STANDBY & FEATURE_CMAF_2_0 */
