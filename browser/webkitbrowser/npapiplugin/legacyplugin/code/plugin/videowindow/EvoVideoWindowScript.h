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
*  File Name           :  EvoVideoWindowScript.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOVIDEOWINDOWSCRIPT_H_
#define _EVOVIDEOWINDOWSCRIPT_H_

#include <npapi.h>

#if LITTLE_ENDIAN
    #define DOUBLE_TO_INT32(Double) ((int)(*(&Double)))
#elif BIG_ENDIAN
    #define DOUBLE_TO_INT32(Double) ((int)(*((&Double)+1)))
#endif

class EvoVideoWindowScript : public NPObject
{
    public:

        static NPObject* Allocate(NPP npp, NPClass *aClass)
        {
            return (NPObject *)new EvoVideoWindowScript(npp);
        }

        static void Deallocate(NPObject *npobj);
        static bool HasMethod(NPObject *npobj, NPIdentifier name);
        static bool Invoke(NPObject *npobj, NPIdentifier name,
                   const NPVariant *args, uint32_t argCount, NPVariant *result);
        static bool InvokeDefault(NPObject *npobj, const NPVariant *args,
                    uint32_t argCount, NPVariant *result);

        static NPClass _npclass;   // Entry points for this scriptable object class

     private:

        NPP m_npp;  // back pointer to the opaque object ith which this plugin
                    // is handled by the browser

        EvoVideoWindowScript(NPP npp);
        ~EvoVideoWindowScript();

        bool enableVideoWindow(const NPVariant* args, uint32_t argCount,
            NPVariant* result);
        bool setInputVideoWindow(const NPVariant* args, uint32_t argCount,
            NPVariant* result);
        bool setOutputVideoWindow(const NPVariant* args, uint32_t argCount,
            NPVariant* result);

        // Class member functions that do the real work
        bool invoke(NPIdentifier name, const NPVariant *args, uint32_t argCount,
                        NPVariant *result);
};
#endif // _EVOVIDEOWINDOWSCRIPT_H_

