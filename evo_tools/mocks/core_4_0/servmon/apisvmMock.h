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
 * apisvmMock.h
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 22-01-2025
 *
 * @brief This file contains the Mock Class header file GTest L1 Test cases
    for apisvm.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef APISVM_MOCK_HEADER
#define APISVM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>


#ifdef __cplusplus
extern "C" {
#endif

/* These Includes are picked from apisvm.c those under #ifdef are ommited at the moment 
    In future if required this can be added */
/* ANSI includes */
#include <string.h> /* for memcpy */
#include <stdio.h> /*For snprintf */
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiusrio.h"
#include "hdisys.h"
#include "hdiipstr.h"
#ifdef CDI
#include "hdishim_av.h"
#include "shimip.h"
#include "hdishim_common.h"
#ifdef ENABLE_RF_RCU_SUPPORT
#include "hdishim_rf4ce.h"
#endif
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicc.h"
#include "apicontext.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT    /* ULive01481504 */
#include "apievent.h"
#include "apidbm.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dldevent.h"
#include "dvb.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "strlib.h"
#include "cmi_cmm.h"
#include "netutils.h"
#include "ip_util.h"
#include "power_mgr.h"
#include "dbm_svm.h"

#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#endif
#include "rtc.h"
#include "oob.h"
#include "cal_sienq.h"
#ifdef CLOSED_CAPTIONS_USED
#include "ccfont.h"
#include "cctypes.h"
#include "gfxwrap.h"
#endif /* CLOSED_CAPTIONS_USED */
#if(defined ENABLE_USB_XTVLITE_SUPPORT || defined ENABLE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
#include "osw_iface.h"
#include "osw_pnp.h"
#endif
#if defined(ENABLE_CENTER_CUT_MODE) || defined (CORE_STEREOSCOPIC_3D_SUPPORT) || defined (HDTV)
#include "ed_edid.h"
#include "hdtv.h"
#endif /*ENABLE_CENTER_CUT_MODE*/

#ifdef ENABLE_PING_UTIL
#include "utilevent.h"
#endif /*ENABLE_PING_UTIL */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif
/* Intramodule includes */
#include "svmcmpnt.h"
#include "svmar.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmopctl.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmnvram.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "compctrl.h"
#include "svmerrs.h"
#include "svmvideo.h"
#include "svmaudio.h"
#include "stepscan.h"
#include "hdwrctrl.h"
#include "eitscan.h"
#include "ipsthdlr.h"
#include "nwplbsi.h"
#include "nwctrl.h"
#include "svmcontext.h"
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "svmhybrid.h"
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
#include "null_cons_desc.h"

#include "type2str.h"
#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)
#include "vwss_sp_ref_volume_notification.h"
#endif
#include "xsystem_mode.h"

/*These functions definition is not part of any Header file due to which Linker error are thrown. */
HDI_STATUS SHIM_HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no,
        uint32_t *error_count_p, uint32_t *count_window_p, FEC_RATES *locked_fec_rate);
BOOLEAN HDISHIM_IsPassThroughAudioOnHDMI(void);
BOOLEAN IsSGDConnectionActive(void);
STATUS FreeSGDConnection(void);
HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag);
HDI_STATUS HDIEnableClockSyncDecoderLock(DEVICE_NO decoder);
HDI_STATUS HDIDisableClockSyncDecoderLock(DEVICE_NO decoder);
HDI_STATUS HDISHIM_ConfigureDencOutput(BOOLEAN enable);
HDI_STATUS HDISHIM_ConfigureAudioOutput(BOOLEAN enable);

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"


using namespace ::testing;

class Core_4_0_Servmon_ApisvmMock : public EvoModuleMock
{
public:
    virtual ~Core_4_0_Servmon_ApisvmMock(){}

    /* Mock api */
    MOCK_METHOD(STATUS, APISetCoreConfigParam, (CORE_CONFIG_PARAM param, TAG config_data), ());
    MOCK_METHOD(UBYTE, CalculateSNRmargin, (CORE_CONNECTION *pcc, uint32_t error_count, uint32_t error_window, FEC_RATES fec), ());
    MOCK_METHOD(STATUS, CallBleep, (UBYTE duration), ());
    MOCK_METHOD(STATUS, ClearFrontPanelText, (DEVICE_NO device_no), ());
    MOCK_METHOD(STATUS, ClearNwfDeliveryParams, (const SERVICE_REF *this_service_ref), ());
    MOCK_METHOD(PRODUCER_DEV_TYPE, ConvertAPIFETypeToCoreFEType, (FRONTEND_TYPE fe_type), ());
    MOCK_METHOD(STATUS, ConvertApiTunerNoToCoreTunerNo, (PRODUCER_DEV_TYPE prod_type, ULONG tuner_in, ULONG *tuner_out), ());
    MOCK_METHOD(UBYTE, ConvertCoreDelTagToApiDelTag, (UBYTE core_tag), ());
    MOCK_METHOD(FRONTEND_TYPE, ConvertCoreDelTagToAPIFEType, (UBYTE core_tag), ());
    MOCK_METHOD(STATUS, COREGetDiagnosticParameter, (DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter), ());
    MOCK_METHOD(STATUS, CoreGetPnPDeviceInfo, (PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type), ());
    MOCK_METHOD(STATUS, DBMAN_DisableAllEitServices, (TABLE_TYPE table, EIT_LIST_TYPE eit_list_types), ());
    MOCK_METHOD(STATUS, DisplayFrontPanelText, (DEVICE_NO device_no, FP_TEXT_INFO *p_fptext), ());
    MOCK_METHOD(void, EnquireAudioLimits, (BYTE *min_level,BYTE *max_level,BOOLEAN *balance), ());
    MOCK_METHOD(void, EnquireCurrentHardwareControlState, (CORE_CONNECTION *pcc, HARDWARE_STATE *current_hardware_state), ());
    MOCK_METHOD(STATUS, EnquireDriverVersion, (const UBYTE **driver_version_str), ());
    MOCK_METHOD(STATUS, EnquireVideoParameters, (VIDEO_CONFIG *video_config, XCONNECTION xconn), ());
    MOCK_METHOD(STATUS, EnquirySTBIdentity, (STB_IDENTITY *identity), ());
    MOCK_METHOD(STATUS, EnquirySTBIdentityEx, (STB_IDENTITY_EX *identity_ex), ());
    MOCK_METHOD(BOOLEAN, ForegroundDownloadMode, (), ());
    MOCK_METHOD(STATUS, FreeSGDConnection, (), ());
    MOCK_METHOD(STATUS, Get525LineCompStd, ( VIDEO_STANDARDS *std ), ());
    MOCK_METHOD(STATUS, GetAllowedLineStandards, (UBYTE *mask), ());
    MOCK_METHOD(BOOLEAN, GetARConfigParam, (), ());
    MOCK_METHOD(STATUS, GetAudioRouting, (AUDIO_ROUTING *ar), ());
    MOCK_METHOD(STATUS, GetChannelMode, (CHANNEL_MODE *channel_mode), ());
    MOCK_METHOD(STATUS, GetChannelNumber, (UBYTE *channel), ());
    MOCK_METHOD(XCONNECTION, GetCommonXconnectionNumber, (), ());
    MOCK_METHOD(STATUS, GetCurrentVolume, (BYTE *left_level,BYTE *right_level), ());
    MOCK_METHOD(OPMODE_SUPPORT, GetDDOperationalModeSwitchingSupport, (), ());
    MOCK_METHOD(DEVICE_NO, GetDefaultContextDecoder, (), ());
    MOCK_METHOD(STATUS, GetDefaultVolume, (BYTE *left_level,BYTE *right_level), ());
    MOCK_METHOD(STATUS, GetDefaultVolumeLevels, (BYTE *left_level, BYTE *right_level), ());
    MOCK_METHOD(STATUS, GetDefLineStandard, ( DEF_LINE_STD *def_standard ), ());
    MOCK_METHOD(STATUS, GetDeviceCapability, (DEVICE_NAME device_name, DEVICE_NO device_no, DEVICE_CAPABILITY *p_capability), ());
    MOCK_METHOD(STATUS, GetDigitalMuteStatus, (BOOLEAN *digital_mute), ());
    MOCK_METHOD(STATUS, GetFreezeFrameMode, (VIDEO_STOP_MODES *mode), ());
    MOCK_METHOD(ULONG, GetFrontEndID, (XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, GetFrontendTypes, (FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types), ());
    MOCK_METHOD(STATUS, GetLineStandard, (  BOOLEAN *allowed_625, BOOLEAN *allowed_525 ), ());
    MOCK_METHOD(STATUS, GetMuteStatus, (BOOLEAN *mute), ());
    MOCK_METHOD(BOOLEAN, GetMVAntiTapingData, (), ());
    MOCK_METHOD(UBYTE, GetNULLConsDesTagInAPIDesTagFormat, (), ());
    MOCK_METHOD(UBYTE, GetNULLConsumerDescriptorTagForTunerMon, (), ());
    MOCK_METHOD(STATUS, GetNumOfDevices, (DEVICE_NAME device_name, DEVICE_NO *p_num_devices), ());
    MOCK_METHOD(STATUS, GetNv525LineCompStd, ( VIDEO_STANDARDS *std ), ());
    MOCK_METHOD(STATUS, GetNvAudioPref, (LANG_PREF preference, ISO639 *lang), ());
    MOCK_METHOD(STATUS, GetNvChannelMode, (CHANNEL_MODE *channel_mode), ());
    MOCK_METHOD(STATUS, GetNvChannelNumber, (UBYTE *channel), ());
    MOCK_METHOD(STATUS, GetNvConfigLNB, ( LNB_CONFIG *config ), ());
    MOCK_METHOD(STATUS, GetNvDefLineStandard, ( DEF_LINE_STD *def_standard ), ());
    MOCK_METHOD(STATUS, GetNvDisplayType, (TV_ASPECT_RATIOS *display_type ), ());
    MOCK_METHOD(STATUS, GetNvFreezeFrameMode, (VIDEO_STOP_MODES *mode), ());
    MOCK_METHOD(STATUS, GetNvLineStandard, ( BOOLEAN *allowed_625, BOOLEAN *allowed_525 ), ());
    MOCK_METHOD(STATUS, GetNvScartVideoFormat, (SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format), ());
    MOCK_METHOD(STATUS, GetNvStartupOperatingMode, (OPERATING_MODES *operating_mode), ());
    MOCK_METHOD(STATUS, GetSTBOpMode, (OPERATING_MODES *mode), ());
    MOCK_METHOD(STATUS, GetTunerInfoByXconn, (XCONNECTION xconn, FRONTEND_TYPE *fe_type, FRONTEND_SUB_TYPE *fe_sub_type), ());
    MOCK_METHOD(HDI_STATUS, HDIActivateFrontPanelLED, (LED_TYPE led, BOOLEAN  state), ());
    MOCK_METHOD(HDI_STATUS, HDIActivateFrontPanelLEDEx, (LED_TYPE led, BOOLEAN  state, unsigned int color), ());
    MOCK_METHOD(HDI_STATUS, HDIDisableClockSyncDecoderLock, (DEVICE_NO decoder), ());
    MOCK_METHOD(HDI_STATUS, HDIEnableClockSyncDecoderLock, (DEVICE_NO decoder), ());
    MOCK_METHOD(HDI_STATUS, HDIEnableLetterboxModeXt, (DEVICE_NO decoder, BOOLEAN letterbox_mode), ());
    MOCK_METHOD(HDI_STATUS, HDIEnablePillarBoxModeXt, (DEVICE_NO decoder, BOOLEAN pillarbox_mode), ());
    MOCK_METHOD(HDI_STATUS, HDIEnableVideoPlaneXt, (DEVICE_NO decoder, BOOLEAN video_plane_enabled), ());
    MOCK_METHOD(HDI_STATUS, HDIGetAudioPTSXt, (DEVICE_NO decoder, PTS * audio_pts), ());
    MOCK_METHOD(HDI_STATUS, HDIGetPcrXt, (DEVICE_NO demux_device, PCR *pcr_p), ());
    MOCK_METHOD(HDI_STATUS, HDIGetRfCNRXt, (RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *cnr_p), ());
    MOCK_METHOD(HDI_STATUS, HDIGetRfSignalStrengthCapXt, (RF_FRONT_ENDS front_end, DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p), ());
    MOCK_METHOD(HDI_STATUS, HDIGetRfSignalStrengthXt, (RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *signal_strength_p), ());
    MOCK_METHOD(HDI_STATUS, HDIGetSTBProperty, (ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length), ());
    MOCK_METHOD(HDI_STATUS, HDIGetTsBufferLevelXt, (RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG *buffer_level_p), ());
    MOCK_METHOD(HDI_STATUS, HDIGetVideoPTSXt, (DEVICE_NO decoder, PTS * video_pts), ());
    MOCK_METHOD(HDI_STATUS, HDIMoveHDOutputVideoWindowXt,(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps), ());
    MOCK_METHOD(HDI_STATUS, HDIMoveOutputVideoWindowXt, (DEVICE_NO decoder, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps), ());
    MOCK_METHOD(HDI_STATUS, HDIResetSTB, (), ());
    MOCK_METHOD(HDI_STATUS, HDISendDiseqcCommandXt, (DEVICE_NO device_no, USHORT command_len, const UBYTE *command, TAG tag), ());
    MOCK_METHOD(HDI_STATUS, HDISetBackgroundXt, (DEVICE_NO decoder, YUV_COLOUR* colour_p ), ());
    MOCK_METHOD(HDI_STATUS, HDISetIRReceiverPower, (BOOLEAN state), ());
    MOCK_METHOD(HDI_STATUS, HDISetScartPin8, (SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level), ());
    MOCK_METHOD(HDI_STATUS, HDISetTsBufferInputThresholdXt, (RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG high_threshold, ULONG low_threshold), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_ConfigureAudioOutput, (BOOLEAN enable), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_ConfigureDencOutput, (BOOLEAN enable), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_ConfigurePCMMixWeightWithAudioDecoder, (DEVICE_NO dev_no,PCMPLAYER_DESC  pcmplayer_list), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_EnablePCMMixing, (DEVICE_NO dev_no,BOOLEAN enable), ());
    MOCK_METHOD(BOOLEAN, HDISHIM_IsPassThroughAudioOnHDMI, (), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_PcmPlayerInjectData, (PCM_Data *pcmData), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_PcmPlayerStopInjectingData, (), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_SetPcmSilenceThreshold, (DEVICE_NO dev_no,BYTE threshold), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_SetSatSingleRFInletMode, (BOOLEAN bSingleRFInletModeFlag), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_TriggerRefreshStream, (XCONNECTION xconnection, SHIM_STREAM_TYPE stream_type), ());
    MOCK_METHOD(BOOLEAN, IsSGDConnectionActive, (), ());
    MOCK_METHOD(BOOLEAN, IsSsuSignalingBATEnabled, (), ());
    MOCK_METHOD(OS_STATUS, OSQEasyPostSync, (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz), ());
    MOCK_METHOD(OS_STATUS, OSQEasyPostSyncTimeout, (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout), ());
    MOCK_METHOD(void, OSSemPend, (OS_EVENT * pevent, USHORT timeout, UBYTE * err), ());
    MOCK_METHOD(OS_STATUS, OSSemPost, (OS_EVENT *pevent), ());
    MOCK_METHOD(void, ParsePMTForESComponents, ( UBYTE *section_data, MODULE_ES_INFO *component_info, UBYTE *num_components, UBYTE max_num_components), ());
    MOCK_METHOD(void, ParsePMTForVideoComponents, ( UBYTE *section_data, VIDEO_COMPONENT_IN_PMT *video_info, UBYTE *num_video, UBYTE max_num_video ), ());
    MOCK_METHOD(STATUS, PendPMTSemaphore, (USHORT timeout), ());
    MOCK_METHOD(STATUS, ScartSetVideoFormat, (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format), ());
    MOCK_METHOD(STATUS, SetAllowedLineStandards, (BOOLEAN allow_625, BOOLEAN allow_525), ());
    MOCK_METHOD(STATUS, SetAudioRouting, (AUDIO_ROUTING ar), ());
    MOCK_METHOD(STATUS, SetCompositeVideoOutput, ( CHANNEL_MODE mode, UBYTE channel_number), ());
    MOCK_METHOD(STATUS, SetCurrentVolume, (BYTE left_level,BYTE right_level), ());
    MOCK_METHOD(STATUS, SetDefaultVolumeLevels, (BYTE left_level,BYTE right_level), ());
    MOCK_METHOD(STATUS, SetDefLineStandard, (DEF_LINE_STD def_standard ), ());
    MOCK_METHOD(STATUS, SetDiagnosticParameter, (DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter), ());
    MOCK_METHOD(void, SetDigitalAudioInterfaceCapab, (BOOLEAN audointerface), ());
    MOCK_METHOD(STATUS, SetDigitalMuteStatus, (BOOLEAN digital_mute), ());
    MOCK_METHOD(BOOLEAN, SetDiSEqCSwitchMode, (DISEQC_SWITCH_MODE diseqc_md), ());
    MOCK_METHOD(STATUS, SetDisplayType, (TV_ASPECT_RATIOS display_type), ());
    MOCK_METHOD(void, SetDolbyDigitalEnableStatus, (DOLBYDIGITAL_STATUS dd_status), ());
    MOCK_METHOD(void, SetDolbyDigitalOperationalMode    , (DOLBYDIGITAL_OPMODE dd_opmode), ());
    MOCK_METHOD(STATUS, SetFreezeFrameMode, (VIDEO_STOP_MODES stop_mode), ());
    MOCK_METHOD(void, SetIEC958OutputPref, (IEC958_OUTPUT_PREF iec958Pref), ());
    MOCK_METHOD(STATUS, SetLnb22KHzToneAppPreference, (BOOLEAN lnb22khzflag), ());
    MOCK_METHOD(STATUS, SetMuteStatus, (BOOLEAN mute), ());
    MOCK_METHOD(STATUS, SetNetworkSearchConfiguration, (NETWORK_SEARCH_CONFIG *config), ());
    MOCK_METHOD(STATUS, SetNvConfigLNB, (LNB_CONFIG config ), ());
    MOCK_METHOD(STATUS, SetNwfDeliveryParams, (SERVICE_REF *this_service_ref, IP_DELIVERY_DESC_EX *this_delivery_params), ());
    MOCK_METHOD(STATUS, SetSTBOpMode, (OPERATING_MODES mode, ULONG alarm_duration), ());
    MOCK_METHOD(STATUS, SetXconnVideoStopMode, (VIDEO_STOP_MODES video_stop_mode, CORE_CONNECTION *pcc), ());
    MOCK_METHOD(HDI_STATUS, SHIM_HDIGetSignalBERXt, (RF_FRONT_ENDS front_end, DEVICE_NO device_no, uint32_t *error_count_p, uint32_t *count_window_p, FEC_RATES *locked_fec_rate), ());
    MOCK_METHOD(BOOLEAN, StepScan_IsSearching, (), ());
    MOCK_METHOD(STATUS, SVMAR_Apply_AspectRatio_DisplayFormat, (UBYTE video_out_group_id,UBYTE PortId, TV_ASPECT_RATIOS disp_aspect_ratio, DISPLAY_FORMAT display_format), ());
    MOCK_METHOD(void, SVMAR_DisableOverRide_DispSettings, (), ());
    MOCK_METHOD(STATUS, SVMAR_Get_Preferred_OverRide_Active_DisplaySettings, (UBYTE video_op_group_id, SVMAR_DF_SETTINGS_TYPE eDF_Settings_Type, SVMAR_MODE_OF_DISPLAY_SETTINGS *pDestDispSettings), ());
    MOCK_METHOD(void, SVMAR_GetIOWindowParams, (UBYTE video_op_group_id, SVMAR_WINDOW_TYPE eWindowType, SVMAR_IO_WINDOW_PARAMS *pIOWindowParams), ());
    MOCK_METHOD(void, SVMAR_GetPortsCapability, (UBYTE video_op_group_id, USHORT *pPortsConnected), ());
    MOCK_METHOD(void, SVMAR_GetVideoOutputGroups, (AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups), ());
    MOCK_METHOD(STATUS, SVMAR_HandleInputWindow, (UBYTE video_op_group_id, USHORT PortsConnected, BOOLEAN InputMode), ());
    MOCK_METHOD(STATUS, SVMAR_HandleOutputWindow, (UBYTE video_op_group_id, USHORT PortsConnected, BOOLEAN OutputMode), ());
    MOCK_METHOD(BOOLEAN, SVMAR_IsIOWindowEnabled, (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType), ());
    MOCK_METHOD(BOOLEAN, SVMAR_IsIOWindowSet, (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType), ());
    MOCK_METHOD(BOOLEAN, SVMAR_IsOverrideModeSet, (UBYTE video_op_group_id), ());
    MOCK_METHOD(void, SVMAR_Store_AspectRatio_DisplayFormat, (UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio, DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type), ());
    MOCK_METHOD(void, SVMAR_StoreIOWindowEnableState, (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState), ());
    MOCK_METHOD(void, SVMAR_StoreIOWindowParams, (UBYTE video_op_group_id, SVMAR_WINDOW_TYPE eWindowType,USHORT x, USHORT y, USHORT width, USHORT height), ());
    MOCK_METHOD(void, SVMAR_StoreIOWindowSetState, (UBYTE video_out_group_id, SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState), ());
    MOCK_METHOD(STATUS, SvmIpStatusHandlerRegisterDhcpNotification, (), ());
    MOCK_METHOD(STATUS, XCCheckFrontEndUsed, (PRODUCER_DEV_TYPE  prod_type,DEVICE_NO tuner_no, XCONNECTION *xconnection), ());
    MOCK_METHOD(STATUS, XCCheckTunerUsed, (DEVICE_NO tuner_no, XCONNECTION *xconnection), ());
    MOCK_METHOD(STATUS, XCGetAudioIndex, (XCONNECTION xconn, USHORT *audio_index), ());
    MOCK_METHOD(STATUS, XCGetAudioLang, (XCONNECTION xconn, LANG_PREF *preference, ISO639 *lang), ());
    MOCK_METHOD(STATUS, XCGetAudioType, (XCONNECTION xconn, USHORT *audio_type), ());
    MOCK_METHOD(STATUS, XCGetComponentStatus, (COMPONENT_TYPE component_type, XCONNECTION xconnection, COMPONENT_STATUS *component_status), ());
    MOCK_METHOD(STATUS, XCGetCurrentServiceRef, (XCONNECTION xconnection, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, XCGetCurrentServiceStatus, (XCONNECTION xconnection, SERVICE_STATUS *current_service_status), ());
    MOCK_METHOD(STATUS, XCGetDeliveryDesc, (XCONNECTION xconnection, DELIVERY_DESC *delivery), ());
    MOCK_METHOD(DEVICE_NO, XCGetNumberOfCableFrontends, (), ());
    MOCK_METHOD(DEVICE_NO, XCGetNumberOfConnectedSatFrontends, (), ());
    MOCK_METHOD(DEVICE_NO, XCGetNumberOfDTTFrontends, (), ());
    MOCK_METHOD(DEVICE_NO, XCGetNumberOfFrontendsSetByDriver, (PRODUCER_DEV_TYPE  prod_type), ());
    MOCK_METHOD(DEVICE_NO, XCGetNumberOfSatFrontends, (), ());
    MOCK_METHOD(void, XCGetNumberOfTuners, (PRODUCER_DEV_TYPE  prod_type, UBYTE *num_active_tuners, UBYTE *total_num_tuners ), ());
    MOCK_METHOD(STATUS, XCGetServiceRef, (XCONNECTION xconnection, SERVICE_REF *serv_ref), ());
    MOCK_METHOD(STATUS, XCGetXconnByType, (XCONNECTION *xconnection, XCONNTYPE xconn_type), ());
    MOCK_METHOD(STATUS, XCGetXconnId, (XCONNECTION xconnection, XCONNID *conn_id), ());
    MOCK_METHOD(STATUS, XCSetCoreNumberofTuners, (PRODUCER_DEV_TYPE prod_type, UBYTE num_of_tuners), ());
    MOCK_METHOD(void, PostPMTSemaphore, (), ());
    MOCK_METHOD(STATUS, Get625LineCompStd, (VIDEO_STANDARDS *std), ());
    MOCK_METHOD(STATUS, GetNv625LineCompStd, (VIDEO_STANDARDS *std), ());

    /* Additional mocks for client_cfg.c functions */
    MOCK_METHOD(STATUS, APIStrnCpy, (UBYTE *dest, const UBYTE *src, USHORT count), ());
    MOCK_METHOD(ULONG, ConvertBCD, (ULONG BCD_value), ());
    MOCK_METHOD(STATUS, APICheckForValidIF, (ULONG local_osc_freq, ULONG signal_freq), ());
#ifdef ENABLE_AUTO_EDID_SUPPORT
    MOCK_METHOD(BOOLEAN,IsAutoEdidModeEnabled,(),());
    MOCK_METHOD(void, GetEdidAudioPref,(DOLBYDIGITAL_STATUS *dd_status, USHORT *user_pref_format),());
#endif
};


#endif /* APISVM_MOCK_HEADER */

