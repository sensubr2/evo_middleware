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
 * AppManagerCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for AppManager functions. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef APPMANAGER_COMMON_MOCK_H
#define APPMANAGER_COMMON_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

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
#include "appmgrevent.h"
#include "apiofs.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "apiinit.h"
#include "appip.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/* Typedef for complex function signature to avoid MOCK_METHOD macro issues */
typedef STATUS (*APPMGRServiceCallbacksFuncPtr)(
    APPMGR_SELECT_SERVICE_CALLBACK selectService,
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
    APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection);

/**
 * @class AppManagerCommonMock
 * @brief Mock class for all public APIs in AppManager
 */
class AppManagerCommonMock : public EvoModuleMock
{
public:
    virtual ~AppManagerCommonMock(){}

    // Initialization Functions
    MOCK_METHOD(STATUS, APPMGRInit, (), ());
    MOCK_METHOD(STATUS, APPMGRHandleLowMemory, (), ());
    
    // Registration Functions
    MOCK_METHOD(STATUS, APPMGRRegister, (APPMGR_CONTENT_TYPE contentType, APPMGR_ENGINE_TYPE engineType, APP_TAG *appTag), ());
    MOCK_METHOD(STATUS, APPMGRSetCallbacks, (APP_TAG appTag, APPMGR_ENGINE_CALLBACKS *engineCallbacks), ());
    MOCK_METHOD(USHORT, APPMGRGetNumOfRegisteredEngines, (), ());
    MOCK_METHOD(USHORT, APPMGRGetRegisteredEngines, (APPMGR_REGISTERED_ENGINE* enginelist), ());
    
    // Application Management Functions
    MOCK_METHOD(STATUS, APPMGRStartApplication, (APPMGR_START_DATA *start), ());
    MOCK_METHOD(STATUS, APPMGRShowApplication, (APPMGR_SHOW_DATA appmgr_show_data), ());
    MOCK_METHOD(STATUS, APPMGRHide, (), ());
    MOCK_METHOD(STATUS, APPMGRClearApplicationStack, (), ());
    MOCK_METHOD(void, APPMGRHideComplete, (APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams), ());
    MOCK_METHOD(STATUS, APPMGRApplicationFinished, (BOOLEAN exitAllInteractive), ());
    MOCK_METHOD(STATUS, APPMGRGetApplicationState, (APPMGR_APPLICATION_STATE *state), ());
    MOCK_METHOD(STATUS, APPMGRGetApplicationVersion, (APP_TAG appTag, UBYTE **version), ());
    MOCK_METHOD(STATUS, APPMGRGetApplicationErrorCode, (USHORT *errorCode), ());
    
    // Drawing Functions
    MOCK_METHOD(STATUS, APPMGRRedrawApplication, (TAG areaTag, TAG offscreenAreaTag), ());
    
    // Event Handling Functions
    MOCK_METHOD(STATUS, APPMGRHandleTriggerEvent, (ULONG event, void *payload), ());
    
    // Content Type Functions
    MOCK_METHOD(STATUS, APPMGRDetermineContentType, (UBYTE *url, UBYTE *data, APPMGR_CONTENT_TYPE *contentType), ());
    MOCK_METHOD(STATUS, APPMGRDetermineInteractiveAppURL, (UBYTE *url, USHORT urlLen, BOOLEAN *isIAppURL), ());
    MOCK_METHOD(STATUS, APPMGRGetApplicationTag, (APPMGR_CONTENT_TYPE contentType, APPMGR_ENGINE_TYPE engine_type, APP_TAG *appTag), ());
    MOCK_METHOD(APPMGR_ENGINE_TYPE, APPMGRGetConfiguredHTMLAppEngine, (), ());
    
    // Font Management Functions
    MOCK_METHOD(STATUS, APPMGRRegisterFont, (CORE_FONT *font, UBYTE *data, ULONG size, UBYTE *font_face_name, BOOLEAN dynamic, UBYTE language_charset, UBYTE visible_charset, UBYTE point_size, UBYTE font_type), ());
    MOCK_METHOD(STATUS, APPMGRUnregisterAllDynamicFonts, (), ());
    MOCK_METHOD(STATUS, APPMGRRequestFont, (UBYTE *szFontFaceName, UBYTE charset, FONT_FORMAT *pFontFormat), ());
    MOCK_METHOD(STATUS, APPMGRReleaseFont, (CORE_FONT *font), ());
    MOCK_METHOD(STATUS, APPMGRGetNumberFonts, (USHORT *count), ());
    MOCK_METHOD(STATUS, APPMGRGetFontDetails, (USHORT font_index, UBYTE *pointSize, UBYTE *charSet, UBYTE **fontFaceName), ());
    
    // Language Functions
    MOCK_METHOD(STATUS, APPMGRGetISO639Language, (ISO639 *iso639Language), ());
    MOCK_METHOD(STATUS, APPMGRSetISO639Language, (ISO639 *iso639Language), ());
    
    // Text Modifier Functions
    MOCK_METHOD(STATUS, APPMGRRegisterTextModifierFn, (UBYTE charset, BOOLEAN bPostWordWrap, APPMGR_MODIFY_TEXT_BUFFER_FN modifyTextBufferFn), ());
    
    // Graphics Functions
    MOCK_METHOD(STATUS, APPMGR_RegisterGraphicsCallbackHandler, (ULONG event, void* payload), ());
    MOCK_METHOD(STATUS, APPMGR_SetPlaneVisibility, (int visibility), ());
    MOCK_METHOD(STATUS, APPMGR_RegisterGraphicsCallback, (int client_id, void* plane_handle, APPMGR_GFX_CALLBACK_FUNC callback_fn), ());
    
#ifdef FEATURE_OVERLAY_APP
    // Overlay Application Functions
    MOCK_METHOD(STATUS, APPMGRGetOverlayApplicationInfo, (APPMGR_APPLICATION_INFO *app_info), ());
#endif
    
    // Event Functions (from appmgrevent.h)
    MOCK_METHOD(STATUS, APPMGRRegisterForEventNotify, (ULONG event, APPMGR_EVENT_HANDLER event_handler), ());
    MOCK_METHOD(STATUS, APPMGRUnRegisterEventNotify, (APPMGR_EVENT_HANDLER event_handler), ());
    MOCK_METHOD(STATUS, APPMGRPostSelfEvent, (ULONG event, void *payload, USHORT payload_length), ());
    MOCK_METHOD(STATUS, APPMGR_InitHandlerList, (const EVENTHDL *initial_handler), ());
    MOCK_METHOD(STATUS, APPMGR_SetHandlerList, (const EVENTHDL *h), ());
    MOCK_METHOD(STATUS, APPMGR_SetDefaultHandlerList, (const EVENTHDL *h), ());
    
#ifdef FEATURE_MULTI_PROC_SYSTEM
    MOCK_METHOD(STATUS, APPMGR_SendCoreEventToApplication, (ULONG event, void *payload, USHORT payload_len), ());
#else
    MOCK_METHOD(STATUS, APPMGR_SendCoreEventToApplication, (ULONG event, void *payload), ());
#endif
    
    MOCK_METHOD(void, APPMGREvent_Shutdown, (), ());
    MOCK_METHOD(STATUS, APPMGRRegisterForAlarmEvent, (UBYTE client_id, APPMGR_ALARM_EVENT_HANDLER event_handler, ULONG *client_handle), ());
    MOCK_METHOD(STATUS, APPMGRUnRegisterForAlarmEvent, (ULONG client_handle), ());
    MOCK_METHOD(STATUS, APPMGRSetAlarmCall, (ULONG client_handle, ULONG duration), ());
    MOCK_METHOD(STATUS, APPMGREvent_InitEnhancedKeyConfigMap, (), ());
    MOCK_METHOD(STATUS, APPMGREvent_GetEnhancedKeyConfig, (APPMGR_ENHANCE_KEY_CONFIG* config), ());
    MOCK_METHOD(STATUS, APPMGREvent_SetEnhancedKeyConfig, (APPMGR_ENHANCE_KEY_CONFIG* key_config), ());
    
#if ((defined FEATURE_LONG_REPEAT_KEY_SUPPORT) || (defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR))
    MOCK_METHOD(void, APPMGREvent_ClearEnhanceKeyData, (), ());
#endif

    // Additional Service and Component Functions
#if defined(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION)
    MOCK_METHOD(STATUS, APPMGRServiceSelectService, (SERVICE_REF *service_ref, TAG xConnection, BOOLEAN track_last_tuned_service, BOOLEAN enable_default_components), ());
#else
    MOCK_METHOD(STATUS, APPMGRServiceSelectService, (SERVICE_REF *service_ref, TAG xConnection), ());
#endif
    MOCK_METHOD(STATUS, APPMGRServiceCurrentServiceStatus, (SERVICE_REF *service, SERVICE_STATUS *status, TAG xConnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceCurrentComponentStatus, (SERVICE_REF *service, COMPONENT_TYPE component_type, COMPONENT_STATUS *component_status, TAG xConnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceSelectComponent, (SERVICE_REF *service_ref, UBYTE component_tag, TAG xConnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceEnquireVideoParameters, (VIDEO_CONFIG *vc, TAG xConnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceEnableComponent, (COMPONENT_TYPE component, BOOLEAN enable, TAG xConnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceStartVideoDecoding, (TAG xConnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceSetCurrentFreezeFrameMode, (VIDEO_STOP_MODES mode, TAG xconnection), ());
    MOCK_METHOD(STATUS, APPMGRServiceGetCurrentFreezeFrameMode, (VIDEO_STOP_MODES *mode, TAG xconnection), ());
    
    // Enquiry Functions
    MOCK_METHOD(STATUS, APPMGREnquiryGetServiceName, (SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APPMGREnquiryGetServiceProvider, (SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APPMGREnquiryGetServiceInfo, (SERVICE_REF *service_ref, SERV_INFO *service_info), ());
    MOCK_METHOD(STATUS, APPMGREnquiryGetServiceType, (SERVICE_REF *service_ref, UBYTE *service_type), ());
    MOCK_METHOD(STATUS, APPMGRGetServiceUpDown, (BOOLEAN get_next, SERVICE_REF *service_ref, BOOLEAN match_service_type), ());
    MOCK_METHOD(STATUS, APPMGREnquiryServiceRefToPseudoCh, (SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APPMGREnquirySchEventDescription, (SERVICE_REF *service_ref, USHORT event_id, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search), ());
    
    // Service Handler Callbacks
    MOCK_METHOD(STATUS, APPMGRRegisterServiceHandlerCallbacks, (APPMGR_SERVICE_STATUS_CALLBACK serviceStatus), ());
    MOCK_METHOD(STATUS, APPMGRHandleServiceStatusEvent, (ULONG event, APPMGR_SERVICE_STATUS *payload), ());
    MOCK_METHOD(STATUS, APPMGRGetCurrentXConnection, (TAG *XConnection), ());
    
    // Keyboard Functions
    MOCK_METHOD(STATUS, APPMGRRegisterKeyboards, (const APPMGR_KEYBOARD *keyboards[], UBYTE numberKeyboards), ());
    MOCK_METHOD(STATUS, APPMGREnquireKeyboards, (const APPMGR_KEYBOARD ***keyboards, UBYTE *numberKeyboards), ());
    MOCK_METHOD(STATUS, APPMGREnquireCurrentKeyboard, (const APPMGR_KEYBOARD **keyboard, ISO639 *language), ());
    MOCK_METHOD(STATUS, APPMGRSelectKeyboardLanguage, (ISO639 language), ());
    MOCK_METHOD(STATUS, APPMGRSelectKeyboard, (UBYTE *name), ());
    MOCK_METHOD(STATUS, APPMGRTranslateKeyboardKey, (ULONG keyboardEvent, ULONG *translation), ());
    MOCK_METHOD(STATUS, APPMGRCapsLockPressed, (), ());
    
    // Last EPG Service Functions
    MOCK_METHOD(STATUS, APPMGRSetLastEPGServiceViewed, (SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, APPMGREnquireLastEPGServiceViewed, (SERVICE_REF *service_ref), ());
    
    // Additional Font Functions
    MOCK_METHOD(STATUS, APPMGRRegisterFontEx, (APP_FONT *app_font), ());
    
    // OFS Handler
    MOCK_METHOD(STATUS, APPMGROFSHandler, (ULONG event, void *payload), ());
    
    // Enhanced Key Configuration
    MOCK_METHOD(STATUS, APPMGREnableEnhancedKeyHandling, (BOOLEAN enable), ());
    
    // Genre Schedule Event Callback
    MOCK_METHOD(STATUS, APPMGRRegisterGenreSchEventEnqCallback, (APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT genreSchGridEvent), ());
    
    // IP Callbacks
    MOCK_METHOD(STATUS, APPMGRRegisterIPCallbacks, (APPMGR_IP_CALLBACK_ENTRY *callbackList), ());
    
    // Additional Application Management
    MOCK_METHOD(STATUS, APPMGRKeepIFrameOnAppStart, (BOOLEAN keepIFrame), ());
    MOCK_METHOD(STATUS, APPMGRRestoreUserMuteStatusIfRequired, (), ());
    MOCK_METHOD(STATUS, APPMGRSetInteractiveRunningStatus, (BOOLEAN running), ());
    MOCK_METHOD(STATUS, APPMGRGetAutoBiDiProceeeing, (BOOLEAN *automatic), ());
    MOCK_METHOD(STATUS, APPMGRSetAutoBiDiProceeeing, (BOOLEAN automatic), ());
    MOCK_METHOD(STATUS, APPMGRRecreateOsd, (USHORT u16DispResolution, TAG *onScreenArea, TAG *offScreenArea), ());
    MOCK_METHOD(STATUS, APPMGRGetAppId, (UBYTE appId[APP_ID_DESCRIPTOR_LEN], UBYTE *url), ());
    
    // Callback Registration Functions
    MOCK_METHOD(STATUS, APPMGRRegisterCallbacks, (APPMGR_CALLBACK_ENTRY *interfaces), ());
    MOCK_METHOD(STATUS, APPMGRRegisterCACallbacks, (APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK isPurchaseSlotFree, APPMGR_STORE_PURCHASE_RECORD_CALLBACK storePurchaseRecord), ());
    MOCK_METHOD(STATUS, APPMGRRegisterSetSubtitleFontCallback, (APPMGR_SUBTITLE_FONT_CALLBACK subtitle_font_callback), ());
    MOCK_METHOD(STATUS, APPMGRRegisterBlockedServiceCallback, (APPMGR_BLOCKED_SERVICE_CALLBACK isServiceBlocked), ());
    MOCK_METHOD(STATUS, APPMGRRegisterPINCallbacks, (APPMGR_LIMITS_OVERRIDEN_CALLBACK limitsOverriden, APPMGR_PIN_VALIDATED_CALLBACK pinValidated), ());
    MOCK_METHOD(STATUS, APPMGREnableTransitionLogging, (BOOLEAN enabled), ());
    MOCK_METHOD(STATUS, APPMGRRegisterEventBookingCallback, (APPMGR_EVENT_BOOKING_CALLBACK epgEventBooking), ());
    MOCK_METHOD(STATUS, APPMGRRegisterAudioCallbacks, (APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK get_num_audio_langs, APPMGR_GET_AUDIO_LANG_CALLBACK get_audio_lang), ());
    MOCK_METHOD(STATUS, APPAMSRegisterCallback, (APPMGR_CALLBACK_FN callback), ());
    
    // APPMGRRegisterServiceCallbacks - manual mock due to macro issues with parameter types.
    // Provides a default no-op body (returns OK) so that concrete MultiMock subclasses that
    // inherit AppManagerCommonMock do not need to implement this method unless the test
    // scenario explicitly requires it.
    virtual STATUS APPMGRRegisterServiceCallbacks(
        APPMGR_SELECT_SERVICE_CALLBACK selectService,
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
        APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection) { return OK; }
    
    // Operation Invocation
    MOCK_METHOD(STATUS, APPMGRHandleDVBURL, (UBYTE *url), ());
    MOCK_METHOD(STATUS, APPMGRInvokeOperation, (ULONG opId, void *data), ());
    
    // Engine Initialization
    MOCK_METHOD(STATUS, AppMgr_Engine_Init, (), ());
    MOCK_METHOD(STATUS, APPMGRRegisterParentalLockPinRequiredCallback, (APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK isParentalLockPinRequired), ());
};

#endif /* APPMANAGER_COMMON_MOCK_H */
