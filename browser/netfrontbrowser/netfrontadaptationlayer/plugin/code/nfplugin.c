/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin
*  File Name           :  nfplugin.c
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
#endif /* API */
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"


#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* AppEngine specific headers */
#include "pinman.h"

#include "netappdef.h"
#include "nfmem.h"
#include "netfunctdec.h"
#include "nfplugin.h"
#include "netfrontconfig.h"

#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif /* NF_DEBUG */

static NPError RegisterOrNewNdcObject(_in_ NPP instance,
    _in_ NF_PLUGIN_PROP_FORMAT *property_list, _in_ ULONG num_of_properties,
    _in_ NF_PLUGIN_METH_FORMAT *method_list, _in_ ULONG num_of_methods,
    _in_ slim_opaque user_data, _in_ slim_nsplugin_delete_ndc_object_notify_proc ndc_delete_cb,
    _in_ BOOLEAN is_new_ndc_object, _out_ TNDCValue *result);

void NFPLUGIN_Initialize(void)
{
    slim_int smp_mime_id = 0;
    TBrowser* browser = NF_ENGINE_API_Front_getBrowser(nfc.engine_instance.appEzFront);
    TMIMEInfoClass* mime_class = &browser->fMIMEInfoClass;

    if(NFCFG_IsKeyboardEnabled() == TRUE)
    {
        /* Registering mime type for keyboard plugin */
        smp_mime_id = MIMEInfo_Register(mime_class,
                                SLIM_T("Application/NDS-JS-EXT-Keyboard"),
                                SLIM_T("UserKeyboard"), SLIM_MIME_UNKNOWN);
        NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
            NDS_NF_RegisterKeyboard);
    }

#ifdef ENABLE_PLUGIN_DTVBANK
    /* Registering mime type for TvPay plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                                SLIM_T(PLUGIN_MIMETYPE_DTVBANK),
                                SLIM_T(PLUGIN_SUFFIX_DTVBANK), SLIM_MIME_UNKNOWN);
        NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
            NDS_NF_RegisterDTVBank);
#endif /* ENABLE_PLUGIN_DTVBANK */

#ifdef FEATURE_CHINESE_INPUT_METHOD
    /* Registering mime type for Chinese IME plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T(PLUGIN_MIMETYPE_IME),
                            SLIM_T(PLUGIN_SUFFIX_IME), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterIme);
#endif /* FEATURE_CHINESE_INPUT_METHOD */

    /* Registering mime type for videowindow plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-videoWindow | application/x-nds-videowindow"),
                            SLIM_T("videoWindow | nds-videowindow"),
                            SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterVideoWindow);

    /* Registering mime type for systemutil plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                                  SLIM_T("Application/NDS-JS-EXT-SysUtil"),
                                  SLIM_T("SysUtil"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(NetfrontEng_getEZFront(),
        NDS_NF_RegisterSysUtil);

#ifdef ENABLE_PLUGIN_SERVICE_SELECTION
    /* Registering mime type for serviceSelection plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-ServiceSelection"),
                            SLIM_T("serviceSelection"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterServiceSelection);
#endif /* ENABLE_PLUGIN_SERVICE_SELECTION */

#ifdef ENABLE_PLUGIN_CA_INFO
    /* Registering mime type for caInfo plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-CaInfo"),
                            SLIM_T("CaInfo"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterCaInfo);
#endif /* ENABLE_PLUGIN_CA_INFO */

#ifdef FEATURE_OVERLAY_APP
    /* Registering mime type for ApplicationManager plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("Application/NDS-JS-Ext-AppManager"),
                            SLIM_T("ApplicationManager"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterApplicationManager);
#endif /* FEATURE_OVERLAY_APP */

    /* Registering mime type for ServiceEnquiry plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T(PLUGIN_MIMETYPE_SVCENQUIRY),
                            SLIM_T(PLUGIN_SUFFIX_SVCENQUIRY), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterServiceEnquiry);

    /* Registering mime type for DebugConsole plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-DebugConsole"),
                            SLIM_T("DebugConsole"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterDebugConsole);

    /* Registering mime type for StbINfo plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T(PLUGIN_MIMETYPE_STBINFO),
                            SLIM_T(PLUGIN_SUFFIX_STBINFO), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterStbInfo);

#ifdef ENABLE_PLUGIN_IP_SUPPORT
    /* Registering mime type for IPConfig plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-IPConfig"),
                            SLIM_T("IPConfig"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterIPConfig);
#endif /* ENABLE_PLUGIN_IP_SUPPORT */

#ifdef ENABLE_PLUGIN_CABLE_VOD
    /* Registering mime type for CableVOD plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-CableVOD"),
                            SLIM_T("CableVOD"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterCableVOD);
#endif /* ENABLE_PLUGIN_CABLE_VOD */

#ifdef ENABLE_PLUGIN_PIN_CONTROL
    /* Registering mime type for PinControl plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-PinControl"),
                            SLIM_T("PinControl"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterPinControl);
#endif /* ENABLE_PLUGIN_PIN_CONTROL */

#ifdef ENABLE_PLUGIN_IVG_SUPPORT
    /* Registering mime type for IVG plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-IVG"),
                            SLIM_T("IVG"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterIVG);
#endif /* ENABLE_PLUGIN_IVG_SUPPORT */

   /* Registering mime type for EventConfigurator plugin */
   smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-KeyEventConfigurator"),
                            SLIM_T("KeyEventConfigurator"), SLIM_MIME_UNKNOWN);
   NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterKeyEventConfigurator);

#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG
    /* Registering mime type for SystemEventConfigurator plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-SystemEventConfigurator"),
                            SLIM_T("SysEventConfigurator"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterSystemEventConfigurator);
#endif /*ENABLE_DYNAMIC_SYS_EVENT_CONFIG*/

    /* Registering mime type for PinManager plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                            SLIM_T("application/NDS-JS-EXT-PinManager"),
                            SLIM_T("PinManager"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterPinManager);

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#if defined(NF_ENABLE_LEGACY_MIME_SUPPORT) && !defined(SLIM_CONFIG_USE_HBBTV)
    /* Registering mime type for mpeg plugin */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_HTTP_PLAYER_LEGACY),
                        SLIM_T(PLUGIN_SUFFIX_HTTP_PLAYER_LEGACY),
                        SLIM_MIME_UNKNOWN);
#else
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_HTTP_PLAYER),
                        SLIM_T(PLUGIN_SUFFIX_HTTP_PLAYER),
                        SLIM_MIME_UNKNOWN);
#endif /* NF_ENABLE_LEGACY_MIME_SUPPORT && !SLIM_CONFIG_USE_HBBTV */
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterNFPlayer);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    /* Registering mime type for MediaFactory */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T("application/NDS-JS-EXT-MediaFactory"),
                        SLIM_T("audioPlug-in"), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterMediaFactory);

#ifdef ENABLE_NF_UNIT_TEST
    /* Registering mime type for MediaPlayer CUnit test cases execution */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_NF_UNITTEST),
                        SLIM_T(PLUGIN_SUFFIX_NF_UNITTEST),
                        SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterUnitTest);
#endif /* ENABLE_NF_UNIT_TEST */

    /* Registering mime type for nds canvas */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_CANVAS),
                        SLIM_T(PLUGIN_SUFFIX_CANVAS), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterCanvas);

#ifdef FEATURE_ANIMAGIK_V3
    /* Registering mime type for nds animagik */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_ANIMAGIK),
                        SLIM_T(PLUGIN_SUFFIX_ANIMAGIK), SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterAnimagik);
#endif /* FEATURE_ANIMAGIK_V3 */

#ifdef SLIM_CONFIG_USE_MEDIA
    /* Registering mime type like video/mp4, video/flv, video/mpeg, audio/mpeg for media player*/
    MEDIAPLAYER_RegisterMIMEType();

#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT
    /* Registering mime type for HTML5 Video Element Track List */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_TRACKLIST),
                        SLIM_T(PLUGIN_SUFFIX_TRACKLIST),
                        SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterTrackList);
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */

#endif /* SLIM_CONFIG_USE_MEDIA */

#ifdef FEATURE_CMAF
    /* Registering mime type for Web Intent */
    smp_mime_id = MIMEInfo_Register(mime_class,
        SLIM_T(PLUGIN_MIMETYPE_WEB_INTENT),
        SLIM_T(PLUGIN_SUFFIX_WEB_INTENT),
        SLIM_MIME_UNKNOWN);
    NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterWebIntent);

/* Registering mime type for Visibility Document Extension */
    smp_mime_id = MIMEInfo_Register(mime_class,
                        SLIM_T(PLUGIN_MIMETYPE_DOCVISIBILITY),
                        SLIM_T(PLUGIN_SUFFIX_DOCVISIBILITY),
                        SLIM_MIME_UNKNOWN);
   NF_ENGINE_API_Front_Register_Plugin(nfc.engine_instance.appEzFront,
        NDS_NF_RegisterDocVisibility);

#endif /* FEATURE_CMAF */

#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH
#ifndef SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES
    /* This Flag has to be set after the Plug-in registration: TNSPlugin_RegisterXXXXClass() */
    NF_ENGINE_API_Front_getBrowser(nfc.engine_instance.appEzFront)->fPageDepotClass.fFlag |= SLIM_DEPOT_ENABLE_PLUGIN_TABBABLE;
#endif /*SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES*/
#endif /* SLIM_CONFIG_USE_CUSTOM_PLUGINFH */

}

void NFPLUGIN_Finalize(void)
{

}

slim_int NFWRAP_APA_NewNDCObject(NPP instance, TNDCObjectInfo *in_info,
    TNDCValue *out_value, slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc)
{
#ifdef NF_VERSION_MAJOR_FOUR
#ifdef STB_PATCHES_216a
    return APA_NewNDCObject(instance, in_info, out_value, out_object_pix, in_proc);
#else
    return APA_NewNDCObject(instance, in_info, out_value);
#endif /* STB_PATCHES_216a */
#else
#ifdef STB_PATCHES_216
    return APA_NewNDCObject(instance, in_info, out_value, out_object_pix, in_proc);
#else
    return APA_NewNDCObject(instance, in_info, out_value);
#endif /* STB_PATCHES_216 */
#endif /* NF_VERSION_MAJOR_FOUR */
}

NPError NFWRAP_APA_RegisterNDCObject(NPP instance, TNDCObjectInfo *in_info,
    slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc)
{
#ifdef NF_VERSION_MAJOR_FOUR
#ifdef STB_PATCHES_216a
    return APA_RegisterNDCObject(instance, in_info, out_object_pix, in_proc);
#else
    return APA_RegisterNDCObject(instance, in_info);
#endif /* STB_PATCHES_216a */
#else
#ifdef STB_PATCHES_216
    return APA_RegisterNDCObject(instance, in_info, out_object_pix, in_proc);
#else
    return APA_RegisterNDCObject(instance, in_info);
#endif /* STB_PATCHES_216 */
#endif /* NF_VERSION_MAJOR_FOUR */
}

/*callback for object delete notification*/
void NFPLUGIN_NDCDeleteCallback(TNSPlugin *self, slim_pix in_object_pix)
{
}

slim_int NFPLUGIN_DummySetterProperty(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCPropInfo *property_info, _in_ slim_char *value)
{
    NF_DBG(("NFPLUGIN_DummySetterProperty: Action not taken"));

    return SLIM_E_OK;
}

NPError NFPLUGIN_RegisterNdcObject(_in_ NPP instance,
    _in_ NF_PLUGIN_PROP_FORMAT *property_list, _in_ ULONG num_of_properties,
    _in_ NF_PLUGIN_METH_FORMAT *method_list, _in_ ULONG num_of_methods,
    _in_ slim_opaque user_data, _in_ slim_nsplugin_delete_ndc_object_notify_proc ndc_delete_cb)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("NFPLUGIN_RegisterNdcObject"));
    NF_PARAM_DBG(("NFPLUGIN_RegisterNdcObject: instance[%p] property_list[%p] num_of_properties[%ld]"
        "method_list[%p] num_of_methods[%ld]",
        instance, property_list, num_of_properties, method_list, num_of_methods));

    nfp_error = RegisterOrNewNdcObject(instance,
        property_list, num_of_properties, method_list, num_of_methods,
        user_data, ndc_delete_cb, FALSE, slim_nil);

    NF_DBG(("NFPLUGIN_RegisterNdcObject: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("NFPLUGIN_RegisterNdcObject"));
    return nfp_error;
}

NPError NFPLUGIN_NewNdcObject(_in_ NPP instance,
    _in_ NF_PLUGIN_PROP_FORMAT *property_list, _in_ ULONG num_of_properties,
    _in_ NF_PLUGIN_METH_FORMAT *method_list, _in_ ULONG num_of_methods,
    _in_ slim_opaque user_data, _in_ slim_nsplugin_delete_ndc_object_notify_proc ndc_delete_cb,
    _out_ TNDCValue *result)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("NFPLUGIN_NewNdcObject"));
    NF_PARAM_DBG(("NFPLUGIN_NewNdcObject: instance[%p] property_list[%p] num_of_properties[%ld]"
        "method_list[%p] num_of_methods[%ld] result[%p]",
        instance, property_list, num_of_properties, method_list, num_of_methods, result));

    nfp_error = RegisterOrNewNdcObject(instance,
        property_list, num_of_properties, method_list, num_of_methods,
        user_data, ndc_delete_cb, TRUE, result);

    NF_DBG(("NFPLUGIN_NewNdcObject: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("NFPLUGIN_NewNdcObject"));
    return nfp_error;
}

BOOLEAN NFPLUGIN_IsValidJsParams(_in_ slim_int expected_argc, _in_ slim_int present_argc,
    _in_ slim_char **argv)
{
    int     loop_count         = 0;
    BOOLEAN is_valid_js_params = FALSE;

    NF_ENTRY_DBG(("NFPLUGIN_IsValidJsParams"));
    NF_PARAM_DBG(("NFPLUGIN_IsValidJsParams: expected_argc[%d] present_argc[%d] argv[%p]",
        expected_argc, present_argc, argv));

    if ((0 == expected_argc) && (0 <= present_argc))
    {
        is_valid_js_params = TRUE;
    }
    else if ((slim_nil != argv) && (expected_argc <= present_argc))
    {
        for (loop_count = 0; loop_count < expected_argc; ++loop_count)
        {
            if (slim_nil == argv[loop_count])
            {
                break;
            }
        }

        if (loop_count == expected_argc)
        {
            is_valid_js_params = TRUE;
        }
    }

    NF_DBG(("NFPLUGIN_IsValidJsParams: is_valid_js_params[%d]", is_valid_js_params));
    NF_EXIT_DBG(("NFPLUGIN_IsValidJsParams"));
    return is_valid_js_params;
}

NPError NFPLUGIN_AddEventListener(_in_ TNDCEventListener *listener, _in_ int16 argc,
    _in_ char *argn[], _in_ char *argv[], _in_ char *event_name)
{
    NPError  nfp_error  = ERROR;
#ifdef SLIM_CONFIG_DOM
    STATUS   status     = ERROR;
    slim_int ndc_status = SLIM_E_GENERIC;
    USHORT   str_length = 0;

    NF_ENTRY_DBG(("NFPLUGIN_AddEventListener"));
    NF_PARAM_DBG(("NFPLUGIN_AddEventListener: listener[%p] argc[%d] argn[%p] argv[%p] event_name[%p]",
        listener, argc, argv, event_name));

    if (listener && event_name)
    {
        status = APIStrLen((UBYTE *)event_name, &str_length);
        if ((OK == status) && (1 < str_length))
        {
            ndc_status = TNDCEventListener_Initialize(listener, argc, argn, argv,
                SLIM_T(event_name), (str_length - 1));

            if (SLIM_E_OK == ndc_status)
            {
                nfp_error = OK;
            }
            else
            {
                NF_ERROR_DBG(("NFPLUGIN_AddEventListener: TNDCEventListener_Initialize failed, "
                    "event_name[%s] ndc_status[%d]", event_name, ndc_status));
            }
        }
        else
        {
            NF_ERROR_DBG(("NFPLUGIN_AddEventListener: APIStrLen failed, status[0x%x] event_name[%s]",
                status, event_name));
        }
    }
    else
    {
        nfp_error = ILLEGAL_PARAMETER;
        NF_ERROR_DBG(("NFPLUGIN_AddEventListener: invalid in params"));
    }
    NF_DBG(("NFPLUGIN_AddEventListener: nfp_error[0x%hx]", nfp_error));
    NF_EXIT_DBG(("NFPLUGIN_AddEventListener"));
#else
    NF_DBG(("NFPLUGIN_AddEventListener: SLIM_CONFIG_DOM not defined"));
#endif /* SLIM_CONFIG_DOM */
    return nfp_error;

}

void NFPLUGIN_RemoveEventListener(_in_ TNDCEventListener *listener)
{
#ifdef SLIM_CONFIG_DOM

    NF_ENTRY_DBG(("NFPLUGIN_RemoveEventListener"));
    NF_PARAM_DBG(("NFPLUGIN_RemoveEventListener: listener[%p]", listener));
    if(listener)
    {
        TNDCEventListener_Finalize(listener);
    }
    else
    {
        NF_ERROR_DBG(("NFPLUGIN_RemoveEventListener: listener is null"));
    }

    NF_EXIT_DBG(("NFPLUGIN_RemoveEventListener"));
#else
    NF_DBG(("NFPLUGIN_RemoveEventListener: SLIM_CONFIG_DOM not defined"));
#endif /* SLIM_CONFIG_DOM */
}


static NPError RegisterOrNewNdcObject(_in_ NPP instance,
    _in_ NF_PLUGIN_PROP_FORMAT *property_list, _in_ ULONG num_of_properties,
    _in_ NF_PLUGIN_METH_FORMAT *method_list, _in_ ULONG num_of_methods,
    _in_ slim_opaque user_data, _in_ slim_nsplugin_delete_ndc_object_notify_proc ndc_delete_cb,
    _in_ BOOLEAN is_new_ndc_object, _out_ TNDCValue *result)
{
    TNDCPropInfo   *property_info  = slim_nil;
    TNDCMethodInfo *method_info    = slim_nil;
    slim_pix       object_pix      = slim_pix_nil;
    TNDCObjectInfo object_info;
    NPError        nfp_error       = NPERR_GENERIC_ERROR;
    ULONG          meth_prop_index = 0,
                   allocation_size = 0;

    slim_memset(&object_info, 0, sizeof(object_info));

    if ((NULL != property_list) && (0 < num_of_properties))
    {
        allocation_size = num_of_properties * sizeof(TNDCPropInfo);
        property_info   = (TNDCPropInfo *)NFMEM_Malloc(allocation_size);

        if (slim_nil != property_info)
        {
            slim_memset(property_info, 0, sizeof(allocation_size));

            for (meth_prop_index = 0; (num_of_properties > meth_prop_index); ++meth_prop_index)
            {
                property_info[meth_prop_index].fPropName   = SLIM_T(property_list[meth_prop_index].prop_name);
                property_info[meth_prop_index].fGetterProc = property_list[meth_prop_index].fgetter;
                property_info[meth_prop_index].fSetterProc = property_list[meth_prop_index].fsetter;
                property_info[meth_prop_index].fUserData   = (slim_opaque)property_list[meth_prop_index].prop_id;
            }

            object_info.fProps    = num_of_properties;
            object_info.fPropList = property_info;
        }
        else
        {
            NF_ERROR_DBG(("RegisterOrNewNdcObject: NFMEM_Malloc failed, size[%d]", allocation_size));

            nfp_error = NPERR_OUT_OF_MEMORY_ERROR;
        }
    }

    if ((NULL != method_list) && (0 < num_of_methods))
    {
        allocation_size = num_of_methods * sizeof(TNDCMethodInfo);
        method_info     = (TNDCMethodInfo *)NFMEM_Malloc(allocation_size);

        if (slim_nil != method_info)
        {
            slim_memset(method_info, 0, sizeof(allocation_size));

            for (meth_prop_index = 0; (num_of_methods > meth_prop_index); ++meth_prop_index)
            {
                method_info[meth_prop_index].fMethodName = SLIM_T(method_list[meth_prop_index].meth_name);
                method_info[meth_prop_index].fMethodProc = method_list[meth_prop_index].fptr;
                method_info[meth_prop_index].fUserData   = (slim_opaque)method_list[meth_prop_index].meth_id;
            }

            object_info.fMethods    = num_of_methods;
            object_info.fMethodList = method_info;
        }
        else
        {
            NF_ERROR_DBG(("RegisterOrNewNdcObject: NFMEM_Malloc failed, size[%d]", allocation_size));

            nfp_error = NPERR_OUT_OF_MEMORY_ERROR;
        }
    }

    if (NPERR_OUT_OF_MEMORY_ERROR != nfp_error)
    {
        object_info.fUserData = user_data;

        if (FALSE == is_new_ndc_object)
        {
            nfp_error = NFWRAP_APA_RegisterNDCObject(instance, &object_info, &object_pix, ndc_delete_cb);

            if (NPERR_NO_ERROR != nfp_error)
            {
                NF_ERROR_DBG(("RegisterOrNewNdcObject: NFWRAP_APA_RegisterNDCObject failed, "
                    "nfp_error[%d]", nfp_error));
            }
        }
        else
        {
            nfp_error = NFWRAP_APA_NewNDCObject(instance, &object_info, result, &object_pix, ndc_delete_cb);

            if (NPERR_NO_ERROR != nfp_error)
            {
                NF_ERROR_DBG(("RegisterOrNewNdcObject: NFWRAP_APA_NewNDCObject failed, "
                    "nfp_error[%d]", nfp_error));
            }
        }
    }

    if (slim_nil != property_info)
    {
        NFMEM_Free(property_info);
        property_info = slim_nil;
    }

    if (slim_nil != method_info)
    {
        NFMEM_Free(method_info);
        method_info = slim_nil;
    }

    return nfp_error;
}

