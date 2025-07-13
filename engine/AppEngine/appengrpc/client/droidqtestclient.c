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
*  File Name              : qtplugintestclient.c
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
#include "droidqtest.h"
#include "appengrpc.h"
#ifdef SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* SAFEC_LIB_SUPPORT */
#include "appenglog.h"

/* For Logger */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*********************Static Variables ***************************************/

/*********************Static/Internal Functions *******************************/

/*********************External Functions Exposed******************************/
STATUS ENGAPIDroidQTestRegisterTestHandler(_in_ DROIDQTEST_CALLBACK_FUNC clbkFunc)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    STATUS ret_status = ERROR;
    uint32_t msg_len = 0;
    IPCUtil_Message msg_reg = {0};

    EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler : ENTRY"));
    if (NULL != clbkFunc)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint8();
        IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);

        IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);
        stat = IPCUtil_SerializeUint32(&msg_reg, EPGE_EVENT_ID_START_DROID_QTEST);
        stat |= IPCUtil_SerializeUint8(&msg_reg, TRUE);

        if (SERIALIZE_OK == stat)
        {
            *(msg_reg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
            ret_status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_START_DROID_QTEST, (void *)clbkFunc, &msg_reg);
        }
        IPCUtil_FreeMessage(&msg_reg);
    }
    else
    {
        EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler() Callback function is NULL"));
    }
    EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler : EXIT"));

    return ret_status;
}

STATUS ENGAPIDroidQTestDeRegisterTestHandler(void)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    STATUS ret_status = ERROR;
    uint32_t msg_len = 0;
    IPCUtil_Message msg_reg = {0};

    EPGE_DBG(("ENGAPIDroidQTestDeRegisterTestHandler : ENTRY"));
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg_reg, EPGE_EVENT_ID_START_DROID_QTEST);
    stat |= IPCUtil_SerializeUint8(&msg_reg, FALSE);

    if (SERIALIZE_OK == stat)
    {
        *(msg_reg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
        ret_status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_START_DROID_QTEST, (void *)NULL, &msg_reg);
    }

    IPCUtil_FreeMessage(&msg_reg);
    EPGE_DBG(("ENGAPIDroidQTestDeRegisterTestHandler : EXIT"));

    return ret_status;
}

/******************************************************************************
 *  Function    : DroidQTestStart_HandlerStub
 *
 *  Description : APPLISTENER Callback funcion mapping
 *
 *  Parameters  : payload and callback function
 *
 *  Returns     : none
 *****************************************************************************/
void DroidQTestStart_HandlerStub(_in_ void *payload,_in_ void *clbk_fp)
{
    EPGE_DBG(("DroidQTestStart_HandlerStub : ENTER"));

    ((DROIDQTEST_CALLBACK_FUNC)clbk_fp)();
    EPGE_DBG(("DroidQTestStart_HandlerStub : EXIT"));
}

STATUS ENGAPIDroidQTestSetTestResult(_in_ UBYTE test_result)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPIDroidQTestSetTestResult: Entry"));

    IPCUtil_AllocateMessage(&msg, sizeof(UBYTE), 0);
    stat = IPCUtil_SerializeUint8(&msg, test_result);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_DROID_QTEST_STATUS;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_DBG(("ENGAPIDroidQTestSetTestResult: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIDroidQTestSetTestResult:SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIDroidQTestSetTestResult: test_result[%d] status[%d]", test_result, status));
    return status;
}

