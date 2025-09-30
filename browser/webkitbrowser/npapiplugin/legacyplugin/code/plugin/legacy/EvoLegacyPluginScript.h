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
*  File Name           :  EvoLegacyPluginScript.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOLEGACYPLUGINSCRIPT_H_
#define _EVOLEGACYPLUGINSCRIPT_H_

#include <npapi.h>

#ifdef XP_UNIX
    #define STDCALL
#elif defined(XP_WIN)
    #define STDCALL __stdcall
#endif

#if LITTLE_ENDIAN
    #define DOUBLE_TO_INT32(Double) ((int)(*(&Double)))
#elif BIG_ENDIAN
    #define DOUBLE_TO_INT32(Double) ((int)(*((&Double)+1)))
#endif

typedef struct _NPPString {
    NPUTF8 *UTF8Characters;
    uint32_t UTF8Length;
} NPPString;


class EvoLegacyPluginScript : public NPObject
{
    protected:

        // Class member functions that do the real work

        void Deallocate();
        bool Invoke(NPIdentifier name, const NPVariant *args, uint32_t argCount,
                                                    NPVariant *result);
        bool InvokeDefault(const NPVariant *args, uint32_t argCount, NPVariant *result);
        bool GetProperty(NPIdentifier name, NPVariant *result);

    private:
        NPP m_npp; // back pointer to the opaque object ith which this plugin is handled by the browser
        EvoLegacyPluginScript();
        ~EvoLegacyPluginScript();

    public:
        // This is the method used to create the NPObject
        // This method should not be called explicitly. Instead, use NPN_CreateObject()

        static NPObject* Allocate(NPP npp, NPClass *aClass)
        {
            return (NPObject *)new EvoLegacyPluginScript();
        }

        /////////////////////////////
        // Static NPObject methods //
        /////////////////////////////

        static void _Deallocate(NPObject *npobj);
        static bool _HasMethod(NPObject *npobj, NPIdentifier name);
        static bool _Invoke(NPObject *npobj, NPIdentifier name, const NPVariant *args,
                                        uint32_t argCount, NPVariant *result);
        static bool _InvokeDefault(NPObject *npobj, const NPVariant *args,
                                        uint32_t argCount, NPVariant *result);
        static bool _HasProperty(NPObject * npobj, NPIdentifier name);
        static bool _GetProperty(NPObject *npobj, NPIdentifier name, NPVariant *result);
        static bool _SetProperty(NPObject *npobj, NPIdentifier name, const NPVariant *value);

        static NPClass _npclass; // Entry points for this scriptable object class
        static bool s_identifiersInitialized; // flag: the plugin scriptable identifiers have been properly initialized
        NPP  PluginInstance_GetNPP(void);

    protected:

        // the scriptable methods

        bool getServiceSelectionObject(const NPVariant* args, uint32_t argCount,
                                                        NPVariant* result);
        bool getStbInfo(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getCaInfo(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getSysUtil(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getAppman(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getDTVBank(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getKeyConfig(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getIPConfig(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getSvcEnq(const NPVariant* args, uint32_t argCount, NPVariant* result);

        // the scriptable attributes
        NPObject* m_serviceSelectionObj;
        NPObject* m_stbInfoObj;
        NPObject* m_caInfoObj;
        NPObject* m_sysUtilObj;
        NPObject* m_appManObj;
        NPObject* m_dtvBank;
        NPObject* m_keyConfigObj;
        NPObject* m_IPConfigObj;
        NPObject* m_svcEnqObj;
};
#endif // _EVOLEGACYPLUGINSCRIPT_H_


