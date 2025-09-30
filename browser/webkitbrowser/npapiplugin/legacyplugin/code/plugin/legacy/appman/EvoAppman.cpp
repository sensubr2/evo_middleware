/*****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Appman plugin
*  File Name           :  EvoAppman.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifdef FEATURE_OVERLAY_APP
#define WK_DBG_LEVEL 3
#include <string.h>
extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "appmgr.h"
#include "apievent.h"
#include "apiscrmn.h"
#include "apidld.h"
#include "api_dvci.h"
#include "apicagen.h"
#include "appams.h"
#include "apigfx.h"
#include "api_ieng.h"
#include "davinciapi.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apicontext.h"
#include "apiprov.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "memcfg.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"
#include "wkstrutil.h"
#include "wkdebug.h"
#include "wkevent.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoAppman.h"
#include "EvoApplication.h"
#include "EvoMasterApplication.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_APP_MGR_DBG(x)

typedef enum _APPMGR_EVENT_
{
    APPLICATION_STATE_CHANGE,
    APPLICATION_RECIEVE_MSG
} APPMGR_EVENT;

// ************Scriptable properties of our scriptable object *************************
// one identifier per property
enum
{
    PropID_ON_APPLICATION_STATE_CHANGE,
    PropID_ON_RECEIVE_MESSAGE,
    PropID_APPLICATION_STATE_ACTIVE_FOCUSSED,
    PropID_APPLICATION_STATE_ACTIVE_UNFOCUSSED,
    PropID_APPLICATION_STATE_HIDDEN,
    PropID_APPLICATION_STATE_STOPPED,
    NUM_PROPERTY_IDENTIFIERS
};

typedef enum APPLICATION_STATE_
{
    APPLICATION_STATE_ACTIVE_FOCUSSED,
    APPLICATION_STATE_ACTIVE_UNFOCUSSED,
    APPLICATION_STATE_HIDDEN,
    APPLICATION_STATE_STOPPED
} APPLICATION_STATE;

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_GETMASTERAPPLICATION,
    METHODID_GETAPPLICATION,
    METHODID_SENDOFFLINEMESSAGE,
    METHODID_READOFFLINEMESSAGE,
    METHODID_DELETEOFFLINEMESSAGE,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginPropertyIdentifiers[NUM_PROPERTY_IDENTIFIERS];

static const NPUTF8 *f_pluginPropertyIdentifierNames[NUM_PROPERTY_IDENTIFIERS] = {
    "onApplicationStateChange",
    "onReceiveMessage",
    "APPLICATION_STATE_ACTIVE_FOCUSSED",
    "APPLICATION_STATE_ACTIVE_UNFOCUSSED",
    "APPLICATION_STATE_HIDDEN",
    "APPLICATION_STATE_STOPPED"
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getMasterApp",
    "getApplication",
    "sendOfflineMessage",
    "readOfflineMessage",
    "deleteOfflineMessage"
};

static STATUS HandleAppMgrStateChange(void* userData, APPMGR_APPLICATION_HANDLE app_handle,
    APPMGR_OVERLAY_APP_STATE app_state);
static STATUS HandleAppMgrMsgNotify(void* userData, APPMGR_APP_MESSAGE_DATA* msg_data);

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoAppman, _npclass);

NPObject* EvoAppman::Allocate(NPP npp, NPClass *aClass)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return (new EvoAppman());
}

EvoAppman::EvoAppman()
    : m_appMgrStateCb(0)
    , m_appmgrMsgCb(0)
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;

    if (!s_identifiersInitialized){
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_pluginPropertyIdentifierNames,
                        NUM_PROPERTY_IDENTIFIERS, f_pluginPropertyIdentifiers);
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                        NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoAppman::~EvoAppman()
{
    WK_ENTRY_DBG();
    //Unregister Callback
    if (m_appMgrStateCb) {
        NPN_ReleaseLegacyObject(m_appMgrStateCb);
        m_appMgrStateCb = 0;
    }
    if (m_appmgrMsgCb) {
        NPN_ReleaseLegacyObject(m_appmgrMsgCb);
        m_appmgrMsgCb = 0;
    }

    if (m_app) {
        NPN_ReleaseLegacyObject(m_app);
        m_app = 0;
    }

    WKEVENT_SetAppMgrStateChangeCallback(reinterpret_cast<void*>(getId()), NULL);
    WKEVENT_SetAppMgrMessageNotify(reinterpret_cast<void*>(getId()), NULL);

    WK_EXIT_DBG();
}

bool EvoAppman::hasProperty(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_PROPERTY_IDENTIFIERS : [%d] ",NUM_PROPERTY_IDENTIFIERS));

    for (int idx = 0; idx < NUM_PROPERTY_IDENTIFIERS; idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }

    if (retValue == false)
        WK_ERROR_DBG(("No match return false"));

    WK_EXIT_DBG();
    return retValue;
}

bool EvoAppman::getProperty(NPIdentifier name, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginPropertyIdentifiers[PropID_APPLICATION_STATE_ACTIVE_FOCUSSED]) {
        WK_DBG(("PropID_APPLICATION_STATE_ACTIVE_FOCUSSED "));
        INT32_TO_NPVARIANT(APPLICATION_STATE_ACTIVE_FOCUSSED, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_APPLICATION_STATE_ACTIVE_UNFOCUSSED]) {
        WK_DBG(("PropID_APPLICATION_STATE_ACTIVE_UNFOCUSSED "));
        INT32_TO_NPVARIANT(APPLICATION_STATE_ACTIVE_UNFOCUSSED, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_APPLICATION_STATE_HIDDEN]) {
        WK_DBG(("PropID_APPLICATION_STATE_HIDDEN "));
        INT32_TO_NPVARIANT(APPLICATION_STATE_HIDDEN, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_APPLICATION_STATE_STOPPED]) {
        WK_DBG(("PropID_APPLICATION_STATE_STOPPED "));
        INT32_TO_NPVARIANT(APPLICATION_STATE_STOPPED, *result);
        retValue = true;
    } else {
        WK_DBG(("Not matched"));
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoAppman::setProperty(NPIdentifier name, const NPVariant* variant)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginPropertyIdentifiers[PropID_ON_APPLICATION_STATE_CHANGE]) {
        WK_DBG(("PropID_ON_APPLICATION_STATE_CHANGE"));
        if (NPVARIANT_IS_OBJECT(*variant)) {
            m_appMgrStateCb = NPVARIANT_TO_OBJECT(*variant);
            NPN_RetainLegacyObject(m_appMgrStateCb);
            WKEVENT_SetAppMgrStateChangeCallback(reinterpret_cast<void*>(getId()), HandleAppMgrStateChange);
            retValue = true;
        } else if (NPVARIANT_IS_NULL(*variant)) {
            WKEVENT_SetAppMgrStateChangeCallback(reinterpret_cast<void*>(getId()), NULL);
            retValue = true;
        } else {
            WK_ERROR_DBG(("Invalid Parameter"));
            retValue = false;
        }
    } else if (name == f_pluginPropertyIdentifiers[PropID_ON_RECEIVE_MESSAGE]) {
        WK_DBG(("PropID_ON_RECEIVE_MESSAGE"));
        if (NPVARIANT_IS_OBJECT(*variant)) {
            m_appmgrMsgCb = NPVARIANT_TO_OBJECT(*variant);
            NPN_RetainLegacyObject(m_appmgrMsgCb);
            WKEVENT_SetAppMgrMessageNotify(reinterpret_cast<void*>(getId()), HandleAppMgrMsgNotify);
            retValue = true;
        } else if (NPVARIANT_IS_NULL(*variant)) {
            WKEVENT_SetAppMgrMessageNotify(reinterpret_cast<void*>(getId()), NULL);
            retValue = true;
        } else {
            WK_ERROR_DBG(("Invalid Parameter"));
            retValue = false;
        }
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoAppman::hasMethod(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }
    if (retValue == false)
        WK_ERROR_DBG(("No match Return false"));

    WK_EXIT_DBG();
    return retValue;
}

bool EvoAppman::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_GETMASTERAPPLICATION])
        retValue = getMasterApp(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETAPPLICATION])
        retValue = getApplication(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SENDOFFLINEMESSAGE])
        retValue = sendOfflineMessage(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_READOFFLINEMESSAGE])
        retValue = readOfflineMessage(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_DELETEOFFLINEMESSAGE])
        retValue = deleteOfflineMessage(args, argCount, result);
    else
        retValue = false;

    WK_EXIT_DBG();
    return retValue;
}

bool EvoAppman::getMasterApp(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    /* Storing the (default app handle + 1) in user object as identification.
    Incrementing by 1 as app handle has 0 as the valid value */

    m_app = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoMasterApplication::_npclass);
    if (m_app) {
        retValue = true;
    }

    OBJECT_TO_NPVARIANT(m_app, *result);

    WK_EXIT_DBG();

    return retValue;
}

bool EvoAppman::getApplication(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    m_app = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoApplication::_npclass);
    if (m_app) {
        retValue = true;
    }

    OBJECT_TO_NPVARIANT(m_app, *result);

    WK_EXIT_DBG();
    return retValue;
}

bool EvoAppman::sendOfflineMessage(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    NPPString providerId = {0},
              appId = {0},
              messageId = {0},
              message = {0};
    OFFLINE_MSG_HEADER offlineMessageHeader;
    USHORT      messageIdLength = 0;
    USHORT      providerIdLength = 0;
    USHORT      appIdLength = 0;
    USHORT      messageLength = 0;
    UBYTE *payload = NULL;
    USHORT msgIds[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    USHORT numMsgs = 0;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((argCount == 4) && (args != NULL)){

        if (NPVARIANT_IS_STRING(args[0]) && NPVARIANT_IS_STRING(args[1])
            && NPVARIANT_IS_STRING(args[2]) && NPVARIANT_IS_STRING(args[3])) {
            ConvertNPVariantToCString(&args[2], &messageId);
            messageIdLength = messageId.UTF8Length;

            if (((messageIdLength - 1) > 0)
                    && (MAX_NAME_STR_LEN >= messageIdLength)) {
                ConvertNPVariantToCString(&args[0], &providerId);
                providerIdLength = providerId.UTF8Length;

                if ((providerIdLength - 1) > 0) {
                    ConvertNPVariantToCString(&args[1], &appId);
                    appIdLength = appId.UTF8Length;

                    if (((appIdLength - 1) > 0)
                        && (MAX_NAME_STR_LEN >= (providerIdLength + appIdLength))) {
                        ConvertNPVariantToCString(&args[3], &message);
                        messageLength = message.UTF8Length;

                        if ((messageLength - 1) > 0) {
                            status = WKSTRUTIL_APIStrnCpy(offlineMessageHeader.msg_name,
                                reinterpret_cast<const UBYTE*>(messageId.UTF8Characters), messageIdLength);

                            if (OK == status) {
                                status = WKSTRUTIL_APIStrnCpy(offlineMessageHeader.receiver_app_name,
                                    reinterpret_cast<const UBYTE*>(providerId.UTF8Characters), providerIdLength);
                            }

                            if (OK == status) {
                                status = WKSTRUTIL_APIStrCat(offlineMessageHeader.receiver_app_name,
                                    reinterpret_cast<const UBYTE*>("_"));
                            }

                            if (OK == status) {
                                status = WKSTRUTIL_APIStrCat(offlineMessageHeader.receiver_app_name,
                                    reinterpret_cast<const UBYTE*>(appId.UTF8Characters));
                            }

                            if (OK == status) {
                                offlineMessageHeader.msg_priority = MSG_PRIORITY_LOW;
                                offlineMessageHeader.msg_size = messageLength;
                                offlineMessageHeader.sender_data_size = messageLength;

                                WK_DBG(("Allocating memory of size : [%d]", messageLength));
                                payload = static_cast<UBYTE*>(NPN_MemAlloc(messageLength));

                                if (payload != NULL) {
                                    status = WKSTRUTIL_APIStrnCpy(payload,
                                        reinterpret_cast<const UBYTE*>(message.UTF8Characters), messageLength);

                                    if (OK == status) {
                                        status = APIReadOfflineMessagesWithNames(MESSAGE_NAME,
                                            offlineMessageHeader.msg_name, &(msgIds[0]), &numMsgs);

                                        if (numMsgs > 0) {
                                            WK_DBG(("replace the message"));
                                            status = APIResetHeader(msgIds[0], &offlineMessageHeader);

                                            if (OK == status){
                                                status = APIResetPayload(msgIds[0], payload, messageLength);
                                            }
                                        } else {
                                            WK_DBG(("send the new message"));
                                            status = APISendOfflineMessage(&offlineMessageHeader, payload);
                                            WK_DBG(("APISendOfflineMessage : status [%d]", status));
                                        }
                                    }
                                    NPN_MemFree(payload);
                                } else {
                                    status = ERROR;
                                    WK_ERROR_DBG(("Failed to allocate memory for payload"));
                                }
                            } else {
                                WK_ERROR_DBG(("APIStrCat failed"));
                            }
                        } else {
                            WK_ERROR_DBG(("message invalid"));
                        }
                    } else {
                        WK_ERROR_DBG(("appId invalid"));
                    }
                } else {
                    WK_ERROR_DBG(("providerId invalid"));
                }
            } else {
                WK_ERROR_DBG(("messageId invalid"));
            }
        } else {
            WK_ERROR_DBG(("invalid argument expecting string"));
        }
    } else {
        WK_ERROR_DBG(("invalid number of argument"));
    }

    if (providerId.UTF8Characters)
        NPN_MemFree(providerId.UTF8Characters);
    if (appId.UTF8Characters)
        NPN_MemFree(appId.UTF8Characters);
    if (messageId.UTF8Characters)
        NPN_MemFree(messageId.UTF8Characters);
    if (message.UTF8Characters)
        NPN_MemFree(message.UTF8Characters);

    if (result != NULL) {
        retValue = true;
        if (OK == status) {
            INT32_TO_NPVARIANT(0, *result);
        } else {
            INT32_TO_NPVARIANT(-1, *result);
        }
    } else {
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoAppman::readOfflineMessage(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS      status          = ERROR;
    NPPString messageId = {0};
    USHORT msgIds[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    UBYTE msgName[MAX_NAME_STR_LEN];
    USHORT messageIdLength = 0;
    USHORT numMsgs = 0;
    UBYTE *payload = NULL;
    ULONG payloadSize = 0;
    ULONG senderDataSize = 0;
    OFFLINE_MSG_HEADER offlineMessageHeader;
    bool isCoverted;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((argCount == 1) && (args != NULL)) {

        if (NPVARIANT_IS_STRING(args[0])) {
            ConvertNPVariantToCString(&args[0], &messageId);
            messageIdLength = messageId.UTF8Length;

            if (((messageIdLength - 1) > 0)
                    && (MAX_NAME_STR_LEN >= messageIdLength)) {
                status = WKSTRUTIL_APIStrnCpy(msgName,
                reinterpret_cast<const UBYTE*>(messageId.UTF8Characters), messageIdLength);
            } else {
                status = ERROR;
            }

            if (OK == status) {
                status = APIReadOfflineMessagesWithNames(MESSAGE_NAME, msgName, &(msgIds[0]), &numMsgs);
                WK_DBG(("APIReadOfflineMessagesWithNames : status [%d]", status));

                if ((OK == status) && (numMsgs > 0)) {
                    APIGetMsgPayloadSize(msgIds[0], &payloadSize);

                    if (payloadSize > 0) {
                        WK_DBG(("Allocating memory of size : [%d]",payloadSize));
                        payload = static_cast<UBYTE *>(NPN_MemAlloc(payloadSize));

                        if (payload == NULL) {
                            status = ERROR;
                            WK_ERROR_DBG(("Failed to allocate memory for payload"));
                        }
                    } else {
                        status = ERROR;
                        WK_ERROR_DBG(("payloadSize is 0"));
                    }
                    APIGetClientAdditionalHeaderData(msgIds[0], &senderDataSize);

                    if (senderDataSize > 0) {
                        WK_DBG(("Allocating memory of size : [%d]", senderDataSize));
                        offlineMessageHeader.sender_data = static_cast<UBYTE *>(NPN_MemAlloc(senderDataSize));

                        if (offlineMessageHeader.sender_data == NULL) {
                            status = ERROR;
                            WK_ERROR_DBG(("Failed to allocate memory for sender data"));
                        }
                    }

                    if (OK == status) {
                        status = APIReadOfflineMessage(msgIds[0], payload, &offlineMessageHeader);
                        WK_DBG(("APIReadOfflineMessage : status [%d]", status));

                        if ((OK == status) && (result != NULL)) {
                            WK_DBG (("payload = %s", payload));
                            payload[payloadSize - 1] = '\0';
                            isCoverted = ConvertStringNToNPVariant(payload, payloadSize, result);
                                retValue = true;
                            if (!isCoverted) {
                                WK_ERROR_DBG(("Conversion failed"));
                            }
                        }
                    }

                    if (payload != NULL) {
                        NPN_MemFree(payload);
                    }

                    if (offlineMessageHeader.sender_data != NULL) {
                        NPN_MemFree(offlineMessageHeader.sender_data);
                    }
                } else {
                    WK_ERROR_DBG(("The message doesn't exist"));
                    status = ERROR;
                }
            } else {
                WK_ERROR_DBG(("WKSTRUTIL_APIStrnCpy failed"));
            }
        } else {
            WK_ERROR_DBG(("Invalid argument Expecting String"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Number of argument"));
    }

    if ((OK != status) && (result != NULL)) {
        NULL_TO_NPVARIANT(*result);
        retValue = true;
    }

    if (messageId.UTF8Characters)
        NPN_MemFree(messageId.UTF8Characters);

    WK_EXIT_DBG();

    return retValue;
}

bool EvoAppman::deleteOfflineMessage(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS  status              = ERROR;
    NPPString messageId        = {0};
    USHORT msgIds[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    UBYTE msgName[MAX_NAME_STR_LEN];
    USHORT messageIdLength    = 0;
    USHORT numMsgs             = 0;
    bool retValue            = false;

    WK_ENTRY_DBG();

    if ((argCount == 1) && (args != NULL)) {

        if (NPVARIANT_IS_STRING(args[0])) {
            ConvertNPVariantToCString(&args[0],&messageId);
            messageIdLength = messageId.UTF8Length;

            if (((messageIdLength - 1) > 0)
                    && (MAX_NAME_STR_LEN >= messageIdLength)) {
                status = WKSTRUTIL_APIStrnCpy(msgName,
                    reinterpret_cast<const UBYTE*>(messageId.UTF8Characters), messageIdLength);
            } else {
                status = ERROR;
            }

            if (OK == status) {
                status = APIReadOfflineMessagesWithNames(MESSAGE_NAME, msgName, &(msgIds[0]), &numMsgs);
                WK_DBG(("APIReadOfflineMessagesWithNames : status [%d]", status));

                if ((OK == status) && (numMsgs > 0)) {
                    WK_DBG (("delete the message with msg_id[%d]", msgIds[0]));
                    status = APIDeleteOfflineMessage(msgIds[0]);
                    WK_DBG(("APIDeleteOfflineMessage : status [%d]", status));
                } else {
                    WK_ERROR_DBG (("the message doesn't exist"));
                    status = ERROR;
                }
            } else {
                WK_ERROR_DBG(("Invalid argument 1"));
            }
        } else {
            WK_ERROR_DBG(("Invalid argument Expecting String"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Number of argument"));
    }

    if (result != NULL) {
        retValue = true;
        if (OK == status) {
            INT32_TO_NPVARIANT(0, *result);
        } else {
            INT32_TO_NPVARIANT(-1, *result);
        }
    } else {
        retValue = false;
    }

    if (messageId.UTF8Characters)
        NPN_MemFree(messageId.UTF8Characters);

    WK_DBG(("status:%d",status));

    WK_EXIT_DBG();

    return retValue;
}

void EvoAppman::event(NPN_CALLBACK_PAYLOAD* payload)
{
    NPVariant callBackValue;
    NPVariant result;
    APPMGR_APP_STATE appState = APPMGR_APP_STATE_UNDEF;
    bool isCoverted = false;

    VOID_TO_NPVARIANT(callBackValue);
    
    if (payload) {
        WK_DBG(("received event:%d", payload->event));
        switch (payload->event) {
            case APPLICATION_STATE_CHANGE:
                if (m_appMgrStateCb != 0) {
                    appState = payload->data.appState;
                    INT32_TO_NPVARIANT(appState, callBackValue);
                    NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_appMgrStateCb,
                                &callBackValue, 1, &result);
                    NPN_ReleaseVariantValue(&result);
                }
                break;

            case APPLICATION_RECIEVE_MSG:
                if (m_appmgrMsgCb != 0) {
                    if (payload->data.appData.message_id != APPMGR_ILLEGAL_MESSAGE_ID &&
                        payload->data.appData.message_payload != NULL) {
                        isCoverted = ConvertStringNToNPVariant(reinterpret_cast<char *>(payload->data.appData.message_payload), 
                                                                payload->data.appData.message_size, &callBackValue);

                        if (isCoverted) {
                            NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp,
                                                m_appmgrMsgCb, &callBackValue, 1, &result);
                            NPN_ReleaseVariantValue(&result);
                            NPN_ReleaseVariantValue(&callBackValue);
                        } else {
                            WK_ERROR_DBG(("Conversion failed"));
                        }

                        /* Clear the message */
                        APPMGRApplicationDestroyMessage(payload->data.appData.message_id);
                        payload->data.appData.message_id = APPMGR_ILLEGAL_MESSAGE_ID;
                        NPN_MemFree(payload->data.appData.message_payload);
                    }
                }
                break;
        }

        delete payload;
    } else {
        WK_ERROR_DBG(("Payload is Null"));
    }
}

static STATUS HandleAppMgrStateChange(void* userData, APPMGR_APPLICATION_HANDLE app_handle,
                            APPMGR_OVERLAY_APP_STATE app_state)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    NPN_CALLBACK_PAYLOAD* npn_payload = new NPN_CALLBACK_PAYLOAD();

    if (npn_payload) {
        npn_payload->id = reinterpret_cast<unsigned int>(userData);
        npn_payload->event = APPLICATION_STATE_CHANGE;
        npn_payload->data.appState = app_state;
        EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
        status = OK;
    } else {
        WK_ERROR_DBG(("Memory allocation failure"));
    }

    return status;
}

static STATUS HandleAppMgrMsgNotify(void* userData, APPMGR_APP_MESSAGE_DATA* message_data)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    NPN_CALLBACK_PAYLOAD* npn_payload = new NPN_CALLBACK_PAYLOAD();

    if (npn_payload) {
        npn_payload->id = reinterpret_cast<unsigned int>(userData);
        npn_payload->event = APPLICATION_RECIEVE_MSG;

        if (message_data != NULL) {
            npn_payload->data.appData.message_payload =
                static_cast<UBYTE*>(NPN_MemAlloc(message_data->message_size + 1));

            if (npn_payload->data.appData.message_payload) {
                strncpy(reinterpret_cast<char*>(npn_payload->data.appData.message_payload),
                        reinterpret_cast<char*>(message_data->message_payload),
                        message_data->message_size + 1);
                npn_payload->data.appData.message_payload[message_data->message_size] = '\0';
                npn_payload->data.appData.message_size = message_data->message_size;
                npn_payload->data.appData.message_id = message_data->message_id;
            } else {
                WK_ERROR_DBG(("Memory allocation failed for [%d] bytes",
                             message_data->message_size));
            }
        }

        EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
        status = OK;
    } else {
        WK_ERROR_DBG(("Memory allocation failure"));
    }

    return status;
}

#endif

