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
*  File Name           :  EvoLegacyPluginInstance.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOLEGACYPLUGININSTANCE_H_
#define _EVOLEGACYPLUGININSTANCE_H_

#include <npfunctions.h>

class EvoLegacyPluginInstance : public EvoPluginInstance
{
    public:
        EvoLegacyPluginInstance(NPP npp);
        ~EvoLegacyPluginInstance();

        // NPP functions.
        NPError NPP_New(NPMIMEType pluginType, uint16_t mode, int16_t argc,
                            char *argn[], char *argv[], NPSavedData *saved);
        NPError NPP_Destroy(NPSavedData**saved);
        NPError NPP_SetWindow(NPWindow* window);
        NPError NPP_NewStream(NPMIMEType type, NPStream *stream,
                        NPBool seekable, uint16_t *stype);
        NPError NPP_DestroyStream(NPStream* stream, NPReason reason);
        int32_t NPP_WriteReady(NPStream *stream);
        int32_t NPP_Write(NPStream *stream, int32_t offset, int32_t len,
                                void *buffer);
        void    NPP_StreamAsFile(NPStream *stream, const char *fname);
        void    NPP_Print(NPPrint *platformPrint);
        int16_t NPP_HandleEvent(void *event);
        void    NPP_URLNotify(const char *url, NPReason reason,
                                    void *notifyData);

        NPError NPP_GetValue(NPPVariable, void* value);
        NPError NPP_SetValue(NPNVariable variable, void *value);

        static NPP s_npp; // back pointer to the opaque object with which this plugin is handled by the browser

    protected:
        NPObject* m_scriptableObj; // the scriptable object associated with the plugin

 };

    NPObject* NPN_CreateLegacyObject(NPP npp, NPClass *npClass);
    NPObject* NPN_RetainLegacyObject(NPObject *npObj);
    void NPN_ReleaseLegacyObject(NPObject *npobj);
    void NPN_GetLegacyStringIdentifiers(const NPUTF8 **names, int32_t nameCount,
                              NPIdentifier *identifiers);

#endif // _EVOLEGACYPLUGININSTANCE_H_

