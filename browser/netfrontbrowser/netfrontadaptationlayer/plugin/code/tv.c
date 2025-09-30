/*
	slim_nsplugin_tv.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "appevent.h"

#include <slim/libwww.h>
#include <slim/www/npglue.h>

typedef struct TTVPData_ {
    NPWindow *fNPWindow;
    slim_int fX;
    slim_int fY;
    slim_int fWidth;
    slim_int fHeight;
    NPMIMEType fMIMEType;
    NPStream *fStream;
    slim_char *fMessage;
}TTVPData;

static TTVPData f_tv_data;

static DavinciCanvas *f_ondvCanvas = NULL;

static slim_bool
TNSPlugin_InitializeTvClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    return slim_true;
}

static void
TNSPlugin_FinalizeTvClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    APIEnableVideoPlane(FALSE);
    Java_com_nds_core_VideoPlane_setVideoOutputWindow(NULL, 0, 0, 720, 570);
}

static void
EnableVideo(NPP instance)
{



        APIEnableStillPlane(FALSE);

        Java_com_nds_core_VideoPlane_setVideoOutputWindow(NULL, f_tv_data.fX, f_tv_data.fY, f_tv_data.fWidth, f_tv_data.fHeight);
        APIEnableVideoPlane(TRUE);

        APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN", f_tv_data.fX, f_tv_data.fY, f_tv_data.fWidth, f_tv_data.fHeight, &f_ondvCanvas);
        APIDavinci_SetBrushColorRGBA(f_ondvCanvas, 0xffffffff);
        APIDavinci_ClearRect(f_ondvCanvas, 0, 0, f_tv_data.fWidth, f_tv_data.fHeight);
        APIDavinci_DestroyCanvas(&f_ondvCanvas);
        f_ondvCanvas = NULL;

}


static NPError
tvNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
    TTVPData* tv_data = NULL;

    instance->pdata = NPN_MemAlloc(sizeof(TTVPData));
    if (instance->pdata == NULL)
    { 
        return NPERR_OUT_OF_MEMORY_ERROR;
    }

    tv_data = (TTVPData*)instance->pdata;
    tv_data->fMIMEType = pluginType;
    tv_data->fMessage = SLIM_T("");
    tv_data->fNPWindow = slim_nil;
    
    NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
    return NPERR_NO_ERROR;
}

static NPError
tvNPP_Destroy(NPP instance, NPSavedData** save)
{
    TTVPData *tv_data;
    tv_data = instance->pdata;
    NPN_MemFree(tv_data);
    return NPERR_NO_ERROR;
}

static void
tvProgress (NPP instance)
{
    TTVPData *p;
    TRect r;
    NPWindow *npwindow;
    p = instance->pdata;
    npwindow = p->fNPWindow;

    if (!npwindow || !npwindow->window)
        return;
    TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);

    APA_InvalRect(instance, p->fNPWindow->window, &r);
    APA_UpdateWindow(instance, p->fNPWindow->window);
}

static NPError
tvNPP_SetWindow(NPP instance, NPWindow* window)
{
    TRect out_rect;
    TTVPData *tv_data;

    if (APA_GetWindowRect(instance, &out_rect) == slim_true)
    {
        f_tv_data.fX = out_rect.fX;
        f_tv_data.fY = out_rect.fY;
        f_tv_data.fWidth = out_rect.fWidth;
        f_tv_data.fHeight = out_rect.fHeight;

        printf("Rect = %d:%d:%d:%d \n", f_tv_data.fX, f_tv_data.fY, f_tv_data.fWidth, f_tv_data.fHeight);
    }

    tv_data = instance->pdata;
    tv_data->fNPWindow = window;
    tv_data->fStream = slim_nil;

    APA_SetTimer(instance, 500, tvProgress);
    return NPERR_NO_ERROR;
}

static NPError
tvNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
                    uint16* stype)
{
    return NPERR_NO_ERROR;
}

static void
tvNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
    return ;
}

static NPError
tvNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
    return NPERR_NO_ERROR;
}

static int32
tvNPP_WriteReady(NPP instance, NPStream* stream)
{
    return 65535;
}

static int32
tvNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
    return 0;
}

static void
tvNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{


    TAWSEmbedWindow window;
    TTVPData *pdata;

    slim_char *mes;
    pdata = instance->pdata;
    window = pdata->fNPWindow->window;
    mes = pdata->fMessage;

    EnableVideo(instance);
    APA_KillTimer(instance);
}

static int16
tvNPP_HandleEvent(NPP instance, void* event)
{
    TAWSEvent *aws_event = (TAWSEvent*)event;
    TTVPData *pdata;

    NPWindow *npwindow;

    pdata = instance->pdata;
    npwindow = pdata->fNPWindow;

    switch(aws_event->fType) {
        case SLIM_EVENT_PAINT:
            tvNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
            break;
        case SLIM_EVENT_MOUSEDOWN:
            break;
        case SLIM_EVENT_KEYPRESS:
            switch(aws_event->fKeyCode){
            case SLIM_VK_G:
            case SLIM_VK_H:
            case SLIM_VK_P:
            case SLIM_VK_O:
                break;
            default:
                break;
            }
            break;

        default:
            break;
    }

    return slim_true;
}



static NPError
tvNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;

    err = NPERR_GENERIC_ERROR;

    return err;
}



slim_bool TNSPlugin_RegisterTvClass(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    plugin_class.fSize = sizeof(TNSPlugin_Class);
    plugin_class.fFlag = 0;
    plugin_class.fName = String_NewCS(SLIM_T("tv plugin name"));
    plugin_class.fDescription = String_NewCS(SLIM_T("tv plugin description"));
    plugin_class.fMIMEType = String_NewCS(SLIM_T("nds/tv"));
    plugin_class.fSuffixes = String_NewCS(SLIM_T("tv")); /* delimit by spaces or a comma. */
    plugin_class.fFileOpenName = String_NewCS(SLIM_T("tv plugin "));

    plugin_class.fClassInitProc = TNSPlugin_InitializeTvClass;
    plugin_class.fClassFinProc = TNSPlugin_FinalizeTvClass;
    plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
    plugin_class.fNPPFuncs.version = 0;
    plugin_class.fNPPFuncs.newp = tvNPP_New;
    plugin_class.fNPPFuncs.destroy = tvNPP_Destroy;
    plugin_class.fNPPFuncs.setwindow = tvNPP_SetWindow;
    plugin_class.fNPPFuncs.newstream = tvNPP_NewStream;
    plugin_class.fNPPFuncs.destroystream = tvNPP_DestroyStream;
    plugin_class.fNPPFuncs.asfile = tvNPP_StreamAsFile;
    plugin_class.fNPPFuncs.writeready = tvNPP_WriteReady;
    plugin_class.fNPPFuncs.write = tvNPP_Write;
    plugin_class.fNPPFuncs.event = tvNPP_HandleEvent;
    plugin_class.fNPPFuncs.getvalue = tvNPP_GetValue;

    if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
        && plugin_class.fSuffixes && plugin_class.fFileOpenName) {
        if (TNSPlugin_RegisterClass(self, &plugin_class))
            return slim_true;
    }

    return slim_false;
}



