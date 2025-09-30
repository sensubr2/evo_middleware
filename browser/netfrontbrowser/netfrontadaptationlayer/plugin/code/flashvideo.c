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
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin 
*  File Name           :  
*  Author              :  
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/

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
#include "appbase.h"

#include <slim/libwww.h>
#include <slim/www/npglue.h>

#include "netfrontdebug.h"

#if 1
    #define NF_DBG(x) printf x;printf("\n");
#else
    #define NF_DBG(x)
#endif

struct TFlashPData_ {
    NPWindow *fNPWindow;
    slim_int fX;
    slim_int fY;
    slim_int fWidth;
    slim_int fHeight;
    NPMIMEType fMIMEType;
    NPStream *fStream;
    slim_char *fMessage;
    TAWSDrawContext in_dc;
    unsigned char has_given_url;
};
typedef struct TFlashPData_ TFlashData;

static slim_bool
TNSPlugin_InitializeFlashClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class){
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);
    return slim_true;
}

static void
TNSPlugin_FinalizeFlashClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);
    Java_com_nds_core_VideoPlane_setVideoOutputWindow(NULL, 0, 0, 720, 570);
}

char video_url[1024];

int parse_fmt_map(char *fmt_map, int *fmts, int *num_fmts){
    char *t = NULL;
    *num_fmts = 0;
    printf("fmt_map = %s\n", fmt_map);

    t = strstr(fmt_map, "=");
    if(!t){
        printf("fmt map doesnt have = character\n");
        return -1;
    }

    t++;
    if(t[0] == '\0'){
        printf("fmt map doesnt have any formats specified\n");
        fmts[0] = 0;
        return 0;
    }

    while(t < (fmt_map + strlen(fmt_map))){
        char *t_int = NULL;
        char int_string[5];

        t_int  = t;
        t = strstr(t, "/");
        memcpy(int_string, t_int, (t - t_int));
        int_string[(t - t_int)] = '\0';
        fmts[*num_fmts] = atoi(t_int);
        (*num_fmts) += 1;
        printf("%d: fmt = %d\n", *num_fmts, fmts[*num_fmts - 1]);
        t = strstr(t, ",");
        if(!t)
            break;
        t++;
    }
    return 0;
}


static NPError
FlashNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
    TURLString url;
    slim_int charset, err;
    slim_int rc = 0;
    char video_id[64];
    char t[128];
    int fmt = 0;

    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);

    instance->pdata = NPN_MemAlloc(sizeof(TFlashData));
    if (instance->pdata == NULL)
    { 
        return NPERR_OUT_OF_MEMORY_ERROR;
    }
    for(; argc > 0; argc--, argn++, argv++) {
        printf("%d: [%s,%s]\n",argc, *argn, *argv);
        if(!strcmp(*argn, "flashvars")){
            char *prev_s = *argv, *cur_s = *argv;
            while(cur_s < (*argv + strlen(*argv))){
                cur_s = strstr(cur_s, "&");
                if(cur_s){
                cur_s++;
                if((cur_s[0] == 'f') &&
                    (cur_s[1] == 'm') &&
                    (cur_s[2] == 't') &&
                    (cur_s[3] == '_') &&
                    (cur_s[4] == 'm') &&
                    (cur_s[5] == 'a') &&
                    (cur_s[6] == 'p')){
                    char fmt_map[256];
                    int fmts[16];
                    int num_fmts = 0;
                    int i = 0;
                    
                    prev_s = cur_s;
                    cur_s = strstr(cur_s, "&");
                    memcpy(fmt_map, prev_s, cur_s - prev_s);
                    fmt_map[cur_s - prev_s] = '\0';
                    printf("\nfmt_map = %s\n", fmt_map);
                    parse_fmt_map(fmt_map, fmts, &num_fmts);
                    while(i < num_fmts){
                        if(fmts[i] == 35){
                            fmt = 35;
                        }else if(fmts[i] == 34){
                            fmt = (fmt == 35)?35:34;
                        }
                        i++;
                    }
                }
                if((cur_s[0] == 'v') && 
                    (cur_s[1] == 'i') &&
                    (cur_s[2] == 'd') &&
                    (cur_s[3] == 'e') &&
                    (cur_s[4] == 'o') &&
                    (cur_s[5] == '_') &&
                    (cur_s[6] == 'i') &&
                    (cur_s[7] == 'd')){
                    prev_s = cur_s;
                    cur_s = strstr(cur_s, "&");
                    memcpy(video_id, prev_s, cur_s - prev_s);
                    video_id[cur_s - prev_s] = '\0';
                    printf("\nvideo id = %s\n", video_id);
                }
                if((cur_s[0] == 't') &&
                   (cur_s[1] == '=')){
                    prev_s = cur_s;
                    cur_s = strstr(cur_s, "&");
                    memcpy(t, prev_s, cur_s - prev_s);
                    t[cur_s - prev_s] = '\0';
                    printf("t id = %s\n", t);
                    break;
                }
                }
            }
            if(fmt)
                sprintf(video_url, "http://www.youtube.com/get_video?%s&%s&fmt=%d", video_id, t, fmt);
            else
                video_url[0] = '\0';
            //printf("video url = %s\n", video_url);
        }
    }

    err = APA_MakePluginURL(instance, &url, &charset);
    if (err == SLIM_E_OK) 
    {
        TString_Unlock(url);
        TURLString_Delete(url);
    } 
    else if (err == SLIM_E_NOTFOUND) 
    {
        printf("PLUGIN: FLASH: No URL \n");
    }

    NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
    return NPERR_NO_ERROR;
}

static NPError
FlashNPP_Destroy(NPP instance, NPSavedData** save)
{
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);

    NPN_MemFree(instance->pdata);
    return NPERR_NO_ERROR;
}

static void
FlashWindowProgress (NPP instance)
{
    TFlashData *p;
    TRect r;
    NPWindow *npwindow;

    //printf("---  Flash window Progress\n");
    p = instance->pdata;
    npwindow = p->fNPWindow;
    p->fMessage = SLIM_T("progress");

    if (!npwindow || !npwindow->window)
        return;
    TRect_SetXYWH(&r, npwindow->x, npwindow->y, npwindow->width, npwindow->height);

    APA_FillRect(instance, p->fNPWindow->window, p->in_dc, &r, SLIM_COLOR_TRANSPARENT);
    APA_InvalRect(instance, p->fNPWindow->window, &r);
    APA_UpdateWindow(instance, p->fNPWindow->window);
}
static DavinciCanvas *f_ondvCanvas = NULL;
static DavinciFont *f_davincifont = NULL;

static int EnableVideo(int fX, int fY, int fWidth, int fHeight)
{
    slim_int status = 0;

    //printf("\n --- Enable vide entering\n");
    APIEnableStillPlane(FALSE);

    
    Java_com_nds_core_VideoPlane_setVideoOutputWindow(NULL, fX, fY, fWidth, fHeight);
    APIEnableVideoPlane(TRUE);

    if (f_ondvCanvas == NULL)
    {
        APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN", 0, fY, fWidth, fHeight, &f_ondvCanvas);
    }
    APIDavinci_SetBrushColorRGBA(f_ondvCanvas, 0xffffffff);
    APIDavinci_FillRect(f_ondvCanvas, fX, fY, fWidth, fHeight);
    status = APIDavinci_ClearRect(f_ondvCanvas, fX, fY, fWidth, fHeight);
    //printf("\n --- Enable video returning\n");
}

int WriteText(char *txt, int fX, int fY,int fWidth, int fHeight){
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);

    APIEnableVideoPlane(FALSE);
    
    if(f_davincifont == NULL){
        APIDavinci_CreateFont("VISIBLE FONT FLASH", 17, &f_davincifont);
    }
    if (f_ondvCanvas == NULL)
    {
        APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN", 0, fY, fWidth, fHeight, &f_ondvCanvas);
    }
    APIDavinci_SetFont(f_ondvCanvas, f_davincifont);
    APIDavinci_SetBrushColorRGBA(f_ondvCanvas, 0xffffffff);
    APIDavinci_DrawText(f_ondvCanvas, txt, fX, fY);
    return 0;
}

static NPError
FlashNPP_SetWindow(NPP instance, NPWindow* window)
{
    TRect out_rect;
    TFlashData *flash_data = (TFlashData *)instance->pdata;
    slim_int status = 0;
    static int width = 0;

    printf("\n ---- PLUGIN: FLASH: %s, Passed window x = %d, y = %d, wid = %d, hgt = %d\n", 
        __FUNCTION__, window->x, window->y, window->width, window->height);
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);

    flash_data->fX = window->x;
    flash_data->fY = window->y;
    flash_data->fWidth =window->width;
    flash_data->fHeight = window->height;

    /*if(!strlen(video_url)){
        printf("Nothing to be done when URL is null\n");
        char a[] = "Video Format not supported\n";
        WriteText(a, window->x, window->y, window->width, window->height);
        return 0;
    }*/

    flash_data->fNPWindow = window;
    flash_data->fStream = slim_nil;

    //APA_SetTimer(instance, 500, FlashWindowProgress);

    FlashWindowProgress(instance);
    //EnableVideo(window->x, window->y, window->width, window->height);
    return NPERR_NO_ERROR;
}

#include <fcntl.h>
#include <errno.h>


static NPError
FlashNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
                    uint16* stype)
{
    printf("---- PLUGIN : FLASH : %s, mime_type = %s, content_len = %d\n", __FUNCTION__, type, stream->end);
    TFlashData *p;
    p = instance->pdata;
    p->fStream = stream;
    p->has_given_url = 0;
    *stype = NP_NORMAL;

    return NPERR_NO_ERROR;
}

static void
FlashNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
   printf("---- PLUGIN : FLASH : %s, fname = %s\n", __FUNCTION__, fname);
   return;
}

static NPError
FlashNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
    printf("---- PLUGIN : FLASH : %s, reason = %s (%d)\n", 
        __FUNCTION__, (reason == NPRES_DONE)?"SuccessCompletion":"Error", reason);
    TFlashData *p = instance->pdata;
    p->fStream = slim_nil;

    printf("\n ----- %s: Before calling close_flv\n", __FUNCTION__);
    close_flv();
    return NPERR_NO_ERROR;
}

static int32
FlashNPP_WriteReady(NPP instance, NPStream* stream)
{
   // printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);

    return 65535;
}

static int32
FlashNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
   // printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);

    TFlashData *p;
    p = instance->pdata;        
    return 0;
}

static void
FlashPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
    TFontStyle font_style;
    TAWSFont font;
    TAWSEmbedWindow window;
    TFlashData *pdata;
    slim_int charset;
    TRect out_rect;
    int rc = 0;
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);
    
    pdata = instance->pdata;
    window = pdata->fNPWindow->window;
    //mes = pdata->fMessage;
    pdata->in_dc = in_dc;
    TNSPlugin_Instance *plugin_instance;

    plugin_instance = (TNSPlugin_Instance *)instance->ndata;


    APA_KillTimer(instance);
    APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_TRANSPARENT);
    printf("\n ---- %s: Before calling get_flv, video_url = %s\n", __FUNCTION__, video_url);
    TNSPlugin_InstanceRectOfViewport(plugin_instance->fNSPlugin, plugin_instance->fNPInstancePix, &out_rect);
    printf("\n ---- %s, TNSPlugin_InstanceRectOfViewport x = %d, y = %d, wid = %d, hgt = %d\n", 
        __FUNCTION__, out_rect.fX, out_rect.fY, out_rect.fWidth, out_rect.fHeight);

    if(out_rect.fY < 0)
        out_rect.fY = 118;

    if(!strlen(video_url)){
        printf("Nothing to be done when URL is null\n");
        char a[] = "Video Format not supported\n";

        APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_WHITE);
        WriteText(a, out_rect.fX, out_rect.fY, out_rect.fWidth, out_rect.fHeight);
        return 0;
    }

    EnableVideo(out_rect.fX, out_rect.fY, out_rect.fWidth, out_rect.fHeight);

    if(!pdata->has_given_url){
        rc = get_flv(video_url); 
        printf("get_flv returned %d\n", rc);
        pdata->has_given_url = 1;
    }
}


static int16
FlashNPP_HandleEvent(NPP instance, void* event)
{
    TAWSEvent *aws_event = (TAWSEvent*)event;
    TFlashData *pdata;
    TRect r;
    NPWindow *npwindow;

    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);
    pdata = instance->pdata;
    npwindow = pdata->fNPWindow;
    pdata->in_dc = aws_event->fAWSDC;


    switch(aws_event->fType) {
        case SLIM_EVENT_PAINT:
            FlashPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
            break;
        case SLIM_EVENT_MOUSEDOWN:
            break;
        case SLIM_EVENT_KEYPRESS:
            printf("PLUGIN: TV: Key event received \n");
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
#if 0
    
#else
    //printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);
    return slim_true;
#endif
}

static NPError
FlashNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
#if 0
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
    TNDCObjectInfo object;
    TNDCMethodInfo method[1];
    TNDCPropInfo prop[2];

    if (variable == NPPVpluginNF3DirectConnect) {
        slim_memset(method, 0, sizeof(method));
        method[0].fMethodName = SLIM_T("launch");
        method[0].fMethodProc = smpNDCMethod_launch;
        method[0].fUserData = (slim_opaque)SLIM_T("method launch");
    
        slim_memset(prop, 0, sizeof(prop));
        prop[0].fPropName = SLIM_T("xpos");
        prop[0].fGetterProc = tvNDCGetter_xpos;
        prop[0].fSetterProc = tvNDCSetter_xpos;
        prop[0].fUserData = (slim_opaque)SLIM_T("prop xpos");

        prop[1].fPropName = SLIM_T("evt");
        prop[1].fGetterProc = tvNDCGetter_evt;
        prop[1].fSetterProc = tvNDCSetter_evt;
        prop[1].fUserData = (slim_opaque)SLIM_T("prop evt");

        slim_memset(&object, 0, sizeof(object));
        object.fMethods = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fProps = SLIM_ARRAYSIZE(prop);
        object.fPropList = prop;
        object.fUserData = (slim_opaque)SLIM_T("object userdata");
        err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
    err = NPERR_GENERIC_ERROR;

    return err;
#else
    printf("---- PLUGIN : FLASH : %s\n", __FUNCTION__);
    return NPERR_NO_ERROR;
#endif
}

slim_bool
TNSPlugin_RegisterFlashClass(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    plugin_class.fSize = sizeof(TNSPlugin_Class);
    plugin_class.fFlag = 0;
    plugin_class.fName = String_NewCS(SLIM_T("Shockwave Flash"));
    plugin_class.fDescription = String_NewCS(SLIM_T("v10.0.12.36"));
    plugin_class.fMIMEType = String_NewCS(SLIM_T("application/x-shockwave-flash"));
    plugin_class.fSuffixes = String_NewCS(SLIM_T("swf flv")); /* delimit by spaces or a comma. */
    plugin_class.fFileOpenName = String_NewCS(SLIM_T("flash plugin file (*.swf)"));

    plugin_class.fClassInitProc = TNSPlugin_InitializeFlashClass;
    plugin_class.fClassFinProc = TNSPlugin_FinalizeFlashClass;
    plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
    plugin_class.fNPPFuncs.version = 0;
    plugin_class.fNPPFuncs.newp = FlashNPP_New;
    plugin_class.fNPPFuncs.destroy = FlashNPP_Destroy;
    plugin_class.fNPPFuncs.setwindow = FlashNPP_SetWindow;
    plugin_class.fNPPFuncs.newstream = FlashNPP_NewStream;
    plugin_class.fNPPFuncs.destroystream = FlashNPP_DestroyStream;
    plugin_class.fNPPFuncs.asfile = FlashNPP_StreamAsFile;
    plugin_class.fNPPFuncs.writeready = FlashNPP_WriteReady;
    plugin_class.fNPPFuncs.write = FlashNPP_Write;
    plugin_class.fNPPFuncs.event = FlashNPP_HandleEvent;
    plugin_class.fNPPFuncs.getvalue = FlashNPP_GetValue;

    if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
        && plugin_class.fSuffixes && plugin_class.fFileOpenName) {
        if (TNSPlugin_RegisterClass(self, &plugin_class)){
            printf("\n ---- BABU: TNSPlugin_RegisterClass successfull for FLASH\n");
            return slim_true;
        }else{
            printf("\n ---- BABU: TNSPlugin_RegisterClass failed for FLASH\n");
            return slim_false;
        }
    }else{
        printf("\n ----- BABU: %s:%d\n", __FUNCTION__, __LINE__);
        return slim_false;
    }

}


