/*
 * Copyright (c) Synamedia Limited 2026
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
 * AppEngineCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 30-06-2026
 *
 * @brief This file contains the Mock Class declaration for GTest L2 Test cases
   for AppEngine module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef APPENGINE_COMMON_MOCK_H
#define APPENGINE_COMMON_MOCK_H

#include <gmock/gmock.h>
#include "../EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "locator.h"
#include "apicontext.h"
#include "streamstate.h"
#include "appbase.h"
#include "appdebug.h"
#include "apicagen.h"

#ifdef __cplusplus
}
#endif

class AppEngineCommonMock : public EvoModuleMock
{
public:
    AppEngineCommonMock() {}
    ~AppEngineCommonMock() override {}

    /* Mock Method Declarations */
    MOCK_METHOD(void, EngineDebug, (const char *msg), ());
    MOCK_METHOD(STATUS, ENGAPIContextGetPrimaryContextID, (CONTEXT_ID *context_id), ());
    MOCK_METHOD(BOOLEAN, ENGAPIClientIsStoreFailedAppInfoEnabled, (), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateLiveTune, (LOCATOR *locator, XULONG *conflict_handle, BOOLEAN force_tune, TUNE_STATE *tune_state, BOOLEAN is_conversion_required, CONTEXT_ID context_id), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetClientValidURI, (UBYTE **uri), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseConvertAnsiTimeToAnsiTM, (ULONG ansi_time, ANSI_TIME *ansi_tm), ());
    MOCK_METHOD(void, EngineDebugHeader, (ULONG severity_flags, const UBYTE comp_id, const char *file_name, const char *func_name, ULONG line_no), ());

    /* Mock Method Declarations - HDMI CEC APIs (used by epgengine nathdmicec.c) */
    MOCK_METHOD(STATUS, ENGAPIHdmiCecIsEnabled, (BOOLEAN *cec_enable), ());
    MOCK_METHOD(STATUS, ENGAPIHdmiCecEnable, (BOOLEAN cec_enable), ());
    MOCK_METHOD(STATUS, ENGAPIHdmiCecIsOneTouchPlayEnabled, (BOOLEAN *one_touch_play_enable), ());
    MOCK_METHOD(STATUS, ENGAPIHdmiCecOneTouchPlayEnable, (BOOLEAN one_touch_play_enable), ());

    /* Mock Method Declarations - VideoGuard APIs (used by epgengine natvideoguard.c) */
    MOCK_METHOD(BOOLEAN, ENGAPIVideoguardIsCardActivated, (), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCardStatus, (UBYTE *card_status), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetBouquetID, (USHORT *BouquetID), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardSetBouquetID, (USHORT BouquetID), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCurrencyID, (USHORT *CurrencyID), ());
    MOCK_METHOD(BOOLEAN, ENGAPIVideoguardIsXtvSupported, (), ());
    MOCK_METHOD(BOOLEAN, ENGAPIVideoguardGetTPFTASubscriptionStatus, (), ());

    /*
     * Mock Method Declarations - Extended VideoGuard APIs.
     *
     * The complex types from videoguard.h and blocked.h that are used only as
     * pointers (struct types) or function arguments (handler typedefs, enum)
     * are represented with ABI-compatible simplified types:
     *   - Handler function pointer typedefs  → void*  (same pointer size)
     *   - Struct pointer arguments           → void*  (same pointer size)
     *   - BLOCKED_EVENT enum                 → int    (same integral size)
     *
     * This avoids pulling in the full videoguard.h / blocked.h dependency
     * chain which requires platform-specific headers not present in the L2
     * build environment.  The bridge functions in AppEngineCommonMock.cpp
     * use the same simplified types; the ABI is identical to the real API.
     */
    MOCK_METHOD(STATUS,  ENGAPIBlockedOverrideBlocking, (int event), ());
    MOCK_METHOD(STATUS,  ENGAPIGetExpirationDateFromCAServiceId, (uint32_t *ca_service_id, ULONG size, ULONG *exp_date), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoGuardGetFutureEventLocator, (LOCATOR *locator), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardCancelFutureEventEnquiryFECM, (LOCATOR *locator), ());
    MOCK_METHOD(void,    ENGAPIVideoguardFinishCaCardChain, (), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardFutureEventEnquiry, (LOCATOR *locator), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardFutureEventEnquiryFECM, (LOCATOR *locator, UBYTE *FECM), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCAMessageNumberFromProblem, (ULONG *problem, ULONG *message_number, ULONG problem_type), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber, (ULONG message_number, UBYTE *message), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCAMsgNumber, (USHORT caMessageType, CONTEXT_ID context_id, ULONG *ca_message, ULONG problem_type, USHORT *encryption_type), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCARegionBlockProperty, (UBYTE *region_block_count, UBYTE *region_block_size), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCAStatus, (CONTEXT_ID context_id, void *ca_status), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCASubscriptionMonitoringStatus, (SUBSCRIPTION_STATUS *subscription_status), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCASubscriptionStatus, (USHORT ca_service_id, SUBSCRIPTION_STATUS *subscription_status), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetComponentViewingProblem, (CONTEXT_ID context_id, ULONG stream_types, ULONG *viewing_problem), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCountryAndRegion, (COUNTRY_CODE *country_code, UBYTE *regionID), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetImageVersionInSmartCard, (UBYTE *image_version), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetLowBalanceBmailReadStatus, (BOOLEAN *bmail_status), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetOPPVEventIdentifier, (LOCATOR *locator, UBYTE *oppv_id), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetOPPVEventPriceInfo, (LOCATOR *locator, void *price_info), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetOPPVTable, (USHORT slot, UBYTE *output_data, ULONG *output_data_size), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetPPVSeries, (USHORT slot, UBYTE *output_data, ULONG *output_data_size), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetPriceStringFromToken, (CA_DATA *Price_string, int Token_price), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetServiceBitmapBlock, (USHORT slot, UBYTE *output_data, ULONG *output_data_size), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetSmartCardPairedStatus, (BOOLEAN *is_paired), ());
    MOCK_METHOD(ULONG,   ENGAPIVideoguardGetSubscriptionEndDate, (), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetSubscriptionExpirationParams, (void *expiry_info), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetSubscriptionExpiryInfo, (void *expiry_info), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber, (ULONG message_number, UBYTE *character_set), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetZipCode, (UBYTE *zipcode_string), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardInitiateCACallback, (ULONG report_type, void *call_back, USHORT *casm_status), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardIsCurrentServiceComponentScrambled, (USHORT componenttype, BOOLEAN *is_scrambled), ());
    MOCK_METHOD(BOOLEAN, ENGAPIVideoguardOverrideParentalRating, (), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardReadCARegionBlock, (UBYTE region_block_index, UBYTE *region_data_block), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardReadExtDiagData, (USHORT parameter_type, UBYTE *output_data, ULONG *output_data_size), ());
    MOCK_METHOD(void,    ENGAPIVideoguardRegisterCAStatusHandler, (void *handler), ());
    MOCK_METHOD(void,    ENGAPIVideoguardRegisterCASystemHandler, (void *handler), ());
    MOCK_METHOD(void,    ENGAPIVideoguardRegisterSEHandler, (void *handler), ());
    MOCK_METHOD(void,    ENGAPIVideoguardRegisterVGStatusHandler, (void *handler), ());
    MOCK_METHOD(void,    ENGAPIVideoguardRegisterWatermarkEvent, (void *handler), ());
    MOCK_METHOD(void,    ENGAPIVideoguardRegistertProximityEnforcementHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardSetCountryAndRegion, (COUNTRY_CODE country, UBYTE region), ());
    MOCK_METHOD(void,    ENGAPIVideoguardSetExpirationDetailsViewed, (), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardSetLowBalanceBmailAsRead, (), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardSetWhitelistedFTAServices, (DVB_EVENT_REF *event_ref, UBYTE no_of_services), ());
    MOCK_METHOD(void,    ENGAPIVideoguardStartCaCardChain, (), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardVerifyPassword, (UBYTE user_id, UBYTE *password_data, UBYTE password_length), ());
    MOCK_METHOD(XSTATUS, ENGAPIXTVEIMSetExPurchaseData, (USHORT slot_number, USHORT ex_ppv_data_len, UBYTE *ex_ppv_data), ());

    /* --- AppBase time / utility APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong, (ULONG local_ansi_time, ULONG *utc_ansi_time), ());
    MOCK_METHOD(STATUS,  ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong, (ULONG utc_ansi_time, ULONG *local_ansi_time), ());
    MOCK_METHOD(ULONG,   ENGAPIAppBaseConvertMJDToUTC, (USHORT mjd), ());
    MOCK_METHOD(STATUS,  ENGAPIAppBaseGetCurrentUTCTimeAsLong, (ULONG *ansi_time), ());
    MOCK_METHOD(STATUS,  ENGAPIAppBaseGetCurrentLocalTimeAsLong, (ULONG *ansi_time), ());
    MOCK_METHOD(BOOLEAN, ENGAPIAppBaseIsLocalTimeValid, (ULONG local_ansi_time), ());
    MOCK_METHOD(STATUS,  ENGAPIAppbaseGetShuffleIds, (ULONG shuffle_id, ULONG string_len, ULONG *string_index_array), ());

    /* --- AZ Listing APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIAZListingStartSearch, (), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingStopSearch, (), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingGetNumNormalEvents, (void *number_of_events), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingGetNumCollapsedEvents, (void *number_of_events), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingGetEventInfo, (void *event_info), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingGetEventInfoAtIndex, (USHORT index, void *event_info), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingGetEventIndexFromList, (ULONG event_id, USHORT *index), ());
    MOCK_METHOD(STATUS,  ENGAPIAZListingRegisterHandler, (void *handler), ());

    /* --- Advance Search APIs --- */
    MOCK_METHOD(void,    ENGAPIAdvanceSearchRegisterListenerHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIAdvanceSearchStartSearch, (void *search_param), ());
    MOCK_METHOD(STATUS,  ENGAPIAdvanceSearchStopSearch, (), ());
    MOCK_METHOD(STATUS,  ENGAPIAdvanceSearchGetResultList, (USHORT offset, USHORT *number_of_items, USHORT search_direction, void *adv_search_result), ());
    MOCK_METHOD(USHORT,  ENGAPIAdvanceSearchGetNumOfResults, (), ());

    /* --- Extended Event Search APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIExtEvtSearchStartSearch, (void *search_param), ());
    MOCK_METHOD(STATUS,  ENGAPIExtEvtSearchStopSearch, (), ());
    MOCK_METHOD(STATUS,  ENGAPIExtEvtSearchRegisterEventSearchHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIExtEvtSearchGetExtEvent, (USHORT index, void *event), ());
    MOCK_METHOD(STATUS,  ENGAPIExtEvtSearchGetExtEventListCacheSize, (USHORT *size), ());
    MOCK_METHOD(BOOLEAN, ENGAPIExtEvtSearchHasMoreEventInQueue, (), ());

    /* --- Blocked list APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIBlockedGetBlockedListSize, (USHORT user_id, USHORT *blocked_list_size), ());
    MOCK_METHOD(STATUS,  ENGAPIBlockedGetMaxBlockedListSize, (USHORT *max_blocked_list_size), ());
    MOCK_METHOD(STATUS,  ENGAPIBlockedGetBlockedServiceCategoryListSize, (USHORT user_id, USHORT *blocked_list_size), ());
    MOCK_METHOD(STATUS,  ENGAPIBlockedGetMaxServiceCategoryListSize, (USHORT *max_blocked_list_size), ());
    MOCK_METHOD(BOOLEAN, ENGAPIBlockedIsBlocked, (LOCATOR *locator, USHORT user_id), ());

    /* --- Favourites APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIFavouritesGetListSize, (USHORT user_id, USHORT *fav_list_size), ());
    MOCK_METHOD(BOOLEAN, ENGAPIFavouritesIsFavourite, (LOCATOR *locator, USHORT user_id), ());
    MOCK_METHOD(STATUS,  ENGAPIFavouritesGetUserIdOfFavCh, (LOCATOR *locator, USHORT *user_id), ());
    MOCK_METHOD(STATUS,  ENGAPIFavouritesMaxNumOfFavServices, (USHORT *max_fav), ());
    MOCK_METHOD(STATUS,  ENGAPIFavouritesMaxNumOfUsers, (USHORT *max_users), ());
    MOCK_METHOD(STATUS,  ENGAPIFavouritesUserMaxNumOfFavServices, (USHORT user_id, USHORT *max_fav), ());

    /* --- Other Network Service (ONSim) APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIOnSimGetServiceAtIndex, (USHORT index, void *serv_info), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimCreateServiceListCache, (USHORT list_type, void *params), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimSetOtherNetworkServiceAtIndex, (LOCATOR *loc, USHORT svc_index, USHORT list_type), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimRemoveServiceAtIndex, (USHORT svc_index, USHORT list_type), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimRemoveAllServices, (USHORT list_type), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimMoveServiceAtIndex, (USHORT svc_index, USHORT to_index, USHORT list_type), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimSwapServicesAt, (USHORT index1, USHORT index2, USHORT list_type), ());
    MOCK_METHOD(BOOLEAN, ENGAPIOnSimIsOtherNetworkServiceStored, (LOCATOR *locator, USHORT list_type), ());
    MOCK_METHOD(BOOLEAN, ENGAPIOnSimFindServiceInList, (LOCATOR *locator, USHORT list_type), ());

    /* --- Context APIs (extended) --- */
    MOCK_METHOD(STATUS,  ENGAPIContextGetNumberOfContexts, (USHORT *number_of_contexts), ());
    MOCK_METHOD(STATUS,  ENGAPIContextIsPrimaryContext, (CONTEXT_ID context_id, BOOLEAN *is_primary), ());
    MOCK_METHOD(STATUS,  ENGAPIContextIsValid, (CONTEXT_ID context_id, BOOLEAN *is_valid), ());
    MOCK_METHOD(STATUS,  ENGAPIContextIsVideoPlaneEnabled, (CONTEXT_ID context_id, BOOLEAN *enabled), ());
    MOCK_METHOD(STATUS,  ENGAPIContextEnableVideoPlane, (CONTEXT_ID context_id, BOOLEAN enable), ());
    MOCK_METHOD(STATUS,  ENGAPIContextPrioritisePipVideoPlane, (CONTEXT_ID context_id, BOOLEAN enable), ());
    MOCK_METHOD(STATUS,  ENGAPIContextSetVideoOutputWindow, (CONTEXT_ID context_id, void *window), ());
    MOCK_METHOD(STATUS,  ENGAPIContextOverrideViewingRestrictions, (CONTEXT_ID context_id, BOOLEAN override), ());
    MOCK_METHOD(STATUS,  ENGAPIContextRegisterPlayerContextHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIContextRegisterPlayerContextSwapHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIContextSwapContext, (CONTEXT_ID context_id1, CONTEXT_ID context_id2), ());

    /* --- DVB SI Manager (DvbSim / DvbEim) APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIDvbSimGetServiceType, (LOCATOR *serv_locator, void *service_type), ());
    MOCK_METHOD(STATUS,  ENGAPIDvbEimGetCurrentEventInfo, (CONTEXT_ID context_id, void *event_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDvbEimGetEventContent, (LOCATOR *locator, void *content), ());
    MOCK_METHOD(STATUS,  ENGAPIDvbEimGetEventSIFlags, (LOCATOR *locator, ULONG *si_flags), ());
    MOCK_METHOD(BOOLEAN, ENGAPIDvbEimIsSeriesEvent, (LOCATOR *locator), ());

    /* --- Stream state APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIStreamGetCurrentComponentStatus, (CONTEXT_ID context_id, void *component_status), ());
    MOCK_METHOD(STATUS,  ENGAPIStreamStateGetTuneStatus, (CONTEXT_ID context_id, TUNE_STATE *tune_state), ());
    MOCK_METHOD(STATUS,  ENGAPIStreamStateGetLastStreamStateStatus, (CONTEXT_ID context_id, STREAM_EVENT *stream_event), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateGetCurrentDecoderInfoEx, (CONTEXT_ID context_id, XCONNECTION *xconnection, STREAM_TYPE *stream_type), ());
    MOCK_METHOD(STATUS,  ENGAPIStreamStateGetCurrentDecoderLocatorEx, (CONTEXT_ID context_id, LOCATOR *locator), ());
    MOCK_METHOD(STATUS,  ENGAPIStreamStateGetAppContextsList, (CONTEXT_ID *context_id_list, USHORT *num_contexts), ());
    MOCK_METHOD(STATUS,  ENGAPIStreamStateStopDecoderEx, (CONTEXT_ID context_id), ());

    /* --- Transport stream APIs --- */
    MOCK_METHOD(STATUS,  ENGAPITransportStreamGetContextTuningStatus, (CONTEXT_ID context_id, void *status), ());

    /* --- XTV Control APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIXtvControlGetDiskSize, (ULONG *disk_size), ());
    MOCK_METHOD(STATUS,  ENGAPIXtvControlGetActualFreeDiskSize, (ULONG *free_size), ());
    MOCK_METHOD(STATUS,  ENGAPIXtvControlGetDownloadedDiskSize, (ULONG *downloaded_size), ());
    MOCK_METHOD(STATUS,  ENGAPIXtvControlGetDiskDurationTime, (ULONG *duration), ());
    MOCK_METHOD(STATUS,  ENGAPIXtvControlGetDiskSpaceInfo, (void *disk_info), ());
    MOCK_METHOD(STATUS,  ENGAPIXtvControlFormatDisk, (), ());
    MOCK_METHOD(STATUS,  ENGAPIXTVReviewBufferSetRBUpdateMode, (BOOLEAN rbUpdate), ());

    /* --- VideoGuard QR Code APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIVideoguardRequestQRCode, (void *qr_data), ());
    MOCK_METHOD(void,    ENGAPIVideoGuardRegisterQRCodeResponseHandler, (void *handler), ());

    /* --- BISS APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIBISSGetList, (void *biss_list, USHORT *size), ());
    MOCK_METHOD(STATUS,  ENGAPIBISSGetListSize, (USHORT *size), ());
    MOCK_METHOD(void,    ENGAPIBISSRegisterBISSStatusHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIGetBISSServiceInfo, (LOCATOR *locator, void *biss_info), ());

    /* --- PIN Manager APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIPinManRegisterCallback, (void *callback), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManVerify, (UBYTE user_id, UBYTE *pin_data, UBYTE pin_length), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManChangePin, (UBYTE user_id, UBYTE *old_pin, UBYTE *new_pin, UBYTE pin_length), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManIsLocked, (UBYTE user_id, BOOLEAN *is_locked), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManGetTriesLeft, (UBYTE user_id, UBYTE *tries_left), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManGetTimeLeft, (UBYTE user_id, ULONG *time_left), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManIsPinEnabled, (UBYTE user_id, BOOLEAN *is_enabled), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManSetPinEnable, (UBYTE user_id, BOOLEAN enable), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManIsPinPoupEnabled, (UBYTE user_id, BOOLEAN *is_enabled), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManSetPinState, (UBYTE user_id, UBYTE pin_state), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManIsDefaultPasswordChanged, (UBYTE user_id, BOOLEAN *is_changed), ());
    MOCK_METHOD(STATUS,  ENGAPIPinManSetPinUseCaseTypeConfig, (UBYTE user_id, ULONG config), ());

    /* --- Remote Action APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIRemoteActionRegisterRemoteActionHandler, (void *handler), ());
    MOCK_METHOD(STATUS,  ENGAPIREMOTEACTIONGetRemoteActionData, (void *data), ());
    MOCK_METHOD(STATUS,  ENGAPIREMOTEACTIONSetRemoteActionStatus, (ULONG status, ULONG reason), ());
    MOCK_METHOD(STATUS,  ENGAPIREMOTEACTIONSetApplicationStatus, (ULONG reason), ());

    /* --- Girgit APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIGirgitGetDuControl, (void *nv_du_cfg), ());
    MOCK_METHOD(void,    ENGAPIGirgitSetGID, (ULONG girgit_proj_id, ULONG girgit_proj_ver), ());
    MOCK_METHOD(STATUS,  ENGAPIGirgitSetDuStatus, (int du_status), ());
    MOCK_METHOD(STATUS,  ENGAPIGirgitUpdateCurrCfgVer, (), ());
    MOCK_METHOD(STATUS,  ENGAPIGirgitResetCurrCfgVer, (), ());
    MOCK_METHOD(STATUS,  ENGAPIGirgitIsTunerAvailable, (LONG seconds, void *tuner_slot), ());
    MOCK_METHOD(STATUS,  ENGAPIGirgitGetNextAvailableTunerSlot, (LONG seconds, void *tuner_slot), ());
    MOCK_METHOD(STATUS,  ENGAPIGirgitGetDUServiceLocator, (ULONG tuning_mode, ULONG linkage_id, LOCATOR *serv_loc), ());

    /* --- Diagnostics APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetCADiagnostics, (void *ca_diagnostics), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetDriverDiagnostics, (void *driver_diagnostics), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetHardwareDiagnostics, (void *hardware_diagnostics), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetSoftwareDiagnostics, (void *software_diagnostics, int component_id), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics, (void *download_diagnostics, UBYTE downloadSoftwareID), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetTuningStatus, (int front_end_type, int tuner_id, void *tuning_status), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetTunerSignalStrengthCapability, (int front_end_type, int tuner_id, void *rf_strength_capability), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetOriginalReleaseNumber, (ULONG *releaseNum), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetAMSVersion, (UBYTE *amsVersion), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetNumCriticalErrors, (USHORT *num), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetCriticalError, (UBYTE ***critical_error, USHORT *count), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetAMSInfo, (void *ams_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetNwDevInfo, (void *nw_dev_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetLoaderDeliveryDescriptor, (int src_type, void *fdca_info), ());
    MOCK_METHOD(BOOLEAN, ENGAPIVideoguardIsHDMIServiceAuthorized, (), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetBouquetName, (USHORT bouquet_id, UBYTE *name, UBYTE max_size), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetCallbackInfo, (int callback_info_type, ULONG *callback_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetCaStbId, (UBYTE *caStbId, ULONG *num_valid_bytes), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetProximityData, (void *proximity_data), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetCaChipId, (UBYTE *caChipID, ULONG *number_of_valid_bytes), ());
    MOCK_METHOD(STATUS,  ENGAPIVideoguardGetCASystemId, (USHORT *ca_system_id), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetNumberOfTSinTable, (int table_type, USHORT *number_of_ts), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetTableVersion, (int table_type, LOCATOR *evt_loc, UBYTE *version_number), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetModemDiagnosticsInfo, (USHORT diag_info_type, void *diag_info), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageGetDisasterRecoveryItemList, (LONG *recovery_item, USHORT length), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetSTBProperty, (int stb_property, UBYTE *data, ULONG *length), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetDUDiagnostics, (void *nvram_du_diag), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetEDIDDiagnostics, (void *diagnostic_parameter), ());
    MOCK_METHOD(STATUS,  ENGAPIGetHDMICECDiagInfo, (void *p_diag_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetFPMonitorDiagInfo, (void *p_diag_info), ());
    MOCK_METHOD(STATUS,  ENGAPIOnSimGetLastServiceScanTime, (ULONG *scan_time), ());
    MOCK_METHOD(STATUS,  ENGAPIEITSchScanStoreGetLastStorageTime, (ULONG *scan_time), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetABRStreamingDiagnostics, (void *abr_diagnostics), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetDRMDiagnostics, (void *diagnostic), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetDRMDeviceID, (UBYTE *device_id), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageGetNvramCorruptionInfo, (void *corruption_info), ());
    MOCK_METHOD(STATUS,  ENGAPIStreamGetStreamingClientList, (void *client_ip_list, ULONG *sessions_count), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetMediaGatewayDiagnostics, (void *mgw_diag_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetNumConnectedClient, (USHORT type, USHORT *number_connected_client), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetConnectedClientList, (USHORT type, USHORT *number_connected_client, void *gw_remote_client_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetMGWClientLocator, (UBYTE *dev_name, LOCATOR *locat), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetFeatureDiagnosticInfo, (ULONG feature_id, UBYTE *diaginfo_buffer, USHORT buffer_size), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetSwmDiagnostics, (void *swm_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetSWMTunerInfo, (int tuner_id, void *tuner_state_info), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetFrontEndSourceType, (int source_connection_type, ULONG *front_end_source), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsRequestCMDCServerStatus, (void *handler, ULONG *req_handle), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsCancelCMDCServerStatusRequest, (ULONG req_handle), ());
    MOCK_METHOD(STATUS,  ENGAPIDiagnosticsGetNetflixDiagnostics, (void *netflix_info), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageGetODUReprogramInfo, (void *odu_reprogram_info), ());
    MOCK_METHOD(STATUS,  ENGAPICSGetDiagnosticsInfo, (void *diagnostics), ());
    MOCK_METHOD(STATUS,  ENGAPIAppBaseStrLen, (const UBYTE *string, USHORT *length), ());

    /* --- Data2IRD APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIData2IrdGetEpgDataListSize, (ULONG *size), ());
    MOCK_METHOD(STATUS,  ENGAPIData2IrdGetEpgDataPayload, (ULONG index, void *payload), ());
    MOCK_METHOD(STATUS,  ENGAPI_Data2IrdGetEpgDataPayload, (ULONG index, void *payload), ());
    MOCK_METHOD(STATUS,  ENGAPIData2IrdFreeEpgDataPayload, (void *payload), ());
    MOCK_METHOD(BOOLEAN, ENGAPIData2IRDIsDisplayLanguageChanged, (), ());
    MOCK_METHOD(STATUS,  ENGAPISystemRegisterData2IRDHandler, (void *handler), ());

    /* --- System / NVRAM APIs --- */
    MOCK_METHOD(void,    ENGAPISystemSecureNvramClear, (), ());

    /* --- Storage (file-system) APIs --- */
    MOCK_METHOD(STATUS,  ENGAPIStorageGetNumOfFiles, (void *folder, USHORT *num_files), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageGetFileNames, (void *folder, void *file_names, USHORT num_files), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageGetFileSize, (void *folder, void *file_name, ULONG *file_size), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageGetFile, (void *folder, void *file_name, void *file_data, ULONG *file_size), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageReadFile, (void *file_handle, void *buffer, ULONG *length), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageWriteFile, (void *folder, void *file_name, void *data, ULONG data_size), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageCloseFile, (void *file_handle), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageDeleteFile, (void *folder, void *file_name), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageCreateDirectory, (void *folder), ());
    MOCK_METHOD(STATUS,  ENGAPIStorageDeleteDirectory, (void *folder), ());

    /* --- SwitchBack APIs --- */
    MOCK_METHOD(STATUS,  ENGAPISwitchBackSetParams, (CONTEXT_ID context_id, LOCATOR *so_loc, void *switch_back_attr), ());
    MOCK_METHOD(STATUS,  ENGAPISwitchBackGetService, (CONTEXT_ID context_id, LOCATOR *so_loc), ());

    /*
     * Mock Method Declarations - Statistics Engine & Storage APIs for
     * mostvieweduserdata.c (natGetChannelList / natGetMostViewedInfo).
     *
     * NOTE: JavaIntArrayFromCShortArray and JavaByteArrayFromCDataArray
     * are NOT declared here -- they already exist in epgengineCommonMock.
     * APIMalloc/APIFree are also NOT declared here -- they already exist
     * in core_4_0CommonMock (linked by other test targets) and in
     * epgengineCommonMock for the epgengine test target specifically.
     * Declaring them here would cause multiple-definition linker errors
     * in test targets that link both AppEngineCommonMock.cpp and
     * core_4_0CommonMock.cpp.
     */
    MOCK_METHOD(STATUS,    ENGAPIStatisticsEngineGetChannelLcnList, (int type, USHORT *count, USHORT *channelList), ());
    MOCK_METHOD(STATUS,    CLIENT_GetEPGNvramBufferGenreIndexInfo, (void *info), ());
    MOCK_METHOD(STATUS,    ENGAPIStorageGetEpgBuffer, (UBYTE *buffer, USHORT offset, USHORT length), ());
};

#endif // APPENGINE_COMMON_MOCK_H
