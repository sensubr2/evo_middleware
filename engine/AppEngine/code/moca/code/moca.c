/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for MoCA Module
 *  File Name           :  moca.c
 *  Author              :  lshama
 *  Originated          :
 *
 *************************************************************************************/

/* ANSI includes */
#include "type.h"

#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include "appenglog.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* MoCA Specific headers*/
#include "moca_api.h"
#include "moca.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_MOCA_DBG(params)
#else
    #define EPGE_DBG(params) 
#endif

/*************************** Static Data **************************************/
/* Function pointer registered for UPM response call back */
static MOCA_EventListenerCb f_notify_moca_response = NULL;
static MOCA_HANDLE f_moca_event_handle = MOCA_HANDLE_INVALID;

/*******************  static functions declaration  ******************************/
static STATUS GetDefaultSettings(STORAGE_MOCA_SETTINGS *moca_settings,
                                           MOCA_PARAMS *moca_params,
                                           MOCA_CONFIG_PARAMS *moca_config);
static STATUS UpdateMocaSettings(MOCA_SETTINGS *moca_settings,
                                       MOCA_PARAMS *moca_params);
static STATUS UpdateStorageMocaSettings(MOCA_SETTINGS *moca_settings,
                                    STORAGE_MOCA_SETTINGS *storage_moca_settings);
static STATUS SetMocaConfigParams(MOCA_SETTINGS *moca_settings,
                                             MOCA_CONFIG_PARAMS *moca_config);
static void MOCAStatusCallback(_in_ MOCA_EVENT_HANDLER *moca_pld);
static void HandleMoCANetworkEvent(_in_ void* payload);
static STATUS ConvertMoCAStatusToStatus(_in_ MOCA_STATUS moca_status);


/***************************Global and static variables ************************/

/******************************************************************************/


/* Gets the MoCA Settings */
STATUS ENGAPIMoCAGetSettings(_out_ MOCA_SETTINGS *moca_settings)
{
    STATUS status = ERROR;
    STORAGE_MOCA_SETTINGS storage_moca_settings = {0};
    MOCA_PARAMS moca_params = {{0},0};

    if (NULL == moca_settings)
    {
        EPGE_ERROR_DBG(("ENGAPIMoCAGetSettings: Invalid input"));
        return status;
    }
    status = STORAGE_API_GetMOCASettings(&storage_moca_settings);
    if (OK == status)
    {
        moca_settings->bridge_status = storage_moca_settings.bridging_status;
        moca_settings->activation_status = storage_moca_settings.activation_status;
    }
    EPGE_DBG(("ENGAPIMoCAGetSettings: STORAGE_API_GetMOCASettings:"
                "status: %d bridge_status: %d activation_status: %d",
                status, moca_settings->bridge_status, moca_settings->activation_status));

    /*Read the MoCA FDCA parameters for overwriting only the changed values*/
    status = APIGetMoCAParameters(&moca_params);
    if (OK == status)
    {
        /* Currently encryption_mode is not stored in FDCA. So, password_length
           zero is assumed as encryption_mode disabled */
        moca_settings->encryption_mode = (moca_params.fdca.password_length == 0) ? \
                                         MOCA_ENCRYPTION_STATUS_DISABLED :
                                         MOCA_ENCRYPTION_STATUS_ENABLED;
        /* password_state will be invalid when password never set */
        moca_settings->password_state = (moca_params.is_password_valid == TRUE ) ? \
                                         MOCA_PASSWORD_VALID : MOCA_PASSWORD_INVALID;
        if (MOCA_PASSWORD_VALID == moca_settings->password_state)
        {
            /* password_length will be the exact length when password_state
               VALID else MOCA_PASSWORD_LENGTH_MAX will be used */
            moca_settings->password_length = (moca_params.fdca.password_length > 0) ? \
                                              moca_params.fdca.password_length :
                                              MOCA_PASSWORD_LENGTH_MAX;
            (void)memcpy_s(moca_settings->password,MOCA_PASSWORD_LENGTH_MAX,
                moca_params.fdca.password,
                moca_settings->password_length);
        }
    }
    EPGE_DBG(("ENGAPIMoCAGetSettings: status: %d encryption_mode: %d"
            "password_state: %d password_length: %d", status,
            moca_settings->encryption_mode, moca_settings->password_state,
            moca_settings->password_length));
    return status;
}


/* Sets the MoCA Settings */
STATUS ENGAPIMoCASetSettings(_in_ MOCA_SETTINGS moca_settings)
{
    STATUS status = ERROR;
    STORAGE_MOCA_SETTINGS storage_moca_settings = {0};
    MOCA_PARAMS moca_params = {{0},0};
    MOCA_CONFIG_PARAMS moca_config = {0};

    EPGE_ENTRY_DBG(("ENGAPIMoCASetSettings"));

    /* Read the value from storage since all masks might not be set */
    status = GetDefaultSettings(&storage_moca_settings, &moca_params, &moca_config);
    EPGE_DBG(("ENGAPIMoCASetSettings:GetDefaultSettings:status:%d",status));
    if (status != OK)
    {
        EPGE_ERROR_DBG(("ENGAPIMoCASetSettings:status:%d",status));
        return status;
    }

    status = SetMocaConfigParams(&moca_settings,&moca_config);
    EPGE_DBG(("ENGAPIMoCASetSettings:SetMocaConfigParams:status:%d",status));

    if (status == OK)
    {
        status = UpdateStorageMocaSettings(&moca_settings, &storage_moca_settings);
        EPGE_DBG(("ENGAPIMoCASetSettings:UpdateStorageMocaSettings:status:%d", status));

        status = UpdateMocaSettings(&moca_settings,&moca_params);
        EPGE_DBG(("ENGAPIMoCASetSettings:UpdateMocaSettings:status:%d",status));
    }
    
    EPGE_DBG(("ENGAPIMoCASetSettings:status:%d",status));
    EPGE_EXIT_DBG(("ENGAPIMoCASetSettings"));
    return status;
}



/* Gets the MoCA DeviceInfo  */
STATUS ENGAPIMoCAGetDeviceInfo(_out_ MOCA_DEVICE_INFO *dev_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetMoCADeviceInfo: "));
    if(NULL != dev_info)
    {
        status = MOCA_API_GetDeviceInfo(dev_info);
        EPGE_DBG(("ENGAPIGetMoCADeviceInfo: status: %d"
                  "\tmocaSupportedVersion:          %#x"
                  "\tHWVersion:                     %s"
                  "\tVendorID:                      %s"
                  "\tlof:                           %d"
                  "\tlink Status:                   %d\n",status,
                 dev_info->mocaSupportedVersion,dev_info->hwVersion,
                 dev_info->vendorID,dev_info->lof,dev_info->linkStatus));
    }
    
    EPGE_DBG(("ENGAPIGetMoCADeviceInfo: Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPIGetMoCADeviceInfo"));
    return status;
}


/* Gets the MoCA Interface info  */
STATUS ENGAPIMoCAGetInterfaceInfo(_out_ MOCA_INTERFACE_INFO *interface_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetMoCAInterfaceInfo: "));
    if(NULL != interface_info)
    {
        status = MOCA_API_GetInterfaceInfo(interface_info);
        EPGE_DBG(("ENGAPIGetMoCAInterfaceInfo: status: %d"
         "\tGuid:         :%#x:%#x:%#x:%#x:%#x:%#x:%#x:%#x"
         "\tisNC          :%d"
         "\tchannelFreq   :%d"
         "\tprivacyEnabled:%#x"
         "\ttxPktCnt      :%#x"
         "\trxPktCnt      :%#x"
         "\terrPktCnt     :%#x\n",status,
         interface_info->guid[0], interface_info->guid[1], interface_info->guid[2],
         interface_info->guid[3], interface_info->guid[4], interface_info->guid[5],
         interface_info->guid[6], interface_info->guid[7], interface_info->isNC, 
         interface_info->channelFreq, interface_info->privacyEnabled, interface_info->txPktCnt,
         interface_info->rxPktCnt, interface_info->errPktCnt));
    }
    EPGE_DBG(("ENGAPIMoCAGetInterfaceInfo: Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPIMoCAGetInterfaceInfo"));
    return status;
}


/* Gets the MoCA netowrk info  */
STATUS ENGAPIMoCAGetNetworkInfo(_out_ MOCA_NETWORK_INFO *network_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetMoCANetworkInfo: "));
    if(NULL != network_info)
    {
        status = MOCA_API_GetNetworkInfo(network_info);
        EPGE_DBG(("ENGAPIGetMoCANetworkInfo: status: %d"
         "\tversion:          %#x"
         "\tNCnodeID:         %#x"
         "\tnumConnectedNodes:%#x\n",status,
         network_info->networkVersion, network_info->ncNodeID, network_info->numConnectedNodes));
    }
    EPGE_DBG(("ENGAPIMoCAGetNetworkInfo: Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPIMoCAGetNetworkInfo"));
    return status;
}
/* Activate Moca */
STATUS ENGAPIMoCAActivate(void)
{
    STATUS status = ERROR;
    MOCA_SETTINGS moca_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIMoCAActivate"));

    status = MOCA_API_Activate();
    EPGE_DBG(("ENGAPIMoCAActivate: status:%d",status));

    if(status == MOCA_STATUS_OK)
    {
        moca_settings.moca_settings_mask = MOCA_SETTINGS_MASK_ACTIVATION_STATUS;
        moca_settings.activation_status = ACTIVATION_STATUS_ENABLED;
        status = ENGAPIMoCASetSettings(moca_settings);
        EPGE_DBG(("ENGAPIMoCAActivate: ENGAPIMoCASetSettings: status:%d",status));
    }
    EPGE_EXIT_DBG(("ENGAPIMoCAActivate"));
    return status;
}

STATUS ENGAPIMoCADeActivate(void)
{
    STATUS status = ERROR;
    MOCA_SETTINGS moca_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIMoCADeActivate"));

    status = MOCA_API_Disable();
    EPGE_DBG(("ENGAPIMoCADeActivate:status:%d",status));

    if(status == OK)
    {
        moca_settings.moca_settings_mask = MOCA_SETTINGS_MASK_ACTIVATION_STATUS;
        moca_settings.activation_status = ACTIVATION_STATUS_DISABLED;
        status = ENGAPIMoCASetSettings(moca_settings);
        EPGE_DBG(("ENGAPIMoCADeActivate: ENGAPIMoCASetSettings: status:%d",status));
    }
    EPGE_EXIT_DBG(("ENGAPIMoCADeActivate"));
    return status;
}

void ENGAPIMoCARegisterEventCallback(_in_ MOCA_EventListenerCb handler,_in_ ULONG mask)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMoCARegisterEventCallback()"));

    if(MOCA_HANDLE_INVALID != f_moca_event_handle)
    {
        f_notify_moca_response = handler;
        status = MOCA_API_UpdateEventHandlerMask(f_moca_event_handle,(MOCA_DEFAULT_EVENT_MASK|mask));
    }
    EPGE_DBG(("ENGAPIMoCARegisterEventCallback() <handler =0x%x f_moca_event_handle:%#x status:%d,mask:%#x>", 
              handler,f_moca_event_handle,status,mask));
    EPGE_EXIT_DBG(("ENGAPIMoCARegisterEventCallback()"));
}

/* MoCA_Init: MoCA Activation based on the activation_status persisted from previous MoCA settings */
void MoCA_Init(void)
{
    STATUS status = ERROR;
    MOCA_SETTINGS moca_settings = {0};

#ifndef MOCA_FDCA_NOT_SUPPORTED

    status = ENGAPIMoCAGetSettings(&moca_settings);
    EPGE_DBG(("MoCA_Init: ENGAPIMoCAGetSettings: status: %d", status));

    if(OK == status)
    {
        /* Enable the required settings by setting the appropriate MASKs */
        moca_settings.moca_settings_mask = MOCA_SETTINGS_MASK_BRIDGE_STATUS | 
                                        MOCA_SETTINGS_MASK_ENCRYPTION_STATUS;

        /* Update the Password mask only if MOCA_ENCRYPTION_STATUS_ENABLED*/
        if(moca_settings.encryption_mode == MOCA_ENCRYPTION_STATUS_ENABLED)
        {
            moca_settings.moca_settings_mask |= MOCA_SETTINGS_MASK_PASSWORD; 
        }

        /*MoCA helper module has to be always configured with relavant settings */
        status = ENGAPIMoCASetSettings(moca_settings);
        EPGE_DBG(("MoCA_Init: ENGAPIMoCASetSettings: status:%d", status));
#endif

        /*MoCA Event registration */
        f_moca_event_handle = MOCA_API_RegisterEventHandler(MOCAStatusCallback,MOCA_DEFAULT_EVENT_MASK);

        if(MOCA_HANDLE_INVALID == f_moca_event_handle)
        {
            EPGE_ERROR_DBG(("MoCA_Init: MOCA_API_RegisterEventHandler Failed"));
        }
#ifndef MOCA_FDCA_NOT_SUPPORTED
        if((OK == status)&&(moca_settings.activation_status == ACTIVATION_STATUS_ENABLED))
#endif
        {
            status = ENGAPIMoCAActivate();
            EPGE_DBG(("MoCA_Init: ENGAPIMoCAActivate: status:%d", status));
        }
#ifndef MOCA_FDCA_NOT_SUPPORTED
    }
#endif

}



/*Resets the MoCA Network*/
STATUS ENGAPIMoCAResetNetwork(void)
{
    STATUS status = ERROR;
    MOCA_STATUS moca_status = MOCA_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMoCAResetNetwork()"));

    moca_status = MOCA_API_Reset();
    status = ConvertMoCAStatusToStatus(moca_status);

    EPGE_DBG(("ENGAPIMoCAResetNetwork: status = %u moca_status:%#x", status,moca_status));
    EPGE_EXIT_DBG(("ENGAPIMoCAResetNetwork()"));
    return status;
}

/* This function converts MOCA STATUS to engine status */
static STATUS ConvertMoCAStatusToStatus(_in_ MOCA_STATUS moca_status)
{
    STATUS status = ERROR;
    switch(moca_status)
    {
        case MOCA_STATUS_OK:
        {
            status = OK;
        }
        break;
        default:
        {
            status = ERROR;
        }
        break;
    }
    return status;
}
static void HandleMoCANetworkEvent(_in_ void *payload)
{
    MOCA_EVENT_HANDLER *moca_ev_pl = (MOCA_EVENT_HANDLER *)payload;
    MOCA_PARAMS moca_params = {{0},0};
    STATUS status = ERROR;
    ULONG lof = 0;

    if (NULL == moca_ev_pl)
    {
        EPGE_ERROR_DBG(("HandleMoCANetworkEvent: Null payload data"));
        return;
    }

    EPGE_DBG(("HandleMoCANetworkEvent:Received Event: %#x f_notify_moca_response:%#x",
                                moca_ev_pl->event,f_notify_moca_response));
    switch(moca_ev_pl->event)
    {
        case MOCA_EVENT_NODE_JOINED:
        {
            SYSTEM_ToggleFrontPanelLED(FEATURE_ID_MOCA,MOCA_EVENT_NODE_JOINED);
            if(0 != moca_ev_pl->payload.joinedEvent.frequency)
            {
                lof = moca_ev_pl->payload.joinedEvent.frequency;
                status = APIGetMoCAParameters(&moca_params);
                EPGE_DBG(("HandleMoCANetworkEvent:APIGetMoCAParameters:"
                          "FDCA LOF:%#x and received LOF:%#x status:%d",
                          moca_params.fdca.lof,lof,status));
                if ((status == OK) && (moca_params.fdca.lof != lof))
                {
                    moca_params.fdca.lof = lof;
                    status = APISetMoCAParameters(&moca_params);
                    EPGE_DBG(("HandleMoCANetworkEvent:APISetMoCAParameters:status:%d",status));
                }
            }
        }
        /* Fall through to post all events to EPG . Hence no break */
        case MOCA_EVENT_NODE_DROPPED:
            if(moca_ev_pl->event == MOCA_EVENT_NODE_DROPPED)
                {
                    SYSTEM_ToggleFrontPanelLED(FEATURE_ID_MOCA,MOCA_EVENT_NODE_DROPPED);
                }
        case MOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
        case MOCA_EVENT_NETWORK_NC_HANDOFF:
        case MOCA_EVENT_NETWORK_RESET:
        case MOCA_EVENT_RESET_FAILED:
        case MOCA_EVENT_ADMISSION_FAILED_PWD:
        case MOCA_EVENT_ADMISSION_FAILED_TURBO:
        case MOCA_EVENT_SEARCH_FAILED:
        case MOCA_EVENT_L2ME_SUCCESS:
        case MOCA_EVENT_L2ME_FAILED:
        case MOCA_EVENT_POWER_STATE_UP:
        case MOCA_EVENT_POWER_STATE_DOWN:
        case MOCA_EVENT_POWER_STATE_WAKEUP:
        case MOCA_EVENT_POWER_STATE_FAIL:
        /* MOCA Manager Defined Events*/
        case MOCA_EVENT_APP_SET_PARAMS_FAILED:
        case MOCA_EVENT_APP_NW_RESET_FAILED:
        case MOCA_EVENT_APP_ACTIVATE_FAILED:
        case MOCA_EVENT_APP_DISABLE_FAILED:
        case MOCA_EVENT_APP_ENABLE_FAILED:
        {
            /* Notify if listener is registered */
            if (NULL != f_notify_moca_response)
            {
                f_notify_moca_response(moca_ev_pl->event,&moca_ev_pl->payload);
                EPGE_DBG(("HandleMoCANetworkEvent: Notified response data"));
            }
        }
        break;
    }
}

void MoCA_Handler(_in_ ULONG event,_in_ void *payload)
{
    switch (event)
    {
        case AP_EV_MISC_MOCA_NETWORK_EVENT_NOTIFY:
        {
            HandleMoCANetworkEvent(payload);
        }
        break;

        default:
            EPGE_DBG(("MOCA_Handler: invalid event received"));
        break;
    }
}

static void MOCAStatusCallback(_in_ MOCA_EVENT_HANDLER *moca_pld)
{
    STATUS status = ERROR;

    EPGE_DBG(("MOCAStatusCallback"));
    if (NULL == moca_pld)
    {
        EPGE_ERROR_DBG(("MOCAStatusCallback: NULL data"));
        return;
    }

    status = APISendSelfEvent(AP_EV_MISC_MOCA_NETWORK_EVENT_NOTIFY,
        (void *)moca_pld, sizeof(MOCA_EVENT_HANDLER));

    EPGE_DBG(("MOCAStatusCallback: Self notify status[%d]", status));

}

static STATUS GetDefaultSettings(STORAGE_MOCA_SETTINGS *storage_moca_settings,
                    MOCA_PARAMS *moca_params,
                    MOCA_CONFIG_PARAMS *moca_config)
{
    STATUS status = ERROR;

    status = STORAGE_API_GetMOCASettings(storage_moca_settings);
    EPGE_DBG(("GetDefaultSettings:STORAGE_API_GetMOCASettings:status:%d",status));

    if (status == OK)
    {
        status = APIGetMoCAParameters(moca_params);
        EPGE_DBG(("GetDefaultSettings:APIGetMoCAParameters:status:%d",status));

        if (status == OK)
        {
            moca_config->bridge_status = storage_moca_settings->bridging_status;
            moca_config->frequency = moca_params->fdca.frequency;
            moca_config->lof = moca_params->fdca.lof;
            moca_config->password_length = moca_params->fdca.password_length;
            (void)memcpy_s(moca_config->password,MOCA_PASSWORD_LENGTH_MAX,
                moca_params->fdca.password,
                moca_params->fdca.password_length);
            EPGE_DBG(("GetDefaultSettings:bridge_status:%d frequency:%d lof:%d"
                    "password_length:%d", moca_config->bridge_status,
                    moca_config->frequency,
                    moca_config->lof,moca_config->password_length));
        }
    }

    EPGE_DBG(("GetDefaultSettings:status:%d",status));
    return status;
}

static STATUS UpdateStorageMocaSettings(MOCA_SETTINGS *moca_settings,
                    STORAGE_MOCA_SETTINGS *storage_moca_settings)
{
    STATUS status = OK;
    BOOLEAN storage_updated = FALSE;

    if (MOCA_SETTINGS_MASK_BRIDGE_STATUS & moca_settings->moca_settings_mask)
    {
        storage_moca_settings->bridging_status = moca_settings->bridge_status;
        storage_updated = TRUE;
    }
    if (MOCA_SETTINGS_MASK_ACTIVATION_STATUS & moca_settings->moca_settings_mask)
    {
        storage_moca_settings->activation_status = moca_settings->activation_status;
        storage_updated = TRUE;
    }
    EPGE_DBG(("UpdateStorageMocaSettings: MASK %d activation_status %d, bridge_status %d storage_updated %d",
            moca_settings->moca_settings_mask, storage_moca_settings->activation_status,
            storage_moca_settings->bridging_status, storage_updated));

    if(storage_updated == TRUE)
    {
        status = STORAGE_API_PutMOCASettings(storage_moca_settings);
    }
    EPGE_DBG(("STORAGE_API_PutMOCASettings:bridging_status:%d activation_status:%d status:%d",
            storage_moca_settings->bridging_status, storage_moca_settings->activation_status, status));

    return status;
}

static STATUS UpdateMocaSettings(MOCA_SETTINGS *moca_settings,
                    MOCA_PARAMS *moca_params)
{
    STATUS status = OK;
    BOOLEAN moca_params_updated = FALSE;

    if ((moca_settings->moca_settings_mask & MOCA_SETTINGS_MASK_ENCRYPTION_STATUS)
        == MOCA_SETTINGS_MASK_ENCRYPTION_STATUS)
    {
        /* Currently encryption_mode is not stored in FDCA. So,
            password_length zero is assumed as encryption_mode disabled */
        if (moca_settings->encryption_mode == MOCA_ENCRYPTION_STATUS_DISABLED)
        {
            moca_params->fdca.password_length = 0;
            moca_params_updated = TRUE;
            EPGE_DBG(("UpdateMocaSettings:MOCA_ENCRYPTION_STATUS_DISABLED"
                    " moca_params->fdca.password_length:%d", moca_params->fdca.password_length));
        }
        else
        {
            moca_params->fdca.password_length = moca_settings->password_length;
            moca_params_updated = TRUE;
            EPGE_DBG(("UpdateMocaSettings:MOCA_ENCRYPTION_STATUS_ENABLED"
                    " moca_params->fdca.password_length:%d", moca_params->fdca.password_length));
        }
    }
    if ((moca_settings->moca_settings_mask & MOCA_SETTINGS_MASK_PASSWORD) ==
            MOCA_SETTINGS_MASK_PASSWORD)
    {
        (void)memcpy_s(moca_params->fdca.password,MOCA_PASSWORD_LENGTH_MAX,
            moca_settings->password,
            moca_settings->password_length);
        moca_params_updated = TRUE;
        EPGE_DBG(("UpdateMocaSettings:MOCA_SETTINGS_PASSWORD_MASK set"));
    }

    if(moca_params_updated == TRUE)
    {
        status = APISetMoCAParameters(moca_params);
    }
    EPGE_DBG(("UpdateMocaSettings:status:%d",status));

    return status;
}

static STATUS SetMocaConfigParams(MOCA_SETTINGS *moca_settings,
                    MOCA_CONFIG_PARAMS *moca_config)
{
    STATUS status = OK;
    BOOLEAN config_params_updated = FALSE;

    if((moca_settings->moca_settings_mask & MOCA_SETTINGS_MASK_BRIDGE_STATUS)
            == MOCA_SETTINGS_MASK_BRIDGE_STATUS)
    {
        moca_config->bridge_status = moca_settings->bridge_status;
        config_params_updated = TRUE;
        EPGE_DBG(("SetMocaConfigParams:MOCA_SETTINGS_MASK_BRIDGE_STATUS set"
                " moca_config->bridge_status:%d", moca_config->bridge_status));
    }
    if ((moca_settings->moca_settings_mask & MOCA_SETTINGS_MASK_ENCRYPTION_STATUS)
            == MOCA_SETTINGS_MASK_ENCRYPTION_STATUS)
    {
        /* Currently encryption_mode is not stored in FDCA. So,
            password_length zero is assumed as encryption_mode disabled */
        if (moca_settings->encryption_mode == MOCA_ENCRYPTION_STATUS_DISABLED)
        {
            moca_config->password_length = 0;
            config_params_updated = TRUE;
            EPGE_DBG(("SetMocaConfigParams:MOCA_ENCRYPTION_STATUS_DISABLED"
                    " moca_config->password_length:%d", moca_config->password_length));
        }
        else
        {
            moca_config->password_length = moca_settings->password_length;
            config_params_updated = TRUE;
            EPGE_DBG(("SetMocaConfigParams:MOCA_ENCRYPTION_STATUS_ENABLED"
                    " moca_config->password_length:%d", moca_config->password_length));
        }
    }
    if ((moca_settings->moca_settings_mask & MOCA_SETTINGS_MASK_PASSWORD) ==
            MOCA_SETTINGS_MASK_PASSWORD)
    {
        (void)memcpy_s(moca_config->password,MOCA_PASSWORD_LENGTH_MAX,
            moca_settings->password,
            moca_settings->password_length);
        config_params_updated = TRUE;
        EPGE_DBG(("SetMocaConfigParams:MOCA_SETTINGS_PASSWORD_MASK set"));
    }

    if(config_params_updated == TRUE)
    {
        status = MOCA_API_SetConfigParams(moca_config);
    }
    EPGE_DBG(("MOCA_API_SetConfigParams:status:%d", status));
    return status;
}

/*Resets the MoCA Settings stored in FDCA on Restoring the Factory defaults*/
STATUS MoCA_ResetSettings(void)
{
    STATUS status = ERROR;
    MOCA_PARAMS moca_params = {{0},0};
    MOCA_CONFIG_PARAMS moca_def_config = {0};

    status = MOCA_API_GetDefaultConfig(&moca_def_config);
    EPGE_DBG(("MoCA_ResetSettings: MOCA_API_GetDefaultConfig status = %u", status));

    /*First set the default configs from the MoCA helper */
    moca_params.fdca.frequency = moca_def_config.frequency;
    moca_params.fdca.lof = moca_def_config.lof;
    moca_params.fdca.password_length = moca_def_config.password_length;
    (void)memcpy_s(moca_params.fdca.password,
                   moca_params.fdca.password_length,
                   moca_def_config.password,
                   moca_def_config.password_length);


    status = APISetMoCAParameters(&moca_params);
    EPGE_DBG(("MoCA_ResetSettings: APISetMoCAParameters status = %u", status));

    /*Depending on the password_status set in default config of moca.cfg, set the Password length */
    /*Since there is no separate filed in FDCA for password_status, we are re-using the Password_length */
    /*To set MOCA_PASSWORD_DISABLED make FDCA password_length = 0  */
    if(moca_def_config.password_status == MOCA_ENCRYPTION_STATUS_DISABLED)
    {
        moca_params.fdca.password_length = 0;
        status = APISetMoCAParameters(&moca_params);
        EPGE_DBG(("MoCA_ResetSettings: APISetMoCAParameters status = %u", status));
    }

    return status;
}


