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
*  Task/Module Name    :  NPAPI plugin
*  File Name           :  EvoNPObjBase.cpp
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
#include "apigui.h"
#include "apisienq.h"
#include "apicagen.h"
#include "device.h"
#include "apisvm.h"
#include "appmgr.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"

#define WK_DBG(x) WK_PLUGIN_BASE_DBG(x)

std::map<unsigned int, EvoNPObjBase*> EvoNPObjBase::s_targetMap;

EvoNPObjBase::EvoNPObjBase()
{
    WK_ENTRY_DBG();
    static unsigned int s_globalIdCounter = 0;

    ++s_globalIdCounter;
    if (s_globalIdCounter == 0) {
        s_globalIdCounter = 1;
    }
    m_id = s_globalIdCounter;
    s_targetMap[m_id] = this;
    WK_EXIT_DBG();
}

EvoNPObjBase::~EvoNPObjBase() {
    WK_ENTRY_DBG();
    s_targetMap.erase(m_id);
    WK_EXIT_DBG();
}

unsigned int EvoNPObjBase::getId() {
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return m_id;
}

EvoNPObjBase* EvoNPObjBase::getTarget(unsigned int id) {
    EvoNPObjBase* base = 0;

    WK_ENTRY_DBG();
    if (id > 0) {
        // TODO: Check if it is removed, whether it will return null
        base = s_targetMap[id];
    }
    WK_EXIT_DBG();
    return base;
}

void EvoNPObjBase::_Deallocate(NPObject* header)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return delete(static_cast<EvoNPObjBase *>(header));
}

bool EvoNPObjBase::_GetProperty(NPObject *header, NPIdentifier name, NPVariant *value)
{
    return (static_cast<EvoNPObjBase *>(header)->getProperty(name, value));
}

bool EvoNPObjBase::_HasProperty(NPObject *header, NPIdentifier name)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return (static_cast<EvoNPObjBase *>(header)->hasProperty(name));
}

bool EvoNPObjBase::_SetProperty(NPObject* header, NPIdentifier name, const NPVariant* variant)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return (static_cast<EvoNPObjBase *>(header)->setProperty(name, variant));
}

bool EvoNPObjBase::_HasMethod(NPObject *header, NPIdentifier name)
{
    return (static_cast<EvoNPObjBase *>(header)->hasMethod(name));
}


bool EvoNPObjBase::_Invoke(NPObject* header, NPIdentifier name, const NPVariant* args,
            uint32_t argCount, NPVariant* result)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return static_cast<EvoNPObjBase *>(header)->invoke(name, args, argCount, result);
}

static void PluginThreadHandler(void* payload)
{
    NPN_CALLBACK_PAYLOAD* npn_payload = (NPN_CALLBACK_PAYLOAD*)payload;
    WK_ENTRY_DBG();

    EvoNPObjBase* baseObj = EvoNPObjBase::getTarget(npn_payload->id);
    if (baseObj) {
        baseObj->event(npn_payload);
    }
    WK_EXIT_DBG();
}

void EvoNPObjBase::PluginThreadAsyncCall(NPN_CALLBACK_PAYLOAD* npn_payload)
{
    WK_ENTRY_DBG();
    /* WebKit takes care of ignoring invalid npp object's callback via map (protected by mutex)
       So accessing global variable from callback task (AppTask) will not result invalid npp access
    */
    NPN_PluginThreadAsyncCall(EvoLegacyPluginInstance::s_npp, PluginThreadHandler, npn_payload);
    WK_EXIT_DBG();
}

