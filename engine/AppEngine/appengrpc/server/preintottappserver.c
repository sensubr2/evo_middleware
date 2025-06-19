/******************************************************************************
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
 *  File Name             : preintottappserver.c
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
 ****************************************************************************/
#include "type.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"
#include "appbase.h"
#include "preintottappserver.h"
#include "appengrpc.h"
#include "preintottapp.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)            EPGE_PREINTOTTAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
typedef struct _CACHE_SETTING
{
    uint32_t setting_map;
    BOOLEAN mute_status;
    UBYTE volume;
} CACHE_SETTING;

static CACHE_SETTING f_cache_setting = {0};

/*********************Static Variables ***************************************/

/*********************Static/Internal Functions *******************************/

/*********************External Functions Exposed******************************/

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPRegisterResetHandler_Stub
 *
 *  Description : Register Pre OTT Apps Reset Callback
 *
  *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPRegisterResetHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler_Stub : ENTER"));
    if (TRUE == reg)
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler_Stub: Register Reset Handler"));
        ENGAPIPREINTOTTAPPRegisterResetHandler(PREINTOTTAPPNotifyResetEvent);
    }
    else
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler_Stub: De-Registered Reset Handler"));
        ENGAPIPREINTOTTAPPDeRegisterResetHandler();
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler_Stub : Exit"));
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
 *  Function    : PREINTOTTAPPNotifyResetEvent
 *
 *  Description : Notify Pre OTT Apps Reset to Client
 *
 *  Parameters  : none
 *
 *  Returns     : none
 *****************************************************************************/
void PREINTOTTAPPNotifyResetEvent(void)
{
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};

    EPGE_DBG(("PREINTOTTAPPNotifyResetEvent : ENTER"));
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_PREINTOTTAPP_RESET);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToAllClients(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("PREINTOTTAPPNotifyResetEvent : Exit"));
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub
 *
 *  Description : Acknowledge OTTApps Reset Status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub(uint32_t msg_id,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
    STATUS api_status = ERROR;

    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub :ENTER "));

    api_status = ENGAPIPREINTOTTAPPAcknowledgeResetStatus();
    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub status = %d", api_status));
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub : Exit"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub
 *
 *  Description : Inititates settings notification to application
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status   = SERIALIZE_FAILURE;
    STATUS api_status      = ERROR;

    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub :ENTER"));

    api_status = ENGAPIPREINTOTTAPPEnableSettingsNotification();

    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub :Exit"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPApplySettings_Stub
 *
  *  Description : Caches the setting update value from the OTT application.
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPApplySettings_Stub(uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg)
{
    SETTING_TYPE setting_type = SETTING_TYPE_INVALID;
    STATUS status = OK;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&setting_type);
    EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings_Stub setting_type [%d]", setting_type));
    if (setting_type == SETTING_TYPE_VOLUME)
    {
        f_cache_setting.setting_map |= (1 << SETTING_TYPE_VOLUME);
        pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&f_cache_setting.volume);
        EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings_Stub f_cache_setting.volume [%d]", f_cache_setting.volume));
    }
    else if (setting_type == SETTING_TYPE_MUTE)
    {
        f_cache_setting.setting_map |= (1 << SETTING_TYPE_MUTE);
        pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&f_cache_setting.mute_status);
        EPGE_DBG(("ENGAPIPREINTOTTAPPApplySettings_Stub f_cache_setting.mute_status [%d]", f_cache_setting.mute_status));
    }
    else
    {
        status = ERROR;
    }

    APPENGRPC_FillReturnStatus(msg, status);
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings
 *
 *  Description : Applies the cached ott volume settings values
 *
 *  Parameters  : none
 *
 *  Returns     : none
 *****************************************************************************/
void ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings(void)
{
    STATUS status = ERROR;
    /* Apply if Volume is cached*/
    EPGE_DBG(("ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings cache_setting.setting_map [%d]" , f_cache_setting.setting_map));
    if (f_cache_setting.setting_map & (1 << SETTING_TYPE_VOLUME))
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings STORAGE_SetAudioVolumeToCore [%d]", f_cache_setting.volume));
        status = STORAGE_SetAudioVolumeToCore(f_cache_setting.volume, FALSE);
    }

    /* Apply if Mute is cached*/
    if (f_cache_setting.setting_map & (1 << SETTING_TYPE_MUTE))
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings ENGAPISystemSetMuteState [%d]" , f_cache_setting.mute_status));
        status = ENGAPISystemSetMuteState((BOOLEAN)f_cache_setting.mute_status, FALSE);
    }

    if(status !=OK)
    {
        EPGE_DBG(("Applying ott cache settings failed with return status %d  ",status));
    }
    f_cache_setting.volume = SETTING_TYPE_INVALID;
    f_cache_setting.mute_status = SETTING_TYPE_INVALID;
    f_cache_setting.setting_map = 0;
}

SYSTEM_STATUS ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    BOOLEAN                 is_allowed = FALSE;
    OTTAPP_DENIAL_REASON    reason = OTTAPP_DENIAL_REASON_NONE;
    UBYTE app_name[PREINTOTTAPPS_NAME_LENGTH_MAX] = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, app_name);

    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub: app_name[%s]", app_name));

    api_status = ENGAPIPREINTOTTAPPIsLaunchAllowed(&is_allowed, &reason, app_name);
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub: ENGAPIPREINTOTTAPPIsLaunchAllowed: "
        "api_status[%d] is_allowed[%d] reason[%d]", api_status, is_allowed, reason));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);
    msg_len += sizeof(OTTAPP_DENIAL_REASON);
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&is_allowed, sizeof(BOOLEAN));
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&reason, sizeof(OTTAPP_DENIAL_REASON));

    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub: status[%d]", status));
    return status;
}

SYSTEM_STATUS ENGAPIPREINTOTTAPPSendApplaunchFailureEvent_Stub(uint32_t msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    UBYTE event_details[PREINTOTTAPPS_APP_LAUNCH_FAILURE_EVENT_LENGTH_MAX] = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, event_details);
    EPGE_DBG(("SendApplaunchFailureEvent_Stub: event_details[%s]", event_details));

    api_status = ENGAPIPREINTOTTAPPSendApplaunchFailureEvent(event_details);

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DBG(("ENGAPIPREINTOTTAPPSendApplaunchFailureEvent_Stub: status[%d]", status));
    return status;

}

SYSTEM_STATUS ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    BOOLEAN                 is_allowed = FALSE;
    OTTAPP_DENIAL_REASON    reason = OTTAPP_DENIAL_REASON_NONE;
    UBYTE app_name[PREINTOTTAPPS_NAME_LENGTH_MAX] = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, app_name);

    EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub: app_name[%s]", app_name));

    api_status = ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed(&is_allowed, &reason, app_name);
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub: ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: "
        "api_status[%d] is_allowed[%d] reason[%d]", api_status, is_allowed, reason));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);
    msg_len += sizeof(OTTAPP_DENIAL_REASON);
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&is_allowed, sizeof(BOOLEAN));
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&reason, sizeof(OTTAPP_DENIAL_REASON));

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub: status[%d]", status));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub
 *
 *  Description : Invoke the Middleware API to set the OTT App active status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    UBYTE                   is_ott_app_active = FALSE;

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &is_ott_app_active);

    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub: is_ott_app_active[%d]", is_ott_app_active));

    api_status = ENGAPIPREINTOTTAPPSetOTTAppActiveStatus(is_ott_app_active);

    /**** Allocate memory for return status and pass to client ****/
    msg_len += IPCUtil_SizeofUint32();
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub: status[%d]", status));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppState_Stub
 *
 *  Description : Invoke the Middleware API to set the OTT App active status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPSetOTTAppState_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    BOOLEAN                 is_allowed = FALSE;
    PREINTOTTAPPS_APP_STATE state = 0;
    UBYTE app_name[PREINTOTTAPPS_NAME_LENGTH_MAX] = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, app_name);
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState_Stub: app_name[%s]", app_name));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&state);
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState_Stub state [%d]", state));

    api_status = ENGAPIPREINTOTTAPPSetOTTAppState(app_name,state);
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState_Stub: status api_status[%d]", api_status));

    /**** Allocate memory for return status and pass to client ****/
    msg_len += IPCUtil_SizeofUint32();
    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState_Stub: status[%d]", status));
    return status;
}

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetProvStatus
 *
 *  Description : Invoke the Middleware API to get provision status
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                prov_err_code -Provision code e.g. PP:0 for success
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetProvStatus_Stub(uint32_t msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    UBYTE prov_status[PROVISION_ERROR_CODE_LEN_MAX] = {0};
    UBYTE prov_err_code[PROVISION_ERROR_CODE_LEN_MAX] = {0};
    UBYTE app_name[PREINTOTTAPPS_NAME_LENGTH_MAX] = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, app_name);

    EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus_Stub: app_name[%s]", app_name));

    api_status = ENGAPIPREINTOTTAPPGetProvStatus(app_name,prov_status,prov_err_code);
    EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus_Stub: ENGAPIPREINTOTTAPPGetProvStatus: prov_status[%s]prov_err_code[%s]", prov_status,prov_err_code));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += PROVISION_ERROR_CODE_LEN_MAX;/*provision status*/
    msg_len += PROVISION_ERROR_CODE_LEN_MAX;/*provision err code*/
    EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeString(msg, (uint8_t *)prov_status);
    status |= IPCUtil_SerializeString(msg, (uint8_t *)prov_err_code);

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus_Stub: status[%d]", status));
    return status;
}


