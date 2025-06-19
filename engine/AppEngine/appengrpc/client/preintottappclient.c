/************************ ******************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : AFM Task/Pre-integrated OTT Application module
 *  File Name             : preintottappclient.c
 *  Author                : kandasamy muthusamy
 *  Originated            :
 *
 *  Description           : App Engine interface for Pre-Integrated OTT App
 *                          Functionalities
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $ Revision:   1.0 $Author:  kandasamy muthusamy  $Date: 26-May-2020 $
 *
 ******************************************************************************/
#include "type.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"
#include "appbase.h"
#include "preintottapp.h"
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
    #define EPGE_DBG(params)            EPGE_PREINTOTTAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*********************Static Variables ***************************************/

/*********************Static/Internal Functions *******************************/

/*********************External Functions Exposed******************************/

/******************************************************************************
 *  Function    : ENGAPIStorageRegisterPreIntOTTAppsResetHandler
 *
 *  Description : Register Pre OTT Apps Reset Callback
 *
 *  Parameters  : [_in_] clbkFunc - Callback fucntion for ott apps reset
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPRegisterResetHandler(_in_ APPRESET_CALLBACK_FUNC clbkFunc)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    STATUS ret_status = ERROR;
    uint32_t msg_len = 0;
    IPCUtil_Message msg_reg = {0};

    EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler : ENTRY"));
    if (NULL != clbkFunc)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint8();
        IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);

        IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);
        stat = IPCUtil_SerializeUint32(&msg_reg, EPGE_EVENT_ID_PREINTOTTAPP_RESET);
        stat |= IPCUtil_SerializeUint8(&msg_reg, TRUE);

        if (SERIALIZE_OK == stat)
        {
            *(msg_reg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
            ret_status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_PREINTOTTAPP_RESET, (void *)clbkFunc, &msg_reg);
        }
        IPCUtil_FreeMessage(&msg_reg);
    }
    else
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler() Callback function is NULL"));
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler : EXIT"));

    return ret_status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPDeRegisterResetHandler
 *
 *  Description : De-Register Pre OTT Apps Reset Callback
 *
 *  Parameters  : none
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPDeRegisterResetHandler(void)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    STATUS ret_status = ERROR;
    uint32_t msg_len = 0;
    IPCUtil_Message msg_reg = {0};

    EPGE_DBG(("ENGAPIPREINTOTTAPPDeRegisterResetHandler : ENTRY"));
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg_reg, EPGE_EVENT_ID_PREINTOTTAPP_RESET);
    stat |= IPCUtil_SerializeUint8(&msg_reg, FALSE);

    if (SERIALIZE_OK == stat)
    {
        *(msg_reg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
        ret_status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_PREINTOTTAPP_RESET, (void *)NULL, &msg_reg);
    }

    IPCUtil_FreeMessage(&msg_reg);
    EPGE_DBG(("ENGAPIPREINTOTTAPPDeRegisterResetHandler : EXIT"));

    return ret_status;
}
/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPAcknowledgeResetStatus
 *
 *  Description : Acknowledge OTTApps Reset Status
 *
 *  Parameters  : none
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPAcknowledgeResetStatus(void)
{
    STATUS ret_status = ERROR;
    IPCUtil_Message msg_reg = {0};

    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus : ENTRY"));
    IPCUtil_AllocateMessage(&msg_reg, 0, 0);
    *(msg_reg.msg_id) = EPGE_RPC_FUNC_ID_PREINTOTTAPP_RESET_ACK;

    ret_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg_reg);
    if (OK != ret_status)
    {
        EPGE_DBG(("APPENGRPCCLIENT_SendMsgToServer() Failed with status = %d", ret_status));
    }
    IPCUtil_FreeMessage(&msg_reg);
    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus : EXIT"));

    return ret_status;
}

/******************************************************************************
 *  Function    : PREINTOTTAPPReset_HandlerStub
 *
 *  Description : APPLISTENER Callback funcion mapping
 *
 *  Parameters  : payload and callback function
 *
 *  Returns     : none
 *****************************************************************************/
void PREINTOTTAPPReset_HandlerStub(_in_ void *payload,_in_ void *clbk_fp)
{
    EPGE_DBG(("PREINTOTTAPPReset_HandlerStub : ENTER"));

    ((APPRESET_CALLBACK_FUNC)clbk_fp)();
    EPGE_DBG(("PREINTOTTAPPReset_HandlerStub : EXIT"));
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPEnableSettingsNotification
 *
 *  Description : Informs middleware to initiate settings notification
 *
 *  Parameters  : None
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPEnableSettingsNotification(void)
{
    IPCUtil_Message msg   = {0};
    STATUS ret_status     = ERROR;

    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification : ENTER"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_ENABLE_SETTINGS_NOTIFICATION;

    ret_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK != ret_status)
    {
        EPGE_DBG(("APPENGRPCCLIENT_SendMsgToServer() Failed with status = %d", ret_status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification : EXIT"));
    return ret_status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPApplySettings
 *
 *  Description : Settings of ott apps will be applied on restarting drivers
 *
 *  Parameters  : Settings parameters
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPApplySettings(_in_ SETTING_PARAM *parameter)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    STATUS ret_status = ERROR;
    uint32_t msg_len = 0;
    IPCUtil_Message msg = {0};

    EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings : ENTRY"));
    if (NULL != parameter)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        stat = IPCUtil_SerializeUint32(&msg, parameter->setting_type);
        EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings: setting_type = [%d]", parameter->setting_type));
        if(parameter->setting_type == SETTING_TYPE_VOLUME)
        {
            stat |= IPCUtil_SerializeUint8(&msg, parameter->param.volume);
            EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings: volume = [%d]",  parameter->param.volume));
        }
        else if(parameter->setting_type == SETTING_TYPE_MUTE)
        {
            stat |= IPCUtil_SerializeUint8(&msg, parameter->param.mute_status);
            EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings: mute_status = [%d]", parameter->param.mute_status));
        }
        if(stat != SERIALIZE_OK)
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return ret_status;
        }
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_APPLY_SETTINGS;
        ret_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings: ret_status[%d]", ret_status));

        if (OK != ret_status)
        {
            EPGE_DBG(("APPENGRPCCLIENT_SendMsgToServer() Failed with status = %d", ret_status));
        }

        IPCUtil_FreeMessage(&msg);
        EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings : EXIT"));

    }
    return ret_status;
}

STATUS ENGAPIPREINTOTTAPPIsLaunchAllowed(_out_ BOOLEAN *is_allowed, _out_ OTTAPP_DENIAL_REASON *reason, const char* app_name)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    out_len     = 0u;
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;


    if ((NULL != is_allowed) && (NULL != reason) && (NULL != app_name))
    {
        out_len += sizeof(BOOLEAN);
        out_len += sizeof(OTTAPP_DENIAL_REASON);
        IPCUtil_AllocateMessage(&msg, PREINTOTTAPPS_NAME_LENGTH_MAX, out_len);
        stat = IPCUtil_SerializeString(&msg, app_name);

        if(SERIALIZE_OK == stat)
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: app_name[%s]", app_name));
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_IS_OTT_APP_LAUNCH_ALLOWED;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed:SERIALIZE_Failed value[%d]", stat));
        }

        /* Need to process data even during status error */
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)is_allowed, sizeof(BOOLEAN));
        args = IPCUtil_DeSerializeData(args, (uint8_t *)reason, sizeof(OTTAPP_DENIAL_REASON));
        IPCUtil_FreeMessage(&msg);
        EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: is_allowed[%d] reason[%d]", *is_allowed, *reason));
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: status[%d]", status));
    return status;
}

STATUS ENGAPIPREINTOTTAPPSendApplaunchFailureEvent(const char* event_details)
{
    uint32_t    status       = ERROR;
    IPCUtil_Message msg      = {0};
    uint32_t    out_len      = 0u;
    uint32_t    event_length = 0u;
    SYSTEM_STATUS   stat     = SERIALIZE_FAILURE;

    if (event_details != NULL)
    {
        event_length = strnlen_s(event_details, PREINTOTTAPPS_APP_LAUNCH_FAILURE_EVENT_LENGTH_MAX);

        IPCUtil_AllocateMessage(&msg, (event_length+1), out_len);
        stat = IPCUtil_SerializeString(&msg, event_details);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SEND_APP_LAUNCH_FAILURE;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPSendApplaunchFailureEvent: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPSendApplaunchFailureEvent:SERIALIZE_Failed value[%d]", stat));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPSendApplaunchFailureEvent: status[%d]", status));
    return status;
}

STATUS ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed(_out_ BOOLEAN *is_allowed, _out_ OTTAPP_DENIAL_REASON *reason, const char* app_name)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    out_len     = 0u;
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    if ((NULL != is_allowed) && (NULL != reason) && (NULL != app_name))
    {
        out_len += sizeof(BOOLEAN);
        out_len += sizeof(OTTAPP_DENIAL_REASON);
        IPCUtil_AllocateMessage(&msg, PREINTOTTAPPS_NAME_LENGTH_MAX, out_len);
        stat = IPCUtil_SerializeString(&msg, app_name);

        if(SERIALIZE_OK == stat)
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: app_name[%s]", app_name));
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_IS_OTT_APP_BOOT_ON_SUSPEND_ALLOWED;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed:SERIALIZE_Failed value[%d]", stat));
        }

        /* Need to process data even during status error */
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)is_allowed, sizeof(BOOLEAN));
        args = IPCUtil_DeSerializeData(args, (uint8_t *)reason, sizeof(OTTAPP_DENIAL_REASON));
        IPCUtil_FreeMessage(&msg);
        EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: is_allowed[%d] reason[%d]", *is_allowed, *reason));
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: status[%d]", status));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppActiveStatus
 *
 *  Description : Passes the OTT active status to middleware throguh IPC
 *
 *  Parameters  : is_ott_app_active - Flag reflecting the OTT APP active status
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPSetOTTAppActiveStatus(_in_ UBYTE is_ott_app_active)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus: Entry"));

    IPCUtil_AllocateMessage(&msg, sizeof(UBYTE), 0);
    stat = IPCUtil_SerializeUint8(&msg, is_ott_app_active);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_OTT_APP_ACTIVE_STATUS;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != status)
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus:SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus: is_ott_app_active[%d] ", is_ott_app_active));
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus: status[%d]", status));
    return status;
}

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppState
 *
 *  Description : Updates the current state of the given OTT App. It is then notified
 *                to the Provisioning Module.
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                ott_app_state - Current State of the OTT App. State can be Killed,
 *                                Kill in Progress, Active, Active in Progress,
 *                                Suspended, Suspend in Progress, etc..,
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPSetOTTAppState(_in_ const char* ott_app_name, _in_ uint32_t ott_app_state)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    msg_len     = 0u;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    if(NULL != ott_app_name)
    {
        msg_len += PREINTOTTAPPS_NAME_LENGTH_MAX;
        msg_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        stat = IPCUtil_SerializeString(&msg, ott_app_name);
        stat |= IPCUtil_SerializeUint32(&msg, ott_app_state);
        EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState: ott_app_name = [%s] state = [%d]", ott_app_name,ott_app_state));

        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_OTT_APP_STATE;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState:SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState: status[%d]", status));
    return status;

}

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetProvStatus
 *
 *  Description :.This API fetches the provision status from provision module
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                prov_status -  provision status
 *                prov_err_code -Provision code e.g. PP:0 for success
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetProvStatus(_in_ const char* ott_app_name, _out_ UBYTE* prov_status, _out_ UBYTE* prov_err_code)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    out_len     = 0u;
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    if( (ott_app_name != NULL) && (prov_err_code != NULL) )
    {
        out_len += PROVISION_ERROR_CODE_LEN_MAX;/*prov status string*/
        out_len += PROVISION_ERROR_CODE_LEN_MAX;/*prov error code*/
        IPCUtil_AllocateMessage(&msg, PREINTOTTAPPS_NAME_LENGTH_MAX, out_len);
        stat = IPCUtil_SerializeString(&msg, ott_app_name);

        if(SERIALIZE_OK == stat)
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus: app_name[%s]", ott_app_name));
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PROVISIONING_STATUS;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus:SERIALIZE_Failed value[%d]", stat));
        }

        /* Need to process data even during status error */
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeString(args, prov_status);
        args = IPCUtil_DeSerializeString(args, prov_err_code);
        IPCUtil_FreeMessage(&msg);
        EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus: prov status[%s] prov_err_code[%s] len[%d] ", prov_status,prov_err_code,strlen(prov_err_code)));
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus: status[%d]", status));
    return status;
}



