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
*  File Name           :  nfplugin.h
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

#ifndef NETFRONT_PLUGIN_H_
#define NETFRONT_PLUGIN_H_

#define MAX_WRITE_SIZE  (65535)
#define SYS_EVENT_STREAM_STATE (0x00000010)

/* Defining StbInfo plugin name, mime type, suffix and file open name */
#define PLUGIN_MIMETYPE_STBINFO     ("application/NDS-JS-EXT-StbInfo | application/NDS-JS-EXT-STBInfo")
#define PLUGIN_SUFFIX_STBINFO       ("StbInfo | STBInfo")
#define PLUGIN_NAME_STBINFO         ("StbInfo")
#define PLUGIN_FILEOPENNAME_STBINFO ("StbInfo | STBInfo")

/*{{{ Canvas plug-in info */
#define PLUGIN_NAME_CANVAS           ("NDS-JS-EXT-Canvas")
#define PLUGIN_MIMETYPE_CANVAS       ("application/NDS-JS-EXT-Canvas")
#define PLUGIN_SUFFIX_CANVAS         ("NDS-JS-EXT-Canvas")
#define PLUGIN_FILEOPENNAME_CANVAS   ("NDS-JS-EXT-Canvas")
/*}}}*/

/*{{{ Animagik plug-in info */
#define PLUGIN_NAME_ANIMAGIK         ("NDS-JS-EXT-Animagik")
#define PLUGIN_MIMETYPE_ANIMAGIK     ("application/NDS-JS-EXT-Animagik")
#define PLUGIN_SUFFIX_ANIMAGIK       ("NDS-JS-EXT-Animagik")
#define PLUGIN_FILEOPENNAME_ANIMAGIK ("NDS-JS-EXT-Animagik")
/*}}}*/

/* Defining TvPay plugin name, mime type, suffix and file open name */
#define PLUGIN_MIMETYPE_DTVBANK     ("application/NDS-JS-EXT-DTVBank")
#define PLUGIN_SUFFIX_DTVBANK       ("DTVBank")
#define PLUGIN_NAME_DTVBANK         ("DTVBank")
#define PLUGIN_FILEOPENNAME_DTVBANK ("DTVBank")

/* Defining TvPay plugin name, mime type, suffix and file open name */
#define PLUGIN_MIMETYPE_NF_UNITTEST     ("application/x-nds-NFUnitTest")
#define PLUGIN_SUFFIX_NF_UNITTEST       ("UnitTest")
#define PLUGIN_NAME_NF_UNITTEST         ("UnitTest")
#define PLUGIN_FILEOPENNAME_NF_UNITTEST ("UnitTest")

/* Defining IME plugin name, mime type, suffix and file open name */
#define PLUGIN_MIMETYPE_IME     ("application/NDS-JS-EXT-Ime")
#define PLUGIN_SUFFIX_IME       ("NDS-JS-EXT-Ime")
#define PLUGIN_NAME_IME         ("NDS-JS-EXT-Ime")
#define PLUGIN_FILEOPENNAME_IME ("NDS-JS-EXT-Ime")

/* Defining ServiceEnquiry plugin name, mime type, suffix and file open name */
#define PLUGIN_MIMETYPE_SVCENQUIRY      ("application/NDS-JS-EXT-ServiceEnquiry")
#define PLUGIN_SUFFIX_SVCENQUIRY        ("ServiceEnquiry")
#define PLUGIN_NAME_SVCENQUIRY          ("ServiceEnquiry")
#define PLUGIN_FILEOPENNAME_SVCENQUIRY  ("ServiceEnquiry")

/* Defining HTTP Player plugin mime type, suffix,name and file open name */
#define PLUGIN_NAME_HTTP_PLAYER             ("NFPlayer")

#define PLUGIN_MIMETYPE_HTTP_PLAYER_LEGACY  ("video/mpeg | application/x-nds-mpeg | application/x-nds-mpeg-audio")
#define PLUGIN_SUFFIX_HTTP_PLAYER_LEGACY    ("mpeg | mpeg | mpeg-audio")
#define PLUGIN_FOPENNAME_HTTP_PLAYER_LEGACY ("mpeg | mpeg | mpeg-audio")

#define PLUGIN_MIMETYPE_HTTP_PLAYER         ("application/x-nds-mpeg | application/x-nds-mp4 | application/x-nds-mpeg-audio")
#define PLUGIN_SUFFIX_HTTP_PLAYER           ("mpeg | mp4 | mpeg-audio")
#define PLUGIN_FILEOPENNAME_HTTP_PLAYER     ("mpeg | mp4 | mpeg-audio")

/* Defining Video Element mime type and suffix for plug-in registration only */
#define PLUGIN_MIMETYPE_VIDEO_ELEMENT_MP4           ("video/mp4")
#define PLUGIN_SUFFIX_VIDEO_ELEMENT_MP4             ("mp4")

#define PLUGIN_MIMETYPE_VIDEO_ELEMENT_MPEG          ("video/mpeg")
#define PLUGIN_SUFFIX_VIDEO_ELEMENT_MPEG            ("mpeg")

#define PLUGIN_MIMETYPE_VIDEO_ELEMENT_MPEG_AUDIO    ("audio/mpeg")
#define PLUGIN_SUFFIX_VIDEO_ELEMENT_MPEG_AUDIO      ("mpeg-audio")

/* Defining TrackList plugin name, mime type, suffix and file open name for Video Element*/
#define PLUGIN_MIMETYPE_TRACKLIST           ("application/NDS-JS-EXT-TrackList")
#define PLUGIN_SUFFIX_TRACKLIST             ("TrackList")
#define PLUGIN_NAME_TRACKLIST               ("TrackList")
#define PLUGIN_FILEOPENNAME_TRACKLIST       ("TrackList")

/* Defining Web Intent Extension plugin name, mime type, suffix and file open name for web intent events */
#define PLUGIN_MIMETYPE_WEB_INTENT           ("application/NDS-JS-EXT-WebIntent")
#define PLUGIN_SUFFIX_WEB_INTENT             ("NDS-JS-EXT-WebIntent")
#define PLUGIN_NAME_WEB_INTENT               ("NDS-JS-EXT-WebIntent")
#define PLUGIN_FILEOPENNAME_WEB_INTENT       ("NDS-JS-EXT-WebIntent")
/* Defining DocumentVisibility plugin name, mime type, suffix and file open name for Doc Visibility*/
#define PLUGIN_MIMETYPE_DOCVISIBILITY           ("application/NDS-JS-EXT-DocVisibility")
#define PLUGIN_SUFFIX_DOCVISIBILITY             ("NDS-JS-EXT-DocVisibility")
#define PLUGIN_NAME_DOCVISIBILITY               ("NDS-JS-EXT-DocVisibility")
#define PLUGIN_FILEOPENNAME_DOCVISIBILITY       ("NDS-JS-EXT-DocVisibility")

#ifdef NF_VERSION_MAJOR_FOUR
#ifndef STB_PATCHES_216a
typedef void slim_nsplugin_delete_ndc_object_notify_proc(TNSPlugin *self, slim_pix in_object_pix);
#endif /* STB_PATCHES_216a */
#else
#ifndef STB_PATCHES_216
typedef void slim_nsplugin_delete_ndc_object_notify_proc(TNSPlugin *self, slim_pix in_object_pix);
#endif /* STB_PATCHES_216 */
#endif /* NF_VERSION_MAJOR_FOUR */

typedef slim_int (*NFPluginMethodFormat)(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

typedef struct _NF_PLUGIN_METH_FORMAT
{
    const BYTE *meth_name;
    slim_int meth_id;
    NFPluginMethodFormat fptr;
    slim_int argc;

} NF_PLUGIN_METH_FORMAT;

/* Plugin Type */
typedef enum NF_PLUGIN_TYPE
{
    NF_PLUGIN_PLAYER,
    NF_PLUGIN_SERVICE_SELECTION
} NF_PLUGIN_TYPE;


typedef slim_int (*NFPluginGetPropFormat)(NPP instance, TNDCObjectInfo *in_obj,
                    TNDCPropInfo *in_info, TNDCValue *out_value);
typedef slim_int (*NFPluginSetPropFormat)(NPP instance, TNDCObjectInfo *in_obj,
                    TNDCPropInfo *in_info, slim_char *in_value);

typedef struct _NF_PLUGIN_PROP_FORMAT
{
    const BYTE *prop_name;
    slim_int prop_id;
    NFPluginGetPropFormat fgetter;
    NFPluginSetPropFormat fsetter;

} NF_PLUGIN_PROP_FORMAT;


typedef enum _NFP_METH_STATUS
{
      /*  00 */ NFP_METH_E_OK
    , /* -01 */ NFP_METH_E_GENERIC  = -1
    , /* -02 */ NFP_METH_E_OBJ_BUSY = -2

} NFP_METH_STATUS;


void NFPLUGIN_Initialize(void);
void NFPLUGIN_Finalize(void);

slim_bool TNSPlugin_RegisterEventInfoClass(TNSPlugin *self);
slim_bool TNSPlugin_RegisterFlashClass(TNSPlugin *self);
slim_bool TNSPlugin_RegisterTvClass(TNSPlugin *self);
slim_bool TNSPlugin_RegisterMenuClass(TNSPlugin *self);

slim_bool NDS_NF_RegisterVideoWindow(TNSPlugin *self);
/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterServiceSelection
* Description   :   Register the Service Selection plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterServiceSelection(TNSPlugin *self);

slim_bool NDS_NF_RegisterStbInfo(TNSPlugin *self);

#ifdef ENABLE_PLUGIN_IP_SUPPORT
slim_bool NDS_NF_RegisterIPConfig(TNSPlugin *self);
#endif /* ENABLE_PLUGIN_IP_SUPPORT */

#ifdef ENABLE_PLUGIN_CABLE_VOD
slim_bool NDS_NF_RegisterCableVOD(TNSPlugin *self);
#endif /* ENABLE_PLUGIN_CABLE_VOD */

#ifdef ENABLE_PLUGIN_CA_INFO
slim_bool NDS_NF_RegisterCaInfo(TNSPlugin *self);
#endif /* ENABLE_PLUGIN_CA_INFO */

#ifdef ENABLE_PLUGIN_PIN_CONTROL
slim_bool NDS_NF_RegisterPinControl(TNSPlugin *self);
#endif /* ENABLE_PLUGIN_PIN_CONTROL */

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterIVG
* Description   :   Register the IVG plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registration is successful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterIVG(TNSPlugin *self);

#ifdef FEATURE_OVERLAY_APP
/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterApplicationManager
* Description   :   Register the Application manager plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterApplicationManager(TNSPlugin *self);
#endif

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterServiceEnquiry
* Description   :   Register the Service Enquiry plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterServiceEnquiry(TNSPlugin *self);

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterDebugConsole
* Description   :   Register the Debug Console plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterDebugConsole(TNSPlugin *self);
slim_bool NDS_NF_RegisterKeyEventConfigurator(TNSPlugin *self);
slim_bool NDS_NF_RegisterSystemEventConfigurator(TNSPlugin *self);
slim_bool NDS_NF_RegisterNFPlayer(TNSPlugin *self);

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterPinManager
* Description   :   Register the PinManager Plugin to NetFront Engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterPinManager(TNSPlugin *self);

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterKeyboard
* Description   :   Register the UserKeyboard Plugin to NetFront Engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterKeyboard(TNSPlugin *self);

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterMediaFactory
* Description   :   Register the UserKeyboard Plugin to NetFront Engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterMediaFactory(TNSPlugin *self);

/*****************************************************************************
*
* Function Name :   NfpMediaFactory_HandelMarkerEvent
* Description   :   Send audio src listener event to HTML application
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void NfpMediaFactory_HandelMarkerEvent(void);

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterSysUtil
* Description   :   Register the SysUtil Plugin to NetFront Engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterSysUtil(TNSPlugin *self);

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterDTVBank
* Description   :   Register the DTVBank Plugin to NetFront Engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
#ifdef ENABLE_PLUGIN_DTVBANK
slim_bool NDS_NF_RegisterDTVBank(TNSPlugin *self);
#endif /* ENABLE_PLUGIN_DTVBANK */

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterIme
* Description   :   Register the Chinese IME Plugin to NetFront Engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registration is succesfull
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
#ifdef FEATURE_CHINESE_INPUT_METHOD
slim_bool NDS_NF_RegisterIme(TNSPlugin *self);
#endif /* FEATURE_CHINESE_INPUT_METHOD */

/*****************************************************************************
*
* Function Name :   NFWRAP_APA_NewNDCObject
* Description   :   Wrapper to create NDC Object
* Parameters    :   NPP instance,
*                   in- TNDCObjectInfo,
*                   out- TNDCValue,
*                   out- slim_pix object,
*                   cb- slim_nsplugin_delete_ndc_object_notify_proc
* Changes       :
* Returns       :   slim_int Success status/Error Type
*
*****************************************************************************/
slim_int NFWRAP_APA_NewNDCObject(NPP instance, TNDCObjectInfo *in_info, TNDCValue *out_value,
    slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc);

/*****************************************************************************
*
* Function Name :   NFWRAP_APA_RegisterNDCObject
* Description   :   Wrapper to register NDC Object
* Parameters    :   NPP instance,
*                   in- TNDCObjectInfo,
*                   out- slim_pix object,
*                   cb- slim_nsplugin_delete_ndc_object_notify_proc
* Changes       :
* Returns       :   NPError Success status/Error Type
*
*****************************************************************************/
NPError NFWRAP_APA_RegisterNDCObject(NPP instance, TNDCObjectInfo *in_info,
    slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc);

/*****************************************************************************
*
* Function Name :   NFPLUGIN_NDCDeleteCallback
* Description   :   Callback to notify NDC Object deletion
* Parameters    :   out- TNSPlugin,
*                   out- slim_pix object
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void NFPLUGIN_NDCDeleteCallback(TNSPlugin *self, slim_pix in_object_pix);

/*****************************************************************************
*
* Function Name :   NFPlayer_IsPlaying
* Description   :   To Check the state of player (plugin)
* Parameters    :   none
* Changes       :
* Returns       :   slim_true if Player is in playing state else slim_false
*
*****************************************************************************/
slim_bool NFPlayer_IsPlaying(void);

/*******************************************************************************
*
*  Function Name    : NDS_NF_RegisterUnitTest
*  Description      : Registers CUNIT plugin with Netfront Engine.
*
*  Parameters       : TNSPlugin *self
*
*  Returns          : slim_bool
*
******************************************************************************/
slim_bool NDS_NF_RegisterUnitTest(TNSPlugin *self);

/*****************************************************************************
* Function Name : NFPLUGIN_DummySetterProperty
* Description   : Assign this dummy setter proc, if the plug-in property is read only
* Parameters    :
* Changes       :
* Returns       : SLIM_E_OK
*****************************************************************************/
slim_int NFPLUGIN_DummySetterProperty(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCPropInfo *property_info, _in_ slim_char *value);

/*****************************************************************************
* Function Name : NFPLUGIN_RegisterNdcObject
* Description   : Method to register NDC object
* Parameters    :
* Changes       :
* Returns       : NPError
*****************************************************************************/
NPError NFPLUGIN_RegisterNdcObject(_in_ NPP instance,
    _in_ NF_PLUGIN_PROP_FORMAT *property_list, _in_ ULONG num_of_properties,
    _in_ NF_PLUGIN_METH_FORMAT *method_list, _in_ ULONG num_of_methods,
    _in_ slim_opaque user_data, _in_ slim_nsplugin_delete_ndc_object_notify_proc ndc_delete_cb);

/*****************************************************************************
* Function Name : NFPLUGIN_NewNdcObject
* Description   : Method to create new NDC object
* Parameters    :
* Changes       :
* Returns       : NPError
*****************************************************************************/
NPError NFPLUGIN_NewNdcObject(_in_ NPP instance,
    _in_ NF_PLUGIN_PROP_FORMAT *property_list, _in_ ULONG num_of_properties,
    _in_ NF_PLUGIN_METH_FORMAT *method_list, _in_ ULONG num_of_methods,
    _in_ slim_opaque user_data, _in_ slim_nsplugin_delete_ndc_object_notify_proc ndc_delete_cb,
    _out_ TNDCValue *result);

/*****************************************************************************
* Function Name : NFPLUGIN_IsValidJsParams
* Description   : method to validate JS params
* Parameters    : expected_argc, present_argc, argv
* Changes       :
* Returns       : BOOLEAN
*****************************************************************************/
BOOLEAN NFPLUGIN_IsValidJsParams(_in_ slim_int expected_argc, _in_ slim_int present_argc,
    _in_ slim_char **argv);

/*****************************************************************************
* Function Name : NFPLUGIN_AddEventListener
* Description   : method to add event listener to plugin
* Parameters    : listener, argc, argn, argv, event_name
* Changes       :
* Returns       : void
*****************************************************************************/
NPError NFPLUGIN_AddEventListener(_in_ TNDCEventListener *listener, _in_ int16 argc,
    _in_ char *argn[], _in_ char *argv[], _in_ char *event_name);

/*****************************************************************************
* Function Name : NFPLUGIN_RemoveEventListener
* Description   : method to add event listener from plugin
* Parameters    : listener
* Changes       :
* Returns       : void
*****************************************************************************/
void NFPLUGIN_RemoveEventListener(_in_ TNDCEventListener *listener);

/*****************************************************************************
* Function Name : NDS_NF_RegisterCanvas
* Description   : To register canvas plug-in with NF Engine
* Parameters    :
* Changes       :
* Returns       : BOOLEAN
*                   slim_true  - Registration is success
*                   slim_false - Registration is falied
*****************************************************************************/
slim_bool NDS_NF_RegisterCanvas(TNSPlugin *self);

/*****************************************************************************
* Function Name : NFPCANVAS_GetCanvasFromNatRef
* Description   : To return DavinciCanvas* from given canvas native reference
* Parameters    : native_ref*
* Changes       :
* Returns       : void*
*****************************************************************************/
void* CANVAS_GetDavinciCanvasFromNatRef(_in_ void *native_ref);

/*****************************************************************************
* Function Name : CANVAS_SendStateChangeEvent
* Description   : To send canvas state change event to application
* Parameters    : void
* Changes       :
* Returns       : void
*****************************************************************************/
void CANVAS_SendStateChangeEvent(void);

#ifdef FEATURE_ANIMAGIK_V3
/*****************************************************************************
* Function Name : ANIMAGIK_CanvasDestroyHandler
* Description   : To destroy linked animation & animator objects, if canvas object is deleted.
* Parameters    : *canvas_nat_obj - Canvas native object
*                 is_force_destroy
*                   TRUE  - Destroy all the linked animation & animtor objects
*                   FALSE - Don't destroy the linked animation & animtor objects
* Changes       :
* Returns       : BOOLEAN
*                   TRUE  - Canvas is not mapped with any animation object
*                   FALSE - Canvas is mapped with some animation object
*****************************************************************************/
BOOLEAN ANIMAGIK_CanvasDestroyHandler(_in_ void *canvas_nat_ref, _in_ BOOLEAN is_force_destroy);

/*****************************************************************************
* Function Name : NDS_NF_RegisterAnimagik
* Description   : To register animagik plug-in with NF Engine
* Parameters    :
* Changes       :
* Returns       : BOOLEAN
*                   slim_true  - Registration is success
*                   slim_false - Registration is falied
*****************************************************************************/
slim_bool NDS_NF_RegisterAnimagik(TNSPlugin *self);

/*****************************************************************************
* Function Name : ANIMAGIK_SendStateChangeEvent
* Description   : To send animagik state change event to application
* Parameters    : void
* Changes       :
* Returns       : void
*****************************************************************************/
void ANIMAGIK_SendStateChangeEvent(void);

/*****************************************************************************
* Function Name : ANIMAGIK_StateChangeEventHandler
* Description   : To handle animation state change event posted from animagik callback
* Parameters    : void*
* Changes       :
* Returns       : STATUS
*****************************************************************************/
STATUS ANIMAGIK_StateChangeEventHandler(_in_ void *payload);
#endif /* FEATURE_ANIMAGIK_V3 */

#ifdef SLIM_CONFIG_USE_MEDIA
/*****************************************************************************
* Function Name : MEDIAPLAYER_RegisterMIMEType
* Description   : To register the mime types for media player
* Parameters    : VOID
* Changes       :
* Returns       : VOID
*****************************************************************************/
void MEDIAPLAYER_RegisterMIMEType(void);

#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT
/*****************************************************************************
* Function Name : NDS_NF_RegisterTrackList
* Description   : To register tracklist for HTML5 Video element
* Parameters    :
* Changes       :
* Returns       : BOOLEAN
*                   slim_true  - Registration is success
*                   slim_false - Registration is falied
*****************************************************************************/
slim_bool NDS_NF_RegisterTrackList(TNSPlugin *self);

/*****************************************************************************
* Function Name : TRACKLIST_MediaElementRemovedFromPage
* Description   : Notify to tracklist plug-in to reset event post state, if media element is removed / replaced
* Parameters    :
* Changes       :
* Returns       : void
*****************************************************************************/
void TRACKLIST_MediaElementRemovedFromPage(void);
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */

#endif /* SLIM_CONFIG_USE_MEDIA */

#ifdef FEATURE_CMAF
/*****************************************************************************
* Function Name : NDS_NF_RegisterWebIntent
* Description   : To notify web intent events to application
* Parameters    :
* Changes       :
* Returns       : BOOLEAN
*                   slim_true  - Registration is success
*                   slim_false - Registration is falied
*****************************************************************************/
slim_bool NDS_NF_RegisterWebIntent(_in_ TNSPlugin *self);

/*****************************************************************************
* Function Name : WEBINTENT_OnIntentEvent
* Description   : To send onIntent event to application
* Parameters    : void
* Changes       :
* Returns       : void
*****************************************************************************/
void WEBINTENT_OnIntentEvent(void);

/*****************************************************************************
* Function Name : NDS_NF_RegisterDocVisibility
* Description   : To register document extension for propogating visibility changes
* Parameters    :
* Changes       :
* Returns       : BOOLEAN
*                   slim_true  - Registration is success
*                   slim_false - Registration is falied
*****************************************************************************/
slim_bool NDS_NF_RegisterDocVisibility(_in_ TNSPlugin *self);
/*****************************************************************************
*
* Function Name :   DocVisibility_ApplicationStateChange
* Description      :   Method to notify the application state change
*
* Parameters      :   IN: prev_state - previous state of application.
*                        :   IN : curr_state - current state of the application
* Returns       :   void
*
*****************************************************************************/
void DOCVISIBILITY_ApplicationStateChange(_in_ ULONG prev_state,
                                                  _in_ ULONG curr_state);
#endif /* FEATURE_CMAF */

#endif /*NETFRONT_PLUGIN_H_*/

