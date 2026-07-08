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
 * storage_utilCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for storage_util API's. it uses Unique class object to handle C to CPP call transition.
 */

#include "storage_utilCommonMock.h"

extern "C" {

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NVRAM_InitGlobal()
{
    GetInstance<storage_utilCommonMock>().NVRAM_InitGlobal();
}

STATUS NVRAM_NvRamInit()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_NvRamInit());
}

USHORT NVRAM_GetNvSize()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNvSize());
}

USHORT NVRAM_GetCodeSize()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCodeSize());
}

BOOLEAN NVRAM_CheckForTLV()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_CheckForTLV());
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
const UBYTE* NVRAM_GetHardcodedTLVSign()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetHardcodedTLVSign());
}
#endif

STATUS NVRAM_CreateHeaderByItemID(E_NVRAM_ITEM_ID item_id, TABLE_HEADER_T *hdr)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_CreateHeaderByItemID(item_id, hdr));
}

STATUS NVRAM_GetCodeDescptorByItemID(E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC **nv_desc)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCodeDescptorByItemID(item_id, nv_desc));
}

STATUS NVRAM_GetDescriptorByItemID(E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC *nvram_descriptor)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetDescriptorByItemID(item_id, nvram_descriptor));
}

STATUS NVRAM_SetWrongInuseInHeaderInfo()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetWrongInuseInHeaderInfo());
}

STATUS NVRAM_CreateAndVerifyMapTable(USHORT nv_size, BOOLEAN *hdr_corrupted, BOOLEAN *data_size_invalid)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_CreateAndVerifyMapTable(nv_size, hdr_corrupted, data_size_invalid));
}

BOOLEAN NVRAM_IsItemAvailable(E_NVRAM_ITEM_ID item_id)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_IsItemAvailable(item_id));
}

#else /* ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT*/

STATUS NVRAM_ApplicationNVRAMRequest()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_ApplicationNVRAMRequest());
}

STATUS NVRAM_NvRamInit(NVRAM_VERSION *prev_version)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_NvRamInit(prev_version));
}

STATUS NVRAM_InitaliseAndGetLength(USHORT *size)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_InitaliseAndGetLength(size));
}

STATUS NVRAM_InitializeItemOrder()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_InitializeItemOrder());
}

STATUS NVRAM_InitializeDefaultValuesInBuffer(USHORT itemID, USHORT client_index, UBYTE* newbuffer, ULONG *offset)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_InitializeDefaultValuesInBuffer(itemID, client_index, newbuffer, offset));
}

STATUS NVRAM_SetWrongInuseInVersion()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetWrongInuseInVersion());
}

#ifdef FEATURE_EPGE_NVRAM_MAPPER
USHORT NVRAM_GetOldEPGEAreaNVRAMSize()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetOldEPGEAreaNVRAMSize());
}
#endif

STATUS NVRAM_GetDescriptorByItemID(NVRAM_ITEM_ID item_id, NVRAM_ITEM_DESCR *nvram_descriptor)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetDescriptorByItemID(item_id, nvram_descriptor));
}

#ifdef EPGE_DEBUG_NVRAM
STATUS NVRAM_PrintNVRAMDescriptors(NVRAM_ITEM_DESCR *nvram_descriptors)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PrintNVRAMDescriptors(nvram_descriptors));
}
#endif
#endif /* !FEATURE_EPGE_NVRAM_TLV_FORMAT */

void NVRAM_UpdateNvramSize(USHORT nv_size)
{
    GetInstance<storage_utilCommonMock>().NVRAM_UpdateNvramSize(nv_size);
}

STATUS NVRAM_GetTlvVersionInfo(NVRAM_HEADER_INFO *nv_hdr_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetTlvVersionInfo(nv_hdr_info));
}

#ifdef EPGE_DEBUG_NVRAM
STATUS NVRAM_DoNVRAMDump(USHORT size)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_DoNVRAMDump(size));
}
#endif

BOOLEAN NVRAM_IsFirstTimeBoot()
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_IsFirstTimeBoot());
}

void NVRAM_CompleteNvramBootupProcess()
{
    GetInstance<storage_utilCommonMock>().NVRAM_CompleteNvramBootupProcess();
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_PutNvHeaderInfo(NVRAM_HEADER_INFO *hdr)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutNvHeaderInfo(hdr));
}

STATUS NVRAM_GetNvHeaderInfo(NVRAM_HEADER_INFO *hdr)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNvHeaderInfo(hdr));
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
STATUS NVRAM_GetNvLegacyHeaderInfo(NVRAM_HEADER_INFO *hdr)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNvLegacyHeaderInfo(hdr));
}
#endif
#else
STATUS NVRAM_PutVersion(NVRAM_VERSION* version)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutVersion(version));
}

STATUS NVRAM_GetVersion(NVRAM_VERSION *version)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetVersion(version));
}
#endif

STATUS NVRAM_PutGeneralSettings(NVRAM_GENERAL_SETTINGS *general_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutGeneralSettings(general_settings));
}

STATUS NVRAM_GetGeneralSettings(NVRAM_GENERAL_SETTINGS *general_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetGeneralSettings(general_settings));
}

STATUS NVRAM_PutActiveUser(NVRAM_ACTIVE_USER* activeUser)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutActiveUser(activeUser));
}

STATUS NVRAM_GetActiveUser(NVRAM_ACTIVE_USER* activeUser)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetActiveUser(activeUser));
}

STATUS NVRAM_PutXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutXtvGeneralSettings(xtv_settings));
}

STATUS NVRAM_GetXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetXtvGeneralSettings(xtv_settings));
}

STATUS NVRAM_PutDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutDolbyDigitalSettings(dolby_digital_settings, nvram_index));
}

STATUS NVRAM_GetDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetDolbyDigitalSettings(dolby_digital_settings, nvram_index));
}

STATUS NVRAM_PutLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutLastTunedChannel(last_tuned_channel));
}

STATUS NVRAM_GetLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetLastTunedChannel(last_tuned_channel));
}

STATUS NVRAM_PutEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutEntryPoint(entry, entry_point_index));
}

STATUS NVRAM_GetEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetEntryPoint(entry, entry_point_index));
}

STATUS NVRAM_PutBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBlockedChannel(blocked, blocked_chan_index));
}

STATUS NVRAM_GetBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBlockedChannel(blocked, blocked_chan_index));
}

STATUS NVRAM_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBlockedChannelList(blocked));
}

STATUS NVRAM_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBlockedChannelList(blocked));
}

STATUS NVRAM_PutFavouriteChannel(NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutFavouriteChannel(fav_chanl, nv_idx));
}

STATUS NVRAM_GetFavouriteChannel(NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetFavouriteChannel(fav_chanl, nv_idx));
}

STATUS NVRAM_PutFavoriteList(NVRAM_FAVORITE_CHANNEL* fav_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutFavoriteList(fav_list));
}

STATUS NVRAM_GetFavoriteList(NVRAM_FAVORITE_CHANNEL* fav_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetFavoriteList(fav_list));
}

STATUS NVRAM_PutUser(NVRAM_USER *user, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutUser(user, idx));
}

STATUS NVRAM_GetUser(NVRAM_USER *user, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetUser(user, idx));
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS NVRAM_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBookedProgram(booked, nvram_index));
}

STATUS NVRAM_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBookedProgram(booked, nvram_index));
}
#endif

STATUS NVRAM_PutCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCurrencyFormat(currency_format, currency_index));
}

STATUS NVRAM_GetCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCurrencyFormat(currency_format, currency_index));
}

STATUS NVRAM_PutEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutEPGBuffer(epg_buffer, epg_buffer_index));
}

STATUS NVRAM_GetEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetEPGBuffer(epg_buffer, epg_buffer_index));
}

STATUS NVRAM_PutLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutLNBConfig(entry, lnb_index));
}

STATUS NVRAM_GetLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetLNBConfig(entry, lnb_index));
}

STATUS NVRAM_PutNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutNetworkConfig(entry, network_cfg_index));
}

STATUS NVRAM_GetNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNetworkConfig(entry, network_cfg_index));
}

STATUS NVRAM_PutNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutNetworkInfo(entry, network_info_index));
}

STATUS NVRAM_GetNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNetworkInfo(entry, network_info_index));
}

STATUS NVRAM_PutOtherNetworkService(NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutOtherNetworkService(serv_info, nv_idx));
}

STATUS NVRAM_GetOtherNetworkService(NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetOtherNetworkService(serv_info, nv_idx));
}

STATUS NVRAM_PutOtherNetworkServiceInfo(NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutOtherNetworkServiceInfo(serv_info));
}

STATUS NVRAM_GetOtherNetworkServiceInfo(NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetOtherNetworkServiceInfo(serv_info));
}

STATUS NVRAM_PutScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutScartSettings(scart_settings));
}

STATUS NVRAM_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetScartSettings(scart_settings));
}

#ifdef FEATURE_HDSUPPORT
STATUS NVRAM_PutHDSettings(NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutHDSettings(nvram_hd_settings));
}

STATUS NVRAM_GetHDSettings(NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetHDSettings(nvram_hd_settings));
}

STATUS NVRAM_GetActiveVideoOutputPorts(NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetActiveVideoOutputPorts(video_ports));
}

STATUS NVRAM_SetActiveVideoOutputPorts(NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetActiveVideoOutputPorts(video_ports));
}

STATUS NVRAM_PutPbitDCVideoMode(NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutPbitDCVideoMode(video_mode));
}

STATUS NVRAM_GetPbitDCVideoMode(NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPbitDCVideoMode(video_mode));
}
#endif

STATUS NVRAM_PutSATCRConfig(NVRAM_SATCR_CONFIG* entry, USHORT nv_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutSATCRConfig(entry, nv_index));
}

STATUS NVRAM_GetSATCRConfig(NVRAM_SATCR_CONFIG* entry, USHORT nv_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSATCRConfig(entry, nv_index));
}

STATUS NVRAM_SetAudioControl(NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetAudioControl(nvram_audio_control, nvram_index));
}

STATUS NVRAM_GetAudioControl(NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAudioControl(nvram_audio_control, nvram_index));
}

STATUS NVRAM_PutIPConfigControl(NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutIPConfigControl(nvram_ip_config, nvram_index));
}

STATUS NVRAM_GetIPConfigControl(NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetIPConfigControl(nvram_ip_config, nvram_index));
}

#ifdef FEATURE_AUTO_STANDBY
STATUS NVRAM_PutAutoStandbySettings(NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAutoStandbySettings(nvram_auto_standby_settings));
}

STATUS NVRAM_GetAutoStandbySettings(NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAutoStandbySettings(nvram_auto_standby_settings));
}
#endif

STATUS NVRAM_PutRemoteConfig(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutRemoteConfig(nv_remote_config, nv_idx));
}

STATUS NVRAM_GetRemoteConfig(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetRemoteConfig(nv_remote_config, nv_idx));
}

STATUS NVRAM_PutRemoteBookConfigList(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutRemoteBookConfigList(nv_remote_config));
}

STATUS NVRAM_GetRemoteBookConfigList(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetRemoteBookConfigList(nv_remote_config));
}

STATUS NVRAM_PutPPCConfigParams(NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutPPCConfigParams(nvram_ppc_config_params));
}

STATUS NVRAM_GetPPCConfigParams(NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPPCConfigParams(nvram_ppc_config_params));
}

STATUS NVRAM_PutBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY*booked, USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBookedProgramHistory(booked, ppv_history_index, dvb_event_ref));
}

STATUS NVRAM_GetBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY*booked, USHORT ppv_history_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBookedProgramHistory(booked, ppv_history_index));
}

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
STATUS NVRAM_GetPVRBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPVRBookedProgramHistory(booked, ppv_history_index));
}
#endif

STATUS NVRAM_PutBissConfig(NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBissConfig(nvram_biss_config, nv_idx));
}

STATUS NVRAM_GetBissConfig(NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBissConfig(nvram_biss_config, nv_idx));
}

STATUS NVRAM_PutBissConfigList(NVRAM_BISS_CONFIG *nvram_biss_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBissConfigList(nvram_biss_config));
}

STATUS NVRAM_GetBissConfigList(NVRAM_BISS_CONFIG *nvram_biss_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBissConfigList(nvram_biss_config));
}

STATUS NVRAM_PutDUCfg(NVRAM_DU_CFG *nvram_du_cfg)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutDUCfg(nvram_du_cfg));
}

STATUS NVRAM_GetDUCfg(NVRAM_DU_CFG *nvram_du_cfg)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetDUCfg(nvram_du_cfg));
}

#ifdef FEATURE_CALLER_ID_SUPPORT
STATUS NVRAM_PutCallerIDSettings(NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCallerIDSettings(nvram_caller_id_settings));
}

STATUS NVRAM_GetCallerIDSettings(NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCallerIDSettings(nvram_caller_id_settings));
}
#endif

STATUS NVRAM_PutDUDiagnostics(NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutDUDiagnostics(nvram_du_diag));
}

STATUS NVRAM_GetDUDiagnostics(NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetDUDiagnostics(nvram_du_diag));
}

STATUS NVRAM_PutCardPPVData(NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCardPPVData(nvram_card_ppv_data, slot_index));
}

STATUS NVRAM_GetCardPPVData(NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCardPPVData(nvram_card_ppv_data, slot_index));
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_PutBoxInfo(NVRAM_BOX_INFO *box_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBoxInfo(box_info));
}

STATUS NVRAM_GetBoxInfo(NVRAM_BOX_INFO *box_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBoxInfo(box_info));
}
#endif

STATUS NVRAM_PutUserMonitoring(NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutUserMonitoring(user_monitoring));
}

STATUS NVRAM_GetUserMonitoring(NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetUserMonitoring(user_monitoring));
}

STATUS NVRAM_PutHomeTSRef(NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutHomeTSRef(nvram_ts_ref, nvram_index));
}

STATUS NVRAM_GetHomeTSRef(NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetHomeTSRef(nvram_ts_ref, nvram_index));
}

STATUS NVRAM_PutPinControl(USHORT nv_index, NVRAM_PIN_CONTROL* entry)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutPinControl(nv_index, entry));
}

STATUS NVRAM_GetPinControl(USHORT nv_index, NVRAM_PIN_CONTROL* entry)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPinControl(nv_index, entry));
}

STATUS NVRAM_GetSecondaryPinControlNvIndex(PIN_CONTROL_ITEM_ID pin_item_id, USHORT *nv_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSecondaryPinControlNvIndex(pin_item_id, nv_index));
}

STATUS NVRAM_PutSecondaryPinControl(NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutSecondaryPinControl(nv_secondary_pin_control, nvram_index));
}

STATUS NVRAM_GetSecondaryPinControl(NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSecondaryPinControl(nv_secondary_pin_control, nvram_index));
}

#ifdef FEATURE_IP_SUPPORT
STATUS NVRAM_PutOCTserverInfo(NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutOCTserverInfo(serverInfo, nvram_index));
}

STATUS NVRAM_GetOCTserverInfo(NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetOCTserverInfo(serverInfo, nvram_index));
}
#endif

#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_SetStorageDevice(NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetStorageDevice(nv_storage_device, idx));
}

STATUS NVRAM_GetStorageDevice(NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetStorageDevice(nv_storage_device, idx));
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_SetStorageDeviceList(NVRAM_STORAGE_DEVICE *nv_storage_device_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetStorageDeviceList(nv_storage_device_list));
}

STATUS NVRAM_GetStorageDeviceList(NVRAM_STORAGE_DEVICE *nv_storage_device_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetStorageDeviceList(nv_storage_device_list));
}
#else
STATUS NVRAM_SetStorageDeviceList(NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetStorageDeviceList(nv_storage_device_list));
}

STATUS NVRAM_GetStorageDeviceList(NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetStorageDeviceList(nv_storage_device_list));
}
#endif
#endif /* FEATURE_PLUGGABLE_DEVICE */

STATUS NVRAM_PutThemeInfo(NVRAM_THEME_INFO *nv_theme_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutThemeInfo(nv_theme_info));
}

STATUS NVRAM_GetThemeInfo(NVRAM_THEME_INFO *nv_theme_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetThemeInfo(nv_theme_info));
}

STATUS NVRAM_PutScreenSaverSettings(NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutScreenSaverSettings(nv_scr_saver_settings));
}

STATUS NVRAM_GetScreenSaverSettings(NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetScreenSaverSettings(nv_scr_saver_settings));
}

#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_PutStorageDeviceControl(NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutStorageDeviceControl(nv_storage_device_control));
}

STATUS NVRAM_GetStorageDeviceControl(NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetStorageDeviceControl(nv_storage_device_control));
}
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_GetFrontEndConfiguration(USHORT nv_index, NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetFrontEndConfiguration(nv_index, nv_config));
}

STATUS NVRAM_SetFrontEndConfiguration(USHORT nv_index, NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetFrontEndConfiguration(nv_index, nv_config));
}

STATUS NVRAM_GetNetworkConnectionPath(USHORT nv_index, NVRAM_NETWORK_CONNECTION_PATH *nv_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNetworkConnectionPath(nv_index, nv_config));
}

STATUS NVRAM_SetNetworkConnectionPath(USHORT nv_index, NVRAM_NETWORK_CONNECTION_PATH *nv_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetNetworkConnectionPath(nv_index, nv_config));
}
#endif

STATUS NVRAM_PutFrontEndType(NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutFrontEndType(nv_front_end_type));
}

STATUS NVRAM_GetFrontEndType(NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetFrontEndType(nv_front_end_type));
}

#ifdef FEATURE_PASSIVE_STANDBY
STATUS NVRAM_PutPassiveStandbySettings(NVRAM_PSB_SETTINGS *psb_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutPassiveStandbySettings(psb_settings));
}

STATUS NVRAM_GetPassiveStandbySettings(NVRAM_PSB_SETTINGS *psb_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPassiveStandbySettings(psb_settings));
}
#endif

STATUS NVRAM_PutNITPassphrase(NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutNITPassphrase(nit_passphrase, nvram_index));
}

STATUS NVRAM_GetNITPassphrase(NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetNITPassphrase(nit_passphrase, nvram_index));
}

STATUS NVRAM_PutBATPassphrase(NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBATPassphrase(bat_passphrase, nvram_index));
}

STATUS NVRAM_GetBATPassphrase(NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBATPassphrase(bat_passphrase, nvram_index));
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_PutAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAutoFavServiceSuppressionList(suppressed_svc));
}

STATUS NVRAM_GetAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAutoFavServiceSuppressionList(suppressed_svc));
}
#else
STATUS NVRAM_PutAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAutoFavServiceSuppressionList(suppressed_svc_list));
}

STATUS NVRAM_GetAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAutoFavServiceSuppressionList(suppressed_svc_list));
}
#endif

STATUS NVRAM_PutAutoFavSuppressService(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAutoFavSuppressService(suppressed_svc, idx));
}

STATUS NVRAM_GetAutoFavSuppressService(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAutoFavSuppressService(suppressed_svc, idx));
}

STATUS NVRAM_PutAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAutoFavGenreSuppressionList(suppressed_genre_list));
}

STATUS NVRAM_GetAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAutoFavGenreSuppressionList(suppressed_genre_list));
}

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS NVRAM_PutReturnPathConfiguration(NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutReturnPathConfiguration(nvram_retpath_config));
}

STATUS NVRAM_GetReturnPathConfiguration(NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetReturnPathConfiguration(nvram_retpath_config));
}
#endif

STATUS NVRAM_PutRegionInfo(NVRAM_REGION_INFO *region_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutRegionInfo(region_info));
}

STATUS NVRAM_GetRegionInfo(NVRAM_REGION_INFO *region_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetRegionInfo(region_info));
}

STATUS NVRAM_PutUserProfileSetting(NVRAM_USER_PROFILE *user_profile, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutUserProfileSetting(user_profile, nvram_index));
}

STATUS NVRAM_GetUserProfileSetting(NVRAM_USER_PROFILE *user_profile, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetUserProfileSetting(user_profile, nvram_index));
}

STATUS NVRAM_PutStartUpService(NVRAM_STARTUP_SERVICE *starup_service)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutStartUpService(starup_service));
}

STATUS NVRAM_GetStartUpService(NVRAM_STARTUP_SERVICE *starup_service)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetStartUpService(starup_service));
}

STATUS NVRAM_PutMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutMediaControl(media_control));
}

STATUS NVRAM_GetMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetMediaControl(media_control));
}

STATUS NVRAM_PutEPGServiceListInfo(NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutEPGServiceListInfo(entry, nv_index));
}

STATUS NVRAM_GetEPGServiceListInfo(NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetEPGServiceListInfo(entry, nv_index));
}

#ifdef FEATURE_GLOBAL_SEARCH
STATUS NVRAM_PutSearchHistory(NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutSearchHistory(search_history, nvram_index));
}

STATUS NVRAM_GetSearchHistory(NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSearchHistory(search_history, nvram_index));
}
#endif

STATUS NVRAM_PutSubscriptionExpirationInfo(NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutSubscriptionExpirationInfo(exp_info));
}

STATUS NVRAM_GetSubscriptionExpirationInfo(NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSubscriptionExpirationInfo(exp_info));
}

STATUS NVRAM_PutGirgitEMM(NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutGirgitEMM(nvram_girgit_emm, nvram_index));
}

STATUS NVRAM_GetGirgitEMM(NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetGirgitEMM(nvram_girgit_emm, nvram_index));
}

STATUS NVRAM_PutProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutProfileServiceList(profile_service_list, nvram_index));
}

STATUS NVRAM_GetProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetProfileServiceList(profile_service_list, nvram_index));
}

STATUS NVRAM_PutAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAutoFavConfig(auto_fav_config));
}

STATUS NVRAM_GetAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAutoFavConfig(auto_fav_config));
}

STATUS NVRAM_PutWifiInformation(NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutWifiInformation(wifi_info, nvram_index));
}

STATUS NVRAM_GetWifiInformation(NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetWifiInformation(wifi_info, nvram_index));
}

STATUS NVRAM_PutUpnpDeviceSetings(NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutUpnpDeviceSetings(nvram_upnp_settings));
}

STATUS NVRAM_GetUpnpDeviceSetings(NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetUpnpDeviceSetings(nvram_upnp_settings));
}

STATUS NVRAM_PutBTAdapterDeviceSettings(NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBTAdapterDeviceSettings(nvram_bt_adapter_device_settings));
}

STATUS NVRAM_GetBTAdapterDeviceSettings(NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBTAdapterDeviceSettings(nvram_bt_adapter_device_settings));
}

STATUS NVRAM_PutPrepaidServiceExpirationInfo(NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutPrepaidServiceExpirationInfo(exp_info));
}

STATUS NVRAM_GetPrepaidServiceExpirationInfo(NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPrepaidServiceExpirationInfo(exp_info));
}

STATUS NVRAM_GetCorruptionInfo(NVRAM_CORRUPTION_INFO *corruption_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCorruptionInfo(corruption_info));
}

STATUS NVRAM_PutCorruptionInfo(NVRAM_CORRUPTION_INFO *corruption_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCorruptionInfo(corruption_info));
}

STATUS NVRAM_GetGeneralSettingsEx(NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetGeneralSettingsEx(general_settings));
}

STATUS NVRAM_PutGeneralSettingsEx(NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutGeneralSettingsEx(general_settings));
}

STATUS NVRAM_GetMaptableInfo(E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetMaptableInfo(item_id, table_info));
}

STATUS NVRAM_SetMaptableInfo(E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_SetMaptableInfo(item_id, table_info));
}

STATUS NVRAM_GetCUGGroupInfo(NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCUGGroupInfo(nv_cug_epg_info));
}

STATUS NVRAM_PutCUGGroupInfo(NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCUGGroupInfo(nv_cug_epg_info));
}

STATUS NVRAM_PutWishListItem(NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutWishListItem(wish_list_item, nv_idx));
}

STATUS NVRAM_GetWishListItem(NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetWishListItem(wish_list_item, nv_idx));
}

STATUS NVRAM_PutWishList(NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutWishList(wish_list_item));
}

STATUS NVRAM_GetWishList(NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetWishList(wish_list_item));
}

STATUS NVRAM_GetServerURL(NVRAM_SERVER_URL_INFO *url_info, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetServerURL(url_info, nvram_index));
}

STATUS NVRAM_PutServerURL(NVRAM_SERVER_URL_INFO *url_info, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutServerURL(url_info, nvram_index));
}

STATUS NVRAM_GetCustomOSDSettings(NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCustomOSDSettings(osd_settings));
}

STATUS NVRAM_PutCustomOSDSettings(NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCustomOSDSettings(osd_settings));
}

STATUS NVRAM_GetAppMenuBlockConfig(NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAppMenuBlockConfig(block_config));
}

STATUS NVRAM_PutAppMenuBlockConfig(NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAppMenuBlockConfig(block_config));
}

STATUS NVRAM_GetPlaybackControlSettings(NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetPlaybackControlSettings(playback_control_settings));
}

STATUS NVRAM_PutPlaybackControlSettings(NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutPlaybackControlSettings(playback_control_settings));
}

STATUS NVRAM_GetSystemSettings(NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSystemSettings(nvram_system_settings));
}

STATUS NVRAM_PutSystemSettings(NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutSystemSettings(nvram_system_settings));
}

STATUS NVRAM_GetLNBConnectionConfig(NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetLNBConnectionConfig(conn_config));
}

STATUS NVRAM_PutLNBConnectionConfig(NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutLNBConnectionConfig(conn_config));
}

#ifdef FEATURE_EPG_ADS
STATUS NVRAM_GetEpgAdsConfig(NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetEpgAdsConfig(epg_ads_config));
}

STATUS NVRAM_PutEpgAdsConfig(NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutEpgAdsConfig(epg_ads_config));
}

STATUS NVRAM_GetBootupAdConfig(NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBootupAdConfig(nv_bootup_ad_config));
}

STATUS NVRAM_PutBootupAdConfig(NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBootupAdConfig(nv_bootup_ad_config));
}
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS NVRAM_GetAccountBalanceInfoEx(NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAccountBalanceInfoEx(nvram_balance_info));
}

STATUS NVRAM_PutAccountBalanceInfoEx(NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAccountBalanceInfoEx(nvram_balance_info));
}
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/

STATUS NVRAM_GetAccountBalanceInfo(NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetAccountBalanceInfo(nvram_balance_info));
}

STATUS NVRAM_PutAccountBalanceInfo(NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutAccountBalanceInfo(nvram_balance_info));
}
#endif /* FEATURE_ACCOUNT_BALANCE */

STATUS NVRAM_PutLowBalanceInfo(NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutLowBalanceInfo(nvram_low_balance_info));
}

STATUS NVRAM_GetLowBalanceInfo(NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetLowBalanceInfo(nvram_low_balance_info));
}

STATUS NVRAM_GetCustomServiceList(NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCustomServiceList(nv_custom_serv));
}

STATUS NVRAM_PutCustomServiceList(NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCustomServiceList(nv_custom_serv));
}

STATUS NVRAM_GetCustomService(UBYTE indx, NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetCustomService(indx, nv_custom_serv));
}

STATUS NVRAM_PutCustomService(UBYTE indx, NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutCustomService(indx, nv_custom_serv));
}

STATUS NVRAM_GetBoxPurchaseMode(NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetBoxPurchaseMode(nv_box_mode));
}

STATUS NVRAM_PutBoxPurchaseMode(NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutBoxPurchaseMode(nv_box_mode));
}

STATUS NVRAM_PutSDOSDSafeArea(NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutSDOSDSafeArea(sd_osd_area));
}

STATUS NVRAM_GetSDOSDSafeArea(NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetSDOSDSafeArea(sd_osd_area));
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS NVRAM_GetReminderAttributes(NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetReminderAttributes(reminder_attributes));
}

STATUS NVRAM_PutReminderAttributes(NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutReminderAttributes(reminder_attributes));
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

STATUS NVRAM_PutStartUpServiceEx(NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_PutStartUpServiceEx(startup_service_ex));
}

STATUS NVRAM_GetStartUpServiceEx(NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    return (GetInstance<storage_utilCommonMock>().NVRAM_GetStartUpServiceEx(startup_service_ex));
}

STATUS STORAGE_API_SetConfigParams(STORARE_CONFIG_PARAM_MASK storage_config_params, void *value)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetConfigParams(storage_config_params, value));
}

STATUS STORAGE_API_GetVersionInfo(NVRAM_HEADER_INFO *prev_nv_hdr, NVRAM_HEADER_INFO *current_nv_hdr)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetVersionInfo(prev_nv_hdr, current_nv_hdr));
}

STATUS STORAGE_API_ResetSettings(NVRAM_RESET_SETTINGS *reset_item_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_ResetSettings(reset_item_list));
}

STATUS STORAGE_API_GetResetItemList(APPLICATION_NV_RESET_LIST** nv_reset_item_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetResetItemList(nv_reset_item_list));
}

STATUS STORAGE_API_GetDisasterRecoveryItemList(LONG* recovery_item, USHORT length)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDisasterRecoveryItemList(recovery_item, length));
}

STATUS STORAGE_API_GetGeneralSettings(NVRAM_GENERAL_SETTINGS* general_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetGeneralSettings(general_settings));
}

STATUS STORAGE_API_PutGeneralSettings(NVRAM_GENERAL_SETTINGS* general_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutGeneralSettings(general_settings));
}

STATUS STORAGE_API_GetGeneralSettingsEx(NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetGeneralSettingsEx(general_settings));
}

STATUS STORAGE_API_PutGeneralSettingsEx(NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutGeneralSettingsEx(general_settings));
}

STATUS STORAGE_API_UpdateGeneralSettingsExSyncFlag(USHORT mask, BOOLEAN reset)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_UpdateGeneralSettingsExSyncFlag(mask, reset));
}

STATUS STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag(USHORT mask, BOOLEAN reset)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag(mask, reset));
}

STATUS STORAGE_API_GetHDSettings(NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetHDSettings(nvram_hd_settings));
}

STATUS STORAGE_API_PutHDSettings(NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutHDSettings(nvram_hd_settings));
}

STATUS STORAGE_API_GetActiveUser(NVRAM_ACTIVE_USER* activeUser)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetActiveUser(activeUser));
}

STATUS STORAGE_API_PutActiveUser(NVRAM_ACTIVE_USER* activeUser)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutActiveUser(activeUser));
}

STATUS STORAGE_API_GetXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetXtvGeneralSettings(xtv_settings));
}

STATUS STORAGE_API_PutXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutXtvGeneralSettings(xtv_settings));
}

STATUS STORAGE_API_GetDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDolbyDigitalSettings(dolby_digital_settings, nvram_index));
}

STATUS STORAGE_API_PutDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutDolbyDigitalSettings(dolby_digital_settings, nvram_index));
}

STATUS STORAGE_API_PutLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutLastTunedChannel(last_tuned_channel));
}

STATUS STORAGE_API_GetLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetLastTunedChannel(last_tuned_channel));
}

STATUS STORAGE_API_GetEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEntryPoint(entry, entry_point_index));
}

STATUS STORAGE_API_PutEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEntryPoint(entry, entry_point_index));
}

STATUS STORAGE_API_PutBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBlockedChannel(blocked, blocked_chan_index));
}

STATUS STORAGE_API_GetBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBlockedChannel(blocked, blocked_chan_index));
}

STATUS STORAGE_API_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBlockedChannelList(blocked));
}

STATUS STORAGE_API_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBlockedChannelList(blocked));
}

STATUS STORAGE_API_PutBlockedServiceCategoryList(NVRAM_SERVICE_CATEGORY *blocked)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBlockedServiceCategoryList(blocked));
}

STATUS STORAGE_API_GetBlockedServiceCategoryList(NVRAM_SERVICE_CATEGORY *blocked)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBlockedServiceCategoryList(blocked));
}

STATUS STORAGE_API_PutFavouriteChannel(NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutFavouriteChannel(fav_chanl, nv_idx));
}

STATUS STORAGE_API_GetFavouriteChannel(NVRAM_FAVORITE_CHANNEL *fav_chanl, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFavouriteChannel(fav_chanl, nv_idx));
}

STATUS STORAGE_API_PutFavoriteList(NVRAM_FAVORITE_CHANNEL* fav_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutFavoriteList(fav_list));
}

STATUS STORAGE_API_GetFavoriteList(NVRAM_FAVORITE_CHANNEL* fav_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFavoriteList(fav_list));
}

STATUS STORAGE_API_ApplicationNVRAMRequest(void)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_ApplicationNVRAMRequest());
}

void STORAGE_API_InitGlobal(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_InitGlobal();
}

void STORAGE_API_ClearApplicationResetList(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_ClearApplicationResetList();
}

STATUS STORAGE_API_Init(NVRAM_VERSION *prev_version)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_Init(prev_version));
}

STATUS STORAGE_API_InitReturnPathConfiguration(void)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_InitReturnPathConfiguration());
}

STATUS STORAGE_API_PutUser(NVRAM_USER *user, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutUser(user, idx));
}

STATUS STORAGE_API_GetUser(NVRAM_USER *user, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetUser(user, idx));
}

STATUS STORAGE_API_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBookedProgram(booked, nvram_index));
}

STATUS STORAGE_API_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBookedProgram(booked, nvram_index));
}

STATUS STORAGE_API_PutCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCurrencyFormat(currency_format, currency_index));
}

STATUS STORAGE_API_GetCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format, UBYTE currency_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCurrencyFormat(currency_format, currency_index));
}

STATUS STORAGE_API_PutEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEPGBuffer(epg_buffer, epg_buffer_index));
}

STATUS STORAGE_API_GetEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEPGBuffer(epg_buffer, epg_buffer_index));
}

STATUS STORAGE_API_PutLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutLNBConfig(entry, lnb_index));
}

STATUS STORAGE_API_GetLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetLNBConfig(entry, lnb_index));
}

STATUS STORAGE_API_PutLNBConnectionConfig(NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutLNBConnectionConfig(conn_config));
}

STATUS STORAGE_API_GetLNBConnectionConfig(NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetLNBConnectionConfig(conn_config));
}

STATUS STORAGE_API_PutNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutNetworkConfig(entry, network_cfg_index));
}

STATUS STORAGE_API_GetNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNetworkConfig(entry, network_cfg_index));
}

STATUS STORAGE_API_PutNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutNetworkInfo(entry, network_info_index));
}

STATUS STORAGE_API_GetNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNetworkInfo(entry, network_info_index));
}

STATUS STORAGE_API_PutOtherNetworkService(NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutOtherNetworkService(serv_info, nv_idx));
}

STATUS STORAGE_API_GetOtherNetworkService(NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetOtherNetworkService(serv_info, nv_idx));
}

STATUS STORAGE_API_PutOtherNetworkServiceInfo(NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutOtherNetworkServiceInfo(serv_info));
}

STATUS STORAGE_API_GetOtherNetworkServiceInfo(NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetOtherNetworkServiceInfo(serv_info));
}

STATUS STORAGE_API_PutScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutScartSettings(scart_settings));
}

STATUS STORAGE_API_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetScartSettings(scart_settings));
}

STATUS STORAGE_API_PutSATCRConfig(NVRAM_SATCR_CONFIG* entry, USHORT nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSATCRConfig(entry, nv_index));
}

STATUS STORAGE_API_GetSATCRConfig(NVRAM_SATCR_CONFIG* entry, USHORT nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSATCRConfig(entry, nv_index));
}

STATUS STORAGE_API_PutAudioControl(NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAudioControl(nvram_audio_control, nvram_index));
}

STATUS STORAGE_API_GetAudioControl(NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAudioControl(nvram_audio_control, nvram_index));
}

STATUS STORAGE_API_PutIPConfigControl(NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutIPConfigControl(nvram_ip_config, nvram_index));
}

STATUS STORAGE_API_GetIPConfigControl(NVRAM_IPCONFIG_CONTROL *nvram_ip_config, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetIPConfigControl(nvram_ip_config, nvram_index));
}

STATUS STORAGE_API_PutAutoStandbySettings(NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAutoStandbySettings(nvram_auto_standby_settings));
}

STATUS STORAGE_API_GetAutoStandbySettings(NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAutoStandbySettings(nvram_auto_standby_settings));
}

STATUS STORAGE_API_PutRemoteConfig(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutRemoteConfig(nv_remote_config, nv_idx));
}

STATUS STORAGE_API_GetRemoteConfig(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetRemoteConfig(nv_remote_config, nv_idx));
}

STATUS STORAGE_API_PutRemoteBookConfigList(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutRemoteBookConfigList(nv_remote_config));
}

STATUS STORAGE_API_GetRemoteBookConfigList(NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetRemoteBookConfigList(nv_remote_config));
}

STATUS STORAGE_API_PutPPCConfigParams(NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPPCConfigParams(nvram_ppc_config_params));
}

STATUS STORAGE_API_GetPPCConfigParams(NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPPCConfigParams(nvram_ppc_config_params));
}

STATUS STORAGE_API_PutBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBookedProgramHistory(booked, ppv_history_index, dvb_event_ref));
}

STATUS STORAGE_API_GetBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBookedProgramHistory(booked, ppv_history_index));
}

STATUS STORAGE_API_PutBissConfig(NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBissConfig(nvram_biss_config, nv_idx));
}

STATUS STORAGE_API_GetBissConfig(NVRAM_BISS_CONFIG *nvram_biss_config, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBissConfig(nvram_biss_config, nv_idx));
}

STATUS STORAGE_API_PutBissConfigList(NVRAM_BISS_CONFIG *nvram_biss_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBissConfigList(nvram_biss_config));
}

STATUS STORAGE_API_GetBissConfigList(NVRAM_BISS_CONFIG *nvram_biss_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBissConfigList(nvram_biss_config));
}

STATUS STORAGE_API_PutDUCfg(NVRAM_DU_CFG *nvram_du_cfg)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutDUCfg(nvram_du_cfg));
}

STATUS STORAGE_API_GetDUCfg(NVRAM_DU_CFG *nvram_du_cfg)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDUCfg(nvram_du_cfg));
}

STATUS STORAGE_API_PutCallerIDSettings(NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCallerIDSettings(nvram_caller_id_settings));
}

STATUS STORAGE_API_GetCallerIDSettings(NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCallerIDSettings(nvram_caller_id_settings));
}

void STORAGE_API_ResetBlockedToDefault(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_ResetBlockedToDefault();
}

void STORAGE_API_FavouritesToDefault(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_FavouritesToDefault();
}

STATUS STORAGE_API_PutDUDiagnostics(NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutDUDiagnostics(nvram_du_diag));
}

STATUS STORAGE_API_GetDUDiagnostics(NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDUDiagnostics(nvram_du_diag));
}

STATUS STORAGE_API_PutCardPPVData(NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCardPPVData(nvram_card_ppv_data, slot_index));
}

STATUS STORAGE_API_ResetUserMonitoring(void)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_ResetUserMonitoring());
}

STATUS STORAGE_API_GetCardPPVData(NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCardPPVData(nvram_card_ppv_data, slot_index));
}

STATUS STORAGE_API_PutBoxInfo(NVRAM_BOX_INFO *box_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBoxInfo(box_info));
}

STATUS STORAGE_API_GetBoxInfo(NVRAM_BOX_INFO *box_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBoxInfo(box_info));
}

STATUS STORAGE_API_PutVersion(NVRAM_VERSION* version)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutVersion(version));
}

STATUS STORAGE_API_GetVersion(NVRAM_VERSION *version)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetVersion(version));
}

STATUS STORAGE_API_PutUserMonitoring(NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutUserMonitoring(user_monitoring));
}

STATUS STORAGE_API_GetUserMonitoring(NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetUserMonitoring(user_monitoring));
}

STATUS STORAGE_API_PutHomeTSRef(NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutHomeTSRef(nvram_ts_ref, nvram_index));
}

STATUS STORAGE_API_GetHomeTSRef(NVRAM_HOME_TS_REF *nvram_ts_ref, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetHomeTSRef(nvram_ts_ref, nvram_index));
}

STATUS STORAGE_API_PutPinControl(USHORT nv_index, NVRAM_PIN_CONTROL* entry)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPinControl(nv_index, entry));
}

STATUS STORAGE_API_GetPinControl(USHORT nv_index, NVRAM_PIN_CONTROL* entry)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPinControl(nv_index, entry));
}

STATUS STORAGE_API_GetPinControlNvIndex(PIN_CONTROL_TYPE pin_item_type, USHORT *nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPinControlNvIndex(pin_item_type, nv_index));
}

STATUS STORAGE_API_GetSecondaryPinControlNvIndex(PIN_CONTROL_ITEM_ID pin_item_id, USHORT *nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSecondaryPinControlNvIndex(pin_item_id, nv_index));
}

STATUS STORAGE_API_PutSecondaryPinControl(NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSecondaryPinControl(nv_secondary_pin_control, nvram_index));
}

STATUS STORAGE_API_GetSecondaryPinControl(NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSecondaryPinControl(nv_secondary_pin_control, nvram_index));
}

STATUS STORAGE_API_PutOCTserverInfo(NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutOCTserverInfo(serverInfo, nvram_index));
}

STATUS STORAGE_API_GetOCTserverInfo(NVRAM_OCT_SERVER_INFO *serverInfo, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetOCTserverInfo(serverInfo, nvram_index));
}

STATUS STORAGE_API_SetStorageDevice(NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetStorageDevice(nv_storage_device, idx));
}

STATUS STORAGE_API_GetStorageDevice(NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStorageDevice(nv_storage_device, idx));
}

STATUS STORAGE_API_SetStorageDeviceList(void* nv_storage_device_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetStorageDeviceList(nv_storage_device_list));
}

STATUS STORAGE_API_GetStorageDeviceList(void* nv_storage_device_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStorageDeviceList(nv_storage_device_list));
}

STATUS STORAGE_API_PutThemeInfo(NVRAM_THEME_INFO *nv_theme_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutThemeInfo(nv_theme_info));
}

STATUS STORAGE_API_GetThemeInfo(NVRAM_THEME_INFO *nv_theme_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetThemeInfo(nv_theme_info));
}

STATUS STORAGE_API_PutScreenSaverSettings(NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutScreenSaverSettings(nv_scr_saver_settings));
}

STATUS STORAGE_API_GetScreenSaverSettings(NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetScreenSaverSettings(nv_scr_saver_settings));
}

STATUS STORAGE_API_PutStorageDeviceControl(NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutStorageDeviceControl(nv_storage_device_control));
}

STATUS STORAGE_API_GetStorageDeviceControl(NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStorageDeviceControl(nv_storage_device_control));
}

STATUS STORAGE_API_PutFrontEndType(NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutFrontEndType(nv_front_end_type));
}

STATUS STORAGE_API_GetFrontEndType(NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFrontEndType(nv_front_end_type));
}

STATUS STORAGE_API_PutInstallationMode(NVRAM_INSTALLATION_MODE *installed_mode)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutInstallationMode(installed_mode));
}

STATUS STORAGE_API_GetInstallationMode(NVRAM_INSTALLATION_MODE *installed_mode)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetInstallationMode(installed_mode));
}

STATUS STORAGE_API_PutPassiveStandbySettings(NVRAM_PSB_SETTINGS *psb_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPassiveStandbySettings(psb_settings));
}

STATUS STORAGE_API_GetPassiveStandbySettings(NVRAM_PSB_SETTINGS *psb_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPassiveStandbySettings(psb_settings));
}

STATUS STORAGE_API_PutNITPassphrase(NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutNITPassphrase(nit_passphrase, nvram_index));
}

STATUS STORAGE_API_GetNITPassphrase(NVRAM_PASSPHRASE *nit_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNITPassphrase(nit_passphrase, nvram_index));
}

STATUS STORAGE_API_PutBATPassphrase(NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBATPassphrase(bat_passphrase, nvram_index));
}

STATUS STORAGE_API_GetBATPassphrase(NVRAM_PASSPHRASE *bat_passphrase, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBATPassphrase(bat_passphrase, nvram_index));
}

STATUS STORAGE_API_PutAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAutoFavServiceSuppressionList(suppressed_svc));
}

STATUS STORAGE_API_GetAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAutoFavServiceSuppressionList(suppressed_svc));
}

STATUS STORAGE_API_PutAutoFavSuppressService(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAutoFavSuppressService(suppressed_svc, idx));
}

STATUS STORAGE_API_GetAutoFavSuppressService(NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAutoFavSuppressService(suppressed_svc, idx));
}

STATUS STORAGE_API_PutAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAutoFavGenreSuppressionList(suppressed_genre_list));
}

STATUS STORAGE_API_GetAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAutoFavGenreSuppressionList(suppressed_genre_list));
}

STATUS STORAGE_API_PutReturnPathConfiguration(NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutReturnPathConfiguration(nvram_retpath_config));
}

STATUS STORAGE_API_GetReturnPathConfiguration(NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetReturnPathConfiguration(nvram_retpath_config));
}

STATUS STORAGE_API_PutRegionInfo(NVRAM_REGION_INFO *region_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutRegionInfo(region_info));
}

STATUS STORAGE_API_GetRegionInfo(NVRAM_REGION_INFO *region_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetRegionInfo(region_info));
}

STATUS STORAGE_API_PutUserProfileSetting(NVRAM_USER_PROFILE *user_profile, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutUserProfileSetting(user_profile, nvram_index));
}

STATUS STORAGE_API_GetUserProfileSetting(NVRAM_USER_PROFILE *user_profile, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetUserProfileSetting(user_profile, nvram_index));
}

STATUS STORAGE_API_PutStartUpService(NVRAM_STARTUP_SERVICE *starup_service)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutStartUpService(starup_service));
}

STATUS STORAGE_API_GetStartUpService(NVRAM_STARTUP_SERVICE *starup_service)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStartUpService(starup_service));
}

STATUS STORAGE_API_PutStartUpServiceEx(STORAGE_STARTUP_SERVICE_EX *startup_service_ex)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutStartUpServiceEx(startup_service_ex));
}

STATUS STORAGE_API_GetStartUpServiceEx(STORAGE_STARTUP_SERVICE_EX *startup_service_ex)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStartUpServiceEx(startup_service_ex));
}

STATUS STORAGE_API_PutMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutMediaControl(media_control));
}

STATUS STORAGE_API_GetMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetMediaControl(media_control));
}

STATUS STORAGE_API_PutEPGServiceListInfo(NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEPGServiceListInfo(entry, nv_index));
}

STATUS STORAGE_API_GetEPGServiceListInfo(NVRAM_EPG_SERVICE_LIST_INFO *entry, UBYTE nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEPGServiceListInfo(entry, nv_index));
}

STATUS STORAGE_API_PutSearchHistory(NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSearchHistory(search_history, nvram_index));
}

STATUS STORAGE_API_GetSearchHistory(NVRAM_SEARCH_HISTORY* search_history, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSearchHistory(search_history, nvram_index));
}

STATUS STORAGE_API_PutSubscriptionExpirationInfo(NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSubscriptionExpirationInfo(exp_info));
}

STATUS STORAGE_API_GetSubscriptionExpirationInfo(NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSubscriptionExpirationInfo(exp_info));
}

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS STORAGE_API_PutAccountBalanceInfoEx(STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAccountBalanceInfoEx(balance_info));
}

STATUS STORAGE_API_GetAccountBalanceInfoEx(STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAccountBalanceInfoEx(balance_info));
}
#endif
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
STATUS STORAGE_API_PutAccountBalanceInfo(NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAccountBalanceInfo(balance_info));
}

STATUS STORAGE_API_GetAccountBalanceInfo(NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAccountBalanceInfo(balance_info));
}
#endif

STATUS STORAGE_API_PutLowBalanceInfo(NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutLowBalanceInfo(low_balance_info));
}

STATUS STORAGE_API_GetLowBalanceInfo(NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetLowBalanceInfo(low_balance_info));
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS STORAGE_API_PutReminderAttributes(STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutReminderAttributes(rem_attributes));
}

STATUS STORAGE_API_GetReminderAttributes(STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetReminderAttributes(rem_attributes));
}
#endif

STATUS STORAGE_API_PutGirgitEMM(NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutGirgitEMM(nvram_girgit_emm, nvram_index));
}

STATUS STORAGE_API_GetGirgitEMM(NVRAM_GIRGIT_EMM *nvram_girgit_emm, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetGirgitEMM(nvram_girgit_emm, nvram_index));
}

STATUS STORAGE_API_PutProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutProfileServiceList(profile_service_list, nvram_index));
}

STATUS STORAGE_API_GetProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetProfileServiceList(profile_service_list, nvram_index));
}

STATUS STORAGE_API_PutAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAutoFavConfig(auto_fav_config));
}

STATUS STORAGE_API_GetAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAutoFavConfig(auto_fav_config));
}

STATUS STORAGE_API_PutWifiInformation(NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutWifiInformation(wifi_info, nvram_index));
}

STATUS STORAGE_API_GetWifiInformation(NVRAM_WIFI_INFO *wifi_info, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetWifiInformation(wifi_info, nvram_index));
}

STATUS STORAGE_API_PutUpnpDeviceSetings(NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutUpnpDeviceSetings(nvram_upnp_settings));
}

STATUS STORAGE_API_GetUpnpDeviceSetings(NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetUpnpDeviceSetings(nvram_upnp_settings));
}

STATUS STORAGE_API_PutBTAdapterDeviceSettings(NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBTAdapterDeviceSettings(nvram_bt_adapter_device_settings));
}

STATUS STORAGE_API_GetBTAdapterDeviceSettings(NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBTAdapterDeviceSettings(nvram_bt_adapter_device_settings));
}

STATUS STORAGE_API_PutPrepaidServiceExpirationInfo(NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPrepaidServiceExpirationInfo(exp_info));
}

STATUS STORAGE_API_GetCUGGroupInfo(NVRAM_CUG_EPG_INFO* nv_cug_epg_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCUGGroupInfo(nv_cug_epg_info));
}

STATUS STORAGE_API_PutCUGGroupInfo(NVRAM_CUG_EPG_INFO* nv_cug_epg_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCUGGroupInfo(nv_cug_epg_info));
}

STATUS STORAGE_API_GetPrepaidServiceExpirationInfo(NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPrepaidServiceExpirationInfo(exp_info));
}

STATUS STORAGE_API_GetCorruptionInfo(NVRAM_CORRUPTION_INFO *corruption_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCorruptionInfo(corruption_info));
}

STATUS STORAGE_API_PutCorruptionInfo(NVRAM_CORRUPTION_INFO *corruption_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCorruptionInfo(corruption_info));
}

STATUS STORAGE_API_InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_InitializeBookedProgramDataToDefault(booked_program));
}

STATUS STORAGE_API_ResetBookedEventFromPPVHistory(XPROGHANDLE program_handle)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_ResetBookedEventFromPPVHistory(program_handle));
}

STATUS STORAGE_API_SetLNBConfigEx(USHORT ts_index, LNB_CONFIG_EX *lnb, USHORT orbital_position, UBYTE west_east_flag, UBYTE diseqc_port_mapped, USHORT satcr_no)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetLNBConfigEx(ts_index, lnb, orbital_position, west_east_flag, diseqc_port_mapped, satcr_no));
}

void STORAGE_API_ResetFavouritesToDefault(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_ResetFavouritesToDefault();
}

STATUS STORAGE_API_GetNvHeaderInfo(NVRAM_HEADER_INFO *hdr)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNvHeaderInfo(hdr));
}

STATUS STORAGE_API_PutNvHeaderInfo(NVRAM_HEADER_INFO *hdr)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutNvHeaderInfo(hdr));
}

STATUS STORAGE_API_SetAudioControl(NVRAM_AUDIO_CONTROL *nvram_audio_control, USHORT nvram_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetAudioControl(nvram_audio_control, nvram_index));
}

void STORAGE_API_Recover(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_Recover();
}

void STORAGE_API_CompleteNvramBootupProcess(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_CompleteNvramBootupProcess();
}

void STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore(void)
{
    GetInstance<storage_utilCommonMock>().STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore();
}

STATUS STORAGE_API_SetAudioOutputPreference(STORAGE_DIGITAL_AUDIO_DEVICE audio_device, UBYTE audio_preference)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetAudioOutputPreference(audio_device, audio_preference));
}

STATUS STORAGE_API_SetAudioOutputDelay(STORAGE_DIGITAL_AUDIO_DEVICE audio_device, USHORT delay)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetAudioOutputDelay(audio_device, delay));
}

STATUS STORAGE_API_GetDolbyDecoderSupport(STORAGE_DIGITAL_AUDIO_DEVICE audio_device, BOOLEAN *dd_decoder_present, DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support, OPMODE_SUPPORT *op_mode_switching)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDolbyDecoderSupport(audio_device, dd_decoder_present, audio_device_support, op_mode_switching));
}

STATUS STORAGE_API_GetWishList(NVRAM_WISH_LIST_ITEM* wish_list_item)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetWishList(wish_list_item));
}

STATUS STORAGE_API_PutWishList(NVRAM_WISH_LIST_ITEM* wish_list_item)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutWishList(wish_list_item));
}

STATUS STORAGE_API_PutWishListItem(NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutWishListItem(wish_list_item, nv_idx));
}

STATUS STORAGE_API_GetWishListItem(NVRAM_WISH_LIST_ITEM *wish_list_item, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetWishListItem(wish_list_item, nv_idx));
}

STATUS STORAGE_API_GetFrontEndConfiguration(USHORT count, NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFrontEndConfiguration(count, nv_config));
}

STATUS STORAGE_API_SetFrontEndConfiguration(USHORT count, NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetFrontEndConfiguration(count, nv_config));
}

STATUS STORAGE_API_GetNetworkConnectionPath(NVRAM_NETWORK_CONNECTION_PATH *nv_config, USHORT nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNetworkConnectionPath(nv_config, nv_index));
}

STATUS STORAGE_API_SetNetworkConnectionPath(NVRAM_NETWORK_CONNECTION_PATH *nv_config, USHORT nv_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetNetworkConnectionPath(nv_config, nv_index));
}

STATUS STORAGE_API_PutServerURL(NVRAM_SERVER_URL_INFO *nv_url_info, USHORT client_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutServerURL(nv_url_info, client_index));
}

STATUS STORAGE_API_GetServerURL(NVRAM_SERVER_URL_INFO *nv_url_info, USHORT client_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetServerURL(nv_url_info, client_index));
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
STATUS STORAGE_API_GetQrcodeURL(NVRAM_QRCODE_URL_INFO *nv_url_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetQrcodeURL(nv_url_info));
}

STATUS STORAGE_API_PutQrcodeURL(NVRAM_QRCODE_URL_INFO *nv_url_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutQrcodeURL(nv_url_info));
}
#endif

STATUS STORAGE_API_GetCustomOSDSettings(NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCustomOSDSettings(OSDSettings));
}

STATUS STORAGE_API_PutCustomOSDSettings(NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCustomOSDSettings(OSDSettings));
}

STATUS STORAGE_API_GetAppMenuBlockConfig(NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAppMenuBlockConfig(block_config));
}

STATUS STORAGE_API_PutAppMenuBlockConfig(NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAppMenuBlockConfig(block_config));
}

STATUS STORAGE_API_GetActiveVideoOutputPorts(NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetActiveVideoOutputPorts(video_ports));
}

STATUS STORAGE_API_SetActiveVideoOutputPorts(NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetActiveVideoOutputPorts(video_ports));
}

STATUS STORAGE_API_GetPlaybackControlSettings(NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPlaybackControlSettings(playback_control_settings));
}

STATUS STORAGE_API_PutPlaybackControlSettings(NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPlaybackControlSettings(playback_control_settings));
}

STATUS STORAGE_API_GetSystemSettings(NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSystemSettings(nvram_system_settings));
}

STATUS STORAGE_API_PutSystemSettings(NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSystemSettings(nvram_system_settings));
}

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
STATUS STORAGE_API_GetPVRToDVRLITEMapperBit(BOOLEAN *bit_value)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPVRToDVRLITEMapperBit(bit_value));
}

STATUS STORAGE_API_SetPVRToDVRLITEMapperBit(void)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetPVRToDVRLITEMapperBit());
}
#endif

STATUS STORAGE_API_GetCustomServiceList(CUSTOM_SERVICE *custom_serv)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCustomServiceList(custom_serv));
}

STATUS STORAGE_API_PutCustomServiceList(CUSTOM_SERVICE *custom_serv)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCustomServiceList(custom_serv));
}

STATUS STORAGE_API_GetBoxPurchaseMode(UBYTE *box_mode)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetBoxPurchaseMode(box_mode));
}

STATUS STORAGE_API_PutBoxPurchaseMode(UBYTE box_mode)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutBoxPurchaseMode(box_mode));
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS STORAGE_API_GetHDMICECSettings(STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetHDMICECSettings(cec_settings));
}

STATUS STORAGE_API_PutHDMICECSettings(const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutHDMICECSettings(cec_settings));
}
#endif

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS STORAGE_API_GetTimeBasedBlockConfig(STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetTimeBasedBlockConfig(time_based_block_config, slot_index));
}

STATUS STORAGE_API_PutTimeBasedBlockConfig(STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutTimeBasedBlockConfig(time_based_block_config, slot_index));
}
#endif

FFS_ERROR STORAGE_API_GetFileSize(ULONG file_id, ULONG* file_size)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFileSize(file_id, file_size));
}

FFS_ERROR STORAGE_API_GetFileInfo(UBYTE *file_name, ULONG *file_id, ULONG *file_size)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFileInfo(file_name, file_id, file_size));
}

FFS_ERROR STORAGE_API_ReadFile(ULONG file_id, ULONG offset, UBYTE *data, ULONG* size)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_ReadFile(file_id, offset, data, size));
}

FFS_ERROR STORAGE_API_WriteFile(ULONG file_id, ULONG offset, UBYTE *data, ULONG size)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_WriteFile(file_id, offset, data, size));
}

FFS_ERROR STORAGE_API_GetFile(UBYTE *file_name, OPEN_MODE file_open_mode, ULONG file_size, BOOLEAN create, ULONG* file_id)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFile(file_name, file_open_mode, file_size, create, file_id));
}

FFS_ERROR STORAGE_API_GetFileData(UBYTE *file_name, ULONG* size, UBYTE** data)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFileData(file_name, size, data));
}

FFS_ERROR STORAGE_API_DeleteFile(UBYTE* file_name)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_DeleteFile(file_name));
}

FFS_ERROR STORAGE_API_CloseFile(ULONG file_id)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_CloseFile(file_id));
}

FFS_ERROR STORAGE_API_CreateDirectory(UBYTE *directory_name)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_CreateDirectory(directory_name));
}

FFS_ERROR STORAGE_API_DeleteDirectory(UBYTE *directory_name)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_DeleteDirectory(directory_name));
}

ULONG STORAGE_API_GetNumOfFiles(UBYTE *directory_name)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNumOfFiles(directory_name));
}

FFS_ERROR STORAGE_API_GetFileNames(UBYTE *directory_name, FFS_ACTIVE_FILES_INFO *active_file_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetFileNames(directory_name, active_file_info));
}

STATUS STORAGE_API_GetEpgAdsConfig(STORAGE_EPG_ADS_CONFIG *epg_ads_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEpgAdsConfig(epg_ads_config));
}

STATUS STORAGE_API_PutEpgAdsConfig(STORAGE_EPG_ADS_CONFIG *epg_ads_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEpgAdsConfig(epg_ads_config));
}

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
STATUS STORAGE_API_PutUnifiedContentIdentifier(NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutUnifiedContentIdentifier(nv_content_id, slot_index));
}

STATUS STORAGE_API_GetUnifiedContentIdentifier(NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetUnifiedContentIdentifier(nv_content_id, slot_index));
}
#endif

STATUS STORAGE_API_PutSDOSDSafeArea(STORAGE_SD_OSD_SAFE_AREA *osd_area)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSDOSDSafeArea(osd_area));
}

STATUS STORAGE_API_GetSDOSDSafeArea(STORAGE_SD_OSD_SAFE_AREA *osd_area)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSDOSDSafeArea(osd_area));
}

STATUS STORAGE_API_GetPPVConfiguration(STORAGE_PPV_CONFIGURATION *ppv_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPPVConfiguration(ppv_config));
}

STATUS STORAGE_API_SetPPVConfiguration(STORAGE_PPV_CONFIGURATION *ppv_config)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_SetPPVConfiguration(ppv_config));
}

#ifdef FEATURE_SKIPPED_SERVICE
STATUS STORAGE_API_GetSkippedChannelList(SKIPPED_CHANNEL *skipped_channel_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSkippedChannelList(skipped_channel_list));
}

STATUS STORAGE_API_PutSkippedChannelList(const SKIPPED_CHANNEL *skipped_channel_list)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSkippedChannelList(skipped_channel_list));
}
#endif

STATUS STORAGE_API_GetDynamicFontDownlaodCfg(STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDynamicFontDownlaodCfg(font_download_cfg));
}

STATUS STORAGE_API_PutDynamicFontDownlaodCfg(STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutDynamicFontDownlaodCfg(font_download_cfg));
}

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
STATUS STORAGE_API_PutCriticalError(CRITICAL_ERROR *critical_error_msg, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutCriticalError(critical_error_msg, slot_index));
}

STATUS STORAGE_API_GetCriticalError(CRITICAL_ERROR *critical_error_msg, USHORT slot_index)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetCriticalError(critical_error_msg, slot_index));
}
#endif

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
STATUS STORAGE_API_PutMediaServerSettings(MEDIASERVER_SETTINGS* mediaserver_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutMediaServerSettings(mediaserver_settings));
}

STATUS STORAGE_API_GetMediaServerSettings(MEDIASERVER_SETTINGS* mediaserver_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetMediaServerSettings(mediaserver_settings));
}
#endif

STATUS STORAGE_API_GetEEDIDConfig(STORAGE_EDID_CONFIG *edid_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEEDIDConfig(edid_settings));
}

STATUS STORAGE_API_PutEEDIDConfig(STORAGE_EDID_CONFIG *edid_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEEDIDConfig(edid_settings));
}

STATUS STORAGE_API_GetWishListEx(NVRAM_WISH_LIST_EX_ITEM* wish_list_item)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetWishListEx(wish_list_item));
}

STATUS STORAGE_API_PutWishListEx(NVRAM_WISH_LIST_EX_ITEM* wish_list_item)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutWishListEx(wish_list_item));
}

STATUS STORAGE_API_PutWishListExItem(NVRAM_WISH_LIST_EX_ITEM *wish_list_item, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutWishListExItem(wish_list_item, nv_idx));
}

STATUS STORAGE_API_GetWishListExItem(NVRAM_WISH_LIST_EX_ITEM *wish_list_item, USHORT nv_idx)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetWishListExItem(wish_list_item, nv_idx));
}

UBYTE STORAGE_API_CheckSum(const void *data, USHORT len)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_CheckSum(data, len));
}

STATUS STORAGE_API_NvFETypesToFEArray(NVRAM_FRONT_END_TYPE nv_front_end_type, ULONG *front_end_types, USHORT *num_of_front_end)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_NvFETypesToFEArray(nv_front_end_type, front_end_types, num_of_front_end));
}

STATUS STORAGE_API_GetEPGPrefLangSettings(STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEPGPrefLangSettings(epg_pref_lang_settings));
}

STATUS STORAGE_API_PutEPGPrefLangSettings(STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEPGPrefLangSettings(epg_pref_lang_settings));
}

STATUS STORAGE_API_PutStartUpServiceRef(SERVICE_REF *default_service)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutStartUpServiceRef(default_service));
}

STATUS STORAGE_API_GetStartUpServiceRef(SERVICE_REF *default_service)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStartUpServiceRef(default_service));
}

STATUS STORAGE_API_PutStartUpServRefEnableStatus(UBYTE is_startup_serv_ref_enabled)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutStartUpServRefEnableStatus(is_startup_serv_ref_enabled));
}

STATUS STORAGE_API_GetStartUpServRefEnableStatus(UBYTE *is_startup_serv_ref_enabled)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetStartUpServRefEnableStatus(is_startup_serv_ref_enabled));
}

STATUS STORAGE_API_GetODUReprogramInfo(STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetODUReprogramInfo(odu_reprogram_info));
}

STATUS STORAGE_API_PutODUReprogramInfo(STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutODUReprogramInfo(odu_reprogram_info));
}

#ifdef FEATURE_HDSUPPORT
STATUS STORAGE_API_PutPbitDCVideoMode(UBYTE video_mode)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPbitDCVideoMode(video_mode));
}

STATUS STORAGE_API_GetPbitDCVideoMode(UBYTE *video_mode)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPbitDCVideoMode(video_mode));
}
#endif

STATUS STORAGE_API_GetPrimeTimeFeatureStatus(UBYTE *enable_status)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPrimeTimeFeatureStatus(enable_status));
}

STATUS STORAGE_API_PutPrimeTimeFeatureStatus(UBYTE enable_status)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPrimeTimeFeatureStatus(enable_status));
}

STATUS STORAGE_API_GetPIPAutoLaunchStatus(UBYTE *enable_status)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPIPAutoLaunchStatus(enable_status));
}

STATUS STORAGE_API_PutPIPAutoLaunchStatus(UBYTE enable_status)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPIPAutoLaunchStatus(enable_status));
}

STATUS STORAGE_API_GetParentalSettings(STORAGE_PARENTAL_SETTINGS *parental_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetParentalSettings(parental_settings));
}

STATUS STORAGE_API_PutParentalSettings(STORAGE_PARENTAL_SETTINGS *parental_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutParentalSettings(parental_settings));
}

STATUS STORAGE_API_GetSatCRExtendedSettings(STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetSatCRExtendedSettings(satcr_extended_settings));
}

STATUS STORAGE_API_PutSATCRExtendedSettings(STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutSATCRExtendedSettings(satcr_extended_settings));
}

STATUS STORAGE_API_GetRecommendationSettings(STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetRecommendationSettings(recommedation_settings));
}

STATUS STORAGE_API_PutRecommendationSettings(STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutRecommendationSettings(recommedation_settings));
}

STATUS STORAGE_API_GetEULASettings(USHORT nvram_index, STORAGE_EULA_SETTINGS *eula_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetEULASettings(nvram_index, eula_settings));
}

STATUS STORAGE_API_PutEULASettings(USHORT nvram_index, STORAGE_EULA_SETTINGS *eula_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutEULASettings(nvram_index, eula_settings));
}

STATUS STORAGE_API_GetMOCASettings(STORAGE_MOCA_SETTINGS *moca_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetMOCASettings(moca_settings));
}

STATUS STORAGE_API_PutMOCASettings(STORAGE_MOCA_SETTINGS *moca_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutMOCASettings(moca_settings));
}

STATUS STORAGE_API_GetNUANCESettings(STORAGE_NUANCE_SETTINGS *nuance_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNUANCESettings(nuance_settings));
}

STATUS STORAGE_API_PutNUANCESettings(STORAGE_NUANCE_SETTINGS *nuance_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutNUANCESettings(nuance_settings));
}

STATUS STORAGE_API_GetAdultFilterSettings(STORAGE_ADULT_FILTER_SETTINGS* filter_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetAdultFilterSettings(filter_settings));
}

STATUS STORAGE_API_PutAdultFilterSettings(STORAGE_ADULT_FILTER_SETTINGS* filter_settings)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutAdultFilterSettings(filter_settings));
}

STATUS STORAGE_API_GetHouseholdInfo(STORAGE_HOUSEHOLD_INFO* domain_id)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetHouseholdInfo(domain_id));
}

STATUS STORAGE_API_PutHouseHoldInfo(STORAGE_HOUSEHOLD_INFO* domain_id)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutHouseHoldInfo(domain_id));
}

STATUS STORAGE_API_PutIpcSwImageInfo(STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutIpcSwImageInfo(ipc_image_info));
}

STATUS STORAGE_API_GetIpcSwImageInfo(STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetIpcSwImageInfo(ipc_image_info));
}

STATUS STORAGE_API_PutWifiAPConfigParams(STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutWifiAPConfigParams(wifi_ap_config_params));
}

STATUS STORAGE_API_GetWifiAPConfigParams(STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetWifiAPConfigParams(wifi_ap_config_params));
}

BOOLEAN STORAGE_API_IsItemMarkedForRecovery(UBYTE tag)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_IsItemMarkedForRecovery(tag));
}

STATUS STORAGE_API_GetLocalPVRInfo(UBYTE *is_local_pvr_enabled)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetLocalPVRInfo(is_local_pvr_enabled));
}

STATUS STORAGE_API_PutLocalPVRInfo(UBYTE is_local_pvr_enabled)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutLocalPVRInfo(is_local_pvr_enabled));
}

STATUS STORAGE_API_GetDAIInfo(NVRAM_DAI_INFO* dai_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDAIInfo(dai_info));
}

STATUS STORAGE_API_PutDAIInfo(NVRAM_DAI_INFO* dai_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutDAIInfo(dai_info));
}

STATUS STORAGE_API_GetOAuthInfo(STORAGE_OAUTH_INFO *oauth_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetOAuthInfo(oauth_info));
}

STATUS STORAGE_API_PutOAuthInfo(STORAGE_OAUTH_INFO *oauth_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutOAuthInfo(oauth_info));
}

STATUS STORAGE_API_GetRTNInfo(STORAGE_RTN_INFO *rtn_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetRTNInfo(rtn_info));
}

STATUS STORAGE_API_PutRTNInfo(STORAGE_RTN_INFO *oauth_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutRTNInfo(oauth_info));
}

STATUS STORAGE_API_PutDCSSStatusInfo(STORAGE_DCSS_LNB_INFO *dcss_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutDCSSStatusInfo(dcss_info));
}

STATUS STORAGE_API_GetDCSSStatusInfo(STORAGE_DCSS_LNB_INFO *dcss_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetDCSSStatusInfo(dcss_info));
}

STATUS STORAGE_API_GetOnScreenLangEnable(UBYTE *lang_enable)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetOnScreenLangEnable(lang_enable));
}

STATUS STORAGE_API_PutOnScreenLangEnable(UBYTE lang_enable)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutOnScreenLangEnable(lang_enable));
}

STATUS STORAGE_API_GetPeriodicRebootInfo(STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPeriodicRebootInfo(periodic_reboot_info));
}

STATUS STORAGE_API_PutPeriodicRebootInfo(STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPeriodicRebootInfo(periodic_reboot_info));
}

STATUS STORAGE_API_GetNoSignalDescData(STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetNoSignalDescData(nosignal_desc_data));
}

STATUS STORAGE_API_PutNoSignalDescData(STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutNoSignalDescData(nosignal_desc_data));
}

STATUS STORAGE_API_GetChannelSegmentationInfo(STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetChannelSegmentationInfo(channel_seg_info));
}

STATUS STORAGE_API_PutChannelSegmentationInfo(STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutChannelSegmentationInfo(channel_seg_info));
}

/* Mock Function Implementations - PAIT Transponder List Version Info and Entry Point Reset */
STATUS STORAGE_API_GetPAITTransponderListVersionInfo(STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_GetPAITTransponderListVersionInfo(info));
}

STATUS STORAGE_API_PutPAITTransponderListVersionInfo(STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
{
    return (GetInstance<storage_utilCommonMock>().STORAGE_API_PutPAITTransponderListVersionInfo(info));
}

/* Mock Function Implementation - STORAGECONFIG functions */
STATUS STORAGECONFIG_GetUserConfig(USHORT client_index, NVRAM_USER *nv_user)
{
    return (GetInstance<storage_utilCommonMock>().STORAGECONFIG_GetUserConfig(client_index, nv_user));
}

} /* extern "C" */
