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
*  File Name           :  main.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/

extern "C" {
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "wkdebug.h"
}

#include "npfunctions.h"
#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoWkVideo.h"
#include "EvoVideoWindowInstance.h"
#include "EvoMain.h"

#define WK_DBG(x) WK_PLUGIN_BASE_DBG(x)

#define LEGACY_PLUGIN_MIMETYPE          "application/x-nds-extension-plugin"
#define VIDEOWINDOW_PLUGIN_MIMETYPE_1   "application/nds-js-ext-videowindow"
#define VIDEOWINDOW_PLUGIN_MIMETYPE_2   "application/x-nds-videowindow"
#define LEGACY_PLUGIN_NAME_1            "ndsextension"
#define VIDEOWINDOW_PLUGIN_NAME_2       "nds-videowindow"
#define LEGACY_PLUGIN_DESC_1            "NDS JS extension"
#define VIDEOWINDOW_PLUGIN_DESC_2       "it shows the video window"

NPNetscapeFuncs    * g_browser;


// ****************Public entry points*****************

NPError OSCALL NP_Initialize(NPNetscapeFuncs *browserFuncs
#ifdef XP_UNIX
                          , NPPluginFuncs *pluginFuncs
#endif
                          )
{
    NPError retValue = NPERR_NO_ERROR;

    WK_ENTRY_DBG(("Initialised Plugin  <NP_Initialize> "));
    g_browser = browserFuncs;

#ifdef XP_UNIX
    retValue = NP_GetEntryPoints(pluginFuncs);
#endif
    WK_EXIT_DBG(("NP_Initialize"));
    return retValue;
}

NPError OSCALL NP_GetEntryPoints(NPPluginFuncs *pluginFuncs)
{
    WK_ENTRY_DBG(("Plugin  NP_GetEntryPoints"));

    pluginFuncs->version       = (NP_VERSION_MAJOR << 8) | NP_VERSION_MINOR;
    pluginFuncs->size          = sizeof(NPPluginFuncs);
    pluginFuncs->newp          = NPP_New;
    pluginFuncs->destroy       = NPP_Destroy;
    pluginFuncs->setwindow     = NPP_SetWindow;
    pluginFuncs->newstream     = NPP_NewStream;
    pluginFuncs->destroystream = NPP_DestroyStream;
    pluginFuncs->asfile        = NPP_StreamAsFile;
    pluginFuncs->writeready    = NPP_WriteReady;
    pluginFuncs->write         = NPP_Write;
    pluginFuncs->print         = NPP_Print;
    pluginFuncs->event         = NPP_HandleEvent;
    pluginFuncs->urlnotify     = NPP_URLNotify;
    pluginFuncs->getvalue      = NPP_GetValue;
    pluginFuncs->setvalue      = NPP_SetValue;

    WK_EXIT_DBG(("Plugin  NP_GetEntryPoints"));

    return NPERR_NO_ERROR;
}

void OSCALL NP_Shutdown(void)
{
    WK_DBG((" Shutting down Plugin  <NP_Shutdown> "));
}

// ***************Plugin entry points, exported via NP_GetEntryPoints()****************

NPError NPP_New(NPMIMEType pluginType, NPP npp, uint16_t mode, int16_t argc, char *argn[], char *argv[], NPSavedData *saved)
{
    NPError retValue = NPERR_NO_ERROR;

    WK_ENTRY_DBG(("Creating New instance of Plugin  <NPP_New>"));

    if (npp == NULL){
        WK_DBG(("INVALID instance <npp>"));
        retValue = NPERR_INVALID_INSTANCE_ERROR;
    } else {

        EvoPluginInstance* pluginObj = 0;

        if (strcmp(pluginType, LEGACY_PLUGIN_MIMETYPE) == 0) {

            pluginObj = new EvoLegacyPluginInstance(npp);

            if (pluginObj == NULL){
            WK_ERROR_DBG(("Plugin object could not be created "));
                retValue = NPERR_OUT_OF_MEMORY_ERROR;
            } else {
                npp->pdata = pluginObj;
                retValue = pluginObj->NPP_New(pluginType, mode, argc, argn, argv, saved);
            }
        } else if ((strcmp(pluginType, VIDEOWINDOW_PLUGIN_MIMETYPE_1) == 0)
                || (strcmp(pluginType, VIDEOWINDOW_PLUGIN_MIMETYPE_2)== 0)) {

            pluginObj = new EvoVideoWindowInstance(npp);

            if (pluginObj == NULL) {
            WK_ERROR_DBG(("Videowindow object could not be created"));
                retValue =  NPERR_OUT_OF_MEMORY_ERROR;
            } else {
                npp->pdata = pluginObj;
                retValue = pluginObj->NPP_New(pluginType, mode, argc, argn, argv, saved);
            }
        } else {
            WK_ERROR_DBG(("MimeType does not exist, Plz register New MimeType"));
            retValue = NPERR_GENERIC_ERROR;
        }
    }

    WK_EXIT_DBG(("NPP_New"));

    return retValue;
}

NPError NPP_Destroy(NPP npp, NPSavedData **save)
{
    NPError retValue = NPERR_NO_ERROR;

    WK_ENTRY_DBG(("Plugin Instance <NPP_Destroy>"));

    if (npp == NULL) {
        WK_ERROR_DBG(("INVALID instance <npp>"));
        retValue = NPERR_INVALID_INSTANCE_ERROR;
    } else if (npp->pdata == NULL){
        WK_ERROR_DBG(("INVALID instance specific data <npp->pdata>"));
        retValue = NPERR_GENERIC_ERROR;
    } else {
        EvoPluginInstance* pluginObj = static_cast<EvoPluginInstance* >(npp->pdata);
        retValue = pluginObj->NPP_Destroy(save);
        npp->pdata = NULL;
    }
    WK_EXIT_DBG(("NPP_Destroy : Exit"));
    return retValue;
}


NPError NPP_SetWindow(NPP npp, NPWindow *window)
{
    NPError retValue = NPERR_NO_ERROR;

    WK_ENTRY_DBG(("Plugin Instance <NPP_SetWindow> Enter"));

    if (npp == NULL) {
        WK_ERROR_DBG(("INVALID instance <npp>"));
        retValue = NPERR_INVALID_INSTANCE_ERROR;
    } else if (npp->pdata == NULL){
        WK_ERROR_DBG(("INVALID instance specific data <npp->pdata>"));
        retValue = NPERR_GENERIC_ERROR;
    } else {
        EvoPluginInstance* pluginObj = static_cast<EvoPluginInstance* >(npp->pdata);
        retValue = pluginObj->NPP_SetWindow(window);
    }
    WK_EXIT_DBG(("NPP_SetWindow Exit"));
    return retValue;
}

NPError NPP_NewStream(NPP npp, NPMIMEType type, NPStream *stream, NPBool seekable, uint16_t *stype)
{
    return NPERR_NO_ERROR;
}

NPError NPP_DestroyStream(NPP npp, NPStream *stream, NPReason reason)
{
    return NPERR_NO_ERROR;
}

int32_t NPP_WriteReady(NPP npp, NPStream *stream)
{
    return NPERR_NO_ERROR;
}

int32_t NPP_Write(NPP npp, NPStream *stream, int32_t offset, int32_t len, void *buffer)
{
    return NPERR_NO_ERROR;
}

void NPP_StreamAsFile(NPP npp, NPStream *stream, const char *fname)
{
}

void NPP_Print(NPP npp, NPPrint *platformPrint)
{
}


int16_t NPP_HandleEvent(NPP npp, void *event)
{
    NPError retValue = NPERR_NO_ERROR;

    WK_ENTRY_DBG(("Plugin Instance <NPP_HandleEvent> Enter"));

    if (npp == NULL){
        WK_ERROR_DBG(("INVALID instance <npp>"));
        retValue = NPERR_INVALID_INSTANCE_ERROR;
    } else if (npp->pdata == NULL){
        WK_ERROR_DBG(("INVALID instance specific data <npp->pdata>"));
        retValue = NPERR_GENERIC_ERROR;
    } else if (event == NULL) {
        WK_DBG(("NO EVENT RECIVED"));
    } else {
        EvoPluginInstance* pluginObj = static_cast<EvoPluginInstance* >(npp->pdata);
        retValue = pluginObj->NPP_HandleEvent(event);
    }

    WK_EXIT_DBG(("NPP_HandleEvent : Exit"));
    return retValue;
}

void NPP_URLNotify(NPP npp, const char *url, NPReason reason, void *notifyData)
{
}


NPError NPP_GetValue(NPP npp, NPPVariable variable, void *value)
{
    NPError retValue = NPERR_NO_ERROR;

    WK_ENTRY_DBG(("Plugin Instance <NPP_GetValue> Enter"));

    if (npp == NULL){
        WK_ERROR_DBG(("INVALID instance <npp>"));
        retValue = NPERR_INVALID_INSTANCE_ERROR;
    } else if (npp->pdata == NULL){
        WK_ERROR_DBG(("INVALID instance specific data <npp->pdata>"));
        retValue = NPERR_GENERIC_ERROR;
    } else {
        EvoPluginInstance* pluginObj = static_cast<EvoPluginInstance* >(npp->pdata);
        retValue = pluginObj->NPP_GetValue(variable, value);
    }
    WK_EXIT_DBG(("NPP_GetValue : Exit"));
    return retValue;
}

NPError NPP_SetValue(NPP npp, NPNVariable variable, void *value)
{
    return NPERR_NO_ERROR;
}


// *****************Plugin Specific functions for Only XP_UNIX***********************
#ifdef XP_UNIX
char* NP_GetMIMEDescription(void)
{
    WK_ENTRY_DBG(("<NP_GetMimeDescription>"));
    return const_cast<char*>(LEGACY_PLUGIN_MIMETYPE ":" LEGACY_PLUGIN_NAME_1 ":" LEGACY_PLUGIN_DESC_1 ";"
           VIDEOWINDOW_PLUGIN_MIMETYPE_1 ":" VIDEOWINDOW_PLUGIN_NAME_2 ":" VIDEOWINDOW_PLUGIN_DESC_2 ";"
           VIDEOWINDOW_PLUGIN_MIMETYPE_2 ":" VIDEOWINDOW_PLUGIN_NAME_2 ":" VIDEOWINDOW_PLUGIN_DESC_2);
}

NPError NP_GetValue(NPP instance, NPPVariable variable, void* value)
{
    WK_ENTRY_DBG(("Getting Name and Description of Plugin  <NP_GetValue> "));

    if (variable == NPPVpluginNameString)
    {
        *((char **)value) = const_cast<char*>("NDS extension plug-in");
    }
    else if (variable == NPPVpluginDescriptionString)
    {
        *((char **)value) = const_cast<char*>("Simple Netscape plug-in that offers NDS extensions");
    }

    return NPERR_NO_ERROR;
}
#endif
