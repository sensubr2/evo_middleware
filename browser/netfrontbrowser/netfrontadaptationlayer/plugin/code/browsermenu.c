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
*  Task/Module Name    :  Netfront Plugin - Event Info Retrival
*  File Name           :  browsermenu.c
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
#include "xtv1_037.h"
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

#include "nfengine_intf.h"
#include "nfengine_inc.h"


#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontpanel.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(x) printf x;printf("\n");
#else
    #define NF_DBG(x)
#endif





static MENU_LEVEL f_menuType   = MAIN_MENU;
static NPP f_instance;

static slim_bool
TNSPlugin_InitializeMenuClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_DBG(("TNSPlugin_InitializeMenuClass: Initialized Menu Plugin"));
    f_menuType   = MAIN_MENU;
    return slim_true;
}

static void
TNSPlugin_FinalizeMenuClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_DBG(("TNSPlugin_FinalizeMenuClass: Finalized Menu Plugin"));
}

static NPError
MenuNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
    f_instance = instance;
    f_menuType   = MAIN_MENU;
    return NPERR_NO_ERROR;
}

static NPError
MenuNPP_Destroy(NPP instance, NPSavedData** save)
{
    f_menuType   = MAIN_MENU;
    return NPERR_NO_ERROR;
}

static void
tvProgress (NPP instance)
{
}

static NPError
MenuNPP_SetWindow(NPP instance, NPWindow* window)
{
    return NPERR_NO_ERROR;
}

static NPError
MenuNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
                    uint16* stype)
{
    return NPERR_NO_ERROR;
}

static void
MenuNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
}

static NPError
MenuNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
    return NPERR_NO_ERROR;
}

static int32
MenuNPP_WriteReady(NPP instance, NPStream* stream)
{
    return 65535;
}

static int32
MenuNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
    return 0;
}

static void
MenuNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
}

static int16
MenuNPP_HandleEvent(NPP instance, void* event)
{
    TAWSEvent *aws_event = (TAWSEvent*)event;

    switch(aws_event->fType) {
        case SLIM_EVENT_PAINT:
            MenuNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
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
                case SLIM_VK_ENTER:

                default:
                    break;
            }
            break;

        default:
            break;
    }

    return slim_true;
}


static slim_int
MenuNDCMethod_refresh(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        NetfrontPanel_HideBrowserMenu();
        NF_ENGINE_API_Panel_reload(NetfrontPanel_GetContentPanel(), NF_ENGINE_DATA_TYPE_RELOAD_FORCE);
    }

    return NPERR_NO_ERROR;
}

static slim_int
MenuNDCMethod_stop(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        TBrowser* browser = NF_ENGINE_API_Front_getBrowser(NetfrontEng_getEZFront());
        TBrowserWindow* menu_window = NF_ENGINE_API_Panel_getBrowserWindow(NetfrontPanel_GetContentPanel());

        NetfrontPanel_HideBrowserMenu();

        TBrowserWindow_Abort(menu_window, SLIM_PANE_ABORT_PAGEMAKE);
        TBrowserWindow_Abort(menu_window, SLIM_PANE_ABORT_CONTENT);
        TBrowser_WakeUpApplication(browser);

        /*EZBPanel_abort((hEZPanel)NetfrontPanel_GetContentPanel());
          EZBPanel_abort does only SLIM_PANE_ABORT_CONTENT
          Added SLIM_PANE_ABORT_PAGEMAKE for faster abort */
    }

    return NPERR_NO_ERROR;
}

static slim_int
MenuNDCMethod_back(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        NetfrontPanel_HideBrowserMenu();
        if (NF_ENGINE_API_Panel_canBackForw(NetfrontPanel_GetContentPanel(), -1) == slim_true)
        {
            NF_ENGINE_API_Panel_gotoBackForw(NetfrontPanel_GetContentPanel(), -1);
        }
    }

    return NPERR_NO_ERROR;
}

static slim_int
MenuNDCMethod_forward(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        NetfrontPanel_HideBrowserMenu();
        if (NF_ENGINE_API_Panel_canBackForw(NetfrontPanel_GetContentPanel(), 1) == slim_true)
        {
            NF_ENGINE_API_Panel_gotoBackForw(NetfrontPanel_GetContentPanel(), 1);
        }
    }

    return NPERR_NO_ERROR;
}

static slim_int
MenuNDCMethod_home(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        NetfrontPanel_HideBrowserMenu();
        NetfrontEng_SetHomePage(NetfrontPanel_GetContentPanel());
        NF_ENGINE_API_Panel_clearPanelHistory(NetfrontPanel_GetContentPanel(), slim_true, slim_true);
    }

    return NPERR_NO_ERROR;
}

ULONG g_zoom_percentage = 100;

static slim_int
MenuNDCMethod_zoom(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{

#ifdef ENABLE_CONTEXTUAL_ZOOM

     if(in_argc == 1)
     {
         NetfrontPanel_HideBrowserMenu();
         if(atoi(in_argv[0]) == ZOOM_TYPE_IN)
         {
            ShowZoomInOutImage(ZOOM_TYPE_IN);
         }
         else if(atoi(in_argv[0]) == ZOOM_TYPE_OUT)
         {
            ShowZoomInOutImage(ZOOM_TYPE_OUT);
         }
     }
 #endif /*end of ENABLE_CONTEXTUAL_ZOOM*/

    return NPERR_NO_ERROR;
}

static slim_int
MenuNDCGetter_buttonState(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt = NetfrontPanel_getMenuButtonState(); /* 63 to enable all the 6 buttons */
    return SLIM_E_OK;
}

static slim_int
MenuNDCSetter_buttonState(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
    return SLIM_E_OK;
}

slim_int
MenuCallJavaScript(void)
{
    NPError err;
    err = NPN_GetURL(f_instance, "javascript:OnFocusHandler()", "_self");
    if (err != NPERR_NO_ERROR)
        NF_DBG(("MenuCallJavaScript: err = %d \n", err));

    return err;
}




MENU_LEVEL getBrowserMenuType(void)
{
    return f_menuType;
}

static slim_int
MenuNDCGetter_ZoomIn(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = ZOOM_TYPE_IN;
    return SLIM_E_OK;
}


static slim_int
MenuNDCGetter_ZoomOut(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = ZOOM_TYPE_OUT;
    return SLIM_E_OK;
}



static slim_int
MenuNDCGetter_menuType(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = f_menuType;
    return SLIM_E_OK;
}

static slim_int
MenuNDCSetter_menuType(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
    if(*in_value == '0')
    {
        f_menuType = MAIN_MENU;
    }
    else if(*in_value   == '1')
    {
        f_menuType = SUB_MENU_LEVEL_1;
    }

    return SLIM_E_OK;
}

static NPError
MenuNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
    TNDCObjectInfo object;
    TNDCMethodInfo method[6];
    TNDCPropInfo prop[4];

    if (variable == NPPVpluginNF3DirectConnect) {
        slim_memset(method, 0, sizeof(method));
        method[0].fMethodName = SLIM_T("refresh");
        method[0].fMethodProc = MenuNDCMethod_refresh;
        method[0].fUserData = (slim_opaque)SLIM_T("method refresh");

        method[1].fMethodName = SLIM_T("stop");
        method[1].fMethodProc = MenuNDCMethod_stop;
        method[1].fUserData = (slim_opaque)SLIM_T("method stop");

        method[2].fMethodName = SLIM_T("back");
        method[2].fMethodProc = MenuNDCMethod_back;
        method[2].fUserData = (slim_opaque)SLIM_T("method back");

        method[3].fMethodName = SLIM_T("forward");
        method[3].fMethodProc = MenuNDCMethod_forward;
        method[3].fUserData = (slim_opaque)SLIM_T("method forward");

        method[4].fMethodName = SLIM_T("home");
        method[4].fMethodProc = MenuNDCMethod_home;
        method[4].fUserData = (slim_opaque)SLIM_T("method home");

        method[5].fMethodName = SLIM_T("zoom");
        method[5].fMethodProc = MenuNDCMethod_zoom;
        method[5].fUserData = (slim_opaque)SLIM_T("method zoom");

        slim_memset(prop, 0, sizeof(prop));

        prop[0].fPropName = SLIM_T("buttonState");
        prop[0].fGetterProc = MenuNDCGetter_buttonState;
        prop[0].fSetterProc = MenuNDCSetter_buttonState;
        prop[0].fUserData = (slim_opaque)SLIM_T("prop buttonState");

        prop[1].fPropName = SLIM_T("zoomIn");
        prop[1].fGetterProc = MenuNDCGetter_ZoomIn;
        prop[1].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[1].fUserData = (slim_opaque)SLIM_T("prop ZoomIn");

        prop[2].fPropName = SLIM_T("zoomOut");
        prop[2].fGetterProc = MenuNDCGetter_ZoomOut;
        prop[2].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[2].fUserData = (slim_opaque)SLIM_T("prop ZoomOut");

        prop[3].fPropName = SLIM_T("menuType");
        prop[3].fGetterProc = MenuNDCGetter_menuType;
        prop[3].fSetterProc = MenuNDCSetter_menuType;
        prop[3].fUserData = (slim_opaque)SLIM_T("prop menuType");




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
}



slim_bool
TNSPlugin_RegisterMenuClass(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    plugin_class.fSize = sizeof(TNSPlugin_Class);
    plugin_class.fFlag = 0;
    plugin_class.fName = String_NewCS(SLIM_T("menu plugin name"));
    plugin_class.fDescription = String_NewCS(SLIM_T("menu plugin description"));
    plugin_class.fMIMEType = String_NewCS(SLIM_T("nds/menu"));
    plugin_class.fSuffixes = String_NewCS(SLIM_T("menu")); /* delimit by spaces or a comma. */
    plugin_class.fFileOpenName = String_NewCS(SLIM_T("file menu name"));

    plugin_class.fClassInitProc = TNSPlugin_InitializeMenuClass;
    plugin_class.fClassFinProc = TNSPlugin_FinalizeMenuClass;
    plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
    plugin_class.fNPPFuncs.version = 0;
    plugin_class.fNPPFuncs.newp = MenuNPP_New;
    plugin_class.fNPPFuncs.destroy = MenuNPP_Destroy;
    plugin_class.fNPPFuncs.setwindow = MenuNPP_SetWindow;
    plugin_class.fNPPFuncs.newstream = MenuNPP_NewStream;
    plugin_class.fNPPFuncs.destroystream = MenuNPP_DestroyStream;
    plugin_class.fNPPFuncs.asfile = MenuNPP_StreamAsFile;
    plugin_class.fNPPFuncs.writeready = MenuNPP_WriteReady;
    plugin_class.fNPPFuncs.write = MenuNPP_Write;
    plugin_class.fNPPFuncs.event = MenuNPP_HandleEvent;
    plugin_class.fNPPFuncs.getvalue = MenuNPP_GetValue;

    if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
        && plugin_class.fSuffixes && plugin_class.fFileOpenName) {
        if (TNSPlugin_RegisterClass(self, &plugin_class))
            return slim_true;
    }

    return slim_false;
}



