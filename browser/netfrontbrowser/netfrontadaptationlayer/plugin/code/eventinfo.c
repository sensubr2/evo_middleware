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
*  File Name           :  eventinfo.h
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

#include "netfrontdebug.h"

/* XTV includes */
#include "xtv1_037.h"

#include "apirtc.h"
#include "apicagen.h"

#include "stream.h"
#include "dvbsim.h"
#include "dvbeim.h"

#ifdef NF_DEBUG
    #define NF_DBG(x) printf x;printf("\n");
#else
    #define NF_DBG(x)
#endif

static slim_bool
TNSPlugin_InitializeEventInfoClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_DBG(("TNSPlugin_InitializeEventInfoClass: Initialized Event Info Plugin"));
    return slim_true;
}

static void
TNSPlugin_FinalizeEventInfoClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_DBG(("TNSPlugin_FinalizeEventInfoClass: Finalized Event Info Plugin"));
}

static NPError
EventNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{

    return NPERR_NO_ERROR;
}

static NPError
EventNPP_Destroy(NPP instance, NPSavedData** save)
{
    return NPERR_NO_ERROR;
}


static NPError
EventNPP_SetWindow(NPP instance, NPWindow* window)
{
    return NPERR_NO_ERROR;
}

static NPError
EventNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
                    uint16* stype)
{
    return NPERR_NO_ERROR;
}

static void
EventNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
    return ;
}

static NPError
EventNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
    return NPERR_NO_ERROR;
}

static int32
EventNPP_WriteReady(NPP instance, NPStream* stream)
{
    return 65535;
}

static int32
EventNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
    return 0;
}

static void
tvNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
}

static int16
EventNPP_HandleEvent(NPP instance, void* event)
{
    TAWSEvent *aws_event = (TAWSEvent*)event;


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

static slim_int
EventNDCGetter_evt(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    LOCATOR evt_loc = {0};
    EXTENDED_EVENT_INFO sch_event_extended_info = {0};

    ENGAPIStreamGetCurrentDecoderLocator(&evt_loc);
    ENGAPIDvbEimGetCurrentEventInfo(&evt_loc);

    DVBEIM_GetExtendedEventInfo(&evt_loc, &sch_event_extended_info);

    NF_DBG(("Plugin: Event Name = %s \n", sch_event_extended_info.event_title));

    out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
    out_value->uString.fString = String_NewCS(SLIM_T(sch_event_extended_info.event_title));

    return SLIM_E_OK;

}

static slim_int
EventNDCSetter_evt(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
    return SLIM_E_OK;
}


static slim_int
EventNDCMethod_launch(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    return SLIM_E_OK;
}

static NPError
EventNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
    TNDCObjectInfo object;
    TNDCMethodInfo method[1];
    TNDCPropInfo prop[1];

    if (variable == NPPVpluginNF3DirectConnect) {
        slim_memset(method, 0, sizeof(method));
        method[0].fMethodName = SLIM_T("launch");
        method[0].fMethodProc = EventNDCMethod_launch;
        method[0].fUserData = (slim_opaque)SLIM_T("method launch");

        slim_memset(prop, 0, sizeof(prop));

        prop[0].fPropName = SLIM_T("evt");
        prop[0].fGetterProc = EventNDCGetter_evt;
        prop[0].fSetterProc = EventNDCSetter_evt;
        prop[0].fUserData = (slim_opaque)SLIM_T("prop evt");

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
TNSPlugin_RegisterEventInfoClass(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;



    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    plugin_class.fSize = sizeof(TNSPlugin_Class);
    plugin_class.fFlag = 0;
    plugin_class.fName = String_NewCS(SLIM_T("eventinfo plugin name"));
    plugin_class.fDescription = String_NewCS(SLIM_T("eventifno plugin description"));
    plugin_class.fMIMEType = String_NewCS(SLIM_T("nds/eventinfo"));
    plugin_class.fSuffixes = String_NewCS(SLIM_T("eventinfo")); /* delimit by spaces or a comma. */
    plugin_class.fFileOpenName = String_NewCS(SLIM_T("event info plugin file (*.eventinfo)"));

    plugin_class.fClassInitProc = TNSPlugin_InitializeEventInfoClass;
    plugin_class.fClassFinProc = TNSPlugin_FinalizeEventInfoClass;
    plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
    plugin_class.fNPPFuncs.version = 0;
    plugin_class.fNPPFuncs.newp = EventNPP_New;
    plugin_class.fNPPFuncs.destroy = EventNPP_Destroy;
    plugin_class.fNPPFuncs.setwindow = EventNPP_SetWindow;
    plugin_class.fNPPFuncs.newstream = EventNPP_NewStream;
    plugin_class.fNPPFuncs.destroystream = EventNPP_DestroyStream;
    plugin_class.fNPPFuncs.asfile = EventNPP_StreamAsFile;
    plugin_class.fNPPFuncs.writeready = EventNPP_WriteReady;
    plugin_class.fNPPFuncs.write = EventNPP_Write;
    plugin_class.fNPPFuncs.event = EventNPP_HandleEvent;
    plugin_class.fNPPFuncs.getvalue = EventNPP_GetValue;

    if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
        && plugin_class.fSuffixes && plugin_class.fFileOpenName) {
        if (TNSPlugin_RegisterClass(self, &plugin_class))
        {
            return slim_true;
        }
    }

    return slim_false;
}



