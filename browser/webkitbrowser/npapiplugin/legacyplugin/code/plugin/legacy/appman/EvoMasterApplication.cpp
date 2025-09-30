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
*  File Name           :  EvoMasterApplication.cpp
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
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "stream.h"
#include "wkdebug.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoMasterApplication.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_APP_MGR_DBG(x)

#define GET_MASTERAPPLICATION_HANDLE(userData, appHandle)       {appHandle = (ULONG)userData;\
                                                                appHandle = (appHandle - 1) ;}

/* Number of arguments for MasterApp method sendMessage()*/
#define EVOMASTERAPPLICATION_NUMBER_OF_ARG_SENDMESSAGE       (1)


//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_GETMASTERAPPSTATE,
    METHODID_SENDMESSAGE,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getMasterAppState",
    "sendMessage"
};

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoMasterApplication, _npclass);

NPObject* EvoMasterApplication::Allocate(NPP npp, NPClass *aClass)
{
    APPMGR_APPLICATION_HANDLE appHandler = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    WK_ENTRY_DBG();

    appHandler = APPMGR_DEFAULT_EPG_APPLICATION_HANDLE + 1;

    WK_EXIT_DBG();

    return (new EvoMasterApplication(appHandler));
}


EvoMasterApplication::EvoMasterApplication(ULONG appHandler)
    : m_appHandle(appHandler)
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                            NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoMasterApplication::~EvoMasterApplication()
{
}

bool EvoMasterApplication::hasMethod(NPIdentifier name)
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

bool EvoMasterApplication::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();
    if (name == f_pluginMethodIdentifiers[METHODID_GETMASTERAPPSTATE])
        retValue = getMasterAppState(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SENDMESSAGE])
        retValue = sendMessage(args, argCount, result);
    else
        retValue = false;

    WK_EXIT_DBG();
    return retValue;
}

bool EvoMasterApplication::getMasterAppState(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    APPMGR_APP_STATE appState = APPMGR_APP_STATE_UNDEF;
    APPMGR_APPLICATION_INFO masterAppInfo = {{0}, 0};
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((argCount != 0) && (m_appHandle <= 0)) {
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    } else {
        GET_MASTERAPPLICATION_HANDLE(m_appHandle, appHandle);
        status = APPMGRGetApplicationInfo(appHandle, &masterAppInfo);
        retValue = true;
        if (status == OK) {
            appState = masterAppInfo.current_state;
            INT32_TO_NPVARIANT(appState, *result);
        } else {
            WK_ERROR_DBG(("APPMGRGetApplicationInfo status failed"));
        }
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoMasterApplication::sendMessage(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    NPPString message = {0};
    bool value = false;
    ULONG messageLen = 0;
    APPMGR_APPLICATION_HANDLE overlayMasterAppHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if (argCount == EVOMASTERAPPLICATION_NUMBER_OF_ARG_SENDMESSAGE) {
        /* Send message to the default MasterApp. This method is valid on the master MasterApp
        object only */
        if ((m_appHandle > 0) && (m_appHandle == static_cast<ULONG>(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE + 1))){
            /* Get the message length from the first param 'MasterApp message' */
            APPMGROverlayApplicationHandle(&overlayMasterAppHandle);

            if (NPVARIANT_IS_STRING(args[0])) {
                ConvertNPVariantToCString(&args[0], &message);
                messageLen = args[0].value.stringValue.UTF8Length + 1;
                /* Send data to Master MasterApp */
                status = APPMGRApplicationSendMessage(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE,
                             overlayMasterAppHandle , reinterpret_cast<UBYTE*>(message.UTF8Characters), messageLen);
                WK_DBG(("APPMGRApplicationSendMessage : status [%d]", status));
                value = (status == OK)? true:false;
                BOOLEAN_TO_NPVARIANT(value, *result);
                retValue = true;
            } else {
                WK_ERROR_DBG(("Invalid argument expecting String"));
                retValue = false;
            }
        } else {
            /* Self posting is not allowed */
            retValue = false;
            WK_ERROR_DBG(("invalid MasterApp object"));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    }

    if (message.UTF8Characters)
        NPN_MemFree(message.UTF8Characters);

    WK_EXIT_DBG();

    return retValue;
}
#endif
