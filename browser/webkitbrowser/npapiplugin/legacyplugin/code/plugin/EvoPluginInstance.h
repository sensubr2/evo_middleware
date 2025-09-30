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
*  File Name           :  EvoPluginInstance.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOPLUGININSTANCE_H_
#define _EVOPLUGININSTANCE_H_

#include <npfunctions.h>

class EvoPluginInstance
{

  public:

    //NPP functions.
    virtual NPError NPP_New(NPMIMEType pluginType, uint16_t mode, int16_t argc,
        char *argn[], char *argv[], NPSavedData *saved) = 0;
    virtual NPError NPP_Destroy(NPSavedData**saved) = 0;
    virtual NPError NPP_SetWindow(NPWindow* window) = 0;
    virtual NPError NPP_NewStream(NPMIMEType type, NPStream *stream, NPBool seekable,
                                    uint16_t *stype) = 0;
    virtual NPError NPP_DestroyStream(NPStream* stream, NPReason reason) = 0;
    virtual int32_t NPP_WriteReady(NPStream *stream) = 0;
    virtual int32_t NPP_Write(NPStream *stream, int32_t offset, int32_t len,
        void *buffer) = 0;
    virtual void    NPP_StreamAsFile(NPStream *stream, const char *fname) = 0;
    virtual void    NPP_Print(NPPrint *platformPrint) = 0;
    virtual int16_t NPP_HandleEvent(void *event) = 0;
    virtual void    NPP_URLNotify(const char *url, NPReason reason,
        void *notifyData) = 0;

    virtual NPError NPP_GetValue(NPPVariable, void* value) = 0;
    virtual NPError NPP_SetValue(NPNVariable variable, void *value) = 0;

};

    //Browser Functions
    NPIdentifier NPN_GetIntIdentifier    (int32_t intid);
    bool         NPN_GetProperty         (NPP npp, NPObject *obj, NPIdentifier propertyName,
                                            NPVariant *result);
    NPIdentifier NPN_GetStringIdentifier (const NPUTF8* name);
    NPError      NPN_GetValue            (NPP instance, NPNVariable variable,
                                            void *ret_value);
    bool         NPN_Invoke              (NPP npp, NPObject* obj, NPIdentifier methodName,
                   const NPVariant *args, uint32_t argCount, NPVariant *result);
    bool         NPN_SetProperty         (NPP npp, NPObject *obj, NPIdentifier propertyName,
                                          const NPVariant *value);
    bool         NPN_HasMethod           (NPP npp, NPObject *npobj, NPIdentifier methodName);
    bool         NPN_Evaluate            (NPP npp, NPObject *npobj, NPString *script,
                                            NPVariant *result);
    bool         NPN_HasProperty         (NPP npp, NPObject *obj, NPIdentifier propertyName);
    NPError      NPN_SetValue            (NPP instance,NPPVariable variable, void *value);
    void         NPN_InvalidateRect      (NPP instance, NPRect* invalidRect);
#endif // _EVOPLUGININSTANCE_H_


