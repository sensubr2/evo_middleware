/*
 * Copyright (c) Synamedia Limited 2024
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
 * apisvm.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 22-01-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for apisvm.c file. it uses Unique class object to handle C to CPP call transition.
 */

#include "apisvmMock.h"

OS_EVENT *DLD_EV_QUEUE;
OS_EVENT *video_plane_ctrl_sem;

/* Mock Function Implementation */
STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().APISetCoreConfigParam(param, config_data);
}
UBYTE CalculateSNRmargin(CORE_CONNECTION *pcc, uint32_t error_count, uint32_t error_window, FEC_RATES fec)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().CalculateSNRmargin(pcc, error_count, error_window, fec);
}
STATUS CallBleep(UBYTE duration)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().CallBleep(duration);
}
STATUS ClearFrontPanelText (DEVICE_NO device_no)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ClearFrontPanelText (device_no);
}
STATUS ClearNwfDeliveryParams(const SERVICE_REF *this_service_ref)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ClearNwfDeliveryParams(this_service_ref);
}
PRODUCER_DEV_TYPE ConvertAPIFETypeToCoreFEType (FRONTEND_TYPE fe_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ConvertAPIFETypeToCoreFEType (fe_type);
}
STATUS ConvertApiTunerNoToCoreTunerNo(PRODUCER_DEV_TYPE prod_type, ULONG tuner_in, ULONG *tuner_out)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ConvertApiTunerNoToCoreTunerNo(prod_type, tuner_in, tuner_out);
}
UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ConvertCoreDelTagToApiDelTag(core_tag);
}
FRONTEND_TYPE ConvertCoreDelTagToAPIFEType(UBYTE core_tag)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ConvertCoreDelTagToAPIFEType(core_tag);
}
STATUS COREGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().COREGetDiagnosticParameter(diagnostic_type, diagnostic_parameter);
}
STATUS CoreGetPnPDeviceInfo(PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().CoreGetPnPDeviceInfo(pnp_dev_info, num_of_device, bus_type, device_type);
}
STATUS DBMAN_DisableAllEitServices(TABLE_TYPE table, EIT_LIST_TYPE eit_list_types)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().DBMAN_DisableAllEitServices(table, eit_list_types);
}
STATUS DisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT_INFO *p_fptext)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().DisplayFrontPanelText (device_no, p_fptext);
}
void EnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().EnquireAudioLimits(min_level, max_level, balance);
}
void EnquireCurrentHardwareControlState(CORE_CONNECTION *pcc, HARDWARE_STATE *current_hardware_state)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().EnquireCurrentHardwareControlState(pcc, current_hardware_state);
}
STATUS EnquireDriverVersion(const UBYTE **driver_version_str)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().EnquireDriverVersion(driver_version_str);
}
STATUS EnquireVideoParameters (VIDEO_CONFIG *video_config, XCONNECTION xconn)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().EnquireVideoParameters (video_config, xconn);
}
STATUS EnquirySTBIdentity(STB_IDENTITY *identity)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().EnquirySTBIdentity(identity);
}
STATUS EnquirySTBIdentityEx(STB_IDENTITY_EX *identity_ex)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().EnquirySTBIdentityEx(identity_ex);
}
BOOLEAN ForegroundDownloadMode(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ForegroundDownloadMode();
}
STATUS FreeSGDConnection(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().FreeSGDConnection();
}
STATUS Get525LineCompStd( VIDEO_STANDARDS *std )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().Get525LineCompStd(std);
}
STATUS GetAllowedLineStandards(UBYTE *mask)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetAllowedLineStandards(mask);
}
BOOLEAN GetARConfigParam(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetARConfigParam();
}
STATUS GetAudioRouting(AUDIO_ROUTING *ar)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetAudioRouting(ar);
}
STATUS GetChannelMode(CHANNEL_MODE *channel_mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetChannelMode(channel_mode);
}
STATUS GetChannelNumber(UBYTE *channel)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetChannelNumber(channel);
}
XCONNECTION GetCommonXconnectionNumber(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetCommonXconnectionNumber();
}
STATUS GetCurrentVolume (BYTE *left_level,BYTE *right_level)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetCurrentVolume(left_level, right_level);
}
OPMODE_SUPPORT GetDDOperationalModeSwitchingSupport(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDDOperationalModeSwitchingSupport();
}
DEVICE_NO GetDefaultContextDecoder(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDefaultContextDecoder();
}
STATUS GetDefaultVolume(BYTE *left_level,BYTE *right_level)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDefaultVolume(left_level, right_level);
}
STATUS GetDefaultVolumeLevels(BYTE *left_level, BYTE *right_level)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDefaultVolumeLevels(left_level, right_level);
}
STATUS GetDefLineStandard( DEF_LINE_STD *def_standard)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDefLineStandard(def_standard);
}
STATUS GetDeviceCapability (DEVICE_NAME device_name, DEVICE_NO device_no, DEVICE_CAPABILITY *p_capability)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDeviceCapability(device_name, device_no, p_capability);
}
STATUS GetDigitalMuteStatus (BOOLEAN *digital_mute)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetDigitalMuteStatus(digital_mute);
}
STATUS GetFreezeFrameMode(VIDEO_STOP_MODES *mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetFreezeFrameMode(mode);
}
ULONG GetFrontEndID(XCONNECTION xconnection)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetFrontEndID(xconnection);
}
STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetFrontendTypes(frontend_type, num_of_frontend_types);
}
STATUS GetLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetLineStandard(allowed_625, allowed_525);
}
STATUS GetMuteStatus (BOOLEAN *mute)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetMuteStatus(mute);
}
BOOLEAN GetMVAntiTapingData(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetMVAntiTapingData();
}
UBYTE GetNULLConsDesTagInAPIDesTagFormat(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNULLConsDesTagInAPIDesTagFormat();
}
UBYTE GetNULLConsumerDescriptorTagForTunerMon(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNULLConsumerDescriptorTagForTunerMon();
}
STATUS GetNumOfDevices (DEVICE_NAME device_name, DEVICE_NO *p_num_devices)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNumOfDevices(device_name, p_num_devices);
}
STATUS GetNv525LineCompStd( VIDEO_STANDARDS *std )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNv525LineCompStd(std);
}
STATUS GetNvAudioPref(LANG_PREF preference, ISO639 *lang)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvAudioPref(preference, lang);
}
STATUS GetNvChannelMode(CHANNEL_MODE *channel_mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvChannelMode(channel_mode);
}
STATUS GetNvChannelNumber(UBYTE *channel)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvChannelNumber(channel);
}
STATUS GetNvConfigLNB(LNB_CONFIG *config )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvConfigLNB(config);
}
STATUS GetNvDefLineStandard(DEF_LINE_STD *def_standard )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvDefLineStandard(def_standard);
}
STATUS GetNvDisplayType(TV_ASPECT_RATIOS *display_type )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvDisplayType(display_type);
}
STATUS GetNvFreezeFrameMode(VIDEO_STOP_MODES *mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvFreezeFrameMode(mode);
}
STATUS GetNvLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvLineStandard(allowed_625, allowed_525);
}
STATUS GetNvScartVideoFormat (SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvScartVideoFormat (vcr_video_format, tv_video_format);
}
STATUS GetNvStartupOperatingMode(OPERATING_MODES *operating_mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNvStartupOperatingMode(operating_mode);
}
STATUS GetSTBOpMode(OPERATING_MODES *mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetSTBOpMode(mode);
}
STATUS GetTunerInfoByXconn (XCONNECTION xconn, FRONTEND_TYPE *fe_type,FRONTEND_SUB_TYPE *fe_sub_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetTunerInfoByXconn(xconn, fe_type, fe_sub_type);
}
HDI_STATUS HDIActivateFrontPanelLED(LED_TYPE led, BOOLEAN  state)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIActivateFrontPanelLED(led, state);
}
HDI_STATUS HDIActivateFrontPanelLEDEx(LED_TYPE led, BOOLEAN  state, unsigned int color)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIActivateFrontPanelLEDEx(led, state, color);
}
HDI_STATUS HDIDisableClockSyncDecoderLock(DEVICE_NO decoder)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIDisableClockSyncDecoderLock(decoder);
}
HDI_STATUS HDIEnableClockSyncDecoderLock(DEVICE_NO decoder)
{
     return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIEnableClockSyncDecoderLock(decoder);
}
HDI_STATUS HDIEnableLetterboxModeXt( DEVICE_NO decoder, BOOLEAN letterbox_mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIEnableLetterboxModeXt(decoder, letterbox_mode);
}
HDI_STATUS HDIEnablePillarBoxModeXt( DEVICE_NO decoder, BOOLEAN pillarbox_mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIEnablePillarBoxModeXt (decoder, pillarbox_mode);
}
HDI_STATUS HDIEnableVideoPlaneXt(DEVICE_NO decoder, BOOLEAN video_plane_enabled)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIEnableVideoPlaneXt(decoder, video_plane_enabled);
}
HDI_STATUS HDIGetAudioPTSXt(DEVICE_NO decoder, PTS * audio_pts)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetAudioPTSXt(decoder, audio_pts);
}
HDI_STATUS HDIGetPcrXt(DEVICE_NO demux_device, PCR *pcr_p)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetPcrXt(demux_device, pcr_p);
}
HDI_STATUS HDIGetRfCNRXt( RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *cnr_p)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetRfCNRXt(front_end, device_no, cnr_p);
}
HDI_STATUS HDIGetRfSignalStrengthCapXt( RF_FRONT_ENDS front_end, DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetRfSignalStrengthCapXt(front_end, device_no, strength_caps_p);
}
HDI_STATUS HDIGetRfSignalStrengthXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *signal_strength_p)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetRfSignalStrengthXt(front_end, device_no, signal_strength_p);
}
HDI_STATUS HDIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetSTBProperty(property, max_length, data, actual_length);
}
HDI_STATUS HDIGetTsBufferLevelXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG *buffer_level_p)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetTsBufferLevelXt(front_end, device_no, buffer_level_p);
}
HDI_STATUS HDIGetVideoPTSXt(DEVICE_NO decoder, PTS * video_pts)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIGetVideoPTSXt(decoder, video_pts);
}
HDI_STATUS HDIMoveHDOutputVideoWindowXt ( DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIMoveHDOutputVideoWindowXt (decoder, port, x, y, width, height, steps);
}
HDI_STATUS HDIMoveOutputVideoWindowXt( DEVICE_NO decoder, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIMoveOutputVideoWindowXt(decoder, x, y, width, height, steps);
}
HDI_STATUS HDIResetSTB(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDIResetSTB();
}
HDI_STATUS HDISendDiseqcCommandXt(DEVICE_NO device_no, USHORT command_len, const UBYTE *command, TAG tag)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISendDiseqcCommandXt(device_no, command_len, command, tag);
}
HDI_STATUS HDISetBackgroundXt( DEVICE_NO decoder, YUV_COLOUR* colour_p )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISetBackgroundXt(decoder, colour_p );
}
HDI_STATUS HDISetIRReceiverPower (BOOLEAN state)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISetIRReceiverPower(state);
}
HDI_STATUS HDISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISetScartPin8 (vcr_pin8_level, tv_pin8_level);
}
HDI_STATUS HDISetTsBufferInputThresholdXt (RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG high_threshold, ULONG low_threshold)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISetTsBufferInputThresholdXt(front_end, device_no, high_threshold, low_threshold);
}
HDI_STATUS HDISHIM_ConfigureAudioOutput(BOOLEAN enable)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_ConfigureAudioOutput(enable);
}
HDI_STATUS HDISHIM_ConfigureDencOutput(BOOLEAN enable)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_ConfigureDencOutput(enable);
}
HDI_STATUS HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(DEVICE_NO dev_no,PCMPLAYER_DESC  pcmplayer_list)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(dev_no, pcmplayer_list);
}
HDI_STATUS HDISHIM_EnablePCMMixing(DEVICE_NO dev_no,BOOLEAN enable)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_EnablePCMMixing(dev_no, enable);
}
BOOLEAN HDISHIM_IsPassThroughAudioOnHDMI(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_IsPassThroughAudioOnHDMI();
}
HDI_STATUS HDISHIM_PcmPlayerInjectData(PCM_Data *pcmData)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_PcmPlayerInjectData(pcmData);
}
HDI_STATUS HDISHIM_PcmPlayerStopInjectingData(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_PcmPlayerStopInjectingData();
}
HDI_STATUS HDISHIM_SetPcmSilenceThreshold(DEVICE_NO dev_no,BYTE threshold)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_SetPcmSilenceThreshold(dev_no, threshold);
}
HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_SetSatSingleRFInletMode(bSingleRFInletModeFlag);
}
HDI_STATUS HDISHIM_TriggerRefreshStream(XCONNECTION xconnection, SHIM_STREAM_TYPE stream_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().HDISHIM_TriggerRefreshStream(xconnection, stream_type);
}
BOOLEAN IsSGDConnectionActive(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().IsSGDConnectionActive();
}
BOOLEAN IsSsuSignalingBATEnabled(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().IsSsuSignalingBATEnabled();
}
OS_STATUS OSQEasyPostSync(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().OSQEasyPostSync(payload, payload_size, pevent, source_id, dest_id, msg_ev, ret_ev, ret_pl, ret_pl_sz);
}
OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().OSQEasyPostSyncTimeout(payload, payload_size, pevent, source_id, dest_id, msg_ev, ret_ev, ret_pl, ret_pl_sz, timeout);
}
void OSSemPend(OS_EVENT * pevent, USHORT timeout, UBYTE * err)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().OSSemPend( pevent, timeout, err);
}
OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().OSSemPost(pevent);
}
void ParsePMTForESComponents( UBYTE *section_data, MODULE_ES_INFO *component_info, UBYTE *num_components, UBYTE max_num_components)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().ParsePMTForESComponents(section_data, component_info, num_components, max_num_components);
}
void ParsePMTForVideoComponents( UBYTE *section_data, VIDEO_COMPONENT_IN_PMT *video_info, UBYTE *num_video, UBYTE max_num_video )
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().ParsePMTForVideoComponents(section_data, video_info, num_video, max_num_video );
}
STATUS PendPMTSemaphore(USHORT timeout)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().PendPMTSemaphore(timeout);
}
STATUS ScartSetVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ScartSetVideoFormat(vcr_video_format, tv_video_format);
}
STATUS SetAllowedLineStandards (BOOLEAN allow_625, BOOLEAN allow_525)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetAllowedLineStandards(allow_625, allow_525);
}
STATUS SetAudioRouting (AUDIO_ROUTING ar)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetAudioRouting(ar);
}
STATUS SetCompositeVideoOutput( CHANNEL_MODE mode, UBYTE channel_number)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetCompositeVideoOutput(mode, channel_number);
}
STATUS SetCurrentVolume (BYTE left_level,BYTE right_level)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetCurrentVolume(left_level,right_level);
}
STATUS SetDefaultVolumeLevels(BYTE left_level,BYTE right_level)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDefaultVolumeLevels(left_level, right_level);
}
STATUS SetDefLineStandard(DEF_LINE_STD def_standard)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDefLineStandard(def_standard);
}
STATUS SetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDiagnosticParameter(diagnostic_type, diagnostic_parameter);
}
void SetDigitalAudioInterfaceCapab(BOOLEAN audointerface)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDigitalAudioInterfaceCapab(audointerface);
}
STATUS SetDigitalMuteStatus (BOOLEAN digital_mute)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDigitalMuteStatus (digital_mute);
}
BOOLEAN SetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_md)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDiSEqCSwitchMode(diseqc_md);
}
STATUS SetDisplayType (TV_ASPECT_RATIOS display_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDisplayType (display_type);
}
void SetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDolbyDigitalEnableStatus(dd_status);
}
void SetDolbyDigitalOperationalMode    (DOLBYDIGITAL_OPMODE dd_opmode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetDolbyDigitalOperationalMode(dd_opmode);
}
STATUS SetFreezeFrameMode(VIDEO_STOP_MODES stop_mode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetFreezeFrameMode(stop_mode);
}
void SetIEC958OutputPref(IEC958_OUTPUT_PREF iec958Pref)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SetIEC958OutputPref(iec958Pref);
}
STATUS SetLnb22KHzToneAppPreference(BOOLEAN lnb22khzflag)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetLnb22KHzToneAppPreference(lnb22khzflag);
}
STATUS SetMuteStatus (BOOLEAN mute)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetMuteStatus(mute);
}
STATUS SetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetNetworkSearchConfiguration(config);
}
STATUS SetNvConfigLNB( LNB_CONFIG config )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetNvConfigLNB(config);
}
STATUS SetNwfDeliveryParams(SERVICE_REF *this_service_ref, IP_DELIVERY_DESC_EX *this_delivery_params)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetNwfDeliveryParams(this_service_ref, this_delivery_params);
}
STATUS SetSTBOpMode (OPERATING_MODES mode, ULONG alarm_duration)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetSTBOpMode(mode, alarm_duration);
}
STATUS SetXconnVideoStopMode(VIDEO_STOP_MODES video_stop_mode, CORE_CONNECTION *pcc)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SetXconnVideoStopMode(video_stop_mode, pcc);
}

HDI_STATUS SHIM_HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, uint32_t *error_count_p, uint32_t *count_window_p, FEC_RATES *locked_fec_rate)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SHIM_HDIGetSignalBERXt(front_end, device_no, error_count_p, count_window_p, locked_fec_rate);
}

BOOLEAN StepScan_IsSearching()
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().StepScan_IsSearching();
}
STATUS SVMAR_Apply_AspectRatio_DisplayFormat(UBYTE video_out_group_id,UBYTE PortId, TV_ASPECT_RATIOS disp_aspect_ratio, DISPLAY_FORMAT display_format)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_Apply_AspectRatio_DisplayFormat(video_out_group_id, PortId, disp_aspect_ratio, display_format);
}
void SVMAR_DisableOverRide_DispSettings()
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_DisableOverRide_DispSettings();
}
STATUS SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (UBYTE video_op_group_id, SVMAR_DF_SETTINGS_TYPE eDF_Settings_Type, SVMAR_MODE_OF_DISPLAY_SETTINGS *pDestDispSettings)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_Get_Preferred_OverRide_Active_DisplaySettings(video_op_group_id, eDF_Settings_Type, pDestDispSettings);
}
void SVMAR_GetIOWindowParams(UBYTE video_op_group_id, SVMAR_WINDOW_TYPE eWindowType, SVMAR_IO_WINDOW_PARAMS *pIOWindowParams)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_GetIOWindowParams(video_op_group_id, eWindowType, pIOWindowParams);
}
void SVMAR_GetPortsCapability (UBYTE video_op_group_id, USHORT *pPortsConnected)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_GetPortsCapability(video_op_group_id, pPortsConnected);
}
void SVMAR_GetVideoOutputGroups (AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_GetVideoOutputGroups(pVideo_output_groups);
}
STATUS SVMAR_HandleInputWindow (UBYTE video_op_group_id, USHORT PortsConnected, BOOLEAN InputMode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_HandleInputWindow(video_op_group_id, PortsConnected, InputMode);
}
STATUS SVMAR_HandleOutputWindow(UBYTE video_op_group_id, USHORT PortsConnected, BOOLEAN OutputMode)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_HandleOutputWindow(video_op_group_id, PortsConnected, OutputMode);
}
BOOLEAN SVMAR_IsIOWindowEnabled (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_IsIOWindowEnabled(video_out_group_id, eWindowType);
}
BOOLEAN SVMAR_IsIOWindowSet (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_IsIOWindowSet(video_out_group_id, eWindowType);
}
BOOLEAN SVMAR_IsOverrideModeSet (UBYTE video_op_group_id)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_IsOverrideModeSet(video_op_group_id);
}
void SVMAR_Store_AspectRatio_DisplayFormat(UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio, DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_Store_AspectRatio_DisplayFormat(video_out_group_id, df_type, aspect_ratio, display_format, override_type);
}
void SVMAR_StoreIOWindowEnableState (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_StoreIOWindowEnableState(video_out_group_id, eWindowType, bState);
}
void SVMAR_StoreIOWindowParams(UBYTE video_op_group_id, SVMAR_WINDOW_TYPE eWindowType,USHORT x, USHORT y, USHORT width, USHORT height)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_StoreIOWindowParams(video_op_group_id, eWindowType, x, y, width, height);
}
void SVMAR_StoreIOWindowSetState (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState)
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().SVMAR_StoreIOWindowSetState(video_out_group_id, eWindowType, bState);
}
STATUS SvmIpStatusHandlerRegisterDhcpNotification(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().SvmIpStatusHandlerRegisterDhcpNotification();
}
STATUS XCCheckFrontEndUsed(PRODUCER_DEV_TYPE  prod_type,DEVICE_NO tuner_no, XCONNECTION *xconnection)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCCheckFrontEndUsed(prod_type,tuner_no, xconnection);
}
STATUS XCCheckTunerUsed(DEVICE_NO tuner_no, XCONNECTION *xconnection)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCCheckTunerUsed(tuner_no, xconnection);
}
STATUS XCGetAudioIndex(XCONNECTION xconn, USHORT *audio_index)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetAudioIndex(xconn, audio_index);
}
STATUS XCGetAudioLang(XCONNECTION xconn, LANG_PREF *preference, ISO639 *lang)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetAudioLang(xconn, preference, lang);
}
STATUS XCGetAudioType(XCONNECTION xconn, USHORT *audio_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetAudioType(xconn, audio_type);
}
STATUS XCGetComponentStatus (COMPONENT_TYPE component_type, XCONNECTION xconnection, COMPONENT_STATUS *component_status)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetComponentStatus (component_type, xconnection, component_status);
}
STATUS XCGetCurrentServiceRef(XCONNECTION xconnection, SERVICE_REF *service_ref)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetCurrentServiceRef(xconnection, service_ref);
}
STATUS XCGetCurrentServiceStatus(XCONNECTION xconnection, SERVICE_STATUS *current_service_status)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetCurrentServiceStatus(xconnection, current_service_status);
}
STATUS XCGetDeliveryDesc(XCONNECTION xconnection, DELIVERY_DESC *delivery)
{
   return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetDeliveryDesc(xconnection, delivery);
}
DEVICE_NO XCGetNumberOfCableFrontends(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetNumberOfCableFrontends();
}
DEVICE_NO XCGetNumberOfConnectedSatFrontends(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetNumberOfConnectedSatFrontends();
}
DEVICE_NO XCGetNumberOfDTTFrontends(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetNumberOfDTTFrontends();
}
DEVICE_NO XCGetNumberOfFrontendsSetByDriver(PRODUCER_DEV_TYPE  prod_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetNumberOfFrontendsSetByDriver(prod_type);
}
DEVICE_NO XCGetNumberOfSatFrontends(void)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetNumberOfSatFrontends();
}
void XCGetNumberOfTuners(PRODUCER_DEV_TYPE  prod_type, UBYTE *num_active_tuners, UBYTE *total_num_tuners )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetNumberOfTuners(prod_type, num_active_tuners, total_num_tuners);
}
STATUS XCGetServiceRef(XCONNECTION xconnection, SERVICE_REF *serv_ref)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetServiceRef(xconnection, serv_ref);
}
STATUS XCGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetXconnByType(xconnection, xconn_type);
}
STATUS XCGetXconnId(XCONNECTION xconnection, XCONNID *conn_id)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCGetXconnId(xconnection, conn_id);
}

STATUS XCSetCoreNumberofTuners(PRODUCER_DEV_TYPE prod_type, UBYTE num_of_tuners)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().XCSetCoreNumberofTuners(prod_type, num_of_tuners);
}

void PostPMTSemaphore()
{
    GetInstance<Core_4_0_Servmon_ApisvmMock>().PostPMTSemaphore();
}
STATUS Get625LineCompStd( VIDEO_STANDARDS *std )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().Get625LineCompStd(std);
}
STATUS GetNv625LineCompStd( VIDEO_STANDARDS *std )
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetNv625LineCompStd(std);
}

/**
 * @brief Mock wrapper for API string copy with count limit
 * @param dest Destination buffer (UBYTE*)
 * @param src Source buffer (UBYTE*)
 * @param count Maximum number of bytes to copy
 * @return Mock STATUS via apisvm GetInstance mechanism
 * @note Routed through ApisvmMock to avoid duplicate declarations
 */
STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().APIStrnCpy(dest, src, count);
}

/**
 * @brief Mock wrapper for BCD to decimal conversion
 * @param BCD_value Binary Coded Decimal value to convert
 * @return Mock converted value via apisvm GetInstance mechanism
 * @note Routed through ApisvmMock to avoid duplicate declarations
 */
ULONG ConvertBCD(ULONG BCD_value)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().ConvertBCD(BCD_value);
}

/**
 * @brief Mock wrapper for validating intermediate frequency
 * @param local_osc_freq Local oscillator frequency
 * @param signal_freq Signal frequency
 * @return Mock STATUS via apisvm GetInstance mechanism
 * @note Routed through ApisvmMock to avoid duplicate declarations
 */
STATUS APICheckForValidIF(ULONG local_osc_freq, ULONG signal_freq)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().APICheckForValidIF(local_osc_freq, signal_freq);
}

#ifdef ENABLE_AUTO_EDID_SUPPORT
BOOLEAN IsAutoEdidModeEnabled ()
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().IsAutoEdidModeEnabled();
}
void GetEdidAudioPref(DOLBYDIGITAL_STATUS *dd_status, USHORT *user_pref_format)
{
    return GetInstance<Core_4_0_Servmon_ApisvmMock>().GetEdidAudioPref(dd_status, user_pref_format);
}
#endif
