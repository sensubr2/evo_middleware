/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  NPAPI plugin
*  File Name           :  EvoLegacyPluginScript.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
extern "C" {
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "wkdebug.h"
#include "wkcfg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apicagen.h"
#include "device.h"
#include "apisvm.h"
#include "appmgr.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoNPObjBase.h"
#include "EvoServiceSelection.h"
#include "EvoStbInfo.h"
#include "EvoCaInfo.h"
#include "EvoIPConfig.h"
#include "EvoSysUtil.h"
#include "EvoAppman.h"
#include "EvoDTVBank.h"
#include "EvoKeyConfigurator.h"
#include "EvoServiceEnq.h"

#define WK_DBG(x) WK_PLUGIN_BASE_DBG(x)

//********************Scriptable methods of our scriptable object************************
// one identifier per method

enum
{
    METHODID_GETSERVICESELECTIONOBJECT,
    METHODID_GETSTBINFO,
    METHODID_GETCAINFO,
    METHODID_GETSYSUTIL,
    METHODID_GETAPPMAN,
    METHODID_GETDTVBANK,
    METHODID_GETKEYCONFIG,
    MethodID_GETIPCONFIG,
    METHODID_GETSVCENQ,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getServiceSelectionObject",
    "getStbInfo",
    "getCaInfo",
    "getSysUtil",
    "getAppman",
    "getDTVBank",
    "getKeyConfig",
    "getIPConfig",
    "getSvcEnq"
};

// *******************Scriptable object class**********************************

bool EvoLegacyPluginScript::s_identifiersInitialized = false;

NPClass EvoLegacyPluginScript::_npclass =
{
    NP_CLASS_STRUCT_VERSION,
    EvoLegacyPluginScript::Allocate,
    EvoLegacyPluginScript::_Deallocate,
    NULL,
    EvoLegacyPluginScript::_HasMethod,
    EvoLegacyPluginScript::_Invoke,
    EvoLegacyPluginScript::_InvokeDefault,
    EvoLegacyPluginScript::_HasProperty,
    EvoLegacyPluginScript::_GetProperty,
    EvoLegacyPluginScript::_SetProperty,
    NULL,
    NULL,
    NULL
};

EvoLegacyPluginScript::EvoLegacyPluginScript()
    : m_serviceSelectionObj(0)
    , m_stbInfoObj(0)
    , m_caInfoObj(0)
    , m_sysUtilObj(0)
    , m_appManObj(0)
    , m_dtvBank(0)
    , m_keyConfigObj(0)
    , m_IPConfigObj(0)
    , m_svcEnqObj(0)
{
    WK_ENTRY_DBG();

    //m_IPConfigObjectObj = NULL;
    // Initialize the internal (opaque) format of the arrays of names for the properties and methods of our scriptable object.

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                        NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }
    WK_EXIT_DBG();
}

EvoLegacyPluginScript::~EvoLegacyPluginScript()
{
    WK_ENTRY_DBG();

    NPN_ReleaseLegacyObject(m_serviceSelectionObj);
    NPN_ReleaseLegacyObject(m_stbInfoObj);
    NPN_ReleaseLegacyObject(m_caInfoObj);
    NPN_ReleaseLegacyObject(m_sysUtilObj);
#ifdef FEATURE_OVERLAY_APP
    NPN_ReleaseLegacyObject(m_appManObj);
#endif
#ifdef WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN
    NPN_ReleaseLegacyObject(m_dtvBank);
#endif
    NPN_ReleaseLegacyObject(m_keyConfigObj);
    NPN_ReleaseLegacyObject(m_IPConfigObj);
    NPN_ReleaseLegacyObject(m_svcEnqObj);

    WK_EXIT_DBG();
}

void EvoLegacyPluginScript::_Deallocate(NPObject* header)
{
    WK_ENTRY_DBG();

    static_cast<EvoLegacyPluginScript *>(header)->Deallocate();

    delete (static_cast<EvoLegacyPluginScript *>(header));

    WK_EXIT_DBG();
}

void EvoLegacyPluginScript::Deallocate()
{
}

bool EvoLegacyPluginScript::_HasProperty(NPObject *header, NPIdentifier name)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return false;
}

bool EvoLegacyPluginScript::_GetProperty(NPObject* header,
                                    NPIdentifier name, NPVariant* result)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return false;
}

bool EvoLegacyPluginScript::_SetProperty(NPObject* header,
                                    NPIdentifier name, const NPVariant* variant)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return false;
}

bool EvoLegacyPluginScript::_HasMethod(NPObject *header, NPIdentifier name)
{
    bool retValue = false;
    WK_ENTRY_DBG();

    WK_DBG(("NUM_METHOD_IDENTIFIERS : %d ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]){
            retValue = true;
            break;
        }
    }
    if (retValue == false)
        WK_ERROR_DBG(("No match Return false"));

    WK_EXIT_DBG();
    return retValue;
}

bool EvoLegacyPluginScript::_Invoke(NPObject* header, NPIdentifier name,
                    const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return (static_cast<EvoLegacyPluginScript *>(header)->Invoke(name, args, argCount, result));
}

bool EvoLegacyPluginScript::Invoke(NPIdentifier name, const NPVariant* args,
                                           uint32_t argCount, NPVariant* result)
{
    bool retValue = false;
    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_GETSERVICESELECTIONOBJECT]){
        retValue = getServiceSelectionObject(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETSTBINFO]){
        retValue = getStbInfo(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETCAINFO]){
        retValue = getCaInfo(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETSYSUTIL]){
        retValue = getSysUtil(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETAPPMAN]){
        retValue = getAppman(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETDTVBANK]){
        retValue = getDTVBank(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETKEYCONFIG]){
        retValue = getKeyConfig(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[MethodID_GETIPCONFIG]){
        retValue = getIPConfig(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETSVCENQ]) {
        retValue = getSvcEnq(args, argCount, result);
    } else {
        retValue = false;
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoLegacyPluginScript::_InvokeDefault(NPObject *header,
                    const NPVariant *args, uint32_t argCount, NPVariant *result)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return (static_cast<EvoLegacyPluginScript *>(header)->InvokeDefault(args, argCount, result));
}

bool EvoLegacyPluginScript::InvokeDefault(const NPVariant *args,
                                        uint32_t argCount, NPVariant *result)
{
    return false;
}

//getServiceSelectionObject
bool EvoLegacyPluginScript::getServiceSelectionObject(const NPVariant* args,
                                           uint32_t argCount, NPVariant* result)
{
    WK_ENTRY_DBG();

    if (m_serviceSelectionObj == NULL) {
        WK_DBG(("getServiceSelectionObject createobject "));
        m_serviceSelectionObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoServiceSelection::_npclass);
    }
    m_serviceSelectionObj = NPN_RetainLegacyObject(m_serviceSelectionObj);
    OBJECT_TO_NPVARIANT(m_serviceSelectionObj, *result);

    WK_EXIT_DBG();

    return true;
}

//getStbInfo

bool EvoLegacyPluginScript::getStbInfo(const NPVariant* args, uint32_t argCount,
                                                 NPVariant* result)
{
    WK_ENTRY_DBG();

    //StbInfoObject
    if (m_stbInfoObj == NULL) {
        WK_DBG(("getStbInfo createobject "));
        m_stbInfoObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoStbInfo::_npclass);
    }
    m_stbInfoObj = NPN_RetainLegacyObject(m_stbInfoObj);
    OBJECT_TO_NPVARIANT(m_stbInfoObj, *result);

    WK_EXIT_DBG();

    return true;
}

bool EvoLegacyPluginScript::getCaInfo(const NPVariant* args, uint32_t argCount,
                                                    NPVariant* result)
{
    WK_ENTRY_DBG();

    if (m_caInfoObj == NULL){
        WK_DBG(("getCaInfo createobject "));
        m_caInfoObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoCaInfo::_npclass);
    }
    m_caInfoObj = NPN_RetainLegacyObject(m_caInfoObj);
    OBJECT_TO_NPVARIANT(m_caInfoObj, *result);

    WK_EXIT_DBG();

    return true;
}


bool EvoLegacyPluginScript::getIPConfig(const NPVariant* args, uint32_t argCount,
                                                    NPVariant* result)
{
    WK_ENTRY_DBG();

    if (m_IPConfigObj == NULL){
        WK_DBG(("getIPConfig createobject "));
        m_IPConfigObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoIPConfig::_npclass);
    }
    m_IPConfigObj = NPN_RetainLegacyObject(m_IPConfigObj);
    OBJECT_TO_NPVARIANT(m_IPConfigObj, *result);

    WK_EXIT_DBG();

    return true;
}

bool EvoLegacyPluginScript::getSysUtil(const NPVariant* args, uint32_t argCount,
                                                NPVariant* result)
{
    WK_ENTRY_DBG();

    if (m_sysUtilObj == NULL) {
        WK_DBG(("getSysUtil createobject "));
        m_sysUtilObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoSysUtil::_npclass);
    }
    m_sysUtilObj = NPN_RetainLegacyObject(m_sysUtilObj);
    OBJECT_TO_NPVARIANT(m_sysUtilObj, *result);

    WK_EXIT_DBG();

    return true;
}

bool EvoLegacyPluginScript::getAppman(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    WK_ENTRY_DBG();

#ifdef FEATURE_OVERLAY_APP
    if (m_appManObj == NULL) {
        WK_DBG(("getAppman create object"));
        m_appManObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoAppman::_npclass);
    }
    m_appManObj = NPN_RetainLegacyObject(m_appManObj);
    OBJECT_TO_NPVARIANT(m_appManObj, *result);
#else
    NULL_TO_NPVARIANT(*result);
    WK_DBG(("getAppman is disabled"));
#endif

    WK_EXIT_DBG();

    return true;
}

bool EvoLegacyPluginScript::getDTVBank(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    WK_ENTRY_DBG();

#ifdef WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN
    if (m_dtvBank == NULL) {
        WK_DBG(("getTVBank create object"));
        m_dtvBank = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoDTVBank::_npclass);
    }
    m_dtvBank = NPN_RetainLegacyObject(m_dtvBank);
    OBJECT_TO_NPVARIANT(m_dtvBank, *result);
#else
    NULL_TO_NPVARIANT(*result);
    WK_DBG(("DTVBank is disabled"));
#endif

    WK_EXIT_DBG();

    return true;
}

bool EvoLegacyPluginScript::getKeyConfig(const NPVariant* args, uint32_t argCount,
                                                    NPVariant* result)
{
    WK_ENTRY_DBG();

    if (m_keyConfigObj == NULL){
        WK_DBG(("getKeyConfig createobject "));
        m_keyConfigObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoKeyConfig::_npclass);
    }
    m_keyConfigObj = NPN_RetainLegacyObject(m_keyConfigObj);
    OBJECT_TO_NPVARIANT(m_keyConfigObj, *result);

    WK_EXIT_DBG();

    return true;
}

bool EvoLegacyPluginScript::getSvcEnq(const NPVariant* args, uint32_t argCount,
                                                    NPVariant* result)
{
    WK_ENTRY_DBG();

    if (m_svcEnqObj == NULL){
        WK_DBG(("getSvcEnq createobject "));
        m_svcEnqObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoServiceEnq::_npclass);
    }
    m_svcEnqObj = NPN_RetainLegacyObject(m_svcEnqObj);
    OBJECT_TO_NPVARIANT(m_svcEnqObj, *result);

    WK_EXIT_DBG();

    return true;
}

