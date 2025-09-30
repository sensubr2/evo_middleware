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
*  File Name           :  EvoVideoWindowInstance.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOVIDEOWINDOWINSTANCE_H_
#define _EVOVIDEOWINDOWINSTANCE_H_

#include <npfunctions.h>
#include <QWidget>

class EvoVideoWindowInstance : public EvoPluginInstance
{
    public:
        EvoVideoWindowInstance(NPP npp);
        ~EvoVideoWindowInstance();

        // NPP functions
        NPError NPP_New(NPMIMEType pluginType, uint16_t mode, int16_t argc,
                        char *argn[], char *argv[], NPSavedData *saved);
        NPError NPP_Destroy(NPSavedData**saved);
        NPError NPP_SetWindow(NPWindow* window);
        NPError NPP_NewStream(NPMIMEType type, NPStream *stream,
                                NPBool seekable, uint16_t *stype);
        NPError NPP_DestroyStream(NPStream* stream, NPReason reason);
        int32_t NPP_WriteReady(NPStream *stream);
        int32_t NPP_Write(NPStream *stream, int32_t offset, int32_t len, void *buffer);
        void    NPP_StreamAsFile(NPStream *stream, const char *fname);
        void    NPP_Print(NPPrint *platformPrint);
        int16_t NPP_HandleEvent(void *event);
        void    NPP_URLNotify(const char *url, NPReason reason, void *notifyData);
        NPError NPP_GetValue(NPPVariable, void* value);
        NPError NPP_SetValue(NPNVariable variable, void *value);

    private:
        void convertTRecttoNPRect(EvoTRect *trect,NPRect *nprect);
        void clearAllState();

        NPP m_npp;  // back pointer to the opaque object with which this plugin is
                    // handled by the browser
        NPObject* m_vidWinObj; // the scriptable object associated with the plugin
        QWidget *m_widget;
        EvoTRect  m_rect;
        QPainter *m_painter;
};

NPObject* NPN_CreateVideoWindowObject(NPP npp, NPClass *npClass);
NPObject* NPN_RetainVideoWindowObject(NPObject *npObj);
void NPN_ReleaseVideoWindowObject(NPObject *npobj);
void NPN_GetVideoWindowStringIdentifiers(const NPUTF8 **names, int32_t nameCount,
                              NPIdentifier *identifiers);
#endif // _EVOVIDEOWINDOWINSTANCE_H_

