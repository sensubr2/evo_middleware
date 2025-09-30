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
*  File Name           :  EvoLegacyPluginInstance.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
extern "C" {
#include <string.h>
#include "wkdebug.h"
}
#include "npfunctions.h"
#include "EvoPluginInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoLegacyPluginInstance.h"

#define WK_DBG(x) WK_PLUGIN_BASE_DBG(x)

extern NPNetscapeFuncs *g_browser;

NPP EvoLegacyPluginInstance::s_npp = 0;

EvoLegacyPluginInstance::EvoLegacyPluginInstance(NPP npp)
    : m_scriptableObj(NULL)
{
    WK_ENTRY_DBG();
    s_npp = npp;
    WK_EXIT_DBG();
}

EvoLegacyPluginInstance::~EvoLegacyPluginInstance()
{
    s_npp = 0;
}

NPError EvoLegacyPluginInstance::NPP_New(NPMIMEType pluginType, uint16_t mode,
                    int16_t argc, char *argn[], char *argv[], NPSavedData *saved)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return NPERR_NO_ERROR;
}

NPError EvoLegacyPluginInstance::NPP_Destroy(NPSavedData**saved)
{
    WK_ENTRY_DBG();

    if(m_scriptableObj) {
        NPN_ReleaseLegacyObject(m_scriptableObj);
        m_scriptableObj = NULL;
    }

    WK_EXIT_DBG();
    return NPERR_NO_ERROR;
}

NPError EvoLegacyPluginInstance::NPP_GetValue(NPPVariable variable, void *value)
{
    NPError rv = NPERR_NO_ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("variable : %d ",variable));

    if (variable == NPPVpluginNameString) {
        *((char **)value) = const_cast<char*>("NDS extension plug-in");
    } else if (variable == NPPVpluginDescriptionString) {
        *((char **)value) = const_cast<char*>("Simple Netscape plug-in that offers NDS extensions");
    } else if (variable == NPPVpluginScriptableNPObject) {
        if (m_scriptableObj == NULL) {
            m_scriptableObj = NPN_CreateLegacyObject(s_npp, &EvoLegacyPluginScript::_npclass);
        }
        m_scriptableObj = NPN_RetainLegacyObject(m_scriptableObj);
        *((NPObject **)value) = (NPObject *)m_scriptableObj;
    } else {
        rv = NPERR_GENERIC_ERROR;
    }

    WK_EXIT_DBG();

    return rv;
}

NPError EvoLegacyPluginInstance::NPP_SetWindow(NPWindow* window)
{
    return NPERR_NO_ERROR;
}

NPError EvoLegacyPluginInstance::NPP_NewStream(NPMIMEType type, NPStream *stream,
    NPBool seekable, uint16_t *stype)
{
    return NPERR_NO_ERROR;
}

NPError EvoLegacyPluginInstance::NPP_DestroyStream(NPStream* stream, NPReason reason)
{
    return NPERR_NO_ERROR;
}

int32_t EvoLegacyPluginInstance::NPP_WriteReady(NPStream *stream)
{
    return false;
}

int32_t EvoLegacyPluginInstance::NPP_Write(NPStream *stream, int32_t offset,
        int32_t len, void *buffer)
{
    return false;
}

void EvoLegacyPluginInstance::NPP_StreamAsFile(NPStream *stream, const char *fname)
{
}

void EvoLegacyPluginInstance::NPP_Print(NPPrint *platformPrint)
{
}

int16_t EvoLegacyPluginInstance::NPP_HandleEvent(void *event)
{
    return false;
}

void EvoLegacyPluginInstance::NPP_URLNotify(const char *url, NPReason reason,
        void *notifyData)
{
}

NPError EvoLegacyPluginInstance::NPP_SetValue(NPNVariable variable, void *value)
{
    return NPERR_NO_ERROR;
}

// ******************Helper Functions Declarations************************

//TODO : COUNTER NEED TO BE ADDED TO KEEP COUNT OF NUMBER OF OBJECTS CREATED &
// NUMBER OF OBJECTS RELEASED

NPObject* NPN_CreateLegacyObject(NPP npp, NPClass *npClass)
{
    NPObject* npObj = g_browser->createobject(npp, npClass);
    return npObj;
}

NPObject* NPN_RetainLegacyObject(NPObject *npObj)
{
    if (npObj) {
        g_browser->retainobject((NPObject *)npObj);
    }
    return npObj;
}

void NPN_ReleaseLegacyObject(NPObject *npobj)
{
    if(npobj)
        g_browser->releaseobject(npobj);
}

void NPN_GetLegacyStringIdentifiers(const NPUTF8 **names, int32_t nameCount,
                              NPIdentifier *identifiers)
{
    g_browser->getstringidentifiers(names, nameCount, identifiers);
}

//************************Browser Functions********************************

NPIdentifier NPN_GetIntIdentifier(int32_t intid)
{
    return g_browser->getintidentifier(intid);
}

bool NPN_GetProperty(NPP npp, NPObject *obj, NPIdentifier propertyName, NPVariant *result)
{
    return g_browser->getproperty(npp,obj,propertyName,result);
}

NPIdentifier NPN_GetStringIdentifier(const NPUTF8* name)
{
    return g_browser->getstringidentifier(name);
}

NPError NPN_GetValue(NPP instance, NPNVariable variable, void *ret_value)
{
    return g_browser->getvalue(instance,variable,ret_value);
}

bool NPN_Invoke(NPP npp, NPObject* obj, NPIdentifier methodName,
                    const NPVariant *args, uint32_t argCount, NPVariant *result)
{
    return g_browser->invoke(npp,obj,methodName,args,argCount,result);
}

bool NPN_SetProperty(NPP npp, NPObject *obj, NPIdentifier propertyName,
                               const NPVariant *value)
{
    return g_browser->setproperty(npp,obj,propertyName,value);
}


bool NPN_HasMethod(NPP npp, NPObject *npobj, NPIdentifier methodName)
{
    return g_browser->hasmethod(npp,npobj,methodName);
}


bool NPN_Evaluate(NPP npp, NPObject *npobj, NPString *script,NPVariant *result)
{
    return g_browser->evaluate(npp,npobj,script,result);
}

bool NPN_HasProperty(NPP npp, NPObject *obj, NPIdentifier propertyName)
{
    return g_browser->hasproperty(npp,obj,propertyName);
}

void NPN_ReleaseVariantValue(NPVariant *variant)
{
    return g_browser->releasevariantvalue(variant);
}

void* NPN_MemAlloc(uint32_t size)
{
    return g_browser->memalloc(size);
}

void NPN_MemFree(void* ptr)
{
    return g_browser->memfree(ptr);
}


void NPN_PluginThreadAsyncCall(NPP plugin,
                          void (*func)(void *),
                          void *userData)
{
    return g_browser->pluginthreadasynccall(plugin,func,userData);
}

uint32_t NPN_ScheduleTimer(NPP npp, uint32_t interval, NPBool repeat,
                                void (*timerFunc)(NPP npp, uint32_t timerID))
{
    return g_browser->scheduletimer(npp,interval,repeat,timerFunc);
}

void NPN_UnscheduleTimer(NPP npp, uint32_t timerID)
{
    return g_browser->unscheduletimer(npp,timerID);
}

bool NPN_InvokeDefault(NPP npp, NPObject* obj, const NPVariant *args,
                            uint32_t argCount, NPVariant *result)
{
    return g_browser->invokeDefault(npp,obj,args,argCount,result);
}

