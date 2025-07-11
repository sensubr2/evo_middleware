/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : qt plugin API to link with droid test
*  Task/Module Name       :
*  File Name              : droidqtestserver.c
*  Author                 :
*  Originated             :
*  Description            : IPC Implementation details for Qt plugin test
*
********************************************************************************/

#include "type.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"
#include "appbase.h"
#include "droidqtestserver.h"
#include "appengrpc.h"
#include "droidqtest.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*********************Static Variables ***************************************/

/*********************Static/Internal Functions *******************************/

/*********************External Functions Exposed******************************/

/******************************************************************************
 *  Function    : ENGAPIDroidQTestRegisterTestHandler_Stub
 *
 *  Description : Registers Droid test trigger
 *
  *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIDroidQTestRegisterTestHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler_Stub : ENTER"));
    if (TRUE == reg)
    {
        EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler_Stub: Register Reset Handler"));
        ENGAPIDroidQTestRegisterTestHandler(DroidQTestNotifyTestStartEvent);
    }
    else
    {
        EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler_Stub: De-Registered Reset Handler"));
        ENGAPIDroidQTestDeRegisterTestHandler();
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler_Stub : Exit"));
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
 *  Function    : DroidQTestNotifyTestStartEvent
 *
 *  Description : Notify droid test start trigger to client.
 *
 *  Parameters  : none
 *
 *  Returns     : none
 *****************************************************************************/
void DroidQTestNotifyTestStartEvent(void)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};

    EPGE_DBG(("DroidQTestNotifyTestStartEvent : ENTER"));
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_START_DROID_QTEST);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToAllClients(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("DroidQTestNotifyTestStartEvent : Exit"));
}

/******************************************************************************
 *  Function    : ENGAPIDroidQTestStatus_Stub
 *
 *  Description : Receives test result status.
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIDroidQTestStatus_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    UBYTE                   test_result = FALSE;

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &test_result);

    EPGE_DBG(("ENGAPIDroidQTestStatus_Stub: test_result[%d]", test_result));

    api_status = ENGAPIDroidQTestSetTestResult(test_result);

    /**** Allocate memory for return status and pass to client ****/
    msg_len += IPCUtil_SizeofUint32();
    EPGE_DBG(("ENGAPIDroidQTestStatus_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIDroidQTestStatus_Stub: status[%d]", status));
    return status;
}

