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
*  Task/Module Name    :  Auto-Standby Settings Stub                                   *
*  File Name           :  autostandbyserver.c                                          *
*  Author              :  Jayadev H R                                                  *
*  Originated          :                                                               *
*                                                                                      *
*  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF/QT)  *
*                         and server for Auto-Standby Settings stub.                   *
*                      :                                                               *
*                                                                                      *
****************************************************************************************
*                                                                                      *
*  Last Modification  (Ref. PVCS for Modification History)                             *
*  -------------------------------------------------------                             *
*  $Revision:   1.00  $$Author: Jayadev H R      $$Date:   May 25 2018                 *
*                                                                                      *
***************************************************************************************/
#include "type.h"
#include "nds/xstd.h"
#include "hditype.h"
#include "device.h"

/* XTV includes    */
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"

/* AppEngine Specific */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "appengrpc.h"
#include "autostandby.h"
#include "autostandbyserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

#if defined (FEATURE_AUTO_STANDBY) && defined (FEATURE_CMAF_2_0)
SYSTEM_STATUS ENGAPIAutoStandbySetAutoStandbyControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status   = SERIALIZE_FAILURE;
    STATUS api_status      = ERROR;
    const uint8_t *arg     = pl;
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_control = {0};

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&auto_standby_control, sizeof(PERSISTENT_AUTO_STANDBY_CONTROL));
    api_status = ENGAPIAutoStandbySetAutoStandbyControl(&auto_standby_control);

    EPGE_DBG(("ENGAPIAutoStandbySetAutoStandbyControl: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    return status;
}

SYSTEM_STATUS ENGAPIAutoStandbyGetAutoStandbyControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_control = {0};

    api_status = ENGAPIAutoStandbyGetAutoStandbyControl(&auto_standby_control);

    EPGE_DBG(("ENGAPIAutoStandbyGetAutoStandbyControl: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PERSISTENT_AUTO_STANDBY_CONTROL);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, auto_standby_control.autoStandbyMode);
    status |= IPCUtil_SerializeUint16(msg, auto_standby_control.operatingStartTime);
    status |= IPCUtil_SerializeUint16(msg, auto_standby_control.operatingEndTime);
    status |= IPCUtil_SerializeUint16(msg, auto_standby_control.inactivePeriod);
    status |= IPCUtil_SerializeUint8(msg, auto_standby_control.warningPeriod);

    return status;
}
#endif /* FEATURE_AUTO_STANDBY & FEATURE_CMAF_2_0 */
