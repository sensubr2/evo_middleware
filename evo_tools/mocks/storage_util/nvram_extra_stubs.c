/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the
 * terms of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * nvram_extra_stubs.c
 * ============================
 *
 * @brief Return-OK stubs for NVRAM_* functions not wrapped by
 *        storage_utilCommonMock.cpp (i.e. not exercised by the current tests).
 *
 * @details This file deliberately EXCLUDES nvram.h, nvreset.h, and nvutil.h.
 *          By omitting those headers there is no declaration of these
 *          functions visible in this translation unit, so the void-pointer
 *          parameter signatures below do not conflict with the typed
 *          declarations in those headers.  The linker resolves the symbols
 *          by name only; the ABI is compatible on the test target (Linux
 *          x86-64) because every argument is a pointer or integer that fits
 *          in a general-purpose register.
 *
 *          NVRAM_* functions that ARE mocked via storage_utilCommonMock.cpp
 *          must NOT appear here or the linker will report a duplicate symbol.
 */

/* Minimal include chain — provides STATUS, OK, USHORT, ULONG, UBYTE, BOOLEAN
 * without pulling in nvram.h / nvreset.h / nvutil.h. */
#include <string.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apinvram.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
/* nvram.h / nvmap.h / nvreset.h / nvutil.h intentionally NOT included */

/* ---------------------------------------------------------------------------
 * NVRAM_Get* stubs
 * --------------------------------------------------------------------------- */
STATUS NVRAM_GetAccountBalanceInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAccountBalanceInfoEx(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAdultFilterSetting(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAppMenuBlockConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAutoFavConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAutoFavGenreSuppressionList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAutoFavServiceSuppressionList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAutoFavSuppressService(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetAutoStandbySettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBATPassphrase(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetBissConfig(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetBissConfigList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBlockedServiceCategoryList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBookedProgramHistory(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetBootupAdConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBoxPurchaseMode(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBTAdapterDeviceSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCallerIDSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCardPPVData(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetChannelSegmentationInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCorruptionInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCUGGroupInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCustomOSDSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCustomServiceList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetDAIInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetDCSSLNBINFO(void *p) { (void)p; return OK; }
STATUS NVRAM_GetDUCfg(void *p) { (void)p; return OK; }
STATUS NVRAM_GetDUDiagnostics(void *p) { (void)p; return OK; }
STATUS NVRAM_GetDynamicFontDownloadCfg(void *p) { (void)p; return OK; }
STATUS NVRAM_GetEDIDConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetEpgAdsConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetEPGPrefLangSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetEPGServiceListInfo(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetEULASettings(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetFrontEndConfiguration(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetFrontEndType(void *p) { (void)p; return OK; }
STATUS NVRAM_GetGeneralSettingsEx(void *p) { (void)p; return OK; }
STATUS NVRAM_GetGirgitEMM(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetHomeTSRef(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetHouseholdInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetInstallationMode(void *p) { (void)p; return OK; }
STATUS NVRAM_GetIPConfigControl(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetIpcSwImageInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetLNBConnectionConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetLocalPVRInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetLowBalanceInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetMediaControl(void *p) { (void)p; return OK; }
STATUS NVRAM_GetMediaServerSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetMOCASettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetNetworkConnectionPath(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetNITPassphrase(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetNoSignalDescData(void *p) { (void)p; return OK; }
STATUS NVRAM_GetNUANCESettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetOAuthInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetOCTserverInfo(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetODUReprogramInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetOnScreenLangEnable(void *p) { (void)p; return OK; }
STATUS NVRAM_GetParentalSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPassiveStandbySettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPeriodicRebootInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPinControl(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetPIPSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPlaybackControlSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPPCConfigParams(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPPVConfiguration(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPrepaidServiceExpirationInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPrimeTimeSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetProfileServiceList(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetQrcodeURL(void *p) { (void)p; return OK; }
STATUS NVRAM_GetRecommendationSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetRegionInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetReminderAttributes(void *p) { (void)p; return OK; }
STATUS NVRAM_GetRemoteBookConfigList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetRemoteConfig(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetReturnPathConfiguration(void *p) { (void)p; return OK; }
STATUS NVRAM_GetRTNInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetSatCRExtendedSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetScreenSaverSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetSDOSDSafeArea(void *p) { (void)p; return OK; }
STATUS NVRAM_GetSearchHistory(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetSecondaryPinControl(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetSecondaryPinControlNvIndex(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetServerURL(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetSkippedChannelList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetStartUpService(void *p) { (void)p; return OK; }
STATUS NVRAM_GetStartUpServiceEx(void *p) { (void)p; return OK; }
STATUS NVRAM_GetStartUpServiceRef(void *p) { (void)p; return OK; }
STATUS NVRAM_GetStartUpServRefEnableStatus(void *p) { (void)p; return OK; }
STATUS NVRAM_GetStorageDevice(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetStorageDeviceControl(void *p) { (void)p; return OK; }
STATUS NVRAM_GetStorageDeviceList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetSubscriptionExpirationInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetSystemSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetThemeInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetTimeBasedBlockConfig(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetUnifiedContentIdentifier(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetUpnpDeviceSetings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetUserMonitoring(void *p) { (void)p; return OK; }
STATUS NVRAM_GetUserProfileSetting(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetWifiAccessPointParams(void *p) { (void)p; return OK; }
STATUS NVRAM_GetWifiInformation(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetWishList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetWishListEx(void *p) { (void)p; return OK; }
STATUS NVRAM_GetWishListExItem(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_GetWishListItem(void *p1, void *p2) { (void)p1; (void)p2; return OK; }

/* ---------------------------------------------------------------------------
 * NVRAM_Put* stubs
 * --------------------------------------------------------------------------- */
STATUS NVRAM_PutAccountBalanceInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutAccountBalanceInfoEx(void *p) { (void)p; return OK; }
STATUS NVRAM_PutAdultFilterSetting(void *p) { (void)p; return OK; }
STATUS NVRAM_PutAppMenuBlockConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutAutoFavConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutAutoFavGenreSuppressionList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutAutoFavSuppressService(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutAutoStandbySettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBATPassphrase(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutBissConfig(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutBissConfigList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBlockedServiceCategoryList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBookedProgramHistory(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutBootupAdConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBoxPurchaseMode(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBTAdapterDeviceSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutCallerIDSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutCardPPVData(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutCorruptionInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutCUGGroupInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutCustomOSDSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutCustomServiceList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutDAIInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutDCSSLNBINFO(void *p) { (void)p; return OK; }
STATUS NVRAM_PutDUCfg(void *p) { (void)p; return OK; }
STATUS NVRAM_PutDUDiagnostics(void *p) { (void)p; return OK; }
STATUS NVRAM_PutDynamicFontDownloadCfg(void *p) { (void)p; return OK; }
STATUS NVRAM_PutEDIDConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutEpgAdsConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutEPGPrefLangSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutEPGServiceListInfo(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutEULASettings(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutFrontEndType(void *p) { (void)p; return OK; }
STATUS NVRAM_PutGeneralSettingsEx(void *p) { (void)p; return OK; }
STATUS NVRAM_PutGirgitEMM(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutHomeTSRef(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutHouseholdInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutInstallationMode(void *p) { (void)p; return OK; }
STATUS NVRAM_PutIPConfigControl(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutIpcSwImageInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutLNBConnectionConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutLocalPVRInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutLowBalanceInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutMediaControl(void *p) { (void)p; return OK; }
STATUS NVRAM_PutMediaServerSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutMOCASettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutNITPassphrase(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutNoSignalDescData(void *p) { (void)p; return OK; }
STATUS NVRAM_PutNUANCESettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutOAuthInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutOCTserverInfo(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutODUReprogramInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutOnScreenLangEnable(void *p) { (void)p; return OK; }
STATUS NVRAM_PutParentalSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPassiveStandbySettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPeriodicRebootInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPinControl(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutPIPSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPlaybackControlSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPPCConfigParams(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPPVConfiguration(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPrepaidServiceExpirationInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPrimeTimeSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutProfileServiceList(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutQrcodeURL(void *p) { (void)p; return OK; }
STATUS NVRAM_PutRecommendationSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutRegionInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutReminderAttributes(void *p) { (void)p; return OK; }
STATUS NVRAM_PutRemoteBookConfigList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutRemoteConfig(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutReturnPathConfiguration(void *p) { (void)p; return OK; }
STATUS NVRAM_PutRTNInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutSatCRExtendedSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutScreenSaverSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutSDOSDSafeArea(void *p) { (void)p; return OK; }
STATUS NVRAM_PutSearchHistory(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutSecondaryPinControl(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutServerURL(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutSkippedChannelList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutStartUpService(void *p) { (void)p; return OK; }
STATUS NVRAM_PutStartUpServiceEx(void *p) { (void)p; return OK; }
STATUS NVRAM_PutStartUpServiceRef(void *p) { (void)p; return OK; }
STATUS NVRAM_PutStartUpServRefEnableStatus(void *p) { (void)p; return OK; }
STATUS NVRAM_PutStorageDeviceControl(void *p) { (void)p; return OK; }
STATUS NVRAM_PutSubscriptionExpirationInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutSystemSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutThemeInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutTimeBasedBlockConfig(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutUnifiedContentIdentifier(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutUpnpDeviceSetings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutUserMonitoring(void *p) { (void)p; return OK; }
STATUS NVRAM_PutUserProfileSetting(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutWifiAccessPointParams(void *p) { (void)p; return OK; }
STATUS NVRAM_PutWifiInformation(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutWishList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutWishListEx(void *p) { (void)p; return OK; }
STATUS NVRAM_PutWishListExItem(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_PutWishListItem(void *p1, void *p2) { (void)p1; (void)p2; return OK; }

/* Additional NVRAM_Get* stubs for storage_api.c */
STATUS NVRAM_GetNvHeaderInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetGeneralSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetHDSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetActiveUser(void *p) { (void)p; return OK; }
STATUS NVRAM_GetXtvGeneralSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBlockedChannelList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetFavoriteList(void *p) { (void)p; return OK; }
STATUS NVRAM_GetUser(void *p) { (void)p; return OK; }
STATUS NVRAM_GetBookedProgram(void *p) { (void)p; return OK; }
STATUS NVRAM_GetCurrencyFormat(void *p) { (void)p; return OK; }
STATUS NVRAM_GetNetworkInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetOtherNetworkServiceInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_GetDolbyDigitalSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetLastTunedChannel(void *p) { (void)p; return OK; }
STATUS NVRAM_GetEPGBuffer(void *p) { (void)p; return OK; }
STATUS NVRAM_GetLNBConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetNetworkConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetOtherNetworkService(void *p) { (void)p; return OK; }
STATUS NVRAM_GetScartSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_GetAudioControl(void *p) { (void)p; return OK; }
STATUS NVRAM_GetSATCRConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_GetEntryPoint(void *p) { (void)p; return OK; }
STATUS NVRAM_GetActiveVideoOutputPorts(void *p) { (void)p; return OK; }
STATUS NVRAM_GetPbitDCVideoMode(void *p) { (void)p; return OK; }

/* Additional NVRAM_Put* stubs for storage_api.c */
STATUS NVRAM_PutGeneralSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutHDSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutActiveUser(void *p) { (void)p; return OK; }
STATUS NVRAM_PutXtvGeneralSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBlockedChannelList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutFavoriteList(void *p) { (void)p; return OK; }
STATUS NVRAM_PutUser(void *p) { (void)p; return OK; }
STATUS NVRAM_PutBookedProgram(void *p) { (void)p; return OK; }
STATUS NVRAM_PutCurrencyFormat(void *p) { (void)p; return OK; }
STATUS NVRAM_PutOtherNetworkServiceInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutDolbyDigitalSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutLastTunedChannel(void *p) { (void)p; return OK; }
STATUS NVRAM_PutEPGBuffer(void *p) { (void)p; return OK; }
STATUS NVRAM_PutLNBConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutNetworkConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutNetworkInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutOtherNetworkService(void *p) { (void)p; return OK; }
STATUS NVRAM_PutScartSettings(void *p) { (void)p; return OK; }
STATUS NVRAM_PutSATCRConfig(void *p) { (void)p; return OK; }
STATUS NVRAM_PutEntryPoint(void *p) { (void)p; return OK; }
STATUS NVRAM_PutNvHeaderInfo(void *p) { (void)p; return OK; }
STATUS NVRAM_PutPbitDCVideoMode(void *p) { (void)p; return OK; }

/* ---------------------------------------------------------------------------
 * NVRAM_Set* stubs
 * --------------------------------------------------------------------------- */
STATUS NVRAM_SetFrontEndConfiguration(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_SetNetworkConnectionPath(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_SetStorageDevice(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NVRAM_SetStorageDeviceList(void *p) { (void)p; return OK; }

/* Additional NVRAM_Set* stubs for storage_api.c */
STATUS NVRAM_SetAudioControl(void *p) { (void)p; return OK; }
STATUS NVRAM_SetActiveVideoOutputPorts(void *p) { (void)p; return OK; }

/* ---------------------------------------------------------------------------
 * NvUtil_* function stubs
 * --------------------------------------------------------------------------- */
STATUS NvUtil_GetTLVItemIdFromNonTLVItemId(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NvUtil_InitReturnPathConfiguration(void *p) { (void)p; return OK; }
STATUS NvUtil_GetPinControlNvIndex(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NvUtil_SetAudioOutputPreference(void *p) { (void)p; return OK; }
STATUS NvUtil_SetAudioOutputDelay(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NvUtil_GetDolbyDecoderSupport(void *p) { (void)p; return OK; }
STATUS NvUtil_NvFETypesToFEArray(void *p1, void *p2) { (void)p1; (void)p2; return OK; }

/* ---------------------------------------------------------------------------
 * NvReset_* function stubs
 * --------------------------------------------------------------------------- */
STATUS NvReset_ResetSettings(void *p) { (void)p; return OK; }
STATUS NvReset_GetResetItemList(void *p) { (void)p; return OK; }
STATUS NvReset_InitGlobal() { return OK; }
STATUS NvReset_UserMonitoring(void *p) { (void)p; return OK; }
STATUS NvReset_ResetBookedEventFromPPVHistory() { return OK; }
STATUS NvReset_SetLNBConfigExWithCore(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS NvReset_ResetBlockedToDefault() { return OK; }
STATUS NvReset_ResetFavouritesToDefault() { return OK; }
STATUS NvReset_NonActiveConfigLNBExToNoneWithCore(void *p1, void *p2) { (void)p1; (void)p2; return OK; }

/* ---------------------------------------------------------------------------
 * NvRecover_* function stubs
 * --------------------------------------------------------------------------- */
STATUS NvRecover_GetDisasterRecoveryItemList(void *p) { (void)p; return OK; }
STATUS NvRecover_InitGlobal() { return OK; }
STATUS NvRecover_Run() { return OK; }
STATUS NvRecover_IsItemMarkedForRecovery(void *p) { (void)p; return OK; }

/* ---------------------------------------------------------------------------
 * STORAGECONFIG_* function stubs
 * --------------------------------------------------------------------------- */
STATUS STORAGECONFIG_InitGlobals() { return OK; }
STATUS STORAGECONFIG_BookedProgramDataToDefault(void *p1, void *p2) { (void)p1; (void)p2; return OK; }

/* ---------------------------------------------------------------------------
 * FFSINF* (Flash File System) function stubs
 * --------------------------------------------------------------------------- */
STATUS FFSINFDelete(void *p) { (void)p; return OK; }
STATUS FFSINFGetSize(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS FFSINFGetFileInfo(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS FFSINFRead(void *p1, void *p2, void *p3, void *p4) { (void)p1; (void)p2; (void)p3; (void)p4; return OK; }
STATUS FFSINFWrite(void *p1, void *p2, void *p3, void *p4) { (void)p1; (void)p2; (void)p3; (void)p4; return OK; }
void* FFSINFGetFile(void *p1, void *p2, void *p3) { (void)p1; (void)p2; (void)p3; return NULL; }
STATUS FFSINFGetFileData(void *p1, void *p2, void *p3, void *p4) { (void)p1; (void)p2; (void)p3; (void)p4; return OK; }
STATUS FFSINFClose(void *p) { (void)p; return OK; }
STATUS FFSINFCreateDirectory(void *p) { (void)p; return OK; }
STATUS FFSINFDeleteDirectory(void *p) { (void)p; return OK; }
STATUS FFSINFGetNumOfFiles(void *p1, void *p2) { (void)p1; (void)p2; return OK; }
STATUS FFSINFGetFileNames(void *p1, void *p2, void *p3) { (void)p1; (void)p2; (void)p3; return OK; }

/* ---------------------------------------------------------------------------
 * Miscellaneous function stubs
 * --------------------------------------------------------------------------- */
USHORT CheckSum(void *p1, ULONG len) { (void)p1; (void)len; return 0; }
BOOLEAN CLIENT_IsADAcquisitionRequiredOnBootUp() { return FALSE; }
void* APIMalloc(ULONG size) { (void)size; return NULL; }
void APIFree(void *ptr) { (void)ptr; }
