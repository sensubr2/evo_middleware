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
 * storage_utilCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for storage_util API's. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef STORAGE_UTIL_MOCK_HEADER
#define STORAGE_UTIL_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "api_ffs.h"
#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apinvram.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "locator.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apidlddg.h"
#include "apicontext.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "storage_debug.h"
#include "nvram.h"
#include "storage_config.h"
#include "storage_ffs.h"
#include "nvutil.h"
#include "nvcfg.h"
#include "nvmap.h"
#include "nvrammapper.h"
#include "nvreset.h"
#include "nvrecover.h"
/* Extern all Client APIs in clientdef.h */
#include "client_cfg.h"
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class storage_utilCommonMock : public EvoModuleMock
{
public:
    virtual ~storage_utilCommonMock(){}

    /* Mock APIs of nvram.h file*/
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(void, NVRAM_InitGlobal, (), ());
    MOCK_METHOD(STATUS, NVRAM_NvRamInit, (), ());
    MOCK_METHOD(USHORT, NVRAM_GetNvSize, (), ());
    MOCK_METHOD(USHORT, NVRAM_GetCodeSize, (), ());
    MOCK_METHOD(BOOLEAN, NVRAM_CheckForTLV, (), ());
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    MOCK_METHOD(const UBYTE*, NVRAM_GetHardcodedTLVSign, (), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_CreateHeaderByItemID, (E_NVRAM_ITEM_ID item_id, TABLE_HEADER_T *hdr), ());
    MOCK_METHOD(STATUS, NVRAM_GetCodeDescptorByItemID, (E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC **nv_desc), ());
    MOCK_METHOD(STATUS, NVRAM_GetDescriptorByItemID, (E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC *nvram_descriptor), ());
    MOCK_METHOD(STATUS, NVRAM_SetWrongInuseInHeaderInfo, (), ());
    MOCK_METHOD(STATUS, NVRAM_CreateAndVerifyMapTable, (USHORT nv_size, BOOLEAN *hdr_corrupted, BOOLEAN *data_size_invalid), ());
    MOCK_METHOD(BOOLEAN, NVRAM_IsItemAvailable, (E_NVRAM_ITEM_ID item_id), ());
#else
    MOCK_METHOD(STATUS, NVRAM_ApplicationNVRAMRequest, (), ());
    MOCK_METHOD(STATUS, NVRAM_NvRamInit, (NVRAM_VERSION *prev_version), ());
    MOCK_METHOD(STATUS, NVRAM_InitaliseAndGetLength, (USHORT *size), ());
    MOCK_METHOD(STATUS, NVRAM_InitializeItemOrder, (), ());
    MOCK_METHOD(STATUS, NVRAM_InitializeDefaultValuesInBuffer, (USHORT itemID, USHORT client_index, UBYTE* newbuffer, ULONG *offset), ());
    MOCK_METHOD(STATUS, NVRAM_SetWrongInuseInVersion, (), ());
#ifdef FEATURE_EPGE_NVRAM_MAPPER
    MOCK_METHOD(USHORT, NVRAM_GetOldEPGEAreaNVRAMSize, (), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_GetDescriptorByItemID, (NVRAM_ITEM_ID item_id, NVRAM_ITEM_DESCR *nvram_descriptor), ());
#ifdef EPGE_DEBUG_NVRAM
    MOCK_METHOD(STATUS, NVRAM_PrintNVRAMDescriptors, (NVRAM_ITEM_DESCR *nvram_descriptors), ());
#endif
#endif /* !FEATURE_EPGE_NVRAM_TLV_FORMAT */
    MOCK_METHOD(void, NVRAM_UpdateNvramSize, (USHORT nv_size), ());
    MOCK_METHOD(STATUS, NVRAM_GetTlvVersionInfo, (NVRAM_HEADER_INFO *nv_hdr_info), ());
#ifdef EPGE_DEBUG_NVRAM
    MOCK_METHOD(STATUS, NVRAM_DoNVRAMDump, (USHORT size), ());
#endif
    MOCK_METHOD(BOOLEAN, NVRAM_IsFirstTimeBoot, (), ());
    MOCK_METHOD(void, NVRAM_CompleteNvramBootupProcess, (), ());
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(STATUS, NVRAM_PutNvHeaderInfo, (NVRAM_HEADER_INFO *hdr), ());
    MOCK_METHOD(STATUS, NVRAM_GetNvHeaderInfo, (NVRAM_HEADER_INFO *hdr), ());
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    MOCK_METHOD(STATUS, NVRAM_GetNvLegacyHeaderInfo, (NVRAM_HEADER_INFO *hdr), ());
#endif
#else
    MOCK_METHOD(STATUS, NVRAM_PutVersion, (NVRAM_VERSION* version), ());
    MOCK_METHOD(STATUS, NVRAM_GetVersion, (NVRAM_VERSION *version), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutGeneralSettings, (NVRAM_GENERAL_SETTINGS *general_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetGeneralSettings, (NVRAM_GENERAL_SETTINGS *general_settings), ());
	MOCK_METHOD(STATUS, NVRAM_PutActiveUser, (NVRAM_ACTIVE_USER* activeUser), ());
    MOCK_METHOD(STATUS, NVRAM_GetActiveUser, (NVRAM_ACTIVE_USER* activeUser), ());
    MOCK_METHOD(STATUS, NVRAM_PutXtvGeneralSettings, (NVRAM_XTV_GENERAL_SETTINGS* xtv_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetXtvGeneralSettings, (NVRAM_XTV_GENERAL_SETTINGS* xtv_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutDolbyDigitalSettings, (NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetDolbyDigitalSettings, (NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutLastTunedChannel, (NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel), ());
    MOCK_METHOD(STATUS, NVRAM_GetLastTunedChannel, (NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel), ());
    MOCK_METHOD(STATUS, NVRAM_PutEntryPoint, (NVRAM_ENTRY_POINT *entry, USHORT entry_point_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetEntryPoint, (NVRAM_ENTRY_POINT *entry, USHORT entry_point_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutBlockedChannel, (NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetBlockedChannel, (NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutBlockedChannelList, (NVRAM_BLOCKED_CHANNEL *blocked), ());
    MOCK_METHOD(STATUS, NVRAM_GetBlockedChannelList, (NVRAM_BLOCKED_CHANNEL *blocked), ());
	MOCK_METHOD(STATUS, NVRAM_PutFavouriteChannel, (NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetFavouriteChannel, (NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_PutFavoriteList, (NVRAM_FAVORITE_CHANNEL* fav_list), ());
    MOCK_METHOD(STATUS, NVRAM_GetFavoriteList, (NVRAM_FAVORITE_CHANNEL* fav_list), ());
    MOCK_METHOD(STATUS, NVRAM_PutUser, (NVRAM_USER *user, USHORT idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetUser, (NVRAM_USER *user, USHORT idx), ());
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    MOCK_METHOD(STATUS, NVRAM_PutBookedProgram, (NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetBookedProgram, (NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutCurrencyFormat, (NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetCurrencyFormat, (NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutEPGBuffer, (NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetEPGBuffer, (NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutLNBConfig, (NVRAM_LNB_CONFIG* entry, USHORT lnb_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetLNBConfig, (NVRAM_LNB_CONFIG* entry, USHORT lnb_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutNetworkConfig, (NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetNetworkConfig, (NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutNetworkInfo, (NVRAM_NETWORK_INFO* entry, USHORT network_info_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetNetworkInfo, (NVRAM_NETWORK_INFO* entry, USHORT network_info_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutOtherNetworkService, (NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetOtherNetworkService, (NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_PutOtherNetworkServiceInfo, (NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetOtherNetworkServiceInfo, (NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutScartSettings, (NVRAM_SCART_SETTINGS *scart_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetScartSettings, (NVRAM_SCART_SETTINGS *scart_settings), ());
#ifdef FEATURE_HDSUPPORT
    MOCK_METHOD(STATUS, NVRAM_PutHDSettings, (NVRAM_HD_SETTINGS *nvram_hd_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetHDSettings, (NVRAM_HD_SETTINGS *nvram_hd_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetActiveVideoOutputPorts, (NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports), ());
    MOCK_METHOD(STATUS, NVRAM_SetActiveVideoOutputPorts, (NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports), ());
    MOCK_METHOD(STATUS, NVRAM_PutPbitDCVideoMode, (NVRAM_PBIT_DC_VIDEO_MODE *video_mode), ());
    MOCK_METHOD(STATUS, NVRAM_GetPbitDCVideoMode, (NVRAM_PBIT_DC_VIDEO_MODE *video_mode), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutSATCRConfig, (NVRAM_SATCR_CONFIG* entry, USHORT nv_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetSATCRConfig, (NVRAM_SATCR_CONFIG* entry, USHORT nv_index), ());
    MOCK_METHOD(STATUS, NVRAM_SetAudioControl, (NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetAudioControl, (NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutIPConfigControl, (NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetIPConfigControl, (NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index), ());
#ifdef FEATURE_AUTO_STANDBY
    MOCK_METHOD(STATUS, NVRAM_PutAutoStandbySettings, (NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetAutoStandbySettings, (NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutRemoteConfig, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetRemoteConfig, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_PutRemoteBookConfigList, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetRemoteBookConfigList, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutPPCConfigParams, (NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params), ());
    MOCK_METHOD(STATUS, NVRAM_GetPPCConfigParams, (NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params), ());
    MOCK_METHOD(STATUS, NVRAM_PutBookedProgramHistory, (NVRAM_BOOKED_PROGRAM_HISTORY*booked, USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref), ());
    MOCK_METHOD(STATUS, NVRAM_GetBookedProgramHistory, (NVRAM_BOOKED_PROGRAM_HISTORY*booked, USHORT ppv_history_index), ());
#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
    MOCK_METHOD(STATUS, NVRAM_GetPVRBookedProgramHistory, (NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutBissConfig, (NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetBissConfig, (NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_PutBissConfigList, (NVRAM_BISS_CONFIG *nvram_biss_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetBissConfigList, (NVRAM_BISS_CONFIG *nvram_biss_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutDUCfg, (NVRAM_DU_CFG *nvram_du_cfg), ());
    MOCK_METHOD(STATUS, NVRAM_GetDUCfg, (NVRAM_DU_CFG *nvram_du_cfg), ());
#ifdef FEATURE_CALLER_ID_SUPPORT
    MOCK_METHOD(STATUS, NVRAM_PutCallerIDSettings, (NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetCallerIDSettings, (NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutDUDiagnostics, (NVRAM_DU_DIAGNOSTICS *nvram_du_diag), ());
    MOCK_METHOD(STATUS, NVRAM_GetDUDiagnostics, (NVRAM_DU_DIAGNOSTICS *nvram_du_diag), ());
    MOCK_METHOD(STATUS, NVRAM_PutCardPPVData, (NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetCardPPVData, (NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index), ());
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(STATUS, NVRAM_PutBoxInfo, (NVRAM_BOX_INFO *box_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetBoxInfo, (NVRAM_BOX_INFO *box_info), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutUserMonitoring, (NVRAM_USER_MONITORING_DATA* user_monitoring), ());
    MOCK_METHOD(STATUS, NVRAM_GetUserMonitoring, (NVRAM_USER_MONITORING_DATA* user_monitoring), ());
    MOCK_METHOD(STATUS, NVRAM_PutHomeTSRef, (NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetHomeTSRef, (NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutPinControl, (USHORT nv_index, NVRAM_PIN_CONTROL* entry), ());
    MOCK_METHOD(STATUS, NVRAM_GetPinControl, (USHORT nv_index, NVRAM_PIN_CONTROL* entry), ());
	MOCK_METHOD(STATUS, NVRAM_GetSecondaryPinControlNvIndex, (PIN_CONTROL_ITEM_ID pin_item_id, USHORT *nv_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutSecondaryPinControl, (NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetSecondaryPinControl, (NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index), ());
#ifdef FEATURE_IP_SUPPORT
    MOCK_METHOD(STATUS, NVRAM_PutOCTserverInfo, (NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetOCTserverInfo, (NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index), ());
#endif
#ifdef FEATURE_PLUGGABLE_DEVICE
    MOCK_METHOD(STATUS, NVRAM_SetStorageDevice, (NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetStorageDevice, (NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx), ());
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(STATUS, NVRAM_SetStorageDeviceList, (NVRAM_STORAGE_DEVICE *nv_storage_device_list), ());
    MOCK_METHOD(STATUS, NVRAM_GetStorageDeviceList, (NVRAM_STORAGE_DEVICE *nv_storage_device_list), ());
#else
    MOCK_METHOD(STATUS, NVRAM_SetStorageDeviceList, (NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list), ());
    MOCK_METHOD(STATUS, NVRAM_GetStorageDeviceList, (NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list), ());
#endif
#endif /* FEATURE_PLUGGABLE_DEVICE */
    MOCK_METHOD(STATUS, NVRAM_PutThemeInfo, (NVRAM_THEME_INFO *nv_theme_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetThemeInfo, (NVRAM_THEME_INFO *nv_theme_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutScreenSaverSettings, (NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetScreenSaverSettings, (NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings), ());
#ifdef FEATURE_PLUGGABLE_DEVICE
    MOCK_METHOD(STATUS, NVRAM_PutStorageDeviceControl, (NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control), ());
    MOCK_METHOD(STATUS, NVRAM_GetStorageDeviceControl, (NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control), ());
#endif
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(STATUS, NVRAM_GetFrontEndConfiguration, (USHORT nv_index, NVRAM_FRONTEND_CONFIGURATION *nv_config), ());
    MOCK_METHOD(STATUS, NVRAM_SetFrontEndConfiguration, (USHORT nv_index, NVRAM_FRONTEND_CONFIGURATION *nv_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetNetworkConnectionPath, (USHORT nv_index, NVRAM_NETWORK_CONNECTION_PATH *nv_config), ());
    MOCK_METHOD(STATUS, NVRAM_SetNetworkConnectionPath, (USHORT nv_index, NVRAM_NETWORK_CONNECTION_PATH *nv_config), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutFrontEndType, (NVRAM_FRONT_END_TYPE *nv_front_end_type), ());
    MOCK_METHOD(STATUS, NVRAM_GetFrontEndType, (NVRAM_FRONT_END_TYPE *nv_front_end_type), ());
#ifdef FEATURE_PASSIVE_STANDBY
    MOCK_METHOD(STATUS, NVRAM_PutPassiveStandbySettings, (NVRAM_PSB_SETTINGS *psb_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetPassiveStandbySettings, (NVRAM_PSB_SETTINGS *psb_settings), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutNITPassphrase, (NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetNITPassphrase, (NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutBATPassphrase, (NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetBATPassphrase, (NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index), ());
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(STATUS, NVRAM_PutAutoFavServiceSuppressionList, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc), ());
    MOCK_METHOD(STATUS, NVRAM_GetAutoFavServiceSuppressionList, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc), ());
#else
    MOCK_METHOD(STATUS, NVRAM_PutAutoFavServiceSuppressionList, (NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list), ());
    MOCK_METHOD(STATUS, NVRAM_GetAutoFavServiceSuppressionList, (NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutAutoFavSuppressService, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetAutoFavSuppressService, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx), ());
    MOCK_METHOD(STATUS, NVRAM_PutAutoFavGenreSuppressionList, (NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list), ());
    MOCK_METHOD(STATUS, NVRAM_GetAutoFavGenreSuppressionList, (NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list), ());
#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    MOCK_METHOD(STATUS, NVRAM_PutReturnPathConfiguration, (NVRAM_RETURNPATH_CONFIG *nvram_retpath_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetReturnPathConfiguration, (NVRAM_RETURNPATH_CONFIG *nvram_retpath_config), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutRegionInfo, (NVRAM_REGION_INFO *region_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetRegionInfo, (NVRAM_REGION_INFO *region_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutUserProfileSetting, (NVRAM_USER_PROFILE *user_profile, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetUserProfileSetting, (NVRAM_USER_PROFILE *user_profile, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutStartUpService, (NVRAM_STARTUP_SERVICE *starup_service), ());
    MOCK_METHOD(STATUS, NVRAM_GetStartUpService, (NVRAM_STARTUP_SERVICE *starup_service), ());
    MOCK_METHOD(STATUS, NVRAM_PutMediaControl, (NVRAM_MEDIA_CONTROL *media_control), ());
    MOCK_METHOD(STATUS, NVRAM_GetMediaControl, (NVRAM_MEDIA_CONTROL *media_control), ());
    MOCK_METHOD(STATUS, NVRAM_PutEPGServiceListInfo, (NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetEPGServiceListInfo, (NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index), ());
#ifdef FEATURE_GLOBAL_SEARCH
    MOCK_METHOD(STATUS, NVRAM_PutSearchHistory, (NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetSearchHistory, (NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index), ());
#endif
    MOCK_METHOD(STATUS, NVRAM_PutSubscriptionExpirationInfo, (NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetSubscriptionExpirationInfo, (NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutGirgitEMM, (NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetGirgitEMM, (NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutProfileServiceList, (NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetProfileServiceList, (NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index), ());
	MOCK_METHOD(STATUS, NVRAM_PutAutoFavConfig, (NVRAM_AUTO_FAV_CONFIG *auto_fav_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetAutoFavConfig, (NVRAM_AUTO_FAV_CONFIG *auto_fav_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutWifiInformation, (NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetWifiInformation, (NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutUpnpDeviceSetings, (NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetUpnpDeviceSetings, (NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutBTAdapterDeviceSettings, (NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetBTAdapterDeviceSettings, (NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutPrepaidServiceExpirationInfo, (NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetPrepaidServiceExpirationInfo, (NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetCorruptionInfo, (NVRAM_CORRUPTION_INFO *corruption_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutCorruptionInfo, (NVRAM_CORRUPTION_INFO *corruption_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetGeneralSettingsEx, (NVRAM_GENERAL_SETTINGS_EX *general_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutGeneralSettingsEx, (NVRAM_GENERAL_SETTINGS_EX *general_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetMaptableInfo, (E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info), ());
    MOCK_METHOD(STATUS, NVRAM_SetMaptableInfo, (E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetCUGGroupInfo, (NVRAM_CUG_EPG_INFO *nv_cug_epg_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutCUGGroupInfo, (NVRAM_CUG_EPG_INFO *nv_cug_epg_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutWishListItem, (NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_GetWishListItem, (NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, NVRAM_PutWishList, (NVRAM_WISH_LIST_ITEM *wish_list_item), ());
    MOCK_METHOD(STATUS, NVRAM_GetWishList, (NVRAM_WISH_LIST_ITEM *wish_list_item), ());
    MOCK_METHOD(STATUS, NVRAM_GetServerURL, (NVRAM_SERVER_URL_INFO *url_info, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_PutServerURL, (NVRAM_SERVER_URL_INFO *url_info, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, NVRAM_GetCustomOSDSettings, (NVRAM_CUSTOM_OSD_SETTINGS *osd_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutCustomOSDSettings, (NVRAM_CUSTOM_OSD_SETTINGS *osd_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetAppMenuBlockConfig, (NVRAM_APP_MENU_BLOCK_CONFIG *block_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutAppMenuBlockConfig, (NVRAM_APP_MENU_BLOCK_CONFIG *block_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetPlaybackControlSettings, (NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutPlaybackControlSettings, (NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetSystemSettings, (NVRAM_SYSTEM_SETTINGS *nvram_system_settings), ());
    MOCK_METHOD(STATUS, NVRAM_PutSystemSettings, (NVRAM_SYSTEM_SETTINGS *nvram_system_settings), ());
    MOCK_METHOD(STATUS, NVRAM_GetLNBConnectionConfig, (NVRAM_LNB_CONNECTION_CONFIG *conn_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutLNBConnectionConfig, (NVRAM_LNB_CONNECTION_CONFIG *conn_config), ());
#ifdef FEATURE_EPG_ADS
    MOCK_METHOD(STATUS, NVRAM_GetEpgAdsConfig, (NVRAM_EPG_ADS_CONFIG *epg_ads_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutEpgAdsConfig, (NVRAM_EPG_ADS_CONFIG *epg_ads_config), ());
    MOCK_METHOD(STATUS, NVRAM_GetBootupAdConfig, (NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config), ());
    MOCK_METHOD(STATUS, NVRAM_PutBootupAdConfig, (NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config), ());
#endif
#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
    MOCK_METHOD(STATUS, NVRAM_GetAccountBalanceInfoEx, (NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutAccountBalanceInfoEx, (NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info), ());
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
    MOCK_METHOD(STATUS, NVRAM_GetAccountBalanceInfo, (NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutAccountBalanceInfo, (NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info), ());
#endif /* FEATURE_ACCOUNT_BALANCE */
    MOCK_METHOD(STATUS, NVRAM_PutLowBalanceInfo, (NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetLowBalanceInfo, (NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetCustomServiceList, (NVRAM_CUSTOM_SERVICE *nv_custom_serv), ());
    MOCK_METHOD(STATUS, NVRAM_PutCustomServiceList, (NVRAM_CUSTOM_SERVICE *nv_custom_serv), ());
    MOCK_METHOD(STATUS, NVRAM_GetCustomService, (UBYTE indx, NVRAM_CUSTOM_SERVICE *nv_custom_serv), ());
    MOCK_METHOD(STATUS, NVRAM_PutCustomService, (UBYTE indx, NVRAM_CUSTOM_SERVICE *nv_custom_serv), ());
    MOCK_METHOD(STATUS, NVRAM_GetBoxPurchaseMode, (NVRAM_BOX_PURCHASE_MODE *nv_box_mode), ());
    MOCK_METHOD(STATUS, NVRAM_PutBoxPurchaseMode, (NVRAM_BOX_PURCHASE_MODE *nv_box_mode), ());
    MOCK_METHOD(STATUS, NVRAM_PutSDOSDSafeArea, (NVRAM_SD_OSD_SAFE_AREA *sd_osd_area), ());
    MOCK_METHOD(STATUS, NVRAM_GetSDOSDSafeArea, (NVRAM_SD_OSD_SAFE_AREA *sd_osd_area), ());
#ifdef ENABLE_ADV_REMIND_SUPPORT
    MOCK_METHOD(STATUS, NVRAM_GetReminderAttributes, (NVRAM_REMINDER_ATTRIBUTES *reminder_attributes), ());
    MOCK_METHOD(STATUS, NVRAM_PutReminderAttributes, (NVRAM_REMINDER_ATTRIBUTES *reminder_attributes), ());
#endif /* ENABLE_ADV_REMIND_SUPPORT */
    MOCK_METHOD(STATUS, NVRAM_PutStartUpServiceEx, (NVRAM_STARTUP_SERVICE_EX *startup_service_ex), ());
    MOCK_METHOD(STATUS, NVRAM_GetStartUpServiceEx, (NVRAM_STARTUP_SERVICE_EX *startup_service_ex), ());
	
	/* Mock APIs for STORAGE_API functions */
    MOCK_METHOD(STATUS, STORAGE_API_SetConfigParams, (STORARE_CONFIG_PARAM_MASK storage_config_params, void *value), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetVersionInfo, (NVRAM_HEADER_INFO *prev_nv_hdr, NVRAM_HEADER_INFO *current_nv_hdr), ());
    MOCK_METHOD(STATUS, STORAGE_API_ResetSettings, (NVRAM_RESET_SETTINGS *reset_item_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetResetItemList, (APPLICATION_NV_RESET_LIST** nv_reset_item_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDisasterRecoveryItemList, (LONG* recovery_item, USHORT length), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetGeneralSettings, (NVRAM_GENERAL_SETTINGS* general_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutGeneralSettings, (NVRAM_GENERAL_SETTINGS* general_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetGeneralSettingsEx, (NVRAM_GENERAL_SETTINGS_EX *general_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutGeneralSettingsEx, (NVRAM_GENERAL_SETTINGS_EX *general_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_UpdateGeneralSettingsExSyncFlag, (USHORT mask, BOOLEAN reset), ());
    MOCK_METHOD(STATUS, STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag, (USHORT mask, BOOLEAN reset), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetHDSettings, (NVRAM_HD_SETTINGS *nvram_hd_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutHDSettings, (NVRAM_HD_SETTINGS *nvram_hd_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetActiveUser, (NVRAM_ACTIVE_USER* activeUser), ());
	MOCK_METHOD(STATUS, STORAGE_API_PutActiveUser, (NVRAM_ACTIVE_USER* activeUser), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetXtvGeneralSettings, (NVRAM_XTV_GENERAL_SETTINGS* xtv_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutXtvGeneralSettings, (NVRAM_XTV_GENERAL_SETTINGS* xtv_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDolbyDigitalSettings, (NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDolbyDigitalSettings, (NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutLastTunedChannel, (NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetLastTunedChannel, (NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetEntryPoint, (NVRAM_ENTRY_POINT *entry, USHORT entry_point_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEntryPoint, (NVRAM_ENTRY_POINT *entry, USHORT entry_point_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBlockedChannel, (NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBlockedChannel, (NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBlockedChannelList, (NVRAM_BLOCKED_CHANNEL *blocked), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBlockedChannelList, (NVRAM_BLOCKED_CHANNEL *blocked), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBlockedServiceCategoryList, (NVRAM_SERVICE_CATEGORY *blocked), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBlockedServiceCategoryList, (NVRAM_SERVICE_CATEGORY *blocked), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutFavouriteChannel, (NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetFavouriteChannel, (NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutFavoriteList, (NVRAM_FAVORITE_CHANNEL* fav_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetFavoriteList, (NVRAM_FAVORITE_CHANNEL* fav_list), ());
	MOCK_METHOD(STATUS, STORAGE_API_ApplicationNVRAMRequest, (), ());
    MOCK_METHOD(void, STORAGE_API_InitGlobal, (), ());
    MOCK_METHOD(void, STORAGE_API_ClearApplicationResetList, (), ());
    MOCK_METHOD(STATUS, STORAGE_API_Init, (NVRAM_VERSION *prev_version), ());
    MOCK_METHOD(STATUS, STORAGE_API_InitReturnPathConfiguration, (), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutUser, (NVRAM_USER *user, USHORT idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetUser, (NVRAM_USER *user, USHORT idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBookedProgram, (NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBookedProgram, (NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCurrencyFormat, (NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetCurrencyFormat, (NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEPGBuffer, (NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetEPGBuffer, (NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutLNBConfig, (NVRAM_LNB_CONFIG* entry, USHORT lnb_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetLNBConfig, (NVRAM_LNB_CONFIG* entry, USHORT lnb_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutLNBConnectionConfig, (NVRAM_LNB_CONNECTION_CONFIG *conn_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetLNBConnectionConfig, (NVRAM_LNB_CONNECTION_CONFIG *conn_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNetworkConfig, (NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNetworkConfig, (NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNetworkInfo, (NVRAM_NETWORK_INFO* entry, USHORT network_info_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNetworkInfo, (NVRAM_NETWORK_INFO* entry, USHORT network_info_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutOtherNetworkService, (NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetOtherNetworkService, (NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutOtherNetworkServiceInfo, (NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetOtherNetworkServiceInfo, (NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutScartSettings, (NVRAM_SCART_SETTINGS *scart_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetScartSettings, (NVRAM_SCART_SETTINGS *scart_settings), ());
	MOCK_METHOD(STATUS, STORAGE_API_PutSATCRConfig, (NVRAM_SATCR_CONFIG* entry, USHORT nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSATCRConfig, (NVRAM_SATCR_CONFIG* entry, USHORT nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAudioControl, (NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAudioControl, (NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutIPConfigControl, (NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetIPConfigControl, (NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAutoStandbySettings, (NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAutoStandbySettings, (NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutRemoteConfig, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetRemoteConfig, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutRemoteBookConfigList, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetRemoteBookConfigList, (NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPPCConfigParams, (NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPPCConfigParams, (NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBookedProgramHistory, (NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBookedProgramHistory, (NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBissConfig, (NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBissConfig, (NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBissConfigList, (NVRAM_BISS_CONFIG *nvram_biss_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBissConfigList, (NVRAM_BISS_CONFIG *nvram_biss_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDUCfg, (NVRAM_DU_CFG *nvram_du_cfg), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDUCfg, (NVRAM_DU_CFG *nvram_du_cfg), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCallerIDSettings, (NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetCallerIDSettings, (NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings), ());
    MOCK_METHOD(void, STORAGE_API_ResetBlockedToDefault, (), ());
    MOCK_METHOD(void, STORAGE_API_FavouritesToDefault, (), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDUDiagnostics, (NVRAM_DU_DIAGNOSTICS *nvram_du_diag), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDUDiagnostics, (NVRAM_DU_DIAGNOSTICS *nvram_du_diag), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCardPPVData, (NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_ResetUserMonitoring, (), ());
	MOCK_METHOD(STATUS, STORAGE_API_GetCardPPVData, (NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBoxInfo, (NVRAM_BOX_INFO *box_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBoxInfo, (NVRAM_BOX_INFO *box_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutVersion, (NVRAM_VERSION* version), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetVersion, (NVRAM_VERSION *version), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutUserMonitoring, (NVRAM_USER_MONITORING_DATA* user_monitoring), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetUserMonitoring, (NVRAM_USER_MONITORING_DATA* user_monitoring), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutHomeTSRef, (NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetHomeTSRef, (NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPinControl, (USHORT nv_index, NVRAM_PIN_CONTROL* entry), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPinControl, (USHORT nv_index, NVRAM_PIN_CONTROL* entry), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPinControlNvIndex, (PIN_CONTROL_TYPE pin_item_type, USHORT *nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSecondaryPinControlNvIndex, (PIN_CONTROL_ITEM_ID pin_item_id, USHORT *nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSecondaryPinControl, (NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSecondaryPinControl, (NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutOCTserverInfo, (NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetOCTserverInfo, (NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetStorageDevice, (NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStorageDevice, (NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetStorageDeviceList, (void* nv_storage_device_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStorageDeviceList, (void* nv_storage_device_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutThemeInfo, (NVRAM_THEME_INFO *nv_theme_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetThemeInfo, (NVRAM_THEME_INFO *nv_theme_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutScreenSaverSettings, (NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetScreenSaverSettings, (NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutStorageDeviceControl, (NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStorageDeviceControl, (NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutFrontEndType, (NVRAM_FRONT_END_TYPE *nv_front_end_type), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetFrontEndType, (NVRAM_FRONT_END_TYPE *nv_front_end_type), ());
	MOCK_METHOD(STATUS, STORAGE_API_PutInstallationMode, (NVRAM_INSTALLATION_MODE *installed_mode), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetInstallationMode, (NVRAM_INSTALLATION_MODE *installed_mode), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPassiveStandbySettings, (NVRAM_PSB_SETTINGS *psb_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPassiveStandbySettings, (NVRAM_PSB_SETTINGS *psb_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNITPassphrase, (NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNITPassphrase, (NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBATPassphrase, (NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBATPassphrase, (NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAutoFavServiceSuppressionList, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAutoFavServiceSuppressionList, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAutoFavSuppressService, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAutoFavSuppressService, (NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAutoFavGenreSuppressionList, (NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAutoFavGenreSuppressionList, (NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutReturnPathConfiguration, (NVRAM_RETURNPATH_CONFIG *nvram_retpath_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetReturnPathConfiguration, (NVRAM_RETURNPATH_CONFIG *nvram_retpath_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutRegionInfo, (NVRAM_REGION_INFO *region_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetRegionInfo, (NVRAM_REGION_INFO *region_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutUserProfileSetting, (NVRAM_USER_PROFILE *user_profile, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetUserProfileSetting, (NVRAM_USER_PROFILE *user_profile, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutStartUpService, (NVRAM_STARTUP_SERVICE *starup_service), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStartUpService, (NVRAM_STARTUP_SERVICE *starup_service), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutStartUpServiceEx, (STORAGE_STARTUP_SERVICE_EX *startup_service_ex), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStartUpServiceEx, (STORAGE_STARTUP_SERVICE_EX *startup_service_ex), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutMediaControl, (NVRAM_MEDIA_CONTROL *media_control), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetMediaControl, (NVRAM_MEDIA_CONTROL *media_control), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEPGServiceListInfo, (NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetEPGServiceListInfo, (NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSearchHistory, (NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSearchHistory, (NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSubscriptionExpirationInfo, (NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSubscriptionExpirationInfo, (NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info), ());
#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
    MOCK_METHOD(STATUS, STORAGE_API_PutAccountBalanceInfoEx, (STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAccountBalanceInfoEx, (STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info), ());
#endif
    MOCK_METHOD(STATUS, STORAGE_API_PutAccountBalanceInfo, (NVRAM_ACCOUNT_BALANCE_INFO *balance_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAccountBalanceInfo, (NVRAM_ACCOUNT_BALANCE_INFO *balance_info), ());
#endif
    MOCK_METHOD(STATUS, STORAGE_API_PutLowBalanceInfo, (NVRAM_LOW_BALANCE_INFO *low_balance_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetLowBalanceInfo, (NVRAM_LOW_BALANCE_INFO *low_balance_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutReminderAttributes, (STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetReminderAttributes, (STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutGirgitEMM, (NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetGirgitEMM, (NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutProfileServiceList, (NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetProfileServiceList, (NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAutoFavConfig, (NVRAM_AUTO_FAV_CONFIG *auto_fav_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAutoFavConfig, (NVRAM_AUTO_FAV_CONFIG *auto_fav_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutWifiInformation, (NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetWifiInformation, (NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutUpnpDeviceSetings, (NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetUpnpDeviceSetings, (NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings), ());
	MOCK_METHOD(STATUS, STORAGE_API_PutBTAdapterDeviceSettings, (NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBTAdapterDeviceSettings, (NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPrepaidServiceExpirationInfo, (NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetCUGGroupInfo, (NVRAM_CUG_EPG_INFO* nv_cug_epg_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCUGGroupInfo, (NVRAM_CUG_EPG_INFO* nv_cug_epg_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPrepaidServiceExpirationInfo, (NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetCorruptionInfo, (NVRAM_CORRUPTION_INFO *corruption_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCorruptionInfo, (NVRAM_CORRUPTION_INFO *corruption_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_InitializeBookedProgramDataToDefault, (NVRAM_BOOKED_PROGRAM *booked_program), ());
    MOCK_METHOD(STATUS, STORAGE_API_ResetBookedEventFromPPVHistory, (XPROGHANDLE program_handle), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetLNBConfigEx, (USHORT ts_index, LNB_CONFIG_EX *lnb, USHORT orbital_position, UBYTE west_east_flag, UBYTE diseqc_port_mapped, USHORT satcr_no), ());
    MOCK_METHOD(void, STORAGE_API_ResetFavouritesToDefault, (), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNvHeaderInfo, (NVRAM_HEADER_INFO *hdr), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNvHeaderInfo, (NVRAM_HEADER_INFO *hdr), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetAudioControl, (NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index), ());
    MOCK_METHOD(void, STORAGE_API_Recover, (), ());
    MOCK_METHOD(void, STORAGE_API_CompleteNvramBootupProcess, (), ());
    MOCK_METHOD(void, STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore, (), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetAudioOutputPreference, (STORAGE_DIGITAL_AUDIO_DEVICE audio_device, UBYTE audio_preference), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetAudioOutputDelay, (STORAGE_DIGITAL_AUDIO_DEVICE audio_device, USHORT delay), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDolbyDecoderSupport, (STORAGE_DIGITAL_AUDIO_DEVICE audio_device, BOOLEAN *dd_decoder_present, DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support, OPMODE_SUPPORT *op_mode_switching), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetWishList, (NVRAM_WISH_LIST_ITEM* wish_list_item), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutWishList, (NVRAM_WISH_LIST_ITEM* wish_list_item), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutWishListItem, (NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetWishListItem, (NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetFrontEndConfiguration, (USHORT count, NVRAM_FRONTEND_CONFIGURATION *nv_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetFrontEndConfiguration, (USHORT count, NVRAM_FRONTEND_CONFIGURATION *nv_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNetworkConnectionPath, (NVRAM_NETWORK_CONNECTION_PATH *nv_config, USHORT nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetNetworkConnectionPath, (NVRAM_NETWORK_CONNECTION_PATH *nv_config, USHORT nv_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutServerURL, (NVRAM_SERVER_URL_INFO *nv_url_info, USHORT client_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetServerURL, (NVRAM_SERVER_URL_INFO *nv_url_info, USHORT client_index), ());
#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    MOCK_METHOD(STATUS, STORAGE_API_GetQrcodeURL, (NVRAM_QRCODE_URL_INFO *nv_url_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutQrcodeURL, (NVRAM_QRCODE_URL_INFO *nv_url_info), ());
#endif
    MOCK_METHOD(STATUS, STORAGE_API_GetCustomOSDSettings, (NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCustomOSDSettings, (NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAppMenuBlockConfig, (NVRAM_APP_MENU_BLOCK_CONFIG *block_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAppMenuBlockConfig, (NVRAM_APP_MENU_BLOCK_CONFIG *block_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetActiveVideoOutputPorts, (NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetActiveVideoOutputPorts, (NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPlaybackControlSettings, (NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPlaybackControlSettings, (NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSystemSettings, (NVRAM_SYSTEM_SETTINGS *nvram_system_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSystemSettings, (NVRAM_SYSTEM_SETTINGS *nvram_system_settings), ());
#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
    MOCK_METHOD(STATUS, STORAGE_API_GetPVRToDVRLITEMapperBit, (BOOLEAN *bit_value), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetPVRToDVRLITEMapperBit, (), ());
#endif
    MOCK_METHOD(STATUS, STORAGE_API_GetCustomServiceList, (CUSTOM_SERVICE *custom_serv), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCustomServiceList, (CUSTOM_SERVICE *custom_serv), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetBoxPurchaseMode, (UBYTE *box_mode), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutBoxPurchaseMode, (UBYTE box_mode), ());
#ifdef FEATURE_HDMI_CEC_SUPPORT
    MOCK_METHOD(STATUS, STORAGE_API_GetHDMICECSettings, (STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutHDMICECSettings, (const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings), ());
#endif
#ifdef FEATURE_TIME_BASED_BLOCK
    MOCK_METHOD(STATUS, STORAGE_API_GetTimeBasedBlockConfig, (STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, USHORT slot_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutTimeBasedBlockConfig, (STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, USHORT slot_index), ());
#endif
    MOCK_METHOD(FFS_ERROR, STORAGE_API_GetFileSize, (ULONG file_id, ULONG* file_size), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_GetFileInfo, (UBYTE *file_name, ULONG *file_id, ULONG *file_size), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_ReadFile, (ULONG file_id, ULONG offset, UBYTE *data, ULONG* size), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_WriteFile, (ULONG file_id, ULONG offset, UBYTE *data, ULONG size), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_GetFile, (UBYTE *file_name, OPEN_MODE file_open_mode, ULONG file_size, BOOLEAN create, ULONG* file_id), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_GetFileData, (UBYTE *file_name, ULONG* size, UBYTE** data), ());
	MOCK_METHOD(FFS_ERROR, STORAGE_API_DeleteFile, (UBYTE* file_name), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_CloseFile, (ULONG file_id), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_CreateDirectory, (UBYTE *directory_name), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_DeleteDirectory, (UBYTE *directory_name), ());
    MOCK_METHOD(ULONG, STORAGE_API_GetNumOfFiles, (UBYTE *directory_name), ());
    MOCK_METHOD(FFS_ERROR, STORAGE_API_GetFileNames, (UBYTE *directory_name, FFS_ACTIVE_FILES_INFO *active_file_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetEpgAdsConfig, (STORAGE_EPG_ADS_CONFIG *epg_ads_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEpgAdsConfig, (STORAGE_EPG_ADS_CONFIG *epg_ads_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutUnifiedContentIdentifier, (NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id, USHORT slot_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetUnifiedContentIdentifier, (NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id, USHORT slot_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSDOSDSafeArea, (STORAGE_SD_OSD_SAFE_AREA *osd_area), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSDOSDSafeArea, (STORAGE_SD_OSD_SAFE_AREA *osd_area), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPPVConfiguration, (STORAGE_PPV_CONFIGURATION *ppv_config), ());
    MOCK_METHOD(STATUS, STORAGE_API_SetPPVConfiguration, (STORAGE_PPV_CONFIGURATION *ppv_config), ());
#ifdef FEATURE_SKIPPED_SERVICE
    MOCK_METHOD(STATUS, STORAGE_API_GetSkippedChannelList, (SKIPPED_CHANNEL *skipped_channel_list), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSkippedChannelList, (const SKIPPED_CHANNEL *skipped_channel_list), ());
#endif
    MOCK_METHOD(STATUS, STORAGE_API_GetDynamicFontDownlaodCfg, (STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDynamicFontDownlaodCfg, (STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutCriticalError, (CRITICAL_ERROR *critical_error_msg, USHORT slot_index), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetCriticalError, (CRITICAL_ERROR *critical_error_msg, USHORT slot_index), ());
#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
    MOCK_METHOD(STATUS, STORAGE_API_PutMediaServerSettings, (MEDIASERVER_SETTINGS* mediaserver_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetMediaServerSettings, (MEDIASERVER_SETTINGS* mediaserver_settings), ());
#endif
    MOCK_METHOD(STATUS, STORAGE_API_GetEEDIDConfig, (STORAGE_EDID_CONFIG *edid_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEEDIDConfig, (STORAGE_EDID_CONFIG *edid_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetWishListEx, (NVRAM_WISH_LIST_EX_ITEM* wish_list_item), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutWishListEx, (NVRAM_WISH_LIST_EX_ITEM* wish_list_item), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutWishListExItem, (NVRAM_WISH_LIST_EX_ITEM *wish_list_item, USHORT nv_idx), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetWishListExItem, (NVRAM_WISH_LIST_EX_ITEM *wish_list_item, USHORT nv_idx), ());
    MOCK_METHOD(UBYTE, STORAGE_API_CheckSum, (const void *data, USHORT len), ());
    MOCK_METHOD(STATUS, STORAGE_API_NvFETypesToFEArray, (NVRAM_FRONT_END_TYPE nv_front_end_type, ULONG *front_end_types, USHORT *num_of_front_end), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetEPGPrefLangSettings, (STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEPGPrefLangSettings, (STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutStartUpServiceRef, (SERVICE_REF *default_service), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStartUpServiceRef, (SERVICE_REF *default_service), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutStartUpServRefEnableStatus, (UBYTE is_startup_serv_ref_enabled), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetStartUpServRefEnableStatus, (UBYTE *is_startup_serv_ref_enabled), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetODUReprogramInfo, (STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutODUReprogramInfo, (STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPbitDCVideoMode, (UBYTE video_mode), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPbitDCVideoMode, (UBYTE *video_mode), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPrimeTimeFeatureStatus, (UBYTE *enable_status), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPrimeTimeFeatureStatus, (UBYTE enable_status), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPIPAutoLaunchStatus, (UBYTE *enable_status), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPIPAutoLaunchStatus, (UBYTE enable_status), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetParentalSettings, (STORAGE_PARENTAL_SETTINGS *parental_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutParentalSettings, (STORAGE_PARENTAL_SETTINGS *parental_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetSatCRExtendedSettings, (STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutSATCRExtendedSettings, (STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetRecommendationSettings, (STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutRecommendationSettings, (STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetEULASettings, (USHORT nvram_index, STORAGE_EULA_SETTINGS *eula_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutEULASettings, (USHORT nvram_index, STORAGE_EULA_SETTINGS *eula_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetMOCASettings, (STORAGE_MOCA_SETTINGS *moca_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutMOCASettings, (STORAGE_MOCA_SETTINGS *moca_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNUANCESettings, (STORAGE_NUANCE_SETTINGS *nuance_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNUANCESettings, (STORAGE_NUANCE_SETTINGS *nuance_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetAdultFilterSettings, (STORAGE_ADULT_FILTER_SETTINGS* filter_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutAdultFilterSettings, (STORAGE_ADULT_FILTER_SETTINGS* filter_settings), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetHouseholdInfo, (STORAGE_HOUSEHOLD_INFO* domain_id), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutHouseHoldInfo, (STORAGE_HOUSEHOLD_INFO* domain_id), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutIpcSwImageInfo, (STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetIpcSwImageInfo, (STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutWifiAPConfigParams, (STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetWifiAPConfigParams, (STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params), ());
    MOCK_METHOD(BOOLEAN, STORAGE_API_IsItemMarkedForRecovery, (UBYTE tag), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetLocalPVRInfo, (UBYTE *is_local_pvr_enabled), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutLocalPVRInfo, (UBYTE is_local_pvr_enabled), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDAIInfo, (NVRAM_DAI_INFO* dai_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDAIInfo, (NVRAM_DAI_INFO* dai_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetOAuthInfo, (STORAGE_OAUTH_INFO *oauth_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutOAuthInfo, (STORAGE_OAUTH_INFO *oauth_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetRTNInfo, (STORAGE_RTN_INFO *rtn_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutRTNInfo, (STORAGE_RTN_INFO *oauth_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDCSSStatusInfo, (STORAGE_DCSS_LNB_INFO *dcss_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetDCSSStatusInfo, (STORAGE_DCSS_LNB_INFO *dcss_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetOnScreenLangEnable, (UBYTE *lang_enable), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutOnScreenLangEnable, (UBYTE lang_enable), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPeriodicRebootInfo, (STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPeriodicRebootInfo, (STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNoSignalDescData, (STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNoSignalDescData, (STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetChannelSegmentationInfo, (STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutChannelSegmentationInfo, (STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info), ());

    /* Mock APIs for PAIT Transponder List Version Info and Entry Point Reset */
    MOCK_METHOD(STATUS, STORAGE_API_GetPAITTransponderListVersionInfo, (STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPAITTransponderListVersionInfo, (STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info), ());

    /* Mock APIs for STORAGECONFIG functions */
    MOCK_METHOD(STATUS, STORAGECONFIG_GetUserConfig, (USHORT client_index, NVRAM_USER *nv_user), ());
    
};

#endif /* STORAGE_UTIL_MOCK_HEADER */
