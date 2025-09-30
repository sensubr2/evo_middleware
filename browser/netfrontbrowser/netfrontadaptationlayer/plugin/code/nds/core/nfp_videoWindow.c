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
#include "davinciapi_type.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "nfplugin.h"

#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"
#include "nfvideo.h"
#include "nfp_videowindow.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)              NF_PLUGIN_DBG(params)
#else
    #define NF_DBG(params)              /* NOP */
#endif /* NF_DEBUG */

#define NO_OF_ARGUMENT_IN_SET_SIZE      (4)
#define NO_OF_ARGUMENT_IN_ENABLE_VIDEO  (1)
#define VIDEO_WINDOW_PLUGIN_VERSION     (0)
#define VIDEO_WINDOW_PLUGIN_MAX_API_NO  (3)

enum
{
    VIDEO_WINDOW_X = 0,
    VIDEO_WINDOW_Y,
    VIDEO_WINDOW_WIDTH,
    VIDEO_WINDOW_HEIGHT
};

#ifdef NDS_SLIM_CONFIG_LOOM
static SII_ROM jsbFNativeFunctionProc f_ProcArray[] =
{
    jsbFBindObject_DOMMethodCommon_PrepareFrameData,
    DOMUtil_ToStringProgressive0,
    DOMUtil_ToStringProgressive1,
    DOMUtil_ToStringProgressive2,
    DOMUtil_ToStringProgressive3,
    jsbFBindObject_DOMMethodCommon_Call,
};
#endif /* NDS_SLIM_CONFIG_LOOM */

static BOOLEAN f_is_videowindow_used = FALSE;

static slim_bool VideoWindow_InitializeClass( _in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static void VideoWindow_FinalizeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static NPError VideoWindow_New(_in_ NPMIMEType pluginType, _in_ NPP instance,
    _in_ uint16 mode, _in_ int16 argc, _in_ char *argn[], _in_ char *argv[], _in_ NPSavedData *saved);

static NPError VideoWindow_Destroy(_in_ NPP instance, _in_ NPSavedData **save);

static NPError VideoWindow_GetValue(_in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value);

static int16 VideoWindow_HandleEvent(_in_ NPP instance, _in_ void *event);

static NPError VideoWindow_SetWindow(_in_ NPP instance, _in_ NPWindow *window);

static slim_int VideoWindowMethod_setInputVideoWindow(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

static slim_int VideoWindowMethod_enableVideoWindow(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

static slim_int VideoWindowMethod_setOutputVideoWindow(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

static void ResetVideoWindowData(void);
static void GetVideoBounds(NPP instance, TRect *viewarea_rect);

/*****************************************************************************
* Function Name :   NDS_NF_RegisterVideoWindow
* Description   :   Register the video window plugin to netfront engine
* Parameters    :   TNSPlugin *self
* Changes       :   
* Returns       :   slim_true : plug-in registeration is succesful
*                   slim_false: unable to register plug-in
*****************************************************************************/
slim_bool NDS_NF_RegisterVideoWindow(_in_ TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status   = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterVideoWindow"));
    NF_PARAM_DBG(("NDS_NF_RegisterVideoWindow: self[%p]", self));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (slim_nil != self)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;

        plugin_class.fName         = String_NewCS(SLIM_T("videoWindow"));
        plugin_class.fDescription  = String_NewCS(SLIM_T("it shows the video window"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-videoWindow | application/x-nds-videowindow"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("videoWindow | nds-videowindow"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("videoWindow | nds-videowindow"));

        plugin_class.fClassInitProc      = VideoWindow_InitializeClass;
        plugin_class.fClassFinProc       = VideoWindow_FinalizeClass;

        plugin_class.fNPPFuncs.version   = VIDEO_WINDOW_PLUGIN_VERSION;
        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);

        plugin_class.fNPPFuncs.newp      = VideoWindow_New;
        plugin_class.fNPPFuncs.destroy   = VideoWindow_Destroy;

        plugin_class.fNPPFuncs.getvalue  = VideoWindow_GetValue;
        plugin_class.fNPPFuncs.event     = VideoWindow_HandleEvent;
        plugin_class.fNPPFuncs.setwindow = VideoWindow_SetWindow;

        plugin_class.fNPPFuncs.newstream     = slim_nil;
        plugin_class.fNPPFuncs.destroystream = slim_nil;

        plugin_class.fNPPFuncs.asfile     = slim_nil;
        plugin_class.fNPPFuncs.write      = slim_nil;
        plugin_class.fNPPFuncs.writeready = slim_nil;

        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                nfp_status = slim_true;
            }
            else
            {
                NF_ERROR_DBG(("NDS_NF_RegisterVideoWindow: TNSPlugin_RegisterClass failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterVideoWindow: NULL value passed to plugin_class member(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterVideoWindow: self is NULL"));
    }

    NF_DBG(("NDS_NF_RegisterVideoWindow: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterVideoWindow"));
    return(nfp_status);
}

/* Application has get the focus & used video window retain it */
void VideoWindow_ClearAllState(void)
{
    NF_ENTRY_DBG(("VideoWindow_ClearAllState"));

    f_is_videowindow_used = FALSE;

    NF_EXIT_DBG(("VideoWindow_ClearAllState"));
}

/* Maintain the state of video window in case of zoom */
void VideoWindow_RestoreState(void)
{
    NF_ENTRY_DBG(("VideoWindow_RestoreState"));

    NFVIDEO_EnableWindow(NFVIDEO_IsWindowEnabled());

    NF_EXIT_DBG(("VideoWindow_RestoreState"));
}

/*
 * In overlay scenario both EPG & HTML Application is using video plane,
 * to maintain the state we need to know if HTML Application has used VOD application
 */
BOOLEAN VideoWindow_IsUsed(void)
{
    NF_DBG(("VideoWindow_IsUsed: f_is_videowindow_used[%d]", f_is_videowindow_used));

    return(f_is_videowindow_used);
}

/*****************************************************************************
* Function Name :   VideoWindow_InitializeClass
* Description   :   initialize the plugin
* Parameters    :   
* Changes       :   
* Returns       :   slim_true : if init is succesful
*                   slim_false: if init fails
*****************************************************************************/
static slim_bool VideoWindow_InitializeClass( _in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    slim_bool nfp_status = slim_true;

    NF_ENTRY_DBG(("VideoWindow_InitializeClass"));
    NF_PARAM_DBG(("VideoWindow_InitializeClass: self[%p] class_pix[%p] class[%p]",
        self, class_pix, class));

    ResetVideoWindowData();

    NF_DBG(("VideoWindow_InitializeClass: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("VideoWindow_InitializeClass"));
    return(nfp_status);
}

/*****************************************************************************
* Function Name :   VideoWindow_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   
* Changes       :   
* Returns       :   
*****************************************************************************/
static void VideoWindow_FinalizeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("VideoWindow_FinalizeClass"));
    NF_PARAM_DBG(("VideoWindow_FinalizeClass: self[%p] class_pix[%p] class[%p]",
        self, class_pix, class));

    ResetVideoWindowData();

    NF_EXIT_DBG(("VideoWindow_FinalizeClass"));
}

/*****************************************************************************
* Function Name :   VideoWindow_New
* Description   :   This method is called when html page creates the IPConfig plugin
* Parameters    :   NPMIMEType  pluginType : mime type
*                   NPP         instance   : instance of plugin
*                   uint16      mode       : mode of plugin
*                   int16       argc       : number of attributes in object tag
*                   char        *argn[]    : attribute name
*                   char        *argv[]    : value of attributes
*                   NPSavedData *saved     : inforamtion needs to save
* Changes       :   
* Returns       :   NPError: Error value suggest failure in creation of object
*                            while NPERR_NO_ERROR suggest object created successfully
*****************************************************************************/
static NPError VideoWindow_New(_in_ NPMIMEType pluginType, _in_ NPP instance,
    _in_ uint16 mode, _in_ int16 argc, _in_ char *argn[], _in_ char *argv[], _in_ NPSavedData *saved)
{
    NPError         nfp_error         = NPERR_INVALID_INSTANCE_ERROR;

    NF_ENTRY_DBG(("VideoWindow_New"));
    NF_PARAM_DBG(("VideoWindow_New: pluginType[%p] instance[%p] mode[%d] argc[%d]"
        "argn[%p] argv[%p] saved[%p]", pluginType, instance, mode, argc, argn, argv, saved));

    if (slim_nil != instance)
    {
        nfp_error = NPERR_NO_ERROR;

                NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
                f_is_videowindow_used = TRUE;

        NFVIDEO_OpenWindow();
    }
    else
    {
        NF_ERROR_DBG(("VideoWindow_New: instance is NULL"));
        nfp_error = NPERR_INVALID_INSTANCE_ERROR;
    }

    NF_DBG(("VideoWindow_New: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("VideoWindow_New"));
    return(nfp_error);
}

/*****************************************************************************
* Function Name :   VideoWindow_Destroy
* Description   :   This method is called when IPConfig plugin removed
* Parameters    :   NPP         instance : instance of plugin
*                   NPSavedData **save   : saved data to plug-in, need to remove
* Changes       :   
* Returns       :   NPError: Error value suggest failure in freeing the object
*                            while NPERR_NO_ERROR suggest object freed successfully
*****************************************************************************/
static NPError VideoWindow_Destroy(_in_ NPP instance, _in_ NPSavedData **save)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("VideoWindow_Destroy"));
    NF_PARAM_DBG(("VideoWindow_Destroy: instance[%p] save[%p]", instance, save));

    if (slim_nil != instance)
    {
        NFVIDEO_CloseWindow();
    }
    else
    {
        NF_ERROR_DBG(("VideoWindow_Destroy: instance is NULL"));
        nfp_error = NPERR_INVALID_INSTANCE_ERROR;
    }

    NF_DBG(("VideoWindow_Destroy: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("VideoWindow_Destroy"));
    return(nfp_error);
}

/*****************************************************************************
* Function Name :   VideoWindow_GetValue
* Description   :   This method used to register plugin-object with netfront
* Parameters    :   NPP         instance   : instance of plugin
*                   NPPVariable variable   : plugin variable
*                   void        *ret_value : return value
* Changes       :   
* Returns       :   NPError: Error value suggest failure
*                            while NPERR_NO_ERROR suggest success
*****************************************************************************/
static NPError VideoWindow_GetValue(_in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value)
{
    TNDCMethodInfo method[VIDEO_WINDOW_PLUGIN_MAX_API_NO];
    TNDCObjectInfo object;
    NPError        nfp_error = NPERR_NO_ERROR;
    slim_pix ndc = slim_pix_nil;
    
    NF_ENTRY_DBG(("VideoWindow_GetValue"));
    NF_PARAM_DBG(("VideoWindow_GetValue: instance[%p] variable[%d] ret_value[%p]",
        instance, variable, ret_value));

    if (slim_nil != instance)
    {
        if (NPPVpluginNF3DirectConnect == variable)
        {
            slim_memset(method, 0, sizeof(method));
            slim_memset(&object, 0, sizeof(object));

            method[0].fMethodName         = SLIM_T("setInputVideoWindow");
            method[0].fMethodProc         = VideoWindowMethod_setInputVideoWindow;
            method[0].fUserData           = (slim_opaque)SLIM_T("method setInputVideoWindow");
#ifdef NDS_SLIM_CONFIG_LOOM
            method[0].fCallProcArray      = f_ProcArray;
            method[0].fConstructProcArray = slim_nil;
#endif /* NDS_SLIM_CONFIG_LOOM */

            method[1].fMethodName         = SLIM_T("enableVideoWindow");
            method[1].fMethodProc         = VideoWindowMethod_enableVideoWindow;
            method[1].fUserData           = (slim_opaque)SLIM_T("method enableVideoWindow");
#ifdef NDS_SLIM_CONFIG_LOOM
            method[1].fCallProcArray      = f_ProcArray;
            method[1].fConstructProcArray = slim_nil;
#endif /* NDS_SLIM_CONFIG_LOOM */

            method[2].fMethodName         = SLIM_T("setOutputVideoWindow");
            method[2].fMethodProc         = VideoWindowMethod_setOutputVideoWindow;
            method[2].fUserData           = (slim_opaque)SLIM_T("method setOutputVideoWindow");
#ifdef NDS_SLIM_CONFIG_LOOM
            method[2].fCallProcArray      = f_ProcArray;
            method[2].fConstructProcArray = slim_nil;
#endif /* NDS_SLIM_CONFIG_LOOM */

            object.fMethodList = method;
            object.fMethods    = SLIM_ARRAYSIZE(method);
            object.fUserData   = (slim_opaque)SLIM_T("object userdata");
            nfp_error =  NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
  
            if (NPERR_NO_ERROR != nfp_error)
            {
                NF_ERROR_DBG(("VideoWindow_GetValue: APA_RegisterNDCObject failed, nfp_error[%d]", nfp_error));
            }
        }
        else
        {
            NF_ERROR_DBG(("VideoWindow_GetValue: NPPVpluginNF3DirectConnect not found"));
            nfp_error = NPERR_GENERIC_ERROR;
        }
    }
    else
    {
        NF_ERROR_DBG(("VideoWindow_GetValue: instance is NULL"));
        nfp_error = NPERR_INVALID_INSTANCE_ERROR;
    }

    NF_DBG(("VideoWindow_GetValue: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("VideoWindow_GetValue"));
    return(nfp_error);
}

/*****************************************************************************
* Function Name :   VideoWindow_HandleEvent
* Description   :   Receive event that need to handle by adaption layer
* Parameters    :   NPP  instance : instance of plugin
*                   void *event   : event
* Changes       :   
* Returns       :   slim_true : if succesfully handle the event
*                   slim_false: if unable to handle
*****************************************************************************/
static int16 VideoWindow_HandleEvent(_in_ NPP instance, _in_ void *event)
{
    TAWSEvent *aws_event = (TAWSEvent*)event;
    TRect     viewarea_rect = {0};
    STATUS    status        = ERROR;

    if (slim_nil != instance)
    {
        if (NULL != aws_event)
        {
            NF_DBG(("VideoWindow_HandleEvent: fType[%d]", aws_event->fType));

            switch (aws_event->fType)
            {
                case SLIM_EVENT_PAINT:
                {
                    NF_DBG(("VideoWindow_HandleEvent: SLIM_EVENT_PAINT"));

                    GetVideoBounds(instance, &viewarea_rect);
                    status = NFVIDEO_SetOutputWindow(&viewarea_rect);

                    if (OK != status)
                    {
                        NF_ERROR_DBG(("VideoWindow_HandleEvent: NFVIDEO_SetOutputWindow failed, status[%d]", status));
                    }

                    NFVIDEO_ClearRect(&viewarea_rect, &aws_event->fRect);
                }
                break;

                default:
                break;
            }
        }
        else
        {
            NF_ERROR_DBG(("VideoWindow_HandleEvent: aws_event is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("VideoWindow_HandleEvent: instance is NULL"));
    }

    return(slim_true);
}

/*****************************************************************************
* Function Name :   VideoWindow_SetWindow
* Description   :   This method set the location of plugin in html page
* Parameters    :   NPP      instance : instance of plugin
*                   NPWindow *window  : Window information
* Changes       :   
* Returns       :   NPError: Error value suggest failure
*                            while NPERR_NO_ERROR suggest success
*****************************************************************************/
static NPError VideoWindow_SetWindow(_in_ NPP instance, _in_ NPWindow *window)
{
    return(NPERR_NO_ERROR);
}

/*****************************************************************************
* Function Name :   VideoWindowMethod_setInputVideoWindow
* Description   :   Method for issueing input window size request
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :   
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int VideoWindowMethod_setInputVideoWindow(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    TRect    input_rect = {0};
    slim_int nfp_error = SLIM_E_OK;
    STATUS   status    = ERROR;

    if (NO_OF_ARGUMENT_IN_SET_SIZE == argc)
    {
        input_rect.fX      = atoi((char*)argv[VIDEO_WINDOW_X]);
        input_rect.fY      = atoi((char*)argv[VIDEO_WINDOW_Y]);
        input_rect.fWidth  = atoi((char*)argv[VIDEO_WINDOW_WIDTH]);
        input_rect.fHeight = atoi((char*)argv[VIDEO_WINDOW_HEIGHT]);

        status = NFVIDEO_SetInputWindow(&input_rect);

        if (OK == status)
        {
            result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            result->uBool.fBool = slim_true;
        }
        else
        {
            NF_ERROR_DBG(("VideoWindowMethod_setInputVideoWindow: NFVIDEO_SetInputWindow failed, status[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("VideoWindowMethod_setInputVideoWindow: Invalid argc[%d]", argc));
    }

    if (OK != status)
    {
        result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        result->uBool.fBool = slim_false;
    }

    NF_DBG(("VideoWindowMethod_setInputVideoWindow: nfp_error[%d]", nfp_error));
    return(nfp_error);
}

/*****************************************************************************
* Function Name :   VideoWindowMethod_enableVideoWindow
* Description   :   Method for issueing input window size request
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :   
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int VideoWindowMethod_enableVideoWindow(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    slim_int nfp_error = SLIM_E_OK;
    STATUS   status    = ERROR;

    if (NO_OF_ARGUMENT_IN_ENABLE_VIDEO == argc)
    {
        if (0 == strcmp((char*)argv[0], "true"))
        {
            NF_DBG(("VideoWindowMethod_enableVideoWindow: Enable video plane"));
            status = NFVIDEO_EnableWindow(TRUE);
        }
        else if (0 == strcmp((char*)argv[0], "false"))
        {
            NF_DBG(("VideoWindowMethod_enableVideoWindow: Disable video plane"));
            status = NFVIDEO_EnableWindow(FALSE);
        }

        if (OK == status)
        {
            result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            result->uBool.fBool = slim_true;
        }
        else
        {
            result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            result->uBool.fBool = slim_false;
        }
    }
    else
    {
        NF_ERROR_DBG(("VideoWindowMethod_enableVideoWindow: argc is invalid"));
        nfp_error = SLIM_E_GENERIC;
    }

    NF_DBG(("VideoWindowMethod_enableVideoWindow: nfp_error[%d]", nfp_error));
    return(nfp_error);
}

/*****************************************************************************
* Function Name :   VideoWindowMethod_setOutputVideoWindow
* Description   :   Method for set output window size
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :   
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int VideoWindowMethod_setOutputVideoWindow(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    TRect    output_rect   = {0};
    slim_int nfp_error     = SLIM_E_OK;
    STATUS   status        = ERROR;

    if (NO_OF_ARGUMENT_IN_SET_SIZE == argc)
    {
        output_rect.fX      = atoi((char*)argv[VIDEO_WINDOW_X]);
        output_rect.fY      = atoi((char*)argv[VIDEO_WINDOW_Y]);
        output_rect.fWidth  = atoi((char*)argv[VIDEO_WINDOW_WIDTH]);
        output_rect.fHeight = atoi((char*)argv[VIDEO_WINDOW_HEIGHT]);

        status = NFVIDEO_SetOutputWindow(&output_rect);

        NFVIDEO_ClearRect(&output_rect, NULL);

        if (OK == status)
        {
            result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            result->uBool.fBool = slim_true;
        }
        else
        {
            NF_ERROR_DBG(("VideoWindowMethod_setOutputVideoWindow: NFVIDEO_SetOutputWindow failed, status[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("VideoWindowMethod_setOutputVideoWindow: Invalid argc[%d]", argc));
    }

    if (OK != status)
    {
        result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        result->uBool.fBool = slim_false;
    }

    NF_DBG(("VideoWindowMethod_setOutputVideoWindow: nfp_error[%d]", nfp_error));
    return(nfp_error);
}

/*******************************************************************************
                            INTERNAL FUNCTIONS
*******************************************************************************/

static void ResetVideoWindowData(void)
{
    VideoWindow_ClearAllState();
}

/* set the location of video window if it's position is changed by html App */
static void GetVideoBounds(NPP instance, TRect *viewarea_rect)
{
    TRect         rect               = {0},
                  viewrect           = {0},
                  intersect_rect     = {0};

    APA_GetViewportRect(instance, &viewrect);
    APA_GetWindowRect(instance, &rect);

    if ((0 <= rect.fX) && (0 <= rect.fY))
    {
    if (slim_true == TRect_IsRectIn(&viewrect, &rect))
    {
            viewarea_rect->fX      = rect.fX - viewrect.fX + NF_PANEL_XPOS;
            viewarea_rect->fY      = rect.fY - viewrect.fY + NF_PANEL_YPOS;
            viewarea_rect->fWidth  = rect.fWidth;
            viewarea_rect->fHeight = rect.fHeight;
        }
        else
        {
        TRect_IntersectRect(&rect, &viewrect, &intersect_rect);

        if (intersect_rect.fHeight >= rect.fHeight)
        {
                viewarea_rect->fHeight = intersect_rect.fHeight;
        }
        else
        {
            if ((intersect_rect.fHeight + NF_PANEL_YPOS) >= rect.fHeight)
            {
                    viewarea_rect->fHeight = rect.fHeight;
            }
            else
            {
                    viewarea_rect->fHeight = intersect_rect.fHeight;
            }
        }

        if (intersect_rect.fWidth >= rect.fWidth)
        {
                viewarea_rect->fWidth = intersect_rect.fWidth;
        }
        else
        {
            if ((intersect_rect.fWidth + NF_PANEL_XPOS) >= rect.fWidth)
            {
                    viewarea_rect->fWidth = rect.fWidth;
            }
            else
            {
                    viewarea_rect->fWidth = intersect_rect.fWidth;
            }
        }

        if (rect.fY > viewrect.fY)
        {
                viewarea_rect->fY = rect.fY - viewrect.fY + NF_PANEL_YPOS;
        }
        else
        {
                viewarea_rect->fY = NF_PANEL_YPOS;
        }

        if (rect.fX > viewrect.fX)
        {
                viewarea_rect->fX = rect.fX - viewrect.fX + NF_PANEL_XPOS;
        }
        else
        {
                viewarea_rect->fX = NF_PANEL_XPOS;
        }
    }
    }
}


