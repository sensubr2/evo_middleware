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
 * AppEngineCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 30-06-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
   for AppEngine module. It uses Unique class object to handle C to CPP call transition.
 */

#include "AppEngineCommonMock.h"

extern "C" {

/* Mock Function Implementation - EngineDebug
 * Note: EngineDebug is a variadic function. GMock does not support mocking
 * variadic arguments directly, so only the format string (msg) is forwarded
 * to the mock method. This is sufficient for verifying call behaviour in L2
 * tests where the formatted output content is not under test. */
void EngineDebug(const char *msg, ...)
{
    GetInstance<AppEngineCommonMock>().EngineDebug(msg);
}

/* Mock Function Implementation - ENGAPIContextGetPrimaryContextID */
STATUS ENGAPIContextGetPrimaryContextID(CONTEXT_ID *context_id)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIContextGetPrimaryContextID(context_id));
}

/* Mock Function Implementation - ENGAPIClientIsStoreFailedAppInfoEnabled */
BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIClientIsStoreFailedAppInfoEnabled());
}

/* Mock Function Implementation - ENGAPIStreamStateLiveTune */
XSTATUS ENGAPIStreamStateLiveTune(LOCATOR *locator, XULONG *conflict_handle, BOOLEAN force_tune,
                                  TUNE_STATE *tune_state, BOOLEAN is_conversion_required, CONTEXT_ID context_id)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIStreamStateLiveTune(locator, conflict_handle, force_tune, tune_state, is_conversion_required, context_id));
}

/* Mock Function Implementation - ENGAPISystemGetClientValidURI */
STATUS ENGAPISystemGetClientValidURI(UBYTE **uri)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPISystemGetClientValidURI(uri));
}

/* Mock Function Implementation - ENGAPIAppBaseConvertAnsiTimeToAnsiTM */
STATUS ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ULONG ansi_time, ANSI_TIME *ansi_tm)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time, ansi_tm));
}

/* Mock Function Implementation - EngineDebugHeader */
void EngineDebugHeader(ULONG severity_flags, const UBYTE comp_id,
                       const char *file_name, const char *func_name,
                       ULONG line_no)
{
    GetInstance<AppEngineCommonMock>().EngineDebugHeader(severity_flags, comp_id, file_name, func_name, line_no);
}

/* Mock Function Implementations - HDMI CEC APIs */
STATUS ENGAPIHdmiCecIsEnabled(BOOLEAN *cec_enable)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIHdmiCecIsEnabled(cec_enable));
}

STATUS ENGAPIHdmiCecEnable(BOOLEAN cec_enable)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIHdmiCecEnable(cec_enable));
}

STATUS ENGAPIHdmiCecIsOneTouchPlayEnabled(BOOLEAN *one_touch_play_enable)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIHdmiCecIsOneTouchPlayEnabled(one_touch_play_enable));
}

STATUS ENGAPIHdmiCecOneTouchPlayEnable(BOOLEAN one_touch_play_enable)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIHdmiCecOneTouchPlayEnable(one_touch_play_enable));
}

/* Mock Function Implementations - VideoGuard APIs */

BOOLEAN ENGAPIVideoguardIsCardActivated(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardIsCardActivated();
}

STATUS ENGAPIVideoguardGetCardStatus(UBYTE *card_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCardStatus(card_status);
}

STATUS ENGAPIVideoguardGetBouquetID(USHORT *BouquetID)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetBouquetID(BouquetID);
}

STATUS ENGAPIVideoguardSetBouquetID(USHORT BouquetID)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardSetBouquetID(BouquetID);
}

STATUS ENGAPIVideoguardGetCurrencyID(USHORT *CurrencyID)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCurrencyID(CurrencyID);
}

BOOLEAN ENGAPIVideoguardIsXtvSupported(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardIsXtvSupported();
}

BOOLEAN ENGAPIVideoguardGetTPFTASubscriptionStatus(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetTPFTASubscriptionStatus();
}

/* Mock Function Implementations - Extended VideoGuard APIs */

STATUS ENGAPIBlockedOverrideBlocking(int event)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBlockedOverrideBlocking(event);
}

STATUS ENGAPIGetExpirationDateFromCAServiceId(uint32_t *ca_service_id, ULONG size, ULONG *exp_date)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGetExpirationDateFromCAServiceId(ca_service_id, size, exp_date);
}

STATUS ENGAPIVideoGuardGetFutureEventLocator(LOCATOR *locator)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoGuardGetFutureEventLocator(locator);
}

STATUS ENGAPIVideoguardCancelFutureEventEnquiryFECM(LOCATOR *locator)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardCancelFutureEventEnquiryFECM(locator);
}

void ENGAPIVideoguardFinishCaCardChain(void)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardFinishCaCardChain();
}

STATUS ENGAPIVideoguardFutureEventEnquiry(LOCATOR *locator)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardFutureEventEnquiry(locator);
}

STATUS ENGAPIVideoguardFutureEventEnquiryFECM(LOCATOR *locator, UBYTE *FECM)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardFutureEventEnquiryFECM(locator, FECM);
}

STATUS ENGAPIVideoguardGetCAMessageNumberFromProblem(ULONG *problem, ULONG *message_number, ULONG problem_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCAMessageNumberFromProblem(problem, message_number, problem_type);
}

STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(ULONG message_number, UBYTE *message)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(message_number, message);
}

STATUS ENGAPIVideoguardGetCAMsgNumber(USHORT caMessageType, CONTEXT_ID context_id, ULONG *ca_message, ULONG problem_type, USHORT *encryption_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCAMsgNumber(caMessageType, context_id, ca_message, problem_type, encryption_type);
}

STATUS ENGAPIVideoguardGetCARegionBlockProperty(UBYTE *region_block_count, UBYTE *region_block_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCARegionBlockProperty(region_block_count, region_block_size);
}

STATUS ENGAPIVideoguardGetCAStatus(CONTEXT_ID context_id, void *ca_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCAStatus(context_id, ca_status);
}

STATUS ENGAPIVideoguardGetCASubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subscription_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCASubscriptionMonitoringStatus(subscription_status);
}

STATUS ENGAPIVideoguardGetCASubscriptionStatus(USHORT ca_service_id, SUBSCRIPTION_STATUS *subscription_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCASubscriptionStatus(ca_service_id, subscription_status);
}

STATUS ENGAPIVideoguardGetComponentViewingProblem(CONTEXT_ID context_id, ULONG stream_types, ULONG *viewing_problem)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetComponentViewingProblem(context_id, stream_types, viewing_problem);
}

STATUS ENGAPIVideoguardGetCountryAndRegion(COUNTRY_CODE *country_code, UBYTE *regionID)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCountryAndRegion(country_code, regionID);
}

STATUS ENGAPIVideoguardGetImageVersionInSmartCard(UBYTE *image_version)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetImageVersionInSmartCard(image_version);
}

STATUS ENGAPIVideoguardGetLowBalanceBmailReadStatus(BOOLEAN *bmail_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetLowBalanceBmailReadStatus(bmail_status);
}

STATUS ENGAPIVideoguardGetOPPVEventIdentifier(LOCATOR *locator, UBYTE *oppv_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetOPPVEventIdentifier(locator, oppv_id);
}

STATUS ENGAPIVideoguardGetOPPVEventPriceInfo(LOCATOR *locator, void *price_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetOPPVEventPriceInfo(locator, price_info);
}

STATUS ENGAPIVideoguardGetOPPVTable(USHORT slot, UBYTE *output_data, ULONG *output_data_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetOPPVTable(slot, output_data, output_data_size);
}

STATUS ENGAPIVideoguardGetPPVSeries(USHORT slot, UBYTE *output_data, ULONG *output_data_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetPPVSeries(slot, output_data, output_data_size);
}

STATUS ENGAPIVideoguardGetPriceStringFromToken(CA_DATA *Price_string, int Token_price)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetPriceStringFromToken(Price_string, Token_price);
}

STATUS ENGAPIVideoguardGetServiceBitmapBlock(USHORT slot, UBYTE *output_data, ULONG *output_data_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetServiceBitmapBlock(slot, output_data, output_data_size);
}

STATUS ENGAPIVideoguardGetSmartCardPairedStatus(BOOLEAN *is_paired)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetSmartCardPairedStatus(is_paired);
}

ULONG ENGAPIVideoguardGetSubscriptionEndDate(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetSubscriptionEndDate();
}

STATUS ENGAPIVideoguardGetSubscriptionExpirationParams(void *expiry_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetSubscriptionExpirationParams(expiry_info);
}

STATUS ENGAPIVideoguardGetSubscriptionExpiryInfo(void *expiry_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetSubscriptionExpiryInfo(expiry_info);
}

STATUS ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber(ULONG message_number, UBYTE *character_set)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber(message_number, character_set);
}

STATUS ENGAPIVideoguardGetZipCode(UBYTE *zipcode_string)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetZipCode(zipcode_string);
}

STATUS ENGAPIVideoguardInitiateCACallback(ULONG report_type, void *call_back, USHORT *casm_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardInitiateCACallback(report_type, call_back, casm_status);
}

STATUS ENGAPIVideoguardIsCurrentServiceComponentScrambled(USHORT componenttype, BOOLEAN *is_scrambled)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardIsCurrentServiceComponentScrambled(componenttype, is_scrambled);
}

BOOLEAN ENGAPIVideoguardOverrideParentalRating(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardOverrideParentalRating();
}

STATUS ENGAPIVideoguardReadCARegionBlock(UBYTE region_block_index, UBYTE *region_data_block)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardReadCARegionBlock(region_block_index, region_data_block);
}

STATUS ENGAPIVideoguardReadExtDiagData(USHORT parameter_type, UBYTE *output_data, ULONG *output_data_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardReadExtDiagData(parameter_type, output_data, output_data_size);
}

void ENGAPIVideoguardRegisterCAStatusHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRegisterCAStatusHandler(handler);
}

void ENGAPIVideoguardRegisterCASystemHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRegisterCASystemHandler(handler);
}

void ENGAPIVideoguardRegisterSEHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRegisterSEHandler(handler);
}

void ENGAPIVideoguardRegisterVGStatusHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRegisterVGStatusHandler(handler);
}

void ENGAPIVideoguardRegisterWatermarkEvent(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRegisterWatermarkEvent(handler);
}

void ENGAPIVideoguardRegistertProximityEnforcementHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRegistertProximityEnforcementHandler(handler);
}

STATUS ENGAPIVideoguardSetCountryAndRegion(COUNTRY_CODE country, UBYTE region)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardSetCountryAndRegion(country, region);
}

void ENGAPIVideoguardSetExpirationDetailsViewed(void)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardSetExpirationDetailsViewed();
}

STATUS ENGAPIVideoguardSetLowBalanceBmailAsRead(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardSetLowBalanceBmailAsRead();
}

STATUS ENGAPIVideoguardSetWhitelistedFTAServices(DVB_EVENT_REF *event_ref, UBYTE no_of_services)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardSetWhitelistedFTAServices(event_ref, no_of_services);
}

void ENGAPIVideoguardStartCaCardChain(void)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoguardStartCaCardChain();
}

STATUS ENGAPIVideoguardVerifyPassword(UBYTE user_id, UBYTE *password_data, UBYTE password_length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardVerifyPassword(user_id, password_data, password_length);
}

XSTATUS ENGAPIXTVEIMSetExPurchaseData(USHORT slot_number, USHORT ex_ppv_data_len, UBYTE *ex_ppv_data)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXTVEIMSetExPurchaseData(slot_number, ex_ppv_data_len, ex_ppv_data);
}

/* ============================================================ */
/* AppBase time / utility APIs                                   */
/* ============================================================ */

STATUS ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong(ULONG local_ansi_time, ULONG *utc_ansi_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong(local_ansi_time, utc_ansi_time);
}

STATUS ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong(ULONG utc_ansi_time, ULONG *local_ansi_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong(utc_ansi_time, local_ansi_time);
}

ULONG ENGAPIAppBaseConvertMJDToUTC(USHORT mjd)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseConvertMJDToUTC(mjd);
}

STATUS ENGAPIAppBaseGetCurrentUTCTimeAsLong(ULONG *ansi_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseGetCurrentUTCTimeAsLong(ansi_time);
}

STATUS ENGAPIAppBaseGetCurrentLocalTimeAsLong(ULONG *ansi_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseGetCurrentLocalTimeAsLong(ansi_time);
}

BOOLEAN ENGAPIAppBaseIsLocalTimeValid(ULONG local_ansi_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseIsLocalTimeValid(local_ansi_time);
}

STATUS ENGAPIAppbaseGetShuffleIds(ULONG shuffle_id, ULONG string_len, ULONG *string_index_array)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppbaseGetShuffleIds(shuffle_id, string_len, string_index_array);
}

/* ============================================================ */
/* AZ Listing APIs                                               */
/* ============================================================ */

STATUS ENGAPIAZListingStartSearch(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingStartSearch();
}

STATUS ENGAPIAZListingStopSearch(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingStopSearch();
}

STATUS ENGAPIAZListingGetNumNormalEvents(void *number_of_events)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingGetNumNormalEvents(number_of_events);
}

STATUS ENGAPIAZListingGetNumCollapsedEvents(void *number_of_events)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingGetNumCollapsedEvents(number_of_events);
}

STATUS ENGAPIAZListingGetEventInfo(void *event_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingGetEventInfo(event_info);
}

STATUS ENGAPIAZListingGetEventInfoAtIndex(USHORT index, void *event_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingGetEventInfoAtIndex(index, event_info);
}

STATUS ENGAPIAZListingGetEventIndexFromList(ULONG event_id, USHORT *index)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingGetEventIndexFromList(event_id, index);
}

STATUS ENGAPIAZListingRegisterHandler(void *handler)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAZListingRegisterHandler(handler);
}

/* ============================================================ */
/* Advance Search APIs                                           */
/* ============================================================ */

void ENGAPIAdvanceSearchRegisterListenerHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIAdvanceSearchRegisterListenerHandler(handler);
}

STATUS ENGAPIAdvanceSearchStartSearch(void *search_param)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAdvanceSearchStartSearch(search_param);
}

STATUS ENGAPIAdvanceSearchStopSearch(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAdvanceSearchStopSearch();
}

STATUS ENGAPIAdvanceSearchGetResultList(USHORT offset, USHORT *number_of_items, USHORT search_direction, void *adv_search_result)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAdvanceSearchGetResultList(offset, number_of_items, search_direction, adv_search_result);
}

USHORT ENGAPIAdvanceSearchGetNumOfResults(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAdvanceSearchGetNumOfResults();
}

/* ============================================================ */
/* Extended Event Search APIs                                    */
/* ============================================================ */

STATUS ENGAPIExtEvtSearchStartSearch(void *search_param)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIExtEvtSearchStartSearch(search_param);
}

STATUS ENGAPIExtEvtSearchStopSearch(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIExtEvtSearchStopSearch();
}

STATUS ENGAPIExtEvtSearchRegisterEventSearchHandler(void *handler)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIExtEvtSearchRegisterEventSearchHandler(handler);
}

STATUS ENGAPIExtEvtSearchGetExtEvent(USHORT index, void *event)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIExtEvtSearchGetExtEvent(index, event);
}

STATUS ENGAPIExtEvtSearchGetExtEventListCacheSize(USHORT *size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIExtEvtSearchGetExtEventListCacheSize(size);
}

BOOLEAN ENGAPIExtEvtSearchHasMoreEventInQueue(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIExtEvtSearchHasMoreEventInQueue();
}

/* ============================================================ */
/* Blocked list APIs                                             */
/* ============================================================ */

STATUS ENGAPIBlockedGetBlockedListSize(USHORT user_id, USHORT *blocked_list_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBlockedGetBlockedListSize(user_id, blocked_list_size);
}

STATUS ENGAPIBlockedGetMaxBlockedListSize(USHORT *max_blocked_list_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBlockedGetMaxBlockedListSize(max_blocked_list_size);
}

STATUS ENGAPIBlockedGetBlockedServiceCategoryListSize(USHORT user_id, USHORT *blocked_list_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBlockedGetBlockedServiceCategoryListSize(user_id, blocked_list_size);
}

STATUS ENGAPIBlockedGetMaxServiceCategoryListSize(USHORT *max_blocked_list_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBlockedGetMaxServiceCategoryListSize(max_blocked_list_size);
}

BOOLEAN ENGAPIBlockedIsBlocked(LOCATOR *locator, USHORT user_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBlockedIsBlocked(locator, user_id);
}

/* ============================================================ */
/* Favourites APIs                                               */
/* ============================================================ */

STATUS ENGAPIFavouritesGetListSize(USHORT user_id, USHORT *fav_list_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIFavouritesGetListSize(user_id, fav_list_size);
}

BOOLEAN ENGAPIFavouritesIsFavourite(LOCATOR *locator, USHORT user_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIFavouritesIsFavourite(locator, user_id);
}

STATUS ENGAPIFavouritesGetUserIdOfFavCh(LOCATOR *locator, USHORT *user_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIFavouritesGetUserIdOfFavCh(locator, user_id);
}

STATUS ENGAPIFavouritesMaxNumOfFavServices(USHORT *max_fav)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIFavouritesMaxNumOfFavServices(max_fav);
}

STATUS ENGAPIFavouritesMaxNumOfUsers(USHORT *max_users)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIFavouritesMaxNumOfUsers(max_users);
}

STATUS ENGAPIFavouritesUserMaxNumOfFavServices(USHORT user_id, USHORT *max_fav)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIFavouritesUserMaxNumOfFavServices(user_id, max_fav);
}

/* ============================================================ */
/* Other Network Service (ONSim) APIs                            */
/* ============================================================ */

STATUS ENGAPIOnSimGetServiceAtIndex(USHORT index, void *serv_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimGetServiceAtIndex(index, serv_info);
}

STATUS ENGAPIOnSimCreateServiceListCache(USHORT list_type, void *params)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimCreateServiceListCache(list_type, params);
}

STATUS ENGAPIOnSimSetOtherNetworkServiceAtIndex(LOCATOR *loc, USHORT svc_index, USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimSetOtherNetworkServiceAtIndex(loc, svc_index, list_type);
}

STATUS ENGAPIOnSimRemoveServiceAtIndex(USHORT svc_index, USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimRemoveServiceAtIndex(svc_index, list_type);
}

STATUS ENGAPIOnSimRemoveAllServices(USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimRemoveAllServices(list_type);
}

STATUS ENGAPIOnSimMoveServiceAtIndex(USHORT svc_index, USHORT to_index, USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimMoveServiceAtIndex(svc_index, to_index, list_type);
}

STATUS ENGAPIOnSimSwapServicesAt(USHORT index1, USHORT index2, USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimSwapServicesAt(index1, index2, list_type);
}

BOOLEAN ENGAPIOnSimIsOtherNetworkServiceStored(LOCATOR *locator, USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimIsOtherNetworkServiceStored(locator, list_type);
}

BOOLEAN ENGAPIOnSimFindServiceInList(LOCATOR *locator, USHORT list_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimFindServiceInList(locator, list_type);
}

/* ============================================================ */
/* Context APIs (extended)                                       */
/* ============================================================ */

STATUS ENGAPIContextGetNumberOfContexts(USHORT *number_of_contexts)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextGetNumberOfContexts(number_of_contexts);
}

STATUS ENGAPIContextIsPrimaryContext(CONTEXT_ID context_id, BOOLEAN *is_primary)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextIsPrimaryContext(context_id, is_primary);
}

STATUS ENGAPIContextIsValid(CONTEXT_ID context_id, BOOLEAN *is_valid)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextIsValid(context_id, is_valid);
}

STATUS ENGAPIContextIsVideoPlaneEnabled(CONTEXT_ID context_id, BOOLEAN *enabled)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextIsVideoPlaneEnabled(context_id, enabled);
}

STATUS ENGAPIContextEnableVideoPlane(CONTEXT_ID context_id, BOOLEAN enable)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextEnableVideoPlane(context_id, enable);
}

STATUS ENGAPIContextPrioritisePipVideoPlane(CONTEXT_ID context_id, BOOLEAN enable)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextPrioritisePipVideoPlane(context_id, enable);
}

STATUS ENGAPIContextSetVideoOutputWindow(CONTEXT_ID context_id, void *window)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextSetVideoOutputWindow(context_id, window);
}

STATUS ENGAPIContextOverrideViewingRestrictions(CONTEXT_ID context_id, BOOLEAN override)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextOverrideViewingRestrictions(context_id, override);
}

STATUS ENGAPIContextRegisterPlayerContextHandler(void *handler)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextRegisterPlayerContextHandler(handler);
}

STATUS ENGAPIContextRegisterPlayerContextSwapHandler(void *handler)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextRegisterPlayerContextSwapHandler(handler);
}

STATUS ENGAPIContextSwapContext(CONTEXT_ID context_id1, CONTEXT_ID context_id2)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIContextSwapContext(context_id1, context_id2);
}

/* ============================================================ */
/* DVB SI Manager (DvbSim / DvbEim) APIs                         */
/* ============================================================ */

STATUS ENGAPIDvbSimGetServiceType(LOCATOR *serv_locator, void *service_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDvbSimGetServiceType(serv_locator, service_type);
}

STATUS ENGAPIDvbEimGetCurrentEventInfo(CONTEXT_ID context_id, void *event_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDvbEimGetCurrentEventInfo(context_id, event_info);
}

STATUS ENGAPIDvbEimGetEventContent(LOCATOR *locator, void *content)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDvbEimGetEventContent(locator, content);
}

STATUS ENGAPIDvbEimGetEventSIFlags(LOCATOR *locator, ULONG *si_flags)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDvbEimGetEventSIFlags(locator, si_flags);
}

BOOLEAN ENGAPIDvbEimIsSeriesEvent(LOCATOR *locator)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDvbEimIsSeriesEvent(locator);
}

/* ============================================================ */
/* Stream state APIs                                             */
/* ============================================================ */

STATUS ENGAPIStreamGetCurrentComponentStatus(CONTEXT_ID context_id, void *component_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamGetCurrentComponentStatus(context_id, component_status);
}

STATUS ENGAPIStreamStateGetTuneStatus(CONTEXT_ID context_id, TUNE_STATE *tune_state)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamStateGetTuneStatus(context_id, tune_state);
}

STATUS ENGAPIStreamStateGetLastStreamStateStatus(CONTEXT_ID context_id, STREAM_EVENT *stream_event)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamStateGetLastStreamStateStatus(context_id, stream_event);
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderInfoEx(CONTEXT_ID context_id, XCONNECTION *xconnection, STREAM_TYPE *stream_type)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, xconnection, stream_type);
}

STATUS ENGAPIStreamStateGetCurrentDecoderLocatorEx(CONTEXT_ID context_id, LOCATOR *locator)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, locator);
}

STATUS ENGAPIStreamStateGetAppContextsList(CONTEXT_ID *context_id_list, USHORT *num_contexts)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamStateGetAppContextsList(context_id_list, num_contexts);
}

STATUS ENGAPIStreamStateStopDecoderEx(CONTEXT_ID context_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamStateStopDecoderEx(context_id);
}

/* ============================================================ */
/* Transport stream APIs                                         */
/* ============================================================ */

STATUS ENGAPITransportStreamGetContextTuningStatus(CONTEXT_ID context_id, void *status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPITransportStreamGetContextTuningStatus(context_id, status);
}

/* ============================================================ */
/* XTV Control APIs                                              */
/* ============================================================ */

STATUS ENGAPIXtvControlGetDiskSize(ULONG *disk_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXtvControlGetDiskSize(disk_size);
}

STATUS ENGAPIXtvControlGetActualFreeDiskSize(ULONG *free_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXtvControlGetActualFreeDiskSize(free_size);
}

STATUS ENGAPIXtvControlGetDownloadedDiskSize(ULONG *downloaded_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXtvControlGetDownloadedDiskSize(downloaded_size);
}

STATUS ENGAPIXtvControlGetDiskDurationTime(ULONG *duration)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXtvControlGetDiskDurationTime(duration);
}

STATUS ENGAPIXtvControlGetDiskSpaceInfo(void *disk_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXtvControlGetDiskSpaceInfo(disk_info);
}

STATUS ENGAPIXtvControlFormatDisk(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXtvControlFormatDisk();
}

STATUS ENGAPIXTVReviewBufferSetRBUpdateMode(BOOLEAN rbUpdate)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIXTVReviewBufferSetRBUpdateMode(rbUpdate);
}

/* ============================================================ */
/* VideoGuard QR Code APIs                                       */
/* ============================================================ */

STATUS ENGAPIVideoguardRequestQRCode(void *qr_data)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardRequestQRCode(qr_data);
}

void ENGAPIVideoGuardRegisterQRCodeResponseHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIVideoGuardRegisterQRCodeResponseHandler(handler);
}

/* ============================================================ */
/* BISS APIs                                                     */
/* ============================================================ */

STATUS ENGAPIBISSGetList(void *biss_list, USHORT *size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBISSGetList(biss_list, size);
}

STATUS ENGAPIBISSGetListSize(USHORT *size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIBISSGetListSize(size);
}

void ENGAPIBISSRegisterBISSStatusHandler(void *handler)
{
    GetInstance<AppEngineCommonMock>().ENGAPIBISSRegisterBISSStatusHandler(handler);
}

STATUS ENGAPIGetBISSServiceInfo(LOCATOR *locator, void *biss_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGetBISSServiceInfo(locator, biss_info);
}

/* ============================================================ */
/* PIN Manager APIs                                              */
/* ============================================================ */

STATUS ENGAPIPinManRegisterCallback(void *callback)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManRegisterCallback(callback);
}

STATUS ENGAPIPinManVerify(UBYTE user_id, UBYTE *pin_data, UBYTE pin_length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManVerify(user_id, pin_data, pin_length);
}

STATUS ENGAPIPinManChangePin(UBYTE user_id, UBYTE *old_pin, UBYTE *new_pin, UBYTE pin_length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManChangePin(user_id, old_pin, new_pin, pin_length);
}

STATUS ENGAPIPinManIsLocked(UBYTE user_id, BOOLEAN *is_locked)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManIsLocked(user_id, is_locked);
}

STATUS ENGAPIPinManGetTriesLeft(UBYTE user_id, UBYTE *tries_left)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManGetTriesLeft(user_id, tries_left);
}

STATUS ENGAPIPinManGetTimeLeft(UBYTE user_id, ULONG *time_left)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManGetTimeLeft(user_id, time_left);
}

STATUS ENGAPIPinManIsPinEnabled(UBYTE user_id, BOOLEAN *is_enabled)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManIsPinEnabled(user_id, is_enabled);
}

STATUS ENGAPIPinManSetPinEnable(UBYTE user_id, BOOLEAN enable)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManSetPinEnable(user_id, enable);
}

STATUS ENGAPIPinManIsPinPoupEnabled(UBYTE user_id, BOOLEAN *is_enabled)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManIsPinPoupEnabled(user_id, is_enabled);
}

STATUS ENGAPIPinManSetPinState(UBYTE user_id, UBYTE pin_state)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManSetPinState(user_id, pin_state);
}

STATUS ENGAPIPinManIsDefaultPasswordChanged(UBYTE user_id, BOOLEAN *is_changed)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManIsDefaultPasswordChanged(user_id, is_changed);
}

STATUS ENGAPIPinManSetPinUseCaseTypeConfig(UBYTE user_id, ULONG config)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIPinManSetPinUseCaseTypeConfig(user_id, config);
}

/* ============================================================ */
/* Remote Action APIs                                            */
/* ============================================================ */

STATUS ENGAPIRemoteActionRegisterRemoteActionHandler(void *handler)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIRemoteActionRegisterRemoteActionHandler(handler);
}

STATUS ENGAPIREMOTEACTIONGetRemoteActionData(void *data)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIREMOTEACTIONGetRemoteActionData(data);
}

STATUS ENGAPIREMOTEACTIONSetRemoteActionStatus(ULONG status, ULONG reason)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIREMOTEACTIONSetRemoteActionStatus(status, reason);
}

STATUS ENGAPIREMOTEACTIONSetApplicationStatus(ULONG reason)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIREMOTEACTIONSetApplicationStatus(reason);
}

/* ============================================================ */
/* Girgit APIs                                                   */
/* ============================================================ */

STATUS ENGAPIGirgitGetDuControl(void *nv_du_cfg)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitGetDuControl(nv_du_cfg);
}

void ENGAPIGirgitSetGID(ULONG girgit_proj_id, ULONG girgit_proj_ver)
{
    GetInstance<AppEngineCommonMock>().ENGAPIGirgitSetGID(girgit_proj_id, girgit_proj_ver);
}

STATUS ENGAPIGirgitSetDuStatus(int du_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitSetDuStatus(du_status);
}

STATUS ENGAPIGirgitUpdateCurrCfgVer(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitUpdateCurrCfgVer();
}

STATUS ENGAPIGirgitResetCurrCfgVer(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitResetCurrCfgVer();
}

STATUS ENGAPIGirgitIsTunerAvailable(LONG seconds, void *tuner_slot)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitIsTunerAvailable(seconds, tuner_slot);
}

STATUS ENGAPIGirgitGetNextAvailableTunerSlot(LONG seconds, void *tuner_slot)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitGetNextAvailableTunerSlot(seconds, tuner_slot);
}

STATUS ENGAPIGirgitGetDUServiceLocator(ULONG tuning_mode, ULONG linkage_id, LOCATOR *serv_loc)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGirgitGetDUServiceLocator(tuning_mode, linkage_id, serv_loc);
}

/* ============================================================ */
/* Data2IRD APIs                                                 */
/* ============================================================ */

STATUS ENGAPIData2IrdGetEpgDataListSize(ULONG *size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIData2IrdGetEpgDataListSize(size);
}

STATUS ENGAPIData2IrdGetEpgDataPayload(ULONG index, void *payload)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIData2IrdGetEpgDataPayload(index, payload);
}

STATUS ENGAPI_Data2IrdGetEpgDataPayload(ULONG index, void *payload)
{
    return GetInstance<AppEngineCommonMock>().ENGAPI_Data2IrdGetEpgDataPayload(index, payload);
}

STATUS ENGAPIData2IrdFreeEpgDataPayload(void *payload)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIData2IrdFreeEpgDataPayload(payload);
}

BOOLEAN ENGAPIData2IRDIsDisplayLanguageChanged(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIData2IRDIsDisplayLanguageChanged();
}

STATUS ENGAPISystemRegisterData2IRDHandler(void *handler)
{
    return GetInstance<AppEngineCommonMock>().ENGAPISystemRegisterData2IRDHandler(handler);
}

/* ============================================================ */
/* System / NVRAM APIs                                           */
/* ============================================================ */

void ENGAPISystemSecureNvramClear(void)
{
    GetInstance<AppEngineCommonMock>().ENGAPISystemSecureNvramClear();
}

/* ============================================================ */
/* Storage (file-system) APIs                                    */
/* ============================================================ */

STATUS ENGAPIStorageGetNumOfFiles(void *folder, USHORT *num_files)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetNumOfFiles(folder, num_files);
}

STATUS ENGAPIStorageGetFileNames(void *folder, void *file_names, USHORT num_files)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetFileNames(folder, file_names, num_files);
}

STATUS ENGAPIStorageGetFileSize(void *folder, void *file_name, ULONG *file_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetFileSize(folder, file_name, file_size);
}

STATUS ENGAPIStorageGetFile(void *folder, void *file_name, void *file_data, ULONG *file_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetFile(folder, file_name, file_data, file_size);
}

STATUS ENGAPIStorageReadFile(void *file_handle, void *buffer, ULONG *length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageReadFile(file_handle, buffer, length);
}

STATUS ENGAPIStorageWriteFile(void *folder, void *file_name, void *data, ULONG data_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageWriteFile(folder, file_name, data, data_size);
}

STATUS ENGAPIStorageCloseFile(void *file_handle)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageCloseFile(file_handle);
}

STATUS ENGAPIStorageDeleteFile(void *folder, void *file_name)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageDeleteFile(folder, file_name);
}

STATUS ENGAPIStorageCreateDirectory(void *folder)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageCreateDirectory(folder);
}

STATUS ENGAPIStorageDeleteDirectory(void *folder)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageDeleteDirectory(folder);
}

/* ============================================================ */
/* SwitchBack APIs                                               */
/* ============================================================ */

STATUS ENGAPISwitchBackSetParams(CONTEXT_ID context_id, LOCATOR *so_loc, void *switch_back_attr)
{
    return GetInstance<AppEngineCommonMock>().ENGAPISwitchBackSetParams(context_id, so_loc, switch_back_attr);
}

STATUS ENGAPISwitchBackGetService(CONTEXT_ID context_id, LOCATOR *so_loc)
{
    return GetInstance<AppEngineCommonMock>().ENGAPISwitchBackGetService(context_id, so_loc);
}

/* ============================================================ */
/* Diagnostics APIs                                              */
/* ============================================================ */

STATUS ENGAPIDiagnosticsGetCADiagnostics(void *ca_diagnostics)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetCADiagnostics(ca_diagnostics);
}

STATUS ENGAPIDiagnosticsGetDriverDiagnostics(void *driver_diagnostics)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetDriverDiagnostics(driver_diagnostics);
}

STATUS ENGAPIDiagnosticsGetHardwareDiagnostics(void *hardware_diagnostics)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetHardwareDiagnostics(hardware_diagnostics);
}

STATUS ENGAPIDiagnosticsGetSoftwareDiagnostics(void *software_diagnostics, int component_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetSoftwareDiagnostics(software_diagnostics, component_id);
}

STATUS ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(void *download_diagnostics, UBYTE downloadSoftwareID)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(download_diagnostics, downloadSoftwareID);
}

STATUS ENGAPIDiagnosticsGetTuningStatus(int front_end_type, int tuner_id, void *tuning_status)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetTuningStatus(front_end_type, tuner_id, tuning_status);
}

STATUS ENGAPIDiagnosticsGetTunerSignalStrengthCapability(int front_end_type, int tuner_id, void *rf_strength_capability)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetTunerSignalStrengthCapability(front_end_type, tuner_id, rf_strength_capability);
}

STATUS ENGAPIDiagnosticsGetOriginalReleaseNumber(ULONG *releaseNum)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetOriginalReleaseNumber(releaseNum);
}

STATUS ENGAPIDiagnosticsGetAMSVersion(UBYTE *amsVersion)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetAMSVersion(amsVersion);
}

STATUS ENGAPIDiagnosticsGetNumCriticalErrors(USHORT *num)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetNumCriticalErrors(num);
}

STATUS ENGAPIDiagnosticsGetCriticalError(UBYTE ***critical_error, USHORT *count)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetCriticalError(critical_error, count);
}

STATUS ENGAPIDiagnosticsGetAMSInfo(void *ams_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetAMSInfo(ams_info);
}

STATUS ENGAPIDiagnosticsGetNwDevInfo(void *nw_dev_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetNwDevInfo(nw_dev_info);
}

STATUS ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(int src_type, void *fdca_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(src_type, fdca_info);
}

BOOLEAN ENGAPIVideoguardIsHDMIServiceAuthorized(void)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardIsHDMIServiceAuthorized();
}

STATUS ENGAPIDiagnosticsGetBouquetName(USHORT bouquet_id, UBYTE *name, UBYTE max_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetBouquetName(bouquet_id, name, max_size);
}

STATUS ENGAPIDiagnosticsGetCallbackInfo(int callback_info_type, ULONG *callback_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetCallbackInfo(callback_info_type, callback_info);
}

STATUS ENGAPIDiagnosticsGetCaStbId(UBYTE *caStbId, ULONG *num_valid_bytes)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetCaStbId(caStbId, num_valid_bytes);
}

STATUS ENGAPIDiagnosticsGetProximityData(void *proximity_data)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetProximityData(proximity_data);
}

STATUS ENGAPIDiagnosticsGetCaChipId(UBYTE *caChipID, ULONG *number_of_valid_bytes)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetCaChipId(caChipID, number_of_valid_bytes);
}

STATUS ENGAPIVideoguardGetCASystemId(USHORT *ca_system_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIVideoguardGetCASystemId(ca_system_id);
}

STATUS ENGAPIDiagnosticsGetNumberOfTSinTable(int table_type, USHORT *number_of_ts)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetNumberOfTSinTable(table_type, number_of_ts);
}

STATUS ENGAPIDiagnosticsGetTableVersion(int table_type, LOCATOR *evt_loc, UBYTE *version_number)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetTableVersion(table_type, evt_loc, version_number);
}

STATUS ENGAPIDiagnosticsGetModemDiagnosticsInfo(USHORT diag_info_type, void *diag_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetModemDiagnosticsInfo(diag_info_type, diag_info);
}

STATUS ENGAPIStorageGetDisasterRecoveryItemList(LONG *recovery_item, USHORT length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetDisasterRecoveryItemList(recovery_item, length);
}

STATUS ENGAPIDiagnosticsGetSTBProperty(int stb_property, UBYTE *data, ULONG *length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetSTBProperty(stb_property, data, length);
}

STATUS ENGAPIDiagnosticsGetDUDiagnostics(void *nvram_du_diag)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetDUDiagnostics(nvram_du_diag);
}

STATUS ENGAPIDiagnosticsGetEDIDDiagnostics(void *diagnostic_parameter)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetEDIDDiagnostics(diagnostic_parameter);
}

STATUS ENGAPIGetHDMICECDiagInfo(void *p_diag_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIGetHDMICECDiagInfo(p_diag_info);
}

STATUS ENGAPIDiagnosticsGetFPMonitorDiagInfo(void *p_diag_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetFPMonitorDiagInfo(p_diag_info);
}

STATUS ENGAPIOnSimGetLastServiceScanTime(ULONG *scan_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIOnSimGetLastServiceScanTime(scan_time);
}

STATUS ENGAPIEITSchScanStoreGetLastStorageTime(ULONG *scan_time)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIEITSchScanStoreGetLastStorageTime(scan_time);
}

STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(void *abr_diagnostics)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetABRStreamingDiagnostics(abr_diagnostics);
}

STATUS ENGAPIDiagnosticsGetDRMDiagnostics(void *diagnostic)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetDRMDiagnostics(diagnostic);
}

STATUS ENGAPIDiagnosticsGetDRMDeviceID(UBYTE *device_id)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetDRMDeviceID(device_id);
}

STATUS ENGAPIStorageGetNvramCorruptionInfo(void *corruption_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetNvramCorruptionInfo(corruption_info);
}

STATUS ENGAPIStreamGetStreamingClientList(void *client_ip_list, ULONG *sessions_count)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStreamGetStreamingClientList(client_ip_list, sessions_count);
}

STATUS ENGAPIDiagnosticsGetMediaGatewayDiagnostics(void *mgw_diag_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetMediaGatewayDiagnostics(mgw_diag_info);
}

STATUS ENGAPIDiagnosticsGetNumConnectedClient(USHORT type, USHORT *number_connected_client)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetNumConnectedClient(type, number_connected_client);
}

STATUS ENGAPIDiagnosticsGetConnectedClientList(USHORT type, USHORT *number_connected_client, void *gw_remote_client_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetConnectedClientList(type, number_connected_client, gw_remote_client_info);
}

STATUS ENGAPIDiagnosticsGetMGWClientLocator(UBYTE *dev_name, LOCATOR *locat)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetMGWClientLocator(dev_name, locat);
}

STATUS ENGAPIDiagnosticsGetFeatureDiagnosticInfo(ULONG feature_id, UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetFeatureDiagnosticInfo(feature_id, diaginfo_buffer, buffer_size);
}

STATUS ENGAPIDiagnosticsGetSwmDiagnostics(void *swm_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetSwmDiagnostics(swm_info);
}

STATUS ENGAPIDiagnosticsGetSWMTunerInfo(int tuner_id, void *tuner_state_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetSWMTunerInfo(tuner_id, tuner_state_info);
}

STATUS ENGAPIDiagnosticsGetFrontEndSourceType(int source_connection_type, ULONG *front_end_source)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetFrontEndSourceType(source_connection_type, front_end_source);
}

STATUS ENGAPIDiagnosticsRequestCMDCServerStatus(void *handler, ULONG *req_handle)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsRequestCMDCServerStatus(handler, req_handle);
}

STATUS ENGAPIDiagnosticsCancelCMDCServerStatusRequest(ULONG req_handle)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsCancelCMDCServerStatusRequest(req_handle);
}

STATUS ENGAPIDiagnosticsGetNetflixDiagnostics(void *netflix_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIDiagnosticsGetNetflixDiagnostics(netflix_info);
}

STATUS ENGAPIStorageGetODUReprogramInfo(void *odu_reprogram_info)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetODUReprogramInfo(odu_reprogram_info);
}

STATUS ENGAPICSGetDiagnosticsInfo(void *diagnostics)
{
    return GetInstance<AppEngineCommonMock>().ENGAPICSGetDiagnosticsInfo(diagnostics);
}

STATUS ENGAPIAppBaseStrLen(const UBYTE *string, USHORT *length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIAppBaseStrLen(string, length);
}

/* ============================================================ */
/* Statistics Engine & Storage APIs for mostvieweduserdata       */
/*                                                                */
/* NOTE: JavaIntArrayFromCShortArray and JavaByteArrayFromCDataArray
 * are NOT implemented here -- they already exist in
 * epgengineCommonMock.cpp.
 *
 * APIMalloc/APIFree are NOT implemented here -- core_4_0CommonMock.cpp
 * already defines them globally. Adding them here would cause
 * multiple-definition linker errors in test targets that link both
 * AppEngineCommonMock.cpp and core_4_0CommonMock.cpp (e.g. Evo_MHC_ACM_Test).
 * APIMalloc/APIFree for mostvieweduserdata tests are provided by
 * epgengineCommonMock.cpp instead, which is only linked by Evo_epgengine_Test.
 * ============================================================ */

STATUS ENGAPIStatisticsEngineGetChannelLcnList(int type, USHORT *count, USHORT *channelList)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStatisticsEngineGetChannelLcnList(type, count, channelList);
}

STATUS CLIENT_GetEPGNvramBufferGenreIndexInfo(void *info)
{
    return GetInstance<AppEngineCommonMock>().CLIENT_GetEPGNvramBufferGenreIndexInfo(info);
}

STATUS ENGAPIStorageGetEpgBuffer(UBYTE *buffer, USHORT offset, USHORT length)
{
    return GetInstance<AppEngineCommonMock>().ENGAPIStorageGetEpgBuffer(buffer, offset, length);
}

}
