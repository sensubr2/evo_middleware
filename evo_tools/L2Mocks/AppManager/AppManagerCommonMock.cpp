/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * AppManagerCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for AppManager functions. It uses Unique class object to handle C to CPP call transition.
 */

#include "AppManagerCommonMock.h"

extern "C" {

/* Mock Function Implementation - Initialization Functions */
STATUS APPMGRInit(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRInit());
}

STATUS AppMgr_Engine_Init(void)
{
    return (GetInstance<AppManagerCommonMock>().AppMgr_Engine_Init());
}

STATUS APPMGRHandleLowMemory(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRHandleLowMemory());
}

/* Mock Function Implementation - Registration Functions */
STATUS APPMGRRegister(APPMGR_CONTENT_TYPE contentType, APPMGR_ENGINE_TYPE engineType, APP_TAG *appTag)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegister(contentType, engineType, appTag));
}

STATUS APPMGRSetCallbacks(APP_TAG appTag, APPMGR_ENGINE_CALLBACKS *engineCallbacks)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSetCallbacks(appTag, engineCallbacks));
}

USHORT APPMGRGetNumOfRegisteredEngines(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetNumOfRegisteredEngines());
}

USHORT APPMGRGetRegisteredEngines(APPMGR_REGISTERED_ENGINE* enginelist)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetRegisteredEngines(enginelist));
}

/* Mock Function Implementation - Application Management Functions */
STATUS APPMGRStartApplication(APPMGR_START_DATA *start)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRStartApplication(start));
}

STATUS APPMGRShowApplication(APPMGR_SHOW_DATA appmgr_show_data)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRShowApplication(appmgr_show_data));
}

STATUS APPMGRHide(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRHide());
}

STATUS APPMGRClearApplicationStack(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRClearApplicationStack());
}

void APPMGRHideComplete(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    GetInstance<AppManagerCommonMock>().APPMGRHideComplete(appHandle, appDestroyParams);
}

STATUS APPMGRApplicationFinished(BOOLEAN exitAllInteractive)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRApplicationFinished(exitAllInteractive));
}

STATUS APPMGRGetApplicationState(APPMGR_APPLICATION_STATE *state)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetApplicationState(state));
}

STATUS APPMGRGetApplicationVersion(APP_TAG appTag, UBYTE **version)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetApplicationVersion(appTag, version));
}

STATUS APPMGRGetApplicationErrorCode(USHORT *errorCode)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetApplicationErrorCode(errorCode));
}

/* Mock Function Implementation - Drawing Functions */
STATUS APPMGRRedrawApplication(TAG areaTag, TAG offscreenAreaTag)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRedrawApplication(areaTag, offscreenAreaTag));
}

/* Mock Function Implementation - Event Handling Functions */
STATUS APPMGRHandleTriggerEvent(ULONG event, void *payload)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRHandleTriggerEvent(event, payload));
}

/* Mock Function Implementation - Content Type Functions */
STATUS APPMGRDetermineContentType(UBYTE *url, UBYTE *data, APPMGR_CONTENT_TYPE *contentType)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRDetermineContentType(url, data, contentType));
}

STATUS APPMGRDetermineInteractiveAppURL(UBYTE *url, USHORT urlLen, BOOLEAN *isIAppURL)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRDetermineInteractiveAppURL(url, urlLen, isIAppURL));
}

STATUS APPMGRGetApplicationTag(APPMGR_CONTENT_TYPE contentType, APPMGR_ENGINE_TYPE engine_type, APP_TAG *appTag)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetApplicationTag(contentType, engine_type, appTag));
}

APPMGR_ENGINE_TYPE APPMGRGetConfiguredHTMLAppEngine(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetConfiguredHTMLAppEngine());
}

/* Mock Function Implementation - Font Management Functions */
STATUS APPMGRRegisterFont(CORE_FONT *font, UBYTE *data, ULONG size, UBYTE *font_face_name, BOOLEAN dynamic, UBYTE language_charset, UBYTE visible_charset, UBYTE point_size, UBYTE font_type)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterFont(font, data, size, font_face_name, dynamic, language_charset, visible_charset, point_size, font_type));
}

STATUS APPMGRUnregisterAllDynamicFonts(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRUnregisterAllDynamicFonts());
}

STATUS APPMGRRequestFont(UBYTE *szFontFaceName, UBYTE charset, FONT_FORMAT *pFontFormat)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRequestFont(szFontFaceName, charset, pFontFormat));
}

STATUS APPMGRReleaseFont(CORE_FONT *font)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRReleaseFont(font));
}

STATUS APPMGRGetNumberFonts(USHORT *count)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetNumberFonts(count));
}

STATUS APPMGRGetFontDetails(USHORT font_index, UBYTE *pointSize, UBYTE *charSet, UBYTE **fontFaceName)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetFontDetails(font_index, pointSize, charSet, fontFaceName));
}

/* Mock Function Implementation - Language Functions */
STATUS APPMGRGetISO639Language(ISO639 *iso639Language)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetISO639Language(iso639Language));
}

STATUS APPMGRSetISO639Language(ISO639 *iso639Language)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSetISO639Language(iso639Language));
}

/* Mock Function Implementation - Text Modifier Functions */
STATUS APPMGRRegisterTextModifierFn(UBYTE charset, BOOLEAN bPostWordWrap, APPMGR_MODIFY_TEXT_BUFFER_FN modifyTextBufferFn)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterTextModifierFn(charset, bPostWordWrap, modifyTextBufferFn));
}

/* Mock Function Implementation - Graphics Functions */
STATUS APPMGR_RegisterGraphicsCallbackHandler(ULONG event, void* payload)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_RegisterGraphicsCallbackHandler(event, payload));
}

STATUS APPMGR_SetPlaneVisibility(int visibility)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_SetPlaneVisibility(visibility));
}

STATUS APPMGR_RegisterGraphicsCallback(int client_id, void* plane_handle, APPMGR_GFX_CALLBACK_FUNC callback_fn)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_RegisterGraphicsCallback(client_id, plane_handle, callback_fn));
}

#ifdef FEATURE_OVERLAY_APP
/* Mock Function Implementation - Overlay Application Functions */
STATUS APPMGRGetOverlayApplicationInfo(APPMGR_APPLICATION_INFO *app_info)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetOverlayApplicationInfo(app_info));
}
#endif

/* Mock Function Implementation - Event Functions (from appmgrevent.h) */
STATUS APPMGRRegisterForEventNotify(ULONG event, APPMGR_EVENT_HANDLER event_handler)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterForEventNotify(event, event_handler));
}

STATUS APPMGRUnRegisterEventNotify(APPMGR_EVENT_HANDLER event_handler)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRUnRegisterEventNotify(event_handler));
}

STATUS APPMGRPostSelfEvent(ULONG event, void *payload, USHORT payload_length)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRPostSelfEvent(event, payload, payload_length));
}

STATUS APPMGR_InitHandlerList(const EVENTHDL *initial_handler)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_InitHandlerList(initial_handler));
}

STATUS APPMGR_SetHandlerList(const EVENTHDL *h)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_SetHandlerList(h));
}

STATUS APPMGR_SetDefaultHandlerList(const EVENTHDL *h)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_SetDefaultHandlerList(h));
}

#ifdef FEATURE_MULTI_PROC_SYSTEM
STATUS APPMGR_SendCoreEventToApplication(ULONG event, void *payload, USHORT payload_len)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_SendCoreEventToApplication(event, payload, payload_len));
}
#else
STATUS APPMGR_SendCoreEventToApplication(ULONG event, void *payload)
{
    return (GetInstance<AppManagerCommonMock>().APPMGR_SendCoreEventToApplication(event, payload));
}
#endif

void APPMGREvent_Shutdown(void)
{
    GetInstance<AppManagerCommonMock>().APPMGREvent_Shutdown();
}

STATUS APPMGRRegisterForAlarmEvent(UBYTE client_id, APPMGR_ALARM_EVENT_HANDLER event_handler, ULONG *client_handle)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterForAlarmEvent(client_id, event_handler, client_handle));
}

STATUS APPMGRUnRegisterForAlarmEvent(ULONG client_handle)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRUnRegisterForAlarmEvent(client_handle));
}

STATUS APPMGRSetAlarmCall(ULONG client_handle, ULONG duration)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSetAlarmCall(client_handle, duration));
}

STATUS APPMGREvent_InitEnhancedKeyConfigMap(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREvent_InitEnhancedKeyConfigMap());
}

STATUS APPMGREvent_GetEnhancedKeyConfig(APPMGR_ENHANCE_KEY_CONFIG* config)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREvent_GetEnhancedKeyConfig(config));
}

STATUS APPMGREvent_SetEnhancedKeyConfig(APPMGR_ENHANCE_KEY_CONFIG* key_config)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREvent_SetEnhancedKeyConfig(key_config));
}

#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
void APPMGREvent_ClearEnhanceKeyData(void)
{
    GetInstance<AppManagerCommonMock>().APPMGREvent_ClearEnhanceKeyData();
}
#endif

/* Mock Function Implementation - Service and Component Functions */
#if defined(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION)
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection, BOOLEAN track_last_tuned_service, BOOLEAN enable_default_components)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceSelectService(service_ref, xConnection, track_last_tuned_service, enable_default_components));
}
#else
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceSelectService(service_ref, xConnection));
}
#endif

STATUS APPMGRServiceCurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status, TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceCurrentServiceStatus(service, status, xConnection));
}

STATUS APPMGRServiceCurrentComponentStatus(SERVICE_REF *service, COMPONENT_TYPE component_type, COMPONENT_STATUS *component_status, TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceCurrentComponentStatus(service, component_type, component_status, xConnection));
}

STATUS APPMGRServiceSelectComponent(SERVICE_REF *service_ref, UBYTE component_tag, TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceSelectComponent(service_ref, component_tag, xConnection));
}

STATUS APPMGRServiceEnquireVideoParameters(VIDEO_CONFIG *vc, TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceEnquireVideoParameters(vc, xConnection));
}

STATUS APPMGRServiceEnableComponent(COMPONENT_TYPE component, BOOLEAN enable, TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceEnableComponent(component, enable, xConnection));
}

STATUS APPMGRServiceStartVideoDecoding(TAG xConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceStartVideoDecoding(xConnection));
}

STATUS APPMGRServiceSetCurrentFreezeFrameMode(VIDEO_STOP_MODES mode, TAG xconnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceSetCurrentFreezeFrameMode(mode, xconnection));
}

STATUS APPMGRServiceGetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, TAG xconnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRServiceGetCurrentFreezeFrameMode(mode, xconnection));
}

/* Mock Function Implementation - Enquiry Functions */
STATUS APPMGREnquiryGetServiceName(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquiryGetServiceName(service_ref, name, max_size));
}

STATUS APPMGREnquiryGetServiceProvider(SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquiryGetServiceProvider(service_ref, provider, max_size));
}

STATUS APPMGREnquiryGetServiceInfo(SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquiryGetServiceInfo(service_ref, service_info));
}

STATUS APPMGREnquiryGetServiceType(SERVICE_REF *service_ref, UBYTE *service_type)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquiryGetServiceType(service_ref, service_type));
}

STATUS APPMGRGetServiceUpDown(BOOLEAN get_next, SERVICE_REF *service_ref, BOOLEAN match_service_type)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetServiceUpDown(get_next, service_ref, match_service_type));
}

STATUS APPMGREnquiryServiceRefToPseudoCh(SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquiryServiceRefToPseudoCh(service_ref, ch_no, table));
}

STATUS APPMGREnquirySchEventDescription(SERVICE_REF *service_ref, USHORT event_id, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquirySchEventDescription(service_ref, event_id, date_time, event_description, max_size, time_search));
}

/* Mock Function Implementation - Service Handler Callbacks */
STATUS APPMGRRegisterServiceHandlerCallbacks(APPMGR_SERVICE_STATUS_CALLBACK serviceStatus)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterServiceHandlerCallbacks(serviceStatus));
}

STATUS APPMGRHandleServiceStatusEvent(ULONG event, APPMGR_SERVICE_STATUS *payload)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRHandleServiceStatusEvent(event, payload));
}

STATUS APPMGRGetCurrentXConnection(TAG *XConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetCurrentXConnection(XConnection));
}

/* Mock Function Implementation - Keyboard Functions */
STATUS APPMGRRegisterKeyboards(const APPMGR_KEYBOARD *keyboards[], UBYTE numberKeyboards)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterKeyboards(keyboards, numberKeyboards));
}

STATUS APPMGREnquireKeyboards(const APPMGR_KEYBOARD ***keyboards, UBYTE *numberKeyboards)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquireKeyboards(keyboards, numberKeyboards));
}

STATUS APPMGREnquireCurrentKeyboard(const APPMGR_KEYBOARD **keyboard, ISO639 *language)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquireCurrentKeyboard(keyboard, language));
}

STATUS APPMGRSelectKeyboardLanguage(ISO639 language)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSelectKeyboardLanguage(language));
}

STATUS APPMGRSelectKeyboard(UBYTE *name)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSelectKeyboard(name));
}

STATUS APPMGRTranslateKeyboardKey(ULONG keyboardEvent, ULONG *translation)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRTranslateKeyboardKey(keyboardEvent, translation));
}

STATUS APPMGRCapsLockPressed(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRCapsLockPressed());
}

/* Mock Function Implementation - Last EPG Service Functions */
STATUS APPMGRSetLastEPGServiceViewed(SERVICE_REF *service_ref)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSetLastEPGServiceViewed(service_ref));
}

STATUS APPMGREnquireLastEPGServiceViewed(SERVICE_REF *service_ref)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnquireLastEPGServiceViewed(service_ref));
}

/* Mock Function Implementation - Additional Font Functions */
STATUS APPMGRRegisterFontEx(APP_FONT *app_font)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterFontEx(app_font));
}

/* Mock Function Implementation - OFS Handler */
STATUS APPMGROFSHandler(ULONG event, void *payload)
{
    return (GetInstance<AppManagerCommonMock>().APPMGROFSHandler(event, payload));
}

/* Mock Function Implementation - Enhanced Key Configuration */
STATUS APPMGREnableEnhancedKeyHandling(BOOLEAN enable)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnableEnhancedKeyHandling(enable));
}

/* Mock Function Implementation - Genre Schedule Event Callback */
STATUS APPMGRRegisterGenreSchEventEnqCallback(APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT genreSchGridEvent)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterGenreSchEventEnqCallback(genreSchGridEvent));
}

/* Mock Function Implementation - IP Callbacks */
STATUS APPMGRRegisterIPCallbacks(APPMGR_IP_CALLBACK_ENTRY *callbackList)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterIPCallbacks(callbackList));
}

/* Mock Function Implementation - Additional Application Management */
STATUS APPMGRKeepIFrameOnAppStart(BOOLEAN keepIFrame)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRKeepIFrameOnAppStart(keepIFrame));
}

STATUS APPMGRRestoreUserMuteStatusIfRequired(void)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRestoreUserMuteStatusIfRequired());
}

STATUS APPMGRSetInteractiveRunningStatus(BOOLEAN running)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSetInteractiveRunningStatus(running));
}

STATUS APPMGRGetAutoBiDiProceeeing(BOOLEAN *automatic)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetAutoBiDiProceeeing(automatic));
}

STATUS APPMGRSetAutoBiDiProceeeing(BOOLEAN automatic)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRSetAutoBiDiProceeeing(automatic));
}

STATUS APPMGRRecreateOsd(USHORT u16DispResolution, TAG *onScreenArea, TAG *offScreenArea)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRecreateOsd(u16DispResolution, onScreenArea, offScreenArea));
}

STATUS APPMGRGetAppId(UBYTE appId[APP_ID_DESCRIPTOR_LEN], UBYTE *url)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRGetAppId(appId, url));
}

/* Mock Function Implementation - Callback Registration Functions */
STATUS APPMGRRegisterCallbacks(APPMGR_CALLBACK_ENTRY *interfaces)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterCallbacks(interfaces));
}

STATUS APPMGRRegisterCACallbacks(APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK isPurchaseSlotFree, APPMGR_STORE_PURCHASE_RECORD_CALLBACK storePurchaseRecord)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterCACallbacks(isPurchaseSlotFree, storePurchaseRecord));
}

STATUS APPMGRRegisterSetSubtitleFontCallback(APPMGR_SUBTITLE_FONT_CALLBACK subtitle_font_callback)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterSetSubtitleFontCallback(subtitle_font_callback));
}

STATUS APPMGRRegisterBlockedServiceCallback(APPMGR_BLOCKED_SERVICE_CALLBACK isServiceBlocked)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterBlockedServiceCallback(isServiceBlocked));
}

STATUS APPMGRRegisterPINCallbacks(APPMGR_LIMITS_OVERRIDEN_CALLBACK limitsOverriden, APPMGR_PIN_VALIDATED_CALLBACK pinValidated)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterPINCallbacks(limitsOverriden, pinValidated));
}

STATUS APPMGREnableTransitionLogging(BOOLEAN enabled)
{
    return (GetInstance<AppManagerCommonMock>().APPMGREnableTransitionLogging(enabled));
}

STATUS APPMGRRegisterEventBookingCallback(APPMGR_EVENT_BOOKING_CALLBACK epgEventBooking)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterEventBookingCallback(epgEventBooking));
}

STATUS APPMGRRegisterAudioCallbacks(APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK get_num_audio_langs, APPMGR_GET_AUDIO_LANG_CALLBACK get_audio_lang)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterAudioCallbacks(get_num_audio_langs, get_audio_lang));
}

STATUS APPAMSRegisterCallback(APPMGR_CALLBACK_FN callback)
{
    return (GetInstance<AppManagerCommonMock>().APPAMSRegisterCallback(callback));
}

STATUS APPMGRRegisterServiceCallbacks(APPMGR_SELECT_SERVICE_CALLBACK selectService,
                                      APPMGR_CURRENT_SERVICE_STATUS_CALLBACK currentServiceStatus,
                                      APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK currentComponentStatus,
                                      APPMGR_SELECT_COMPONENT_CALLBACK selectComponent,
                                      APPMGR_VIDEO_PARAMETERS_CALLBACK videoParameters,
                                      APPMGR_ENABLE_COMPONENT_CALLBACK enableComponent,
                                      APPMGR_START_VIDEO_DECODING_CALLBACK startVideoDecoding,
                                      APPMGR_SET_CURRENT_FREEZE_FRAME_MODE setCurrentFreezeFrameMode,
                                      APPMGR_GET_CURRENT_FREEZE_FRAME_MODE getCurrentFreezeFrameMode,
                                      APPMGR_ENQUIRY_SERVICE_NAME getServiceName,
                                      APPMGR_ENQUIRY_SERVICE_PROVIDER getServiceProvider,
                                      APPMGR_ENQUIRY_SERVICE_INFO getServiceInfo,
                                      APPMGR_ENQUIRY_SERVICE_TYPE getServiceType,
                                      APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH serviceRefToPseudoCh,
                                      APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION schEventDescription,
                                      APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterServiceCallbacks(selectService, currentServiceStatus, currentComponentStatus, selectComponent, videoParameters, enableComponent, startVideoDecoding, setCurrentFreezeFrameMode, getCurrentFreezeFrameMode, getServiceName, getServiceProvider, getServiceInfo, getServiceType, serviceRefToPseudoCh, schEventDescription, enquireXConnection));
}

/* Mock Function Implementation - Operation Invocation */
STATUS APPMGRHandleDVBURL(UBYTE *url)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRHandleDVBURL(url));
}

STATUS APPMGRInvokeOperation(ULONG opId, void *data)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRInvokeOperation(opId, data));
}

STATUS APPMGRRegisterParentalLockPinRequiredCallback(APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK isParentalLockPinRequired)
{
    return (GetInstance<AppManagerCommonMock>().APPMGRRegisterParentalLockPinRequiredCallback(isParentalLockPinRequired));
}

}



