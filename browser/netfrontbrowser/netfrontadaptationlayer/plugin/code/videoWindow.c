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
*  Task/Module Name    :  Netfront Plugin - video plugin
*  File Name           :  videoWindow.c
*  Author              :  vinodm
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

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"

#define NO_OF_ARGUMENT_IN_SET_SIZE (4)
#define NO_OF_ARGUMENT_IN_ENABLE_VIDEO (1)
#define NETFROMT_VIDEO_WINDOW_TIME_OUT (500)
#define VIDEO_WINDOW_PLUGIN_VERSION (0)
#define VIDEO_WINDOW_PLUGIN_MAX_API_NO (2)



typedef struct WindowRect_
{
    USHORT x;
    USHORT y;
    USHORT width;
    USHORT height;

}WindowRect;



typedef struct VideoWindowData_
{
    WindowRect  inputWindow;
    WindowRect  outputWindow;
    NPWindow    *NpWindow;

}VideoWindowData;


enum{
VIDEO_WINDOW_X = 0,
VIDEO_WINDOW_Y,
VIDEO_WINDOW_WIDTH,
VIDEO_WINDOW_HEIGHT
};


static BOOLEAN f_haveOutputWindow = FALSE;
static BOOLEAN f_haveInputWindow  = FALSE;

static VideoWindowData f_VideoWindowData;
static TNDCValue       f_VideoWindowObj;

static BOOLEAN f_is_ObjCreated       = FALSE;
static BOOLEAN f_is_Enable           = FALSE;


static slim_bool
VideoWindow_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    slim_bool ret = slim_true;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_InitializeClass : Enter"));

    f_VideoWindowData.outputWindow.x      = 0;
    f_VideoWindowData.outputWindow.y      = 0;
    f_VideoWindowData.outputWindow.width  = 0;
    f_VideoWindowData.outputWindow.height = 0;

    f_VideoWindowData.inputWindow.x      = 0;
    f_VideoWindowData.inputWindow.y      = 0;
    f_VideoWindowData.inputWindow.width  = 0;
    f_VideoWindowData.inputWindow.height = 0;

    f_VideoWindowData.NpWindow = NULL;
    f_is_ObjCreated        = FALSE;
    f_haveOutputWindow   = FALSE;
    f_haveInputWindow    = FALSE;
    f_is_Enable          = FALSE;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_InitializeClass : ret:%d Exit",ret));

    return ret;
}

static void
VideoWindow_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_FinalizeClass : Enter"));

    f_VideoWindowData.outputWindow.x      = 0;
    f_VideoWindowData.outputWindow.y      = 0;
    f_VideoWindowData.outputWindow.width  = 0;
    f_VideoWindowData.outputWindow.height = 0;

    f_VideoWindowData.inputWindow.x      = 0;
    f_VideoWindowData.inputWindow.y      = 0;
    f_VideoWindowData.inputWindow.width  = 0;
    f_VideoWindowData.inputWindow.height = 0;

    f_VideoWindowData.NpWindow = NULL;
    f_is_ObjCreated        = FALSE;
    f_haveOutputWindow   = FALSE;
    f_haveInputWindow    = FALSE;
    f_is_Enable          = FALSE;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_FinalizeClass : Exit"));
}


static NPError
VideoWindow_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;
    VideoWindowData *videoWindowData = NULL;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_New : Enter"));

    if(instance != slim_nil)
    {

        instance->pdata  = NPN_MemAlloc(sizeof(VideoWindowData));
        if(instance->pdata == NULL)
        {
            ret = NPERR_OUT_OF_MEMORY_ERROR;
        }
        else
        {
            ret = NPERR_NO_ERROR;

            videoWindowData = instance->pdata;
            videoWindowData->NpWindow = slim_nil;
            NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
        }
    }

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_New : ret:%d exit",ret));

    return ret;
}

static NPError
VideoWindow_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;
    VideoWindowData *videoWindowData = NULL;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_Destroy : Enter"));

    videoWindowData = instance->pdata;
    if(videoWindowData != NULL)
    {
        NPN_MemFree(videoWindowData);
        instance->pdata = slim_nil;
    }

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_Destroy : ret: %d Exit",ret));

    return ret;
}


static void
videoWindowProgress (NPP instance)
{
    VideoWindowData *videoWindowData = NULL;
    TRect r;
    NPWindow *NpWindow = NULL;

    NF_PLUGIN_DBG(("VideoWindow.c : videoWindowProgress : Enter"));

    videoWindowData = instance->pdata;
    if(videoWindowData != NULL)
    {
        NpWindow  = videoWindowData->NpWindow;
        if(NpWindow != NULL && NpWindow->window != NULL)
        {
            TRect_SetXYWH(&r, NpWindow->x, NpWindow->y, NpWindow->width, NpWindow->height);
            APA_InvalRect(instance, videoWindowData->NpWindow->window, &r);
            APA_UpdateWindow(instance, videoWindowData->NpWindow->window);
        }
    }

    NF_PLUGIN_DBG(("VideoWindow.c : videoWindowProgress : Exit"));
}



static NPError
VideoWindow_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;
    TRect rect;
    VideoWindowData *videoWindowData = NULL;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_SetWindow : Enter"));

    if(instance != slim_nil)
    {
        videoWindowData = instance->pdata;
        if(videoWindowData != NULL)
        {
            if (APA_GetWindowRect(instance, &rect) == slim_true)
            {
                f_VideoWindowData.outputWindow.x      = rect.fX;
                f_VideoWindowData.outputWindow.y      = rect.fY;
                f_VideoWindowData.outputWindow.width  = rect.fWidth;
                f_VideoWindowData.outputWindow.height = rect.fHeight;

                f_VideoWindowData.NpWindow = videoWindowData->NpWindow = window;
                APA_SetTimer(instance, NETFROMT_VIDEO_WINDOW_TIME_OUT, videoWindowProgress);
                ret = NPERR_NO_ERROR;
            }

        }
    }

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_SetWindow : ret:%d Exit",ret));

    return ret;
}


static void EnableVideoWindow(NPP instance)
{
    STATUS status = ERROR;
    TRect rect ;
    TRect viewrect;
    TRect intersect_rect = {0};
    TRect viewArea = {0};

    NF_PLUGIN_DBG(("VideoWindow.c : EnableVideoWindow : Enter"));

    APA_GetViewportRect(instance, &viewrect);
    if (APA_GetWindowRect(instance, &rect) == slim_true)
    {
        f_VideoWindowData.outputWindow.x      = rect.fX;
        f_VideoWindowData.outputWindow.y      = rect.fY;
        f_VideoWindowData.outputWindow.width  = rect.fWidth;
        f_VideoWindowData.outputWindow.height = rect.fHeight;
        status = OK;
    }

    if (TRect_IsRectIn(&viewrect, &rect) == slim_true)
    {
        viewArea.fHeight = rect.fHeight;
        viewArea.fWidth  = rect.fWidth;
        viewArea.fX      = rect.fX - viewrect.fX + NF_PANEL_XPOS;
        viewArea.fY      = rect.fY - viewrect.fY + NF_PANEL_YPOS;
        status = OK;
    }
    else
    {
        TRect_IntersectRect(&rect, &viewrect, &intersect_rect);
        if (intersect_rect.fHeight >= rect.fHeight)
        {
            viewArea.fHeight = intersect_rect.fHeight;
        }
        else
        {
            if ((intersect_rect.fHeight + NF_PANEL_YPOS) >= rect.fHeight)
            {
                viewArea.fHeight = rect.fHeight;
            }
            else
            {
                viewArea.fHeight = intersect_rect.fHeight ;
            }
        }

        if (intersect_rect.fWidth >= rect.fWidth)
        {
            viewArea.fWidth = intersect_rect.fWidth;
        }
        else
        {
            if ((intersect_rect.fWidth + NF_PANEL_XPOS) >= rect.fWidth)
            {
                viewArea.fWidth = rect.fWidth;
            }
            else
            {
                viewArea.fWidth = intersect_rect.fWidth ;
            }
        }

        if (rect.fY > viewrect.fY)
        {
            viewArea.fY = rect.fY - viewrect.fY +  NF_PANEL_YPOS;;
        }
        else
        {
            viewArea.fY = NF_PANEL_YPOS;
        }

        if (rect.fX > viewrect.fX)
        {
            viewArea.fX =  rect.fX - viewrect.fX +  NF_PANEL_XPOS;;
        }
        else
        {
            viewArea.fX =  NF_PANEL_XPOS;
        }
        status = OK;
    }


    if(status == OK)
    {
        DavinciCanvas *canvas = NetfrontWaveGetOnScreenCanvas();
        if(canvas != NULL)
            {
                USHORT height = viewArea.fHeight;
                USHORT width  = viewArea.fWidth;

                status = APISetOutputVideoWindow(viewArea.fX ,viewArea.fY ,width, height );
                if ( status == OK )
                {
                    f_haveOutputWindow = TRUE;
                    status = APIEnableIOVideoWindows(f_haveInputWindow,f_haveOutputWindow);
                    if(status == OK)
                    {
                        APIDavinci_SetBrushColorRGBA(canvas, 0xffffffff);
                        APIDavinci_ClearRect(canvas, viewArea.fX  ,viewArea.fY , width, height );



                    }
                    NF_PLUGIN_DBG(("VideoWindow.c : EnableVideoWindow: APIEnableIOVideoWindows status:%d ",status));
                }
                NF_PLUGIN_DBG(("VideoWindow.c : EnableVideoWindow: APISetOutputVideoWindow status:%d ",status));
            }

    }

     NF_PLUGIN_DBG(("VideoWindow.c : EnableVideoWindow : Exit"));
}


static void
VideoWindow_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
    if(f_is_ObjCreated)
    {
        EnableVideoWindow(instance);
        APA_KillTimer(instance);
    }

}


static int16
VideoWindow_HandleEvent(NPP instance, void* event)
{

    TAWSEvent *aws_event = (TAWSEvent*)event;

    switch(aws_event->fType)
    {
        case SLIM_EVENT_PAINT:
             VideoWindow_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
        break;
    }
    return slim_true;
}


static slim_int
VideoWindowMethod_setInputVideoWindowSize(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindowMethod_setInputVideoWindowSize : Enter"));

    if(in_argc != NO_OF_ARGUMENT_IN_SET_SIZE)
    {
        ret = SLIM_E_GENERIC;
    }
    else
    {
        f_VideoWindowData.inputWindow.x = atoi(in_argv[VIDEO_WINDOW_X]);
        f_VideoWindowData.inputWindow.y = atoi(in_argv[VIDEO_WINDOW_Y]);

        f_VideoWindowData.inputWindow.width  = atoi(in_argv[VIDEO_WINDOW_WIDTH]);
        f_VideoWindowData.inputWindow.height = atoi(in_argv[VIDEO_WINDOW_HEIGHT]);


        status = APISetInputVideoWindow( f_VideoWindowData.inputWindow.x, f_VideoWindowData.inputWindow.y, f_VideoWindowData.inputWindow.width, f_VideoWindowData.inputWindow.height );
        if ( status == OK )
        {
            f_haveInputWindow = TRUE;
            status = APIEnableIOVideoWindows(f_haveInputWindow,f_haveOutputWindow);
        }
        if(status != OK)
        {
            ret = SLIM_E_GENERIC;
        }
    }

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindowMethod_setInputVideoWindowSize : ret:%d Exit",ret));

    return ret;
}


static slim_int
VideoWindowMethod_enableVideoWindow(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret  = SLIM_E_GENERIC;
    STATUS status = ERROR;

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindowMethod_enableVideoWindow : Enter"));

    if(in_argc == NO_OF_ARGUMENT_IN_ENABLE_VIDEO)
    {
        if(strcmp(in_argv[0],"true") == 0 )
        {
            status = APIEnableVideoPlane(TRUE);
            f_is_Enable = TRUE;
        }
        else if(strcmp(in_argv[0],"false") == 0)
        {
            status = APIEnableVideoPlane(FALSE);
            f_is_Enable = FALSE;
        }

        if(status == OK)
        {
            ret = SLIM_E_OK;
        }
    }

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindowMethod_enableVideoWindow : ret: %d Exit",ret));

    return ret;
}



static slim_int
VideoWindowMethod_getVideoWindowObject(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    TNDCObjectInfo object;
    TNDCMethodInfo method[VIDEO_WINDOW_PLUGIN_MAX_API_NO];
    slim_int ret = SLIM_E_OK;
    slim_pix ndc = slim_pix_nil;
    
    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindowMethod_getVideoWindowObject : Enter"));

    if(f_is_ObjCreated == FALSE)
    {

        slim_memset(method, 0, sizeof(method));
        memset(&f_VideoWindowObj,0,sizeof(f_VideoWindowObj));

        method[0].fMethodName = SLIM_T("setInputVideoWindowSize");
        method[0].fMethodProc = VideoWindowMethod_setInputVideoWindowSize;
        method[0].fUserData   = (slim_opaque)SLIM_T("method setVideoWindowSize");

        method[1].fMethodName = SLIM_T("enableVideoWindow");
        method[1].fMethodProc = VideoWindowMethod_enableVideoWindow;
        method[1].fUserData   = (slim_opaque)SLIM_T("method enableVideoWindow");

        slim_memset(&object, 0, sizeof(object));

        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;

        ret = NFWRAP_APA_NewNDCObject(instance, &object, &f_VideoWindowObj, &ndc, NFPLUGIN_NDCDeleteCallback);

    }
    if(ret == SLIM_E_OK)
    {
        f_is_ObjCreated = TRUE;
        out_result->uObject.fType   = f_VideoWindowObj.uObject.fType;
        out_result->uObject.fObject = f_VideoWindowObj.uObject.fObject;
    }

    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindowMethod_getVideoWindowObject : ret:%d Exit",ret));

    return ret;
}


static NPError
VideoWindow_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[1];
    slim_pix ndc = slim_pix_nil;
    
    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_GetValue : Enter"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        method[0].fMethodName = SLIM_T("getVideoWindowObject");
        method[0].fMethodProc = VideoWindowMethod_getVideoWindowObject;
        method[0].fUserData   = (slim_opaque)SLIM_T("new object ");

        slim_memset(&object, 0, sizeof(object));

        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        err = NPERR_GENERIC_ERROR;
    }


    NF_PLUGIN_DBG(("VideoWindow.c : VideoWindow_GetValue : err:%d Exit",err));

    return err;
}





slim_bool NDS_NF_RegisterVideoWindow(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;


    NF_PLUGIN_DBG(("VideoWindow.c : NDS_NF_RegisterVideoWindow : Enter"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("videoWindow"));

        plugin_class.fDescription  = String_NewCS(SLIM_T("it shows the video window"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/videoWindow"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("videoWindow"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("videoWindow"));

        plugin_class.fClassInitProc    = VideoWindow_InitializeClass;
        plugin_class.fClassFinProc     = VideoWindow_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = VIDEO_WINDOW_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = VideoWindow_New;
        plugin_class.fNPPFuncs.destroy   = VideoWindow_Destroy;
        plugin_class.fNPPFuncs.setwindow = VideoWindow_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = VideoWindow_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = VideoWindow_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }


    NF_PLUGIN_DBG(("VideoWindow.c : NDS_NF_RegisterVideoWindow : ret: %d Exit",ret));

    return ret;

}

void VideoWindow_RestoreState(void)
{


    if(f_is_ObjCreated)
    {

        APIEnableVideoPlane(f_is_Enable);

    }

}
